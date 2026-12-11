# computer: The Contract, its Tolerance and its Cost

*Status: draft (2026-11-06): the square (`square.hpp`), the cost account with physis's floors (`cost.hpp`), the materials' marks with the list of critical raw materials (`materials.hpp`); `tests/check_computer.cpp`. The invariants of chaos use physis's Lyapunov spectra; the energy distance waits for tyche. Since 2026-12-10 (ADR 0218, proposed): the wall-plug account of the monograph's chapter 5 (`wallplug.hpp`, 19 checks), and the synthesis of its chapters 70, 72 and 73 (`atlas.hpp`, `hybrid.hpp`, `drift.hpp`, 105 checks).* What makes a substrate a computer, and what a result costs. Every run on every backend reports it.

## 1. The Square

The tuple $(\mathcal{S}, \Phi_u, \mathcal{M}, C, E, R, \varepsilon)$ and its check: $d(R(\Phi_u(E(m))), C(m)) \le \varepsilon$ on the task's set $K$, with $E$ and $R$ of the class the task allows (theory note §1.1). For chaotic flows the check is by invariants, not trajectories (theory note §1.4):

- the Lyapunov spectrum and the Kaplan–Yorke dimension (physis `dynamics`);
- the energy distance between invariant measures (tyche `descriptive`);
- power spectra (tyche `time_series`);
- the places and kinds of bifurcations.

## 2. The Account of Energy

The cost of a verified result: fabrication and materials spread over the results of a lifetime, then operation, conversion and verification. Each term carries its source, or is declared an assumption (theory note §1.5). Two floors and one estimate:

- Landauer's bound, from physis `statistical_mechanics`;
- the thermodynamic uncertainty relation's bound on a precision, from the same module;
- conversion by an ADC's figure of merit, the energy per conversion step from Murmann's survey.

## 3. The Marks of Materials

| Mark | Data |
|---|---|
| Supply | the critical raw materials of Regulation (EU) 2024/1252, Annex II, as a table of the data library; its caveat, that it measures supply risk rather than harm, kept with it |
| Toxicity and persistence | each material's classification, with its source |
| Reuse | whether a run consumes the substrate |
| Conditions | temperature, vacuum |
| End of life | biodegradable, recyclable, or neither |

## 4. The Report

Every run returns:

- the square's error against its tolerance;
- the invariants used;
- the energy by term, with the floors;
- the materials' marks;
- the readings' provenance (see [`runtime/`](../runtime/)).

## 5. The Wall-Plug Account

A substrate's claim to save energy is judged at the wall plug, not at its core (the monograph's chapter 5). `wallplug.hpp` books a run's energy at seven boundaries: the core, conversion, memory and I/O, drive, cooling, control and consumables. The first six are multiplied by the facility's PUE, and consumables are divided by the number of runs they serve:

E_wall = PUE · (core + conversion + memory_io + drive + cooling + control) + consumables / N_reuse.

- **Terms.** Each term carries its basis (measured, derived or declared) and its source, so an account says which boundaries are missing, which dominates, the core's share, and how much rests on declared figures.
- **Advantage.** `advantage` gives the ratio R of a baseline's account to a substrate's. The substrate is superior only when R > 1 and its latency is met; a tie is not a win.
- **Crossover.** `crossover` compares two affine costs, setup plus N times the cost per operation. It returns one of four kinds: always, never, beyond a threshold, or below one. The monograph's case is the third.
- **Refrigeration.** `lift_work` gives the work of lifting heat from a cold stage to a warm one at a fraction of Carnot's efficiency, as cryogenic and cooled substrates need.

`check_wallplug` (19) checks the arithmetic of PUE and reuse, missing and dominant boundaries, and the advantage's verdict. It holds the crossover to brute force for N from 0 to 10⁴ on 2,000 random pairs, and Carnot's lift to 74 W from 4 K and 29,999 W from 10 mK per watt.

## 6. The Synthesis of Chapters 70, 72 and 73

These three headers hold what the monograph's synthesis chapters compute, as methods any table, pipeline or
substrate can be put to. The monograph's declared figures appear only as data in the checks, never as defaults. The
headers stand on `wallplug.hpp` (ch. 5) and do not change it.

### 6.1 The headers

#### 6.1.1 `atlas.hpp`: the crossover atlas (ch. 70, suite EC14)

A table of substrates against workloads. Each cell holds a ratio together with how it is known: either two
wall-plug accounts, or a reported ratio with its basis, source and scope (whole boundary or core alone). It also
holds a latency and its ceiling.

- **Verdicts.** The possible verdicts are:
  - win;
  - tie;
  - loss;
  - latency missed;
  - unsettled (a core-only win with the rest of the boundary unaccounted);
  - inapplicable;
  - unknown.

  A core-only win R survives the whole boundary exactly when the core's share exceeds 1/R.
- **Margins.** A cell's margin is the factor by which its ratio may err before its verdict changes. The table's
  margin is the theorem's u\* = 1/max_k min_m R: "no universal substrate" holds of every table within factor u\* of
  this one, and of no wider box.
- **Covers.** Minimum covers are found by exhaustive search over subsets; champions are listed.
- **Pareto frontiers.** Dominance is exact in any number of objectives; axis minimisers are reported.
- **Precision crossover.** The crossover between analogue and digital arithmetic is unique, because
  ln E_a − ln E_d is convex.

The 22 checks cover:

- EC14's partition and margins, with brute force at u\*(1 ∓ 10⁻⁹);
- covers, against an enumeration of all 2¹⁴ subsets;
- the whole-boundary rule, against hand sums;
- margins on 3,000 random cells, and u\* on 500 random tables;
- Pareto frontiers, against a sort-and-sweep and against stability tests;
- the crossover, against a grid scan.

#### 6.1.2 `hybrid.hpp`: hybrids (ch. 70's Amdahl theorem; ch. 72's blueprints)

- **Portfolios.** The portfolio ratio is an energy-weighted harmonic mean, with ceiling 1/π₀ and an optimal router.
  Splitting a workload within a latency budget is a linear programme; its optimum uses at most two substrates.
- **Pipelines.** The header gives the end-to-end ratio, the front-end bound and the uncompressed ceiling
  e_base/e_tx,1. Both sides are booked as wall-plug accounts at ch. 5's boundaries.
- **Interfaces.** Power-wave reflection (Kurokawa) and converter chains are booked at the conversion boundary.
- **Cascaded precision.** The thermodynamic uncertainty floor uses physis's fluctuations, with the Cauchy–Schwarz
  energy allocation. A cooled stage's wall cost goes with T_eff = T_j + (T₀ − T_j)/f.

The 24 checks are held to calx's simplex method, random routings, term-by-term accounts, circuit power,
golden-section search and hand sums.

#### 6.1.3 `drift.hpp`: substrates under drift (ch. 73, suite EC16)

- **Tracking error.** The survival of a drifted Brownian motion follows from the reflection principle. For any
  one-dimensional drift, a birth–death chain gives survival and mean exit time through physis's phase-type law.
- **ch. 73's barrier and Kramers rate.**
- **Delay margin.** The margin of e' = Λe − γe(t − τ), and the localizability horizon.
- **Thermal runaway.** Semenov's fold, Frank-Kamenetskii's approximation and the Arrhenius retention ratio.
- **Fouling.** Logistic film growth under Poiseuille conductance, the time to reach a conductance fraction, and
  impulsive cleaning.
- **Poisson thinning.**
- **Rate-induced tipping.** The exact critical rate for families moved by translation, beside the lemma's.
- **Compound failures.** Fréchet–Hoeffding bounds, the correlation that reaches a target, and exact bounds with
  pairwise information by a linear programme over 2ⁿ atoms.
- **P(Y ≤ X)** for independent binomials.

The 59 checks are held to:

- the reflection principle, with second-order convergence of the chain;
- a scale–speed quadrature of the mean exit time;
- physis's `hopf_gain`, `characteristic_root` and `DelayIntegrator`;
- physis's continuation and integrator;
- Runge–Kutta;
- Monte Carlo within a Wilson interval;
- calx's simplex method on random laws;
- tyche's binomial, Wilson and two-proportion routines.

### 6.2 Tasks accepted

None as such. These headers take tables, pipelines and declared dynamics rather than tasks, and they read any
substrate's wall-plug accounts.

### 6.3 What the foundations gained or must gain

No foundation file was written. Two general methods sit in `drift.hpp`, each marked provisional:

- `diffusion_survival()`: the birth–death approximation of a one-dimensional diffusion with absorbing or reflecting
  ends. It should move to physis, `statistical_mechanics`, beside `first_passage.hpp`.
- `binomial_not_greater()`: P(Y ≤ X) for independent binomials. It should move to tyche, `probability`.

### 6.4 How the monograph's claims fared

#### 6.4.1 Ch. 70 (EC14)

- **The partition is reproduced:** 69 wins, 2 ties and 97 losses.
- **No verdict is settled at the whole boundary.** All 168 cells rest on declared figures only, and none rests on a
  wall-plug account.
- **"No universal substrate" is a property of this table.** It survives a uniform factor up to u\* = 5, set by S08's
  least ratio of 0.20. "Every substrate loses two" survives only factors below 1/0.85.
- **Covers and champions are reproduced:** four triples and ten champions.
- **The precision lemma's monotonicity fails** (h'(2) = ln 2 − 1 < 0 when A = M = 0), but the crossover is still
  unique, by convexity.
  - With ch. 70's figures the crossover lies at 4.77–8.51 bits, not 6–11.
  - Equipartition at 300 K gives 14.59 bits.
- **The portfolio figures are reproduced:** 90.526, 82.983 and 21.01, with 7.41× and 647.6 TWh. The 0.5 % overhead
  that ch. 70 invokes is left out of its own sum; including it gives 668.7 TWh.

#### 6.4.2 Ch. 72

- **BP1.** Its 292.28× needs the language costs to be read as mJ/bit. At the stated J/bit the result is 359.3×,
  outside the 125–340× band and within 1 % of 180/0.5.
- **Voltage-wave reflection.** It gives 0.36 at a conjugate match, where all power is in fact delivered.
- **Cascade factor.** (Γ₁/S)² should be (1 + Γ₁√(χ₁T₁)/S)². BP3's arithmetic is reproduced.
- **Cooling.** Cooling a TUR-limited stage never lowers its wall cost; it breaks even only at Carnot.

#### 6.4.3 Ch. 73 (EC16)

- **Part 1 (open-loop upper bound).**
  - It holds for f = 0 (60 cases).
  - It fails inside its own hypothesis Λ ≥ 0. At Λ = 0.5, v = 0.2, D = 0.01 and T = 30, survival is 3.0·10⁻⁸
    against a bound of 5.4·10⁻¹¹. Survival decays at a rate near Λ, while the bound decays at v²/(4D).
  - At f = −e it gives 7.8·10⁻⁴ against an actual survival of 0.9999.
- **The corollary's "above 50 % failure before mid-life" is false.** At v = 0.101, T_life = 10 and D = 10⁻³,
  survival at mid-life exceeds 0.999.
- **Part 2 (Kramers floor).**
  - It holds at ΔU/D = 12.25, 4.9 and 2.45.
  - It fails at ΔU/D = 1 (0.056 < 0.125) and at 0.245.
  - κ₀e^{−ΔU/D} is an asymptotic rate, not a bound.
- **Delay theorem.**
  - The closed form is exact, and the four ceilings are reproduced: 6.32 ms, 392.7 ms, 2.65 d and 0.393 yr.
  - The 6.5 ms case "on the boundary" is unstable, with Re λ = 3.58 s⁻¹.
  - Its "arccos ∈ (0, π/2]" holds only for Λ ≥ 0.
- **Arrhenius.** A +4 K rise changes retention by 6.8–14.1 %, not 10–20 %.
- **R-tipping lemma.**
  - Part 1 is right.
  - γw/|x\*'| is neither necessary nor sufficient as a critical rate. For the normal form the true critical rate is
    a quarter of it: the system tips at r = 2, where the guard with η = 0.6 is silent.
  - A cubic tracks at R_lag = 1.2.
- **Fouling.** 0.84⁴ = 0.498 is right. Cleaning works exactly when its interval is below t\*, and t\* depends on b₀
  and b_max, which the delay ceiling does not see.
- **Fréchet–Hoeffding theorem.** The bounds are right and the table is reproduced.
  - The six-vector independent survival is 62.807 %; ch. 73 prints 62.80.
  - "Below 2.34 % on every triad" fails for 2 of the 20 triads; the largest is 2.98 %.
  - Without independence, the lifts are 3.0–12.2×, not 7.6–8,353×.
- **EC16.**
  - Its counts are Bernoulli draws at declared probabilities, and all twelve lie in the central 99 % binomial
    ranges.
  - The Wilson intervals are reproduced, and z agrees to within 0.025.
  - P(the hybrid fails to dominate) is below 10⁻³⁰ for every vector.
- **EC16 from ch. 73's model.** At vT/Δ ≥ 1.2 with Λ = 0 (V1 and V5), open-loop survival is at most 0.2755 at any
  noise level. EC16's 39.0 % and 30.0 % are therefore unreachable.

### 6.5 What was not built, and why

- **d dimensions.** Only one dimension is built; the radial drift (d − 1)D/R is left out.
- **The calibration-energy proposition.** The actuation model it needs is undefined in ch. 73.
- **The orthogonal-diversity proposition, the fault grammar and the field-theoretic mapping.** None is clear as a
  computation.
- **Certification floors, policy, governance and capital (ch. 73's certification table, ch. 74–79).** These are not
  substrates; nothing is built.
- **Predictor feedback beyond the localizability horizon.** It is not checked.

### 6.6 References (written from memory, to be checked)

- Amdahl, G. M. (1967), AFIPS Conf. Proc. 30, 483–485.
- Kurokawa, K. (1965), IEEE Trans. Microwave Theory Tech. 13, 194–202.
- Barato, A. C. and Seifert, U. (2015), Phys. Rev. Lett. 114, 158101.
- Gingrich, T. R., Horowitz, J. M., Perunov, N. and England, J. L. (2016), Phys. Rev. Lett. 116, 120601.
- Hayes, N. D. (1950), J. London Math. Soc. 25, 226–232.
- Semenov, N. N. (1928), Z. Phys. 48, 571–582.
- Frank-Kamenetskii, D. A. (1969), *Diffusion and Heat Transfer in Chemical Kinetics*, Plenum.
- Ashwin, P., Wieczorek, S., Vitolo, R. and Cox, P. (2012), Phil. Trans. R. Soc. A 370, 1166–1184.
- Fréchet, M. (1951), Ann. Univ. Lyon A 14, 53–77.
- Hoeffding, W. (1940), Schr. Math. Inst. Univ. Berlin 5, 181–233.
- Kramers, H. A. (1940), Physica 7, 284–304.
- Kushner, H. J. and Dupuis, P. (2001), *Numerical Methods for Stochastic Control Problems in Continuous Time*, 2nd
  ed., Springer.
- Walden, R. H. (1999), IEEE J. Sel. Areas Commun. 17, 539–550.

## 7. The Overheads of a Verified Result

`overheads.hpp` ([ADR 0223](../../../development/decisions/0223-energeia-the-energy-of-a-verified-result.md); theory note §1.7) books the energy of one verified result from physical parameters, so that a substrate's primitive is never mistaken for what its results cost. It extends §5's seven boundaries to eleven stages: encoding, the core, readout, memory and I/O, drive, control, cooling, consumables, idle, verification and embodied.

- **Parameters, not joules.** A profile (`noetarium.energy-profile/1`, under [`../profiles/`](../profiles/)) declares rates, efficiencies, temperatures and energies per bit or operation, each an interval with a grade (A, B, C) and a source. A simulator's run gives the workload: its duration, the core's energy, the bits read in and out, the power delivered into the medium, its error or its probability of success.
- **Where each overhead goes.** The core keeps only the primitive's own energy; the losses of the source that feeds it (a laser's wall-plug efficiency, `core_efficiency`) and what holds the medium in its working state go to the drive. The facility's PUE multiplies the electrical stages. Repetitions (to average an error below a target, or to succeed with a confidence) multiply every per-run stage. Idle power is booked over the waiting time at the declared utilisation, and embodied energy over the results of a lifetime.
- **Missing is not zero.** A stage none of whose parameters is declared is missing, and the whole is then a lower bound; a stage declared zero carries its reason.
- **Floors.** Each stage stands beside its physical floor where one is known (Landauer and Shannon per bit; Murmann's 8 k_B T · SNR per conversion; the shot-noise floor; the thermodynamic uncertainty relation; Carnot; the Gibbs energy), and a declared figure below it is a fault.
- **Exact intervals.** Every parameter moves every stage in one direction (`direction`), so the whole and each stage are exact at two corners of the box of declared figures (Proposition 1). Shares and factors are enclosures; midpoints are geometric; the tornado moves one parameter from end to end with the others at their midpoints.
- **Verdicts.** `compare` gives the ratio of a baseline's account to a substrate's: superior, inferior, a tie, undecided or latency missed. The ratio at the core alone is reported beside it. A verdict that a stage missing on the side it turns against could overturn holds only on what is declared.
- **Utilisation.** `over_utilisation` gives the energy per result as the substrate is used more.

`check_overheads` (59) holds the floors, the repetitions, a worked account by hand, cooling, the source's losses, a fault and a declared zero to their values. It checks Proposition 1 on 300 random boxes at every corner and at interior points, together with the tornado, the verdicts with their tie, utilisation and agreement with §5's wall-plug account.

The API composes it with the simulators (`api/cpp/science/physical_computing.hpp`, an engine for each family and one for the account alone, `science.physical_computing`), and the Emerging Computing Workbench (`applications/emerging-computing-workbench`, called Energeia until ADR 0224) runs them together and draws every account.

## 8. Hardware and its Surroundings

`hardware/` ([ADR 0224](../../../development/decisions/0224-hardware-and-its-surroundings.md); theory note §1.8) books a verified result on the devices that run a substrate, in the zones they stand in and the environment around them, rather than on a profile's eleven formulas. A profile becomes one case of a system.

- **`system.hpp`: the objects.** A system is S = (E, Z, D, φ, ζ, σ, ρ): an environment of conditions (the ambient temperature, the PUE, any condition a law reads), thermal zones held at a temperature or following the ambient, and devices. Each device has a kind, parameters, a supply that feeds it, a zone it dissipates into, a stage it books to, and roles: a source supplies a core, a refrigerator cools one zone and rejects to another, a drive of role `run` carries the power the run delivers into the medium. Every figure is a quantity: an interval with a grade and a source, and optionally a law (exponential, linear or Arrhenius) carrying it with a condition or its zone's temperature.
- **`models.hpp`: eighteen kinds.** core, converter, transducer, detector, memory, link, source, drive, pump, heater, refrigerator, controller, consumable, verifier, fabrication, supply, standby and generic. Each declares its inputs with their units, admissible ranges and the direction in which they move its energy, and computes its energy, its draw while waiting, its embodied energy and its heat. A model owes three things: M1, monotone in every input in its declared direction; M2, branches on what is declared and never on values; M3, every input read through the account's reader. A new kind is a new model registered, with no other change; a new device of a known kind is data.
- **`account.hpp`: the account.** Cores first, then the ordinary devices, the sources, and the refrigerators in cascade order. Each device leaves its heat in its zone; a refrigerator lifts its zone's heat by Carnot's factor at a declared fraction, by a specific power, or at a constant input power with its capacity checked. Supplies' losses are booked with each device fed, and the PUE multiplies what is electrical. A first pass at the midpoints records every use of every variable with its direction. With no variable mixed, the account is exact at two corners (Proposition 2, which generalises Proposition 1). Otherwise the mixed variables' box is cut into cells (4,096 by default). The total is then an enclosure, with the interval actually attained inside it and the mixed variables named. A cold zone into which heat arrives and that no refrigerator cools is named as a fault. Stages, floors, the tornado, utilisation and verdicts are those of `overheads.hpp`.
- **`from_profile`.** It translates a profile into a system whose account is the profile's, stage by stage (Proposition 3). `sweep` gives the account with one variable held at each value in turn.

Its data are the domain's:

- [`../devices/`](../devices/) (`noetarium.devices/1`): 125 presets in two catalogues, every figure with its grade and source, 164 of grade B and 85 of grade C:
  - electronics: converters, detectors, transducers, memories, links, controllers, supplies;
  - thermal and mechanical: refrigerators from Peltier stages to dilution units, heaters, sources, drives, pumps, consumables, fabrication.
- [`../systems/`](../systems/) (`noetarium.hardware/1`): three examples, each naming the profile it opens into devices.
  - **`photonics.bench`:** the interferometer mesh on a Peltier mount held at 25 °C, a DFB laser with its own cooler, an RF DAC, Mach–Zehnder modulators, receivers, ADCs, an FPGA and an 80 PLUS Gold supply. The mount both heats and cools, so the ambient is mixed and the account an enclosure.
  - **`quantum.dilution`:** the superconducting processor behind a pulse tube at 4 K and a dilution unit at 20 mK, with racks of electronics and a cryogenic amplifier.
  - **`chemical.incubator`:** the BZ reservoir in an incubator at 37 °C, with an LED, a peristaltic pump, a stirrer and a camera.

`check_hardware` (63) holds every kind's model to a case worked by hand, and the account to these:

- a core at 4 K behind a refrigerator, with its Carnot floor;
- two ideal stages of a cryostat costing what one ideal stage does from 0.1 K to 300 K, the still receiving the heat and work of the stage below;
- a refrigerator's capacity checked as a fault;
- supplies in a chain, their losses booked with what they feed, and the PUE leaving consumables untouched;
- drives that carry the run's delivered power once;
- laws exponential, Arrhenius and linear;
- an uncooled cold zone named as a fault;
- Proposition 2 on random systems at every corner;
- a thermostat against the ambient: an enclosure that tightens with more cells and holds every sampled total, its low end within 1 % of the true least and its attained end within 0.1 %;
- the translation of 300 random profiles, stage by stage, with their floors and what is missing;
- nine refusals: an unknown kind, a key the kind does not read, a figure out of range or in the wrong unit, a feed from what is no supply, supplies in a cycle, two refrigerators on one zone, a generic device with no stage, and a law reading an undeclared condition.

The API's checks (`api/tests/check_physical_computing.py`) translate every profile of the domain and compare the accounts, and book every preset and every example system.
