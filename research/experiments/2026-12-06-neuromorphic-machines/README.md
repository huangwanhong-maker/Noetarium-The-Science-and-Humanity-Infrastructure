# Brunel's Network on a Machine of 64 Cores: Exact at Two Levels, Packed Against Spread, and Where Its Energy Goes

*Status: draft (2026-12-06), with [ADR 0216](../../../development/decisions/0216-machines-that-compute-with-spikes.md) (proposed). Activity: research. Committed at the user's word; it awaits their review.*

This experiment deploys a spiking network of 2,500 neurons on the computer-engineering domain's reference machine and runs it at both of the machine's levels with its energy. It deploys the network twice, packed into as few cores as hold it and spread over nearly all of them, and runs each deployment as fast as the machine's barrier allows and in biological real time.

**Every number about energy rests on coefficients of grade C:** reference-1's table at 28 nm, each coefficient with its interval and its source in the survey's Part 3, §3.14. They are assumptions scaled from published figures, not measurements of any machine. What does not depend on the table is exact: spikes, counts of actions, step times in the machine's ticks, and the mapping's costs.

## 1. What Was Run

- **The network.** Brunel's model A at a fifth of its size: 2,000 excitatory and 500 inhibitory leaky integrate-and-fire neurons with delta synapses. Each neuron receives C_E = 200 and C_I = 50 synapses, 625,000 in all, with g = 5, η = 2, delays of 1.5 ms and dt = 0.1 ms. J is scaled to 0.5 mV so that C_E J is that of the full network (`networks::brunel` with `scale_weights`). That is the irregular regime, partly synchronous at this size.
- **The machine.** reference-1:
  - 8 × 8 cores at 1 GHz;
  - each core with one engine, 1,024 neurons, 32,768 synapse words and 16 delay slots;
  - weights in s3.12 and accumulators in s15.12, wrapping;
  - store-and-forward routers with XY multicast, links of 1 ns and 1 mm;
  - a controller that ticks when a counting termination detector says every delivery is in.
- **Two deployments,** by the bridge's `deploy`:
  - **packed:** the partitioner minimises Σ (λ − 1) within each core's own capacity, and so fills 20 cores;
  - **spread:** each core may hold at most 42 neurons and 10,500 synapse words. The 625,000 synapses then need at least 60 cores, and the partitioner uses 60, leaving 4 empty.
- **Four runs of each deployment, 2,000 steps (200 ms of the network):**
  - at L1;
  - at L2 on one thread;
  - at L2 in four logical processes, by bands of rows, on four threads;
  - at L2 with periodic ticks every 0.1 ms (biological real time) and with periodic ticks at the median quiescent step.
- **The statistical square.** Six realisations of the network's meaning in snn against six of the machine at L1, one second each, by Welch's t.

`run`: `cmake -S . -B <build> && cmake --build <build> --target experiment && <build>/experiment results`, then `python figures.py`. About three and a half minutes on four cores, three fifths of it the two mappings.

## 2. Results

### 2.1 The Two Levels Agree at Scale

In both deployments:

- L1 and L2 give the same 25,161 spikes, with 6,292,190 synaptic events;
- every core's count of every action is the same at both levels;
- L2 in four logical processes on four threads gives the same spikes, ticks, end and ledger as on one thread;
- no delivery was late and nothing saturated.

### 2.2 Packing Against Spreading

| | packed | spread |
|---|---|---|
| cores holding neurons | 20 (11 to 131 a core) | 60 (22 to 42 a core) |
| Σ (λ − 1), packets if every spike went once to each other core | 46,449 | 139,445 |
| unicast links (the quadratic assignment's cost) | 135,605 | 705,637 |
| its Gilmore–Lawler bound | 99,767 | 670,035 |
| links of the XY trees actually written | 48,317 | 146,262 |
| step, mean (99th percentile; longest) | 769 ns (1,258; 1,961) | 294 ns (499; 769) |
| speed against biological real time | 130 × | 340 × |
| energy as fast as the barrier allows | 622 µJ [254, 1,353] | 633 µJ [262, 1,354] |
| of which routers and links | 12.3 µJ | 24.0 µJ |
| of which residence in power states | 171.5 µJ | 159.2 µJ |
| energy per synaptic event, all of it (actions only) | 98.8 pJ (71.6) | 100.6 pJ (75.3) |
| energy in biological real time | 5,065 µJ | 5,097 µJ |
| the same with cores holding no neuron gated off | 2,426 µJ | 4,858 µJ |

- **The connectivity cost packs.** A random network has no structure for a partitioner to find. Packed into the 20 cores that can hold its synapses, nearly every neuron's targets touch all of them: Σ (λ − 1) = 46,449 against 2,500 × 19 = 47,500.
- **Multicast matters more than placement.** The XY trees use 2.8 times fewer links than unicast packed and 4.8 times fewer spread.
- **The quadratic assignment's bound is loose packed.** Its cost is 36% above its Gilmore–Lawler bound packed and 5% above it spread. It bounds unicast traffic, not the trees (the survey's Part 4, §4.7).
- **Spreading is faster for almost the same energy.** Spread over 60 cores, the step takes 2.6 times less time for 1.8% more energy. Routing doubles, but the run is shorter, so less is spent idling powered.
- **In biological real time it reverses.** The machine idles between ticks, and 91% of the energy is residence in power states. Packing, with the 44 empty cores gated off, halves it; spread leaves only 4 cores to gate off.

### 2.3 Periodic Ticks

With a tick at the median quiescent step, the two deployments behave differently:

- **Spread (282.5 ns).** Nothing was lost. 57,981 updates began before the previous step's deliveries were in, and the spikes are exactly those of L1. The 15-step delays absorbed the lag.
- **Packed (739.5 ns).** 7,540,600 weights arrived late and were lost. The network changed: its mean rate rose from 50.3 Hz to 82.5 Hz as balanced input went missing.

A machine with a periodic tick is exact while every core's backlog stays within the least delay. What decides that is the slowest core's sustained load, not the median step.

### 2.4 What to Calibrate First

In biological real time, packed, 78% of the width of the energy's interval [1,523 µJ, 16,587 µJ] comes from one coefficient: the power of a powered, idle core, 0.3 mW in [0.08, 1]. The router's idle power gives 15% more, and the synaptic operation 1.3%. As fast as the barrier allows, the clock of a busy core, synaptic operations, synapse reads and the drive's draws carry most of the energy.

The first coefficient worth a grade A, by synthesis on an open process, is a core's leakage (the survey's Part 5, §5.8).

### 2.5 The Machine Against the Network's Meaning

Over six realisations each, at one second, the machine against snn:

| | E | I |
|---|---|---|
| snn's mean rate | 48.10 Hz | 48.37 Hz |
| rate, machine less snn | −0.29 Hz (t = −0.29) | −0.19 Hz (t = −0.27) |
| mean CV, machine less snn | +0.007 (t = 0.49) | +0.013 (t = 0.59) |
| Fano factor, machine less snn | +1.57 (t = 0.31) | +0.57 (t = 0.77) |

No difference is detected. The test has no stated power, so this does not bound the difference (the survey's Part 4, §4.7).

### 2.6 The Simulator

On an Intel i7-11370H (four cores, eight threads), in a Release build with GCC:

| | packed | spread |
|---|---|---|
| mapping: partition and placement | 24.5 s | 99.8 s |
| L1, 2,000 steps | 1.07 s | 1.47 s |
| L2 on one thread | 1.50 s | 2.53 s |
| L2 in four logical processes on four threads | 1.60 s | 1.81 s |
| L2's events | 2.33 million | 6.11 million |
| its conservative windows, partitioned | 731,793 | 632,854 |

- **L1 runs the network about five times slower than biological real time** (200 ms in 1.07 s packed), some 5.9 million synaptic events a second on one thread.
- **L2 costs 1.4 to 1.7 times L1.** Its extra events are the routers' flits, and spread has three times as many.
- **Partitioning by rows gains only where the work is spread over the rows.** Spread, the 60 cores lie evenly over the four bands of two rows, and four logical processes run 1.4 times faster than one. Packed, 18 of the 20 cores lie in the lower two bands and the top band holds none, so four processes run slightly slower than one: they synchronise 731,793 times for about three events a window.
- **Mapping costs more than running.** The spread mapping takes as long as about 70 runs at L1, almost all of it the partitioner under tight capacities.

## 3. What It Does Not Show

- **No figure here is a measurement of any machine.** reference-1 is generic, and its coefficients are grade C.
- **Only one network.** A random network has no locality, so it shows the worst case of partitioning. Networks with structure (columns, layers) would separate the two deployments' traffic more.
- **No cycles.** L2 has unbounded buffers and no virtual channels or credits, so contention is store and forward with infinite queues. L3 is planned.
- **The real-time runs keep every core powered between ticks.** Gating is computed afterwards by linearity, without transition energies or break-even times (the survey's Part 3, §3.13).

## 4. Files

- `experiment.cpp`, `CMakeLists.txt`: the program.
- `figures.py`: the figures.
- `results/summary.tsv`: every number above.
- `results/steps-*.tsv`: each step's duration, the core that finished it and its spikes.
- `results/actions-*.tsv`: each action's count, energy and interval.
- `results/cores-*.tsv`: each core's neurons, spikes, energy and busy share.
- `results/width.tsv`: each coefficient's share of the interval.
- `results/statistics.tsv`: every realisation's rates, CVs and Fano factors.
- `figures/`:
  - `steps.jpg`: the step times;
  - `energy.jpg`: energy by action with intervals;
  - `cores.jpg`: the mesh by energy and neurons;
  - `width.jpg`: what to calibrate first;
  - `square.jpg`: the statistical square.
