#include "common.h"

#define OFFSET 0

/* send a 1 bit: hammer the address in a loop, keeping it hot in cache */
void send() {
    while (1) {
        /* continously hammer the shared cache line. */
        *(shared_mem + OFFSET) = 0x41;
    }
}

int main(int argc, char **argv) {
    init();
    /* send 'A' to the receiver through cache line */
    send();
    return 0;
}
