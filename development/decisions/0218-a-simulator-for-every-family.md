# 0218. A Simulator for Every Family: The Monograph's and the Manuscripts' Substrates Simulated, the Wall-Plug Account, and the Laws beneath Them

- **Status:** Proposed, built at the user's request (2026-12-09 to 2026-12-10); not committed; it awaits the user's review.
- **Date:** 2026-12-10
- **Decided by:** Claude, at the user's request.
  - **The request:**

    > "See knowlege-dissimulation-space/02-proposals-and-reports/monograph-emerging-computing-for-climate-changes, and our chemistry computing, fluid computing manuscripts. Then implement all ones's simulators that can implement."

    and then "Yes, this is a large project, please comprehensively implement."
  - **How it was done.** Claude read the sources and wrote a brief common to every implementer. It covered: the domain's contract, the rule that a general law goes to the foundations first, the shared readout benchmark, the wall-plug account, and the instruction to reproduce every number of the verification engines from a model and then test it. Implementers wrote one family or class each; Claude wired the build, merged the documents and ran every check.
  - **Open to revision.** The new families, the provisional `language` family, the modules physis gained and the choices listed in §6 are all the user's to revise.
- **Relates to:**
  - [ADR 0076](0076-physical-computing.md), the domain, its pipeline and its fourteen families, of which three had simulators;
  - physis's [decision 0030](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0030-the-laws-beneath-every-family-of-physical-computing.md) and tyche's [decision 0037](https://github.com/huangwanhong-maker/tyche/blob/main/development/decisions/0037-linear-readouts-and-their-baselines.md), written with this record;
  - [ADR 0135](0135-detectors-of-critical-transitions.md), whose climate domain's overturning `fluids`'s `thermohaline` duplicates.

## 1. Context

The sources are of three kinds.

- **The monograph** *Emerging Computing for Climate Changes* has 82 chapters and six appendices. Classes I to XIII of computing media run from chemistry (ch. 7–11) to cities' infrastructure (ch. 68–69), with synthesis chapters (70–73) and policy (74–79, 81–82). Its verification engines (`validate_eccc_master.py`, suites EC1–EC16; `validate_eccc_extensions.py`, EC17–EC20) hold the numerical models behind its claims.
- **The chemistry manuscripts.** Four papers, with engines CC1–CC16.
- **The fluid manuscripts.** Five papers and reports: the programmable geography of fluids, Dujiangyan, sediment memory, ecological valves, electron fluids and superfluids, with their engines.

The engines are often phenomenological: a fitted formula with declared coefficients stands where a law would. A simulator therefore has two jobs: to reproduce the engine's numbers from a model in the literature, and to test the texts' claims against that model, at their edges as well as at their examples.

## 2. Decision

### 2.1 The Families

Every family of ADR 0076 but `swarms` now has simulators, and four families are new. `thermal`, `geophysical`, `plasma` and `infrastructure` hold monograph classes that fitted none of the fourteen. A fifth, `language`, is provisional: it holds the monograph's Tier IV, natural language and institutions treated as computing media.

| Family | Source | Programs | Checks |
|---|---|---|---|
| `fluids` | 9 of ADR 0076; ch. 18–24 (7); the fluid manuscripts (7) | 23 | 227 |
| `chemical` | 4 of ADR 0076; ch. 7–11, CC1–CC16, EC17 Part C (12) | 16 | 106 |
| `molecular` | 3 of ADR 0076; the chemistry manuscripts (2) | 5 | 31 |
| `thermal` (new) | ch. 12–17, ch. 80 | 7 | 69 |
| `mechanical` | ch. 25, 26, 29; EC17 Part E | 8 | 88 |
| `soft-matter` | ch. 27, 28 | 3 | 57 |
| `photonics` | ch. 30–34 | 6 | 101 |
| `spintronics` | ch. 35, 39 | 5 | 48 |
| `memristive` | ch. 38–40 | 4 | 44 |
| `probabilistic` | ch. 36 | 3 | 58 |
| `analogue-electronics` | ch. 37; EC17 Part B | 4 | 48 |
| `quantum` | ch. 41–45 | 4 | 59 |
| `living` | ch. 46–51 (9); ch. 52–56 (4) | 13 | 362 |
| `learning-networks` | ADR 0076's plan; ch. 52 | 3 | 27 |
| `geophysical` (new) | ch. 57, 58, 61 | 3 | 25 |
| `plasma` (new) | ch. 59, 60 | 2 | 17 |
| `infrastructure` (new) | ch. 68, 69 | 2 | 16 |
| `language` (new, provisional) | ch. 62–67 | 7 | 151 |
| `swarms` | robotics's swarm, not yet founded | 0 | 0 |

### 2.2 The Contract Gains the Wall-Plug Account and the Synthesis

`computer/wallplug.hpp` books a run's energy at the seven boundaries of the monograph's chapter 5: core, conversion, memory and I/O, drive, cooling, control and consumables. The first six are multiplied by the PUE and consumables are divided by their reuse. Each term carries its basis (measured, derived or declared) and its source. Built on the account:

- **The verdict.** An advantage counts only above 1 with its latency met.
- **The crossover.** The affine crossover comes in four kinds: always, never, beyond a threshold, or below one.
- **Refrigeration.** Lifting heat costs work at a fraction of Carnot's efficiency.

Every family that claims an advantage over digital hardware books it here.

`atlas.hpp`, `hybrid.hpp` and `drift.hpp` compute what the synthesis chapters claim:

- **`atlas.hpp`:** the crossover atlas of fourteen substrates by twelve workloads, with exact Pareto dominance.
- **`hybrid.hpp`:** the thermodynamic Amdahl law of portfolios, cascaded TUR bounds with optimal precision allocation, and impedance matching.
- **`drift.hpp`:** survival under drift, delay margins, thermal runaway as a fold, the exact rate-induced tipping rate, and bounds on correlated failures.

### 2.3 One Benchmark for Every Reservoir

Every reservoir is judged by tyche's `compare` (decision 0037), on the same task, split and penalty, against two baselines:

- its **linear twin**: the same system with its nonlinearity removed;
- a **tapped delay line** on the raw input.

A reservoir computes something for the task only when it beats both.

### 2.4 Laws First

What names no device went to physis first (decision 0030): 33 headers in two new modules and seven existing ones, 513 checks. The last two, numerical sheaves on graphs and threshold cascades, came with the `language` family. The domain now also declares kinesis, whose braids of trajectories read the active nematic's defects.

## 3. Alternatives Considered

- **Simulate the engines' formulas as written.** Rejected. That reproduces the numbers and tests nothing; each engine's formula is reproduced and then held to a model.
- **Write the laws in the families.** Rejected by ADR 0076 §2.6. Where time forced it, the law is marked provisional where it stands and listed in the domain README's open questions.
- **Leave out Tier IV and the synthesis chapters, as not matter.** Rejected for what has a definite model. The `language` family is provisional for that reason. Policy, governance and capital (ch. 74–79, 81–82) have no simulator.
- **Claim a reservoir from a low error alone.** Rejected (§2.3).

## 4. Consequences

### 4.1 Checks

- **The domain:** 124 check programs, 1,684 checks, all passing and warning-free (on 2026-11-06 it had 17 programs and 127 checks).
- **physis:** 33 new programs, 513 checks.
- **tyche:** one new program, 19 checks.

The slowest program, `check_wave_gates`, takes about 30 s when the machine is loaded.

### 4.2 How the Texts' Claims Fared

Each family's README says, claim by claim, what was reproduced, what holds and what does not, with the numbers. Five patterns recur.

1. **Closed forms hold where they are derived.** Examples:
   - Clements's decomposition to 1.4 × 10⁻¹⁵;
   - the thermohaline folds (1.296218, 0.955634);
   - KdV soliton speeds;
   - the hydrogel's critical point;
   - the delay ceilings of ch. 73;
   - the MIS theorem of ch. 42 on 300 random graphs;
   - EC4's Burau numbers, now from simulated defect trajectories;
   - the crossover atlas's 69 wins, 2 ties and 97 losses.
2. **Reservoirs mostly lose to their baselines.** NARMA10 was lost to the linear twin or the delay line in every family that tried it: the fluid channel, the chemical engine's "BZ" (a Brusselator), the photonic delay loop, the tanh network, the spin-torque oscillator, the microcosm, the thermal network and district heating. Wins are few and narrow:
   - products of inputs (photonics: 0.019 against 1.0);
   - the quantum Ising reservoir on NARMA2 at one coupling, confirmed on another seed (gain 1.35);
   - the microcosm on NARMA2 (by 3.5%);
   - the seismic reservoir against its direct window and delay line (0.493 against 1.008).
3. **Claimed energy advantages rest on declared figures and the core.** At the whole boundary:
   - the core's share is small: 0.139 for the HBM3 crossbar, 0.21 for the coherent Ising machine, 5.6 × 10⁻⁴ for the grid, 7.6 × 10⁻¹⁰ for *Physarum*, 4.4 × 10⁻¹¹ for the quantum account;
   - boundaries are missing from most accounts;
   - several advantages reverse: *Physarum* at a ratio of 2 × 10⁻¹¹, and an analogue computer using about 10⁵ times the energy of digital RK4.
   - All 168 cells of ch. 70's atlas rest only on declared figures, and none is settled at the whole boundary.
   - Ch. 67's semantic ratio of 360 sets the brain alone (one boundary of seven) against a whole pipeline; with the whole body it is 74.3, and removing all weight transport saves at most 2.27 times, never 28.
4. **Theorems fail at or inside their hypotheses.** Examples:
   - ch. 37's Potts theorem fails for q = 3;
   - the "iff" of the droplet window fails for η > 0;
   - ch. 46's α_crit is ch. 48's formula;
   - the pinning bound of ch. 49 is empty as printed;
   - ch. 73's Part 1 bound fails inside its own hypothesis, and its corollary is false;
   - EC17 Part B's edge of chaos and Part E's optimum noise are not supported;
   - ch. 66's tipping theorem omits a third regime inside its hypotheses (a global trap), and for γ > 75/88 neither boundary is stable: a Hopf point and a relaxation cycle of about 1,127 years.
5. **Some printed numbers are slips.** Examples:
   - the phase-change series coefficient (7/180 for 23/360);
   - σ(295⁴ − 245⁴);
   - ch. 28's spinodal half-width (too large by √2);
   - the quantum code distances (13 and 53, not 15 and 55);
   - ch. 72's BP1 figure, which needs mJ/bit read for J/bit;
   - ch. 65's holonomy reversal (0.882641, not 0.882555).
   - Some come from the engines' integrators: EC9's forward Euler, the Rossby engine's damping of mode 7, the KS exponent from one short window.

### 4.3 Not Built

Each family's README lists what it did not build, and why. The main omissions:

- **No law, or one the foundations lack:**
  - Q-tensor active hydrodynamics, artificial spin ice, phase-change memories, hydrothermal transport, granular media, near-field transistors;
  - ch. 54's watershed co-computation and ch. 55's ecological fields.
- **Formal sectors with no equations to run:** the Fock, MSRJD, Schwinger–Keldysh and GENERIC homomorphisms of many chapters (ch. 62's hard-core Fock sector, which has a definite model, is built in `language`).
- **Tier IV's metaphors:** the SUNFT actions, the coloured group field theory read as physics (only its combinatorics is built), Turing universality, ch. 65's holonomy floor, the ethics and governance theorems and ch. 67's propositions without a model; EC14's and EC15's tables are declarations with no model behind them.
- **Another domain's subject:** neural cultures and organoids (neuroscience, undeclared), robot swarms (robotics's `swarm`, unfounded).
- **Policy, governance, capital, certification and life-cycle compendia:** ch. 74–79, 81–82 and the appendices.

### 4.4 Provisional

- The families' names.
- The `language` family's place.
- The four new families.
- The laws still held in families (the domain README, §6).
- `fluids`'s `thermohaline`, which duplicates the climate domain's overturning.
- kinesis among the domain's foundations.

## 5. Placement in the Order

The domain stays a field at height 0 on the foundations alone: calx, morphe, physis, tyche and now kinesis. No domain is declared.

## 6. Questions for the User

1. Are the four new families (`thermal`, `geophysical`, `plasma`, `infrastructure`) acceptable as families of this domain, and under these names?
2. Should Tier IV (`language`) stay here, or move to the linguistics or sociology domain?
3. Which keeps the two-box overturning, `fluids` or `climate`?
4. physis gains the modules `optics` and `electromagnetism` (decision 0030). Accept them?
5. Should the laws still held in families move to the foundations now, as a change of their own?
6. Commit, and in what order: calx is untouched; physis, tyche, then this repository.
