// SPDX-License-Identifier: MIT
#define _POSIX_C_SOURCE 200809L
#include <arm_neon.h>
#include <asm/hwcap.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <time.h>

static uint64_t monotonic_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) exit(EXIT_FAILURE);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}


// Both arms execute four instructions per loop iteration. The dependent arm
// writes one accumulator four times, while the other writes four accumulators.
#define DEFINE_CHAINS(name, type, reg, one, four) \
static void name(type *out, type multiplier, unsigned chains, uint64_t groups, uint64_t *elapsed) { \
    type a = out[0], b = out[1], c = out[2], d = out[3]; \
    const uint64_t start = elapsed ? monotonic_ns() : 0; \
    if (chains == 1) { \
        for (uint64_t i = 0; i < groups; ++i) \
            __asm__ volatile(one one one one : "+&" reg (a) : reg (multiplier)); \
    } else { \
        for (uint64_t i = 0; i < groups; ++i) \
            __asm__ volatile(four : "+&" reg (a), "+&" reg (b), "+&" reg (c), "+&" reg (d) \
                             : reg (multiplier)); \
    } \
    if (elapsed) *elapsed = monotonic_ns() - start; \
    out[0] = a; out[1] = b; out[2] = c; out[3] = d; \
}

DEFINE_CHAINS(integer_chains, uint64_t, "r", "mul %0, %0, %1\n\t",
    "mul %0, %0, %4\n\tmul %1, %1, %4\n\tmul %2, %2, %4\n\tmul %3, %3, %4")
DEFINE_CHAINS(scalar_chains, float, "w", "fmul %s0, %s0, %s1\n\t",
    "fmul %s0, %s0, %s4\n\tfmul %s1, %s1, %s4\n\tfmul %s2, %s2, %s4\n\tfmul %s3, %s3, %s4")
DEFINE_CHAINS(neon_chains, float32x4_t, "w", "fmul %0.4s, %0.4s, %1.4s\n\t",
    "fmul %0.4s, %0.4s, %4.4s\n\tfmul %1.4s, %1.4s, %4.4s\n\tfmul %2.4s, %2.4s, %4.4s\n\tfmul %3.4s, %3.4s, %4.4s")
// Integer-typed vector storage carries known binary16 bit patterns. The
// extension is needed for the explicit instructions only.
DEFINE_CHAINS(half_chains, uint16x8_t, "w", ".arch_extension fp16\n\tfmul %0.8h, %0.8h, %1.8h\n\t",
    ".arch_extension fp16\n\tfmul %0.8h, %0.8h, %4.8h\n\tfmul %1.8h, %1.8h, %4.8h\n\tfmul %2.8h, %2.8h, %4.8h\n\tfmul %3.8h, %3.8h, %4.8h")

enum mode { INT64, FP32, NEON_FP32, NEON_FP16 };
static const char *const names[] = {"u64-mul", "f32-mul", "neon-f32-mul", "neon-f16-mul"};

static int supported(enum mode mode) {
    const unsigned long hwcap = getauxval(AT_HWCAP);
    return mode != NEON_FP16 || (hwcap & HWCAP_ASIMDHP);
}

static int exercise(enum mode mode, unsigned chains, uint64_t groups, uint64_t *elapsed) {
    const int neg = chains == 4 && groups % 2;
    if (mode == INT64) {
        uint64_t expected = 1;
        unsigned factor = 3;
        // Unsigned modular exponentiation gives the reference without a
        // second linear loop over the timed instruction count.
        uint64_t power = factor;
        for (uint64_t k = groups * (4 / chains); k; k >>= 1, power *= power)
            if (k & 1) expected *= power;
        uint64_t values[] = {1, 2, 3, 4};
        integer_chains(values, factor, chains, groups, elapsed);
        for (unsigned i = 0; i < 4; ++i)
            if (values[i] != (i + 1) * (i < chains ? expected : 1)) return 0;
    } else if (mode == FP32) {
        float values[] = {1, 2, 3, 4};
        scalar_chains(values, -1, chains, groups, elapsed);
        for (unsigned i = 0; i < 4; ++i)
            if (values[i] != (float)(i + 1) * (neg ? -1 : 1)) return 0;
    } else if (mode == NEON_FP32) {
        const float32x4_t initial = vdupq_n_f32(1);
        float32x4_t values[] = {initial, initial, initial, initial};
        neon_chains(values, vdupq_n_f32(-1), chains, groups, elapsed);
        for (unsigned i = 0; i < 4; ++i)
            if (vminvq_u32(vceqq_f32(values[i], vdupq_n_f32(neg ? -1 : 1))) != UINT32_MAX)
                return 0;
    } else {
        const uint16x8_t initial = vdupq_n_u16(0x3c00);
        uint16x8_t values[] = {initial, initial, initial, initial};
        half_chains(values, vdupq_n_u16(0xbc00), chains, groups, elapsed);
        for (unsigned i = 0; i < 4; ++i)
            if (vminvq_u16(vceqq_u16(values[i], vdupq_n_u16(neg ? 0xbc00 : 0x3c00))) != UINT16_MAX)
                return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--verify") == 0) {
        for (enum mode mode = INT64; mode <= NEON_FP16; mode++) {
            if (!supported(mode)) {
                printf("%s: capability unavailable\n", names[mode]);
                continue;
            }
            if (!exercise(mode, 1, 3, NULL) || !exercise(mode, 4, 3, NULL)) return EXIT_FAILURE;
            printf("%s: exact result in both chain layouts\n", names[mode]);
        }
        return EXIT_SUCCESS;
    }
    if (argc != 5 || strcmp(argv[1], "--time") != 0) {
        fputs("usage: arm-chains --verify | --time {u64-mul|f32-mul|neon-f32-mul|neon-f16-mul} {1|4} groups\n", stderr);
        return EXIT_FAILURE;
    }
    enum mode mode = INT64;
    while (mode <= NEON_FP16 && strcmp(argv[2], names[mode]) != 0) ++mode;
    unsigned chains = strcmp(argv[3], "1") == 0 ? 1 : strcmp(argv[3], "4") == 0 ? 4 : 0;
    char *end;
    uint64_t groups = strtoull(argv[4], &end, 10);
    if (mode > NEON_FP16 || !supported(mode) || !chains || *end ||
        argv[4][0] < '0' || argv[4][0] > '9' || groups < 1 || groups > 5000000) {
        fputs("Unsupported mode, invalid chain count, or groups outside 1–5000000\n", stderr);
        return EXIT_FAILURE;
    }
    uint64_t elapsed = 0;
    int equal = exercise(mode, chains, groups, &elapsed);
    if (!equal || !elapsed) return EXIT_FAILURE;
    printf("{\"mode\":\"%s\",\"chains\":%u,\"instructions\":%" PRIu64
           ",\"lanes\":%u,\"elapsed_ns\":%" PRIu64 ",\"parity\":true}\n",
           names[mode], chains, groups * 4, mode == NEON_FP32 ? 4 : mode == NEON_FP16 ? 8 : 1, elapsed);
    return EXIT_SUCCESS;
}
