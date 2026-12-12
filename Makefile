CC      = gcc
# _GNU_SOURCE exposes sched_setaffinity/CPU_SET for pinning (-std=gnu11 alone does not).
CFLAGS  = -O2 -Wall -Wextra -std=gnu11 -D_GNU_SOURCE
BIN     = bin

# Linked in only while src/common.c exists; once the helpers move into
# common.h as static inline, deleting common.c needs no Makefile change.
COMMON_SRC = $(wildcard src/common.c)

all: $(BIN)/calibrate $(BIN)/calibrate_xcore $(BIN)/sender $(BIN)/receiver

$(BIN)/%: src/%.c $(COMMON_SRC) src/common.h src/stats.h | $(BIN)
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^)

$(BIN):
	mkdir -p $(BIN)

clean:
	rm -rf $(BIN)

.PHONY: all clean
