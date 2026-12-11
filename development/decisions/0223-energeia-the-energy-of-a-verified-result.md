# 0223. Energeia, and the Energy of a Verified Result: Every Simulator Run Together, and Every Overhead Booked beside its Floor

- **Status:** Proposed, built at the user's request (2026-12-10 to 2026-12-11) and committed at their word; it awaits the user's review. Amended by [ADR 0224](0224-hardware-and-its-surroundings.md): the account is also booked on a system of devices in their surroundings, and the work Energeia is renamed the Emerging Computing Workbench (`applications/emerging-computing-workbench`).
- **Date:** 2026-12-11
- **Decided by:** Claude, at the user's request.
  - **The request:**

    > "Can you make an application that integratively simulate them, and even can investigate theoretical energy consumption. But I think energy consumption cannot just consider the computation primitive's consuming, but also overhead,,,"

    "Them" are the simulators of [ADR 0218](0218-a-simulator-for-every-family.md).
  - **How it was done.** Claude wrote the account and its checks in the domain, its composition at the API, the reference adapter (photonics) and a brief for the families. Implementers then wrote one or more families' adapters, engines and profiles each. Claude wrote the drawings and the work, wired the build, and ran every check.
  - **Open to revision.** The work's name, colour and port; the stages and their boundaries; every declared figure in the profiles, most of them grade C; and the questions in §6.
- **Relates to:**
  - [ADR 0076](0076-physical-computing.md), the domain;
  - [ADR 0218](0218-a-simulator-for-every-family.md), its simulators and the seven-term wall-plug account (`computer/wallplug.hpp`) that this record extends.

## 1. Context

ADR 0218 gave every family but swarms its simulators. Each reproduces its texts' numbers and tests their claims. Its wall-plug account (the monograph's chapter 5) booked a run at seven boundaries, but its terms were entered as joules. So the account said what was missing without saying what it would cost.

The user asked for one application that runs the simulators together and investigates their energy. They held that the energy of a primitive is not the energy of computing with it: the overheads must be counted.

## 2. Decision

### 2.1 The Account at Eleven Stages, from Physical Parameters

The domain's `computer/overheads.hpp` books one verified result in eleven stages:

1. **Encoding:** digital-to-analogue conversion and the transducer.
2. **Core:** the primitive itself, from the simulator's run.
3. **Readout:** the detector and the analogue-to-digital conversion.
4. **Memory and I/O.**
5. **Drive:** what holds the medium in its working state, and the losses of the source that feeds the primitive.
6. **Control and calibration.**
7. **Cooling:** Carnot's work at a declared fraction of it.
8. **Consumables.**
9. **Idle:** standby power over the waiting time at a declared utilisation.
10. **Verification.**
11. **Embodied:** fabrication and materials over a lifetime's results.

Further rules:

- **Parameters.** Each stage is computed from physical parameters (38 keys), each an interval with a grade (A measured, B derived, C declared) and a source.
- **Factors.** The facility's PUE multiplies the electrical stages. The repetitions a noisy substrate needs multiply the per-run stages: ⌈(σ/τ)²⌉ runs averaged, or ⌈ln δ / ln(1 − p)⌉ runs to succeed with confidence 1 − δ.
- **Missing.** A stage with nothing declared is missing. It is never booked as nought, and the whole is then a lower bound. A stage declared zero carries its reason.
- **The core and the drive.** The core keeps only the primitive's own energy. The losses of the source that supplies it go to the drive, through `core_efficiency`: a laser's wall-plug efficiency, a regulator's.

### 2.2 Floors, Exactness and Verdicts

- **Floors.** Each stage stands beside its physical floor where one is known:
  - Landauer and Shannon, k_B T ln 2 per bit;
  - Murmann, 8 k_B T · SNR per conversion;
  - shot noise;
  - the thermodynamic uncertainty relation;
  - Carnot;
  - the Gibbs energy.

  A declared figure below its floor is a fault. The drive's reference is the power delivered at efficiency one; it is shown as a reference, not a law, and left out of the total floor.
- **Exactness.** Every parameter moves every stage in one direction, so the whole's interval is exact at two corners of the box of declared figures (theory note §1.7, Proposition 1). Shares and factors are enclosures.
- **Verdicts.** The ratio of a matched digital baseline's account to the substrate's gives one of: superior, inferior, a tie, undecided, latency missed. The ratio at the core alone is reported beside it.
- **What is declared.** A missing stage can only add to its side (the theory note's corollary). So a verdict that a stage missing on the side it turns against could overturn is reported as holding *on what is declared*.

### 2.3 Every Simulator an Experiment, One Engine for Each Family

- **Contract.** The API's `science/physical_computing/experiment.hpp` gives an experiment: parameters with ranges, and a run that answers values, series, fields, the claims it tests, the limits of its model and the workload of one result.
- **Adapters.** Each family's adapter (`physical_computing/<family>.hpp`) wraps the domain's simulators without changing them. Each family has an engine of its own, and the ledger answers the account alone. No engine holds every simulator, so each builds in its own time, and one that fails leaves the others working.
- **Profiles.** The profiles of declared energy are the domain's data (`domains/physical-computing/profiles/*.json`, `noetarium.energy-profile/1`). `science.physical_computing` reads them and sends them whole, so that no engine reads a file.
- **The digital baselines.** Horowitz's figures at 45 nm, in FP32 and INT8. Instruction overhead is booked at control, so the digital side shows its own overheads as the substrates do. Encoding and readout are declared zero (already digital), the supply's losses go to the drive, and embodied energy and lifetime are declared.

### 2.4 The Drawings and the Work

- **Drawings.** The visualization layer's `energy/` draws:
  - the ladder from the wall plug to the primitive;
  - the share strip;
  - the tornado;
  - the verdicts;
  - the utilisation curve;
  - the floors;
  - a run's series and fields;
  - many accounts side by side.
- **The work.** Energeia (`applications/energeia`, port 9270) has five views:
  - the bench, which runs an experiment and shows what it found;
  - Energy, a run's account, whose every figure can be changed, removed or added and the ledger asked again with the run's workload;
  - All together, every experiment run and set side by side;
  - Floors;
  - The account.

## 3. Alternatives Considered

- **Entering each overhead as joules, as `wallplug.hpp` does.** Rejected: a joule entered by hand hides what it rests on, cannot be checked against a floor, and does not move when the run changes.
- **One engine for every simulator.** Rejected: it would compile for many minutes and fail as a whole.
- **Taking a missing stage as nought.** Rejected: that is how a primitive's figure becomes a claim about a computer.
- **Reporting only the wall-plug verdict.** Rejected: the comparison at the core alone is what reports make, and showing both is the point.

## 4. Consequences

### 4.1 Checks

- `check_overheads` (59) in the domain.
- The API's `check_physical_computing.py` (15).
- The visualization layer's `energy-checks.mjs` (25), run in a page on this machine, which has no Node.
- Energeia's `check_energeia.py` (1,316): every experiment of the eighteen families run at its defaults, its account held to its invariants (the whole's ends the sums of the stages' ends, every stage within the whole, the share between nought and one, a verdict for every comparison, its standing said where a side is incomplete), and the server's refusals. Its `run-tests.mjs` runs it in the suite.
- `tests/drive.py` (not in the suite) walks the page by day and by night, and with `--all` runs every experiment together.
- `tally.py` runs every experiment at its defaults and tallies the accounts (§4.2); it computes nothing but counts and medians of what the engines answered.

### 4.2 What the Accounts Show

All 134 experiments of the eighteen families ran at their defaults with no fault; the slowest took 4.4 s. They test 371 claims of the texts: 246 hold, 122 fail and 3 are undecided. 124 accounts cost something on what is declared. The other ten are:

- the six language models, which the domain gives no task with an encoding and a readout;
- four whose simulators compute no energy and whose profiles declare none that costs: Dujiangyan's weir, the bounded memristor, the resonant filter and the topological wall.

**The primitive is a small part of a result.**

- A core is booked in 92 accounts. In 51 of them it is less than a hundredth of the whole, and in 47 less than a thousandth; the median share is 8 × 10⁻⁴.
- It is more than half in eight:
  - the channel reservoir, the Rossby observer and the wax pixel;
  - the Mott oscillator;
  - three thermal devices;
  - the Alfvén waveguide, whose encoding, readout and control are missing.
- In 24 accounts the core is missing: the simulator computes no energy and the profile declares none. Most of these are chemical and molecular, whose simulators compute no dissipated free energy.

**What decides instead.** The largest stage is:

| Stage | Accounts |
|---|---|
| idle power between results | 45 |
| control | 19 |
| drive | 10 |
| consumables | 10 |
| embodied energy | 10 |
| the core | 9 |
| memory and I/O | 8 |
| readout | 7 |
| encoding | 4 |
| cooling | 2 |

**Verdicts change at the wall plug.**

| Verdict | At the core alone | At the wall plug |
|---|---|---|
| superior | 24 | 14 |
| inferior | 53 | 80 |
| undecided | 6 | 18 |
| none | 41 | 12 |

- Of the 24 superior at the core, 10 stay superior at the wall plug, 8 become undecided and 6 inferior.
- At the core, "none" means the core is missing. At the wall plug, it means there is no digital counterpart or nothing is costed.
- Only one superior verdict is complete: the photonic mesh, whose FP32 baseline costs [4.8, 4.3 × 10⁴] times as much (at the core alone, [1.0 × 10⁴, 8.8 × 10⁴]). The other thirteen hold on what is declared, with a stage missing on the substrate's side, most often embodied energy.
- No inferior verdict depends on a missing stage.

**The accounts rest on declared figures.** In almost every account the whole, at the midpoints, rests on a figure of grade C (the median share is one). No verdict here is a measurement's, and the figures to measure first are those the tornado ranks highest (§6).

**Some accounts:**

- The fault-tolerant run of FeMoco at distance 27 succeeds a quarter of the time. Eleven runs are booked, 3.0 × 10¹⁴ J at ch. 44's 25 W a physical qubit, and the plant's cooling is the largest stage.
- A Physarum plate costs 6 × 10⁵ to 9 × 10⁶ J a solution, against ch. 52's declared 10⁻⁶ J for a digital solve. Its idle power, the incubator and camera, is the largest stage.
- The BZ reservoir's primitive is 10⁻⁸ J; its consumables decide, and it loses NARMA10 to its linear twin.
- The delay-line reservoir is inferior at the core and undecided at the wall plug: its idle power between results decides.

**Found while building.**

- The domain's `fock.hpp` named `transpose` ambiguously under one order of includes.
- Two fluids headers both declared `physical_computing::fluids::Tube`; the sediment network's is renamed `SedimentTube`.
- The account named a "largest stage" when nothing cost.
- The server judged every engine's staleness, over a minute, before it listened.
- Several solid-state profiles left consumables missing where nothing is used up. They are now declared zero with their reasons, which changed no verdict.

### 4.3 Not Built

- A common task carried onto several substrates at once.
- Accounts over the size of a problem, with their crossover.
- Profiles measured on devices.
- Several digital baselines (a GPU, an accelerator).
- Accounts kept as documents.
- Swarms.

### 4.4 Provisional

- The work's name, colour (a terracotta with a slate violet) and port.
- The eleven stages and their boundaries.
- Every grade-C figure.
- The schema `noetarium.energy-profile/1`.

## 5. Placement in the Order

- **Foundations.** None changed.
- **The domain.** The account is the domain's: `computer`, beside `wallplug.hpp`, which it leaves as it was.
- **Above the domain.** The adapters and engines are the API's; the drawings the visualization layer's; Energeia a work.

## 6. Questions for the User

1. The name *Energeia*, its colour and its port.
2. Whether the eleven stages and the rule that a missing stage is never nought should become the domain's convention for every claim of energy, the monograph's chapter 5 included.
3. Which figures to measure first, so that grade C becomes A where it matters most.
4. Whether to add a common task carried onto several substrates (§4.3), so that substrates compare on one result.
