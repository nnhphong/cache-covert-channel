# Cache Covert Channel: Bandwidth vs. Error Rate

Measures how much information two cooperating processes can send each other through the shared CPU cache,
and how the error rate changes with bit period and core placement.

## Setup
- CPU: Intel Core i7-1355U (13th gen, Raptor Lake), 2 P-cores + 8 E-cores, 12 MiB shared L3
- OS / kernel: 6.8.0-149-generic
- Compiler: gcc (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
- Conditions: <fill in: AC power, governor, background load>

## Method
<fill in: what is shared, how a bit is encoded, how the receiver decodes it, how the threshold was chosen, how sender/receiver stay synchronized>

## Experiments
1. Threshold calibration: hit vs. miss latency histogram
2. Bit-period sweep: bandwidth vs. error rate
3. Core placement: same physical core (SMT siblings) vs. different cores (shared L3), P-core vs. E-core

## Results
<fill in: table + plots from `plots/`>

| Placement | Bit period | Raw bandwidth | Error rate | Capacity |
|-----------|-----------:|--------------:|-----------:|---------:|
|           |            |               |            |          |

## Limitations
<fill in: noise sources, what you could not control>

## Build & run
```
make
./scripts/run_sweep.sh
```
