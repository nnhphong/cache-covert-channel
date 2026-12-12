#include "common.h"

const int THRESHOLD = 193;  /* this number comes from calibrate_xcore.c */

int main(int argc, char **argv) {
    init();

    /* keep thing simple by sending/receiving EXACTLY 1 byte. */
    maccess_t((ADDR_PTR)(shared_mem));  /* the first-attempt is always page-fault */
    
    while (1) {
        clflush((ADDR_PTR)shared_mem);
        mfence();
        usleep(10);
        if (maccess_t((ADDR_PTR)(shared_mem)) < THRESHOLD) {
            printf("Shared cache is accessed.\n");
            break;
        }
    }
}