#include "common.h"

#define MEM_SIZE (1024 * 4096)
#define SAMPLE_NUM 100000 /* enough samples to see the tails, not just the peaks */

uint8_t sample_memory[MEM_SIZE] __attribute__((aligned(4096)));
static CYCLES hit[SAMPLE_NUM], miss[SAMPLE_NUM];

static int cmp_cycles(const void *a, const void *b) {
    CYCLES x = *(const CYCLES *)a, y = *(const CYCLES *)b;
    return (x > y) - (x < y);
}

/* Nearest-rank percentile of a sorted array. */
static CYCLES percentile(const CYCLES *sorted, int n, double p) {
    int idx = (int)(p / 100.0 * n + 0.5) - 1;
    if (idx < 0)
        idx = 0;
    if (idx >= n)
        idx = n - 1;
    return sorted[idx];
}

static void print_stats(const char *name, const CYCLES *sorted, int n) {
    printf("%-4s  min %4" PRIu64 "  p1 %4" PRIu64 "  p5 %4" PRIu64
           "  p50 %4" PRIu64 "  p95 %4" PRIu64 "  p99 %4" PRIu64
           "  p99.9 %5" PRIu64 "  max %" PRIu64 "\n",
           name, sorted[0], percentile(sorted, n, 1), percentile(sorted, n, 5),
           percentile(sorted, n, 50), percentile(sorted, n, 95),
           percentile(sorted, n, 99), percentile(sorted, n, 99.9),
           sorted[n - 1]);
}

/*
 * Threshold t classifies a sample as a hit if cycles <= t, a miss otherwise.
 * Pick the t that misclassifies the fewest samples:
 *   errors(t) = #hits above t + #misses at or below t.
 * Both arrays are sorted, so each candidate t is checked with two pointers.
 * Several neighbouring t often tie (e.g. the whole gap between the two
 * peaks); return the middle of the first tied run, for the most margin.
 */
static CYCLES best_threshold(const CYCLES *h, const CYCLES *m, int n,
                             int *best_err) {
    CYCLES lo = h[0], hi = h[0];
    *best_err = 2 * n + 1;
    int ih = 0, im = 0;
    bool in_run = false;
    for (CYCLES t = h[0]; t <= m[n - 1]; t++) {
        while (ih < n && h[ih] <= t)
            ih++;
        while (im < n && m[im] <= t)
            im++;
        int err = (n - ih) + im;
        if (err < *best_err) {
            *best_err = err;
            lo = hi = t;
            in_run = true;
        } else if (err == *best_err && in_run) {
            hi = t;
        } else {
            in_run = false;
        }
    }
    return lo + (hi - lo) / 2;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    srand(42);
    for (int i = 0; i < MEM_SIZE; i++) {
        sample_memory[i] = rand() % 256;
    }

    for (int sample = 0; sample < SAMPLE_NUM; sample++) {
        /* Initialize the address to test. */
        uint8_t *sample_addr = &sample_memory[rand() % MEM_SIZE];
        ADDR_PTR addr = (ADDR_PTR)sample_addr;

        clflush(addr);
        mfence(); /* flush has completed before we time the miss */
        miss[sample] = maccess_t(addr);
        hit[sample] = maccess_t(addr);
    }

    /* Raw samples, in measurement order (before sorting). */
    FILE *f = fopen("results/cache_timing.dat", "w");
    if (!f) {
        perror("results/cache_timing.dat (run from the repo root)");
        return 1;
    }
    fprintf(f, "# sample hit_cycles miss_cycles\n");
    for (int i = 0; i < SAMPLE_NUM; i++) {
        fprintf(f, "%d %" PRIu64 " %" PRIu64 "\n", i, hit[i], miss[i]);
    }
    fclose(f);

    qsort(hit, SAMPLE_NUM, sizeof hit[0], cmp_cycles);
    qsort(miss, SAMPLE_NUM, sizeof miss[0], cmp_cycles);

    printf("samples: %d hits, %d misses\n", SAMPLE_NUM, SAMPLE_NUM);
    print_stats("hit", hit, SAMPLE_NUM);
    print_stats("miss", miss, SAMPLE_NUM);

    int err;
    CYCLES t = best_threshold(hit, miss, SAMPLE_NUM, &err);
    printf("threshold: hit if <= %" PRIu64 " cycles "
           "(misclassifies %d of %d samples, %.4f%%)\n",
           t, err, 2 * SAMPLE_NUM, 100.0 * err / (2 * SAMPLE_NUM));
    return 0;
}
