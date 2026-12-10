// SPDX-License-Identifier: MIT
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ggml.h"
#include "ggml-alloc.h"
#include "ggml-backend.h"

static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "%s\n", message);
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char **argv) {
    require(argc == 2, "usage: htp-matvec /path/to/libggml-hexagon.so");
    const char *hostbuf = getenv("GGML_HEXAGON_HOSTBUF");
    require(hostbuf && strcmp(hostbuf, "0") == 0, "Set GGML_HEXAGON_HOSTBUF=0 for Q8 repacking");
    ggml_backend_reg_t registry = ggml_backend_load(argv[1]);
    require(registry != NULL, "Cannot load the explicit Hexagon backend library");
    ggml_backend_dev_t device = ggml_backend_dev_by_name("HTP0");
    require(device && ggml_backend_dev_backend_reg(device) == registry, "HTP0 unavailable on this backend");
    ggml_backend_t backend = ggml_backend_dev_init(device, NULL);
    require(backend != NULL, "Cannot initialize HTP0");

    enum { width = 128, rows = 128 };
    const struct ggml_init_params metadata = {.mem_size = 1024 * 1024, .no_alloc = true};
    struct ggml_context *weight_ctx = ggml_init(metadata);
    struct ggml_context *graph_ctx = ggml_init(metadata);
    require(weight_ctx && graph_ctx, "Cannot allocate graph metadata");
    struct ggml_tensor *weights = ggml_new_tensor_2d(weight_ctx, GGML_TYPE_Q8_0, width, rows);
    struct ggml_tensor *input = ggml_new_tensor_2d(graph_ctx, GGML_TYPE_F32, width, 1);
    struct ggml_tensor *output = ggml_mul_mat(graph_ctx, weights, input);
    require(ggml_backend_dev_supports_op(device, output), "HTP0 declined this Q8 matrix shape");
    struct ggml_cgraph *graph = ggml_new_graph(graph_ctx);
    ggml_build_forward_expand(graph, output);
    ggml_backend_buffer_t weight_buffer = ggml_backend_alloc_ctx_tensors(weight_ctx, backend);
    ggml_backend_buffer_t graph_buffer = ggml_backend_alloc_ctx_tensors(graph_ctx, backend);
    require(weight_buffer && graph_buffer, "Cannot allocate HTP buffers");
    ggml_backend_buffer_set_usage(weight_buffer, GGML_BACKEND_BUFFER_USAGE_WEIGHTS);
    require(ggml_backend_dev_supports_op(device, output), "HTP0 declined the allocated graph");

    // Use signed power-of-two inputs and a nonconstant weight pattern.
    float canonical_values[rows * width], dequantized[rows * width], vector[width], result[rows];
    for (size_t i = 0; i < rows * width; ++i)
        canonical_values[i] = (float)((int)((i * 13 + (i / width) * 3) % 29) - 14) / 16.0f;
    for (size_t i = 0; i < width; ++i) vector[i] = i % 3 == 0 ? -0.5f : 0.5f;
    const size_t bytes = ggml_nbytes(weights);
    void *canonical = malloc(bytes), *roundtrip = malloc(bytes);
    require(canonical && roundtrip, "Cannot allocate host Q8 buffers");
    require(ggml_quantize_chunk(GGML_TYPE_Q8_0, canonical_values, canonical, 0, rows, width, NULL) == bytes,
            "Q8_0 conversion returned the wrong byte count");
    ggml_get_type_traits(GGML_TYPE_Q8_0)->to_float(canonical, dequantized, rows * width);
    ggml_backend_tensor_set(weights, canonical, 0, bytes);
    ggml_backend_tensor_get(weights, roundtrip, 0, bytes);
    require(memcmp(canonical, roundtrip, bytes) == 0, "Q8 upload/repack roundtrip mismatch");
    ggml_backend_tensor_set(input, vector, 0, sizeof(vector));
    require(ggml_backend_graph_compute(backend, graph) == GGML_STATUS_SUCCESS, "HTP graph execution failed");
    ggml_backend_synchronize(backend);
    ggml_backend_tensor_get(output, result, 0, sizeof(result));

    double error2 = 0, reference2 = 0;
    for (size_t row = 0; row < rows; ++row) {
        double reference = 0;
        for (size_t col = 0; col < width; ++col)
            reference += (double)dequantized[row * width + col] * vector[col];
        require(isfinite(result[row]), "HTP returned non-finite values");
        const double error = result[row] - reference;
        error2 += error * error;
        reference2 += reference * reference;
    }
    require(reference2 > 0, "Invalid zero-norm CPU control");
    const double nrmse = sqrt(error2 / reference2);
    const int passed = nrmse <= 0.02;
    printf("HTP0 | Q8_0 weights / F32 input | shape %dx%d | CPU NRMSE %.7g | %s\n",
           rows, width, nrmse, passed ? "pass" : "failed");
    free(roundtrip);
    free(canonical);
    ggml_backend_buffer_free(graph_buffer);
    ggml_backend_buffer_free(weight_buffer);
    ggml_free(graph_ctx);
    ggml_free(weight_ctx);
    ggml_backend_free(backend);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
