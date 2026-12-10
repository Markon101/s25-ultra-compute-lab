# Build Hexagon v79 on the phone with QEMU user mode

The S25 Ultra hosted the entire build. QEMU translated the **x86-64 Linux SDK programs** that generate the RPC interface and compile/link Hexagon code. Native Termux Clang compiled the **AArch64 Android** host code. At runtime the Android application opened the handset's FastRPC client and the actual **Hexagon v79** executed the DSP library. An x86 workstation, bootable guest image and emulator session were unnecessary. The preparation below is reconstructed from the pinned Qwen3-TTS source and its bring-up history. [Original v79 experiment](https://github.com/Markon101/qwen3-tts.cpp/blob/bd227b2/docs/NPU_V79.md) · [QEMU Linux user mode](https://www.qemu.org/docs/master/user/main.html)

## Three architectures meet in this build

| Component | Tool architecture | Output or execution target |
|---|---|---|
| Termux CMake, Ninja, Clang and Python | AArch64 Android | AArch64 Android CLI and ggml host libraries, including `libggml-hexagon.so` |
| Qualcomm `qaic`, `hexagon-clang` / `hexagon-clang++` and associated tools such as `hexagon-ar`, `hexagon-link` and `ld.qcld` | x86-64 Linux under native Termux `qemu-x86_64` | QAIC emits C and headers. Its host stub is compiled for Android and its DSP skeleton is compiled for Hexagon along with the operation kernels. |
| `libggml-htp-v79.so` | Loaded through the Android FastRPC runtime | ELF32 Hexagon with v79 architecture flags, executing on the CDSP |
| `/vendor/lib64/libcdsprpc.so` | AArch64 Android vendor library | On-device RPC, shared memory and queue setup. This comes from the installed phone firmware. |

The v79 setup adapted the process from an S24 Ultra implementation targeting v75. The Qwen fork records upstream attribution. On the S25, direct opens of CDSP device nodes returned `EACCES` and the tested NNAPI enumeration reported a CPU reference device. The working ggml backend used Android's exported `sphal` linker namespace to open the vendor FastRPC client. Its capability probe reported arch `0x8c79`, unsigned PD support, six HVX128 units and one 8 MiB VTCM page. Source-built arithmetic and fixed-input model checks established DSP execution after the probe. [Prior Termux/v75 work](https://github.com/Ishabdullah/OpenCL-S24-Ultra/blob/main/docs/NPU_INSTALL.md) · [v79 runtime evidence](https://github.com/Markon101/qwen3-tts.cpp/blob/bd227b2/docs/performance/npu-v79/REPORT.md) · [FastRPC loader source](https://github.com/Markon101/ggml/blob/717597a2aa208a78b773a146544f4d28825ff08b/src/ggml-hexagon/htp-drv.cpp)

## What preparation put under the checkout

1. `tools/npu/prepare-runtime.py` obtains the pinned Termux **AArch64** QEMU user-mode package and the local libdw/libelf/argp dependencies. It verifies size and SHA-256, then uses `dpkg-deb --extract` into `.cache/npu/android-runtime`. QEMU itself still needs its Termux-side dynamic dependencies. The package extraction keeps the system package database out of the workflow.
2. `tools/npu/prepare-toolchain.py` verifies and extracts **Hexagon SDK 6.6.0.0 / Tools 19.0.07**, with a pinned archive and an extraction stamp. The pinned archive is 694,150,896 bytes and the old extraction reported about 3.2 GiB unpacked. The script requires at least 5 GiB free at extraction time. It accepts an already obtained matching archive via `--sdk-archive`. Consult the SDK's applicable terms before obtaining or redistributing anything.
3. The same script creates `.cache/npu/toolchain/x86-root` from a small set of verified **amd64 Debian runtime packages**, including the glibc loader, libatomic, libgcc and libstdc++. It recreates the merged-`/usr` aliases needed for loader lookup and restores verified runtime package files on repeat runs. This root is a library prefix for QEMU's `-L` argument.
4. The tool wrappers run the selected x86 program with `qemu-x86_64 -L <x86-root>`. The Android-side loader gets the private QEMU library directory. QEMU strips guest `LD_LIBRARY_PATH` and `LD_PRELOAD` so the SDK program uses the amd64 dependencies. QAIC receives absolute paths for existing positional IDL files. The Clang wrapper adds its `-B` tool prefix, reads the SDK driver's `-###` command plan and wraps SDK subprocesses in QEMU too. This covers compiler jobs that delegate to another x86 ELF.

[Toolchain pins](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu/toolchain-pins.json) · [Native QEMU preparation](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu/prepare-runtime.py) · [SDK and amd64 runtime preparation](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu/prepare-toolchain.py) · [QEMU tool wrapper](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu/sdk-tool.py)

## Reproduce the recorded build

Use a fresh Termux checkout in app-private storage. The original bring-up requires native Git, Clang, CMake, Ninja, Python, curl and dpkg tools, plus OpenCL headers/loader and the Termux QEMU dynamic dependencies described in the pinned guide. The commands here reproduce the **build steps** for the NPU-Max revision later consumed by MOSS. The historical pins govern the exact build. Archive or package availability can change.

```sh
git clone https://github.com/Markon101/qwen3-tts.cpp.git
cd qwen3-tts.cpp
git checkout --detach 941d301
git submodule update --init --recursive
python tools/npu/prepare-runtime.py .
python tools/npu/prepare-toolchain.py .
sh tools/npu-max/build.sh
```

The build passes the SDK, v79 and `android_aarch64` component selection into CMake, enables ggml Hexagon, OpenCL and `GGML_HEXAGON_USE_SPHAL`, and chooses wrappers through `GGML_HEXAGON_QAIC_DIR` and `GGML_HEXAGON_EMULATION_DIR`. Ninja builds `htp-v79` first with one outer job, then native `ggml`, then Qwen3-TTS against the matching ggml build. The original `tools/npu/build-host-dsp.sh` uses `.cache/npu/build` and `.cache/npu/app-build`. NPU-Max writes `.cache/npu-max/build` and `.cache/npu-max/app-build` and uses the prepared toolchain from the original cache. [Original build entry point](https://github.com/Markon101/qwen3-tts.cpp/blob/2e6486d/tools/npu/build-host-dsp.sh) · [NPU-Max build entry point](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu-max/build.sh)

### QAIC's intermittent stall

Serializing the DSP and host targets avoids running their QAIC generators together. The SDK generator also intermittently stalled while preprocessing the unchanged IDL even with an explicit native preprocessor. The published audit leaves the root cause open. A fresh minimal generation produced stub and skeleton C byte-identical to the baseline, with a header difference confined to SDK comments. The later NPU-Max wrapper could import the already generated `htp_iface.h`, `htp_iface_stub.c` and `htp_iface_skel.c` from the local bring-up build and reuse them privately. It checks the genuine QAIC hash, generated-file hashes, and the dependency closure and resolution of `htp_iface.idl`, `AEEStdDef.idl` and `remote.idl`. Include shadowing or changed identities invalidate reuse. Fresh builds with no local generated files call genuine QAIC. `QWEN_NPU_MAX_QAIC_CACHE=0` explicitly selects regeneration. The DSP arithmetic still builds from source when the generated interface is reused. [QAIC cache audit](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/docs/NPU_MAX_BACKEND_AUDIT.md#reproducible-build-workaround-private-qaic-output-cache) · [Cache preparation source](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu-max/prepare-qaic.py)

## Reuse that runtime for MOSS

The historical MOSS runtime came from **Qwen3-TTS `941d301` and ggml `717597a2aa208a78b773a146544f4d28825ff08b`**. MOSS's snapshot validates the v79/`sphal` CMake settings and clean ggml source, copies matching public headers and host libraries, preserves versioned library symlinks and includes the v79 DSP skeleton. It writes a per-file SHA-256 manifest and publishes the staged directory atomically. It refuses an existing snapshot target. The native MOSS executable links the snapshot via `MT_GGML_RUNTIME_DIR`. Once a matching build exists, the MOSS build needs only this handoff and its native toolchain.

```sh
git clone --branch termux-htp https://github.com/Markon101/moss-transcribe.cpp.git
cd moss-transcribe.cpp
git checkout --detach 2e0909a
QWEN_TREE=/path/to/the/built/qwen3-tts.cpp
python tools/termux/snapshot.py "$QWEN_TREE"
cmake -S . -B build -G Ninja \
  -DMT_GGML_RUNTIME_DIR="$PWD/.cache/npu-runtime" -DMT_BUILD_TESTS=ON
cmake --build build --parallel 1
```

The snapshot accepts `--build` and `--output` for alternate paths. Record the Qwen source head, ggml head and manifest hashes. A configure-time build stamp can precede the source revision, so retain the actual artifact digests. At runtime, the launchers point Android library search to the project and the vendor libraries, and `ADSP_LIBRARY_PATH` points to the DSP skeleton directory. Keep the local SDK, generated sources, model files and binary runtime in their authorized workspaces. [MOSS Termux build guide](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/docs/TERMUX_HTP.md#build) · [Snapshot implementation](https://github.com/Markon101/moss-transcribe.cpp/blob/2e0909a/tools/termux/snapshot.py) · [Native environment reference](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu/native-env.sh)

| Symptom | Where to look first |
|---|---|
| Exec-format error or missing x86 ELF interpreter | Wrapper route, the QEMU user-mode binary and the pinned amd64 loader under its `-L` prefix |
| Native QEMU fails to start or loses a shared library | Termux-side dependencies and private native runtime, independently of the amd64 prefix |
| QAIC hangs during CMake build | Serial target order and provenance of any local generated-interface cache |
| DSP library cannot open | The v79 ELF, its paired host libraries and the process's `ADSP_LIBRARY_PATH` and vendor namespace route |
| HTP opens but the intended quantized nodes still execute on CPU | Placement trace, backend buffer/repacking choice, exact tensor dimensions, strides and kernel support |
| MOSS loader rejects a MOSS-labelled checkpoint | GGUF architecture, metadata, tensors, tokenizer and exact checkpoint hash. [MOSS optimization details](moss.md) |
