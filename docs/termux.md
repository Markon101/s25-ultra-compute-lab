# Android and Termux development

Start with a supported Termux distribution and compatible plugin signing. Use app-private storage for Git checkouts, compiled tools and package caches. Treat shared storage as an import/export boundary for data intended for other apps. Shared-storage permissions and filesystem semantics can vary across Android builds. Keep critical intermediate output in recoverable chunks, then publish a playable copy after validation. [Termux installation](https://github.com/termux/termux-app#installation) · [Termux execution environment](https://github.com/termux/termux-packages/wiki/Termux-execution-environment)

```sh
pkg update
pkg install git clang make python
# Install tools needed by the projects you actually build.
pkg install rust golang cmake ninja pkg-config ffmpeg openssh mosh
```

| Workflow | Practical check |
|---|---|
| C / C++ | Clang targets Android/Bionic. Record the compiler triple, ABI, minimum API level, libc++ and link-time dependencies. Inspect `readelf -l -d` when a binary exists but fails to start. |
| Native CMake | Use a separate build directory per configuration and know which toolchain is active. For cross-compiles from a desktop, set the Android NDK toolchain, `ANDROID_ABI=arm64-v8a` and a compatible `ANDROID_PLATFORM`. |
| Rust | Record `rustc -Vv` and use `cargo build --locked --release` where the lockfile is tracked. Treat `target-cpu=native` as a device-specific build, use a portable release baseline for comparisons, and measure codegen changes alongside numerical or byte parity. |
| Python | Confirm native extension support for Android/Bionic before assuming a Linux AArch64 wheel will load. Use Termux packages where available or build with the native toolchain in an isolated environment. Budget compile RAM and storage. |
| Go / Node | Match target ABI, linker and native dependencies. Identify which package owns each CLI before updating. Keep remote execution and experiment runtimes independently reproducible. |

[NDK ABIs](https://developer.android.com/ndk/guides/abis) · [NDK CMake guide](https://developer.android.com/ndk/guides/cmake.html) · [Termux package build guide](https://github.com/termux/termux-packages/wiki/Building-packages)

## Troubleshooting from prior runs

For a real multi-architecture build, see [Hexagon v79 with QEMU user mode](hexagon/build-on-phone.md). The phone ran the SDK's x86-64 tools during compilation, built the Android host natively, and ran the result on the integrated DSP.

- A `codex` npm reinstall succeeded while the shell still resolved the Termux package. Compare `command -v codex` and `which -a codex`, then inspect the version of each resolved binary. Use `pkg upgrade codex` for the Termux-managed binary. [Termux package recipe](https://github.com/termux/termux-packages/blob/master/packages/codex/build.sh)
- In one FFmpeg/libplacebo environment, both `ffmpeg` and `ffprobe` needed a process-local `LD_PRELOAD="$PREFIX/lib/libc++_shared.so"` after a missing `from_chars_floating_point` symbol. Start by checking versions and the loader. Keep this workaround local to the affected invocation.
- `/tmp` was unusable in one Termux executor. `mktemp -d "${TMPDIR:-$PREFIX/tmp}/lab.XXXXXX"` or a project scratch directory worked. A process-table format accepted by GNU tools was rejected by the active `ps`; `ps -ef` was usable.
- Workspace sandbox enforcement and Android permission failures can look similar. Check the actual failing layer. Preserve candidates, compare diffs and hashes, and keep privileged Android actions outside portable examples.
- An MP4 with `moov atom not found` can still be awaiting finalization. Wait for the encoder to exit and probe again before diagnosing corruption. Inspect the exit status and retain the original artifact before attempting recovery.
- In the live MOSS investigation, app subprocess timeouts left 27 orphaned battery API clients. A later SIGKILL coincided with that accumulation. Android's phantom-process policy was a hypothesis because the kill record was unavailable. Bound API calls, clean up process groups you own, and verify repeated timeout cleanup. [Original failure investigation](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/LIVE_OPTIMIZATION_PASS_2.md)

## Background workloads and remote development

Android can adjust child cgroups when Termux loses foreground, and process survival depends on firmware and service state. `tmux` protects an interactive terminal from a dropped connection. Use checkpoints and resumable units to recover work after the app or OS terminates a process. A wake lock can keep the device awake, but process policy still applies. Track PIDs you own, avoid indiscriminate process termination and reuse an already approved local model service when the project provides one. [Termux process behavior](https://github.com/termux/termux-packages/wiki/Termux-execution-environment)

Use SSH for transfers, forwarding or a remote build. Use Mosh for roaming interactive terminals when both ends support it and the network permits the session's UDP port; the initial handshake uses SSH. This device had both clients available; public remote infrastructure and session transcripts are outside the evidence corpus. A simple split is Termux editing and device validation, a desktop for SDK cross-compilation, and a GPU worker for the experiments that need it. Transfer pinned commits, artifact hashes, sanitized logs and checkpoint receipts across hosts. [Mosh protocol and requirements](https://mosh.org/)
