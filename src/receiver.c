#include "common.h"

#ifndef DECODE_ROUNDS
#define DECODE_ROUNDS 5 /* probe each character this many times and vote */
#endif

/* Decode the character being sent: over several rounds, flush all slots, let
 * the sender touch its one, reload all and tally hits; return the hottest. */
char recv() {
    int hits[256] = {0};

    for (int round = 0; round < DECODE_ROUNDS; round++) {
        for (int page = 0; page < 256; page++)
            clflush((ADDR_PTR)(shared_mem + (page + 2) * PGSIZE));
        mfence();
        usleep(10);

        /* Reload in a scrambled order */
        for (int k = 0; k < 256; k++) {
            int page = (k * 167 + 13) & 255;
            if (maccess_t((ADDR_PTR)(shared_mem + (page + 2) * PGSIZE)) < THRESHOLD)
                hits[page]++;
        }
    }

    int best = 0;
    for (int page = 1; page < 256; page++)
        if (hits[page] > hits[best])
            best = page;

    if (hits[best] == 0)
        return '\0';
    return (char)best;
}

int main(int argc, char **argv) {
    init();

    maccess_t((ADDR_PTR)(shared_mem));  /* the first-attempt is always page-fault */
    while (1) {
        /* wait for a character */
        if (is_cacheline_hot((ADDR_PTR)(shared_mem + PRESENCE))) {
            char c = recv();
            printf("Received: %c\n", c);

            /* Keep the ack hot every iteration while probing presence, so the
             * sender keeps seeing the ack; release once presence has read cold
             * COLD_STREAK times in a row. */
            int colds = 0;
            while (colds < COLD_STREAK) {
                *(shared_mem + ACK) = 0xFF;
                colds = cacheline_hot_once((ADDR_PTR)(shared_mem + PRESENCE))
                            ? 0
                            : colds + 1;
            }
        }
    }
}