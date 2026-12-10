# A heterogeneous roofline for Oryon, Adreno and Hexagon

The classic roofline relates a precision-specific compute ceiling `P`, bandwidth across a chosen boundary `B` and operations per byte `I`. The upper bound for the kernel is `min(P, B × I)`. The ridge occurs at `I = P / B` when both ceilings are known. The lab keeps separate roofs for CPU, GPU and DSP, and separate levels for cache, shared memory, device-local memory and host/API transfers where measurable. [Williams, Waterman and Patterson](https://users.cs.duke.edu/~lkw34/papers/roofline-cacm2008.pdf)

| Capacity or overhead | Existing evidence | Next measurement when benchmarking resumes |
|---|---|---|
| Oryon compute | A scalar recurrence was measured in the first background CPU scout. This turn qualified the four arithmetic instruction forms without timing. | Measure dependency/issue and then dense register-resident FMA. Separate scalar, 128-bit FP32, FP16 and integer kernel scopes. |
| Oryon data path | 13.14 GB/s one-worker libc copy payload, 20.57 GB/s two-worker configuration with different array size and total work. | Sweep cache/DRAM-sized footprints with constant work within each comparison and record policy masks. |
| Adreno data path | Historical vector-copy aggregate logical read+write of 72.9, 68.3, 66.8 GB/s for 8/32/128 MiB. | Repeat on verified driver and device with separate queue transfer and shader events. Label bytes exposed by API or formula as logical unless hardware counters validate the boundary. |
| Adreno compute and dispatch | OpenCL integer dispatch parity and small/large MLP case studies. The new Vulkan and OpenCL examples share a 17×17 FP32 fixture. | Use a no-op submission baseline, report batch submit-only and submit-and-wait separately, then sweep equal-work GEMM and memory kernels with explicit event scope. |
| Hexagon compute and dispatch | Known Q8 matrix oracle and real model graph split/counter records. DSP mappings and VTCM use are visible in limited cases. No physical DRAM roof was recovered. | Minimal Q8 matvec and host/DSP traces. If a supported v79 internal copy or residency control exists, record the boundary independently from FastRPC host copy and queue overhead. |

[Lab native measurements](../results/SUMMARY.md) · [Adreno copy and dispatch context](opencl/termux-adreno.md#device-capabilities-and-memory) · [MOSS mapping and decode](hexagon/moss.md#decode-memory-and-batching) · [Accelerator examples](accelerator-examples.md)

## Add the boundaries that a kernel roof omits

1. Set `work.operations` and its operation unit explicitly. For dense FP32 GEMM using multiply-add, one conventional count is `2 × M × N × K` floating-point operations. Quantized weights, dynamically quantized activations, widened accumulation and requantization require a separate precision contract. Any dequantization and packing inside the timed phase belong to its work description.
2. Use the same memory boundary for the denominator of intensity and bandwidth. Logical read+write counts, measured DRAM traffic, payload bytes and API transfer extents have different meanings. A host queue waiting on a resident GPU buffer can consume wall without moving that buffer over an interconnect.
3. For serial stages estimate elapsed time as setup plus per-dispatch synchronization, data movement and each stage's kernel time, with overhead added only once. With overlap use a timeline and critical path. Avoid adding event durations to a blocking read whose wall timer already includes those events. Use GPU timestamp support or OpenCL profiling where accessible, and preserve separate host wall scopes.
4. Measure each engine alone, then rerun the same controls under a controlled companion workload to detect contention for shared DDR and thermals. A slight relative improvement in a warmed phone is evidence about those arms. Treat extrapolation to steady state as a hypothesis.

A chart for each precision can use measured sustained ceilings and show estimated ceilings separately. Missing ceilings stay unknown. The initial evidence can populate workload points with matching accounting, but it cannot fill a common compute plateau or physical DRAM ridge across all three engines. [Version 2 comparison method](comparison.md)

## Hardware-aware design choices

TITAN Image's renderer VJP and FERAL's resident training show where keeping adjacent stages together removes transfers. MOSS tiled projection shapes that exceeded a pinned HTP input limit, while Qwen CPU lookup avoided full F16 table copies around a single unsupported gather. For a new model, choose tile sizes and widths using actual operator support, in-range precision and the application's real batch shape. Measure the activation and KV footprint as well as weights. Compare stage boundaries and hardware allocations before considering architecture changes. Validate fixed inputs, numerical parity, application quality and a representative sustained state with the same training or inference contract. [TITAN Image](opencl/titan-image.md) · [FERAL](opencl/audio.md) · [MOSS](hexagon/moss.md) · [Qwen3-TTS](hexagon/qwen3-tts.md)
