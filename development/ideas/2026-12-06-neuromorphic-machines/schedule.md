---
title: Machines that compute with spikes — the schedule
status: seed
date: 2026-12-06
---

# Machines That Compute with Spikes: The Schedule

*Part of the record [Machines that compute with spikes](../2026-12-06-neuromorphic-machines.md); the design it schedules is [design.md](design.md), cited below as "design §n". Thirteen phases (0–12), twelve milestones (M0–M11) and five gates at which the user decides. No calendar is promised. Sizes are in working sessions and are indicative: the user's review at each gate sets the real pace.*

## 1. How the Schedule Is Built

- **A thin vertical slice first.** By Milestone M4 one network goes end to end: described, deployed, run at the transaction level on a reference machine, compared with `snn`, and given an energy profile with its intervals. Depth (cycles, distribution, register transfer, silicon) comes after the slice has shown where it is needed. This is the order physical computing followed: a minimal pipeline on each substrate before compilers.
- **Gates.** Five points at which work stops until the user has decided:
  - **A**, placement and scope, before any code;
  - **B**, the machine description and the reference machine;
  - **C**, the slice, the energy model and its outputs;
  - **D**, the route to register transfer;
  - **E**, devices and fabrication, which cost money.
- **Each phase ends green.** Its checks pass in the whole run and in each domain's run alone with its down-set (`check-alone.mjs`). Each commit carries its release notes (CLAUDE.md §6.4). Submodules are committed first in the order of CLAUDE.md §6.7, calx before this repository. Nothing is pushed without the user's agreement.
- **Sizes.**
  - **S:** part of a session.
  - **M:** about one session.
  - **L:** two to three sessions.
  - **XL:** four or more.

  A session means a long working session of the kind the infrastructure's other works were built in.

## 2. The Phases at a Glance

| Phase | What | Size | Needs | Gate after | Milestone |
|---|---|---|---|---|---|
| 0 | Decisions and the survey | M | — | **A** | M0 |
| 1 | Foundations: calx's discrete-event kernel, graph partitioning, bounds of assignment | L | 0 | — | M1 |
| 2 | The domain's core: the machine description, arithmetic, energy, the functional level L1 | L | 1 | **B** | M2 |
| 3 | Transactions: the reference machine at L2 with its energy | L | 2 | — | M3 |
| 4 | The bridge: a network deployed end to end | L | 3 | **C** | **M4 (the slice)** |
| 5 | Cycles: L3, transactors and mixed levels | XL | 4 | — | M5 |
| 6 | Distribution: processes and machines | M–L | 5 (1 for the kernel) | — | M6 |
| 7 | Presets after published machines, and validation | L | 4, better after 5 | — | M7 |
| 8 | Exploration of the design space | M–L | 4, confirmed with 5 | — | M8 |
| 9 | Register transfer: the IR, its interpreter and emitter, L4 | XL | 5 | **D** before | M9 |
| 10 | Synthesis and calibration on an open process: L5 | L–XL | 9 | **E** (devices) | M10 |
| 11 | The work and the API (11a a first viewer after C; 11b the full work) | M + L | 4; 8 for 11b | — | M11 |
| 12 | Extensions | open | as each needs | — | — |

To the slice (Phases 0–4) is about nine to thirteen sessions. To cycles, distribution, presets and exploration (Phases 5–8) is about eight to fourteen more. To register transfer and silicon (Phases 9–10) is about seven to twelve more.

## 3. The Phases

### Phase 0. Decisions and the Survey (M; Gate A)

**Aim.** Settle where the work lives and what it covers, and know the field before writing it.

**Deliverables.**

1. **The user's answers to Gate A** (design §17, items 1–7).
2. **A survey.** It goes in `research/literature/reports/Neuromorphic machines, their simulation and their energy.md`, in five parts written in parallel, every reference checked against Crossref or its publisher and marked so.
   - *Part 1, neuromorphic machines.* For each published machine:
     - cores, time-multiplexing, neuron and synapse models and their arithmetic;
     - synapse formats, routing scheme, topology, synchronisation, learning;
     - published energy per operation and workload figures, with their conditions;
     - what is public and what is under agreement.
   - *Part 2, simulation methodology.* DEVS and Parallel DEVS; conservative and optimistic synchronisation with lookahead; SST's components, links and partitioning; gem5, SystemC and TLM-2.0; network simulators (BookSim 2, Garnet, Noxim); statistical sampling; FPGA-accelerated simulation. Which of these could sit behind calx's interface, and why the design prefers its own small kernel (or does not).
   - *Part 3, energy and area.* Accelergy and Timeloop, CACTI, McPAT, ORION, DSENT, reference tables (Horowitz), scaling equations; the methods of published SNN accelerator estimators.
   - *Part 4, deployment.* NIR and its primitives; Lava, PyNN and the vendors' toolchains (public parts); partitioning, placement and routing of spiking networks, and routing-table compression; quantisation of spiking networks; NeuroBench.
   - *Part 5, from description to silicon.* The Y-chart and refinement; Chisel, SpinalHDL, Amaranth and CIRCT; Verilator; Yosys, OpenROAD, OpenLane and OpenRAM; the open processes (SKY130, GF180MCU, IHP SG13G2); formal verification (SymbiYosys); shuttles available now and what they cost.
   - *Each part* ends with a table of licences of every tool and code base it names, and what the design should take from it.
3. **ADR 0216** (number as free at the time), *proposed*: placement, names, the levels, the invariants (design §14), the gates. Calx's own decision record for the kernel and partitioning, also *proposed*.

**Checks.** None (no code).

**Exit.** Gate A answered; ADR and calx's record accepted by the user; survey written.

### Phase 1. Foundations: The Kernel, Partitioning and Bounds (L)

**Aim.** The general methods first, in calx (design §9.1, §10.5, §12.3), so that the domain writes none of its own.

**Deliverables (calx; names provisional, calx's decision).**

- **`compute/simulation/`:**
  - `devs.hpp`: atomic and coupled Parallel DEVS models, confluent transitions, actions emitted with transitions;
  - `queue.hpp`: event queues, a heap first;
  - `kernel.hpp`: the sequential kernel, with the total order (time, class, source, sequence);
  - `parallel.hpp`: logical processes, channels with lookahead, conservative windows, a thread executor;
  - `checkpoint.hpp`: saving and restoring a kernel's state.
- **`numerics/optimisation`:**
  - `partition.hpp`: multilevel capacitated partitioning with Fiduccia–Mattheyses refinement, several capacities per vertex, deterministic;
  - `qap.hpp`: the Gilmore–Lawler bound on the Hungarian method, and exact quadratic assignment for small n.
- **Queue closed forms** (M/M/1, M/D/1, tandem and Jackson networks), in the checks, or in tyche's `processes` if tyche agrees (design §12.3).

**Checks.**

- `check_devs`: closure under coupling, nested against flattened on random hierarchies (P1).
- `check_queues`: simulated mean waits against M/M/1, M/D/1 (Pollaczek–Khinchine) and a Jackson network, within statistical tolerance at fixed seeds.
- `check_parallel`: bit-identical traces on 1, 2, 4 and 8 threads and random partitions (P2); a zero-latency channel across a cut refused; checkpoint and restore equal to an uninterrupted run.
- `check_partition`: exact optima by enumeration on small graphs; known bisections of grids; capacities never exceeded; the same partition on every run.
- `check_qap`: the bound never above the optimum by enumeration; equal on instances where it is tight.

**Exit (M1).** Calx's suites green; its decision record accepted; release notes in calx and here.

### Phase 2. The Domain's Core (L; Gate B)

**Aim.** Found the domain with what every later level needs: the description, the arithmetic, the energy account, and the functional level that is everyone's reference (design §2–§6, §8).

**Deliverables (`domains/computer-engineering/`).**

- **The domain's skeleton:** `README.md`, `module.json` (field, draft, foundations calx, morphe, physis, tyche, later heuresis and kategoria), `CMakeLists.txt`, `tests/run-tests.mjs`, and `theory/machines-levels-and-energy.md`. The theory note states design §3 and proves P1, P3, P4, P5, P7 and P9.
- **`description`:**
  - the grammar of machine descriptions in BNF on morphe, and `noetarium.machine/1` in JSON;
  - generators (array, mesh, torus, tree, ring, hierarchy);
  - elaboration;
  - admission: types, guarded loops, synchronisers, capacities, coefficients present; refusals with line and reason.
- **`arithmetic`:** fixed-point formats and their operations in every rounding and saturation mode, stochastic rounding, LFSRs and counters; held to morphe's exact rationals.
- **`energy`:**
  - actions and coefficient tables with value, interval, unit, source, grade, node and operating point;
  - the energy measure on events and residences;
  - pushforwards;
  - recosting by dot product;
  - exact bounds;
  - a first reference table of grade C at a generic node, every entry sourced.
- **`neuromorphic` at L1:**
  - the neuron-program language (grammar, typing against an engine's declared operations, a bit-exact interpreter, counts of operations);
  - synapse formats (dense rows, sparse rows, shared weights, procedural);
  - accumulator rings with wrap or saturate;
  - axon and output tables;
  - the functional step;
  - saturation detected and reported.
- **A first reference machine,** `reference-1`, described: generic, with parameters chosen to span the published machines, at L1 only for now.

**Checks.**

- The grammar and JSON round-trip; every admission rule refused when broken.
- Fixed-point operations against exact rationals in every mode; LFSR periods for maximal polynomials.
- A CUBA LIF neuron program against the closed-form trajectory of its quantised filter; in "ideal arithmetic", against the exact propagator.
- Energy totals conserved across every pushforward (P3); bounds attained at the corners (P4); recost equal to recount.
- A saturating accumulator: a constructed run in which the order of arrivals changes a spike is detected and reported (P5's hypothesis).

**Gate B.** The user reviews the grammar of machine descriptions, the neuron-program language and `reference-1`.

**Exit (M2).** The domain's suite green alone; Gate B passed.

### Phase 3. Transactions: The Reference Machine at L2 (L)

**Aim.** A whole machine with time and energy: cores, memories, routers, links, controllers and chips (design §6–§8, §9).

**Deliverables.**

- **`memory` at L2:** service times, ports and banks as resources, energy per access and leakage.
- **`interconnect` at L2:**
  - topologies with their invariants;
  - packets and flits;
  - routing by dimension order, multicast tables with key and mask and a default route, and destination lists;
  - routers as queues with service times;
  - links on chip by length, links off chip by serialisation;
  - channel dependency graphs and deadlock admission.
- **`neuromorphic` at L2:** the core's units as resources with service times and actions; the controller's phases; the barrier protocol as traffic; the power manager with power states and transitions.
- **`simulation`:**
  - binding descriptions to calx's kernel, with levels per component;
  - probes of both kinds;
  - the run's record;
  - outputs: spikes in `snn`'s form, `noetarium.energy-profile/1`, and Chrome trace-event JSON per step.
- **`reference-1`** complete at L2: one chip as a mesh of tiles, then a 2 × 2 system of chips.

**Checks.**

- **Closed forms (P10):** mean distance on k × k meshes; zero-load latency; the bisection bound approached under uniform traffic; M/D/1 at one router fed by Poisson traffic.
- **Deadlock (P6):** admission refuses cyclic channel dependency graphs; a cyclic configuration forced into simulation deadlocks, while dimension order does not.
- **Spikes:** L2 equal to L1 on hand-made spike patterns under barrier semantics (P5).
- **Energy:** totals equal the counts priced by the table; static energy equals power times residence; recosting holds.
- **Determinism:** identical runs on 1–8 threads (P2, now on machines).

**Exit (M3).** `reference-1` runs synthetic traffic and hand-placed networks at L2, with profiles by component, category, time and step.

### Phase 4. The Bridge: A Network Deployed End to End (L; Gate C)

**Aim.** The slice: a spiking network from `snn` compiled to an image, run on `reference-1` at L2, compared with `snn`, and given its energy (design §10).

**Deliverables (`domains/neuromorphic-computing/`, bridge at height 1 over neuroscience and computer engineering).**

- **The domain's skeleton,** and its theory note `theory/deploying-spiking-networks.md`, proving P7 and P8.
- **`network`:** the network IR from `snn`'s JSON specification, connection rules symbolic until expanded.
- **`lowering`:**
  - discretisation by exact propagators;
  - quantisation by declared rules, with the bound ē of P7 recorded per population;
  - delays onto slots;
  - legalisation with refusals named;
  - lowering to neuron programs.
- **`mapping`:**
  - partitioning on calx;
  - placement, greedy then heuresis's search, with the Gilmore–Lawler bound;
  - multicast trees and routing tables with compression;
  - memory layout;
  - the bound of P8 reported.
- **`deployment`:** the image `noetarium.deployment/1`, its loading into a machine and its readout.
- **`squares`:**
  - L1 against the quantised network, spike for spike;
  - the quantised network against L0 within tolerance;
  - every disagreement placed within ē of threshold (P7);
  - spike-train distances, rate statistics and admission.
- **`benchmarks`:** Brunel's network scaled to fit `reference-1`, a synfire chain, and a small network from NIR. NIR is converted at the edge by `data/formats/nir.py`, with the source and licence of each network recorded.
- **A record,** `research/experiments/2026-12-..-a-first-deployment/`: the slice's runs, profiles and figures. Its pictures go in the gallery.

**Checks.**

- Ideal arithmetic: L1 on the image equal to `snn` spike for spike on Brunel's network at small scale.
- Quantised: every disagreement within ē of threshold.
- Every route reaches every target exactly once; tables fit; images round-trip.
- The energy of the deployment's run conserved across its profiles; P8's bound below every mapping found.

**Milestone M4.** Brunel's network, deployed on `reference-1` and run at L2: its spikes are compared with `snn`'s, and its energy is profiled by component, category, step, population and spike, with intervals and grades.

**Gate C.** The user reviews the slice: the energy model and its tables, the outputs and how they read, and what to deepen first. Phase 11a may then begin beside Phase 5.

### Phase 5. Cycles: L3, Transactors and Mixed Levels (XL)

**Aim.** The fine grain: the reference machine clock by clock, mixed with L2 where scale demands (design §4, §7.5, §9.5).

**Deliverables.**

- **`interconnect` at L3:** routers with virtual channels, credits, wormhole switching, separable allocators with round-robin arbiters, and pipelines with merged or speculative stages; synchronisers between clock domains.
- **`memory` at L3:** banks, ports and conflicts.
- **`neuromorphic` at L3:** the neuron engine's pipeline, the synapse path, and the controller's state machine; power gating with wake-up latencies.
- **Idle skipping,** with the clock charged by declared gating (P9).
- **Transactors** between L2 and L3 for every channel type.
- **VCD output** for chosen components.

**Checks.**

- Spikes at L3 equal to L2 and L1 (P5).
- Idle skipping leaves traces bit-identical; energy differs exactly by the clock term (P9).
- Zero-load latency exact in cycles; latency–throughput curves within tolerance of BookSim 2's for the same meshes, routing, virtual channels and buffers. The fixtures are made once by running BookSim 2, with their source and date.
- A component wrapped in transactors equal to its L3 counterpart on observable traces.
- Deadlock tests repeated at L3.

**Exit (M5).** `reference-1` at L3 for a tile or a chip, mixed with L2 for the rest; L2's timing calibrated against L3, with its error reported.

### Phase 6. Distribution (M–L)

**Aim.** The simulator across processes and machines (design §9.4).

**Deliverables.**

- **A process executor** for calx's kernel. The transport (sockets, or MPI behind calx's interface) is chosen in the phase by what the survey found and what the machines have.
- **Logical processes by chip.**
- **Checkpoints across processes.**
- **A scaling study** on the development machine, optionally across it and the user's server, recorded in `research/experiments/`.
- **Optional, the neuroscience domain's decision:** `snn`'s distributed runs on the same kernel.

**Checks.** Traces identical between one process with one thread and N processes with M threads each (P2); checkpoint and restore across processes equal to an uninterrupted run.

**Exit (M6).** A 2 × 2 system of chips runs as four processes with the same trace as one.

### Phase 7. Presets After Published Machines (L)

**Aim.** Show the description is general and the energy account credible, on machines whose figures are published (design §6, §15).

**Deliverables.**

- **Presets from public papers only,** each saying it is a reading, not the chip. As the survey and the user choose, for example:
  - a crossbar machine with a global tick, after TrueNorth;
  - a microcoded mesh with barriers and graded spikes, after Loihi and Loihi 2;
  - a multicast-routed machine of software neurons, after SpiNNaker;
  - a small single-core machine with published 28 nm figures, after ODIN.
- **A record** in `research/experiments/` comparing each preset's figures with the published ones, workload by workload, and saying what does not reproduce and why.

**Checks.** Each preset admitted; its published neuron dynamics reproduced at L1 where the papers state them; its energy per synaptic operation and its workload figures within a stated tolerance of the papers, or a stated reason.

**Exit (M7).** At least two presets reproduced, or their departures explained.

### Phase 8. Exploration of the Design Space (M–L)

**Aim.** Search machines and mappings together, and say what the result turns on (design §11.2).

**Deliverables.**

- **`exploration`:** the design space as heuresis's typed spaces (core size, multiplexing, synapse format, memory, topology, virtual channels, buffers, flit width, routing, clock, voltage, power management); objectives of energy, step length and area; fronts by NSGA-II or III; quality-diversity over kinds of machine.
- **Sensitivity** by tyche's Sobol' and Morris methods over the coefficient intervals; fronts robust over the intervals.
- **A record** in `research/experiments/`: fronts over the benchmarks, confirmed at L3 at chosen points.

**Checks.** Fronts are non-dominated against brute force on small spaces; Sobol' indices on the energy functional match their closed form, since energy is linear in the coefficients (P3).

**Exit (M8).** Fronts of machines for the benchmarks, with the coefficients they turn on named.

### Phase 9. Register Transfer: L4 (XL; Gate D Before)

**Gate D.** The route to register transfer: our IR (recommended, design §11.3), Amaranth, Chisel or CIRCT, decided on the survey's Part 5 and on Phases 5–8.

**Deliverables (`rtl`, if our IR).**

- The register-transfer IR (modules, ports, registers, wires, memories, bit-vector expressions), with its formal semantics in the theory note.
- A C++ builder, an interpreter usable as L4 inside the simulator, and a SystemVerilog emitter.
- L4 versions of the reference tile's router, core and controller.
- A co-simulation harness, with Verilator run at the edge (in `research/` or a work's tools), its version recorded.

**Checks.**

- The L4 interpreter cycle for cycle against L3 on the same stimulus.
- The emitted SystemVerilog, simulated by Verilator, cycle for cycle against our interpreter. This runs where Verilator is installed, and its fixtures are kept otherwise.
- Testbenches generated from L1 pass.
- One L4 tile among L2 tiles through transactors gives the machine's spikes.

**Exit (M9).** The reference tile in register transfer, held to L3 and to Verilator.

### Phase 10. Synthesis and Calibration: L5 (L–XL; Gate E for Devices)

**Deliverables.**

- **Synthesis and place-and-route** of the reference tile: Yosys, then OpenROAD or OpenLane, on one open process (SKY130, GF180MCU or IHP SG13G2, as the survey advises), with SRAM from OpenRAM where available.
- **Measurements:** area, maximum frequency, and power from L4's switching activity.
- **Calibration:** coefficient tables of grade A for that node and operating point, written back (design §11.6); the analytic estimators' errors measured.
- **A record** in `research/experiments/`.
- **Under Gate E only:** an FPGA prototype through an open flow and `observation/`, held to L1.

**Checks.** Gate-level simulation of the synthesised tile equal to L4 on the stimulus; timing closed at the reported frequency; the recalibrated machine's energy recomputed from the new tables by dot product, equal to a fresh run (P3).

**Exit (M10).** The loop is closed: a tile designed in the description, refined to gates, and its own numbers returned to the description's energy tables.

### Phase 11. The Work and the API (11a: M; 11b: L)

- **11a, a first viewer, after Gate C.** One page showing a run's floorplan with activity per step, its energy by component and category, its power trace and step timeline, and the mapping of populations onto cores. It may be a view of the Spiking Simulator or the first page of the new work, as the user chooses.
- **11b, the work.** Its name, colour and port are the user's (9270 is free). The page holds:
  - machine descriptions edited, with admission's answers;
  - networks deployed;
  - runs at a chosen level;
  - the network on chip animated over a step;
  - energy as a sunburst and a power trace with intervals and grades;
  - the critical core of each step;
  - fronts of exploration;
  - squares of deployment.

  It needs the API's composition (`api/cpp/science/machines.hpp`, `science.machines`) and the visualization layer's `machines/`. It is warm and humane, as CLAUDE.md §6.8 asks, not a dashboard.
- **Checks.** The API's checks; the page driven in headless Chrome by day and by night.

**Exit (M11).** The work runs on the user's computer with the slice's example and a preset.

### Phase 12. Extensions (Open)

Each extension is taken up at the user's word, in an order they choose:

- **Learning:** on-chip learning engines (design §6.5).
- **Other cores:** analogue and mixed-signal cores with mismatch, with physical computing's `analogue-electronics` family; resistive crossbars that compute in place, with its `memristive` family (design §6.9).
- **Heat and materials:** a thermal model on physis's heat conduction, with leakage iterated to a fixed point; embodied energy and carbon of the die, with industrial ecology's life-cycle assessment (design §8.9).
- **Proof and general cores:** formal verification by SymbiYosys; a RISC-V instruction-set simulator for management cores (design §6.8).
- **Speed:** statistical sampling of detailed intervals; optimistic synchronisation if a machine's lookahead is poor; the simulator on calx's GPU backend when it exists.
- **Other machines:** systolic arrays and GPUs as device models for calx's backends.

## 4. Dependencies

```
            ┌──────────── Phase 0 (Gate A) ───────────┐
            ▼                                          │ survey informs all
        Phase 1 (calx)                                 │
            ▼                                          │
        Phase 2 ─── Gate B                             │
            ▼                                          │
        Phase 3                                        │
            ▼                                          │
        Phase 4 ─── Gate C ═══ M4 the slice            │
            ├──────────────┬──────────────┬────────────┤
            ▼              ▼              ▼            ▼
        Phase 5        Phase 7        Phase 8      Phase 11a
            ├──────┐       │              │
            ▼      ▼       ▼              ▼
        Phase 6  Gate D ── Phase 9    Phase 11b (after 8)
                           ▼
                       Phase 10 ─── Gate E (devices)
                           ▼
                       Phase 12 (open)
```

## 5. Milestones

| Milestone | Exit criterion |
|---|---|
| M0 | Gate A answered; ADR 0216 and calx's record accepted; the survey written |
| M1 | Calx's kernel deterministic across threads and partitions; partitioning and bounds checked |
| M2 | A machine described and admitted; neuron programs bit-exact at L1; Gate B passed |
| M3 | `reference-1` at L2 with time and energy on synthetic traffic, closed forms held |
| **M4** | **The slice:** Brunel's network deployed, run, compared with `snn`, profiled with intervals; Gate C passed |
| M5 | `reference-1` at L3, spikes equal to L2, latency against BookSim 2, mixed levels |
| M6 | A system of chips across processes with the same trace as one process |
| M7 | Presets after published machines reproduce their figures, or say why not |
| M8 | Fronts of machines robust over coefficient intervals, confirmed at L3 |
| M9 | Gate D passed; the reference tile in register transfer, held to L3 and Verilator |
| M10 | The tile synthesised on an open process; grade-A tables written back |
| M11 | The work |

## 6. What Can Run in Parallel

- **The survey and Phase 1.** The survey (agents) runs beside Phase 1 once Gate A has settled placement. The kernel does not depend on the survey's details, beyond the choice between our own kernel and SST's behind calx's interface, which the design leans on but Part 2 may revise.
- **After the slice.** Phases 5, 7, 8 and 11a branch independently.
- **Phase 6** may begin once calx's kernel has its thread executor (Phase 1), since its process executor is calx's. Its check on machines waits for Phase 3.

## 7. The First Steps After Gate A

In order, each committed green:

1. **Records.** ADR 0216 (*proposed*) and calx's decision record.
   - README §4: rows for `computer-engineering` (Engineering) and `neuromorphic-computing` (a bridge).
   - CLAUDE.md, in the same change, as §6.5 asks: §1 a bullet for the two domains, §3.2 the order, §5 the layout.
   - The domains' READMEs and `module.json`, and the ideas index.
2. **The kernel.** Calx `compute/simulation/devs.hpp`, `queue.hpp` and `kernel.hpp`, with `check_devs`.
3. **Queues.** Their closed forms in `check_queues`.
4. **Parallel runs.** The thread executor with conservative windows, with `check_parallel` (P2).
5. **Partitioning and bounds.** Calx `partition.hpp` and `qap.hpp`, with their checks.
6. **Arithmetic.** The domain's skeleton and `arithmetic`, fixed point and LFSRs held to exact rationals.
7. **Neuron programs.** The language's grammar, typing and interpreter, with the CUBA LIF against its closed form.
8. **The description.** A first grammar of machine descriptions and `reference-1` written in it; these go to Gate B.
9. **Energy.** `energy`: tables, the measure, pushforwards, intervals (P3, P4).
10. **The functional level.** L1's functional step on `reference-1`, with saturation detected.

## 8. Risks to the Schedule

| Risk | Effect | Answer |
|---|---|---|
| The survey finds an open kernel (SST's core) that could sit behind calx's interface | Phase 1 changes | Decide at Gate A's close. The design prefers its own small kernel for header-only C++20, exact determinism and checks of its own; the survey may show otherwise |
| L3 is slower than hoped | Phase 5 cannot run useful networks | Mixed levels (design §4.2), idle skipping, sampling (Phase 12) |
| Published figures are too sparse to validate presets | Phase 7 thin | Validate what is published; say what is not; lean on our own synthesis (Phase 10) |
| The register-transfer route costs more than its worth | Phase 9 stalls | Gate D chooses after Phases 5–8; a borrowed HDL remains possible |
| EDA tools are heavy to install | Phases 9–10 delayed | Run only at the edge, pinned by version; the core never needs them |
| Scope grows (every machine, every level) | Nothing finishes | The slice first; L3 and L4 for `reference-1` only; presets as parameters, never code paths |
| Other sessions edit calx or the README concurrently | Conflicts | Read before editing; commit calx first, then the pointer; keep each change to one concept |

## 9. Records Kept as the Work Goes

- **Decisions:** ADR 0216 for placement, levels and invariants; one ADR per gate's decision where it shapes structure (B: the description language; D: the register-transfer route; E: devices). Calx's records for the kernel and partitioning.
- **Theory notes:** `domains/computer-engineering/theory/machines-levels-and-energy.md` and `domains/neuromorphic-computing/theory/deploying-spiking-networks.md`. A note for the register-transfer IR's semantics in Phase 9.
- **Experiments:** one record per milestone that produces figures (M4, M5, M6, M7, M8, M10), each with its runs' digests, so that every figure can be made again.
- **Glossary:** DEVS's symbols, the levels, ē, the energy measure and its pushforwards, the grades.
- **Release notes:** at each commit, in each repository committed.
- **This record:** marked *promoted* in part as each phase's substance moves into a module, with links left behind.
