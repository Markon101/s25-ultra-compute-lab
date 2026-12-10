# Reproduce the native experiments

The first launch ran all three CPU modes and both graphics probes on a physical **SM-S938U**. Raw records in [results](../results/) retain each trial, worker entry and exit CPUs, the requested mask, sampled process placement and readable telemetry. The [generated table](../results/SUMMARY.md) and [CSV](../results/summary.csv) are computed directly from those records. Each historical claim elsewhere carries its own scope.

## Build and run

```sh
make
mkdir -p runs
python tools/lab.py --output runs/host.json detect --graphics
python tools/lab.py --output runs/copy.json bench copy --kib 32768 --iterations 96
python tools/lab.py --output runs/chase.json bench chase --kib 32 --iterations 8000000
python tools/lab.py --output runs/compute.json bench compute --iterations 160000000
python tools/report.py runs/copy.json runs/chase.json runs/compute.json
make test
```

Install `vulkan-headers` if the optional system-loader example cannot find `vulkan/vulkan.h`. Install accessible Termux packages providing `vulkaninfo` and `clinfo` to reproduce the other loader probes. The tests discover their presence and report the outcome.

```sh
make build/vulkan-device
./build/vulkan-device /system/lib64/libvulkan.so
python tools/lab.py --output runs/gpu.json detect --graphics --vendor-opencl
```

| Mode | Timer and work unit | Interpretation |
|---|---|---|
| `copy` | Workers first-touch and warm distinct source and destination buffers. Timed interval starts at earliest worker start and ends at latest worker finish. Work is payload bytes. | A bounded libc memcpy workload. Buffer size is **per array per worker**. A 32 MiB one-worker copy allocates 64 MiB total. |
| `chase` | Single randomized cycle of 32-bit indices, one dependent load per iteration. Timing excludes construction. | Effective ns/dependent load including address generation and loop overhead. Use a logarithmic working-set sweep and a fixed affinity for cache exploration. |
| `compute` | Fixed dependent unsigned-integer recurrence per worker. Timing excludes process start and thread creation. | Aggregate Miter/s for this scalar loop. The fixed total-work arm splits iterations across workers. |
| `detect` | CPU policy and readable sensor inventory, optional Vulkan/OpenCL enumeration, QAIRT/QNN file presence | No hardware performance estimate. The native Vulkan program enumerates physical devices. It does not submit a graphics or compute workload. |

## Recreate the first data collection

The first runs used Clang 21.1.8 with Makefile defaults, Android background placement, three trials and one-second gaps. Start in a fresh scratch directory. Select CPU IDs that the current process can use for your replication.

| Mode | Workers | KiB per worker | Iterations per worker | Requested CPUs |
|---|---:|---:|---:|---|
| copy | 1 | 32768 | 96 | 4 |
| copy | 2 | 16384 | 192 | 4–5 |
| chase | 1 | 32 | 8000000 | 4 |
| chase | 1 | 32768 | 4000000 | 4 |
| compute | 1 | 1 | 160000000 | 4 |
| compute | 2 | 1 | 80000000 | 4–5 |

For a pinned arm, pass `--workers`, `--kib`, `--iterations`, and `--cpu-list 4-5` as applicable. Record the flags with `--compiler` and `--flags`. The compiled allocation and per-call work caps plus a 12-second child deadline bound each native trial. Start with short runs and inspect headroom before extending them. Observe device temperature and stop a series early if it leaves the qualified thermal range. The wrapper logs temperatures where accessible. It does not enforce a thermal limit.

The first sample can catch the launcher before affinity is applied. The 32 KiB chase was so short that all three process samples were early. Its raw worker endpoints provide the available core evidence. Report time, early launcher measurements and worker endpoints with their own scopes. The wrapper polls roughly every 100 ms with no formal measurement-overhead calibration. `outer_wall_s` includes process/affinity setup and wrapper wait, while `elapsed_ns` times the inner barrier-released work.

The copy two-worker arm changes per-worker buffer size and transfers twice the aggregate payload. It is a comparison between two memcpy configurations. The fixed-total-work compute comparison also cannot establish linear scaling from two adjacent background runs with scheduler and DVFS variation. For causal scaling hold the workload constant and alternate the order over independent repetitions. See [research methods](methodology.md).

With OpenCL headers and a linkable OpenCL loader installed, build the optional dispatch check using `make build/opencl-smoke`. The same `detect --graphics --vendor-opencl` invocation runs this example if the binary exists. The launch record includes exact parity for 1,024 integers on the physical Adreno. [OpenCL dispatch record](../results/sm-s938u-opencl-smoke.json)
