#include "common.h"

void send(int ascii) {
    ascii += 2;

    /* Re-assert the data slot and presence line every iteration while probing
     * the ack, so presence stays hot for the receiver; stop once the ack has
     * read hot HOT_STREAK times in a row. */
    int acks = 0;
    while (acks < HOT_STREAK) {
        *(shared_mem + ascii * PGSIZE) = 0xFF;
        *(shared_mem + PRESENCE) = 0xFF;
        acks = cacheline_hot_once((ADDR_PTR)(shared_mem + ACK)) ? acks + 1 : 0;
    }

    /* presence is no longer asserted, so a blocking wait for ack to cool is fine */
    while (!is_cacheline_cold((ADDR_PTR)(shared_mem + ACK)))
        ;
}

int main(int argc, char **argv) {
    init();
    /* Message from argv[1] if given (so the test harness can vary it),
     * otherwise a default for quick manual runs. */
    const char *str = (argc > 1) ? argv[1] : "Paul is handsome.";
    for (size_t i = 0; i < strlen(str); i++)
        send((int)(unsigned char)str[i]);
    return 0;
}
