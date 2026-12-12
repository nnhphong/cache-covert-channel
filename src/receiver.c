#include "common.h"

#define DECODE_ROUNDS 5 /* probe each character this many times and vote */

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
        clflush((ADDR_PTR)(shared_mem + PRESENCE));
        mfence();
        usleep(10);
        if (maccess_t((ADDR_PTR)(shared_mem + PRESENCE)) < THRESHOLD) {
            char c = recv();
            printf("Received: %c\n", c);

            /* hold the ack up until the sender drops presence, then let it cool */
            while (maccess_t((ADDR_PTR)(shared_mem + PRESENCE)) < THRESHOLD) {
                *(shared_mem + ACK) = 0xFF;

                clflush((ADDR_PTR)(shared_mem + PRESENCE));
                mfence();
                usleep(10);
            }
        }
    }
}