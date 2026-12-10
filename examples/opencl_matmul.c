// SPDX-License-Identifier: MIT
#define CL_TARGET_OPENCL_VERSION 120
#include <CL/cl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "matmul_fixture.h"

static void check(cl_int status, const char *stage) {
    if (status != CL_SUCCESS) {
        fprintf(stderr, "%s: OpenCL error %d\n", stage, status);
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char **argv) {
    cl_device_type kind = CL_DEVICE_TYPE_GPU;
    if (argc == 2 && strcmp(argv[1], "--cpu-control") == 0) kind = CL_DEVICE_TYPE_CPU;
    else if (argc != 1) {
        fputs("usage: opencl-matmul [--cpu-control]\n", stderr);
        return EXIT_FAILURE;
    }

    static const char *source =
        "__kernel void matmul(__global float *v, uint n) {"
        "  size_t x = get_global_id(0), y = get_global_id(1);"
        "  if (x >= n || y >= n) return;"
        "  size_t area = (size_t)n*n; float sum = 0.0f;"
        "  for (uint k = 0; k < n; k++) sum += v[y*n+k]*v[area+k*n+x];"
        "  v[2*area+y*n+x] = sum;"
        "}";
    cl_uint count = 0;
    check(clGetPlatformIDs(0, NULL, &count), "count platforms");
    if (!count) return EXIT_FAILURE;
    cl_platform_id *platforms = calloc(count, sizeof(*platforms));
    if (!platforms) return EXIT_FAILURE;
    check(clGetPlatformIDs(count, platforms, NULL), "list platforms");
    cl_device_id device = NULL;
    for (cl_uint i = 0; i < count; ++i) {
        cl_int code = clGetDeviceIDs(platforms[i], kind, 1, &device, NULL);
        if (code == CL_SUCCESS) break;
        if (code != CL_DEVICE_NOT_FOUND) check(code, "select device");
    }
    free(platforms);
    if (!device) {
        fputs("Requested OpenCL device unavailable\n", stderr);
        return EXIT_FAILURE;
    }

    char name[256];
    check(clGetDeviceInfo(device, CL_DEVICE_NAME, sizeof(name), name, NULL), "device name");
    cl_int status;
    cl_context context = clCreateContext(NULL, 1, &device, NULL, NULL, &status);
    check(status, "create context");
    cl_command_queue queue = clCreateCommandQueue(context, device, 0, &status);
    check(status, "create queue");
    cl_program program = clCreateProgramWithSource(context, 1, &source, NULL, &status);
    check(status, "create program");
    status = clBuildProgram(program, 1, &device, "-cl-std=CL1.2", NULL, NULL);
    if (status != CL_SUCCESS) {
        char log[4096];
        if (clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, sizeof(log), log, NULL) == CL_SUCCESS)
            fputs(log, stderr);
        check(status, "build program");
    }
    cl_kernel kernel = clCreateKernel(program, "matmul", &status);
    check(status, "create kernel");

    float values[3 * MATRIX_COUNT] = {0};
    matrix_inputs(values, values + MATRIX_COUNT);
    cl_mem buffer = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR,
                                   sizeof(values), values, &status);
    check(status, "create and upload buffer");
    const cl_uint side = MATRIX_N;
    const size_t work[] = {MATRIX_N, MATRIX_N};
    check(clSetKernelArg(kernel, 0, sizeof(buffer), &buffer), "set buffer");
    check(clSetKernelArg(kernel, 1, sizeof(side), &side), "set dimensions");
    check(clEnqueueNDRangeKernel(queue, kernel, 2, NULL, work, NULL, 0, NULL, NULL), "dispatch matmul");
    check(clEnqueueReadBuffer(queue, buffer, CL_TRUE, 2 * MATRIX_COUNT * sizeof(float),
                              MATRIX_COUNT * sizeof(float), values + 2 * MATRIX_COUNT,
                              0, NULL, NULL), "read output");

    const int passed = matrix_matches(values, values + MATRIX_COUNT, values + 2 * MATRIX_COUNT);
    printf("%s | %dx%d FP32 | CPU parity %s\n", name, MATRIX_N, MATRIX_N, passed ? "exact" : "failed");
    clReleaseMemObject(buffer);
    clReleaseKernel(kernel);
    clReleaseProgram(program);
    clReleaseCommandQueue(queue);
    clReleaseContext(context);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
