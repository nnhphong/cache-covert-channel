#!/usr/bin/env bash
# Run one transmission over the cache covert channel and score it.
#
# Usage: scripts/test_channel.sh [message] [tx_cpu] [rx_cpu]
#   message  the string to send              (default: a sample sentence)
#   tx_cpu   core to pin the sender to        (default: 0)
#   rx_cpu   core to pin the receiver to      (default: 2, a separate P-core)
#
# Run from the repo root. Pin to two different physical cores (not SMT
# siblings) so the channel goes through the shared L3.
set -euo pipefail

MSG=${1:-"the quick brown fox jumps over the lazy dog"}
TX=${2:-0}
RX=${3:-2}

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
make -s bin/sender bin/receiver

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
RXLOG=$TMP/rx.log
SENT=$TMP/sent.txt
printf '%s' "$MSG" > "$SENT"

rm -f share_data

# Start the receiver first, line-buffered so its output survives the kill.
taskset -c "$RX" stdbuf -oL ./bin/receiver > "$RXLOG" 2>&1 &
RXPID=$!
# Make sure it is polling before the sender starts.
sleep 0.3

START=$(date +%s.%N)
taskset -c "$TX" ./bin/sender "$MSG"
END=$(date +%s.%N)

# Let the final character and its ack settle, then stop the receiver.
sleep 0.3
kill "$RXPID" 2>/dev/null || true
wait "$RXPID" 2>/dev/null || true

ELAPSED=$(awk "BEGIN{printf \"%.6f\", $END - $START}")

echo "tx_cpu=$TX  rx_cpu=$RX"
python3 "$ROOT/scripts/analyze.py" --sent-file "$SENT" --rxlog "$RXLOG" --seconds "$ELAPSED"
