# MOSS on Hexagon v79

MOSS adopted the source-built ggml/FastRPC runtime from Qwen3-TTS via a [hashed runtime snapshot](build-on-phone.md#reuse-that-runtime-for-moss). MOSS uses it for a Whisper-derived audio encoder, an audio adaptor and a Qwen decoder that emits text, speakers and timestamps. The earlier standalone CPU path supplies a reference for the hybrid execution. This page summarizes the published `termux-htp` work through `2e0909a`. [MOSS backend design](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/HTP_BACKEND.md) · [HTP validation](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/HTP_VALIDATION.md)

## Checkpoint and graph ownership

| Stage | Placement and relevant configuration |
|---|---|
| WAV, mel, tokenizer, greedy token selection | Host CPU. The optimized link profile uses four mel workers via `MTD_MEL_THREADS=4`. |
| Whisper encoder | CPU by default in the direct WAV runner. `--encoder htp` schedules supported operations on HTP. `--encoder-flash-attn` uses fused bidirectional attention with F16 K/V on HTP. |
| Audio adaptor and Qwen decoder | Accelerator-priority scheduling with CPU fallback where supported by the profile. Direct mode defaults to explicit attention and F32 decoder KV. `--flash-attn` uses strided F16 K/V and F16 causal masks. This profile requires the flash op on HTP. |
| Input token embedding and tied vocabulary projection | One CPU-owned weight table. The published Q8 model has 151,936 vocabulary rows, above the pinned HTP quantized weight-axis cap of 16,384. HTP-repacked Q8 also rejects nonzero read offsets. |
| Live capture | AAudio and CPU/VAD feed one resident HTP worker. The launcher enables HTP flash for both Whisper and decoder and defaults to Q4_0. The direct WAV/link runner defaults to Q8_0. |

The port expects `general.architecture=moss_transcribe_diarize`, the `mtd.*` metadata and `tokenizer.tokens`, plus its own encoder and decoder tensor names. The older `moss` / `stt.moss.*` GGUF uses a different schema. The published release pins both checkpoints. Its Q8_0 SHA-256 is `ed6c35d0d527c5d03171c3eb448e2150a42c76a51e3e73aa821e351c3da8307c`. Its Q4_0 SHA-256 is `571dc83e4dd4567bcf2070151d209454be4f6396d98b590ab92dfb49cddde178`. [Checkpoint and wrapper defaults](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/TERMUX_HTP.md#checkpoint-and-audio) · [GGUF conversion contract](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/conversion.md)

## How the encoder moved onto HTP

The early mixed graph stalled after CPU im2col. A reshape view had been assigned separately from its CPU-backed source. The scheduler skipped a needed copy and passed an invalid CPU buffer descriptor to the DSP. The hybrid path succeeded once views inherited the backing tensor's placement. Host-owned weights were loaded directly onto the CPU, and eligible DSP weights continued through backend upload and repack. [Scheduler diagnosis](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/HTP_BACKEND.md)

| Change | Mechanism and scope |
|---|---|
| Fused Whisper attention | Replace explicit scores, softmax and value multiplication with bidirectional flash attention. The mixed path casts K/V to F16, avoiding larger score tensors crossing device boundaries. |
| `MTD_HTP_TILE=768` | The padded encoder still has 1,500 positions. Its original quantized matmul exceeded the backend's **1,024 input-row limit**, a different axis from the vocabulary limit. Split independent positions into tiles (accepted range 256–1,024), project each and join before bias. Attention continues to see the full context. |
| `MTD_HTP_CONV_TILE=512` | Split the second F32 convolution by independent projected output channels. Two 512-channel slices halve each operand working set relative to the 12 MiB untiled weight operand. The diagnostic reported 910 ms untiled versus 68 ms summed across those two DSP matmuls. The F32 weights and operand type were preserved. |
| `MTD_HTP_FAST_GELU=1` | Whisper's exact `GELU_ERF` fell back to the host. The opt-in approximate GELU removed that boundary. A 4,096-by-1,500 isolated graph went from 37.85/38.52 ms to 5.94 ms and stayed in one HTP split, with maximum sampled absolute error 0.000237. A separate short encoder trace placed all 291 matmuls and 24 attention ops on HTP, with two CPU encoder ops and four splits. Cache keys include the activation setting. |

The direct tuning switches are independent experiments. The link runner's `--optimized` profile combines the encoder tiles, approximate GELU, both flash routes, decoder optimizations and embedding cache where available. It records settings across resume. [Encoder mechanism and data](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/PERFORMANCE.md) · [Optimized link launch](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/TERMUX_HTP.md#optimized-link-launcher)

## Decode, memory and batching

- `MTD_HTP_PACKED_PROJECTIONS=1` assembles eligible Q8_0/Q4_0 Q/K/V and gate/up weights from original GGUF rows and uploads each packed tensor once. Unsupported groups retain their separate weights. The packed gate/up graph uses fused SwiGLU. `MTD_HTP_FUSED_SWIGLU=1` is also available independently. Fused prefill can materialize strided projection slices, while a single-token step can use contiguous views.
- `MTD_HTP_HOST_GATHER=1` reads a row from the CPU token table through the backend API, avoiding a separate gather graph. `MTD_HTP_HOST_ARGMAX=1` scans the output where it already resides and preserves the first-index tie. Greedy prefill can return just one hidden row. A sharded HTP head changed one of 180 top-token selections in each arm. The full-vocabulary OpenCL trial changed two of 112 and was slower than CPU in the measured one- and two-row shapes. The CPU head is still the reference for this workload.
- `MTD_AUDIO_CACHE_DIR` enables post-adaptor embedding reuse on builds with OpenSSL. The key captures normalized PCM, model, runtime manifest and encoder settings. The decoder still runs on a hit. This lets decoder candidates consume identical encoded audio without bypassing the path under test.
- The paired offline decoder shares projection work over two independent sequences with distinct attention and KV state. It processed 131 s of audio in **30.36 s** versus surrounding serial child-wall observations of **34.42 and 36.93 s**. Text and speaker labels matched with up to 10 ms boundary movement in one chunk. The profile left encoder caching off. Live pairing would also incur queue wait and needs its own latency control.
- The tested runtime has 32 DSP mapping slots and a starting virtual mapping budget of 3,200 MiB (`GGML_HEXAGON_VMEM`). `GGML_HEXAGON_OPBATCH` changes operation batching. Host RSS, mapped address-space footprint and physical memory traffic are different quantities. One instrumentation run saw 99 dispatches, 1.44 GB of logical tensor sets and 0.63 GB of gets, including model load. DSP profiling, host timers and v79 PMU events describe different parts of the work.

[Decoder and tiling evidence](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/PERFORMANCE.md) · [Paired decoder and Q4 changes](https://github.com/Markon101/moss-transcribe.cpp/commit/3af478b)

## What the historical comparisons established

| Comparison | Result | Qualification |
|---|---|---|
| Q8 60 s of audio, untiled → projection tiling → both tiles | 29.34 → 20.23 → 18.73 s child wall | Byte-identical JSON. One foreground observation per arm. |
| 683.53 s, 12 chunks with the fast-GELU stack | 182.21 s summed child wall, **3.75× realtime** | The earlier 2.88× report used different conditions. Against the earlier tiled transcript all 2,361 normalized words and word-level speaker labels matched. Seven chunks were byte-identical, segment count changed 154 → 160 and matched boundaries in equal-count chunks moved up to 10 ms. |
| Single-query HVX attention and contiguous KV experiments | Within the range of surrounding wall-time controls | Exact token IDs in tested arms. Speed gains remain unestablished. |
| Q4 FFN-only experiment within the Q8 model | 126 MiB saved over 84 FFN tensors | Wording changed and timestamps moved as much as 280 ms. This is distinct from the separately published Q4_0 checkpoint. |
| Six HVX workers | 14.17 s, 377 generated tokens versus 464 in the reference | Different amounts of decoded content invalidate a quality-preserving speed comparison. |
| Blocking completion instead of host polling | 19.29 s versus 15.68/16.71 s | Exact IDs and lower sampled host CPU use, with slower CPU projection and lower observed Prime clocks. Energy was unmeasured. |

[Historical timing and quality controls](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/PERFORMANCE.md)

## Live work that made each window cheaper

The long-lived worker retains model mappings, tokenizer, frontend tables, model lookups and scheduler workspace. K/V allocation grows to a high-water mark rounded to 128 positions. Each independent request resets `past_len` and fills its own valid prefix, including after a failed request. The shorter-after-longer replay checked that stale K/V could not leak into the next transcript. Exact fast-audio processing uses the same mel floor and normalization for zero-only STFT frames, retains the full 3,000 mel frames and reads back only the encoder prefix needed by the adaptor.

The nine-window Q4_0 foreground replay showed median inference **1.734 → 1.637 s** and median mel **65.8 → 16.4 ms** with the same transcript. Starting battery temperature and device load differed. A shortened-encoder experiment cut work substantially but hallucinated and changed quiet and multilingual speech. An opt-in timestamp/VAD margin addressed one music hallucination with separate quiet-speech and boundary controls. [Live replay, cache ownership and rejected changes](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/LIVE_OPTIMIZATION_PASS_2.md) · [Capture and stream setup](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/LIVE_MICROPHONE.md)
