# Neuromorphic Machines, Their Simulation and Their Energy: Machines, Simulators, Energy Accounts, Deployment and the Path to Silicon. A Survey

*A survey of what a simulator of neuromorphic machines, with an account of their energy, onto which spiking networks are deployed and from which hardware may later be generated, can stand on. It covers five subjects. The first is the machines that compute with spikes, from TrueNorth to Darwin 3 and SpiNNaker 2. The second is the formalisms and simulators of timed hardware. The third is the estimation of energy, power and area at the level of architecture. The fourth is the deployment of spiking networks onto cores and meshes. The fifth is the path from a description of a machine to a chip. For each subject the survey states what is known and which small cases have exact answers, and says what the infrastructure lacks and what the field has not settled.*

Status: `draft` (a survey for design, 2026-12-06). Activity: research, in service of use. It serves the idea record `development/ideas/2026-12-06-neuromorphic-machines.md`, whose design and schedule are in `development/ideas/2026-12-06-neuromorphic-machines/`, and [ADR 0216](../../../development/decisions/0216-machines-that-compute-with-spikes.md) (proposed), which founded the computer-engineering domain and the neuromorphic-computing bridge on it.

## 0. Scope, Method and Synthesis

### 0.1 The Question

On 2026-12-06 the author opened "a tremendous project":

> "a fine-grain hardware simulator with similated energy profiling features, may be in distributed parallel computing arch. Mainly for SNN. Then SNN can deploy to it. Then further from the abstract design of hardware (like the partition, partition communication, energy consume model, inner chip component, communication mechaisim, intra-chip communication etc, highly abstract), we then can from such abstract logics may move to hardware design."

The design was written first. The survey was written beside it to check the design against what exists, and the night's implementation followed both.

### 0.2 How the Survey Was Made

Five surveys were written in parallel from the literature on 2026-12-06, each by a separate agent to one brief, against the design's sections. They are kept whole as Parts 1 to 5:

- **Part 1, the machines:**
  - TrueNorth, Loihi and Loihi 2 with Hala Point, SpiNNaker and SpiNNaker 2, BrainScaleS-2, DYNAP-SE and DYNAP-SE2;
  - Frenkel's ODIN, MorphIC and ReckOn, Tianjic, Darwin 3, event-driven convolution (Speck, DYNAP-CNN, Akida), and small asynchronous and statically scheduled accelerators;
  - a generic core abstracted from them, and figures usable for validation.
- **Part 2, the simulation of hardware:**
  - formalisms for timed discrete systems (DEVS, Kahn networks, traced categories of circuits);
  - parallel discrete-event simulation;
  - architecture simulators (SST, gem5 and others) and the simulators of neuromorphic hardware;
  - speed and determinism, idle cycles and mixed levels.
- **Part 3, energy, power and area:**
  - the energy of a run as a sum over counted actions (Accelergy and Timeloop), analytic models of memories, cores and networks (CACTI, McPAT, ORION, DSENT), and power from switching activity;
  - validation against silicon, reference energies of primitive operations, and scaling between nodes;
  - static power and gating, heat, embodied carbon, and the energy models proposed for spiking networks;
  - a first table of reference coefficients at 45 nm and 28 nm.
- **Part 4, deployment:**
  - interchange (NIR, PyNN, Lava) and front ends;
  - discretisation and quantisation;
  - partitioning, placement and routing;
  - benchmarking (NeuroBench), and the correctness of a deployment.
- **Part 5, from description to silicon:**
  - levels of description and their refinement;
  - hardware construction languages and intermediate representations (Chisel and FIRRTL, CIRCT, Amaranth, Kôika);
  - simulation of register transfer and formal verification;
  - open physical design (Yosys, OpenROAD, LibreLane), the open processes (SKY130, GF180MCU, IHP SG13G2) and shuttles;
  - open neuromorphic register-transfer designs.

The parts list 565 references, 540 of them marked verified in the session against a primary record.

### 0.3 Markers

Every record carries one marker:

- **[V]** verified in the session against a primary record: Crossref, a DOI resolver, a publisher's page, arXiv, or a software repository and its licence file;
- **[S]** known only from a secondary source;
- **[M]** from memory and unverified.

After a claim, a code says how it was obtained: {txt} read in the full text or source code; {abs} only the abstract; {mem} from memory. Part 5 adds {sec}, read only in a secondary source, so that such claims are not passed off as read or remembered. A [V] attests the record, not every figure attributed to it. Figures are the sources' own, with their conditions. Licences were read from the repositories' licence files on 2026-12-06; a licence can change with a later commit.

### 0.4 What the Survey Concludes

**The design stands in its structure.** It has four parts: a machine as data interpreted twice; levels of description that refine one another; energy as a measure on the events of a run; and the hardware's partitions as the simulator's. No part of the survey contradicts any of them. Each part corrects and extends the design in places, and these are the conclusions that changed what was built.

**Machines (Part 1, §1.16).**

- **The generic core holds, with eight amendments.** Every digital machine read fits the design's generic core (axon lookup, synapse rows, a delay ring, an accumulator, a neuron update, an output table) once these are made:
  - a packet may carry time;
  - the delay ring may sit on the axon's side or the neuron's;
  - a synapse row may be matched by a tag instead of addressed;
  - overflow rules are per register;
  - an update may be partial and is priced by kind;
  - output tables are bounded;
  - learning engines come in three forms, and neuron engines in four.
- **Order-freeness belongs to the accumulator.** The hypothesis that accumulation is order-free must be checked on the dendritic accumulator, where weights are summed in the order of arrival, not on the neuron's state. Loihi's 16-bit sum has no public overflow rule, so a description must declare one and mark it declared.
- **Synchronisation.** The modes are a global tick, local timers, a barrier, a static schedule, or none. Only the global tick, the barrier and the static schedule give exact functional invariance.
- **Energy per synaptic operation.** Machines are misjudged by up to an order of magnitude when an incremental figure is compared with a global one, which includes leakage and idle (ODIN: 12.7 pJ at full rate, 54 pJ at a biological rate).

**Simulation (Part 2, §2.7).**

- **The kernel.** A conservative, synchronous Parallel DEVS kernel with a canonical order of bags is confirmed, with three recommendations:
  - windows that start at the next pending event (Nicol 1993);
  - no channels of zero latency at the lower levels;
  - the infrastructure's own kernel in calx, with SST (BSD-3) kept as an external reference at scale.
- **Feedback.** The design's "feedback is a trace, defined only on guarded loops" is not Ghica and Jung's setting, where the trace is total and an unsettled loop reads as ⊥. The design must say which it means.
- **Asynchronous meshes.** Those of TrueNorth and of SpiNNaker's chip have no compositional timing semantics a simulator can use.

**Energy (Part 3, §3.13).**

- **The form holds.** The account's form, counts of actions and residences in states priced linearly with exact bounds, is the form of every published power model of a spiking chip and of Accelergy's tables.
- **Four extensions keep it linear:**
  - the operating point indexes the counts;
  - an action's data enter as a second count, its toggles;
  - an affine parameterisation of correlated coefficients gives exact bounds on the difference of two designs, the question users will ask most;
  - temperature is a coordinate of the operating point.
- **Reporting.** Energy per synaptic operation is to be reported in both definitions.
- **Validation.** Totals and breakdowns are reported apart, since tools at the level of architecture err less on totals.

**Deployment (Part 4, §4.7).**

- **A third stage.** The square L0 → L1 needs a middle stage, L0′: the reference model with the image's parameters. Then a change of parameters (shift decays, 8-bit weights) is not called quantisation.
- **Discretisation.** The step, the propagator, the order within a step, the threshold's strictness and the reset and refractory rules are a record. NIR carries none of them.
- **Admission.** Agreement with the meaning is a two-sample test with stated power and a verdict of pass, fail or undecidable, never a tolerance on one run.
- **The partitioning cost.** It is the connectivity Σ (λ − 1), not the edges cut.
- **Placement depends on delivery.**
  - The quadratic assignment is exact only for machines that unicast to each destination core.
  - For in-network multicast its Gilmore–Lawler bound is no bound: on a 3 × 3 mesh it gives 12 where the optimum is 8.
- **Gaps.** A mapping should be reported with its lower bound and gap. No published mapper does so.

**The path to silicon (Part 5, §5.8).**

- **An IR of our own.** A small register-transfer IR of our own, interpreted inside the simulator at L4 and emitted as conservative Verilog-2005, RTLIL, Btor2 and FIRRTL, is preferred to adopting Chisel, CIRCT or Amaranth. The interpreter must live in the C++ kernel, and the other back ends are reached by emission.
- **Calibration.** IHP SG13G2 is the primary open node for calibration, with SKY130 the second. ODIN's open RTL (SHL-2.0, kept in the cache) is the first external reference.
- **Shuttles.** efabless closed in 2025. The routes are now Tiny Tapeout, ChipFoundry, wafer.space, IHP's own runs and Europractice.
- **A citation.** Gajski and Kuhn's record is the guest editors' introduction "New VLSI Tools", *Computer* 16(12), 11–14.

### 0.5 What Was Built from It, and What Was Not

The night's implementation took these from the survey:

- the kernel's form (calx's decision 0021: positive latencies, canonical bags, windows from the next event);
- the accumulator as the place where order-freeness is declared (wrap by default, saturation counted);
- rounding toward zero in neuron programs, for Loihi's decays;
- the connectivity metric for partitioning (calx's decision 0022);
- the quadratic assignment's cost reported beside the XY trees' links, its bound labelled a bound on unicast traffic;
- reference-1's table at 28 nm from Part 3's §3.14, every coefficient of grade C with its source;
- comparison with the meaning over realisations by Welch's t, without stated power.

These are recorded in the ADR and left open:

- the stage L0′ and P7's a posteriori bound;
- operating points, toggles and affine bounds on differences;
- temperature;
- delivery modes declared by the machine, with the placement objective chosen from them;
- latency as a constraint of mapping;
- compressed tables passed through a checker;
- a powered test of admission;
- the register-transfer IR and calibration at IHP SG13G2.

## Part 1. Neuromorphic Machines

This part surveys the digital and mixed-signal machines that compute with spikes, from TrueNorth (2014) to Darwin 3 and Hala Point (2024) and the second SpiNNaker chip's full description (2026). It reads each machine for what the design of `development/ideas/2026-12-06-neuromorphic-machines/design.md` needs to model it: the core and its time-multiplexing, the neuron's arithmetic, the formats and capacity of synapse storage, delays, routing, packets, switching and synchronisation, learning, the links between chips, the technology and operating point, and the energy figures with the conditions under which they hold. It closes with a generic core abstracted from the machines (§1.16), a table of reference figures for validation (§1.17), and what is lacking in the infrastructure (§1.18) and in the field (§1.19). Reviews of the field frame it: Furber (2016), Schuman et al. (2022), Basu et al. (2022), Frenkel, Bol and Indiveri (2023) and Kudithipudi et al. (2025) {abs}.

### 1.1 Method, Markers and the Unit of Comparison

**Markers.** Every bibliographic record in the list at the end carries one marker:

- [V]: verified this session against a primary record (Crossref, the DOI resolver, the publisher, arXiv, or a repository with its licence);
- [S]: known only from a secondary source, which is named;
- [M]: from memory, with no verified identifier.

After each claim a code says how it was obtained: {txt} the full text was read this session, {abs} only the abstract or the title, {mem} memory. [V] attests the record, not the figure. A figure is to be relied upon only with {txt} or {abs}, and a figure marked {mem} is to be checked before it enters a fixture. Where a figure was read in one paper's table but belongs to another machine, the code is {txt} and the paper that tabulated it is named. Page and table references are to the published version where it was read, otherwise to the preprint, which is named.

**Two definitions of energy per synaptic operation.** The field compares machines by energy per synaptic operation (pJ/SOP), and the design adopts it as a derived metric (design §8.7). It is defined in two incompatible ways, and the distinction is the most important fact for validation:

- **incremental energy per SOP:** the slope of power against the rate of synaptic operations, excluding leakage and idle (clocked but inactive) power;
- **global energy per SOP:** total power divided by the rate of synaptic operations, so including leakage and idle power at the operating point.

Frenkel et al. state both for ODIN and MorphIC, through a linear power model (§1.10). For ODIN at 0.55 V and 75 MHz the incremental figure is 8.43 pJ and the global one 12.7 pJ. At a biological rate of activity the global one rises to 54 pJ, of which 78% is leakage (Frenkel et al. 2019a, §III) {txt}. A pre-silicon figure for Loihi, 23.6 pJ, is a minimum dynamic energy that excludes the neuron update. MorphIC's comparison table therefore lists it as an incremental figure, footnoted "simulation results, excluding the cost of neuron and learning engine updates" (Frenkel et al. 2019b, Table V) {txt}. Basu et al. note, more generally, that "most designs optimize energy per event by operating the neuro-cores at a high speed to amortize the static power dissipation" (Basu et al. 2022, §V) {txt}.

*Remark.* Four machines publish their power in the same linear form, which is the design's energy measure (design §8.1) restricted to constant rates:

| Machine | Published form | Source |
|---|---|---|
| ODIN, MorphIC | P = P_leak + P_idle·f_clk + E_SOP·r_SOP | Frenkel et al. 2019a, Eq. (2); 2019b, Eq. (3) {txt} |
| Speck | P = P_rest + r·E_run, fitted per power rail to stimuli of known rate | Yao et al. 2024, Methods {txt} |
| Darwin 3 | P_total = P_I + P_B + P_N·n + P_S·s (idle, baseline, per neuron, per synaptic event) | Ma et al. 2024, Results {txt} |

The coefficients of these forms are the design's action coefficients and static powers, measured, so a preset can be calibrated from them directly. The same decomposition (idle, per neuron, per synaptic event) was introduced for SpiNNaker by Stromatias et al. (2013) {mem}. That paper's full text was not read.

### 1.2 An Overview of the Machines

The table places the machines on the axes the design must parameterise. Entries are {txt} unless marked.

| Machine | Node, area | Cores × logical neurons | Neuron and arithmetic | Synapse storage | Routing family | Synchronisation |
|---|---|---|---|---|---|---|
| TrueNorth | 28 nm, 4.3 cm² | 4096 × 256 | augmented IF, integer, PRNG | 256 × 256 binary crossbar, 4 axon types | crossbar broadcast; relative dx, dy | global 1 kHz tick |
| Loihi | 14 nm, 60 mm² | 128 × 1024 compartments | CUBA LIF, 24-bit state, dendritic trees | sparse and dense formats, 1–9-bit weights | destination lists | barrier |
| Loihi 2 | Intel 4, 31 mm² (Darwin 3's table) | up to 8192 per core | microcoded program | as Loihi, plus convolution and procedural | destination lists | barrier |
| SpiNNaker | 130 nm, 102 mm² | 18 ARM968 cores | software | software, in SDRAM | source-keyed multicast (key/mask) | local 1 ms timers, no barrier |
| SpiNNaker 2 | 22FDX, 102 mm² | 152 ARM M4F PEs | software plus accelerators | software, SRAM and LPDDR4 | source-keyed multicast, 16K entries | local timers; PEs may drift |
| BrainScaleS-2 | 65 nm | 512 AdEx circuits | analogue, ×1000 time | 6-bit weight + 6-bit address per synapse | label matching at the synapse | continuous time |
| DYNAP-SE | 180 nm, 43.79 mm² | 4 × 256 | analogue AdEx-like | 64 × 10-bit CAM tags per neuron | hierarchical tags (R1, R2, R3) | continuous time |
| DYNAP-SE2 | 180 nm, 98 mm² | 4 × 256 | analogue, dendrites, delays | 64 × 11-bit CAM, 4-bit weights | source-mapped tags | continuous time |
| ODIN | 28 nm FDSOI, 0.086 mm² | 1 × 256 | LIF or Izhikevich, digital | 256 × 256 × (3+1) bits | AER in and out | event-driven |
| MorphIC | 65 nm, 2.86 mm² | 4 × 512 | LIF | 1-bit, 528k per core | hierarchical L0, L1 star, L2 mesh | event-driven |
| Darwin 3 | 22 nm, 358.5 mm² | 575 × 4096 | ISA-programmed | compressed, 1–16-bit weights | XY mesh, compressed descriptors | time steps, GALS |
| Speck | 65 nm, 6.1 × 4.9 mm | 9 cores, 328k neurons | IF, linear leak, 16-bit | 8-bit kernels | central router, 2 destinations | asynchronous |
| μBrain | 40 nm, 1.42 mm² | 336 physical neurons | IF, no multiplexing | 4-bit weights in flip-flops | layer arbiters | asynchronous, clockless |
| Shenjing | 28 nm (synthesis) | cores of 256 | IF with partial sums | 5-bit weights, 4 SRAM banks | scheduled circuits, in-network sums | static schedule |

The sections below give each row its sources and its caveats.

### 1.3 TrueNorth: A Crossbar per Core and a Tick per Millisecond

**Core.** TrueNorth holds 4096 neurosynaptic cores, one million neurons and 256 million synapses on 5.4 billion transistors in a 28 nm low-power process, 4.3 cm² (Akopyan et al. 2015, §I and §VI-C; Merolla et al. 2014) {txt}{abs}. A core has 256 axons, a 256 × 256 binary crossbar and 256 neurons. A single time-multiplexed neuron circuit computes all 256 logical neurons. The core's SRAM holds 256 rows of 410 bits, one per neuron: its row of synaptic connectivity, parameters, membrane potential, target and delivery tick. A scheduler of 12-transistor SRAM holds 16 × 256 bits, a bit per axon for each of the next 16 ticks (Akopyan et al. 2015, §V-D and §V-E) {txt}.

**Neuron and arithmetic.** The model is an augmented integrate-and-fire neuron, V_j(t) = V_j(t−1) + Σ_i A_i(t) w_ij s_j^{G_i} − λ_j. Here w_ij is the binary crossbar bit, G_i ∈ {0, 1, 2, 3} the axon's type and s_j^G a signed integer weight held per neuron per type. A spike is emitted when V is greater than or equal to the threshold (Akopyan et al. 2015, §III and §V-B) {txt}. A pseudorandom generator supports stochastic integration, leak and threshold. The leak's sign can follow the potential's, and the reset modes are programmable. Seeds are loaded through scan chains (§III, §V-B, §V-H) {txt}. The generator's polynomial is not given there. The bit widths of the weights and potential are in Cassidy et al. (2013), whose full text was not read: the weights are 9-bit signed integers {mem}.

**Delays.** Axonal delays of 1 to 15 ticks are realised at the target: the packet carries the delivery tick, and the scheduler sets the bit of the destination axon in that tick's row (Akopyan et al. 2015, §V-D) {txt}. The ring of delay slots is thus on the axon side, before the crossbar's fan-out, not on the neuron side as in design §6.1, step 4.

**Routing and packets.** The network is a two-dimensional mesh with dimension-order routing, east–west first. Each core's router is an asynchronous quasi-delay-insensitive (QDI) circuit with five ports. A packet carries dx and dy, the hops remaining in x and y as 9-bit signed integers, decremented on the way. After they are stripped, 14 bits reach the scheduler: the delivery tick (the 4 low bits of the tick counter), the destination axon's index and debug bits. Merge–split blocks at the chip's edges carry the mesh between chips (Akopyan et al. 2015, §V-C and §V-G; on the QDI style, §IV) {txt}. Each neuron targets exactly one axon of one core, and fan-out is by the crossbar: design §7.3's "broadcast to a crossbar".

**Synchronisation and determinism.** A global tick of 1 kHz divides steps. All of a tick's computation must finish within it, and the chip's operation "matches one-to-one with the software simulator", since input buffers make each core's computation deterministic within a tick whatever the order in which spikes arrive (Akopyan et al. 2015, §III) {txt}. TrueNorth runs up to 21 times faster than real time where activity allows (§VII) {txt}. It is the clearest case of design §7.7's "tick" mode.

**Power.** TrueNorth operates from 1.05 V down to 0.70 V. At the low corner (0.70 V, no activity, no synapses) it draws 42 mW, and at the high corner (1.05 V, 200 Hz, 256 synapses per neuron) 323 mW. At 0.75 V it reaches at most 58 GSOPS and at most 400 GSOPS/W, footnoted as a recurrent network at 0–200 Hz and 0–100% connectivity. A typical recurrent network at 0.75 V, 20 Hz, 128 active synapses per neuron and a 1 kHz tick draws 65 mW, or 46 GSOPS/W (Akopyan et al. 2015, §VII, pp. 1551–1552) {txt}. That is about 21.7 pJ per SOP globally, a quotient of the paper's figures and not a figure the paper states. Merolla et al. report 63 mW for video of 400 × 240 pixels at 30 frames per second (Merolla et al. 2014, abstract) {abs}. A board of 4 × 4 chips running a grid classifier in real time draws 7.2 W, of which the TrueNorth array draws 2.5 W at 1.0 V (Akopyan et al. 2015, §VIII) {txt}. Moradi et al. tabulate TrueNorth's energy per hop as 2.3 pJ at 0.77 V (Moradi et al. 2018, Table IV) {txt}.

*Caveat.* The power breakdown in Akopyan et al.'s Fig. 17 is at 0.8 V with random placement, which the authors call a worst case. Typical, maximal and worst-case figures must not be mixed in a fixture.

**Software and openness.** Esser et al. (2016) {abs} ran convolutional networks on it. The TrueNorth ecosystem of language, simulator and boards (Sawada et al. 2016) was IBM's and is not open {mem}. The successor NorthPole (Cassidy et al. 2024) {abs} is an inference accelerator, not a spiking machine, and is outside this part.

### 1.4 Loihi: Compartments, Sparse Formats and Microcoded Learning

**Chip.** Loihi is 60 mm² in Intel's 14 nm FinFET process, with 2.07 billion transistors and 33 MB of SRAM. It holds 128 neuromorphic cores and three embedded x86 cores, and is functional from 0.50 V to 1.25 V (Davies et al. 2018, "Silicon Realization") {txt}. Its mesh and cores are asynchronous and communicate by handshake tokens, without clock edges (Davies et al. 2021, §II-A) {txt}.

**Core and neuron.** A core holds up to 1024 compartments, each a current-based leaky integrate-and-fire (CUBA LIF) unit with a synaptic current u and a potential v, updated in discrete steps. Uniform pseudorandom noise may be added to u, v and the refractory delay. Compartments join into dendritic trees by join functions, and the threshold may adapt (Davies et al. 2018, "Spiking Neural Unit" and "Other Computational Primitives") {txt}. The bit widths are not in the paper. They are fixed by the open bit-accurate model in Lava (§1.15): u and v are 24-bit, the decays du and dv 12-bit unsigned, the bias a 13-bit signed mantissa with a 3-bit exponent, and the threshold a 17-bit unsigned value aligned to the most significant bits by a shift of 6 (lava-nc/lava, `src/lava/proc/lif/models.py`) {txt}.

**Synapses.** A core has 128 KB of synaptic memory (N_syn × 64 bits), 4096 output axons and 4096 input axons. Weights take 1 to 9 bits, signed or unsigned, mixed within a core. There are three sparse compressed formats and a dense one (Davies et al. 2018, "Chip Overview" and "Network Connectivity Architecture") {txt}. Population (hierarchical) connectivity compressed the synaptic resources of a convolutional sparse-coding network eighteenfold ("Algorithmic Results") {txt}. Synapses are extracted up to four at a time from 64-bit words. The core's 2 Mb of SRAM, including ECC, sits behind a dual-port wrapper over single-port banks ("Core Microarchitecture") {txt}. Davies et al. (2021) add 20 kB of routing tables per core and spikes as 32-bit messages (§II-A) {txt}.

**Delays.** Synaptic delays are realised at the dendritic accumulators. Their range trades against the number of compartments: a minimum of 8 delay units, and up to 62 "when fewer neuron compartments are needed" (Davies et al. 2018, "Core Microarchitecture") {txt}. Davies et al. (2021, §II-A) give delays of up to 63 timesteps {txt}. The ring of design §6.1 is right for Loihi, with one amendment: its depth D_max and the number of logical neurons share one memory, so that D_max × N is bounded, not each alone.

**Learning.** Plasticity is epoch-based. A rule is a sum of products of traces and weights in microcode (Davies et al. 2018, Eq. 4), each term field 4 bits wide, accumulated at 16 bits. The epoch is up to 63 steps (typically 2–8), with up to 16 terms of 32-bit words. Traces are kept at 7-bit precision with stochastic rounding (Davies et al. 2018, "Learning Engine") {txt}. This is the form design §6.5 adopts.

**Network on chip.** The mesh carries write, read-request, read-response, spike and barrier messages. It addresses 4096 cores on a chip and, by hierarchical addressing, up to 16,384 chips (Davies et al. 2018, "Chip Overview") {txt}. "For deadlock protection reasons relating to read and chip-to-chip message transactions", the mesh uses two independent physical router networks, and the cores alternate their spike messages between them ("Mesh Operation") {txt}. The core's AXON unit "generates spike messages for all fanout cores of each firing neuron" ("Core Microarchitecture") {txt}, which Davies et al. call core-to-core multicast. The routers themselves do not replicate packets: Tang et al. list Loihi and Loihi 2 with four cores per router and no multicast (Tang et al. 2023, Table 4) {txt}. A spiking compartment's output axons name destination cores, each sent unicast, and fan-out is at the destination's input axon. This is design §7.3's "destination lists". Four off-chip interfaces extend the mesh between chips, and a spike leaving the chip is encapsulated with a 32-bit header (Davies et al. 2021, §II-A) {txt}.

**Barrier.** A two-phase handshake with neighbours flushes the step's spikes and then advances the step. It is "provably deadlock-free", and its wavefronts of barrier messages are "a special category of spikes" (Davies et al. 2018, "Mesh Operation"; Davies et al. 2021, §II-A) {txt}. Barrier synchronisation across the whole mesh takes 113–465 ns for 1–32 tiles (Davies et al. 2018, Table 2) {txt}. This is design §6.7's counted wave.

**Energy.** Davies et al.'s Table 2 is the only per-action table of a large digital machine. It comes from pre-silicon SDF and SPICE simulation at 0.75 V, said to be consistent with early silicon:

| Action | Energy | Time |
|---|---|---|
| spike within a tile | 1.7 pJ | 2.1 ns |
| hop between tiles, east–west / north–south | 3.0 / 4.0 pJ | 4.1 / 6.5 ns |
| synaptic spike operation (minimum) | 23.6 pJ | 3.5 ns (maximum) |
| synaptic update, pairwise STDP | 120 pJ | 6.1 ns |
| neuron update, active / inactive | 81 / 52 pJ | 8.4 / 5.3 ns |

The bandwidth across a tile's section is 3.44 Gspike/s (Davies et al. 2018, Table 2) {txt}. Measured comparisons of Loihi against other hardware are mostly by energy–delay product at batch size one (Davies et al. 2021, §III), and the comparison of LCA with FISTA reports dynamic energy (§IV-A, Fig. 4) {txt}. In LCA over 2 to 26 chips, the slowdown was "almost entirely due to spike congestion on Loihi's chip-to-chip interfaces" (§IV-A) {txt}. That is evidence that inter-chip links, not cores, bound the large runs.

**Systems.** There are three: Kapoho Bay (two chips on a USB device), Nahuku (a board of 32 chips) and Pohoiki Springs. Pohoiki Springs holds 768 chips and 100 million neurons in five rack units, typically under 300 W (Davies et al. 2021, §II-B) {txt}. Lin et al. (2018) {abs} describe how the chip was programmed before Lava.

### 1.5 Loihi 2 and Hala Point: Microcode, Graded Spikes and the Limits of the Public Record

**What is public.** Orchard et al. describe Loihi 2's neural engine as microcode-programmable with an assembly language (Orchard et al. 2021, §II) {txt}. A program has access to:

- the neuron's state, its accumulated input, random bits and a counter of the timestep;
- conditional branching, bitwise logic, and fixed-point arithmetic with hardware multipliers.

A core holds up to 8192 neurons. Spikes may be graded with payloads of up to 32 bits, and the core supports convolution, procedural stochastic synapses and separable matrices (§II) {txt}. The paper's results come from "simulation experiments on emulated Loihi 2 hardware", not from silicon (abstract) {txt}. Intel's announcement (2021) {txt} gives:

- a pre-production Intel 4 process and a core of 0.21 mm², against Loihi's 0.41 mm² for 1024 neurons;
- up to a million neurons per chip and Ethernet interfaces;
- "up to 10× faster processing", footnoted as a Lava simulation of PilotNet with sigma-delta neurons on Loihi 2 against rate coding on Loihi;
- 15× resource density: PilotNet takes 323,815 synaptic operations on Loihi 2 against 20,250,023 on Loihi;
- two systems, Oheo Gulch (one chip) and Kapoho Point (eight chips).

Darwin 3's comparison table gives Loihi 2's die as 31 mm² (Ma et al. 2024, Table 6) {txt}. Intel's technology brief (Davis 2021) [S] is cited for it but could not be retrieved, and its figure of 2.3 billion transistors is {mem}.

**Hala Point.** Intel's announcement of April 2024 {txt} describes a system of 1,152 Loihi 2 chips:

- 1.15 billion neurons and 128 billion synapses on 140,544 neuromorphic cores, that is, 122 per chip (a quotient);
- over 2,300 embedded x86 cores, at most 2,600 W, and 20 petaops;
- over 15 TOPS/W for 8-bit operations, "early results". The footnote gives the conditions: a multilayer perceptron of 14,784 layers of 2048 neurons with 8-bit weights, driven by random noise, pruned to 10:1 sparsity, with sigma-delta neurons at 10% activation.

Sandia's report gives its arrival as 1 February 2024, and Hala Point as ten times faster and fifteen times denser than Pohoiki Springs (Sandia Lab News 2024) {txt}. Shrestha et al. (2024) {abs} report video and audio processing on Loihi 2. Its full text was not read.

*Caveat.* No per-action energy table for Loihi 2 is public. The microcode's instruction set, the bit widths of its registers, the generator of its random bits and its router are documented to members of Intel's Neuromorphic Research Community (INRC) under agreement. Lava's own README says that "specific sensitive components supporting architectures like Intel Loihi may remain proprietary to Intel and will be shared as extensions to eligible users" {txt}. A Loihi 2 preset can therefore be built only at the level of the public papers. Its energy can only be scaled or synthesised (grades C and A for another node, design §8.4), never measured.

### 1.6 SpiNNaker: Neurons in Software, and Packets That May Be Dropped

**Chip.** The SpiNNaker chip holds 18 ARM968E-S cores in UMC's 130 nm process, with over 100 million transistors. Its die is 102 mm². It is globally asynchronous and locally synchronous (GALS), draws at most 1 W with all cores at the nominal 180 MHz, and reaches 3.96 GIPS (Painkras et al. 2013, abstract and §VI-A) {txt}. Each core has 32 KB of instruction memory and 64 KB of data memory, and the package carries a 128 MB mobile DDR SDRAM (§I, §IV-A) {txt}. A board of 48 nodes draws at most 60 W (§VI-B) {txt}.

**Neurons in software.** A neuron's update costs 33 instructions for a simple model and 93 for a complex one, and a synaptic event 6 instructions (Painkras et al. 2013, §VII, pp. 1950–1951) {txt}. Furber et al. report 250k neurons and 80M synapses in real time on a 48-node board at about 1 W per package, and 1.8 billion connections per second. That is "a few nanojoules per event and per neuron" (Furber et al. 2014, §VI) {txt}. A core can in principle process 10 million connections per second, and software saturates at about half (§II-A) {txt}. Basu et al. tabulate the chip at 64 MSOPS and 1 W, so 64 MSOPS/W (Basu et al. 2022, Table I) {txt}. For SpiNNaker, design §6.8's resource is right: a neuron program's cost is counted in instructions from a table such as Painkras's.

**Packets and routing.** Spikes travel between cores and chips as address events, after Boahen (2000) {abs}. SpiNNaker's packets are 40 or 72 bits: a control byte and one or two 32-bit words. There are four types: multicast, point-to-point, nearest-neighbour and fixed-route (Painkras et al. 2013, §IV-B) {txt}. Multicast routing looks a 32-bit key up in a ternary associative memory of 1024 entries. Furber et al. describe its four states as match 0, match 1, match all and no match (Furber et al. 2014, §II-B) {txt}. A key that matches no entry follows the default route, straight through the node, and failures of inter-chip links are handled by emergency routing (Painkras et al. 2013, §III-E and §IV-B) {txt}. The topology is a two-dimensional triangular toroidal mesh, six full-duplex links per chip (Painkras et al. 2013, §IV) {txt}. Off chip, links are self-timed 2-of-7 non-return-to-zero; on chip, 3-of-6 return-to-zero (§IV) {txt}. Parity, framing and time-outs are checked (§III-E) {txt}. Mundy et al. (2016) {abs} minimise key/mask tables by exploiting the order of entries, which design §7.3 names as a deployment pass. The chip's GALS interconnect is described by Plana et al. (2007; 2011) {abs}.

**Loss and order.** The order of packets is nondeterministic, and "occasionally packets may be dropped to avoid communication deadlock" (Furber et al. 2014, §I-C) {txt}. Painkras et al. describe the network's optimisation for "short, fast packets whose delivery is not guaranteed". A control packet may be dropped irrecoverably, 16-bit keys for system packets limit a machine to 64K nodes, peripherals are not gated, and the cores' clocks cannot be scaled one by one (Painkras et al. 2013, §VII-C) {txt}. Each core runs on its own 1 ms timer, and there is no barrier: a step that overruns is a deadline missed, not a step stretched. SpiNNaker therefore falls outside the exact functional invariance of design §4.1, and is compared within a tolerance with losses counted, as §7.8 foresees.

**Scale.** The million-core machine is 1200 boards and draws up to 75 kW (Furber et al. 2014, §III-C) {txt}. Simulations of the cortical microcircuit on it were compared with NEST by van Albada et al. (2018) {abs} and run in real time by Rhodes et al. (2020) {abs}. Those comparisons, read in full, would give the best whole-system reference for the design's L1 against `snn`. The software stack sPyNNaker is open under Apache-2.0 (SpiNNakerManchester/sPyNNaker) {txt}.

### 1.7 SpiNNaker 2: Accelerators, Per-Element Voltage Scaling and Ternary Routing

**Chip.** The SpiNNaker 2 chip (Scholze et al. 2026) {txt} holds 152 processing elements (PEs) in GlobalFoundries' 22FDX process, on 102 mm² with 158.6 Mbit of memory and 266 million gate equivalents. Each PE has an ARM Cortex-M4F with 128 kB of SRAM and accelerators:

- exponential and logarithm units;
- a pseudorandom generator giving 32 bits per cycle per PE, beside a true random generator;
- rounding and saturation with stochastic rounding;
- a 16 × 4 array of multiply–accumulate units on 8 or 16 bits;
- DMA.

Höppner et al. give the MAC array's accumulator as 29 bits, with power levels at 0.50 V and 0.60 V and the SRAM at 0.80 V (Höppner et al. 2021, Fig. 8) {txt}.

**Routing.** The router runs at 400 MHz with 16K entries of 32-bit key and mask (ternary). A multicast packet is 40 bits with an optional payload of up to 128 bits. There are core-to-core, nearest-neighbour and global read and write packets (Scholze et al. 2026, §III) {txt}. Packets are routed X/Y first, and the router has "an improved packet-dropping mechanism" (Höppner et al. 2021, §III) {txt}. The on-chip NoC is a two-dimensional mesh with 192-bit flits at 300 MHz. Six chip-to-chip links are of two kinds: short-range at 6 Gbit/s and 0.5 V with 96-bit packets, and long-range LVDS at 2 Gbit/s with 8b10b coding. There are also 1 Gbit/s UDP Ethernet and LPDDR4 (Scholze et al. 2026, §III) {txt}.

**Operating points.** A PE runs at 150 MHz and 0.5 V or at 300 MHz and 0.8 V, with voltage and frequency scaled per PE and adaptive body bias (Scholze et al. 2026) {txt}. Höppner et al. (2021, abstract) describe the scaling as "driven by spiking activity" {txt}, after Höppner et al. (2017), whose text was not read. The chip's baseline power is under 250 mW. It runs over 150k neurons and over 1.8 billion synaptic events per second at a 1 ms step. A core reaches up to 12 million synaptic events per second at 1024 neurons, sparse, at 300 MHz. In INT8 it gives 4.5 TOPS and 2.7 TOPS/W (Scholze et al. 2026, abstract and §IV) {txt}. A DVS-gesture network of 7859 neurons on 57 cores saves 28% of energy when the power level is chosen automatically rather than held high (§IV) {txt}. The test chip's total leakage at 85 °C is given as 8.4 mW in the "bc" corner and 2.7 mW in the "tc" corner (Höppner et al. 2021, §IV) {txt}. The neuron's state is updated in software by Euler's method (Scholze et al. 2026, §IV) {txt}.

On a test chip, Höppner et al. measure about 10 pJ per "equivalent" synaptic event for a factorised connection matrix: the events it would have had unfactorised, after Braindrop. Counting the hardware's own multiply–accumulates and additions, the figure reaches about 20 pJ at higher dimensions. Both are dynamic energy per time step divided by events (Höppner et al. 2021, §VI) {txt}.

*Caveat.* The arXiv text of Höppner et al. (v2) retains drafting notes in the measurement section. Its figures are to be used with that in mind. Scholze et al.'s Tables 2–6 are typeset as images and could not be read as text.

**Determinism.** Scholze et al. state that "PEs may get out of phase if the processing demand is too high, hence exact reproducibility is not guaranteed" (Scholze et al. 2026, §IV) {txt}. Like its predecessor, SpiNNaker 2 is compared within a tolerance. Its scripts are published at gitlab.com/tud-hpsn/public/s2-chip-paper (Scholze et al. 2026) {txt}. Mayr et al. (2019) {txt} describe the planned system of ten million cores, and Scholze et al. an installation of 35k chips and five million cores in eight racks (§V) {txt}.

### 1.8 BrainScaleS-2: Accelerated Analogue Neurons with Digital Plasticity Processors

**Chip.** BrainScaleS-2 (Pehle et al. 2022) {txt} is a mixed-signal chip in 65 nm with 512 adaptive exponential (AdEx) neuron circuits. They run in continuous time, a thousand times faster than biology. There are four quadrants, each with a crossbar of 256 × 128 synapses, 131,072 in all. Each synapse stores a 6-bit weight and a 6-bit source address in SRAM, and an incoming event's label is matched against the address. Each neuron has 24 calibratable parameters. Each synapse has a correlation sensor for spike-timing-dependent plasticity, read by a 512-channel column ADC. Two plasticity processing units (PPUs), SIMD processors with vector units of 128 × 8 or 64 × 16 bits, run plasticity rules as programs. Events are graded by presynaptic modulation. An event router arranged as a cross distributes events, and an FPGA connects the chip to the host (Pehle et al. 2022, §2) {txt}. Aamir et al. (2018) {abs} describe the neuron circuits, and Friedmann et al. (2017) {abs} the hybrid plasticity of the prototype.

**Energy.** A network of 256-246-10 neurons classifying 16 × 16 MNIST by time to first spike uses 8.4 µJ per classification at 96.9% accuracy. The chip draws 175 mW, excluding the host and the FPGA. Ten thousand test samples take 0.937 s in all, of which 480 µs is the network's time on chip (Göltz et al. 2021, Table 1 and Methods) {txt}. A prototype chip learning a task in closed loop draws 57 mW excluding the FPGA, about 23 µJ per iteration including plasticity and the environment (Wunderlich et al. 2019, §3) {txt}. Billaudelle et al. (2020) {abs} describe its versatility in emulation, Cramer et al. (2022) {abs} surrogate-gradient training on it, and Müller et al. (2022) {abs} its modelling stack, of which `hxtorch` is open under LGPL-2.1 (electronicvisions/hxtorch) {txt}.

**BrainScaleS-1.** Its predecessor was a wafer-scale system (Schemmel et al. 2010) {abs}, accelerated by 10³ to 10⁵ {mem}. It is retired here as a preset, kept as a reference for wafer-scale interconnect.

*Remark.* BrainScaleS-2's synapse-side label matching is a tag scheme in the sense of design §7.3: the row of synapses receives an event and each synapse decides by comparing a stored address. Its L1 is continuous-time with mismatch and calibration (design §6.9). Its refinement check is statistical, and its "step" is the accelerated biological millisecond.

### 1.9 DYNAP-SE and DYNAP-SE2: Subthreshold Neurons and Two-Stage Tags

**DYNAP-SE.** The chip (Moradi et al. 2018) {txt} is in a 0.18 µm 1P6M process, 43.79 mm² (core 38.5 mm²). It holds 4 cores of 256 analogue adaptive exponential neurons, 1k neurons and 64k synapses in all. Each neuron has 64 content-addressable words of 10-bit tags (fan-in 64), each with a 2-bit synapse type, and a fan-out of up to 4k. A neuron's routing words in SRAM are 20 bits: a 10-bit tag, a 6-bit header (2 bits each of ΔX and ΔY and 2 sign bits) and a 4-bit mask of destination cores (Moradi et al. 2018, §III–IV) {txt}. Routing is in three levels:

- R1 broadcasts within a core;
- R2 is a tree within a chip;
- R3 is a two-dimensional mesh between chips.

All are QDI asynchronous circuits. The memory needed is under 1.2k bits per neuron, against 160k for conventional routing at a fan-out of about 10k (§II) {txt}. A broadcast takes 27 ns, about 38 Mevents/s. Latency across a chip is 15.4 ns, and an R3 hop takes 2.5 ns, 400 Mevents/s. Supplies run from 1.3 V to 1.8 V (§V) {txt}. The measured energies of Table III:

| Operation | 1.8 V | 1.3 V |
|---|---|---|
| generate one spike | 883 pJ | 260 pJ |
| encode a spike and append its destinations | 883 pJ | 507 pJ |
| broadcast an event to the same core | 6.84 nJ | 2.2 nJ |
| route an event to a different core | 360 pJ | 78 pJ |
| extend the pulse from a CAM match | 324 pJ | 26 pJ |

Table IV gives the energy per hop as 17 pJ at 1.3 V {txt}.

**DYNAP-SE2.** The successor (Richter et al. 2024) {txt} is in 180 nm, 98 mm², with 1024 analogue neurons in 4 cores of 16 × 16. It adds conductance-based dendrites (AMPA, NMDA with voltage gating, GABA_A, GABA_B), homeostasis, spike-frequency adaptation and short-term plasticity. Each neuron has 64 synapses, each with an 11-bit CAM, a 4-bit weight and a 2-bit delay class (precise or mismatched). Four neurons' dendrites can be merged into one, giving 256 synapses per neuron (Richter et al. 2024, §2 and §5.3) {txt}.

Routing is now source-mapped. Each neuron has four 23-bit SRAM entries, each holding a tag, dy, dx and a 4-bit mask of target cores, all sent when the neuron fires. An entry whose core mask is 0000 is dropped by the router. Between chips the events are routed dimension-ordered on a grid of trees: west or east while dx ≠ 0, then south or north. Within a core the 11-bit tag is broadcast to 256 neurons × 64 synapses. Two events with the same tag cannot be told apart, which is how synapses are shared (§5.1) {txt}. A soma consumes 150 pJ per spike at 80 Hz for the thresholded model, and 300 pJ for the exponential one (§4.1) {txt}.

*Caveat.* The delayed pulse extender of a DYNAP-SE2 synapse ignores a second spike that arrives within the delay: "if the inter-spike interval is shorter than the delay, the second spike will be ignored" (Richter et al. 2024, §3.3) {txt}. That is a loss inside a synapse, not in a network, and design §7.8 should count it as one.

**Software.** SynSense's Rockpool, which targets its chips, is under AGPL-3.0, and Sinabs under Apache-2.0 (SynSense/rockpool; synsense/sinabs) {txt}. The AGPL's reach matters if the infrastructure ever links to Rockpool, and does not if it only reads published parameters.

### 1.10 Frenkel's Processors: ODIN, MorphIC and ReckOn

These three small digital processors are the best documented machines in the field for the design's purposes. Each publishes a power model with its coefficients, and the hardware description of two of them is open.

**ODIN.** The chip (Frenkel et al. 2019a) {txt} is 0.086 mm² in 28 nm FDSOI. It has 256 neurons and 64k synapses, each a 3-bit weight with one mapping bit, under spike-driven synaptic plasticity (SDSP), at 0.68 µm² per synapse. A neuron is LIF or a phenomenological Izhikevich model with twenty behaviours. Input and output are AER, and the crossbar is time-multiplexed. A synaptic operation takes two clock cycles. The chip runs at 75 MHz and 0.55 V or at 100 MHz and 0.8 V; nine test chips were measured at 24 °C. The power model P = P_leak + P_idle·f_clk + E_SOP·r_SOP (Eq. 2), whose E_SOP includes reading and updating the synapse and the neuron, has these coefficients at 0.55 V (Frenkel et al. 2019a, §III and Fig. 8b, from the arXiv text):

- P_leak = 27.3 µW;
- P_idle = 1.78 µW/MHz;
- incremental E_SOP = 8.43 pJ.

Globally, at 75 MHz and 37.5 MSOP/s, P = 477 µW and E_tot,SOP = 12.7 pJ, of which leakage is 6% and idle power 28%. At a biological rate (every neuron at 10 Hz, 650 kSOP/s, a 1.3 MHz clock), P = 35 µW and E_tot,SOP = 54 pJ, of which leakage is 78%. Classifying MNIST at 84.5% by a rank-order code costs 15 nJ per inference at 0.55 V (§III) {txt}. ODIN's hardware description is open under the Solderpad Hardware Licence 2.0 (ChFrenkel/ODIN) {txt}.

*Caveat.* A figure in the arXiv layout of ODIN shows 5.5 pJ and 9.8 pJ where the text and the specification in Fig. 8b say 8.43 pJ and 12.7 pJ. The text's values are used here, and the published version should be checked before they enter a fixture.

**MorphIC.** The chip (Frenkel et al. 2019b) {txt} is 2.86 mm² in 65 nm (3.50 mm² with pads, 1.59 mm² of SRAM macros). It holds 4 cores of 512 LIF neurons, 2k neurons in all, and over 2M binary synapses (528k per core, 738k per mm²). Synapses learn by stochastic SDSP, whose randomness comes from an unfolded LFSR. Routing is hierarchical, each level with its own fan-in and fan-out (Table I):

- L0 within a core: fan-in 512, fan-out 512;
- L1, a star between cores: fan-in 512, fan-out 3 × 512;
- L2, a mesh between chips: fan-in 32, fan-out 4.

The specification at 0.8 V and 1.2 V (Table I) {txt}:

| Quantity | 0.8 V | 1.2 V |
|---|---|---|
| maximum clock | 55 MHz | 210 MHz |
| leakage power | 45 µW | 190 µW |
| idle power | 41.3 µW/MHz | 94.0 µW/MHz |
| energy per SOP (incremental) | 30 pJ | 65 pJ |
| energy per L2 hop | 9.0 pJ | 20.3 pJ |
| energy per L1 hop | 1.7 pJ | 3.8 pJ |
| L2 router bandwidth | 2.3 Mpackets/s/link | 5.7 Mpackets/s/link |
| core bandwidth (maximum r_SOP) | 55 Mpackets/s | 210 Mpackets/s |

The global energy is 51 pJ per SOP at 0.8 V, 55 MHz and 110 MSOP/s with all cores (§III) {txt}. MNIST at 97.8% by rate coding costs 205 µJ per classification. Rank-order coding costs 21.8 µJ, at 5.45 mW for 250 classifications per second, for 1.9% less accuracy (§III) {txt}. MorphIC's Table V gives TrueNorth's total energy as "26 pJ at 0.775 V" {txt}, a figure taken from a source this survey did not read.

**ReckOn.** The chip (Frenkel and Indiveri 2022) {txt} is a sub-mm² spiking recurrent network processor in 28 nm. It has up to 256 LIF neurons with all-to-all input and recurrent connectivity, 8-bit weights in two 64 kB SRAMs, and up to 16 leaky-integrator outputs. It is time-stepped. A modified e-prop with stochastic 8-bit updates learns on chip over seconds. The eligibility traces scale with neurons, not synapses, so learning adds 0.8% to the memory. It works within 150 µW, accelerated up to 98 times at 0.5 V. Its hardware description is open under the Solderpad Hardware Licence 2.1 (ChFrenkel/ReckOn) {txt}.

*Rationale.* ODIN and ReckOn are the only silicon-proven spiking processors whose register-transfer source is open under a permissive licence, with a published power model. They are therefore the natural first presets for the design's L3 to L5 checks (design §11). A generated register-transfer description can be compared with ODIN's own, and a synthesis at an open node can be read against the measured coefficients scaled by a declared law. Frenkel, Bol and Indiveri (2023) {abs} review the trade-offs between bottom-up and top-down neuromorphic design.

### 1.11 Tianjic: A Hybrid Core for Spikes and Activations

Tianjic (Pei et al. 2019; Deng et al. 2020) {abs} unifies spiking and artificial networks in one many-core chip, demonstrated on an unmanned bicycle (Pei et al. 2019, abstract) {abs}. Neither full text was read. From memory, the chip is in 28 nm, with 156 functional cores, about 40,000 neurons and 10 million synapses {mem}. Basu et al. tabulate it at 608 GSOPS and 937 mW in spiking mode, 649 GSOPS/W (Basu et al. 2022, Table I) {txt}. They observe that its throughput comes "at the expense of a higher >900 mW power consumption, without power-efficient asynchronous circuits" {txt}. Tang et al. list it with one core per router and multicast (Tang et al. 2023, Table 4) {txt}. For the design, Tianjic is the case of a core whose neuron engine has two modes, spiking and real-valued, behind one routing fabric. A neuron program with a real-valued payload covers it.

### 1.12 Darwin and Darwin 3: An Instruction Set for Neurons and Learning Rules

**Darwin.** The first Darwin (Shen et al. 2016) {abs} was a neuromorphic co-processor for spiking networks.

**Darwin 3.** Its successor (Ma et al. 2024) {txt} is in 22 nm, 358.5 mm². A 24 × 24 mesh of nodes holds a RISC-V management core at (0, 0) and 575 neuron cores, each time-multiplexing 1 to 4096 logical neurons. The chip supports up to 2.35 million neurons and 100 million synapses. It is globally asynchronous and locally synchronous: click elements carry data across clock domains in two cycles, and the nodes run at different frequencies, typically 300–400 MHz (Ma et al. 2024, "The Darwin3 chip architecture" and Table 6) {txt}.

**Instruction set.** Neurons and learning rules are programmed in a domain-specific instruction set of ten primary instructions and a few extended ones (ADD, SUB, MUL, shifts, logic, moves, compare and jump, stack, and DIV and EXP as pseudo-instructions). The primary instructions load and store state variables and parameters in parallel, selected by one-hot codes, and update:

- currents and potentials;
- learning state, as LS_k(t+1) = LP_l × LS_m(t) + LC_n;
- weights, as WT(t+1) = WT(t) + LP_m ∏ LS_n.

A further instruction generates spikes (Tables 2–4) {txt}. Code is up to 28.3 times denser than with a generic instruction set {txt}. This is a third form of neuron engine beside Loihi 2's microcode and SpiNNaker's general-purpose cores. Design §6.2's neuron programs should be able to express its fixed templates: products of selected states with parameters, plus constants.

**Connectivity.** Connections are compressed after Loihi's scheme, with linked descriptors whose "last" flag marks non-terminal nodes of a multicast. Fan-in and fan-out per core improve by up to 4096 and 3072 times over the physical memory's depth. Weights take 1, 2, 4, 8 or 16 bits {txt}. Routing is XY on the mesh. Between chips, compression and decompression units at the four edges route by source and destination addresses with no translation {txt}. Transmission delay is 2N + 2(N+1) cycles over N routers and N+1 asynchronous links {txt}.

**Energy.** At 333 MHz, a core supply of 0.8 V and an I/O supply of 1.8 V, the measured average is 5.47 pJ per SOP, within the decomposition P_total = P_I + P_B + P_N·n + P_S·s (Ma et al. 2024, Results and Table 6) {txt}. The authors add that the metric "is directly influenced by factors such as the manufacturing process, power supply voltage and operating frequency, making fair comparison challenging" {txt}. Their comparison table cites ANP-I (Zhang et al. 2023), a 28 nm asynchronous processor at 1.5 pJ/SOP (record's title) {abs}.

### 1.13 Event-Driven Convolution: Speck, DYNAP-CNN and Akida

**Speck.** The chip (Yao et al. 2024) {txt} is an asynchronous system on chip in 65 nm low-power 1P10M CMOS, 6.1 × 4.9 mm. It carries:

- a DVS sensor of 128 × 128 pixels;
- an event pre-processing core;
- nine SNN cores, 328k neurons in all, which compute convolution, pooling or fully connected layers;
- a readout core.

A central router sends events from any core to any other, one event per destination for up to two destinations. A synaptic operation reads a signed 8-bit kernel weight, skipping zero weights, and performs read–add–check–write on a signed 16-bit neuron word. The neuron is integrate-and-fire with a linear leak and reset by subtraction or to zero (Methods) {txt}. At 1.2 V the processor's resting power is 0.42 mW and the DVS's 0.15 mW. A single spike passes through the system in 3.36 µs. On the gesture task, masking half the input by attention lowers the total power from 9.5 mW to 3.8 mW, and the lowest-power sample takes 0.70 mW. The energy per operation, E_run, is fitted per rail and given in the supplementary Table S2 {txt}, which was not read. DYNAP-CNN, an event-driven convolutional ASIC shown in live demonstration by Liu et al. (2019) {abs}, is its predecessor without the sensor {mem}.

**Akida.** BrainChip's Akida is documented mostly through its software. The MetaTF user guide states that Akida layers "only perform integer operations using 8-bit or 4-bit quantized inputs and weights", except fully connected layers learning at the edge (Akida 1.0 only), where inputs and weights are 1-bit. A device "holds a version and the hardware topology of the mesh" of processing nodes (BrainChip, MetaTF documentation) {txt}. Its microarchitecture, routing and energy per operation are not in a primary paper this survey found. Habara et al. (2025) {abs} report energy-aware regularisation on it. From memory, the AKD1000 has 80 neural processing units in 28 nm {mem}. Demler's report (2019) [S] is cited by Tang et al. for the rest.

### 1.14 Small Asynchronous and Statically Scheduled Accelerators

**μBrain.** The chip (Stuijt et al. 2021) {txt} is 40 nm, 2.82 mm² with pads and 1.42 mm² without. It is fully digital and clockless: arbiters and local oscillators drive the logic only when spikes arrive. Its 336 neurons are physical, not time-multiplexed: a recurrent layer of 256 and two layers of 64 and 16. They are integrate-and-fire with 4-bit weights in flip-flops. A neuron fires when its accumulator overflows, and an underflow is held at zero, so the accumulator saturates at the bottom. A radar gesture task costs 70 µW and 340 nJ per classification {txt}. Stuijt et al. note that "input spike arbitration does not preserve the timing of interarrivals" (§2.3, footnote 1) {txt}. Like DYNAP-SE2's pulse extender, this is a departure from the ideal model that design §4.1 must count.

**Shenjing.** The accelerator (Wang et al. 2020) {txt} is synthesised in 28 nm, not fabricated. It is a grid of cores of 256 neurons with synapses in four SRAM banks and 5-bit weights. Two networks on chip are both software-defined, with no buffers, no virtual channels and no routing or flow-control logic:

- a spike network for 1-bit spikes;
- a partial-sum network that adds 16-bit partial sums in the routers, so that one layer's sum is built across cores before the neurons fire.

Routes are scheduled cycle by cycle by the mapping tool. Table II gives the synthesised energies of atomic operations at 120 kHz: a partial-sum SUM 1.25 pJ, SEND 1.44 pJ and BYPASS 1.48 pJ; a spike router SPIKE 2.24 pJ, SEND 2.35 pJ and BYPASS 1.24 pJ. Logic was synthesised at 0.85 V and SRAM at 1.05 V. Architectural power is these energies multiplied by counts of operations from a functional simulator, checked against RTL simulation on an MNIST MLP: 1.26 mW for 10 cores. Inter-chip I/O is assumed to cost 4.4 pJ/bit (§IV–V) {txt}. Shenjing's estimator is exactly the design's measure of §8.1 at grade "synthesised".

**SENECA.** The core (Tang et al. 2023) {txt} pairs a RISC-V controller with a loop buffer executing microcode over neural processing elements. It is 0.47 mm² per core synthesised in GF 22 nm and about 2.8 pJ per synaptic operation in an instruction-level benchmark with data reuse. Its Table 2 gives energies per bit from Cadence Joules (22FDX, typical corner) {txt}:

| Memory | Size | Energy per bit | Static per bit |
|---|---|---|---|
| register file | 256 b to 1 kb | 8–12 fJ | 600–610 pW |
| SRAM | 256 Kb | 180 (read) to 220 (write) fJ | 10 pW |
| STT-MRAM | 36.8 Mb | 2,000 fJ (read) | 0 |

These are ready-made coefficients for design §6.3's per-bit memory actions. Tang et al.'s Table 4 classifies the routers of large machines by cores per router, multicast and compression {txt}. Their NoC has a small multicast table and falls back to unicast for irregular connectivity.

**NeuronFlow and GrAI.** NeuronFlow (Moreira et al. 2020) {abs} is a neuromorphic processor architecture for "live AI" applications, the architecture behind GrAI Matter Labs' processors {mem}. Tang et al. list it with one core per router and no multicast (Table 4) {txt}. Its full text was not read.

**Others, 2018–2026.** The following records were verified, and their headline figures read from titles or abstracts only {abs}:

- Intel's 10 nm research chip: 4096 neurons, 1M synapses and 3.8 pJ/SOP with on-chip STDP and sparse weights (Chen et al. 2019);
- Park et al.'s 65 nm processor: 236.5 nJ per classification with on-chip learning at 7.5% overhead (Park et al. 2019);
- Pu et al.'s 5.28 mm² processor at 4.5 pJ/SOP, with a congestion-aware router (Pu et al. 2021);
- ANP-I, at 1.5 pJ/SOP (Zhang et al. 2023);
- SNE, an energy-proportional accelerator for sparse event-based convolution (Di Mauro et al. 2022).

Earlier machines frame them: IBM's 45 nm cores of 2011 (Seo et al. 2011; Merolla et al. 2011, "45 pJ per spike" in its title) {abs}, ROLLS (Qiao et al. 2015) {abs} and Neurogrid (Benjamin et al. 2014) {abs}.

### 1.15 Open, Bit-Exact Models and What Lies Behind Agreements

**Lava.** Intel's Lava (lava-nc/lava) {txt} is licensed "with permissive open source BSD 3 licensing". Its "lower level components … that map algorithms to different hardware backends" are under LGPL-2.1, and components specific to Loihi "may remain proprietary to Intel". The files read carry `SPDX-License-Identifier: BSD-3-Clause`. Its process models tagged `bit_accurate_loihi` give the most precise public account of Loihi's arithmetic {txt}:

- **current:** u ← sign(x)·(|x| ≫ 12) + (a ≪ 6), where x = u·(4096 − (du + 1)). The product is truncated toward zero, and du carries a hidden offset of 1 so that a decay of exactly 4096 is reachable. On overflow, u wraps modulo 2²⁴.
- **voltage:** v ← clip(sign(y)·(|y| ≫ 12) + u + b, −(2²³ − 1), 2²³ − 1), where y = v·(4096 − dv) and b = bias_mant·2^bias_exp. v saturates.
- **spike and reset:** a spike when v > θ ≪ 6, a strict inequality, and v ← 0 on a spike.
- **synapses:** the bit-accurate dense synapse clips weights to 8 bits and truncates them to the declared number of weight bits under a sign mode (excitatory, inhibitory, mixed). It sums the weights of the active inputs, shifts the sum by a weight exponent, and delivers it one step later. A comment notes that the one-step buffer "prevents deadlocking in networks with recurrent connectivity". No overflow rule for the 16-bit accumulated activation appears in the code (`src/lava/proc/dense/models.py`) {txt}.

**Brian2Loihi.** Michaelis et al. (2022) {txt} reconstructed the same unit "with pen and paper" and showed that Brian with the right rounding and update schedule "is enough to exactly reproduce Loihi's behavior". In a network of 400 excitatory and 100 inhibitory neurons, all spikes matched for all steps. For synaptic input and voltage it uses rounding away from zero, x ↦ sign(x)·⌈|x|⌉, applied to the decrement. Since |v| − ⌈|v|·d/4096⌉ = ⌊|v|·(4096 − d)/4096⌋ for integer v, that agrees with Lava's truncation of the decayed value. The weight mantissa takes ranges [0, 255], [−255, 0] or [−256, 254] by sign mode, and traces are clipped at 21 bits. Plastic weights are rounded stochastically, and "since this rounding procedure is probabilistic and the details of the random number generator are unknown, rounding introduces discrepancies when emulating Loihi" {txt}. The package is under MIT (sagacitysite/brian2_loihi) and Brian 2 itself under CeCILL 2.1 {txt}.

*Remark.* Two corrections to design §6.2 follow. The example program `cuba_lif_q` rounds to nearest and fires on v ≥ θ, whereas Loihi truncates the decayed value toward zero and fires on v > θ. And the overflow rule differs between u (wrap) and v (saturate), so rounding and overflow must be declared per operation, as §6.2 already allows, not per program. A preset `loihi_cuba_lif` written in the design's language and held to Lava's bit-accurate model on random inputs is a direct check of the neuron engine (design §13).

*Caveat.* Bit-exactness stops at randomness. Loihi's noise and stochastic rounding use a generator whose polynomial is undisclosed, so design §6.6's promise that "L1 and the hardware agree draw for draw" can be kept only for machines whose generators are published. Among those read, MorphIC states an unfolded LFSR without its polynomial in the text read, TrueNorth loads seeds by scan chain without stating its generator, and SpiNNaker 2 has a 32-bit-per-cycle generator and a true random source.

**Other open software.** Apart from Lava, the open stacks are sPyNNaker (Apache-2.0), hxtorch (LGPL-2.1), Sinabs (Apache-2.0), Rockpool (AGPL-3.0) and NeuroBench's harness (Apache-2.0) {txt}. TrueNorth's, Akida's (beyond its Python package) and Loihi 2's low-level tools are not open.

### 1.16 A Generic Core Abstracted from These Machines

Design §6.1's eight steps hold for every digital machine read, with the amendments below. Each is either a correction (C), where a machine contradicts the design, or an extension (E), where the design is right but too narrow.

1. **(E) The packet may carry time.** TrueNorth's packet carries the delivery tick's low 4 bits (§1.3). Step 1's "in some machines, a step" should be "a step stamp or a delivery tick modulo the scheduler's depth".
2. **(C) The delay ring may sit on the axon side.** TrueNorth's scheduler is a ring of 16 slots per axon, set before the crossbar fans out. Loihi's is per compartment, after the fan-out, with D_max × N bounded by a shared memory (§1.4). Step 4 should declare the ring's side (axon or neuron), its depth and the memory it shares. DYNAP-SE2's delays are analogue, in 2-bit classes, and lossy (§1.9).
3. **(E) The synapse row may be matched, not addressed.** DYNAP-SE, DYNAP-SE2 and BrainScaleS-2 broadcast a tag or label to a row or core of synapses, each with a content-addressable comparator (§1.8–1.9). Step 2's axon table is then a CAM broadcast, with its own energy (DYNAP-SE's 6.84 nJ broadcast at 1.8 V).
4. **(C) Overflow rules are per register.** Loihi's u wraps at 24 bits and its v saturates. μBrain's accumulator saturates at zero. Loihi's 16-bit dendritic sum has no public rule (§1.14–1.15). Design §4.1's hypothesis "accumulation must be order-free on the values that occur" must be checked on the dendritic accumulator, where the bag of weights is summed, not on the neuron's state. The machine description must declare the accumulator's rule even where the vendor does not, and mark it declared, not measured.
5. **(E) The update may be partial.** Loihi distinguishes active and inactive neuron updates (81 and 52 pJ), Speck updates only on events, and μBrain has no update phase at all. Step 5 should price an update by kind (active, inactive, skipped).
6. **(E) The output table may be bounded and small.** Speck sends to at most two destinations, DYNAP-SE2 has four entries per neuron, Loihi's output axons are budgeted per core, and TrueNorth has exactly one. Step 6 should declare entries per neuron and per core.
7. **(E) Learning engines come in three forms.** They are microcoded sums of products (Loihi), programmable processors (BrainScaleS-2's PPUs, SpiNNaker, Darwin 3's instruction set) and fixed rules (ODIN's and MorphIC's SDSP, ReckOn's e-prop). Design §6.5 covers the first. The second is §6.8's resource, and the third a fixed neuron program.
8. **(E) Neuron engines come in four forms.** They are hard-wired with parameters (TrueNorth, ODIN, Speck), microcoded (Loihi 2), a domain-specific instruction set (Darwin 3) and general-purpose cores with accelerators (SpiNNaker 2). Each form's cost unit is an operation of a declared kind, a microinstruction, an instruction, or a cycle of a core.

**Routing (design §7.3).** The four families are confirmed: source-keyed multicast (SpiNNaker 1 and 2), destination lists (Loihi, Loihi 2, Speck), hierarchical tags (DYNAP-SE, DYNAP-SE2, MorphIC's L0–L2) and crossbar broadcast (TrueNorth). Each needs parameters the design does not yet list:

- **packet addressing:** relative offsets decremented per hop (TrueNorth's 9-bit dx and dy, DYNAP-SE's 2-bit offsets with signs) or absolute keys (SpiNNaker);
- **multicast:** a core mask at the destination chip (DYNAP-SE, DYNAP-SE2);
- **unmatched keys:** a default route for keys that match nothing, and emergency routing around a failed link (SpiNNaker);
- **payloads:** 32 bits (SpiNNaker), up to 128 bits (SpiNNaker 2), up to 32 bits (Loihi 2's graded spikes);
- **drops:** a rule for dropping packets, after a time-out (SpiNNaker), or when an entry's core mask is zero (DYNAP-SE2).

A fifth family should be added: **statically scheduled circuits with in-network reduction**. Shenjing's routers have no buffers and no flow control. Routes are fixed cycle by cycle by the deployment, and a second network adds partial sums in the routers (§1.14). Such a machine is deterministic by construction, deadlock-free by schedule rather than by the acyclicity of its channel dependency graph (design §7.8), and its admission must check the schedule for conflicts instead.

**Synchronisation (design §7.7).** The three modes are confirmed: barrier (Loihi, Loihi 2), tick (TrueNorth; SpiNNaker without a barrier) and none (DYNAP, BrainScaleS-2, Speck, μBrain). The machines suggest refining "tick" into a **global tick**, where all cores share one tick and an overrun is an error (TrueNorth), and **local timers**, where each core keeps its own and phases may drift (SpiNNaker 1 and 2). Only the global tick, the barrier and the static schedule give exact functional invariance.

**Presets.** The parameters below are the ones a preset must declare. The values are the public ones; "n.p." means not public, and such a parameter must be declared and graded as an assumption.

| Parameter | TrueNorth | Loihi | ODIN | MorphIC | DYNAP-SE2 | SpiNNaker 2 | Darwin 3 | Speck |
|---|---|---|---|---|---|---|---|---|
| logical neurons per core | 256 | 1024 | 256 | 512 | 256 (physical) | software | 1–4096 | n.p. per core; 328k total |
| neuron state | n.p. ({mem}) | u, v: 24 b | n.p. in text read | n.p. in text read | analogue | software (float or fixed) | programmable | 16 b signed |
| weight bits | 9 b signed per type {mem}, 1 b crossbar | 1–9 b | 3 b + 1 | 1 b | 4 b | software; 8/16 b MAC | 1/2/4/8/16 b | 8 b signed |
| synapses per core | 64k | 128 KB memory | 64k | 528k | 64 per neuron | memory-bound | compressed | n.p. |
| delay slots | 16 (axon side) | 8–62 (neuron side) | none | none | 2-bit analogue classes | software | n.p. | none |
| rounding | n.p. | toward zero (decay) | n.p. | n.p. | analogue | software, stochastic available | programmable | n.p. |
| randomness | PRNG, seeds by scan | uniform noise, generator n.p. | none stated | unfolded LFSR | mismatch | PRNG + TRNG | n.p. | none stated |
| routing | crossbar, dx/dy | destination lists | AER | L0/L1/L2 | source-mapped tags | key/mask, 16K | XY, compressed | central, ≤ 2 destinations |
| packet | 2 × 9 b + 14 b | 32 b (+32 b header off chip) | AER | AER | 23 b entry | 40 b + ≤ 128 b | n.p. | AER |
| synchronisation | global tick 1 kHz | barrier | events | events | none | local timers | time step, GALS | none |
| learning | none | microcoded traces | SDSP | stochastic SDSP | STP, homeostasis | software | ISA rules | none |

### 1.17 Figures Usable as References for Validation

The table gives figures a preset can be held to, each with its conditions and its source. Grades follow design §8.4:

- **A or B:** measured on silicon;
- **S:** synthesised or simulated before silicon;
- **D:** derived here from the paper's own figures.

All codes are {txt} unless marked.

| Machine | Quantity | Value | Conditions | Source | Grade |
|---|---|---|---|---|---|
| TrueNorth | chip power | 42 mW | 0.70 V, 0 Hz, 0 synapses/neuron | Akopyan 2015, §VII, p. 1551 | A |
| TrueNorth | chip power | 323 mW | 1.05 V, 200 Hz, 256 synapses/neuron | Akopyan 2015, §VII, p. 1551 | A |
| TrueNorth | chip power | 65 mW | 0.75 V, 20 Hz, 128 active synapses/neuron, 1 kHz, recurrent | Akopyan 2015, §VII, p. 1552 | A |
| TrueNorth | efficiency | 46 GSOPS/W | as the row above | Akopyan 2015, §VII | A |
| TrueNorth | efficiency, maximum | 400 GSOPS/W; 58 GSOPS | 0.75 V; recurrent, 0–200 Hz, 0–100% connectivity | Akopyan 2015, §VII, footnote | A |
| TrueNorth | global pJ/SOP | ≈ 21.7 pJ | quotient of 65 mW and 46 GSOPS/W conditions | derived | D |
| TrueNorth | video | 63 mW | 400 × 240 video input at 30 fps | Merolla 2014, abstract {abs} | A |
| TrueNorth | board | 7.2 W (array 2.5 W) | 4 × 4 chips, grid classifier in real time, array at 1.0 V | Akopyan 2015, §VIII | A |
| Loihi | spike within tile | 1.7 pJ, 2.1 ns | 0.75 V, pre-silicon SDF/SPICE | Davies 2018, Table 2 | S |
| Loihi | hop E–W / N–S | 3.0 / 4.0 pJ; 4.1 / 6.5 ns | as above | Davies 2018, Table 2 | S |
| Loihi | synaptic op (min) | 23.6 pJ, ≤ 3.5 ns | as above; excludes neuron update | Davies 2018, Table 2 | S |
| Loihi | STDP update | 120 pJ, 6.1 ns | as above | Davies 2018, Table 2 | S |
| Loihi | neuron update active / inactive | 81 / 52 pJ; 8.4 / 5.3 ns | as above | Davies 2018, Table 2 | S |
| Loihi | barrier | 113–465 ns | 1–32 tiles | Davies 2018, Table 2 | S |
| Loihi | system | < 300 W typical | Pohoiki Springs, 768 chips, 100M neurons | Davies 2021, §II | A |
| Hala Point | efficiency | > 15 TOPS/W (8-bit) | MLP 14,784 × 2048, 10:1 sparsity, 10% activation, "early results" | Intel newsroom 2024 | A (vendor) |
| Hala Point | power | ≤ 2,600 W | 1,152 chips | Intel newsroom 2024 | A (vendor) |
| SpiNNaker | chip | 1 W peak | 18 cores at the nominal 180 MHz, 130 nm | Painkras 2013, abstract | A |
| SpiNNaker | instructions | 33 / 93 per neuron update; 6 per synaptic event | simple / complex model | Painkras 2013, §VII, pp. 1950–1951 | A |
| SpiNNaker | board | 250k neurons, 80M synapses real time | 48 nodes, ≈ 1 W per package | Furber 2014, §VI | A |
| SpiNNaker 2 | chip | < 250 mW baseline; > 150k neurons, > 1.8 G events/s | 1 ms step | Scholze 2026, abstract and §IV | A |
| SpiNNaker 2 | core throughput | ≤ 12 M synaptic events/s | 1024 neurons, sparse, 300 MHz | Scholze 2026, §IV | A |
| SpiNNaker 2 | INT8 | 4.5 TOPS, 2.7 TOPS/W | MAC arrays, high-performance / high-efficiency modes | Scholze 2026, abstract | A |
| SpiNNaker 2 | synaptic event | ≈ 10 pJ (equivalent); ≈ 20 pJ (hardware ops) | test chip, factorised connectivity, dynamic energy only | Höppner 2021, §VI | A (draft text) |
| SpiNNaker 2 | leakage | 8.4 mW / 2.7 mW | test chip, 85 °C, "bc" / "tc" corner | Höppner 2021, §IV | A |
| BrainScaleS-2 | per classification | 8.4 µJ; 96.9% | MNIST 16 × 16, 256-246-10, chip 175 mW excl. host and FPGA | Göltz 2021, Results and Table 1 | A |
| BrainScaleS-2 | per iteration | ≈ 23 µJ; 57 mW | prototype, closed loop with plasticity, excl. FPGA | Wunderlich 2019 | A |
| DYNAP-SE | per action | 883 / 260 pJ (spike); 6.84 / 2.2 nJ (broadcast); 360 / 78 pJ (route); 324 / 26 pJ (pulse) | 1.8 V / 1.3 V | Moradi 2018, Table III | A |
| DYNAP-SE | per hop | 17 pJ | 1.3 V | Moradi 2018, Table IV | A |
| DYNAP-SE | timing | 27 ns broadcast; 2.5 ns R3 | — | Moradi 2018, §V | A |
| DYNAP-SE2 | per somatic spike | 150 / 300 pJ | 80 Hz, thresholded / exponential soma | Richter 2024, §4.1 | A |
| ODIN | power model | P_leak 27.3 µW; P_idle 1.78 µW/MHz; E_SOP 8.43 pJ | 0.55 V, 24 °C, 9 chips | Frenkel 2019a, §III, Fig. 8b | A |
| ODIN | global pJ/SOP | 12.7 pJ; 54 pJ | 75 MHz, 37.5 MSOP/s; all neurons 10 Hz, 1.3 MHz | Frenkel 2019a, §III | A |
| ODIN | inference | 15 nJ; 84.5% | MNIST, rank-order code, 0.55 V | Frenkel 2019a, §III | A |
| MorphIC | power model | P_leak 45 µW; P_idle 41.3 µW/MHz; E_SOP 30 pJ; L1 hop 1.7 pJ; L2 hop 9.0 pJ | 0.8 V | Frenkel 2019b, Table I | A |
| MorphIC | power model | 190 µW; 94.0 µW/MHz; 65 pJ; 3.8 pJ; 20.3 pJ | 1.2 V | Frenkel 2019b, Table I | A |
| MorphIC | global pJ/SOP | 51 pJ | 0.8 V, 55 MHz, 110 MSOP/s | Frenkel 2019b, §III | A |
| MorphIC | inference | 205 µJ (rate); 21.8 µJ (rank order) | MNIST, 0.8 V, 55 MHz | Frenkel 2019b, §III | A |
| ReckOn | power, area | < 150 µW; < 1 mm² | 28 nm, up to 98× at 0.5 V | Frenkel 2022 | A |
| Darwin 3 | pJ/SOP | 5.47 pJ (average) | 333 MHz, 0.8 V core, 1.8 V I/O | Ma 2024, Results, Table 6 | A |
| Speck | resting power | 0.42 mW (processor); 0.15 mW (DVS) | 1.2 V | Yao 2024, Methods | A |
| Speck | latency | 3.36 µs per spike | whole system | Yao 2024 | A |
| μBrain | task | 70 µW; 340 nJ per classification | radar gestures, 40 nm | Stuijt 2021, abstract | A |
| Shenjing | atomic ops | SUM 1.25, SEND 1.44, BYPASS 1.48 pJ (partial sums); SPIKE 2.24, SEND 2.35, BYPASS 1.24 pJ (spikes) | 28 nm synthesis, 120 kHz, 0.85 V logic, 1.05 V SRAM | Wang 2020, Table II | S |
| SENECA | memory per bit | 8–12 fJ (RF); 180–220 fJ (SRAM); 2,000 fJ (STT-MRAM) | 22FDX, Joules, typical | Tang 2023, Table 2 | S |
| SENECA | synaptic op | ≈ 2.8 pJ | 22 nm synthesis, instruction level, data reuse | Tang 2023 | S |

*Caveat.* The rows differ in kind as much as in value:

- **per action:** Loihi, DYNAP-SE, Shenjing and SENECA;
- **incremental slopes:** ODIN and MorphIC's E_SOP;
- **global quotients:** ODIN and MorphIC's totals, Darwin 3;
- **dynamic only:** SpiNNaker 2, Loihi's comparisons;
- **per task:** BrainScaleS-2, Speck, μBrain, Hala Point.

A preset's check should compare a simulated quantity with a reference of the same kind under the same conditions, and the fixture should store the kind beside the value.

### 1.18 Insufficiency in the Infrastructure

**What is held.** The infrastructure holds two things that bear on these machines.

- **The neuroscience domain's `snn`** (`domains/neuroscience/snn/README.md`). It holds 22 neuron models integrated in double precision, by Rotter and Diesmann's exact method where the model is linear. It runs in windows of the shortest delay, merges each window's spikes in the order (time, gid), and draws from keyed Philox streams. Weights are "stored in single precision, declared". Its Brunel benchmark runs 12,500 neurons in 1.74 s per simulated second on eight threads. Its open questions list "the Loihi neurons" as not written (item 1), "compilation to devices … planned and not built" (item 4) and distributed simulation (item 6).
- **The physical-computing domain.** Its cost account (`computer/include/physical_computing/computer/cost.hpp`) records costs by basis (measured, derived, declared) and by stage (fabrication, materials, operation, conversion, verification). That basis is close to design §8.6's grades. Its families `analogue-electronics`, `memristive` and `learning-networks` are planned, with README files only. Its theory note leaves spiking networks as brain models to neuroscience.

**What is missing,** measured against the machines read:

1. **Fixed-point arithmetic with declared rounding and overflow.** No model in `snn` is fixed point, and none rounds toward zero, wraps or saturates per register as Loihi does (§1.15). The neuron language of design §6.2 is the place for it.
2. **Any device model.** There is no neuron program, synapse format, delay ring, CAM, router, link or barrier for any machine. `snn` has no notion of a core, its capacity or its time-multiplexing.
3. **The machines' generators.** Calx's Philox streams are the simulator's; no LFSR or vendor generator is modelled, and for Loihi none could be (§1.15).
4. **Routing tables and their minimisation.** Key/mask tables, ordered covering (Mundy et al. 2016) and CAM tag allocation (DYNAP-SE2's shared tags) are not written. Morphe's acyclic relations and shortest paths would decide design §7.8's channel dependency graphs.
5. **Energy by action.** `CostAccount` holds totals per result, not a measure on events. There is no table of action coefficients, no static power by power state, and no fixture from §1.17.
6. **Reference traces.** No fixture holds spikes from a machine or a bit-accurate model. Lava's bit-accurate models (BSD-3) and Brian2Loihi (MIT) can generate them for Loihi, and ODIN's and ReckOn's open hardware descriptions (Solderpad) can generate them cycle-accurately.
7. **The analogue machines.** BrainScaleS-2 and DYNAP need continuous-time models with mismatch and calibration. The `analogue-electronics` family that design §6.9 would call is planned only.
8. **Inter-chip partitioning.** `snn`'s distributed simulation is unbuilt, and with it the cut between chips that design §9.3 shares with §10.5.

### 1.19 Insufficiency in the Field

1. **The figure of comparison is not one figure.** pJ/SOP is reported incremental, global, dynamic only, per "equivalent" event or per hardware operation (§1.1, §1.7, §1.17). NeuroBench's synaptic operations "do not account for neuron updates" (Yik et al. 2025, §"Algorithm track") {txt}. Basu et al. normalise across nodes to 40 nm and optionally 0.9 V, but leave mixed-signal designs unnormalised in voltage because they scale differently (Basu et al. 2022, §II) {txt}.
2. **Pre-silicon figures circulate as if measured.** Loihi's 23.6 pJ comes from pre-silicon simulation (Davies et al. 2018, Table 2) and recurs in later comparisons (Darwin 3's Table 6; MorphIC's Table V, footnoted there as simulation). Nothing in a figure's citation carries its grade.
3. **The largest machines publish the least per action.** Loihi 2 and Hala Point have no public per-action table. Their microcode, generator and router are under INRC agreements, and the public figures are per task under vendor conditions ("early results"). Akida's microarchitecture is described in no primary paper found here.
4. **Determinism is rarely stated.** TrueNorth states one-to-one agreement with its simulator, and Loihi's bit-accurate models imply it for deterministic runs. SpiNNaker drops packets and orders them nondeterministically. SpiNNaker 2's elements may fall out of phase. μBrain's arbiters and DYNAP-SE2's pulse extenders lose timing or spikes. Few papers state which of these holds, so a simulator cannot be held to a machine without first establishing its semantics.
5. **Generators are undisclosed.** Even where neuron arithmetic is reconstructed exactly, stochastic rounding and noise break bit-exactness because the generators are not published (Michaelis et al. 2022) {txt}.
6. **Inter-chip links are under-reported** though they bind the large runs. Loihi's multi-chip slowdown was due to "spike congestion on Loihi's chip-to-chip interfaces" (Davies et al. 2021, §V) {txt}. Energies per bit off chip are given for SpiNNaker 2's link rates but not its energies in the text read, and are assumed for Shenjing (4.4 pJ/bit).
7. **Workloads differ machine by machine.** TrueNorth reports random recurrent networks, BrainScaleS-2 time-to-first-spike MNIST, Speck DVS gestures, μBrain radar and Hala Point a pruned MLP on noise. NeuroBench's system track asks for transparent documentation rather than one suite, because systems differ by orders of magnitude in scale (Yik et al. 2025) {txt}. Blouw et al. (2019) {abs} compared one task, keyword spotting, on Loihi and on conventional hardware, a rare exception.
8. **Analogue machines need calibration that is part of the machine.** BrainScaleS-2 has 24 calibratable parameters per neuron, and DYNAP-SE2 shares most parameters across a core with intentionally mismatched delays. Their published figures hold for one calibration on one chip, rarely stated as a distribution over chips.

### References

- Aamir, S. A., Stradmann, Y., Müller, P., et al. (2018). An accelerated LIF neuronal network array for a large-scale mixed-signal neuromorphic architecture. *IEEE Trans. Circuits Syst. I* 65(12), 4299–4312. doi:10.1109/TCSI.2018.2840718 [V]
- Akopyan, F., Sawada, J., Cassidy, A., et al. (2015). TrueNorth: design and tool flow of a 65 mW 1 million neuron programmable neurosynaptic chip. *IEEE Trans. Comput.-Aided Des.* 34(10), 1537–1557. doi:10.1109/TCAD.2015.2474396 [V]
- Basu, A., Deng, L., Frenkel, C., Zhang, X. (2022). Spiking neural network integrated circuits: a review of trends and future directions. *Proc. IEEE CICC 2022*. doi:10.1109/CICC53496.2022.9772783; arXiv:2203.07006 [V]
- Benjamin, B. V., Gao, P., McQuinn, E., et al. (2014). Neurogrid: a mixed-analog-digital multichip system for large-scale neural simulations. *Proc. IEEE* 102(5), 699–716. doi:10.1109/JPROC.2014.2313565 [V]
- Billaudelle, S., Stradmann, Y., Schreiber, K., et al. (2020). Versatile emulation of spiking neural networks on an accelerated neuromorphic substrate. *Proc. IEEE ISCAS 2020*. doi:10.1109/ISCAS45731.2020.9180741 [V]
- Blouw, P., Choo, X., Hunsberger, E., Eliasmith, C. (2019). Benchmarking keyword spotting efficiency on neuromorphic hardware. *Proc. NICE 2019*. doi:10.1145/3320288.3320304 [V]
- Boahen, K. A. (2000). Point-to-point connectivity between neuromorphic chips using address events. *IEEE Trans. Circuits Syst. II* 47(5), 416–434. doi:10.1109/82.842110 [V]
- BrainChip. Akida user guide, MetaTF documentation. https://doc.brainchipinc.com/user_guide/akida.html (read 2026-12-06) [V]
- BrainChip. AKD1000 product brief (figures from memory; the vendor's page refused automated access). [M]
- Cassidy, A. S., Merolla, P., Arthur, J. V., et al. (2013). Cognitive computing building block: a versatile and efficient digital neuron model for neurosynaptic cores. *Proc. IJCNN 2013*. doi:10.1109/IJCNN.2013.6707077 [V]
- Cassidy, A. S., Arthur, J. V., Akopyan, F., et al. (2024). IBM NorthPole: an architecture for neural network inference with a 12nm chip. *ISSCC 2024*, 11.4. doi:10.1109/ISSCC49657.2024.10454451 [V]
- Chen, G. K., Kumar, R., Sumbul, H. E., et al. (2019). A 4096-neuron 1M-synapse 3.8-pJ/SOP spiking neural network with on-chip STDP learning and sparse weights in 10-nm FinFET CMOS. *IEEE J. Solid-State Circuits* 54(4), 992–1002. doi:10.1109/JSSC.2018.2884901 [V]
- Cramer, B., Billaudelle, S., Kanya, S., et al. (2022). Surrogate gradients for analog neuromorphic computing. *PNAS* 119(4), e2109194119. doi:10.1073/pnas.2109194119 [V]
- Davies, M., Srinivasa, N., Lin, T.-H., et al. (2018). Loihi: a neuromorphic manycore processor with on-chip learning. *IEEE Micro* 38(1), 82–99. doi:10.1109/MM.2018.112130359 [V]
- Davies, M., Wild, A., Orchard, G., et al. (2021). Advancing neuromorphic computing with Loihi: a survey of results and outlook. *Proc. IEEE* 109(5), 911–934. doi:10.1109/JPROC.2021.3067593 [V]
- Davis, M. (2021). Taking neuromorphic computing to the next level with Loihi 2. Intel technology brief (cited by Tang et al. 2023 and Ma et al. 2024; not retrieved). [S]
- Demler, M. (2019). BrainChip Akida is a fast learner. *Microprocessor Report* (cited by Tang et al. 2023; not retrieved). [S]
- Deng, L., Wang, G., Li, G., et al. (2020). Tianjic: a unified and scalable chip bridging spike-based and continuous neural computation. *IEEE J. Solid-State Circuits* 55(8), 2228–2246. doi:10.1109/JSSC.2020.2970709 [V]
- Di Mauro, A., Prasad, A. S., Huang, Z., et al. (2022). SNE: an energy-proportional digital accelerator for sparse event-based convolutions. *Proc. DATE 2022*. doi:10.23919/DATE54114.2022.9774552 [V]
- Esser, S. K., Merolla, P. A., Arthur, J. V., et al. (2016). Convolutional networks for fast, energy-efficient neuromorphic computing. *PNAS* 113(41), 11441–11446. doi:10.1073/pnas.1604850113 [V]
- Frenkel, C., Lefebvre, M., Legat, J.-D., Bol, D. (2019a). A 0.086-mm² 12.7-pJ/SOP 64k-synapse 256-neuron online-learning digital spiking neuromorphic processor in 28-nm CMOS. *IEEE Trans. Biomed. Circuits Syst.* 13(1), 145–158 (volume and pages as cited by Ma et al. 2024). doi:10.1109/TBCAS.2018.2880425; arXiv:1804.07858 [V]
- Frenkel, C., Legat, J.-D., Bol, D. (2019b). MorphIC: a 65-nm 738k-synapse/mm² quad-core binary-weight digital neuromorphic processor with stochastic spike-driven online learning. *IEEE Trans. Biomed. Circuits Syst.* 13(5), 999–1010. doi:10.1109/TBCAS.2019.2928793; arXiv:1904.08513 [V]
- Frenkel, C., Indiveri, G. (2022). ReckOn: a 28nm sub-mm² task-agnostic spiking recurrent neural network processor enabling on-chip learning over second-long timescales. *ISSCC 2022*, 1–3. doi:10.1109/ISSCC42614.2022.9731734; arXiv:2208.09759 [V]
- Frenkel, C., Bol, D., Indiveri, G. (2023). Bottom-up and top-down approaches for the design of neuromorphic processing systems. *Proc. IEEE* 111(6), 623–652. doi:10.1109/JPROC.2023.3273520 [V]
- Frenkel, C. ODIN, HDL source code and documentation. https://github.com/ChFrenkel/ODIN, Solderpad Hardware Licence 2.0 [V]
- Frenkel, C. ReckOn, HDL source code and documentation. https://github.com/ChFrenkel/ReckOn, Solderpad Hardware License 2.1 [V]
- Friedmann, S., Schemmel, J., Grübl, A., et al. (2017). Demonstrating hybrid learning in a flexible neuromorphic hardware system. *IEEE Trans. Biomed. Circuits Syst.* 11(1), 128–142. doi:10.1109/TBCAS.2016.2579164 [V]
- Furber, S. B., Galluppi, F., Temple, S., Plana, L. A. (2014). The SpiNNaker project. *Proc. IEEE* 102(5), 652–665. doi:10.1109/JPROC.2014.2304638 [V]
- Furber, S. (2016). Large-scale neuromorphic computing systems. *J. Neural Eng.* 13(5), 051001. doi:10.1088/1741-2560/13/5/051001 [V]
- Göltz, J., Kriener, L., Baumbach, A., et al. (2021). Fast and energy-efficient neuromorphic deep learning with first-spike times. *Nat. Mach. Intell.* 3(9), 823–835. doi:10.1038/s42256-021-00388-x [V]
- Habara, T., Sato, T., Awano, H. (2025). Zero-aware regularization for energy-efficient inference on Akida neuromorphic processor. *Proc. IEEE ISCAS 2025*. doi:10.1109/ISCAS56072.2025.11044086 [V]
- Höppner, S., Yan, Y., Vogginger, B., et al. (2017). Dynamic voltage and frequency scaling for neuromorphic many-core systems. *Proc. IEEE ISCAS 2017*. doi:10.1109/ISCAS.2017.8050656 [V]
- Höppner, S., Yan, Y., Dixius, A., et al. (2021). The SpiNNaker 2 processing element architecture for hybrid digital neuromorphic computing. arXiv:2103.08392 (v2, 2022) [V]
- Intel Corporation (2021). Intel advances neuromorphic with Loihi 2, new Lava software framework and new partners. Press release, 30 September 2021, intc.com [V]
- Intel Corporation (2024). Intel builds world's largest neuromorphic system to enable more sustainable AI. Newsroom, April 2024, intel.com [V]
- Kudithipudi, D., Schuman, C., Vineyard, C. M., et al. (2025). Neuromorphic computing at scale. *Nature* 637, 801–812. doi:10.1038/s41586-024-08253-8 [V]
- Lava (lava-nc/lava). A software framework for neuromorphic computing. https://github.com/lava-nc/lava; BSD-3-Clause, lower-level components LGPL-2.1 (files read: `src/lava/proc/lif/models.py`, `src/lava/proc/dense/models.py`, `src/lava/utils/weightutils.py`) [V]
- Lin, C.-K., Wild, A., Chinya, G. N., et al. (2018). Programming spiking neural networks on Intel's Loihi. *Computer* 51(3), 52–61. doi:10.1109/MC.2018.157113521 [V]
- Liu, Q., Richter, O., Nielsen, C., et al. (2019). Live demonstration: face recognition on an ultra-low power event-driven convolutional neural network ASIC. *CVPR Workshops 2019*, 1680–1681. doi:10.1109/CVPRW.2019.00213 [V]
- Ma, D., Jin, X., Sun, S., et al. (2024). Darwin3: a large-scale neuromorphic chip with a novel ISA and on-chip learning. *Natl. Sci. Rev.* 11(5), nwae102. doi:10.1093/nsr/nwae102 (full text via Europe PMC, PMC11060491) [V]
- Mayr, C., Höppner, S., Furber, S. (2019). SpiNNaker 2: a 10 million core processor system for brain simulation and machine learning. arXiv:1911.02385 [V]
- Merolla, P., Arthur, J., Akopyan, F., et al. (2011). A digital neurosynaptic core using embedded crossbar memory with 45pJ per spike in 45nm. *Proc. IEEE CICC 2011*. doi:10.1109/CICC.2011.6055294 [V]
- Merolla, P. A., Arthur, J. V., Alvarez-Icaza, R., et al. (2014). A million spiking-neuron integrated circuit with a scalable communication network and interface. *Science* 345(6197), 668–673. doi:10.1126/science.1254642 [V]
- Michaelis, C., Lehr, A. B., Oed, W., Tetzlaff, C. (2022). Brian2Loihi: an emulator for the neuromorphic chip Loihi using the spiking neural network simulator Brian. *Front. Neuroinform.* 16, 1015624. doi:10.3389/fninf.2022.1015624 [V]
- Michaelis, C. brian2_loihi. https://github.com/sagacitysite/brian2_loihi, MIT licence [V]
- Moradi, S., Qiao, N., Stefanini, F., Indiveri, G. (2018). A scalable multicore architecture with heterogeneous memory structures for dynamic neuromorphic asynchronous processors (DYNAPs). *IEEE Trans. Biomed. Circuits Syst.* 12(1), 106–122. doi:10.1109/TBCAS.2017.2759700; arXiv:1708.04198 [V]
- Moreira, O., Yousefzadeh, A., Chersi, F., et al. (2020). NeuronFlow: a neuromorphic processor architecture for live AI applications. *Proc. DATE 2020*, 840–845. doi:10.23919/DATE48585.2020.9116352 [V]
- Müller, E., Arnold, E., Breitwieser, O., et al. (2022). A scalable approach to modeling on accelerated neuromorphic hardware. *Front. Neurosci.* 16, 884128. doi:10.3389/fnins.2022.884128 [V]
- Mundy, A., Heathcote, J., Garside, J. D. (2016). On-chip order-exploiting routing table minimization for a multicast supercomputer network. *Proc. IEEE HPSR 2016*. doi:10.1109/HPSR.2016.7525659 [V]
- NeuroBench (NeuroBench/neurobench). Benchmark harness. https://github.com/NeuroBench/neurobench, Apache-2.0 [V]
- Orchard, G., Frady, E. P., Rubin, D. B. D., et al. (2021). Efficient neuromorphic signal processing with Loihi 2. *Proc. IEEE SiPS 2021*, 254–259. doi:10.1109/SiPS52927.2021.00053; arXiv:2111.03746 [V]
- Painkras, E., Plana, L. A., Garside, J., et al. (2013). SpiNNaker: a 1-W 18-core system-on-chip for massively-parallel neural network simulation. *IEEE J. Solid-State Circuits* 48(8), 1943–1953. doi:10.1109/JSSC.2013.2259038 [V]
- Park, J., Lee, J., Jeon, D. (2019). A 65nm 236.5nJ/classification neuromorphic processor with 7.5% energy overhead on-chip learning using direct spike-only feedback. *ISSCC 2019*, 7.6. doi:10.1109/ISSCC.2019.8662398 [V]
- Pehle, C., Billaudelle, S., Cramer, B., et al. (2022). The BrainScaleS-2 accelerated neuromorphic system with hybrid plasticity. *Front. Neurosci.* 16, 795876. doi:10.3389/fnins.2022.795876 [V]
- Pei, J., Deng, L., Song, S., et al. (2019). Towards artificial general intelligence with hybrid Tianjic chip architecture. *Nature* 572(7767), 106–111. doi:10.1038/s41586-019-1424-8 [V]
- Plana, L. A., Furber, S. B., Temple, S., et al. (2007). A GALS infrastructure for a massively parallel multiprocessor. *IEEE Des. Test Comput.* 24(5), 454–463. doi:10.1109/MDT.2007.149 [V]
- Plana, L. A., Clark, D., Davidson, S., et al. (2011). SpiNNaker: design and implementation of a GALS multicore system-on-chip. *ACM J. Emerg. Technol. Comput. Syst.* 7(4), 1–18. doi:10.1145/2043643.2043647 [V]
- Pu, J., Goh, W. L., Nambiar, V. P., et al. (2021). A 5.28-mm² 4.5-pJ/SOP energy-efficient spiking neural network hardware with reconfigurable high processing speed neuron core and congestion-aware router. *IEEE Trans. Circuits Syst. I* 68(12), 5081–5094. doi:10.1109/TCSI.2021.3112979 [V]
- Qiao, N., Mostafa, H., Corradi, F., et al. (2015). A reconfigurable on-line learning spiking neuromorphic processor comprising 256 neurons and 128K synapses. *Front. Neurosci.* 9, 141. doi:10.3389/fnins.2015.00141 [V]
- Rhodes, O., Peres, L., Rowley, A. G. D., et al. (2020). Real-time cortical simulation on neuromorphic hardware. *Phil. Trans. R. Soc. A* 378(2164), 20190160. doi:10.1098/rsta.2019.0160 [V]
- Richter, O., Wu, C., Whatley, A. M., et al. (2024). DYNAP-SE2: a scalable multi-core dynamic neuromorphic asynchronous spiking neural network processor. *Neuromorph. Comput. Eng.* 4(1), 014003. doi:10.1088/2634-4386/ad1cd7; arXiv:2310.00564 [V]
- Sandia National Laboratories (2024). Lab News report on the arrival of Hala Point, 2024 [V]
- Sawada, J., Akopyan, F., Cassidy, A. S., et al. (2016). TrueNorth ecosystem for brain-inspired computing: scalable systems, software, and applications. *Proc. SC16*, 130–141. doi:10.1109/SC.2016.11 [V]
- Schemmel, J., Brüderle, D., Grübl, A., et al. (2010). A wafer-scale neuromorphic hardware system for large-scale neural modeling. *Proc. IEEE ISCAS 2010*. doi:10.1109/ISCAS.2010.5536970 [V]
- Scholze, S., Partzsch, J., Höppner, S., et al. (2026). The SpiNNaker2 chip: a many-core platform for flexible and scalable brain-inspired computing. *IEEE Open J. Circuits Syst.* 7, 465–478. doi:10.1109/OJCAS.2026.3714974 [V]
- Schuman, C. D., Kulkarni, S. R., Parsa, M., et al. (2022). Opportunities for neuromorphic computing algorithms and applications. *Nat. Comput. Sci.* 2(1), 10–19. doi:10.1038/s43588-021-00184-y [V]
- Seo, J., Brezzo, B., Liu, Y., et al. (2011). A 45nm CMOS neuromorphic chip with a scalable architecture for learning in networks of spiking neurons. *Proc. IEEE CICC 2011*. doi:10.1109/CICC.2011.6055293 [V]
- Shen, J., Ma, D., Gu, Z., et al. (2016). Darwin: a neuromorphic hardware co-processor based on spiking neural networks. *Sci. China Inf. Sci.* 59(2). doi:10.1007/s11432-015-5511-7 [V]
- Shrestha, S. B., Timcheck, J., Frady, P., et al. (2024). Efficient video and audio processing with Loihi 2. *Proc. IEEE ICASSP 2024*, 13481–13485. doi:10.1109/ICASSP48485.2024.10448003 [V]
- SpiNNakerManchester. sPyNNaker. https://github.com/SpiNNakerManchester/sPyNNaker, Apache-2.0 [V]
- Stromatias, E., Galluppi, F., Patterson, C., Furber, S. (2013). Power analysis of large-scale, real-time neural networks on SpiNNaker. *Proc. IJCNN 2013*. doi:10.1109/IJCNN.2013.6706927 [V]
- Stuijt, J., Sifalakis, M., Yousefzadeh, A., Corradi, F. (2021). μBrain: an event-driven and fully synthesizable architecture for spiking neural networks. *Front. Neurosci.* 15, 664208. doi:10.3389/fnins.2021.664208 [V]
- SynSense. Rockpool. https://github.com/SynSense/rockpool, AGPL-3.0; Sinabs, https://github.com/synsense/sinabs, Apache-2.0 [V]
- Tang, G., Vadivel, K., Xu, Y., et al. (2023). SENECA: building a fully digital neuromorphic processor, design trade-offs and challenges. *Front. Neurosci.* 17, 1187252. doi:10.3389/fnins.2023.1187252 [V]
- van Albada, S. J., Rowley, A. G., Senk, J., et al. (2018). Performance comparison of the digital neuromorphic hardware SpiNNaker and the neural network simulation software NEST for a full-scale cortical microcircuit model. *Front. Neurosci.* 12, 291. doi:10.3389/fnins.2018.00291 [V]
- Electronic Visions (Heidelberg). hxtorch. https://github.com/electronicvisions/hxtorch, LGPL-2.1 [V]
- Wang, B., Zhou, J., Wong, W.-F., Peh, L.-S. (2020). Shenjing: a low power reconfigurable neuromorphic accelerator with partial-sum and spike networks-on-chip. *Proc. DATE 2020*, 240–245. doi:10.23919/DATE48585.2020.9116516; arXiv:1911.10741 [V]
- Wunderlich, T., Kungl, A. F., Müller, E., et al. (2019). Demonstrating advantages of neuromorphic computation: a pilot study. *Front. Neurosci.* 13, 260. doi:10.3389/fnins.2019.00260 [V]
- Yao, M., Richter, O., Zhao, G., et al. (2024). Spike-based dynamic computing with asynchronous sensing-computing neuromorphic chip. *Nat. Commun.* 15, 4464. doi:10.1038/s41467-024-47811-6 [V]
- Yik, J., Van den Berghe, K., den Blanken, D., et al. (2025). The NeuroBench framework for benchmarking neuromorphic computing algorithms and systems. *Nat. Commun.* 16, 1545. doi:10.1038/s41467-025-56739-4 [V]
- Zhang, J., Huo, D., Zhang, J., et al. (2023). ANP-I: a 28nm 1.5pJ/SOP asynchronous spiking neural network processor enabling sub-0.1 μJ/sample on-chip learning for edge-AI applications. *ISSCC 2023*, 22.6, 21–23. doi:10.1109/ISSCC42615.2023.10067650 [V]


## Part 2. The Simulation of Hardware

This part surveys what a simulator of neuromorphic machines can stand on: the formalisms in which timed hardware is described and composed, the synchronisation of parallel discrete-event simulation, the architecture simulators that already exist and what they guarantee, the simulators and emulators made for neuromorphic chips, the speeds and the determinism that have been published, and the techniques by which idle hardware is not simulated and levels of description are mixed. It is written against the design `development/ideas/2026-12-06-neuromorphic-machines/design.md`, chiefly its §3 (a machine, formally), §4 (levels of description), §9 (the simulator) and §13 (propositions P1, P2, P9 and P10), and it ends with what the design's kernel should be, test cases with exact answers, and what is missing in the infrastructure and in the field.

Every bibliographic record in the list at the end carries one marker: [V] verified in this session against a primary record (Crossref, a DOI resolver, a publisher's page, arXiv, or a software repository and its licence file), [S] known only from a secondary source, [M] from memory and unverified. A claim is followed by a code: {txt} when the full text or the source code was read, {abs} when only an abstract was read, {mem} when it rests on memory. A [V] attests the record, not every figure attributed to it. Where a figure is given it is the source's own, with its conditions.

### 2.1 Formalisms for Timed Discrete Systems

#### 2.1.1 Parallel DEVS and Closure under Coupling

The design takes Parallel DEVS as its semantics of a component (Definition 3) and of a composite (Definition 4). DEVS, the Discrete Event System Specification, describes an atomic model by its inputs, outputs, states, an internal transition taken when the time advance expires, an external transition taken on input, an output function evaluated just before an internal transition, and a time advance (Zeigler 1990 {mem}; Zeigler, Muzy and Kofman 2019 {mem}). Classic DEVS orders simultaneous internal events in a coupled model by a `select` function that picks one imminent child at a time, which serialises what in hardware happens at once. Chow and Zeigler's revision removes it: Parallel DEVS "does away with the necessity for tie-breaking of simultaneously scheduled events, as embodied in the select function", replacing it with "a well-defined and consistent formal construct that allows all transitions to be simultaneously activated", and it distinguishes "transition collisions" from ordinary external events (Chow and Zeigler 1994 {abs}). The collision is resolved by the confluent transition δ_con, which the modeller defines; inputs and outputs are bags, so that several events arriving at one port at one time form a multiset, not a sequence.

Two consequences matter for the design. First, the semantics of Parallel DEVS is order-free by construction: a bag has no order. The total order of design §9.1, (time, class, source component, sequence number), is therefore not part of the semantics but a canonical representation of the bags, needed only because an implementation iterates over them. That changes how P2 should be stated (§2.7). Second, closure under coupling, the theorem that a coupled model is equivalent to an atomic one, is proved by constructing the resultant atomic model whose state is the tuple of the children's states with their elapsed times, and whose time advance is the minimum of the children's remaining times (Zeigler, Muzy and Kofman 2019 {mem}). The construction is well defined only for legitimate models, those in which only finitely many transitions occur in any finite interval of time. A coupled model with a zero-delay loop through children that respond with zero time advance can be illegitimate (it can make infinitely many transitions at one instant), and closure fails for it. The design's condition of guarded loops (§3.4, condition 2) is exactly a sufficient condition for legitimacy on the graph of couplings, provided "a component whose response to an input has positive time advance" is a declared and checked property of the component kind, not an inference from its code.

Cadmium 2 is a header-only implementation of Parallel DEVS in C++17 under the MIT licence (repository {txt}). It is a working example that the formalism can be implemented in the style the infrastructure requires.

#### 2.1.2 Tagged Signals and Determinacy

Lee and Sangiovanni-Vincentelli's tagged-signal model gives a denotational frame in which models of computation can be compared. A process is a set of behaviours; "a process is determinate if, given the constraints imposed by the inputs, there are exactly one or exactly zero behaviors"; composition is intersection of behaviours; signals are sets of value–tag pairs; "timed models are where the set of tags is totally ordered"; and "strict causality (in timed tag systems) and continuity (in untimed tag systems) ensure determinacy under certain technical conditions" (Lee and Sangiovanni-Vincentelli 1998 {abs}). This is the cleanest statement of why the design's guarded loops buy determinism: with a positive latency in every loop, the composite is strictly causal, and a strictly causal system of timed processes has a unique behaviour as a fixed point over the time axis.

Kahn process networks (Kahn 1974 {mem}) are the untimed counterpart: processes that communicate over unbounded FIFO channels with blocking reads are determinate whatever the scheduling. Dataflow process networks, in which processes are repeated firings of actors, are "a special case of Kahn process networks" (Lee and Parks 1995 {abs}), and synchronous dataflow fixes the number of tokens consumed and produced per firing so that schedules can be computed statically (Lee and Messerschmitt 1987 {mem}). The relevance here is that the conservative parallel run of a discrete-event simulation is, at the level of logical processes, a Kahn network over channels of timestamped events: each process reads its inputs in timestamp order and blocks until it is safe to proceed. This is the deepest reason why conservative synchronisation, unlike lax or optimistic schemes without care, yields the same trace on any partition (§2.2.4).

#### 2.1.3 Synchronous Languages and Instantaneous Feedback

The synchronous languages assume that a reaction to inputs takes no time, so that a program is a sequence of instants in each of which outputs are computed from inputs and state (Benveniste and Berry 1991 {mem}). Lustre is a dataflow language of streams with a unit delay, `pre`, and rejects programs with instantaneous cycles not broken by a delay (Halbwachs et al. 1991 {mem}). Esterel is imperative and admits programs with instantaneous dependencies so long as they are constructive, that is, so long as a unique behaviour can be built by propagating what is known (Berry and Gonthier 1992 {mem}; Benveniste et al. 2003 {mem}). Lustre's rule is the design's rule: a loop must pass through a register. Esterel's constructive semantics is the alternative the design does not take, and it is the same alternative as the least-fixed-point semantics of circuits below. The design's rejection of zero-delay loops is therefore a deliberate choice of Lustre's discipline over Esterel's, defensible because a neuromorphic machine described at L3 is synchronous hardware with registers, and because rejecting a description is cheaper than analysing its constructiveness.

#### 2.1.4 Heterogeneous Models and Superdense Time

Ptolemy II composes models of computation hierarchically: each composite actor is governed by a director that gives it one model of computation, and actors are domain-polymorphic so that they can be reused under several (Eker et al. 2003 {abs}). The authors argue against "amorphous heterogeneity", in which communication mechanisms of different kinds are mixed without structure, because it "leads to unexpected and hard-to-analyze interactions" (Eker et al. 2003 {abs}). The design's mixed-level simulation by transactors (§4.2) is a form of hierarchical heterogeneity: a transactor is the boundary between two models of time.

The discrete-event director of Ptolemy, and the operational semantics of hybrid systems by Lee and Zheng, use superdense time: a tag is a pair (t, n) of a time and a microstep, so that a chain of events at one time t is ordered by microsteps (Lee and Zheng 2005 {mem}). Superdense time is how Parallel DEVS's rounds at a single instant are made explicit: when a component with zero time advance responds to an input at t, its output is at (t, n + 1). The design counts time as an integer number of base ticks (§3.1) and allows channels of zero latency inside a partition (Definition 2 allows ℓ_c ∈ ℤ≥0). It must therefore either forbid every zero-latency channel (simple, and close to the physics: no wire has zero delay at one picosecond) or carry a microstep in its order key (§2.7).

#### 2.1.5 Circuits as String Diagrams in a Traced Monoidal Category

A traced symmetric monoidal category has, for all objects A, B, U, a trace operator Tr^U_{A,B}: C(A ⊗ U, B ⊗ U) → C(A, B) satisfying naturality, dinaturality (sliding), vanishing, superposing and yanking (Joyal, Street and Verity 1996 {mem}). The trace is defined on every morphism of the given type. A partial trace, defined only on some morphisms, is a different structure, the partially traced category, studied in the geometry of interaction (Haghverdi and Scott 2010 {mem}).

Ghica and Jung proposed "a categorical theory of digital circuits based on monoidal categories and graph rewriting" for "circuits with discrete signal levels, discrete time, and explicit delays", built by extending a signature freely with composition, delays and feedback, quotiented by an equivalence corresponding to input–output observability (Ghica and Jung 2016 {abs}). Ghica, Jung and Lopez (2017) gave the diagrammatic semantics and its graph-rewriting system {mem}. The full account is Ghica, Kaye and Sprunger (2026), which I read: digital circuits "can be presented compositionally as morphisms in a freely generated symmetric traced category"; the paper gives three sound and complete semantics, denotational, operational and algebraic; values form a lattice after Belnap, with a bottom for "no information" and a top for "both"; and "the novelty is a new reduction rule for eliminating non-delay-guarded feedback using a version of the Kleene fixpoint theorem, thus solving the problem of productivity" that earlier work left open (Ghica, Kaye and Sprunger 2026 {txt}). The Kleene theorem gives the least fixed point ⊥ ∨ f(⊥) ∨ f(f(⊥)) ∨ ··· of a monotone map on a poset with suitable joins (ibid. {txt}).

*Remark.* This corrects design §3.6. In Ghica's setting the trace is total. Feedback without a delay is admitted and given a meaning, the least fixed point in the lattice of values, so that a combinational loop that does not settle reads as ⊥ rather than being rejected. The design's "feedback is a trace, defined only on guarded loops" is not that setting. It is either (a) the full traced category together with a well-formedness predicate, decided on the graph of couplings, that the design chooses to impose, or (b) a partial trace in the sense of Haghverdi and Scott. Option (a) is simpler and keeps all of Ghica's equational theory available, since delay-guarded circuits form a subclass closed under the operations that preserve guardedness. Option (b) changes the categorical structure that kategoria is asked to check. I recommend (a), and the attribution should read: circuits as morphisms of a freely generated symmetric traced category (Ghica and Jung 2016; Ghica, Jung and Lopez 2017; Ghica, Kaye and Sprunger 2026), of which the design keeps only delay-guarded feedback by a well-formedness rule, as Lustre does.

Ghica's earlier work on delay-insensitive asynchronous circuits used diagrammatic reasoning for circuits without a global clock (Ghica 2013 {mem}); it is relevant to the design's asynchronous neuromorphic cores (TrueNorth's and SpiNNaker's on-chip communication are asynchronous), where a single traced category with delay is not the right model and a model of handshakes is.

#### 2.1.6 Refinement Mappings and Simulation Relations

The design's refinement equation α(run_{k′}) = run_k (§3.7) is a statement about traces under an abstraction map. The classical tools are these. Abadi and Lamport showed that if a lower-level specification implements a higher-level one, a refinement mapping from its states to the higher level's exists, possibly after adding history and prophecy variables (Abadi and Lamport 1991 {mem}). Lynch and Vaandrager organised the proof methods into forward and backward simulations, refinement mappings and history and prophecy relations, with soundness and completeness results (Lynch and Vaandrager 1995 {mem}). For the design, forward simulation is the natural proof obligation for L2 → L1 (each L2 run maps step by step onto an L1 run), and a backward simulation, or a prophecy variable, is needed when a higher level decides at a step boundary what a lower level reveals only later, as with spikes whose arrival order inside a step is invisible at L1.

For cycle-accurate refinement of hardware there is a sharper result. Vijayaraghavan and Arvind's Latency-Insensitive Bounded Dataflow Networks give "a theory for modular refinement of Synchronous Sequential Circuits": any synchronous circuit can be implemented as an LI-BDN; the latency-insensitive property "is preserved under parallel and iterative composition"; one can "make arbitrary cuts" and refine each part into an LI-BDN "which may take different number of cycles to compute", and "if the constituent LI-BDN is refined correctly we guarantee that the overall behavior would be cycle-accurate with respect to the original" (Vijayaraghavan and Arvind 2009 {abs}). Golden Gate uses the LI-BDN formalism to decompose an FPGA-hosted simulator into subcomponents, optimised independently while the result remains "bit- and cycle-exact", and checks the optimised parts against their specification with a model checker, LIME (Magyar et al. 2019 {abs}). This is exactly the theory the design's transactors (§4.2) need when an L3 core is simulated by a host model that takes a different number of host steps per target cycle: the transactor is correct if it is an LI-BDN refinement of the core it stands for.

### 2.2 Parallel Discrete-Event Simulation

#### 2.2.1 Conservative Synchronisation and Lookahead

Chandy and Misra proposed a distributed simulation in which "processes communicate only through messages with their neighbors; there are no shared variables and there is no central process", with deadlock "avoided in this system despite the absence of global control", and proved it correct (Chandy and Misra 1979 {abs}); Bryant proposed the same scheme independently (Bryant 1977 {mem}). A logical process may process an event only when no event with an earlier timestamp can still arrive on any input channel. To avoid deadlock in cycles, a process sends null messages carrying a lower bound on the timestamps of its future messages, its clock plus its lookahead. Chandy and Misra's second scheme instead lets the simulation deadlock and then detects and breaks the deadlock globally (Chandy and Misra 1981 {mem}). Misra's survey gives both with their proofs (Misra 1986 {mem}), and Fujimoto's survey gives the comparison with optimistic methods (Fujimoto 1990 {mem}; Fujimoto 2000 {mem}).

Lookahead is the quantity that makes conservative simulation efficient: if a process at time t can promise that it will send nothing before t + L, its neighbours may advance to t + L. In hardware, lookahead is the latency of a wire, a pipeline register or a link, and it is known statically from the description. That is why the design can choose conservative synchronisation without hesitation: its partitions are the hardware's partitions (§2.5), and the channels between them are physical links of positive latency.

#### 2.2.2 Synchronous Windows

Instead of null messages per channel, a synchronous conservative protocol advances all processes in windows separated by barriers. Lubachevsky's bounded-lag algorithm combines "(1) the bounded lag restriction; (2) minimum propagation delays; and (3) the so-called opaque periods", and he proved that with sufficient event density "processing one event would require O(log N) instructions of one PE", reporting speed-ups above 1,900 on 2¹⁴ processors of a Connection Machine for a queueing grid and an Ising model (Lubachevsky 1989 {abs}). Nicol analysed "a synchronous conservative parallel discrete-event simulation protocol" for models that simulate "activity in a physical domain" with "a limited ability to predict future behavior", and showed that as activity grows relative to a fixed machine, the per-event overhead of synchronisation, event-list manipulation, lookahead computation and idle time approaches that of a serial simulation, so that "the method is therefore within a constant factor of optimal", even for a fully connected topology (Nicol 1993 {abs}). The protocol computes, at each barrier, the minimum over processes of the earliest time at which each could next send, and lets every process run up to that bound; the name YAWNS is attached to it in later literature {mem}. Nicol also gave the principles of conservative simulation in a tutorial (Nicol 1996 {mem}) and applied lookahead computed from queue state to priority-class queueing networks (Nicol 1992 {mem}).

Design §9.3 uses fixed windows [nℓ_min, (n+1)ℓ_min). Nicol's form differs in one way that matters for a sparse machine: the window starts at the global minimum of the next event times, not at the next multiple of ℓ_min. With fixed windows, a machine idle for a millisecond at ℓ_min = 1 ns crosses a million empty barriers. With windows [T, T + ℓ_min) where T is the global minimum next-event time, it crosses one. Both satisfy the hypothesis of P2, since every event in a window is still causally independent of every other partition's events in the same window. This is the partition-level counterpart of idle skipping (§2.6.1, §2.7).

#### 2.2.3 Optimistic Synchronisation

Jefferson's virtual time, implemented by Time Warp, lets processes run ahead and roll back on a straggler, cancelling sent messages by antimessages (Jefferson 1985 {abs}). Global virtual time, the minimum timestamp of any unprocessed or in-transit event, bounds what can still be rolled back and is computed by distributed snapshot algorithms (Mattern 1993 {mem}). Reverse computation replaces state saving by executing inverse event handlers, with "as much as a six-fold improvement in execution speed over traditional state-saving" on fine-grained queueing models (Carothers, Perumalla and Fujimoto 1999 {abs}). ROSS, which implements Time Warp with reverse computation, processed "33 trillion events in 65 seconds, yielding a sustained speed of 504 billion events/second" on PHOLD with 251 million logical processes on 1,966,080 cores of a Blue Gene/Q (Barnes et al. 2013 {abs}). ROSS is under a BSD-style licence of Rensselaer (repository {txt}). CODES builds flit-level models of torus and dragonfly networks on ROSS's optimistic scheduler, "instead of relying on serial time-stepped or traditional conservative discrete-event simulations that limit simulation scalability" (Mubarak et al. 2017 {abs}); it is under Argonne's licence (repository {txt}).

Optimistic synchronisation is needed when lookahead is small relative to the density of events, so that conservative windows are nearly empty. In a neuromorphic machine the cross-partition channels are links between chips or tiles with latencies of nanoseconds and more, while events inside a partition are dense. Time Warp is therefore not needed for the design's first machines, as §9.3 already says, and it carries costs the design cannot afford lightly: reversible or checkpointed state for every component, and determinism that depends on careful handling of simultaneous events after rollback (Rönngren and Liljenstam 1999 {abs}).

#### 2.2.4 Simultaneous Events and Reproducibility

"In general, the results of a simulation depend on the order in which simultaneous events are executed. Simulation languages and protocols use different, sometimes ad hoc, tie-breaking mechanisms", so that "it may be impossible to reproduce the results of a simulation model across different simulators"; Jha and Bagrodia show that most protocols, conservative and optimistic, "require that the simulation model provide some form of lookahead guarantee to enforce deterministic ordering of simultaneous events" (Jha and Bagrodia 2000 {abs}). Rönngren and Liljenstam reviewed the schemes for optimistic simulation, found none with the functionality they wanted, and proposed simple schemes "to achieve a well defined ordering of events and means to identify both causally dependent and independent events with identical timestamps", applicable also to conservative simulation (Rönngren and Liljenstam 1999 {abs}).

Two simulators show the practice. In SST, an activity is ordered by its delivery time, then by its priority, then by an order tag that a link stamps on every event it delivers, and then by the order in which it entered the queue (SST core, `activity.h` and `event.h` {txt}). Since each link has its own tag and a link's sends occur in a fixed order inside the sending component, this order does not depend on how components are assigned to ranks, as long as each component is itself deterministic. In gem5, events are ordered by their time and then their priority, and an event inserted into a bin of equal time and priority goes before those already there, so that order within a bin is last in, first out (gem5, `eventq.hh` and `eventq.cc` {txt}). gem5's order is deterministic in a single queue, but it is an order of insertion, which would change if the same model were cut differently across queues.

The lesson for the design is precise. A tie-breaking key is partition-invariant if and only if it is intrinsic to the model: it must be computed from the event's source and its causal history within its source (a stable identifier of the source component and port, and a counter local to that source), never from a global insertion counter, a thread identifier or the time of arrival in a host queue. The design's key (time, class, source component, sequence number) is intrinsic if "sequence number" means a per-source counter and "source component" a stable identifier assigned at elaboration from the description (for instance its hierarchical path). With that reading, P2 holds by the argument of its sketch, and the parallel run is the Kahn network of §2.1.2 over channels of keyed events.

#### 2.2.5 The Pending-Event Set

A binary heap gives O(log n) per operation. Brown's calendar queue, a bucketed structure "of the multiple list variety", was "shown experimentally to be O(1) in queue size" for the increment distributions then considered, with "hold times three times shorter than splay trees for a queue size of 10,000 events" (Brown 1988 {abs}). The ladder queue is "theoretically justified to have O(1) amortized access time complexity, as long as the mean jump parameter of the priority increment distribution is finite and greater than zero, regardless of its variance", and was measured from 100 to 10 million events (Tang, Goh and Thng 2005 {abs}). Both lose their advantage when many events share one time, which is the common case in a clocked machine at its clock edges. The architecture simulators avoid queueing a separate event per component per edge: SST keeps a clock object per frequency with a list of registered handlers, one event per edge for all of them, and lets a component unregister its handler when it has nothing to do and reregister later at the next edge (SST core, `baseComponent.h` {txt}). The design should do the same (§2.7).

#### 2.2.6 Partitioning and Load Balancing

Static partitioning of a simulation graph is a graph partitioning problem: balance the work of the parts and minimise the weight of cut edges, here weighted by event traffic and divided by lookahead. METIS's multilevel scheme is the standard tool (Karypis and Kumar 1998 {mem}). Dynamic load balancing by process migration under Chandy–Misra null messages reduced synchronisation overhead "by 30–40% when compared to the use of a static partitioning algorithm" on a queueing model of a torus (Boukerche and Das 1997 {abs}). Jafer, Liu and Wainer survey synchronisation in parallel and distributed simulation of DEVS models in particular (Jafer, Liu and Wainer 2013 {mem}). SST offers several partitioners of components to ranks and threads, among them linear, round-robin, a self-declared partition, a simple one and a single-rank one (SST core {txt}).

For the design the natural partition is the hardware's: chips, then tiles (§9.2, step 6). It cuts the channels of largest latency and is balanced when the mapping of the network onto the machine is balanced. Load imbalance then reflects imbalance in the deployed network's activity, which a profile shows and which re-mapping, not re-partitioning, should address.

### 2.3 Architecture Simulators

#### 2.3.1 The Structural Simulation Toolkit

SST is "an open, modular, parallel, multi-criteria, multi-scale simulation framework" with processor, memory and network models for the design of high-performance computers (Rodrigues et al. 2011 {abs}; Rodrigues et al. 2012 {abs}). Its core is a parallel discrete-event engine; components are joined by links, each with a latency; a simulation is configured in Python; and it runs across MPI ranks and threads (repository {txt}). The core finds the synchronisation interval as the minimum latency of the links that cross ranks, and synchronises conservatively at that interval (`sync/syncManager.cc` {txt}). Its element library includes Merlin, a network router and topology model, and Ember, which generates communication patterns of applications as motifs {mem}; gem5 has been integrated into it (Hsieh et al. 2012 {abs}). Two elements are close to the design. `gensa` simulates Sandia's Spiking Temporal Processing Unit (repository {txt}), an architecture of spiking neurons with "variable efficacies and temporal latencies" implemented on an FPGA (Hill et al. 2017 {abs}). `golem` models analogue matrix–vector multiplication arrays (repository {txt}). SST core and elements are under the BSD three-clause licence (repositories {txt}).

What SST lacks, as far as I could find, is a published guarantee that its results do not depend on the number of ranks or threads. Its ordering (§2.2.4) makes that plausible for deterministic components, and some components are described in their documentation as non-deterministic when threaded {mem}. A search found no statement of partition invariance in SST's papers or documentation.

#### 2.3.2 gem5, Ruby and Garnet

gem5 merged M5 and GEMS into a full-system simulator of processors, caches and memory (Binkert et al. 2011 {mem}). Components communicate through ports by request and response packets in atomic, timing or functional modes {mem}. Its event queue orders by time and priority, last in first out within a bin (§2.2.4 {txt}). For parallel runs, gem5 allows several event queues; an event scheduled into another queue from outside is held and inserted at the next quantum boundary, so that cross-queue interaction happens only at quanta (`eventq.cc` {txt}). Ruby, the memory system inherited from GEMS (Martin et al. 2005 {mem}), contains Garnet, a "detailed cycle-accurate interconnection network model" of "a classic five-stage pipelined router with virtual channel (VC) flow control", modelling input buffers, routing logic, allocators and the crossbar (Agarwal et al. 2009 {abs}). Garnet's authors show that "not modeling the interconnect in detail might lead to an incorrect outcome" when comparing cache organisations (ibid. {abs}). gem5 is under the BSD three-clause licence (repository {txt}).

dist-gem5 simulates a cluster across hosts, its simulated network "within 18% of the physical one" in latency and bandwidth, and it speeds the simulation of a 63-node cluster "by 83.1x and 12.8x" relative to single-threaded and parallel gem5 (Mohammad et al. 2017 {abs}). par-gem5 parallelises gem5's atomic mode (Zurstraßen et al. 2023 {mem}) and parti-gem5 its timing mode (Cubero-Cascante et al. 2023 {mem}). gem5 is the wrong base for the design: it is built around processors and coherent memory, it is large, and its models cannot be lifted into a header-only library. Garnet's router pipeline is nonetheless the reference for what an L3 router should count.

#### 2.3.3 SystemC and Transaction-Level Modelling

SystemC is a C++ class library standardised as IEEE 1666-2011, with a kernel of processes, events and delta cycles, and the TLM-2.0 interfaces for transaction-level modelling (IEEE 1666-2011 {mem}). The Accellera reference implementation is under the Apache 2.0 licence (repository {txt}). Cai and Gajski classified transaction-level models by the timing of computation and of communication, from untimed to cycle-accurate, and argued that the term was used without definition (Cai and Gajski 2003 {abs}). TLM-2.0 offers a loosely timed style, in which an initiator calls a blocking transport that annotates a delay, and an approximately timed style with non-blocking transport through four phases {mem}.

Temporal decoupling lets a loosely timed initiator run ahead of the kernel's time by a local offset. The quantum keeper of the reference implementation holds a global quantum; `need_sync()` reports when the local time has reached the next synchronisation point; `sync()` calls `wait` for the local offset and resets it (`tlm_utils/tlm_quantumkeeper.h` {txt}). Temporal decoupling trades accuracy for speed: events between initiators within a quantum are seen in an order that depends on the quantum. Parallel SystemC has followed: parSC, "a conservative synchronous parallel simulation approach", reaches "speed-ups of up to 4.4 on four host cores" (Schumacher et al. 2010 {abs}); time-decoupled parallel SystemC (Weinstock et al. 2014 {mem}) and SystemC-Link, with "a virtual sequential environment for each simulation segment", gain 3.2 times on a multi-core OpenRISC platform (Weinstock et al. 2016 {abs}).

The design should take two things from TLM. First, the idea of a transactor as an adapter between a transaction and a pin-level protocol, which design §4.2 already has. Second, the warning in temporal decoupling: any scheme that lets a component run ahead without a lookahead guarantee gives up determinism, and must be declared as a level of description with a tolerance, not used silently for speed.

#### 2.3.4 Parallel Simulators with Relaxed Synchronisation

A family of multicore simulators gains speed by relaxing synchronisation. Graphite uses "direct execution, seamless multicore and multi-machine distribution, and lax synchronization", simulates "target architectures containing over 1000 cores on ten 8-core servers", with slowdown "as low as 41× versus native execution" (Miller et al. 2010 {abs}). SlackSim gives the threads simulating target cores a slack, a bound on the difference of their simulated cycles: "small slacks, such as a few cycles, greatly improve the efficiency of parallel CMP simulations, with no or negligible simulation error" (Chen, Annavaram and Dubois 2009 {abs}). ZSim's bound-weave runs cores in parallel for an interval without contention, then simulates the contention in a second phase; "on a 16-core host, zsim models a 1024-core chip at speeds of up to 1,500 MIPS using simple cores and up to 300 MIPS using detailed OOO cores, 2–3 orders of magnitude faster than existing parallel simulators" (Sanchez and Kozyrakis 2013 {abs}). Sniper's interval simulation abstracts the core as intervals between miss events; validated against hardware it shows "average absolute errors within 25%" and simulates "up to 2.0 MIPS when simulating a 16-core system on an 8-core SMP machine" (Carlson, Heirman and Eeckhout 2011 {abs}). PriME parallelises within and across hosts by MPI, shows "near-linear scaling on up to 108 host processors split across 9 machines", and an average error of 12% against a 40-core machine (Fu and Wentzlaff 2014 {abs}). Manifold provides a parallel kernel with integrated power, thermal, reliability and energy models (Wang et al. 2014 {abs}).

These simulators answer a different question from the design's. Their workloads are programs whose timing is approximate in any case, and they accept non-determinism and bounded error for three orders of magnitude of speed. The design asks bit-identical traces across partitions (P2) and refinement between levels; it cannot adopt lax synchronisation as its default. It can offer slack as a declared level with a tolerance, after SlackSim, for exploration at scale.

#### 2.3.5 Interconnect Simulators

BookSim is "a cycle-accurate simulator for NoCs" with configurable topology, routing, flow control and router microarchitecture, "validated ... against RTL implementations of NoC routers" (Jiang et al. 2013 {abs}); BookSim 2 is under the BSD two-clause licence (repository {txt}). Noxim, written in SystemC, analyses "the performance and power figures of both conventional wired NoC and emerging WiNoC architectures" (Catania et al. 2015 {abs}); it is under the GPL version 2 (repository {txt}). HORNET is a "parallel, highly configurable, cycle-level multicore simulator" whose engine "offers cycle-accurate as well as periodic synchronization"; on six cores "speedups can exceed a factor of over 5", and on a 12-core host with two-way hyperthreading they exceed 12 (Ren et al. 2012 {abs}); its abstract states that it is freely available under the MIT licence {abs}. Garnet (§2.3.2) lives in gem5. The interconnect of SpiNNaker was modelled at "more than 65 thousand nodes, or over one million computing cores" with a dedicated simulator to study its triangular torus, its emergency routing and its parameters against livelock and deadlock (Navaridas et al. 2009 {abs}), and multicast route generation for it, "known to be an NP-complete problem", was studied with that model (Navaridas et al. 2015 {abs}).

These are references for numbers rather than libraries to link: BookSim's router is the closest to the design's L3 router, and its validation against RTL is the standard the design's L3 network should meet.

#### 2.3.6 Memory Simulators

Ramulator models DRAM by "a generalized template ... only later infused with the specific details of a DRAM standard", supports DDR3/4, LPDDR3/4, GDDR5, WIO1/2 and HBM among others, and is "2.5× faster than the next fastest simulator" (Kim, Yang and Mutlu 2016 {abs}). Its abstract says it "is released under the permissive BSD license" {abs}; the licence file in its repository is MIT-style text (repository {txt}). Ramulator 2 is under the MIT licence (repository {txt}). DRAMSim2 (Rosenfeld, Cooper-Balis and Jacob 2011 {mem}) and DRAMsim3, "the first DRAM simulator to offer runtime thermal modeling alongside with performance modeling" (Li et al. 2020 {abs}), the latter under the MIT licence (repository {txt}). Neuromorphic chips mostly hold synapses in on-chip SRAM, so DRAM simulators matter only for machines that page weights from external memory; their structure (a generic template plus a standard as data) is the pattern the design's §5 already follows.

#### 2.3.7 FPGA-Accelerated Simulation

RAMP Gold separates functional and timing models and multithreads both on one FPGA to simulate a 64-core machine, "two orders of magnitude speedup compared to a widely-used software-based architecture simulator" (Tan et al. 2010 {abs}). HAsim time-multiplexes core pipelines and the on-chip network on one FPGA (Pellauer et al. 2011 {abs}). DART virtualises a network-on-chip on a generic engine of routers and queues, so that any network can be mapped without resynthesis, and reaches "over 100x speedup relative to a cycle-based software simulator, while maintaining the same level of simulation accuracy" (Wang, Jerger and Steffan 2011 {abs}). FireSim combines "FPGA-accelerated simulation of silicon-proven RTL designs with a scalable, distributed network simulation" and simulated 1,024 quad-core nodes at "a 3.4 MHz processor clock rate (less than 1,000x slowdown over real-time)", cycle-exact (Karandikar et al. 2018 {abs}); it is under the BSD three-clause licence (repository {txt}). Golden Gate (§2.1.6) is its compiler's formal basis.

For the design, FPGA acceleration is the route to L4 at speed when Phase 11 has emitted RTL; LI-BDN is the theory that keeps it cycle-exact.

#### 2.3.8 Statistical Sampling

SMARTS measures in detail "only an appropriate benchmark subset" by systematic sampling, estimating CPI and energy per instruction "to within 3% with 99.7% confidence by measuring fewer than 50 million instructions per benchmark", with an additional uncertainty of about 2% from warming microarchitectural state (Wunderlich et al. 2003 {abs}). SimPoint finds representative intervals by clustering basic-block vectors (Sherwood et al. 2002 {abs}). The design's §9.8 names SMARTS for Phase 12. The neuromorphic analogue of a basic-block vector is a vector of activity counts per core per timestep (spikes in, spikes out, synaptic reads), and SimPoint's clustering applies to it directly; the interval estimate must then carry SMARTS's confidence interval into the energy profile as a declared interval (design §8.6).

#### 2.3.9 Licences and Fit

Table 2.1 gives, for each simulator whose licence was read, its language and whether it could sit behind a C++20 header-only interface of the infrastructure.

| Simulator | Licence (file read) | Language | Behind a header-only C++20 interface | What the design should take |
|---|---|---|---|---|
| SST core and elements | BSD-3 | C++, Python configuration, MPI | Only as an external backend driven by generated configuration | Conservative sync at the least cross-rank latency; clocks with unregister/reregister; keyed event order; `gensa` as precedent |
| gem5 (with Ruby, Garnet) | BSD-3 | C++, Python | No | Garnet's router pipeline as the reference for L3 counts |
| SystemC (Accellera) | Apache-2.0 | C++ | No (kernel is a library with global state) | Transactors; quantum keeper's warning |
| BookSim 2 | BSD-2 | C++ | Possible to wrap, not header-only | Router model validated against RTL; synthetic traffic |
| Noxim | GPL-2.0 | SystemC | No (copyleft) | Power figures of routers; used by PyCARL |
| Ramulator / Ramulator 2 | MIT-style / MIT | C++ | Wrappable | Standard as data over a generic template |
| DRAMsim3 | MIT | C++ | Wrappable | Thermal coupling to timing |
| ZSim | GPL-2.0 | C++ (Pin) | No | Bound-weave as a declared approximate level |
| Sniper | MIT | C++ | No | Interval abstraction of a core |
| FireSim | BSD-3 | Scala/Chisel, C++, Python | No | LI-BDN transactors; route to L4 at speed |
| Graphite | MIT | C++ | No | Lax synchronisation, only as a declared level |
| ROSS / CODES | BSD-style / Argonne | C | No | PHOLD benchmark; reverse computation if ever optimistic |
| Cadmium 2 | MIT | C++17, header-only | Yes, as a reference implementation | Parallel DEVS in headers |
| Verilator | LGPL-3.0 | C++ | No (external tool) | Independent check of emitted RTL |

*Caveat.* None of these, save Cadmium 2, is header-only, and the infrastructure's foundations are header-only C++20 with no global state (CLAUDE.md §3.3). An external simulator can serve as a cross-check behind an edge, not as the kernel of a foundation.

### 2.4 Simulators of Neuromorphic Hardware

#### 2.4.1 TrueNorth: Compass, NeMo and RANC

TrueNorth has a million neurons and 256 million synapses in 4,096 neurosynaptic cores on a 2-D mesh, with asynchronous logic and a global 1 kHz tick (Merolla et al. 2014 {mem}; Akopyan et al. 2015 {mem}). Its design flow paired the chip with Compass, a simulator in one-to-one correspondence with the hardware: a network run on Compass produces the same spikes as on the chip {mem}. Compass was presented at SC 2012 as a scalable simulator for the architecture (Preissl et al. 2012 {abs}); it ran on Blue Gene machines, parallelised over MPI and threads {mem}. The one-to-one correspondence is the property the design's P5 states for its own levels, and TrueNorth is the existence proof that it can be built into a chip: its cores are deterministic, its tick a barrier, its accumulation integer.

NeMo is an "open-source neuromorphic processor architecture simulator" on ROSS, reaching "just over two billion events-per-second" for 65,536 neuromorphic cores on 1,024 Blue Gene/Q nodes (Plagge et al. 2016 {abs}) and "just over ten billion events-per-second" for 8,388,608 cores on 2,048 nodes (Plagge et al. 2018 {abs}); it models TrueNorth-like cores and is under the MIT licence (repository {txt}). RANC is "an opensource highly flexible ecosystem that enables rapid experimentation with neuromorphic architectures in both software via C++ simulation and hardware via FPGA emulation", validated by recreating TrueNorth's behaviour "with a direct comparison to IBM's Compass simulation environment", scaling to "259K distinct neurons and 73.3M distinct synapses" on an Alveo U250 (Mack et al. 2021 {abs}); it is under the MIT licence (repository {txt}).

#### 2.4.2 Loihi: Lava's Bit-Accurate Models and Brian2Loihi

Loihi is a manycore chip of 128 neuromorphic cores with on-chip learning, an asynchronous mesh and a barrier per timestep (Davies et al. 2018 {mem}). Intel's Lava framework includes process models for CPU execution, among them a bit-accurate model of Loihi's leaky integrate-and-fire neuron (repository {txt}). I read it: the current u and the voltage v are 24-bit; the decay constants du and dv are 12-bit, and decay multiplies by (2¹² − d) and shifts right by 12 with the sign kept; the bias has a 13-bit mantissa and a 3-bit exponent; the input activation is 16-bit and is shifted left by 6 before it is added; u is wrapped modulo 2²⁴ after the addition; v is computed from the decayed v, u and the bias and then clipped to ±(2²³ − 1); a spike resets v to 0 (`src/lava/proc/lif/models.py` {txt}). Lava's core, process library, utilities and tutorials are under the BSD three-clause licence, and its compiler and runtime under the LGPL 2.1 or later (repository {txt}).

This model settles a question in design P5. Accumulation of synaptic input into u is addition in ℤ/2²⁴, which is order-free; the saturation, the clip of v, happens after the whole step's input is summed, which is also order-free. So a Loihi-style neuron satisfies P5's third hypothesis without a canonical order, and the counterexample P5 asks for must be built from a neuron that saturates during accumulation, a design choice some accelerators make and Loihi, on this model, does not. The Lava model is a usable fixture for L1: an independent implementation, under a permissive licence, against which the design's L1 Loihi-like neuron can be held bit for bit.

Brian2Loihi is "an open source Loihi emulator based on the neural network simulator Brian", demonstrating "errorless Loihi emulation in software for a single neuron and for a recurrently connected spiking neural network", with learning "implemented, with reasonable discrepancy due to stochastic rounding" (Michaelis et al. 2022 {abs}); it is under the MIT licence (repository {txt}). The discrepancy from stochastic rounding is an instance of design §6.6: randomness inside the machine must be keyed per neuron and step to be reproducible.

#### 2.4.3 Architecture-Generic Simulators: SANA-FE, NeuroXplorer and PyCARL

SANA-FE is the closest prior work to the design's energy model. Its first version "simulates a range of neuromorphic architectures at an abstract time-step granularity" from "a generic architecture template", and estimated Loihi's "time-varying energy and latency with less than 10% mean error for various sizes of a two-layer SNN" (Boyle et al. 2023 {abs}). The journal version "uses a general and configurable architecture description format", "simulates system activity when executing a given spiking application at an abstract time-step granularity, and it uses activity counts and per-activity performance metrics to estimate energy and latency for each time-step"; after calibration it predicts "Loihi's energy and latency for three real-world applications, within 12% and 25%, respectively", simulates TrueNorth "over 20× faster than existing discrete-event-based TrueNorth simulators", and in a design-space exploration reduces Loihi's run time by 21% "while increasing dynamic energy usage by only 2%" (Boyle et al. 2025 {abs}). It is under the GPL version 3 (repository {txt}).

SANA-FE's energy is the design's P3, E = ⟨c, n⟩, computed per timestep: counts of activities times per-activity costs. The differences are three. SANA-FE works at the timestep (the design's L1–L2) and has no cycle level; its costs are calibrated point values, where the design asks intervals with provenance (§8.6) and exact bounds (P4); and it is copyleft, so the design may compare with it as an external tool but not include its code.

NeuroXplorer is "based on a generalized template for modeling a neuromorphic architecture", performs "both low-level cycle-accurate architectural simulations and high-level analysis with data-flow abstractions", and optimises for energy, throughput and latency and for SNN metrics such as "inter-spike interval distortion and spike disorder" (Balaji et al. 2021 {abs}). PyCARL provides a PyNN interface to CARLsim and integrates "cycle-accurate models of state-of-the-art neuromorphic hardware such as TrueNorth, Loihi, and DynapSE ... to accurately model hardware latencies, which delay spikes between communicating neurons, degrading performance of machine learning models" (Balaji et al. 2020 {abs}); the cycle-accurate interconnect it uses is Noxim {mem}. CARLsim6 is under the MIT licence (repository {txt}); I did not find a released licence for NeuroXplorer or for PyCARL's hardware models. The point these works make, that interconnect latency distorts the timing of spikes and so changes what a network computes when the machine runs asynchronously, is the reason the design's P5 requires a barrier or a tick: without one, the bag of spikes of a step is not invariant.

#### 2.4.4 SpiNNaker

SpiNNaker is a machine of ARM cores on chips joined by a triangular torus with multicast routers, running neuron models in software in biological real time (Furber et al. 2014 {mem}). Its software stack, sPyNNaker, runs PyNN models on the hardware (Rhodes et al. 2018 {mem}). The simulation of SpiNNaker itself has been of its interconnect (§2.3.5), at scales beyond any chip then built (Navaridas et al. 2009 {abs}). SpiNNaker has no cycle-level public simulator that I found. Its loss model, packets dropped after a timeout and possibly re-injected, is in design §7.8.

#### 2.4.5 In-Memory and Accelerator Estimators

NeuroSim is "a circuit-level macro model for benchmarking neuro-inspired architectures" with synaptic arrays of emerging devices (Chen, Peng and Yu 2018 {mem}). SpikeSim performs "realistic performance, energy, latency and area evaluation of IMC-mapped SNNs", with a nonideality engine and an energy–latency–area engine on a 65 nm implementation; it finds the LIF/IF module takes more than 11% of the area and proposes changes that reduce "the neuronal module's area and the overall energy-delay-product" by 1.24 and 10 times (Moitra et al. 2023 {abs}); it is under the MIT licence (repository {txt}). SATA estimates the energy of training SNNs by backpropagation through time on a systolic accelerator, finding sparsity raises "computation energy efficiency by 5.58×" and that SNNs "consume 1.27× more total energy" than ANNs when sparsity is considered (Yin et al. 2023 {abs}). These are analytic estimators over a dataflow, not simulators of a run; they correspond to the design's primitive estimators (§8.4), not to its kernel. SST's `golem` (§2.3.1) is the one event-driven simulator of analogue arrays found.

#### 2.4.6 Summary of Neuromorphic Simulators

| Tool | Target | Time model | Energy | Licence | Validation reported |
|---|---|---|---|---|---|
| Compass | TrueNorth | Tick, one-to-one with chip | Not in abstract | Not released | Identity with the chip {mem} |
| NeMo | TrueNorth-like cores | Optimistic PDES (ROSS) | No {mem} | MIT | Scale: 10¹⁰ events/s {abs} |
| RANC | TrueNorth-like, configurable | C++ simulation and FPGA | Not in abstract | MIT | Against Compass {abs} |
| Lava CPU models | Loihi | Timestep, bit-accurate | No | BSD-3 / LGPL-2.1+ | Intel's own models {txt} |
| Brian2Loihi | Loihi | Timestep | No | MIT | Errorless on neuron and network {abs} |
| SANA-FE | Generic template; Loihi, TrueNorth | Timestep | Activity counts × costs | GPL-3.0 | Loihi energy 12%, latency 25% {abs} |
| NeuroXplorer | Generic template | Cycle-accurate and dataflow | Yes | Not found | Case studies {abs} |
| PyCARL | TrueNorth, Loihi, DynapSE models | Cycle-accurate interconnect | High-level | CARLsim6 MIT | Not in abstract |
| SST `gensa` | STPU | Discrete event | Not stated | BSD-3 | Not stated |
| SpikeSim, NeuroSim, SATA | In-memory and systolic | Analytic | Yes | SpikeSim MIT | 65 nm figures {abs} |

### 2.5 Speed and Determinism

Table 2.2 collects the published speeds with their conditions, and what each source says about determinism. Speeds measured on different hosts, models and metrics are not comparable; the table is for orders of magnitude.

| System | Figure | Conditions | Determinism |
|---|---|---|---|
| ROSS, Time Warp | 504 × 10⁹ events/s | PHOLD, 251 M LPs, 1,966,080 cores {abs} | Not stated in abstract |
| NeMo | 2 × 10⁹ and 10 × 10⁹ events/s | 65,536 and 8,388,608 cores on 1,024 and 2,048 BG/Q nodes {abs} | Not stated in abstract |
| `snn` (this infrastructure) | 9.4 × 10⁷ events/s on 1 thread, 3.4 × 10⁸ on 8 | Brunel, 12,500 neurons, 15.6 M synapses, 1 s simulated in 6.35 s and 1.74 s (repository README {txt}) | Same spikes on any number of threads, by windows of the shortest delay and a merge in (time, gid) ({txt}) |
| ZSim | 1,500 MIPS simple, 300 MIPS OOO | 1,024 target cores on a 16-core host {abs} | Bound-weave, small error, not exact |
| Sniper | 2.0 MIPS | 16 target cores on 8 host cores; error within 25% {abs} | Approximate |
| Graphite | 41× slowdown at best | 1,000+ cores on ten 8-core servers {abs} | Lax, non-deterministic |
| FireSim | 3.4 MHz target clock | 1,024 quad-core nodes, < 1,000× slowdown {abs} | Cycle-exact |
| dist-gem5 | 83.1× over single-threaded gem5 | 63-node cluster {abs} | Quantum-synchronised |
| HORNET | > 5× on 6 cores, > 12× on 12 cores | Cycle-level NoC {abs} | Cycle-accurate mode and periodic mode |
| SystemC-Link | 3.2× | OpenRISC multicore platform {abs} | Time-decoupled |
| parSC | 4.4× | Four host cores {abs} | Conservative synchronous |
| RepCut (RTL) | 27.10× on 24 threads | Large SoC, 3.81% replication {abs} | Exact RTL semantics |
| SANA-FE | > 20× faster than DES TrueNorth simulators | Random network {abs} | Timestep model |

Two observations follow. First, the published guarantees of determinism across partitions are rare. The infrastructure's own `snn` engine states and checks one; FireSim and Golden Gate are cycle-exact by construction; most architecture simulators either relax synchronisation or say nothing. Second, the design's speed target for L1, "within a small factor of `snn` on Brunel's network" (§9.8), is reasonable only if the kernel processes synaptic events in bulk per window rather than queueing each as a discrete event: `snn` delivers 3.4 × 10⁸ events per second because a spike is a single queued item fanned out to synapses inside a window, not some 1,250 events, one per synapse (repository header `network.hpp` {txt}). The DES kernel must therefore support a component that receives a bag per window and processes it in one transition, which Parallel DEVS permits (inputs are bags), and the energy accounting must count the synaptic actions inside that transition (design §3.3, actions).

### 2.6 Activity, Idle Cycles and Mixed Levels

#### 2.6.1 Idle Skipping in Event-Driven Kernels

In an event-driven simulator, a component with nothing to do costs nothing if it schedules nothing. In a clocked model it costs one handler call per edge unless it stops its clock. SST's components unregister a clock handler when idle and call `reregisterClock` when an event arrives, which re-registers it and returns the next cycle at which it will be called (`baseComponent.h` {txt}). gem5's clocked objects schedule their next tick only when they have work {mem}. This is design §9.5. Its correctness condition, P9, is that the state after an idle cycle with no input equals the state before. Two refinements are needed for P9 to be checkable. The component must also emit no output and no action on an idle cycle other than those the energy model attributes to the clock; otherwise skipping loses actions. And the wake-up must be at the right edge: if an input arrives at time t and the domain's edges are φ + np, the next edge is φ + ⌈(t − φ)/p⌉ p, and whether an input arriving exactly at an edge is seen at that edge depends on the class order between input events and clock events, which must be fixed in the key (§2.7). The number of skipped edges in [t₀, t₁) is ⌈(t₁ − φ)/p⌉ − ⌈(t₀ − φ)/p⌉, exactly, so the energy of the skipped cycles can be charged exactly without simulating them.

#### 2.6.2 Clock Gating as Energy Accounting

Wattch estimates power at the architectural level from activity counts and per-unit capacitances; it is "1000X or more faster than existing layout-level power tools" and "within 10% of their estimates" (Brooks, Tiwari and Martonosi 2000 {abs}). It modelled several styles of conditional clocking, distinguishing units that are fully gated when idle from those that dissipate a fraction of their peak power when idle {mem}. That is the design's separation of the simulator's idle skipping from the hardware's declared gating (§9.5): the simulator may skip a cycle that the hardware still clocks, and the energy model then charges the ungated clock for it.

#### 2.6.3 Activity-Driven RTL Simulation

At the register-transfer level, "most signals in a digital design rarely change", yet most simulators "still simulate the entirety of the design every cycle"; ESSENT detects unchanged partitions by an acyclic partitioning and skips them, outperforming "open-source and industrial state-of-the-art simulators" (Beamer and Donofrio 2020 {abs}). RepCut partitions a circuit "into balanced partitions with small overlaps" and replicates the overlaps to remove data dependences between threads, reaching "a 27.10× speedup (superlinear) using 24 threads with only a 3.81% replication cost" (Wang and Beamer 2023 {abs}). Verilator compiles Verilog to C++ and is under the LGPL version 3 (repository {txt}). For the design's L4 (the RTL interpreter of §11.3), ESSENT's activity-driven evaluation is the technique that makes a sparse neuromorphic core cheap to simulate at the register level, and RepCut's replication is how it parallelises without fine-grained synchronisation; Verilator is the independent check of the emitted RTL (design §11.4).

#### 2.6.4 Mixed-Level Simulation and Transactors

A transactor adapts one level's interface to another's: a transaction becomes a sequence of pin-level beats and back. TLM-2.0's styles are the common vocabulary (§2.3.3); FireSim's bridges connect FPGA-hosted RTL to software models of the world (Karandikar et al. 2018 {mem}); and LI-BDN gives the condition under which a transactor preserves cycle accuracy (§2.1.6). For the design, a transactor between L2 (a router that moves a packet in a computed number of cycles) and L3 (a router clocked flit by flit) must satisfy two obligations: it must be a refinement in the sense of §3.7, so that its observable events at the boundary map onto the L2 component's under α; and it must preserve lookahead, so that a transactor on a partition cut does not create a zero-latency path. The design's §4.2 should state both.

### 2.7 What the Design's Kernel Should Be

The survey confirms the design's choice of a conservative, synchronous, keyed discrete-event kernel and corrects or extends it in nine places.

1. **Parallel DEVS, confirmed, with legitimacy stated.** P1 should carry the hypothesis that every component kind declares a minimum response time, the least time advance after an external transition that can produce output, and that every directed cycle of couplings has positive total latency or passes through a component with positive minimum response time. That is the design's condition 2 made into a checkable declaration, and it gives legitimacy, without which closure under coupling fails (§2.1.1). P1's check, nested against flattened runs, is then meaningful only if the tie-breaking key survives flattening, which holds when the source identifier is the full hierarchical path assigned at elaboration.

2. **The total order as a canonical representation of bags.** The key (time, class, source, sequence) should be documented as a canonical order on Parallel DEVS bags, with three precise requirements: the source is a stable identifier from the description, the sequence is a counter local to the source (or to the source port), and the class order between clock edges, ordinary inputs and power-state transitions at the same time is fixed by the kernel. P2's second hypothesis should read: transitions receive their input bags in the canonical order of intrinsic keys. With that, P2 is the classical determinacy of a Kahn network of timestamped channels (§2.1.2, §2.2.4).

3. **Superdense time or no zero-latency channels.** Definition 2 allows ℓ_c = 0. Either forbid it (every channel at least one base tick, which at a picosecond is physically harmless), or extend the key to (time, microstep, class, source, sequence) so that rounds at one instant are ordered (Lee and Zheng 2005). I recommend forbidding it at L3 and L4 and allowing it at L1 and L2 with microsteps, since at those levels a zero-time chain models a computation inside one step.

4. **Windows that start at the next event.** Replace the fixed windows [nℓ_min, (n+1)ℓ_min) of §9.3 by windows [T, T + ℓ), where T is the global minimum of the logical processes' next event times and ℓ is the least latency of the channels across the cut (or, better, a per-pair lookahead). This is Nicol's synchronous protocol (Nicol 1993) and SST's interval rule (§2.3.1); it keeps P2 and skips empty windows, which a sparse machine needs as much as it needs idle skipping inside a partition.

5. **Clocks as kernel objects.** Support a clock domain as an object with registered handlers, one queued event per edge, with unregistration when idle and reregistration at the next edge, after SST. Per-component edge events in a general priority queue would make the event set dominated by clock edges at equal times, the worst case for calendar and ladder queues.

6. **Bulk delivery within a window.** Allow a component to receive all its inputs of a window as one bag and process them in one transition (permitted by Parallel DEVS), so that synaptic fan-out costs one queued event per spike, as in `snn`. Without it, the L1 speed target is out of reach.

7. **P9, extended.** State P9 with three hypotheses: on an idle cycle with no input the next state equals the state; no output and no action other than the clock's is emitted; and the wake-up edge is ⌈(t − φ)/p⌉ with the class order fixing whether an input at an edge is seen at it. The energy of skipped cycles is then charged exactly from the count of skipped edges (§2.6.1), and the check "energies differ exactly by the declared clock term" becomes an equality of integers times coefficients.

8. **Own kernel, SST as an external reference.** The kernel should be the infrastructure's own, in calx, header-only C++20, with no global state. The reasons are these. The foundations are header-only and SST core is not; SST needs its build system, Python configuration and optionally MPI. The design's distinctive requirement, a proved and checked partition invariance (P2) with an intrinsic key, is not a published guarantee of SST. The scheme the design needs is small: conservative synchronous windows with lookahead, a keyed queue, clocks, bags and checkpoints, perhaps two thousand lines. And it is already implemented once, in a special case, in `snn`'s windows. SST's licence (BSD-3) permits a later backend: elaborate a machine description into an SST Python configuration and run it as a cross-check at scale, in the spirit of "own the interfaces and borrow the implementations" (CLAUDE.md §2.2). Cadmium 2 (MIT, header-only) can serve as an independent reference for Parallel DEVS semantics in the checks of P1.

9. **Optimistic synchronisation not built.** No machine the design names has cross-partition links shorter than nanoseconds, against which a window holds thousands of events. Time Warp would demand reversible state in every component. Keep it in reserve, as §9.3 does.

Two further points belong in the design. Checkpoints must include the per-source sequence counters and the keys of the machine's randomness, or a restored run will not continue bit for bit. And a declared approximate level, a slack of s ticks in the manner of SlackSim or a quantum in the manner of TLM's temporal decoupling, may be offered for exploration at scale, with the tolerance stated and P2 explicitly not claimed for it.

### 2.8 Test Cases with Exact Answers

Each case below has an answer known in closed form or by construction, a source, and the property of the design it checks. Stochastic cases are checked within a statistical tolerance computed from the run's length; deterministic cases are checked for equality.

**Cases for the discrete-event kernel.**

1. *Sample-path Little's law.* For any run of a queue or network that starts and ends empty, ∫₀^T N(t) dt = Σᵢ (dᵢ − aᵢ), where N(t) is the number in the system and aᵢ, dᵢ are the arrival and departure times of item i. This holds exactly, path by path, in integer ticks; its stationary form L = λW is Little's theorem (Little 1961). It checks the kernel's bookkeeping with no tolerance at all.
2. *M/M/1.* With arrival rate λ and service rate μ, ρ = λ/μ < 1: P(N = n) = (1 − ρ)ρⁿ, L = ρ/(1 − ρ), W = 1/(μ − λ) (Kleinrock 1975). Checks the event queue and keyed randomness.
3. *M/D/1.* With deterministic service 1/μ: W_q = ρ/(2μ(1 − ρ)), from the Pollaczek–Khinchine formula W_q = λE[S²]/(2(1 − ρ)) (Kleinrock 1975). In continuous time with Poisson arrivals only; see case 13 for its discrete-time counterpart.
4. *Jackson networks.* An open network of exponential stations with Markov routing has a product-form stationary distribution; each station behaves as an M/M/1 queue at its total arrival rate, and the mean sojourn is Σᵢ vᵢ/(μᵢ − λᵢ), with vᵢ the mean number of visits (Jackson 1963). Checks routing between components.
5. *A deterministic cyclic network.* A ring of stations with deterministic service times s₁, …, s_m circulating M tokens, with unbounded buffers, has a period equal to max(Σⱼ sⱼ / M, maxⱼ sⱼ) after a transient, the cycle time of a timed event graph (Baccelli et al. 1992 {mem}). Checks the kernel with no randomness, exactly.
6. *Simultaneous events into a non-commutative sink.* Two sources emit at the same tick into a sink whose transition is order-sensitive (for instance a saturating accumulator processing its bag in order). The result must equal the result under the canonical key, on every partition and number of threads. Checks P2's hypothesis on keys; a variant keyed by host arrival order should be shown to fail.
7. *PHOLD with a fixed population.* N logical processes with a fixed number of events, each processed event scheduling one more at a random destination after a random delay of at least ℓ; the population is constant at every time, and the trace is bit-identical across partitions and thread counts. The standard benchmark of parallel simulation (Barnes et al. 2013).
8. *A zero-latency cut.* A partition that cuts a channel of zero latency must be refused at elaboration (design P2).
9. *Closure under coupling.* Random hierarchies of components with declared positive minimum response times: nested and flattened runs give equal traces (design P1); a hierarchy with an unguarded loop is refused.
10. *Clock edges and idle skipping.* For a domain of period p and phase φ, the number of edges in [t₀, t₁) is ⌈(t₁ − φ)/p⌉ − ⌈(t₀ − φ)/p⌉. Traces with and without skipping are equal, including inputs that arrive exactly at edges, and energies differ by that count times the declared idle cost (design P9 as extended in §2.7).

**Cases for the interconnect.**

11. *Mean distance under uniform traffic.* On a ring or linear array of k nodes, counting a node's traffic to itself, the mean distance is (k² − 1)/(3k) for a linear array (from Σ_{i,j}|i − j| = k(k² − 1)/3 over k² ordered pairs) and k/4 for a ring with k even ((k² − 1)/(4k) for k odd). On a k × k mesh the mean is 2(k² − 1)/(3k) and on a k × k torus with k even it is k/2, by summing over dimensions (design P10; Dally and Towles 2004 {mem} for the corresponding formulas).
12. *Zero-load latency.* With H hops, router delay t_r per hop, total wire delay D and packet length L flits on channels of one flit per cycle: wormhole or cut-through latency H·t_r + D + L, against store-and-forward H(t_r + L) + D (Dally and Towles 2004 {mem}). A pipelined router's t_r is its pipeline depth, five stages in Garnet's classic router (Agarwal et al. 2009) or fewer with speculation (Peh and Dally 2001).
13. *An output-queued router with N inputs.* Each input receives a packet per cycle with probability p, addressed uniformly to the N outputs; each output sends one per cycle. The number of arrivals to a given output in a cycle is binomial(N, p/N), and, with arrivals of one cycle served in random order, the mean wait in its queue is W = (N − 1)/N · p/(2(1 − p)) cycles, which tends to M/D/1's p/(2(1 − p)) as N → ∞ (Karol, Hluchyj and Morgan 1987, for the result {mem}; the derivation is two lines from the mean wait of a discrete-time queue with batch arrivals). *Remark.* This corrects design P10's fourth item: a clocked router fed by a finite number of inputs is a discrete-time queue, and it reproduces M/D/1's mean wait only in the limit of many inputs, or with Poisson arrivals in continuous time.
14. *Head-of-line blocking.* An input-queued switch with FIFO queues, saturated, uniform traffic: throughput per input is exactly 0.75 for N = 2 (each cycle the two head packets collide with probability ½, independently, so 1.5 packets leave on average) and approaches 2 − √2 ≈ 0.586 as N grows (Karol, Hluchyj and Morgan 1987 {abs} for the limit). Checks the router's allocator and FIFO discipline.
15. *Bisection bound.* Under uniform traffic on a k × k mesh with k even, the injection rate is at most 4/k flits per node per cycle, and on a k × k torus with k even 8/k (design P10; Dally and Towles 2004 {mem}). A simulation must saturate at or below it; dimension-order routing loads the central channels of the bisection exactly to this bound, while flow control makes the network saturate somewhat below it {mem}.
16. *Credit round trip.* A single virtual channel with F flit buffers and a credit round trip of t_crt cycles, with no other contention, sustains min(1, F/t_crt) flits per cycle (Dally and Towles 2004 {mem}). Exact, deterministic.
17. *Deadlock in a ring.* A unidirectional ring of four routers, wormhole switching, one virtual channel, each node sending packets longer than a buffer to the node two hops away: the channel dependency graph has a cycle and the configuration can deadlock; with two virtual channels and a dateline it is acyclic and cannot (Dally and Seitz 1987 {abs}). The admission must refuse the first and accept the second, and the first forced into simulation must reach a state with no progress (design P6).
18. *Deadlock on a mesh.* Dimension-order (XY) routing on a mesh has an acyclic channel dependency graph; fully adaptive minimal routing without an escape channel does not; west-first routing by the turn model is acyclic (Glass and Ni 1994 {mem}); adaptive routing with an acyclic escape subfunction is deadlock-free by Duato's theorem even with cycles in the full graph (Duato 1993 {abs}).
19. *Deadlock in multicast.* Tree-based multicast on a 2-D mesh can deadlock where unicast XY routing does not; the dual-path and multipath schemes of Lin, McKinley and Ni are deadlock-free (Lin, McKinley and Ni 1994 {abs}). Checks that the admission's channel dependency graph includes multicast branches (design §7.8).
20. *Protocol deadlock.* Requests and responses sharing one virtual network with finite buffers can deadlock even when routing is acyclic; separate virtual networks remove it (design §7.8 {mem}).

### 2.9 Insufficiency in the Infrastructure

1. **No general discrete-event kernel.** calx's scheduler holds a thread pool, task graphs with HEFT, parallel loops and real-time scheduling, whose `simulate` runs jobs under a scheduling policy deterministically but is a scheduler of jobs, not a kernel of components and channels (calx `compute/scheduler`, read in this session {txt}). heuresis simulates asynchronous workers as a small discrete-event loop, earliest first with ties by order of issue (`search/workers.hpp` {txt}), ad hoc and not reusable. nomos's agents step synchronously or random-sequentially, or by Gillespie's direct method with keyed draws, with no logical processes or lookahead (`agents/engine.hpp` {txt}). kinesis co-simulates parts by explicit Jacobi steps with held inputs (`coupling/composite.hpp` {txt}), a different problem. The design's §12.3 proposal of a calx kernel fills a real gap.
2. **`snn`'s engine is single-process.** Its windows of the shortest delay and its merge in (time, gid) are exactly the scheme the design needs, but the merge is on one thread and there is no transport between processes; distributed simulation is listed as open in its README {txt}. It should be rebased on the new kernel once it exists, which would test the kernel against a known workload with known results.
3. **calx's distributed execution is planned, not written.** There is no transport (MPI or sockets) behind a calx interface (calx scheduler README {txt}). Phase 6 of the design depends on it.
4. **No queueing closed forms in tyche.** Cases 2–5 and 13–14 of §2.8 need M/M/1, M/D/1, Pollaczek–Khinchine, Jackson networks and discrete-time batch queues as tested functions; tyche has none. The design's §12.3 already proposes them.
5. **Traced categories are not checked.** kategoria's symmetric monoidal theories and string diagrams do not include a trace, so the third claim of design §3.6 (abstraction maps respect composition with feedback) cannot yet be handed to it. A trace with its axioms, and the predicate of delay-guardedness, are needed in kategoria.
6. **No trace writers.** There are no writers of VCD or of Chrome trace-event JSON in the visualization layer or the API, both named by design §9.7.
7. **No RTL interpreter, and no activity-driven evaluation.** L4 needs an interpreter of a register-transfer IR with ESSENT-style skipping of unchanged partitions (§2.6.3); nothing in calx or morphe provides it.
8. **No graph partitioner.** Partitioning by METIS-like multilevel bisection is not in morphe; the design's default (by chip, then tile) avoids needing one at first.

### 2.10 Insufficiency in the Field

1. **No simulator joins exact refinement across levels with energy provenance.** Neuromorphic simulators are either timestep models with calibrated per-activity costs (SANA-FE), architecture-specific and identical to one chip (Compass, the Lava and Brian2Loihi models of Loihi), or interconnect models attached to a neuron simulator (PyCARL). None states refinement between its levels as a checked equation, and none carries energy as an interval with its sources.
2. **Published determinism guarantees across partitions are rare.** Parallel architecture simulators mostly relax synchronisation for speed (Graphite, SlackSim, ZSim, Sniper) or quantise interaction (TLM, gem5's quanta); SST orders events by an intrinsic key but does not publish a guarantee; the guarantees that exist are for cycle-exact FPGA simulation (FireSim, Golden Gate) and, in this infrastructure, for `snn`.
3. **Energy figures rarely carry uncertainty.** The neuromorphic estimators report point errors against one chip (SANA-FE's 12% and 25% on Loihi, and less than 10% mean error in its earlier version) without intervals on their coefficients; Wattch's 10% is against layout-level tools, not silicon.
4. **The cycle-accurate models of neuromorphic chips are closed or copyleft.** Compass was not released; SANA-FE and Noxim are copyleft; the permissive models (Lava's, RANC, NeMo, Brian2Loihi) are of one architecture each.
5. **Analogue and mixed-signal cores have no event-level simulator with a stated error model**, except SST's `golem`; in-memory estimators (NeuroSim, SpikeSim) are analytic over a dataflow, so a run of an analogue core can be compared with a reference only statistically.
6. **Asynchronous machines lack a compositional timing semantics usable by a simulator.** The traced-category theory of circuits is for synchronous circuits with delays; delay-insensitive circuits have diagrammatic reasoning (Ghica 2013) but no simulator built on it, and the asynchronous mesh of TrueNorth or Loihi is simulated by ad hoc latency models.

### References

**Formalisms**

- [V] Abadi, M., Lamport, L. (1991). The existence of refinement mappings. *Theoretical Computer Science* 82(2), 253–284. DOI: 10.1016/0304-3975(91)90224-P
- [V] Benveniste, A., Berry, G. (1991). The synchronous approach to reactive and real-time systems. *Proceedings of the IEEE* 79(9), 1270–1282. DOI: 10.1109/5.97297
- [V] Benveniste, A., Caspi, P., Edwards, S. A., Halbwachs, N., Le Guernic, P., de Simone, R. (2003). The synchronous languages 12 years later. *Proceedings of the IEEE* 91(1), 64–83. DOI: 10.1109/JPROC.2002.805826
- [V] Berry, G., Gonthier, G. (1992). The Esterel synchronous programming language: design, semantics, implementation. *Science of Computer Programming* 19(2), 87–152. DOI: 10.1016/0167-6423(92)90005-V
- [V] Chow, A. C., Zeigler, B. P. (1994). Parallel DEVS: a parallel, hierarchical, modular modeling formalism. *Proceedings of the Winter Simulation Conference*, 716–722. DOI: 10.1109/WSC.1994.717419
- [V] Eker, J., Janneck, J. W., Lee, E. A., Liu, J., Liu, X., Ludvig, J., Neuendorffer, S., Sachs, S., et al. (2003). Taming heterogeneity: the Ptolemy approach. *Proceedings of the IEEE* 91(1), 127–144. DOI: 10.1109/JPROC.2002.805829
- [V] Ghica, D. R. (2013). Diagrammatic reasoning for delay-insensitive asynchronous circuits. *Lecture Notes in Computer Science*, 52–68. DOI: 10.1007/978-3-642-38164-5_5
- [V] Ghica, D. R., Jung, A. (2016). Categorical semantics of digital circuits. *Formal Methods in Computer-Aided Design (FMCAD)*, 41–48. DOI: 10.1109/FMCAD.2016.7886659
- [V] Ghica, D. R., Jung, A., Lopez, A. (2017). Diagrammatic semantics for digital circuits. *Computer Science Logic (CSL 2017)*, LIPIcs 82, paper 24. DOI: 10.4230/LIPIcs.CSL.2017.24; arXiv: 1703.10247
- [V] Ghica, D. R., Kaye, G., Sprunger, D. (2026). A complete theory of sequential digital circuits: denotational, operational and algebraic semantics. *Logical Methods in Computer Science* 22(2), 34:1–34:67. DOI: 10.46298/lmcs-22(2:34)2026 (arXiv: 2201.10456)
- [V] Haghverdi, E., Scott, P. (2010). Towards a typed geometry of interaction. *Mathematical Structures in Computer Science* 20(3), 473–521. DOI: 10.1017/S096012951000006X
- [V] Halbwachs, N., Caspi, P., Raymond, P., Pilaud, D. (1991). The synchronous data flow programming language LUSTRE. *Proceedings of the IEEE* 79(9), 1305–1320. DOI: 10.1109/5.97300
- [V] Joyal, A., Street, R., Verity, D. (1996). Traced monoidal categories. *Mathematical Proceedings of the Cambridge Philosophical Society* 119(3), 447–468. DOI: 10.1017/S0305004100074338
- [M] Kahn, G. (1974). The semantics of a simple language for parallel programming. *Information Processing 74 (IFIP Congress)*, 471–475. No DOI.
- [V] Lee, E. A., Messerschmitt, D. G. (1987). Synchronous data flow. *Proceedings of the IEEE* 75(9), 1235–1245. DOI: 10.1109/PROC.1987.13876
- [V] Lee, E. A., Parks, T. M. (1995). Dataflow process networks. *Proceedings of the IEEE* 83(5), 773–801. DOI: 10.1109/5.381846
- [V] Lee, E. A., Sangiovanni-Vincentelli, A. (1998). A framework for comparing models of computation. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems* 17(12), 1217–1229. DOI: 10.1109/43.736561
- [V] Lee, E. A., Zheng, H. (2005). Operational semantics of hybrid systems. *Lecture Notes in Computer Science*, 25–53. DOI: 10.1007/978-3-540-31954-2_2
- [V] Lynch, N., Vaandrager, F. (1995). Forward and backward simulations. *Information and Computation* 121(2), 214–233. DOI: 10.1006/inco.1995.1134
- [V] Magyar, A., Biancolin, D., Koenig, J., Seshia, S., Bachrach, J., Asanović, K. (2019). Golden Gate: bridging the resource-efficiency gap between ASICs and FPGA prototypes. *IEEE/ACM International Conference on Computer-Aided Design (ICCAD)*. DOI: 10.1109/ICCAD45719.2019.8942087
- [V] Vijayaraghavan, M., Arvind (2009). Bounded dataflow networks and latency-insensitive circuits. *7th IEEE/ACM International Conference on Formal Methods and Models for Co-Design (MEMOCODE)*, 171–180. DOI: 10.1109/MEMCOD.2009.5185393
- [V] Zeigler, B. P. (1990). DEVS formalism and DEVS-Scheme. In *Object-Oriented Simulation with Hierarchical, Modular Models*, Academic Press, 41–67. DOI: 10.1016/B978-0-12-778452-6.50007-8
- [V] Zeigler, B. P., Muzy, A., Kofman, E. (2019). *Theory of Modeling and Simulation*, 3rd edition. Academic Press. Record attested by Crossref's chapter records, e.g. DOI: 10.1016/B978-0-12-813370-5.00010-9
- [M] Zeigler, B. P., Praehofer, H., Kim, T. G. (2000). *Theory of Modeling and Simulation*, 2nd edition. Academic Press. (The edition the design cites.)

**Parallel discrete-event simulation**

- [V] Barnes, P. D., Carothers, C. D., Jefferson, D. R., LaPre, J. M. (2013). Warp speed: executing Time Warp on 1,966,080 cores. *ACM SIGSIM Conference on Principles of Advanced Discrete Simulation (PADS)*, 327–336. DOI: 10.1145/2486092.2486134
- [V] Boukerche, A., Das, S. K. (1997). Dynamic load balancing strategies for conservative parallel simulations. *11th Workshop on Parallel and Distributed Simulation*, 20–28. DOI: 10.1145/268826.268897
- [V] Brown, R. (1988). Calendar queues: a fast O(1) priority queue implementation for the simulation event set problem. *Communications of the ACM* 31(10), 1220–1227. DOI: 10.1145/63039.63045
- [M] Bryant, R. E. (1977). *Simulation of Packet Communication Architecture Computer Systems*. MIT Laboratory for Computer Science, technical report MIT/LCS/TR-188. No DOI.
- [V] Carothers, C. D., Perumalla, K. S., Fujimoto, R. M. (1999). Efficient optimistic parallel simulations using reverse computation. *ACM Transactions on Modeling and Computer Simulation* 9(3), 224–253. DOI: 10.1145/347823.347828
- [V] Chandy, K. M., Misra, J. (1979). Distributed simulation: a case study in design and verification of distributed programs. *IEEE Transactions on Software Engineering* SE-5(5), 440–452. DOI: 10.1109/TSE.1979.230182
- [V] Chandy, K. M., Misra, J. (1981). Asynchronous distributed simulation via a sequence of parallel computations. *Communications of the ACM* 24(4), 198–206. DOI: 10.1145/358598.358613
- [V] Fujimoto, R. M. (1990). Parallel discrete event simulation. *Communications of the ACM* 33(10), 30–53. DOI: 10.1145/84537.84545
- [M] Fujimoto, R. M. (2000). *Parallel and Distributed Simulation Systems*. Wiley. No DOI found.
- [V] Jafer, S., Liu, Q., Wainer, G. (2013). Synchronization methods in parallel and distributed discrete-event simulation. *Simulation Modelling Practice and Theory* 30, 54–73. DOI: 10.1016/j.simpat.2012.08.003
- [V] Jefferson, D. R. (1985). Virtual time. *ACM Transactions on Programming Languages and Systems* 7(3), 404–425. DOI: 10.1145/3916.3988
- [V] Jha, V., Bagrodia, R. (2000). Simultaneous events and lookahead in simulation protocols. *ACM Transactions on Modeling and Computer Simulation* 10(3), 241–267. DOI: 10.1145/361026.361032
- [V] Karypis, G., Kumar, V. (1998). A fast and high quality multilevel scheme for partitioning irregular graphs. *SIAM Journal on Scientific Computing* 20(1), 359–392. DOI: 10.1137/S1064827595287997
- [V] Lubachevsky, B. D. (1989). Efficient distributed event-driven simulations of multiple-loop networks. *Communications of the ACM* 32(1), 111–123. DOI: 10.1145/63238.63247
- [V] Mattern, F. (1993). Efficient algorithms for distributed snapshots and global virtual time approximation. *Journal of Parallel and Distributed Computing* 18(4), 423–434. DOI: 10.1006/jpdc.1993.1075
- [V] Misra, J. (1986). Distributed discrete-event simulation. *ACM Computing Surveys* 18(1), 39–65. DOI: 10.1145/6462.6485
- [V] Mubarak, M., Carothers, C. D., Ross, R. B., Carns, P. (2017). Enabling parallel simulation of large-scale HPC network systems. *IEEE Transactions on Parallel and Distributed Systems* 28(1), 87–100. DOI: 10.1109/TPDS.2016.2543725
- [V] Nicol, D. M. (1992). Conservative parallel simulation of priority class queuing networks. *IEEE Transactions on Parallel and Distributed Systems* 3(3), 294–303. DOI: 10.1109/71.139203
- [V] Nicol, D. M. (1993). The cost of conservative synchronization in parallel discrete event simulations. *Journal of the ACM* 40(2), 304–333. DOI: 10.1145/151261.151266
- [V] Nicol, D. M. (1996). Principles of conservative parallel simulation. *Proceedings of the 28th Winter Simulation Conference*, 128–135. DOI: 10.1145/256562.256591
- [V] Rönngren, R., Liljenstam, M. (1999). On event ordering in parallel discrete event simulation. *13th Workshop on Parallel and Distributed Simulation (PADS 99)*, 38–45. DOI: 10.1109/PADS.1999.766159
- [V] Tang, W. T., Goh, R. S. M., Thng, I. L.-J. (2005). Ladder queue: an O(1) priority queue structure for large-scale discrete event simulation. *ACM Transactions on Modeling and Computer Simulation* 15(3), 175–204. DOI: 10.1145/1103323.1103324

**Architecture simulators**

- [V] Agarwal, N., Krishna, T., Peh, L.-S., Jha, N. K. (2009). GARNET: a detailed on-chip network model inside a full-system simulator. *IEEE ISPASS*, 33–42. DOI: 10.1109/ISPASS.2009.4919636
- [V] Beamer, S., Donofrio, D. (2020). Efficiently exploiting low activity factors to accelerate RTL simulation. *57th ACM/IEEE Design Automation Conference (DAC)*, 1–6. DOI: 10.1109/DAC18072.2020.9218632
- [V] Binkert, N., Beckmann, B., Black, G., Reinhardt, S. K., Saidi, A., Basu, A., Hestness, J., Hower, D. R., et al. (2011). The gem5 simulator. *ACM SIGARCH Computer Architecture News* 39(2), 1–7. DOI: 10.1145/2024716.2024718
- [V] Brooks, D., Tiwari, V., Martonosi, M. (2000). Wattch: a framework for architectural-level power analysis and optimizations. *27th International Symposium on Computer Architecture (ISCA)*, 83–94. DOI: 10.1145/339647.339657
- [V] Cai, L., Gajski, D. (2003). Transaction level modeling: an overview. *1st IEEE/ACM/IFIP International Conference on Hardware/Software Codesign and System Synthesis (CODES+ISSS)*, 19–24. DOI: 10.1145/944645.944651
- [V] Carlson, T. E., Heirman, W., Eeckhout, L. (2011). Sniper: exploring the level of abstraction for scalable and accurate parallel multi-core simulation. *SC '11*, 1–12. DOI: 10.1145/2063384.2063454
- [V] Catania, V., Mineo, A., Monteleone, S., Palesi, M., Patti, D. (2015). Noxim: an open, extensible and cycle-accurate network on chip simulator. *IEEE ASAP 2015*. DOI: 10.1109/ASAP.2015.7245728
- [V] Chen, J., Annavaram, M., Dubois, M. (2009). SlackSim: a platform for parallel simulations of CMPs on CMPs. *ACM SIGARCH Computer Architecture News* 37(2), 20–29. DOI: 10.1145/1577129.1577134
- [V] Cubero-Cascante, J., Zurstraßen, N., Nöller, J., Leupers, R., Joseph, J. M. (2023). parti-gem5: gem5's timing mode parallelised. *Lecture Notes in Computer Science*, 177–192. DOI: 10.1007/978-3-031-46077-7_12
- [V] Fu, Y., Wentzlaff, D. (2014). PriME: a parallel and distributed simulator for thousand-core chips. *IEEE ISPASS*, 116–125. DOI: 10.1109/ISPASS.2014.6844467
- [V] Hsieh, M., Meng, J., Levenhagen, M., Pedretti, K., Coskun, A., Rodrigues, A. (2012). SST + gem5 = a scalable simulation infrastructure for high performance computing. *5th International Conference on Simulation Tools and Techniques (SIMUTools)*. DOI: 10.4108/icst.simutools.2012.247745
- [V] IEEE (2012). *IEEE Standard for Standard SystemC Language Reference Manual*, IEEE Std 1666-2011. DOI: 10.1109/IEEESTD.2012.6134619
- [V] Jiang, N., Balfour, J., Becker, D. U., Towles, B., Dally, W. J., Michelogiannakis, G., Kim, J. (2013). A detailed and flexible cycle-accurate network-on-chip simulator. *IEEE ISPASS*. DOI: 10.1109/ISPASS.2013.6557149
- [V] Karandikar, S., Mao, H., Kim, D., Biancolin, D., Amid, A., Lee, D., Pemberton, N., Amaro, E., et al. (2018). FireSim: FPGA-accelerated cycle-exact scale-out system simulation in the public cloud. *45th International Symposium on Computer Architecture (ISCA)*. DOI: 10.1109/ISCA.2018.00014
- [V] Kim, Y., Yang, W., Mutlu, O. (2016). Ramulator: a fast and extensible DRAM simulator. *IEEE Computer Architecture Letters* 15(1), 45–49. DOI: 10.1109/LCA.2015.2414456
- [V] Li, S., Yang, Z., Reddy, D., Srivastava, A., Jacob, B. (2020). DRAMsim3: a cycle-accurate, thermal-capable DRAM simulator. *IEEE Computer Architecture Letters* 19(2), 106–109. DOI: 10.1109/LCA.2020.2973991
- [V] Martin, M. M. K., Sorin, D. J., Beckmann, B. M., Marty, M. R., Xu, M., Alameldeen, A. R., Moore, K. E., Hill, M. D., et al. (2005). Multifacet's general execution-driven multiprocessor simulator (GEMS) toolset. *ACM SIGARCH Computer Architecture News* 33(4), 92–99. DOI: 10.1145/1105734.1105747
- [V] Miller, J. E., Kasture, H., Kurian, G., Gruenwald, C., Beckmann, N., Celio, C., Eastep, J., Agarwal, A. (2010). Graphite: a distributed parallel simulator for multicores. *16th International Symposium on High-Performance Computer Architecture (HPCA)*. DOI: 10.1109/HPCA.2010.5416635
- [V] Mohammad, A., Darbaz, U., Dozsa, G., Diestelhorst, S., Kim, D., Kim, N. S. (2017). dist-gem5: distributed simulation of computer clusters. *IEEE ISPASS*. DOI: 10.1109/ISPASS.2017.7975287
- [V] Pellauer, M., Adler, M., Kinsy, M., Parashar, A., Emer, J. (2011). HAsim: FPGA-based high-detail multicore simulation using time-division multiplexing. *17th International Symposium on High Performance Computer Architecture (HPCA)*. DOI: 10.1109/HPCA.2011.5749747
- [V] Ren, P., Lis, M., Cho, M. H., Shim, K. S., Fletcher, C. W., Khan, O., Zheng, N., Devadas, S. (2012). HORNET: a cycle-level multicore simulator. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. DOI: 10.1109/TCAD.2012.2184760
- [V] Rodrigues, A. F., Hemmert, K. S., Barrett, B. W., Kersey, C., Oldfield, R., Weston, M., Risen, R., Cook, J., et al. (2011). The structural simulation toolkit. *ACM SIGMETRICS Performance Evaluation Review* 38(4), 37–42. DOI: 10.1145/1964218.1964225
- [V] Rodrigues, A., Bergman, K., Bunde, D., Cooper-Balis, E., Ferreira, K., Hemmert, K. S., et al. (2012). Improvements to the structural simulation toolkit. *5th International Conference on Simulation Tools and Techniques (SIMUTools)*. DOI: 10.4108/icst.simutools.2012.247848
- [V] Rosenfeld, P., Cooper-Balis, E., Jacob, B. (2011). DRAMSim2: a cycle accurate memory system simulator. *IEEE Computer Architecture Letters* 10(1), 16–19. DOI: 10.1109/L-CA.2011.4
- [V] Sanchez, D., Kozyrakis, C. (2013). ZSim: fast and accurate microarchitectural simulation of thousand-core systems. *40th International Symposium on Computer Architecture (ISCA)*, 475–486. DOI: 10.1145/2485922.2485963
- [V] Schumacher, C., Leupers, R., Petras, D., Hoffmann, A. (2010). parSC: synchronous parallel SystemC simulation on multi-core host architectures. *CODES+ISSS*, 241–246. DOI: 10.1145/1878961.1879005
- [V] Sherwood, T., Perelman, E., Hamerly, G., Calder, B. (2002). Automatically characterizing large scale program behavior. *ASPLOS X*. DOI: 10.1145/605397.605403
- [V] Tan, Z., Waterman, A., Avizienis, R., Lee, Y., Cook, H., Patterson, D., Asanović, K. (2010). RAMP Gold: an FPGA-based architecture simulator for multiprocessors. *47th Design Automation Conference*, 463–468. DOI: 10.1145/1837274.1837390
- [V] Wang, D., Jerger, N. E., Steffan, J. G. (2011). DART: a programmable architecture for NoC simulation on FPGAs. *5th ACM/IEEE International Symposium on Networks-on-Chip*, 145–152. DOI: 10.1145/1999946.1999970
- [V] Wang, H., Beamer, S. (2023). RepCut: superlinear parallel RTL simulation with replication-aided partitioning. *ASPLOS '23*. DOI: 10.1145/3582016.3582034
- [V] Wang, J., Beu, J., Bheda, R., Conte, T., Dong, Z., Kersey, C., Rasquinha, M., Riley, G., et al. (2014). Manifold: a parallel simulation framework for multicore systems. *IEEE ISPASS*. DOI: 10.1109/ISPASS.2014.6844466
- [V] Weinstock, J. H., Schumacher, C., Leupers, R., Ascheid, G., Tosoratto, L. (2014). Time-decoupled parallel SystemC simulation. *Design, Automation and Test in Europe (DATE)*, 1–4. DOI: 10.7873/DATE.2014.204
- [V] Weinstock, J. H., Leupers, R., Ascheid, G., Petras, D., Hoffmann, A. (2016). SystemC-Link: parallel SystemC simulation using time-decoupled segments. *Design, Automation and Test in Europe (DATE)*. DOI: 10.3850/9783981537079_0114
- [V] Wunderlich, R. E., Wenisch, T. F., Falsafi, B., Hoe, J. C. (2003). SMARTS: accelerating microarchitecture simulation via rigorous statistical sampling. *30th International Symposium on Computer Architecture (ISCA)*, 84–97. DOI: 10.1145/859618.859629
- [V] Zurstraßen, N., Cubero-Cascante, J., Joseph, J. M., Yichao, L., Xinghua, X., Leupers, R. (2023). par-gem5: parallelizing gem5's atomic mode. *Design, Automation and Test in Europe (DATE)*. DOI: 10.23919/DATE56975.2023.10137178

**Neuromorphic hardware and its simulators**

- [V] Akopyan, F., Sawada, J., Cassidy, A., Alvarez-Icaza, R., Arthur, J., Merolla, P., Imam, N., Nakamura, Y., et al. (2015). TrueNorth: design and tool flow of a 65 mW 1 million neuron programmable neurosynaptic chip. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. DOI: 10.1109/TCAD.2015.2474396
- [V] Balaji, A., Adiraju, P., Kashyap, H. J., Das, A., Krichmar, J. L., Dutt, N. D., Catthoor, F. (2020). PyCARL: a PyNN interface for hardware-software co-simulation of spiking neural network. *International Joint Conference on Neural Networks (IJCNN)*. DOI: 10.1109/IJCNN48605.2020.9207142
- [V] Balaji, A., Song, S., Titirsha, T., Das, A., Krichmar, J., Dutt, N., Shackleford, J., Kandasamy, N., et al. (2021). NeuroXplorer 1.0: an extensible framework for architectural exploration with spiking neural networks. *International Conference on Neuromorphic Systems (ICONS 2021)*. DOI: 10.1145/3477145.3477156
- [V] Boyle, J., Plagge, M., Cardwell, S. G., Chance, F. S., Gerstlauer, A. (2023). Performance and energy simulation of spiking neuromorphic architectures for fast exploration. *International Conference on Neuromorphic Systems (ICONS 2023)*, 1–4. DOI: 10.1145/3589737.3605970
- [V] Boyle, J., Plagge, M., Cardwell, S. G., Chance, F. S., Gerstlauer, A. (2025). SANA-FE: simulating advanced neuromorphic architectures for fast exploration. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. DOI: 10.1109/TCAD.2025.3537971
- [V] Chen, P.-Y., Peng, X., Yu, S. (2018). NeuroSim: a circuit-level macro model for benchmarking neuro-inspired architectures in online learning. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. DOI: 10.1109/TCAD.2018.2789723
- [V] Davies, M., Srinivasa, N., Lin, T.-H., Chinya, G., Cao, Y., Choday, S. H., Dimou, G., Joshi, P., et al. (2018). Loihi: a neuromorphic manycore processor with on-chip learning. *IEEE Micro* 38(1), 82–99. DOI: 10.1109/MM.2018.112130359
- [V] Furber, S. B., Galluppi, F., Temple, S., Plana, L. A. (2014). The SpiNNaker project. *Proceedings of the IEEE* 102(5), 652–665. DOI: 10.1109/JPROC.2014.2304638
- [V] Hill, A. J., Donaldson, J. W., Rothganger, F. H., Vineyard, C. M., Follett, D. R., Follett, P. L., Smith, M. R., Verzi, S. J., et al. (2017). A spike-timing neuromorphic architecture. *IEEE International Conference on Rebooting Computing (ICRC)*, 1–8. DOI: 10.1109/ICRC.2017.8123631
- [V] Mack, J., Purdy, R., Rockowitz, K., Inouye, M., Richter, E., Valancius, S., Kumbhare, N., Hassan, M. S., et al. (2021). RANC: reconfigurable architecture for neuromorphic computing. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. DOI: 10.1109/TCAD.2020.3038151
- [V] Merolla, P. A., Arthur, J. V., Alvarez-Icaza, R., Cassidy, A. S., Sawada, J., Akopyan, F., Jackson, B. L., Imam, N., et al. (2014). A million spiking-neuron integrated circuit with a scalable communication network and interface. *Science* 345(6197), 668–673. DOI: 10.1126/science.1254642
- [V] Michaelis, C., Lehr, A. B., Oed, W., Tetzlaff, C. (2022). Brian2Loihi: an emulator for the neuromorphic chip Loihi using the spiking neural network simulator Brian. *Frontiers in Neuroinformatics* 16. DOI: 10.3389/fninf.2022.1015624
- [V] Moitra, A., Bhattacharjee, A., Kuang, R., Krishnan, G., Cao, Y., Panda, P. (2023). SpikeSim: an end-to-end compute-in-memory hardware evaluation tool for benchmarking spiking neural networks. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. DOI: 10.1109/TCAD.2023.3274918
- [V] Navaridas, J., Luján, M., Miguel-Alonso, J., Plana, L. A., Furber, S. (2009). Understanding the interconnection network of SpiNNaker. *23rd International Conference on Supercomputing (ICS)*, 286–295. DOI: 10.1145/1542275.1542317
- [V] Navaridas, J., Luján, M., Plana, L. A., Temple, S., Furber, S. B. (2015). SpiNNaker: enhanced multicast routing. *Parallel Computing* 45, 49–66. DOI: 10.1016/j.parco.2015.01.002
- [V] Plagge, M., Carothers, C. D., Gonsiorowski, E. (2016). NeMo: a massively parallel discrete-event simulation model for neuromorphic architectures. *ACM SIGSIM Conference on Principles of Advanced Discrete Simulation*, 233–244. DOI: 10.1145/2901378.2901392
- [V] Plagge, M., Carothers, C. D., Gonsiorowski, E., McGlohon, N. (2018). NeMo: a massively parallel discrete-event simulation model for neuromorphic architectures. *ACM Transactions on Modeling and Computer Simulation* 28(4), 1–25. DOI: 10.1145/3186317
- [V] Preissl, R., Wong, T. M., Datta, P., Flickner, M., Singh, R., Esser, S. K., Risk, W. P., Simon, H. D., et al. (2012). Compass: a scalable simulator for an architecture for cognitive computing. *SC '12*. DOI: 10.1109/SC.2012.34
- [V] Rhodes, O., Bogdan, P. A., Brenninkmeijer, C., Davidson, S., Fellows, D., Gait, A., Lester, D. R., Mikaitis, M., et al. (2018). sPyNNaker: a software package for running PyNN simulations on SpiNNaker. *Frontiers in Neuroscience* 12. DOI: 10.3389/fnins.2018.00816
- [V] Yin, R., Moitra, A., Bhattacharjee, A., Kim, Y., Panda, P. (2023). SATA: sparsity-aware training accelerator for spiking neural networks. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. DOI: 10.1109/TCAD.2022.3213211

**Interconnection networks and queues**

- [V] Agarwal, A. (1991). Limits on interconnection network performance. *IEEE Transactions on Parallel and Distributed Systems* 2(4), 398–412. DOI: 10.1109/71.97897
- [M] Baccelli, F., Cohen, G., Olsder, G. J., Quadrat, J.-P. (1992). *Synchronization and Linearity: An Algebra for Discrete Event Systems*. Wiley. No DOI.
- [V] Dally, W. J. (1990). Performance analysis of k-ary n-cube interconnection networks. *IEEE Transactions on Computers* 39(6), 775–785. DOI: 10.1109/12.53599
- [V] Dally, W. J. (1992). Virtual-channel flow control. *IEEE Transactions on Parallel and Distributed Systems* 3(2), 194–205. DOI: 10.1109/71.127260
- [V] Dally, W. J., Seitz, C. L. (1987). Deadlock-free message routing in multiprocessor interconnection networks. *IEEE Transactions on Computers* C-36(5), 547–553. DOI: 10.1109/TC.1987.1676939
- [S] Dally, W. J., Towles, B. (2004). *Principles and Practices of Interconnection Networks*. Morgan Kaufmann. No DOI found; known from catalogue records.
- [V] Duato, J. (1993). A new theory of deadlock-free adaptive routing in wormhole networks. *IEEE Transactions on Parallel and Distributed Systems* 4(12), 1320–1331. DOI: 10.1109/71.250114
- [V] Duato, J., Yalamanchili, S., Ni, L. (2003). *Interconnection Networks: An Engineering Approach*, revised printing. Morgan Kaufmann. Record attested by Crossref's front-matter record, DOI: 10.1016/B978-155860852-8/50001-8
- [V] Glass, C. J., Ni, L. M. (1994). The turn model for adaptive routing. *Journal of the ACM* 41(5), 874–902. DOI: 10.1145/185675.185682
- [V] Jackson, J. R. (1963). Jobshop-like queueing systems. *Management Science* 10(1), 131–142. DOI: 10.1287/mnsc.10.1.131
- [V] Karol, M., Hluchyj, M., Morgan, S. (1987). Input versus output queueing on a space-division packet switch. *IEEE Transactions on Communications* 35(12), 1347–1356. DOI: 10.1109/TCOM.1987.1096719
- [S] Kleinrock, L. (1975). *Queueing Systems, Volume 1: Theory*. Wiley. Known from reviews (e.g. DOI: 10.1137/1018095).
- [V] Lin, X., McKinley, P. K., Ni, L. M. (1994). Deadlock-free multicast wormhole routing in 2-D mesh multicomputers. *IEEE Transactions on Parallel and Distributed Systems* 5(8), 793–804. DOI: 10.1109/71.298203
- [V] Little, J. D. C. (1961). A proof for the queuing formula: L = λW. *Operations Research* 9(3), 383–387. DOI: 10.1287/opre.9.3.383
- [V] Peh, L.-S., Dally, W. J. (2001). A delay model and speculative architecture for pipelined routers. *7th International Symposium on High-Performance Computer Architecture (HPCA)*, 255–266. DOI: 10.1109/HPCA.2001.903268

**Software (repository and licence file read in this session)**

- [V] Accellera. SystemC reference implementation. https://github.com/accellera-official/systemc — Apache-2.0.
- [V] Brian2Loihi. https://github.com/sagacitysite/brian2_loihi — MIT.
- [V] BookSim 2. https://github.com/booksim/booksim2 — BSD two-clause.
- [V] Cadmium 2. https://github.com/SimulationEverywhere/cadmium_v2 — MIT; header-only C++17.
- [V] CARLsim6. https://github.com/UCI-CARL/CARLsim6 — MIT.
- [V] CODES. https://github.com/codes-org/codes — Argonne licence.
- [V] DRAMsim3. https://github.com/umd-memsys/DRAMsim3 — MIT.
- [V] FireSim. https://github.com/firesim/firesim — BSD three-clause.
- [V] gem5. https://github.com/gem5/gem5 — BSD three-clause.
- [V] Graphite. https://github.com/mit-carbon/Graphite — MIT.
- [V] Lava. https://github.com/lava-nc/lava — BSD three-clause (core, process library, utilities, tutorials); LGPL-2.1 or later (compiler, runtime).
- [V] NeMo. https://github.com/markplagge/NeMo — MIT.
- [V] Noxim. https://github.com/davidepatti/noxim — GPL-2.0.
- [V] Ramulator. https://github.com/CMU-SAFARI/ramulator — MIT-style licence text (the paper's abstract says BSD).
- [V] Ramulator 2. https://github.com/CMU-SAFARI/ramulator2 — MIT.
- [V] RANC. https://github.com/UA-RCL/RANC — MIT.
- [V] ROSS. https://github.com/ROSS-org/ROSS — BSD-style (Rensselaer).
- [V] SANA-FE. https://github.com/SLAM-Lab/sana-fe — GPL-3.0.
- [V] Sniper. https://github.com/snipersim/snipersim — MIT.
- [V] SpikeSim. https://github.com/Intelligent-Computing-Lab-Yale/SpikeSim — MIT.
- [V] SST core. https://github.com/sstsimulator/sst-core — BSD three-clause.
- [V] SST elements (including `merlin`, `ember`, `gensa`, `golem`). https://github.com/sstsimulator/sst-elements — BSD three-clause.
- [V] Verilator. https://github.com/verilator/verilator — LGPL-3.0.
- [V] ZSim. https://github.com/s5z/zsim — GPL-2.0.


## Part 3. Energy, Power and Area

This part surveys how the energy, power and area of digital hardware are estimated at the level of architecture, before a circuit is laid out, and what published figures such an estimate can start from. It reads the methods and tools of the field (Accelergy and Timeloop, McPAT, CACTI, ORION, DSENT, Wattch, power from switching activity), the reference energies of primitive operations and how they are carried between technology nodes, static power and its management, heat, embodied energy, and the energy models proposed for spiking networks. It reads each of them for what the design `development/ideas/2026-12-06-neuromorphic-machines/design.md` asks of its energy account: a measure $E_c(\rho) = \langle c, n(\rho)\rangle$ over the counted events, residences and transitions of a run (design §8.1), linear in its costs and summing over every partition of the run (P3), with exact bounds from intervals on the costs (P4), every coefficient carrying its grade (design §2.7) and its source (design §8.4). It ends with four sections the design needs: what its energy account should be, a first table of reference coefficients for a generic machine at 45 nm and at 28 nm, and what is missing in the infrastructure and in the field.

### 3.1 Method, Markers and Scope

**Markers.** Every bibliographic record in the list at the end carries one marker:

- [V]: verified this session against a primary record (Crossref, the DOI resolver, the publisher, arXiv, or a repository with its licence);
- [S]: known only from a secondary source, which is named;
- [M]: from memory, with no verified identifier.

After each claim a code says how it was obtained: {txt} the full text was read this session, {abs} only the abstract or the title, {mem} memory. [V] attests the record, not every figure. A figure enters a table only with {txt} or {abs}; a figure marked {mem} is context, to be checked before use.

**Grades.** The design grades every coefficient (design §2.7): A, measured or synthesised by us; B, a published model or measurement of another's circuit; C, scaled, assumed or proposed by a model. Nothing in this part is of grade A. A figure read from a paper about the circuit it measures is of grade B for that circuit and of grade C as soon as it is carried to another node, voltage or design.

**Scope.** The part concerns digital CMOS at the level of architecture: memories, arithmetic, wires, links, clocks, power states and the counts that drive them. Analogue and mixed-signal neuromorphic circuits, emerging memories and photonics are left to the other parts. The machines themselves (ODIN, Loihi, SpiNNaker 2, TrueNorth and their successors) are described in Part 1; this part reads only their published energy models. Area is treated where a tool or a machine gives it, briefly, as the design does (design §8.8).

*Rationale.* An energy estimate at the level of architecture is useful only as far as each of its coefficients can be traced to a node, a voltage, a temperature and a source, and as far as its error against silicon is known. The part therefore reports, with every figure, the conditions under which it holds, and with every tool, the error its authors or later readers found.

### 3.2 The Energy of a Run as a Sum over Counted Actions

**The concept.** At the level of architecture a run is reduced to counts of actions (a read of a memory of a given size, an addition of a given width, a hop on a network, a clock edge in a domain), each multiplied by an energy per action, together with static power multiplied by the time spent in each power state and an energy for each transition between states. The decomposition is old. Wattch attached capacitance-based energy models, parameterised by the size of each structure, to the activity counted by a cycle-level simulator of a processor, with several styles of conditional clocking {mem} (Brooks, Tiwari and Martonosi 2000). Najm's survey distinguished probabilistic estimates of switching activity, propagated through a circuit, from statistical estimates obtained by simulating it {mem} (Najm 1994). What has changed since is the explicitness of the decomposition and the provenance of its coefficients.

**Accelergy.** Wu, Emer and Sze (2019) made the decomposition a methodology {txt}:

- an architecture is described as *compound components* built from *primitive components*, each primitive with an *energy reference table* (ERT) listing its actions and their energies;
- action counts come from a performance model, and energy is their inner product with the ERTs;
- primitive energies come from *estimation plug-ins*, among them CACTI for memories, Aladdin's table of 40 nm primitives and plain tables, all specified in YAML;
- actions can depend on their data: the paper's action types include reads of random and of repeated data (`_rand`, `_repeat`), writes of constant data (`write_cst_data`) and multiplications gated by a zero operand (`zero_gated_MAC`).

Its Figure 2 shows why the last point matters. On a register file built from flip-flops, the energies of its actions, normalised to its idle energy, range from 1.0 (idle) through 1.8, 2.1 and 2.4 to 4.7, and two reads that differ only in the pattern of their data differ by about a factor of two {txt}. Validated against a post-layout simulation of Eyeriss running AlexNet with 16-bit data, Accelergy's total energy was within 5% and its breakdown among components within 8%, with a library of primitive energies itself obtained by post-layout simulation of small modules {txt}.

**Timeloop.** Timeloop counts, for a mapping of a loop nest onto a hierarchy of storage and compute, the accesses at each level of the hierarchy; with Accelergy it gives the energy of a mapping {mem} (Parashar et al. 2019). The pair is the field's reference for accelerators of dense tensors; it has no notion of an event that arrives at a time it does not choose, which is what a spiking machine processes.

**The design's measure is this decomposition.** The design's $E_c(\rho) = \sum_{\text{events}} c(\mathrm{act}, \mathrm{args}) + \sum_k \sum_\sigma P_c(k, \sigma)\, \tau_k^\sigma + \sum_{\text{transitions}} c(\mathrm{transition})$ (design §8.1) is Accelergy's inner product of action counts with an energy reference table, completed by static power over residence and by transitions, which Accelergy leaves to its plug-ins. The design's `args` are Accelergy's data-dependent action types made general. The design's addition is the account's algebra: the sum is a linear functional of a count vector $n(\rho)$, so that every partition of the run (by unit, by layer, by window, by neuron population) sums to the whole (P3), and intervals on the costs give exact bounds $[\langle c^-, n\rangle, \langle c^+, n\rangle]$ for non-negative counts (P4). Neither property is stated by any of the tools read here, though both hold of Accelergy's arithmetic.

*Remark.* The decomposition is exact only when the energy of an action does not depend on what is outside the action's arguments. Three dependences break it at the level of architecture: the data an action carries (the bits that toggle), the operating point at which it is performed (voltage, frequency, body bias, temperature), and the state of neighbouring circuits (a wire's coupling to its neighbours, a shared clock that is or is not gated). §3.13 shows how the first two can be brought inside the arguments and the strata of the account without losing linearity, and where the third must be declared.

### 3.3 Analytic Models of Memories, Cores and Networks

The tools of this section compute the energies of primitives from the geometry of a circuit and the parameters of a technology. They are what the design calls analytic sources, ranked below measured and synthesised ones (design §8.4).

**CACTI.** CACTI began as a model of the access and cycle time of caches (Wilton and Jouppi 1996) {mem}. Later versions added power and area, non-uniform cache organisations and the choice among kinds of wire (CACTI 6.0; Muralimanohar, Balasubramonian and Jouppi 2007) {abs}, main memory and a comprehensive model of the memory hierarchy (Thoziyoor et al. 2008) {mem}, off-chip interfaces (CACTI-IO; Jouppi et al. 2012) {abs}, and in CACTI 7 a model of input–output, three-dimensional memory and power gating (Balasubramonian et al. 2017) {abs}. Its repository's README states that its technology parameters come from the ITRS at 90, 65, 45 and 32 nm, that leakage is computed with temperature taken into account, and that it holds models of routers and of low-swing wires {txt}. Its method is to cut an array into banks, mats and subarrays and to compute the delay and energy of decoders, wordlines, bitlines, sense amplifiers and the routing among them from resistances and capacitances per unit {mem}. The method is textbook circuit analysis and can be re-derived; its value lies in its technology files, which stop at 32 nm.

**McPAT.** McPAT integrates power, area and timing for multicore and many-core processors (Li et al. 2009; 2013) {abs}. It models arrays through CACTI, a copy of which its repository carries {txt}, logic and interconnect analytically, and leakage including gate leakage {mem}. Its own validation compared it against published power of four processors. A lecture deck on McPAT from the University of Texas at Austin, found through a search, lists average errors of 23% (Niagara), 26% (Niagara 2), 26% (Alpha 21364) and 17% (Xeon Tulsa) [S], known only through a search. Xi et al. (2015), from IBM and Harvard, quantified the sources of McPAT's error: models that are incomplete, abstractions too high, and implementations assumed that differ from the processor modelled {abs}. A retrospective by Atienza et al. (2025) puts McPAT's error at up to 40% against measurement, and describes a calibrated variant, McPAT-Calib, together with the thermal simulators HotSpot 6.0 and 3D-ICE {txt}.

**ORION.** ORION 2.0 models the power and area of routers and links of networks on chip: buffers, crossbars, arbiters, the clock and the links, from technology parameters (Kahng, Li, Peh and Samadi 2009; 2012) {txt}. The journal version states three of its assumptions: the clock is distributed by an H-tree, the switching activity of datapath nodes is 0.15, and area adds 10% of whitespace as a rule of thumb; and it reports that the clock takes up to 33% of a high-performance router's power (p. 192) {txt}. Against the Intel 80-core chip's post-layout figures and the Intel SCC's pre-layout figures its total power is within −7% and +11%, and its area within −23.5% and +25.3% (p. 195) {txt}. The same authors later found its models of area, power and gate count to have "large errors (up to 110% on average) versus actual implementation", with maximum errors at 65 nm of 185% for ORION 2.0 and 75% for an earlier regression model, and replaced them by models regressed on placed and routed netlists with average errors no more than 9.8% (Kahng, Lin and Nath 2012) {txt}; this became ORION 3.0 (Kahng, Lin and Nath 2015) {abs}. An earlier step used nonparametric regression on implemented routers (Kahng, Lin and Samadi 2010) {txt}.

**DSENT.** DSENT models electrical and optical networks on chip hierarchically from building blocks (standard cells, wires, modulators and detectors), and its README stresses that its models carry across technology assumptions {txt} (Sun et al. 2012). It is distributed in gem5 under the MIT licence {txt}.

*Remark.* The three tools share a structure: a technology file of parameters per node, circuit templates whose energies are computed from those parameters, and an architecture that instantiates the templates. The design's §8.4 places such tools below synthesis because the templates are not the circuit that will be built. The ORION history shows the size of that gap: an analytic template, however careful, missed its implementations by up to 110% on average, and regression on the implementations reduced the error to under 10%. The lesson for the design is that its analytic sources serve to fill a table before its own synthesis exists (design §11.6), never to replace it.

### 3.4 Power from Switching Activity

Below the level of architecture, power is computed from the switching activity of every net of a synthesised or laid-out netlist. A simulation writes the activity either as a value change dump (VCD), which records every change of every signal with its time, or as a switching activity interchange format file (SAIF), which records for each net its number of toggles and the time it spent at 0 and at 1 {mem}. A power tool combines the activity with the cells' characterised energies and leakages (from their Liberty files) and the extracted capacitances of the wires {mem}. The unit of dynamic energy at this level is the toggle: $E = \alpha C V^2$ per clock for a net of capacitance $C$ with activity $\alpha$ {mem}. VCD is exact and large; SAIF is a sufficient statistic for average power, though not for its profile in time.

This is the route by which the design's §11.6 turns its tables from grade B or C into grade A: a unit is synthesised, simulated on the actions of its energy reference table with stimuli that span their arguments, and the power tool's report is divided by the counts. Two consequences follow for the design's table format. First, an action characterised by synthesis has a distribution of energies over its data, not one energy; the table should keep at least its mean and range, and the arguments (such as the number of bits that toggle) that explain the spread. Second, SAIF's static probabilities are what leakage depends on in some cells (stacked transistors leak less in some states), so a grade-A leakage figure belongs to a state of the unit as well as to its power state.

### 3.5 Validation of Architecture-Level Estimates against Silicon

The errors reported for the tools read here are collected below. Each figure is as its source states it; the comparisons differ in what they compare against (silicon, post-layout simulation, pre-layout estimates).

| Tool | Compared against | Error reported | Source, code |
|---|---|---|---|
| Accelergy | post-layout simulation of Eyeriss, AlexNet, 16-bit | total within 5%, breakdown within 8% | Wu et al. 2019 {txt} |
| McPAT | published power of Niagara, Niagara 2, Alpha 21364, Xeon Tulsa | 23%, 26%, 26%, 17% on average | lecture deck [S] |
| McPAT | measurement (survey of later studies) | up to 40% | Atienza et al. 2025 {txt} |
| ORION 2.0 | Intel 80-core post-layout, Intel SCC pre-layout | power −7% to +11%; area −23.5% to +25.3% | Kahng et al. 2012 {txt} |
| ORION 2.0 | implemented routers | up to 110% on average; maximum 185% at 65 nm | Kahng, Lin and Nath 2012 {txt} |
| ORION_NEW (ORION 3.0) | implemented routers | at most 9.8% on average | Kahng, Lin and Nath 2012 {txt} |
| SANA-FE | Loihi measurements | energy 9.7% mean error | Boyle et al. 2023 {txt} |

Two regularities appear. The tools with small errors (Accelergy, ORION 3.0) take their coefficients from implementations in the same node as the circuit estimated; the tools with large errors (McPAT, ORION 2.0) derive them from templates and technology files. And errors on totals are smaller than errors on breakdowns, because errors among components partly cancel. A simulator whose energy profiles (design §8.7) are meant to locate where energy goes must therefore expect its breakdowns to be less accurate than its totals, and report them so.

### 3.6 Licences and the Possibility of Re-derivation

The design allows borrowed code only behind the infrastructure's own interfaces and only under a licence compatible with MIT (CLAUDE.md §7). The licences below were read in each repository this session, except where marked.

| Tool | Licence | Compatible with MIT | Method re-derivable | Code |
|---|---|---|---|---|
| Accelergy and its CACTI, Aladdin and table plug-ins, hwcomponents | MIT | yes | yes | {txt} |
| Timeloop | BSD 3-Clause | yes | yes | {txt} |
| McPAT | BSD-style notice of Hewlett-Packard (2012), three clauses | yes | yes | {txt} |
| CACTI | mixed: files carrying CACTI 6.5 terms of Hewlett-Packard (redistribution not for sale, with a clause granting improvements back), files carrying a BSD-style CACTI 7.0 notice | no, not cleanly | yes | {txt} |
| ORION 2.0 / 3.0 | none found; a third-party mirror says "not specified" | unknown | yes | [S] |
| DSENT (in gem5) | MIT | yes | yes | {txt} |
| HotSpot | permissive notice of the University of Virginia (use, copy, modify and distribute, with the notice and four paragraphs kept) | yes in practice | yes | {txt} |
| ACT (embodied carbon) | CC BY-NC 4.0 | no | yes, from its cited primary data | {txt} |
| DeepScaleTool | a spreadsheet distributed on SourceForge; licence not found | unknown | yes, from Intel's published data | {txt of the paper} |

Every method in the table can be re-derived from its papers: the circuit models of CACTI and ORION are standard analyses of resistance and capacitance, the carbon model of ACT is a short formula over published intensities (§3.11), and the scaling fits are polynomials over published points (§3.8). The tools whose code could sit behind the infrastructure's interfaces are Accelergy, Timeloop, McPAT, DSENT and HotSpot. CACTI and ACT cannot. CACTI's mixed terms forbid a clean dependency, and ACT's non-commercial licence is incompatible with MIT. ORION's terms are unknown.

*Caveat.* McPAT bundles its own copy of CACTI, whose files keep CACTI's terms, so adopting McPAT's code would bring CACTI's in with it.

### 3.7 Reference Energies of Primitive Operations

**The concept.** A reference table gives the energy of a few primitive actions at one node and voltage, measured or simulated on representative circuits. Its purpose in the literature is argument: that moving data costs more than computing on it, and that memory hierarchies and data reuse matter more than arithmetic. Its purpose in a simulator is different: to fill an energy reference table before a design is synthesised. A figure serves the second purpose only with its node, voltage, word width and source, which the tables below give.

**Horowitz (2014).** Horowitz's keynote at ISSCC 2014 is the most cited table of this kind. Its Figure 1.1.9 (p. 14) gives, at 45 nm and 0.9 V {txt}:

| Action | Energy (pJ) |
|---|---|
| integer add, 8 bit / 32 bit | 0.03 / 0.1 |
| integer multiply, 8 bit / 32 bit | 0.2 / 3.1 |
| floating-point add, 16 bit / 32 bit | 0.4 / 0.9 |
| floating-point multiply, 16 bit / 32 bit | 1.1 / 3.7 |
| cache access, 64 bit: 8 KB / 32 KB / 1 MB | 10 / 20 / 100 |
| DRAM access, 64 bit | 1,300 to 2,600 |

The same paper gives an instruction of a simple processor at about 70 pJ, of which the instruction cache takes 25 pJ and the register file 6 pJ {txt}. It states that the leakage of a last-level cache is about 100 mW per megabyte at 45 to 32 nm (p. 11), which is about 11.9 nW per bit {txt; the per-bit figure derived}. It also states that a DRAM's input–output costs more than 20 pJ per bit and a DRAM access 1 to 2 nJ, against about 10 pJ for a cache access or an operation (p. 11), and that a fetch from a cache costs about 20 pJ (p. 12) {txt}.

**Dally's tables.** Dally's widely quoted figures (for example in Keckler et al. 2011) were not read this session; the record is listed, and none of its figures is used.

**TPUv4i (Jouppi et al. 2021).** The paper on the fourth TPU for inference repeats Horowitz's table at 7 nm in its Table 2 (p. 3), without stating a voltage {txt}:

| Action | 7 nm (pJ) | 45 nm (Horowitz) | 45/7 ratio |
|---|---|---|---|
| Int8 add / Int32 add | 0.007 / 0.030 | 0.03 / 0.1 | 4.3 / 3.3 |
| BF16 add / FP16 add / FP32 add | 0.110 / 0.160 / 0.380 | – / 0.4 / 0.9 | – / 2.5 / 2.4 |
| Int8 mult / Int32 mult | 0.070 / 1.480 | 0.2 / 3.1 | 2.9 / 2.1 |
| BF16 mult / FP16 mult / FP32 mult | 0.210 / 0.340 / 1.310 | – / 1.1 / 3.7 | – / 3.2 / 2.8 |
| SRAM, 64 bit: 8 KB / 32 KB / 1 MB | 7.5 / 8.5 / 14 | 10 / 20 / 100 | 1.3 / 2.4 / (7.1) |
| DRAM, 64 bit: DDR3/4 / HBM2 / GDDR6 | 1,300 / 250–450 / 350–480 | 1,300–2,600 | – |

Its text draws three conclusions: the geometric mean of the improvement of logic from 45 to 7 nm is only 2.6×; SRAM improved only 1.3 to 2.4×; and wire energy per unit length improved by less than 2× {txt}. A footnote warns that Horowitz's 1 MB figure is for a single bank and so is left out of the mean; the DDR figure counts input–output only {txt}.

*Remark.* The ratio of 2.6 for logic from 45 to 7 nm is the most important number in this section for the design. Fitted scaling factors for the same span give about 10.7 (§3.8). An energy reference table scaled from 45 nm by such factors would understate a 7 nm machine's arithmetic by about four times, and its SRAM by more.

**Normalised costs (Sze et al. 2017).** Sze et al.'s tutorial on processing deep networks gives the energy of moving data relative to a MAC (its Figure 22, after its reference [80]): ALU 1×, register file 1×, the array of processing elements 2×, a global buffer 6×, DRAM 200× {txt}. The ratios, not the absolute figures, are what carry to another node, and the TPUv4i's table shows that even they drift, since SRAM and wires scale more slowly than logic.

**Register files and the clock of flip-flops.** No absolute energy of a flip-flop's clock was found with its node and source in this session. Two indirect figures exist. Accelergy's register file of flip-flops spends energy when idle, and its most expensive action costs 4.7 times the idle one, so the clock of an idle array of flip-flops is a substantial share of its active energy {txt}. Horowitz puts a register-file access at about 6 pJ of a 70 pJ instruction at 45 nm {txt}. The design's clock term (design §8.3), an energy per edge per clock domain, is therefore to be filled by synthesis; until then it can be bounded by the idle energy of the units it clocks.

**SRAM at 28 and 22 nm.** Published macros at 28 and 22 nm differ by orders of magnitude, according to their bit cell, voltage and purpose:

| Macro | Node | Operating point | Energy | Leakage | Source, code |
|---|---|---|---|---|---|
| ULV SRAM, ULP bit cell, adaptive back bias | 28 nm FDSOI | 0.4 V, 80 MHz | 28 fJ/bit access | – | Haine et al. 2017 {abs} |
| 8T ULV SRAM, 32 kB | 28 nm FDSOI | 0.55 V, up to 200 MHz | 20.4 fJ/bit | 7.4 pW/bit in retention | Haine, Flandre and Bol 2018 {abs} |
| sub-threshold 8T SRAM, 1 KB | node not in abstract | 350 to 700 mV | 6.24 pJ/access | 12.29 nW/KB standby; 1.5 pW/bit retention, 0.13 pW/bit shutdown | Yahya et al. 2016 {abs} |
| 6T single-port SRAM | 22 nm bulk | – | – | 0.25 pA/bit | Asthana et al. 2020 {abs} |

Yahya et al. also note that reading a '1' from their 8T cell costs less than reading a '0' {abs}: the energy of a read depends on the data read. The leakage per bit across this table and Horowitz's last-level cache runs from about 0.13 pW to about 12 nW, more than four orders of magnitude. A table entry "SRAM leakage per bit at 28 nm" without a bit cell, a voltage, a temperature and a power state is not a coefficient.

**Wires.** The energy of a wire is $\alpha C' V^2 L$ per transmitted bit for a full-swing wire of capacitance $C'$ per unit length, length $L$ and activity $\alpha$ {mem}. Three sources give it a scale:

- Ho's dissertation at Stanford (2003) measured a full-swing bus on a 180 nm test chip at 9.84 pJ/bit over 10 mm at 1.8 V, about 0.98 pJ/bit/mm, and an optimised low-swing bus at 0.8 pJ/bit over the same length, more than ten times less {txt}. It quotes a total line capacitance of 230 fF/mm for metal layers M1 to M5 from an Intel process paper {txt}.
- Wei et al. (2018) built an on-chip transceiver in 65 nm that wakes in less than 17 ns: 627 fJ/b/mm at 10 Gb/s and 1 V, rising to 997 fJ/b/mm when its effective rate is scaled 125-fold down to 80 Mb/s, and 753 fJ/b/mm at 0.7 V {txt}. The rise at low rates is the static and clock power of the link spread over fewer bits.
- Chiang's slides to the Department of Energy's advisory committee (2011) quote, from a DOE workshop, an on-chip status quo of 100 to 200 fJ/bit/mm and a goal below 5 {txt}.

At 28 nm and 0.9 V, with $C'$ between 0.2 and 0.4 pF/mm (Ho's 230 fF/mm for the wire, with repeaters added) and $\alpha$ between 0.25 and 0.5 for data that are random or half random, the formula gives 40 to 160 fJ/bit/mm {derived; grade C}, consistent with the quoted status quo. The TPUv4i's observation that wire energy per length improved by less than 2× from 45 to 7 nm {txt} means a wire's coefficient should not be scaled with logic.

**Serial links between chips.** Links between chips are a class of their own, whose energy per bit depends on reach and rate more than on node {abs for every row}:

| Link | Node | Rate | Energy per bit | Source |
|---|---|---|---|---|
| ground-referenced single-ended, short reach, advanced packaging | 28 nm | 20 Gb/s | 0.54 pJ/b | Poulton et al. 2013 |
| single-ended PAM4, short reach | 28 nm | 64 Gb/s/pin | 0.25 pJ/b | Tyagi et al. 2026 |
| ground-referenced, off- and on-package, with adaptive regulator | 16 nm | 25 Gb/s/pin | 1.17 pJ/b | Poulton et al. 2019 |
| NRZ, synchronous short reach | 16 nm | 56 Gb/s | 126 mW, so 2.25 pJ/b | Erett et al. 2018 |
| PAM4 long reach, adaptive, with DSP | 7 nm | 56 Gb/s | 500 mW, so 8.9 pJ/b | Pfaff et al. 2019 |
| PAM4 long reach, without DSP | 7 nm | 112 Gb/s | 602 mW, so 5.4 pJ/b | Im et al. 2021 |

The per-bit figures for the last three rows are derived by dividing power by rate. Long-reach links cost ten to thirty times as much per bit as short-reach ones in the same or an older node. For a machine of many chips, the design's event `hop` across a chip boundary needs its own coefficient by class of link, and the link's power when idle needs its own power state (Wei's rapid wake-up exists to make that state usable).

### 3.8 Scaling Energies between Nodes and Voltages

**Stillmaker and Baas (2017).** The standard reference for carrying energies and delays between nodes fits polynomials in the supply voltage to HSPICE simulations of a fan-out-of-four (FO4) inverter on predictive and ITRS models, from 180 nm to 7 nm, with R² above 0.95 {txt}. It reports that classical scaling rules miss these simulations by up to 83× {txt}. Its energy factor at a node is $EF(V) = a_{e2} V^2 + a_{e1} V + a_{e0}$, and an energy is carried from node $y$ to node $x$ by $E_x = (EF_x(V_x)/EF_y(V_y))\, E_y$ {txt}. Its Table 5 gives the coefficients; those for the nodes used below are {txt}:

| Node, flavour | $a_{e2}$ | $a_{e1}$ | $a_{e0}$ |
|---|---|---|---|
| 65 nm bulk | 3.755 | −4.398 | 1.975 |
| 45 nm HP | 1.018 | −0.3107 | 0.1539 |
| 45 nm LP | 1.103 | −0.362 | 0.2767 |
| 32 nm HP | 0.8367 | −0.4341 | 0.1701 |
| 32 nm LP | 0.9559 | −0.7823 | 0.471 |
| 20 nm HP, multi-gate | 0.373 | −0.1582 | 0.04104 |
| 16 nm HP | 0.2958 | −0.1241 | 0.03024 |
| 14 nm HP | 0.2363 | −0.09675 | 0.02239 |
| 7 nm HP | 0.1776 | −0.09097 | 0.02447 |

Its Table 2 gives the nominal points from which the fits were made, among them 45 nm high-k at 1.1 V (FO4 energy 1.05 fJ), 32 nm at 0.97 V (0.51 fJ), 20 nm multi-gate at 0.9 V (0.198 fJ) and 7 nm at 0.8 V (0.111 fJ) {txt}. The authors warn against using a fit at voltages outside its data {txt}. Two facts limit its use here. There is no 28 nm or 22 nm node in the fits. And the worked example of its Equations 12 to 14 uses coefficients that differ from those of Table 5, though the ratios they give agree to about 1.3% (0.1779 against 0.1756) {txt}; the ratios, not the coefficients, are what a user should check.

**Factors computed for this survey.** From Table 5 {derived}: $EF_{45HP}(0.9) = 0.6989$, $EF_{32HP}(0.9) = 0.4571$, $EF_{20HP}(0.9) = 0.2008$, $EF_{7HP}(0.8) = 0.0654$, $EF_{14HP}(0.75) = 0.0827$. Relative to 45 nm at 0.9 V, 32 nm at 0.9 V is 0.654, 20 nm at 0.9 V is 0.287, and 7 nm at 0.8 V is 0.094. Interpolated in the logarithm of the node between 32 and 20 nm, 28 nm at 0.9 V would be about 0.518.

**The fits overstate the improvement of real circuits.** From 45 nm at 0.9 V to 7 nm at 0.8 V the fits predict an improvement of about 10.7×; the TPUv4i's table measures a geometric mean of 2.6× for logic and 1.3 to 2.4× for SRAM {txt}. Part of the difference is the voltage, unstated in the TPUv4i's table, and part the circuits: an adder or a multiplier is not an inverter, and an SRAM is dominated by bitlines and wires, which scale worse. The FO4 inverter is an upper bound on how much a node can help, not an estimate of how much it does.

**DeepScaleTool (Sarangi and Baas 2021).** The same group later fitted Intel's published data from 130 nm to 7 nm, including 28 and 22 nm, and report against foundry data at 10 and 7 nm errors of 1.7% in area, 2.5% in delay and 5% in power, against 24%, 9.1% and 24.9% for the earlier equations {txt}. The tool is a spreadsheet with macros, distributed on SourceForge; its licence was not found. Its fitted points can be re-derived from Intel's published papers if a node at 28 or 22 nm is needed with better than grade C.

**Classes of scaling.** The evidence says that one factor per node is wrong. A reference table carried between nodes needs at least four classes, each with its own law:

- logic (arithmetic, control): fitted factors such as Stillmaker's or DeepScaleTool's, bounded below by measured tables at a smaller node;
- SRAM: a bracket between measured tables at two nodes, since its improvement from 45 to 7 nm (1.3 to 2.4×) is a fraction of logic's;
- wires: per unit length, almost unchanged (less than 2× from 45 to 7 nm);
- links between chips: by reach and rate, not by node (§3.7).

The intervals of the first table in §3.14 are built so: for logic at 28 nm, the lower end is the larger of the 7 nm measurement and the 45 nm value times the 20 nm factor, the upper end is the 45 nm value, and the value is the 45 nm value times the 32 nm factor (0.654), which lies between the two interpolations to 28 nm (0.518 by the fits and about 0.78 by the TPUv4i's geometric mean of 2.6×). Every such figure is of grade C.

### 3.9 Static Power, Power States, Gating and Operating Points

**Static and idle power dominate at low activity.** A spiking machine is idle most of the time. The clearest measurement is ODIN's (Frenkel, Lefebvre, Legat and Bol 2019), a 0.086 mm² core with 64k synapses and 256 neurons in 28 nm FDSOI at 0.55 V {txt}. Its power follows $P = P_\mathrm{leak} + P_\mathrm{idle} f_\mathrm{clk} + E_\mathrm{SOP}\, r_\mathrm{SOP}$, with $P_\mathrm{leak} = 27.3$ µW, $P_\mathrm{idle} = 1.78$ µW/MHz (1.78 pJ per cycle) and an incremental $E_\mathrm{SOP} = 8.43$ pJ {txt}. (Elsewhere in the paper the rounded figures 27 µW and 1.76 µW/MHz appear.) At the maximum rate the global energy per synaptic operation is 12.7 pJ, of which leakage is 6% and idle 28%; at a biological rate it is 54 pJ, of which leakage is 78% {txt}. The model is stated as valid at 24 °C and 0.55 V, and the authors note that leakage rises with temperature {txt}. Its leakage per area, $27.3\ \mu\mathrm{W} / 0.086\ \mathrm{mm}^2 \approx 317\ \mu\mathrm{W/mm^2}$, is a usable grade-C figure for a low-voltage 28 nm FDSOI core at room temperature {derived}.

**SpiNNaker 2's model is stratified by operating point.** Höppner et al. (2021) describe the processing element of SpiNNaker 2 in 22 nm FDSOI with adaptive body biasing {txt}. Its energy per simulated cycle of a spiking network is

$$E_\mathrm{cycle} = P_{BL,i}\, t_{sp} + P_{BL,1}\, (t_\mathrm{sys} - t_{sp}) + e_{\mathrm{neur},i}\, n_\mathrm{neur} + e_{\mathrm{syn},i}\, n_\mathrm{syn},$$

where $i$ is the performance level chosen for the busy part $t_{sp}$ of the cycle and level 1 serves the rest {txt}. Its Table I (arXiv p. 7) gives the coefficients {txt}:

| Performance level | Voltage, frequency | $P_{BL}$ (mW) | $e_\mathrm{neur}$ (nJ) | $e_\mathrm{syn}$ (nJ) |
|---|---|---|---|---|
| PL1 | 0.5 V, 100 MHz | 22.38 | 1.51 | 0.20 |
| PL2 | 0.5 V, 200 MHz | 29.72 | 1.50 | 0.20 |
| PL3 | 0.6 V, 400 MHz | 66.44 | 1.89 | 0.26 |

Its Table III reports a benchmark whose total power falls from 71.3 to 28.2 mW (−60.4%) when the level is switched within each cycle, the baseline part from 66.4 to 24.3 mW (−63.4%) {txt}. Run at PL3 alone, the baseline is 93% of the total {derived}. The per-event coefficients are of software running on an ARM core; they are a nanojoule, not picojoules, because each synaptic event is a few instructions.

**Energy per cycle is not $CV^2$ near threshold.** SpiNNaker 2's core runs CoreMark at 16.68 µW/MHz at 0.50 V and 200 MHz, and at 20.16 µW/MHz at 0.60 V and 400 MHz {txt}. The ratio of energies per cycle is 1.21; $CV^2$ predicts 1.44. Near the voltage of least energy per operation, leakage per cycle (which falls as frequency rises) and the body bias chosen at each point shift the balance. The multiply–accumulate array gives 1.47 and 1.51 TOPS/W at its two levels and 1.75 TOPS/W at 0.5 V and 320 MHz with adaptive body biasing {txt}. An operating point is therefore at least a triple (voltage, frequency, body bias), and the energy of an action at a point is a coefficient of that point, not a function of voltage alone. An earlier journal paper by Höppner et al. (2019) treats dynamic power management for neuromorphic many-core systems {abs, title only}.

**Power gating and its break-even.** Gating the supply of an idle unit saves its leakage at the cost of a transition: the energy to discharge and recharge its virtual supply and to save and restore its state, and a latency to wake. The break-even time is $t_\mathrm{BE} = E_\mathrm{transition} / \Delta P_\mathrm{leak}$, the idle time below which gating costs more than it saves {derived}. The figures most cited for execution units come from Hu et al. (2004), as quoted by Abdel-Majeed, Wong and Annavaram (2013): a wake-up of about 3 cycles and a break-even of 9 to 24 cycles, with 14 used as their default {txt of the later paper}. CACTI 7 models power gating of memories {abs}. Wei et al.'s link wakes in less than 17 ns {txt}. The design's power states with transition energies and latencies (design §8.2) are exactly this structure; the break-even time is not a coefficient but a derived quantity, and a run that enters a gated state for less than its break-even should be counted as such (§3.13).

**The clock.** ORION 2.0 reports that the clock takes up to 33% of a high-performance router's power {txt}. Gowan, Biro and Jackson (1998) report for the Alpha 21264 that its global clock took about 32% of its power, and earlier Alphas about 40% [S, through a search summary; the paper was not read]. Duarte, Vijaykrishnan and Irwin (2002) give an analytic model of clock power for architectural studies {mem}. In an event-driven machine whose logic is mostly idle, the clock's share of the energy is larger than in these processors unless it is gated, and ODIN's idle term, 28% of its global energy at maximum rate, is mostly its clock {txt; the attribution to the clock is an inference}.

### 3.10 Heat and the Coupling of Leakage to Temperature

**HotSpot.** HotSpot computes the temperature of a chip from its floorplan and power by an equivalent network of thermal resistances and capacitances, at the level of blocks or of a grid, through the die, the heat spreader and the sink (Skadron et al. 2003; Huang et al. 2006) {mem}. Its current version handles two- and three-dimensional chips and microfluidic cooling, according to its README {txt}. Sultan, Chauhan and Sarangi (2019) survey chip-level thermal simulators {mem}, and Atienza et al. (2025) describe 3D-ICE, a thermal simulator for stacked chips {txt}.

**Leakage depends on temperature, and temperature on power.** Subthreshold leakage rises roughly exponentially with temperature, so that power and temperature are a fixed point: $P = P_\mathrm{dyn} + P_\mathrm{leak}(T)$ and $T = T_\mathrm{amb} + R_\mathrm{th} P$ {mem}. Liao, He and Lepak (2005) model this coupling at the level of microarchitecture, with supply voltage {mem}. CACTI computes leakage at a stated temperature {txt}. ODIN states its leakage at 24 °C only {txt}.

For a spiking machine the coupling matters in an unusual direction. Its power density is low, so it rarely heats much; but its energy at low activity is mostly leakage (§3.9), so the ambient temperature at which it is deployed sets most of its energy. A simulator that reports a machine's energy at biological rates without its temperature reports a number that may differ severalfold between a cold laboratory and a warm enclosure. The relation is nonlinear and cannot enter the linear account directly; §3.13 proposes to carry it as a coordinate of the operating point, with leakage intervals over a declared range of temperatures, and to solve the fixed point outside the account when it is needed.

*Remark.* The thermal network of HotSpot is a Kirchhoff network of conductances and capacitances, which physis already holds in general form (its networks on graphs and its heat conduction as a balance law, design §8.9 and CLAUDE.md §3.1). No code needs borrowing for it.

### 3.11 Embodied Energy and Carbon

**ACT.** Gupta et al.'s ACT (2022) models the carbon of making a chip as carbon per unit area of die, $\mathrm{CPA} = (CI \cdot EPA + GPA + MPA)/Y$, where $CI$ is the carbon intensity of the fab's electricity, $EPA$ the energy of fabrication per unit area, $GPA$ the direct emission of gases per unit area, $MPA$ the carbon of materials per unit area and $Y$ the yield {abs; the form read in its repository's code {txt}}. Its repository gives the data {txt}:

| Node | EPA (kWh/cm²) | GPA, 95% abatement (g/cm²) | imec's CPA (kg/cm²) |
|---|---|---|---|
| 28 nm | 0.90 | 175 | 0.91 |
| 20 nm | 1.2 | – | – |
| 14 nm | 1.2 | – | 0.97 |
| 10 nm | 1.475 | – | – |
| 7 nm | 2.15 | 350 | 1.44 |
| 5 nm | 2.75 | – | – |
| 3 nm | 3.25 | 470 | 1.75 |

The materials term is 500 g/cm² throughout; the carbon intensity of Taiwan's grid is given as 583 g/kWh, and the world's as 301 (2022) or 481 (2023) g/kWh {txt}. The column "imec's CPA" is imec.netzero's figure carried in ACT's repository; imec's methods are those of Garcia Bardon et al. (2020) and Boakes et al. (2023) {abs}. Gupta et al.'s earlier *Chasing Carbon* argued that the carbon of making hardware now exceeds that of operating it for many devices {abs}.

**An example.** At 28 nm in Taiwan, before yield, $0.583 \times 0.90 + 0.175 + 0.5 \approx 1.20$ kg CO₂e per cm², against imec's 0.91 {derived}. A die of 0.1 cm² thus embodies about 0.09 to 0.12 kg before yield. A year of operation at 10 mW on Taiwan's grid emits about 0.05 kg (87.6 Wh at 583 g/kWh) {derived}. For a neuromorphic chip of milliwatts, the die alone embodies more carbon than one to two years of operation, before packaging, board and system are counted.

**Licence.** ACT is under CC BY-NC 4.0 {txt} and cannot be borrowed. Its formula is one line and its data are cited to primary sources, so the infrastructure can hold the formula and the data with their citations.

The design defers heat and materials (design §8.9). The infrastructure already has the place for them: physical computing's cost account has stages for fabrication and materials and spreads fixed costs over verified results (§3.15), which is how an embodied energy per synaptic operation would be computed.

### 3.12 Energy Models and Estimators for Spiking Networks

**Coefficients published by machines.** Three machines publish energy coefficients that fit the design's account directly:

- **ODIN** (28 nm FDSOI, 0.55 V, 24 °C): $P_\mathrm{leak}$ 27.3 µW, $P_\mathrm{idle}$ 1.78 pJ per cycle, incremental $E_\mathrm{SOP}$ 8.43 pJ (§3.9) {txt}.
- **Loihi** (Davies et al. 2018; 14 nm, figures before silicon at 0.75 V, Table 2, p. 96): a spike within a tile 1.7 pJ; a hop between tiles 3.0 pJ east–west and 4.0 pJ north–south; a synaptic spike operation at least 23.6 pJ; an update of pairwise STDP 120 pJ; a neuron update 81 pJ when active and 52 pJ when inactive; the chip functions from 0.50 to 1.25 V {txt}.
- **SpiNNaker 2** (22 nm FDSOI): baseline power, energy per neuron update and per synaptic event at each of three performance levels (§3.9) {txt}.

ODIN's own comparison (its Table I) lists TrueNorth at 26 pJ per synaptic operation at 0.775 V, Loihi at more than 23.6 pJ at 0.75 V, and SpiNNaker (the first chip) at 11.3 nJ incremental and 26.6 nJ global; it gives ODIN's synapse density as 741k synapses per mm² {txt}. Part 1 discusses these machines and the two definitions of energy per synaptic operation; for the account the point is that the coefficients of the four forms (ODIN, Loihi, SpiNNaker 2 and Part 1's Speck and Darwin 3) are actions, static powers and residences, the design's own terms.

*Remark.* The difference between ODIN's 8.43 pJ and Loihi's 23.6 pJ, in nodes of 28 and 14 nm, is not a difference of node. ODIN's synaptic operation is a read of a few bits from a dense SRAM and an addition in a time-multiplexed neuron; Loihi's carries a more general synapse, compartment and learning engine. The architecture of a synaptic operation matters more than the node, which is why the design's coefficients belong to its own units, characterised by synthesis (design §11.6), rather than to a machine's published figure.

**SANA-FE.** Boyle et al. (2023), at Texas and Sandia, simulate spiking architectures at the granularity of time steps: activity counters for each unit are multiplied by energies per update taken from published Loihi metrics, on a generic template of an architecture {txt}. Against Loihi their energy has a mean error of 9.7% {txt}. Their latency error is given as 13.4% in the introduction and 2.5% in the results, and latency could not be predicted for mappings across several cores {txt}. They describe ATHENA as an analytical tool for data-flow accelerators of crossbars {txt}.

**Analytical estimates from counted operations.** Lemaire et al. (2023) estimate an SNN's energy by counting accumulations against multiply–accumulates, memory accesses and addressing, with Horowitz's 45 nm constants (an addition at 0.1 pJ, a multiplication at 3.1 pJ) and SRAM energies interpolated linearly through 10 pJ at 8 kB, 20 pJ at 32 kB and 100 pJ at 1 MB {txt}. Their contribution is that memory accesses and addressing are counted; their limitation is that every coefficient is Horowitz's.

**The common estimate is wrong.** Bhattacharjee, Yin, Moitra and Panda (2024) show that the estimate common in papers on SNN algorithms, energy proportional to FLOPs times time steps times the rate of spikes, differs significantly from estimates by the hardware-realistic simulators SATA and SpikeSim {txt}. Yan, Bai, Tang and Wong (2026) compare an SNN with $T$ time steps against a quantised network of matched capacity with $\lceil \log_2 (T+1) \rceil$ bits, and find that with $T = 5$ an SNN must keep its rate of spikes below 5.7% to use less energy {txt}. Dampfhoffer, Mesquida, Valentian and Anghel (2023) find memory accesses an important fraction of the energy, integrate-and-fire neurons cheaper than leaky ones, and SNNs competitive only between 0.15 and 1.38 spikes per synapse per inference {abs}.

**Hardware simulators for SNNs.** SATA (Yin et al. 2023), a training accelerator for SNNs that exploits sparsity, reports a 5.58× gain from sparsity and an SNN's training energy 1.27 times an ANN's {abs}. SpikeSim (Moitra et al. 2023) evaluates SNNs on compute-in-memory hardware at 65 nm and finds the module of LIF or IF neurons more than 11% of the area {abs}. NeuroBench (Yik et al. 2025) defines a common framework of metrics and tools for benchmarking neuromorphic algorithms and systems {abs}.

**What these estimators count.** Each is a special case of the design's account: SANA-FE counts per-unit updates at time steps, Lemaire et al. count operations and accesses, and SATA and SpikeSim count the actions of their own hardware. None counts the static energy of idle time explicitly in a way that a reader can recost, none carries intervals, and only SANA-FE was validated against a machine. The lesson of Bhattacharjee et al. and Yan et al. is the design's own premise: energy follows from what the hardware does with the spikes, not from the spikes alone.

### 3.13 What the Design's Energy Account Should Be

The design's energy account (design §8, P3 and P4) is confirmed in its form by everything read here. The published power models of ODIN, SpiNNaker 2, Speck and Darwin 3 are sums of static terms and of per-event terms (§3.9, §3.12, Part 1), and Accelergy's inner product of action counts with energy reference tables is the same sum (§3.2). What the literature adds are four dependences that the account must hold without ceasing to be linear, two nonlinear couplings it must declare, and conventions of reporting that make its numbers comparable. Each recommendation below states whether it confirms, corrects or extends the design.

**The operating point indexes the counts (correction).** The design's caveat that recosting holds only at one operating point (design §8.1) is too strong and, as stated, unhelpful, since a machine with dynamic voltage and frequency scaling runs at several points within one run. SpiNNaker 2's own model gives each performance level its own baseline power and its own energies per event (§3.9). The account should therefore index every count by the operating point in force when it was made: $n = (n_{a,\theta,p})$ over actions $a$, arguments $\theta$ and points $p$, residences $\tau_k^{\sigma,p}$ likewise, and a transition for every change of point, with its own energy and latency (a regulator settling, a clock relocking). Then

$$E_c(\rho) = \sum_p \langle c_p, n_p(\rho) \rangle,$$

which is linear in the costs, so that P3 holds unchanged and every pushforward sums to the total. Recosting without simulating again is exact under two conditions: the policy that chooses the operating point does not read the costs (a governor driven by an energy budget computed from $c$ makes the run depend on $c$); and changing a point's coefficients does not change its frequency, since a change of frequency changes residences and the timing of events, and is a new run. An operating point is at least (voltage, frequency, body bias), and temperature should join it (below). Energy at a point is a coefficient of the point, never a function of voltage alone: SpiNNaker 2's energy per cycle rises by 1.21 where $CV^2$ predicts 1.44 (§3.9).

**Data-dependent energy as counted arguments (extension).** An action's energy depends on its data: two reads of a register file differ by about 2× with the pattern of their data (Accelergy, §3.2), a read of '1' costs less than a read of '0' in an 8T SRAM (Yahya et al., §3.7), and ORION assumes an activity of 0.15 where the data are unknown (§3.3). The design's `args` can carry this without leaving linearity. For each port whose energy depends on data, the account counts, beside the number of actions, the sum of the bits that toggled (the Hamming distance between successive words on the port) or the number of ones read, so that

$$c(a, \theta) = c_0(a) + c_1(a)\, h(\theta), \qquad \sum_{\text{events of } a} c = c_0(a)\, n_a + c_1(a)\, H_a,$$

with $H_a = \sum h$ a second count. Accelergy's actions on random and repeated data are the two-bin case of this form. Synthesis (§3.4) fits $c_0$ and $c_1$ by regressing the power tool's report on the toggles of the stimuli, which is how the design's grade-A tables should be written (design §11.6). A unit whose energy is not affine in its toggles is given bins of $h$ instead, still linear in the counts.

**Correlated coefficients and exact bounds on comparisons (extension of P4).** P4's bounds $[\langle c^-, n\rangle, \langle c^+, n\rangle]$ are exact when every coefficient varies independently in its interval. Coefficients are not independent: every SRAM action of a design shares one bit cell and one node factor, every logic action one scaling factor. For one run this does not matter, since the bound is attained at a corner either way. For a comparison, between two mappings of a network or two designs evaluated with the same table, it matters greatly: the interval of a difference obtained by subtracting two independent intervals is nearly vacuous. The account should allow an affine parameterisation $c(\vartheta) = c_0 + \sum_j \vartheta_j c_j$ with $\vartheta$ in a box, under which $E(\vartheta) = \langle c_0, n\rangle + \sum_j \vartheta_j \langle c_j, n\rangle$ is affine in $\vartheta$ and its exact bounds are

$$\min_\vartheta E = \langle c_0, n\rangle + \sum_j \min\big(\vartheta_j^- \langle c_j, n\rangle,\ \vartheta_j^+ \langle c_j, n\rangle\big),$$

and likewise the maximum {derived}. The same formula applied to $n_A - n_B$, whose entries may be negative, gives exact bounds on $E_A - E_B$ when the two runs share $\vartheta$. This is the property the design needs to say that one mapping uses less energy than another under every admissible table, which its users will ask more often than the absolute energy of either. The design's sensitivity analysis (design §8.6) gains a closed form under the same parameterisation: with independent $\vartheta_j$, the account is a linear function of independent inputs, whose first-order and total Sobol' indices coincide and equal $\langle c_j, n\rangle^2 \mathrm{Var}(\vartheta_j) / \sum_i \langle c_i, n\rangle^2 \mathrm{Var}(\vartheta_i)$ {derived}. Sampling is needed only when the account is made nonlinear by the couplings below.

**Temperature as a coordinate of the operating point (extension).** Leakage rises with temperature, and temperature rises with power (§3.10). The fixed point is nonlinear and cannot enter the linear account. The account should carry temperature as a coordinate of the operating point, each static power given as an interval over a declared band of temperatures (ODIN's leakage is stated at 24 °C only), so that P4's bounds cover the band. When a temperature must be computed, the fixed point $T = T_\mathrm{amb} + R_\mathrm{th}(P_\mathrm{dyn} + P_\mathrm{leak}(T))$ is solved outside the account, on physis's Kirchhoff networks (design §8.9), and its result chooses the band; the iteration converges while $R_\mathrm{th}\, \mathrm{d}P_\mathrm{leak}/\mathrm{d}T < 1$, and its failure is thermal runaway {derived}. Other nonlinear couplings at the level of architecture (crosstalk between neighbouring wires, the drop of supply under load) are declared as widened intervals, not modelled.

**Power states, gating and their break-even (confirmation, with a derived count).** The design's power states with transition energies and latencies (design §8.2) are confirmed by every source: CACTI 7 gates memories, Wei's link wakes in 17 ns, and Hu et al.'s break-even of 9 to 24 cycles is the quantity a gating policy needs (§3.9). Transitions should be typed (with or without retention of state), since their energies differ. The account should report, as a derived count, the residences in a gated state shorter than the state's break-even $t_\mathrm{BE} = E_\mathrm{transition} / \Delta P$ and the energy they cost, which tells a user where a policy gates too eagerly.

**The clock per edge per domain (confirmation).** The clock is up to a third of a router's power (ORION) and about a third of a processor's (the Alpha 21264), and ODIN's idle term, mostly clock, is 28% of its global energy at full rate (§3.9). The design's energy per edge per clock domain (design §8.3) is the right term; edges in a gated domain should be counted apart from ungated edges, so that the effect of clock gating is a count, not a coefficient.

**Energy per synaptic operation in both definitions (extension of design §8.7).** The account should report the incremental and the global energy per synaptic operation at the run's own rate, with the shares of leakage and idle, as ODIN's paper does (12.7 pJ at full rate, 54 pJ at a biological rate, §3.9). A machine compared by one definition against another's figure in the other definition is misjudged by up to an order of magnitude (Part 1, §1.1).

**Classes of scaling (extension of design §8.5).** Every coefficient should carry a class (logic, SRAM, wire, link between chips, analogue), and carrying a table to another node should apply the class's law (§3.8). The interval of a carried coefficient is the intersection of a bracket between measured nodes and the bracket of fitted factors, as in the 28 nm rows of §3.14. Every coefficient should also carry the conditions of its source: node, flavour of transistor and bit cell, voltage, frequency, body bias, temperature, word width, data pattern, and the page of the source.

**Area and embodied energy (confirmation of design §8.8 and §8.9, with a form).** Area is to be summed per unit from synthesis; before synthesis, memory area as bits times area per bit (ODIN's 741k synapses per mm² at 28 nm is a starting point) and logic area from a declared density, with whitespace stated (ORION adds 10%). Embodied carbon then follows from ACT's form, carbon per area over yield times area (§3.11), and an embodied energy per synaptic operation from spreading it over the operations of a declared lifetime, which the infrastructure's cost account already does (§3.15).

**Validation (confirmation of design §11.6).** Validation should report totals and breakdowns separately, since architecture-level tools err less on totals (§3.5), and should compare against published power models in their own definitions: ODIN's three coefficients at 0.55 V and 24 °C, SpiNNaker 2's per level, Loihi's pre-silicon table as a check rather than a measurement.

### 3.14 A First Reference Table

The table gives a generic machine at 45 nm and at 28 nm a starting energy reference table, of grades B and C, until its own units are synthesised (design §11.6). Its conventions are these.

- A value of grade B is the source's figure for its own circuit. Where the source gives no spread, its interval is declared as half to twice the value, after the factor of two that data alone can make (Accelergy, §3.2); such intervals are marked "declared".
- The 28 nm rows for logic are carried from Horowitz's 45 nm figures: value 0.654 × E₄₅ (Stillmaker's factor for 32 nm at 0.9 V); lower end the larger of the TPUv4i's 7 nm figure and 0.287 × E₄₅ (the factor for 20 nm); upper end E₄₅ (§3.8). The SRAM rows lie between the 7 nm and 45 nm measurements, their value interpolated in the logarithm of the node through the TPUv4i's ratio. All are of grade C, at 0.9 V, for data of average activity.
- Loihi's figures carried to 28 nm at 0.9 V use the fitted factors from 14 nm at 0.75 V, between 2.43 (as if 20 nm) and 5.53 (as if 32 nm), the value at their geometric mean 3.66; since the fits overstate what a node changes, the upper end is likely high.
- An energy per synaptic operation carried from 0.55 V to 0.9 V scales as $V^\alpha$ with $\alpha$ between 1 (SpiNNaker 2's CoreMark near threshold, §3.9) and 2 ($CV^2$), the value at $\alpha = 1.5$.

| # | Action or quantity | Value | Interval | Node, voltage, conditions | Grade | Source, page, code |
|---|---|---|---|---|---|---|
| 1 | integer add, 8 bit | 0.03 pJ | [0.015, 0.06] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 2 | integer add, 32 bit | 0.1 pJ | [0.05, 0.2] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 3 | integer multiply, 8 bit | 0.2 pJ | [0.1, 0.4] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 4 | integer multiply, 32 bit | 3.1 pJ | [1.55, 6.2] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 5 | FP add, 16 bit | 0.4 pJ | [0.2, 0.8] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 6 | FP add, 32 bit | 0.9 pJ | [0.45, 1.8] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 7 | FP multiply, 16 bit | 1.1 pJ | [0.55, 2.2] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 8 | FP multiply, 32 bit | 3.7 pJ | [1.85, 7.4] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 9 | SRAM access, 64 bit, 8 KB | 10 pJ | [5, 20] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 10 | SRAM access, 64 bit, 32 KB | 20 pJ | [10, 40] declared | 45 nm, 0.9 V | B | Horowitz 2014, p. 14 {txt} |
| 11 | SRAM access, 64 bit, 1 MB | 100 pJ | [50, 200] declared | 45 nm, 0.9 V, one bank | B | Horowitz 2014, p. 14 {txt}; TPUv4i footnote {txt} |
| 12 | DRAM access, 64 bit | 2.0 nJ | [1.3, 2.6] nJ | DRAM of the 45 nm era | B | Horowitz 2014, p. 14 {txt} |
| 13 | instruction of a simple core (fetch, decode, register file, control) | 70 pJ | [35, 140] declared | 45 nm, 0.9 V | B | Horowitz 2014 {txt} |
| 14 | register-file access | 6 pJ | [3, 12] declared | 45 nm, 0.9 V | B | Horowitz 2014 {txt} |
| 15 | last-level cache leakage per bit | 11.9 nW | [6, 24] declared | 45 to 32 nm, temperature unstated | B | Horowitz 2014, p. 11 {txt}, per bit derived |
| 16 | integer add, 8 bit | 0.020 pJ | [0.0086, 0.030] | 28 nm, 0.9 V | C | rows 1, §3.8; TPUv4i Table 2 {txt} |
| 17 | integer add, 32 bit | 0.065 pJ | [0.030, 0.10] | 28 nm, 0.9 V | C | as row 16 |
| 18 | integer multiply, 8 bit | 0.13 pJ | [0.070, 0.20] | 28 nm, 0.9 V | C | as row 16 |
| 19 | integer multiply, 32 bit | 2.0 pJ | [1.48, 3.1] | 28 nm, 0.9 V | C | as row 16 |
| 20 | FP add, 16 bit | 0.26 pJ | [0.16, 0.40] | 28 nm, 0.9 V | C | as row 16 |
| 21 | FP add, 32 bit | 0.59 pJ | [0.38, 0.90] | 28 nm, 0.9 V | C | as row 16 |
| 22 | FP multiply, 16 bit | 0.72 pJ | [0.34, 1.10] | 28 nm, 0.9 V | C | as row 16 |
| 23 | FP multiply, 32 bit | 2.4 pJ | [1.31, 3.7] | 28 nm, 0.9 V | C | as row 16 |
| 24 | SRAM access, 64 bit, 8 KB | 9.3 pJ | [7.5, 10] | 28 nm, 0.9 V | C | Horowitz p. 14 and TPUv4i Table 2 {txt} |
| 25 | SRAM access, 64 bit, 32 KB | 16 pJ | [8.5, 20] | 28 nm, 0.9 V | C | as row 24 |
| 26 | SRAM access, 64 bit, 1 MB | 61 pJ | [14, 100] | 28 nm, 0.9 V; banking differs between sources | C | as row 24 |
| 27 | SRAM access per bit, low-voltage 8T macro, 32 kB | 20.4 fJ | [10, 41] declared | 28 nm FDSOI, 0.55 V, ≤ 200 MHz | B | Haine, Flandre and Bol 2018 {abs} |
| 28 | SRAM access per bit, ULV macro | 28 fJ | [14, 56] declared | 28 nm FDSOI, 0.4 V, 80 MHz | B | Haine et al. 2017 {abs} |
| 29 | SRAM leakage per bit, retention | 7.4 pW | [3.7, 15] declared | 28 nm FDSOI 8T, retention state | B | Haine, Flandre and Bol 2018 {abs} |
| 30 | SRAM leakage per bit, active | to be declared by bit cell | [0.13 pW, 12 nW] | any node of the sources; bit cell, voltage and temperature to be stated | C | Yahya 2016, Asthana 2020, Haine 2018 {abs}; row 15 |
| 31 | leakage of a small spiking core | 27.3 µW per 0.086 mm² | [14, 55] µW declared | 28 nm FDSOI, 0.55 V, 24 °C | B | Frenkel et al. 2019 {txt} |
| 32 | leakage per area, low-voltage core | 317 µW/mm² | [159, 634] declared | 28 nm FDSOI, 0.55 V, 24 °C | C | row 31, derived |
| 33 | idle energy per clock cycle, small spiking core | 1.78 pJ | [0.89, 3.56] declared | 28 nm FDSOI, 0.55 V | B | Frenkel et al. 2019 {txt} |
| 34 | synaptic operation, incremental | 8.43 pJ | [4.2, 16.9] declared | 28 nm FDSOI, 0.55 V, 75 MHz | B | Frenkel et al. 2019 {txt} |
| 35 | synaptic operation, incremental | 17.6 pJ | [13.8, 22.6] | 28 nm, 0.9 V | C | row 34, $V^\alpha$, α ∈ [1, 2] |
| 36 | synapse density | 741k per mm² | – | 28 nm FDSOI, SRAM synapses | B | Frenkel et al. 2019, Table I {txt} |
| 37 | spike within a tile | 1.7 pJ | [0.85, 3.4] declared | 14 nm, 0.75 V, before silicon | B | Davies et al. 2018, Table 2, p. 96 {txt} |
| 38 | hop between tiles, east–west / north–south | 3.0 / 4.0 pJ | [1.5, 8] declared | 14 nm, 0.75 V, before silicon | B | Davies et al. 2018, p. 96 {txt} |
| 39 | hop between tiles, east–west / north–south | 11 / 15 pJ | [7.3, 22] | 28 nm, 0.9 V | C | row 38, §3.8 factors |
| 40 | synaptic spike operation (minimum) | 23.6 pJ | [11.8, 47] declared | 14 nm, 0.75 V, before silicon | B | Davies et al. 2018, p. 96 {txt} |
| 41 | neuron update, active / inactive | 81 / 52 pJ | [26, 162] declared | 14 nm, 0.75 V, before silicon | B | Davies et al. 2018, p. 96 {txt} |
| 42 | neuron update, active / inactive | 296 / 190 pJ | [126, 447] | 28 nm, 0.9 V | C | row 41, §3.8 factors |
| 43 | pairwise STDP update | 120 pJ | [60, 240] declared | 14 nm, 0.75 V, before silicon | B | Davies et al. 2018, p. 96 {txt} |
| 44 | baseline power of a processing element, PL1 / PL2 / PL3 | 22.38 / 29.72 / 66.44 mW | declared ×½ to ×2 | 22 nm FDSOI; 0.5 V 100 MHz / 0.5 V 200 MHz / 0.6 V 400 MHz | B | Höppner et al. 2021, Table I, arXiv p. 7 {txt} |
| 45 | neuron update in software, PL1 / PL2 / PL3 | 1.51 / 1.50 / 1.89 nJ | declared ×½ to ×2 | as row 44 | B | as row 44 |
| 46 | synaptic event in software, PL1 / PL2 / PL3 | 0.20 / 0.20 / 0.26 nJ | declared ×½ to ×2 | as row 44 | B | as row 44 |
| 47 | full-swing repeated wire, per bit per mm | 100 fJ | [40, 200] | 28 nm, 0.9 V, activity 0.25 to 0.5 | C | §3.7: Ho 2003 {txt}, Chiang 2011 {txt}, derived |
| 48 | on-chip link with rapid wake-up, per bit per mm | 627 fJ | [627, 997] over its rates | 65 nm, 1 V, 10 Gb/s to 80 Mb/s | B | Wei et al. 2018 {txt} |
| 49 | serial link between chips, short reach, per bit | 0.54 pJ | [0.25, 2.25] | 28 nm, 20 Gb/s (interval: 28 to 16 nm, 20 to 64 Gb/s) | B | Poulton et al. 2013; Tyagi et al. 2026; Erett et al. 2018 {abs} |
| 50 | serial link between chips, long reach, per bit | 5.4 pJ | [5.4, 8.9] | 7 nm, 56 to 112 Gb/s, without and with DSP | B | Im et al. 2021; Pfaff et al. 2019 {abs} |
| 51 | HBM2 access, 64 bit | 350 pJ | [250, 450] | 7 nm era | B | Jouppi et al. 2021, Table 2 {txt} |
| 52 | wake-up from power gating | 3 cycles | declared | execution units | C | Hu et al. 2004 via Abdel-Majeed et al. 2013 {txt} |
| 53 | break-even of power gating | 14 cycles | [9, 24] | execution units | C | as row 52 |
| 54 | embodied carbon per die area, before yield | 1.20 kg CO₂e/cm² | [0.91, 1.20] | 28 nm; Taiwan grid 583 g/kWh; gases at 95% abatement | B/C | ACT repository data {txt}; imec.netzero via ACT {txt} |
| 55 | energy of fabrication per die area | 0.90 kWh/cm² | – | 28 nm | B | ACT, Table 1 via repository {txt} |

**Checks the table passes.** A synaptic operation composed from rows 24 and 16 (a 64-bit read of an 8 KB SRAM and an 8-bit addition) costs about 9.3 pJ at 28 nm and 0.9 V, against row 35's 17.6 pJ for ODIN carried to 0.9 V: within a factor of two, the composition omitting the read and write of the neuron's state {derived}. Rows 37 to 43 and 34 differ by about three times at their own nodes for a synaptic operation, a difference of architecture (§3.12). The share of the clock, up to a third of a router's or a processor's power (§3.9), is a check on any table filled by synthesis, not a coefficient.

*Caveat.* Every row of grade C is a starting point for a simulator that has not yet synthesised its units. Each is to be replaced by a grade-A figure as soon as one exists (design §11.6), and no conclusion about a design should rest on a difference smaller than the intervals of the rows it depends on.

### 3.15 Insufficiency in the Infrastructure

The infrastructure holds one account of cost, in the physical-computing domain (`domains/physical-computing/computer/include/physical_computing/computer/cost.hpp`), and no estimator of the energy of digital hardware. A search of the repository for Horowitz, Accelergy, McPAT, CACTI, Stillmaker, energy per synaptic operation and HotSpot found only the design's own schedule and unrelated files; no reference table of primitive energies exists.

**What the cost account holds.** `CostTerm` records a name, a stage (fabrication, materials, operation, conversion, verification), an energy in joules, a basis (measured, derived or declared) and a source in words. `CostAccount` adds terms, accepting only finite non-negative energies; spreads fixed costs over a lifetime's verified results (`per_verified_result`); names the stages not yet costed (`missing_stages`); and reports the share of declared energy (`declared_share`). Beside them are three floors: Landauer's ($k_B T \ln 2$ per bit), a floor for a given relative precision, and the energy of conversion between analogue and digital as a figure of merit times $2^{\mathrm{ENOB}}$. The account is right for what it was made for: the total cost of a verified result of a physical computer, with every stage named.

**What the design's account needs and the cost account lacks.**

- **Actions and counts.** A `CostTerm` is a total, not a coefficient times a count, so P3's pushforwards and recosting without simulation cannot be expressed in it.
- **Intervals.** There is one energy per term and no lower or upper value, so P4's bounds cannot be carried.
- **Grades.** The basis does not map onto the design's grades. "Measured" joins grade A (ours) with a published measurement of another's circuit (grade B), and "derived" joins a published model (B) with a scaled figure (C).
- **Conditions.** There is no node, flavour, voltage, frequency, body bias, temperature or page of source, and no class of scaling.
- **Time.** There are no power states, residences, transitions or clock domains.
- **Profiles, area and heat.** There are no profiles in time or by unit, no area and no temperature.

The design must therefore build its account beside the cost account, not inside it, and export its totals as `CostTerm`s (stage operation, and fabrication and materials for embodied energy) so that the cost account's arithmetic of fixed costs over verified results serves the embodied energy per synaptic operation (§3.11). Whether a shared notion of graded, interval-valued costs should then move to a foundation is a decision for the user once the design's account exists.

**What the infrastructure already offers.**

- tyche's `uncertainty` (Latin hypercubes, Morris's screening, Sobol' indices) serves the design's sensitivity analysis (design §8.6), and its closed form for an affine account (§3.13) is a check on it.
- physis's Kirchhoff networks on graphs and its heat conduction as a balance law serve a thermal model of HotSpot's kind without borrowed code (§3.10).
- The data library and the domain's tests can hold reference tables as fixtures with source and retrieval date (CLAUDE.md §2.5), which is where the table of §3.14 belongs once the design has a domain.
- archeion's sealed journal can record calibrations, so that a grade-A table written back by synthesis (design §11.6) carries the digests of the netlist and the stimuli from which it was made.

### 3.16 Insufficiency in the Field

**No open, node-indexed table of primitive energies with uncertainty.** A decade after it was given, Horowitz's 45 nm table is still the source of most published estimates, Lemaire et al.'s among them (§3.12). The one newer table, the TPUv4i's at 7 nm, states no voltage. No table at 28 or 22 nm, the nodes of ODIN, SpiNNaker 2 and many research chips, was found with its conditions, and no table carries intervals or the dependence on data.

**Scaling rests on inverters.** The standard scaling equations are fitted to FO4 inverters, have no 28 or 22 nm node, and overstate the improvement of arithmetic by about four times and of SRAM by more (§3.8). The better-fitted DeepScaleTool is a spreadsheet of unknown licence.

**Validation against silicon is rare and its results are poor.** The analytic tools that are open err by 17 to 110% on average (§3.5). The tools that err little take their coefficients from implementations in the same node, which is what an architect without an implementation does not have.

**Energy per synaptic operation is not one quantity.** Machines report incremental or global figures, with or without leakage and idle, at maximum or unstated rates (§3.9, Part 1). Except ODIN's paper and SpiNNaker 2's, no published comparison states both.

**Estimators for SNNs count spikes, not hardware.** The estimate common in papers on algorithms (FLOPs times time steps times rate of spikes) is shown wrong by hardware-realistic simulators (§3.12). Of the estimators that count hardware actions, only SANA-FE was validated against a machine, at one machine and with its latency error unexplained. None carries intervals or idle energy as a quantity a user can recost.

**Leakage is reported as one number.** Leakage per bit spans more than four orders of magnitude with bit cell, voltage, power state and temperature (§3.7). Machines state leakage at one temperature (ODIN at 24 °C), although at biological rates leakage is most of their energy (§3.10).

**Operating points are rarely published as models.** SpiNNaker 2's coefficients per performance level are the only published model of an event-driven machine that couples energies per event to dynamic voltage and frequency scaling. The energy and latency of switching between levels, and the wake-up energy of gated SRAM-heavy cores, are rarely given.

**Embodied carbon data are scarce and restricted.** The public data of embodied carbon by node come from a few sources (ACT's tables, imec's figures), and ACT's are under a non-commercial licence. No neuromorphic machine reports its embodied energy, although for a chip of milliwatts it exceeds a year or two of operation (§3.11).

### References

- Abdel-Majeed, M., Wong, D., Annavaram, M. (2013). Warped gates: gating aware scheduling and power gating for GPGPUs. *Proc. 46th IEEE/ACM Int. Symp. Microarchitecture (MICRO)*, 111–122. doi:10.1145/2540708.2540719 [V]
- Accelergy-Project. *accelergy* (and the plug-ins accelergy-cacti-plug-in, accelergy-aladdin-plug-in, accelergy-table-based-plug-ins, hwcomponents). GitHub repositories, MIT licence, read 2026-12-06. [V]
- Asthana, V., Kumar, M., Kulshrestha, A., Kumar, M., Banik, S., Aggarwal, S. (2020). 0.25pA/bit ultra-low-leakage 6T single-port SRAM on 22nm bulk process for IoT applications. *Proc. IEEE ISCAS 2020*, 1–5. doi:10.1109/ISCAS45731.2020.9181007 [V]
- Atienza, D., Zhu, K., Huang, D., Costero, L. (2025). A 20-year retrospective on power and thermal modeling and management. arXiv:2508.05495 [V]
- Balasubramonian, R., Kahng, A. B., Muralimanohar, N., Shafiee, A., Srinivas, V. (2017). CACTI 7: new tools for interconnect exploration in innovative off-chip memories. *ACM Trans. Archit. Code Optim.* 14(2), 1–25. doi:10.1145/3085572 [V]
- Bhattacharjee, A., Yin, R., Moitra, A., Panda, P. (2024). Are SNNs truly energy-efficient? A hardware perspective. *Proc. IEEE ICASSP 2024*, 13311–13315. doi:10.1109/ICASSP48485.2024.10448269; arXiv:2309.03388 [V]
- Boakes, L., Garcia Bardon, M., Schellekens, V., Liu, I., Vanhouche, B., Mirabelli, G., et al. (2023). Cradle-to-gate life cycle assessment of CMOS logic technologies. *Proc. IEEE IEDM 2023*, 1–4. doi:10.1109/IEDM45741.2023.10413725 [V]
- Boyle, J. A., Plagge, M., Cardwell, S. G., Chance, F. S., Gerstlauer, A. (2023). Performance and energy simulation of spiking neuromorphic architectures for fast exploration. *Proc. Int. Conf. Neuromorphic Systems (ICONS 2023)*, 1–4. doi:10.1145/3589737.3605970 [V]
- Brooks, D., Tiwari, V., Martonosi, M. (2000). Wattch: a framework for architectural-level power analysis and optimizations. *Proc. 27th Int. Symp. Computer Architecture (ISCA)*, 83–94. doi:10.1145/339647.339657 [V]
- Chiang, P. (2011). Sustainable silicon: energy-efficient VLSI interconnect research. Slides to the Advanced Scientific Computing Advisory Committee, U.S. Department of Energy, August 2011. https://sc.osti.gov/-/media/ascr/ascac/pdf/meetings/aug11/Chaing.pdf [V]
- Dampfhoffer, M., Mesquida, T., Valentian, A., Anghel, L. (2023). Are SNNs really more energy-efficient than ANNs? An in-depth hardware-aware study. *IEEE Trans. Emerg. Topics Comput. Intell.* 7(3), 731–741. doi:10.1109/TETCI.2022.3214509 [V]
- Davies, M., Srinivasa, N., Lin, T., Chinya, G., Cao, Y., Choday, S., et al. (2018). Loihi: a neuromorphic manycore processor with on-chip learning. *IEEE Micro* 38(1), 82–99. doi:10.1109/MM.2018.112130359 [V]
- DSENT, in the gem5 simulator (`ext/dsent`), MIT licence, read 2026-12-06. [V]
- Duarte, D., Vijaykrishnan, N., Irwin, M. J. (2002). A clock power model to evaluate impact of architectural and technology optimizations. *IEEE Trans. VLSI Syst.* 10(6), 844–855. doi:10.1109/TVLSI.2002.808433 [V]
- Erett, M., Carey, D., Hudner, J., Casey, R., Geary, K., Neto, P., et al. (2018). A 126mW 56Gb/s NRZ wireline transceiver for synchronous short-reach applications in 16nm FinFET. *Proc. IEEE ISSCC 2018*, 274–276. doi:10.1109/ISSCC.2018.8310290 [V]
- facebookresearch. *ACT: Architectural Carbon Modeling Tool*. GitHub repository, CC BY-NC 4.0, commit 19fb8a28, read 2026-12-06. [V]
- Frenkel, C., Lefebvre, M., Legat, J.-D., Bol, D. (2019). A 0.086-mm² 12.7-pJ/SOP 64k-synapse 256-neuron online-learning digital spiking neuromorphic processor in 28-nm CMOS. *IEEE Trans. Biomed. Circuits Syst.* 13(1), 145–158. doi:10.1109/TBCAS.2018.2880425; arXiv:1804.07858 [V]
- Garcia Bardon, M., Wuytens, P., Ragnarsson, L.-Å., Mirabelli, G., Jang, D., Willems, G., et al. (2020). DTCO including sustainability: power-performance-area-cost-environmental score (PPACE) analysis for logic technologies. *Proc. IEEE IEDM 2020*, 41.4. doi:10.1109/IEDM13553.2020.9372004 [V]
- Gowan, M. K., Biro, L. L., Jackson, D. B. (1998). Power considerations in the design of the Alpha 21264 microprocessor. *Proc. 35th Design Automation Conf. (DAC)*, 726–731. doi:10.1145/277044.277226 [V] (figures [S], through a search summary)
- Gupta, U., Kim, Y., Lee, S., Tse, J., Lee, H., Wei, G., et al. (2021). Chasing carbon: the elusive environmental footprint of computing. *Proc. IEEE HPCA 2021*, 854–867. doi:10.1109/HPCA51647.2021.00076; also *IEEE Micro* 42(4), 37–47 (2022), doi:10.1109/MM.2022.3163226 [V]
- Gupta, U., Elgamal, M., Hills, G., Wei, G., Lee, H., Brooks, D., et al. (2022). ACT: designing sustainable computer systems with an architectural carbon modeling tool. *Proc. 49th Int. Symp. Computer Architecture (ISCA)*, 784–799. doi:10.1145/3470496.3527408 [V]
- Haine, T., Nguyen, Q., Stas, F., Moreau, L., Flandre, D., Bol, D. (2017). An 80-MHz 0.4V ULV SRAM macro in 28nm FDSOI achieving 28-fJ/bit access energy with a ULP bitcell and on-chip adaptive back bias generation. *Proc. ESSCIRC 2017*, 312–315. doi:10.1109/ESSCIRC.2017.8094588 [V]
- Haine, T., Flandre, D., Bol, D. (2018). 8-T ULV SRAM macro in 28nm FDSOI with 7.4 pW/bit retention power and back-biased-scalable speed/energy trade-off. *Proc. IEEE S3S 2018*, 1–3. doi:10.1109/S3S.2018.8640170 [V]
- Ho, R. (2003). *On-chip wires: scaling and efficiency*. PhD dissertation, Stanford University. Full text from the Smart Memories project, https://smartmemories.stanford.edu/people/alum/pdf/0303_Ho_Wires.pdf [V]
- HewlettPackard. *cacti*. GitHub repository, mixed licences (CACTI 6.5 terms and a CACTI 7.0 BSD-style notice), read 2026-12-06. [V]
- HewlettPackard. *mcpat*. GitHub repository, BSD-style licence (2012), read 2026-12-06. [V]
- Höppner, S., Vogginger, B., Yan, Y., Dixius, A., Scholze, S., Partzsch, J., et al. (2019). Dynamic power management for neuromorphic many-core systems. *IEEE Trans. Circuits Syst. I* 66(8), 2973–2986. doi:10.1109/TCSI.2019.2911898 [V]
- Höppner, S., Yan, Y., Dixius, A., Scholze, S., Partzsch, J., et al. (2021). The SpiNNaker 2 processing element architecture for hybrid digital neuromorphic computing. arXiv:2103.08392v2 [V]
- Horowitz, M. (2014). 1.1 Computing's energy problem (and what we can do about it). *Proc. IEEE ISSCC 2014*, 10–14. doi:10.1109/ISSCC.2014.6757323 [V]
- Hu, Z., Buyuktosunoglu, A., Srinivasan, V., Zyuban, V., Jacobson, H., et al. (2004). Microarchitectural techniques for power gating of execution units. *Proc. ISLPED 2004*, 32–37. doi:10.1145/1013235.1013249 [V] (figures through Abdel-Majeed et al. 2013)
- Huang, W., Ghosh, S., Velusamy, S., Sankaranarayanan, K., Skadron, K., Stan, M. R. (2006). HotSpot: a compact thermal modeling methodology for early-stage VLSI design. *IEEE Trans. VLSI Syst.* 14(5), 501–513. doi:10.1109/TVLSI.2006.876103 [V]
- Im, J., Zheng, K., Chou, C., Zhou, L., Kim, J., Chen, S., et al. (2021). A 112-Gb/s PAM-4 long-reach wireline transceiver using a 36-way time-interleaved SAR ADC and inverter-based RX analog front-end in 7-nm FinFET. *IEEE J. Solid-State Circuits* 56(1), 7–18. doi:10.1109/JSSC.2020.3024261 [V]
- Jouppi, N. P., Kahng, A. B., Muralimanohar, N., Srinivas, V. (2012). CACTI-IO: CACTI with off-chip power-area-timing models. *Proc. ICCAD 2012*, 294–301. doi:10.1145/2429384.2429446 [V]
- Jouppi, N. P., Yoon, D. H., Ashcraft, M., Gottscho, M., Jablin, T. B., Kurian, G., et al. (2021). Ten lessons from three generations shaped Google's TPUv4i: industrial product. *Proc. 48th Int. Symp. Computer Architecture (ISCA)*, 1–14. doi:10.1109/ISCA52012.2021.00010 [V]
- Kahng, A. B., Li, B., Peh, L.-S., Samadi, K. (2009). ORION 2.0: a fast and accurate NoC power and area model for early-stage design space exploration. *Proc. DATE 2009*, 423–428. doi:10.1109/DATE.2009.5090700 [V]
- Kahng, A. B., Li, B., Peh, L.-S., Samadi, K. (2012). ORION 2.0: a power-area simulator for interconnection networks. *IEEE Trans. VLSI Syst.* 20(1), 191–196. doi:10.1109/TVLSI.2010.2091686 [V]
- Kahng, A. B., Lin, B., Samadi, K. (2010). Improved on-chip router analytical power and area modeling. *Proc. ASP-DAC 2010*, 241–246. doi:10.1109/ASPDAC.2010.5419887 [V]
- Kahng, A. B., Lin, B., Nath, S. (2012). Explicit modeling of control and data for improved NoC router estimation. *Proc. 49th Design Automation Conf. (DAC)*, 392–397. doi:10.1145/2228360.2228430 [V]
- Kahng, A. B., Lin, B., Nath, S. (2015). ORION3.0: a comprehensive NoC router estimation tool. *IEEE Embedded Syst. Lett.* 7(2), 41–45. doi:10.1109/LES.2015.2402197 [V]
- Keckler, S. W., Dally, W. J., Khailany, B., Garland, M., Glasco, D. (2011). GPUs and the future of parallel computing. *IEEE Micro* 31(5), 7–17. doi:10.1109/MM.2011.89 [V] (not read; no figure used)
- Lemaire, E., Cordone, L., Castagnetti, A., Novac, P.-E., Courtois, J., et al. (2023). An analytical estimation of spiking neural networks energy efficiency. *Neural Information Processing (ICONIP 2022)*, Lecture Notes in Computer Science, 574–587. doi:10.1007/978-3-031-30105-6_48; arXiv:2210.13107 [V]
- Li, S., Ahn, J. H., Strong, R. D., Brockman, J. B., Tullsen, D. M., Jouppi, N. P. (2009). McPAT: an integrated power, area, and timing modeling framework for multicore and manycore architectures. *Proc. 42nd IEEE/ACM Int. Symp. Microarchitecture (MICRO)*, 469–480. doi:10.1145/1669112.1669172 [V]
- Li, S., Ahn, J. H., Strong, R. D., Brockman, J. B., Tullsen, D. M., Jouppi, N. P. (2013). The McPAT framework for multicore and manycore architectures: simultaneously modeling power, area, and timing. *ACM Trans. Archit. Code Optim.* 10(1), 1–29. doi:10.1145/2445572.2445577 [V]
- Liao, W., He, L., Lepak, K. M. (2005). Temperature and supply voltage aware performance and power modeling at microarchitecture level. *IEEE Trans. Comput.-Aided Des.* 24(7), 1042–1053. doi:10.1109/TCAD.2005.850860 [V]
- McPAT validation figures as listed in a lecture deck on McPAT from the University of Texas at Austin, found through a web search, not identified further. [S]
- Moitra, A., Bhattacharjee, A., Kuang, R., Krishnan, G., et al. (2023). SpikeSim: an end-to-end compute-in-memory hardware evaluation tool for benchmarking spiking neural networks. *IEEE Trans. Comput.-Aided Des.* 42(11), 3815–3828. doi:10.1109/TCAD.2023.3274918 [V]
- Muralimanohar, N., Balasubramonian, R., Jouppi, N. (2007). Optimizing NUCA organizations and wiring alternatives for large caches with CACTI 6.0. *Proc. 40th IEEE/ACM Int. Symp. Microarchitecture (MICRO)*, 3–14. doi:10.1109/MICRO.2007.33 [V]
- Najm, F. N. (1994). A survey of power estimation techniques in VLSI circuits. *IEEE Trans. VLSI Syst.* 2(4), 446–455. doi:10.1109/92.335013 [V]
- ORION 2.0 / 3.0 licence: none found; a third-party mirror describes it as "not specified". [S]
- Parashar, A., Raina, P., Shao, Y. S., Chen, Y.-H., Ying, V. A., Mukkara, A., et al. (2019). Timeloop: a systematic approach to DNN accelerator evaluation. *Proc. IEEE ISPASS 2019*, 304–315. doi:10.1109/ISPASS.2019.00042 [V]; repository NVlabs/timeloop, BSD 3-Clause, read 2026-12-06 [V]
- Pfaff, D., Moazzeni, S., Gao, L., Chuang, M., Wang, X., Palusa, C., et al. (2019). A 56Gb/s long reach fully adaptive wireline PAM-4 transceiver in 7nm FinFET. *Proc. Symp. VLSI Circuits 2019*, C270–C271. doi:10.23919/VLSIC.2019.8778051 [V]
- Poulton, J. W., Dally, W. J., Chen, X., Eyles, J. G., Greer, T. H., Tell, S. G., et al. (2013). A 0.54 pJ/b 20 Gb/s ground-referenced single-ended short-reach serial link in 28 nm CMOS for advanced packaging applications. *IEEE J. Solid-State Circuits* 48(12), 3206–3218. doi:10.1109/JSSC.2013.2279053 [V]
- Poulton, J. W., Wilson, J. M., Turner, W. J., Zimmer, B., Chen, X., Kudva, S. S., et al. (2019). A 1.17-pJ/b, 25-Gb/s/pin ground-referenced single-ended serial link for off- and on-package communication using a process- and temperature-adaptive voltage regulator. *IEEE J. Solid-State Circuits* 54(1), 43–54. doi:10.1109/JSSC.2018.2875092 [V]
- Sarangi, S., Baas, B. (2021). DeepScaleTool: a tool for the accurate estimation of technology scaling in the deep-submicron era. arXiv:2102.10195 [V]
- Skadron, K., Stan, M. R., Huang, W., Velusamy, S., Sankaranarayanan, K., et al. (2003). Temperature-aware microarchitecture. *Proc. 30th Int. Symp. Computer Architecture (ISCA)*, 2. doi:10.1145/859618.859620 [V]
- Stillmaker, A., Baas, B. (2017). Scaling equations for the accurate prediction of CMOS device performance from 180 nm to 7 nm. *Integration* 58, 74–81. doi:10.1016/j.vlsi.2017.02.002 [V]
- Sultan, H., Chauhan, A., Sarangi, S. R. (2019). A survey of chip-level thermal simulators. *ACM Comput. Surv.* 52(2), 1–35. doi:10.1145/3309544 [V]
- Sun, C., Chen, C.-H. O., Kurian, G., Wei, L., Miller, J., Agarwal, A., et al. (2012). DSENT: a tool connecting emerging photonics with electronics for opto-electronic networks-on-chip modeling. *Proc. 6th IEEE/ACM Int. Symp. Networks-on-Chip (NOCS)*, 201–210. doi:10.1109/NOCS.2012.31 [V]
- Sze, V., Chen, Y.-H., Yang, T.-J., Emer, J. S. (2017). Efficient processing of deep neural networks: a tutorial and survey. *Proc. IEEE* 105(12), 2295–2329. doi:10.1109/JPROC.2017.2761740 [V]
- Thoziyoor, S., Ahn, J. H., Monchiero, M., Brockman, J. B., Jouppi, N. P. (2008). A comprehensive memory modeling tool and its application to the design and analysis of future memory hierarchies. *Proc. 35th Int. Symp. Computer Architecture (ISCA)*, 51–62. doi:10.1109/ISCA.2008.16 [V]
- Tyagi, K., Ma, K., Park, J., Razavi, B. (2026). A 64-Gb/s/pin 0.25-pJ/b single-ended short-reach PAM4 transceiver in 28-nm CMOS. *IEEE Solid-State Circuits Lett.* 9, 230–233. doi:10.1109/LSSC.2026.3721808 [V]
- uvahotspot. *HotSpot*. GitHub repository, permissive notice of the University of Virginia (2003–2015), read 2026-12-06. [V]
- Wei, D., Anand, T., Shu, G., Schutt-Ainé, J., Hanumolu, P. K. (2018). A 10-Gb/s/ch, 0.6-pJ/bit/mm power scalable rapid-ON/OFF transceiver for on-chip energy proportional interconnects. *IEEE J. Solid-State Circuits* 53(3), 873–883. doi:10.1109/JSSC.2017.2782082 [V]
- Wilton, S. J. E., Jouppi, N. P. (1996). CACTI: an enhanced cache access and cycle time model. *IEEE J. Solid-State Circuits* 31(5), 677–688. doi:10.1109/4.509850 [V]
- Wu, Y. N., Emer, J. S., Sze, V. (2019). Accelergy: an architecture-level energy estimation methodology for accelerator designs. *Proc. IEEE/ACM ICCAD 2019*, 1–8. doi:10.1109/ICCAD45719.2019.8942149 [V]
- Xi, S. L., Jacobson, H., Bose, P., Wei, G.-Y., Brooks, D. (2015). Quantifying sources of error in McPAT and potential impacts on architectural studies. *Proc. IEEE HPCA 2015*, 577–589. doi:10.1109/HPCA.2015.7056064 [V]
- Yahya, F. B., Patel, H. N., Boley, J., Banerjee, A., Calhoun, B. H. (2016). A sub-threshold 8T SRAM macro with 12.29 nW/KB standby power and 6.24 pJ/access for battery-less IoT SoCs. *J. Low Power Electron. Appl.* 6(2), 8. doi:10.3390/jlpea6020008 [V]
- Yan, Z., Bai, Z., Tang, K., Wong, W.-F. (2026). Reconsidering the energy efficiency of spiking neural networks inference from analytical perspectives. *IEEE Trans. Comput.-Aided Des.*, early access. doi:10.1109/TCAD.2026.3718799; arXiv:2409.08290 [V]
- Yik, J., Van den Berghe, K., den Blanken, D., Bouhadjar, Y., Fabre, M., Hueber, P., et al. (2025). The NeuroBench framework for benchmarking neuromorphic computing algorithms and systems. *Nat. Commun.* 16, 1545. doi:10.1038/s41467-025-56739-4 [V]
- Yin, R., Moitra, A., Bhattacharjee, A., Kim, Y., Panda, P. (2023). SATA: sparsity-aware training accelerator for spiking neural networks. *IEEE Trans. Comput.-Aided Des.* 42(6), 1926–1938. doi:10.1109/TCAD.2022.3213211 [V]


## Part 4. Deploying Spiking Networks

This part surveys what lies between a spiking network, as `snn` or a training framework defines it, and the image a neuromorphic machine loads. It covers five topics. The first is the formats by which networks travel. The second is the transformations that discretise and quantise them. The third is the combinatorial problems of dividing them among cores, placing the parts and routing their spikes. The fourth is how deployed systems are benchmarked, and the fifth is how a deployment is judged correct. It ends with four closing sections:

- what the design's §10 and its propositions P7 and P8 should become;
- the workloads and exact test cases a first implementation should be held to;
- what the infrastructure already holds;
- what the field lacks.

*Markers.* Each record in the references at the end carries one of three markers:

- **[V]** verified this session against Crossref, DataCite, arXiv, the publisher or the repository named;
- **[S]** known only from a secondary source;
- **[M]** from memory, with no DOI checked.

Each claim in the text carries one of three markers:

- **{txt}** the full text, documentation or source code was read;
- **{abs}** only the abstract, or a summary at that level, was read;
- **{mem}** it rests on memory.

Licences were read from each repository's licence file or from its package metadata on 2026-12-06.

### 4.1 Deployment as Two Maps and a Square

A deployment is the composite of two maps of different character.

**The semantic map.** It changes what the network computes:

- time is cut into steps;
- real numbers become fixed-point words;
- delays become slots;
- models the machine cannot execute are refused or rewritten.

Each step introduces an error. The question about it is analytic: how far can the deployed network's trajectory depart from the reference, and where can a spike appear or vanish?

**The combinatorial map.** It changes nothing of what the network computes and everything of what it costs:

- neurons are divided among cores, and the parts are placed on physical cores;
- spikes are given routes and the routes compressed into tables;
- memories are laid out.

Its questions are those of graph partitioning, quadratic assignment and Steiner trees. They are hard in general, and good answers are known to matter. The TrueNorth tool flow reduced the average hop distance of one sixteen-chip network by a factor of 24 by placement alone (Akopyan et al. 2015) {txt}.

**The square.** The design (§10.1) reads a deployment as physical computing's square, which commutes in two parts:

- the image run at the machine's arithmetic level (L1) against the quantised network, spike for spike;
- the quantised network against the reference (L0), within a tolerance.

This survey keeps the same division. The first part is a claim of identity, and its failure is a bug. The second is a claim of approximation, and its content is a bound or a statistical test. The literature rarely keeps the two apart. The most common report of a deployment is a task accuracy before and after, which confounds both parts and says nothing of where spikes differ (§4.6).

### 4.2 Interchange and Front Ends

#### 4.2.1 A Continuous-Time Graph: NIR

The Neuromorphic Intermediate Representation (Pedersen et al. 2024) is the one interchange format shared by several simulators and several machines.

**Graph and serialisation.** A network is a directed graph whose nodes are computational primitives with parameters, and whose edges join named, shaped output ports to input ports. Several edges into one port are summed element-wise {txt}. The paper defines eleven primitives and three higher-order ones:

- input and output;
- affine, linear and scale maps;
- convolution and flatten;
- delay;
- the integrator v̇ = R i;
- the leaky integrator τv̇ = (v_leak − v) + R i;
- the spike δ(i − θ);
- integrate-and-fire, leaky integrate-and-fire and the current-based LIF, built from those {txt}.

The repository's serialiser, in Python on h5py, writes HDF5 groups whose node types include `Affine`, `AvgPool2d`, `Conv1d`, `Conv2d`, `CubaLI`, `CubaLIF`, `Delay`, `Flatten`, `I`, `IF`, `Input`, `LI`, `LIF`, `Linear`, `Output`, `Scale`, `SparseConv2d`, `SumPool2d` and `Threshold` {txt}. The neuron primitives are given as differential equations with a threshold z = 1 when v > v_thr and a reset to v_reset {txt}. The current version is 1.0.8 under BSD-3-Clause {txt}.

**What NIR leaves to the importer.** The primitives carry no time step. Every importer chooses its own step, its integration scheme and the order of operations within a step. The paper's own experiments show that these choices matter:

- **A single LIF neuron.** Built in Norse and imported elsewhere, its spike times mostly coincide across platforms. Rockpool and Sinabs differ systematically because they integrate in a different order. Lava and Loihi 2 spike one step late, because Lava tests the threshold against the potential of step t − 1 {txt}.
- **A convolutional network on N-MNIST.** Seven simulators and four machines read it. The mean test accuracy was 97.7 % with a standard deviation of 0.9 % {txt}.
- **A recurrent network on the Braille task.** Agreement was "notably less consistent" {txt}. Part of the source table is garbled, so per-platform numbers are not quoted here.

The authors name three causes of the mismatches {txt}:

- the neuron's implementation, including the timing of spikes and resets and the discretisation;
- post-training quantisation, the only kind they used;
- the nondeterminism of asynchronous hardware (Speck, SpiNNaker2).

They also list what NIR does not hold: adaptive thresholds, gating, resonate-and-fire and compartments {txt}. Not every platform implements every primitive: Xylo has no IF neuron, and Rockpool and Xylo have no convolutions {txt}.

**Which platforms support it.** The project's documentation lists frameworks that both write and read NIR: hxtorch, Nengo, Norse, Rockpool, Sinabs, snnTorch, spikeforge and Spyx. jaxsnn, Lava-DL and SpiNNaker2 only read it {txt}.

*Remark.* NIR is a specification in continuous time with its discretisation left open. That is the right abstraction for exchange, and the wrong one for a claim of exactness. A deployment that begins from NIR must therefore record its own discretisation as data: the step, the propagator, the order of operations, whether the threshold comparison is strict, the reset rule and the refractory rule. Otherwise the reference L0 is not determined. The design's lowering pass 1 (§10.4) should make this record explicit (§4.7).

#### 4.2.2 Simulator-Neutral Interfaces

**PyNN.** PyNN (Davison 2008) is a Python interface common to several simulators {mem}. Populations, projections with connectors and standard cell types are written once and run on NEST, NEURON, Brian or, through vendor back ends, on SpiNNaker (sPyNNaker) and BrainScaleS-2 (pynn-brainscales) {mem}. Its licence is CeCILL-2.1 {txt}. A PyNN script is a program rather than a document, so reading it means running it in an environment that records what it builds. That is why the design rightly defers it.

**NeuroML 2 and LEMS.** These give model components a declarative, hierarchical form (Cannon et al. 2014) {mem}. They describe biophysical neurons better than deployed ones.

**Fugu.** Fugu (Aimone, Severa and Vineyard 2019) composes neural algorithms from bricks into a hardware-independent graph that back ends then realise {mem}. Its repository is BSD-3-Clause {txt}.

**Nengo.** Nengo and its Loihi back end compile networks of the Neural Engineering Framework {mem}. Their repositories carry a licence of their own that GitHub does not classify {txt}; I recall it as free only for non-commercial use {mem}.

#### 4.2.3 The Vendors' Toolchains

**Intel Loihi: Lava.** Lava is Intel's open framework {txt}. Its unit is the Process, which holds variables (state), ports and an interface, and whose behaviour is given by one or more ProcessModels, one per back end {txt}. Processes run concurrently and communicate only by messages over channels {txt}. ProcessModels are tagged by arithmetic: `floating_pt`, `fixed_pt` and `bit_accurate_loihi` {txt}.

The bit-accurate LIF model is the most precise public statement of a commercial neuromorphic datapath (§4.3.3). Lava's licence is split by directory {txt}:

- the core, processes and utilities are BSD-3-Clause;
- the compiler and runtime are LGPL-2.1-or-later.

The Loihi extension, with its NeuroCore sub-compiler, is distributed only to members of the Intel Neuromorphic Research Community, according to Intel's pages as a search returned them {abs}. Since 2025–2026 the Lava repositories' README states that all Lava repositories are archived pending a new SDK {txt}.

Before Lava there were two other routes to Loihi:

- NxSDK, Intel's earlier interface, closed (Lin, Wild, Chinya et al. 2018, *Computer*) {mem};
- NxTF, a Keras-derived compiler for deep convolutional SNNs, which reached 80 % resource utilisation across 16 Loihi chips for a 28-layer MobileNet (Rueckauer et al. 2022) {abs}.

Brian2Loihi emulates Loihi's arithmetic inside Brian (Michaelis et al. 2022) {mem}. Its repository is MIT {txt}.

**SpiNNaker.** The SpiNNaker toolchain is entirely Apache-2.0: sPyNNaker, PACMAN, SpiNNFrontEndCommon and SpiNNMan {txt}.

- **sPyNNaker** runs PyNN networks in real time on an event-based operating system (Rhodes et al. 2018) {abs}. Its throughput lies within a factor of two of the design target of 10,000 synaptic events per millisecond per core, and it is strongly dependent on topology. A cost model of connectivity and partitioning is part of the package {abs}.
- **SpiNNTools** maps a computational problem described as a graph to executables, data and routing tables (Rowley et al. 2019) {abs}.
- **PACMAN** holds the partitioner, placer, router, key allocator and routing-table compressors (Galluppi et al. 2012 describe its origin) {mem}; its algorithms are read in §4.4.

For SpiNNaker2 there is `py-spinnaker2` (Apache-2.0, on GitLab) {txt}. The older `rig` library (GPL-2.0) holds the Neighbour Exploring Router, a simulated-annealing placer and the ordered-covering table minimiser {txt}.

**IBM TrueNorth.** Its software ecosystem was never released publicly {mem}. Its published tool flow (Akopyan et al. 2015) is nonetheless the clearest account of mapping as an engineering discipline {txt}:

- **Corelets.** Programs are written in the Corelet language (Amir et al. 2013) as compositions of logical cores {txt}.
- **Compass.** They are simulated by Compass, which is one-to-one equivalent with the chip (Preissl et al. 2012) {txt}.
- **CPLACE.** They are placed by IBM's analytical VLSI placer.

The equivalence is a contract between hardware and software: "identical programs can be run on the chip and simulator" {txt}.

**SynSense.** SynSense's two lines each have their own toolchain.

- **Speck and DYNAP-CNN.** Sinabs (Apache-2.0) {txt} maps a convolutional network onto a chip of nine cores, each a convolution, a spiking activation and sum pooling. Weights are quantised to 8 bits {txt}. Each core has separate limits on kernel, neuron and bias memory. Layers are assigned to cores by a flow-graph method, which the documentation calls "edmonds" {txt}. The device library `samna` is distributed on PyPI as binary wheels only, with an Apache-2.0 licence expression in its metadata {txt}.
- **Xylo.** Rockpool (AGPL-3.0) {txt} trains and maps networks for Xylo. Its documentation fixes 8-bit input, recurrent and readout weights. Time constants become bit-shift decays, dash = ⌊log₂(τ/dt)⌋ with v ← v − (v ≫ dash), "not always perfect" for τ that is not a power of two {txt}. It also gives the devices' limits: XyloAudio 2 has 1000 hidden neurons, 8 outputs, two synaptic states and a maximum fan-out of 64 {txt}.

**BrainChip Akida.** MetaTF has four packages {txt}:

- `quantizeml`, for low-bit quantisation;
- `cnn2snn`, for conversion;
- `akida`, which includes a CPU implementation of the Akida processor IP;
- `akida-models`, a model zoo.

The examples are Apache-2.0 and the underlying library proprietary {txt}.

**BrainScaleS-2.** The software stack is LGPL-2.1 (hxtorch, pynn-brainscales) {txt}. It supports training with the hardware in the loop inside PyTorch, with surrogate gradients on membrane traces sampled from the chip, through hxtorch.snn (Spilger et al. 2023) {abs}. The operating system and API layers are described by Müller et al. (2022) {abs}. An analogue machine has no bit-exact L1, which is the design's own case of §6.9.

#### 4.2.4 Training Frameworks That Export

Networks trained by gradient descent now reach machines mostly through these frameworks, and increasingly through NIR. Table 4.1 gives their licences and NIR support.

*Table 4.1. Software for interchange, training and deployment: licence read on 2026-12-06 {txt}, and NIR support from the NIR documentation {txt}.*

| Software | Role | Licence | NIR |
|---|---|---|---|
| NIR, nirtorch | interchange | BSD-3-Clause | — |
| PyNN | simulator-neutral API | CeCILL-2.1 | — |
| Fugu | algorithm composition | BSD-3-Clause | — |
| Lava (core, proc) | framework, Loihi models | BSD-3-Clause | — |
| Lava (compiler, runtime) | framework | LGPL-2.1-or-later | — |
| Lava-DL (SLAYER, netx) | training, HDF5 export | BSD-3-Clause | reads |
| sPyNNaker, PACMAN, SpiNNMan | SpiNNaker toolchain | Apache-2.0 | — |
| py-spinnaker2 | SpiNNaker2 | Apache-2.0 | (SpiNNaker2 reads) |
| rig | SpiNNaker place and route, table minimisation | GPL-2.0 | — |
| snnTorch | training | MIT | reads, writes |
| Norse | training | LGPL-3.0 | reads, writes |
| SpikingJelly | training | Apache-2.0 | — |
| Sinabs | training, Speck | Apache-2.0 | reads, writes |
| Rockpool | training, Xylo | AGPL-3.0 | reads, writes |
| Spyx | training (JAX) | MIT | reads, writes |
| hxtorch, pynn-brainscales | BrainScaleS-2 | LGPL-2.1 | reads, writes (hxtorch) |
| akida (MetaTF) | Akida | proprietary; examples Apache-2.0 | — |
| Brian2 | simulator | CeCILL-2.1 | — |
| NEST | simulator | GPL-2.0 | — |
| Brian2Loihi | Loihi emulator | MIT | — |
| NeuroBench | benchmark harness | Apache-2.0 | — |
| Tonic | event datasets | GPL-3.0 | — |
| METIS | graph partitioning | Apache-2.0 | — |
| KaHIP | graph partitioning | MIT | — |
| KaHyPar | hypergraph partitioning | GPL-3.0 | — |
| Mt-KaHyPar | hypergraph partitioning | MIT | — |
| Elephant | spike-train analysis | BSD-3-Clause | — |
| PySpike | spike-train distances | BSD | — |
| NetworkUnit | statistical validation | BSD-3-Clause-style | — |

The training frameworks themselves are each documented:

- snnTorch (Eshraghian et al. 2023) {mem};
- SpikingJelly (Fang et al. 2023) {mem};
- Norse (Pehle and Pedersen 2021, a Zenodo record verified at DataCite) {mem};
- SLAYER (Shrestha and Orchard 2018) {mem};
- Spyx (Heckel and Nowotny 2024), JIT-compiled in JAX {mem}.

Lava-DL trains with SLAYER or Bootstrap and exports a platform-independent HDF5 description, which `netx` turns into Lava processes {txt}. Its quantisation helper rounds or floors to a step {txt}.

*Caveat.* AGPL-3.0 (Rockpool), GPL (NEST, KaHyPar, Tonic, rig) and LGPL (Norse, hxtorch, Lava's compiler) are compatible with use as outside references: a file a work produces, or a result compared against. They are not compatible with linking into the infrastructure's MIT core. METIS (Apache-2.0 since its re-release), KaHIP and Mt-KaHyPar (MIT), NIR and Lava's core (BSD-3), snnTorch and Spyx (MIT), Sinabs, SpikingJelly and the SpiNNaker toolchain (Apache-2.0) may sit behind the infrastructure's interfaces under CLAUDE.md §7.

### 4.3 Discretisation and Quantisation

#### 4.3.1 Exact Propagators and the Grid

For a neuron whose flow is linear between spikes, the state over a step of length h is mapped exactly by the exponential of the system's matrix (Rotter and Diesmann 1999) {mem}. A digital machine then needs only the decay factors e^{−h/τ}, and for current-based synapses the off-diagonal coupling, computed once. `snn` already integrates its linear models this way, exact to rounding {txt (snn README)}.

The remaining error of discretisation is the spike grid: a threshold crossing between grid points is registered at the next point. Two refinements address it, so that a coarse step need not cost spike-time accuracy:

- off-grid spike times with exact subthreshold integration (Morrison et al. 2007) {mem};
- their generalisation to globally time-driven simulators (Hanuschkin et al. 2010) {mem}.

Machines are on the grid. If the reference L0 is run at the machine's own step with exact propagators, discretisation contributes nothing to the square's second part except the grid, and the grid is shared. Discretisation and quantisation can then be judged apart:

- L0 at the machine's step against L0 at a fine step, for discretisation;
- L1 against L0 at the machine's step, for quantisation.

For models that are not linear, a declared integrator's step is the reference. Fixed-point solvers for the Izhikevich model were studied on SpiNNaker's ARM cores (Hopkins and Furber 2015) {abs}. At a 1 ms step and 32-bit fixed point, a second-order Runge–Kutta method (midpoint for speed, trapezoid for accuracy) was the best compromise. The paper also proposed:

- "explicit solver reduction", which merges the solver and the ODE into one formula;
- a correction of the lag that a threshold crossing between steps causes {abs}.

#### 4.3.2 The Order of Operations Within a Step

A step of a LIF neuron is a composition of five operations:

- decay;
- addition of the input;
- the threshold test;
- the reset;
- the refractory rule.

Platforms compose them differently. NIR's experiment of §4.2.1 found two systematic disagreements from this cause alone {txt}:

- the one-step lag of Lava and Loihi, whose threshold test reads the previous step's potential;
- the integration order of Rockpool and Sinabs.

The threshold test may be strict (v > θ, NIR's convention {txt}) or not. The reset may be to zero, to a declared value or subtractive. On the Braille task NIR compared subtractive and zero reset as different models, and the platforms disagreed more on the recurrent network than on the feed-forward one {txt}.

*Rationale.* The order of operations is a semantic choice. It is not a numerical one, and no refinement of the step removes it. Two networks that differ in it are different networks. The lowering pass must therefore record the order and the comparisons, and the reference L0 must use the same ones. Otherwise the second part of the square compares two different models and attributes their difference to quantisation.

#### 4.3.3 Fixed Point on Real Machines

**Lava's bit-accurate LIF.** The model, as written in Lava's source (`proc/lif/models.py`) {txt}, is specified as follows:

- **Widths.** The current u and voltage v are 24-bit signed integers held in int32. The decay constants du and dv are 12-bit unsigned. The bias has a 13-bit mantissa and a 3-bit exponent.
- **Decay.** Each step computes u ← sign(u·(4096 − du′)) · (|u·(4096 − du′)| ≫ 12), with du′ = du + 1 for the current. That is a multiplication by (4096 − du′)/4096 followed by truncation of the magnitude, that is, rounding toward zero.
- **Input.** Synaptic input is shifted left by 6 bits before it is added.
- **Overflow.** The current wraps modulo 2²⁴ ("wrapping around modulo 2 ** 23", as the comment puts it), while the voltage v = decay(v) + u + bias is clipped to ±(2²³ − 1).
- **Reset.** A spike resets v to 0.

The model therefore wraps during accumulation and saturates once per step, at the commit to the voltage. §4.3.7 shows why that arrangement keeps accumulation order-free.

**Xylo.** Its decay is the shift v ← v − (v ≫ dash) {txt}. The effective decay factor is α̂ = 1 − 2^{−dash}, which for τ/dt = 25 gives dash = 4 and α̂ = 0.9375 against α = e^{−1/25} ≈ 0.9608. This is not a small error to be bounded. It is a different time constant, τ̂ = −dt/ln α̂ ≈ 15.5 dt in place of 25 dt (computed here).

**Speck.** Weights are quantised to 8 bits {txt}.

**TrueNorth.** It integrates in integers: V_j(t) = V_j(t − 1) + Σ_i A_i(t) w_{ij} s_j^{G_i} − λ_j, with axon types selecting among four signed weights per neuron {txt}.

#### 4.3.4 Rounding

The choice of rounding changes a fixed-point solver's behaviour as much as the word length. Three modes appear on machines:

- **Round to nearest.** In a first-order recursion with no input it leaves a dead band: a state of magnitude up to about 1/(2(1 − α)) units of the last place does not decay (Jackson's analysis of limit cycles in recursive digital filters) {mem}.
- **Truncation of the magnitude toward zero.** This is Loihi's mode. It makes |Q(αv)| ≤ α|v|, so a state with no input decays to zero and no limit cycle exists. The price is a bias toward zero of up to one unit of the last place per step, which acts as an extra leak.
- **Stochastic rounding.** In fixed-point solutions of the Izhikevich model it gave consistently smaller spike-timing errors than both single-precision floating point and round-to-nearest fixed point (Hopkins et al. 2020) {abs}. A cheaper dither gave much of the benefit {abs}.

Overflow is the other classical danger. Two's-complement wrap in a recursion can sustain large oscillations (Ebert, Mazo and Taylor 1969) {mem}. Saturation suppresses them but makes addition non-associative (§4.3.7).

#### 4.3.5 Weights at Low Resolution

**Statistical networks.** For balanced networks resembling cortical circuits, a naive discretisation of normally distributed weights distorts rates, irregularity and correlations (Dasbach et al. 2021) {abs}. A discretisation that preserves the mean and variance of each neuron's total input leaves them unaffected {abs}. That is a statistical criterion, not a trajectory criterion, and the right one for networks whose function is their statistics.

**Trained networks.**

- Training with integer-only representations of weights, errors, gradients and dynamics cut memory by 73.78 % at a cost of 1.04 % in test error on DVS Gesture (Schaefer and Joshi 2020) {abs}.
- Q-SpiNN searches combinations of quantisation schemes, precisions and rounding modes for a Pareto-optimal trade of memory against accuracy (Putra and Shafique 2021) {abs}.
- Quantisation-aware training of a CNN before conversion gives better spiking accuracy (Sorbaro, Liu and Bortone 2020) {abs}.
- Trainable thresholds that adapt the quantisation of a spiking model during training were proposed against the latency of rate codes (Castagnetti, Pegatoquet and Miramond 2023) {abs}.

Hessian-aware schemes (Lui and Neftci 2021), schedules of the learning rate for quantised SNNs (Eshraghian et al. 2022) and frameworks for fast quantised SNNs (Li, Ma and Furber 2022) complete the picture {mem}.

*Remark.* All of this work measures a task's accuracy. None of it, as far as found, measures where the quantised network's spikes depart from the reference's, which is the design's question.

#### 4.3.6 Error Analyses

**P7's recursion.** The design's P7 is a contraction argument. Let e_t = v_t − v̂_t. While the spike histories agree, its recursion is

e_{t+1} = α e_t + (α − α̂) v̂_t + (α̂ v̂_t − Q(α̂ v̂_t)) + (I_t − Î_t).

Then |e_{t+1}| ≤ α|e_t| + ε_α V + ε_r + ε_I, so |e_t| ≤ (ε_α V + ε_r + ε_I)(1 − αᵗ)/(1 − α) < ē, as P7 states. The argument is correct. Four observations sharpen it:

1. **The dead band.** With ε_α = ε_I = 0 and ε_r = ½ unit of the last place, ē is exactly Jackson's dead band {mem}. P7 is therefore tight in its rounding term.
2. **The a posteriori form.** ε_I depends on the number of spikes arriving in a step. Its worst case, fan-in times the weight error, makes the bound useless for Brunel's network, whose neurons have in-degrees of hundreds. The recursion can instead be evaluated along the run, with the actual |v̂_t| and the actual arrivals K_t, as e_{t+1} ≤ α e_t + |α − α̂||v̂_t| + ε_r + K_t δ_w. That gives a bound per neuron and step that is computable exactly and far tighter.
3. **Threshold and delays.** A quantised threshold moves the comparison. Disagreement can then occur only where |v_t − θ| ≤ ē + |θ − θ̂|; P7 as written omits the threshold's error, though pass 2 of §10.4 quantises thresholds. Delays rounded to a slot are not small errors at all: an input moved by one step is not bounded by any ε_I. P7 needs delays exactly representable, or their rounding treated as a change of the network.
4. **Overflow and parameters.** A wrap (Lava's u) makes e_t of order 2²⁴, and a clip makes |Q(x) − x| unbounded by ε_r. P7 holds only on runs with neither, which the simulator must detect and report, as the design already asks for saturation (§4.1). A shift decay (Xylo) makes ε_α V/(1 − α) of the order of V itself, so the bound is vacuous. For such machines the parameter rounding should be moved into the reference network, as a reparametrisation (§4.7).

**Other analyses.**

- **The Alexiewicz norm.** Treating the LIF neuron as a quantiser in the Alexiewicz norm gives an error bounded by the threshold for reset-to-mod neurons, and a Lipschitz bound on how errors propagate (Moser and Lunglmayr 2024) {abs}. That is an analysis of the neuron as a signal quantiser, not of two discretisations of one neuron.
- **A model of polychronisation on SpiNNaker.** Comparing a published polychronisation model with its reproduction on SpiNNaker by a formal workflow of verification and validation (Trensch et al. 2018) {abs}, the authors concluded that "numerical accuracy is critically important, and even small deviations in the dynamics of individual neurons are expressed in the dynamics at network level" {abs}.
- **The cortical microcircuit.** At full scale, SpiNNaker matched NEST's accuracy at 0.1 ms despite its fixed point, but needed a slowdown of about 20 relative to real time to do so (van Albada et al. 2018) {abs}.

**After the first disagreement.** Here a bound on trajectories is no longer the right tool:

- balanced networks of spiking neurons can be chaotic, with positive Lyapunov exponents and measurable entropy production (Monteforte and Wolf 2010) {mem};
- networks of LIF neurons can be stable to small perturbations and unstable to perturbations of the size of a spike (Monteforte and Wolf 2012) {mem};
- in vivo, a single extra spike in rat cortex measurably perturbs the activity of the surrounding network (London et al. 2010) {mem}.

A quantised network and its reference will part, and the comparison after the parting must be statistical (§4.6).

#### 4.3.7 Saturating and Wrapping Accumulators

The design's §4.1 rests functional invariance on order-free accumulation. It notes that addition in ℤ/2ⁿ is order-free and that saturating addition is not associative. The machines read here show three ways of meeting the condition, each worth naming as a pattern the machine description can declare:

1. **Wrap during accumulation, saturate at commit (Loihi, by Lava's model).** Input is summed in a wrapping register, which is associative. The single non-associative operation, the clip of v, is applied once per step to the completed sum {txt}. The result is order-free even though saturation occurs. This refines P5's hypothesis: order-freedom holds if every non-associative operation is applied once per step to an order-free aggregate.
2. **Buffer as bits, integrate in a fixed order (TrueNorth).** The scheduler writes a 1 into a 16 × 256 SRAM at the row of the delivery tick and the column of the destination axon, leaving all other bits unchanged {txt}. At the tick the core reads the row and integrates the axons in a fixed order {txt}. "Although the order of spikes arriving from the network may vary due to network delays, core computation is deterministic within a tick due to the input buffers" {txt}. A consequence follows from the write rule: two spikes for the same axon in the same tick are merged by an OR, an idempotent operation. A mapping that would send two such spikes changes the network's meaning, and the deployment pass must refuse it or the semantics must declare it.
3. **Canonical order in software (`snn`).** Spikes of a window are merged in the order (time, gid) {txt (snn README)}.

**Delivery ticks.** TrueNorth adds a fourth condition that bears directly on mapping. A spike's delivery tick, carried in four bits, "needs to account for travel distance and maximum network congestion, and must be within the next 15 ticks after the spike generation" {txt}. Network nondeterminism is hidden at the destination by this rule {txt}. Functional invariance thus holds only if every route's worst-case latency under congestion is shorter than the delay assigned. P5's "no packet is lost and no step overruns" becomes, at deployment, a constraint on placement and routing that the mapper must certify (§4.7).

### 4.4 Partitioning, Placement and Routing

#### 4.4.1 The Structure of the Problem

**Partitioning.** A network to be mapped is a weighted directed hypergraph. Each neuron s is the source of a net whose pins are s and its targets. The net's weight is the rate r_s of s's spikes, from a reference run or declared. Each neuron carries a vector of resource demands:

- its share of the core's neuron slots;
- its incoming synapse memory;
- the axon or input-table entries it needs on each core it reaches;
- its output-table entries.

Partitioning assigns neurons to parts within every core's capacity in every dimension.

**The cost of communication.** It depends on how the machine delivers a spike to several cores, and there are three cases:

- **Unicast per destination core.** One packet is sent from the source's core to each core holding a target. The cost is Σ_s r_s Σ_{c ∈ D(s)} d(core(s), c), a sum of distances, and placement is exactly a quadratic assignment with traffic T_ij = Σ_{s ∈ i} r_s [j ∈ D(s)]. Spikes are counted once per destination core, not once per synapse. TrueNorth is a case: each neuron's packet names one target core (dx, dy) and one axon {txt}, so fan-out to several cores is made by duplicating neurons. Loihi is, I believe, another, its cores sending a separate message to each destination core {mem}.
- **In-network multicast.** A single packet is replicated at routers along a tree. The cost is r_s times the number of links in the tree. With routes free it is bounded below by the rectilinear Steiner minimal tree on the placed pins. SpiNNaker is the case: its routers replicate packets by key and mask {abs; mem}.
- **Broadcast within a region.** Some machines deliver to every core of a region. Cost is then per region and independent of placement within it.

The first case is a quadratic assignment and the second a hypergraph placement problem of the kind VLSI placement solves. Treating the second as the first overcounts the cost of every fan-out. A lower bound on the first, such as Gilmore–Lawler, is therefore not a lower bound on the second (§4.8, test case P-3).

**Time.** Synchronous machines need every spike of a step delivered before the step's barrier or tick, or, on TrueNorth, before its delivery tick. Mapping is therefore constrained in latency as well as optimised in energy. The step's critical path also includes the slowest core's update, so load balance enters the objective even when communication is cheap.

#### 4.4.2 Graph and Hypergraph Partitioning

**Graph bisection.** Two heuristics underlie most later partitioners:

- Kernighan and Lin's swap heuristic (1970) {mem};
- Fiduccia and Mattheyses's linear-time single-vertex moves with gain buckets (1982) {mem}.

**Multilevel partitioning.** Karypis and Kumar's multilevel scheme (1998) coarsens by matching, partitions the coarsest graph, and refines while uncoarsening {mem}. It is METIS, Apache-2.0 {txt}. The same scheme for hypergraphs in VLSI is hMETIS (Karypis et al. 1999) {mem}.

**The current state of the art.**

- KaHIP's balanced partitioning (Sanders and Schulz 2013) {mem}, under MIT {txt};
- KaHyPar's high-quality hypergraph partitioning (Schlag et al. 2022) {mem}, under GPL-3.0 {txt};
- Mt-KaHyPar's parallel successor, under MIT {txt}.

**The right metric.** Multicast communication is measured by the connectivity metric Σ_e w_e (λ_e − 1), where λ_e is the number of parts a net touches. The edge cut does not measure it. Çatalyürek and Aykanat (1999) showed that the connectivity metric models exactly the communication volume of parallel sparse matrix–vector multiplication {mem}. Spike delivery to cores is the same structure: a neuron sends one message to each other part holding targets.

**Spectral methods.** These partition by the Fiedler vector, the eigenvector of the Laplacian's second-smallest eigenvalue (Fiedler 1973; Pothen, Simon and Liou 1990) {mem}. They are elegant and exact on paths and cycles, which makes them good checks. But they handle capacities in several dimensions only through recursive bisection with balancing, and are rarely the best on irregular graphs {mem}.

#### 4.4.3 Mappers Written for Spiking Networks

A literature of mappers written for spiking networks has grown since 2016. Its methods are standard partitioning and placement heuristics. Its evaluations use cost models and hardware models of the authors' own. Table 4.2 summarises what was read.

*Table 4.2. Mappers for spiking networks. Results are the authors' own, relative to their own baselines.*

| Mapper | Partition | Place | Objective | Reported | Read |
|---|---|---|---|---|---|
| PSOPART (Das et al. 2018) | particle swarm | — | spikes on the interconnect | lower energy and latency than PACMAN on CARLsim and Noxim | {abs} |
| SpiNeMap (Balaji et al. 2020) | heuristic clustering (SpiNeCluster) | metaheuristic (SpiNePlacer) | energy, latency | −45 % energy, −21 % latency against the best prior | {abs} |
| NEUTRAMS (Ji et al. 2016) | network transformation under hardware constraints | — | fit to crossbars | — | {mem} |
| DFSynthesizer (Song et al. 2022) | clusters fitting crossbars | scheduling on a synchronous dataflow graph | throughput guarantee | tighter guarantee than prior mappers, 10 programs | {abs} |
| NeuroXplorer (Balaji et al. 2021) | template-based exploration | — | energy, throughput, latency, ISI distortion, spike disorder | framework | {abs} |
| SNEAP (Li et al. 2020) | METIS | simulated annealing on NoC hops | energy, latency | 418× faster than SpiNeMap; −23 % energy, −51 % latency | {abs} |
| EdgeMap (Xue et al. 2023) | streaming, after FENNEL, gain with penalty x² | NSGA-II on a mesh of 4 × 4 cores | communication cost and energy | −57 % energy, −58 % communication against SpiNeMap; 1225× faster | {txt} |
| Jin et al. 2023 | — | Hilbert curve, then force-directed | energy, latency, congestion | evaluated at 4 billion neurons | {abs} |
| SNN-PP (Urgese et al. 2018) | profiled partition | placement on SpiNNaker | packet traffic | up to 96× less traffic for the cortical microcircuit | {abs} |
| Loihi compiler (Lin et al. 2018, PLDI) | greedy, power-aware | — | energy | "a poor neuron-to-core mapping can incur significant energy costs" | {abs} |

EdgeMap's paper states its model completely {txt}:

- each cluster occupies one core of 256 neurons and 64K synapses;
- energy is e_s per spike processed plus e_w per hop, with e_s = 1 and e_w = 0.1;
- communication cost is spikes times Manhattan distance between clusters, a unicast model;
- evaluation is in a Noxim-based cycle-accurate simulator, with networks trained in CARLsim.

Its baselines' own methods were re-implemented in that model {txt}:

- SpiNeMap: Kernighan–Lin partitioning, particle swarm placement;
- SNEAP: METIS, simulated annealing;
- DFSynthesizer: greedy partitioning, local search;
- NEUTRAMS: Kernighan–Lin, sequential placement.

*Remark.* No paper in this line reports a lower bound or an optimality gap, and no two share a set of instances. A reported "−57 % against SpiNeMap" says how two heuristics compare under one author's model of one machine. It does not say how far either is from the best mapping. DFSynthesizer's guarantee is of throughput under a schedule, not of the mapping's optimality {abs}.

#### 4.4.4 Placement as Quadratic Assignment

**The problem.** Placing parts on cores so as to minimise traffic times distance is Koopmans and Beckmann's quadratic assignment problem (1957) {mem}. It is NP-hard, and no polynomial algorithm approximates it within any constant factor unless P = NP (Sahni and Gonzalez 1976) {mem}.

**Lower bounds.**

- **Gilmore–Lawler** (Gilmore 1962; Lawler 1963) pairs each facility with each location by the least scalar product of their off-diagonal rows, then solves a linear assignment {mem}. It is cheap, valid for any matrices, and weak on large or homogeneous instances {mem}.
- **Eigenvalue bounds** (Finke, Burkard and Rendl 1987) and the **projection bound** (Hadley, Rendl and Wolkowicz 1992) are stronger on symmetric instances {mem}.
- **Semidefinite and reformulation-linearisation bounds** are stronger again and costly (Anstreicher 2003, a review) {mem}.

QAPLIB is the standard library of instances (Burkard, Karisch and Rendl 1997) {mem}.

**Mapping onto networks.** Mapping tasks onto processor networks has its own line:

- Bokhari's mapping problem (1981) {mem};
- topology mapping for MPI by recursive bisection, greedy growth and reverse Cuthill–McKee orderings (Hoefler and Snir 2011) {mem};
- energy-aware branch-and-bound mapping onto tiled networks on chip (Hu and Marculescu 2003) {mem};
- bandwidth-constrained mapping with traffic split over paths (Murali and De Micheli 2004) {mem}.

**Placement as VLSI wirelength minimisation.** The TrueNorth flow treated placement in this way {txt}. Its wirelength function is a weighted sum of Manhattan distances for nets within a chip. For nets crossing chips it adds a large penalty E times the number of chip boundaries crossed. It is minimised subject to the number of cores per tile, the weight of each edge being proportional to its spikes. Minimising it is "equivalent to minimizing active communication power" {txt}.

IBM's analytical placer CPLACE was run with four global placement algorithms, and the shortest result taken {txt}:

- multilevel partitioning-driven;
- analytical constraint generation;
- hierarchical quadratic placement after Vygen;
- force-directed.

For grid classifier B, a sixteen-chip network on a 4 × 4 board, the results were {txt}:

- the average static hop distance fell by a factor of 24, to 6.7;
- static cross-chip routes fell by a factor of 55;
- the maximum spike traffic on a port fell from about 10,000 to 2,500 spikes per tick.

The authors note that minimum wirelength also reduces the worst-case travel time by relieving congestion {txt}. The problems are "easily ported into the placement bookshelf contest formats" {txt}. That is an invitation, never taken up in the literature found, to benchmark spiking-network placement on VLSI placers.

**rig's annealing placer.** It minimises "the weighted sum over all nets of bounding-box size", with the cooling schedule of VPR (Betz and Rose 1997) {txt}. Its alternatives are Hilbert-curve, breadth-first and reverse Cuthill–McKee sequential placers {txt}. The bounding box of a net is the standard surrogate for its Steiner tree.

**PACMAN's placer.** By its docstring, it "places the vertices keeping ones for an ApplicationVertex together", chip by chip within each chip's cores and SDRAM {txt}.

#### 4.4.5 Multicast Routes as Steiner Trees

**Rectilinear Steiner trees.** With in-network multicast on a mesh, a source's tree spans its core and its destination cores. Its least length is a Steiner tree in the mesh graph. Hanan (1966) showed that a rectilinear Steiner minimal tree exists on the grid of the pins' coordinates {mem}. On a fault-free mesh the graph Steiner tree therefore equals the rectilinear Steiner minimal tree (RSMT) of the placed pins. Its properties:

- computing it is NP-complete (Garey and Johnson 1977) {mem};
- the rectilinear minimum spanning tree is at most 3/2 times as long (Hwang 1976) {mem}, so ⌈(2/3)·RMST⌉ is a polynomial lower bound;
- half the perimeter of the pins' bounding box (HPWL) is another lower bound;
- the number of destination cores other than the source's is a third.

**Algorithms.**

- For graph Steiner trees: Kou, Markowsky and Berman's 2-approximation (1981), Robins and Zelikovsky's 1.55 (2005), and Byrka et al.'s ln 4 + ε (2013) {mem}.
- For the rectilinear case: FLUTE's lookup tables, optimal for small nets and fast for large (Chu and Wong 2008) {mem}.
- If every destination must be reached by a shortest path, as dimension-order routing and latency both suggest, the tree is a rectilinear Steiner arborescence. This problem is NP-complete (Shi and Su 2005) and has a 2-approximation (Rao et al. 1992) {mem}. An arborescence is never shorter than the RSMT, so the RSMT's lower bounds remain valid.

**SpiNNaker's multicast routes.** Generating multicast routes for SpiNNaker is NP-complete. Navaridas et al. (2015) proposed algorithms exploiting the triangular torus and selective multicast at hardware level, which "reduce significantly the pressure exerted onto the interconnection infrastructure" {abs}. rig's implementation of their Neighbour Exploring Routing searches within a radius, 20 by default ("arbitrarily chosen"). It routes around broken links by A*, does not consider congestion or table usage, and reduces to longest-dimension-first routing at radius zero {txt}. PACMAN's application router builds its paths by `longest_dimension_first` {txt}.

**Deadlock.** Multicast trees can deadlock where unicast does not. The design's §7.8 already requires the channel dependency graph, multicast branches included, to be acyclic. Classical deadlock-free multicast for wormhole meshes (Lin, McKinley and Ni) is recalled but not checked here {mem}.

#### 4.4.6 Routing Tables and Their Compression

**Population-based routing.** SpiNNaker routes by key and mask in a ternary CAM of fixed size per chip. I recall 1024 entries {mem}. Population-based routing allocates keys so that one entry covers a whole population, or a part of it, rather than one entry per neuron (Davies et al. 2012) {mem}. Partitioning and key allocation are therefore coupled. A part whose neurons hold a contiguous, aligned block of keys costs one entry per router its tree turns at. A packet that matches no entry is routed straight on by default {mem}, so straight segments cost nothing.

**Ordered covering.** rig's ordered covering states the algebra exactly {txt}:

- an entry is a 32-bit key, a 32-bit mask and a route;
- "only the highest priority entry which matches a packet is used";
- merging two entries with the same route makes a new one with X wherever they differ;
- merges are allowed only if no source entry becomes hidden beneath a less general one, and no new entry is inserted above a more general one so as to hide an entry within it.

These rules keep the minimised table functionally equivalent when the original was orthogonal or sorted by generality {txt}.

**Compressors in PACMAN and on chip.** PACMAN holds three compressors and a checker of compression {txt}:

- ordered covering;
- a pair compressor, with flags for whether the result may be order-dependent;
- a ranged compressor.

Mundy, Heathcote and Garside (2016) moved minimisation onto the chips. They reported a speed-up of 64.5 in one benchmark and of 2.8 in a harder one combining on- and off-chip minimisation; this rests on the authors' group page as a search returned it {abs}.

*Remark.* Routing-table minimisation is two-level logic minimisation of a multiple-output function with don't-cares, and order-exploiting minimisation is its priority-encoded variant. apodeixis's `boolean` finds every minimal sum of prime implicants exactly. That is infeasible on 32-bit keys, but exact on the small tables of a test, so it can serve as the check of a heuristic compressor.

#### 4.4.7 Many Chips

Communication between chips is far dearer than within one. On TrueNorth, merging 32 buses into one followed by twofold serialisation cuts boundary bandwidth by a factor of 64. With the more than tenfold disparity in frequency between the internal network and the I/O pads, "the spike bandwidth is over 640 times lower at the chip boundary than internal to the chip" {txt}.

Three formulations follow. Each is a special case of a hierarchical distance matrix in the quadratic assignment, or of a hierarchical partition:

- TrueNorth's placer's off-chip penalty E;
- SpiNNaker's boards and their Ethernet chips;
- BrainScaleS's wafer.

Partitioning first among chips, by the connectivity metric with chip capacities, and then within chips is the standard hierarchical approach {mem}. It is exact only if the costs separate.

### 4.5 Benchmarking

#### 4.5.1 NeuroBench

NeuroBench (Yik et al. 2025) is a community framework in two tracks {txt}:

- an **algorithm track**, independent of hardware;
- a **system track**, dependent on hardware.

**Algorithm-track metrics.** These assume digital time-stepped execution {txt}:

- footprint in bytes;
- connection sparsity;
- activation sparsity;
- synaptic operations, counted dense, as effective MACs for non-binary activations and as effective ACs for binary ones;
- the model execution rate, declared by the solution.

**Algorithm-track tasks and correctness measures.** {txt}

| Task | Data | Correctness |
|---|---|---|
| Keyword few-shot class-incremental learning | MSWC | accuracy |
| Event-camera object detection | Prophesee 1-megapixel automotive | COCO mAP |
| Primate motor prediction | primate reaching | R² |
| Chaotic function prediction | Mackey–Glass | sMAPE |

**The system track.** It measures correctness, timing and efficiency, power and energy being "first-order metrics" {txt}. Its acoustic scene classification task separates three measurements:

- idle power, with the model loaded;
- active power;
- dynamic power, active less idle.

The task compared an Arduino Nano 33 BLE with Xylo Audio 2. Xylo used 60.9 times less dynamic inference power and 33.4 times less dynamic inference energy {txt}. The paper itself flags that the CPU figure covers the whole board and the Xylo figure only the ASIC {txt}.

A QUBO benchmark (maximum independent set) compared simulated annealing and tabu search on a CPU with simulated annealing on Loihi 2 at fixed timeouts, reporting the gap to the best known solution and energy {txt}. Loihi 2 found feasible solutions to workloads four times larger at timeouts of 10 ms or less, and drew 37.24 times less power than the best CPU solver. At timeouts of 10 s or more, CPU tabu search gave the lowest gap {txt}.

NeuroBench's guidance has three parts {txt}:

- power and energy are reported in every run;
- pre- and post-processing are included;
- the method of measurement is documented, so that differing system boundaries can be put in context.

The harness is Apache-2.0 {txt}.

#### 4.5.2 Other Benchmarks and the Accounting of Energy

**Calls for benchmarks.** Davies (2019) argued for benchmarks for progress in neuromorphic computing {mem}. Ostrau et al. (2022) proposed a suite from low-level characterisation to applications, with an energy model that predicts a network's energy on a platform without access to it {abs}. Their model puts current neuromorphic systems "at least four orders of magnitude less efficient" than the brain, two to three remaining even with modern processes {abs}.

**Single applications across platforms.**

- An insect-inspired classifier was compared across three platforms (Diamond, Nowotny and Schmuker 2016) {mem}.
- Keyword spotting on Loihi was compared with a CPU, a GPU, a Jetson TX1 and a Movidius stick, Loihi winning on energy per inference (Blouw et al. 2019) {abs}.

**Accounting for memory.** Dampfhoffer et al. (2023) showed that many claims of spiking efficiency omit memory accesses or compare against naive ANN hardware {abs}. Accounting for data reuse and sparsity, integrate-and-fire SNNs compete with efficient ANN accelerators only at very high sparsity: between 0.15 and 1.38 spikes per synapse per inference, depending on the ANN implementation {abs}. Compute-in-memory evaluation tools have since appeared, such as SpikeSim (Moitra et al. 2023) {mem}.

**The cortical microcircuit.** The microcircuit of Potjans and Diesmann (2014) has become a systems benchmark for large simulations. It has about 77,000 to 80,000 neurons and 0.3 billion synapses, representing about 1 mm² of early sensory cortex {abs}.

| Platform | Reported | Read |
|---|---|---|
| SpiNNaker (van Albada et al. 2018) | NEST's accuracy at a slowdown of about 20 | {abs} |
| SpiNNaker (Rhodes et al. 2020) | hard real time, 10 s in 10 s; energy per synaptic event 10 times below HPC and comparable to GPUs | {abs} |
| GPU, GeNN on a V100 (Knight and Nowotny 2018) | about 0.5 times real time; energy to solution and per synaptic event up to 14 times below SpiNNaker or CPU clusters | {abs} |
| GPU, NeuronGPU (Golosio et al. 2021) | microcircuit and balanced networks | {abs} |
| One conventional compute node (Kurth et al. 2022) | faster than real time | {abs} |

These results move with software and hardware generations. They are a moving baseline, not a fixed one.

#### 4.5.3 Fair Reporting of Energy

From these sources a report of energy is comparable only if it states seven things:

1. the system boundary: chip, board or system, with host and I/O included or not (NeuroBench's own caveat) {txt};
2. idle, active and dynamic power separately, with the model loaded for idle {txt};
3. the energy per unit of work in the units that matter: per inference, per synaptic event or per simulated second, with the work counted at the reference (§4.5.1's synaptic operations) {txt};
4. memory traffic, which dominates in many accelerators {abs};
5. the operating point: voltage, frequency and process;
6. the time to solution or the real-time factor beside the energy, since slowing a system to gain accuracy trades the two (van Albada et al. 2018) {abs};
7. the accuracy or correctness reached at that energy.

Two of these are the design's own: the energy measure as a linear functional of counted events (P3), and its interval (P4). They answer items 3 and 5 by construction. Item 1 becomes a declared boundary in the machine description.

### 4.6 The Correctness of a Deployment

#### 4.6.1 Four Levels of Agreement

A deployed network can agree with its reference at four levels:

1. **bit for bit**, in every state and every step;
2. **spike for spike**;
3. **statistically**, in rates, irregularity, correlations and spectra;
4. **in the task**, by accuracy or another measure of correctness.

The first two are claims of identity and can be decided. The third is a claim about distributions and needs a test with stated power. The fourth is the weakest. As NIR's results show, platforms whose spikes differ can reach nearly equal accuracy {txt}. Spiking networks trained for a task are often robust to exactly the disagreements a deployment introduces, which is good for use and uninformative for verification.

#### 4.6.2 Spike-Train Distances

**The van Rossum distance** (van Rossum 2001) convolves each train with a causal exponential of time constant τ and takes the L² distance {mem}. With D² = (1/τ)∫(f − g)² dt it has two exact values, checked numerically here:

- a spike shifted by Δ gives D² = 1 − e^{−Δ/τ};
- an unmatched spike gives D² = ½.

τ interpolates between coincidence detection (τ → 0) and a comparison of rates (τ → ∞) {mem}. For trains of exponentials it has a closed form in sums over pairs of spikes. It is therefore exact and O(nm) without numerical integration, or O(n + m) by a recursion {mem}.

**The Victor–Purpura distance** (Victor and Purpura 1996, 1997) is an edit distance with three operations {mem}:

- inserting or deleting a spike, at cost 1;
- moving a spike by Δ, at cost qΔ.

It is computed by dynamic programming in O(nm). For two single spikes Δ apart it is min(qΔ, 2), and between trains of n and m spikes it is at least |n − m|.

**Further distances.**

- Schreiber et al.'s correlation-based measure of reliability (2003) {mem};
- Kreuz et al.'s ISI and SPIKE distances, which have no time-scale parameter (2013) {mem};
- the SPIKE-synchronisation measure;
- PySpike, which implements the last two (Mulansky and Kreuz 2016) {mem}, under a BSD licence {txt}.

Elephant (BSD-3-Clause) implements van Rossum, Victor–Purpura and Schreiber {mem; licence txt}.

*Remark.* For the square's first part (L1 against the quantised network), any distance is superfluous: equality is decided. For its second part, a distance is only a summary. Before the first disagreement it is zero. After it, the distance grows with the divergence that chaos guarantees (§4.3.6), at a rate set by the network, not by the deployment. A threshold on a spike-train distance is therefore not a well-posed tolerance for a chaotic network. The tolerance should be stated on distributions.

#### 4.6.3 Statistical Validation

Gutzen et al. (2018) argued for standardised statistical tests of equivalence between a network and its reproduction on the level of population activity {abs}. They demonstrated an iterative workflow of validation between a spiking model and its reproduction on SpiNNaker, with a Python library of tests {abs}. That library is NetworkUnit, BSD-3-Clause-style {txt}.

Their companion paper (Trensch et al. 2018) gave a terminology of verification and validation and a formal workflow for substantiating a model where no experimental data exist {abs}. Pauli et al. (2018) showed how a published model's results depended on details of its numerics when they reproduced polychronisation {mem}.

`snn` already computes the statistics such tests compare {txt (snn README)}:

- each neuron's rate, CV and LV;
- Fano factors;
- Golomb's synchrony χ;
- correlations of counts;
- the population spectrum.

What it does not yet have is the two-sample test between two runs, with its power at the run's length, which tyche's testing holds the pieces of (§4.9).

### 4.7 What the Design's Deployment Should Be

The design's §10 and its propositions P7 and P8 stand in their structure. The following confirms, corrects and extends them.

1. **Confirm the square's two parts (§10.1), and add a third stage between them.** Parameter rounding (decays, thresholds, weight scales) is a reparametrisation, not a perturbation, wherever it is large: shift decays, 8-bit weights. State rounding is a perturbation. The square should therefore be L0 → L0′ → L1:
   - L0′ is the reference model with the image's parameters in exact or double arithmetic;
   - the step L0′ → L1 carries only state rounding, wrap and saturation, which P7 bounds;
   - the step L0 → L0′ carries the change of parameters, compared statistically or by the task.

   Without the middle stage, P7 is vacuous on machines with shift decays (§4.3.6), and every disagreement is attributed to "quantisation" without saying which kind.
2. **Make discretisation a record (§10.4, pass 1).** Record the step, the propagator, the order of operations within a step, the strictness of the threshold comparison, the reset rule and the refractory rule as data. Run L0 with the same record. NIR carries none of these (§4.2.1), and the disagreements NIR's authors found are of this kind (§4.3.2). The NIR reader at the edge must refuse to choose them silently.
3. **Correct P7 in four places.**
   - Add the threshold's error: disagreement is possible only where |v_t − θ| ≤ ē + |θ − θ̂|.
   - Require delays to be exactly representable, or treat their rounding as a change of network (L0′).
   - State that P7 holds only on runs with no wrap and no clip, the simulator counting both.
   - Give, beside the a priori ē, its a posteriori form along the run: e_{t+1} ≤ α e_t + |α − α̂||v̂_t| + ε_r + K_t δ_w, with K_t the actual arrivals. The a priori bound with worst-case fan-in is useless on Brunel's network. The a posteriori one is computable per neuron and step and is the right object for the check.

   For the current-based neuron, the extension "by the same argument on its triangular system" is right, and its exact form is componentwise: ē = (I − |A|)^{−1} b, with A the 2 × 2 propagator and b the per-step error vector. For non-linear models the contraction becomes a Lipschitz constant L, which may exceed 1, so the bound grows geometrically with the horizon and must be stated with it.
4. **State the comparison after the first disagreement as a test (§10.7).** The fourth condition of admission ("the quantised network keeps within its declared tolerance of L0") should be a two-sample statistical test on declared statistics: rates, CV and LV, Fano factors, χ, spectra, and van Rossum distances between runs of the same network under different seeds as the null. It needs a stated power at the run's length, with a verdict of pass, fail or undecidable, after the manner of kinesis's detectors. For trained networks the task's accuracy is added, never substituted. The stimulus must be identical: L0's input spike trains, or its keyed random streams, are fed to the image.
5. **Use the connectivity metric for partitioning (§10.5, step 1).** Partition by Σ w_e (λ_e − 1) over nets from each neuron to its targets, not by edge cut, with capacities in every dimension: neurons, synapse memory, input-table entries, output-table entries. The working tree on 2026-12-06 holds, uncommitted, a calx decision (0022, "accepted, provisionally") that does exactly this, with k-way Fiduccia–Mattheyses on the connectivity gain and exact branch and bound for up to 24 vertices {txt}. Key allocation in aligned blocks, as SpiNNaker's population routing does, should be part of the partition's output, since it fixes the routing tables' size.
6. **Declare the cost model by the machine's delivery (§10.5, step 2).**
   - For machines that unicast per destination core, the quadratic assignment Σ T_ij d(σ(i), σ(j)) is exact, with T_ij counted once per spike per destination core, and the Gilmore–Lawler bound is a valid lower bound.
   - For machines with in-network multicast, the cost of a source is r_s times its tree length, and placement minimises Σ_s r_s RSMT(placed pins), with HPWL as the usual surrogate (rig, TrueNorth). There the Gilmore–Lawler bound on the unicast quadratic assignment is not a lower bound and must not be reported as one: on a 3 × 3 mesh it gives 12 where the true optimum is 8 (§4.8, P-3).
   - The machine description should declare the delivery mode, and the mapper choose the objective from it.
7. **Strengthen P8.** P8's bound, E_comm ≥ e_hop⁻ Σ_s r_s |D(s) \ {core(s)}|, is valid for every placement, since each destination core needs a link into it. It is the right bound for a fixed partition with free placement. For a fixed placement there is a stronger bound per source: E_comm ≥ e_hop⁻ Σ_s r_s · max(|D′(s)|, HPWL(s), ⌈(2/3)·RMST(s)⌉), where D′(s) are the destination cores other than the source's and RMST is computed on the placed pins (Hanan; Hwang). Ejections into cores should be counted apart from link traversals, at their own coefficient. The Gilmore–Lawler clause of P8 should be restricted to unicast machines, and supplemented there by the eigenvalue bound (Finke, Burkard and Rendl), which is cheap on the symmetric distance matrices of meshes.
8. **Add latency as a constraint of mapping (§10.5, step 5).** P5's hypothesis "no packet is lost and no step overruns" must be discharged by the mapper, not merely observed in simulation. Every route's worst-case latency under the step's traffic must be shorter than the step on barrier or tick machines, or than the assigned delay on TrueNorth-like machines (§4.3.7). Where a bound cannot be proved, the simulator at L2 or L3 measures the margin and the deployment reports it.
9. **Refuse merges that change meaning (§10.4, pass 4).** On machines whose input buffers OR coincident spikes, two sources reaching one axon at one step are merged. Legalisation must refuse or rewrite such a network.
10. **Pass compression through a checker (§10.5, step 3).** Route by Steiner heuristics, or arborescences when shortest paths are required. Count table entries per router as a capacity. Compress by ordered covering with its two rules, and check every compressed table against the original on all keys the network uses. PACMAN's own checker is the precedent {txt}. Exact two-level minimisation (apodeixis) serves as the check on small tables.
11. **Report the gap (§10.5, step 5).** Report every mapping with its lower bound and its gap. No published mapper does so (§4.4.3). This would be the bridge's most distinctive contribution.

### 4.8 Benchmark Workloads and Test Cases

#### 4.8.1 Workloads

*Table 4.3. Workloads for the bridge's `benchmarks` module. A dataset is fetched into `data/cache/`, never committed.*

| Name | Size | Source | Licence | Tests |
|---|---|---|---|---|
| Brunel's network (Brunel 2000) | 12,500 neurons, 15.6 M synapses, about 590 M events per simulated second at 38 Hz in `snn` | `snn` | MIT (the infrastructure) | partition and placement at scale; P7 a posteriori; statistics after divergence |
| Cortical microcircuit (Potjans and Diesmann 2014) | about 77,000 to 80,000 neurons, 0.3 billion synapses | the published model, re-implemented from its description | model free to re-implement; the NEST implementation GPL {mem} | a systems benchmark with published SpiNNaker, GPU and NEST results (§4.5.2); multi-chip partitioning |
| Synfire chain | declared | `snn` | MIT | delays and their slots; spike-exact propagation; latency constraints |
| Spiking Heidelberg Digits (Cramer et al. 2022) | 20 classes; 8,156 training and 2,264 test samples; 700 channels | Zenke lab | CC BY 4.0; conversion code MIT {txt} | trained recurrent networks exported through NIR; task accuracy |
| Spiking Speech Commands (Cramer et al. 2022) | 35 classes; 75,466, 9,981 and 20,382 samples; 700 channels | Zenke lab | CC BY 4.0 {txt} | a larger trained network |
| Braille letters (Müller-Cleve et al. 2022) | tactile recordings | Zenodo 10.5281/zenodo.7050094 | CC BY 4.0 {txt} | the recurrent case of NIR's paper; cross-platform disagreement |
| N-MNIST (Orchard et al. 2015) | saccades of three steps, 360 ms per sample | the authors' site | CC BY-SA 4.0, by a loader's docstring {S} | convolutional networks through NIR; NIR's 97.7 ± 0.9 % |
| DVS Gesture (Amir et al. 2017) | 11 gestures, 29 subjects, 3 illuminations | IBM | CC BY 4.0, by a mirror's README and a loader {S}; manual download | event input; Schaefer and Joshi's integer training |
| Yin-Yang (Kriener, Göltz and Petrovici 2022) | two-dimensional, generated | the authors' repository | MIT {txt} | tiny trained networks; exact tests of the whole chain |
| Primate reaching (O'Doherty et al. 2017) | multichannel sensorimotor recordings | Zenodo 10.5281/zenodo.583331 | CC BY 4.0 {txt} | NeuroBench's motor prediction |
| Mackey–Glass | synthetic | generated | none | NeuroBench's chaotic prediction; exact regeneration |
| MSWC | keywords in many languages | MLCommons | CC BY 4.0 {mem} | NeuroBench's keyword task |
| Prophesee 1-megapixel automotive | event-camera detection | Prophesee | a licence of its own, for research {mem}; to be read before use | NeuroBench's detection task |
| Speech Commands (Warden 2018) | keyword recordings | Google | CC BY 4.0 {mem} | keyword spotting (Blouw et al. 2019) |

#### 4.8.2 Exact Test Cases for Partitioning

- **P-1 (two cliques).** Two cliques K_a joined by b edges, k = 2, capacity a per part. The unique optimum is the two cliques, with edge cut b and connectivity b. A heuristic must find it from every seed.
- **P-2 (fan-out to one core).** One source neuron with t targets, all on another core. The edge cut is t, and the connectivity Σ w(λ − 1) is w. It holds the metric itself.
- **P-3 (paths and cycles, spectrally).** The Laplacian's second eigenvalue is λ₂ = 2(1 − cos(π/n)) for the path P_n and 2(1 − cos(2π/n)) for the cycle C_n. The Fiedler bisection cuts one edge of the path and two of the cycle.
- **P-4 (grid).** For the n × n grid split into four equal parts, the optimum edge cut is 2n, reached by the quadrants. The lower bound follows from the grid's edge-isoperimetric inequality: a set of n²/4 vertices has edge boundary at least n (Bollobás and Leader 1991) {mem}. So the sum of the four parts' boundaries is at least 4n, and each cut edge is counted twice. calx's draft check meets 64 on the 32 × 32 grid {txt}.
- **P-5 (capacities in two dimensions).** A set of items whose neuron counts and synapse memories cannot both fit in fewer than k parts, with k known by a counting argument. Infeasibility below k must be reported, not repaired.

#### 4.8.3 Exact Test Cases for Placement

The values below were checked by brute force over all 9! placements (`qap.py`, in the scratchpad).

- **Q-1 (rings on meshes, by parity).** An n-cycle of unit traffic, counted in one direction, placed on a k × k mesh with n = k².
  - **For even k** the optimum is n, reached by a Hamiltonian cycle and meeting the trivial bound of one hop per edge.
  - **For odd k** the mesh is bipartite and an odd closed walk cannot have every step of length one, so the cost is at least n + 1. It is exactly n + 1 on 3 × 3 (brute force). For larger odd k, attaining n + 1 needs a Hamiltonian path between two cells at distance 2, which I expect but have not checked; a test should state the value only where it was enumerated or constructed.
  - On 3 × 3 the optimum is 10 while Gilmore–Lawler gives 9 (computed). The bound is not tight, and the gap is a parity fact a test can name.
- **Q-2 (a star).** A hub with symmetric unit traffic to 8 leaves on a 3 × 3 mesh has optimum 24, the hub at the centre. Gilmore–Lawler gives 20 (computed). With at most 4 leaves and the hub at an interior node, the bound is tight. The test holds both the bound's validity and its gap.
- **Q-3 (multicast against unicast).** A source broadcasting to all other cores of a (2m + 1) × (2m + 1) mesh.
  - Under the unicast model the best placement puts the source at the centre, at cost 2k·m(m + 1) with k = 2m + 1: 12 on 3 × 3 and 60 on 5 × 5. On 3 × 3 the quadratic assignment's optimum and its Gilmore–Lawler bound both equal 12 (computed).
  - Under tree multicast the cost is the spanning tree's k² − 1 links: 8 on 3 × 3 and 24 on 5 × 5.
  - The unicast bound therefore exceeds the multicast optimum, and a mapper for a multicast machine that reports it as a bound is wrong. P8's |D′| bound gives 8, which is tight.
- **Q-4 (corners).** A source at one corner of a k × k mesh with destinations at the other three corners. The RSMT and the shortest-path arborescence both have 3(k − 1) links. HPWL is 2(k − 1) and |D′| is 3. This shows the bounds of §4.7(7) and their gaps.
- **Q-5 (mean distance).** Uniform traffic on a k × k mesh has mean distance 2(k² − 1)/(3k), counting self-traffic (design P10). A random placement's expected quadratic-assignment cost under uniform traffic follows.

#### 4.8.4 Exact Test Cases for Routing Tables and the Square

- **R-1 (merge).** 2^m entries with consecutive keys and one route merge to a single entry with m X bits.
- **R-2 (order exploited).** Over four-bit keys, with no default route, take 0000 → A, 0001 → A, 0010 → B and 0011 → A.
  - The least orthogonal table has 3 entries: 000X → A, 0010 → B, 0011 → A.
  - The least ordered table has 2: 0010 → B above 00XX → A.
  - Ordered covering must find 2, and the checker must confirm equivalence on all 16 keys.
- **S-1 (quantisation of one neuron).** A single LIF neuron, with α and its rounded α̂ given, under a constant input that brings it to threshold in a known number of steps. The step of the first quantised spike follows exactly from the rational arithmetic (morphe's rationals as the reference of fixed point, §12.3), and the observed disagreement must lie where P7 says.
- **S-2 (order of operations).** One neuron, two records of discretisation that differ only in whether the threshold reads v_t or v_{t+1}. The spike trains are equal up to a shift of one step, as NIR observed for Lava {txt}.
- **S-3 (saturation counterexample).** P5's constructed counterexample: an accumulator that saturates mid-sum, where the order of arrivals changes a spike. Under wrap-then-saturate the same inputs give an order-free result (§4.3.7).
- **D-1 (distances).** Victor–Purpura between {t} and {t + Δ} is min(qΔ, 2). van Rossum with D² = (1/τ)∫(f − g)² is 1 − e^{−Δ/τ} for a shift and ½ for an unmatched spike (checked numerically here).

### 4.9 Insufficiency in the Infrastructure

**`snn` (neuroscience).** It holds the reference L0 {txt (snn README)}:

- 22 neuron models;
- exact propagators for the linear ones;
- a deterministic merge of spikes in the order (time, gid);
- keyed random streams;
- Brunel's network with its self-consistent rate;
- the statistics of activity: rates, CV, LV, Fano, χ, correlations of counts, spectra.

It lacks the following:

- spike-train distances (van Rossum, Victor–Purpura, ISI and SPIKE);
- two-sample tests between runs with their power;
- a declared record of each model's operator order, threshold comparison and reset, so that L0 can match a machine's discretisation (§4.7, 2);
- the recording of each neuron's margin to threshold at each step, which the a posteriori P7 check needs;
- a mode that runs a model in declared fixed-point arithmetic, or a hook for the bridge's;
- readers of NIR and PyNN.

Its own open questions 4 (compilation to devices) and 6 (distributed simulation) are exactly what the design addresses {txt}.

**calx `optimisation`.** Committed, it holds Brent's minimiser, Nelder–Mead, BFGS, the simplex method, the Hungarian method with a dual certificate, the 0/1 knapsack by branch and bound, and greedy submodular maximisation with its bound {txt}. It holds no partitioning and no quadratic assignment.

The working tree on 2026-12-06 holds, uncommitted and written by another session for the design's Phase 1, two provisional decisions. Decision 0022 brings two headers {txt}:

- `partition.hpp`: multilevel hypergraph partitioning by the connectivity metric, with weights in several dimensions, hard capacities, k-way Fiduccia–Mattheyses with rollback to the best prefix, and exact branch and bound for up to 24 vertices;
- `qap.hpp`: the Gilmore–Lawler bound on the Hungarian method, exact branch and bound for up to 12 facilities, Taillard's O(n) exchange deltas, and iterated local search.

Decision 0021 brings `compute/simulation`, a Parallel DEVS kernel with integer ticks and conservative windows {txt}. This survey agrees with their choices: the connectivity metric, Gilmore–Lawler, and an owned implementation with METIS or KaHyPar admissible behind the interface.

Even so, calx lacks:

- Steiner trees, whether exact on small instances, by heuristics (Kou–Markowsky–Berman, a FLUTE-like rectilinear method) or as arborescences (Rao et al.);
- the RSMT lower bounds (HPWL, (2/3)·RMST);
- quadratic-assignment bounds stronger than Gilmore–Lawler (eigenvalue, projection);
- a placement objective for multicast;
- a minimiser of routing tables, which could be placed in calx or in apodeixis's `boolean` beside its exact two-level minimisation.

**heuresis.** It holds what is needed to search mappings jointly {txt}:

- permutation spaces with swap, insertion and inversion moves and the PMX and OX crossovers;
- typed spaces composed by products, choices and constraints;
- NSGA-II and NSGA-III;
- ant colonies and quality-diversity;
- benchmarks with known optima, the OR-Library's knapsacks and assignment problems among them.

It holds no QAPLIB reader and no placement benchmarks. A space of set partitions with capacities, as the first factor of a joint mapping space, is not visible in its spaces. kinesis's `substructure` searches set partitions through heuresis's signatures, which suggests the pieces exist {mem}.

**tyche.** Its testing holds the two-sample comparisons, multiple-testing corrections and bootstraps that §4.7(4) needs. Nothing new is required beyond composing them for spike statistics.

**The edges.** There is no reader of NIR or of NeuroBench's tasks in the data library, and no registry entries for SHD, Braille, Yin-Yang or the primate reaching data.

### 4.10 Insufficiency in the Field

1. **No semantics for the step.** NIR, the most widely shared format, defines neurons in continuous time and leaves the step, its operator order, the threshold comparison and the reset timing to each importer. Its own experiments show platforms disagreeing for these reasons {txt}. No standard records a discretisation as data.
2. **No bounds on where spikes differ.** Work on quantisation measures accuracy {abs}. Work on numerics measures spike-timing errors on single neurons {abs}. Work on reproduction compares statistics {abs}. No method found bounds, per neuron and step, where a deployed network's spikes may depart from its reference. Nor does any separate parameter rounding from state rounding.
3. **No lower bounds in mapping.** The mappers of §4.4.3 compare heuristics with heuristics, each under its authors' own cost and hardware models. None reports an optimality gap, and there is no shared set of instances. TrueNorth's offer of placement problems in the bookshelf formats was not taken up as a benchmark in what was found.
4. **Unicast and multicast confounded.** Most mappers model communication as spikes times hop distance between clusters, a unicast quadratic assignment (EdgeMap states it explicitly {txt}). They are then evaluated on machines that multicast, or the delivery mode is left unstated.
5. **Timing treated as a result, not a constraint.** Latency is reported as an average. Only TrueNorth's delivery-tick rule makes the worst case a constraint {txt}, and no mapper found certifies it.
6. **Energy reported without its boundary.** Even NeuroBench's own system-track example compares a board with an ASIC {txt}. Claims of efficiency omit memory accesses {abs}, and the microcircuit benchmark's results shift with each generation of software and hardware {abs}.
7. **Toolchains closed or archived.** The Loihi extension is restricted to a research community {abs}, and Lava's repositories are archived {txt}. TrueNorth's software was never released {mem}, and Akida's library is proprietary {txt}. Licences are mixed, from MIT to AGPL. The open, verifiable path from a network to a machine therefore runs mostly through SpiNNaker's Apache-2.0 stack and through simulators.
8. **Benchmarks not about deployment.** NeuroBench measures tasks and systems, not the fidelity of a deployment to its reference. No benchmark asks whether the deployed network is the network that was meant.

### References

- [V] Aimone, J. B., Severa, W. and Vineyard, C. M. (2019). Composing neural algorithms with Fugu. *Proceedings of the International Conference on Neuromorphic Systems*, 1–8. doi:10.1145/3354265.3354268
- [V] Akopyan, F., Sawada, J., Cassidy, A. et al. (2015). TrueNorth: Design and tool flow of a 65 mW 1 million neuron programmable neurosynaptic chip. *IEEE Trans. Comput.-Aided Des. Integr. Circuits Syst.* 34(10), 1537–1557. doi:10.1109/TCAD.2015.2474396
- [V] Amir, A., Datta, P., Risk, W. P. et al. (2013). Cognitive computing programming paradigm: A Corelet language for composing networks of neurosynaptic cores. *IJCNN 2013*, 1–10. doi:10.1109/IJCNN.2013.6707078
- [V] Amir, A., Taba, B., Berg, D. et al. (2017). A low power, fully event-based gesture recognition system. *CVPR 2017*, 7388–7397. doi:10.1109/CVPR.2017.781
- [V] Anstreicher, K. M. (2003). Recent advances in the solution of quadratic assignment problems. *Math. Program.* 97(1), 27–42. doi:10.1007/s10107-003-0437-z
- [V] Balaji, A., Catthoor, F., Das, A. et al. (2020). Mapping spiking neural networks to neuromorphic hardware. *IEEE Trans. VLSI Syst.* 28(1), 76–86. doi:10.1109/TVLSI.2019.2951493
- [V] Balaji, A., Song, S., Titirsha, T. et al. (2021). NeuroXplorer 1.0: An extensible framework for architectural exploration with spiking neural networks. *ICONS 2021*, 1–9. doi:10.1145/3477145.3477156
- [V] Barchi, F., Urgese, G., Acquaviva, A. and Macii, E. (2018). Directed graph placement for SNN simulation into a multi-core GALS architecture. *VLSI-SoC 2018*, 19–24. doi:10.1109/VLSI-SoC.2018.8644782
- [V] Betz, V. and Rose, J. (1997). VPR: A new packing, placement and routing tool for FPGA research. *Lecture Notes in Computer Science*, 213–222. doi:10.1007/3-540-63465-7_226
- [V] Blouw, P., Choo, X., Hunsberger, E. and Eliasmith, C. (2019). Benchmarking keyword spotting efficiency on neuromorphic hardware. *NICE 2019*, 1–8. doi:10.1145/3320288.3320304
- [V] Bokhari, S. H. (1981). On the mapping problem. *IEEE Trans. Comput.* C-30(3), 207–214. doi:10.1109/TC.1981.1675756
- [M] Bollobás, B. and Leader, I. (1991). Edge-isoperimetric inequalities in the grid. *Combinatorica* 11, 299–314.
- [V] Brunel, N. (2000). Dynamics of sparsely connected networks of excitatory and inhibitory spiking neurons. *J. Comput. Neurosci.* 8(3), 183–208. doi:10.1023/A:1008925309027
- [V] Burkard, R. E., Karisch, S. E. and Rendl, F. (1997). QAPLIB – A quadratic assignment problem library. *J. Glob. Optim.* 10(4), 391–403. doi:10.1023/A:1008293323270
- [V] Byrka, J., Grandoni, F., Rothvoss, T. and Sanità, L. (2013). Steiner tree approximation via iterative randomized rounding. *J. ACM* 60(1), 1–33. doi:10.1145/2432622.2432628
- [V] Cannon, R. C., Gleeson, P., Crook, S. et al. (2014). LEMS: A language for expressing complex biological models in concise and hierarchical form and its use in underpinning NeuroML 2. *Front. Neuroinform.* 8. doi:10.3389/fninf.2014.00079
- [V] Castagnetti, A., Pegatoquet, A. and Miramond, B. (2023). Trainable quantization for speedy spiking neural networks. *Front. Neurosci.* 17, 1154241. doi:10.3389/fnins.2023.1154241
- [V] Çatalyürek, Ü. V. and Aykanat, C. (1999). Hypergraph-partitioning-based decomposition for parallel sparse-matrix vector multiplication. *IEEE Trans. Parallel Distrib. Syst.* 10(7), 673–693. doi:10.1109/71.780863
- [V] Chu, C. and Wong, Y.-C. (2008). FLUTE: Fast lookup table based rectilinear Steiner minimal tree algorithm for VLSI design. *IEEE Trans. Comput.-Aided Des.* 27(1), 70–83. doi:10.1109/TCAD.2007.907068
- [V] Cramer, B., Stradmann, Y., Schemmel, J. and Zenke, F. (2022). The Heidelberg spiking data sets for the systematic evaluation of spiking neural networks. *IEEE Trans. Neural Netw. Learn. Syst.* 33(7), 2744–2757. doi:10.1109/TNNLS.2020.3044364
- [V] Dampfhoffer, M., Mesquida, T., Valentian, A. and Anghel, L. (2023). Are SNNs really more energy-efficient than ANNs? An in-depth hardware-aware study. *IEEE Trans. Emerg. Top. Comput. Intell.* 7(3), 731–741. doi:10.1109/TETCI.2022.3214509
- [V] Das, A., Wu, Y., Huynh, K. et al. (2018). Mapping of local and global synapses on spiking neuromorphic hardware. *DATE 2018*, 1217–1222. doi:10.23919/DATE.2018.8342201
- [V] Dasbach, S., Tetzlaff, T., Diesmann, M. and Senk, J. (2021). Dynamical characteristics of recurrent neuronal networks are robust against low synaptic weight resolution. *Front. Neurosci.* 15, 757790. doi:10.3389/fnins.2021.757790
- [V] Davies, M. (2019). Benchmarks for progress in neuromorphic computing. *Nat. Mach. Intell.* 1(9), 386–388. doi:10.1038/s42256-019-0097-1
- [V] Davies, M., Srinivasa, N., Lin, T.-H. et al. (2018). Loihi: A neuromorphic manycore processor with on-chip learning. *IEEE Micro* 38(1), 82–99. doi:10.1109/MM.2018.112130359
- [V] Davies, S., Navaridas, J., Galluppi, F. and Furber, S. (2012). Population-based routing in the SpiNNaker neuromorphic architecture. *IJCNN 2012*, 1–8. doi:10.1109/IJCNN.2012.6252635
- [V] Davison, A. P. (2008). PyNN: A common interface for neuronal network simulators. *Front. Neuroinform.* 2. doi:10.3389/neuro.11.011.2008
- [V] Diamond, A., Nowotny, T. and Schmuker, M. (2016). Comparing neuromorphic solutions in action: Implementing a bio-inspired solution to a benchmark classification task on three parallel-computing platforms. *Front. Neurosci.* 9. doi:10.3389/fnins.2015.00491
- [V] Ebert, P. M., Mazo, J. E. and Taylor, M. G. (1969). Overflow oscillations in digital filters. *Bell Syst. Tech. J.* 48(9), 2999–3020. doi:10.1002/j.1538-7305.1969.tb01202.x
- [V] Eshraghian, J. K., Lammie, C., Azghadi, M. R. and Lu, W. D. (2022). Navigating local minima in quantized spiking neural networks. *AICAS 2022*. doi:10.1109/aicas54282.2022.9869966
- [V] Eshraghian, J. K., Ward, M., Neftci, E. O. et al. (2023). Training spiking neural networks using lessons from deep learning. *Proc. IEEE* 111(9), 1016–1054. doi:10.1109/JPROC.2023.3308088
- [V] Fang, W., Chen, Y., Ding, J. et al. (2023). SpikingJelly: An open-source machine learning infrastructure platform for spike-based intelligence. *Sci. Adv.* 9(40), eadi1480. doi:10.1126/sciadv.adi1480
- [V] Fiduccia, C. M. and Mattheyses, R. M. (1982). A linear-time heuristic for improving network partitions. *19th Design Automation Conference*, 175–181. doi:10.1109/DAC.1982.1585498
- [V] Fiedler, M. (1973). Algebraic connectivity of graphs. *Czech. Math. J.* 23(2), 298–305. doi:10.21136/CMJ.1973.101168
- [V] Finke, G., Burkard, R. E. and Rendl, F. (1987). Quadratic assignment problems. *North-Holland Mathematics Studies*, 61–82. doi:10.1016/s0304-0208(08)73232-8
- [V] Furber, S. and Bogdan, P. (eds.) (2020). *SpiNNaker: A Spiking Neural Network Architecture.* Now Publishers. doi:10.1561/9781680836530
- [V] Furber, S. B., Galluppi, F., Temple, S. and Plana, L. A. (2014). The SpiNNaker project. *Proc. IEEE* 102(5), 652–665. doi:10.1109/JPROC.2014.2304638
- [V] Furber, S. B., Lester, D. R., Plana, L. A. et al. (2013). Overview of the SpiNNaker system architecture. *IEEE Trans. Comput.* 62(12), 2454–2467. doi:10.1109/TC.2012.142
- [V] Galluppi, F., Davies, S., Rast, A. et al. (2012). A hierarchical configuration system for a massively parallel neural hardware platform. *Computing Frontiers 2012*, 183–192. doi:10.1145/2212908.2212934
- [V] Garey, M. R. and Johnson, D. S. (1977). The rectilinear Steiner tree problem is NP-complete. *SIAM J. Appl. Math.* 32(4), 826–834. doi:10.1137/0132071
- [V] Gewaltig, M.-O. and Diesmann, M. (2007). NEST (NEural Simulation Tool). *Scholarpedia* 2(4), 1430. doi:10.4249/scholarpedia.1430
- [V] Gilmore, P. C. (1962). Optimal and suboptimal algorithms for the quadratic assignment problem. *J. SIAM* 10(2), 305–313. doi:10.1137/0110022
- [V] Golosio, B., Tiddia, G., De Luca, C. et al. (2021). Fast simulations of highly-connected spiking cortical models using GPUs. *Front. Comput. Neurosci.* 15, 627620. doi:10.3389/fncom.2021.627620
- [V] Gutzen, R., von Papen, M., Trensch, G. et al. (2018). Reproducible neural network simulations: Statistical methods for model validation on the level of network activity data. *Front. Neuroinform.* 12, 90. doi:10.3389/fninf.2018.00090
- [V] Hadley, S. W., Rendl, F. and Wolkowicz, H. (1992). A new lower bound via projection for the quadratic assignment problem. *Math. Oper. Res.* 17(3), 727–739. doi:10.1287/moor.17.3.727
- [V] Hanan, M. (1966). On Steiner's problem with rectilinear distance. *SIAM J. Appl. Math.* 14(2), 255–265. doi:10.1137/0114025
- [V] Hanuschkin, A., Kunkel, S., Helias, M. et al. (2010). A general and efficient method for incorporating precise spike times in globally time-driven simulations. *Front. Neuroinform.* 4. doi:10.3389/fninf.2010.00113
- [V] Heckel, K. M. and Nowotny, T. (2024). Spyx: A library for just-in-time compiled optimization of spiking neural networks. arXiv:2402.18994
- [V] Hoefler, T. and Snir, M. (2011). Generic topology mapping strategies for large-scale parallel architectures. *ICS 2011*, 75–84. doi:10.1145/1995896.1995909
- [V] Hopkins, M. and Furber, S. (2015). Accuracy and efficiency in fixed-point neural ODE solvers. *Neural Comput.* 27(10), 2148–2182. doi:10.1162/NECO_a_00772
- [V] Hopkins, M., Mikaitis, M., Lester, D. R. and Furber, S. (2020). Stochastic rounding and reduced-precision fixed-point arithmetic for solving neural ordinary differential equations. *Phil. Trans. R. Soc. A* 378(2166), 20190052. doi:10.1098/rsta.2019.0052
- [M] Hu, J. and Marculescu, R. (2003). Energy-aware mapping for tile-based NoC architectures under performance constraints. *ASP-DAC 2003*.
- [V] Hwang, F. K. (1976). On Steiner minimal trees with rectilinear distance. *SIAM J. Appl. Math.* 30(1), 104–114. doi:10.1137/0130013
- [M] Jackson, L. B. (1969). An analysis of limit cycles due to multiplication rounding in recursive digital (sub)filters. *Proc. 7th Allerton Conference on Circuit and System Theory*.
- [V] Ji, Y., Zhang, Y., Li, S. et al. (2016). NEUTRAMS: Neural network transformation and co-design under neuromorphic hardware constraints. *MICRO 2016*, 1–13. doi:10.1109/MICRO.2016.7783724
- [V] Jin, O., Xing, Q., Li, Y., Deng, S. et al. (2023). Mapping very large scale spiking neuron network to neuromorphic hardware. *ASPLOS 2023*, 419–432. doi:10.1145/3582016.3582038
- [V] Karypis, G., Aggarwal, R., Kumar, V. and Shekhar, S. (1999). Multilevel hypergraph partitioning: Applications in VLSI domain. *IEEE Trans. VLSI Syst.* 7(1), 69–79. doi:10.1109/92.748202
- [V] Karypis, G. and Kumar, V. (1998). A fast and high quality multilevel scheme for partitioning irregular graphs. *SIAM J. Sci. Comput.* 20(1), 359–392. doi:10.1137/S1064827595287997
- [V] Kernighan, B. W. and Lin, S. (1970). An efficient heuristic procedure for partitioning graphs. *Bell Syst. Tech. J.* 49(2), 291–307. doi:10.1002/j.1538-7305.1970.tb01770.x
- [V] Knight, J. C. and Nowotny, T. (2018). GPUs outperform current HPC and neuromorphic solutions in terms of speed and energy when simulating a highly-connected cortical model. *Front. Neurosci.* 12, 941. doi:10.3389/fnins.2018.00941
- [V] Kou, L., Markowsky, G. and Berman, L. (1981). A fast algorithm for Steiner trees. *Acta Inform.* 15(2), 141–145. doi:10.1007/BF00288961
- [V] Kreuz, T., Chicharro, D., Houghton, C. et al. (2013). Monitoring spike train synchrony. *J. Neurophysiol.* 109(5), 1457–1472. doi:10.1152/jn.00873.2012
- [V] Kriener, L., Göltz, J. and Petrovici, M. A. (2022). The Yin-Yang dataset. *NICE 2022*, 107–111. doi:10.1145/3517343.3517380
- [V] Kurth, A. C., Senk, J., Terhorst, D. et al. (2022). Sub-realtime simulation of a neuronal network of natural density. *Neuromorph. Comput. Eng.* 2(2), 021001. doi:10.1088/2634-4386/ac55fc
- [V] Lawler, E. L. (1963). The quadratic assignment problem. *Manage. Sci.* 9(4), 586–599. doi:10.1287/mnsc.9.4.586
- [V] Li, C., Ma, L. and Furber, S. (2022). Quantization framework for fast spiking neural networks. *Front. Neurosci.* 16, 918793. doi:10.3389/fnins.2022.918793
- [V] Li, S., Guo, S., Zhang, L., Kang, Z. et al. (2020). SNEAP: A fast and efficient toolchain for mapping large-scale spiking neural network onto NoC-based neuromorphic platform. *GLSVLSI 2020*. doi:10.1145/3386263.3406900
- [V] Lin, C.-K., Wild, A., Chinya, G. N. et al. (2018). Programming spiking neural networks on Intel's Loihi. *Computer* 51(3), 52–61. doi:10.1109/MC.2018.157113521
- [V] Lin, C.-K., Wild, A., Chinya, G. N., Lin, T.-H. et al. (2018). Mapping spiking neural networks onto a manycore neuromorphic architecture. *PLDI 2018*, 78–89. doi:10.1145/3192366.3192371 (also *ACM SIGPLAN Notices* 53(4), doi:10.1145/3296979.3192371)
- [M] Lin, X., McKinley, P. K. and Ni, L. M. Deadlock-free multicast wormhole routing in 2-D mesh multicomputers. *IEEE Trans. Parallel Distrib. Syst.* (1994).
- [V] London, M., Roth, A., Beeren, L., Häusser, M. et al. (2010). Sensitivity to perturbations in vivo implies high noise and suggests rate coding in cortex. *Nature* 466(7302), 123–127. doi:10.1038/nature09086
- [V] Lui, H. W. and Neftci, E. (2021). Hessian aware quantization of spiking neural networks. *ICONS 2021*, 1–5. doi:10.1145/3477145.3477158
- [M] Mazumder, M. et al. (2021). Multilingual Spoken Words Corpus. *NeurIPS Datasets and Benchmarks*.
- [V] Michaelis, C., Lehr, A. B., Oed, W. and Tetzlaff, C. (2022). Brian2Loihi: An emulator for the neuromorphic chip Loihi using the spiking neural network simulator Brian. *Front. Neuroinform.* 16, 1015624. doi:10.3389/fninf.2022.1015624
- [V] Moitra, A., Bhattacharjee, A., Kuang, R., Krishnan, G. et al. (2023). SpikeSim: An end-to-end compute-in-memory hardware evaluation tool for benchmarking spiking neural networks. *IEEE Trans. Comput.-Aided Des.* 42(11), 3815–3828. doi:10.1109/TCAD.2023.3274918
- [V] Monteforte, M. and Wolf, F. (2010). Dynamical entropy production in spiking neuron networks in the balanced state. *Phys. Rev. Lett.* 105(26), 268104. doi:10.1103/PhysRevLett.105.268104
- [V] Monteforte, M. and Wolf, F. (2012). Dynamic flux tubes form reservoirs of stability in neuronal circuits. *Phys. Rev. X* 2(4), 041007. doi:10.1103/PhysRevX.2.041007
- [V] Morrison, A., Straube, S., Plesser, H. E. and Diesmann, M. (2007). Exact subthreshold integration with continuous spike times in discrete-time neural network simulations. *Neural Comput.* 19(1), 47–79. doi:10.1162/neco.2007.19.1.47
- [V] Moser, B. A. and Lunglmayr, M. (2024). Spiking neural networks in the Alexiewicz topology: A new perspective on analysis and error bounds. *Neurocomputing* 601, 128190. doi:10.1016/j.neucom.2024.128190
- [V] Mulansky, M. and Kreuz, T. (2016). PySpike – A Python library for analyzing spike train synchrony. *SoftwareX* 5, 183–189. doi:10.1016/j.softx.2016.07.006
- [V] Müller, E., Arnold, E., Breitwieser, O. et al. (2022). A scalable approach to modeling on accelerated neuromorphic hardware. *Front. Neurosci.* 16, 884128. doi:10.3389/fnins.2022.884128
- [V] Müller-Cleve, S. F., Fra, V., Khacef, L. et al. (2022). Braille letter reading: A benchmark for spatio-temporal pattern recognition on neuromorphic hardware. *Front. Neurosci.* 16, 951164. doi:10.3389/fnins.2022.951164
- [V] Müller-Cleve, S. F. et al. (2022). Tactile Braille Letters Dataset. Zenodo, CC BY 4.0. doi:10.5281/zenodo.7050094
- [V] Mundy, A., Heathcote, J. and Garside, J. D. (2016). On-chip order-exploiting routing table minimization for a multicast supercomputer network. *HPSR 2016*, 148–154. doi:10.1109/HPSR.2016.7525659
- [V] Murali, S. and De Micheli, G. (2004). Bandwidth-constrained mapping of cores onto NoC architectures. *DATE 2004*, 896–901. doi:10.1109/DATE.2004.1269002
- [V] Navaridas, J., Luján, M., Plana, L. A., Temple, S. et al. (2015). SpiNNaker: Enhanced multicast routing. *Parallel Comput.* 45, 49–66. doi:10.1016/j.parco.2015.01.002
- [V] O'Doherty, J. E., Cardoso, M. M. B., Makin, J. G. and Sabes, P. N. (2017). Nonhuman primate reaching with multichannel sensorimotor cortex electrophysiology. Zenodo, CC BY 4.0. doi:10.5281/zenodo.583331
- [V] Orchard, G., Jayawant, A., Cohen, G. K. and Thakor, N. (2015). Converting static image datasets to spiking neuromorphic datasets using saccades. *Front. Neurosci.* 9. doi:10.3389/fnins.2015.00437
- [V] Ostrau, C., Klarhorst, C., Thies, M. and Rückert, U. (2022). Benchmarking neuromorphic hardware and its energy expenditure. *Front. Neurosci.* 16, 873935. doi:10.3389/fnins.2022.873935
- [V] Pauli, R., Weidel, P., Kunkel, S. and Morrison, A. (2018). Reproducing polychronization: A guide to maximizing the reproducibility of spiking network models. *Front. Neuroinform.* 12, 46. doi:10.3389/fninf.2018.00046
- [V] Pedersen, J. E., Abreu, S., Jobst, M., Lenz, G., Fra, V. et al. (2024). Neuromorphic intermediate representation: A unified instruction set for interoperable brain-inspired computing. *Nat. Commun.* 15, 8122. doi:10.1038/s41467-024-52259-9 (preprint arXiv:2311.14641, read in full to its first 100,000 characters)
- [V] Pehle, C.-G. and Pedersen, J. E. (2021). Norse – A deep learning library for spiking neural networks. Zenodo. doi:10.5281/zenodo.4422025 (DataCite)
- [V] Pothen, A., Simon, H. D. and Liou, K.-P. (1990). Partitioning sparse matrices with eigenvectors of graphs. *SIAM J. Matrix Anal. Appl.* 11(3), 430–452. doi:10.1137/0611030
- [V] Potjans, T. C. and Diesmann, M. (2014). The cell-type specific cortical microcircuit: Relating structure and activity in a full-scale spiking network model. *Cereb. Cortex* 24(3), 785–806. doi:10.1093/cercor/bhs358
- [V] Preissl, R., Wong, T. M., Datta, P. et al. (2012). Compass: A scalable simulator for an architecture for cognitive computing. *SC 2012*, 1–11. doi:10.1109/SC.2012.34
- [M] Prophesee (Perot, E. et al.) (2020). Learning to detect objects with a 1 megapixel event camera. *NeurIPS 2020*.
- [V] Putra, R. V. W. and Shafique, M. (2021). Q-SpiNN: A framework for quantizing spiking neural networks. *IJCNN 2021*, 1–8. doi:10.1109/ijcnn52387.2021.9534087
- [V] Rao, S. K., Sadayappan, P., Hwang, F. K. and Shor, P. W. (1992). The rectilinear Steiner arborescence problem. *Algorithmica* 7(1–6), 277–288. doi:10.1007/bf01758762
- [V] Rhodes, O., Bogdan, P. A., Brenninkmeijer, C. et al. (2018). sPyNNaker: A software package for running PyNN simulations on SpiNNaker. *Front. Neurosci.* 12, 816. doi:10.3389/fnins.2018.00816
- [V] Rhodes, O., Peres, L., Rowley, A. G. D. et al. (2020). Real-time cortical simulation on neuromorphic hardware. *Phil. Trans. R. Soc. A* 378(2164), 20190160. doi:10.1098/rsta.2019.0160
- [V] Robins, G. and Zelikovsky, A. (2005). Tighter bounds for graph Steiner tree approximation. *SIAM J. Discrete Math.* 19(1), 122–134. doi:10.1137/S0895480101393155
- [V] Rotter, S. and Diesmann, M. (1999). Exact digital simulation of time-invariant linear systems with applications to neuronal modeling. *Biol. Cybern.* 81(5–6), 381–402. doi:10.1007/s004220050570
- [V] Rowley, A. G. D., Brenninkmeijer, C., Davidson, S. et al. (2019). SpiNNTools: The execution engine for the SpiNNaker platform. *Front. Neurosci.* 13, 231. doi:10.3389/fnins.2019.00231
- [V] Rueckauer, B., Bybee, C., Goettsche, R., Singh, Y. et al. (2022). NxTF: An API and compiler for deep spiking neural networks on Intel Loihi. *ACM J. Emerg. Technol. Comput. Syst.* 18(3), 1–22. doi:10.1145/3501770
- [V] Rueckauer, B., Lungu, I.-A., Hu, Y., Pfeiffer, M. et al. (2017). Conversion of continuous-valued deep networks to efficient event-driven networks for image classification. *Front. Neurosci.* 11, 682. doi:10.3389/fnins.2017.00682
- [V] Sahni, S. and Gonzalez, T. (1976). P-complete approximation problems. *J. ACM* 23(3), 555–565. doi:10.1145/321958.321975
- [V] Sanders, P. and Schulz, C. (2013). Think locally, act globally: Highly balanced graph partitioning. *Lecture Notes in Computer Science*, 164–175. doi:10.1007/978-3-642-38527-8_16
- [V] Sawada, J., Akopyan, F., Cassidy, A. S. et al. (2016). TrueNorth ecosystem for brain-inspired computing: Scalable systems, software, and applications. *SC16*. doi:10.1109/SC.2016.11
- [V] Schaefer, C. J. and Joshi, S. (2020). Quantizing spiking neural networks with integers. *ICONS 2020*, 1–8. doi:10.1145/3407197.3407203
- [V] Schlag, S., Heuer, T., Gottesbüren, L., Akhremtsev, Y. et al. (2022). High-quality hypergraph partitioning. *ACM J. Exp. Algorithmics* 27, 1–39. doi:10.1145/3529090
- [V] Schreiber, S., Fellous, J.-M., Whitmer, D., Tiesinga, P. et al. (2003). A new correlation-based measure of spike timing reliability. *Neurocomputing* 52–54, 925–931. doi:10.1016/S0925-2312(02)00838-X
- [V] Shi, W. and Su, C. (2005). The rectilinear Steiner arborescence problem is NP-complete. *SIAM J. Comput.* 35(3), 729–740. doi:10.1137/S0097539704371353
- [V] Shrestha, S. B. and Orchard, G. (2018). SLAYER: Spike layer error reassignment in time. arXiv:1810.08646
- [V] Song, S., Balaji, A., Das, A., Kandasamy, N. et al. (2020). Compiling spiking neural networks to neuromorphic hardware. *LCTES 2020*, 38–50. doi:10.1145/3372799.3394364
- [V] Song, S., Chong, H., Balaji, A., Das, A. et al. (2022). DFSynthesizer: Dataflow-based synthesis of spiking neural networks to neuromorphic hardware. *ACM Trans. Embed. Comput. Syst.* 21(3), 1–35. doi:10.1145/3479156
- [V] Sorbaro, M., Liu, Q., Bortone, M. and Sheik, S. (2020). Optimizing the energy consumption of spiking neural networks for neuromorphic applications. *Front. Neurosci.* 14, 662. doi:10.3389/fnins.2020.00662
- [V] Spilger, P., Arnold, E., Blessing, L., Mauch, C. et al. (2023). hxtorch.snn: Machine-learning-inspired spiking neural network modeling on BrainScaleS-2. *NICE 2023*, 57–62. doi:10.1145/3584954.3584993
- [V] Stimberg, M., Brette, R. and Goodman, D. F. M. (2019). Brian 2, an intuitive and efficient neural simulator. *eLife* 8, e47314. doi:10.7554/eLife.47314
- [V] Trensch, G., Gutzen, R., Blundell, I., Denker, M. et al. (2018). Rigorous neural network simulations: A model substantiation methodology for increasing the correctness of simulation results in the absence of experimental validation data. *Front. Neuroinform.* 12, 81. doi:10.3389/fninf.2018.00081
- [V] Urgese, G., Barchi, F., Macii, E. and Acquaviva, A. (2018). Optimizing network traffic for spiking neural network simulations on densely interconnected many-core neuromorphic platforms. *IEEE Trans. Emerg. Top. Comput.* 6(3), 317–329. doi:10.1109/TETC.2016.2579605
- [V] van Albada, S. J., Rowley, A. G., Senk, J., Hopkins, M. et al. (2018). Performance comparison of the digital neuromorphic hardware SpiNNaker and the neural network simulation software NEST for a full-scale cortical microcircuit model. *Front. Neurosci.* 12, 291. doi:10.3389/fnins.2018.00291
- [V] van Rossum, M. C. W. (2001). A novel spike distance. *Neural Comput.* 13(4), 751–763. doi:10.1162/089976601300014321
- [V] Victor, J. D. and Purpura, K. P. (1996). Nature and precision of temporal coding in visual cortex: A metric-space analysis. *J. Neurophysiol.* 76(2), 1310–1326. doi:10.1152/jn.1996.76.2.1310
- [V] Victor, J. D. and Purpura, K. P. (1997). Metric-space analysis of spike trains: Theory, algorithms and application. *Network* 8(2), 127–164. doi:10.1088/0954-898X_8_2_003
- [V] Warden, P. (2018). Speech Commands: A dataset for limited-vocabulary speech recognition. arXiv:1804.03209
- [V] Xue, J., Xie, L., Chen, F., Wu, L. et al. (2023). EdgeMap: An optimized mapping toolchain for spiking neural network in edge computing. *Sensors* 23(14), 6548. doi:10.3390/s23146548
- [V] Yik, J., Van den Berghe, K., den Blanken, D., Bouhadjar, Y. et al. (2025). The NeuroBench framework for benchmarking neuromorphic computing algorithms and systems. *Nat. Commun.* 16, 1545. doi:10.1038/s41467-025-56739-4 (preprint arXiv:2304.04640v5, read in part)

**Software, verified against its repository or package index on 2026-12-06.**

- [V] NIR. https://github.com/neuromorphs/NIR (BSD-3-Clause; PyPI `nir` 1.0.8); nirtorch, https://github.com/neuromorphs/nirtorch (BSD-3-Clause)
- [V] PyNN. https://github.com/NeuralEnsemble/PyNN (CeCILL-2.1)
- [V] Lava. https://github.com/lava-nc/lava (BSD-3-Clause and LGPL-2.1-or-later by directory; archived); Lava-DL, https://github.com/lava-nc/lava-dl (BSD-3-Clause)
- [V] Fugu. https://github.com/sandialabs/Fugu (BSD-3-Clause)
- [V] sPyNNaker, PACMAN, SpiNNFrontEndCommon, SpiNNMan. https://github.com/SpiNNakerManchester (Apache-2.0)
- [V] py-spinnaker2. https://gitlab.com/spinnaker2/py-spinnaker2 (Apache-2.0)
- [V] rig. https://github.com/project-rig/rig (GPL-2.0)
- [V] snnTorch. https://github.com/jeshraghian/snntorch (MIT)
- [V] Norse. https://github.com/norse/norse (LGPL-3.0)
- [V] SpikingJelly. https://github.com/fangwei123456/spikingjelly (Apache-2.0)
- [V] Sinabs. https://github.com/synsense/sinabs (Apache-2.0); samna on PyPI (binary wheels; Apache-2.0 in metadata)
- [V] Rockpool. https://github.com/synsense/rockpool (AGPL-3.0)
- [V] Spyx. https://github.com/kmheckel/spyx (MIT)
- [V] hxtorch and pynn-brainscales. https://github.com/electronicvisions (LGPL-2.1)
- [V] Akida examples. https://github.com/BrainChip-Inc/akida_examples (Apache-2.0); the akida library proprietary (doc.brainchipinc.com)
- [V] Brian2. https://github.com/brian-team/brian2 (CeCILL-2.1); Brian2Loihi, https://github.com/sagacitysite/brian2_loihi (MIT)
- [V] NEST. https://github.com/nest/nest-simulator (GPL-2.0)
- [V] NeuroBench. https://github.com/NeuroBench/neurobench (Apache-2.0)
- [V] Tonic. https://github.com/neuromorphs/tonic (GPL-3.0)
- [V] METIS. https://github.com/KarypisLab/METIS (Apache-2.0)
- [V] KaHIP. https://github.com/KaHIP/KaHIP (MIT)
- [V] KaHyPar. https://github.com/kahypar/kahypar (GPL-3.0); Mt-KaHyPar, https://github.com/kahypar/mt-kahypar (MIT)
- [V] Elephant. https://github.com/NeuralEnsemble/elephant (BSD-3-Clause)
- [V] PySpike. https://github.com/mariomulansky/PySpike (BSD)
- [V] NetworkUnit. https://github.com/INM-6/NetworkUnit (BSD-3-Clause-style)
- [V] Yin-Yang dataset. https://github.com/lkriener/yin_yang_data_set (MIT)
- [V] Spiking Heidelberg Datasets. https://zenkelab.org/resources/spiking-heidelberg-datasets-shd/ (CC BY 4.0; code MIT)
- [S] DVS Gesture licence (CC BY 4.0), from the BrainChip mirror's README and snnTorch's loader, not the owner's page.
- [S] N-MNIST licence (CC BY-SA 4.0), from snnTorch's loader docstring, not the owners' page.


## Part 5. From Description to Silicon

*This part surveys what lies between the machine description of the design (development/ideas/2026-12-06-neuromorphic-machines/design.md, §2.1, §3.6, §4, §11) and a chip: the levels through which a description is refined, the languages and intermediate representations in which register transfer is written, the simulators and provers that check it, the open tools and processes that turn it into a layout, the shuttles that fabricate it, and the open neuromorphic designs that could serve as references. It was written on 2026-12-06 from web searches, project repositories, publishers' and foundries' pages, Crossref, DataCite, the DOI resolver and arXiv.*

*Markers.* Every record in the references carries one marker: **[V]** verified in this session against a primary record (Crossref's REST API, DataCite, the DOI resolver, the publisher's page, arXiv, or the software's repository and its licence file); **[S]** confirmed only from a secondary source (a search engine's summary, a news article, an aggregator); **[M]** from memory and unverified (no DOI is given for these). After a claim, a code says how it was obtained: **{txt}** read in the full text, the repository file or the web page this session; **{abs}** read in the abstract only; **{mem}** from memory; and, where none of these applies, **{sec}** read only in a secondary source (a search engine's summary, a press release or a news item), a fourth code this part adds so that such claims are not passed off as read or remembered. A [V] attests the record, not every figure attributed to it. Licences were read from the licence files in the repositories on 2026-12-06 unless marked otherwise; a licence can change with a later commit, and Phase 0 should pin the commit it relies on.

### 5.1 Levels of Description and Their Refinement

#### 5.1.1 The Y-Chart and Its Paths

Gajski and Kuhn's chart arranges a design along three axes (behaviour, structure and physical form) and on concentric circles of abstraction (system, algorithm, register transfer, logic, circuit), so that a design flow is a path that moves between axes and inwards (Gajski and Kuhn 1983) {mem}. The verified record shows that the article the design cites as "New VLSI tools" is the guest editors' introduction to the December 1983 issue of *Computer*, pages 11–14, titled "Guest Editors' Introduction: New VLSI Tools" {txt}. The design's reading (§2.1, §11.1) is the standard one: the machine description holds the structural axis from the system down to register transfer and the physical axis coarsely (floorplan, wire lengths), the simulator's levels L1–L3 give the behavioural axis, L4 gives behaviour and structure at register transfer exactly, and L5 the physical axis. Two points the chart makes explicit are worth carrying into the design. First, synthesis is a move from the behavioural to the structural axis at one level, and refinement a move inwards on one axis; the design's abstraction maps α are refinement checks on the behavioural axis only, so the structural correspondence (which instance in the description became which module in the register transfer) needs its own record, a map from description paths to register-transfer hierarchy names, if the energy measured at L5 is to be written back to the right component (§11.6). Second, the chart has no axis for time resolution, which the design's levels L1–L3 vary independently of structure; the chart is a guide to the path and not a semantics of the levels.

#### 5.1.2 Transaction-Level Modelling

Transaction-level modelling (TLM) separates communication from computation and lets each be untimed, approximately timed or cycle-timed (Cai and Gajski 2003). Their overview classifies models by the timing of computation and of communication and orders them from the specification model to the implementation model {mem}; the record is a six-page paper in CODES+ISSS 2003, pages 19–24 {txt}. The IEEE standard for SystemC (IEEE 1666-2011) includes TLM-2.0, whose two coding styles are relevant to the design's L2 {mem}: *loosely timed* models use blocking transport with temporal decoupling (an initiator runs ahead of simulated time up to a quantum before synchronising), and *approximately timed* models use non-blocking transport with explicit protocol phases. The design's L2 is closer to an approximately timed model with conservative synchronisation by lookahead (§9.3), and its determinism requirement (§2.6) rules out the quantum-keeper style, whose results depend on the quantum. TLM-2.0's generic payload and its base protocol are not a good fit for spike packets, which are small, multicast and fire-and-forget; the design's own packet formats, declared bit by bit (§7.2), are the better choice, and nothing in TLM-2.0 needs to be adopted except its vocabulary.

#### 5.1.3 Refinement from Transactions to Register Transfer

Refinement from a transaction to register transfer has two parts: the protocol of a channel must be implemented by handshakes, and the computation of a component must be scheduled onto clock cycles. For the first part the most useful theory is latency-insensitive design (Carloni, McMillan and Sangiovanni-Vincentelli 2001) {mem}: a system of patient processes, connected by channels that carry either a datum or a void token, behaves the same, up to the insertion of voids, whatever latency is added to the channels, provided every process is patient (stalls when an input is void or an output is blocked). Valid–ready handshakes and credit-based flow control are latency-insensitive protocols in this sense. The design's port disciplines (push, valid–ready, credit; §3.2) and its transactors (§4.2) can be read as instances: a transactor turns an L2 transaction into the beats of a latency-insensitive protocol, and the refinement check α(run_L3) = run_L2 on observable events is the statement that the L3 implementation is latency-equivalent to the L2 model. The design's push discipline, which carries no backpressure, is the exception; it is refined correctly only when the receiver is shown to accept every beat, which is a buffer-sizing obligation that the description should state and the admission should check (§5.4 below for its formal check).

The second part, scheduling computation onto cycles, is what high-level synthesis automates and what the design does by hand when it writes the reference core once in behavioural C++ at L3 and once in its register-transfer IR (§11.3). The practice in industry and in the open projects surveyed below is the same as the design's: a golden model at a higher level, the register transfer written separately, and the two compared in lock-step on the same stimulus (§5.3.4).

#### 5.1.4 High-Level Synthesis and Event-Driven Designs

High-level synthesis (HLS) compiles an untimed program, usually C or C++, into register transfer by allocating functional units, scheduling operations onto cycles and binding them to units (Cong et al. 2011; Nane et al. 2016) {mem}. Its strengths are loops with regular memory access, where pipelining and unrolling can be applied by directive, and fixed-point datapaths. The open tools include LegUp (Canis et al. 2011), whose academic release is no longer developed after its commercialisation {mem}, Bambu (Ferrandi et al. 2021) {mem}, Dynamatic (Josipović, Ghosal and Ienne 2018) {mem} and Google's XLS, whose repository is under Apache-2.0 {txt}.

What HLS cannot do well is the substance of a neuromorphic machine outside its neuron engine. Statically scheduled HLS assumes that control and memory latencies are known at compile time; an event-driven core whose work per step depends on how many spikes arrived, a router whose arbitration depends on contention, and a barrier protocol whose completion depends on remote state are all data-dependent in their control. Dynamically scheduled HLS addresses this by generating elastic circuits, dataflow networks of handshaking components, from the program (Josipović, Ghosal and Ienne 2018) {mem}; the result is latency-insensitive by construction but pays for every handshake in area and energy, and it gives no control over the cycle-level behaviour of an allocator or a credit loop, which is what a router's microarchitecture is. HLS also hides the very thing the design wants to declare: the time-multiplexing of a core (neuron updates per cycle, synaptic operations per cycle, memory ports; §6.1) is a schedule, and in HLS it is chosen by the tool under directives rather than stated in the description.

So HLS fits one part of the design exactly: the neuron programs of §6.2, which are straight-line fixed-point programs with selection, are a small HLS input, and lowering a neuron program to a pipelined datapath with a declared initiation interval is a scheduling problem the design can solve itself (list scheduling of a straight-line program onto declared units is a standard exercise) {mem}. For routers, controllers, arbiters, buffers and barrier logic the register transfer should be written by hand in the design's IR, as §11.3 proposes. calx's planned `fpga` backend, "through high-level synthesis" in its README {txt}, is a different matter: it targets kernels of calx's IR, not machines.

#### 5.1.5 Register Transfer as a Synchronous Mealy Machine

The semantics the design proposes for its register-transfer IR (§11.3) is standard and can be stated in a few lines. A single clock domain with registers r₁,…,rₙ of widths w₁,…,wₙ, inputs of widths v₁,…,vₘ and outputs of widths u₁,…,u_k is a Mealy machine M = (S, I, O, δ, λ, s₀) with

- S = ∏ᵢ 𝔹^{wᵢ} × ∏ⱼ (memories as maps from address words to data words),
- I = ∏ 𝔹^{vⱼ}, O = ∏ 𝔹^{u_k},
- δ: S × I → S and λ: S × I → O given by expressions over fixed-width bit vectors (the operations of SMT-LIB's theory QF_BV, or of BTOR2),
- s₀ the reset values.

A run on an input stream x₀x₁… is the stream of outputs λ(sₜ, xₜ) with sₜ₊₁ = δ(sₜ, xₜ). Combinational loops are excluded by requiring that the dependency graph of the combinational expressions (wires) be acyclic, which is the register-transfer form of the design's guarded-loop condition (§3.4). Multiple clock domains are a product of such machines advanced at the union of their edge times, with every crossing passing through a synchroniser whose own behaviour is modelled (metastability resolved in a declared number of cycles, or abstracted as a non-deterministic delay of one or two cycles). Memories with several ports need a declared read-during-write rule (old data, new data or undefined), which is where the open tools differ most and where an IR must be explicit. Undefined values (X) are best excluded from the IR's semantics altogether, with every register reset, so that the interpreter, Verilator (which is two-state) and a formal tool agree.

This is the semantics already used in practice. The Btor2 format and the BtorMC model checker give exactly such word-level transition systems a textual form (Niemetz et al. 2018) {mem}, and SymbiYosys's btor engines consume it (§5.4.1) {txt}. Formal semantics of the source languages exist: an executable semantics of Verilog in the K framework (Meredith et al. 2010) {mem}; a proof-producing translator for Verilog development in HOL4 (Lööw and Myreen 2019) {mem}; Kami, a Coq platform for parametric hardware with modular verification (Choi et al. 2017) {mem}; and Kôika, the "essence of Bluespec", a core rule-based language whose verified compiler produces circuits proved to behave "one rule at a time" (Bourgeat et al. 2020) {txt}. The synchronous languages Lustre and Esterel gave the same model its first programming languages (Halbwachs et al. 1991; Berry and Gonthier 1992) {mem}. Lee and Sangiovanni-Vincentelli's tagged-signal framework places synchronous models among the others the design composes (discrete events at L2, synchronous at L4) and is the right citation for the claim that the two meet at transactors (Lee and Sangiovanni-Vincentelli 1998) {mem}.

Two consequences matter for the design. The interpreter of the IR is then a direct implementation of δ and λ over bit vectors, and the refinement L4 → L3 is a simulation relation between a Mealy machine and a DEVS component observed at clock edges, which is decidable on finite runs by comparing traces. And because the semantics is a word-level transition system, the IR can be emitted not only to Verilog for simulation and synthesis but to Btor2 or to RTLIL for formal proof, from the same object, without passing through a Verilog parser.

#### 5.1.6 Circuits as String Diagrams

Ghica, Jung and Lopez gave digital circuits a diagrammatic semantics in a symmetric traced monoidal category with delay, in which feedback is a trace and circuits are equal when their diagrams are equal modulo the category's equations (Ghica, Jung and Lopez 2017) {mem}; the record is LIPIcs 82, CSL 2017, paper 24, pages 24:1–24:16 {txt}. Ghica, Kaye and Sprunger then gave sequential circuits three sound and complete semantics: a denotational one as stream functions with certain properties, an operational one with reductions that model how a circuit processes a value (including a reduction that eliminates feedback not guarded by a delay), and an algebraic one with equations that bring any circuit to a normal form, so that observational equivalence, bisimilarity and equality in the algebra coincide (Ghica, Kaye and Sprunger 2022) {abs}.

For the design (§3.6) this literature confirms three things and qualifies one. It confirms that port types as objects, components as morphisms, juxtaposition as tensor, wiring as composition and feedback as trace is a complete account of synchronous circuits, not only a convenient notation. It confirms that kategoria's string diagrams, equal exactly when isomorphic, already decide the *syntactic* equality of two descriptions, and that equality modulo the equations of a theory is the harder question, which the CLAUDE.md entry for kategoria already lists as not built. It confirms that the design's guarded-loop condition is the delay-guarded feedback of these papers. The qualification is that Ghica, Kaye and Sprunger give non-delay-guarded feedback a meaning by an extra reduction, so that some combinational cycles (Malik's cyclic circuits) are well defined; the design is right to refuse them at admission, since none of the downstream tools (Verilator, Yosys, OpenSTA) accepts them reliably, but the theory note should say that the refusal is a design choice, not a semantic necessity. Energy remains outside the category, as §3.6 says: it is additive over composition but is a measure on runs, not a functor.

### 5.2 Hardware Construction Languages and Intermediate Representations

#### 5.2.1 Three Families

The languages in which register transfer is written today fall into three families, and the family decides what a single-source simulator and generator can be.

- **Hardware construction languages embedded in a host language.** A program in the host language runs and *builds* a circuit as a data structure, which is then emitted. Chisel (Scala), SpinalHDL (Scala), Amaranth, MyHDL, PyMTL3 and PyRTL (Python), Clash (Haskell, by compiling a subset rather than by running), Hardcaml (OCaml) and ROHD (Dart) are of this kind. The host language is the generator language; parameters, loops and recursion in it elaborate the circuit.
- **Rule-based languages with their own semantics.** Bluespec and its core Kôika describe hardware as guarded atomic rules, scheduled by the compiler so that the circuit behaves as if one rule fired at a time.
- **Compiler intermediate representations.** FIRRTL, CIRCT's dialects, LLHD, Calyx, Yosys's RTLIL, and the formal exchange formats Btor2 and AIGER are targets, not languages one writes; a front end emits them and a back end lowers them.

The design's register-transfer IR (§11.3) is of the first kind, embedded in C++: a builder API constructs modules, registers, wires and memories, and the description's elaborator drives it. Its value is that the machine description, the L3 behavioural models and the L4 register transfer live in one language and one build. Its cost is that it must emit one of the third family's formats to reach any external tool.

#### 5.2.2 Chisel, FIRRTL and CIRCT

**Chisel** is a hardware construction language embedded in Scala (Bachrach et al. 2012) {mem}; the record is DAC 2012, pages 1216–1225 {txt}. It is the most mature language of its family: its repository is under Apache-2.0 {txt}, and its latest release on 2026-12-06 was 7.17.0 of 18 November, whose notes record that firtool is fetched from GitHub after version 1.162.0 {txt}. Chisel elaborates to **FIRRTL**, an intermediate representation with a written, versioned specification; the specification's repository shows files declaring FIRRTL versions up to 4.0.0 {txt}, and its licence file could not be found at the expected path in this session. FIRRTL was introduced, with the argument that hardware construction languages need a compiler framework of transformations, by Izraelevitz et al. (2017) {mem}. Since Chisel 5 the FIRRTL compiler is **firtool**, part of CIRCT, not the earlier Scala FIRRTL compiler {mem}.

**CIRCT** applies MLIR (Lattner et al. 2021) {mem} to hardware. It is an LLVM incubator project under Apache-2.0 with LLVM exceptions {txt}. Its documented dialects include HW, Comb and Seq (the core: modules and ports, combinational operations on integers of fixed width, and registers), SV (SystemVerilog constructs for emission), FIRRTL, Arc (the simulation dialect), LLHD, Calyx, Handshake, ESI, Moore (a SystemVerilog front end), Verif, LTL and SMT {txt}. The core dialects are close to the IR §11.3 proposes: an `hw.module` with typed ports, `comb` operations over `iN`, and `seq.compreg` registers with clock and reset. They differ in one respect that matters for a single source: CIRCT's textual IR is MLIR's generic or custom assembly, which changes as the dialects evolve; it is not a versioned interchange format in the way FIRRTL's specification is {mem}. Emitting CIRCT text from our own IR therefore ties the emitter to a pinned CIRCT version, while emitting FIRRTL text ties it to a versioned specification that firtool reads.

*For the design.* Chisel would add Scala and a JVM and split the machine description (C++) from the generator (Scala), while its strengths (parameterised generators, Rocket Chip and Chipyard, Diplomacy) overlap with what the machine description already does as data. CIRCT used as a library from C++ is the strongest technical option for a C++ project (its core dialects can be built directly through MLIR's C++ API, and firtool, Arcilator and CIRCT's formal tools then come free), at the price of linking against LLVM and MLIR, a build of considerable size and a moving API. CIRCT used as a text target from our own IR, through FIRRTL or the core dialects at a pinned version, keeps the core free of the dependency and puts CIRCT at the edge, where the design wants every EDA tool (§11.5, invariant 9).

#### 5.2.3 SpinalHDL, Amaranth, MyHDL, PyMTL3 and Other Embedded Languages

**SpinalHDL** is a Scala-embedded language whose core is under LGPL-3.0 and whose library and other components are under MIT, as its README states; the README's dependency examples name version 1.14.2, and it generates VHDL and Verilog {txt}. Its simulation API drives Verilator and other simulators from Scala {mem}.

**Amaranth** is a Python-embedded language under BSD-2-Clause {txt}; the latest release on PyPI on 2026-12-06 was 0.5.10 {txt}, and its change log lists an unreleased 0.6.0 that adds `Period` objects for simulation time, removes `Record`, `hdl.Memory` and `lib.coding`, and moves the Gowin platform to `nextpnr-himbaechel` {txt}. Amaranth's back end emits Yosys's RTLIL directly (`back.rtlil`) and obtains Verilog by running Yosys, falling back to the `amaranth-yosys` package when a compatible Yosys is not installed {txt}; it has its own Python simulator {mem}. Its platform layer targets the open FPGA toolchains (§5.6.1) {mem}. Amaranth is the closest existing precedent for the design's approach: a small IR of modules, signals, statements and memories, built by a host-language API and emitted as RTLIL, with Verilog obtained through Yosys rather than written by its own printer.

**MyHDL** is a Python library under LGPL-2.1 {txt}, at version 0.11.52 on PyPI {txt}, which converts a restricted subset of Python generators to Verilog and VHDL (Decaluwe 2004) {mem}. Its event-driven, generator-based modelling style is closer to a simulation language than to a construction language. **PyMTL3** (BSD-3-Clause {txt}; version 3.1.17 on PyPI {txt}) is a Python framework for hardware modelling, generation, simulation and verification at several levels in one language, with Verilog import through Verilator and emission (Jiang et al. 2020) {mem}; the record is *IEEE Micro* 40(4), 58–66 {txt}. Its idea of mixing functional, cycle-level and register-transfer models of one component in one framework is the design's levels L1, L3 and L4 in a different host language, and its paper is the nearest published account of what the design calls mixed-level simulation by transactors (§4.2). **PyRTL** (BSD licence per PyPI, version 1.0.3 {txt}), **Hardcaml** (OCaml, MIT {txt}) and **ROHD** (Dart, BSD-3-Clause {txt}) belong to the same family and add nothing the design needs.

#### 5.2.4 Clash, Bluespec and Kôika: Semantics First

**Clash** compiles a subset of Haskell, in which a synchronous circuit is a function on signals (streams), to VHDL, Verilog and SystemVerilog (Baaij et al. 2010) {mem}; the record is DSD 2010, pages 714–721 {txt}, and `clash-prelude` is under BSD-2-Clause on Hackage {txt}. Its model of circuits as stream functions is exactly the denotational semantics of §5.1.6, and it is the cleanest example of a language whose semantics a mathematician can state; it is in Haskell, which the design does not use.

**Bluespec**'s compiler, `bsc`, was released as open source by Bluespec Inc. under BSD-3-Clause {txt} (in January 2020 {mem}); it compiles Bluespec SystemVerilog and Bluespec Haskell (Bluespec Classic) to Verilog and includes the Bluesim simulator {txt}. Its model of guarded atomic actions scheduled by the compiler was presented in a tutorial at MEMOCODE 2004 (Nikhil 2004) {mem}; the verified record is a two-page tutorial abstract, pages 69–70 {txt}. **Kôika**, under LGPL-2.1 {txt}, is a core of Bluespec with a Coq semantics and a verified compiler to circuits, whose generated circuits are proved to behave one rule at a time; its C++ model generator (Cuttlesim) is separate and unverified {txt} (Bourgeat et al. 2020, PLDI, pages 243–257 {txt}).

*For the design.* Rule-based semantics would suit a router (rules for route computation, allocation and traversal, each atomic) and would make protocol properties easier to state. But it changes what a cycle is: the compiler, not the author, decides which rules fire together, and the cycle-level behaviour the design wants to declare and to calibrate L2 against (§4) becomes a property of the schedule. The design should borrow Kôika's *semantics* (atomic rules, one-rule-at-a-time as the reference meaning, the compiled circuit held to it) as a way of writing the L3 behavioural models of routers, not adopt the language.

#### 5.2.5 Compiler IRs for Hardware: LLHD, Calyx, RTLIL and the Formal Exchange Formats

**LLHD** is a multi-level IR for hardware description languages, with a behavioural level for simulation, a structural level for synthesis and a netlist level, proposed as the target of SystemVerilog and VHDL front ends (Schuiki et al. 2020) {mem}; the record is PLDI 2020 {txt}. Its repository is under Apache-2.0 and MIT and says LLHD is being developed as part of CIRCT, where it is a dialect {txt}. Its value for the design is conceptual: it shows that one IR can hold the simulation level and the synthesis level of a description if the levels are explicit, which is the design's L3/L4 split made into an IR.

**Calyx** is an IR for compilers that generate accelerators: groups of assignments with control (sequence, parallel, while, if) and a compiler that lowers the control to finite-state machines (Nigam et al. 2021) {mem}; the record is ASPLOS 2021, pages 804–817 {txt}. Its repository is under MIT and compiles to Verilog or CIRCT {txt}. Calyx is the right model for a neuromorphic core's *controller* (the phases of a step, §6.7, are sequence, parallel and loop over neurons), and its separation of structure (cells and wires) from control is one the design's IR could copy for controllers. Filament, from the same group, types hardware modules by timelines of when their ports are valid (Nigam, Azevedo de Amorim and Sampson 2023) {mem}; the record is *Proc. ACM Program. Lang.* 7(PLDI), 343–367 {txt}. Its timeline types are a static form of the design's port latencies and initiation intervals, and would be the way to *check* that a pipelined neuron engine meets the latency the description declares.

**RTLIL** is Yosys's internal representation, with a textual form that Yosys reads and writes (Wolf and Glaser 2013 describe Yosys's architecture) {mem}. It holds modules, wires with widths, cells of Yosys's internal library (`$add`, `$mux`, `$dff`, `$mem_v2` and so on), processes and memories. It has no published formal specification and its cell library evolves, but it is what Yosys synthesises from, what SymbiYosys proves on, and what Amaranth emits {mem}. Emitting RTLIL avoids every ambiguity of Verilog parsing (Yosys's SystemVerilog support is partial without a third-party front end) {mem}.

**Btor2** gives word-level transition systems (sorts of bit vectors and arrays, states with init and next, bad-state and constraint properties) a line-based text form (Niemetz et al. 2018) {mem}; **AIGER** does the same at bit level. Both are the formal tools' own inputs. Since the IR's semantics is a word-level transition system (§5.1.5), a Btor2 emitter is a short program, and it lets the design run model checkers on its own IR without Yosys.

#### 5.2.6 C++-Embedded Description: SystemC, XLS and Our Own

**SystemC** (IEEE 1666-2011; its reference implementation under Apache-2.0 {txt}) is the established C++ library for modelling at the transaction and cycle levels. Its synthesisable subset is accepted by commercial HLS tools, but there is no open synthesis path from SystemC to gates of any maturity {mem}. Its kernel's evaluate–update semantics and delta cycles give a deterministic order within one thread, but its parallel simulation is not standard {mem}; the design's own kernel (§9.1) is the better base for the determinism it requires (§2.6). **XLS** (Apache-2.0 {txt}) is Google's HLS toolchain with its own dataflow language DSLX and a C++ front end, producing Verilog through a scheduled IR {mem}; it is an HLS tool (§5.1.4) and suits the neuron engine at most.

Other C++-embedded HDLs have existed (CHDL, Cash, and others) {mem}, none with a community or a maintenance record that would make them a dependency. A C++-embedded register-transfer IR written for the design is therefore not a duplication of a mature open tool: in C++, the only mature options are SystemC (no open synthesis path) and CIRCT used as a library (a heavy dependency). This is the strongest argument for §11.3's recommendation.

#### 5.2.7 Comparison

The table compares the candidates as targets or alternatives for the design's register transfer. "Emit from our IR" says what our C++ IR would write to reach the tool's ecosystem; "single source" says what adopting the tool would mean for one description interpreted twice (§2.1).

| Tool | Host or form | Licence (verified) | Maturity, 2026-12-06 | Emit from our C++ IR | Single source |
|---|---|---|---|---|---|
| Chisel | Scala embedded | Apache-2.0 | 7.17.0; large ecosystem | FIRRTL text, read by firtool | splits description (C++) and generator (Scala) |
| FIRRTL | IR, versioned spec | spec licence not found | versions to 4.0.0 in spec | direct text emitter | keeps C++ single source; reaches firtool, ESSENT (older FIRRTL) |
| CIRCT (HW/Comb/Seq, firtool, Arcilator) | MLIR dialects, C++ | Apache-2.0 with LLVM exceptions | active; textual IR not versioned | MLIR text at a pinned version, or C++ API | single source if linked; heavy dependency |
| SpinalHDL | Scala embedded | core LGPL-3.0, lib MIT | 1.14.2 | none needed | second language |
| Amaranth | Python embedded | BSD-2-Clause | 0.5.10; 0.6 unreleased | none needed (shows RTLIL route) | second language at the core |
| MyHDL | Python library | LGPL-2.1 | 0.11.52 | none | second language |
| Clash | Haskell subset | BSD-2-Clause | maintained | none | second language |
| Bluespec bsc | BSV, BH | BSD-3-Clause | open since 2020 | none | changes the meaning of a cycle |
| PyMTL3 | Python framework | BSD-3-Clause | 3.1.17 | none | second language; model of mixed levels |
| Calyx | IR for accelerators | MIT | active | Calyx text for controllers | partial (control only) |
| LLHD | multi-level IR | Apache-2.0 and MIT | now a CIRCT dialect | via CIRCT | conceptual |
| Kôika | Coq-embedded rules | LGPL-2.1 | research | none | semantics to borrow |
| RTLIL | Yosys's IR | Yosys: ISC | stable in practice, no spec | direct text emitter | keeps C++ single source; reaches Yosys, SBY, eqy |
| Btor2 / AIGER | formal exchange | (formats) | stable | direct text emitter | keeps C++ single source; reaches model checkers |
| SystemC | C++ library | Apache-2.0 | IEEE 1666-2011 | none | C++, but no open synthesis |
| XLS | DSLX / C++ HLS | Apache-2.0 | active | none | HLS only |
| Our own IR | C++ embedded | MIT (ours) | to be written | (the source) | single source by construction |

#### 5.2.8 Emission from a C++ RTL IR

If the design keeps its own IR, the order of emitters follows from what each reaches:

1. **Verilog, in a conservative subset of Verilog-2005 with a few SystemVerilog conveniences avoided** (no interfaces, no packed structs across ports, `always @(posedge clk)` blocks with non-blocking assignments for registers, continuous assignments for wires, memories as arrays with explicit read and write ports). Every open tool reads it: Verilator, Icarus, Yosys, and the FPGA flows. It is also the format a reviewer of hardware expects to read.
2. **RTLIL text**, for synthesis and formal proof with Yosys without a Verilog front end in between, as Amaranth does. This removes one translation from the chain that the equivalence check must cover.
3. **Btor2**, for model checking the IR directly (§5.4).
4. **FIRRTL text**, optionally, at a declared specification version, to reach firtool (and through it CIRCT's optimisations, Verilog emission and Arcilator) and ESSENT. This is the route by which "later perhaps CIRCT's core dialects as text" (§11.3) is best taken: FIRRTL is versioned, CIRCT's textual IR is not.

Each emitter is a pure function from the IR to text, which fits the pure core (§3.3 of CLAUDE.md, invariant 9 of the design). Each needs its own round-trip or equivalence check: the Verilog through Verilator against the interpreter (§5.3.4), the RTLIL and the Verilog against each other through eqy (§5.4.3), the Btor2 by a model checker's simulation of a trace the interpreter produced.

### 5.3 Simulation of Register Transfer

#### 5.3.1 Verilator, and the Licence of What It Generates

Verilator compiles Verilog and SystemVerilog into a C++ or SystemC model that is then compiled and run; its documentation describes it as "not a traditional simulator but a compiler" producing a "source-level multithreaded C++ or SystemC 'model'" {txt}. Its licence is LGPL-3.0-only or Artistic-2.0, at the user's choice, as the documentation's footer states; the repository's LICENSE file holds the LGPL-3.0 text {txt}. Its FAQ answers the question the design must ask: "Your SystemVerilog, VPI/DPI, or main() C++ code remains under your own license"; changes to Verilator's own sources or headers must be released under the LGPL; commercial products based on Verilator are allowed {txt}. The FAQ does not state the status of the generated C++ itself, nor of the unmodified runtime headers it is compiled with {txt}. The reading consistent with both licences is that the generated model is a product of the user's input, while the runtime headers it includes are Verilator's and are used under the Artistic-2.0 option or under the LGPL's conditions for combined works. For the design this means: Verilator is run at the edge (as §11.4 and Phase 9 already say), its generated models are build products, never committed and never compiled into the MIT-licensed core, and a check that compares our interpreter with Verilator lives in a work or an experiment, with its outputs kept as fixtures.

Verilator is two-state, cycle-based for synthesisable code, and since version 5 also supports timing constructs {mem}. Its speed comes from treating the design as a netlist and reordering evaluation, which event-driven simulators cannot easily do, as its FAQ explains {txt}. That makes it the right independent implementation for the L4 check: it shares no code with our interpreter, it is fast enough to run long stimuli, and its two-state semantics matches the X-free semantics recommended in §5.1.5.

#### 5.3.2 Icarus Verilog, ESSENT, Arcilator and GSIM

**Icarus Verilog** is an event-driven, four-state Verilog simulator under GPL-2.0 {txt}. It is slow beside Verilator but interprets Verilog's scheduling semantics (with X and Z) more literally {mem}, which makes it a useful second opinion on the emitted Verilog and the natural simulator for gate-level netlists with their cell models. As a GPL tool it is run outside the code only.

**ESSENT** generates a C++ simulator from FIRRTL, exploiting low activity factors: it partitions the design and skips the evaluation of partitions whose inputs did not change (Beamer and Donofrio 2020) {mem}; the record is DAC 2020, pages 1–6, titled "Efficiently Exploiting Low Activity Factors to Accelerate RTL Simulation" {txt}. Its licence is Lawrence Berkeley National Laboratory's BSD-style licence (three conditions, with the U.S. Department of Energy notice) {txt}, and its README says that "this version of essent does not support multiple clocks" {txt}. ESSENT's idea is exactly the design's idle skipping (§9.5, P9) applied inside a register-transfer simulator: a sparse spiking machine has low activity, and an L4 interpreter that skips unchanged partitions inherits ESSENT's speed-up for the same reason.

**Arcilator** is CIRCT's cycle-accurate simulator, which compiles the core dialects through the Arc dialect to LLVM IR without exporting Verilog; its authors' talk at the 2023 LLVM Developers' Meeting reports performance comparable to Verilator (Erhart et al. 2023) {txt}; how the comparison was made is not stated on the slides read here {mem}. **GSIM**, a recent simulator, reports speed-ups over Verilator of 7.34× for booting Linux on XiangShan and 19.94× for CoreMark on Rocket, from optimisations at the supernode, node and bit levels (Chen et al. 2025) {abs}. These show that register-transfer simulation is still an active area, and that the design's own interpreter should first be simple and correct, with speed taken from idle skipping and from mixing levels rather than from competing with compiled simulators.

#### 5.3.3 cocotb and Testbenches Generated from the Reference

**cocotb** drives a simulator from Python coroutines through the simulator's VPI or VHPI interface, so that one testbench runs on Icarus, Verilator and commercial simulators {mem}. It is under BSD-3-Clause {txt} and at version 2.1.0 on PyPI {txt}. The design generates its unit testbenches from L1 (§11.4); cocotb is one way to apply them to emitted Verilog at the edge, but a C++ harness around Verilator's model, reading the same stimulus and expected outputs from files, avoids a Python layer and keeps the comparison in the same language as the interpreter. cocotb is the better choice when the same tests must also run on Icarus or on a gate-level netlist.

#### 5.3.4 Co-Simulation and Equivalence in Practice

Three practices from the open processor projects carry over.

- **Lock-step comparison with a golden model.** RISC-V projects run the register transfer and an instruction-set simulator side by side and compare architectural state at every retired instruction (for example, the "difftest" framework of the XiangShan project) {mem}. The design's version is to run L3 (behavioural C++) and L4 (the IR's interpreter) on the same stimulus and compare at every clock edge the values of declared observation points (ports, registers named in the description), then compare the IR's interpreter with Verilator on the emitted Verilog the same way. Comparing hashes of state per cycle and dumping VCD only from the first divergent cycle keeps long runs cheap.
- **Differential testing across simulators.** Running the emitted Verilog on Verilator and Icarus and requiring equal traces catches emitter outputs that depend on a simulator's interpretation (an uninitialised register, a race between blocking assignments). This costs little and should be routine.
- **Constrained random stimulus with coverage.** Testbenches generated from L1 should include random traffic patterns (uniform, hot-spot, transpose for routers; random spike rasters for cores) and report which states of each controller and which arbitration outcomes were reached. Coverage of the router's allocator states is the measure of whether the L3/L4 comparison has exercised contention at all.

The design's transactor check (§4.2), an L2 component wrapped in transactors against its L3 counterpart, is the same practice one level up, and should share the harness.

### 5.4 Formal Verification

#### 5.4.1 SymbiYosys and Its Engines

**SymbiYosys** (SBY) is the front end of Yosys's formal flows, under the ISC licence {txt}. Its modes are `bmc` (bounded checking of safety properties), `prove` (unbounded proof of safety), `live` (unbounded proof of liveness properties written with `s_eventually`), `cover` (shortest traces to each cover point) and `prep` {txt}. Its engines {txt}:

| Engine | Back end | Modes |
|---|---|---|
| `smtbmc` | SMT-LIB 2 solvers: yices, boolector, bitwuzla, z3, mathsat, cvc4, cvc5 | bmc, prove (k-induction), cover |
| `btor` | btormc; pono; rIC3 | bmc and cover; bmc; bmc and prove |
| `aiger` | suprove; avy; rIC3; aigbmc | prove and live; prove; bmc and prove; bmc |
| `abc` | bmc3; sim3; pdr | bmc; bmc; prove |
| `itp` | interpolation-based checker | prove, bmc (no counterexample traces) |

Only `aiger` with `suprove` handles liveness {txt}. Properties are written as SystemVerilog assertions read by Yosys with `read_verilog -formal`; the open front end supports immediate assertions and a subset of concurrent ones, while full SystemVerilog Assertions need a commercial front end {mem}. For an IR of our own, this restriction does not bind: properties can be emitted as plain `assert`/`assume`/`cover` on registered monitor logic (a monitor automaton built from the property), or directly as Btor2 `bad` and `constraint` lines, which every engine above accepts.

#### 5.4.2 Deadlock Freedom and Protocol Compliance of Networks on Chip

Deadlock freedom of a routing function is a static property: for deterministic wormhole routing it holds if and only if the channel dependency graph is acyclic (Dally and Seitz 1987) {mem}; the record is *IEEE Transactions on Computers* C-36(5), 547–553 {txt}. The design decides it at admission with morphe (§5.4, §7.8 of the design), which is right and cheaper than any model checking. But acyclicity of the routing function is not deadlock freedom of the *implementation*: a router can still deadlock through its buffer management, a credit counter that leaks, a multicast branch that holds one buffer while waiting for another, or a protocol dependency between requests and responses. That is what formal verification of communication fabrics addresses.

The xMAS approach models a fabric in a small vocabulary of primitives (queues, functions, forks, joins, switches, merges, sources and sinks) with valid–ready channels, and decides deadlock freedom by generating inductive invariants that relate queue occupancies, then checking that no combination of blocked channels is consistent with them (Chatterjee, Kishinevsky and Ogras 2012; Gotmanov, Chatterjee and Kishinevsky 2011; Chatterjee and Kishinevsky 2010) {mem}; the records are *IEEE Design & Test of Computers* 29(3), 80–88, VMCAI 2011 in LNCS, pages 214–231, and CAV 2010 in LNCS, pages 321–338 {txt}. xMAS is the closest existing formalism to the design's L2 components and channels: its primitives are components with valid–ready ports, and its invariants are linear relations over queue counts. The design's L2 router model could be expressed in xMAS primitives and the invariants generated from the description, which would make "no deadlock at L2" a proved property rather than a simulated one.

For the register transfer, the practical recipe with open tools is:

1. **Protocol compliance as safety.** For every valid–ready port: valid, once raised, stays raised with stable payload until ready; for every credit port: the sender's credit count is never negative and never exceeds the receiver's declared buffer depth; flits of one packet are not interleaved with another's on one virtual channel. These are monitors emitted with the register transfer from the port disciplines the description declares (§3.2), proved by `prove` with k-induction or PDR.
2. **No loss and no duplication.** On a small mesh (2 × 2 or 3 × 3) with free inputs, a scoreboard monitor asserts that every injected flit is delivered once, to the right port. Proved with `prove` on small parameters.
3. **Bounded liveness as safety.** Liveness ("every flit is eventually delivered") is checked either with `live` on the `aiger`/`suprove` engine, or, more robustly, as the safety property "every flit is delivered within N cycles of injection under a fair arbiter", which BMC and induction handle. The bound N is itself a useful output: it is the worst-case latency the L2 model should not undercut.
4. **A deliberately cyclic configuration** (a ring with a routing function whose dependency graph has a cycle) should produce a counterexample trace, which is the formal counterpart of the design's P6 check that a cyclic configuration deadlocks in simulation.

Small instances suffice for the parametric argument when the router is the same at every node; the argument that a proof on a 2 × 2 mesh extends to k × k is a parameterised-verification claim that the theory note should state carefully or not make.

#### 5.4.3 Formal Equivalence

**EQY**, Yosys's equivalence-checking front end, is under ISC {txt}. It compares a *gold* and a *gate* design, partitions them into fragments matched by signal names, and proves each fragment with a `sat` strategy, by SymbiYosys, or not at all (`dummy`) {txt}; fragments are matched through the signals the two designs share by name {mem}. Yosys also has its own `equiv_*` passes, and ABC provides combinational (`cec`) and sequential (`dsec`) equivalence checking (Brayton and Mishchenko 2010) {mem}; the ABC record is CAV 2010 in LNCS, pages 24–40 {txt}.

In the design's path there are three equivalences to establish, and each has a tool:

| From | To | Check |
|---|---|---|
| L3 behavioural C++ | L4 IR | simulation in lock-step (no formal tool reads C++); bounded by coverage |
| L4 IR (interpreter) | emitted Verilog | simulation against Verilator; formally, IR→RTLIL against IR→Verilog→Yosys by eqy |
| emitted Verilog or RTLIL | synthesised netlist | eqy (gold: RTL; gate: Yosys's netlist), ABC `cec` per combinational cone |

Sequential equivalence after retiming or after register duplication is harder and should be avoided in the reference flow by synthesising without retiming, so that register correspondence holds and equivalence reduces to combinational checks per cone.

### 5.5 Open Physical Design

#### 5.5.1 Synthesis: Yosys and ABC

**Yosys** is the open synthesis suite, under the ISC licence {txt}, introduced as "a free Verilog synthesis suite" (Wolf and Glaser 2013) {txt}. It reads Verilog (and RTLIL), runs coarse-grain optimisation on word-level cells, maps memories, and hands combinational logic to ABC for technology mapping to a Liberty library {mem}. **ABC** is Berkeley's system for sequential synthesis and verification, under a permissive University of California licence {txt} (Brayton and Mishchenko 2010) {mem}; it performs AIG rewriting, technology mapping and the equivalence checks of §5.4.3.

#### 5.5.2 Place, Route and Flows: OpenROAD, OpenROAD-flow-scripts and LibreLane

**OpenROAD** is the open place-and-route application, under BSD-3-Clause {txt}, from the DARPA-funded project described in Ajayi et al. (2019) {mem} (DAC 2019, pages 1–4 {txt}). It integrates floorplanning, power-grid generation, global and detailed placement, clock-tree synthesis, global and detailed routing, parasitic estimation and extraction, and static timing through OpenSTA {mem}. **OpenROAD-flow-scripts** (ORFS) is the reference flow around it, its scripts under BSD-3-Clause, with tools, platforms and designs under their own licences as its README states {txt}; it ships reference designs per platform (for example `gcd`, `aes` and `ibex` for `sky130hd`) with their configuration and timing constraints {txt}.

**OpenLane** was efabless's flow for the SKY130 shuttles, described in Shalan and Edwards (2020) {mem} (ICCAD 2020, pages 1–6 {txt}). Its successor OpenLane 2 was renamed **LibreLane** and is now maintained under the FOSSi Foundation's stewardship; its repository is `librelane/librelane` under Apache-2.0 {txt}, and the FOSSi Foundation announced the release in August 2025 {sec}. The design's §11.5 should therefore name LibreLane (or ORFS) rather than OpenLane. IHP's open PDK names both "OpenLane Flow" and "LibreLane" as its digital flows {txt}.

#### 5.5.3 Timing and Power: OpenSTA

**OpenSTA** is the static timing analyser used by OpenROAD. It is dual-licensed: GPL-3.0, and commercially by Parallax Software "without the GPL's requirements"; its README says its development is exclusive to Parallax and that it is not supported by a public developer community {txt}. It reads Verilog netlists, Liberty libraries, SDC constraints, SDF delays and SPEF parasitics, and reads switching activities from VCD and SAIF files for power analysis, propagating activities with the help of CUDD {txt}. Power is computed from the Liberty library's internal-power and leakage tables and the net capacitances, with activities either annotated from a simulation or propagated from defaults {mem}.

For the design this is the tool that turns L4's switching activity into energy per action (§11.6): simulate the reference tile at L4 (or the netlist at gate level) on a workload whose actions the simulator counts, write the activity as VCD or SAIF, report power per instance over the interval, and divide by the counted actions. As a GPL tool it is run outside the code; only its reports, parsed at the edge, become coefficient tables.

#### 5.5.4 Layout and Verification: KLayout, Magic and Netgen

**KLayout** (GPL-3.0 {txt}) views and edits layouts and runs DRC and LVS decks; IHP's PDK provides its DRC and LVS rules and parametric cells for KLayout {txt}. **Magic** is under the historical University of California permission notice (1985, 1990) {txt}; it does DRC and parasitic extraction and is the layout tool of the SKY130 flows, and IHP's PDK supplies Magic tech files, extraction, DRC and LVS rules {txt}. **Netgen** does layout-versus-schematic comparison {mem}; its licence could not be read from its repository or its home page in this session.

#### 5.5.5 Open Process Design Kits

| PDK | Licence (verified) | Node and stack | Status stated by its maintainers | Standard cells | SRAM |
|---|---|---|---|---|---|
| SkyWater SKY130 | Apache-2.0 {txt} | "mature 180nm-130nm hybrid technology" {txt}; local interconnect plus five metals {mem} | "experimental preview / alpha release" in the repository's README {txt} | `sky130_fd_sc_hd`, `hdll`, `hs`, `ms`, `ls`, `lp`, `hvl` {mem}; `hd` has one threshold voltage {sec} | OpenRAM-generated macros; DFFRAM (flip-flop RAM, Apache-2.0 {txt}) {mem} |
| GlobalFoundries GF180MCU | Apache-2.0 {txt} | 180 nm, 3.3 V and 5 V devices {mem} | released under Apache-2.0 by GF and Google {txt} | 7-track and 9-track libraries (`gf180mcu_fd_sc_mcu7t5v0`, `mcu9t5v0`) {mem} | GF's SRAM macros, Apache-2.0 {txt}; sizes 64×8 to 512×8 {mem} |
| IHP SG13G2 | Apache-2.0 {txt} | 130 nm SiGe BiCMOS; 1.2 V thin-oxide logic, 3.3 V thick oxide; five thin metals, two thick metals (2 and 3 µm) and MIM {txt} | open SG13G2 PDK "early access"; SG13CMOS5L (CMOS only, four thin metals and one thick) "preview" {txt} | a base cell set "with limited set of standard logic cells" {txt}; 84 cells, including sequential and gated cells, per IHP's 2025 slides {txt} | single-port SRAM hard macros 1024×16, 1024×64, 1024×8, 2048×64, 256×48, 256×64, 4096×16, 4096×8, 512×64, 64×64, and an SRAM generator in development {txt} |

The `open_pdks` installer, which builds the SKY130 and GF180MCU kits for the open tools, is under Apache-2.0 {txt}. Of the three, IHP's is the one with the widest choice of SRAM macros, which matters for a neuromorphic core whose energy is dominated by synapse memory (§6.3 of the design); it is also the one with a free shuttle programme and an active Tiny Tapeout shuttle (§5.6.3).

#### 5.5.6 Memories: OpenRAM and Foundry Macros

**OpenRAM** is an open memory compiler in Python that generates SRAM layouts, netlists, Liberty timing and power models, LEF and Verilog from a technology description (Guthaus et al. 2016) {mem}; the record is ICCAD 2016, pages 1–6 {txt}, and the repository is under BSD-3-Clause {txt}. Its macros for SKY130 have been taped out on the shuttles {mem}. **DFFRAM** builds memories from standard-cell flip-flops or latches and is under Apache-2.0 {txt}; it is larger and hungrier per bit than an SRAM but needs no custom bit cell {mem}. IHP's and GlobalFoundries' own macros (§5.5.5) are foundry IP released under Apache-2.0 {txt}, with timing and power models from the foundry's characterisation {mem}.

For the design, the memory macros are where grade-A coefficients for synapse memory will come from: the Liberty files of a macro give read and write energy and leakage per macro at stated corners. The design's estimator after CACTI (§8.4) should be compared with these numbers macro by macro, and the comparison reported.

#### 5.5.7 What Open Flows Report, and How Far to Trust It

An open flow reports, per design: cell area and core and die area; standard-cell and macro counts; worst negative slack and total negative slack at a target clock after placement, clock-tree synthesis and routing, with parasitics estimated or extracted; and power split into internal, switching and leakage, by group (sequential, combinational, clock, macro) {mem}. Three published comparisons with commercial tools bound how far these numbers are from what a commercial flow would give.

- **Freitas et al. (2025)** compared an open flow with a commercial environment on three blocks in IHP's 130 nm open PDK; for a finite-state machine at 50 MHz the open flow reached 0.029 mm² post-layout and 4.37 mW estimated with 828 cells, the commercial flow 0.019 mm² and 2.00 mW with 497 cells, increases of 53% in area and 118% in power {abs}.
- **Basilisk** (Sauter et al. 2024; Scheffler et al. 2024): improving the Yosys and OpenROAD flow for a Linux-booting RV64GC SoC taped out in IHP's 130 nm technology raised its frequency by 2.3× to 77 MHz (51 logic levels) and reduced its logic area by 1.6× to 1.1 MGE against the baseline open flow, with 2.5× lower runtime and 2.9× lower peak memory {abs}. The baseline open flow was thus far from its own best, and the gap to a commercial flow depends on how much effort the scripts receive.
- **ForgeEDA** (Shi et al. 2025) benchmarked synthesis tools, including Yosys against a commercial tool, on a dataset of circuits {abs}; its reported ratios were seen in this session only in a search engine's summary and are not repeated here.
- **RosettaStone 2.0** (Jiang et al. 2026) offers complete register-to-layout reference flows on OpenROAD-Research for planar designs and face-to-face bonded three-dimensional ones, for like-for-like comparison of academic physical design {abs}; it is a benchmark framework, not a comparison with silicon.

What none of these establishes is the accuracy of open-flow *power* against silicon. The power reported is a model: Liberty tables characterised by the foundry at corners, activities from simulation or defaults, no glitch power when activities are propagated statistically, and parasitics estimated before extraction {mem}. The design's §11.6 calls synthesised coefficients grade A "for that node"; this survey suggests a qualification: grade A should mean "synthesised and analysed by us at that node with activities from our own simulation", and the profile should still carry an interval, since the open-flow power can differ from a commercial estimate by a factor of two on small blocks (Freitas et al. 2025) and from silicon by an unknown amount. Measured silicon, from a shuttle, is the only way to close that loop (§5.6.3).

### 5.6 Prototypes and Fabrication

#### 5.6.1 Open FPGA Toolchains

The open FPGA flow is Yosys for synthesis and **nextpnr** for placement and routing (ISC {txt}), with bitstream databases from reverse-engineering projects (Shah et al. 2019) {mem}; the record is FCCM 2019, pages 1–4, titled "Yosys+nextpnr: An Open Source Framework from Verilog to Bitstream for Commercial FPGAs" {txt}. The device families and their databases:

| Family | Database project | Licence | Status |
|---|---|---|---|
| Lattice iCE40 | Project IceStorm | ISC {txt} | mature {mem} |
| Lattice ECP5 | Project Trellis | ISC {txt} | mature {mem} |
| Lattice Nexus (CrossLink-NX, Certus-NX) | Project Oxide | (not read) | supported by nextpnr {mem} |
| Gowin | Apicula | (not read) | supported; Amaranth's 0.6 moves to `nextpnr-himbaechel` {txt} |
| AMD/Xilinx 7-series | Project X-Ray (ISC {txt}); openXC7's `nextpnr-xilinx` (ISC-style {txt}) | — | openXC7 describes support for Kintex-7, Artix-7, Spartan-7 and Zynq-7 {sec}; upstream nextpnr's README calls Xilinx work "not upstream and not intended for end users" {sec} |

F4PGA (formerly SymbiFlow) took the other route, with VPR as the place-and-route engine (Murray et al. 2020) {mem}; the record is *IEEE Micro* 40(4), 49–57 {txt}. For the design's prototype (§11.7) the ECP5 is the safest target: its flow is mature and fully open, and its largest device is large enough for a tile.

#### 5.6.2 Boards for a Neuromorphic Tile

Lattice's family table gives the ECP5 LFE5U-85 84 k LUTs, 3,744 kbit of embedded block RAM, 669 kbit of distributed RAM and 156 multipliers of 18 × 18 bits; the LFE5U-45 has 44 k LUTs, 1,944 kbit of block RAM and 72 multipliers {txt}. A core of ODIN's size (256 neurons, a 64 k-synapse crossbar; §5.7) with 4-bit weights {mem} needs 256 kbit of synapse memory, so the block RAM of an LFE5U-85 holds the synapse memories of about fourteen such cores, or of many more cores of sparse rows at lower density; the multipliers and LUTs are rarely the binding constraint for neuron engines of the design's kind. Boards with the 85 k device and external SDRAM exist (the ULX3S among them) {mem}; their prices and stock were not read in this session. An iCE40 UltraPlus board (small LUT count, a large single-port RAM) is enough for a single small neuron engine and a test of the flow, not for a tile with a router {mem}. Artix-7 boards would allow larger tiles but depend on the experimental openXC7 flow.

Any board is the user's decision at Gate E (§11.7 of the design), and the design is right that nothing depends on it. The FPGA's role is to hold the register transfer to L1 on long runs at hardware speed and to exercise the host interface; its energy says nothing about an ASIC's, and should never be written into a coefficient table.

#### 5.6.3 Shuttles in 2025–2026

The landscape changed in 2025. **Efabless**, which ran the Google-sponsored Open MPW shuttles on SKY130 from 2020 and the paid chipIgnite programme {mem}, shut down "until further notice"; Tiny Tapeout's notice of 1 March 2025 reported it, paused its own SKY130 shuttles and announced work with IHP and on GF180 {txt}. Efabless's founders started **ChipFoundry**, and ChipFoundry acquired Efabless's assets in September 2025 according to a press release {sec}. As read on 2026-12-06:

| Route | Process | Terms as the public page states | Schedule and lead time |
|---|---|---|---|
| **ChipFoundry chipIgnite** | SkyWater 130 nm | "$14,950" per tapeout; "up to 15mm² of die space with a standard I/O ring"; 100 QFN-packaged parts or bare die {txt} | CI2612: commitment 4 Nov 2026, tapeout 7 Dec 2026, delivery 25 May 2027; CI2705 tapeout 19 May 2027; CI2709 tapeout 22 Sep 2027 {txt}: about five and a half months from tapeout to delivery |
| **wafer.space** | GF180MCU (five metals, MIM and MOS capacitors) | slots of 20.12 mm² ($7,000 early bird, $8,000 standard), 9.93–9.94 mm² ($4,000 / $5,000) and 4.9 mm² ($2,000 / $3,000); 1,000 dies per slot {txt} | Run 3: purchase deadline 9 Dec 2026, clean GDS 16 Dec 2026, parts shipped Q2 2027 {txt} |
| **IHP free MPW (FMD-QNC)** | SG13G2, SG13CMOS | seven runs in 2024–2025 (tapeouts 22 May 2024 to 15 Sep 2025, 10 to 220 mm² per run); for non-economic activities; samples remain IHP's and are hired under an agreement; preference for designs under 2 mm², all data open, DRC-clean, first submissions, open tools {txt} | concept for 2026 and later: two open-source runs a year "only if enough requests"; prices for proprietary users of 1,500 € (academic) and 2,400 € (industry) on an SG13C run and 3,500 € and 5,800 € on an SG13G2 run, whose income is to lower the cost for open source; the open-source line reads "Tiny Tapeout 3500 € down to 2400 €", its unit (per design or per area) not stated {txt} |
| **Tiny Tapeout** | SKY130 (fab runs named CI-…), IHP (IHP-…), GF180 (WS-…) | price by design size, shuttle and analogue or digital, from a calculator {txt}; tiles of about 160 × 100 µm for TT04–TT10 {txt}; 24 general-purpose I/O (8 in, 8 out, 8 bidirectional) and a clock of "at least 50MHz" {txt}; IHP chips lent for up to two years and shipped to the EU or Switzerland only {sec} | 2026 closed runs: TTIHP26a (283 projects, chips expected 2027-02-28), TTSKY26a/b (expected 2027-02-14), TTGF26a/b (expected 2026-11-07), TTSKY26c (2027-03-11), TTIHP26b (2027-06-30), TTSKY26d/e (closed 2026-11-30, expected 2027-05-25) {txt}; the FAQ says manufacture takes six to nine months, and to "expect up to 1 year's wait time" {txt} |
| **Europractice** | GlobalFoundries, IHP, TSMC, X-FAB and others | MPW and mini@sic runs; design kits under NDA or DKLA; unpackaged, untested prototypes by default; price lists on separate pages {txt} | not read |

Tiny Tapeout's own account of the platform is Venn (2024) {mem} (*IEEE Solid-State Circuits Magazine* 16(2), 20–29 {txt}). Google's free shuttles through efabless (the Open MPW programme on SKY130, and GF180MCU shuttles) {mem} have ended with efabless; no free SKY130 shuttle was found in this session.

For the design, the realistic first silicon is a Tiny Tapeout design of a few tiles: one neuron engine with a small synapse memory in flip-flops, its controller and a serial host interface, enough to measure energy per synaptic operation at a known node and hold it to L1. A whole tile with SRAM macros and a router fits a wafer.space slot or a chipIgnite die. The IHP route is the cheapest for European academic work and the one with the most SRAM macros, at the cost of chips that remain IHP's property and a selection process.

### 5.7 Open Neuromorphic Register-Transfer Designs

#### 5.7.1 What Is Open, and Under What Terms

Few digital neuromorphic chips have published their register transfer, and those that have use hardware licences rather than software ones. The table lists what was found, with the licence read from each repository on 2026-12-06.

| Design | What it is | Process or target | Licence of the RTL (verified) | Use for the design |
|---|---|---|---|---|
| **ODIN** (Frenkel et al. 2018) | one core, 256 neurons, a 64k-synapse crossbar with SDSP online learning; neurons that reproduce the 20 Izhikevich behaviours phenomenologically {txt}; 4-bit weights {mem} | 28 nm FDSOI; 0.086 mm², 12.7 pJ per synaptic operation (from the title) {txt} | Solderpad Hardware Licence 2.0 (an Apache-2.0 wraparound); documentation CC BY 4.0 {txt} | the reference small core: a measured chip whose RTL is open, so that our L1–L4 can be held to its published energy and its RTL |
| **ReckOn** (Frenkel and Indiveri 2022) | a recurrent SNN processor with a modified e-prop learning rule over second-long timescales {txt} | 28 nm, under 1 mm² (from the title) {txt} | Solderpad Hardware Licence 2.1; documentation CC BY 4.0 {txt} | a reference for an on-chip learning engine |
| **MorphIC** (Frenkel, Legat and Bol 2019) | four cores, binary weights, stochastic spike-driven online learning, 738k synapses per mm² (from the title) {txt} | 65 nm {txt} | RTL not found public {mem} | published figures only |
| **RANC** (Mack et al. 2021) | a reconfigurable architecture that emulates TrueNorth-like cores, with a C++ simulator and RTL for FPGA {mem} | FPGA | MIT {txt} | the only MIT-licensed multi-core reference with a router; its simulator and RTL can be held to each other |
| **SNE** (Di Mauro et al. 2022) | an energy-proportional accelerator for sparse event-based convolutions (from the title) {txt} | PULP platform | Solderpad Hardware Licence 0.51 {txt} | a reference for event-driven datapaths and their energy proportionality |
| **QUANTISENC** (Matinizadeh et al. 2024) | a configurable digital core of quantised LIF neurons with current-based synapses, layers and neurons set by software {abs} | FPGA and ASIC flows {abs} | not verified | a configurable core to compare with |
| **SONIC** | built on QUANTISENC {sec} | — | MIT {txt} | as above, with a licence we can read |
| **NeuroCoreX** (Gautam et al. 2025) | an open FPGA emulator of SNNs with on-chip learning {abs} | FPGA | not verified | an FPGA reference |
| **SNAP-V** (Gunawardana et al. 2026) | a RISC-V SoC for small SNNs with two accelerators, one on a bus and one on a network on chip, reporting 1.05 pJ per synaptic operation {abs} | 45 nm CMOS {abs} | not verified | a reference for the choice between a bus and a network inside a small tile |
| **Tiny Tapeout LIF neurons** | single LIF neurons in a tile, for example an 8-bit Q4.4 fixed-point neuron with saturating arithmetic and a refractory period on a SKY130 shuttle, and several on IHP's 25b shuttle {sec} | SKY130, IHP SG13G2 | per project (Tiny Tapeout requires an open licence {mem}) | the scale of a first silicon test of our own |

Two open networks on chip are references for the router rather than the neurons.

- **FlooNoC** (Fischer et al. 2023; 2025) is a wide network on chip for AXI4 traffic, reported at 645 Gb/s per link and 0.15 pJ per byte per hop (from the 2025 title) {txt}; its package declares SHL-0.51 {txt}. It is a modern, measured, open router with physical-design results, and a better reference for link and router energy per bit than any analytic model.
- **OpenPiton** (Balkind et al. 2016) has a three-network on-chip interconnect for a manycore {mem}; its licence was not read in this session. **CONNECT** (Papamichael and Hoe 2012) generates networks on chip for FPGAs {mem}; its licence was not read.

#### 5.7.2 What the References Can and Cannot Give

ODIN is the most useful single reference: its chip is measured, its paper reports energy per synaptic operation and per neuron update, and its RTL is open under a licence compatible with use as an external reference. The design could (i) describe ODIN in its machine description, (ii) run L1–L3 on ODIN's published benchmarks, (iii) simulate ODIN's own RTL with Verilator at the edge to produce switching activity, (iv) synthesise it with Yosys to an open process and report power with OpenSTA, and (v) compare the three energy figures (the paper's measurement at 28 nm, our L2 estimate scaled to the open node, and the open flow's estimate at that node). That is a calibration chain with a measured end, which none of the shuttle prototypes in §5.6.3 can give before 2027.

Its limits are clear. ODIN's licence (SHL-2.0) is not MIT, so its RTL may be used and redistributed with notices but should not be copied into the repository's core; the design should keep it as an external reference fetched into the cache, like a dataset, and keep only its description and the comparison in the repository. Its process (28 nm FDSOI) is not open, so its measured figures cannot be reproduced by an open flow at the same node, only compared after scaling, with the scaling's error stated. And a single small core says nothing about routers at scale.

No open neuromorphic chip combines all of: a multi-core design with a network on chip, open RTL, a measured chip and an open process. That gap is what the design's own reference tile, once taped out on an open shuttle, would fill (§5.11).

### 5.8 What the Design's Path to Hardware Should Be

#### 5.8.1 The Choice at Gate D

The survey supports the design's recommendation (§11.3): a small register-transfer IR of our own, built from C++, interpreted as L4 inside the simulator and emitted as text. Four reasons decide it.

1. **The interpreter must live inside the simulator.** The design's central device is a tile at L4 among tiles at L2, joined by transactors (§4.2). That needs an evaluator of register transfer callable from the C++ kernel, stepping one clock edge at a time under the kernel's control, and reporting switching activity as actions. Amaranth's simulator is in Python; Chisel's designs are simulated through emitted Verilog or FIRRTL; CIRCT's Arcilator compiles a whole design to native code ahead of time. Each could be wrapped, but each wrapping is a foreign runtime inside the pure core. A direct interpreter of δ and λ over bit vectors (§5.1.5) is a few thousand lines and needs nothing.
2. **The semantics is ours to state and short.** The Mealy machine over QF_BV with every register reset, no X, declared read-during-write and modelled synchronisers is a complete semantics that fits on a page, and the same object can be emitted to Btor2 and RTLIL for proof. Chisel's FIRRTL has a versioned specification but no formal semantics of record; Amaranth's and CIRCT's semantics are their implementations. Only Kôika has a proved semantics, and its one-rule-at-a-time model changes what a cycle means (§5.2.4).
3. **Licences do not decide it.** Chisel (Apache-2.0), CIRCT (Apache-2.0 with LLVM exceptions) and Amaranth (BSD-2-Clause) are all compatible with the repository's MIT licence (§5.2.7). The copyleft tools (Verilator's runtime, Icarus, OpenSTA, KLayout) are needed whichever language is chosen and stay at the edge either way.
4. **What the alternatives offer can be reached by emission.** Emitting FIRRTL text reaches firtool, CIRCT's optimisations, Arcilator and ESSENT; emitting RTLIL reaches Yosys, SymbiYosys and eqy, as Amaranth does. The maturity bought by adopting a language is mostly the maturity of these back ends, which emission reaches anyway.

The risk is that the IR grows into a language. Three disciplines bound it: no generators inside the IR (parametrised structure is built by C++ code, as in any construction language); no behavioural constructs (no processes, no delays, no `initial`); and a decision rule at Gate D: write the reference router in the IR and, for comparison, in Amaranth, within a fixed time; if the IR's version is markedly longer or harder to read, or its interpreter disagrees with Verilator on the emitted Verilog in ways that are hard to remove, adopt Amaranth's RTLIL route instead, keeping the C++ interpreter for L4 by reading the RTLIL Amaranth writes. That fallback keeps the single-source property for L4 at the cost of a second language for authoring.

#### 5.8.2 Corrections to the Design

| Design (§11) | Correction from the survey | Where argued |
|---|---|---|
| "Gajski and Kuhn (1983), New VLSI tools" | the record is the guest editors' introduction "New VLSI Tools", *Computer* 16(12):11–14 | §5.1.1 |
| emitter: SystemVerilog | emit a conservative subset of Verilog-2005 that every open tool reads; add RTLIL and Btor2 emitters | §5.2.8 |
| "later perhaps CIRCT's core dialects as text" | emit FIRRTL at a declared specification version instead; CIRCT's textual IR is not versioned | §5.2.8 |
| "OpenROAD, or the OpenLane flow" | OpenLane 2 is now LibreLane; name LibreLane or OpenROAD-flow-scripts | §5.5.2 |
| "SRAM macros from OpenRAM where the process has them" | OpenRAM for SKY130; IHP's and GF180's foundry macros otherwise; DFFRAM where no macro fits | §5.5.6 |
| coefficients "of grade A for that node" | grade A means synthesised and analysed by open tools at that node with our own activity; keep an interval, since open-flow power has differed from a commercial estimate by up to about a factor of two on small blocks; only measured silicon closes the loop | §5.5.7 |
| formal: "deadlock freedom of the routers" by SymbiYosys | split into the routing function's deadlock freedom (channel dependency graph, decided by morphe at admission) and the implementation's (no loss, credit bounds, bounded delivery, by SymbiYosys on small meshes); prove L2's deadlock freedom by xMAS-style invariants | §5.4.2 |
| "open shuttles ... whose current availability Phase 0 checks" | efabless closed in 2025; the routes are Tiny Tapeout (SKY130, IHP, GF180), ChipFoundry chipIgnite, wafer.space, IHP's open-source runs and Europractice; expect six to twelve months from tapeout to parts | §5.6.3 |

#### 5.8.3 Extensions to the Design

- **Activity skipping in the interpreter.** The L4 interpreter should skip evaluation of partitions whose inputs did not change, after ESSENT, which is the design's idle skipping inside register transfer (§5.3.2).
- **Activity in the tools' formats.** The interpreter should write switching activity as VCD or SAIF over declared intervals, aligned with the simulator's action counts, so that OpenSTA's power per instance can be divided by actions to give energy per action (§5.5.3).
- **Equivalence by construction of the flow.** Synthesise without retiming, so that register correspondence holds and eqy and ABC's `cec` reduce equivalence to combinational cones (§5.4.3).
- **A primary node and a second.** Use IHP SG13G2 as the primary open node for calibration: the widest choice of SRAM macros, an active open PDK, IHP's own open-source runs and Tiny Tapeout shuttles. Use SKY130 as the second, for its OpenROAD-flow-scripts reference designs and the most published experience. GF180MCU is the route to a larger die through wafer.space.
- **ODIN as an external calibration reference.** Describe ODIN, simulate its open RTL at the edge, synthesise it to the open node, and report its three energy figures beside each other (§5.7.2). Keep its RTL in the cache, not in the repository, since its licence is SHL-2.0.
- **A tool ledger.** Every coefficient table written back from synthesis names the tools' versions, the PDK's commit (the open PDKs are themselves in preview), the corner, the clock and the activity source.
- **HLS is not the route for the reference tile.** HLS fits the arithmetic of a neuron update and poorly the router, allocator and controller (§5.1.4); calx's planned `fpga` backend, "through high-level synthesis", should be revisited when the RTL IR exists, since a backend that emits through the IR would serve both.

### 5.9 Test Cases

Each case states what is compared and what decides it. Where the answer is exact, it is stated; where it is a comparison without a pass mark, that is said.

| Case | What is checked | Decided by |
|---|---|---|
| T1 Counter and LFSR | an n-bit counter wraps after 2ⁿ cycles; an LFSR with a primitive feedback polynomial has period 2ⁿ − 1 | exact; interpreter, Verilator and Icarus traces equal for 2ⁿ + 10 cycles |
| T2 FIFO with declared read-during-write | each of the three declared rules gives its own trace on a stimulus with simultaneous read and write to the same entry | interpreter equals Verilator per rule; Btor2 BMC proves no overflow and no underflow for depth 4 |
| T3 Emitter round trip | IR → Verilog and IR → RTLIL describe one machine | eqy proves the two equivalent; Yosys's netlist equivalent to both by eqy and ABC `cec` |
| T4 Two clock domains | a two-flop synchroniser with a four-phase handshake loses no word | SymbiYosys `prove` on the emitted design with both clocks free; the interpreter's multi-clock product agrees with Verilator on a stimulus with incommensurate periods |
| T5 Admission of loops | a description with a feedback loop not guarded by a register is refused, naming the loop; two compositions of the same components, built in different bracketings, give isomorphic diagrams | exact, by kategoria |
| T6 Router on a 2 × 2 mesh | dimension-ordered routing: no loss, no duplication, credits within the buffer depth, delivery within N cycles under round-robin arbitration | SymbiYosys; N reported and used as a bound on L2's latency |
| T7 Cyclic routing | a ring with a routing function whose channel dependency graph is cyclic | morphe finds the cycle at admission; SymbiYosys finds a deadlock trace when admission is overridden for the test; the L2 simulation deadlocks (the design's P6) |
| T8 Zero-load latency | a single packet across h hops | exact: L2, L3 and L4 give the same latency, the declared per-hop delay (router pipeline and link) times the routers traversed, plus the packet's length in flits less one |
| T9 Power consistency | a chain of toggle flip-flops with known activity | OpenSTA's switching power scales linearly with activity and with frequency within numerical tolerance, and leakage does not change with activity; a consistency check, not an accuracy check |
| T10 Reference flow | ORFS's `gcd` on `sky130hd` with its own configuration and constraints | the wrapper reproduces the area, slack and power that ORFS reports with the same tool versions (values to be recorded as fixtures in Phase 10; none were retrieved in this session) |
| T11 ODIN chain | ODIN described, simulated at L1–L3 and at its own RTL with Verilator, synthesised at the open node | comparison of three energies per synaptic operation (12.7 pJ measured at 28 nm, our L2 estimate scaled, the open flow at the open node), reported with the scaling's assumptions; no pass mark |
| T12 Memory macros | the analytic memory estimator against the Liberty models of IHP's single-port macros (for example 1024 × 16 and 4096 × 8) | ratio of read and write energy and leakage reported per macro and corner; no pass mark |
| T13 FPGA prototype | a tile on an ECP5 LFE5U-85 within its 3,744 kbit of block RAM | spike rasters equal to L1's bit for bit on a fixed-seed workload |

### 5.10 Insufficiency in the Infrastructure

- **No register transfer anywhere.** The repository holds no Verilog, no FIRRTL, no Liberty, LEF, DEF, GDS or VCD file, and no tool that reads or writes them. calx's `compute/` lists its IR, schedule and compiler as planned, and its planned `fpga` backend names high-level synthesis, which the survey does not recommend for the reference tile (§5.8.3).
- **No fixed-width bit vectors in the foundations.** morphe has integers without bound; the IR needs bit vectors with QF_BV's operations (wrap-around, signed and unsigned comparison, slicing and concatenation, shifts). That type names no object in nature and belongs in a foundation; the design should say which (morphe's arithmetic, or calx) before Gate D.
- **A proof path inside the core exists in part.** apodeixis has CDCL with refutations checked by a separate checker and Tseitin's encoding. Bit-blasting the IR's transition relation to CNF would give bounded model checking and combinational equivalence of small fragments inside the pure core, with certificates, independent of the external provers. This is a modest extension and would make "the interpreter and the emitted Verilog agree" provable for small blocks without SymbiYosys.
- **String diagrams modulo a theory.** kategoria decides equality of string diagrams up to isomorphism; traced monoidal categories with delay and equality modulo their equations (§5.1.6) are not built, as its CLAUDE.md entry says.
- **No readers at the edge for the tools' formats.** The data library needs readers for Liberty (cell and macro energies and leakage), SAIF and VCD (activity), and the tools' reports (OpenSTA, OpenROAD's metrics), each held to the tools' own outputs. These are edge code, not core.
- **No recipe for the tools.** The engine builder builds the repository's C++ in WSL; the EDA tools (Yosys, OpenROAD, OpenSTA, Verilator, Icarus, SymbiYosys, KLayout, the PDKs) need an installation recipe with pinned versions, and a record of those versions with every result. The development machine (32 GB of memory) is enough for a tile; whole-chip routing would want the server.
- **Calibration has no measured end.** Until a shuttle chip or ODIN's figures are used, every coefficient rests on models (§5.5.7).

### 5.11 Insufficiency in the Field

- **Open-flow power is not validated against silicon.** No study found in this session compares OpenSTA's power, from simulated activity, with measured power of a chip made on an open PDK. The published comparisons are with commercial tools' estimates (Freitas et al. 2025), not with silicon.
- **Open memory is thin.** No open SRAM compiler offers silicon-characterised timing and power across sizes on an open process; SKY130 has OpenRAM's macros, IHP a fixed list of sizes with a generator in development, GF180 a few sizes. For neuromorphic cores, whose energy is dominated by synapse memory, this is the weakest link in an open calibration.
- **No open, measured, multi-core neuromorphic reference.** ODIN and ReckOn are single cores on a closed process; RANC is multi-core but on FPGA; FlooNoC is a measured open router without neurons. No design combines open RTL, a network on chip, a measured chip and an open process (§5.7.2).
- **Formal tools for fabrics remain partial in the open.** The open front end supports a subset of SystemVerilog Assertions; only one open engine proves liveness; xMAS-style invariant generation is published but not available as an open tool that reads register transfer {mem}; parametrised proofs that a router correct on a 2 × 2 mesh is correct on any mesh are not automated.
- **Event-driven designs fall between methods.** HLS handles regular datapaths and, with dynamic scheduling, irregular loops, but not routers and controllers; latency-insensitive theory gives the right refinement, but no open tool takes a transaction-level model with credit and valid–ready channels to checked register transfer.
- **No open advanced node.** The open PDKs stop at 130 nm (with 180 nm), so figures at the nodes of commercial neuromorphic chips (28 nm and below) can only be reached by scaling, with errors no one has measured on open designs.
- **Fabrication access is fragile.** Since efabless closed in 2025 the routes are small, paid or selective (§5.6.3), with six to twelve months to parts.
- **The licence of generated simulators is unstated.** Verilator's FAQ is silent on the generated C++ and the runtime headers compiled with it (§5.3.1).

### References for Part 5

*Papers, standards and talks.* Pages and volumes are those of the verified record; where a record gave a shortened title, the shortened title is kept.

- [V] Ajayi, T., Chhabria, V. A., Fogaça, M., Hashemi, S., Hosny, A., Kahng, A. B., Kim, M., Lee, J., et al. (2019), Toward an open-source digital flow, *Proceedings of the 56th Annual Design Automation Conference (DAC 2019)*, 1–4. doi:10.1145/3316781.3326334
- [V] Baaij, C., Kooijman, M., Kuper, J., Boeijink, A. and Gerards, M. (2010), CλaSH: structural descriptions of synchronous hardware using Haskell, *13th Euromicro Conference on Digital System Design (DSD 2010)*, 714–721. doi:10.1109/DSD.2010.21
- [V] Bachrach, J., Vo, H., Richards, B., Lee, Y., Waterman, A., Avižienis, R., et al. (2012), Chisel, *Proceedings of the 49th Annual Design Automation Conference (DAC 2012)*, 1216–1225. doi:10.1145/2228360.2228584
- [V] Balkind, J., McKeown, M., Fu, Y., Nguyen, T., Zhou, Y., Lavrov, A., Shahrad, M., Fuchs, et al. (2016), OpenPiton, *Proceedings of the 21st International Conference on Architectural Support for Programming Languages and Operating Systems (ASPLOS 2016)*, 217–232. doi:10.1145/2872362.2872414
- [V] Beamer, S. and Donofrio, D. (2020), Efficiently exploiting low activity factors to accelerate RTL simulation, *57th ACM/IEEE Design Automation Conference (DAC 2020)*, 1–6. doi:10.1109/DAC18072.2020.9218632
- [V] Berry, G. and Gonthier, G. (1992), The Esterel synchronous programming language: design, semantics, implementation, *Science of Computer Programming* 19(2), 87–152. doi:10.1016/0167-6423(92)90005-V
- [V] Bourgeat, T., Pit-Claudel, C., Chlipala, A. and Arvind (2020), The essence of Bluespec: a core language for rule-based hardware design, *Proceedings of the 41st ACM SIGPLAN Conference on Programming Language Design and Implementation (PLDI 2020)*, 243–257. doi:10.1145/3385412.3385965
- [V] Brayton, R. and Mishchenko, A. (2010), ABC: an academic industrial-strength verification tool, *Computer Aided Verification (CAV 2010)*, Lecture Notes in Computer Science, 24–40. doi:10.1007/978-3-642-14295-6_5
- [V] Cai, L. and Gajski, D. (2003), Transaction level modeling, *Proceedings of the 1st IEEE/ACM/IFIP International Conference on Hardware/Software Codesign and System Synthesis (CODES+ISSS 2003)*, 19–24. doi:10.1145/944645.944651
- [V] Canis, A., Choi, J., Aldham, M., Zhang, V., Kammoona, A., Anderson, J. H., et al. (2011), LegUp, *Proceedings of the 19th ACM/SIGDA International Symposium on Field Programmable Gate Arrays (FPGA 2011)*, 33–36. doi:10.1145/1950413.1950423
- [V] Carloni, L. P., McMillan, K. L. and Sangiovanni-Vincentelli, A. L. (2001), Theory of latency-insensitive design, *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems* 20(9), 1059–1076. doi:10.1109/43.945302
- [V] Chatterjee, S. and Kishinevsky, M. (2010), Automatic generation of inductive invariants from high-level microarchitectural models of communication fabrics, *Computer Aided Verification (CAV 2010)*, Lecture Notes in Computer Science, 321–338. doi:10.1007/978-3-642-14295-6_29. Journal version: *Formal Methods in System Design* 40(2), 147–169 (2012), doi:10.1007/s10703-011-0134-0
- [V] Chatterjee, S., Kishinevsky, M. and Ogras, U. Y. (2012), xMAS: quick formal modeling of communication fabrics to enable verification, *IEEE Design & Test of Computers* 29(3), 80–88. doi:10.1109/MDT.2012.2205998
- [V] Chen, L., Zhao, D., Yu, Z., Sun, N. and Bao, Y. (2025), GSIM: accelerating RTL simulation for large-scale designs, arXiv:2508.02236.
- [V] Choi, J., Vijayaraghavan, M., Sherman, B., Chlipala, A. and Arvind (2017), Kami: a platform for high-level parametric hardware specification and its modular verification, *Proceedings of the ACM on Programming Languages* 1(ICFP), 1–30. doi:10.1145/3110268
- [V] Cong, J., Liu, B., Neuendorffer, S., Noguera, J., Vissers, K. and Zhang, Z. (2011), High-level synthesis for FPGAs: from prototyping to deployment, *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems* 30(4), 473–491. doi:10.1109/TCAD.2011.2110592
- [V] Dally and Seitz (1987), Deadlock-free message routing in multiprocessor interconnection networks, *IEEE Transactions on Computers* C-36(5), 547–553. doi:10.1109/TC.1987.1676939
- [M] Decaluwe, J. (2004), MyHDL: a Python-based hardware description language, *Linux Journal*.
- [V] Di Mauro, Prasad, Huang, Spallanzani, Conti, et al. (2022), SNE: an energy-proportional digital accelerator for sparse event-based convolutions, *Design, Automation & Test in Europe (DATE 2022)*, 825–830. doi:10.23919/DATE54114.2022.9774552
- [V] Erhart, M., Schuiki, F., Yedidia, Z., Healy, B. and Grosser, T. (2023), Arcilator: fast and cycle-accurate hardware simulation in CIRCT, talk at the 2023 LLVM Developers' Meeting; slides at https://llvm.org/devmtg/2023-10/slides/techtalks/Erhart-Arcilator-FastAndCycleAccurateHardwareSimulationInCIRCT.pdf (read 2026-12-06).
- [V] Ferrandi, F., Castellana, V. G., Curzel, S., Fezzardi, P., Fiorito, M., Lattuada, M., et al. (2021), Invited: Bambu: an open-source research framework for the high-level synthesis of complex applications, *58th ACM/IEEE Design Automation Conference (DAC 2021)*, 1327–1330. doi:10.1109/DAC18074.2021.9586110
- [V] Fischer, Rogenmoser, Cavalcante, Gürkaynak and Benini (2023), FlooNoC: a multi-Tb/s wide NoC for heterogeneous AXI4 traffic, *IEEE Design & Test* 40(6), 7–17. doi:10.1109/MDAT.2023.3306720
- [V] Fischer, Rogenmoser, Benz, Gürkaynak and Benini (2025), FlooNoC: a 645-Gb/s/link 0.15-pJ/B/hop open-source NoC with wide physical links and end-to-end AXI4 parallel multi-stream support, *IEEE Transactions on Very Large Scale Integration (VLSI) Systems* 33(4), 1094–1107. doi:10.1109/TVLSI.2025.3527225
- [V] Freitas, É. M. V., Guimarães, N., Maria, R., Costa, F., Milani, G., Sanches, B. and Van Noije, W. (2025), Using open source EDA tools in ASICs for HEP: a mixed comparison, arXiv:2512.06122.
- [V] Frenkel, C., Lefebvre, M., Legat, J.-D. and Bol, D. (2018), A 0.086-mm² 12.7-pJ/SOP 64k-synapse 256-neuron online-learning digital spiking neuromorphic processor in 28-nm CMOS, *IEEE Transactions on Biomedical Circuits and Systems*, early access record. doi:10.1109/TBCAS.2018.2880425
- [V] Frenkel, C. and Indiveri, G. (2022), ReckOn: a 28nm sub-mm² task-agnostic spiking recurrent neural network processor enabling on-chip learning over second-long timescales, *IEEE International Solid-State Circuits Conference (ISSCC 2022)*, 1–3. doi:10.1109/ISSCC42614.2022.9731734
- [V] Frenkel, C., Legat, J.-D. and Bol, D. (2019), MorphIC: a 65-nm 738k-synapse/mm² quad-core binary-weight digital neuromorphic processor with stochastic spike-driven online learning, *IEEE Transactions on Biomedical Circuits and Systems* 13(5), 999–1010. doi:10.1109/TBCAS.2019.2928793
- [V] Gajski, D. D. and Kuhn, R. H. (1983), Guest editors' introduction: New VLSI tools, *Computer* 16(12), 11–14. doi:10.1109/MC.1983.1654264
- [V] Gautam, A., Date, P., Kulkarni, S., Patton, R. and Potok, T. (2025), NeuroCoreX: an open-source FPGA-based spiking neural network emulator with on-chip learning, arXiv:2506.14138.
- [V] Ghica, D. R., Jung, A. and Lopez, A. (2017), Diagrammatic semantics for digital circuits, *26th EACSL Annual Conference on Computer Science Logic (CSL 2017)*, LIPIcs 82, 24:1–24:16. doi:10.4230/LIPIcs.CSL.2017.24
- [V] Ghica, D. R., Kaye, G. and Sprunger, D. (2022), A complete theory of sequential digital circuits: denotational, operational and algebraic semantics, arXiv:2201.10456.
- [V] Gotmanov, A., Chatterjee, S. and Kishinevsky, M. (2011), Verifying deadlock-freedom of communication fabrics, *Verification, Model Checking, and Abstract Interpretation (VMCAI 2011)*, Lecture Notes in Computer Science, 214–231. doi:10.1007/978-3-642-18275-4_16
- [V] Gunawardana, K., Peeris, S., Rambukwella, K., Wanduragala, T., Jameel, S., Ragel, R. and Nawinne, I. (2026), SNAP-V: a RISC-V SoC with configurable neuromorphic acceleration for small-scale spiking neural networks, arXiv:2603.11939.
- [V] Guthaus, M. R., Stine, J. E., Ataei, S., Chen, B., Wu, B., Sarwar, M., et al. (2016), OpenRAM: an open-source memory compiler, *Proceedings of the 35th International Conference on Computer-Aided Design (ICCAD 2016)*, 1–6. doi:10.1145/2966986.2980098
- [V] Halbwachs, N., Caspi, P., Raymond, P. and Pilaud, D. (1991), The synchronous data flow programming language LUSTRE, *Proceedings of the IEEE* 79(9), 1305–1320. doi:10.1109/5.97300
- [V] IEEE (2012), IEEE Standard for Standard SystemC Language Reference Manual, IEEE Std 1666-2011. doi:10.1109/IEEESTD.2012.6134619
- [V] Izraelevitz, A., Koenig, J., Li, P., Lin, R., Wang, A., Magyar, A., et al. (2017), Reusability is FIRRTL ground: hardware construction languages, compiler frameworks, and transformations, *2017 IEEE/ACM International Conference on Computer-Aided Design (ICCAD)*, 209–216. doi:10.1109/ICCAD.2017.8203780
- [V] Jiang, L., Kahng, A. B., Wang, Z. and Zheng, Z. (2026), Invited: toward sustainable and transparent benchmarking for academic physical design research, arXiv:2601.17520.
- [V] Jiang, S., Pan, P., Ou, Y. and Batten, C. (2020), PyMTL3: a Python framework for open-source hardware modeling, generation, simulation, and verification, *IEEE Micro* 40(4), 58–66. doi:10.1109/MM.2020.2997638
- [V] Josipović, L., Ghosal, R. and Ienne, P. (2018), Dynamically scheduled high-level synthesis, *Proceedings of the 2018 ACM/SIGDA International Symposium on Field-Programmable Gate Arrays (FPGA 2018)*, 127–136. doi:10.1145/3174243.3174264
- [V] Lattner, C., Amini, M., Bondhugula, U., Cohen, A., Davis, A., Pienaar, J., et al. (2021), MLIR: scaling compiler infrastructure for domain specific computation, *2021 IEEE/ACM International Symposium on Code Generation and Optimization (CGO)*, 2–14. doi:10.1109/CGO51591.2021.9370308
- [V] Lee, E. A. and Sangiovanni-Vincentelli, A. (1998), A framework for comparing models of computation, *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems* 17(12), 1217–1229. doi:10.1109/43.736561
- [V] Lööw, A. and Myreen, M. O. (2019), A proof-producing translator for Verilog development in HOL, *2019 IEEE/ACM 7th International Conference on Formal Methods in Software Engineering (FormaliSE)*, 99–108. doi:10.1109/FormaliSE.2019.00020
- [V] Mack, J., Purdy, R., Rockowitz, K., Inouye, M., Richter, E., Valancius, S., Kumbhare, N., et al. (2021), RANC: reconfigurable architecture for neuromorphic computing, *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems* 40(11), 2265–2278. doi:10.1109/TCAD.2020.3038151
- [V] Matinizadeh, S., Pacik-Nelson, N., Polykretis, I., Tishbi, K., Kumar, S., Varshika, M. L., Mohammadhassani, A., Mishra, A., Kandasamy, N., Shackleford, J., Gallo, E. and Das, A. (2024), A fully-configurable open-source software-defined digital quantized spiking neural core architecture, arXiv:2404.02248.
- [V] Meredith, P., Katelman, M., Meseguer, J. and Roşu, G. (2010), A formal executable semantics of Verilog, *Eighth ACM/IEEE International Conference on Formal Methods and Models for Codesign (MEMOCODE 2010)*, 179–188. doi:10.1109/MEMCOD.2010.5558634
- [V] Murray, K. E., Elgammal, M. A., Betz, V., Ansell, T., Rothman, K., Comodi, A., et al. (2020), SymbiFlow and VPR: an open-source design flow for commercial and novel FPGAs, *IEEE Micro* 40(4), 49–57. doi:10.1109/MM.2020.2998435
- [V] Nane, R., Sima, V.-M., Pilato, C., Choi, J., Fort, B., Canis, A., Chen, Y. T., Hsiao, H., et al. (2016), A survey and evaluation of FPGA high-level synthesis tools, *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems* 35(10), 1591–1604. doi:10.1109/TCAD.2015.2513673
- [V] Niemetz, A., Preiner, M., Wolf, C. and Biere, A. (2018), Btor2, BtorMC and Boolector 3.0, *Computer Aided Verification (CAV 2018)*, Lecture Notes in Computer Science, 587–595. doi:10.1007/978-3-319-96145-3_32
- [V] Nigam, R., Thomas, S., Li, Z. and Sampson, A. (2021), A compiler infrastructure for accelerator generators, *Proceedings of the 26th ACM International Conference on Architectural Support for Programming Languages and Operating Systems (ASPLOS 2021)*, 804–817. doi:10.1145/3445814.3446712
- [V] Nigam, R., Azevedo de Amorim, P. H. and Sampson, A. (2023), Modular hardware design with timeline types, *Proceedings of the ACM on Programming Languages* 7(PLDI), 343–367. doi:10.1145/3591234
- [V] Nikhil, R. (2004), Tutorial: Bluespec SystemVerilog: efficient, correct RTL from high-level specifications, *Second ACM and IEEE International Conference on Formal Methods and Models for Co-Design (MEMOCODE 2004)*, 69–70. doi:10.1109/MEMCOD.2004.1459818 (Crossref's title field reads "Lbtorial bluespec systemverilog"; "Tutorial" is our reading of the garbled word.)
- [V] Papamichael, M. K. and Hoe, J. C. (2012), CONNECT, *Proceedings of the ACM/SIGDA International Symposium on Field Programmable Gate Arrays (FPGA 2012)*, 37–46. doi:10.1145/2145694.2145703
- [V] Sauter, P., Benz, T., Scheffler, P., Gürkaynak, F. K. and Benini, L. (2024), Insights from Basilisk: are open-source EDA tools ready for a multi-million-gate, Linux-booting RV64 SoC design?, arXiv:2405.04257.
- [V] Scheffler, P., Sauter, P., Benz, T., Gürkaynak, F. K. and Benini, L. (2024), Basilisk: an end-to-end open-source Linux-capable RISC-V SoC in 130nm CMOS, arXiv:2406.15107.
- [V] Schuiki, F., Kurth, A., Grosser, T. and Benini, L. (2020), LLHD: a multi-level intermediate representation for hardware description languages, *Proceedings of the 41st ACM SIGPLAN Conference on Programming Language Design and Implementation (PLDI 2020)*, 258–271. doi:10.1145/3385412.3386024
- [V] Shah, D., Hung, E., Wolf, C., Bazanski, S., Gisselquist, D., et al. (2019), Yosys+nextpnr: an open source framework from Verilog to bitstream for commercial FPGAs, *2019 IEEE 27th Annual International Symposium on Field-Programmable Custom Computing Machines (FCCM)*, 1–4. doi:10.1109/FCCM.2019.00010
- [V] Shalan, M. and Edwards, T. (2020), Building OpenLANE, *Proceedings of the 39th International Conference on Computer-Aided Design (ICCAD 2020)*, 1–6. doi:10.1145/3400302.3415735
- [V] Shi, Z., Li, Z., Ma, C., Zhou, Y., Zheng, Z., Liu, J., et al. (2025), ForgeEDA: a comprehensive multimodal dataset for advancing EDA, arXiv:2505.02016.
- [V] Venn (2024), Tiny Tapeout: a shared silicon tape out platform accessible to everyone, *IEEE Solid-State Circuits Magazine* 16(2), 20–29. doi:10.1109/MSSC.2024.3381097
- [V] Wolf, C. and Glaser, J. (2013), Yosys: a free Verilog synthesis suite, read in the authors' PDF at https://yosyshq.net/yosys/files/yosys-austrochip2013.pdf (2026-12-06); the venue (Austrochip 2013) is taken from the file's name {mem}.
- [V] Yazici, M. (2025), IHP OpenPDK roadmap, MOS-AK Workshop, Munich; slides at https://www.mos-ak.org/munich_2025/presentations/W2_1_Melik_MOS-AK_Munich2025.pdf (read 2026-12-06).

*Software, process design kits and hardware designs.* Each repository was read on 2026-12-06; the licence is that of its licence file (or of its stated SPDX identifier) at that date.

- [V] ABC, https://github.com/berkeley-abc/abc: University of California permissive licence.
- [V] Amaranth HDL, https://github.com/amaranth-lang/amaranth: BSD-2-Clause; release notes at https://amaranth-lang.org/docs/amaranth/latest/changes.html.
- [V] Bluespec compiler bsc, https://github.com/B-Lang-org/bsc: BSD-3-Clause.
- [V] Calyx, https://github.com/calyxir/calyx: MIT.
- [V] Chisel, https://github.com/chipsalliance/chisel: Apache-2.0; release 7.17.0.
- [V] CIRCT, https://circt.llvm.org/docs/Dialects/ and https://github.com/llvm/circt: Apache-2.0 with LLVM exceptions.
- [V] Clash (`clash-prelude` on Hackage): BSD-2-Clause.
- [V] cocotb, https://github.com/cocotb/cocotb: BSD-3-Clause; 2.1.0 on PyPI.
- [V] DFFRAM, https://github.com/AUCOHL/DFFRAM: Apache-2.0.
- [V] EQY, https://yosyshq.readthedocs.io/projects/eqy/en/latest/ (ISC).
- [V] ESSENT, https://github.com/ucsc-vama/essent: Lawrence Berkeley National Laboratory BSD-style licence.
- [V] FIRRTL specification, https://github.com/chipsalliance/firrtl-spec: versions to 4.0.0; licence file not found.
- [V] FlooNoC, https://github.com/pulp-platform/FlooNoC: SHL-0.51 (SPDX identifier in its package file).
- [V] GF180MCU PDK, https://github.com/google/gf180mcu-pdk: Apache-2.0; SRAM macros at https://github.com/google/globalfoundries-pdk-ip-gf180mcu_fd_ip_sram (Apache-2.0) and https://gf180mcu-pdk.readthedocs.io/en/latest/IPs/SRAM/index.html.
- [V] Hardcaml, https://github.com/janestreet/hardcaml: MIT.
- [V] Icarus Verilog, https://github.com/steveicarus/iverilog: GPL-2.0.
- [V] IHP Open PDK, https://github.com/IHP-GmbH/IHP-Open-PDK: Apache-2.0.
- [V] KLayout, https://github.com/KLayout/klayout: GPL-3.0.
- [V] Kôika, https://github.com/mit-plv/koika: LGPL-2.1.
- [V] LibreLane, https://github.com/librelane/librelane: Apache-2.0.
- [V] LLHD, https://github.com/fabianschuiki/llhd: Apache-2.0 and MIT.
- [V] Magic, https://github.com/RTimothyEdwards/magic: University of California permission notice.
- [V] MyHDL, https://github.com/myhdl/myhdl: LGPL-2.1; 0.11.52 on PyPI.
- [M] Netgen, http://opencircuitdesign.com/netgen/: licence not found in this session.
- [V] nextpnr, https://github.com/YosysHQ/nextpnr: ISC.
- [V] ODIN, https://github.com/ChFrenkel/ODIN: Solderpad Hardware Licence 2.0 for the HDL, CC BY 4.0 for the documentation.
- [V] open_pdks, https://github.com/RTimothyEdwards/open_pdks: Apache-2.0.
- [V] OpenRAM, https://github.com/VLSIDA/OpenRAM: BSD-3-Clause.
- [V] OpenROAD, https://github.com/The-OpenROAD-Project/OpenROAD: BSD-3-Clause.
- [V] OpenROAD-flow-scripts, https://github.com/The-OpenROAD-Project/OpenROAD-flow-scripts: BSD-3-Clause for its scripts (README); reference designs such as `flow/designs/sky130hd/gcd`.
- [V] OpenSTA, https://github.com/The-OpenROAD-Project/OpenSTA: GPL-3.0, or a commercial licence from Parallax Software.
- [V] openXC7 `nextpnr-xilinx`, https://github.com/openXC7/nextpnr-xilinx: ISC-style licence; device support as described by the project {sec}.
- [V] Project IceStorm, https://github.com/YosysHQ/icestorm: ISC.
- [V] Project Trellis, https://github.com/YosysHQ/prjtrellis: ISC.
- [V] Project X-Ray, https://github.com/f4pga/prjxray: ISC.
- [V] PyMTL3, https://github.com/pymtl/pymtl3: BSD-3-Clause; 3.1.17 on PyPI.
- [V] RANC, https://github.com/UA-RCL/RANC: MIT.
- [V] ReckOn, https://github.com/ChFrenkel/ReckOn: Solderpad Hardware Licence 2.1 for the HDL, CC BY 4.0 for the documentation.
- [V] ROHD, https://github.com/intel/rohd: BSD-3-Clause.
- [V] SkyWater SKY130 PDK, https://github.com/google/skywater-pdk: Apache-2.0.
- [V] SNE, https://github.com/pulp-platform/sne: Solderpad Hardware Licence 0.51.
- [V] SONIC, https://github.com/drexel-DISCO/SONIC: MIT.
- [V] SpinalHDL, https://github.com/SpinalHDL/SpinalHDL: LGPL-3.0 for the core, MIT for the library (README).
- [V] SymbiYosys, https://yosyshq.readthedocs.io/projects/sby/en/latest/reference.html (ISC).
- [V] SystemC reference implementation, https://github.com/accellera-official/systemc: Apache-2.0.
- [V] Verilator, https://verilator.org/guide/latest/overview.html and https://verilator.org/guide/latest/faq.html: LGPL-3.0-only or Artistic-2.0.
- [V] XLS, https://github.com/google/xls: Apache-2.0.
- [V] Yosys, https://github.com/YosysHQ/yosys: ISC.

*Fabrication, boards and news.* Read on 2026-12-06.

- [V] ChipFoundry, chipIgnite, https://chipfoundry.io/: price, die area and schedule as quoted in §5.6.3.
- [S] ChipFoundry's acquisition of efabless's assets (September 2025), from a press release seen through a search engine.
- [V] Europractice, MPW prototyping, https://europractice-ic.com/mpw-prototyping/.
- [S] FOSSi Foundation, the release of LibreLane (August 2025), from an announcement seen through a search engine.
- [V] Lattice Semiconductor, ECP5 and ECP5-5G family table, https://www.latticesemi.com/Products/FPGAandCPLD/ECP5.
- [V] Tiny Tapeout, https://tinytapeout.com/, https://tinytapeout.com/faq/, https://www.tinytapeout.com/runs, and the notice of 1 March 2025, https://tinytapeout.com/news/efabless-shutsdown/.
- [S] Tiny Tapeout projects of LIF neurons on the SKY25a and IHP 25b shuttles (for example https://tinytapeout.com/chips/ttihp25b/106), from a search engine's summary.
- [V] wafer.space, https://wafer.space/: slots, prices and Run 3's schedule as quoted in §5.6.3.


