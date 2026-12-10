# Adreno, Hexagon, QNN and workload placement

The [OpenCL guide](opencl/termux-adreno.md) covers the vendor and ICD paths, Adreno memory capabilities and event versus wall-time profiling. See [TITAN Image](opencl/titan-image.md) and the [audio case studies](opencl/audio.md) for workload-level results.

For the phone-built ggml path, follow [Hexagon v79 with QEMU user mode](hexagon/build-on-phone.md). The [MOSS](hexagon/moss.md) and [Qwen3-TTS](hexagon/qwen3-tts.md) implementation notes trace graph placement, memory ownership, optimizations and correctness controls.

## Three separate paths

| Path | Exercise from this lab | Evidence required before reporting acceleration |
|---|---|---|
| Adreno OpenCL or Vulkan | Enumerate the selected loader. Initialize a device and build a representative kernel or pipeline. | Physical device, driver/API, queue submission, output parity and a separately timed transfer/dispatch/readback breakdown |
| ggml Hexagon through FastRPC | Build matched host and DSP artifacts for the handset's DSP architecture. Ask the runtime for the explicit backend. | Actual device and graph splits, successful DSP calls, CPU fallback policy, valid output and compared timings |
| Qualcomm AI Runtime / QNN HTP | Start with a licensed SDK and a tiny compatible test graph. Run the runtime's device and backend checks. | SDK version, target SoC/DSP, input/graph shape, backend and graph artifacts, correctness and host/accelerator profiles |

The Qwen/MOSS ggml route loads the handset FastRPC client and project-built DSP code. The QNN route uses Qualcomm AI Engine Direct libraries and graph APIs, and can use finalized context binaries. Neither a visible FastRPC file nor a successful tiny graph establishes model-level coverage. The first-run QAIRT/QNN inventory exercises file discovery only. [llama.cpp Snapdragon backend](https://github.com/ggml-org/llama.cpp/blob/master/docs/backend/snapdragon/README.md) · [Qualcomm QNN overview](https://docs.qualcomm.com/nav/home/QNN_general_overview.html?product=924033590759186372) · [Qualcomm HTP profiling](https://docs.qualcomm.com/bundle/publicresource/topics/80-63442-10/htp_backend.html) · [Raw inventory](../results/sm-s938u-graphics.json)

## Loader control on the same handset

| Route | Result |
|---|---|
| Default Termux `vulkaninfo --summary` | llvmpipe, a CPU software Vulkan implementation |
| Explicit Android `/system/lib64/libvulkan.so` | Adreno 830 integrated GPU, Vulkan 1.3.284, driver integer 2150760512 |
| Default `clinfo -l` | No platform or device printed |
| Process-local vendor OpenCL library environment | QUALCOMM Snapdragon platform and Adreno 830 |

The Android loader result came from a Vulkan 1.0 instance enumerating the physical device's advertised properties. It establishes that the Adreno device is available through this route. For compute, verify the queue family, extension set and features the intended kernel needs. The older OpenCL renderer audit reported 12 compute units, unified host/device memory, FP32 and 32-bit integer atomics, and observed no floating-point atomic-add extension in that driver listing. Treat those queries as API properties. They do not define the chip's complete microarchitecture. Use driver-specific extensions such as recorded queues only when detected and include a compatible ordinary queue path. [Physical loader records](../results/sm-s938u-graphics.json) · [Qualcomm OpenCL optimization guide](https://docs.qualcomm.com/doc/80-NB295-11/80-NB295-11_REV_C_Qualcomm_Snapdragon_Mobile_Platform_Opencl_General_Programming_and_Optimization.pdf) · [Khronos floating-point atomics extension](https://registry.khronos.org/OpenCL/extensions/ext/cl_ext_float_atomics.html)

## Find the useful partition

Start with a CPU reference and deterministic input. Time warm compute, cold setup, model transfer and host postprocessing independently. Confirm actual graph placement. Then adjust one variable at a time.

1. Keep large repeated GEMMs and compatible long-lived state on the accelerator where they fit. Test layout, alignment, workgroup sizes or HTP tiles independently.
2. Keep small orchestration and unsupported operations on the host when transfers or repacking dominate. A colocated vocabulary gather can beat a graph split at single-token decode.
3. Capture boundary bytes, split count and dispatch count. Unified memory still incurs allocator constraints, layout transformations and synchronization.
4. Compare representative prefill, decode and short/long shapes. A new fast path can change attention semantics, precision, offsets or cached tensor identity.
5. Use profiler counters with their defined scopes. QNN per-op cycles, ggml host timings, DSP work and end-to-end latencies answer different questions.

For QNN conversion, pin source graph/exporter versions, input layout and static shape ranges, calibration corpus rights and representative activations. Build the smallest candidate subgraph first. Record rejection messages and CPU fallback. For GGUF, pin architecture, tensor names and shapes, tokenizer and quantization layout along with hashes. A model filename alone is weak evidence of compatibility.

The optional native OpenCL example went through GPU selection, runtime kernel compilation, upload, dispatch and blocking readback. All **1,024** unsigned integer results matched the CPU identity check on Adreno 830. Use `make build/opencl-smoke` and run the vendor OpenCL inventory again to exercise it. This is a smoke test with explicit GPU selection. [Physical dispatch record](../results/sm-s938u-opencl-smoke.json)
