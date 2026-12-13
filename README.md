# Cache Covert Channel: Bandwidth vs. Error Rate

Measures how much information two cooperating processes can send each other through the shared CPU cache,
and how the error rate changes with the decode knobs and core placement.

## Setup
- CPU: Intel Core i7-1355U (13th gen, Raptor Lake), 2 P-cores + 8 E-cores, 12 MiB shared L3
- OS / kernel: Linux 6.8.0-149-generic
- Compiler: gcc (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
- Conditions: 
    - AC is not plugged in
    - CPU governor is set to `performance` on all cores.
    - Background load normal user applications (web browser, texting app, text editor...)

## Method
### What is shared 
In `src/common.*`. Inspired by Flush+Reload attack setup.

Shared `mmap` physical pages between two process: sender and receiver — that get pinned to different cores in different setup. These physical pages acted like a shared library or file. 

When sender wants to send a bit, it continously loads / hammering (bit 1) on the cache line, keeping it hot. Receiver flushes the cache line and reloads it to time a hit vs. a miss. 

### How the threshold is chosen
In `src/calibration_xcore.c`

`fork()` two process. Parent probes, forked child keeps the line hot, each pinned to its own core. A control byte switch child process from hammering the targets (hit samples), and leaving it alone (miss samples). 

The data points are sorted and plot on a map. Then a threshold is determined by choosing `t` that misclassifies the fewest samples, denotes by cost function `err`

Threshold `t` classifies a sample as a hit if `cycles` <= `t`, a miss otherwise.

```
err(t) = #hits above t + #miss at or below t
```

As in the setup, I achieve a clean threshold at `193` TSC cycles separate hits vs. miss:

![](plots/xcore_calibration.png)

Unrelated, there is also a script `src/calibration.c` measures cache time hit vs miss on L1 cache shared by the same process.

### How does sender/receiver sending bit and stay synchronized
In `src/sender.c` and `src/receiver.c`

The shared `mmap` pages memory layout as below:
| Page   |                  Purpose                     |  
|--------|----------------------------------------------|
|  0     | presence (sender → receiver)                 |
|  1     | ack (receiver → sender)                      | 
| 2..257 | data slot for character `c` = page `2 + c`   | 

Page 0 and 1 is used as a synchronization primitive for sender/receiver.

Starting from page 2, when a sender wants to send a character `c`, they will heat up the shared L3 cache line by hammering on page `2 + c`. Receiver detects that by flush the line and traversing through all 256 pages — the page that shown as a hit is the one sender sent, which corresponding to character ASCII `page - 2`.

Presence and ack drive a four-phase handshake, so each character is delivered exactly once. Every edge is debounced: a line only counts as hot (or cold) after `HOT_STREAK`/`COLD_STREAK` consecutive probes agree, which rejects single-sample cache noise.

```mermaid
sequenceDiagram
    participant S as Sender (core A)
    participant R as Receiver (core B)

    Note over S,R: character c → data slot page 2+c

    S->>R: hammer data slot 2+c, raise presence
    Note right of R: presence hot?<br/>decode: flush 256 slots,<br/>reload, hottest slot = c
    R->>S: raise ack
    Note left of S: ack hot? stop hammering,<br/>drop presence
    S-->>R: presence goes cold
    Note right of R: presence cold? drop ack
    R-->>S: ack goes cold
    Note left of S: ack cold? ready for next char
```

## Experiments
1. Threshold calibration: hit vs. miss latency histogram
2. Tunable sweep: how throughput and error rate trade off against the decode knobs (debounce streak length, voting rounds, probe window)
3. Core placement: same physical core (SMT siblings) vs. different cores (shared L3), P-core vs. E-core

## Results

All numbers are means over 3 runs of an 85-char message. Three settings on the receiver trade speed for reliability:

- **window** — how long the receiver waits before checking whether a line is hot. Longer is more reliable but slower.
- **streak** — how many checks in a row must agree before it trusts a line as hot or cold.
- **rounds** — how many times the receiver re-reads each character and takes a majority vote.

![bandwidth vs. error rate](plots/bandwidth_vs_error.png)

Core placement, with the settings fixed at window 10 µs, streak 3, 5 rounds. All work over shared L3; P ↔ E is slowest and noisiest.

| Placement | char/s | Char err |
|-----------|-------:|---------:|
| Two P-cores (core 0 ↔ core 2)     | 825 | 2.35 % |
| SMT siblings (core 0 ↔ core 1)    | 850 | 0.78 % |
| P-core ↔ E-core (core 0 ↔ core 4) | 785 | 3.53 % |

Changing one setting at a time, cores 0 ↔ 2. Streak length affects throughput the most, rounds next, and the probe window barely matters.

| Knob | Setting | char/s | Char err |
|------|--------:|-------:|---------:|
| Debounce streak | 1 | 1708 | 1.18 % |
| | 2 | 1173 | 0.00 % |
| | 3 | 921 | 1.18 % |
| Voting rounds | 1 | 1346 | 0.00 % |
| | 3 | 1090 | 0.39 % |
| | 5 | 942 | 0.39 % |
| Probe window (µs) | 2 | 980 | 0.39 % |
| | 10 | 931 | 0.00 % |
| | 40 | 896 | 0.00 % |

Fastest clean config was streak 2, ~1170 char/s at 0 % error. Streak 1 is faster (~1700 char/s) but starts dropping characters.

## Limitations
- Measured on a normal desktop with background load instead of an isolated machine, with 3 runs each — the numbers are ballpark and not precise.
- Numbers only hold under the `performance` governor — it reverts to `powersave` on reboot, which widens the hit/miss spread.
- One machine only (i7-1355U) — threshold and bandwidth differ on other CPUs.

## Build & run
```
make
./scripts/run_sweep.sh
```
