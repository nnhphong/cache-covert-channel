#include "common.h"

void send(int ascii) {
    ascii += 2;
    while (1) {
        /* keep the data slot and presence line hot */
        *(shared_mem + ascii * PGSIZE) = 0xFF;
        *(shared_mem + PRESENCE) = 0xFF;

        /* stop once the receiver acks */
        clflush((ADDR_PTR)(shared_mem + ACK));
        mfence();
        usleep(10);
        if (maccess_t((ADDR_PTR)(shared_mem + ACK)) < THRESHOLD) {
            break;
        }
    }

    /* wait for the ack to cool before the next char (flush, else we'd keep
     * reading our own cached copy) */
    while (maccess_t((ADDR_PTR)(shared_mem + ACK)) < THRESHOLD) {
        clflush((ADDR_PTR)(shared_mem + ACK));
        mfence();
        usleep(10);
    }
}

int main(int argc, char **argv) {
    init();
    /* Message from argv[1] if given (so the test harness can vary it),
     * otherwise a default for quick manual runs. */
    const char *str = (argc > 1) ? argv[1] : "Paal is handsome.";
    for (size_t i = 0; i < strlen(str); i++)
        send((int)(unsigned char)str[i]);
    return 0;
}
