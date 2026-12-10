# Measuring the phone as an agentic workstation

The existing Termux deployment, Dialogue Chamber local inference pilots, builds and capture runs demonstrate useful workstation functions. They also expose three common confounders. Terminal foreground state and child cpusets can differ, RAM pressure can become the limiting condition before model compute, and Android can terminate background work independently of the agent's own timeout. [Termux process policy](https://github.com/termux/termux-packages/wiki/Termux-execution-environment) · [Earlier agent and local-model evidence](agents-and-llms.md)

- The historical Gemma HTP0 16K allocation attempt stopped under the available-memory guard after three turns despite short actual prompts. Measure prompt tokens and cache growth, not just requested allocation. A bounded local service can be shared by multiple approved clients without loading multiple copies of the weights. [Dialogue Chamber](https://github.com/Markon101/dialogue-chamber#experimental-gemma-4-e4b-with-mtp-on-htp0)
- A live MOSS SIGKILL coincided with orphaned battery telemetry clients. The kill cause was not recoverable. Count subprocess exit reasons, timeouts, checkpoint records and competing work before attributing an interruption to thermals, an OS limit or available memory. [MOSS reliability investigation](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/LIVE_OPTIMIZATION_PASS_2.md)
- Short historical recording survived a tested screen-lock transition. It provides a useful state-transition case, while long unattended use needs a longer recording and process-survival trace under explicitly approved conditions. [MOSS live handset controls](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/LIVE_MICROPHONE.md)

## Observe existing work

```sh
python tools/lab.py --output runs/process.json observe "$OWNED_PROCESS_PID" --samples 15 --interval 2
```

The observer reads CPU ticks, RSS, the last sampled CPU, allowed masks, recognized CPU cgroup names, readable requested clocks, selected temperatures and available host memory. It has a bounded window, checks process start ticks for PID reuse and omits the PID, command line, and raw cgroup paths from output. Last CPU is a sample, while user plus system tick deltas measure process CPU time at the reported tick resolution. The observer makes no changes to the sampled process and cannot identify a kill reason.

## Workload matrix for a later controlled run

| Arm | Hold fixed | Inspect |
|---|---|---|
| One cloud-backed agent, then two | Same repository snapshot, prompt rubric, cloud configuration, allowed test commands and request cap | Time-to-first-response, useful task completion, local subprocess counts, network waits and exit reasons |
| Native clean and incremental compile | Same source/toolchain, output target, package cache policy and bounded job count | Build wall, first changed target, CPU activity, available memory, I/O and peak observed temperature |
| A single approved local inference service | Pin model, KV/slots, actual prompt and output lengths and quality gate | Cold init, prefill, decode, memory floors, response errors, observable backend |
| One agent plus build, then one agent plus local inference | Run both alone first and change only one companion workload | Latency tails and task completion alongside each process's resource trace |
| Screen on, app switch, and lock | Use a repeatable owned task with checkpoint and same network profile | Survival, scheduler transitions, time-to-resume and correctness of restored work |

When readable, Linux pressure stall information shows aggregate contention for CPU, memory and I/O. Use Simpleperf for permitted CPU counters and native call stacks, and Perfetto for selected scheduling, frequency and Android trace events. Compare instrumented and uninstrumented runs before interpreting latency, and keep trace data with process names or user activity private. Under background placement record the observed state. Sustained foreground performance requires its own confirmed run. [Linux PSI guide](https://docs.kernel.org/accounting/psi.html) · [Simpleperf](https://android.googlesource.com/platform/system/extras/+/master/simpleperf/doc/README.md) · [Perfetto](https://perfetto.dev/docs/)
