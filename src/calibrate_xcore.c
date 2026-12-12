/*
 * Flush+Reload calibration across two cores. calibrate.c times hit vs miss
 * within one thread (L1); the channel runs between two processes whose only
 * shared cache is the L3, so it needs the cross-core numbers instead.
 *
 * Parent probes, forked child keeps the line hot, each pinned to its own core.
 * A ctrl byte on a separate line switches the child between hammering the
 * target (hit samples) and leaving it alone (miss samples). The child reads
 * rather than writes, so the line stays clean-shared in the L3.
 */
#include "stats.h"
#include <sched.h>
#include <sys/wait.h>

#define SAMPLE_NUM 50000

enum { PH_IDLE, PH_HOT, PH_QUIT };

/* target and ctrl sit on separate cache lines of one shared page */
static volatile uint8_t *target, *ctrl;

static void pin_to(int cpu) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof set, &set) == -1) {
        perror("sched_setaffinity");
        exit(1);
    }
}

static void helper(int cpu) {
    pin_to(cpu);
    for (;;) {
        uint8_t phase = *ctrl;
        if (phase == PH_QUIT)
            _exit(0);
        if (phase == PH_HOT)
            maccess((ADDR_PTR)target);
    }
}

/* Switch the helper to phase, let it settle, then take n flush+reload
 * samples of target with a spin-iteration window between flush and reload. */
static void collect(int phase, CYCLES *out, int n, int spin) {
    *ctrl = phase;
    usleep(2000);
    for (int i = 0; i < n; i++) {
        clflush((ADDR_PTR)target);
        mfence();
        for (volatile int d = 0; d < spin; d++)
            ;
        out[i] = maccess_t((ADDR_PTR)target);
    }
}

int main(int argc, char **argv) {
    int cpu_prober = argc > 1 ? atoi(argv[1]) : 0;
    int cpu_helper = argc > 2 ? atoi(argv[2]) : 2;
    int spin = argc > 3 ? atoi(argv[3]) : 3000;

    /* MAP_SHARED survives fork as one physical page; anonymous memory starts
     * zeroed, so ctrl begins as PH_IDLE. */
    uint8_t *page = mmap(NULL, 4096, PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    target = page;
    ctrl = page + 64;

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }
    if (pid == 0)
        helper(cpu_helper);

    pin_to(cpu_prober);
    static CYCLES hit[SAMPLE_NUM], miss[SAMPLE_NUM];
    collect(PH_HOT, hit, SAMPLE_NUM, spin);
    collect(PH_IDLE, miss, SAMPLE_NUM, spin);
    *ctrl = PH_QUIT;
    wait(NULL);

    printf("prober cpu=%d  helper cpu=%d  spin=%d\n", cpu_prober, cpu_helper,
           spin);
    return report("results/xcore_timing.dat", hit, miss, SAMPLE_NUM);
}
