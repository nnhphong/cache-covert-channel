#!/usr/bin/env python3
"""Compare sent vs. received bits; report raw bandwidth, bit error rate, and channel capacity.

Capacity of a binary symmetric channel: C = R * (1 - H(p)), where R is raw bit rate,
p is bit error rate, and H(p) = -p log2 p - (1-p) log2 (1-p).
"""
import math
import sys


def binary_entropy(p: float) -> float:
    if p <= 0.0 or p >= 1.0:
        return 0.0
    return -p * math.log2(p) - (1 - p) * math.log2(1 - p)


def capacity(raw_bps: float, ber: float) -> float:
    return raw_bps * (1 - binary_entropy(ber))


def bit_error_rate(sent: str, received: str) -> float:
    n = min(len(sent), len(received))
    if n == 0:
        raise ValueError("empty bit strings")
    errors = sum(a != b for a, b in zip(sent[:n], received[:n]))
    errors += abs(len(sent) - len(received))  # count missing/extra bits as errors
    return errors / max(len(sent), len(received))


if __name__ == "__main__":
    # TODO: read results/*.csv and print a summary table
    print(__doc__, file=sys.stderr)
