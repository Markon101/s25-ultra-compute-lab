# TITAN Image on Adreno

TITAN Image's OpenCL work progressed from a frozen renderer to NCA inference, decoder training, and a **renderer forward/backward path inside full-core training windows**. Phase 3B uses the GPU for the renderer's vector–Jacobian product (VJP) and CPU/Candle for recurrent backpropagation through time (BPTT) and AdamW. This made the renderer an accelerator boundary within the existing training algorithm. [Phase 3B commit](https://github.com/Markon101/titan_image_ecosystem/commit/d34ba5d) · [Pinned notes](https://github.com/Markon101/titan_image_ecosystem/blob/d34ba5d/OPENCL_NOTES.md)

## How the offload grew

| Stage | Implemented placement |
|---|---|
| Frozen renderer | Upload input features once, run input projection, residual hidden blocks and two output heads on the GPU, then read back six channels. Renderer weights stay resident. CPU performs feature and image preprocessing/postprocessing and PNG export. [Initial backend](https://github.com/Markon101/titan_image_ecosystem/commit/193320e) |
| Frozen NCA forward | GPU runs the micro and macro local transforms, including toroidal two-ring perception, pointwise residual transforms, swish/tanh and deterministic clock-mask/gain. Weights, mask and scratch buffers persist. CPU still owns inter-scale/interface attention, GRU/MorphicStack, integration and state projection. [Frozen NCA change](https://github.com/Markon101/titan_image_ecosystem/commit/116c53c) |
| Decoder-only windows | GPU runs NCA forward and the renderer forward/backward path. Frozen core state needs no gradient through the renderer input, so this arm omits the input VJP and its readback. [Decoder integration](https://github.com/Markon101/titan_image_ecosystem/commit/675062e) · [Kernel efficiency pass](https://github.com/Markon101/titan_image_ecosystem/commit/ae90c71) |
| Phase 3B full-core windows | CPU traverses the recurrent dynamics. GPU runs renderer forward and parameter/input adjoints. Host combines the renderer-returned state gradients with direct loss gradients and applies the original clipping and optimizer update. [Engine boundary](https://github.com/Markon101/titan_image_ecosystem/blob/d34ba5d/src/engine.rs) · [Optimizer merge](https://github.com/Markon101/titan_image_ecosystem/blob/d34ba5d/src/optimizer.rs) |

The Rust `opencl` Cargo feature uses dynamic `opencl3` loading. `--compute-backend opencl` selects the device path explicitly and propagates errors. `auto` allows CPU fallback on initialization failure for supported inference, while automatic training remains CPU. [Backend selection and usage](https://github.com/Markon101/titan_image_ecosystem/blob/d34ba5d/OPENCL_NOTES.md#buildrun) · [Termux loader guide](termux-adreno.md)

## Phase 3B's gradient boundary

1. CPU/Candle evolves the world while retaining its regular recurrent tape. `CoreTrainingBoundary` makes detached gradient leaves for the final micro field, macro field and memory.
2. The renderer sends packed features to OpenCL and reads the heads back for the CPU loss path. Candle computes head adjoints and direct gradients on the detached state leaves. OpenCL receives those head adjoints and returns renderer parameter gradients and the feature-input VJP. Candle continues back through host feature preparation to the state leaves.
3. For each state leaf add the direct loss gradient and the renderer-mediated gradient. A missing contribution is zero. Dot the three resulting gradients into the corresponding original tracked final-state tensors to seed one recurrent backward traversal.
4. Merge the resulting recurrent parameter adjoints with the first loss's direct gradients and the renderer parameter gradients before the shared clipping/AdamW step. This preserves both routes into a parameter when a loss contributes directly and through the recurrent world.

For a tracked final state `s`, the added backward pass is the derivative of `sum(s * stop_gradient(direct_gradient + renderer_gradient))`, summed over micro, macro and memory. This explains why the GPU can return the adjoint at the boundary without owning the recurrent tape. The renderer weights are refreshed on the GPU after each update. The GPU NCA weights need refresh after full-core updates, since decoder-only windows leave core weights frozen. [Boundary and merge source](https://github.com/Markon101/titan_image_ecosystem/commit/d34ba5d) · [OpenCL backward source](https://github.com/Markon101/titan_image_ecosystem/blob/d34ba5d/src/opencl.rs)

## Layout and synchronization mattered

- The CPU-side renderer and NCA dense stacks use `linear_mode` to convert once from planar NCHW into pixel-major rows, keep hidden activations in that layout and convert outputs at the boundary. This improves the CPU reference as well as giving the GPU a usable layout.
- Training forward caches the swish derivative alongside the activation. Reusing the same exponential avoids reconstructing dense preactivations in backward. The parameter-gradient kernel stages a **16×16** tile in local memory and handles partial tiles. Bias reductions use 64 lanes. The packed gradient buffers hold multiple layers at known offsets and return in queue order. Readback waits on the final read while the preceding destination slices are still alive.
- The decoder path benefits from resident weights and scratch buffers, but recurrent field/context still cross the CPU/GPU boundary. At the recorded 80×80×32 FP32 micro shape a field is **0.781 MiB**. The project estimated about **2.5 MiB** of API boundary data per micro step and an amortized **0.15 MiB** for macro. At 192×192×160 a renderer activation is **22.5 MiB**, or about **225 MiB** across five residual-block read/write boundaries. These are logical working-set calculations, based on shape × 4 bytes and one read plus one write per block.
- A later CPU-side improvement hoisted the local reference projections that were constant within a BPTT window. Three interleaved 128px runs moved mean invocation time from **6.391 to 5.997 s** with byte-identical model, world and PNG outputs in the paired runs. Thermal conditions were uncontrolled. A different Q/K/V and GRU packing experiment slowed execution and changed model bytes, showing why reducing tiny dispatch counts can lose to layout/packing overhead.

[Kernel source](https://github.com/Markon101/titan_image_ecosystem/blob/d34ba5d/src/opencl.rs) · [Later reference-drive and working-set results](https://github.com/Markon101/titan_image_ecosystem/blob/5446087/OPENCL_NOTES.md)

## Historical evidence and its limits

| Control | Result | What it measures |
|---|---|---|
| Synthetic FP32 renderer | Forward max absolute drift **3.3e-7**, backward max gradient drift **1.2e-7** | Direct forward and gradient comparisons, with CPU reference |
| Synthetic frozen NCA | One-step max drift **1e-8**, 32-step synthetic state drift **6e-8** | Recurrence parity for tested shape and horizon |
| Tiny two-window training | One full-core and one decoder-only window. Loss/state matched in the recorded comparison, max parameter drift **3e-8**, final PNG byte-identical. | Full handoff and cache refresh correctness |
| Saved continuation | Max parameter, optimizer and world drift **3e-8**, **1.0e-7**, **7.6e-7**. Final 192px PNG differed by at most one code value. | Practical checkpoint continuation across the device boundary |
| Earlier saved renderer, 192px / 384px | **673.798 → 282.928 ms** and **2573.414 → 1105.272 ms** | Historical background component timings with OpenCL initialization outside the timer |
| Earlier full render process, 768px | **15.745 → 12.772 s** | Background end-to-end observation with startup, checkpoint loading, CPU preparation, PNG work and OpenCL compilation included |

The component and render-only observations precede Phase 3B's full-core VJP bridge. A matched, thermally controlled production checkpoint run for that bridge remains open. A historical benchmark attempt also rejected an incompatible checkpoint on a 128-versus-160 parameter dimension. Pin resolution, model width, checkpoints and world state before comparing backends. [Timing and correctness tables](https://github.com/Markon101/titan_image_ecosystem/blob/d34ba5d/OPENCL_NOTES.md#correctness)

The most direct follow-up is to profile both kernels and device boundaries on one compatible checkpoint, then keep shared renderer/NCA state and tape buffers resident where the dataflow allows it. Full GPU recurrence would require implementing the actual recurrent adjoints and matching the CPU training control over multiple windows. SVM, tuned GEMMs and mixed precision each need their own lifetime, numerical and speed evidence. [Project next steps](https://github.com/Markon101/titan_image_ecosystem/blob/5446087/OPENCL_NOTES.md)
