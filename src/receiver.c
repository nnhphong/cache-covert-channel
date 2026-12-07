#include "common.h"

const int THRESHOLD = 168;  /* this number comes from calibrate.c */

int main(int argc, char **argv) {
    init();

    /* keep thing simple by sending/receiving EXACTLY 1 byte. */
    for (int i = 0; i < MEMSIZE; i++) {
        if (maccess_t((ADDR_PTR)(shared_mem + i)) < THRESHOLD) {
            printf("Byte %d is accessed.\n", i);
        }
    }
    return 0;
}