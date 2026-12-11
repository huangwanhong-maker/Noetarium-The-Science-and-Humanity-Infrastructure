# physical-computing: Computation by the Dynamics of Matter

*Status: draft ([ADR 0076](../../development/decisions/0076-physical-computing.md)). Written (2026-11-06): the formalism (tasks, schedules, the commuting square, the cost and materials, the backend interface and runtime) and the simulators of the fluids, chemical and molecular families, 127 checks. Since 2026-12-10 ([ADR 0218](../../development/decisions/0218-a-simulator-for-every-family.md), proposed, awaiting review): a simulator for every substrate of the monograph *Emerging Computing for Climate Change* and of the chemistry- and fluid-computing manuscripts that can be simulated, the wall-plug account and the synthesis of the monograph's chapters 70, 72 and 73; 124 check programs, 1,684 checks, all passing. Robot swarms remain planned.* Purpose: learning, use and research.

## 1. Purpose

Matter computes. A tank of water, a chemical medium, a memristor, a network of oscillators and a culture of cells each carry out a computation when their inputs are encoded and their states read in the right way. This domain holds such substrates as computers. For each it holds how a task is carried onto it, how the result is read and checked, and what a verified result costs in energy and in materials. It serves three aims, the user's:

1. **Worlds for discovery.** Substrates that simulate, or really produce, chaos, nonlinearity, changing attractors and critical transitions, so that AI may learn and discover in them.
2. **Generativity.** Substrates that can be made to obey many laws (breadth) or that are instances of a law (depth).
3. **Kindness to the environment.** Computation whose energy and materials are counted, per verified result.

The theory is in [`theory/physical-computation.md`](theory/physical-computation.md). It defines a physical computer as a square that commutes within a tolerance, with an encoding and a readout of a class fixed in advance. It then sets out the four modes (analogue, reservoir, programmed, learning), why simulating and producing ask for opposite properties, what transfers from a substrate to its target, the cost of a verified result, and generativity as breadth and depth.

## 2. The Pipeline

The software follows calx's retargetable stack and TVM, keeping apart *what* is computed, *how* it is carried onto a substrate, *when*, and *on what*:

```
task ──▶ [ir: optional, future] ──▶ compiler ──▶ schedule ──▶ runtime ──▶ backend
                                       │                                  │
                          target-specific lowering,          simulator (first) · device (later,
                          in each substrates/<family>/        through observation/) · surrogate
                                       └──────────── computer/: the square, its tolerance, the cost ─┘
```

| Stage | Directory | Role | Status |
|---|---|---|---|
| Task | [`tasks/`](tasks/) | What is computed, substrate-neutral, with its tolerance and check: filters, flows, energy problems, functions, phenomena, learning | draft: the kinds, tolerances |
| Intermediate representation | [`ir/`](ir/) | A versioned text form of tasks, programs and schedules | optional, future |
| Compiler | [`compiler/`](compiler/) | Passes lowering a task onto a target: capabilities, scaling, encoding, readout, fitting and search | planned |
| Schedule | [`schedule/`](schedule/) | When: injection, washout, virtual nodes, sampling, annealing, training and testing, repetitions | draft: sample-and-hold, washout, repetitions |
| Runtime | [`runtime/`](runtime/) | Runs a compiled program under its schedule on a backend; readings with their provenance | draft: the backend interface, provenance, `drive` |
| Backends | [`substrates/`](substrates/) | One family of substrates per directory, each with its simulator first | draft: every family but swarms (§3) |
| The contract | [`computer/`](computer/) | The square and its tolerance, invariants, the cost of a verified result, the materials' marks | draft: the square, the cost account and floors, the materials' marks; the wall-plug account, the crossover atlas, hybrids and survival under drift (ADR 0218) |

The pipeline keeps six invariants:

1. A new substrate is a new directory or a new simulator in its family, and nothing else changes.
2. A family's simulator is the reference its devices are held to.
3. Every task declares its tolerance, which is never silently loosened.
4. Every result reports its cost and its materials.
5. Noise comes from calx's keyed streams, so that runs are reproducible.
6. Laws come from the foundations; a family holds only what names its substrates.

## 3. The Substrates

Fourteen families hold every candidate of the assessments the user passed on, and those Claude added ([`substrates/`](substrates/)). ADR 0218 added four more for the monograph's classes that fitted none of them (thermal; geophysical; plasma; infrastructure) and a fifth, provisional, for its Tier IV, language and institutions. Each family's README says, for each simulator, the model and its source, its noise and non-idealities, what it stands on, its checks, the tasks it accepts, and how the monograph's or manuscripts' claims fared under it.

| Family | Substrates | Breadth, depth | Status |
|---|---|---|---|
| [`analogue-electronics`](substrates/analogue-electronics/) | analogue computers, CMOS oscillators and oscillator-based Ising machines, a chaotic reservoir | broadest: polynomial ODEs | draft: four programs, 48 checks |
| [`spintronics`](substrates/spintronics/) | spin-torque oscillators; macrospins; stochastic tunnel junctions; spin waves; skyrmion tracks | networks of one unit | draft: five programs, 48 checks |
| [`memristive`](substrates/memristive/) | memristors and crossbars; ionic memristors; Mott oscillators | networks of one unit | draft: four programs, 44 checks |
| [`probabilistic`](substrates/probabilistic/) | p-bits; thermodynamic linear algebra; Boltzmann learning | any Boltzmann law on spins; Gaussians | draft: three programs, 58 checks |
| [`photonics`](substrates/photonics/) | interferometer meshes; delay-loop reservoirs; coherent Ising machines; Kerr combs; diffractive optics; the conversion wall | any unitary; delay dynamics | draft: six programs, 101 checks |
| [`chemical`](substrates/chemical/) | the BZ medium and its arrays; reaction networks as programs; electrochemical oscillators; wave gates, compartments, chemical early warning and the energy of chemical languages | broadest: polynomial ODEs | draft: sixteen programs, 106 checks |
| [`molecular`](substrates/molecular/) | DNA strand displacement; enzymatic DNA networks; vibrational and assembly-history computing | broadest: any reaction network | draft: five programs, 31 checks |
| [`fluids`](substrates/fluids/) | water in tanks, channels and geography; convection cells; rotating, stratified tanks; Faraday waves, walking droplets; capillary and foam networks; bubble logic; Phillips's machine; Coandă fluidics; thermohaline and Rossby co-computation; porous media; solitons; electron fluids and superfluids | deepest for the atmosphere and ocean | draft: twenty-three programs, 227 checks |
| [`soft-matter`](substrates/soft-matter/) | liquid-crystal cells; active nematic defects and their braids; hydrogels | deep | draft: three programs, 57 checks |
| [`mechanical`](substrates/mechanical/) | hysterons; snap-through latches; transition waves; phononic lattices; elastic reservoirs; metronomes; fatigue; stochastic resonance | deep; programmable graphs | draft: eight programs, 88 checks |
| [`learning-networks`](substrates/learning-networks/) | networks of resistors, flows and springs that learn by local rules | the filters they learn | draft: three programs, 27 checks |
| [`living`](substrates/living/) | *Physarum*; mycelium; stomata; ecological microcosms; gene circuits (toggle, repressilator, logic, bursting); quorum sensing; mutational escape; bioelectric patterns; biosensors | deep for populations and cells | draft: thirteen programs, 362 checks; neural cultures and organoids planned |
| [`quantum`](substrates/quantum/) | Ising reservoirs; gate registers; Rydberg arrays; the cryogenic account | open quantum dynamics | draft: four programs, 59 checks |
| [`swarms`](substrates/swarms/) | robot swarms | network dynamics of a programmable unit | planned |
| [`thermal`](substrates/thermal/) (ADR 0218) | thermal diodes and transistors; phase-change cells; heat waves; radiative switches; the thermal bounds; waste-heat reservoirs | heat in any medium | draft: seven programs, 69 checks |
| [`geophysical`](substrates/geophysical/) (ADR 0218) | the layered crust as a reservoir; enhanced weathering; an unstable medium and its observer | the solid Earth | draft: three programs, 25 checks |
| [`plasma`](substrates/plasma/) (ADR 0218) | the tearing mode; the Alfvén waveguide | magnetised plasmas | draft: two programs, 17 checks |
| [`infrastructure`](substrates/infrastructure/) (ADR 0218) | the power grid's swing equation; district heating | networks a city runs | draft: two programs, 16 checks |
| [`language`](substrates/language/) (ADR 0218, provisional) | concepts as modes; syntax; concept complexes; belief across a translation ridge; framing as a connection; adoption coupled to carbon; semantic bits and their energy | Tier IV of the monograph | draft: seven programs, 151 checks |

The greenest substrate is none of these: the Earth itself, read through the data library, which a built substrate must outdo in control, repetition or speed to earn its place (theory note §3.3).

## 4. The Order of Work

1. **A simulator for every family**, each with its checks, in this order:
   - analogue electronics, chemical, probabilistic and learning networks, the most rooted;
   - then memristive, spintronics, photonics, mechanical and molecular;
   - then fluids, soft matter, living, quantum and swarms, whose laws the foundations must first gain (two-layer flow, Potts models, qubit registers; robotics's `swarm`).

   Beside them come `computer/`, `tasks/` and a minimal compiler, schedule and runtime, enough to run one task end to end on each simulator.
2. **Compilers**: each family's lowering of each kind of task it accepts.
3. **The intermediate representation**, once two families' compilers show what it must carry.
4. **Devices** through `observation/`, each held to its family's simulator.

### 4.1 What is Written

The order of work changed at the user's word: fluids, chemical and molecular first (2026-11-06). Their general methods went to physis first (its decision 0022): Lyapunov spectra, Floquet multipliers, continuation, Kuramoto's networks, waves, convection, two-layer flow, Kirchhoff networks, the Potts model, current fluctuations, kinetics of any form with a stiff step, dual rails.

| Module | Headers | Checks |
|---|---|---|
| `tasks`, `schedule` | `task.hpp`, `schedule.hpp` | in `check_computer`, `check_runtime` |
| `computer` | `square.hpp`, `cost.hpp`, `materials.hpp` | `check_computer` (18) |
| `runtime` | `backend.hpp`, `run.hpp` | `check_runtime` (8) |
| `fluids` | `tank`, `convection_cell`, `rotating_tank`, `faraday`, `walkers`, `capillary`, `foam`, `bubble_logic`, `phillips` | nine programs (59) |
| `chemical` | `oregonator`, `bz_array`, `programs`, `electrochemical` | four programs (25) |
| `molecular` | `strand_displacement`, `seesaw`, `pen` | three programs (17) |

Then, at the user's request of 2026-12-09 ("implement all ones's simulators that can implement"; [ADR 0218](../../development/decisions/0218-a-simulator-for-every-family.md), proposed), every substrate of the monograph *Emerging Computing for Climate Change* and of the chemistry- and fluid-computing manuscripts that can be simulated. Their general laws went to physis first (its decision 0030: optics, the magnetisation, delay equations and observers, shallow and layered flows, heat beyond Fourier, the Ising model and Langevin dynamics, adaptive networks, gene expression, registers of qubits, lattices, hysteresis, nematics, sheaves on graphs and threshold cascades), and the readout every reservoir is judged by went to tyche (its decision 0037). Each family's README says how each claim of the texts fared.

| Module | Headers added | Checks |
|---|---|---|
| `computer` | `wallplug` (ch. 5); `atlas`, `hybrid`, `drift` (ch. 70, 72, 73) | four programs (19, 22, 24, 59) |
| `fluids` | `coanda`, `channel_reservoir`, `droplet_window`, `thermohaline`, `rossby_observer`, `porous`, `solitons` (ch. 18–24); `programmable_tank`, `geography_compiler`, `dujiangyan`, `sediment_memory`, `eco_valves`, `electron_fluid`, `superfluid` (the fluid manuscripts) | fourteen programs (168) |
| `chemical` | `vacuum`, `wave_gates`, `bz_reservoir`, `coevolution`, `thermochemical`, `compartments`, `context_gated`, `early_warning`, `language_energy`, `field_control`, `hierarchical`, `energy_audit` (ch. 7–11, the chemistry manuscripts) | twelve programs (81) |
| `molecular` | `vibrational`, `assembly_history` | two programs (14) |
| `thermal` | `thermal_diode`, `thermal_transistor`, `phase_change_cell`, `heat_waves`, `radiative_switch`, `thermal_bounds`, `waste_heat_reservoir` (ch. 12–17) | seven programs (69) |
| `mechanical`, `soft_matter` | `hysterons`, `snap_latch`, `stochastic_resonance`, `transition_waves`, `phononic`, `elastic_reservoir`, `metronomes`, `fatigue`; `liquid_crystal_cell`, `active_nematic`, `hydrogel` (ch. 25–29, ch. 80) | eleven programs (145) |
| `photonics` | `mesh`, `delay_reservoir`, `coherent_ising`, `kerr_comb`, `diffractive`, `conversion_wall` (ch. 30–34) | six programs (101) |
| `spintronics`, `memristive` | `spin_torque_oscillator`, `macrospin`, `stochastic_junction`, `magnonic`, `skyrmion_track`; `memristor`, `crossbar`, `ionic_memristor`, `mott_oscillator` (ch. 35, 38–40) | nine programs (92) |
| `probabilistic`, `analogue` | `pbits`, `thermodynamic_algebra`, `boltzmann_learning`; `analogue_computer`, `oscillator_ising`, `chaotic_reservoir` (ch. 36, 37, 80) | seven programs (106) |
| `quantum` | `ising_reservoir`, `gate_processor`, `rydberg`, `cryogenics` (ch. 41–45) | four programs (59) |
| `living`, `learning` | `cell_energy`, `toggle_switch`, `repressilator`, `gene_logic`, `bursting`, `quorum`, `escape`, `bioelectric`, `biosensor` (ch. 46–51); `physarum`, `stomata`, `microcosm`, `mycelium` (ch. 52–56); `coupled_learning`, `flow_learning`, `spring_learning` | sixteen programs (389) |
| `geophysical`, `plasma`, `infrastructure` | `seismic_reservoir`, `weathering`, `observer` (ch. 57, 58, 61); `tearing_mode`, `alfven_waveguide` (ch. 59, 60); `power_grid`, `urban_fabric` (ch. 68, 69) | seven programs (58) |
| `language` | `fock`, `grammar`, `concept_complexes`, `belief_diffusion`, `framing_holonomy`, `social_tipping`, `semantic_energy` (ch. 62–67) | seven programs (151) |

The examples drawn in the gallery's §15 are run by [`research/experiments/2026-11-06-first-physical-substrates`](../../research/experiments/2026-11-06-first-physical-substrates/README.md).

Then the energy of a verified result. Since [ADR 0223](../../development/decisions/0223-energeia-the-energy-of-a-verified-result.md) (proposed), `computer::overheads` books it in eleven stages from a substrate's declared profile ([`profiles/`](profiles/), `noetarium.energy-profile/1`). Since [ADR 0224](../../development/decisions/0224-hardware-and-its-surroundings.md) (proposed), `computer::hardware` books it on the devices that run the substrate, in their thermal zones and environment (the theory note's §1.8). It has eighteen kinds of device, an account exact or an enclosure with its attained interval, and every profile translated into a system whose account is its own. Its catalogues of 125 devices are in [`devices/`](devices/) (`noetarium.devices/1`), and three example systems in [`systems/`](systems/) (`noetarium.hardware/1`). The Emerging Computing Workbench (`applications/emerging-computing-workbench`, port 9270) runs every simulator and draws both accounts.

| Module | Headers | Checks |
|---|---|---|
| `computer` | `overheads` (ADR 0223); `hardware/system`, `hardware/models`, `hardware/account` (ADR 0224) | `check_overheads` (59), `check_hardware` (63) |

## 5. Dependencies

The foundations calx, morphe, physis, tyche and, since ADR 0218, kinesis (whose braids of trajectories read the active nematic's defects), and heuresis when a substrate is configured by search. The general methods the simulators need go to the foundations first (ADR 0076 §2.6):

- in physis: chaos and bifurcations, driven systems, the thermodynamic uncertainty relation, spin models and sandpiles, dual-rail compilation, adaptive Kirchhoff networks, waves and two-layer flow, qubit registers, unitary meshes;
- in tyche: reservoirs and capacities, embeddings, dimensions and early warnings.

No domain is declared yet; the provisional `language` family reads models the linguistics or sociology domain may claim (§6). The organoids will declare neuroscience (its `snn`), and the swarms robotics (a module `swarm` it will gain), raising the domain to height 1. A substrate whose material's domain is only planned holds the least model its simulator needs, provisionally, until that domain is founded (ADR 0076 §2.5).

## 6. Open Questions

1. The C++ namespace: provisionally `physical_computing::<module>`.
2. Whether the IR is calx's, extended with continuous time and a tolerance in place of a precision (calx's decision).
3. Whether living neural tissue and engineered organisms are in scope beyond their simulation, and under what rule of ethics and containment.
4. Which work draws the domain: a workbench of substrates, or Cosmopoiesis, which constructs worlds.
5. Whether the provisional `language` family (Tier IV of the monograph: language and institutions as computing media) belongs here, or in the linguistics or sociology domain (ADR 0218).
6. `fluids`'s `thermohaline` duplicates the climate domain's overturning in two boxes (ADR 0135): which keeps it.
7. Laws written in families for want of time, to move to the foundations, each marked provisional where it stands: Coandă's mean passage time, porous media's self-dual lattice and Preisach relays, the KdV soliton, the Lugiato–Lefever equation, flux-form shallow water and the erodible tube network, Bose occupation, the power grid's complex determinant and polynomial roots, *Physarum*'s Steiner trees, survival of a drifted diffusion, the binomial comparison.

## 7. References

The references are collected in the theory note, and each family's README adds its own. All were written from memory, and are to be checked against the papers before a module cites them.
