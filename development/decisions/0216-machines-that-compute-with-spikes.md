# 0216. Machines That Compute with Spikes: The Computer-Engineering Domain, the Neuromorphic-Computing Bridge, and a Discrete-Event Kernel in calx

- **Status:** Proposed, built and committed at the user's word (2026-12-06); it awaits the user's review.
- **Date:** 2026-12-06
- **Decided by:** Claude, overnight, at the user's request of 2026-12-06.
  - **The request:**

    > "Hi! We will begin implement a tremendous project. Specifically, we need implement a fine-grain hardware simulator with similated energy profiling features, may be in distributed parallel computing arch. Mainly for SNN. Then SNN can deploy to it. Then further from the abstract design of hardware (like the partition, partition communication, energy consume model, inner chip component, communication mechaisim, intra-chip communication etc, highly abstract), we then can from such abstract logics may move to hardware design. Don't hesitate time to consider, this is important."
  - **The design.** It was written first and is the idea record [2026-12-06-neuromorphic-machines](../ideas/2026-12-06-neuromorphic-machines.md), with its design and its schedule of thirteen phases and five gates.
  - **The go-ahead.** The user then wrote "Please as you design, proceed all this night." That was read as accepting the design's recommendations at Gate A (design §17):
    - placement by option A;
    - the proposed names;
    - this repository first;
    - the kernel and partitioning in calx;
    - both readings of "distributed parallel", the simulated machine first;
    - a generic reference machine of our own;
    - the survey in full.
  - **Open to revision.** Every one of those choices is open to the user's revision; §6 lists them.
- **Relates to:**
  - [ADR 0028](0028-neuroscience-and-the-brain-atlas.md) and [ADR 0036](0036-spiking-networks.md), neuroscience and its `snn`, on which the bridge stands;
  - [ADR 0076](0076-physical-computing.md), physical computing, whose substrates compute by the dynamics of matter (§3);
  - calx's [decision 0021](../../foundations/calx/development/decisions/0021-discrete-event-simulation.md) and [decision 0022](../../foundations/calx/development/decisions/0022-partitioning-and-placement.md), written with this record.

## 1. Context

Neuroscience's `snn` simulates spiking networks. Nothing in the infrastructure described a machine, simulated hardware event by event, or priced a run in joules.

Physical computing (ADR 0076) holds substrates as computers, a square that commutes within a tolerance with its cost in energy and materials. Its families are matter computing by its dynamics: fluids, reactions, molecules. A digital many-core chip is not a substrate of that kind. It is an architecture whose components (cores, memories, routers, links, a barrier) and their transactions are the object of study. So is the path from such an architecture to register transfer and gates.

The design (§3–§13) made four commitments:

- a machine is data, interpreted twice: by a simulator now, by a generator of hardware later;
- levels of description refine one another, each checked against the one above;
- energy is a measure on the events of a run;
- the hardware's partitions are the simulator's.

It planned thirteen phases. The night built Phases 1 to 4, the slice from the kernel to a deployed network with its energy, and wrote the survey of Phase 0.

## 2. Decision

### 2.1 Two Domains in the Order

**computer-engineering**, a field at height 0 on calx, morphe and symploke, C++ from the start, holds computing machines, their simulation event by event, their energy and, later, their path to hardware. Neuromorphic machines are its first subject. Its modules:

- `arithmetic`: fixed point bit-exact on raw integers, held to morphe's exact rationals; the machine's own generators.
- `energy`: actions and power states by name; coefficients with an interval, a grade (A, B, C) and a source; ledgers; the energy of a run, linear (P3) with exact bounds (P4) and pushforwards.
- `interconnect`: meshes, XY and YX routing, multicast trees; deadlock freedom decided on the channel dependency graph; routers and links at the level of transactions on calx's kernel.
- `neuromorphic`: neuron programs (a fixed-point language on morphe's BNF reader, typed, analysed by intervals, interpreted bit-exactly and priced by its operations); deployment images and their admission; the functional machine L1; the machine of transactions L2, with a barrier that is quiescent or periodic.
- `description`: the machine as data (`noetarium.machine/1`) and coefficient tables (`noetarium.energy-table/1`); the reference machine reference-1; claims on descriptions and deployments.

It has 68 checks in 5 programs. Its theory note is `domains/computer-engineering/theory/machines-levels-and-energy.md`.

**neuromorphic-computing**, a bridge at height 1 over neuroscience and computer-engineering, holds the deployment of spiking networks onto those machines. Its modules:

- `networks`: a network as data; Brunel's network; its run in snn (L0); the statistics of comparison.
- `deployment`: lowering with every rounding reported; mapping by calx's partitioner and quadratic assignment; the image written and admitted; the squares L1 = L2 and L0 ≈ L1.

It has 17 checks in 2 programs. Its theory note is `domains/neuromorphic-computing/theory/networks-on-machines.md`.

Neither domain writes a general method. The discrete-event kernel, partitioning and placement went to calx first (§2.2).

### 2.2 calx

- **Decision 0021, `compute/simulation`.** Parallel DEVS components on integer ticks, with channels of latency at least 1 and bags in a canonical order of intrinsic keys. Logical processes advance in conservative windows that start at the next pending event (Nicol 1993) on the scheduler's threads. Coupled models are components; digests and snapshots are provided. The same run results for every partition and number of threads (P2).
- **Decision 0022, `optimisation`.** Capacitated k-way partitioning of hypergraphs by the connectivity metric Σ (λ − 1): multilevel, k-way Fiduccia–Mattheyses on gains cached and updated through critical nets only. The quadratic assignment problem: the Gilmore–Lawler bound, exact branch and bound for small problems, iterated local search.

`snn`, standing on calx and physis alone, can later run distributed on the same kernel.

### 2.3 Levels and Their Squares

| Level | What it is | Where |
|---|---|---|
| L0 | The network's meaning: double precision, exact propagators, snn's Poisson streams | neuroscience's `snn`, read by the bridge |
| L1 | The machine's arithmetic under timestep semantics | `neuromorphic/core.hpp` |
| L2 | The machine's transactions: cores with one engine, store-and-forward routers, a barrier | `neuromorphic/machine.hpp` |
| L3–L5 | Cycles, register transfer, gates | planned |

The squares between them:

- **L1 = L2 exactly (P5).** This holds when the accumulators wrap, the barrier is quiescent and the image is admitted, and is proved in the domain's note. It is checked spike for spike and action for action.
- **L0 ≈ L1 statistically.** A balanced network is chaotic, and the two levels draw different realisations of one drive.

### 2.4 The Reference Machine

reference-1 is a generic machine whose parameters span the published ones (survey Part 1, §1.16):

- 8 × 8 cores at 1 GHz;
- each core with 1,024 neurons, 32,768 synapse words and a delay ring of 16;
- weights in s3.12 and accumulators in s15.12, wrapping;
- XY routing and the quiescent barrier.

Its table is at 28 nm and 0.9 V, from survey Part 3, §3.14. Nearly every coefficient is of grade C, with its interval and its source, and no coefficient is any vendor's.

### 2.5 Energy

The energy of a run is

E = Σ counts × energy per action + Σ residence × power per state,

with exact bounds from the coefficients' intervals, pushed forward to any grouping of components. Recosting a run under another table is a dot product. Each run reports:

- every action's share;
- energy per synaptic event in both definitions (all of it, and actions only);
- the share of the energy resting on each grade.

## 3. Alternatives Considered

- **One domain `neuromorphic-engineering` on neuroscience (option B).** It would put cores, routers and joules under neuroscience, which names none of them. The same core, router and account will serve machines that do not compute with spikes.
- **A fifteenth family of physical computing (option C).** Physical computing's square and cost account are close kin to this domain's energy. But its families are substrates computing by their dynamics, whereas a digital chip is an architecture whose transactions are the object. A neuromorphic machine may later become a backend of physical computing through the bridge, and whether the shared cost account should move to a foundation is left open (design §17, item 12).
- **SST, gem5 or SystemC as the kernel.** None is header-only. SST needs its build, its Python configuration and optionally MPI, and SystemC's delta cycles are a different semantics. None publishes the guarantee the design needs: the same run, by an intrinsic key, in every partition. SST (BSD-3) remains an external reference at scale (survey Part 2, §2.7).
- **KaHyPar or METIS behind the partitioner.** They are stronger on large instances; KaHyPar is GPL-3. A backend can sit behind calx's interface when sizes demand it (decision 0022).
- **A preset after a published chip first (Gate A, item 6).** Every chip's public record leaves parameters unstated: Loihi's accumulator overflow, TrueNorth's neuron state (survey Part 1, §1.16). A generic machine of declared parameters comes first. Presets come in Phase 7, each unstated parameter declared and graded.
- **Saturating accumulators by default.** Saturating addition is not associative, so the order in which deliveries arrive would change sums and P5 would fail. Wrapping is the default, and saturation is a declared rule whose events are counted.

## 4. Consequences

### 4.1 Checks

- **computer-engineering: 68 checks in 5 programs.**
  - Arithmetic against exact rationals: 30,000 operations and 3,000 random neuron programs.
  - Mean hops by enumeration; 300 multicasts; deadlock decided with the cycle named.
  - One link as an M/D/1 queue.
  - The exact square on 480 neurons: 11,106 spikes identical at L1 and L2, every core's every action counted alike.
  - Partition invariance over four processes on four threads.
  - Periodic ticks with a period too short giving 148,260 late deliveries.
  - reference-1 written and read back byte for byte.
  - A run costed: 10.77 µJ in [4.50, 23.26], all of it grade C.
- **neuromorphic-computing: 17 checks in 2 programs.**
  - Brunel's network against the mean-field theory: 85.7 Hz against 85.8 Hz.
  - Lowering with every rounding reported.
  - Connectivity equal to the cores each spike reaches.
  - The quadratic assignment's cost equal to the unicast links and above its bound, the XY trees using fewer.
  - The exact square on 21,194 spikes.
  - The statistical square in the regular regime by tolerances, and in the irregular regime by Welch's t over six realisations at each level.
- **calx: 47 programs pass,** among them `check_calx_simulation` and its parallel check, `check_calx_partition` (16), `check_calx_partition_cache` (2) and `check_calx_qap` (11).

### 4.2 The Experiment

`research/experiments/2026-12-06-neuromorphic-machines/` deploys Brunel's network at a fifth of its size on the whole of reference-1. The network has 2,500 neurons and 625,000 synapses, with J scaled to 0.5 mV: the irregular regime. It is deployed twice, packed into the fewest cores (20) and spread over 60 of the 64, and both deployments are run at L1 and at L2, as fast as the barrier allows and in biological real time.

- **Exact at scale.** In both deployments L1 and L2 give the same 25,161 spikes, and every core's count of every action agrees. L2 in four logical processes on four threads gives the same spikes, ticks, end and ledger.
- **Packed against spread.**
  - Packed into 20 cores, a step takes 769 ns on average, 130 times faster than biological real time. Spread over 60 it takes 294 ns, 340 times faster.
  - The energy as fast as the barrier allows is 622 µJ [254, 1,353] packed and 633 µJ [262, 1,354] spread: about 99 pJ per synaptic event, 72 to 75 of it in actions.
  - The XY trees use 2.8 and 4.8 times fewer links than unicast.
  - The quadratic assignment's cost is 36% and 5% above its Gilmore–Lawler bound, which bounds unicast traffic, not the trees.
- **In biological real time** 91% of the energy (5,065 µJ packed) is residence in power states. Packing with the 44 empty cores gated off halves it, to 2,426 µJ.
- **Periodic ticks** at the median quiescent step lose nothing spread, the 15-step delays absorbing the lag. Packed, 7.5 million weights are lost and the rate rises from 50 Hz to 82 Hz. A periodic machine is exact while every core's backlog stays within the least delay.
- **What to calibrate first.** 78% of the width of the real-time energy's interval comes from one coefficient: an idle core's power.
- **The machine against snn,** six realisations each: rates within 0.3 Hz of 48 Hz (|t| < 0.3), CVs and Fano factors with |t| < 0.8, no difference detected.

Every figure of energy rests on coefficients of grade C.

### 4.3 Found While Building

- **A barrier that never closed.** Deliveries waiting behind an update were never reported, because an engine fell idle with nothing new to say. The core now reports when an update ends with deliveries outstanding.
- **A partitioner that did not finish on dense hypergraphs.** In a random spiking network each vertex sits in hundreds of nets of hundreds of pins. Rescoring every neighbour after every move from a scan of its nets cost about 10¹² operations a pass. calx now caches the gains and updates them through critical nets only, exactly, and builds each pass's cache through a dense scratch: one cycle into 64 parts fell from 83 s to 1.4 s, with the same partition. A check compares the cache with a scan after every move.
- **Brunel's network at reduced scale is mean-driven.** With Brunel's J at a tenth of the size, the mean input is above threshold and neurons fire regularly at the theory's rate. The irregular regime needs J scaled to keep C_E J, and it is then partly synchronous. Two realisations of the reference differ by several hertz, so one pair cannot compare the levels; six at each level can, by a two-sample test.
- **The connectivity cost packs.** Minimising Σ (λ − 1) puts a network into as few cores as can hold it. The deployment gained a share of each core, so that a network can be spread.
- **Smaller faults.** `rand` by a modulus was biased, so it takes the top bits. A draw was counted when a fit dropped no bits, and no longer is. Which assignments of a program round is decided by interval analysis, not assumed.

### 4.4 The Survey's Corrections to the Design

The survey (`research/literature/reports/Neuromorphic machines, their simulation and their energy.md`: five parts, 565 references, 540 marked verified) corrects the design in these places. The design is not rewritten; its corrections are recorded here.

- **Feedback** (design §3.6). In Ghica and Jung's circuits the trace is total and an unsettled loop reads as ⊥. The design's trace "defined only on guarded loops" is another setting, and the design must say which it means (Part 2, §2.1).
- **P1 needs legitimacy:** every cycle of couplings has positive latency or a positive minimum response time (Part 2, §2.7). calx's kernel requires a latency of at least 1 on every channel, which discharges it.
- **Order-freeness belongs to the dendritic accumulator, not to the neuron's state** (Part 1, §1.16). The machine description declares the accumulator's rule.
- **The deployment square needs a middle stage L0′,** the reference model with the image's parameters. P7 needs four corrections: the threshold's error, delays exactly representable, no wrap or clip, and an a posteriori bound (Part 4, §4.7).
- **Admission against the meaning is a two-sample test with stated power** and a verdict of pass, fail or undecidable (Part 4, §4.7). The bridge's Welch test has no stated power.
- **The quadratic assignment is exact only for unicast delivery.** For tree multicast its Gilmore–Lawler bound is no bound: on a 3 × 3 mesh it gives 12 where the optimum is 8. P8 is narrowed accordingly, and a machine should declare its delivery mode (Part 4, §4.7).
- **The operating point indexes the counts.** Data enter as toggles. Correlated coefficients take an affine parameterisation, which gives exact bounds on the difference of two designs (Part 3, §3.13).
- **The register-transfer route:**
  - an IR of our own, emitting conservative Verilog-2005, RTLIL, Btor2 and FIRRTL, not SystemVerilog;
  - IHP SG13G2 as the first node for calibration, then SKY130;
  - LibreLane, not OpenLane;
  - efabless closed in 2025;
  - Gajski and Kuhn's record is the editors' introduction "New VLSI Tools", *Computer* 16(12), 11–14 (Part 5, §5.8).
- **The router's queue.** A router with several inputs contending for one output is not an M/D/1 queue (Karol, Hluchyj and Morgan 1987). P10 holds for one input (Part 2).
- **Rounding toward zero** is needed for Loihi's decays, and the program language has it.

### 4.5 Not Built

- **Phases 5 onward:**
  - L3 (cycles, virtual channels, credits);
  - presets of published chips;
  - several chips and their links;
  - distributed simulation across processes;
  - the register-transfer IR and calibration;
  - learning engines;
  - analogue and in-memory cores;
  - a work to draw it all.
- **From the survey:**
  - L0′;
  - P7's a posteriori bound;
  - operating points, toggles and affine bounds;
  - temperature;
  - delivery modes and the placement objective chosen from them;
  - latency as a constraint of mapping;
  - compressed routing tables passed through a checker;
  - a powered test of admission;
  - lower bounds and gaps for every mapping.

### 4.6 Provisional

- The names of both domains, and of `reference-1`.
- reference-1's parameters and every coefficient of its table (grade C).
- The neuron-program language's grammar.
- The names of actions and states.
- The schemas `noetarium.machine/1` and `noetarium.energy-table/1`.

## 5. Placement in the Order

computer-engineering stands at height 0 beside architecture and physical computing. neuromorphic-computing stands at height 1 beside urban science and the other bridges of height 1. It declares neuroscience (a repository of its own, attached as a submodule) and computer-engineering.

## 6. Questions for the User

1. **Gate A as read.** Was "proceed all this night" meant to accept the design's recommendations? They are option A, the names, this repository, the kernel in calx, the simulated machine first, a generic reference machine and the survey in full.
2. **Names.** Should the domain and the bridge be called `computer-engineering` and `neuromorphic-computing`, and the reference machine `reference-1`?
3. **Gate B.** Should the machine description's grammar (now JSON, `noetarium.machine/1`) and reference-1 stand?
4. **Order of what follows.** Which comes first among these?
   - L0′ and the corrected P7 (the survey's strongest correction);
   - L3;
   - presets of published chips;
   - distributed simulation;
   - a work that draws a machine and its energy.
5. **The cost account.** Should physical computing's cost account and this domain's energy account move to one foundation (design §17, item 12)?
