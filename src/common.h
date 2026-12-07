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
   volatile tells the compiler to always load from DRAM. */
#define MEMSIZE 0xFF
extern volatile uint8_t *shared_mem;

extern const char *FILE_PATH;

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

#endif
