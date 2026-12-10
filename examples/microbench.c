// SPDX-License-Identifier: MIT
#define _GNU_SOURCE
#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum mode { COPY, CHASE, COMPUTE };

// Force an actual libc copy each round, even when source data is unchanged.
static void *(*volatile library_copy)(void *, const void *, size_t) = memcpy;
static pthread_barrier_t ready;

struct worker {
    enum mode mode;
    unsigned id;
    size_t bytes;
    uint64_t rounds;
    uint64_t start, end, checksum;
    int cpu_first, cpu_last;
};

static uint64_t now_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static uint32_t random_word(uint32_t *state) {
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static void *allocate(size_t bytes) {
    void *p = malloc(bytes);
    if (p == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    return p;
}

// Build a single deterministic cycle whose dependent loads defeat simple
// sequential prefetching. The temporary shuffle is freed before timing.
static uint32_t *make_cycle(size_t bytes, unsigned id) {
    uint32_t *next = allocate(bytes);
    uint32_t *order = allocate(bytes);
    uint32_t count = (uint32_t)(bytes / sizeof(uint32_t));
    uint32_t state = UINT32_C(0x87252bde) + id;
    for (uint32_t i = 0; i < count; ++i)
        order[i] = i;
    for (uint32_t i = count - 1; i > 0; --i) {
        uint32_t j = random_word(&state) % (i + 1);
        uint32_t saved = order[i];
        order[i] = order[j];
        order[j] = saved;
    }
    for (uint32_t i = 0; i < count - 1; ++i)
        next[order[i]] = order[i + 1];
    next[order[count - 1]] = order[0];
    free(order);
    return next;
}

static void *run_worker(void *arg) {
    struct worker *w = arg;
    unsigned char *src = NULL, *dst = NULL;
    uint32_t *next = NULL;
    uint64_t hash = UINT64_C(0xcbf29ce484222325) + w->id;
    uint32_t index = 0;
    if (w->mode == COPY) {
        src = allocate(w->bytes);
        dst = allocate(w->bytes);
        memset(src, (int)(w->id + 1), w->bytes);
        library_copy(dst, src, w->bytes);
    } else if (w->mode == CHASE) {
        next = make_cycle(w->bytes, w->id);
    }

    pthread_barrier_wait(&ready);
    w->cpu_first = sched_getcpu();
    w->start = now_ns();
    switch (w->mode) {
    case COPY:
        for (uint64_t i = 0; i < w->rounds; ++i)
            library_copy(dst, src, w->bytes);
        break;
    case CHASE:
        for (uint64_t i = 0; i < w->rounds; ++i)
            index = next[index];
        break;
    case COMPUTE:
        for (uint64_t i = 0; i < w->rounds; ++i)
            hash = (hash ^ (hash >> 27) ^ i) * UINT64_C(0x9e3779b97f4a7c15);
        break;
    }
    w->end = now_ns();
    w->cpu_last = sched_getcpu();

    if (w->mode == COPY) {
        // Check the copied buffer outside the timed region.
        for (size_t i = 0; i < w->bytes; i += 4096) {
            if (dst[i] != w->id + 1) {
                fputs("copy verification failed\n", stderr);
                exit(EXIT_FAILURE);
            }
            w->checksum += dst[i];
        }
    } else {
        w->checksum = w->mode == CHASE ? index : hash;
    }
    free(src);
    free(dst);
    free(next);
    return NULL;
}

static uint64_t number(const char *s, uint64_t low, uint64_t high) {
    char *end;
    errno = 0;
    unsigned long long n = strtoull(s, &end, 10);
    if (*s < '0' || *s > '9' || *end || errno || n < low || n > high) {
        fputs("numeric argument out of range\n", stderr);
        exit(EXIT_FAILURE);
    }
    return (uint64_t)n;
}

int main(int argc, char **argv) {
    if (argc != 5) {
        fputs("usage: microbench copy|chase|compute workers kib_per_worker iterations\n", stderr);
        return EXIT_FAILURE;
    }
    enum mode mode;
    if (strcmp(argv[1], "copy") == 0) mode = COPY;
    else if (strcmp(argv[1], "chase") == 0) mode = CHASE;
    else if (strcmp(argv[1], "compute") == 0) mode = COMPUTE;
    else {
        fputs("unknown benchmark mode\n", stderr);
        return EXIT_FAILURE;
    }

    unsigned count = (unsigned)number(argv[2], 1, 8);
    size_t bytes = (size_t)number(argv[3], 1, 65536) * 1024;
    uint64_t rounds = number(argv[4], 1, UINT64_C(1000000000));
    if ((mode != COMPUTE && bytes * count > 64 * 1024 * 1024) ||
        (mode == COPY && bytes * count * rounds > UINT64_C(17179869184)) ||
        (mode == CHASE && count != 1)) {
        fputs("working-set/work limit exceeded, or chase needs one worker\n", stderr);
        return EXIT_FAILURE;
    }

    pthread_t threads[8];
    struct worker workers[8];
    if (pthread_barrier_init(&ready, NULL, count + 1) != 0) {
        fputs("barrier initialization failed\n", stderr);
        return EXIT_FAILURE;
    }
    for (unsigned i = 0; i < count; ++i) {
        workers[i] = (struct worker){.mode = mode, .id = i, .bytes = bytes, .rounds = rounds};
        int error = pthread_create(&threads[i], NULL, run_worker, &workers[i]);
        if (error) {
            fprintf(stderr, "pthread_create: %s\n", strerror(error));
            return EXIT_FAILURE;
        }
    }
    pthread_barrier_wait(&ready);
    uint64_t start = UINT64_MAX, end = 0;
    for (unsigned i = 0; i < count; ++i) {
        if (pthread_join(threads[i], NULL) != 0) return EXIT_FAILURE;
        if (workers[i].start < start) start = workers[i].start;
        if (workers[i].end > end) end = workers[i].end;
    }
    if (end <= start) return EXIT_FAILURE;
    printf("{\"elapsed_ns\":%" PRIu64 ",\"work_units\":%" PRIu64 ",\"threads\":[",
           end - start, rounds * count * (mode == COPY ? bytes : 1));
    for (unsigned i = 0; i < count; ++i) {
        printf("%s{\"cpu_first\":%d,\"cpu_last\":%d,\"checksum_hex\":\"%016" PRIx64 "\"}",
               i ? "," : "", workers[i].cpu_first, workers[i].cpu_last, workers[i].checksum);
    }
    puts("]}");
    pthread_barrier_destroy(&ready);
    return EXIT_SUCCESS;
}
