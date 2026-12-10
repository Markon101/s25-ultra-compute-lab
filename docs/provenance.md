# Provenance and excavation notes

A performance or placement claim should link to a local result, a stable public code/report anchor, or a source ID here. Prefer a commit permalink plus file and section when public. Use a local-only source ID or role description for material whose identity is private. Keep the source map in its owning workspace. Write a technical summary with the narrowest conditions available and note what other readers can reproduce.

| Source | Coverage in this release |
|---|---|
| LAB-001 | Native CPU source, compiler information, firmware, placement and individual trials. [Raw records](../results/) · [Native protocol](experiments.md) |
| LAB-002 | Default loaders, Android Vulkan system loader, vendor OpenCL and an integer parity kernel. [Device record](../results/sm-s938u-opencl-smoke.json) |
| HEX-001 | Pinned Qwen3-TTS v79 bring-up and NPU-Max build scripts, SDK/QEMU pins, QAIC recovery and MOSS runtime snapshot. [On-phone build and artifact handoff](hexagon/build-on-phone.md) |
| HEX-002 | Historical graph and failure controls cross-checked against the MOSS published Termux source and Qwen3-TTS reports, pinned through the persistent reference cache. [MOSS](hexagon/moss.md) · [Qwen3-TTS](hexagon/qwen3-tts.md) |
| MOSS-001 | Public Termux integration, GGUF contract, hybrid scheduling, timing and live capture controls. [MOSS validation at the reviewed revision](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/HTP_VALIDATION.md) · [Performance at the same revision](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/PERFORMANCE.md) |
| QWEN-001 | Public graph/placement notes and cache commits. Local benchmark logs supplied additional context for cold startup, placement and missing sensor access. [Qwen3-TTS audit](https://github.com/Markon101/qwen3-tts.cpp/blob/experimental/npu-max/docs/NPU_MAX_BACKEND_AUDIT.md) |
| CPU-001 | BangerLab's in-tree CPU scout and follow-up stereo DSP controls. [Pinned studio comparison](https://github.com/Markon101/BangerLab/blob/1bdc8f2/docs/PERFORMANCE.md) |
| GPU-001 | Public FERAL parity, timings and checkpoints. [Pinned OpenCL continuation report](https://github.com/Markon101/feral/blob/1ae3205/reports/OPENCL_TRAINING.md) |
| GPU-002 | Synth Video render source and historical parity. Original fixtures and unpublished checkout details are held by that project. [Recovered findings](graphics-and-training.md) |
| GPU-003 | TITAN Image's published Phase 3B source at `d34ba5d`, later reference-drive report and archived parity context. [Renderer VJP and CPU/GPU boundary](opencl/titan-image.md) |
| GPU-004 | TITAN Audio workspace's August 2026 archived loader diagnostic, reviewed CPU source at `4393111`, Roach predictor artifacts and resident FERAL training. The private diagnostic is represented by a technical summary. [Audio findings](opencl/audio.md) |
| SYS-001 | Targeted examination of session history, build/launcher notes, scratch ports, package environment, CPU microbenchmark sources, backup scripts and media diagnostics. [Troubleshooting notes](termux.md) |
| LLM-001 | Public orchestration docs plus recovered local placement and memory-limit observations. [Dialogue Chamber](https://github.com/Markon101/dialogue-chamber) |
| NET-001 | Historical location-bearing network experiment and entropy/verification code. [Technical summary](networking-and-entropy.md) |
| LEADS-001 | First-cycle keyword and file-metadata scan across agent archives, shared downloads and local model/project trees. The later ASR-002 and DIFF-002 records refine those findings. [Bark](speech.md) · [Diffusion](diffusion.md) |
| ASR-002 | Recovered CPU CLI timing output, local Bark GGUF header and installed Android app split. Private inputs and log contents remain with their owner. [Findings](bark3-asr.md) |
| DIFF-002 | SHA-256 verification of the Nightmare APK and a sanitized inspection of labelled app exports. Runtime settings and elapsed times were unavailable. [Findings](diffusion.md) |
| ORYON-002 | Read-only cache discovery and untimed instruction-chain correctness on the phone. [Oryon methods](oryon.md) · [Qualification inventory](../results/qualification-v0.2.json) |

The second cycle's [source registry](sources-v0.2.json) and [sanitized observations](../results/recovered-v0.2.json) provide machine-readable receipts. Version freezes and remaining gaps are recorded in [v0.2.0](releases/v0.2.0.md).

## Audit coverage

The initial inventory examined the projects tree and nested Git histories, Termux executables and sysfs/procfs interfaces, saved benchmark JSON/CSV and logs, scripts and build launchers, selected scratch and shared-storage work, shell-history term counts, agent history indexes, targeted session metadata and earlier research notes. Historical evidence was cross-checked against project files or public anchors when available. Some archived files and unindexed locations were only surveyed by bounded keyword matches and filenames. A keyword hit was treated as a lead. Private agent conversation content, credential stores, personal media and location-bearing traces were excluded from the published corpus.

## Recording a new source

Use a stable ID, a short claim and conditions, source date or commit if available, permission status, and links to applicable controls or contradictory reports. Preserve raw measurements in their owning repo or artifact store. Copy a sanitized subset only after rights and privacy review. If private source material cannot be accessed by readers, state the resulting verification limit and include a reproduction procedure.
