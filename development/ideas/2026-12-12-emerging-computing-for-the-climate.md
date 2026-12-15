---
title: Emerging computing for the climate
status: seed
date: 2026-12-12
---

# Emerging Computing for the Climate: Substrates inside Climate Models, Measured Figures and an Environmental Account

This record holds the user's request of 2026-12-12, a design and a schedule. Nothing in it is built. It follows the technical note *Towards Simulators of Emerging Computing and Their Energy Profiling from an Integrative Dynamical Systems View* (`docs/reports/2026-12-11-from-the-primitive-to-the-wall-plug/`), whose findings and limits it takes as its starting point, and the decisions behind that note ([ADR 0218](../decisions/0218-a-simulator-for-every-family.md), [ADR 0223](../decisions/0223-energeia-the-energy-of-a-verified-result.md), [ADR 0224](../decisions/0224-hardware-and-its-surroundings.md), all proposed).

- **The design:** [design.md](2026-12-12-emerging-computing-for-the-climate/design.md).
- **The schedule:** [schedule.md](2026-12-12-emerging-computing-for-the-climate/schedule.md), in twelve phases (0 to 11) with four gates, the first before any code.
- **The survey,** Phase 0's report: [Emerging computing for climate computation](../../research/literature/reports/Emerging%20computing%20for%20climate%20computation.md). Its corrections to the design are listed in §8.

## 1. The User's Words

After the note was finished, the user asked:

> "What else you think still needed, if we want a really dynamical system emerging computing platform for climate change and environmental-friendly computing"

Claude answered with nine strands in order of how much each would change the note's conclusions, and proposed a first milestone: a substrate inside the two-scale Lorenz-96 model, judged by its climate skill and its carbon at the wall plug. The user replied:

> "great! please serious do it."

The reply is read as the request to write the answer up as a design with a schedule, seriously, before any code: the order this repository keeps for work of this size (ADR 0216 began the same way).

## 2. The Request, Read as Three Aims

1. **For the climate.** The platform computes what climate science computes. A substrate is judged inside a climate model, coupled to it as one dynamical system, by the skill and the statistics of the coupled model, and not by a benchmark task on its own.
2. **On figures that can be trusted.** The figures an account rests on are measured or read from published measurements, with their uncertainty, and the digital baseline is the best available hardware running the best available algorithm at matched accuracy.
3. **Kind to the environment.** The account counts what a result costs the environment: the carbon of its electricity at the place and hour it is drawn, the carbon and materials of making the devices, water, consumables and the end of life, and not only joules.

## 3. The Design in Brief

- **The coupled square.** A climate model with a part K of its right-hand side (a closure, a step of assimilation, a transform) is coupled to a substrate computer that stands in for K: the model's state is encoded into the substrate's drive, the substrate runs with its own state, and a readout returns K's value to the model. The whole is one dynamical system whose phase space contains the substrate's. It commutes within a tolerance when the coupled system's short-range skill and long-run statistics lie within declared distances of the reference's. One-step accuracy bounds the coupled error only over short horizons (Grönwall), so the verdict is judged on the coupled system.
- **Verdicts at matched climate accuracy.** For every substrate and for every digital baseline, the least costly configuration that meets the declared tolerance on the coupled system is found, and the two accounts are compared there, as the note's crossbar study did for one task.
- **An account of impact.** The account's eleven stages remain the inventory: energy by stage, materials by stage. An impact assessment multiplies the electrical stages by the grid's carbon intensity at the place and hour, and books manufacture, water, consumables and end of life through the industrial-ecology domain's life-cycle assessment. Every factor is an interval with a grade and a source, so the account stays exact at two corners of its box.
- **Figures measured.** The digital baseline is measured first, on the machine at hand (the processor's RAPL counters and the GPU's power readings), because the note found that the baseline decides most verdicts. Published measurements of emerging chips (compute-in-memory on RRAM and phase-change memory, photonic meshes) enter as grade B. A calibration step fits a profile's intervals to measurements.
- **Errors, drift and calibration in every family**, each with declared defaults, and recalibration booked over a device's life.
- **The edge.** Sensing, conversion and communication over a network are booked as stages of their own, because for environmental monitoring the radio link and the converters usually cost most.
- **The rest, later:** an intermediate representation with a compiler and the division of a workload between digital hardware and substrates, transient thermal models driven by weather, device-level systems for every family, the missing families (phase-change memory first), the neuromorphic machines of ADR 0216, and a public registry of graded profiles with a checker of claims.

## 4. Decisions for the User (Gate A)

The full list, with the options weighed, is in design §12. These block any code:

1. **Where the coupling lives.**
   - Recommended: the general part (a part of a declared system stood in for by another system, run online, judged by skill and by invariant statistics) in kinesis, as a module `closures`; the composition of a substrate with a climate model at the API (`api/cpp/science/climate_computing.hpp`); its view in the Emerging Computing Workbench.
   - Alternative: a new bridge `climate-computing` at height 5 over climate and physical computing, founded when a law of its own appears.
2. **Where the impact account lives.**
   - Recommended: the inventory in physical computing (energy and materials by stage, as now), the assessment in industrial ecology (its `lca`), composed at the API, so that physical computing keeps its height 0.
   - Alternative: physical computing declares industrial ecology, rising to height 2.
3. **The first milestone.** Recommended: Lorenz-96 at two scales with its fast scale stood in for by substrates (reservoirs, a crossbar, p-bits), the climate domain's existing closures as the digital baselines, the digital baseline measured on this machine, carbon at the grid's intensity. Alternatives: a step of ensemble data assimilation, or stochastic parameterisation alone.
4. **Measurement on this machine.** Reading the processor's RAPL counters needs root on this machine (`/sys/class/powercap/intel-rapl:0/energy_uj` is readable by root alone). The user decides whether to grant it, to run the measurements by hand, or to begin with the GPU's power readings, which need no root; and whether the reader of counters lives at the `observation/` edge (proposed: `observation/energy/`), since reading an instrument is an effect the core may not have.
5. **Data of the grid's carbon intensity.** Recommended: open sources whose terms permit the cache (to be checked in Phase 0): Ember's yearly and monthly data by country, the hourly carbon intensity of Great Britain's grid, and the hourly data of the United States' balancing authorities. ENTSO-E's hourly data for Europe need a token the user would request.
6. **Names:** of the module, the composition, the workbench's view and the new schemas (`noetarium.impact/1`, `noetarium.measurement/1`, `noetarium.energy-claim/1`).
7. **The climate domain's code.** Its `predictability` module (ADR 0195) holds two-scale Lorenz-96 and fitted closures and was written by another session. The design uses it through its interface and proposes changes to it rather than making them.

## 5. Relation to the Existing Infrastructure

| Existing work | Contribution to this record |
|---|---|
| The note's findings (ADR 0218, 0223, 0224) | the questions: the primitive is small, the baseline decides, noise defeats reservoirs, figures are grade C, accuracy must be matched |
| `physical_computing::computer::overheads` and `hardware` | the inventory by stage and by device, exact at two corners or an enclosure |
| `climate::predictability` (ADR 0195) | two-scale Lorenz-96, its Lyapunov spectrum, CRPS and Brier scores, closures fitted to the fast scale with an AR(1) residual, ensemble hindcasts |
| `kinesis::coupling` | systems made of systems, merged exactly or co-simulated |
| tyche's readouts (its decision 0037) | the reservoir against its linear twin and a delay line |
| `industrial_ecology::lca` and `emissions` | the matrix method of life-cycle assessment, Monte Carlo, structural paths; a community's inventory |
| computer-engineering (ADR 0216) | machines as data with energy tables, a path toward hardware |

## 6. Gate A, as Decided

On 2026-12-12 the user answered "continuer" to the question whether Phase 0 should begin on the recommendations as they stand. The recommendations are therefore taken as decided, provisionally and open to revision:

1. **The coupling:** kinesis's `closures` for the general part, the API's composition for a substrate inside a climate model, a view in the Emerging Computing Workbench; no new domain.
2. **The impact account:** the inventory in physical computing, the assessment in industrial ecology, composed at the API.
3. **The first milestone:** the fast scale of two-scale Lorenz-96 stood in for by substrates.
4. **Measurement:** the GPU's power readings first, since they need no root; RAPL when the user grants root or runs the measurements by hand. The reader of counters at `observation/energy/`.
5. **Carbon intensity:** open sources only, each after its terms are read (the survey's Part 3); no ENTSO-E token is requested.
6. **Names:** provisional as proposed (`closures`, `climate_computing`, `noetarium.impact/1`, `noetarium.measurement/1`, `noetarium.energy-claim/1`).
7. **The climate domain's code:** used through its interface; changes proposed, not made.

## 7. Phase 0: The Existing Code, Read

Read on 2026-12-12, before any code:

- **tyche** holds the Hellinger distance between samples of counts (`multivariate/dissimilarity.hpp`), usable on binned marginal laws, and autocorrelation (`time_series/autocorrelation.hpp`). It holds no Wasserstein or Kolmogorov–Smirnov distance between empirical laws: the Wasserstein-1 distance on the line is to be added in Phase 2. Its `learning` (layers, networks, training by Adam, readouts) suffices for small network closures.
- **The climate domain's `predictability`** keeps the right-hand side and the step of Lorenz-96 (`lorenz96_rhs`, `lorenz96_rk4_step`) in its namespace `detail`, and its closure fit (`fit_renormalized_subgrid_parameterization`) generates its truth, fits its cubic and its AR(1) residual, and runs its hindcasts internally. No closure can be supplied from outside, and calling `detail` would rest on internals. Two remedies, both proposed:
  - a public step with a closure supplied by the caller, proposed to the module's owner;
  - two-scale Lorenz-96 declared in kinesis's catalogue of models from the literature, beside Lorenz's system of 1963, and held to the climate domain's closure report as a cross-check. This is recommended for Phase 2, since `closures` is kinesis's and needs a reference system of its own.
- **kinesis's `coupling`** merges flows exactly and co-simulates parts of different forms (`Cosimulation`, explicit, first order in the communication step); `closures` builds on it.
- **industrial ecology's `lca`** takes a product system (technology matrix A, products by processes; intervention matrix B) and a method (characterisation matrix C). A verified result maps onto one process whose interventions are the account's inventory.
- **The machine at hand** (Intel Core i7-11370H; NVIDIA GeForce RTX 3050 Ti Laptop GPU, driver 575.57.08):
  - RAPL's package domain exists (`intel-rapl:0`, `package-0`); its counter `energy_uj` is readable by root alone; its range is 262,143,328,850 µJ, so it wraps after about 2.6 hours at 28 W.
  - The GPU's power limit is set to 10 W (its default 35 W).
  - The first power reading after the GPU left its low-power state was 749.67 W, which is spurious. The average and instantaneous readings that followed (4.28 W and 4.35 W) were identical over three queries, so the sensor updates more slowly than it is queried.
  - The protocol of Phase 4 therefore discards the readings after a wake, measures the sensor's period of update before integrating, and states both.

The survey's four parts were written the same day; their corrections to the design are in §8.

## 8. Corrections from the Survey

The survey (`research/literature/reports/Emerging computing for climate computation.md`) was assembled on 2026-12-12 from four parts:

- climate computations and their cost;
- the measured energy of emerging hardware;
- the environmental accounting of computing;
- closures of Lorenz-96 and their evaluation.

Its four lists hold 308 entries, 282 of them marked verified against a primary record. Its §0.4 states its conclusions, and its §0.5 states its corrections to the design, each with the section it changed. The design and the schedule were revised the same day to take them in. The corrections that change what the milestone is:

1. **An error corrected.** The design said Rasp (2020) showed offline closures of Lorenz-96 unstable once coupled. Rasp says the opposite ("an offline parameterization for the L96 model is stable and does not show major biases"), checked again in the paper. The instability of coupled learned closures is a finding about general circulation models (design §3.3).
2. **The reference configuration** is Wilks's and Arnold's: J = 32, the forecast step 0.005, the diagnosed target. It replaces the climate domain's default (J = 10), so that published numbers serve as acceptance checks (design §3.1, §3.2).
3. **What can fail on Lorenz-96.** A closure of bounded output cannot make the closed model unbounded (P5, new). The share of bounded runs is replaced by collapse, regime trapping, drift and the integrator's stability (design §3.4, §3.5).
4. **Tolerances relative to a measured floor.** They fix the run lengths: 10,000 MTU per climate, and 300 states and 20 to 40 members for hindcasts. A substrate read at 50 Hz needs about 11 hours per member for one climate run, so slow substrates are judged in emulation (design §3.4).
5. **A fifth closure and a fifth hypothesis.** The fast scale itself is the task most favourable to a substrate: about 75% of the cost at J = 32, and tolerant of 10–20% error. It becomes a closure and the hypothesis H5. H2 moves to a new kernel, K7, the emulation of radiation, since the networks that suffice on Lorenz-96 are small (design §3.2, §5, §13).
6. **Measured figures that can be booked** (design §7, §8, §10):
   - every measurement carries its boundary, operation and utilisation;
   - intervals are indexed by precision;
   - converters come from Murmann's survey by resolution;
   - the digital baselines' declared idle power, 56 to 560 times below a measured accelerator's, is replaced;
   - the GPU is measured first under Yang et al.'s practice, and RAPL is checked against a wall meter where one is available.
7. **The impact account's defaults** (design §6, §10):
   - the average intensity of the location;
   - embodied carbon in CO2e, since process gases are about 30% of a wafer's emissions;
   - Ember, the GB Carbon Intensity API and EIA-930, in that order;
   - ACT's parameter files and ecoinvent not usable;
   - communication a twelfth stage;
   - a caveat of rebound wherever verdicts are shown.
8. **New pieces of foundation** in Phase 2 (schedule):
   - tyche's W₁, KS and a Hellinger distance with a declared normalisation;
   - kinesis's foreign stepper, and Lorenz-96 in its catalogue;
   - a calx emulator of reduced precision.

Proposals to the climate domain's owner (ADR 0195's session), not yet sent:

- a public step of two-scale Lorenz-96 with a closure supplied by the caller;
- the diagnosed target beside the instantaneous one;
- the reference configuration as a declared preset.

Until they are taken up, the milestone stands on kinesis's declaration and holds the domain's closure report as a cross-check.
