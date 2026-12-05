---
title: Machines that compute with spikes — the design
status: seed
date: 2026-12-06
---

# Machines That Compute with Spikes: The Design

*Part of the record [Machines that compute with spikes](../2026-12-06-neuromorphic-machines.md). Written on 2026-12-06, before any code, because the user asked that a "comprehensive design scheme and schedule" be put in files first. The schedule is [schedule.md](schedule.md). Nothing here is built and every name is provisional. The placement (§12) waits for the user's agreement (CLAUDE.md §6.5). The references in §18 were written from memory. The survey of Phase 0 checks each one before any module cites it, and a figure this design quotes is to be read again in its source.*

## 1. What Is Asked

### 1.1 Three Aims

The user asked for three things, in this order (the record, §1–§2):

1. **A simulator of hardware**, fine-grained, with simulated energy profiling, possibly as a distributed parallel computing architecture, mainly for spiking neural networks.
2. **Deployment**: spiking networks compiled onto that hardware and run there.
3. **Design**: from an abstract description of the hardware (its partitions, the communication between partitions, its model of energy, the components within a chip, its mechanisms of communication, its communication within a chip), a path toward the design of real hardware.

The three are one object seen three ways. A machine is described once. The simulator gives the description its behaviour, energy and time. The deployment gives it a program. The path to hardware gives it a form that can be built. The design below keeps all three on a single description, so that what is explored in simulation is what is built, and what is built is held to what was simulated.

### 1.2 Reading the Request

- **Fine-grained** is read in two directions. In structure: a machine is resolved to its cores, the units inside a core (neuron engine, synapse memory, accumulators, learning engine, controller), its memory banks and ports, its routers' buffers, allocators and crossbars, its links and its clock and power domains. In time: transactions first, then clock cycles, then register transfers. "Fine" is a level one chooses, not one fixed fineness (§4).
- **Simulated energy profiling** is read as energy attributed exactly to every event of a run and to every element of the network that caused it, with the source and uncertainty of every coefficient (§8). The simulator does not measure energy. It computes energy from a declared model, and must say so wherever a number is shown.
- **Distributed parallel computing architecture** is read both ways (the record, §4.5). The hardware simulated is distributed and parallel: many cores on a chip, many chips on a board, many boards. The simulator runs in parallel on threads, across processes and across machines. The design makes the two the same partition where it can (§2.5, §9.3).
- **Mainly for SNN** is read as neuromorphic machines first, without closing the description to other machines. A machine description that holds a neuromorphic core can hold a systolic array or a RISC-V core later. Calx's planned backends (GPUs, accelerators) would gain device models from the same domain.
- **Highly abstract** is read as a description in which every hardware decision the user listed is a declared parameter or a declared choice among alternatives, not code (§5).

### 1.3 What Exists Already

- **The neuroscience domain's `snn`** (ADR 0036): twenty-two neuron models as hybrid systems, plasticity, and a parallel engine that gives the same spikes on any number of threads. It synchronises threads in windows of the shortest delay, merges each window's spikes in the order (time, gid), and keys its random streams by purpose. It is the reference of meaning for every deployment (L0, §4). Its README lists "compilation to devices" and "distributed simulation across processes" as open.
- **Two seeds of 2026-10-23.**
  - The neuroscience idea [Spiking networks compiled to devices](https://github.com/huangwanhong-maker/neuroscience/blob/main/development/ideas/2026-10-23-spiking-networks-on-devices.md) asks for device-faithful models in fixed point on the chip's own step, placement by communication, and the simulator as the reference.
  - Calx's idea [Spiking networks and quantum trajectories as targets of the compiler](https://github.com/huangwanhong-maker/calx/blob/main/development/ideas/2026-10-23-spiking-and-quantum-targets.md) asks that events, sparse scatter and stateful edges be dialects of calx's IR from the start.

  This design takes both up and goes further: neither imagined the hardware itself being modelled.
- **The physical-computing domain** (ADR 0076):
  - the square that commutes within a tolerance (task, encoding, substrate, readout);
  - the cost of a verified result in energy and materials;
  - a pipeline after calx's and TVM's (task, IR, compiler, schedule, runtime, backend);
  - families of substrates, with a family's simulator as the reference its devices are held to.

  Deployment (§10) reuses the square, and the energy account (§8) is that domain's cost account made fine-grained. The two domains meet again at analogue and memristive cores (§6.9).
- **Calx's compute stack** is mostly planned: its IR, schedule, compiler and runtime have no content; its scheduler (a thread pool, task graphs, real-time scheduling with its simulation) and its CPU lanes are written. Calx also holds the Hungarian method, a knapsack by branch and bound and greedy submodular maximisation, all of which mapping uses (§10.5).
- **Other foundations this work uses:**
  - **heuresis:** search over typed spaces, many objectives, quality-diversity and surrogates, for mapping and for exploring the design space;
  - **kategoria:** symmetric monoidal theories and string diagrams, to answer claims about compositions;
  - **tyche:** Sobol' and Morris sensitivity, to say which energy coefficients matter;
  - **morphe:** acyclic relations, to decide deadlock freedom on channel dependency graphs; exact rationals, as the reference arithmetic for fixed point;
  - **physis:** units, and heat conduction for a later thermal model.

## 2. Principles

### 2.1 The Architecture Is Data, Interpreted Twice

A machine is a declared object, a *machine description* (§5), in a written form read by a grammar (BNF on morphe) and in JSON. It is in the spirit of kybernesis's architecture as data and thesmos's constitutions as data. The simulator elaborates it into running components, and the generator lowers it into register-transfer logic. A hardware fact that lives only in the simulator's code cannot reach the hardware, and one that lives only in the generator cannot be explored. So none is allowed to live only in either.

*Rationale.* Gajski and Kuhn's Y-chart (1983) keeps behaviour, structure and physical form apart at each level of abstraction. A design flow is a path through it. A description that holds structure at every level, behaviour at the level being simulated and a coarse physical form (the floorplan, which wire energy needs) is the object that the chart's path refines (§11.1).

### 2.2 Levels of Description, Each Refining the One Above

There are six levels, from the network's meaning to gates on silicon (§4). Each level k + 1 comes with an abstraction map α that carries its runs to runs of level k: it forgets cycles, internal transactions and the order of simultaneous events. The refinement check is α(run₍ₖ₊₁₎(x)) = run₍ₖ₎(x) on the observable events, for every test input x. It is exact where the semantics allow (§4.1) and within a declared tolerance where they do not. The check is code, and runs with the suites.

### 2.3 The Functional Model Is the Reference

Calx's CPU interpreter defines correct results, and a physical-computing family's simulator is the reference its devices are held to. In the same way, the machine's functional level (L1) is the reference every lower level and every device is held to, and `snn` (L0) is the reference of what the network means. A hardware block is correct when it reproduces L1, not when it looks plausible.

### 2.4 Energy Is a Measure on the Events of a Run

A run produces events. Each event carries its action, its component, its time and its cause: which spike, synapse, neuron and population it serves. Energy is a measure on that set of events, together with the intervals each component spends in each power state (§8.1). The measure is linear in the coefficients, so every profile is a pushforward of one measure. Recosting is a dot product, and bounds over uncertain coefficients are exact (§13, P3–P4).

### 2.5 The Hardware's Partitions Are the Simulator's Partitions

A machine is built of parts that communicate only over channels with a positive minimum latency: tiles over a network on chip, chips over serial links, boards over cables. A conservative parallel discrete-event simulation needs exactly that: logical processes that communicate only over channels whose minimum latency gives a lookahead. So the default partition of the simulation is the machine's own partition into tiles or chips, and the simulator's windows are those of the shortest latency across the cut. The Structural Simulation Toolkit (Rodrigues et al. 2011) works this way, and `snn` already does it with the shortest synaptic delay. The partition the user asked to describe, and the communication across it, are the partition and the communication the simulator runs on.

### 2.6 Determinism

The same machine, deployment, input and seed give the same trace, bit for bit, on any partition, any number of threads and any number of processes (§13, P2). The randomness of the simulator (input generators, sampling) comes from calx's keyed streams. The randomness of the machine (a neuron's stochastic threshold, a stochastic rounding) comes from the machine's own declared generators, linear-feedback shift registers or counters, modelled bit-exactly, because hardware randomness is part of what the hardware computes (§6.6).

### 2.7 Nothing Without Its Source

Every energy and area coefficient carries its value, an interval, its unit, its source with table or page, its grade, its technology node and its operating point. The grades:

- **A:** measured on silicon, or synthesised by us at that node;
- **B:** a published model or estimate;
- **C:** scaled from another node, assumed, or proposed by a model.

Every preset after a published chip says that it is our reading of published papers, not the chip. No vendor's non-public material is used. A number shown in a profile is shown with its interval and the grade of its weakest coefficient.

## 3. A Machine, Formally

The principal investigator reads abstract algebra and formal language theory fluently (CLAUDE.md §6.8), so the objects are stated precisely. The theory note of Phase 2 gives the proofs.

### 3.1 Time

Time is ℤ≥0 counted in a base tick, by default one picosecond, always an integer so that ordering is exact. A clock domain d has a period p_d and a phase. Its edges are the times {φ_d + n·p_d}. The machine's algorithmic timestep, where it has one, is a separate count, the step, carried by the machine's own controllers. It is not the simulator's time.

### 3.2 Port Types and Channels

**Definition 1 (port type).** A port type τ = (P_τ, w_τ, κ_τ) consists of:

- a payload set P_τ, a record type of fixed-width fields;
- a width w_τ in bits per beat;
- a discipline κ_τ ∈ {push, valid–ready, credit}: push carries no backpressure, valid–ready is a handshake, and credit counts the receiver's free buffers.

**Definition 2 (channel).** A channel c joins an output port of one component to an input port of the same type on another. It carries:

- a latency ℓ_c ∈ ℤ≥0;
- a throughput: one beat per k_c ticks of its domain;
- a length in the floorplan, from which its wire energy follows (§8.4);
- the clock domains of its two ends.

A channel whose ends lie in different clock domains passes through a synchroniser, a component of its own with its latency and energy. A channel whose ends lie in different partitions of the simulation must have ℓ_c ≥ ℓ_min > 0.

### 3.3 Components as Discrete-Event Systems

**Definition 3 (component).** A component kind at a given level is a Parallel DEVS atomic model (Zeigler, Praehofer and Kim 2000; Chow and Zeigler 1994)

  M = (X, Y, S, δ_int, δ_ext, δ_con, λ, ta),

with these parts:

- **inputs and outputs:** X and Y are bags of events on the input and output ports;
- **state:** S is a set of states;
- **transitions:** δ_int handles internal events, δ_ext external ones, and δ_con the two together;
- **output:** λ: S → Y;
- **time advance:** ta: S → ℤ≥0 ∪ {∞}.

It is enriched in two ways:

- **actions:** every transition emits a finite multiset of actions a ∈ A_M with arguments, such as bits read, hops or bits toggled. These are what energy is charged on (§8.1).
- **power states:** a map π_M: S → Σ_M into power states, such as {on, clock-gated, retention, off}.

A clocked component at L3 is the special case in which ta(s) is the time to its domain's next edge while it has work, and ∞ while it is idle and has no input pending (§9.5).

### 3.4 Composition, and the Condition of Guarded Loops

**Definition 4 (composite).** A composite is a Parallel DEVS coupled model: a set of named children, each a component or a composite, with external input couplings, external output couplings and internal couplings, each coupling a channel (Definition 2).

**Proposition (closure under coupling; Zeigler et al. 2000).** A coupled model of DEVS components is equivalent to an atomic DEVS model. A chip described as tiles of cores of units therefore has the same semantics however deeply it is nested, and the simulator may flatten the hierarchy or keep it.

**Well-formedness.** A composite is well formed when four conditions hold:

1. coupled ports have equal types;
2. **guarded loops:** every directed cycle of couplings has positive total latency, or passes through a component whose response to an input has positive time advance, so that there are no zero-delay loops;
3. every channel between clock domains passes through a synchroniser;
4. the declared resources fit their bounds.

Condition 2 is what makes a feedback loop meaningful in synchronous hardware: there is a register in every loop. It is decided on the graph of couplings. Rejecting a description, rather than simulating it to a deadlock, is the point.

### 3.5 Clock and Power Domains

A clock domain is a set of components with a common clock. A power domain is a set of components switched together between power states. Each transition between states has a latency and an energy, such as waking from retention, and is decided by a declared power manager. Both kinds of domain are partitions of the machine's components, and both are declared.

### 3.6 The Categorical Reading

Port types are objects and components are morphisms from their input types to their output types. Juxtaposition is the tensor and wiring is composition. Feedback is a trace, defined only on guarded loops. This is the setting of digital circuits as string diagrams in a traced monoidal category with delay (Ghica, Jung and Lopez 2017). Three claims can then be stated and handed to kategoria, whose symmetric monoidal theories and string diagrams answer them:

- a description is well formed;
- two descriptions are the same diagram up to isomorphism;
- the abstraction maps between levels respect composition, so that the abstraction of a composite is the composite of the abstractions.

Energy is not a functor on morphisms. It is a measure on runs. But it is additive under composition: the energy of a run of a composite is the sum over its children's events and states. That additivity is what makes attribution exact.

### 3.7 Runs, Abstraction Maps and Refinement

A run of a machine on an input is a timed trace: events with their times, actions and causes, and each component's sequence of states and power states. Observable events are those an outside party can see: spikes leaving the machine, probe readings and, under timestep semantics, the bag of spikes of each step. For levels k < k′, the abstraction map α_{k′→k} restricts a run to observable events, coarsens times to the resolution of level k (steps, transactions) and forgets the order of simultaneous events. Refinement is the equation α(run_{k′}) = run_k (§2.2), with a declared tolerance where the semantics are not exact.

## 4. The Levels of Description

| Level | What it holds | Exact against the level above? | Speed and use |
|---|---|---|---|
| **L0 meaning** | the network as `snn` computes it: double precision, on its grid, exact propagators where linear | (reference) | what the network means |
| **L1 arithmetic** | the machine's datapath, bit-exact and untimed: fixed-point types, the machine's step, rounding, saturation, delay quantisation, the machine's own random generators; neuron programs (§6.2) and synapse formats (§6.3) | within a declared tolerance, with a proved bound (§13, P7); exact in "ideal arithmetic" mode | fast and vectorised; long runs; the reference for every lower level |
| **L2 transactions** | components exchanging transactions (spike packets, memory requests, barrier tokens) with latencies from parameters; contention as queues and resources with service times; energy per action; power states | spike for spike under timestep semantics (§4.1) | design-space exploration; large networks; whole systems |
| **L3 cycles** | microarchitecture clock by clock: pipelines, router buffers and virtual channels, credit flow control, allocators and arbiters, memory banks and ports with their conflicts, clock domains and synchronisers, gating | spikes exact; timing measured, and L2's timing calibrated or bounded by it | the "fine grain"; small to medium networks; mixed with L2 (§4.2) |
| **L4 register transfer** | the same components in a register-transfer IR (§11.3): registers, wires, memories, bit-vector expressions; simulated by our interpreter and by Verilator from emitted SystemVerilog | cycle for cycle against L3 | the bridge to hardware; activity by toggles for energy |
| **L5 gates** | the design synthesised to an open standard-cell library and placed and routed | functionally against L4 (gate-level simulation); timing closed by static analysis | area, maximum frequency, power from activity; calibration of the tables (§11.6) |

### 4.1 Timestep Semantics and Functional Invariance

Most digital neuromorphic machines run a global algorithmic timestep. Within a step, spikes travel asynchronously and are accumulated. At the step's end all cores update and a barrier, or a global tick, starts the next step. Under such semantics the bag of spikes of step t + 1 depends only on:

- the state at step t;
- the bag of spikes delivered by the barrier of step t;
- the order-free accumulation of the delivered weights.

It does not depend on when within the step each packet arrived. So the spikes are the same at L1, L2, L3 and L4, and functional refinement is exact (§13, P5).

*Caveat.* The order-freedom has two hypotheses, each checked, never assumed:

- **Accumulation must be order-free on the values that occur.** Addition in ℤ/2ⁿ is order-free, being an abelian group. Saturating addition is commutative but not associative, so the "sum" of a bag of weights is ill defined once saturation occurs. Floating-point addition is not associative either, which is why `snn` merges each window's spikes in the order (time, gid). A machine with saturating accumulators is functionally invariant only on runs where no saturation occurs, or where accumulation follows a canonical order. The simulator detects saturation and reports it as a break of invariance.
- **No loss and no overrun.** Every packet of step t must be delivered before barrier t + 1, with no packet dropped and no step overrunning a real-time deadline. Machines that drop packets under congestion, or run against a wall clock, are functionally invariant only up to the losses. They are compared within a tolerance, and the losses are counted.

Machines without a global step (asynchronous, analogue, continuous-time) have no exact functional refinement. Their L1 is a continuous-time model, and the comparison is statistical within a declared tolerance (§6.9).

### 4.2 Mixed-Level Simulation by Transactors

A machine of a million neurons cannot be simulated at L3 for a second of activity in reasonable time. So a component may be instantiated at any level, and levels meet at channels through *transactors*, adapters that turn an L2 transaction into L3 beats and back. One tile can run at L3, or one router at L4, while the rest of the chip runs at L2. The transactor's own correctness is a check: an L2 component wrapped in transactors and its L3 counterpart produce equal observable traces. Kinesis's co-simulation of parts of different forms is the same idea in another domain.

## 5. The Machine Description

### 5.1 What It Declares

The user's list maps one to one onto the parts of the description.

| The user's word | In the description |
|---|---|
| inner chip components | **component kinds** (§6) with ports, parameters, state and memories, behaviour at each level, actions with energy and area, power states, clock domain |
| partition | **hierarchy and domains:** system → boards → chips → tiles → cores → units; clock domains; power domains; the floorplan; and, separately, the partition of the simulation (by default the machine's own) |
| partition communication | **channels across partitions** with latency, throughput, length and synchronisers; **synchronisation** (barriers, ticks, none; §7.7) |
| communication mechanism | **packets and routing** (§7.2–§7.3): formats, routing schemes and their tables, multicast, flow control |
| intra-chip communication | **the network on chip** (§7.4–§7.5): topology, routers' microarchitecture, links; and the buses and crossbars within a tile (§7.1) |
| energy consumption model | **technology and coefficient tables** (§8): actions, coefficients with provenance and intervals, static power by state, the clock, operating points |

Two further parts serve the path to hardware:

- **the floorplan:** a coarse placement of tiles and blocks on the die, giving wire lengths, and so wire energy and latency;
- **the area model**, from which die area, and later yield and embodied materials, follow (§8.8–§8.9).

### 5.2 Generators

Machines are regular, so the description has generators:

- `array n of K`;
- `mesh k₁ × k₂ of T`, `torus`, `tree arity a depth d`, `ring n`;
- `hierarchy` (clusters on a bus, meshes of clusters);
- explicit graphs.

A generator elaborates to the same composite as writing it out. A check holds the two equal.

### 5.3 A Sketch of the Written Form

The grammar is designed in Phase 2. This sketch only shows the intended grain:

```
machine "reference-1" version 1
technology "generic-28nm" vdd 0.9 V   coefficients "tables/generic-28nm.json"
clock core 400 MHz ; clock link 1 GHz

kind memory "syn-sram" { words 16384 width 64 banks 4 ports 1rw  leakage per-bit }
kind core "nc" {
  ports  in spikes : aer(16) credit ; out spikes : aer(16) credit
  logical neurons 1024 ; neuron updates per cycle 1 ; synaptic ops per cycle 4
  program "cuba-lif-q" ; accumulators 1024 x slots 16 x 18 bit wrap
  synapses memory "syn-sram" format sparse-rows
  rng lfsr 32 taps (32,22,2,1) seed per-core
  power states on, clock-gated, retention
}
kind router "r5" { ports 5 ; vcs 2 ; buffer 4 flits ; flit 32 bit ; pipeline 3
                   routing multicast-table 512 entries key/mask, default xy }
tile  T = core "nc" + router "r5" (local) ; floorplan 0.5 mm x 0.5 mm
chip  C = mesh 8 x 8 of T ; links 1 mm ; barrier tree ; io 4 serdes 8 Gb/s
system S = 2 x 2 of C ; chip-to-chip latency 20 ns, energy per bit "serdes-28nm"
timestep barrier
```

The JSON form, `noetarium.machine/1`, is written and read by the same library and checked to round-trip.

### 5.4 Well-Formedness Claims

A description is admitted when the conditions of §3.4 hold, and when four further claims hold:

- every routing function declared is deadlock-free on its topology (§7.8; decided on the channel dependency graph by morphe's acyclicity);
- every memory and table fits its declared capacity;
- every neuron program uses only the operations its core's engine declares (§6.2);
- every coefficient an action needs exists in the declared table.

A rejection names its rule, the component and the line, as the infrastructure's other readers do.

## 6. The Components of a Neuromorphic Machine

The components are described generically, abstracting over the published machines the survey reads (§18): TrueNorth, Loihi and Loihi 2, SpiNNaker and SpiNNaker 2, BrainScaleS-2, DYNAP-SE, Tianjic, ODIN, and others. Each published machine becomes a preset of parameters and choices (Phase 7), never a separate code path.

### 6.1 The Generic Core

A spike's way through a core, at L2:

1. A packet arrives at the core's network interface carrying an address (a routing key or a destination axon), an optional payload (a graded spike) and, in some machines, a step.
2. The **axon table** maps the address to one or more synapse rows, each with a delay class.
3. The **synapse memory** is read row by row. Each entry carries a target (a neuron or compartment index) and a weight, and possibly a delay and plasticity tags.
4. Each entry adds its weight into the target's **accumulator** at the slot of its delay. The slots form a ring of D_max per neuron, as `snn`'s rings do.
5. At the step's update phase the **neuron engine** visits each active logical neuron: it reads its state and current slot, executes the neuron program, writes the state, and on a spike hands the neuron's index to the output.
6. The **output table** maps the spiking neuron to one or more packets (keys, or destination lists), injected into the router.
7. The **learning engine**, if present, updates traces and weights at declared epochs.
8. The **controller** runs the phases of the step and the barrier protocol, and asks the power manager to gate what is idle.

Time-multiplexing is declared: logical neurons per core, neuron updates per cycle, synaptic operations per cycle, ports on each memory. These set the core's throughput, and with it the step's critical path.

### 6.2 Neuron Engines and Neuron Programs

A neuron engine executes a *neuron program*: a short straight-line program, with selection, over fixed-point registers of declared formats. Its language is small and formal:

- **types:** sQm.n and uQm.n;
- **operations:** add, subtract, multiply, shift, compare, select, saturate, round, each in a declared mode (truncate, nearest-even, stochastic with the core's generator);
- **state, parameters and inputs:** state registers, parameters, the input slot;
- **outputs:** a spike flag and a payload.

Its grammar is in BNF on morphe. Its semantics are bit-exact, with exact rationals as the reference in the checks. Its cost is a count of operations by kind and width, which the energy tables price.

```
program cuba_lif_q {
  state  u : s12.12 ; v : s12.12 ; r : u4
  param  du : u0.12 ; dv : u0.12 ; theta : s12.12 ; bias : s12.12 ; t_ref : u4
  input  a : s12.12
  u    <- round_nearest(u * (1 - du)) + a
  v    <- round_nearest(v * (1 - dv)) + u + bias
  fire <- (v >= theta) and (r == 0)
  v    <- fire ? 0 : (r > 0 ? 0 : v)
  r    <- fire ? t_ref : sat_dec(r)
  out  spike <- fire
}
```

Engines differ in which operations they offer and at what rate. A hard-wired engine offers one program with parameters. A microcoded engine offers a set of operations. A general-purpose core (SpiNNaker's) runs any program, at a cost counted in instructions (§6.8). Legalisation (§10.4) refuses a model a core cannot execute, and says why.

### 6.3 Synapse Memories and Their Formats

The format of synapse storage is among the largest determinants of energy and capacity, so it is a declared choice:

- **dense crossbar rows** (as TrueNorth's 256 × 256 binary crossbar, with a weight per axon type);
- **sparse rows** (target, weight, optional delay);
- **shared or convolutional weights** (a kernel and a rule of addressing);
- **procedural connectivity** (targets and weights regenerated from a seed when needed, at compute cost instead of memory);
- **compressed** (run-length, or delta-coded targets);
- **population-coded** (a weight per pair of populations).

Each format declares its bits per synapse, its words read per spike and its decoding cost. Memories declare words, width, banks, ports, latency, and energy per read and write per word and per bit, with leakage per bit by power state. They may be SRAM, register files, eDRAM, off-chip DRAM, or later non-volatile memories and crossbars that compute in place (§6.9).

### 6.4 Delays and Dendritic Accumulation

Delays are realised either at the target, by slots in the accumulator ring, or in flight, by buffers in the axon path. The choice changes memory, energy and the maximum delay. Accumulators declare their width and their overflow rule (wrap or saturate), which bears directly on functional invariance (§4.1).

### 6.5 Learning Engines

On-chip plasticity is declared as traces (pre, post and third factor, each a fixed-point filter) and rules (sums of products of traces and weights at declared epochs), as published for the programmable learning of some machines. An L1 rule must match `snn`'s pair or triplet STDP in ideal arithmetic, and the quantised form is held within a bound. Phase 12 builds it. The design reserves its place now, because a learning engine changes the synapse memory's ports and the step's phases.

### 6.6 Randomness Inside the Machine

Stochastic thresholds, noise injection and stochastic rounding use the machine's own generators: linear-feedback shift registers with declared polynomials and seeds, or counters fed through a declared mixing function. L1 models them bit-exactly, so that L1 and the hardware agree draw for draw. Calx's keyed Philox streams are for the simulator's randomness only, such as inputs and sampling. The two are kept apart by type.

### 6.7 Controllers, the Timestep and Its Barrier

A controller sequences a core's phases: receive and accumulate, update, learn, idle. A barrier protocol decides when a step is complete everywhere: a tree of tokens, a counted wave through the mesh, or a global tick. The protocol is part of the machine. Its tokens travel the network, take time and cost energy, and are simulated as traffic like any other. The step's length is the slowest core's work plus the barrier's latency, and the profile reports which core was critical, step by step.

### 6.8 General-Purpose Cores

Some machines run neurons in software, on many ARM cores in SpiNNaker's case. At L2 such a core is a resource with a cost per operation of a neuron program, counted in instructions and cycles from a declared table. An instruction-set simulator, RISC-V first (an open ISA, and the natural management core of a design of our own), is a later component (Phase 12). Management cores are also where a machine's host interface and configuration loading run.

### 6.9 Analogue, Mixed-Signal and In-Memory Cores

BrainScaleS-2 (accelerated analogue neurons), DYNAP-SE (subthreshold analogue neurons with digital routing) and crossbars that compute in place with resistive memories have continuous-time cores with mismatch. Their L1 is a stochastic or continuous model with parameters drawn per circuit and calibrated, and their refinement check is statistical (§4.1). They belong to the physical-computing domain's `analogue-electronics` and `memristive` families, whose simulators they would call. Phase 12 takes them up, and the description's component interface admits them now.

## 7. Communication

### 7.1 Within a Core and Within a Tile

Within a core, the paths between units are buses or point-to-point channels with declared widths (axon table to synapse memory to accumulators, neuron engine to output table). Within a tile of several cores, it may be a shared bus with an arbiter or a local crossbar. These are components like any other, with their ports, latencies and energies.

### 7.2 Packets

The basic packet is an address event (Mahowald 1992; Boahen 2000): a source address or routing key, optionally a payload (a graded spike: several bits of value), optionally a step stamp, optionally a destination. Packets are cut into flits of the network's width. Formats are declared bit by bit, so that the L4 generator and the L2 simulator share them.

### 7.3 Routing Schemes

The scheme is a declared choice among four families, each with its tables, their capacity, their lookup cost and their energy:

- **source-keyed multicast:** each router holds key/mask entries mapping a source's key to a set of output ports, with a default route for keys it does not match; replication at the routers builds a multicast tree (SpiNNaker's scheme);
- **destination lists:** a spiking neuron's output table lists destination cores, each sent unicast, with fan-out at the destination's axon table;
- **hierarchical tags:** two or more stages, each matching tags in content-addressable memories, so that fan-out is local (DYNAP-SE's scheme);
- **broadcast to a crossbar:** a neuron targets one axon of one core, and the crossbar fans out (TrueNorth's scheme).

Routing tables are generated by the deployment (§10.5), and their compression (merging entries under masks) is a pass.

### 7.4 Topologies

Topologies come from the generators of §5.2: two-dimensional mesh, torus, triangular or hexagonal torus, ring, tree and fat tree, crossbar, hierarchical (buses of cores, meshes of clusters), or any graph. Every topology reports its diameter, its bisection width and its average distance under uniform traffic, in closed form where one exists. These are its first checks.

### 7.5 Switching, Flow Control and Virtual Channels

- **Switching:** store-and-forward, virtual cut-through or wormhole.
- **Flow control:** credit-based or on/off.
- **Virtual channels:** their number, the depth of each buffer, the flit width.
- **Router pipeline:** route computation, virtual-channel allocation, switch allocation, switch traversal and link traversal, with stages merged or speculated by declaration.
- **Allocators:** separable, with round-robin arbiters (after Dally and Towles 2004).

At L2 a router is a queue with service times. At L3 it is this pipeline, cycle by cycle.

### 7.6 Between Chips and Boards

Links between chips declare their width, their serialisation, latency and energy per bit (much higher than on chip), and their protocol. Boards add their own links and a host. The machine is then a distributed parallel computer in the full sense. Its partition across chips is both the deployment's last cut (§10.5) and the simulation's first (§9.3).

### 7.7 Synchronisation Across Partitions

There are three declared modes:

- **barrier:** each step ends when every core has finished and the network is drained, signalled by the protocol of §6.7;
- **tick:** a global clock divides steps, and a step that overruns is counted;
- **none:** asynchronous continuous time.

The mode determines whether functional invariance holds exactly (§4.1).

### 7.8 Deadlock, Loss and Congestion

**Deadlock.** For deterministic wormhole routing, a routing function is deadlock-free if and only if its channel dependency graph is acyclic (Dally and Seitz 1987). For adaptive routing, Duato's condition (1993) on an escape subfunction suffices. Multicast trees can deadlock where unicast does not. Request and response traffic needs separate virtual networks against protocol deadlock. The description's admission builds the channel dependency graph, including multicast branches, and decides acyclicity with morphe. A cyclic configuration is refused at admission, and a deliberately cyclic test configuration is shown to deadlock in simulation. Both are checks.

**Loss.** A machine may drop packets after a timeout (SpiNNaker drops and may re-inject). Every drop is an event with its cause.

**Congestion.** It is reported as link loads, buffer occupancy and stalls by router and step.

## 8. Energy, Area and Time

### 8.1 Actions, Coefficients and the Energy Measure

Each component kind declares its actions with arguments. Examples: `sram.read(words, bits)`, `router.buffer_write(flits)`, `router.crossbar(flits)`, `link.traverse(bits, mm)`, `engine.op(kind, width)`, `serdes.bit(n)`, `clock.edge(domain)`. A coefficient table c gives each action an energy as a function of its arguments: linear in the counts, with coefficients by width or size. For a run ρ, the energy is

  E_c(ρ) = Σ_{e ∈ events(ρ)} c(act(e), args(e)) + Σ_{components k} Σ_{σ ∈ Σ_k} P_c(k, σ) · τ_k^σ(ρ) + Σ_{transitions} c(transition),

where τ_k^σ(ρ) is the total time k spends in power state σ. Every term is linear in c. A run's *counts* n(ρ) (actions by kind and argument, and time in each state) are computed once, and then E_c(ρ) = ⟨c, n(ρ)⟩ for any table c whose timing effects are nil (§13, P3).

*Caveat.* If a table changes timing (a voltage–frequency operating point changes cycle times), the run must be simulated again. Recosting by dot product holds only across tables at one operating point.

### 8.2 Static Power and Power States

Leakage is declared per component per power state, per bit for memories. A power manager decides transitions: gating idle cores between steps, retention of state, waking for a step. Each transition carries an energy and a latency, so gating that saves leakage but costs more in wake-ups than it saves is visible.

### 8.3 The Clock

The clock tree's energy is charged per edge per domain for every component whose clock is not gated, by declaration (§9.5). Without gating, a sparse machine's clock energy can dominate. The profile shows it as its own category.

### 8.4 Primitive Estimators

A coefficient comes from one of four sources, in order of preference:

1. **measured**, for a preset after a published chip, from the chip's papers: grade A or B for that chip;
2. **synthesised**, from our own L5 runs at an open node (§11.6): grade A for that node;
3. **analytic**, from an estimator of our own written after published models: memories after CACTI's method (Thoziyoor et al. 2008), routers after ORION's or DSENT's (Kahng et al. 2009; Sun et al. 2012), cores after McPAT's (Li et al. 2009), wires by capacitance per millimetre and V²: grade B;
4. **scaled** from a reference table such as Horowitz (2014) at 45 nm, by declared scaling laws (e.g. Stillmaker and Baas 2017): grade C.

The structure follows Accelergy's methodology (Wu, Emer and Sze 2019): compound components built of primitive components, each primitive priced by an energy reference table or an estimator plug-in.

### 8.5 Technology and Operating Points

A technology declares its node, Vdd, nominal frequency, scaling of dynamic energy (∝ C V²) and of leakage, and the operating points it allows. A table is valid at one technology and operating point. Scaling it is a declared act that lowers its grade.

### 8.6 Provenance, Grades and Intervals

Coefficients are intervals [c⁻, c⁺] with their source (§2.7). Counts are non-negative, so a run's energy lies exactly in [⟨c⁻, n⟩, ⟨c⁺, n⟩] (§13, P4). The interval is shown beside every figure. Tyche's Sobol' and Morris methods on the coefficient box show which coefficients the result turns on, and so which ones are worth calibrating first (Phase 8).

### 8.7 Profiles as Pushforwards

Let μ be the energy measure on the events of a run, with static energy entered as events of residence cut at the bins' boundaries. A profile is φ_*μ for a map φ from events to a set of labels:

- **structure:** component, and its ancestors in the hierarchy (a sunburst or treemap);
- **category:** compute, memory, communication on chip, communication off chip, clock, leakage, wake-ups, barrier, probes;
- **time:** a power trace at a declared resolution;
- **step:** energy and length per step, and the critical core;
- **the network:** population, neuron, synapse, spike (energy per spike delivered, per synaptic operation, per inference).

Every profile sums to μ's total, which is a check on every run. Derived metrics:

- energy per synaptic operation (pJ/SOP), the figure the field compares machines by;
- energy per inference and per simulated second;
- the energy–delay product;
- power density by tile.

Each is stated with its interval and its weakest grade.

### 8.8 Area

Each component declares an area from its memories (bits × area per bit by memory kind) and its logic (an estimate per unit, or measured at L5). Die area follows from the floorplan with a declared overhead. Area enters exploration as an objective.

### 8.9 Heat and Materials (Later)

Power density over the floorplan drives a temperature field through physis's heat conduction on the die's grid. Leakage depends on temperature, so the two are iterated to a fixed point (Phase 12). The die's area and node give an embodied energy and carbon of fabrication from published models, joining physical computing's account of materials and industrial ecology's life-cycle assessment (Phase 12).

## 9. The Simulator

### 9.1 The Discrete-Event Kernel

The kernel names no object in nature, and `snn` would use it for its own distributed runs. So it is proposed for calx (§12.3) as a component of its compute stack:

- Parallel DEVS semantics, with confluent transitions;
- an event queue (a binary heap first, a calendar or ladder queue when the profile asks);
- a total order on simultaneous events, (time, class, source component, sequence number), which makes every run deterministic;
- logical processes and their channels with lookahead;
- executors: sequential, threads with conservative windows, processes;
- checkpoints.

The domain binds machine descriptions to it.

### 9.2 Elaboration

A description is elaborated into instances:

1. generators are expanded;
2. the level is chosen for each component;
3. transactors are inserted where levels meet;
4. a deployment image is loaded into memories and tables;
5. probes are attached;
6. instances are assigned to logical processes, by default by chip, then tile.

### 9.3 Logical Processes and Conservative Windows

Logical processes exchange events only over channels of latency at least ℓ_min > 0. The simulation advances in windows [nℓ_min, (n+1)ℓ_min). Within a window each process runs independently. At its end, cross-process events are exchanged and merged in the total order. This is the synchronous conservative scheme with lookahead (after Chandy and Misra 1979, Bryant 1977, Nicol 1993's windows, and Fujimoto 2000's account). It is exactly what `snn` does with the shortest delay. Optimistic synchronisation (Time Warp; Jefferson 1985) is held in reserve for machines whose lookahead is poor, and is not built until a machine needs it.

### 9.4 Threads, Processes, Machines

- **Threads:** shared-memory queues between processes in one address space.
- **Processes:** a message transport, either MPI (an external library behind calx's interface) or sockets, chosen in Phase 6.
- **Machines:** the same transport across hosts, so that a run may span the user's computers.

A process boundary is only another executor, as heuresis's executors are. The trace does not depend on it (§13, P2).

### 9.5 Idle Skipping, and Clock Gating Kept Apart

A clocked component whose state does not change on an idle cycle sets its time advance to ∞ until an input arrives. The simulator then skips its idle cycles, which is essential for a sparse machine. This leaves the trace unchanged (§13, P9).

Whether the hardware gates that clock is a separate declaration. Where it does, the idle cycles cost leakage in the gated state. Where it does not, they cost clock energy as well. So the simulator may skip what the hardware does not, and the energy follows the hardware's declaration, not the simulator's convenience.

### 9.6 Probes and the Cost of Observing

The simulator can observe anything for free. A chip cannot: its probes read memories, use the network and cost energy. Probes are therefore of two kinds:

- **the model's observations,** which are free and marked so;
- **on-chip probes,** which are components with their energy and their traffic.

A profile can exclude the instrument's energy, or include it, as a real deployment would. This is the distinction Cosmopoiesis keeps between the world's truth and an instrument's reading.

### 9.7 Outputs and Formats

- **Spikes:** in `snn`'s results form, so that L0 and the machine can be compared directly.
- **Energy and time profiles:** `noetarium.energy-profile/1`, with the coefficient table's digest, the counts n(ρ) and every pushforward asked for.
- **Timelines:** Chrome trace-event JSON for Perfetto, each core's phases per step.
- **Signals at L3 and L4:** VCD, for waveform viewers.
- **The run's record:** the description's, image's, input's and table's digests, the seed, the level of each component and the versions, so that a run can be reproduced and compared.

### 9.8 Speed

These are targets to be measured, not promises:

- L1 within a small factor of `snn` on Brunel's network (590 million synaptic events per simulated second at 38 Hz);
- L2 at a rate that lets a chip of 10⁵–10⁶ neurons be explored in minutes per simulated second;
- L3 for 10³–10⁴ neurons per tile in minutes per simulated second, mixed with L2 for the rest;
- statistical sampling of detailed intervals (after SMARTS; Wunderlich et al. 2003) when even that is too slow (Phase 12).

## 10. Deploying Spiking Networks

### 10.1 The Square

A deployment is physical computing's square. The task is the network with its inputs and its reference run (L0). The encoding is the compilation to a deployment image. The substrate is the machine, at any level. The readout is the spikes and probes back in `snn`'s form. The square commutes within a declared tolerance, in two parts:

- **image on L1 against the quantised network:** exact, spike for spike;
- **quantised network against L0:** within tolerance, by the bound of §13 (P7) on where spikes may disagree, by spike-train distances (van Rossum; Victor and Purpura), by rate statistics (`snn`'s own analysis) and by a task's accuracy where there is one.

The cost of a verified result is energy with its interval, time and area. This is physical computing's cost account.

### 10.2 Front Ends

- **`snn`'s specification** (JSON) and its C++ networks: populations, projections with connection rules kept symbolic until they must be expanded, devices and recorders.
- **NIR**, the Neuromorphic Intermediate Representation (Pedersen et al. 2024). It is a graph of primitives in continuous time, shared by several simulators and machines, and is the door to networks trained outside the infrastructure. It is read at the edge, in Python, and converted to the network IR's JSON, so that the pure core reads only a file passed to it.
- **PyNN**, later, for networks written for other simulators.

### 10.3 The Network IR

A typed graph of populations (with their models as declarations) and projections (with connectivity rules or explicit lists, weights, delays and plasticity), with recorders and stimuli. The same IR is the input of every pass. Its operations (maps over neurons, sparse scatter at delays, event-driven edge state, keyed randomness) are those calx's idea asks its IR to carry. When calx's IR is built, the lower half of this one moves into it (§12.4).

### 10.4 Lowering Passes

1. **Discretise** to the machine's step. Linear models use their exact propagators (Rotter and Diesmann 1999), giving decay factors. Others use a declared integrator's step, or are refused.
2. **Quantise** weights, states, decays and thresholds to the engine's formats. Scales are chosen per population by declared rules (range from a calibration run on L0, or from bounds). The quantisation is never silent: each choice is recorded, and its error bound computed (§13, P7).
3. **Quantise delays** to the machine's slots, and map them onto slots or in-flight buffers.
4. **Legalise** against the core's capabilities: the models its engine can execute, fan-in and fan-out, weight precision, signs (by axon types or separate populations), delay range. A refusal names the constraint and the element.
5. **Lower** each model to a neuron program (§6.2), checked bit-exactly against the lowered model's L1 semantics.

### 10.5 Mapping

1. **Partition** the network into parts each fitting a core: neurons, synapse bits, accumulator slots, table entries, fan-in and fan-out. This is capacitated graph partitioning, with communication weighted by expected spike rates (from an L0 run, or declared). Multilevel coarsening with Fiduccia–Mattheyses refinement (Karypis and Kumar 1998; Fiduccia and Mattheyses 1982) is proposed for calx. Exact optima on small instances serve as checks.
2. **Place** parts onto physical cores: a quadratic assignment minimising Σ_{ij} T_ij · d(σ(i), σ(j)), where T is the traffic between parts and d the hop distance. It is searched by heuresis, bounded below by Gilmore–Lawler on calx's Hungarian method, and balanced so that the step's critical path is short.
3. **Route:** multicast trees per source (Steiner trees on the topology, by declared heuristics), routing tables generated and compressed (§7.3), deadlock freedom confirmed (§7.8).
4. **Lay out** synapse memories, axon and output tables in their declared formats.
5. **Search the whole:** partition, placement and routing together under several objectives (energy, step length, cores used), by heuresis's NSGA-II or III or quality-diversity, each candidate costed at L2. The exact lower bound of communication energy for a fixed partition (§13, P8) says how far a mapping is from the best it could be.

### 10.6 The Deployment Image

`noetarium.deployment/1` holds the contents of every memory and table and every core's registers, exactly as a chip's configuration would be loaded. It also holds the image's provenance: the network's digest, the passes and their choices, and the machine's digest. The simulator loads only images, never the network directly, so that what is simulated is what a device would run.

### 10.7 The Check of a Deployment

A deployment is admitted when four things hold:

- its image fits the machine;
- its routes reach every target exactly once;
- L1 on the image equals the quantised network spike for spike;
- the quantised network keeps within its declared tolerance of L0.

The energy and time of the run are then reported with their intervals.

## 11. From the Abstract Design to Hardware

### 11.1 The Y-Chart

The path follows Gajski and Kuhn's chart:

1. The machine description holds the structural view from system to register transfer, and the physical view coarsely (floorplan, area).
2. The levels L1–L3 give the behavioural view.
3. L4 gives behaviour and structure at register transfer, precisely.
4. L5 gives the physical view: cells, placement, wires.

Each step down is a refinement checked against the step above (§2.2).

### 11.2 Exploration of the Design Space

Before any register is written, the space of machines is searched:

- core size and time-multiplexing;
- synapse format and memory size;
- topology, virtual channels, buffers and flit width;
- routing scheme;
- clock and voltage;
- power management.

The search runs over workloads (benchmark networks, Phase 4 and Phase 7), with objectives of energy, step length and area. It is heuresis over typed spaces of mixed parameters (its `spaces` module was built for products of categorical, ordinal and box spaces). L2 costs each candidate, and L3 confirms the front. Tyche's sensitivity analysis says which coefficients the front turns on, and a front robust over the coefficient intervals is the one reported (§8.6).

### 11.3 A Register-Transfer IR, Its Interpreter and Its Emitter

The recommended route, decided at Gate D, is a small register-transfer IR of our own:

- **elements:** modules with typed ports, registers with reset values, wires, memories with declared ports, and combinational expressions over fixed-width bit vectors;
- **semantics:** each clock domain is a synchronous Mealy machine, stated formally in the theory note;
- **builder:** a C++ API;
- **interpreter:** used as L4 inside our simulator, so that one tile can run at L4 among L2 tiles through transactors;
- **emitter:** SystemVerilog, later perhaps CIRCT's core dialects as text.

The reference core, router and controller are written once at L3 in fast behavioural C++ and once in this IR, and are held equal cycle for cycle.

*Rationale.* Writing in the IR keeps the description, the simulator and the generator in one language and one repository, and lets the formal semantics be ours to state, as the principal investigator would want. Three alternatives exist, each with its licence to be checked in Phase 0:

- Amaranth (Python);
- Chisel (Scala);
- CIRCT (MLIR) used directly.

Each brings maturity in exchange for a second language and a translation at the boundary. Gate D chooses.

### 11.4 Independent Checks

- **Verilator** simulates the emitted SystemVerilog. It is an independent implementation, so agreement between our interpreter and it, cycle for cycle on the same stimulus, checks both the emitter and the interpreter.
- **Unit testbenches** are generated from L1: every block's expected outputs come from the functional model.
- **Formal properties** are proved where testing is weak: deadlock freedom of the routers, no loss, bounded FIFOs, protocol compliance of the handshakes, by SymbiYosys on small instances (Phase 12).

### 11.5 Synthesis and Physical Design on Open Tools

At the edge, never in the pure core:

- **synthesis:** Yosys to the standard cells of an open process, SKY130, GF180MCU or IHP SG13G2;
- **memories:** SRAM macros from OpenRAM where the process has them;
- **place and route:** OpenROAD, or the OpenLane flow;
- **timing and power:** static timing analysis, and power from the switching activity that L4 records.

The domain emits text: SystemVerilog and constraints. A work or an experiment runs the tools, recording their versions, and the results come back as data.

### 11.6 Calibration

What synthesis measures (energy per action from the activity, leakage per block, area, maximum frequency) is written back as coefficient tables of grade A for that node and operating point. Simulating at that node then rests on numbers of our own design, and the gap between the analytic estimators (§8.4) and synthesis becomes a measured error. The loop from abstract design to hardware and back is what makes the abstract design trustworthy.

### 11.7 Prototypes and Fabrication

- **FPGA prototype:** an open toolchain (Yosys with nextpnr) on a board the user may choose to buy, run through `observation/` like any device and held to L1.
- **Fabrication:** open shuttles on open processes, whose current availability Phase 0 checks.

Both cost money and are the user's decision at Gate E. Nothing in this design depends on them.

## 12. Placement in the Infrastructure

### 12.1 Options

| Option | What it is | For | Against |
|---|---|---|---|
| **A** | a new field **`computer-engineering`** (height 0; the foundations only) holding machines, their description, simulation, energy, area and the path to hardware, neuromorphic machines first; and a bridge **`neuromorphic-computing`** (height 1, over neuroscience and computer engineering) holding the deployment of spiking networks | each part names what it holds. Computer engineering stays general: GPUs, accelerators and RISC-V cores later, device models for calx's backends, circuits for physical computing. The bridge is where neurons meet cores. The order stays clean. | two new domains; computer engineering is not yet in the README's §4 (electrical engineering is, planned) |
| **B** | one domain **`neuromorphic-engineering`** at height 1 on neuroscience | simpler; one place | a general hardware simulator would stand on neuroscience; other machines would need moving later |
| **C** | a fifteenth family **`neuromorphic`** of physical computing | reuses the square, cost and runtime directly | physical computing is computation by the dynamics of matter. Engineered digital logic and its path to register transfer and silicon would dwarf a family, and families hold "only what names their substrates" |
| **D** | inside the neuroscience repository (`snn/hardware`) | close to the reference | a chip names nothing of the brain; neuroscience is a repository of its own for the brain |

### 12.2 Recommendation

Option A. The machine description, the simulator's components, energy and area, and the register-transfer IR are computer engineering's. A neuromorphic core is a hardware component (a fixed-point engine, memories, tables), described without any word of neuroscience. Turning a network of neurons into a deployment image names both, so it is the bridge's.

On the repository: start here, where the checks and CMake of the whole run hold it, and graduate to a repository of its own under ADR 0026's rule when it grows or gains collaborators in hardware. If the user would rather invite hardware collaborators from the start, its own repository from the start is as reasonable, created by the user and attached as a submodule.

### 12.3 What It Asks of the Foundations

Each item is a proposal for that library's own decision record, under its own CLAUDE.md.

- **calx:**
  - **a discrete-event kernel:** Parallel DEVS, the event queue, deterministic order, logical processes with lookahead, executors on threads and processes, checkpoints (§9.1). It names no object in nature. `snn`, which stands only on calx and physis, could then run distributed on it, which closes neuroscience's open question 6. Proposed as a component of `compute/` beside its scheduler.
  - **capacitated multilevel graph partitioning** beside its assignment, knapsack and submodular methods; and **lower bounds of quadratic assignment** (Gilmore–Lawler) on its Hungarian method.
- **morphe:** nothing new at first. Acyclicity decides deadlock freedom on channel dependency graphs, and exact rationals are the reference of fixed-point arithmetic. Steiner trees, if exact small instances are wanted as checks.
- **tyche:** closed forms of queues (M/M/1, M/D/1 by Pollaczek and Khinchine, Jackson networks) as a small module of `processes`, which the kernel's checks and the routers' L2 models use; perhaps only in the checks at first.
- **kategoria:** claims on machine descriptions as string diagrams in a traced symmetric monoidal category with guarded feedback (§3.6). Whether it needs traces beyond what it has is kategoria's question.
- **heuresis:** nothing new; mapping and exploration use its spaces, many objectives and surrogates.
- **physis:** units; later heat conduction on the die.

### 12.4 Relations to Existing Domains and Works

- **neuroscience (`snn`):** L0, the reference of meaning; the bridge declares it. `snn` gains device-faithful models only if the user wants them there. In this design they are neuron programs, the hardware's.
- **physical computing:** the square and the cost account (deployment and energy). Its `analogue-electronics` and `memristive` families meet the analogue and in-memory cores of Phase 12. Whether the cost account moves to a foundation, as both domains would use it, is open (§17).
- **calx's compute stack:** a simulated machine is a natural calx backend: an emitter of deployment images, with the simulator as the device. The bridge's network IR is written so that its lower half moves into calx's IR when that IR exists. Until then the bridge does not wait for it.
- **electrical engineering (planned):** circuits and devices below the gate level, which computer engineering's lowest level would call on if it ever goes below standard cells.
- **The Spiking Simulator** (port 8830) may gain a view "deploy to a machine". The machine's own work is a new one (Phase 11), its name, colour and port (9270 is free) the user's to choose.
- **The API:** `api/cpp/science/machines.hpp` and `science.machines`, composing the domain and the bridge for works and scripts (Phase 11).

### 12.5 Modules, as Proposed

**computer-engineering:**

| Module | Holds |
|---|---|
| `description` | the machine description: kinds, ports, channels, composites, generators, domains, floorplan, technology; the grammar and `noetarium.machine/1`; admission |
| `arithmetic` | fixed-point formats, rounding and saturation modes, stochastic rounding, LFSRs and counters; bit-exact, held to exact rationals |
| `energy` | actions, coefficient tables with provenance and intervals, technologies and operating points, power states, the energy measure and its pushforwards, area; primitive estimators |
| `simulation` | the binding of descriptions to calx's kernel: elaboration, levels, transactors, probes, tracing, records of runs |
| `memory` | memories: SRAM, register files, eDRAM, DRAM, later non-volatile memories; their L2 and L3 models and estimators |
| `interconnect` | topologies and their invariants, packets and flits, routing schemes and tables, routers at L2 and L3, links on and off chip, synchronisers, channel dependency graphs and deadlock |
| `neuromorphic` | neuron engines and the neuron-program language, synapse formats, accumulators, axon and output tables, controllers, barriers, learning engines; the reference machine; presets after published chips |
| `cores` (later) | general-purpose cores, a RISC-V instruction-set simulator first |
| `rtl` | the register-transfer IR, its interpreter, its SystemVerilog emitter, the co-simulation harness |
| `exploration` | the design space as heuresis's typed spaces, objectives, fronts |

**neuromorphic-computing (bridge):**

| Module | Holds |
|---|---|
| `network` | the network IR, from `snn`'s specification and from NIR (converted at the edge) |
| `lowering` | discretisation, quantisation with its bounds, delay mapping, legalisation, lowering to neuron programs |
| `mapping` | partition, placement, multicast routing, table compression, memory layout, the joint search |
| `deployment` | the image `noetarium.deployment/1`, its loading and readout |
| `squares` | the comparisons with L0 and L1: spike-train distances, rate statistics, tolerances, admission |
| `benchmarks` | workloads with their sources and licences: Brunel's network, synfire chains, a network from NIR, a benchmark from NeuroBench (Yik et al. 2025) |

## 13. Propositions to Prove and Check

Each is proved in a theory note and checked by code (CLAUDE.md §2.4).

- **P1 (closure under coupling).** A Parallel DEVS coupled model is equivalent to an atomic one (Zeigler et al. 2000), so hierarchical and flattened simulation agree. *Check:* on random hierarchies, nested and flattened runs give equal traces.
- **P2 (partition invariance).** Suppose four things:
  - transitions are deterministic functions of a component's state, its inputs and keyed randomness;
  - simultaneous events are ordered by the total order of §9.1;
  - every channel across the cut has latency ≥ ℓ > 0;
  - windows have width ≤ ℓ.

  Then the conservative parallel run gives the sequential run's trace, for every partition and number of executors. *Sketch:* an event at time t in one process causes events in another only at times ≥ t + ℓ, which fall in a later window; within a process, processing in the total order is the sequential order restricted to it. *Check:* bit-identical traces on 1–8 threads, random partitions and later several processes. A zero-latency channel across a cut is refused.
- **P3 (energy as a linear functional).** E_c(ρ) = ⟨c, n(ρ)⟩, and every profile φ_*μ sums to the total. Recosting under c′ at the same operating point needs no new simulation. *Check:* totals conserved across every pushforward; recost against resimulation.
- **P4 (exact bounds).** With c ∈ [c⁻, c⁺] componentwise and n ≥ 0, E ∈ [⟨c⁻, n⟩, ⟨c⁺, n⟩], and both ends are attained. *Check:* by construction against sampled tables.
- **P5 (functional invariance under timestep semantics).** Suppose four things:
  - synchronisation is a barrier or a tick;
  - no packet is lost and no step overruns;
  - accumulation is order-free on the values that occur, as in ℤ/2ⁿ, or under a canonical order;
  - the machine's randomness is drawn per neuron and step, independently of arrival order.

  Then the bag of spikes of every step is independent of microarchitectural timing, and L1 = L2 = L3 = L4 on spikes. *Check:* equality across levels; a constructed counterexample with a saturating accumulator, in which the order of arrivals changes a spike, detected and reported.
- **P6 (deadlock freedom).** Deterministic wormhole routing is deadlock-free if and only if its channel dependency graph is acyclic (Dally and Seitz 1987). Duato's condition (1993) suffices for adaptive routing. *Check:* admission refuses the cyclic configurations. A cyclic configuration forced into simulation deadlocks, and an acyclic one does not, over random traffic.
- **P7 (where quantisation can change a spike).** For a linear neuron v_{t+1} = α v_t + I_t and its quantised form v̂_{t+1} = Q(α̂ v̂_t) + Î_t, suppose |α − α̂| ≤ ε_α, |Q(x) − x| ≤ ε_r, |I_t − Î_t| ≤ ε_I (the arriving weights' errors summed), |v̂| ≤ V and 0 ≤ α < 1. Then, while the spike histories agree,

  |v_t − v̂_t| ≤ ē := (ε_α V + ε_r + ε_I) / (1 − α).

  So, until the first disagreeing spike, every disagreement occurs at a step where the reference potential lies within ē of the threshold. The bound extends to the two-variable current-based neuron by the same argument on its triangular system. *Check:* on Brunel's network, every disagreement between L0 and the quantised L1 is at such a step, and the bound is reported with the deployment.
- **P8 (a lower bound on communication energy).** For a fixed partition and tree multicast, each source neuron s with destination cores D(s) needs at least |D(s) \ {core(s)}| link traversals per spike, one into each destination core. So E_comm ≥ e_hop⁻ · Σ_s r_s · |D(s) \ {core(s)}|. For placement, the Gilmore–Lawler bound on the quadratic assignment holds. *Check:* every mapping found lies above both, and the gap is reported.
- **P9 (idle skipping).** If a component's next state on an idle cycle with no input equals its state, skipping its idle cycles leaves the trace unchanged, and the energy of the skipped cycles is charged by the hardware's declared gating (§9.5). *Check:* traces with and without skipping are bit-identical, and energies differ exactly by the declared clock term.
- **P10 (closed forms of the interconnect).**
  - Under uniform traffic on a k × k mesh, counting a node's traffic to itself, the mean distance is 2(k² − 1)/(3k).
  - Zero-load latency is the hop count times the router's delay, plus the link delays, plus the serialisation of the packet.
  - Under uniform traffic on a k × k mesh, with k even, the injection rate is bounded by the bisection: λ ≤ 4/k flits per node per cycle. Half of each side's traffic crosses 2k channels, one flit per cycle each (Dally and Towles 2004, ch. 3).
  - A router at L2 fed by Poisson arrivals reproduces M/D/1's mean wait, ρ / (2μ(1 − ρ)).

  *Check:* simulation within the statistical tolerance of each.

## 14. Invariants

1. The architecture is data. The simulator and the generator interpret the same description, and no hardware fact lives only in code.
2. Every level refines the one above it, through an abstraction map written as code and checked with the suites.
3. The functional level (L1) is the reference for every lower level and every device, and `snn` (L0) is the reference of meaning.
4. Every figure of energy, area or time carries its coefficient table's digest, its interval and its weakest grade. No energy number is shown without its source.
5. The same machine, image, input and seed give the same trace on any partition and any number of threads, processes or machines.
6. Precision, steps and quantisation are declared and recorded, never silent (calx).
7. The machine's randomness is the machine's, bit-exact; the simulator's randomness is calx's keyed streams. The two are kept apart by type.
8. Observing costs. On-chip probes are components, and the model's free observations are marked as free.
9. The core is pure: the domain and the bridge compute and emit text. EDA tools, NIR files, MPI processes and devices are run at the edges and the works, with their versions recorded.
10. Presets after published chips use public papers and openly licensed code only. Each says it is a reading, not the chip.

## 15. Verification

- **Closed forms:** queues, the interconnect's distances, bisection bounds and zero-load latencies (P10); the fixed-point filter's exact trajectory; energy totals (P3–P4).
- **Equalities:** across partitions and executors (P2); across levels (P5); nested against flattened (P1); generators against their expansion; L3 against L4 cycle for cycle; our interpreter against Verilator; the description and image through their round-trips.
- **External references** (each run once to make fixtures with source and date, as RDKit and pymrio are used elsewhere): BookSim 2's latency–throughput curves for standard meshes (Jiang et al. 2013); the open, bit-accurate neuron models of open-source neuromorphic frameworks where licences allow; Accelergy's and CACTI's estimates for chosen memories, as a comparison of our estimators.
- **Published figures:** each preset after a published chip reproduces the energy per operation and the workload figures its papers report, within a stated tolerance, and says where it does not (Phase 7).
- **Refusals:** every rule of admission has a check that a breaking description is refused with its reason.

## 16. Risks and Caveats

- **Scale of effort.** Simulators of this kind (gem5, SST) took teams many years. *Mitigation:* a thin vertical slice first (Phase 4: one network, one reference machine at L2, an energy profile, end to end); then depth only where the slice shows it is needed; L3 and L4 for the reference machine only, not for every preset.
- **False precision.** Energy from grade-C coefficients shown to four digits would mislead. *Mitigation:* intervals and grades everywhere (§2.7, §8.6), and calibration by our own synthesis (§11.6).
- **No silicon to measure.** We cannot measure real chips. *Mitigation:* published figures as references, with their grades; our own synthesis as grade A at open nodes. Any FPGA board or shuttle is the user's decision.
- **Vendors' terms.** Some machines' detailed documentation is under agreements. *Mitigation:* invariant 10; presets only from public papers.
- **Functional invariance is conditional** (P5's hypotheses). *Mitigation:* detect and report saturation, loss and overrun, never assume them away.
- **L2 timing.** Transaction-level timing is an estimate. *Mitigation:* it is calibrated against L3 and reported with its error; fronts are confirmed at L3.
- **The register-transfer route** is a second language problem, ours or borrowed. *Mitigation:* Gate D, after the slice and L3 exist.
- **Tool installation.** Verilator, Yosys, OpenROAD and the processes are large. *Mitigation:* they are run only at the edge and pinned by version; the core never needs them.
- **Licences** of every external tool and reference (SST, gem5, BookSim 2, Noxim, CACTI, McPAT, DSENT, Accelergy, Verilator, Yosys, OpenROAD, OpenLane, OpenRAM, the processes, NIR, Lava, Amaranth, Chisel, CIRCT, MPI) are checked in Phase 0 before any is used, even as an outside reference. Copyleft ones are used only as tools run outside the code.

## 17. Decisions for the User

**Gate A (before any code):**

1. Placement: option A (recommended), B, C or D (§12.1).
2. Names: `computer-engineering` and `neuromorphic-computing` are proposals.
3. Repository: here first (recommended), or its own from the start.
4. The discrete-event kernel and graph partitioning in calx (recommended), or in the domain.
5. "Distributed parallel": the machine, the simulator, or both (both are designed; the order is the user's).
6. The first reference machine: a generic one of our own, with its parameters chosen to span the published machines (recommended), or a preset after one published chip first.
7. Whether the survey of Phase 0 is run in full (five parts, about a day of agents), or narrowed.

**Later gates:**

8. Gate B: the machine description's grammar and the reference machine.
9. Gate C: the slice, the energy model and its outputs.
10. Gate D: the register-transfer route (our IR, Amaranth, Chisel or CIRCT).
11. Gate E: an FPGA board, shuttles, or neither.
12. Open: whether physical computing's cost account moves to a foundation, now that two domains would use it. Analogue and in-memory cores in scope (Phase 12). Whether `snn` keeps device-faithful models of its own or leaves them to neuron programs.

## 18. References

Written from memory and to be verified in the survey of Phase 0 before any module cites them. A figure attributed to a source is to be read again there.

**Formalisms of simulation and of circuits**
- Zeigler, B. P., Praehofer, H. and Kim, T. G. (2000), *Theory of Modeling and Simulation*, 2nd ed., Academic Press.
- Chow, A. C. H. and Zeigler, B. P. (1994), Parallel DEVS: a parallel, hierarchical, modular modeling formalism, *Proceedings of the Winter Simulation Conference*.
- Lee, E. A. and Sangiovanni-Vincentelli, A. (1998), A framework for comparing models of computation, *IEEE Transactions on Computer-Aided Design* 17(12).
- Ghica, D. R., Jung, A. and Lopez, A. (2017), Diagrammatic semantics for digital circuits, *Computer Science Logic (CSL 2017)*, LIPIcs.
- Gajski, D. D. and Kuhn, R. H. (1983), New VLSI tools, *IEEE Computer* 16(12).
- Cai, L. and Gajski, D. (2003), Transaction level modeling: an overview, *CODES+ISSS*.
- IEEE 1666-2011, Standard SystemC Language Reference Manual (TLM-2.0).

**Parallel discrete-event simulation and simulators of architecture**
- Bryant, R. E. (1977), Simulation of packet communication architecture computer systems, MIT technical report.
- Chandy, K. M. and Misra, J. (1979), Distributed simulation: a case study in design and verification of distributed programs, *IEEE Transactions on Software Engineering* 5(5).
- Jefferson, D. R. (1985), Virtual time, *ACM Transactions on Programming Languages and Systems* 7(3).
- Nicol, D. M. (1993), The cost of conservative synchronization in parallel discrete event simulations, *Journal of the ACM* 40(2).
- Fujimoto, R. M. (2000), *Parallel and Distributed Simulation Systems*, Wiley.
- Rodrigues, A. F. et al. (2011), The Structural Simulation Toolkit, *ACM SIGMETRICS Performance Evaluation Review* 38(4).
- Binkert, N. et al. (2011), The gem5 simulator, *ACM SIGARCH Computer Architecture News* 39(2).
- Wunderlich, R. E., Wenisch, T. F., Falsafi, B. and Hoe, J. C. (2003), SMARTS: accelerating microarchitecture simulation via rigorous statistical sampling, *ISCA*.

**Interconnection networks**
- Dally, W. J. and Towles, B. (2004), *Principles and Practices of Interconnection Networks*, Morgan Kaufmann.
- Dally, W. J. and Seitz, C. L. (1987), Deadlock-free message routing in multiprocessor interconnection networks, *IEEE Transactions on Computers* C-36(5).
- Duato, J. (1993), A new theory of deadlock-free adaptive routing in wormhole networks, *IEEE Transactions on Parallel and Distributed Systems* 4(12).
- Jiang, N. et al. (2013), A detailed and flexible cycle-accurate network-on-chip simulator, *ISPASS* (BookSim 2).
- Mahowald, M. (1992), VLSI analogs of neuronal visual processing: a synthesis of form and function, PhD thesis, Caltech (address events).
- Boahen, K. A. (2000), Point-to-point connectivity between neuromorphic chips using address events, *IEEE Transactions on Circuits and Systems II* 47(5).

**Energy and area**
- Horowitz, M. (2014), Computing's energy problem (and what we can do about it), *ISSCC*.
- Wu, Y. N., Emer, J. S. and Sze, V. (2019), Accelergy: an architecture-level energy estimation methodology for accelerator designs, *ICCAD*.
- Parashar, A. et al. (2019), Timeloop: a systematic approach to DNN accelerator evaluation, *ISPASS*.
- Li, S. et al. (2009), McPAT: an integrated power, area, and timing modeling framework for multicore and manycore architectures, *MICRO*.
- Thoziyoor, S., Muralimanohar, N., Ahn, J. H. and Jouppi, N. P. (2008), CACTI 5.1, HP Laboratories technical report.
- Kahng, A. B., Li, B., Peh, L.-S. and Samadi, K. (2009), ORION 2.0: a fast and accurate NoC power and area model for early-stage design space exploration, *DATE*.
- Sun, C. et al. (2012), DSENT: a tool connecting emerging photonics with electronics for opto-electronic networks-on-chip modeling, *NOCS*.
- Stillmaker, A. and Baas, B. (2017), Scaling equations for the accurate prediction of CMOS device performance from 180 nm to 7 nm, *Integration* 58.
- Gupta, U. et al. (2022), ACT: designing sustainable computer systems with an architectural carbon modeling tool, *ISCA*.

**Neuromorphic machines**
- Merolla, P. A. et al. (2014), A million spiking-neuron integrated circuit with a scalable communication network and interface, *Science* 345.
- Akopyan, F. et al. (2015), TrueNorth: design and tool flow of a 65 mW 1 million neuron programmable neurosynaptic chip, *IEEE Transactions on Computer-Aided Design* 34(10).
- Davies, M. et al. (2018), Loihi: a neuromorphic manycore processor with on-chip learning, *IEEE Micro* 38(1).
- Davies, M. et al. (2021), Advancing neuromorphic computing with Loihi: a survey of results and outlook, *Proceedings of the IEEE* 109(5).
- Orchard, G. et al. (2021), Efficient neuromorphic signal processing with Loihi 2, *IEEE Workshop on Signal Processing Systems*.
- Furber, S. B., Galluppi, F., Temple, S. and Plana, L. A. (2014), The SpiNNaker project, *Proceedings of the IEEE* 102(5).
- Painkras, E. et al. (2013), SpiNNaker: a 1-W 18-core system-on-chip for massively-parallel neural network simulation, *IEEE Journal of Solid-State Circuits* 48(8).
- Stromatias, E. et al. (2013), Power analysis of large-scale, real-time neural networks on SpiNNaker, *IJCNN*.
- Mayr, C., Höppner, S. and Furber, S. (2019), SpiNNaker 2: a 10 million core processor system for brain simulation and machine learning, arXiv.
- Pehle, C. et al. (2022), The BrainScaleS-2 accelerated neuromorphic system with hybrid plasticity, *Frontiers in Neuroscience* 16.
- Moradi, S., Qiao, N., Stefanini, F. and Indiveri, G. (2018), A scalable multicore architecture with heterogeneous memory structures for dynamic neuromorphic asynchronous processors (DYNAPs), *IEEE Transactions on Biomedical Circuits and Systems* 12(1).
- Frenkel, C., Lefebvre, M., Legat, J.-D. and Bol, D. (2019), A 0.086-mm² 12.7-pJ/SOP 64k-synapse 256-neuron online-learning digital spiking neuromorphic processor in 28-nm CMOS, *IEEE Transactions on Biomedical Circuits and Systems* 13(1).
- Pei, J. et al. (2019), Towards artificial general intelligence with hybrid Tianjic chip architecture, *Nature* 572.

**Deployment, mapping and benchmarks**
- Pedersen, J. E. et al. (2024), Neuromorphic intermediate representation: a unified instruction set for interoperable brain-inspired computing, *Nature Communications* 15.
- Yik, J. et al. (2025), The NeuroBench framework for benchmarking neuromorphic computing algorithms and systems, *Nature Communications* 16.
- Davison, A. P. et al. (2009), PyNN: a common interface for neuronal network simulators, *Frontiers in Neuroinformatics* 2.
- Rotter, S. and Diesmann, M. (1999), Exact digital simulation of time-invariant linear systems with applications to neuronal modeling, *Biological Cybernetics* 81.
- Karypis, G. and Kumar, V. (1998), A fast and high quality multilevel scheme for partitioning irregular graphs, *SIAM Journal on Scientific Computing* 20(1).
- Fiduccia, C. M. and Mattheyses, R. M. (1982), A linear-time heuristic for improving network partitions, *DAC*.
- Candidates for the survey, not yet verified: SpiNeMap and PyCARL (Balaji et al. 2020); DFSynthesizer; Brian2Loihi (Michaelis et al. 2020); SpikeSim; SATA; Lava's bit-accurate process models; SpiNNaker's routing-table minimisation (Mundy et al. 2016).

**From the description to silicon**
- Bachrach, J. et al. (2012), Chisel: constructing hardware in a Scala embedded language, *DAC*.
- Lattner, C. et al. (2021), MLIR: scaling compiler infrastructure for domain specific computation, *CGO*; and the CIRCT project.
- Wolf, C. and Glaser, J. (2013), Yosys — a free Verilog synthesis suite, *Austrochip*.
- Ajayi, T. et al. (2019), Toward an open-source digital flow: first learnings from the OpenROAD project, *DAC*.
- Guthaus, M. R. et al. (2016), OpenRAM: an open-source memory compiler, *ICCAD*.
- Verilator, SymbiYosys, Amaranth, the SKY130, GF180MCU and IHP SG13G2 process design kits: their documentation, versions and licences, to be recorded in the survey.
