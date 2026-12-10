# Compatibility and validation matrix

| Component | SM-S938U / Snapdragon 8 Elite | Portable checks or dependency |
|---|---|---|
| Original C microbench and Python 3.11+ tools | Prior physical tests and background trial records at v0.1.0 | Linux Clang builds and Python standard-library report validation |
| AArch64 instruction chains | Clang 21.1.8 built and passed untimed checks for integer, FP32, NEON FP32 and NEON FP16 | Linux ARM64 CI compiles/runs the same untimed check. FP16 uses the kernel capability bit. |
| Synthetic read and mmap parity | Exact SHA-256 match for 1 MiB in Termux app storage | Standard-library Python also runs on Linux. File performance remains outside the check. |
| Vulkan enumerator | Prior physical Adreno enumeration via Android system loader | Vulkan headers and dlopen-capable platform |
| Vulkan FP32 matrix | C compilation, SPIR-V validation and local llvmpipe FP32 CPU-control parity passed. Physical Adreno dispatch for this example is pending. | Mesa lavapipe software device through explicit CPU-control mode in CI |
| OpenCL integer smoke | Prior vendor-route Adreno dispatch, exact CPU agreement for 1,024 integers | OpenCL 1.2 and working ICD |
| OpenCL FP32 matrix | C compilation completed. New handset dispatch pending. | PoCL CPU device through explicit CPU-control mode in CI |
| Hexagon Q8 matvec | Compiled/linked against matching ggml v79 libraries. New handset dispatch pending. | Proprietary SDK/build and FastRPC runtime are device dependencies, held outside CI and lab Git |
| Cross-platform comparison and observer | Static report controls and synthetic parser tests | Python test suite; Linux procfs required for live observation |

A hosted software backend passes the algorithm/control path independent of physical driver support. Every future device result should preserve its firmware, backend and scope in the [comparison contract](comparison.md). See the [untimed record](../results/qualification-v0.2.json) and the [research snapshots](releases/) for the code/research versions.

At implementation commit `f9fc46e`, hosted ARM64 passed all four untimed instruction cases. Hosted Linux x64 passed schema checks and exact 17×17 FP32 parity on Mesa lavapipe and PoCL CPU device routes. [Portable CI receipt](https://github.com/Markon101/s25-ultra-compute-lab/actions/runs/48650613578)
