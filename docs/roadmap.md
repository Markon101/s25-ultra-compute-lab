# Research roadmap

| Priority | Experiment | Completion evidence |
|---:|---|---|
| 1 | Controlled Oryon affinity and memory sweep | Performance/Prime single-worker and alternating 1/2/4/6/8-worker arms. Pin legal masks, log worker residence, sweep 4 KiB through an out-of-cache size and repeat cold/warm. Compare randomized order and forward/reverse sweeps. |
| 2 | Sustained thermals and whole-device energy | A fixed multi-minute duty cycle with cooldown, baseline power, sampled clocks/placement, thermal state, repeated throughput windows and an external energy instrument if available. |
| 3 | QAIRT/QNN minimal graph and diffusion intake | Tiny on-device HTP graph with deterministic parity, then one supported SD component. Expand to isolated SDXL components and klein 4B only when load, memory, rights and quality gates pass. |
| 4 | Hybrid speech quality | Stable MOSS word/speaker/timing fixtures, a scored Bark3 CPU and offline-keyboard comparison, and matched Qwen/Mimi long-form tests including clean, missing and wrong cache entries. |
| 5 | Local LLM and agent contention | Same scoring prompts at several actual context depths. Compare no-MTP and MTP, one model server, matched placement and a bounded build interference arm. |
| 6 | GPU resident workload and training | Native Vulkan compute submission, event-timed comparison against OpenCL, then a matched training crop with checkpoint parity, quality scoring and per-step memory. |
| 7 | Networking and randomness | Controlled LAN bandwidth/latency study with publication-safe records. Run statistical randomness controls independently of any claim of physical entropy or cryptographic security. |

Volunteer replications across an Android build, carrier or region should begin with the unprivileged [device inventory](experiments.md). Contribute independent results with your exact tested scope.
