# FAQ and glossary

## Frequently asked questions

**Does this need root?** The included examples ran under native Termux without root. Privileged counters, kernel modifications and system-wide policy changes are outside the included examples.

**Why are CPUs 6 and 7 missing from my affinity mask?** Android's allowed cpuset may exclude those cores while they remain online. Check the child during the workload. See [hardware and affinity](hardware.md).

**Why does Vulkan report a CPU?** You may have selected the Termux Mesa loader and its llvmpipe backend. Verify the application-selected physical device. The [native loader comparison](accelerators.md) shows how to enumerate the Android system loader.

**Can the NPU run any GGUF or QNN context?** Model architecture, tensor schema, tokenizer, quantized layout and ops must match the runtime. QNN contexts also need compatible SDK/runtime, device and graph target requirements. See [accelerator paths](accelerators.md).

**Is the benchmark a battery-life or sustained speed rating?** The first native data contains three short repetitions per case. See [the run protocol](experiments.md) and the planned [sustained controls](roadmap.md).

**Where are the models and benchmark prompts?** The project links to public model sources and original examples. Historical source materials with privacy or redistribution constraints stay with their owners. See [provenance](provenance.md).

## Terms

| Term | Meaning |
|---|---|
| AAudio | Android native low-latency audio API |
| Adreno | Qualcomm GPU family. Adreno 830 is the device enumerated here. |
| Bionic | Android's C library and dynamic linker environment |
| cpuset / affinity | Kernel CPU eligibility from process grouping and per-thread constraints |
| DSP | Digital signal processor |
| FastRPC | Host/DSP remote call interface used by the ggml Hexagon path |
| GGUF | Model container format carrying metadata, tokenizer and tensors |
| HMX / HVX | Hexagon matrix and vector execution facilities |
| HTP | Hexagon Tensor Processor |
| KV cache | Stored attention key/value tensors, often a significant context-memory cost |
| MTP | Multi-token prediction used for speculative decoding |
| NRMSE | Normalized root-mean-square error. Record its normalization whenever citing it. |
| Oryon | Qualcomm CPU architecture family |
| QAIRT / QNN | Qualcomm AI Runtime SDK and its AI Engine Direct graph/runtime interface and tooling |
| RTF | Wall time divided by media duration. Throughput in multiples of realtime is its reciprocal. |
| SVM | OpenCL shared virtual memory. Buffer-sharing and system-wide sharing are distinct capabilities. |
| VJP | Vector–Jacobian product, used to send a loss gradient back across a compute stage. |
