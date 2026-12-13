#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#ifndef COMMON_H
#define COMMON_H

#define ADDR_PTR uint64_t
#define CYCLES uint64_t

/* The shared cache line both process probe. 
   volatile tells the compiler to always load from DRAM. 
   
   Page 0, 1 are reserved for "presence" and "ack" page, respectively. This is
   used in sender/receiver synchronization in the 4-step handshake. 
   Page 2-257 are data pages, the n-th page represents (n - 2)-th character in 
   the ASCII table. For example, page 67 represents 'A' (ASCII 65).
   */
#define PGSIZE 4096
#define MEMSIZE PGSIZE * 258
#define PRESENCE 0
#define ACK 4096

/* A line counts as hot only after HOT_STREAK probes in a
 row read hot, cold only after COLD_STREAK read cold. This keeps one noisy
 sample from flipping a handshake phase (a dropped or duplicated character).
 WINDOW_US is the flush-to-reload wait that lets the other side touch it. */
#ifndef WINDOW_US
#define WINDOW_US 10
#endif
#ifndef HOT_STREAK
#define HOT_STREAK 3
#endif
#ifndef COLD_STREAK
#define COLD_STREAK 3
#endif

extern volatile uint8_t *shared_mem;

extern const char *FILE_PATH;
extern const CYCLES THRESHOLD;  

/* mfence: waits for earlier loads, stores and clflushes to complete.
 * lfence: no later instruction starts until earlier ones have finished.
 * "memory" also stops the compiler from moving memory accesses across them. */
static inline void mfence(void) { asm volatile("mfence" ::: "memory"); }
static inline void lfence(void) { asm volatile("lfence" ::: "memory"); }

void clflush(ADDR_PTR addr);     /* Flush Address */
void maccess(ADDR_PTR addr);     /* Load Address */
CYCLES maccess_t(ADDR_PTR addr); /* Load And Time the Access */
uint64_t rdtscp(void);           /* Get Timestamp */
void init(void);                 /* mmap the shared file into shared_mem */

bool cacheline_hot_once(ADDR_PTR addr); /* single flush->wait->reload probe */
bool is_cacheline_hot(ADDR_PTR addr);   /* hot HOT_STREAK probes in a row */
bool is_cacheline_cold(ADDR_PTR addr);  /* cold COLD_STREAK probes in a row */

#endif
