# Graphics, multimedia and on-device training

See the [Adreno runtime guide](opencl/termux-adreno.md) and [OpenCL audio case studies](opencl/audio.md) for loader and profiling details.

| Recovered experiment | Finding and scope |
|---|---|
| Synth Video velocity grid | Historical Adreno run compared a 64×56 grid after 75 dispatches. Peak velocity difference from CPU was `2.03e-6`. GPU evaluation fed CPU particles, accumulation and FFmpeg. Transfer details and timings must be measured before claiming a faster encoded pipeline. |
| Synth Video Hyperspace | A GPU work item shaded and composited one pixel. Tests across odd-sized frames and several dimension/depth combinations reached at most one RGB code value error. A packed 4K RGB24 frame is approximately 24 MiB readback per full frame. That is derived from dimensions, independent of driver traffic. |
| TITAN Image renderer | Phase 3B moved renderer forward/backward into OpenCL during full-core training windows. The renderer's vector–Jacobian product seeded CPU/Candle recurrent backward. Historical parity covers the training boundary. Earlier component timings preceded this integration. [TITAN Image deep dive](opencl/titan-image.md) |
| Audio mastering | Historical OpenCL checks used persistent buffers, in-order queues and event profiling for transfer and kernel time. Use matched listening controls alongside numerical metrics when changing the signal path. [RoachAudioMasterer](https://github.com/Markon101/RoachAudioMasterer) |
| FERAL training | Adreno performed resident FP32 packing, forward and backward operations, clipping and Adam. CPU/GPU maximum forward, gradient and parameter differences were `5.07e-7`, `2.98e-7`, and `3.62e-7` on the cited check. Device resume and CPU continuation were exercised. [FERAL OpenCL training](https://github.com/Markon101/feral/blob/main/reports/OPENCL_TRAINING.md) |

The FERAL warm training check measured 4.744 ms/step CPU and 1.807 ms/step GPU in its documented scope. A post-run observation gave a larger ratio under different conditions. The 97,000-step continuation used 49 fresh chunks with checkpointing. Lower endpoint MSE coexisted with audible shortcomings. Training parity, stable checkpoint I/O and throughput are separate from model usefulness. A wider trial hit the thermal gate in the historical scaling investigation. Long jobs benefit from reviewing each chunk's resource state and keeping lineage recoverable. [Training measurements and listening limitations](https://github.com/Markon101/feral/blob/main/reports/OPENCL_TRAINING.md) · [Scaling protocol](https://github.com/Markon101/feral/blob/main/reports/SCALING_PROTOCOL.md)

### What to optimize next

For a renderer, compare CPU-only, partial offload and fully resident GPU raster/compute on a fixed scene. Report GPU dispatch, copies and FFmpeg encoding separately, then time the real exported file path as a fourth scope. Use representative resolution, frames per second and codec. For gaming-related work, log frame-time quantiles, shader compilation stalls, thermal state and sustained frame pacing. This lab has no qualified gaming FPS benchmark. [Android Frame Pacing](https://developer.android.com/games/sdk/frame-pacing)

For training, hold data order and random seeds, test one update against CPU, then verify next-step parity after restoring a checkpoint. Trade model width, crop size, dtype and host-device transfers against actual quality. A cheap acoustic or image control should be scored by the same method for baseline and candidate. The OpenCL training result supplies a feasible route for graph types with explicit gradients. General training on the Hexagon NPU remains unverified.

For long FFmpeg runs, save an intentional short preview and a checkpointable intermediate or chunked export. Probe only finalized MP4s with expected stream parameters before mirroring. The reported recovery of an interrupted early-cut render relied on a compatible reference MP4 and is a recovery option, with content and final timing checked separately.
