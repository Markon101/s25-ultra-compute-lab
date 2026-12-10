# Measuring Oryon on the Snapdragon 8 Elite

The SM-S938U exposes eight logical CPUs in two frequency policies. This turn's read-only cache inventory exposed private L1 instruction/data indexes per CPU and a unified L2 shared by CPUs 0–5 or CPUs 6–7. Its cache size and coherency-line-size fields were unavailable. Clang 21.1.8 selected `oryon-1` for `-mcpu=native` and advertised target features including NEON, BF16, dot product and I8MM. This compiler target and its feature list are compiler evidence. Runtime capability and useful instruction throughput are separate questions. [Original CPU-policy inventory](../results/sm-s938u-capabilities.json) · [Linux AArch64 hardware capabilities](https://docs.kernel.org/arch/arm64/elf_hwcaps.html)

The architecture exposes 128-bit Advanced SIMD registers, giving four FP32 or eight FP16 values in a fully packed vector. A vector multiply is one architectural instruction and four or eight lane multiplications for those forms. One FMA is two floating-point operations per lane by the lab's counting convention. A signed 8-bit dot instruction updates wider sums and has its own integer operation convention. BF16, FP16, FP16-to-FP32 widening and packed INT8 are different workloads. Use `getauxval(AT_HWCAP/AT_HWCAP2)` for runtime enablement and record the instructions the compiler actually emitted. [Arm ACLE Advanced SIMD intrinsics](https://arm-software.github.io/acle/neon_intrinsics/advsimd.html) · [Qualcomm Snapdragon 8 Elite](https://www.qualcomm.com/smartphones/products/8-series/snapdragon-8-elite-mobile-platform)

## Instruction controls

The [ARM chain example](../examples/arm_chains.c) fixes the dynamic instruction count and compares one dependent accumulator with four independent accumulators. It has AArch64 unsigned multiply, scalar FP32 multiply, NEON FP32 multiply and NEON FP16 multiply. The FP16 case checks `HWCAP_ASIMDHP` before using the instruction. Integer results are checked against modular exponentiation, and the floating-point fixture flips known signs so exact verification stays meaningful at any permitted iteration count.

```sh
make build/arm-chains
./build/arm-chains --verify
llvm-objdump -d build/arm-chains
```

The untimed verifier passed all four instruction forms on this phone. For a future timing run, `--time <mode> <1|4> <groups>` measures four explicit instructions per group plus loop/control overhead. A long chain probes dependence latency. Independent chains probe issue throughput including loop overhead and can leave resources unused. Divide nanoseconds by counted instructions and separately report work per lane. Convert to cycles only with a trustworthy cycle counter for the measured interval. A requested policy clock is not that counter. Increase unroll or independent chains on separate experimental arms, check disassembly for spills and subtract a matched loop baseline only if the result remains stable. Record CPU migration, interruption and time source separately.

Contrast compiler-generated loops at fixed optimization levels, then compare portable and `-mcpu=oryon-1` builds at the same flags. Guard any auto-vectorized path with the runtime capability test. Verify scalar, vectorized, fused and quantized controls with explicit equivalence tolerances. The prior Qwen Mimi change preserved accumulation order when it vectorized independent output channels, an example where lane placement mattered as much as SIMD width. [Qwen3-TTS SIMD investigation](hexagon/qwen3-tts.md#host-optimizations-where-htp-is-already-working)

## Working-set and contention sweep

| Experiment | Required controls |
|---|---|
| Dependent pointer chase | Sweep a logarithmic range from KiB to tens of MiB, with extra sizes near observed transitions. Use the same seeded permutation method, multiple trial orders and fixed-core eligibility. An inflection can come from cache, TLB, eviction, migration or clocks. Repeat across independent offsets or allocation seeds and report limits. |
| Sequential read/copy or stride sweep | Count payload and logical read/write traffic separately. Keep allocation, page initialization and completion checks outside the kernel timer. The native copy example reports a `memcpy` path with distinct source/destination arrays. |
| Cache sharing and core contention | Compare solo, same-policy and cross-policy workers. Control both per-worker and total footprint in separate arms. Hold total operations constant for a strong-scaling question. A larger duplicated working set measures a different task. |
| Scheduler | Pin only to currently allowed CPUs and sample the actual child. Android may move it between cgroups or change its mask. Use CPUs from each measured policy if available. A boundary sample cannot prove continuous residence. |

Use the lab's [pointer chase and copy examples](experiments.md) and [passive process observer](workstation.md). The initial 32 KiB and 32 MiB background medians cover two points. They show a large working-set effect without locating a cache boundary or determining cache capacity. Historical Qualcomm/LLVM and Snapdragon X analysis can motivate kernel shapes, but SoC and generation differences limit transfer of microarchitecture numbers. [Snapdragon X scheduling model discussion](https://chipsandcheese.com/p/qualcomms-oryon-llvm-patches) · [Initial raw trials](../results/SUMMARY.md)
