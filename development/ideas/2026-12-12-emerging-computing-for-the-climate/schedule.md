---
title: Emerging computing for the climate — the schedule
status: seed
date: 2026-12-12
---

# Emerging Computing for the Climate: The Schedule

## 1. Construction of the Schedule

- **A thin vertical slice first.** By Milestone M2 one climate computation runs end to end: Lorenz-96 at two scales, its fast scale stood in for by digital closures and by substrates with their errors on, each at its least costly configuration meeting a declared tolerance on the coupled model, with verdicts in energy against a digital baseline measured on the machine at hand. Carbon, the edge, breadth and the compiler come after the slice has shown where they matter.
- **Gates.** Four points at which work stops until the user has decided:
  - **A**, placement, scope, measurement and data, before any code;
  - **B**, after the milestone: which kernels next, and whether a bridge is warranted;
  - **C**, after the impact account: whether its written forms become the domain's convention;
  - **D**, before devices, instruments or partners, which cost money.
- **Each phase ends green.** Its checks pass in the whole run and in each domain's run alone with its down-set. Each commit carries its release notes (CLAUDE.md §6.4). Submodules are committed first in the order of CLAUDE.md §6.7. Nothing is pushed without the user's agreement.
- **Sizes.** **S:** part of a session. **M:** about one session. **L:** two to three sessions. **XL:** four or more.

## 2. The Phases at a Glance

| Phase | Content | Size | Gate |
|---|---|---|---|
| 0 | Decisions and the survey | M | A before code |
| 1 | Theory: the coupled square and the impact account | S–M | |
| 2 | Foundations: kinesis's closures with Lorenz-96 in its catalogue; tyche's distances between laws; calx's reduced precision | M | |
| 3 | The milestone, digital side: Lorenz-96 closed by digital closures, each booked | M | |
| 4 | The digital baseline measured on the machine at hand | S–M | |
| 5 | The milestone, substrate side: closures by substrates at matched skill | L | B after |
| 6 | The account of impact: carbon by place and hour, embodied, water, materials | M–L | C after |
| 7 | Errors, drift and calibration in every family; phase-change memory | L | |
| 8 | The edge: sensing, conversion and communication | M | |
| 9 | The work and the API: views, the checker of claims, the benchmark | M | |
| 10 | The second technical note | M | |
| 11 | Extensions (open) | open | D before devices |

## 3. The Phases

### Phase 0. Decisions and the Survey (M; Gate A)

- **The user's decisions** of the design's §12.1.
- **Terms of the data** of carbon intensity read and recorded, source by source, before anything is cached.
- **The configurations** of Lorenz (1996, reprinted 2006), Wilks (2005) and Arnold et al. (2013) read from the papers, with the climate domain's defaults beside them.
- **What exists, read:** tyche's `multivariate/dissimilarity.hpp` for distances between empirical laws; tyche's `learning` for training small networks; the climate domain's `predictability` interface; kinesis's `coupling`; industrial ecology's `lca`.
- **A survey** in `research/literature/reports/`, in four parts:
  1. climate computations and their cost: closures, assimilation, transforms, emulation; CPMIP's metrics;
  2. measured energy of emerging chips, as a table of grade-B figures with their passages and conditions;
  3. environmental accounting of computing: operational and embodied carbon, water, materials, carbon-aware scheduling;
  4. closures in Lorenz-96 and their stability online.
- **Output:** the survey, and its corrections to the design written into this record.
- **Done when** the user has decided Gate A.
- **Done on 2026-12-12.** Gate A was decided provisionally as recommended (the record's §6). The survey is `research/literature/reports/Emerging computing for climate computation.md`. Its corrections are in the design, listed in the record's §8.

### Phase 1. Theory (S–M)

- The physical-computing theory note gains two sections:
  - the coupled square: definitions of a closure, a closed model and commuting within a tolerance, with its floors; P1, P3, P4 and P5 with proofs;
  - the account of impact: definitions; P2 and the least carbon over a window of start hours, with proofs, and the crosswise interval where credits enter.
- Whether the climate domain's closure, extrapolated linearly beyond 1.5 times its fitted span, satisfies P5's hypothesis, read from its code.
- kinesis records its decision for `closures`.
- **Done when** each proposition is proved or its failure stated, and each has a check designed for Phase 2 or 3.

### Phase 2. Foundations (M)

- **kinesis `closures`:**
  - a closure as a system with input and output;
  - a closed model built from a declared system and a closure, merged where both are flows and co-simulated otherwise;
  - a part that wraps a foreign stepper (the climate domain's, a substrate's simulator) and holds its output over the forecast step;
  - runs over an ensemble; short-range skill and long-run statistics;
  - the failures of fidelity (collapse, regime trapping, drift, the integrator's stability);
  - a verdict that a closed model commutes within a tolerance declared as a multiple of its floor, fails it, or is undecided for want of runs.
- **kinesis's catalogue:** two-scale Lorenz-96 declared at the reference configuration and its variants.
- **tyche:**
  - the Wasserstein-1 distance between empirical laws on the line, from sorted samples;
  - the two-sample Kolmogorov–Smirnov statistic;
  - a Hellinger distance between binned laws with a declared normalisation, the existing one √2 times the climate literature's;
  - the distance between autocorrelation functions over declared lags;
  - their sampling error by the bootstrap of blocks.
- **calx:** an emulator of reduced precision with stochastic rounding, after rpe, for the half-precision baseline on the processor and the fast scale at reduced precision. It is calx's decision, and may follow in Phase 3.
- **Checks, with answers known by construction:**
  - the closed model with the exact closure merged is the reference system itself, its trajectory identical to the last bit;
  - co-simulated, its error falls as the communication step H, at first order;
  - a closure of known one-step error ε on Lorenz's three-variable system stays within the Grönwall bound P1 along the run;
  - a closure of bounded output keeps the closed Lorenz-96 within P5's bound, and a linear closure of gain above 1 drives it unbounded;
  - a closure built to collapse the closed model onto a fixed point is found to collapse;
  - W₁ between a sample and itself is 0, and between a law and its shift by a is |a|; KS between a sample and itself is 0; the two Hellinger normalisations differ by exactly √2;
  - the climate domain's closure report reproduced on kinesis's Lorenz-96 at the domain's configuration;
  - the verdict's false-alarm rate at the declared level, on closures equal to the reference.

### Phase 3. The Milestone, Digital Side (M)

- **The API's `science/climate_computing.hpp`** (or the name Gate A gives): Lorenz-96 at two scales at the reference configuration, on kinesis's declaration or through the climate domain's interface as its owner allows. It holds:
  - the closures none, polynomial, stochastic, delay polynomial (local NG-RC) and network, each fitted to the diagnosed tendency;
  - the fast scale itself at reduced precision, on calx's emulator;
  - each closure's cost booked as a digital workload on the note's account, with CPMIP's analogues.
- **The floors first:** the sampling floor of every long-run measure at each run length, from independent truth runs, before any closure is judged.
- **Checks:**
  - the anchors of the design's §3.1: Arnold et al.'s cubics refitted within their sampling error; Kühbacher et al.'s Hellinger and KS distances for the deterministic and the stochastic cubic within the floor;
  - the climate domain's own closure report is reproduced on its default configuration (skill of the slow model alone, the deterministic and the stochastic closures), number for number;
  - the exact closure's verdict is "commutes", at zero distance;
  - the closures' operation counts are counted from their code, not declared;
  - the energy of a simulated time unit is exact at two corners (P2) on random boxes of figures.
- **Milestone M1:** the digital closures ranked by energy per simulated time unit at matched skill.

### Phase 4. The Digital Baseline Measured (S–M; needs Gate A, decision 4)

- **A reader of energy counters** at the edge (proposed: `observation/energy/`, Python): the GPU's board power by its driver first, RAPL by package and core when root is granted. It writes `noetarium.measurement/1` with the boundary, the operation and the utilisation of each figure.
- **The protocol:**
  - on the GPU, Yang et al.'s practice: at least 32 iterations or 5 s, four trials with randomised delays, the rise after a wake discarded, the sensor's period measured, ±5%;
  - RAPL checked against a meter at the wall plug where one is available, and said to be unchecked otherwise;
  - idle measured and booked as the idle stage;
  - frequency and governor recorded;
  - repetitions until the interval of the mean is within a declared width;
  - counter overflow handled from the counter's declared range.
- **Measurements:** each digital closure of Phase 3 on the processor and the GPU, at single and half precision where the hardware has it.
- **Checks:** a workload of known operation count gives an energy per operation within the published range for the node; a repeated run falls within the interval; a counter that wraps is read correctly in a test that replays a recorded wrap.
- **Output:** the first grade-A figures of the platform, in the digital profiles beside Horowitz's.

### Phase 5. The Milestone, Substrate Side (L; Gate B after)

- **Substrate closures,** with errors and noise on:
  - the analogue reservoir, the photonic delay loop, the spin oscillators and the quantum reservoir as memory closures;
  - a crossbar for the network closure's layers, with its spread, drift and converter;
  - p-bits or stochastic junctions drawing the stochastic closure's noise, shaped into the law the closure needs, the shaping booked;
  - the fast scale itself on an analogue computer and on inexact digital arithmetic (H5).
- **Slow substrates** are judged on climate in emulation, with a graded model of their noise, or on short range alone.
- **Matched accuracy:** for each, the least costly configuration meeting the declared tolerances on the coupled model (P3), searched over its size, its converter's bits and its repetitions.
- **Verdicts** against each digital closure on the measured baseline and on the published baselines, at the core and at the wall plug.
- **The hypotheses H1 to H5** of the design's §13, each stated as held, failed or undecided by the runs.
- **The record:** `research/experiments/2026-12-xx-substrates-inside-lorenz-96/`, with its scripts and results kept, as the note's study is.
- **Checks:** every substrate closure with its errors off and its readout fitted on the truth reproduces the digital ridge readout of the same states (tyche's); a closed model that fails in fidelity is never ranked; the search's result is the least configuration meeting the tolerance, checked by exhaustion on a coarse grid.
- **Milestone M2.** **Gate B:** which kernels next (K2 to K6), and whether the coupled square warrants a bridge.

### Phase 6. The Account of Impact (M–L; Gate C after)

- **The data library's product** of carbon intensity by place and hour: Ember first, then the GB Carbon Intensity API, then EIA-930. Each factor carries its kind, and the factors by type of generation are graded where a source gives generation only.
- **`noetarium.impact/1`** with every factor's kind, gases and horizon, resolution, source, licence and date read.
- **The composition** at the API of the account's inventory with industrial ecology's `lca`:
  - operational carbon at the average intensity of the location;
  - embodied carbon in CO2e by a model of ACT's form written here;
  - water, withdrawal or consumption stated;
  - materials;
  - consumables from an open inventory;
  - end of life, with credits as separate lines.

  Each is missing until declared, and an SCI-compatible rate is reported beside the account.
- **Carbon-aware scheduling:** the least carbon of a deferrable result over its window, as a bound beside the start taken.
- **Checks:**
  - exactness at two corners on random boxes, and the least carbon over a window monotone in each figure;
  - a two-process system assessed by hand agrees with the composition;
  - a missing impact is reported missing and never summed as nought;
  - the intensity product's yearly means agree with the source's own yearly figures.
- **Milestone M3:** the milestone's verdicts in carbon, at three places and two seasons.
- **Gate C:** whether the impact record and the measurement record become the domain's convention, and whether communication becomes a twelfth stage.

### Phase 7. Errors, Drift and Calibration in Every Family; Phase-Change Memory (L)

- A common description of non-idealities (spread, noise, drift, calibration) in every simulator that lacks one, with defaults from the literature, graded (the measured ones in the design's §9; the energy of calibration grade C).
- Verified programming booked as a stage; recalibration over a device's life (P4).
- Phase-change memory as a substrate (in the memristive family, or its own, as Gate A decides), its laws in physis first: the drift of conductance as a power law in time, programming noise, read noise.
- **Checks:** each family's ideal case reproduces its earlier results exactly when the non-idealities are off; P4's interval between recalibrations is reached in simulation within its tolerance.

### Phase 8. The Edge (M)

- Communication as a stage (or a part of memory and I/O, as Gate C decides). It has two parts of different grade: the device's radio, bits per result over a declared link at its energy per bit and duty cycle; and an allocated share of the network per bit, with its year.
- Conversion by the energy per conversion read from Murmann's survey at the resolution and rate needed, through a reader in the data library.
- The cases already simulated (pre-conversion optics, chemical early warning) booked on a declared deployment, with what computing at the sensor saves in bits sent.
- **Checks:** a link's energy for a known payload equals its declared figures' product; the chain's total is exact at two corners.

### Phase 9. The Work and the API (M)

- **The Emerging Computing Workbench** gains views: *Climate* (a closed model run, its skill and statistics beside its energy and carbon, closures compared at matched skill), *Impact* (the account's impacts by stage, by place and hour), *Measurements* (the platform's measurements with their protocols).
- **A checker of claims** (`noetarium.energy-claim/1`): stages booked and missing, grades, the baseline, the accuracy and the tolerance, carbon with its place and hour.
- **A benchmark** of the climate kernels built so far, results ranked by carbon at matched accuracy.
- **Checks:** the workbench's server checks for each view; the page driven in headless Chrome, not in the suite.

### Phase 10. The Second Technical Note (M)

- *Substrates inside a climate model* (the title the author chooses), written as the first was: every number written by `values.py`, which asserts what the text says of it; figures drawn from the record; the build stopping on a missing value.

### Phase 11. Extensions (Open; Gate D before devices)

- The kernels K2 to K7 (assimilation, a dynamical core at reduced precision, transforms, emulation, the sensor, radiation), each after its digital reference: an ensemble Kalman filter and an LETKF before K2, a spherical harmonic transform in C++ before K4, a reference radiation scheme before K7.
- The intermediate representation, the compiler and the division of a workload between digital hardware and substrates.
- Transient thermal models driven by weather and by climate projections.
- Device-level systems for every family; artificial spin ice, swarms, neural cultures.
- The neuromorphic machines of ADR 0216, through the bridge ADR 0224 §6 leaves open.
- A public registry of graded profiles and measurements.
- **Gate D** before instruments, a laboratory or partners.

## 4. Dependencies

- Phase 1 before Phase 2; Phase 2 before Phases 3 and 5.
- Phase 4 depends only on Gate A's decision 4 and runs beside Phases 2 and 3.
- Phase 5 needs Phases 3 and 4.
- Phase 6's data product can start after Gate A; its composition needs Phase 3.
- Phase 7 refines Phase 5's substrates and can be done family by family after M2.
- Phases 8 and 9 need Phase 6's written forms; Phase 10 needs M2 and M3.

## 5. Milestones

| Milestone | After | Result |
|---|---|---|
| M1 | Phase 3 | digital closures of Lorenz-96 ranked by energy per simulated time unit at matched skill |
| M2 | Phase 5 | substrates inside a climate model, at matched skill, against a measured baseline: the hypotheses H1 to H5 decided |
| M3 | Phase 6 | the same verdicts in carbon, by place and season |
| M4 | Phase 10 | the second technical note |

## 6. Parallel Work

The survey's four parts; Phase 4's measurements beside Phases 2 and 3; Phase 6's data product beside Phase 5; Phase 7 family by family.

## 7. The First Steps after Gate A

1. Write the theory note's two sections with P1 to P5.
2. Write tyche's W₁, KS and declared Hellinger, and kinesis's `closures` with its foreign stepper and Lorenz-96 in its catalogue, with their checks.
3. Write the API's composition with the digital closures at the reference configuration; measure the floors; reproduce the anchors of the design's §3.1 and the climate domain's closure report.
4. Measure the digital closures on the GPU under Yang et al.'s practice, and on the processor when RAPL is open.

The data terms and the Lorenz-96 configurations were read in Phase 0 (the survey's §3.4 and §4.3).

## 8. Risks to the Schedule

- **The climate domain's interface** does not expose what a closure needs (its step is in `detail`, its closure fixed). The change is proposed to its owner. Meanwhile the composition stands on kinesis's declaration of Lorenz-96 and holds the domain's closure report as a cross-check.
- **RAPL without root** delays Phase 4; the GPU's readings or measurements run by hand stand in.
- **Substrates that fail in fidelity inside the model** would end Phase 5 with verdicts of failure. That is a result, reported as one.
- **Slow substrates** cannot meet the run lengths on climate; they are judged in emulation or on short range, and say so.
- **The run lengths** (10,000 MTU per climate, 300 states and 20 to 40 members for hindcasts) make Phase 5 longer than the first estimate. Runs are spread over the machine's threads, and the floors decide which lengths are needed.
- **The survey changed the design** before code (the record's §8).

## 9. Records Kept as the Work Goes

- This record, with the decisions of each gate and the survey's corrections.
- A research record for each milestone's runs, with scripts and results.
- Decision records (ADRs) for what is built, proposed for the user's review as the earlier ones were.
- Release notes at each commit.
