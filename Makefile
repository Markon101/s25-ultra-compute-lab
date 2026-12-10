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
