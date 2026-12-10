CC = clang
CFLAGS = -O3 -std=c11 -Wall -Wextra -Werror

.PHONY: all test
all: build/microbench

build/microbench: examples/microbench.c
	mkdir -p build
	$(CC) $(CFLAGS) -pthread $< -o $@

test: build/microbench
	python -m unittest discover -s tests
	python tools/validate.py

build/vulkan-device: examples/vulkan_device.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -ldl -o $@

build/opencl-smoke: examples/opencl_smoke.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -lOpenCL -o $@

GLSLC = glslc

build/matmul.spv: examples/matmul.comp
	mkdir -p build
	$(GLSLC) --target-env=vulkan1.0 $< -o $@

build/vulkan-compute: examples/vulkan_compute.c examples/matmul_fixture.h
	mkdir -p build
	$(CC) $(CFLAGS) $< -ldl -o $@

build/opencl-matmul: examples/opencl_matmul.c examples/matmul_fixture.h
	mkdir -p build
	$(CC) $(CFLAGS) $< -lOpenCL -o $@

# Supply matching ggml headers and host libraries from the v79 build/snapshot.
# Override HTP_LIB_DIR if the build uses a separate src directory.
HTP_LIB_DIR = $(HTP_RUNTIME)/lib
build/htp-matvec: examples/htp_matvec.c
	test -n "$(HTP_RUNTIME)"
	mkdir -p build
	$(CC) $(CFLAGS) -I"$(HTP_RUNTIME)/include" $< -L"$(HTP_LIB_DIR)" -lggml -lggml-base -lm -o $@

build/arm-chains: examples/arm_chains.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@

.PHONY: check
check:
	python -m unittest discover -s tests -p test_research.py
	python tools/validate.py
	python examples/mmap_check.py
