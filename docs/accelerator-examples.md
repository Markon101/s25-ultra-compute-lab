# Standalone accelerator correctness and future timing

The new compute examples each submit a bounded workload and compare the returned values with a CPU reference. They keep application setup outside any future device-event timer. This cycle compiled the Vulkan and OpenCL programs and validated SPIR-V. It also linked the HTP example against the local v79 ggml build. An untimed local llvmpipe Vulkan submit produced exact CPU parity. The new physical accelerator dispatches remain deferred. [Compatibility and validation matrix](compatibility.md)

## Vulkan compute and OpenCL matrix

Both examples use 17×17 FP32 matrix multiplication with exactly representable signed integer-valued inputs. The fixture avoids FMA-rounding disagreements for these operands and exercises GPU workgroup tails. Vulkan builds a Vulkan 1.0 compute shader, explicitly selects a GPU compute queue, uses an eligible host-visible/coherent storage buffer, submits once and waits on a bounded fence after a shader-to-host barrier. OpenCL selects a GPU and compiles a CL1.2 kernel, then reads the result after a blocking queue operation. A `--cpu-control` argument explicitly selects a software/CPU device for portable checks in either program.

```sh
pkg install vulkan-headers glslc spirv-tools opencl-headers ocl-icd
make build/matmul.spv build/vulkan-compute build/opencl-matmul
spirv-val --target-env vulkan1.0 build/matmul.spv
./build/vulkan-compute /system/lib64/libvulkan.so build/matmul.spv

LD_LIBRARY_PATH="/vendor/lib64:/vendor/lib64/egl:/system/lib64:$PREFIX/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
LD_PRELOAD="/system/lib64/libc++.so${LD_PRELOAD:+:$LD_PRELOAD}" \
  ./build/opencl-matmul
```

These commands reproduce the workflow when ready to run the accelerator. The process-local vendor environment matches the lab's previously verified loader route on SM-S938U. Firmware and available shader tools vary by installation. Both examples print the device identity with the parity outcome. [Vulkan synchronization rules](https://docs.vulkan.org/guide/latest/synchronization_examples.html) · [Termux OpenCL loader notes](opencl/termux-adreno.md)

## Hexagon minimal Q8 matvec via ggml

Build with a [matched v79 runtime snapshot](hexagon/build-on-phone.md#reuse-that-runtime-for-moss). The executable loads that Hexagon plugin explicitly, requires HTP0 from the selected registry, and submits directly to it. It checks the canonical Q8 upload/repack roundtrip and compares a 128×128 Q8_0 weight matrix times a deterministic F32 vector with a CPU double-accumulated reference of the dequantized weights. The declared fixture gate is finite output, exact weight roundtrip and NRMSE at most 0.02. Inputs are synthetic and the program needs no model, SDK redistributables or QNN context file.

```sh
runtime=/path/to/matched/runtime-snapshot
make build/htp-matvec HTP_RUNTIME="$runtime"
env -u LD_PRELOAD LD_LIBRARY_PATH="$runtime/lib:/system/lib64:/vendor/lib64" \
  ADSP_LIBRARY_PATH="$runtime/lib" GGML_HEXAGON_HOSTBUF=0 \
  ./build/htp-matvec "$runtime/lib/libggml-hexagon.so"
```

For a source build where headers and libraries have different parents, set `HTP_RUNTIME` to the directory holding `include` and override `HTP_LIB_DIR` at build time. This is the ggml/FastRPC arithmetic path. A QNN/QAIRT graph validation remains a separate interface and experiment. [Pinned historical HTP matmul controls](https://github.com/Markon101/qwen3-tts.cpp/blob/941d301/tools/npu/test-matmul.cpp)

## Submission overhead protocol

Once timing is approved, establish a warm reuse baseline with a prebuilt shader/graph, allocated buffers and valid output. Compare an empty/no-op submission, minimal output-producing dispatch, and the same work batched. Measure host submit-only, host completion and device event timestamps as separate scopes where supported. Vulkan needs a queue family supporting timestamps and its `timestampValidBits`/period. OpenCL needs a profiled command queue. HTP needs a verified FastRPC/ggml diagnostic mode, and instrumentation can perturb the dispatch timeline. Use the [roofline method](roofline.md) and [v2 contract](comparison.md) for accounting and A/B comparisons.
