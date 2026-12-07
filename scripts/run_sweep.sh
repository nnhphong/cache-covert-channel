#!/usr/bin/env bash
# Runs the bit-period sweep for each core placement and writes CSVs to results/.
set -euo pipefail
cd "$(dirname "$0")/.."
make -s

# TODO: CPU pairs to test (check `lscpu -e` for P-core / E-core / SMT sibling numbering)
# TODO: bit periods to sweep
# TODO: runs per configuration
