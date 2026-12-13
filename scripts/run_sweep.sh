#!/usr/bin/env bash
# Sweep the channel's tunables one at a time around a baseline and record
# throughput vs error rate for each setting. Writes results/sweep.csv.
#
# Usage: scripts/run_sweep.sh [runs]        (default: 3 runs per setting)
# Run from the repo root, on a quiet machine with the performance governor.
set -euo pipefail

RUNS=${1:-3}
MSG="the quick brown fox jumps over the lazy dog. pack my box with five dozen liquor jugs."

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

# Baseline tunables; the sweeps vary one axis at a time off these.
B_WIN=10; B_STREAK=3; B_ROUNDS=5; B_TX=0; B_RX=2

CFLAGS="-O2 -Wall -std=gnu11 -D_GNU_SOURCE"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
SENT=$TMP/sent.txt; RXLOG=$TMP/rx.log
printf '%s' "$MSG" > "$SENT"

OUT=results/sweep.csv
mkdir -p results
echo "experiment,window_us,streak,rounds,tx,rx,run,sent_len,recv_len,seconds,char_per_s,bit_per_s,cer,ber,edit_dist" > "$OUT"

build() { # window streak rounds
    gcc $CFLAGS -DWINDOW_US=$1 -DHOT_STREAK=$2 -DCOLD_STREAK=$2 -DDECODE_ROUNDS=$3 \
        -o "$TMP/sender" src/sender.c src/common.c
    gcc $CFLAGS -DWINDOW_US=$1 -DHOT_STREAK=$2 -DCOLD_STREAK=$2 -DDECODE_ROUNDS=$3 \
        -o "$TMP/receiver" src/receiver.c src/common.c
}

one_run() { # tx rx -> prints analyze.py csv row
    local tx=$1 rx=$2
    rm -f share_data
    taskset -c "$rx" stdbuf -oL "$TMP/receiver" > "$RXLOG" 2>&1 &
    local pid=$!
    sleep 0.3
    local s e
    s=$(date +%s.%N)
    taskset -c "$tx" "$TMP/sender" "$MSG"
    e=$(date +%s.%N)
    sleep 0.3
    kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true
    local secs; secs=$(awk "BEGIN{printf \"%.6f\", $e-$s}")
    python3 scripts/analyze.py --sent-file "$SENT" --rxlog "$RXLOG" --seconds "$secs" --csv
}

# label window streak rounds tx rx
config() {
    local label=$1 win=$2 streak=$3 rounds=$4 tx=$5 rx=$6
    build "$win" "$streak" "$rounds"
    for r in $(seq "$RUNS"); do
        local row; row=$(one_run "$tx" "$rx")
        echo "$label,$win,$streak,$rounds,$tx,$rx,$r,$row" >> "$OUT"
        printf '  %-14s win=%-3s streak=%s rounds=%s %s->%s run %s: %s\n' \
            "$label" "$win" "$streak" "$rounds" "$tx" "$rx" "$r" "$row"
    done
}

echo "== window sweep (streak=$B_STREAK rounds=$B_ROUNDS cores $B_TX<->$B_RX) =="
for w in 2 5 10 20 40; do config window "$w" "$B_STREAK" "$B_ROUNDS" "$B_TX" "$B_RX"; done

echo "== streak sweep (window=$B_WIN rounds=$B_ROUNDS cores $B_TX<->$B_RX) =="
for s in 1 2 3; do config streak "$B_WIN" "$s" "$B_ROUNDS" "$B_TX" "$B_RX"; done

echo "== decode-rounds sweep (window=$B_WIN streak=$B_STREAK cores $B_TX<->$B_RX) =="
for r in 1 3 5; do config rounds "$B_WIN" "$B_STREAK" "$r" "$B_TX" "$B_RX"; done

echo "== core placement (window=$B_WIN streak=$B_STREAK rounds=$B_ROUNDS) =="
config placement_diff_pcore "$B_WIN" "$B_STREAK" "$B_ROUNDS" 0 2  # two P-cores, shared L3
config placement_smt        "$B_WIN" "$B_STREAK" "$B_ROUNDS" 0 1  # SMT siblings, same core
config placement_pcore_ecore "$B_WIN" "$B_STREAK" "$B_ROUNDS" 0 4 # P-core <-> E-core

echo "done -> $OUT"
