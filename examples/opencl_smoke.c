// SPDX-License-Identifier: MIT
#define CL_TARGET_OPENCL_VERSION 120
#include <CL/cl.h>
#include <stdio.h>
#include <stdlib.h>

static void require(cl_int code, const char *stage) {
    if (code != CL_SUCCESS) {
        fprintf(stderr, "%s: OpenCL error %d\n", stage, code);
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    static const char *source =
        "__kernel void transform(__global const uint *in, __global uint *out) {"
        "size_t i = get_global_id(0); out[i] = (in[i] ^ 0x1234u) * 3u + (uint)i;"
        "}";
    enum { items = 1024 };
    cl_uint input[items], output[items];
    for (size_t i = 0; i < items; i++) input[i] = (cl_uint)i * 17u;

    cl_uint platform_count;
    require(clGetPlatformIDs(0, NULL, &platform_count), "count platforms");
    if (!platform_count) return EXIT_FAILURE;
    cl_platform_id *platforms = calloc(platform_count, sizeof(*platforms));
    if (!platforms) return EXIT_FAILURE;
    require(clGetPlatformIDs(platform_count, platforms, NULL), "list platforms");
    cl_device_id gpu = NULL;
    for (cl_uint i = 0; i < platform_count; ++i) {
        cl_int code = clGetDeviceIDs(platforms[i], CL_DEVICE_TYPE_GPU, 1, &gpu, NULL);
        if (code == CL_SUCCESS) break;
        require(code == CL_DEVICE_NOT_FOUND ? CL_SUCCESS : code, "select GPU");
    }
    free(platforms);
    if (!gpu) {
        fputs("No OpenCL GPU found\n", stderr);
        return EXIT_FAILURE;
    }

    cl_int code;
    char device[256];
    require(clGetDeviceInfo(gpu, CL_DEVICE_NAME, sizeof(device), device, NULL), "query GPU");
    cl_context ctx = clCreateContext(NULL, 1, &gpu, NULL, NULL, &code);
    require(code, "create context");
    cl_command_queue queue = clCreateCommandQueue(ctx, gpu, 0, &code);
    require(code, "create queue");
    cl_program program = clCreateProgramWithSource(ctx, 1, &source, NULL, &code);
    require(code, "create program");
    code = clBuildProgram(program, 1, &gpu, NULL, NULL, NULL);
    if (code != CL_SUCCESS) {
        char log[4096];
        if (clGetProgramBuildInfo(program, gpu, CL_PROGRAM_BUILD_LOG, sizeof(log), log, NULL) == CL_SUCCESS)
            fputs(log, stderr);
        require(code, "build program");
    }
    cl_kernel kernel = clCreateKernel(program, "transform", &code);
    require(code, "create kernel");
    cl_mem in = clCreateBuffer(ctx, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, sizeof(input), input, &code);
    require(code, "upload input");
    cl_mem out = clCreateBuffer(ctx, CL_MEM_WRITE_ONLY, sizeof(output), NULL, &code);
    require(code, "allocate output");
    require(clSetKernelArg(kernel, 0, sizeof(in), &in), "set input");
    require(clSetKernelArg(kernel, 1, sizeof(out), &out), "set output");
    const size_t work = items;
    require(clEnqueueNDRangeKernel(queue, kernel, 1, NULL, &work, NULL, 0, NULL, NULL), "dispatch");
    require(clEnqueueReadBuffer(queue, out, CL_TRUE, 0, sizeof(output), output, 0, NULL, NULL), "read output");

    int status = EXIT_SUCCESS;
    for (size_t i = 0; i < items; i++) {
        if (output[i] == (input[i] ^ 0x1234u) * 3u + (cl_uint)i) continue;
        fprintf(stderr, "CPU comparison failed at element %zu\n", i);
        status = EXIT_FAILURE;
        break;
    }
    if (status == EXIT_SUCCESS)
        printf("%s | exact unsigned CPU parity for %d elements\n", device, items);
    clReleaseMemObject(out);
    clReleaseMemObject(in);
    clReleaseKernel(kernel);
    clReleaseProgram(program);
    clReleaseCommandQueue(queue);
    clReleaseContext(ctx);
    return status;
}
