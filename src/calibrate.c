#include "stats.h"

#define MEM_SIZE (1024 * 4096)
#define SAMPLE_NUM 100000 /* enough samples to see the tails, not just the peaks */

uint8_t sample_memory[MEM_SIZE] __attribute__((aligned(4096)));
static CYCLES hit[SAMPLE_NUM], miss[SAMPLE_NUM];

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

    return report("results/cache_timing.dat", hit, miss, SAMPLE_NUM);
}
