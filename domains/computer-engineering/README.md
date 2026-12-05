# Computer Engineering

*Status: draft (2026-12-06). Proposed by [ADR 0216](../../development/decisions/0216-machines-that-compute-with-spikes.md), which awaits the user's review.*

This is the domain of computing machines, described as data and simulated event by event with their energy. It is also the beginning of the path from that description toward hardware. Neuromorphic machines come first.

It is a field at height 0, standing on the foundations alone, and written in C++ from the start. Spiking networks reach these machines through the bridge [neuromorphic-computing](../neuromorphic-computing/README.md).

## 1. Purpose

The domain was founded at the user's request of 2026-12-06 for "a fine-grain hardware simulator with simulated energy profiling features, may be in distributed parallel computing arch. Mainly for SNN", from whose abstract design (partitions, their communication, energy models, components within a chip, the mechanisms of communication within and between chips) the work may move toward hardware design. The design and its schedule are in the idea record [2026-12-06-neuromorphic-machines](../../development/ideas/2026-12-06-neuromorphic-machines.md). The survey it rests on, five parts with about 550 references, is [Neuromorphic machines, their simulation and their energy](../../research/literature/reports/Neuromorphic%20machines%2C%20their%20simulation%20and%20their%20energy.md).

Four principles govern it (the design's §2).

- **The architecture is data, interpreted twice.** A machine is a description (`noetarium.machine/1`) that the simulator reads now and a hardware generator will read later.
- **Levels of description, each refining the one above.** L0 is the network's meaning (in snn), L1 the machine's arithmetic, L2 its transactions, and later L3 cycles, L4 register transfer and L5 gates. Under timestep semantics with order-free accumulation, L1 and L2 agree spike for spike. That is checked, not assumed.
- **Energy is a measure on the events of a run.** It is counts of actions and residence in power states, priced by coefficient tables. The tables carry intervals, grades (A measured on this design, B published for a comparable one, C assumed or scaled) and sources. Recosting a run under another table is a dot product, and its bounds are exact.
- **The hardware's partitions are the simulator's.** A mesh cut into bands of rows is cut into logical processes of calx's discrete-event kernel. A run gives the same digest in any partition and on any number of threads.

Its theory note, [theory/machines-levels-and-energy.md](theory/machines-levels-and-energy.md), states the definitions and proves what the code relies on.

## 2. Modules

| Module | Holds | Status |
|---|---|---|
| `arithmetic` | Fixed-point formats sQm.n and uQm.n bit-exact on raw integers. Rounding by floor, nearest-even and stochastic; overflow by wrap or saturation, counted. Held to morphe's exact rationals. Linear-feedback shift registers (XAPP052's taps) and a counter-based generator (SplitMix64's finaliser): the machine's own randomness, kept apart by type from the simulator's | draft: 15 checks |
| `energy` | Actions and power states by name. Coefficients with their interval, grade and source. Ledgers of counts and residence by component, merged across logical processes. The energy of a run: linear in the coefficients (P3), with exact bounds (P4), and pushed forward along any grouping of components (tiles, chips, kinds) | draft: 12 checks |
| `interconnect` | Meshes with XY and YX routing, and multicast trees as unions of XY paths. Channel dependency graphs, with deadlock freedom decided by morphe's acyclicity (Dally and Seitz). Packets, routers and links at the level of transactions (L2) on calx's discrete-event kernel: store and forward, unbounded buffers, multicast tables by key, each flit and each bit-millimetre counted | draft: 12 checks |
| `neuromorphic` | Neuron programs: a fixed-point language read by morphe's BNF reader, typed, with interval analysis of each assignment, interpreted bit-exactly and priced by its operations. Deployment images with their admission (every key's tree checked against the cores that hold its rows). A core's state, update and accumulation, shared by both levels. The functional machine (L1). The machine of transactions (L2): cores with one engine, routers, and a barrier that is quiescent (a counting termination detector) or periodic (a global tick, with late weights counted) | draft: 19 checks |
| `description` | The machine as data (`noetarium.machine/1`) and coefficient tables (`noetarium.energy-table/1`), each written and read back. The reference machine reference-1: 8 × 8 cores at 1 GHz, 1,024 neurons and 32,768 words a core, XY routing, the quiescent barrier, and a table at 28 nm and 0.9 V (nearly all grade C). Claims on a description (its routing free of deadlock, its table complete) and on a deployment (it fits) | draft: 10 checks |
| `cycles` | Routers and cores clock by clock: virtual channels, credits, allocators, memory banks (L3) | planned |
| `rtl` | A register-transfer IR, its interpreter callable from the kernel, and its emitter (L4; the survey's §5 recommends our own IR, emitting Verilog-2005, RTLIL, Btor2 and FIRRTL) | planned |
| `calibration` | Coefficients of grade A from synthesis of the IR's units on an open process (IHP SG13G2 first, the survey's §5) | planned |

## 3. Checks

`node domains/computer-engineering/tests/run-tests.mjs` builds and runs 68 checks in 5 programs. Among them:

- **Arithmetic against exact rationals.** 30,000 random operations, and 3,000 random neuron programs of depth three, give every result and every overflow that exact arithmetic followed by the declared rules gives.
- **Order of accumulation.** Wrapping addition is associative; saturating addition is not (in s7, (100 + 100) − 100 = 27 while 100 + (100 − 100) = 100).
- **Generators.** XAPP052's taps give period 2ⁿ − 1 for every width from 3 to 24.
- **Exact bounds.** The energy under 2,000 tables drawn within the intervals always lies within the bounds, and the tables at the ends attain them.
- **Mean hops.** By enumeration on every mesh up to 8 × 8: (w² − 1)/(3w) + (h² − 1)/(3h).
- **Multicast.** 300 random multicasts deliver exactly at their destinations, along trees with never more links than the unicast routes.
- **Deadlock.** XY and YX are each free of deadlock; a routing that may take either has a cycle, which is named.
- **Zero-load latency.** One packet's arrival is exact to the tick.
- **One link as an M/D/1 queue.** 200,000 Poisson packets wait ρ/(2μ(1 − ρ)) within four standard errors.
- **The exact square (P5).** A random network of 480 neurons on a 4 × 4 mesh gives the same 11,106 spikes over 300 steps at L1 and at L2. Every core's count of every action is equal at both levels.
- **Partition invariance (P2).** L2 in four logical processes on four threads gives the same spikes, ticks, end and ledger.
- **Periodic ticks.** With a period longer than every step the spikes are L1's. With one too short, weights arrive late, are counted, and the spikes differ.
- **Descriptions.** reference-1 is admitted, written and read back byte for byte, and its table equals the fixture's. Deployments that do not fit are refused, each reason named.
- **Costing a run.** A run on a 4 × 4 machine is priced by reference-1's table: the energy is the dot product of counts and coefficients, and all of it rests on grade C.

## 4. Dependencies

The foundations alone:

- calx: `simulation`, the discrete-event kernel, with partitions, coupled models and snapshots (its decision 0021); `optimisation`, partitioning and placement (its decision 0022), used by the bridge;
- morphe: `formal`'s BNF reader, `arithmetic`, and `combinatorics`' acyclicity;
- symploke: `jsonld`'s JSON.

No domain.

## 5. References

- Alfke, P. (1996). *Efficient Shift Registers, LFSR Counters, and Long Pseudo-Random Sequence Generators.* Xilinx XAPP052.
- Dally, W. J., and Seitz, C. L. (1987). Deadlock-free message routing in multiprocessor interconnection networks. *IEEE Trans. Comput.* 36(5), 547–553.
- Dally, W. J., and Towles, B. (2004). *Principles and Practices of Interconnection Networks.* Morgan Kaufmann.
- Davies, M., et al. (2018). Loihi: a neuromorphic manycore processor with on-chip learning. *IEEE Micro* 38(1), 82–99.
- Frenkel, C., Lefebvre, M., Legat, J.-D., and Bol, D. (2019). A 0.086-mm² 12.7-pJ/SOP 64k-synapse 256-neuron online-learning digital spiking neuromorphic processor in 28-nm CMOS. *IEEE Trans. Biomed. Circuits Syst.* 13(1), 145–158.
- Furber, S. B., et al. (2013). Overview of the SpiNNaker system architecture. *IEEE Trans. Comput.* 62(12), 2454–2467.
- Horowitz, M. (2014). Computing's energy problem (and what we can do about it). *ISSCC Digest of Technical Papers*, 10–14.
- Zeigler, B. P., Praehofer, H., and Kim, T. G. (2000). *Theory of Modeling and Simulation*, 2nd ed. Academic Press.
