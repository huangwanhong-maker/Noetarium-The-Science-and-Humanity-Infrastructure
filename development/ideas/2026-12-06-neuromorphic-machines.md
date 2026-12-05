---
title: Machines that compute with spikes
status: promoted in part
date: 2026-12-06
---

# Machines That Compute with Spikes: A Fine-Grained Simulator of Neuromorphic Hardware with Its Energy, Spiking Networks Deployed onto It, and a Path from Its Abstract Design to Hardware

This record holds the user's request of 2026-12-06, a design and a schedule. At the user's word, "Please as you design, proceed all this night", Phases 0 to 4 were built the same night and are proposed in [ADR 0216](../decisions/0216-machines-that-compute-with-spikes.md): calx's kernel and partitioning, the computer-engineering domain, the neuromorphic-computing bridge, an experiment, and the survey of Phase 0, `research/literature/reports/Neuromorphic machines, their simulation and their energy.md`. They were committed at the user's word and await the user's review. The design is kept as written. The survey's corrections to it are listed in the ADR's §4.4, and Phases 5 to 12 remain here.

- **The design:** [design.md](2026-12-06-neuromorphic-machines/design.md).
- **The schedule:** [schedule.md](2026-12-06-neuromorphic-machines/schedule.md), in thirteen phases with five gates, the first gate before any code.

## 1. The User's Words

> "We will begin implement a tremendous project. Specifically, we need implement a fine-grain hardware simulator with similated energy profiling features, may be in distributed parallel computing arch. Mainly for SNN. Then SNN can deploy to it. Then further from the abstract design of hardware (like the partition, partition communication, energy consume model, inner chip component, communication mechaisim, intra-chip communication etc, highly abstract), we then can from such abstract logics may move to hardware design."

> "Don't hesitate time to consider, this is important."

And, while the existing work was being read: "Output comprehensive design scheme and schedule to some file(s) first."

## 2. The Request, Read as Three Aims

1. **Simulate.** A simulator of hardware that is fine-grained in structure (cores, memories, routers, links, controllers) and in time (transactions, then clock cycles), reports energy for every event it simulates, and runs in parallel and across machines. The hardware it simulates is itself a distributed parallel machine: many cores, many chips and many boards.
2. **Deploy.** Spiking networks, from the neuroscience domain's `snn` and from outside it, compiled onto that hardware. The result is checked against `snn`'s own simulation of the same network.
3. **Design.** The hardware is described abstractly: its partitions, the communication between them, its energy model, the components within a chip, its communication mechanisms within and between chips. That description is meant to be refined, level by level, into a hardware design: register-transfer logic, then gates on an open process.

## 3. The Design in Brief

- **An architecture is data, interpreted twice.** A *machine description* declares components with typed ports, the channels between them with their latencies, clock and power domains, a coarse floorplan, a technology and a table of energy coefficients. The simulator interprets the description; a generator lowers it toward hardware. No fact about the hardware lives only in code.
- **Six levels of description, each refining the one above.**
  - L0 is the network's meaning, `snn`'s simulation in double precision.
  - L1 is the machine's arithmetic, bit-exact and untimed.
  - L2 is transactions with time and energy.
  - L3 is clock cycles and microarchitecture.
  - L4 is register-transfer logic.
  - L5 is gates and wires on an open process.

  An abstraction map carries each level's runs to the level above, and the check that it does so runs on every change. Under a global algorithmic timestep the spikes are the same at L1 to L4, spike for spike. Timing and energy are what refine.
- **Energy is a measure on the events of a run.** Every action a component takes has a coefficient with its source, its grade and an interval. Static power is charged over the intervals a component spends in each power state. The consequences:
  - every profile (by component, by time, by neuron, by spike, by category) is a pushforward of one measure, so all profiles sum to the same total;
  - a run can be recosted under another technology without simulating it again;
  - bounds over uncertain coefficients are exact.
- **The hardware's partitions are the simulator's partitions.** The simulator is a parallel discrete-event simulation: it is conservative, its lookahead is the minimum latency of the channels between partitions, and its windows are those of the shortest latency. This is the scheme `snn` already uses with its shortest delay. A trace is the same, bit for bit, on any partition and any number of threads or processes.
- **Deployment is physical computing's square.** A deployment is task, encoding, machine and readout, and it commutes within a declared tolerance. The network is discretised, quantised (with a proved bound on where a quantised neuron may disagree with its reference), legalised against what a core can do, partitioned, placed and routed into a *deployment image*. The simulator loads the image as a chip would.
- **The path to hardware.** Components at L3 are written once more in a small register-transfer IR. Its interpreter is checked cycle for cycle against L3, and its SystemVerilog against Verilator, which serves as an independent implementation. The design is then synthesised and placed with Yosys and OpenROAD on an open process (SKY130, GF180MCU or IHP SG13G2). What synthesis measures goes back into the energy tables as grade A coefficients for that node.

## 4. Decisions for the User (Gate A)

The full list, with the options weighed, is in design §17. The first five block any code:

1. **Placement.**
   - Recommended: a new field `computer-engineering` at height 0, holding machines, their simulation, energy and the path to hardware, with neuromorphic machines its first subject; and a bridge `neuromorphic-computing` at height 1 over neuroscience and computer engineering, holding the deployment of spiking networks.
   - Alternatives: one domain `neuromorphic-engineering` on neuroscience; or a fifteenth family of physical computing.
2. **Names**, of the domain, the bridge and later the work.
3. **Repository.** Recommended: in this repository first, graduating to its own (ADR 0026's rule) when it grows or gains collaborators. Alternatively its own repository from the start, created by the user.
4. **The discrete-event kernel in calx.** This would be calx's decision, and it is recommended because `snn`, standing only on calx and physis, could then run distributed on the same kernel. The alternative is to keep the kernel in the domain.
5. **"Distributed parallel".** The design reads it both ways: the hardware simulated is a distributed many-core, many-chip machine, and the simulator runs across threads, processes and machines. Which comes first is the user's to say.
