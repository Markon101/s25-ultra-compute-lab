# OpenCL across the audio projects

The audio archive contains an Adreno loader investigation from the TITAN Audio workspace, a GPU predictor in RoachAudioMasterer that used lessons from TITAN Image, and resident GPU training in FERAL. Their evidence covers different pipeline boundaries, from device discovery to inference and complete training updates.

## TITAN Audio Ecosystem

The August 2026 Termux investigation recorded an OpenCL 3.1 **ICD loader** with zero platforms. Pointing the loader directly at the Android vendor library also produced a linker-namespace access error. This was useful negative evidence about the loader route. The later working TITAN Image ICD setup and lab kernel dispatch establish the Adreno capability through their own tested routes. The audio session is a historical observation preserved as a technical summary. [Provenance](../provenance.md) · [Verified loader routes](termux-adreno.md#loader-paths-and-reproduction)

The reviewed TITAN Audio source at `4393111` creates a Candle `Device::Cpu`. Its Cargo features and searched refs did not surface an OpenCL backend, so an executed TITAN Audio OpenCL model or training run remains unverified. Its existing CPU design gives an accelerator port useful controls. [Pinned runtime source](https://github.com/Markon101/titan_audio_ecosystem/blob/4393111/src/main.rs#L7099-L7164) · [Pinned Cargo features](https://github.com/Markon101/titan_audio_ecosystem/blob/4393111/Cargo.toml) · [Audio architecture and training](https://github.com/Markon101/titan_audio_ecosystem/blob/4393111/README.md)

| CPU evidence | Relevant OpenCL design question |
|---|---|
| The documented v9 decoder generates 32 low-rate control frames per 4,096 audio samples, then interpolates to sample rate and keeps oscillator phase continuous. | Measure whether a resident dense stage has enough work per actual control batch. Keep chunk seams, phase continuity and stereo behavior in the comparison. |
| Target audio uses bounded seek-decoded blocks of up to 16 chunks. Model forward, backward, target I/O, losses and metrics, optimizer and output have separate timers. | Preserve the bounded working set. A faster model stage may leave a bottleneck in decode, synthesis or serialization. Report the same phases plus queue waits and readback. |
| `--bptt` controls the averaging horizon, and the older mobile differentiable tape is capped at eight chunks. `--core-update-every` controls how often the recurrent core receives an update. | Compare equal tape length, update cadence, checkpoint and optimizer state. Faster detached decoder windows answer a different question from faster full-core training. |
| Runtime startup caps requested Rayon workers to `available_parallelism()`. A saved six-thread run records that background startup can admit fewer workers. | Record requested and actual worker counts and sample CPU placement when comparing any CPU baseline to GPU. |

A first candidate would freeze a checkpoint, compare the low-rate decoder's input/output tensors on a deterministic chunk, then compare the complete waveform. Use a nonzero, phase-continuous fixture with stereo and boundary checks and retain the same host oscillator/state updates. Any later training port needs explicit gradient and optimizer-state parity at the chosen boundary. [CPU runtime and phase profiler](https://github.com/Markon101/titan_audio_ecosystem/blob/4393111/README.md#online-training-and-memory-behavior) · [Recorded thread-placement caveat](https://github.com/Markon101/titan_audio_ecosystem/blob/4393111/analysis/msfield_fresh_20260930/README.md)

## RoachAudioMasterer and the cost of a small batch

The original predictor uses frame-major `[frames, 40]` inputs, output-major weight rows and `[frames, 257]` predictions. Its OpenCL implementation holds weights, input, hidden and final output buffers across capacity-bounded calls. One in-order queue runs the two dense kernels before a blocking final read. CPU retains FFT, analysis/synthesis, training gradients and overlap-add. This is a concrete transfer of TITAN Image's loader, layout and ownership practices into an audio model. [OpenCL provenance](https://github.com/Markon101/RoachAudioMasterer/blob/6d1a46e/docs/OPENCL.md) · [Predictor and profiling source](https://github.com/Markon101/RoachAudioMasterer/blob/6d1a46e/src/opencl.rs)

Derived medians from the initial artifact, ten repeats per batch, with foreground confirmation recorded. The maximum residual error was about **2.38e-7** at each size. OpenCL call wall includes transfers and synchronization. GPU event time sums the two dense kernels. Initial setup was approximately 84.96 ms in that capture and is outside the per-batch medians. [Raw predictor benchmark](https://github.com/Markon101/RoachAudioMasterer/blob/6d1a46e/artifacts/initial/benchmark.json)

| Frames | CPU predictor | GPU kernel events | OpenCL predictor wall |
|---:|---:|---:|---:|
| 32 | 0.092 ms | 0.045 ms | 0.807 ms |
| 256 | 1.752 ms | 0.175 ms | 1.765 ms |
| 4,096 | 34.056 ms | 2.585 ms | 5.282 ms |

At 32 frames the kernels were faster than the CPU predictor, while the complete OpenCL call was much slower. At 4,096 frames the fixed overhead was spread over enough independent work for the OpenCL predictor to win. Use latency and the real arrival pattern to choose batch size. These are model-batch measurements and leave full audio restoration, output quality and the crossover in another model to separate experiments.

## FERAL and the value of keeping a whole update resident

FERAL's historical OpenCL training path kept weights, moments, gradients and neural tapes on the GPU, and performed packing, forward/backward, masked loss, clipping and Adam there. CPU constructed seeded crop/noise inputs, and per-step readback was four status scalars. Checkpoints explicitly synchronized weights and moments. This is a stronger residency boundary than a two-kernel predictor and was validated with CPU forward/gradient comparisons, exact next-step GPU resume, and CPU continuation of a GPU checkpoint. [FERAL resident update report](https://github.com/Markon101/feral/blob/1ae3205/reports/OPENCL_TRAINING.md)

A warm alternating CPU/GPU update bracket on that FP32 workload averaged **4.744 versus 1.807 ms/step**, including enqueue/transfer/status on the GPU. It excluded preprocessing and checkpoint I/O. The 97,000-update continuation took **269.41 s** across 49 fresh chunks. Neural/reduction and Adam event totals were **76.63 s** and **2.23 s**. The broader wall includes preprocessing, process setup, host waits, previews and checkpoints. Numerical parity and efficiency support the implementation. Listening and loss plots evaluate the model's output on different axes. [Timing boundaries and audio limits](https://github.com/Markon101/feral/blob/1ae3205/reports/OPENCL_TRAINING.md#phone-timings-and-memory)

## Qwen3-TTS waveform validation

The earlier Adreno TTS path exposed a `float4` indexing fault in a causal mask. The old shader failed 13 of 15 cases and corrupted 11 guard regions. A bounded vector-store replacement passed the 15 checks. On one saved speech-code sequence, the old GPU decoder emitted 15,360 non-finite float samples. The corrected GPU run was finite on the same sequence. Previously matching WAV hashes had represented encoded silence. This is a reason to keep sentinel/offset checks, pre-quantization finiteness, non-silence checks, output length, and same-code CPU/GPU controls next to timing records. Program-binary cache effects and end-to-end synthesis belong in their own scopes. [Qwen Adreno correctness and timing](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/docs/performance/adreno830/REPORT.md#correctness-correction) · [Hexagon comparison](../hexagon/qwen3-tts.md)
