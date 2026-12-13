#!/usr/bin/env python3
"""Score one channel run: throughput, error rate, and estimated capacity.

Reads the message that was sent and the receiver's log, lines up the decoded
characters against it, and prints a summary. Capacity uses the binary
symmetric channel bound C = R * (1 - H(p)), with R the raw bit rate and p the
bit error rate.

Usage:
    analyze.py --sent-file SENT --rxlog RXLOG --seconds S
"""
import argparse
import math
import sys


def binary_entropy(p: float) -> float:
    if p <= 0.0 or p >= 1.0:
        return 0.0
    return -p * math.log2(p) - (1 - p) * math.log2(1 - p)


def capacity(raw_bps: float, ber: float) -> float:
    return raw_bps * (1 - binary_entropy(ber))


def edit_distance(a, b) -> int:
    """Levenshtein distance: fewest substitutions, insertions and deletions to
    turn a into b. Counts a dropped or duplicated item as one error, instead of
    misaligning everything after it (which a positional compare would)."""
    prev = list(range(len(b) + 1))
    for i, ca in enumerate(a, 1):
        cur = [i]
        for j, cb in enumerate(b, 1):
            cur.append(min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (ca != cb)))
        prev = cur
    return prev[-1]


def error_rate(sent, received) -> float:
    """Edit distance normalised by the length of what was sent. Works on
    character strings or bit strings."""
    if len(sent) == 0:
        return 0.0 if len(received) == 0 else 1.0
    return edit_distance(sent, received) / len(sent)


def to_bits(s: str) -> str:
    return "".join(f"{b:08b}" for b in s.encode("latin-1", "replace"))


def decoded_from_log(path: str) -> str:
    """Pull the characters out of the receiver's 'Received: X' lines, in order."""
    prefix = "Received: "
    out = []
    with open(path, encoding="latin-1") as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith(prefix):
                out.append(line[len(prefix):])
    return "".join(out)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--sent-file", required=True)
    ap.add_argument("--rxlog", required=True)
    ap.add_argument("--seconds", type=float, required=True)
    ap.add_argument("--csv", action="store_true",
                    help="print one machine-readable row instead of a report")
    args = ap.parse_args()

    with open(args.sent_file, encoding="latin-1") as f:
        sent = f.read()
    received = decoded_from_log(args.rxlog)

    dist = edit_distance(sent, received)
    cer = error_rate(sent, received)
    ber = error_rate(to_bits(sent), to_bits(received))
    secs = args.seconds
    cps = len(sent) / secs if secs > 0 else 0.0
    bps = cps * 8
    cap = capacity(bps, ber)

    if args.csv:
        # sent_len,recv_len,seconds,char_per_s,bit_per_s,cer,ber,edit_dist
        print(f"{len(sent)},{len(received)},{secs:.6f},{cps:.3f},{bps:.3f},"
              f"{cer:.6f},{ber:.6f},{dist}")
        return 0

    print(f"sent      : {sent!r} ({len(sent)} chars)")
    print(f"received  : {received!r} ({len(received)} chars)")
    print(f"elapsed   : {secs:.4f} s")
    print(f"throughput: {cps:.1f} char/s  ({bps:.1f} bit/s)")
    print(f"char error: {100*cer:.2f} %  (edit distance {dist})")
    print(f"bit error : {100*ber:.2f} %")
    print(f"goodput   : {cps*(1-cer):.1f} correct char/s")
    print(f"capacity  : {cap:.1f} bit/s (BSC estimate)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
