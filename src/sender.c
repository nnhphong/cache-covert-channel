#include "common.h"

/* send a 1 bit: hammer the address in a loop, keeping it hot in cache */
void send(int offset) {
    for (int i = 0; i < MEMSIZE; i++) {
        clflush((ADDR_PTR)(shared_mem + i));
    }
    *(shared_mem + offset) = 0x41;
}

int main(int argc, char **argv) {
    init();
    /* send 'A' to the receiver through cache line */
    send(65);
    sleep(60);  /* sleep now since we don't have synchronization. */
    return 0;
}
