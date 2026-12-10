# Cross-platform measurements and the Pascal companion

The common measurement format is [benchmark-v2.schema.json](../schemas/benchmark-v2.schema.json). The initial repository's [v1 schema](../schemas/benchmark-v1.schema.json) remains the format for its original native records. The future `pascal-compute-lab` can use v2 and link the same workload revision and fixture digest. Adopt v2 for future matched runs even if an older file has enough information to explain a historical result.

## Declare what each comparison holds fixed

| Field | What it protects |
|---|---|
| Platform and backend | Record chip/board/device ID, operating system, driver, compiler, backend revision, flags and physical versus software execution. Hardware IDs and API may differ between arms. |
| Workload revision and controls | Shape, fixture hash, seed, algorithm and declared parity gate. FMA/contraction rules and boundary validation belong in the workload definition. Record failures instead of silently changing the fixture. |
| Precision | Input, weights, accumulation, output and storage. Weight-only Q4_0 with FP16 or quantized activations differs from dense FP16 or INT8 arithmetic. |
| Work accounting | Set explicit operation and byte boundaries. Specify what the formula counts and whether data are payload, logical, API transfers or measured DRAM. Use `none` with zero when the corresponding metric is inapplicable. |
| Timing | Device event, submission wall, transfer event/wall, preprocess wall, cold process wall, request wall and file read wall have named scopes. Include the phases, clock and warmup count. |
| Physical conditions and evidence | Report placement, cooling, power state, concurrency, ambient and data source. Unknown inputs use null where the schema allows. Measurements remain scoped to those conditions. |

The comparison tool refuses mismatches of workload, timed scope, phases, warmup count, operation/byte accounting, execution class and evidence class. Its per-record output includes the clock, valid/rejected trials, ranges and conditions for human review. A passed contract says the records use shared definitions. It cannot establish matched thermal state, equivalent driver scheduling or identical measurement overhead.

```sh
python tools/compare.py runs/adreno-f32.json runs/pascal-f32.json
python tools/compare.py --format csv runs/adreno-f32.json runs/pascal-f32.json
```

For Pascal, record the exact board and compute capability rather than relying on the family name. NVIDIA distinguishes GP100 and GP104's memory systems and half-precision throughput. Tests crossing Android shared DDR and a discrete GPU should distinguish CUDA device DRAM events, PCIe transfer, and complete request wall. NVIDIA peak arithmetic figures and Qualcomm product peaks belong in manufacturer-specification tables. [NVIDIA Pascal tuning guide](https://docs.nvidia.com/cuda/pascal-tuning-guide/) · [Lab roofline](roofline.md)

The first common workloads can be single-dispatch matrix correctness, matched FP32 GEMM shapes, and a vector copy with explicitly logical traffic. Qualify actual execution and operation precision before collecting rates. Target an adequate batch size, provide cold and warm scopes separately, and preserve device-specific placement evidence even when a portable workload revision is shared. Portable runner software controls establish reproducibility of the fixture and comparator. They cannot substitute for phone or discrete-GPU results.
