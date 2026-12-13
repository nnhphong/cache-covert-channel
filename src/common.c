#include "common.h"

/* Flush a cache block of address "addr" */
extern inline __attribute__((always_inline)) void clflush(ADDR_PTR addr) {
    asm volatile("clflush (%0)"
                 : /*output*/
                 : /*input*/ "r"(addr)
                 : /*clobbers*/);
}

/* Load address "addr" */
void maccess(ADDR_PTR addr) {
    uint64_t src = 0;
    asm volatile("mov (%1), %0"
                 : /*output*/ "=r"(src)
                 : /*input*/ "r"(addr)
                 : /*clobbers*/);
    return;
}

volatile uint8_t *shared_mem = NULL;
const char *FILE_PATH = "share_data";

/* L3 cache hit/miss cross-processor threshold.
   This number comes from calibrate_xcore.c 
*/
const CYCLES THRESHOLD = 193;

/* Loads addr and measure the access time */
CYCLES maccess_t(ADDR_PTR addr) {
    mfence();
    lfence();
    CYCLES start = rdtscp(); /* waits for everything before it */
    lfence();                /* the load cannot start before start is read */
    maccess(addr);
    CYCLES end = rdtscp();   /* waits for the load to complete */
    lfence();                /* nothing after starts before end is read */
    return end - start;
}

/* One flush -> wait -> reload probe: true if the line was hot (kept cached by
 * the other process) during the window. Use this directly when the caller must
 * keep its own signal hot between probes (so it can re-assert it each loop);
 * a blocking burst below would starve that signal. */
bool cacheline_hot_once(ADDR_PTR addr) {
    clflush(addr);
    mfence();
    usleep(WINDOW_US);
    return maccess_t(addr) < THRESHOLD;
}

/* Blocking debounce, only safe when the caller signals nothing meanwhile. */
bool is_cacheline_hot(ADDR_PTR addr) {
    for (int i = 0; i < HOT_STREAK; i++)
        if (!cacheline_hot_once(addr))
            return false;
    return true;
}

bool is_cacheline_cold(ADDR_PTR addr) {
    for (int i = 0; i < COLD_STREAK; i++)
        if (cacheline_hot_once(addr))
            return false;
    return true;
}

/* Returns Time Stamp Counter (using rdtscp function)*/
extern inline __attribute__((always_inline)) uint64_t rdtscp(void) {
    uint32_t lo, hi;
    /* rdtscp writes EDX:EAX (TSC) and ECX (TSC_AUX); all three must be
     * declared, or at -O2 the compiler may keep a live value in RDX/RCX. */
    asm volatile("rdtscp"
                 : /* outputs */ "=a"(lo), "=d"(hi)
                 : /* inputs */
                 : /* clobbers */ "rcx");
    return ((uint64_t)hi << 32) | lo;
}

void init(void) {
    int fd = open(FILE_PATH, O_RDWR | O_CREAT, 0644);
    if (fd == -1) { 
        perror("open"); 
        exit(1); 
    }

    if (ftruncate(fd, MEMSIZE) == -1) { 
        perror("ftruncate"); 
        exit(1); 
    }

    shared_mem = mmap(NULL, MEMSIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shared_mem == MAP_FAILED) { 
        perror("mmap"); 
        close(fd);
        exit(1); 
    }
    close(fd);
}