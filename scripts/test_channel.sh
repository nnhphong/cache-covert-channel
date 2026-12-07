#!/usr/bin/env bash
# Runs sender + receiver pinned to two CPUs and reports which byte offsets the
# receiver saw as HOT (fast = cached) vs COLD (slow). The sender touches one
# byte, so a clean channel should light up only that byte's 64-byte cache line.
#
# Usage: scripts/test_channel.sh [sender_cpu] [receiver_cpu]
#   defaults: sender on CPU 0, receiver on CPU 1 (the two threads of one P-core)
set -euo pipefail
cd "$(dirname "$0")/.."

SENDER_CPU="${1:-0}"
RECV_CPU="${2:-1}"
MEMSIZE=255            # keep in step with MEMSIZE in src/common.h
SENT_OFFSET=65         # keep in step with send(...) in src/sender.c
LINE=64                # cache line size in bytes

make -s

rm -f share_data
taskset -c "$SENDER_CPU" ./bin/sender &
SPID=$!
# give the sender time to init + flush + write before the receiver probes
sleep 1

# Collect the byte numbers the receiver reported as accessed (hot).
hot=$(taskset -c "$RECV_CPU" timeout 10 ./bin/receiver \
        | sed -n 's/^Byte \([0-9]\+\) is accessed\.$/\1/p')

kill "$SPID" 2>/dev/null || true
wait "$SPID" 2>/dev/null || true
rm -f share_data

# Build a lookup of hot bytes, then classify every offset.
declare -A is_hot
for b in $hot; do is_hot[$b]=1; done

hot_list=(); cold_list=()
for ((i=0; i<MEMSIZE; i++)); do
    if [[ -n "${is_hot[$i]:-}" ]]; then hot_list+=("$i"); else cold_list+=("$i"); fi
done

# The cache line the sender's byte falls in (expected-hot region).
line_lo=$(( (SENT_OFFSET / LINE) * LINE ))
line_hi=$(( line_lo + LINE - 1 ))

echo "sender CPU $SENDER_CPU -> receiver CPU $RECV_CPU, sent byte $SENT_OFFSET"
echo "expected-hot line: bytes $line_lo-$line_hi"
echo
echo "HOT  (${#hot_list[@]}): ${hot_list[*]:-none}"
echo
echo "COLD (${#cold_list[@]}): ${cold_list[*]:-none}"
echo
# How well did it match? Count hot bytes inside vs outside the sender's line.
in=0; out=0
for b in "${hot_list[@]:-}"; do
    [[ -z "$b" ]] && continue
    if (( b >= line_lo && b <= line_hi )); then ((in++)); else ((out++)); fi
done
echo "hot bytes inside sender's line:  $in / $LINE"
echo "hot bytes outside (false positives): $out"
