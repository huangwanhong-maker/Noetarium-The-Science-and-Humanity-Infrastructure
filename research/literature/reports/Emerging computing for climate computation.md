# Emerging Computing for Climate Computation: Climate Kernels and Their Cost, Measured Energy of Emerging Hardware, the Environmental Accounting of Computing, and Closures of Lorenz-96. A Survey

*A survey of what a platform that judges emerging computing substrates inside climate computations can stand on. It covers four subjects. The first is the computations of weather and climate models and what they cost, by the metrics climate science itself uses. The second is the measured energy and accuracy of the hardware that emerging computing proposes, as figures a platform can adopt with their conditions. The third is the environmental accounting of computing: carbon at the place and hour of the electricity, the carbon of making the devices, water, materials and the licences of the data. The fourth is the closure of the fast scale of two-scale Lorenz-96, the platform's first test bed, and how a closed model is judged. For each subject the survey states what is known, what the infrastructure lacks and what the field has not settled, and what the design should change.*

Status: `draft` (a survey for design, 2026-12-12). Activity: research, in service of use. It serves the idea record `development/ideas/2026-12-12-emerging-computing-for-the-climate.md`, whose design and schedule are in `development/ideas/2026-12-12-emerging-computing-for-the-climate/`. It is Phase 0 of that schedule.

## 0. Scope, Method and Synthesis

### 0.1 The Question

After the technical note *Towards Simulators of Emerging Computing and Their Energy Profiling from an Integrative Dynamical Systems View* (`docs/reports/2026-12-11-from-the-primitive-to-the-wall-plug/`) was finished, the author asked:

> "What else you think still needed, if we want a really dynamical system emerging computing platform for climate change and environmental-friendly computing"

A design and a schedule were written in answer, and the author asked that the work proceed ("continuer"). The design places a substrate inside a climate computation as one dynamical system, judges it by the skill and statistics of the coupled computation at matched accuracy against measured digital baselines, and books carbon as well as energy. This survey checks the design against what exists before any code is written.

### 0.2 Method

Four surveys were written in parallel from the literature on 2026-12-12, each by a separate agent to one brief, against the design's sections. They are kept whole as Parts 1 to 4:

- **Part 1, climate computations and their cost:** where the computation of weather and climate models goes; CPMIP's metrics and the cost of CMIP6; reduced precision and inexact hardware; machine-learned models and their cost; the climate kernels as candidate tasks for substrates; test beds of intermediate complexity.
- **Part 2, measured energy and accuracy of emerging hardware:** compute-in-memory on resistive and phase-change memory, photonic meshes, analogue and spintronic devices, physical reservoirs, converters, digital baselines, estimators at the level of architecture, and the methodology of measurement.
- **Part 3, the environmental accounting of computing:** standards, operational carbon and the sources of the grid's carbon intensity with their licences, embodied carbon, data centres' energy and water, tools, carbon-aware scheduling, materials and the end of life, rebound, and the energy of networks.
- **Part 4, closures of Lorenz-96 and their evaluation:** the system and its standard configurations read from the papers, deterministic, stochastic and learned closures, their stability online, reservoir computing for chaotic forecasting, noise as a resource, and the measures by which a closed model is judged.

Each agent was given the design, pointed at the code it describes, and asked to end with what the infrastructure lacks, what the field lacks, and the consequences for the design. The conclusions (§0.4) and the corrections to the design (§0.5) were written after the four parts were read, and four claims on which the corrections rest were checked again (§0.6). The parts keep their own numbering, cross-references and lists of references; their headings were set to one scheme when they were assembled, five headings and one column in question form were recast as nouns, and nothing else in them was changed.

### 0.3 Markers

Every record carries one marker:

- **[V]** verified in the session against a primary record: Crossref, a DOI resolver, a publisher's page, arXiv, or an official page of terms;
- **[S]** known only from a secondary source, which is named;
- **[M]** from memory and unverified.

After a claim, a code says how it was obtained: {txt} read in the full text this session; {abs} only the abstract or the title; {mem} from memory. A [V] attests the record, not every figure attributed to it. Figures are the sources' own, with their conditions. Licences and terms were read on 2026-12-12 and can change.

### 0.4 Conclusions

**A reference configuration of the test bed.** Four of the studies the design compares itself with share one configuration of two-scale Lorenz-96: Wilks (2005), Arnold et al. (2013), Gagne et al. (2020) and Kühbacher et al. (2026). It is K = 8, J = 32, F = 20, h = 1, b = c = 10, with c = 4 as the harder case of weak separation (§1.10, §4.3.3). Run there, the platform inherits acceptance checks: Arnold's fitted cubics, Kühbacher's Hellinger distances of 0.0416 and 0.0311 for the deterministic and the stochastic cubic, and Gagne's error curves. The climate domain's default for closures (J = 10) matches none of them.

**Boundedness, which Lorenz-96 does not test.** A closure whose output is bounded gives a bounded closed model in continuous time, because advection conserves ½ΣX_k² and the linear damping then dominates (§4.9.3). Rasp (2020), whom the design cites for instability on Lorenz-96, states that an offline closure of Lorenz-96 "is stable and does not show major biases"; the instability of coupled learned closures is a finding about general circulation models (§4.5.1). The failures a substrate closure can show on Lorenz-96 are failures of fidelity, not of boundedness:
- collapse onto a fixed point or a cycle;
- trapping in one regime;
- drift of the invariant law;
- in discrete time, an integrator pushed out of its region of stability.

The platform's case for online training is a substrate's drift.

**Cheap closures and an expensive fast scale.** The closures the design studies cost little:
- a cubic, a few multiply-adds per slow variable;
- the networks that suffice on Lorenz-96, two hidden layers of 16 (Gagne et al.) or 1,153 parameters (Rasp);
- the noise of a stochastic closure, 1,600 Gaussian variates per model time unit per member (§4.7).

A substrate standing in for any of them pays at least two conversions per slow variable per call. H1 is therefore expected to hold. H2 can be reached on Lorenz-96 only by forcing the network's size. H3 can win at the core and save almost nothing of a simulated time unit. The task the literature found both expensive and tolerant of error is the fast scale itself. Düben et al. (2014a) found:
- it takes about 75% of the time at J = 32;
- run on pruned and inexact hardware, it gave a climatology closer to the truth's than the parametrised model's (Hellinger 1.03 × 10⁻³ against 4.49 × 10⁻²; §1.2, §1.4).

Radiation emulation, a kernel the design lacked, carries networks large enough to test H2 (§1.6).

**Measured energies, not comparable as published.** Part 2 adopts 50 grade-B figures, but three gaps stand between them and a booking (§2.2, §2.13):
- the same chip is reported at three boundaries (Ambrogio et al.: 20.0, 12.4 and 6.94 TOPS/W);
- its efficiency changes eightfold with precision (NeuRRAM);
- no source measures the energy of programming or calibration, and no physical reservoir read reports its energy at all.

Against the measurements, the profiles' declared figures err in both directions (§2.15):
- a converter's 5–100 fJ per step, against 12–181 fJ at 6–8 bits in Murmann's survey;
- an oscillator Ising node's 10 µW, against 41–113 µW;
- a digital baseline's idle power, 56 to 560 times below a measured accelerator's (the TPU v1: 28 W idle, 40 W busy).

A published figure can be booked only with its boundary, the operation it counts and the utilisation it assumes, and an interval should be indexed by precision.

**Tolerance, relative to a floor, which fixes a run length.** The climate literature sets a tolerance as indistinguishability from an error the model already carries (§1.4). The sampling floor of a distance between long-run laws falls as T^(−1/2), so a tolerance fixes a run length (§4.8.5). The lengths needed:
- about 10,000 model time units per climate;
- 300 initial states and 20–40 members for hindcasts.

A substrate read at 50 Hz takes about 11 hours per member for one climate run (§4.6.4). A slow substrate can therefore be judged on climate only in emulation, with a measured model of its noise, or not at all.

**Carbon, materials and the licences of sources.**
- *Intensity.* The default is the average intensity of the location, consumption-based where the source gives it. A marginal intensity is a declared second reading (§3.3, §3.8.2).
- *Embodied carbon* is a figure in CO2e from graded assessments. About 30% of a wafer's emissions come from process gases, which no product of embodied energy and a grid factor contains (§3.5.1).
- *Sources that can be cached:* Ember (CC BY 4.0), the Carbon Intensity API of Great Britain's grid (CC BY 4.0 with terms) and the EIA's hourly grid monitor (public domain).
- *Sources that cannot be used, or wait:*
  - WattTime cannot be cached;
  - ENTSO-E and Electricity Maps wait;
  - ACT's parameter files (CC BY-NC 4.0) cannot be vendored;
  - ecoinvent cannot serve results through the API (§3.4, §3.5.2, §3.9.2).
- *Communication* becomes a twelfth stage, booked in two parts of different grade (§3.10.3).
- *Rebound.* A verdict per result is not a claim about the sector's emissions (§3.10.1).

**Small, general pieces the infrastructure lacks:**
- *tyche:* the Wasserstein-1 distance and the Kolmogorov–Smirnov statistic between empirical laws, and a Hellinger distance in the field's normalisation (its present one is √2 times larger);
- *kinesis:* in `closures`, a part that wraps a foreign stepper and holds its output over a step;
- *calx:* an emulator of reduced precision with stochastic rounding;
- *the kernels:* an ensemble Kalman filter for K2, a spherical harmonic transform in C++ for K4, a reference radiation scheme for the new kernel;
- *the data library:* readers of Murmann's survey and of three sources of carbon intensity;
- *the climate domain:* its integrator of Lorenz-96 is in a namespace `detail`, and its closure cannot be supplied from outside (§1.8, §2.15, §3.11, §4.10).

### 0.5 Corrections to the Design

Each row names a section of the design (`development/ideas/2026-12-12-emerging-computing-for-the-climate/design.md`) or of its schedule, what changes, and the items of the parts' consequences that ask for it. The design record was revised accordingly on 2026-12-12; its §8 lists the changes.

| Section | Change | Kind | Source in the parts |
|---|---|---|---|
| §3.1 | Reference configuration K = 8, J = 32, F = 20, h = 1, b = c = 10; c = 4 the hard case; truth by RK4 at 0.001, forecast by RK2 at 0.005; J = 10 a variant; Lorenz's K = 36, J = 10, F = 10 for networks; 1 MTU = 5 days for reporting only | correction | 1.10.1; 4.12.2, 4.12.15 |
| §3.1, §3.6 | A public step with a closure supplied by the caller proposed to the climate domain's owner; Lorenz-96 declared in kinesis's catalogue | correction | 1.10.2; 4.12.13 |
| §3.2 | Target declared per closure; the diagnosed tendency over Δt for the reference, so that the anchors apply | correction | 4.12.3 |
| §3.2 | The fast scale computed on a substrate, added as a closure | addition | 1.10.3 |
| §3.3 | Rasp (2020) on Lorenz-96 corrected; instability of coupled learned closures cited from general circulation models; the online mode kept for drift | correction | 4.12.1 |
| §3.4 | Measures with declared normalisations: Hellinger (square root) and KS, W₁, autocorrelation and cross-correlation, wave variance by wavenumber, the regimes, two global observables; the error at one MTU against the substrate's relative error | correction | 1.10.4; 4.12.4 |
| §3.4 | Tolerances as multiples of a sampling floor measured on the run's length; references with and without model error | correction | 1.10.5; 4.12.5 |
| §3.4 | Run lengths: 10 × 10,000 MTU for climate; 300 states, 20–40 members for hindcasts; 2,000–3,000 MTU for training; slow substrates in emulation | addition | 4.12.6 |
| §3.4 | Stability replaced by collapse, regime trapping, drift and the integrator's stability | correction | 4.12.7 |
| §3.5 | P1's L that of the closed model with the closure's Jacobian, comparison in law for stochastic closures; P3's bound from replicate runs; P5, boundedness | correction, addition | 4.12.5, 4.12.8 |
| §3.6 | tyche's W₁, KS and declared Hellinger; kinesis's foreign stepper | addition | 4.12.13 |
| §4.1 | CPMIP's analogues (units per day, device-seconds and measured joules per unit); the boundary of every energy; PUE only inside a facility | correction | 1.10.6 |
| §4.2 | Accuracy taken after the drift over the result's service period | refinement | 2.17.8 |
| §5 | K2 needs an ensemble Kalman filter first; K4's cost from Müller et al. (2019), the optical precedent, a spherical harmonic transform first; K7 radiation emulation added; K1 and K5 kept apart | correction, addition | 1.10.9; 4.12.14 |
| §6.1 | An SCI-compatible rate reported beside the account | addition | 3.13.7 |
| §6.2 | Average location-based intensity by default; embodied carbon in graded CO2e with a model of ACT's form written here; water with withdrawal or consumption stated; consumables from an open inventory; the list of critical raw materials with its year | correction, specification | 3.13.1, 3.13.5, 3.13.6, 3.13.10–12, 3.13.15 |
| §6.3 | Credits booked as separate lines; the window's minimum a bound beside the start taken | refinement | 3.13.8, 3.13.9 |
| §6.4 | Sources in order: Ember, the GB Carbon Intensity API, EIA-930; ENTSO-E and Electricity Maps not adopted; WattTime excluded | decision | 3.13.4 |
| §6.5 | Every factor's kind, gases and horizon, place, period, resolution, source, licence and date | correction | 3.13.2 |
| §7.1 | Boundary, operation and utilisation in `noetarium.measurement/1`; a rule for grading factors | correction | 2.17.1; 3.13.3 |
| §7.2 | GPU first under Yang et al.'s practice, ±5%; RAPL checked against a wall meter; idle booked, not subtracted | correction | 2.17.2, 2.17.9 |
| §7.3, §7.4 | Seven sources added; Murmann's survey in place of Walden; intervals indexed by precision | correction | 2.17.3, 2.17.4 |
| §8 | Half precision through a calx emulator; inexact digital as a baseline; Klöwer et al.'s speed-up not booked as energy; a measured accelerator's idle and utilisation; machine-learned models measured here, training amortised, assimilation booked; local NG-RC as the delay polynomial | correction | 1.10.7, 1.10.8; 2.17.5; 4.12.12 |
| §9 | Measured defaults of spread, drift and fidelity; the energy of calibration kept grade C; the drift law setting the period of recalibration | addition | 2.17.6 |
| §10 | Conversion by Murmann's survey at the resolution needed; communication a twelfth stage with two grades | correction | 2.17.7; 3.13.13 |
| §13 | H1 supported; H2 tested on Lorenz-96 only by forcing P, properly on K7; H3 after measuring the noise's share, its law fixed and its shaping booked; H4 judged by the failures above against local NG-RC; H5 for the fast scale | correction, addition | 1.10.10; 4.12.9–12 |
| §4, §6 | A caveat of rebound wherever verdicts are shown | addition | 3.13.14 |
| §15 | References added from the four parts | addition | 1.10.11; 2.17.3 |
| Schedule, Phases 1–4 | P5 in Phase 1; tyche's distances, kinesis's foreign stepper and Lorenz-96 in its catalogue in Phase 2; floors measured before closures are judged in Phase 3; Yang et al.'s practice in Phase 4 | correction | all four |

### 0.6 Claims Checked Again

After the parts were assembled, the editor checked again four claims on which the corrections rest, against the primary record:

- **Rasp (2020) on offline stability.** The full text of the paper (GMD 13, 2185) states that "an offline parameterization for the L96 model is stable and does not show major biases". Part 4's correction stands.
- **Pyle et al. (2021).**
  - The body of the paper gives the polynomial regression as "496 × more efficient than either form of ESN" for three-tier Lorenz-96 by counting operations: 9,178 against 4,547,992 per step. It also gives the ESN's loss of 55.0% of its horizon at 16 bits.
  - The abstract gives "68 × in computational savings, with an additional 2 × if precision reductions are also employed". The body does not reconcile the two figures.
  - The precisions were emulated in NumPy, so both are counts and estimates, not measurements. Part 4 cites the body.
- **Murmann's ADC survey.** The repository's licence file reads "BSD 3-Clause License, Copyright (c) 2022, Boris Murmann".
- **Yang et al. (2024) on nvidia-smi.** The abstract of arXiv:2312.02741 (published at SC24 under another title) confirms that on the A100 and H100 "only 25% of the runtime is sampled for power consumption". The ±5% accuracy is from the full text, as Part 2 records.

## Part 1. Climate Computations and Their Cost

### 1.1 Method, Markers and Scope

This part asks what climate science computes, where the cost of that computation lies, how the field itself measures the cost, what precision each computation tolerates, and which computations are plausible tasks for a non-digital substrate. It serves the design's §3 (the coupled square), §4 (verdicts at matched climate accuracy), §5 (the climate kernels K1 to K6) and §8 (baselines).

**Sources.** The candidate references were collected from the design's list, the brief and the bibliographies of the sources read. Every DOI was resolved against the Crossref API on 2026-12-12 with a generic client name. Full texts were read where they are open: the Copernicus journals (GMD, NPG), Europe PMC's open-access copies of articles in *Nature*, *PNAS*, *Nature Communications*, *Phil. Trans. R. Soc. A* and *JAMES*, and arXiv. The publishers of the American Meteorological Society and of Wiley refused automated reading this session, so for most articles in *Mon. Weather Rev.*, *J. Climate*, *BAMS* and *Q. J. R. Meteorol. Soc.* only the abstract deposited with Crossref was read.

**Markers.** Each reference carries one marker: **[V]**, its record verified this session against Crossref, a DOI resolver, a publisher's page or arXiv; **[S]**, known only from a named secondary source; **[M]**, from memory and unverified. After a claim, a code says how it was obtained: **{txt}**, read in the full text this session; **{abs}**, only the abstract or title; **{mem}**, from memory. A [V] attests the bibliographic record, not every figure attributed to it. Every figure is given with the conditions its source states; where a source does not state a condition, that is said.

**Scope.** Weather and climate models (the atmosphere first, the ocean where it informs the argument), their data assimilation and ensembles, machine-learned forecast and climate models as digital baselines, and models of intermediate complexity used as test beds. The measured energy of emerging chips is Part 2's; the environmental accounting of computing (carbon intensity, embodied carbon, water) is Part 3's; the closures of Lorenz-96 and their stability online are Part 4's. Where this part touches those subjects it does so only to state what a climate computation asks of them.


### 1.2 The Distribution of Cost in Weather and Climate Computation

**Concepts.** A forecasting or climate system integrates a discretised model forward in time. Its cost falls into five parts:

- the *dynamical core*, which advances the resolved flow (spectral transforms, stencils on a grid, the solution of elliptic problems for semi-implicit steps);
- the *physics*, the parametrisations of what the grid does not resolve (radiation, convection, cloud microphysics, turbulence, the surface), each acting column by column;
- *data assimilation*, which brings observations into the initial state (four-dimensional variational assimilation, ensemble Kalman filters, or hybrids of both);
- the *ensemble*, the factor by which every other cost is multiplied when uncertainty is represented by several integrations;
- *input, output and storage*, together with the coupling of components and the time spent queued.

Every published share is relative to a code, a resolution, a machine and a configuration. A share at one resolution does not carry to another, because the parts scale differently with the grid. A substrate placed in one part can save at most that part's share; this is Amdahl's law, which the design states as the advantage at the wall plug (§4.2).

**The fast scale of Lorenz-96.** For the two-scale Lorenz-96 system of the design's first milestone, Düben et al. (2014a) profiled the model on precise hardware. About 75 % of execution time went to the small-scale (Y) dynamics, 19 % to the large scale (X) and 6 % to output and coordination {txt}. Their configuration had K = 8, J = 32, h = 1, b = c = 10 and F = 20 {txt}. With J = 32 the fast variables are 256 of 264. The share is therefore a property of J, and the climate domain's default J = 10 (§1.8) gives a different and smaller one.

**The spectral transform.** In ECMWF's IFS at 18 km (TCo639), run on 30 nodes of a Cray XC40, a time step took about 1.4 s, of which the spectral transform took "about 15 % (0.21 s)" (Müller et al. 2019) {txt}. The same paper says that the communication of the transpositions grows with resolution {txt}. Wedi, Hamrud and Mozdzynski (2013) introduced a fast spherical harmonics transform into the IFS. It mitigated the concern that Legendre transforms become disproportionately expensive at high resolution, and it permitted a T7999 forecast, about 2.5 km {abs}. The ESCAPE project broke the IFS's costs into "dwarfs", one for each type of computation. Its figures give cost profiles at 9 km, 5 km and 1.45 km on the XC40 (Müller et al. 2019, Figs. 2–3), but the shares appear only in the figures and were not read as numbers {txt}.

**Physics.** At 1.9 km, the full set of COSMO's physics (radiation, soil and turbulence) added 27 % to time to solution relative to runs with only the moist processes. Microphysics alone added about 10 % (Fuhrer et al. 2018) {txt}. In the same model, about 74 % of time was spent in local stencil computations {txt}. Radiation is the parametrisation most often called the most expensive:

- Krasnopolsky, Fox-Rabinovitz and Chalikov (2005) call longwave radiation "the most time consuming component of model physics" in NCAR's Community Atmosphere Model {abs}.
- Rasp, Pritchard and Gentine (2018) say the radiation scheme is "particularly expensive" in their configuration of the same model family {txt}.
- Hogan and Bozzo (2018) report that a new implementation of the McICA solver in ECMWF's ecRad was 41 % faster than the scheme it replaced, and that longwave scattering by clouds costs only 4 % more overall {abs}.

Operational centres reduce radiation's share by calling it less often and on a coarser grid than the dynamics. Hogan and Bozzo say this indirectly, in that a faster scheme "can yield indirect forecast skill improvements via calling the radiation scheme more frequently" {abs}. The frequency and grid used operationally are from memory {mem}.

**Ensembles.** ECMWF's ensemble multiplies the cost of one integration by its members. Pathak et al. (2022), citing Bauer et al. (2020), state that ensemble forecasts "consume the largest share of compute costs at operational weather forecasting centers" {txt in Pathak; Bauer 2020 [S]}. As quoted by Pathak et al. (2022), Bauer et al. (2020) estimated that a 15-day, 51-member ensemble used 1,530 Cray XC40 nodes for 82 minutes {txt in Pathak; Bauer 2020 [S]}. Lam et al. (2023) report that ECMWF's deterministic HRES at 0.1° takes about an hour on an 11,664-core cluster for a 10-day forecast {txt, arXiv version}.

**Assimilation.** No share of operational cost for data assimilation was read this session. That 4D-Var's analysis is comparable to the forecast in cost is a recollection {mem}, and is not used below. The ensemble Kalman filter's update is local and parallel: in the LETKF each grid point solves a problem of the ensemble's size k (Hunt, Kostelich and Szunyogh 2007) {mem}. Its share depends on the number of observations and of members.

**Coupling, output and queues.** CPMIP's first measurements report coupling cost rising from 1 % to 25 % in speed mode between the lower- and higher-resolution GFDL models (Balaji et al. 2017) {txt}. The cost of output ranged from 6.5 % at low resolution to 24 % at high {txt}. Across CMIP6, Acosta et al. (2024) report coupling cost typically between 5 % and 15 %, rising as more resources are used, and queue overheads from none to 78 % {txt}. Schär et al. (2020) argue that at kilometre scale the "data avalanche" makes it impractical to store the output. They propose repeating bit-reproducible simulations with online analysis instead {abs}.

**Table 1.1.** Published shares of runtime and their conditions.

| Model | Configuration and machine | Part | Share | Source | Code |
|---|---|---|---|---|---|
| Two-scale Lorenz-96 | K = 8, J = 32, F = 20; precise CPU | Small-scale (Y) dynamics | ≈ 75 % | Düben et al. 2014a | {txt} |
| Two-scale Lorenz-96 | as above | Large-scale (X) dynamics | ≈ 19 % | Düben et al. 2014a | {txt} |
| IFS | TCo639 (18 km), 30 nodes of Cray XC40 | Spectral transform | ≈ 15 % (0.21 s of ≈ 1.4 s per step) | Müller et al. 2019 | {txt} |
| COSMO 5.0 | 1.9 km near-global, P100 GPUs | Full physics beyond moist processes | +27 % time to solution | Fuhrer et al. 2018 | {txt} |
| COSMO 5.0 | as above | Microphysics | ≈ +10 % time to solution | Fuhrer et al. 2018 | {txt} |
| GFDL CM2.6 | Speed mode, gaea | Coupling | 25 % | Balaji et al. 2017 | {txt} |
| GFDL models | Low to high resolution | Output | 6.5 % to 24 % | Balaji et al. 2017 | {txt} |
| CMIP6 models | Institutions reporting to Acosta et al. | Coupling | typically 5 % to 15 % | Acosta et al. 2024 | {txt} |

*Remark.* No source read gives one decomposition of a whole operational system: assimilation, ensemble, model, output and archive together. The shares above are each local to one study and cannot be summed.

### 1.3 The Measurement of Cost: CPMIP, Energy to Solution and Carbon

**Concepts.** The climate community measures the cost of a model by its throughput in simulated time, its resource use per simulated year and, more rarely, energy. The Computational Performance Model Intercomparison Project (CPMIP; Balaji et al. 2017) fixed a common vocabulary. It measures a "production segment" of an actual run, not a kernel, and its energy metric is an apportionment of a facility's energy, not a measurement of the run. The distinction matters to the design, which proposes to book measured energy (§7) and to multiply it by a PUE (§6.2).

**Table 1.2.** CPMIP's metrics as defined by Balaji et al. (2017) {txt}.

| Metric | Definition | Remark |
|---|---|---|
| Resolution G | G_c = N_H × N_Z for each component c, G = Σ_c G_c; a representative Δx_c and Δz_c in km | Grid points, not degrees of freedom |
| Complexity C | V_c, the number of prognostic variables of component c, estimated from the size of its restart, V_c ≈ S_c / (8 G_c); C = Σ_c V_c | Total degrees of freedom F = Σ_c G_c V_c |
| Platform | Cores, clock speed, double-precision operations per clock cycle ("clock-cycle concurrency"), chip and machine | Describes, does not measure |
| SYPD | Simulated years per day of wall-clock time, from a production segment | Measured in throughput mode (T) and speed mode (S) separately |
| ASYPD | N / (t_N − t_0), from the submission of the first job to the history file of year N | Includes queues and post-processing |
| CHSY | Core hours per simulated year: runtime for one SY times the cores allocated | The basis of energy below |
| Parallelisation N_P | CHSY × SYPD / 24 | Cores in use |
| JPSY | CHSY × E / A, with E the platform's energy over a budgeting interval "including cooling, disks, and so on" and A the core hours delivered in that interval | "simply proportional to CHSY on a given machine"; an apportionment, not a measurement |
| AJPSY | Proposed for the future: the actual energy of the run, after Bekas and Curioni's FTTSE | Not defined operationally |
| Coupling cost | (T_M P_M − Σ_c T_c P_c) / (T_M P_M), with T and P the time and cores of the whole model M and of its components | Load imbalance and coupler cost |
| Memory bloat | (M − N_P X) / M_i, with M the memory used, X the executable's size and M_i = Σ_c S_c the ideal | Reported as O(10–100) |
| Data output cost | (CHSY − CHSY_noI/O) / CHSY, or (P_M − P_I/O) / P_M for asynchronous output | Two definitions in use |
| Data intensity | Gigabytes of output per core hour | — |

**What the first measurements show.** In Balaji et al.'s tables, JPSY ranges from 1.53 × 10⁷ J for ESM2G in throughput mode (CHSY 235, SYPD 26.4) to 1.17 × 10¹⁰ J for CM2.6 in speed mode (CHSY 2.12 × 10⁵, SYPD 2.2) {txt}. E and A are given for one month of the machine; for gaea/c2, E = 3.14 × 10¹² J and A = 5.64 × 10⁷ core hours {txt}. The authors conclude that "most of the variance in energetic costs comes from variations in CHSY" {txt}. This follows from the definition, since E/A is one constant per machine.

**CMIP6's cost.** Acosta et al. (2024) collected CPMIP's metrics from CMIP6's modelling centres. CMIP6 comprised 21 MIPs, 190 experiments, about 40,000 simulated years and about 40 PB of data {txt}. They compute energy and carbon in two steps:

- Equation 1: energy is useful simulated years × JPSY.
- Equation 2: carbon is energy (MWh) × CF × PUE, with CF the supplier's or the country's emission factor in kg CO₂ MWh⁻¹, and PUE "accounts for other costs … such as cooling" {txt}.

Eight of 49 institutions reported enough to compute a footprint. The total was 1,692 t CO₂-eq {txt}. Table 9 gives each institution's energy and carbon; three examples show the range:

- the UK Met Office: 26.70 TJ, PUE 1.35, CF 87, 868 t;
- CNRM-CERFACS: 6.18 TJ, CF 40, 97 t;
- NERC: 2.17 TJ at a green tariff counted as zero {txt}.

The energies in that table sum to about 49 TJ (this survey's sum). The PUEs reported run from 1.10 to 1.84 {txt}. The metrics most often missing were coupling cost, memory bloat and data output cost {txt}. Machine variability was reported to be below 10 % {txt}.

*Caveat.* Balaji's E already includes cooling. If JPSY is computed as Balaji defines it and Acosta's Equation 2 then multiplies by PUE, cooling is counted twice. Acosta et al. do not say which E each institution used {txt}. Any account that combines a CPMIP-style JPSY with a PUE must state its boundary: the design's §6.2 multiplies measured energy by PUE, which is right only if the measured energy excludes the facility.

**Energy to solution for one model.** Fuhrer et al. (2018) measured COSMO 5.0 near-global (80° S to 80° N) on 4,888 P100 GPU nodes of Piz Daint {txt}:

| Grid spacing | Nodes | SYPD | MWh per simulated year |
|---|---|---|---|
| 930 m | 4,888 | 0.043 | 596 |
| 1.9 km | 4,888 | 0.23 | 97.8 |
| 47 km | 18 | 9.6 | 0.01 |

A 30-year AMIP run at 1 km would take about 900 days and 22 GWh {txt}. The machine drew 1,059.7 kW sustained, 52 % of its draw under HPL {txt}. Their energy is E_tot = (E_n + N/4 × 100 W × τ)/0.95, with the node counters E_n, an allowance for the Aries network of 100 W per four nodes over the run time τ, and 95 % efficiency of conversion from AC to DC, following Fourestey et al. (2014) {txt; Fourestey [S]}. The authors take 0.2 to 0.3 SYPD as the minimum for AMIP experiments and 3 to 5 SYPD for climate work {txt}. Schulthess et al. (2019) set targets for exascale computing from weather and climate simulation; their figures were not read this session {abs: title only}.

**Throughput at kilometre scale.** Several groups report simulations at kilometre scale, with throughputs that set the demand any accelerator must meet:
- Hohenegger et al. (2023) ran ICON-Sapphire coupled at 5 km at 126 simulated days per day, on 21 % of the German Climate Computing Center's newest machine {abs}.
- Wedi et al. (2020) ran the IFS for four months at an average grid spacing of 1.4 km with deep convection explicit {abs}.
- Donahue et al. (2024) describe SCREAM, E3SM's cloud-resolving atmosphere written for GPUs, and four 40-day simulations {abs}. Its throughput figures were not read.
- Lawrence et al. (2018) describe the "chasm" between scientific aspiration and the ability to adapt codes to diverse hardware {abs}.
- Bauer, Thorpe and Brunet (2015), Bauer et al. (2021) and Bauer, Stevens and Hazeleger (2021) place these efforts in a programme bounded by the energy and data of computing {mem; records [V]}.

These throughputs are all on digital hardware. None reports energy per simulated year in the abstracts read.

**Energy for one kernel.** ESCAPE measured the spectral transform dwarf at about 0.3 Wh per time step on the Cray XC40, against 0.026 Wh on four V100 GPUs of a DGX-1 at 0.12 s per step (Müller et al. 2019) {txt}. The GPU's energy came from nvidia-smi. The transfer of data between host and accelerator was not included in the reported speedups {txt}.

**Energy claimed for machine-learned models.** Pathak et al. (2022) estimate the energy of a 24-hour, 100-member IFS forecast at 271 MJ, assuming a node's TDP of 270 W, against about 7 kJ to 8 kJ for FourCastNet on one node of four A100s (7 s at a peak of 1 kW; the text states 8 kJ) {txt}. The comparison and its caveats are in §1.5.

*Remark.* Three kinds of number are in use, and they must not be compared as if alike:

- CPMIP's JPSY, an apportionment of a facility's energy by core hours;
- the energy of a run measured at nodes with stated additions (Fuhrer, Müller);
- energy estimated from nominal power (TDP) and run time (Pathak).

Only the second is a measurement of the computation, and even it omits the facility unless a PUE is applied.

### 1.4 Reduced Precision, Inexact Hardware and the Meaning of Matched Accuracy

**Concepts.** The argument for reduced precision in weather and climate models rests on one observation. Rounding error at double precision is many orders of magnitude smaller than the other errors of a forecast or a simulation:

- error in the initial conditions;
- error of the model, its parametrisations above all;
- error of discretisation.

Palmer (2014, 2015) puts it as a principle: precision should match the information content of the variables, which falls with scale. Klöwer, Düben and Palmer (2020) state it in nearly those words {txt}. Every study below establishes tolerance in the same way. The model is run at reduced precision, and the difference from a double-precision reference is compared with another uncertainty that the model already carries. *Matched accuracy* in climate terms is therefore relative: a computation is accurate enough when its error is indistinguishable, in a stated statistic, from an error source the model cannot avoid.

**Operational single precision.** Váňa et al. (2017) evaluated the IFS with most of its computation at 32 bits instead of 64. In annual integrations and medium-range ensembles they found no noticeable loss of accuracy and an average gain in computational efficiency of about 40 % {abs}. Lang et al. (2021) report that the savings let ECMWF raise its ensemble's vertical resolution from 91 to 137 levels "earlier than anticipated", with forecast skill improved at all lead times. Single precision became operational in cycle 47R2 {abs}. Nakano et al. (2018) ran NICAM's nonhydrostatic dynamical core in single precision on the Jablonowski–Williamson baroclinic wave. Once the geometry was kept in double precision, runtime fell by 46 % {abs}. Tintó Prims et al. (2019) used the rpe emulator (Dawson and Düben 2017) to find which variables of the ocean models NEMO 4.0 and ROMS 3.6 could be reduced {abs}.

**Sixteen bits and fewer.** Düben and Palmer (2014) ran a spectral dynamical core under emulated inexact arithmetic. Only "a couple of bits" in the significand were needed at the smallest scales, and the difference between single and double precision was smaller than the spread of an ensemble {abs}. Thornes, Düben and Palmer (2017) extended Lorenz-96 to many scales. Precision depending on scale (single and half precision, with stochastic bit flips) at high resolution beat full precision at low resolution {abs}. Chantry et al. (2019) applied scale-selective precision in spectral space in OpenIFS. Half precision sufficed at decadal scales for everything but global means {abs}.

Klöwer, Düben and Palmer (2020) compared Float16, BFloat16 and two 16-bit posit formats in a shallow-water model {txt}:

- pure Float16 led to instabilities, and pure BFloat16 stalled the flow (its machine epsilon in their decimal measure is 2.8);
- posits gave forecast errors "several times smaller" than Float16;
- mixed precision, with Float32 prognostic variables and 16-bit tendencies, gave error growth "well below the discretization error". The mean state and variability were "virtually identical" to the Float64 reference, with 77 % of arithmetic in 16 bits {txt}.

Klöwer et al. (2022) then ran the whole shallow-water model in Float16 on the A64FX processor. They rescaled the equations so that 97 % of the representable numbers were used, flushed subnormals to zero, and replaced mixed precision with compensated summation in the time integration. They report speedups over Float64 of up to 3.8×, and 3.6× with compensated integration {txt}. The paper reports speed, not energy {txt}.

**Parametrisations, assimilation and climate.**

- *Parametrisations.* Saffin et al. (2020) found SPEEDY's parametrisations acceptable at about half precision. Their criterion was equivalence of the ensemble's distribution under SPPT {abs}.
- *Distributional test.* Paxton et al. (2022) built a test of rounding error on the Wasserstein distance between distributions, applied to the Lorenz system, shallow water over a ridge and SPEEDY. SPEEDY ran with 12 significant bits throughout "with negligible rounding error", and with 10 bits if minor errors were accepted, "less than 0.1 mm (6 h)⁻¹ for average gridpoint precipitation". Stochastic rounding mitigated rounding error {abs}.
- *A changing climate.* Kimpson et al. (2023) integrated SPEEDY for 100 years under increasing CO₂ at half precision (10 significant bits) with stochastic rounding. They found the reduced-precision solutions "sufficiently accurate". The magnitudes of the biases in the abstract lost their exponents in the record read, and are not quoted here {abs}.
- *Ensemble assimilation.* Hatfield et al. (2018) assimilated synthetic observations with an ensemble Kalman filter into a model with a spectral dynamical core, at 64 bits and at 22 bits. In a perfect-model setting the reduced precision degraded the analysis substantially. Once model error was introduced, by changing the diffusion scheme or by generating observations with a finer model, the difference "almost eliminated" {abs}. The model was SPEEDY with the LETKF {mem}.
- *Variational assimilation.* Hatfield et al. (2020) ran the tangent-linear and adjoint models of incremental 4D-Var in single precision. Their conjugate-gradient minimisation on a two-layer quasi-geostrophic model lost orthogonality among the residuals at reduced precision, which slowed convergence; reorthogonalisation removed the problem {abs}.

**Inexact hardware.** Düben et al. (2014a) took the step from reduced precision to hardware that computes wrongly by design, on the two-scale Lorenz-96 system the design uses {txt}:

- *Hardware.* Floating-point adders and multipliers were pruned and synthesised in a 45 nm library at its slow corner (0.95 V, 125 °C), with savings for the multiplier between about 23 % and 93 % in energy.
- *Short range.* The error of a forecast after one model time unit grew roughly as the cube root of the hardware's relative error.
- *Climate.* The Hellinger distance between the climatological distribution of X and the control's was 1.03 × 10⁻³ when the whole model ran on the combination H1 (adder A4, multiplier M4). It was 5.36 × 10⁻³, 1.10 × 10⁻² and 8.01 × 10⁻³ when the large scales ran on H1 and the small scales on the more aggressive H2, H3 and H4. All are well below the parametrised model's 4.49 × 10⁻² (their Table 3). The mean of X was 3.77 in the control, 3.78 to 3.80 on inexact hardware and 3.90 for the parametrised model {txt}.
- *Savings for the small scales.* The authors conclude that the 75 % of cost spent on the small scales could run on hardware with savings of up to 70 %, 66 % and 26 % (area, power, delay) for the adder and 92 %, 92 % and 19 % for the multiplier {txt}.
- *Savings for H1.* The adder saved 54 % in area, 49 % in power and 16 % in delay; the multiplier 76 %, 75 % and 22 %.
- *Bit flips.* A footnote reports that flipping one significand bit in 20 % of the floating-point operations of the Y tendencies did not seriously degrade the large-scale long-term results.

Düben, McNamara and Palmer (2014) state in their title the thesis that imprecise processing can improve the accuracy of weather and climate prediction {abs: title}. The figures above are from the study on hardware (Düben et al. 2014a), whose authors include all three.

Palmer (2014) reports an emulated stochastic processor on Lorenz-96 with 10 % to 20 % error in the mantissa of the Y variables. Its climatology was "almost indistinguishable" from the exact one and better than the best AR(1) multiplicative stochastic parametrisation {txt}. The claim that 10 % mantissa error could save up to 90 % of power is a personal communication cited there {txt; claim [S]}. Palmer (2014) also proposes probabilistic CMOS as a source of noise for stochastic parametrisation {txt}.

**Table 1.3.** Precision tolerated by each computation and how it was established.

| Computation | Model | Precision tolerated | Reference statistic | Source | Code |
|---|---|---|---|---|---|
| Whole forecast model | IFS | 32-bit floats; operational since cycle 47R2 | Forecast scores against double precision | Váňa et al. 2017; Lang et al. 2021 | {abs} |
| Dynamical core | NICAM | 32-bit, geometry in 64-bit | Baroclinic wave test against double | Nakano et al. 2018 | {abs} |
| Spectral dynamical core, small scales | Idealised spectral core | "A couple of bits" of significand | Ensemble spread | Düben and Palmer 2014 | {abs} |
| Spectral fields by scale | OpenIFS | 16-bit at decadal scales except global means | Climate statistics against double | Chantry et al. 2019 | {abs} |
| Shallow-water model | ShallowWaters.jl | Float16 with mixed precision or compensated summation; BFloat16 only mixed | Error growth against discretisation error; mean and variability | Klöwer et al. 2020, 2022 | {txt} |
| Parametrisations | SPEEDY | ≈ half precision | Distribution of the ensemble under SPPT | Saffin et al. 2020 | {abs} |
| Whole intermediate-complexity model | SPEEDY | 12 significant bits negligible, 10 minor | Wasserstein distance of climatological distributions | Paxton et al. 2022 | {abs} |
| Climate under CO₂ forcing | SPEEDY, 100 years | 10 significant bits with stochastic rounding | Bias of global means and distributions | Kimpson et al. 2023 | {abs} |
| Ensemble Kalman filter | Spectral model (SPEEDY {mem}) | 22 bits when model error is present | Analysis error against 64-bit | Hatfield et al. 2018 | {abs} |
| Tangent-linear and adjoint of 4D-Var | Two-layer QG in ECMWF's OOPS | 32-bit with reorthogonalisation of the conjugate-gradient residuals | Convergence of the minimisation | Hatfield et al. 2020 | {abs} |
| Fast scale of Lorenz-96 | K = 8, J = 32 | Pruned FPUs (H1–H4); 10–20 % mantissa error (emulated) | Hellinger distance of X's distribution; error at one time unit | Düben et al. 2014a; Palmer 2014 | {txt} |
| Ocean models | NEMO 4.0, ROMS 3.6 | Mixed, variable by variable | Emulated reductions against double | Tintó Prims et al. 2019 | {abs} |

*Remark.* The reference statistics differ from study to study: forecast scores, ensemble spread, discretisation error, Hellinger distance, Wasserstein distance, analysis error. No common standard exists. Three conditions recur:

1. tolerance is measured against an uncertainty already present (ensemble spread, model error, discretisation error);
2. the perfect-model setting overstates the cost of imprecision (Hatfield et al. 2018);
3. the stochastic treatment of rounding (stochastic rounding, bit flips) mitigates error where deterministic rounding accumulates it.

Each bears directly on the design's P3 (§1.10).

### 1.5 Machine-Learned Weather and Climate Models as Digital Baselines

**Concepts.** Since 2022 neural networks trained on reanalysis have matched or exceeded the operational physical models on standard scores of medium-range forecasts. For the design they are the "best digital algorithm" (§8): a substrate must beat not the physical model alone but whatever digital method reaches the same skill most cheaply. The models fall into three kinds:

- *emulators of the forecast*, trained to step the atmosphere's state forward: Pangu-Weather, GraphCast, FourCastNet, GenCast;
- *hybrids*, with a differentiable dynamical core and learned physics: NeuralGCM;
- *emulators of a climate model*, run for decades: ACE.

Closer to the design's first kernel are the *learned parametrisations*, which replace one part of a physical model (§1.6).

**Table 1.4.** Costs reported by machine-learned weather and climate models. Training and inference are as their authors state them. Figures in the column "Derivation" are this survey's arithmetic.

| Model | Kind and resolution | Training as reported | Inference as reported | Claimed advantage | Derivation | Code |
|---|---|---|---|---|---|---|
| Pangu-Weather (Bi et al. 2023) | Emulator, 0.25°, four networks (1, 3, 6, 24 h) | Each network 100 epochs, ≈ 16 days on 192 V100 GPUs | 1.4 s on a single GPU | "more than 10,000-times faster than the operational IFS" | ≈ 2.9 × 10⁵ V100-hours for the four networks | {txt} |
| GraphCast (Lam et al. 2023) | Emulator, 0.25°, 6 h steps | ≈ 4 weeks on 32 Cloud TPU v4, bfloat16 activations | 10-day forecast in under 60 s on one TPU v4 | HRES takes ≈ 1 h on 11,664 cores | ≈ 2.2 × 10⁴ TPU-v4-hours | {txt, arXiv} |
| FourCastNet (Pathak et al. 2022) | Emulator, 0.25° | ≈ 16 h on 64 A100 GPUs | 24 h, 100 members in 7 s on one node of four A100s | 45,000–145,000× in speed, 12,000–24,000× in energy | ≈ 1.0 × 10³ A100-hours | {txt} |
| GenCast (Price et al. 2025) | Diffusion ensemble, 0.25°, 12 h steps, > 80 variables | Not read | One 15-day member in ≈ 8 min on one Cloud TPU v5; members in parallel | Skill above ENS on 97.2 % of 1,320 targets | — | {txt} |
| NeuralGCM (Kochkov et al. 2024) | Hybrid; 1.4° among its resolutions, 8–40× coarser than the IFS | Not read (Extended Data Table 1) | 1.4° model: 70,000 simulated days per 24 h on one TPU | "3 to 5 orders of magnitude savings"; X-SHiELD: 19 simulated days per 24 h on 13,824 cores | ≈ 190 simulated years per day on one TPU | {txt} |
| ACE (Watt-Meyer et al. 2023) | Climate emulator of FV3GFS, ≈ 100 km, 200 M parameters | ≈ 63 h on 4 A100s per seed | ≈ 1 s per simulated day on one A100; reference ≈ 77 s per simulated day on 96 AMD EPYC cores | "100x less wall clock time and 100x more energy efficient"; stable for 100 years | ≈ 240 simulated years per day on one A100 | {txt, arXiv} |

**Pangu-Weather in the infrastructure.** The meteorology domain's note on learned forecast models records Pangu-Weather run locally {txt, repository}:

- 256 M parameters;
- about 1.4 s per step on one GPU and about 85 s on eight CPU threads;
- one forecast of twelve steps took 17 minutes.

This is the only measured ML baseline the infrastructure holds.

**The basis of the claims.** None of the energy advantages in Table 1.4 is a measurement:

- *FourCastNet.* Pathak et al. derive the IFS's 271 MJ for a 24-hour, 100-member forecast from 984,000 node-seconds at an assumed 270 W per node. FourCastNet's own figure is 7 s at a 1 kW peak {txt}. The authors name the caveats themselves: TDP is not measured power; FourCastNet has no physics and fewer variables; the IFS runs at 9 km, finer than FourCastNet's 0.25° (they extrapolate FourCastNet to 18 km: 22 node-seconds and 22 kJ); inference had not been optimised {txt}.
- *Pangu-Weather.* Its factor of 10,000 compares 1.4 s on one GPU with the IFS's wall-clock time on a cluster {txt}.
- *GraphCast.* Its comparison is of wall-clock time on one TPU against an hour on 11,664 cores {txt}.
- *ACE.* Its "100x more energy efficient" rests on wall-clock times on different hardware {txt}.

Three omissions recur across these claims:

1. Training is reported but not amortised over the forecasts a model will serve.
2. Every emulator is trained on ERA5, a reanalysis produced by assimilation with a physical model, whose cost is not counted.
3. Every forecast still starts from an analysis made by a physical system. Ben Bouallègue et al. (2024) ran Pangu-Weather from the IFS's own initial conditions in an operational-like comparison, and found it competitive on deterministic scores {abs}.

The machine-learned forecast therefore displaces the model integration and leaves the assimilation in place.

**The limits of emulation for climate.** Kochkov et al. state that NeuralGCM "does not extrapolate to substantially different future climates" {txt}. They add that learning processes with subtle effects on weather timescales, such as cloud feedback, may need other training {txt}. ACE emulates one model in one climate {txt}. For the design, whose comparisons are in a fixed, stationary Lorenz-96 climate, this limit does not bind. For any later climate kernel under forcing, it does.

**Learned parametrisations.** These are the nearest analogue to the design's closure:

- *Speed.* Rasp, Pritchard and Gentine (2018) trained a deep network on a superparameterised model's cloud-resolving output and ran it prognostically in a global model for several years. Their network parametrisation was "around 20 times faster" than the superparameterisation it emulated. Deep networks were more stable online than shallow ones {txt}.
- *Stability.* Yuval and O'Gorman (2020) used a random forest for the same task. It was stable at coarse resolution and respected energy conservation by construction, "to the extent energy is linear in the predicted quantities" {txt}. Brenowitz and Bretherton (2018) validated a neural parametrisation prognostically {abs: title only}.
- *Online learning.* Rasp (2020) proposed coupled online learning on Lorenz-96, nudging the network-driven model towards a high-resolution run, because offline training "frequently" gave instabilities and biases online {abs}. His Lorenz-96 configuration was K = 36, J = 10, h = 1, F = c = b = 10 {txt, scratch copy}.
- *Stochastic closures.* Gagne et al. (2020) trained generative adversarial networks as stochastic parametrisations of Lorenz-96 (K = 8, J = 32, h = 1, b = c = 10, F = 20). Some configurations beat a bespoke baseline at weather and at climate time scales {abs; configuration from the arXiv preprint, txt}.
- *Stochastic closures as Markov chains.* Crommelin and Vanden-Eijnden (2008) built subgrid closures from conditional Markov chains {abs: title}. A closure that samples a discrete chain is the arithmetic of a p-bit.
- *Whole-state emulation.* Chattopadhyay, Hassanzadeh and Subramanian (2020) compared an echo state network, a feed-forward network and an LSTM on a three-tier Lorenz-96 with only X observed. The reservoir substantially outperformed the others at short range {abs}.

*Remark.* For the design the learned baselines matter twice. A neural closure on a GPU is the digital competitor of a substrate closure. A digitally simulated reservoir is the competitor of a physical one, and Pathak et al. (2018) and Chattopadhyay et al. (2020) show reservoirs to be strong predictors of Lorenz-96 at short range.

### 1.6 Climate Kernels as Tasks for Non-Digital Substrates

**Concepts.** A kernel is a candidate for a substrate when four conditions hold:

1. its arithmetic is one a substrate performs natively: dense linear maps, the integration of a small dynamical system, or sampling from a law;
2. its tolerance is loose enough to admit analogue error, by the measures of §1.4;
3. its share of the whole is large enough for a saving to matter (§1.2);
4. its inputs and outputs are few enough for conversion at the boundary not to dominate.

The design's kernels K1 to K6 (§5) are taken in turn below, with two more that the literature puts forward: radiation and the noise of stochastic parametrisation. Counts of operations marked "this survey's count" are arithmetic from the equations, not published figures.

**K1, the closure of a fast scale.** Three tasks hide under one name, and the literature treats them differently.

*(a) Closure in the narrow sense: a map from X to the forcing B̂.*
- Wilks's deterministic closure is a cubic in X_k. Düben et al. (2014a) report its coefficients for K = 8, J = 32, F = 20 as a₁ = −0.00235, a₂ = −0.0136, a₃ = 1.3, a₄ = 0.341 {txt}.
- Its cost is three multiply-adds per slow variable per evaluation by Horner's rule; Wilks's AR(1) residual adds one Gaussian draw and one multiply-add (this survey's count).
- A network closure costs about P multiply-adds for P weights.

*(b) The integration of the fast scale itself on inexact hardware.* This is Düben et al.'s (2014a) and Palmer's (2014) experiment.
- With J = 32 it is about 75 % of the run {txt}.
- Its right-hand side costs about six to ten floating-point operations per fast variable per evaluation, some 1.5 × 10³ to 2.6 × 10³ for K·J = 256 (this survey's count).
- It tolerates 10 % to 20 % error in the mantissa with a climatology closer to the truth's than any closure's {txt}.

*(c) A stochastic closure's noise.* Its draws are few: K per step.

Task (b) is the one the literature found both expensive and tolerant. The design's §3.2 does not list it among its closures (§1.10).

**K2, ensemble data assimilation.**
- *Arithmetic.* The stochastic EnKF (Evensen 1994; Houtekamer and Mitchell 1998) and the LETKF (Hunt, Kostelich and Szunyogh 2007) both form products of the ensemble's anomaly matrices. The stochastic EnKF draws perturbed observations, m Gaussian variates per member per cycle {mem}. The LETKF solves at each grid point an eigenproblem of order k, the ensemble's size, from the local observations {mem}.
- *Cost.* On Lorenz-96 with 40 variables and 20 members the update is small against the ensemble's forecasts (this survey's count). The forecasts, not the update, dominate unless the observations are many.
- *Tolerance.* 22 bits suffice once model error is present (Hatfield et al. 2018) {abs}.
- *Substrates.* Crossbars for the products, analogue or thermodynamic linear algebra for the small solve, p-bits for the perturbations.
- *Literature.* Houtekamer and Zhang (2016) review localisation and inflation, the parts most sensitive to error {abs}. No study of an analogue EnKF update in a geophysical setting was found among the sources read.

**K3, a dynamical core's step at reduced precision.**
- *Arithmetic.* Stencil arithmetic on a grid: memory-bound and local.
- *Tolerance.* Well mapped (§1.4).
- *Digital baseline.* Strong: Float16 with compensated summation, 3.6× faster than Float64 on A64FX (Klöwer et al. 2022) {txt}. COSMO spent about 74 % of its time in such stencils on GPUs (Fuhrer et al. 2018) {txt}.
- *Substrates.* An analogue computer solving the same equations must meet the tolerance Klöwer et al. met: error growth below the discretisation error, and a mean and variability unchanged.

**K4, spectral transforms.**
- *Arithmetic.* The transform between grid and spherical harmonics is a fast Fourier transform along each latitude and a Legendre transform. For each zonal wavenumber m, the Legendre transform is a dense matrix of latitudes by remaining degrees, applied to many fields at once {mem}. The direct Legendre transform's cost grows as the cube of the truncation, which is why Wedi, Hamrud and Mozdzynski (2013) introduced a fast one {abs}.
- *Cost.* The transform was about 15 % of the IFS at 18 km (Müller et al. 2019) {txt}.
- *Low precision.* Hatfield et al. (2019) moved the Legendre transforms onto the half-precision tensor cores of deep-learning hardware {abs: title}; their accuracy figures were not read this session.
- *The one non-digital test.* ESCAPE tested an optical processor (Optalysys) on the FFT and spherical harmonics transforms: the only non-digital substrate among the sources read that was tried on a weather kernel {txt}.
  - Its spatial light modulators had 8-bit pixels, but greyscale operation ran only at 120 Hz; binary operation ran at 2.4 kHz and 4K cameras at 100 Hz {txt}.
  - Its energy was "much lower" than the CPU's, but its runtime was longer, because NWP's precision required the slow greyscale modulators {txt}.
- *Substrates.* Diffractive optics for the Fourier part, crossbars or meshes for the Legendre matrices.

**K5, emulation of the whole slow dynamics.**
- *Short range.* Pathak et al. (2018) forecast large spatiotemporally chaotic systems with parallel reservoirs. Chattopadhyay, Hassanzadeh and Subramanian (2020) found an echo state network best at short range on a three-tier Lorenz-96 {abs}.
- *A global model.* Arcomano et al. (2020) built a global atmospheric reservoir model at low resolution. It beat climatology and persistence for three days in the midlatitudes but not in the tropics, and did best against a physical model of the same resolution on the variables its parametrisations affect most {abs}.
- *Substrates.* Every reservoir family, judged against the digital reservoir and the delay polynomial (design §3.2, H4).

**K6, at the sensor.** Zhou and Chai (2020) review near-sensor and in-sensor computing {abs: title}. In weather and climate, observations are thinned and quality-controlled before assimilation, and their error is usually larger than any rounding (§1.4). The tolerance is set by the observation error, and a kernel here is judged by what it saves in conversion and transmission, not in arithmetic. None of the sources read measured such a kernel for a geophysical observation.

**Radiation, a kernel the design does not list.** Radiation is the parametrisation most often called the most expensive (§1.2). Its emulation has a long record with stated tolerances:

- Chevallier et al. (1998) emulated longwave radiation with a neural network {abs: title}.
- Krasnopolsky, Fox-Rabinovitz and Chalikov (2005) emulated CAM's longwave radiation 50–80 times faster. Parallel 10-year climate runs were "almost identical" {abs}.
- Ukkonen et al. (2020) replaced the gas optics of RTE+RRTMGP with networks 1–6 times faster, depending on platform; clear-sky fluxes came 3.5 (longwave) and 1.8 (shortwave) times faster. Errors in heating rates were "typically below 0.1 K day⁻¹" and in top-of-atmosphere forcing below 0.5 W m⁻² {abs}.
- Ukkonen (2022) emulated a whole shortwave scheme by a bidirectional recurrent network. It was 4 times faster on CPUs, with flux errors below 1 % and heating-rate RMSE of 0.16 K day⁻¹ in offline tests {abs}.

These are dense multiply-accumulate workloads with many weights, the regime of the design's H2, and their tolerances are stated in physical units.

**The noise of stochastic parametrisation.**
- *Practice.* Operational ensembles perturb tendencies stochastically. Leutbecher et al. (2017) describe ECMWF's schemes, name "the overall computational efficiency of representing model uncertainty" as a direction of future work, and report improved reliability and lower ensemble-mean error {abs}. Berner et al. (2017) review the practice {abs}.
- *Hardware.* Palmer (2014, 2019) argues that the noise could come from the hardware itself {txt for 2014; mem for 2019}.
- *Cost.* In Lorenz-96 the AR(1) draws are K per step against some 10³ operations of the fast scale, so the share a noise source could save is small unless the closure's own arithmetic is removed (this survey's count).
- *ECMWF's patterns.* These evolve in spectral space and are transformed to the grid {mem}, so their cost lies in the transform as much as in the draws.

**Table 1.5.** Climate kernels, their arithmetic, their tolerance and the substrates they suit.

| Kernel | Arithmetic | Tolerance and its evidence | Share or speed evidence | Plausible substrates | Design |
|---|---|---|---|---|---|
| Closure X ↦ B̂ (cubic, AR(1)) | 3 multiply-adds per X per evaluation; 1 draw per X per step | Compared with model error; stochastic closures improve climate (Wilks 2005; Arnold et al. 2013) {abs/mem} | Small; cost dominated by conversion for any substrate | None superior expected (H1) | K1(a) |
| Network closure | ≈ P multiply-adds | Online stability is the binding test (Rasp 2020) {abs} | Grows with P | Crossbars, phase-change arrays (H2) | K1(a) |
| Fast-scale integration on inexact hardware | ≈ 6–10 operations per fast variable per evaluation | 10–20 % mantissa error, Hellinger below a closure's (Düben et al. 2014a; Palmer 2014) {txt} | ≈ 75 % of a J = 32 run {txt} | Inexact digital, analogue integrators, oscillator networks | Not in §5 |
| Stochastic noise | Gaussian or AR(1) draws | Distributional; the stochastic treatment mitigates error (§1.4) | Small in L96 | p-bits, stochastic junctions (H3) | K1(c) |
| EnKF and LETKF update | Matrix products; eigenproblem of ensemble order per point; perturbations | 22 bits with model error (Hatfield et al. 2018) {abs} | Small against the ensemble's forecasts | Crossbars, analogue linear algebra, p-bits | K2 |
| Dynamical core step | Stencils, memory-bound | Float16 with mitigation (Klöwer et al. 2020, 2022) {txt} | ≈ 74 % of COSMO's time in stencils {txt} | Analogue computers against a strong 16-bit digital baseline | K3 |
| Spectral transform | FFT and dense Legendre matrices | Half precision on tensor cores (Hatfield et al. 2019) {abs: title} | ≈ 15 % of IFS at 18 km {txt} | Optics (Fourier), crossbars and meshes (Legendre) | K4 |
| Whole-model emulation | Reservoir update and linear readout | Short-range skill; climate fidelity unproven | — | Every reservoir (H4) | K5 |
| Radiation emulation | Dense networks or recurrent networks over columns | 0.1 K day⁻¹ heating rates, 0.5 W m⁻² forcing (Ukkonen et al. 2020) {abs} | "Most time consuming" physics (Krasnopolsky et al. 2005) {abs} | Crossbars, optical matrix multipliers | Not in §5 |
| At the sensor | Filtering, detection, compression | Observation error | Conversion and transmission, not arithmetic | Pre-conversion optics, analogue filters | K6 |

### 1.7 Test Beds of Increasing Complexity

**Concepts.** The precision and emulation studies of §1.4 to §1.6 share a ladder of test beds:

1. systems of a few dozen variables, whose truth can be integrated exactly and whose statistics can be estimated to any precision;
2. quasi-geostrophic and shallow-water models, which carry geophysical waves and turbulence;
3. dynamical cores tested on idealised forcings;
4. intermediate-complexity general circulation models with simplified physics;
5. benchmarks on reanalysis.

A substrate's verdict is credible at a rung only if its digital baselines have been measured on that rung. Its verdict carries upwards only as far as the arithmetic and the tolerance of the kernel carry.

**Lorenz-96.** Lorenz (1996, reprinted 2006) introduced the one-level system and the two-level system with fast variables. Lorenz and Emanuel (1998) used the one-level system, 40 variables at F = 8, to study adaptive observation {mem}; this is the climate domain's default for its one-level model (K = 40, F = 8; §1.8). The two-level configurations in use differ:

**Table 1.6.** Configurations of the two-level Lorenz-96 system in the literature and in the infrastructure.

| Source | K | J | h | b | c | F | Use | Code |
|---|---|---|---|---|---|---|---|---|
| Lorenz 1996 | 36 | 10 | 1 | 10 | 10 | 10 | Predictability | {mem} |
| Rasp 2020 | 36 | 10 | 1 | 10 | 10 | 10 | Online learning of a network closure | {txt} |
| Wilks 2005; Arnold et al. 2013 | 8 | 32 | 1 | 10 | 10 and 4 (Arnold) | 20 (Wilks) | Stochastic closures | {txt for Arnold's K, J and c; F from Düben et al. 2014a} |
| Düben et al. 2014a | 8 | 32 | 1 | 10 | 10 | 20 | Inexact hardware | {txt} |
| Gagne et al. 2020 | 8 | 32 | 1 | 10 | 10 | 20 | GAN closures | {txt, arXiv} |
| Chattopadhyay et al. 2020 | three tiers | — | 1 | 10 | 10 | 20 | Machine-learned emulation | {txt, partial} |
| Climate domain (`SubgridClosureParams`) | 8 | 10 | 1 | 10 | 10 | 20 | Closures in `predictability` | {txt, repository} |

The climate domain's default for closures mixes the two traditions: K and F from Wilks, J from Lorenz. Its share of fast-scale cost and its difficulty of closure therefore match neither the precision studies nor the closure studies. Arnold et al. (2013) note that c = 10 "has a large timescale separation so can be considered 'easy' to parametrise", and add c = 4 as the harder case {txt}.

**Quasi-geostrophic and shallow-water models.**
- Evensen (1994) introduced the ensemble Kalman filter on a nonlinear quasi-geostrophic model {abs: title}. Hatfield et al. (2020) tested single-precision 4D-Var on a two-layer quasi-geostrophic model {abs}.
- Williamson et al. (1992) set the standard test cases for shallow water on the sphere {abs: title}. Klöwer et al. (2020, 2022) did their 16-bit work in a shallow-water model {txt}.
- In the infrastructure, physis's `continuum` holds a two-layer quasi-geostrophic model in pyqg's conventions, an equivalent barotropic model on a β-plane with a nudging observer, and one-dimensional shallow water by finite volumes. The meteorology domain holds barotropic vorticity and shallow water on the sphere by the spectral transform, in JavaScript only {txt, repository}.

**Dynamical cores.** Held and Suarez (1994) proposed an idealised forcing for comparing dynamical cores by their climates {abs: title}. Jablonowski and Williamson (2006) proposed a deterministic baroclinic wave {abs: title}, the test on which Nakano et al. (2018) judged single precision in NICAM {abs}. The infrastructure holds neither.

**Intermediate complexity.** SPEEDY (Molteni 2003) is a spectral primitive-equation model with simplified parametrisations {abs: title}. It is the rung on which reduced precision was tested for parametrisations (Saffin et al. 2020), for assimilation (Hatfield et al. 2018 {mem for the model}) and for a changing climate (Kimpson et al. 2023; Paxton et al. 2022) {abs}. The infrastructure does not hold it.

**Benchmarks.**
- WeatherBench (Rasp et al. 2020) fixed data from ERA5 and metrics for data-driven forecasts at 3–5 days {abs}. WeatherBench 2 (Rasp et al. 2024) extended it to 1–14 days, with an open evaluation framework and headline scores from operational practice {abs}.
- ClimateBench (Watson-Parris et al. 2022) set a benchmark for emulating a full Earth system model's response to forcing {abs}.

None of the three reports the energy or the cost of the methods it ranks, among the abstracts read.

### 1.8 Insufficiency in the Infrastructure

The design calls a number of the infrastructure's pieces existing interfaces. These pieces were read this session, and what they lack is listed here, part by part. Every statement below is {txt, repository}.

**The climate domain's `predictability` (ADR 0195, draft).**

1. *A private interface.* The Lorenz-96 integrator is not public. `lorenz96_rhs`, `lorenz96_tangent_rhs` and `lorenz96_rk4_step` sit in `namespace detail`. The design (§3.1) cites them as the module's interface; a closure cannot be coupled to them without a public interface for the system's two scales.
2. *One fixed closure.* The closure is a single function, `fit_renormalized_subgrid_parameterization`. It fits a cubic U(X) by least squares, extrapolates linearly beyond 1.5 times the training span, and fits an AR(1) residual whose φ is clamped to [0, 0.995], with one φ and one σ shared by all k. It integrates the macro model by RK4 with the noise held over a step, and scores three models (none, deterministic, stochastic) by CRPS, RMSE, the spread–skill ratio, the anomaly correlation and an error-growth horizon. There is no type of closure (the design's §3.2 system with state s, input X and output B̂) that another closure could satisfy. The comparison cannot take a network, a delay polynomial or a substrate without rewriting the function.
3. *No long-run statistics, stability or cost.* No Wasserstein or Hellinger distance between the closed model's climate and the truth's is computed, nor autocorrelation, spatial covariance or spectra. The design's §3.4 requires all of these, and §1.4 shows they are the field's own tests. No share of runs staying bounded is reported, and no operation, time or energy is counted.
4. *A configuration matching neither tradition.* The default for closures (K = 8, J = 10, F = 20) matches neither the precision studies nor the stochastic-closure studies (Table 1.6). The one-level default (K = 40, F = 8) is Lorenz and Emanuel's.
5. *No per-sector view of the fast scale.* The fast variables form one ring of K·J, as in Lorenz's equations, and the code does not expose each sector of J fast variables. Running the fast scale of one sector on a substrate, as in Düben et al. (2014a), needs that view.

**Distances between laws.**
- tyche's `multivariate/dissimilarity.hpp` holds a Hellinger distance between abundance vectors. Applied to binned histograms, it gives Düben et al.'s (2014a) measure.
- tyche holds no Wasserstein-1 distance between two empirical samples. The design's §3.6 asked whether it did.
- kinesis's `transitions` uses a Wasserstein distance W₂ on quantile functions as a chart for histograms, not as a test between laws.

**Assimilation.** No ensemble Kalman filter or LETKF exists in the foundations, the domains or the API. tyche's `spatial/conditioning.hpp` conditions a Gaussian field on observations one at a time. That is the arithmetic of a serial EnKF update, but without an ensemble, localisation or inflation. physis's equivalent barotropic model carries a nudging observer. K2 therefore lacks its digital reference, which belongs in tyche (inference) or kinesis (inference on dynamical systems) before any substrate can be judged on it.

**Spectral transforms.** physis's spherical spectral transform is a JavaScript stand-in (`physis/js/spectral.js`), as is the meteorology domain's spectral dynamics. calx holds an FFT (radix 2 and Bluestein) and Schmidt's associated Legendre functions in extended range. A C++ spherical harmonic transform can be composed from them but is not written, so K4 has no digital reference in C++.

**Reduced precision.** calx declares precision for each computation and never silently reduces it (CLAUDE.md §3.5), but it holds no half-precision or bfloat16 type, no stochastic rounding and no emulator of reduced precision of the kind of rpe (Dawson and Düben 2017). The design's §8 makes half precision the baseline every substrate must beat. That baseline cannot be computed on the CPU without such an emulator, and on the GPU it needs code outside the C++ core.

**Physics to emulate.** The meteorology domain holds no radiation, convection or microphysics scheme in C++. Its `radiation_budget` and `moist` modules are planned. The radiation kernel of §1.6 has no reference scheme.

**Test beds.** The infrastructure holds the following:
- Lorenz-96 (draft);
- a two-layer quasi-geostrophic model and an equivalent barotropic model (physis, C++);
- one-dimensional shallow water (physis, C++) and spherical shallow water (meteorology, JavaScript);
- Pangu-Weather run locally (the meteorology domain's note).

It holds no Held–Suarez or Jablonowski–Williamson configuration, no SPEEDY, and no reader of WeatherBench's data. The rung between Lorenz-96 and a machine-learned forecast is missing.

**Accounts.** The physical-computing domain's eleven-stage account books idle power, cooling and the facility per verified result (its theory note, §1.7 and §1.8). CPMIP's JPSY books a facility's energy per core hour. The two are the same kind of quantity at different boundaries, and no mapping between them is written. The physical-computing domain's `thermohaline` family also duplicates the climate domain's overturning in two boxes, which that domain's theory note lists as open (its §6.6).

### 1.9 Insufficiency in the Field

1. **The energy of climate computation is rarely measured.**
   - CPMIP's JPSY apportions a facility's energy by core hours. Its measured counterpart, AJPSY, was proposed in 2017 and is not defined operationally in the sources read (Balaji et al. 2017).
   - Acosta et al. (2024) obtained enough to compute carbon from only 8 of 49 CMIP6 institutions. Their Equation 2 may count cooling twice.
   - Measurements of a run's energy exist for single models and kernels (Fuhrer et al. 2018; Müller et al. 2019) at boundaries that differ from each other.
2. **The advantages claimed for machine-learned models are not measurements of energy.** Their ratios compare different hardware, resolutions and numbers of variables, and they rest on wall-clock time or nominal power. They omit training amortised per forecast and the assimilation and reanalysis on which every such model depends (§1.5). A like-for-like comparison at matched skill and measured energy was not found among the sources read.
3. **Precision has been tested on the lower rungs, and no common standard of tolerance exists.**
   - Tolerance below single precision is established on Lorenz-96, shallow water and SPEEDY. Operational models have reached single precision; half precision in a full operational model is shown only for parts (Legendre transforms, scale-selective fields).
   - Each study chooses its own reference statistic (Table 1.3), so tolerances are not comparable across studies.
   - Only one study (Kimpson et al. 2023) tests a changing climate rather than a stationary one.
4. **Inexact hardware stops at synthesis.** Düben et al.'s (2014a) savings are estimates from synthesis in a 45 nm library at one corner. The 90 % saving for 10 % mantissa error is a personal communication (Palmer 2014). No fabricated inexact chip run inside a climate model was found among the sources read. Nor was a study of the error such a chip shows as it ages or changes temperature, the subject of the design's §9.
5. **Non-digital substrates have barely touched weather and climate.** Among the sources read, only ESCAPE's optical processor was tried on a weather kernel. It ran slower than the CPU at the precision weather prediction needed (Müller et al. 2019). Reservoir forecasts of the atmosphere (Pathak et al. 2018; Arcomano et al. 2020) ran on digital computers.
6. **Online stability is the binding failure, and it has not been studied under analogue noise.** Learned closures fail online more often than offline (Rasp 2020; Rasp, Pritchard and Gentine 2018; Yuval and O'Gorman 2020). Whether a closure's analogue noise, drift or quantisation destabilises it online has not been studied, though a few works suggest noise can help (Palmer 2014; Düben et al. 2014a's footnote on bit flips).
7. **Costs are reported without their shares of the whole.** No source gives one decomposition of an operational system's cost across assimilation, ensemble, model, output and archive. A substrate's attainable saving in climate computation (Amdahl's bound) therefore cannot be stated from the literature.

### 1.10 Consequences for the Design

1. **§3.1, the configuration (correction).** The default for closures (K = 8, J = 10, F = 20) matches no study the design compares itself with. The platform should run Wilks's configuration (K = 8, J = 32, h = 1, b = c = 10, F = 20) as the reference of milestone K1, so that its results can be compared with Wilks (2005), Arnold et al. (2013), Düben et al. (2014a) and Gagne et al. (2020). It should add c = 4 as the harder case, after Arnold et al. (2013), and keep J = 10 only as a variant.
2. **§3.1 and §3.6, the interface (correction).** The integrator's functions are in `namespace detail`, and the closure is one function. Before Phase 1, the climate domain (or kinesis's `closures`, as §3.6 places it) needs:
   - a public right-hand side for the two scales, with each sector's fast variables addressable;
   - a closure type satisfying §3.2's (s, X, B̂) form;
   - the existing cubic and AR(1) recast as instances of that type.

   The design's Gate A, item 7, has the climate domain's code used through its interface and changes proposed to its owner (ADR 0195's session); these are such proposals.
3. **§3.2, the closures (addition).** Add the *fast scale computed on the substrate* to the table of closures:
   - The fast system's own dynamics run on an inexact or analogue substrate, as Düben et al. (2014a) and Palmer (2014) ran them on pruned and stochastic processors.
   - In their runs this task was about 75 % of the cost. It tolerated 10–20 % error in the mantissa, with a climatology closer to the truth's than any parametrisation's (Hellinger 1.03 × 10⁻³ against 4.49 × 10⁻²).
   - It is the task the literature found expensive and tolerant at once, and the most favourable to a substrate. The closures of §3.2 replace a cheap computation, which H1 already expects no substrate to beat.
4. **§3.4 and §3.6, the measures (confirmation, with one addition).** Wasserstein-1 between marginals and the Hellinger distance of binned laws are the measures the field uses (Paxton et al. 2022; Düben et al. 2014a). tyche holds Hellinger and lacks Wasserstein-1 between empirical samples, which should be written there. Add the error at one model time unit as a function of the substrate's relative error: Düben et al. found it growing roughly as its cube root. That is the empirical counterpart of P1's constant.
5. **§3.5, P3, matched accuracy (correction).** The field defines tolerance relatively, as indistinguishability from an error the model already carries (§1.4). The tolerance τ should therefore be declared relative to a floor measured on the same run length:
   - the distance between two independent truth runs (sampling), or between the truth and the best digital closure (model error);
   - never as a bare number.

   A perfect-model setting overstates the cost of imprecision (Hatfield et al. 2018). The platform should report verdicts both with the truth as reference and with a truth perturbed by model error.
6. **§4.1, the cost of a simulated time unit (correction).** Report the CPMIP analogues explicitly:
   - simulated time units per wall-clock day (SYPD's analogue);
   - device-seconds per simulated time unit (CHSY's);
   - measured joules per simulated time unit (AJPSY's, not JPSY's).

   State the boundary of every energy: package (RAPL), board (nvidia-smi) or wall plug. Apply PUE in §6.2 only to energy measured inside the facility, never to an apportionment that already includes cooling (§1.3's caveat on Acosta et al.'s Equation 2).
7. **§8, the reduced-precision baseline (confirmation, with two additions).**
   - Half precision is the right baseline. On a CPU it needs an emulator of reduced precision with stochastic rounding in calx, which does not exist (§1.8).
   - The strongest digital competitor of an analogue fast scale is *inexact digital*: pruned or stochastic arithmetic as Düben et al. (2014a) synthesised it. It should be a graded baseline (C), estimated by the architecture-level method §8 already names.
   - Klöwer et al.'s (2022) 3.6–3.8× in Float16 on A64FX is speed, not energy, and should not be booked as energy.
8. **§8, the best algorithm (confirmation, with conditions).** Pangu-Weather, GraphCast and NeuralGCM may serve as the "best algorithm" only for a forecast, not for a closure of Lorenz-96. Their published energy ratios must not be used (§1.5). The platform should:
   - measure their inference on the machine at hand (§7.2), as the meteorology note already did for Pangu-Weather's speed;
   - amortise their training over a declared number of forecasts;
   - book the assimilation that supplies their initial state.

   For the closure, the best digital algorithms are the polynomial, a network (Gagne et al. 2020; Rasp 2020) and a digital reservoir (Chattopadhyay et al. 2020), as §3.2 has them.
9. **§5, the kernels (corrections).**
   - *K2* has no digital reference in the infrastructure. An EnKF and an LETKF, with localisation and inflation, must be written in tyche or kinesis before any substrate is judged on them, and Hatfield et al.'s (2018) 22-bit result gives the tolerance to reproduce.
   - *K4* cites Bauer et al. (2015) on cost, but the measured share is Müller et al.'s (2019): about 15 % at 18 km. ESCAPE's optical test, slower at the precision needed, is the precedent the platform must beat. A C++ spherical harmonic transform from calx's FFT and Legendre functions is a prerequisite.
   - Add *radiation emulation* as a kernel (K7). Its tolerances are stated in physical units (0.1 K day⁻¹, 0.5 W m⁻², Ukkonen et al. 2020), and its networks are large enough to test H2 at a realistic P. It needs a reference radiation scheme the infrastructure lacks.
10. **§13, the hypotheses.**
    - *H1* is supported by the arithmetic: three multiply-adds per slow variable against at least two conversions.
    - *H2* is better tested on radiation emulators than on a Lorenz-96 network, whose P is small.
    - *H3* should be preceded by measuring the noise's share of the stochastic closure's cost. In Lorenz-96 it is K draws per step against some 10³ operations of the fast scale, so a p-bit can win at the core and still save almost nothing of a simulated time unit (Amdahl).
    - *H4* stands, with Chattopadhyay et al. (2020) showing a digital reservoir to be a strong short-range competitor that a physical one must match under its noise.
11. **§7.3 and §15, the references (correction).** Add the following to the design's references: Müller et al. 2019, Váňa et al. 2017, Lang et al. 2021, Hatfield et al. 2020, Paxton et al. 2022, Kimpson et al. 2023, Saffin et al. 2020, Klöwer et al. 2022, Palmer 2014, Ukkonen et al. 2020 and Pathak et al. 2022. They hold measured figures this part relies on, and none is in the design's list (§15), which already holds Düben et al. 2014a, Fuhrer et al. 2018, Hatfield et al. 2018 and Klöwer et al. 2020.

### References for Part 1

Records marked [V] were resolved against Crossref (DOIs) or the arXiv API (preprints) on 2026-12-12. "Read" says how far the text was read this session.

- Acosta, M. C., Palomas, S., Paronuzzi Ticco, S. V., Utrera, G., Biercamp, J., Bretonnière, P.-A. et al. 2024. The computational and energy cost of simulation and storage for climate science: lessons from CMIP6. *Geosci. Model Dev.* 17(8), 3081–3098. doi:10.5194/gmd-17-3081-2024 [V] (read in full)
- Arcomano, T., Szunyogh, I., Pathak, J., Wikner, A., Hunt, B. R. and Ott, E. 2020. A machine learning-based global atmospheric forecast model. *Geophys. Res. Lett.* 47(9), e2020GL087776. doi:10.1029/2020GL087776 [V] (abstract)
- Arnold, H. M., Moroz, I. M. and Palmer, T. N. 2013. Stochastic parametrizations and model uncertainty in the Lorenz '96 system. *Phil. Trans. R. Soc. A* 371(1991), 20110479. doi:10.1098/rsta.2011.0479 [V] (section 3 of a manuscript copy)
- Balaji, V., Maisonnave, E., Zadeh, N., Lawrence, B. N., Biercamp, J., Fladrich, U. et al. 2017. CPMIP: measurements of real computational performance of Earth system models in CMIP6. *Geosci. Model Dev.* 10(1), 19–34. doi:10.5194/gmd-10-19-2017 [V] (read in full)
- Bauer, P., Dueben, P. D., Hoefler, T., Quintino, T., Schulthess, T. C. and Wedi, N. P. 2021. The digital revolution of Earth-system science. *Nat. Comput. Sci.* 1(2), 104–113. doi:10.1038/s43588-021-00023-0 [V] (record only)
- Bauer, P., Quintino, T., Wedi, N., Bonanni, A., Chrust, M., Deconinck, W. et al. 2020. *The ECMWF Scalability Programme: Progress and Plans.* ECMWF Technical Memorandum. doi:10.21957/gdit22ulm [S] (as cited by Pathak et al. 2022)
- Bauer, P., Stevens, B. and Hazeleger, W. 2021. A digital twin of Earth for the green transition. *Nat. Clim. Change* 11(2), 80–83. doi:10.1038/s41558-021-00986-y [V] (record only)
- Bauer, P., Thorpe, A. and Brunet, G. 2015. The quiet revolution of numerical weather prediction. *Nature* 525(7567), 47–55. doi:10.1038/nature14956 [V] (record only)
- Bekas, C. and Curioni, A. 2010. A new energy aware performance metric. *Comput. Sci. Res. Dev.* 25, 187–195. [S] (as cited by Balaji et al. 2017)
- Ben Bouallègue, Z., Clare, M. C. A., Magnusson, L., Gascón, E., Maier-Gerber, M., Janoušek, M. et al. 2024. The rise of data-driven weather forecasting: a first statistical assessment of machine learning–based weather forecasts in an operational-like context. *Bull. Am. Meteorol. Soc.* 105(6), E864–E883. doi:10.1175/BAMS-D-23-0162.1 [V] (abstract)
- Berner, J., Achatz, U., Batté, L., Bengtsson, L., de la Cámara, A., Christensen, H. M. et al. 2017. Stochastic parameterization: toward a new view of weather and climate models. *Bull. Am. Meteorol. Soc.* 98(3), 565–588. doi:10.1175/BAMS-D-15-00268.1 [V] (abstract)
- Bi, K., Xie, L., Zhang, H., Chen, X., Gu, X. and Tian, Q. 2023. Accurate medium-range global weather forecasting with 3D neural networks. *Nature* 619(7970), 533–538. doi:10.1038/s41586-023-06185-3 [V] (read in full, Europe PMC)
- Brenowitz, N. D. and Bretherton, C. S. 2018. Prognostic validation of a neural network unified physics parameterization. *Geophys. Res. Lett.* 45(12), 6289–6298. doi:10.1029/2018GL078510 [V] (record only)
- Chantry, M., Thornes, T., Palmer, T. and Düben, P. 2019. Scale-selective precision for weather and climate forecasting. *Mon. Weather Rev.* 147(2), 645–655. doi:10.1175/MWR-D-18-0308.1 [V] (abstract)
- Chattopadhyay, A., Hassanzadeh, P. and Subramanian, D. 2020. Data-driven predictions of a multiscale Lorenz 96 chaotic system using machine-learning methods: reservoir computing, artificial neural network, and long short-term memory network. *Nonlinear Process. Geophys.* 27(3), 373–389. doi:10.5194/npg-27-373-2020 [V] (abstract; configuration from a copy)
- Chevallier, F., Chéruy, F., Scott, N. A. and Chédin, A. 1998. A neural network approach for a fast and accurate computation of a longwave radiative budget. *J. Appl. Meteorol.* 37(11), 1385–1397. doi:10.1175/1520-0450(1998)037<1385:ANNAFA>2.0.CO;2 [V] (record only)
- Crommelin, D. and Vanden-Eijnden, E. 2008. Subgrid-scale parameterization with conditional Markov chains. *J. Atmos. Sci.* 65(8), 2661–2675. doi:10.1175/2008JAS2566.1 [V] (record only)
- Dawson, A. and Düben, P. D. 2017. rpe v5: an emulator for reduced floating-point precision in large numerical simulations. *Geosci. Model Dev.* 10(6), 2221–2230. doi:10.5194/gmd-10-2221-2017 [V] (record only)
- Donahue, A. S., Caldwell, P. M., Bertagna, L., Beydoun, H., Bogenschutz, P. A., Bradley, A. M. et al. 2024. To exascale and beyond—the Simple Cloud-Resolving E3SM Atmosphere Model (SCREAM), a performance portable global atmosphere model for cloud-resolving scales. *J. Adv. Model. Earth Syst.* 16(7), e2024MS004314. doi:10.1029/2024MS004314 [V] (abstract)
- Düben, P. D., Joven, J., Lingamneni, A., McNamara, H., De Micheli, G., Palem, K. V. et al. 2014a. On the use of inexact, pruned hardware in atmospheric modelling. *Phil. Trans. R. Soc. A* 372(2018), 20130276. doi:10.1098/rsta.2013.0276 [V] (read in full, Europe PMC)
- Düben, P. D., McNamara, H. and Palmer, T. N. 2014. The use of imprecise processing to improve accuracy in weather & climate prediction. *J. Comput. Phys.* 271, 2–18. doi:10.1016/j.jcp.2013.10.042 [V] (record only)
- Düben, P. D. and Palmer, T. N. 2014. Benchmark tests for numerical weather forecasts on inexact hardware. *Mon. Weather Rev.* 142(10), 3809–3829. doi:10.1175/MWR-D-14-00110.1 [V] (abstract)
- Evensen, G. 1994. Sequential data assimilation with a nonlinear quasi-geostrophic model using Monte Carlo methods to forecast error statistics. *J. Geophys. Res. Oceans* 99(C5), 10143–10162. doi:10.1029/94JC00572 [V] (record only)
- Fourestey, G., Cumming, B., Gilly, L. and Schulthess, T. C. 2014. First experiences with validating and using the Cray power management database tool. arXiv:1408.2657 [S] (as cited by Fuhrer et al. 2018)
- Fuhrer, O., Chadha, T., Hoefler, T., Kwasniewski, G., Lapillonne, X., Leutwyler, D. et al. 2018. Near-global climate simulation at 1 km resolution: establishing a performance baseline on 4888 GPUs with COSMO 5.0. *Geosci. Model Dev.* 11(4), 1665–1681. doi:10.5194/gmd-11-1665-2018 [V] (read in full)
- Gagne, D. J., Christensen, H. M., Subramanian, A. C. and Monahan, A. H. 2020. Machine learning for stochastic parameterization: generative adversarial networks in the Lorenz '96 model. *J. Adv. Model. Earth Syst.* 12(3), e2019MS001896. doi:10.1029/2019MS001896 [V] (abstract; configuration from the arXiv preprint)
- Hatfield, S., Chantry, M., Düben, P. and Palmer, T. 2019. Accelerating high-resolution weather models with deep-learning hardware. In *Proceedings of the Platform for Advanced Scientific Computing Conference (PASC '19)*, 1–11. doi:10.1145/3324989.3325711 [V] (record only)
- Hatfield, S., Düben, P., Chantry, M., Kondo, K., Miyoshi, T. and Palmer, T. 2018. Choosing the optimal numerical precision for data assimilation in the presence of model error. *J. Adv. Model. Earth Syst.* 10(9), 2177–2191. doi:10.1029/2018MS001341 [V] (abstract)
- Hatfield, S., McRae, A., Palmer, T. and Düben, P. 2020. Single-precision in the tangent-linear and adjoint models of incremental 4D-Var. *Mon. Weather Rev.* 148(4), 1541–1552. doi:10.1175/MWR-D-19-0291.1 [V] (abstract)
- Held, I. M. and Suarez, M. J. 1994. A proposal for the intercomparison of the dynamical cores of atmospheric general circulation models. *Bull. Am. Meteorol. Soc.* 75(10), 1825–1830. doi:10.1175/1520-0477(1994)075<1825:APFTIO>2.0.CO;2 [V] (record only)
- Hogan, R. J. and Bozzo, A. 2018. A flexible and efficient radiation scheme for the ECMWF model. *J. Adv. Model. Earth Syst.* 10(8), 1990–2008. doi:10.1029/2018MS001364 [V] (abstract)
- Hohenegger, C., Korn, P., Linardakis, L., Redler, R., Schnur, R., Adamidis, P. et al. 2023. ICON-Sapphire: simulating the components of the Earth system and their interactions at kilometer and subkilometer scales. *Geosci. Model Dev.* 16(2), 779–811. doi:10.5194/gmd-16-779-2023 [V] (abstract)
- Houtekamer, P. L. and Mitchell, H. L. 1998. Data assimilation using an ensemble Kalman filter technique. *Mon. Weather Rev.* 126(3), 796–811. doi:10.1175/1520-0493(1998)126<0796:DAUAEK>2.0.CO;2 [V] (record only)
- Houtekamer, P. L. and Zhang, F. 2016. Review of the ensemble Kalman filter for atmospheric data assimilation. *Mon. Weather Rev.* 144(12), 4489–4532. doi:10.1175/MWR-D-15-0440.1 [V] (abstract)
- Hunt, B. R., Kostelich, E. J. and Szunyogh, I. 2007. Efficient data assimilation for spatiotemporal chaos: a local ensemble transform Kalman filter. *Physica D* 230(1–2), 112–126. doi:10.1016/j.physd.2006.11.008 [V] (record only)
- Jablonowski, C. and Williamson, D. L. 2006. A baroclinic instability test case for atmospheric model dynamical cores. *Q. J. R. Meteorol. Soc.* 132(621C), 2943–2975. doi:10.1256/qj.06.12 [V] (record only)
- Kimpson, T., Paxton, E. A., Chantry, M. and Palmer, T. 2023. Climate-change modelling at reduced floating-point precision with stochastic rounding. *Q. J. R. Meteorol. Soc.* 149(752), 843–855. doi:10.1002/qj.4435 [V] (abstract)
- Klöwer, M., Düben, P. D. and Palmer, T. N. 2020. Number formats, error mitigation, and scope for 16-bit arithmetics in weather and climate modeling analyzed with a shallow water model. *J. Adv. Model. Earth Syst.* 12(10), e2020MS002246. doi:10.1029/2020MS002246 [V] (read in full, Europe PMC)
- Klöwer, M., Hatfield, S., Croci, M., Düben, P. D. and Palmer, T. N. 2022. Fluid simulations accelerated with 16 bits: approaching 4x speedup on A64FX by squeezing ShallowWaters.jl into Float16. *J. Adv. Model. Earth Syst.* 14(2), e2021MS002684. doi:10.1029/2021MS002684 [V] (abstract and introduction, Europe PMC)
- Kochkov, D., Yuval, J., Langmore, I., Norgaard, P., Smith, J., Mooers, G. et al. 2024. Neural general circulation models for weather and climate. *Nature* 632(8027), 1060–1066. doi:10.1038/s41586-024-07744-y [V] (read in part, Europe PMC)
- Krasnopolsky, V. M., Fox-Rabinovitz, M. S. and Chalikov, D. V. 2005. New approach to calculation of atmospheric model physics: accurate and fast neural network emulation of longwave radiation in a climate model. *Mon. Weather Rev.* 133(5), 1370–1383. doi:10.1175/MWR2923.1 [V] (abstract)
- Lam, R., Sanchez-Gonzalez, A., Willson, M., Wirnsberger, P., Fortunato, M., Alet, F. et al. 2023. Learning skillful medium-range global weather forecasting. *Science* 382(6677), 1416–1421. doi:10.1126/science.adi2336 [V] (read in its arXiv version, arXiv:2212.12794 [V])
- Lang, S. T. K., Dawson, A., Diamantakis, M., Dueben, P., Hatfield, S., Leutbecher, M. et al. 2021. More accuracy with less precision. *Q. J. R. Meteorol. Soc.* 147(741), 4358–4370. doi:10.1002/qj.4181 [V] (abstract)
- Lawrence, B. N., Rezny, M., Budich, R., Bauer, P., Behrens, J., Carter, M. et al. 2018. Crossing the chasm: how to develop weather and climate models for next generation computers? *Geosci. Model Dev.* 11(5), 1799–1821. doi:10.5194/gmd-11-1799-2018 [V] (abstract)
- Leutbecher, M., Lock, S.-J., Ollinaho, P., Lang, S. T. K., Balsamo, G., Bechtold, P. et al. 2017. Stochastic representations of model uncertainties at ECMWF: state of the art and future vision. *Q. J. R. Meteorol. Soc.* 143(707), 2315–2339. doi:10.1002/qj.3094 [V] (abstract)
- Lorenz, E. N. 2006. Predictability – a problem partly solved. In *Predictability of Weather and Climate*, ed. T. Palmer and R. Hagedorn, 40–58. Cambridge University Press (first presented in 1996). doi:10.1017/CBO9780511617652.004 [V] (record only)
- Lorenz, E. N. and Emanuel, K. A. 1998. Optimal sites for supplementary weather observations: simulation with a small model. *J. Atmos. Sci.* 55(3), 399–414. doi:10.1175/1520-0469(1998)055<0399:OSFSWO>2.0.CO;2 [V] (record only)
- Molteni, F. 2003. Atmospheric simulations using a GCM with simplified physical parametrizations. I: model climatology and variability in multi-decadal experiments. *Clim. Dyn.* 20(2), 175–191. doi:10.1007/s00382-002-0268-2 [V] (record only)
- Müller, A., Deconinck, W., Kühnlein, C., Mengaldo, G., Lange, M., Wedi, N. et al. 2019. The ESCAPE project: Energy-efficient Scalable Algorithms for Weather Prediction at Exascale. *Geosci. Model Dev.* 12(10), 4425–4441. doi:10.5194/gmd-12-4425-2019 [V] (read in full)
- Nakano, M., Yashiro, H., Kodama, C. and Tomita, H. 2018. Single precision in the dynamical core of a nonhydrostatic global atmospheric model: evaluation using a baroclinic wave test case. *Mon. Weather Rev.* 146(2), 409–416. doi:10.1175/MWR-D-17-0257.1 [V] (abstract)
- Palmer, T. N. 2014. More reliable forecasts with less precise computations: a fast-track route to cloud-resolved weather and climate simulators? *Phil. Trans. R. Soc. A* 372(2018), 20130391. doi:10.1098/rsta.2013.0391 [V] (read in full, Europe PMC)
- Palmer, T. 2015. Modelling: build imprecise supercomputers. *Nature* 526(7571), 32–33. doi:10.1038/526032a [V] (record only)
- Palmer, T. N. 2019. Stochastic weather and climate models. *Nat. Rev. Phys.* 1(7), 463–471. doi:10.1038/s42254-019-0062-2 [V] (record only)
- Pathak, J., Hunt, B., Girvan, M., Lu, Z. and Ott, E. 2018. Model-free prediction of large spatiotemporally chaotic systems from data: a reservoir computing approach. *Phys. Rev. Lett.* 120(2), 024102. doi:10.1103/PhysRevLett.120.024102 [V] (record only)
- Pathak, J., Subramanian, S., Harrington, P., Raja, S., Chattopadhyay, A., Mardani, M. et al. 2022. FourCastNet: a global data-driven high-resolution weather model using adaptive Fourier neural operators. arXiv:2202.11214 [V] (read in full)
- Paxton, E. A., Chantry, M., Klöwer, M., Saffin, L. and Palmer, T. 2022. Climate modeling in low precision: effects of both deterministic and stochastic rounding. *J. Clim.* 35(4), 1215–1229. doi:10.1175/JCLI-D-21-0343.1 [V] (abstract)
- Price, I., Sanchez-Gonzalez, A., Alet, F., Andersson, T. R., El-Kadi, A., Masters, D. et al. 2025. Probabilistic weather forecasting with machine learning. *Nature* 637(8044), 84–90. doi:10.1038/s41586-024-08252-9 [V] (read in part, Europe PMC)
- Rasp, S. 2020. Coupled online learning as a way to tackle instabilities and biases in neural network parameterizations: general algorithms and Lorenz 96 case study (v1.0). *Geosci. Model Dev.* 13(5), 2185–2196. doi:10.5194/gmd-13-2185-2020 [V] (abstract; configuration from a copy)
- Rasp, S., Dueben, P. D., Scher, S., Weyn, J. A., Mouatadid, S. and Thuerey, N. 2020. WeatherBench: a benchmark data set for data-driven weather forecasting. *J. Adv. Model. Earth Syst.* 12(11), e2020MS002203. doi:10.1029/2020MS002203 [V] (abstract)
- Rasp, S., Hoyer, S., Merose, A., Langmore, I., Battaglia, P., Russell, T. et al. 2024. WeatherBench 2: a benchmark for the next generation of data-driven global weather models. *J. Adv. Model. Earth Syst.* 16(6), e2023MS004019. doi:10.1029/2023MS004019 [V] (abstract)
- Rasp, S., Pritchard, M. S. and Gentine, P. 2018. Deep learning to represent subgrid processes in climate models. *Proc. Natl Acad. Sci. USA* 115(39), 9684–9689. doi:10.1073/pnas.1810286115 [V] (read in part, Europe PMC)
- Saffin, L., Hatfield, S., Düben, P. and Palmer, T. 2020. Reduced-precision parametrization: lessons from an intermediate-complexity atmospheric model. *Q. J. R. Meteorol. Soc.* 146(729), 1590–1607. doi:10.1002/qj.3754 [V] (abstract)
- Schär, C., Fuhrer, O., Arteaga, A., Ban, N., Charpilloz, C., Di Girolamo, S. et al. 2020. Kilometer-scale climate models: prospects and challenges. *Bull. Am. Meteorol. Soc.* 101(5), E567–E587. doi:10.1175/BAMS-D-18-0167.1 [V] (abstract)
- Schulthess, T. C., Bauer, P., Wedi, N., Fuhrer, O., Hoefler, T. and Schär, C. 2019. Reflecting on the goal and baseline for exascale computing: a roadmap based on weather and climate simulations. *Comput. Sci. Eng.* 21(1), 30–41. doi:10.1109/MCSE.2018.2888788 [V] (record only)
- Thornes, T., Düben, P. and Palmer, T. 2017. On the use of scale-dependent precision in Earth system modelling. *Q. J. R. Meteorol. Soc.* 143(703), 897–908. doi:10.1002/qj.2974 [V] (abstract)
- Tintó Prims, O., Acosta, M. C., Moore, A. M., Castrillo, M., Serradell, K., Cortés, A. et al. 2019. How to use mixed precision in ocean models: exploring a potential reduction of numerical precision in NEMO 4.0 and ROMS 3.6. *Geosci. Model Dev.* 12(7), 3135–3148. doi:10.5194/gmd-12-3135-2019 [V] (abstract)
- Ukkonen, P. 2022. Exploring pathways to more accurate machine learning emulation of atmospheric radiative transfer. *J. Adv. Model. Earth Syst.* 14(4), e2021MS002875. doi:10.1029/2021MS002875 [V] (abstract)
- Ukkonen, P., Pincus, R., Hogan, R. J., Pagh Nielsen, K. and Kaas, E. 2020. Accelerating radiation computations for dynamical models with targeted machine learning and code optimization. *J. Adv. Model. Earth Syst.* 12(12), e2020MS002226. doi:10.1029/2020MS002226 [V] (abstract)
- Váňa, F., Düben, P., Lang, S., Palmer, T., Leutbecher, M., Salmond, D. et al. 2017. Single precision in weather forecasting models: an evaluation with the IFS. *Mon. Weather Rev.* 145(2), 495–502. doi:10.1175/MWR-D-16-0228.1 [V] (abstract)
- Watson-Parris, D., Rao, Y., Olivié, D., Seland, Ø., Nowack, P., Camps-Valls, G. et al. 2022. ClimateBench v1.0: a benchmark for data-driven climate projections. *J. Adv. Model. Earth Syst.* 14(10), e2021MS002954. doi:10.1029/2021MS002954 [V] (abstract)
- Watt-Meyer, O., Dresdner, G., McGibbon, J., Clark, S. K., Henn, B., Duncan, J. et al. 2023. ACE: a fast, skillful learned global atmospheric model for climate prediction. arXiv:2310.02074 [V] (read in full)
- Wedi, N. P., Hamrud, M. and Mozdzynski, G. 2013. A fast spherical harmonics transform for global NWP and climate models. *Mon. Weather Rev.* 141(10), 3450–3461. doi:10.1175/MWR-D-13-00016.1 [V] (abstract)
- Wedi, N. P., Polichtchouk, I., Dueben, P., Anantharaj, V. G., Bauer, P., Boussetta, S. et al. 2020. A baseline for global weather and climate simulations at 1 km resolution. *J. Adv. Model. Earth Syst.* 12(11), e2020MS002192. doi:10.1029/2020MS002192 [V] (abstract)
- Wilks, D. S. 2005. Effects of stochastic parametrizations in the Lorenz '96 system. *Q. J. R. Meteorol. Soc.* 131(606), 389–407. doi:10.1256/qj.04.03 [V] (record only)
- Williamson, D. L., Drake, J. B., Hack, J. J., Jakob, R. and Swarztrauber, P. N. 1992. A standard test set for numerical approximations to the shallow water equations in spherical geometry. *J. Comput. Phys.* 102(1), 211–224. doi:10.1016/S0021-9991(05)80016-6 [V] (record only)
- Yuval, J. and O'Gorman, P. A. 2020. Stable machine-learning parameterization of subgrid processes for climate modeling at a range of resolutions. *Nat. Commun.* 11, 3295. doi:10.1038/s41467-020-17142-3 [V] (read in part, Europe PMC)
- Zhou, F. and Chai, Y. 2020. Near-sensor and in-sensor computing. *Nat. Electron.* 3(11), 664–671. doi:10.1038/s41928-020-00501-9 [V] (record only)

## Part 2. Measured Energy and Accuracy of Emerging Computing Hardware

### 2.1 Method, Markers and Scope

**The question.** The platform books the energy of one verified result in eleven stages (encoding, core, readout, memory and I/O, drive, control, cooling, consumables, idle, verification, embodied), each figure an interval with a grade: A measured by the infrastructure, B read from a published measurement, C declared or estimated (design §7.1). Almost every figure in the domain's profiles is of grade C (`domains/physical-computing/profiles/`; design §2). This part reads the published measurements of the hardware nearest deployment, so that figures of grade B can replace declared ones, each with the conditions under which it was measured, the parts of the chip it includes, and the non-idealities that the platform's simulators must carry (design §9).

**Scope.** Compute-in-memory on resistive (RRAM) and phase-change memory (PCM), with SRAM compute-in-memory as a comparison (§2.3–§2.5); integrated photonic meshes and accelerators (§2.6); analogue electronic computers and oscillator Ising machines (§2.7); spintronic devices (§2.8); physical reservoirs in hardware (§2.9); data converters (§2.10); digital baselines and architecture-level estimators (§2.11); and the methodology of measurement (§2.12). The figures are collected in §2.13 and the non-idealities in §2.14; §2.15 pairs them with the profiles' declared figures, §2.16 states what the field has not measured, and §2.17 draws the consequences for the design. Neuromorphic spiking machines are surveyed in the repository's survey *Neuromorphic machines, their simulation and their energy* (2026-12-06), whose Part 3 also tabulates Horowitz's and the TPUv4i's primitive energies; this part refers to it and does not repeat it.

**Markers.** Every reference in the list carries one marker:

- **[V]** verified this session against a primary record: the Crossref API (queried with a generic user agent, `doi-check/1.0`), the DOI resolver, a publisher's page, arXiv or Europe PMC;
- **[S]** known only from a secondary source, which is named;
- **[M]** from memory, unverified.

After each factual claim a code states how it was obtained: **{txt}** read in the full text this session (the published version, its PMC copy, or an arXiv version, which is then named); **{abs}** only the abstract or title; **{mem}** from memory. A [V] attests the bibliographic record, not every figure attributed to it. A figure is to be relied upon only with {txt}; {abs} figures are the authors' headline claims, without their conditions; {mem} figures are to be checked before they enter a profile. Figures read from a plot are said to be so, with the reading's resolution. Where a published version could not be read and its arXiv version was, the arXiv version is named, since figures sometimes change between them. Derived quantities (an energy per multiply–accumulate from a TOPS/W, a quotient of the source's figures) are marked {derived} after the code of the figures they come from.

**Units.** One multiply–accumulate (MAC) is counted as two operations, as the sources below do unless stated otherwise; an efficiency of $\eta$ TOPS/W is an energy of $2/\eta$ pJ per MAC. Precision is written as input/weight/output bits where the source gives them.

### 2.2 The Boundary of a Figure of Efficiency

A published efficiency is a quotient whose numerator and denominator are each bounded by a choice the authors make. Five choices recur in every source below, and a figure enters a profile only with all five stated.

1. **What counts as an operation.** A MAC is two operations in every chip paper read here; some photonic papers count a MAC as one operation or count optical "operations" that include fixed, unprogrammable transformations (§2.6). Bit-normalised figures ("1b-TOPS/W") divide by the product of input and weight bits (Jia et al. 2020, abstract) {abs}.
2. **Peak or sustained.** A peak figure is measured on a matrix–vector multiplication (MVM) at full utilisation of the array; a sustained figure on a network, with its idle tiles, data movement and digital operations. Ambrogio et al. (2023) give both for one chip: 20.0 TOPS/W for the analogue tile, 12.4 TOPS/W chip-sustained, 6.94 TOPS/W for a projected system (§2.4) {txt}. NeuRRAM's figures are peak, at 100% array utilisation, without buffering or moving intermediate data (Wan et al. 2022, Methods) {txt}.
3. **Which parts of the chip are inside.** The array alone; the array with its converters; the chip with its digital units; the board with its FPGA, regulators and host. Le Gallo et al. (2023) include the PCM array, ADCs and pulse-width modulators in the MVM energy and exclude the local and global digital processing units (Methods, "Power measurements") {txt}.
4. **Static power.** Whether leakage and standby are added (Le Gallo et al. add the static power of every monitored supply to the dynamic) {txt} or subtracted.
5. **Precision and accuracy.** The bits of input, weight and output, and the accuracy at which the efficiency was attained, measured on the hardware or simulated with the hardware's noise.

These five map onto the account's stages: (1) and (5) define the result; (2) is the account's utilisation and idle stage; (3) decides which of encoding, core, readout, memory and I/O and control a figure covers; (4) is the idle stage. A figure that covers several stages is booked once, against the stages it covers, and the stages it leaves out stay missing (never nought), as the profiles already require (profiles/README.md) {txt}.

### 2.3 Compute-in-Memory on Resistive Memory

**NeuRRAM (Wan et al. 2022).** A chip of 48 compute-in-memory cores, each with a 256 × 256 array of 1T1R RRAM (HfOx switching layer with a TaOx thermal-enhancement layer, TiN electrodes) on a 130 nm CMOS process, the select transistors thick-oxide I/O devices sized for the forming voltage above 4 V (Wan et al. 2022, main text and Methods) {txt}. Each weight is the difference of two cells' conductances on adjacent rows; the output is read by a voltage-mode neuron that integrates charge and converts by binary search, one neuron occupying 1,270 µm² (Extended Data Fig. 11 caption) {txt}. Measured on 256 × 256 MVMs of a random Gaussian matrix split over two cores, 10 million MVMs or 655 billion MACs, with a MAC counted as two operations (Methods; Extended Data Fig. 12 caption) {txt}.

- *Energy by stage of the MVM.* In the arXiv version (Wan et al. 2021, arXiv:2108.07879v1, Extended Data Fig. 10), read from the plots at about ±5% of each value: the input stage costs about 20 fJ per operation for 1-bit and 2-bit inputs, rising to about 54 fJ at 4 bits and about 108 fJ at 6 bits; the output stage costs about 0.06 pJ per conversion at 1 bit, about 1 pJ at 4 bits, about 2 pJ at 5 bits and about 18 pJ at 8 bits {txt, read from plot}. The power of the input stage divides among word-line switching (0.9 V ↔ 2.2 V; about 30–45%), the neurons and digital control at 1.8 V (about 40–50%) and the MVM input pulses at 0.5 V read voltage (about 15–20%), varying with precision (Extended Data Fig. 10c, read from plot) {txt}. The published version states that a large fraction of the energy goes to switching the word lines of the thick-oxide select transistors, each of the 256 contributing about 1.5 fF to a word line and the drivers about 48 fF (Methods) {txt}.
- *Efficiency.* Read from the same plot (Extended Data Fig. 10e of the arXiv version; ±1 TOPS/W): about 46 TOPS/W at 1-bit input and 3-bit output, 42 at 2/4, 22 at 3/5, 14 at 4/6, 9 at 5/7 and 5.5 at 6/8 {txt, read from plot}. At 4-bit input and 6-bit output, 14 TOPS/W is about 0.14 pJ per MAC {derived}. The published version reports the same quantities in its Extended Data Fig. 12 with a two-phase scheme for inputs above 4 bits that raises the efficiency; those values were not read. The paper prefers the energy–delay product to TOPS/W as a figure of merit and claims an EDP 1.6 to 2.3 times lower than earlier RRAM chips (Methods; main text) {txt}.
- *What is outside.* The figures are peak values at full array utilisation and exclude buffering and moving intermediate data; the digital peripheral modules that a product would need ran on an FPGA beside the chip (Methods) {txt}. A noise injection for sampling costs on average 121 fJ per neuron, or 0.95 fJ per weight (Methods) {txt}.
- *Accuracy.* Fully measured on the chip: 99.0% on MNIST, 85.7% on CIFAR-10, 84.7% on Google speech commands, and a 70% reduction of the reconstruction error on a Bayesian image-recovery task, comparable to software models with 4-bit weights (abstract) {txt}. A simulation that modelled only conductance relaxation and ADC resolution overestimated CIFAR-10 accuracy by 2.32 percentage points against measurement, so the omitted non-idealities (IR drops on input wires, drivers and bit lines, programming resolution, capacitive coupling) matter (main text, Fig. 5a) {txt}.
- *Programming and relaxation.* Weights are written by incremental-pulse write–verify; after programming, a few iterations re-read every cell and re-program those that have relaxed outside the acceptance range. After three iterations the standard deviation of the conductance spread is about 2 µS, 29% below its initial value; three iterations are used throughout, and inference begins at least 30 minutes after programming (Methods) {txt}. The spread is Gaussian, "caused primarily by conductance relaxation", and the initial relaxation is faster than the longer-term retention loss (Extended Data Fig. 3 caption) {txt}. No energy of programming is stated in the passages read.
- *Scaling.* The authors project a 34-fold lower energy and a 535-fold lower EDP at 7 nm under stated assumptions (Methods) {txt}: a projection, of grade C for the platform.

**Industrial RRAM macros.** Xue et al. (2021, ISSCC 16.1) report a 22 nm, 4 Mb ReRAM compute-in-memory macro at 8-bit precision with 11.91 to 195.7 TOPS/W (title) {abs}; Hung et al. (2021) report a 4 Mb macro on 22 nm foundry binary RRAM with eight-bit precision (title and first sentence of the abstract) {abs}. Neither full text was read; their conditions (which precision gives which end of the range, whether sparsity is exploited) are not known here, and their figures do not enter §2.13. Yao et al. (2020) built a five-layer memristor CNN on eight 2,048-cell arrays (title) {abs}; its energy figures were not read.

**Consequence.** The profile `memristive.crossbar` declares its converters by Walden's figure of merit and a detector energy of 0.1–24 pJ per column read (grade C). NeuRRAM's measured conversion energy of about 1–2 pJ at 4–5 output bits per neuron (read from plot) lies inside that interval and can replace it as grade B with its conditions: 130 nm, voltage-mode neuron, peak, plot-read.

### 2.4 Compute-in-Memory on Phase-Change Memory

**The drift law.** The conductance of an amorphous or partly amorphous PCM cell drifts as $G(t) = G(t_0)\,(t/t_0)^{-\nu}$, where $G(t_0)$ is the conductance measured at $t_0$ after programming and $\nu$ the drift exponent, which depends on the device, the material and its phase configuration, larger for the amorphous phase (Joshi et al. 2020, main text, after Ielmini et al. 2007) {txt}. In IBM's 90 nm devices of doped Ge₂Sb₂Te₅, $\nu \approx 0.06$ on average (Joshi et al. 2020) {txt}. Because each cell drifts at a slightly different rate, a global rescaling per core (global drift compensation) corrects the mean but leaves a spread that grows with time (Le Gallo et al. 2023, arXiv:2212.02872v1, §IV) {txt}. Projected PCM, in which a non-switching layer shunts the amorphous region, reduces drift by about an order of magnitude (Koelmans et al. 2015, title) {abs}{mem: the reduction factor}.

**Joshi et al. (2020).** A prototype chip of one million PCM devices (512 word lines × 2,048 bit lines) in 90 nm CMOS; the PCM array and its programming were on the chip, and the rest of the network ran in software on conductances read with the chip's 8-bit ADC (Methods) {txt}. The paper reports accuracy, not energy.

- *Programming.* An iterative programming algorithm reaches a standard deviation below 1.2 µS at every one of 11 target levels in 0–25 µS, measured about 25 s after programming, on 10,000 devices per level (Fig. 3) {txt}. It converged on 99.1% of devices programmed to non-zero conductance, without screening for defective devices; the device of opposite sign was RESET with a single pulse of 450 µA and 50 ns (main text) {txt}.
- *Noise.* Conductance noise with a $1/f^{1.21}$ spectrum, its magnitude depending on the target conductance and time, enters the authors' device model (main text) {txt}.
- *Accuracy.* ResNet-32 on CIFAR-10 with 361,722 weights on 723,444 devices: 93.75% after programming against an FP32 baseline of 93.87%, above 92.6% for one day with global drift compensation, above 93.5% for one day with the batch-normalisation recalibration AdaBS, which the PCM model extrapolates to an improvement of 1.8 points after a year (main text, Figs. 4–5) {txt}. ImageNet top-1 of 71.6% is from simulation with the device model, not measurement (abstract and main text) {txt}.

**HERMES (Le Gallo et al. 2023).** Sixty-four cores of 256 × 256 unit cells of PCM (four devices per unit cell) on 14 nm CMOS, with current-controlled-oscillator ADCs on every row, local digital processing units per core and global ones for LSTM operations, and on-chip links (arXiv:2212.02872v1, abstract and §II) {txt}. The core is reported separately by Khaddam-Aljameh et al. (2022) (title) {abs}.

- *Efficiency.* For 8-bit input and output MVMs, 63.1 TOPS at 9.76 TOPS/W and 1.55 TOPS/mm² in the one-phase (low-precision) read mode, and 16.1 TOPS at 2.48 TOPS/W in the four-phase (high-precision) mode (abstract; §VI) {txt}. That is about 0.20 pJ and 0.81 pJ per MAC {derived}.
- *What is inside.* The MVM energy includes the PCM array, the ADCs and the pulse-width modulators, and excludes the digital processing units; static and dynamic power are both measured, on every monitored supply, with Fluke 87V and 185 meters on the 0.85 V ADC and digital supplies, the dynamic power under a stream of MVMs at a 5 µs period averaged over a few seconds, and latency from the RTL (Methods) {txt}.
- *Layers.* One input to a deep layer of ResNet-9 spanning 8 cores, with on-chip aggregation and activation, takes 1.52 µs and 1.51 µJ; one timestep of the captioning LSTM takes 1.43 µs and 5.24 µJ (§VI) {txt}.
- *Accuracy.* ResNet-9 on CIFAR-10: 92.81% with two devices per weight and 92.23% with one, against a software baseline of 93.67%; most of the loss comes from the weight error, and 8-bit quantisation adds 0.2–0.3 points (§V) {txt}. The MVM precision with one device per weight is close to that of a digital engine with 3-bit weights, and with two devices between 3 and 4 bits (§IV) {txt}. On 63 of the 64 cores more than 99% of unit cells can be programmed to a RESET conductance below 5 ADC counts and a SET conductance above 50; the outlier core's yield is 98.4% (§IV) {txt}.

**The analogue-AI chip for speech (Ambrogio et al. 2023).** A 14 nm chip with 34 tiles, each a 512 × 2,048 PCM crossbar, 35 million PCM devices in all, with input landing pads that turn 512 8-bit inputs into pulse durations, analogue peripheral circuits and a 2D mesh for moving durations between tiles; it has no on-chip digital cores or SRAM (main text, Fig. 1) {txt}.

- *Efficiency.* The analogue tile reaches 20.0 TOPS/W; the chip sustains up to 12.40 TOPS/W (chip 4, with the most on-chip weights) on the MLPerf RNNT's encoder; the projected system, adding estimated digital operations, reaches 6.94 TOPS/W, or 6.70 TOPS/W with weight expansion (546.6 samples per second per watt at 3.57 W) (main text, Fig. 6) {txt}. The 1.5 V supply of the tiles' integration and the 0.8 V supply of control and communication dominate; the 1.8 V supply of the PLL and off-chip drivers is negligible. The system figure excludes "some external components used in real systems, such as system buses and voltage regulators" (main text) {txt}. Power came from four Keysight E36312A supplies (Extended Data Fig. 1) {txt}. The authors' "14-fold" advantage is against the best MLPerf submission on energy efficiency for this task (main text) {txt}, a comparison of a projected system with measured submissions.
- *Accuracy.* Keyword spotting, fully end to end on the chip: 86.14% against a software accuracy of 86.75% and the MLPerf iso-accuracy limit of 85.88% (main text) {txt}. RNNT on Librispeech dev-clean across five chips: word error rate 9.475% against the software baseline's 7.452%, 9.258% with weight expansion; after one week of drift without recalibration or reprogramming, 9.894% (Fig. 5) {txt}. Bias weights needed updates "on the scale of days"; tile weights eventually need reprogramming (Methods) {txt}.

**Consequence.** Three PCM chips give the platform a drift law with a measured exponent (ν ≈ 0.06), a measured spread after programming (σ < 1.2 µS on 0–25 µS; σ ≈ 2 µS for RRAM), the ratio of peak to sustained efficiency on one chip (20.0 : 12.4 : 6.94), and an efficiency at 8-bit input and output with its static power (9.76 TOPS/W). None states the energy of programming or of recalibration, which the profiles book as `calibration_energy` (grade C, from Huang 2026); that stage stays of grade C.

### 2.5 SRAM Compute-in-Memory as a Comparison

SRAM compute-in-memory needs no new device and no programming of analogue states; it is the digital neighbour against which resistive arrays are judged. Valavi et al. (2019) report a 65 nm charge-domain accelerator of 64 tiles reaching 866 TOPS/W for binary hidden layers and 1.25 TOPS/W for the analogue-input first layer, 658/0.95 TOPS/W with batch normalisation, with accuracy "equivalent to ideal digital computing" on MNIST, CIFAR-10 and SVHN (abstract) {abs}. Jia et al. (2020) report a 65 nm programmable microprocessor with a 590 kb IMC accelerator at 192 and 400 "1b-TOPS/W" at 1.2 and 0.85 V, scaling with the product of input and weight bits from 1 to 8; CIFAR-10 with a ten-layer CNN at 89.3% and 92.4%, 5.31 and 105.2 µJ per image, for 1-bit and 4-bit quantisation (abstract) {abs}. Chih et al. (2021) report an all-digital SRAM macro in 22 nm at 89 TOPS/W and 16.3 TOPS/mm² (title) {abs}.

*Remark.* The per-image energies of Jia et al. are the most useful of these to the platform, because they are system-level quantities at a stated accuracy: 105.2 µJ for 92.4% on CIFAR-10 at 4 bits {abs}. Le Gallo et al.'s HERMES spends 1.51 µJ on one input to one deep layer of ResNet-9 {txt}; the two cannot be compared until both are carried to a whole network on the same task, which is the platform's principle of matched accuracy (design §4).

### 2.6 Integrated Photonic Meshes and Photonic Accelerators

**Shen et al. (2017).** A programmable nanophotonic processor of 56 Mach–Zehnder interferometers (MZIs) and 213 phase-shifting elements in a silicon-on-insulator platform, each MZI's splitting set by an internal thermo-optic phase shifter (arXiv:1610.02365, "Experiment") {txt}. The phases were set by a custom 240-channel voltage supply with 16-bit resolution per channel; the measured fidelity of the 720 unitary and diagonal cores used was 99.8 ± 0.003% {txt}. Fidelity is limited by the precision of setting a phase, by photodetection noise and by thermal cross-talk between phase shifters, which "effectively reduces the number of bits of resolution for setting phases" {txt}. The nonlinearity was applied electronically, after measuring the output intensities on a photodetector array {txt}. On a vowel-recognition test set the network classified 138 of 180 cases (76.7%), against 165 of 180 (91.7%) in simulation {txt}.

- *Holding power.* "Maintaining the phase modulator settings requires some (small) power of ∼10 mW per modulator on average" (Discussion) {txt}. With 213 phase shifters that is of the order of 2 W held while the mesh computes or waits {derived, if every shifter is held}.
- *The energy claim.* The paper's figure of $P/R \approx mN$ fJ per operation (for $m$ layers of $N \times N$) is an estimate of the optical power needed to reach a saturable absorber's threshold, assuming $p \approx 1$ MW/cm² and a waveguide cross-section of 0.2 × 0.5 µm², set against electronic processors at about 1 pJ per operation "not including the power spent on data movement" {txt}. It counts neither the lasers' wall-plug efficiency, nor the converters, nor the holding power of the phase shifters, nor calibration, and is not a measurement. It is grade C for the platform, and only for the optical stage.

**The thermo-optic phase shifter (Harris et al. 2014).** A doped-heater phase shifter of 61.6 µm in a CMOS process: 24.77 ± 0.43 mW per π, a −3 dB modulation bandwidth of 130.0 ± 5.59 kHz, and an insertion loss of 0.23 ± 0.13 dB over 21 devices on an 8-inch wafer (abstract) {abs}. This is the measured figure behind a mesh's holding power: a mesh of $N(N-1)/2$ MZIs with two shifters each, held on average at half of π, draws of the order of $N(N-1) \times 12$ mW {derived, under the stated assumption about the mean phase}. The kilohertz bandwidth also bounds how fast a thermally tuned mesh can be reprogrammed.

**FICONN (Bandyopadhyay et al. 2024).** A single-chip coherent network of six modes and three layers, with programmable unitary layers (CMXUs), nonlinear optical function units (NOFUs) driven by an on-chip photodiode without an amplifier, and an integrated coherent receiver (arXiv:2208.01623, Results) {txt}.

- *Matrix accuracy.* Over 500 Haar-random 6 × 6 unitaries, the fidelity was 0.900 ± 0.031 with direct programming of the phases and 0.987 ± 0.007 when the programming corrected for hardware errors, losses and thermal cross-talk {txt}. Calibration, then, is worth an order of magnitude in infidelity (0.100 to 0.013) on a mesh of this size.
- *Energy.* A NOFU switches with 75 µA of photocurrent over a carrier lifetime of about 1 ns, which the authors give as 30 fJ per nonlinear operation; an amplifier would have raised it to about 3 pJ {txt}. The authors estimate upper bounds on the on-chip energy of 9.8 pJ per operation with thermal phase shifters, 11.7 pJ per operation in total, a latency of 435 ps and 0.53 TOPS per inference (Discussion, table; details in the Supplementary Information, not read) {txt}. The same table's figures for MEMS phase shifters at 64 to 256 modes (54 down to 14 fJ per operation) are projections {txt}.
- *Accuracy.* Trained in situ on vowel classification: 92.7% on the test set, the same as a digital model {txt}.

**PACE (Hua et al. 2025).** A photonic chip of more than 16,000 components in a commercial 65 nm silicon-photonics process, flip-chip bonded with a 28 nm CMOS electronic chip in a 2.5D package, computing a 64 × 64 matrix by a binary vector with incoherent light, for a recurrent Ising heuristic (main text) {txt}. The weight modulators run at 10 MHz, designed for 8-bit modulation; inputs are binary; outputs pass through transimpedance amplifiers and 8-bit comparators {txt}. Four external continuous-wave lasers near 1,310 nm, each from below 1 mW to about 30 mW, enter through grating couplers of about −1 dB {txt}.

- *Efficiency.* About 8.19 TOPS, at about 4.21 TOPS/W excluding the lasers and 2.38 TOPS/W including them (main text; method in Supplementary Note A, not read) {txt}. The lasers thus take about 44% of the power {derived}.
- *Accuracy and drift.* An average of 7.61 bits of channel accuracy at a 25 MHz data rate without active feedback, after a preliminary calibration; a ±5 °C change of temperature costs about one effective bit (main text, Fig. 3) {txt}.

**Other photonic systems.** Xu et al. (2021) report an optical convolutional accelerator above ten TOPS on a microcomb source and 88% on handwritten digits (abstract) {abs}; Feldmann et al. (2021) a photonic tensor core with phase-change weights and a frequency comb (title) {abs}; Ashtiani et al. (2022) an end-to-end photonic network classifying in under 570 ps, at 93.8% (two classes) and 89.8% (four classes) on handwritten letters (abstract) {abs}; Sludds et al. (2022) an optical energy of 40 aJ per multiply at 98.8% (93%) accuracy, the optical energy only, over 86 km of deployed fibre (abstract) {abs}; Ahmed et al. (2025) a photonic processor for general AI models (title) {abs}, whose figures were not read and are not used. Nahmias et al. (2020) compare photonic and electronic MACs with device models and find photonics advantageous for large vectors (N > 500) and low precision (≤ 4 bits) (abstract) {abs}.

**Consequence.** The profile `photonics.mesh` declares the heaters' holding power as idle power of 0.01–1 W, a calibration of 0.1–10 J every second to every few minutes, and a target error of 0.01–0.05 (grade C). Three measured figures can replace or bound these: the holding power of about 10 mW per shifter (Shen et al. 2017) or 24.77 mW per π (Harris et al. 2014), which for the 6-mode mesh of the simulator gives of the order of 0.1–0.4 W {derived}; a fidelity of 0.987 ± 0.007 after calibration against 0.900 ± 0.031 without it (Bandyopadhyay et al. 2024); and a system efficiency with and without lasers (4.21 and 2.38 TOPS/W; Hua et al. 2025). The profiles' laser wall-plug efficiency of 0.15–0.35 is not measured in any source read here; PACE's ratio of 2.38 to 4.21 is the only measured share of the lasers in a whole system.


### 2.7 Analogue Electronic Computers and Oscillator Ising Machines

**Ahmed et al. (2021).** A probabilistic compute fabric of 560 ring oscillators (ROSCs) coupled by programmable back-to-back inverters on a hexagonal graph, in a 1.0 V, 65 nm low-power CMOS process (accepted manuscript, Section III) {txt}.

- *Power and area.* The 560-oscillator array occupies 0.53 mm². "The average power of the chip was 23 mW or 41 µW per oscillator" (end of Section III) {txt}. The oscillators and couplers take about 15% of the cell's area; the rest is the read block (4-bit phase resolution, deliberately over-designed for testability), the scan flip-flops and the multiplexers that program the weights {txt}.
- *Time and energy per solution.* A solution takes about 200 ns on the chip, against 1–10 s for the commercial solver LocalSolver on a desktop computer (Section IV-C) {txt}. At 23 mW this is about 4.6 nJ per anneal {derived}. It excludes programming the couplings, reading out the phases and the off-chip test equipment, none of which the paper books.
- *Accuracy.* Problems without phase contention were solved at 98–100% accuracy {txt}. For problems with contention, 150 random graphs per size were each run three times. On 6 × 6 graphs the cut was within 95% of LocalSolver's; on 26 × 18 graphs the average was within 82% (Section IV-C) {txt}.
- *Process, voltage and temperature.* Five chips gave "a modest difference due to process variation" {txt}. At −40 °C the noise is lower, the landscape's wells deeper and the average solution worse, though the best solutions were found as often as at 25 °C {txt}. At 90 °C results were "consistently" worse, the coupling too weak against the noise {txt}. Lowering VDD from 1.0 to 0.8 V acts like heating. The authors conclude that coupling strength must be adjusted at every corner of process, voltage and temperature, which their design could not do {txt}.

**Graber and Hofmann (2024).** An oscillator Ising machine (OIM) of 1,440 differential ring oscillators at 100 MHz, with 11,724 coupling elements (2,584 of them freely routable), in a 28 nm process at 0.9 V on a 4.6 mm² die (Results, Methods) {txt}.

- *Timing.* One computation takes 950 ns: 200 ns of coupling, 182 ns of sub-harmonic injection locking, and 568 ns of phase measurement {txt}.
- *Energy.* The energy per problem was between 404 and 466 nJ across the "difficult" benchmark set; the average power was 460.3 mW {txt}. One oscillator with its periphery draws 113.3 µW and one coupling connection about 23 µW; the abstract gives a typical 319 µW per node {txt}.
- *Accuracy.* The computed solutions reach on average at least 94% of the optimum {txt}.
- *Calibration.* The oscillators' free-running frequencies spread from 75.6 to 119.1 MHz within one die. Calibration reduces the standard deviation from 6.7 MHz to 0.33 MHz and improves accuracy by about 0.7 percentage points {txt}. The calibration is lost at every power cycle and is repeated at start-up {txt}. Without calibration of the routing delays the network "is just as effective as a random number generator" {txt}.
- *What is measured.* Shunts were read by a Keysight DAQ970A on the bias, analogue and digital rails {txt}. Excluded from the measurement: the I/O ring and off-chip drivers, the time and energy of writing the configuration, and sending the phases out {txt}. The power during the injection ramp and the phase measurement was approximated by the power under lock {txt}.

This is the most complete measured account of an OIM found here, and it shows how much of the time per solution (60%) and of the area (the DACs alone take 12.8% of the core) lies outside the oscillators {txt}.

**Other coupled-oscillator solvers.** Moy et al. (2022) report a 1,968-node King's-graph array of ring oscillators with five coupling levels and up to 95% accuracy on random problems (abstract, via search) {abs}. Graber and Hofmann's comparison table gives it as 65 nm, 42 mW, 50 ns per computation, 2.1 mm², with the accuracy obtained "with additional digital post-processing" (Table 1) [S: Graber and Hofmann 2024] {txt}. The same table lists Ahmed et al. at 65 nm, 23 mW and 200 ns {txt}. Dutta et al. (2021) report eight coupled VO₂ phase-transition nano-oscillators solving a MaxCut problem with 96% success over 600 annealing cycles; their figure of 1.3 × 10⁷ solutions per second per watt for 100 nodes is from numerical simulation, not measurement (abstract) {abs}, and is therefore grade C. Yamaoka et al. (2016) describe a 20k-spin CMOS-annealing Ising chip (title) {abs}; its figures were not read.

**Analogue computers for differential equations.** Cowan, Melville and Tsividis (2006) describe a VLSI analogue computer used as an accelerator to a digital one, and Guo et al. (2016) a hybrid analogue–digital computer working in continuous time (titles) {abs}. Neither abstract was available through the services used, and no figure from them is adopted. The profile `analogue.lorenz-machine` therefore keeps its declared 45 mW per operational amplifier at grade C.

**Consequence.** The profile `analogue.oscillator-ising` declares an idle power of up to 1.2 × 10⁻⁴ W, from 10 µW per oscillator × 12 (grade C). The measured figures are higher:

| Source | Node | Power per oscillator | Whole chip | Energy per solution |
|---|---|---|---|---|
| Ahmed et al. 2021 | 65 nm | 41 µW (all included) | 23 mW for 560 oscillators | ~4.6 nJ {derived} |
| Graber and Hofmann 2024 | 28 nm | 113.3 µW with periphery, plus ~23 µW per coupling (319 µW typical per node) | 460.3 mW average for 1,440 oscillators | 404–466 nJ |

Both exclude programming and readout transfer. For the 12-oscillator simulator, Ahmed's figure gives about 0.5 mW {derived}; Graber's per-node figure gives about 3.8 mW {derived}. Both give a grade-B interval of the order of [0.5, 4] mW, four to thirty times the declared bound. The calibration of frequencies and delays belongs to the `calibration_energy` stage, unbooked in the profile. Its energy is not reported, but its need is measured: without it, routable OIMs do not compute.

### 2.8 Spintronic Devices: Stochastic Junctions and Torque Oscillators

**Stochastic magnetic tunnel junctions and p-bits.** Borders et al. (2019) built three-terminal p-bits from stochastic magnetic tunnel junctions (sMTJs), "developed by modifying market-ready magnetoresistive random-access memory technology", and factored integers up to 945 with eight correlated p-bits at room temperature (abstract) {abs}. The abstract gives no energy, rate or error. The figures usually quoted from it come from its own estimates for an integrated design, not from the experiment {mem}. They were not read and are not used.

**Singh et al. (2024).** This paper drives digital p-bits in an FPGA with clocks taken from sMTJs and gives the clearest statement of what is measured and what is projected (main text) {txt}.

- *The devices.* The five sMTJs have a 50 nm diameter and a relaxation time of about 1–20 ms, with energy barriers of about 14–17 k_BT (assuming a 1 ns attempt time) {txt}. These are measured device time scales: a p-bit relaxing in 1–20 ms gives about 50 to 1,000 independent samples per second {derived}.
- *The energy comparison.* Its energy comparison is of *digital* p-bits, synthesised in the ASAP7 7 nm predictive kit and simulated in HSPICE {txt}:
  - a 32-bit LFSR at 23 fJ per random bit (against 20 fJ in Borders et al.);
  - an LFSR with the activation lookup table active at about 145 fJ per random bit;
  - a 32-bit Xoshiro generator at about 293 fJ per random bit, the one needed to match the sMTJ's quality.
- *The sMTJ's own energy.* The authors state: "we do not reproduce the energy estimation of the sMTJ-based p-bit but report the estimate in ref. 28 [Borders et al. 2019], which assumes an sMTJ-based p-bit with ≈ nanosecond fluctuations" {txt}. The abstract's "two orders of magnitude less energy" is therefore a comparison of a simulated digital circuit with a projected nanosecond device, not with the millisecond devices measured.

**Faster junctions.** Safranski et al. (2021) give experimental evidence of nanosecond-scale fluctuations in a circular easy-plane MTJ, measured by the autocorrelation of its magnetoresistance (abstract) {abs}. Hayakawa et al. (2021) report relaxation times down to 8 ns at negligible bias current in in-plane superparamagnetic MTJs, "more than 5 orders of magnitude shorter than that of typical stochastic p-MTJs" (abstract) {abs}. Neither abstract gives an energy per random bit.

**Systems.** Aadit et al. (2022) report a sparse Ising machine of p-bits on an FPGA whose flips per second scale linearly with the number of p-bits (abstract) {abs}. It is digital emulation, and its energy was not read. Camsari et al. (2017) define p-bits and invertible logic by modelling, not measurement (abstract) {abs}.

**Consequence for `spintronics.stochastic-junction` and `probabilistic.pbits`.** Their 15 fJ per update (grade C, "Huang 2026 ch. 36, unchecked") has no measured counterpart in any source read. The nearest published figures are:

- simulated digital p-bits at 23–293 fJ per random bit at 7 nm (grade C: simulation, Singh et al. 2024);
- measured device time scales from 8 ns (Hayakawa et al. 2021) to 1–20 ms (Singh et al. 2024).

The profiles should keep the energy at grade C and cite Singh et al.'s 293 fJ as the digital comparison of matched quality. The rate of independent samples, which sets the idle and drive time per result, should be an interval spanning six orders of magnitude until a junction is chosen.

**Spin-torque oscillator reservoirs (Torrejon et al. 2017).** A single vortex spin-torque nano-oscillator was used as a time-multiplexed reservoir for spoken-digit recognition (arXiv:1701.07715v1, main text and Methods) {txt}.

- *The device.* An MTJ of 375 nm diameter with a 6 nm FeB free layer, a resistance close to 40 Ω, a magnetoresistance ratio of about 135% at room temperature, and vortex gyration at 250–400 MHz (Methods) {txt}.
- *Operating point.* It is driven by a DC current of 6–7 mA under fields of 350–470 mT, the input added as a current. The amplitude relaxes in a few hundred nanoseconds; virtual neurons were spaced by 100 ns {txt}.
- *Accuracy.* Recognition reached 99.2% with cochlear filtering (99.8% when experimental traces were averaged sixteen times), against 95.7–99.8% for software and hardware networks on the same task {txt}.
- *Power.* The paper reports no measured power. From the stated current and resistance, the junction dissipates I²R ≈ 1.4–2.0 mW {derived}, which is about 0.14–0.2 nJ per virtual neuron at 100 ns {derived}. This excludes the electromagnet or permanent field, the arbitrary waveform generator, the microwave diode and the oscilloscope, which are the whole of the readout chain. The paper's own comparison table gives a vortex oscillator as 300 nm, 3 pJ per oscillation, 300 MHz and 1 mW {txt}, consistent with the derivation.

Romera et al. (2018) trained four coupled spin-torque oscillators to recognise vowels by tuning their frequencies (abstract) {abs}, and Tsunegi et al. (2019) doubled a vortex STO reservoir's short-term memory capacity by forced synchronisation (abstract) {abs}; neither abstract gives an energy.

**Consequence for `spintronics.oscillator-reservoir`.** Its idle power of [0.1, 2] mW contains the derived 1.4–2.0 mW, which can be booked as a grade-B-derived interval [1.4, 2.0] mW for the junction alone (I²R from Torrejon et al.'s Methods). The external field is the profile's real omission: an electromagnet delivering 0.35–0.47 T draws far more than the junction, and must be booked under drive or control, or a permanent magnet declared.

### 2.9 Physical Reservoir Hardware

The literature on physical reservoirs reports accuracy and speed far more often than energy. Of the systems read, none gives a measured energy per result that includes its input and readout.

| System | Measured performance | Energy or power reported | Source and code |
|---|---|---|---|
| Single nonlinear electronic node with delay (Appeltant et al. 2011) | excellent spoken-digit recognition, by experiment and simulation | none | abstract {abs}; full text searched {txt} |
| Semiconductor laser with delayed feedback (Brunner et al. 2013) | spoken digits and speaker recognition and chaotic prediction (about 10% error) above 1 Gbyte/s | optical injection 15 nW to 15 µW; no wall-plug figure | {txt} |
| Passive silicon photonic reservoir (Vandoorne et al. 2014) | Boolean tasks with memory; 5-bit header recognition to 12.5 Gbit/s | "without power consumption in the reservoir" (the source and detectors not counted) | abstract {abs} |
| Optoelectronic delay reservoir (Larger et al. 2017) | about a million words per second classified | not read | title {abs} |
| 88 dynamic memristors (Du et al. 2017) | handwritten digits at 88.1% | none | {txt} |
| Parallel dynamic memristors (Zhong et al. 2021) | spoken digits at a 0.4% word error rate; Hénon map NRMSE 0.046 | none in abstract | abstract {abs} |
| Fully analogue memristor reservoir (Zhong et al. 2022) | arrhythmia 96.6%, gestures 97.9% | "saves more than 99.9% of power" against a digital system, estimated in a supplementary table, not measured | abstract {abs}; preprint {txt} |
| Self-organised nanowire network (Milano et al. 2021) | pattern recognition, time-series prediction | none in abstract | {abs} |

The one power comparison, Zhong et al.'s, is an estimate (Research Square preprint rs-1592701, which says "the details of power estimation are described in Supplementary Table 1") {txt}. It is grade C under the platform's rule.

**Consequence.** The platform's reservoir profiles (`analogue.reservoir`, `spintronics.oscillator-reservoir`, the photonic and memristive reservoirs) can take accuracies and speeds from these sources, but not energies. Two energies can be derived from stated conditions:

- the STO junction above;
- the PCM and RRAM arrays of §§2.3–2.4, where a readout layer runs on the same arrays.

The rest stay grade C. The absence is itself a result for the design: a claimed energy advantage of a physical reservoir has, in the sources read, never been measured at the wall.

### 2.10 Data Converters and Their Figures of Merit

**Walden's figure.** Walden (1999) surveyed ADCs and proposed the figure of merit that now carries his name {abs}:

$$F_W = \frac{P}{2^{\mathrm{ENOB}} f_s},$$

with ENOB = (SNDR − 1.76)/6.02 and $f_s$ the sampling rate (the Nyquist rate in Murmann's survey) {mem; the survey's columns confirm the use of $f_{snyq}$, txt}. It is an energy per conversion step and suits converters limited by device speed and matching, where energy grows as 2^ENOB.

**Schreier's figure.** It is

$$F_S = \mathrm{SNDR} + 10\log_{10}\frac{f_{snyq}/2}{P}\ \text{dB}.$$

It suits converters limited by thermal noise, where energy grows by 4× per bit {mem}. Murmann (2015) uses both to describe performance trajectories (title) {abs}.

**The survey.** Murmann's ADC Performance Survey collects every ADC presented at ISSCC and the VLSI Circuits Symposium from 1997 to 2026, with supply, area, SNDR at low and high input frequency, power, sampling rate and both figures of merit (repository README and workbook `ADCsurvey_rev20260801.xlsx`, sheets ISSCC and VLSI, 764 designs) {txt}.

- *Terms.* The repository is under the BSD 3-Clause licence (copyright 2022, Boris Murmann), and asks to be cited as "B. Murmann, 'ADC Performance Survey 1997–2026'" {txt}. Its readme warns that authors "use different metrics and interpretations" of power, bandwidth and resolution, so that each point "could be shifted up/down, left/right" {txt}.
- *Use.* It can be read by the data library and its rows cited as grade B.

**What the survey gives for the converters the platform needs.** The statistics below were computed this session from the survey's own columns, using FOMW at high input frequency where given, else at low frequency, and designs with a Nyquist rate of at least 1 MHz {derived}.

| Designs | SNDR band (≈ ENOB) | n | Walden FOM, fJ per step: minimum / 10th percentile / median / 90th percentile | Energy per conversion, pJ: minimum / median / 90th percentile | Schreier FOM, dB: maximum / median |
|---|---|---|---|---|---|
| 2018–2026 | 26–38 dB (4–6 bits) | 23 | 20.4 / 25.8 / 74.6 / 222 | 0.78 / 2.29 / 6.75 | 151.5 / 146.5 |
| 2018–2026 | 38–50 dB (6–8 bits) | 32 | 6.9 / 12 / 30.4 / 181 | 1.06 / 4.81 / 35.6 | 162.4 / 154.4 |
| 2018–2026 | 50–62 dB (8–10 bits) | 30 | 2.05 / 8.66 / 25.9 / 270 | 1.46 / 17.1 / 128 | 174.1 / 160.9 |
| 2018–2026 | 62–74 dB (10–12 bits) | 51 | 1.41 / 2.73 / 9.73 / 134 | 2.24 / 19.5 / 219 | 182.3 / 171.3 |
| all, 1997–2026 | any | 764 | best 0.35 (a 10-bit SAR, 2019) | — | best 189.2 (a noise-shaping SAR, 2025) |

*What is included.* A survey entry is the converter as its authors measured it. As a rule this means the core and its clocking, often without the input driver, the reference buffer and the digital output, and the boundary varies by paper, as the readme warns {txt; the general rule from memory, mem}.

**Consequence for every profile's `adc_fom` and `dac_fom`.** All profiles declare [5, 100] fJ per step and cite "Murmann, ADC Performance Survey 1997–2024" at grade C. The survey itself places a converter of 6–8 bits at a Nyquist rate of 1 MHz or more between 12 fJ (10th percentile) and 181 fJ (90th percentile) per step, median 30 fJ {derived}. Two corrections follow.

1. The profiles' interval should be resolution-dependent: [12, 181] fJ per step at 6–8 bits; [26, 222] at 4–6 bits; [9, 270] at 8–10 bits {derived}.
2. The lower end of 5 fJ is reached only by slow, high-resolution designs, and is optimistic for the photonic mesh's 6-bit converters at gigahertz rates.

With the survey's rows cited, these become grade B. A DAC survey of the same kind was not found.

### 2.11 Digital Baselines and Estimators

**The tables of operation energies.** Horowitz's 45 nm table (ISSCC 2014, Fig. 1.1.9, p. 14, at 0.9 V) and its repetition at 7 nm in the TPUv4i paper (Jouppi et al. 2021, Table 2) were read and tabulated in the sibling survey (*Neuromorphic machines, their simulation and their energy*, Part 3, §3.7) [S: that survey, {txt} there]. They are not repeated here, except for the figures the profiles use:

- 45 nm: FP32 add 0.9 pJ and multiply 3.7 pJ; int8 add 0.03 pJ and multiply 0.2 pJ; a 64-bit SRAM read 10–100 pJ by size; DRAM 1.3–2.6 nJ.
- 7 nm: int8 multiply 0.07 pJ; FP32 multiply 1.31 pJ; and a geometric-mean improvement of logic of only 2.6× from 45 to 7 nm [S].

These are energies of an operation in isolation. They exclude instruction fetch, control, data movement beyond the named access, and static power.

**Jouppi et al. (2017): the first TPU, measured.** The TPU is a 28 nm die at 700 MHz with a 65,536-MAC 8-bit matrix unit, 92 TOPS peak, a 75 W TDP and 28 MiB of on-chip memory (arXiv:1704.04760, Table 2) {txt}.

- *Measured power.* The measured power per die was 28 W idle and 40 W busy. The server, with four TPUs, has an 861 W TDP and measured 290 W idle and 384 W busy {txt}.
- *Achieved throughput.* Application throughput on six production networks was 12.3, 9.7, 3.7, 2.8, 86.0 and 14.1 TOPS (MLP0, MLP1, LSTM0, LSTM1, CNN0, CNN1): 3–93% of peak, mean 21.4 TOPS (Table 3) {txt}.
- *Energy per operation.* At 40 W busy, this is 0.47 pJ per operation for CNN0 and 14 pJ for LSTM1 {derived}. The same chip thus spans a factor of 30 in energy per operation by workload alone. The die's peak figure (92 TOPS at 40 W, 0.43 pJ per operation) {derived} is the only number usually quoted.
- *Energy proportionality.* At 10% load the TPU drew 88% of its full-load power (94% on LSTM1) {txt}. With the host's share, the power was 118 W per die against 40 W incremental (Fig. 10) {txt}.

The idle stage, then, is not a correction but most of the account at low utilisation.

**Estimators.** Their validation errors were read in the sibling survey [S]:

- Accelergy (Wu, Emer and Sze 2019) is within 5% of the total and 8% of the breakdown against post-layout simulation of Eyeriss. Its own abstract says "95% accuracy on Eyeriss" {abs}.
- McPAT (Li et al. 2009) is within 17–26% on average of the published power of four processors [S: lecture deck, via the sibling survey], and up to 40% against measurement in later studies [S].
- CACTI 7's I/O model (Balasubramonian et al. 2017) is validated against SPICE models (abstract) {abs}.
- Timeloop (Parashar et al. 2019) projects performance and energy of a mapping; its abstract states no error against silicon {abs}.

Licences (from the sibling survey [S]): Accelergy is MIT and Timeloop BSD-3; McPAT carries a BSD-style notice but bundles CACTI files under mixed terms. DNN+NeuroSim (Peng et al. 2019) is a benchmarking framework for CIM with device models (title) {abs}; its validation was not read. Stillmaker and Baas (2017) give scaling equations from 180 to 7 nm (title) {abs}, which the sibling survey found to overstate the improvement of real circuits against TPUv4i's table [S].

**Consequence for `digital.fp32-45nm` and `digital.int8-45nm`.**

1. The core energies ([0.9, 3.7] pJ for FP32 and [0.03, 0.2] pJ for int8) are Horowitz's isolated operations and stay grade B for the operation alone. The 7 nm values give the lower ends at a modern node: 0.38–1.31 pJ for FP32 add and multiply, and 0.007–0.07 pJ for int8 [S].
2. The profiles' `idle_power` of [0.05, 0.5] W and `control_power` of [0.01, 0.07] W are not comparable to any accelerator measured. A datacentre accelerator idles at 28 W of a 40 W busy power (Jouppi et al. 2017) {txt}. The digital baseline should carry, beside the isolated-operation figure, a *system* figure: measured joules per result on a declared device, either the TPU's or the platform's own i7-11370H and RTX 3050 Ti (§2.12).
3. The utilisation of a digital baseline is itself an interval: 3–93% of peak on one chip (Jouppi et al. 2017) {txt}.

### 2.12 Measurement Methodology

**RAPL on Intel processors.** Each source read describes a different aspect:

- Khan et al. (2018): RAPL readings "are highly correlated with plug power, promisingly accurate enough, and have negligible performance overhead". There are open issues of driver support, "non-atomicity of register updates, and unpredictable timings" (abstract) {abs}.
- Desrochers, Paradis and Weaver (2016): on Haswell, DRAM RAPL "match[es] overall energy and power trends, usually by a constant power offset". The match is best under heavy DRAM use and worst at idle or when an integrated GPU uses the memory. Most RAPL values are "estimated values, generated on the fly by an on-chip energy model", except on Haswell servers, whose integrated voltage regulators measure (abstract) {abs}.
- Hackenberg et al. (2015) describe that move "from modeling to actual measurement" on Haswell-EP (abstract) {abs}.
- Lipp et al. (2021, PLATYPUS): unprivileged RAPL readings leak keys and instruction streams (abstract) {abs}.
- The Linux kernel's response was to make `/sys/class/powercap/intel-rapl*/energy_uj` readable by root only (CVE-2020-8694; fixed before Linux 5.9.8 and backported to 4.19.157) [S: Ubuntu and Arch security trackers and the kernel patch "powercap: restrict energy meter to root access", via search] {abs}.

For the platform's i7-11370H this confirms design §7.2's note that RAPL needs root. It adds that the package and DRAM domains are model-based estimates on client parts. These are grade B only after a comparison with a wall meter on the same machine; until then they are grade A in provenance (measured by the infrastructure) but of unknown bias.

**NVML and nvidia-smi.** Yang, Adámek and Armour's study is the reference here. It was published at SC24 as *Accurate and Convenient Energy Measurements for GPUs: A Detailed Study of NVIDIA GPU's Built-In Power Sensor* (DOI 10.1109/SC41406.2024.00028, Crossref) {abs}, and is the arXiv preprint *Part-time Power Measurements: nvidia-smi's Lack of Attention* (arXiv:2312.02741v3) {txt}. It tested over 70 GPUs from Fermi onwards against an external power-measurement device {txt}.

- *Error.* "The error in nvidia-smi's power draw is ±5% as opposed to ±5W claimed by NVIDIA" {txt}. NVIDIA's documentation states "+/- 5 watts" for `power.draw`, `power.draw.average` and `power.draw.instant` {txt, quoted there}.
- *Sampling.* On A100 and H100, "only 25% of the runtime is sampled for power consumption" {txt}.
- *Update period.* The power update period was mostly 20 ms on a V100 and 101 ms on an A100 {txt}. On Ampere and newer, `power.draw` returns an average over 1 s {txt}.
- *Missing rail.* Power from the 3.3 V rail "isn't captured, potentially underestimating the GPU's power draw by up to 10W" {txt}.
- *Naive and good practice.* A naive measurement erred by up to 70% across nine workloads. The authors' good practice is to run at least 32 iterations or 5 s, take four trials with randomised delays, and discard the rise time and align the data. It brought the error to about 5%, with a standard deviation of 0.25% {txt}.

Earlier, Burtscher, Zecena and Zong (2014) found on the K20 that the sensor samples "only … once in a while", that kernels "consume energy after they have stopped executing", and that doubling a kernel's runtime more than doubles its measured energy (abstract) {abs}. Arafa et al. (2020) verified NVML-based measurements of PTX instruction energy against a custom hardware meter (abstract) {abs}.

**On-chip sensors against external meters.** Fahad et al. (2019) compared on-chip sensors and models against system-level external power meters as ground truth. The average error of dynamic energy from on-chip sensors was "as high as 73%", with a maximum of 300%, on matrix multiplication and 2D FFT across three Intel CPUs, two Nvidia GPUs and a Xeon Phi. Calibration could not repair it, because the deviations are not systematic. Using such readings for optimisation lost up to 84% of the energy that could have been saved (abstract) {abs}.

**Idle subtraction.** Two practices meet here:

- *Dynamic energy.* Fahad et al.'s "dynamic energy" is the total minus the static (idle) power times the duration {abs}.
- *Incremental and total.* Jouppi et al. report both "incremental" power (the accelerator alone) and "total" power (with the host's share) {txt}.

The platform's eleven stages require the total: the idle stage is booked, not subtracted. A dynamic figure from the literature must therefore be paired with its device's idle power before it enters an account.

**The pitfalls of TOPS/W.** Sze et al. (2020) argue that TOPS/W alone misleads in comparing DNN processors, and set out the further metrics needed: accuracy, throughput on real networks, latency, flexibility and the cost of data movement (abstract) {abs}. The sources read in this part show every pitfall in measured numbers:

- *What counts as an operation.* PCM's chip-level figures count an MVM's MACs at 2 operations, while SRAM CIM's "1b-TOPS/W" counts single-bit operations (§2.5).
- *Peak or sustained.* Ambrogio et al. give tile, chip-sustained and system figures of 20.0, 12.4 and 6.94 TOPS/W for one chip (§2.4).
- *What is inside.* PACE gives 4.21 TOPS/W without lasers and 2.38 with them (§2.6).
- *Utilisation.* The TPU runs at 3–93% of its peak by workload (§2.11).
- *Precision.* NeuRRAM falls from 46 to 5.5 TOPS/W as input and output precision rise from 1/3 to 6/8 bits (§2.3).


### 2.13 Grade-B Figures for Adoption

The table holds every figure read this session from a published *measurement*, with the conditions the platform must carry beside it. A figure derived from read quantities (for example I²R from a stated current and resistance) is marked *derived*. A figure read from a plot is marked *plot*. Estimates, projections and simulations are excluded and are listed after the table. Rows S1–S4 are carried from the sibling survey [S] and are not counted as read here.

| # | Device or chip | Quantity | Value | Precision | Boundary | Conditions | Source and location | Code | Stage |
|---|---|---|---|---|---|---|---|---|---|
| 1 | NeuRRAM, 48 cores of 256×256 1T1R RRAM | MVM efficiency | ≈46 TOPS/W (≈43 fJ per MAC) | 1-bit in, 3-bit out | array, drivers, neurons, on-chip control; no data movement, no FPGA | 130 nm; peak, 100% utilisation; random Gaussian matrix | Wan et al. 2021 arXiv v1, ED Fig. 10e, *plot* | {txt} | core + readout |
| 2 | NeuRRAM | MVM efficiency | ≈14 TOPS/W (≈0.14 pJ per MAC) | 4-bit in, 6-bit out | as row 1 | as row 1 | as row 1, *plot* | {txt} | core + readout |
| 3 | NeuRRAM | MVM efficiency | ≈5.5 TOPS/W | 6-bit in, 8-bit out | as row 1 | as row 1 | as row 1, *plot* | {txt} | core + readout |
| 4 | NeuRRAM | input energy per op | ≈20 fJ (1–2 bit), ≈54 fJ (4 bit), ≈108 fJ (6 bit) | input bits | word-line switching, pulses, control | 0.5 V read, 0.9–2.2 V WL | ED Fig. 10, *plot* | {txt} | encoding |
| 5 | NeuRRAM | output energy per conversion | ≈0.06 pJ (1 bit), ≈1 pJ (4 bit), ≈2 pJ (5 bit), ≈18 pJ (8 bit) | output bits | voltage-mode neuron, binary search | as row 1 | ED Fig. 10, *plot* | {txt} | readout |
| 6 | NeuRRAM | conductance spread after write–verify | σ ≈ 2 µS (29% below initial) | — | three verify iterations | inference ≥30 min after programming | Wan et al. 2022, Methods | {txt} | calibration |
| 7 | NeuRRAM | accuracy, fully on chip | 99.0% MNIST; 85.7% CIFAR-10; 84.7% speech commands | 4-bit weights equivalent | measured end to end | — | Wan et al. 2022, abstract | {txt} | result |
| 8 | NeuRRAM | noise-injection energy | 121 fJ per neuron (0.95 fJ per weight) | — | sampling noise | — | Methods | {txt} | core |
| 9 | 90 nm PCM, 1M devices, doped GST | drift exponent ν | ≈0.06 | — | device | room temperature | Joshi et al. 2020, main text | {txt} | drift |
| 10 | 90 nm PCM | programming spread | σ < 1.2 µS at 11 levels in 0–25 µS | — | iterative program–verify | read ≈25 s after; 10,000 devices per level | Fig. 3 | {txt} | calibration |
| 11 | 90 nm PCM | programming convergence | 99.1% of devices | — | no defect screening | RESET 450 µA, 50 ns | main text | {txt} | calibration |
| 12 | 90 nm PCM | read noise spectrum | 1/f^1.21 | — | device | — | main text | {txt} | noise |
| 13 | 90 nm PCM | accuracy and its decay | 93.75% (FP32 93.87%); >92.6% at 1 day with GDC; >93.5% at 1 day with AdaBS | ResNet-32, CIFAR-10 | weights on chip, rest in software | — | Figs. 4–5 | {txt} | result, drift |
| 14 | HERMES, 64 PCM cores, 14 nm | MVM efficiency | 9.76 TOPS/W (≈0.20 pJ per MAC), 63.1 TOPS | 8-bit in/out, one-phase | PCM array, ADCs, PWMs; static + dynamic; no digital units | 0.85 V; 5 µs MVM period | Le Gallo et al. 2023 arXiv v1, abstract, §VI, Methods | {txt} | core + encoding + readout + idle |
| 15 | HERMES | MVM efficiency | 2.48 TOPS/W (≈0.81 pJ per MAC), 16.1 TOPS | 8-bit, four-phase | as row 14 | as row 14 | as row 14 | {txt} | as row 14 |
| 16 | HERMES | energy and time per layer input | 1.51 µJ, 1.52 µs (ResNet-9, 8 cores); 5.24 µJ, 1.43 µs (LSTM step) | 8-bit | with on-chip aggregation and activation | — | §VI | {txt} | per result |
| 17 | HERMES | accuracy | 92.81% (two devices per weight), 92.23% (one), against 93.67% | ResNet-9, CIFAR-10 | measured | — | §V | {txt} | result |
| 18 | HERMES | cell yield | >99% on 63 of 64 cores; 98.4% on the outlier | — | RESET < 5, SET > 50 ADC counts | — | §IV | {txt} | spread |
| 19 | Analogue-AI chip, 34 PCM tiles, 14 nm | efficiency, tile / chip sustained / system | 20.0 / 12.40 / 6.94 TOPS/W | 8-bit inputs as durations | tile; chip on the RNNT encoder; system with estimated digital ops, without buses or regulators | chip 4 | Ambrogio et al. 2023, Fig. 6 | {txt} | core → all on-chip stages |
| 20 | Analogue-AI chip | system throughput per watt | 546.6 samples s⁻¹ W⁻¹ at 3.57 W | with weight expansion | as row 19, system | — | main text | {txt} | per result |
| 21 | Analogue-AI chip | WER and its drift | 9.475% (SW 7.452%); 9.258% with expansion; 9.894% after one week | RNNT, Librispeech | five chips | no recalibration | Fig. 5 | {txt} | result, drift |
| 22 | Analogue-AI chip | accuracy, end to end | 86.14% (SW 86.75%) | keyword spotting | fully on chip | — | main text | {txt} | result |
| 23 | 56-MZI mesh, 213 shifters | holding power | ≈10 mW per modulator on average | — | thermo-optic | — | Shen et al. 2017, Discussion | {txt} | idle |
| 24 | 56-MZI mesh | fidelity; accuracy | 99.8%; 76.7% (sim. 91.7%) | 16-bit phase DACs | — | vowel task | Shen et al. 2017, Experiment | {txt} | result |
| 25 | Doped-heater phase shifter, 61.6 µm | P_π; bandwidth; loss | 24.77 ± 0.43 mW; 130.0 ± 5.6 kHz; 0.23 ± 0.13 dB | — | device | 21 devices, 8-inch wafer | Harris et al. 2014, abstract | {abs} | idle, control |
| 26 | FICONN, 6 modes | unitary fidelity | 0.900 ± 0.031 direct; 0.987 ± 0.007 calibrated | 500 Haar-random 6×6 | mesh | — | Bandyopadhyay et al. 2024, Results | {txt} | calibration |
| 27 | FICONN | accuracy | 92.7% (digital model the same) | vowel task, in situ | — | — | Results | {txt} | result |
| 28 | PACE, 64×64, 65 nm SiPh + 28 nm CMOS | efficiency | 4.21 TOPS/W without lasers; 2.38 TOPS/W with; ≈8.19 TOPS | binary in, 8-bit weights | photonic and electronic chips; lasers in second figure | 10 MHz weights | Hua et al. 2025, main text | {txt} | core + drive |
| 29 | PACE | channel accuracy; thermal sensitivity | 7.61 bits at 25 MHz; ±5 °C ≈ −1 bit | — | no active feedback, after calibration | — | main text, Fig. 3 | {txt} | drift, calibration |
| 30 | Coupled ring-oscillator Ising, 560 nodes, 65 nm | power | 23 mW; 41 µW per oscillator | — | chip average | 1.0 V, 25 °C | Ahmed et al. 2021, §III | {txt} | core + idle |
| 31 | same | time per anneal; energy | ≈200 ns; ≈4.6 nJ *derived* | — | no programming, no readout transfer | — | §IV-C | {txt} | core |
| 32 | same | solution quality | 98–100% without contention; within 95% (6×6) to 82% (26×18) of LocalSolver | 3 repetitions | — | worse at 90 °C, at 0.8 V | §IV-C, IV-D | {txt} | result |
| 33 | OIM, 1,440 oscillators, 28 nm | energy per problem | 404–466 nJ in 950 ns; 460.3 mW average | 4-bit + sign weights | bias, analogue, digital rails; no I/O ring, configuration or data out | 0.9 V; 100 MHz | Graber and Hofmann 2024, Results, Methods | {txt} | core + readout |
| 34 | same | power per element | 113.3 µW per oscillator with periphery; ≈23 µW per coupling | — | as row 33 | — | Results | {txt} | core |
| 35 | same | frequency spread and calibration | σ 6.7 → 0.33 MHz; +0.7 points accuracy; ≥94% of optimum | — | repeated at every power-up | — | Results | {txt} | calibration |
| 36 | Vortex STO, 375 nm MTJ | junction power | 1.4–2.0 mW *derived* (I²R, 40 Ω, 6–7 mA) | — | junction only; no field source, AWG or diode | 350–470 mT | Torrejon et al. 2017, Methods | {txt} | core |
| 37 | same | accuracy | 99.2% (99.8% with 16 averages) | spoken digits, cochlear | — | 100 ns per virtual neuron | main text | {txt} | result |
| 38 | sMTJ, 50 nm, perpendicular | relaxation time | ≈1–20 ms; barrier ≈14–17 k_BT | — | device | room temperature | Singh et al. 2024, main text | {txt} | core (rate) |
| 39 | in-plane sMTJ | relaxation time | down to 8 ns | — | device | negligible bias | Hayakawa et al. 2021, abstract | {abs} | core (rate) |
| 40 | ADCs at ISSCC and VLSI, 2018–2026, ≥1 MHz | Walden FOM: p10 / median / p90 | 12 / 30.4 / 181 fJ per step at 38–50 dB SNDR (n = 32); 25.8 / 74.6 / 222 at 26–38 dB (n = 23) | 4–8 bits | converter as each paper measured it | — | Murmann survey rev. 2026-08-01, sheets ISSCC and VLSI, *derived* statistics | {txt} | encoding, readout |
| 41 | TPU v1, 28 nm | power, idle / busy | 28 W / 40 W per die; server 290 W / 384 W | int8 | die incremental; server total | 700 MHz | Jouppi et al. 2017, Table 2 | {txt} | idle, core |
| 42 | TPU v1 | throughput by workload | 2.8–86.0 TOPS of 92 peak (3–93%) | int8 | — | six production networks | Table 3 | {txt} | utilisation |
| 43 | TPU v1 | energy proportionality | 88% of full power at 10% load (94% LSTM1) | — | incremental | CNN0 | §5, Fig. 10 | {txt} | idle |
| 44 | nvidia-smi on 70+ GPUs | power error; sampling | ±5% (not ±5 W); 25% of runtime sampled on A100/H100; update 20 ms (V100), 101 ms (A100) | — | board power, without 3.3 V rail | — | Yang et al. 2024, arXiv v3 | {txt} | instrument |
| 45 | same | energy error, naive / good practice | up to 70% / ≈5% (s.d. 0.25%) | — | nine workloads | — | §5 | {txt} | instrument |
| 46 | on-chip sensors vs. wall meters | dynamic energy error | mean up to 73%, max 300% | — | three CPUs, two GPUs, Xeon Phi | DGEMM, 2D FFT | Fahad et al. 2019, abstract | {abs} | instrument |
| 47 | SRAM CIM, 65 nm | per-image energy at accuracy | 5.31 µJ at 89.3%; 105.2 µJ at 92.4% | 1-bit; 4-bit | microprocessor with IMC | CIFAR-10, 10-layer CNN | Jia et al. 2020, abstract | {abs} | per result |
| 48 | SRAM CIM, 65 nm | efficiency | 866 TOPS/W binary; 1.25 TOPS/W first layer | 1-bit; analogue input | 64-tile accelerator | — | Valavi et al. 2019, abstract | {abs} | core |
| 49 | digital SRAM CIM, 22 nm | efficiency | 89 TOPS/W; 16.3 TOPS/mm² | full precision (title) | macro | — | Chih et al. 2021, title | {abs} | core |
| 50 | optical fibre edge inference | optical energy per multiply | 40 aJ | — | optical power only | 86 km deployed fibre | Sludds et al. 2022, abstract | {abs} | core (optical) |
| S1 | 45 nm logic, 0.9 V | int8 add / mult; FP32 add / mult | 0.03 / 0.2; 0.9 / 3.7 pJ | — | operation alone | — | Horowitz 2014, Fig. 1.1.9 | [S] | core |
| S2 | 45 nm | 64-bit SRAM read 8 KB / 32 KB / 1 MB; DRAM | 10 / 20 / 100 pJ; 1.3–2.6 nJ | — | access alone | — | Horowitz 2014 | [S] | memory and I/O |
| S3 | 7 nm (TPUv4i) | int8 mult; FP32 mult; HBM2 | 0.07; 1.31 pJ; 250–450 pJ per 64 bits | — | operation alone | voltage unstated | Jouppi et al. 2021, Table 2 | [S] | core, memory |
| S4 | Accelergy vs. post-layout Eyeriss | estimation error | total within 5%, breakdown within 8% | — | — | AlexNet, 16-bit | Wu et al. 2019 | [S]; abstract "95% accuracy" {abs} | estimator |

**Counted.** Rows 1–50 hold 50 figures read this session from published measurements: 43 from full text, 7 from abstracts. Three of them are derived quantities: the ring-oscillator Ising machine's energy per anneal, the STO junction's I²R, and the ADC survey's statistics.

**Excluded as estimates, projections or simulations** (grade C if used):

- Shen et al.'s mN fJ per operation;
- FICONN's 9.8 and 11.7 pJ per operation upper bounds and its 30 fJ per nonlinear operation;
- NeuRRAM's 7 nm projection;
- Dutta et al.'s 1.3 × 10⁷ solutions s⁻¹ W⁻¹;
- Singh et al.'s 23–293 fJ per random bit (HSPICE at 7 nm);
- Zhong et al.'s 99.9% power saving;
- Ambrogio et al.'s 14-fold advantage over MLPerf.

### 2.14 Non-Idealities by Device

Design §9 asks every simulator for four things: a fabrication spread, a noise per operation, a drift law and a calibration with its energy, duration and restoring power. The table gives, for each device class, what the sources read here measure under each of the four. A dash means that nothing measured was found.

| Device | Fabrication spread | Noise per operation | Drift in time | Calibration or programming | Energy of calibration |
|---|---|---|---|---|---|
| RRAM 1T1R (NeuRRAM) | Gaussian, σ ≈ 2 µS after three verify iterations (row 6) | — (IR drops, coupling named as unmodelled; 2.32-point gap) | relaxation, fast at first, then slower retention loss; inference waits ≥30 min | incremental-pulse write–verify, three iterations | — |
| PCM (Joshi; Le Gallo; Ambrogio) | σ < 1.2 µS at 11 levels; >99% cells programmable on 63/64 cores | 1/f^1.21 read noise | $G \propto t^{-\nu}$, ν ≈ 0.06; spread grows after global compensation; RNNT WER 9.894% after a week against 9.258–9.475% at the start | iterative program–verify (99.1% converge); GDC; AdaBS; bias updates over days | — |
| Thermo-optic MZI mesh | infidelity 0.100 uncalibrated (6 modes) | photodetection noise; phase-setting precision | thermal cross-talk; ±5 °C ≈ 1 bit (PACE) | model-based programming to 0.987 fidelity; preliminary calibration (PACE) | — (holding power 10–25 mW per shifter is booked as idle) |
| Ring-oscillator Ising (CMOS) | free-running frequency 75.6–119.1 MHz in one die, σ 6.7 MHz | thermal and supply noise, used as the annealing source; worse at 90 °C or 0.8 V | — | frequency, phase and routing-delay calibration at every power-up; σ 0.33 MHz after | — (time not stated) |
| sMTJ p-bit | barrier 14–17 k_BT across five devices | the device's fluctuation *is* the output | — | — (bias set per device to 50/50) | — |
| Vortex STO | — | thermal fluctuation of the trajectory; forced synchronisation halves its effect on memory (Tsunegi) | — | operating point chosen on a current–field map | — |
| ADC | the survey records each design's SNDR at low and high input frequency | quantisation and thermal noise inside SNDR | — | foreground and background calibration common, not tabulated | — |

*Remark.* Everything in the last column is empty. No source read here reports the energy of programming a memory array, recalibrating a mesh or calibrating an oscillator network. Ambrogio et al. and Le Gallo et al. both report accuracy after drift, and Joshi et al. its recovery by compensation. All three report the effect of calibration on accuracy, and none its cost. The profiles' `calibration_energy` (7.68 nJ for the crossbar; 0.1–10 J for the mesh) therefore stays grade C. What the sources do allow is a bound on the *frequency* of calibration:

- PCM's RNNT WER rises from 9.258–9.475% to 9.894% in a week without it (row 21);
- an oscillator network loses its calibration at every power cycle (row 35);
- PACE loses a bit of accuracy per ±5 °C (row 29).

### 2.15 Insufficiency in the Infrastructure

The profiles under `domains/physical-computing/profiles/` declare their figures at grade C, most from Huang (2026). The table pairs each figure that this part can touch with its replacement. Figures outside the table have no measured counterpart in the sources read.

| Profile and key | Declared (grade C) | Replacement and grade | Basis |
|---|---|---|---|
| every profile, `adc_fom`, `dac_fom` | [5, 100] fJ per step, "Murmann survey 1997–2024" | by resolution: [12, 181] fJ at 6–8 bits; [26, 222] at 4–6; [9, 270] at 8–10 (p10–p90, 2018–2026, ≥1 MHz); grade B with the survey's revision cited | §2.10, row 40 |
| `memristive.crossbar`, `detector_energy` | [0.1, 24] pJ | ≈1–2 pJ per conversion at 4–5 output bits; ≈18 pJ at 8 bits; grade B, *plot*, 130 nm | rows 4–5 |
| `memristive.crossbar`, `core_energy_per_operation` (if booked per MAC) | — | 0.043–0.36 pJ per MAC by precision (NeuRRAM, peak, *plot*); 0.20–0.81 pJ per MAC (HERMES, 8-bit, with converters); grade B | rows 1–3, 14–15 |
| `memristive.crossbar`, `idle_power` | [0, 1] mW | no per-array figure read; HERMES's figures include static power, so they must not be booked twice | row 14 |
| `memristive.crossbar`, drift and spread (for the §9 model) | not declared | ν ≈ 0.06 (PCM); σ < 1.2 µS (PCM), σ ≈ 2 µS (RRAM); 1/f^1.21; grade B | rows 6, 9–12 |
| `memristive.crossbar`, `calibration_energy`, `results_per_calibration` | 7.68 nJ; 13,300 | energy: none measured (stays C); period: a week of drift raises the RNNT WER from 9.258–9.475% to 9.894%, bounding recalibration to days or weeks for PCM | row 21 |
| `photonics.mesh`, `idle_power` | [0.01, 1] W | 10 mW per shifter (Shen) to 24.77 mW per π (Harris); for a mesh of S shifters at a mean phase of π/2, about S × [10, 12.4] mW; grade B *derived* | rows 23, 25 |
| `photonics.mesh`, `target_error` | [0.01, 0.05] | infidelity 0.013 ± 0.007 after calibration, 0.100 ± 0.031 before (6 modes); grade B | row 26 |
| `photonics.mesh`, `core_efficiency` (laser) | [0.15, 0.35] | not measured as such; PACE's lasers take ≈44% of system power (2.38 against 4.21 TOPS/W), grade B *derived*, and should be booked as drive, not as an efficiency | row 28 |
| `photonics.mesh`, `calibration_energy` | [0.1, 10] J | none measured; stays C | §2.14 |
| `analogue.oscillator-ising`, `idle_power` | [0, 0.12] mW (10 µW × 12) | 41 µW (65 nm, all-in) to 113 µW + 23 µW per coupling (28 nm): ≈[0.5, 4] mW for 12 nodes; grade B *derived* | rows 30, 34 |
| `analogue.oscillator-ising`, energy per solution | not declared | 4.6 nJ (560 nodes, 200 ns, *derived*); 404–466 nJ (1,440 nodes, 950 ns); grade B | rows 31, 33 |
| `spintronics.oscillator-reservoir`, `idle_power` | [0.1, 2] mW | [1.4, 2.0] mW for the junction (I²R); field source unbooked; grade B *derived* | row 36 |
| `spintronics.stochastic-junction`, `probabilistic.pbits`, `core_energy_per_operation` | 15 fJ per update | no measured device energy; rate 50–1,000 samples/s (ms junctions) to ~10⁸ s⁻¹ (8 ns); digital comparator 23–293 fJ per random bit (C, simulated) | rows 38–39 |
| `digital.int8-45nm`, `digital.fp32-45nm`, `core_energy_per_operation` | [0.03, 0.2]; [0.9, 3.7] pJ | keep as Horowitz (B for the isolated operation); add 7 nm values as lower ends [S] | S1, S3 |
| `digital.*`, `idle_power`, `control_power` | [0.05, 0.5] W; [0.01, 0.07] W | for an accelerator: 28 W idle of 40 W busy; 88% of full power at 10% load; grade B (TPU v1) | rows 41, 43 |
| `digital.*`, `core_efficiency` (utilisation) | [0.75, 0.9] | 0.03–0.93 by workload on one chip; grade B | row 42 |

Three things are missing from the infrastructure rather than from its numbers:

1. **A boundary field.** A figure's boundary (what is included) has no field of its own in `noetarium.energy-profile/1`. Rows 14, 19 and 28 show the same chip at three boundaries. A grade-B figure without its boundary is ambiguous, and booking it against the wrong stages double-counts or omits the idle and converter stages.
2. **Precision as a parameter.** A profile holds one interval per key, but NeuRRAM's efficiency falls by a factor of 8 between precisions (rows 1–3), and converters by resolution (row 40). Figures should be functions of precision, tabulated at the points measured.
3. **A field for calibration frequency.** Every source measures accuracy after drift, not the energy of restoring it. The profile has `results_per_calibration` but no way to derive it from a drift law and a tolerance. Design §9's calibration model needs a law linking the two, with the period computed from ν and the target error.

### 2.16 Insufficiency in the Field

- **Energy at the wall is almost never measured.** Each chip paper draws its boundary around the parts its authors made:
  - the array and converters (HERMES);
  - the tiles and the chip, with a system projected (Ambrogio);
  - the photonic and electronic dies without and with lasers (PACE);
  - the oscillator rails without I/O (Graber and Hofmann).

  None measures the FPGA, host, regulators or cooling that ran the experiment. Of the physical reservoirs read, none measures energy at all (§2.9).
- **Calibration and programming are costed in accuracy, not in energy.** No source read gives the energy of a write–verify pass, a mesh calibration or an oscillator calibration (§2.14). Yet calibration is needed at every power-up (Graber and Hofmann), and accuracy decays within days or weeks without it (Ambrogio; Joshi).
- **Device energies of stochastic spintronics are projections.** The energy per random bit of an sMTJ p-bit, the figure most often quoted, rests on Borders et al.'s estimate for a nanosecond device. The devices measured in a system fluctuate in milliseconds (Singh et al. 2024).
- **TOPS/W remains the headline even where its parts disagree.** Each source reports it under a different combination of operation count, utilisation, boundary and precision (§2.12). Sze et al. (2020) set out the remedy. The chips that give energy per inference at a stated accuracy (Jia et al. 2020; Le Gallo et al. 2023, per layer) remain the exception.
- **Comparisons with digital hardware mix measured and projected sides.** Ambrogio et al.'s 14-fold advantage compares a projected system with measured MLPerf submissions. Zhong et al.'s 99.9% compares an estimate with an estimate. Torrejon et al.'s energy per oscillation table compares device figures of different provenance.
- **Software power sensors are less accurate than their documentation says.** NVIDIA documents ±5 W; Yang et al. measure ±5%, with only a quarter of the runtime sampled on recent parts. Most RAPL domains are models, not measurements (Desrochers et al. 2016), and on-chip sensors can be wrong in dynamic energy by up to 73% on average (Fahad et al. 2019).

### 2.17 Consequences for the Design

The numbers refer to `development/ideas/2026-12-12-emerging-computing-for-the-climate/design.md`.

1. **§7.1, the measurement record (correction).** `noetarium.measurement/1` should carry, beside value, uncertainty and conditions, three further fields. Without them a grade-B figure cannot be booked against the right stages (§2.2, §2.15).
   - *Boundary:* the stages the figure covers, from the eleven.
   - *Operation:* the operation counted and the factor to MACs or results.
   - *Utilisation:* peak or sustained, with the workload.
2. **§7.2, the digital baseline on this machine (correction).**
   - *RAPL.* On the i7-11370H, RAPL's package and DRAM domains are partly model-based (Desrochers et al. 2016; Hackenberg et al. 2015). Readable by root only since CVE-2020-8694, they should be checked against a wall meter on the same machine before their readings are graded, as Fahad et al. (2019) found on-chip sensors' dynamic energy off by up to 73% on average.
   - *nvidia-smi.* For the RTX 3050 Ti, adopt Yang et al.'s good practice: at least 32 iterations or 5 s, four trials with randomised delays, rise time discarded. Book the reading as ±5%, not ±5 W, and note that the 3.3 V rail is not captured (Yang et al. 2024).
   - *Idle.* Do not subtract it, as design §7.2 permits: book it as the idle stage, so that totals stay comparable with Jouppi et al.'s "total" rather than "incremental" figures.
3. **§7.3, published measurements (confirmation with additions).** All six sources named in §7.3 were read, and each yields grade-B figures (rows 1–22, 23–24, 40–43).
   - *Additions:* Harris et al. 2014, Bandyopadhyay et al. 2024, Hua et al. 2025, Ahmed et al. 2021, Graber and Hofmann 2024, Singh et al. 2024 and Torrejon et al. 2017.
   - *Walden 1999* should be replaced in practice by Murmann's survey. It is BSD-3-licensed, can be read by the data library, and gives the converter interval by resolution (§2.10).
   - *Shen et al. 2017* supplies a holding power and a fidelity but no energy per operation; its fJ figure is an estimate.
4. **§7.4, calibration of profiles (confirmation).** Updating a profile's interval from measurement is supported for most keys in §2.15's table. A profile's interval for efficiency or conversion energy should be indexed by precision, since a single interval blurs the factor of 8 between NeuRRAM's lowest and highest precisions (rows 1–3).
5. **§8, baselines (correction).** Horowitz's 45 nm figures remain valid only as isolated operations. Three changes follow:
   - add the 7 nm figures as lower ends [S];
   - add a measured accelerator *system*, the TPU v1, for idle power, utilisation and energy proportionality: 28 W idle, 40 W busy, 3–93% of peak, 88% of power at 10% load;
   - replace the profiles' `idle_power` and `control_power` for the digital baselines, which are 56 to 560 times below the measured idle power of the TPU v1.

   The hard-wired baseline by Accelergy (within 5% of post-layout) is confirmed as the right estimator. McPAT's 17–40% error makes it unsuitable where a verdict is decided by less than a factor of 1.5.
6. **§9, errors, drift and calibration (confirmation with defaults).** Measured defaults now exist for spread and drift:
   - PCM: ν ≈ 0.06, σ < 1.2 µS at 11 levels, 1/f^1.21 noise;
   - RRAM: σ ≈ 2 µS after three iterations, inference after ≥30 min;
   - MZI meshes: fidelity 0.900 uncalibrated against 0.987 calibrated;
   - CMOS oscillators: σ 6.7 MHz to 0.33 MHz.

   Defaults for the *energy* of calibration do not exist in the sources read. The verified-programming stage the design books "with its iterations" can take the iteration counts (three for NeuRRAM; convergence on 99.1% for Joshi) but must keep its energy at grade C. The drift law should drive the period of recalibration (§2.15, item 3).
7. **§10, the edge (confirmation with correction).** Booking conversion by a figure of merit is confirmed. The figure should be read from the survey at the bits and rate the sensor needs. At 6–8 bits the median is 30 fJ per step, an energy per conversion of about 1–36 pJ (row 40). A single Walden constant, as §10 implies, understates the spread of an order of magnitude between the 10th and 90th percentiles.
8. **§4, verdicts at matched accuracy (confirmation).** The sources that state energy with accuracy show why a verdict must be taken at matched accuracy:
   - Jia et al. at 92.4% on CIFAR-10;
   - Le Gallo et al. per layer at 92.81%;
   - Ambrogio et al. with a WER that drifts within a week;
   - PACE with a channel accuracy that falls a bit per ±5 °C.

   The comparison should carry the accuracy *after* the drift over the result's service period, not at programming.
9. **Gate A, decision 4 (§12.1).** The evidence favours measuring the GPU first by nvidia-smi under Yang et al.'s practice, which needs no root, and RAPL second, after root is granted and a wall-meter comparison is possible.

### References for Part 2

Markers: [V] verified this session against Crossref (DOI resolved, authors, year, title and venue matched) or against arXiv's API or the record's own host; [S] secondary, source named; [M] from memory. The code after each entry says how far the work was read: {txt} full text (or the arXiv or accepted-manuscript version named), {abs} abstract or title only.

- Aadit, N. A., Grimaldi, A., Carpentieri, M., Theogarajan, L., Martinis, J. M., Finocchio, G. and Camsari, K. Y. (2022). Massively parallel probabilistic computing with sparse Ising machines. *Nature Electronics* 5(7), 460–468. doi:10.1038/s41928-022-00774-2 [V] {abs}
- Ahmed, I., Chiu, P.-W., Moy, W. and Kim, C. H. (2021). A probabilistic compute fabric based on coupled ring oscillators for solving combinatorial optimization problems. *IEEE Journal of Solid-State Circuits* 56(9), 2870–2880. doi:10.1109/JSSC.2021.3062821 [V] {txt: accepted manuscript, NSF Public Access Repository}
- Ahmed, S. R., Baghdadi, R., Bernadskiy, M., Bowman, N., Braid, R., et al. (2025). Universal photonic artificial intelligence acceleration. *Nature* 640(8058), 368–374. doi:10.1038/s41586-025-08854-x [V] {abs: title}
- Ambrogio, S., Narayanan, P., Okazaki, A., Fasoli, A., Mackin, C., et al. (2023). An analog-AI chip for energy-efficient speech recognition and transcription. *Nature* 620(7975), 768–775. doi:10.1038/s41586-023-06337-5 [V] {txt: PMC10447234}
- Appeltant, L., Soriano, M. C., Van der Sande, G., Danckaert, J., Massar, S., Dambre, J., Schrauwen, B., Mirasso, C. R. and Fischer, I. (2011). Information processing using a single dynamical node as complex system. *Nature Communications* 2, 468. doi:10.1038/ncomms1476 [V] {txt: PMC3195233, searched}
- Arafa, Y., ElWazir, A., ElKanishy, A., Aly, Y., Elsayed, A., Badawy, A.-H., Chennupati, G., Eidenbenz, S. and Santhi, N. (2020). Verified instruction-level energy consumption measurement for NVIDIA GPUs. *Proceedings of the 17th ACM International Conference on Computing Frontiers*, 60–70. doi:10.1145/3387902.3392613 [V] {abs}
- Balasubramonian, R., Kahng, A. B., Muralimanohar, N., Shafiee, A. and Srinivas, V. (2017). CACTI 7: New tools for interconnect exploration in innovative off-chip memories. *ACM Transactions on Architecture and Code Optimization* 14(2), 1–25. doi:10.1145/3085572 [V] {abs}
- Bandyopadhyay, S., Sludds, A., Krastanov, S., Hamerly, R., Harris, N., Bunandar, D., Streshinsky, M., Hochberg, M. and Englund, D. (2024). Single-chip photonic deep neural network with forward-only training. *Nature Photonics* 18(12), 1335–1343. doi:10.1038/s41566-024-01567-z [V] {txt: arXiv:2208.01623v1, "Single chip photonic deep neural network with accelerated training"}
- Borders, W. A., Pervaiz, A. Z., Fukami, S., Camsari, K. Y., Ohno, H. and Datta, S. (2019). Integer factorization using stochastic magnetic tunnel junctions. *Nature* 573(7774), 390–393. doi:10.1038/s41586-019-1557-9 [V] {abs}
- Brunner, D., Soriano, M. C., Mirasso, C. R. and Fischer, I. (2013). Parallel photonic information processing at gigabyte per second data rates using transient states. *Nature Communications* 4, 1364. doi:10.1038/ncomms2368 [V] {txt: PMC3562454}
- Burtscher, M., Zecena, I. and Zong, Z. (2014). Measuring GPU power with the K20 built-in sensor. *Proceedings of the Workshop on General Purpose Processing Using GPUs (GPGPU-7)*, 28–36. doi:10.1145/2576779.2576783 [V] {abs}
- Camsari, K. Y., Faria, R., Sutton, B. M. and Datta, S. (2017). Stochastic p-bits for invertible logic. *Physical Review X* 7(3), 031014. doi:10.1103/PhysRevX.7.031014 [V] {abs}
- Chih, Y.-D., Lee, P.-H., Fujiwara, H., Shih, Y.-C., Lee, C.-F., et al. (2021). 16.4 An 89TOPS/W and 16.3TOPS/mm² all-digital SRAM-based full-precision compute-in memory macro in 22nm for machine-learning edge applications. *2021 IEEE International Solid-State Circuits Conference (ISSCC)*, 252–254. doi:10.1109/ISSCC42613.2021.9365766 [V] {abs: title}
- Cowan, G. E. R., Melville, R. C. and Tsividis, Y. P. (2006). A VLSI analog computer/digital computer accelerator. *IEEE Journal of Solid-State Circuits* 41(1), 42–53. doi:10.1109/JSSC.2005.858618 [V] {abs: title}
- Desrochers, S., Paradis, C. and Weaver, V. M. (2016). A validation of DRAM RAPL power measurements. *Proceedings of the Second International Symposium on Memory Systems (MEMSYS '16)*, 455–470. doi:10.1145/2989081.2989088 [V] {abs}
- Du, C., Cai, F., Zidan, M. A., Ma, W., Lee, S. H. and Lu, W. D. (2017). Reservoir computing using dynamic memristors for temporal information processing. *Nature Communications* 8, 2204. doi:10.1038/s41467-017-02337-y [V] {txt: PMC5736649}
- Dutta, S., Khanna, A., Assoa, A. S., Paik, H., Schlom, D. G., Toroczkai, Z., Raychowdhury, A. and Datta, S. (2021). An Ising Hamiltonian solver based on coupled stochastic phase-transition nano-oscillators. *Nature Electronics* 4(7), 502–512. doi:10.1038/s41928-021-00616-7 [V] {abs}
- Fahad, M., Shahid, A., Manumachu, R. R. and Lastovetsky, A. (2019). A comparative study of methods for measurement of energy of computing. *Energies* 12(11), 2204. doi:10.3390/en12112204 [V] {abs}
- Feldmann, J., Youngblood, N., Karpov, M., Gehring, H., Li, X., et al. (2021). Parallel convolutional processing using an integrated photonic tensor core. *Nature* 589(7840), 52–58. doi:10.1038/s41586-020-03070-1 [V] {abs: title}
- Graber, M. and Hofmann, K. (2024). An integrated coupled oscillator network to solve optimization problems. *Communications Engineering* 3, 116. doi:10.1038/s44172-024-00261-w [V] {txt: PMC11343741}
- Guo, N., Huang, Y., Mai, T., Patil, S., Cao, C., Seok, M., Sethumadhavan, S. and Tsividis, Y. (2016). Energy-efficient hybrid analog/digital approximate computation in continuous time. *IEEE Journal of Solid-State Circuits* 51(7), 1514–1524. doi:10.1109/JSSC.2016.2543729 [V] {abs: title}
- Hackenberg, D., Schöne, R., Ilsche, T., Molka, D., Schuchart, J. and Geyer, R. (2015). An energy efficiency feature survey of the Intel Haswell processor. *2015 IEEE International Parallel and Distributed Processing Symposium Workshop*, 896–904. doi:10.1109/IPDPSW.2015.70 [V] {abs}
- Harris, N. C., Ma, Y., Mower, J., Baehr-Jones, T., Englund, D., Hochberg, M. and Galland, C. (2014). Efficient, compact and low loss thermo-optic phase shifter in silicon. *Optics Express* 22(9), 10487. doi:10.1364/OE.22.010487 [V] {abs}
- Hayakawa, K., Kanai, S., Funatsu, T., Igarashi, J., Jinnai, B., Borders, W. A., Ohno, H. and Fukami, S. (2021). Nanosecond random telegraph noise in in-plane magnetic tunnel junctions. *Physical Review Letters* 126(11), 117202. doi:10.1103/PhysRevLett.126.117202 [V] {abs}
- Horowitz, M. (2014). 1.1 Computing's energy problem (and what we can do about it). *2014 IEEE International Solid-State Circuits Conference Digest of Technical Papers (ISSCC)*, 10–14. doi:10.1109/ISSCC.2014.6757323 [V] {figures [S]: the sibling survey, Part 3, §3.7}
- Hua, S., Divita, E., Yu, S., Peng, B., Roques-Carmes, C., et al. (2025). An integrated large-scale photonic accelerator with ultralow latency. *Nature* 640(8058), 361–367. doi:10.1038/s41586-025-08786-6 [V] {txt: PMC11981923}
- Hung, J.-M., Xue, C.-X., Kao, H.-Y., Huang, Y.-H., Chang, F.-C., et al. (2021). A four-megabit compute-in-memory macro with eight-bit precision based on CMOS and resistive random-access memory for AI edge devices. *Nature Electronics* 4(12), 921–930. doi:10.1038/s41928-021-00676-9 [V] {abs}
- Ielmini, D., Lacaita, A. L. and Mantegazza, D. (2007). Recovery and drift dynamics of resistance and threshold voltages in phase-change memories. *IEEE Transactions on Electron Devices* 54(2), 308–315. doi:10.1109/TED.2006.888752 [V] {abs: title; cited through Joshi et al. 2020}
- Jia, H., Valavi, H., Tang, Y., Zhang, J. and Verma, N. (2020). A programmable heterogeneous microprocessor based on bit-scalable in-memory computing. *IEEE Journal of Solid-State Circuits* 55(9), 2609–2621. doi:10.1109/JSSC.2020.2987714 [V] {abs}
- Joshi, V., Le Gallo, M., Haefeli, S., Boybat, I., Nandakumar, S. R., Piveteau, C., Dazzi, M., Rajendran, B., Sebastian, A. and Eleftheriou, E. (2020). Accurate deep neural network inference using computational phase-change memory. *Nature Communications* 11, 2473. doi:10.1038/s41467-020-16108-9 [V] {txt: PMC7235046}
- Jouppi, N. P., Young, C., Patil, N., Patterson, D., Agrawal, G., et al. (2017). In-datacenter performance analysis of a tensor processing unit. *Proceedings of the 44th Annual International Symposium on Computer Architecture (ISCA '17)*, 1–12. doi:10.1145/3079856.3080246 [V] {txt: arXiv:1704.04760v1}
- Jouppi, N. P., Yoon, D. H., Ashcraft, M., Gottscho, M., Jablin, T. B., et al. (2021). Ten lessons from three generations shaped Google's TPUv4i: industrial product. *2021 ACM/IEEE 48th Annual International Symposium on Computer Architecture (ISCA)*, 1–14. doi:10.1109/ISCA52012.2021.00010 [V] {figures [S]: the sibling survey, Part 3, §3.7}
- Khaddam-Aljameh, R., Stanisavljevic, M., Fornt Mas, J., Karunaratne, G., Brändli, M., et al. (2022). HERMES-Core—A 1.59-TOPS/mm² PCM on 14-nm CMOS in-memory compute core using 300-ps/LSB linearized CCO-based ADCs. *IEEE Journal of Solid-State Circuits* 57(4), 1027–1038. doi:10.1109/JSSC.2022.3140414 [V] {abs: title}
- Khan, K. N., Hirki, M., Niemi, T., Nurminen, J. K. and Ou, Z. (2018). RAPL in action: experiences in using RAPL for power measurements. *ACM Transactions on Modeling and Performance Evaluation of Computing Systems* 3(2), 1–26. doi:10.1145/3177754 [V] {abs}
- Koelmans, W. W., Sebastian, A., Jonnalagadda, V. P., Krebs, D., Dellmann, L. and Eleftheriou, E. (2015). Projected phase-change memory devices. *Nature Communications* 6, 8181. doi:10.1038/ncomms9181 [V] {abs: title}
- Larger, L., Baylón-Fuentes, A., Martinenghi, R., Udaltsov, V. S., Chembo, Y. K. and Jacquot, M. (2017). High-speed photonic reservoir computing using a time-delay-based architecture: million words per second classification. *Physical Review X* 7(1), 011015. doi:10.1103/PhysRevX.7.011015 [V] {abs: title}
- Le Gallo, M., Khaddam-Aljameh, R., Stanisavljevic, M., Vasilopoulos, A., Kersting, B., et al. (2023). A 64-core mixed-signal in-memory compute chip based on phase-change memory for deep neural network inference. *Nature Electronics* 6(9), 680–693. doi:10.1038/s41928-023-01010-1 [V] {txt: arXiv:2212.02872v1}
- Li, S., Ahn, J. H., Strong, R. D., Brockman, J. B., Tullsen, D. M. and Jouppi, N. P. (2009). McPAT: an integrated power, area, and timing modeling framework for multicore and manycore architectures. *Proceedings of the 42nd Annual IEEE/ACM International Symposium on Microarchitecture (MICRO 42)*, 469–480. doi:10.1145/1669112.1669172 [V] {abs; error figures [S]: the sibling survey}
- Lipp, M., Kogler, A., Oswald, D., Schwarz, M., Easdon, C., Canella, C. and Gruss, D. (2021). PLATYPUS: software-based power side-channel attacks on x86. *2021 IEEE Symposium on Security and Privacy (SP)*, 355–371. doi:10.1109/SP40001.2021.00063 [V] {abs}
- Milano, G., Pedretti, G., Montano, K., Ricci, S., Hashemkhani, S., Boarino, L., Ielmini, D. and Ricciardi, C. (2022; online 2021). In materia reservoir computing with a fully memristive architecture based on self-organizing nanowire networks. *Nature Materials* 21(2), 195–202. doi:10.1038/s41563-021-01099-9 [V] {abs}
- Moy, W., Ahmed, I., Chiu, P.-W., Moy, J., Sapatnekar, S. S. and Kim, C. H. (2022). A 1,968-node coupled ring oscillator circuit for combinatorial optimization problem solving. *Nature Electronics* 5(5), 310–317. doi:10.1038/s41928-022-00749-3 [V] {abs: via search; node, power and time [S]: Graber and Hofmann 2024, Table 1}
- Murmann, B. (2015). The race for the extra decibel: a brief review of current ADC performance trajectories. *IEEE Solid-State Circuits Magazine* 7(3), 58–66. doi:10.1109/MSSC.2015.2442393 [V] {abs: title}
- Murmann, B. (2026). ADC Performance Survey 1997–2026. Online data collection, https://github.com/bmurmann/ADC-survey, workbook `ADCsurvey_rev20260801.xlsx`, BSD 3-Clause licence, retrieved 2026-12-12. [V: repository, licence and workbook read] {txt}
- Nahmias, M. A., de Lima, T. F., Tait, A. N., Peng, H.-T., Shastri, B. J. and Prucnal, P. R. (2020). Photonic multiply-accumulate operations for neural networks. *IEEE Journal of Selected Topics in Quantum Electronics* 26(1), 1–18. doi:10.1109/JSTQE.2019.2941485 [V] {abs}
- Parashar, A., Raina, P., Shao, Y. S., Chen, Y.-H., Ying, V. A., et al. (2019). Timeloop: a systematic approach to DNN accelerator evaluation. *2019 IEEE International Symposium on Performance Analysis of Systems and Software (ISPASS)*, 304–315. doi:10.1109/ISPASS.2019.00042 [V] {abs}
- Peng, X., Huang, S., Luo, Y., Sun, X. and Yu, S. (2019). DNN+NeuroSim: an end-to-end benchmarking framework for compute-in-memory accelerators with versatile device technologies. *2019 IEEE International Electron Devices Meeting (IEDM)*, 32.5.1–32.5.4. doi:10.1109/IEDM19573.2019.8993491 [V] {abs: title}
- Romera, M., Talatchian, P., Tsunegi, S., Abreu Araujo, F., Cros, V., et al. (2018). Vowel recognition with four coupled spin-torque nano-oscillators. *Nature* 563(7730), 230–234. doi:10.1038/s41586-018-0632-y [V] {abs}
- Safranski, C., Kaiser, J., Trouilloud, P., Hashemi, P., Hu, G. and Sun, J. Z. (2021). Demonstration of nanosecond operation in stochastic magnetic tunnel junctions. *Nano Letters* 21(5), 2040–2045. doi:10.1021/acs.nanolett.0c04652 [V] {abs}
- Shen, Y., Harris, N. C., Skirlo, S., Prabhu, M., Baehr-Jones, T., et al. (2017). Deep learning with coherent nanophotonic circuits. *Nature Photonics* 11(7), 441–446. doi:10.1038/nphoton.2017.93 [V] {txt: arXiv:1610.02365v1}
- Singh, N. S., Kobayashi, K., Cao, Q., Selcuk, K., Hu, T., et al. (2024). CMOS plus stochastic nanomagnets enabling heterogeneous computers for probabilistic inference and learning. *Nature Communications* 15, 2685. doi:10.1038/s41467-024-46645-6 [V] {txt: PMC10973401}
- Sludds, A., Bandyopadhyay, S., Chen, Z., Zhong, Z., Cochrane, J., et al. (2022). Delocalized photonic deep learning on the internet's edge. *Science* 378(6617), 270–276. doi:10.1126/science.abq8271 [V] {abs}
- Stillmaker, A. and Baas, B. (2017). Scaling equations for the accurate prediction of CMOS device performance from 180 nm to 7 nm. *Integration* 58, 74–81. doi:10.1016/j.vlsi.2017.02.002 [V] {abs: title}
- Sze, V., Chen, Y.-H., Yang, T.-J. and Emer, J. S. (2020). How to evaluate deep neural network processors: TOPS/W (alone) considered harmful. *IEEE Solid-State Circuits Magazine* 12(3), 28–41. doi:10.1109/MSSC.2020.3002140 [V] {abs}
- Torrejon, J., Riou, M., Araujo, F. A., Tsunegi, S., Khalsa, G., et al. (2017). Neuromorphic computing with nanoscale spintronic oscillators. *Nature* 547(7664), 428–431. doi:10.1038/nature23011 [V] {txt: arXiv:1701.07715v1}
- Tsunegi, S., Taniguchi, T., Nakajima, K., Miwa, S., Yakushiji, K., Fukushima, A., Yuasa, S. and Kubota, H. (2019). Physical reservoir computing based on spin torque oscillator with forced synchronization. *Applied Physics Letters* 114(16), 164101. doi:10.1063/1.5081797 [V] {abs}
- Ubuntu Security (2020). CVE-2020-8694, insufficient access control in the Linux kernel's powercap driver for Intel RAPL; with Intel, INTEL-SA-00389, and the kernel patch "powercap: restrict energy meter to root access". [S: search summaries of the Ubuntu, Red Hat and Arch trackers and an openEuler mirror of the patch] {abs}
- Valavi, H., Ramadge, P. J., Nestler, E. and Verma, N. (2019). A 64-tile 2.4-Mb in-memory-computing CNN accelerator employing charge-domain compute. *IEEE Journal of Solid-State Circuits* 54(6), 1789–1799. doi:10.1109/JSSC.2019.2899730 [V] {abs}
- Vandoorne, K., Mechet, P., Van Vaerenbergh, T., Fiers, M., Morthier, G., Verstraeten, D., Schrauwen, B., Dambre, J. and Bienstman, P. (2014). Experimental demonstration of reservoir computing on a silicon photonics chip. *Nature Communications* 5, 3541. doi:10.1038/ncomms4541 [V] {abs}
- Walden, R. H. (1999). Analog-to-digital converter survey and analysis. *IEEE Journal on Selected Areas in Communications* 17(4), 539–550. doi:10.1109/49.761034 [V] {abs: title; the formula [M], confirmed by the survey's columns}
- Wan, W., Kubendran, R., Schaefer, C., Eryilmaz, S. B., Zhang, W., et al. (2021). Edge AI without compromise: efficient, versatile and accurate neurocomputing in resistive random-access memory. arXiv:2108.07879v1. [V: arXiv API] {txt}
- Wan, W., Kubendran, R., Schaefer, C., Eryilmaz, S. B., Zhang, W., et al. (2022). A compute-in-memory chip based on resistive random-access memory. *Nature* 608(7923), 504–512. doi:10.1038/s41586-022-04992-8 [V] {txt: PMC9385482}
- Wu, Y. N., Emer, J. S. and Sze, V. (2019). Accelergy: an architecture-level energy estimation methodology for accelerator designs. *2019 IEEE/ACM International Conference on Computer-Aided Design (ICCAD)*, 1–8. doi:10.1109/ICCAD45719.2019.8942149 [V] {abs; error figures [S]: the sibling survey}
- Xu, X., Tan, M., Corcoran, B., Wu, J., Boes, A., et al. (2021). 11 TOPS photonic convolutional accelerator for optical neural networks. *Nature* 589(7840), 44–51. doi:10.1038/s41586-020-03063-0 [V] {abs}
- Xue, C.-X., Hung, J.-M., Kao, H.-Y., Huang, Y.-H., Huang, S.-P., et al. (2021). 16.1 A 22nm 4Mb 8b-precision ReRAM computing-in-memory macro with 11.91 to 195.7TOPS/W for tiny AI edge devices. *2021 IEEE International Solid-State Circuits Conference (ISSCC)*, 245–247. doi:10.1109/ISSCC42613.2021.9365769 [V] {abs: title}
- Yamaoka, M., Yoshimura, C., Hayashi, M., Okuyama, T., Aoki, H. and Mizuno, H. (2016). A 20k-spin Ising chip to solve combinatorial optimization problems with CMOS annealing. *IEEE Journal of Solid-State Circuits* 51(1), 303–309. doi:10.1109/JSSC.2015.2498601 [V: DOI and title by Crossref; authors by OpenAlex] {abs: title}
- Yang, Z., Adámek, K. and Armour, W. (2024). Accurate and convenient energy measurements for GPUs: a detailed study of NVIDIA GPU's built-in power sensor. *SC24: International Conference for High Performance Computing, Networking, Storage and Analysis*, 1–17. doi:10.1109/SC41406.2024.00028 [V] {txt: arXiv:2312.02741v3, "Part-time power measurements: nvidia-smi's lack of attention"}
- Yao, P., Wu, H., Gao, B., Tang, J., Zhang, Q., Zhang, W., Yang, J. J. and Qian, H. (2020). Fully hardware-implemented memristor convolutional neural network. *Nature* 577(7792), 641–646. doi:10.1038/s41586-020-1942-4 [V] {abs: title}
- Zhong, Y., Tang, J., Li, X., Gao, B., Qian, H. and Wu, H. (2021). Dynamic memristor-based reservoir computing for high-efficiency temporal signal processing. *Nature Communications* 12, 408. doi:10.1038/s41467-020-20692-1 [V] {abs}
- Zhong, Y., Tang, J., Li, X., Liang, X., Liu, Z., et al. (2022). A memristor-based analogue reservoir computing system for real-time and power-efficient signal processing. *Nature Electronics* 5(10), 672–681. doi:10.1038/s41928-022-00838-3 [V] {abs; preprint {txt}: Research Square, doi:10.21203/rs.3.rs-1592701/v1 [V]}

**Documents of the infrastructure read.**

- `development/ideas/2026-12-12-emerging-computing-for-the-climate/design.md`, §§4, 7–10 and 12. {txt}
- `domains/physical-computing/profiles/README.md` and the profiles `memristive.json`, `digital.json`, `photonics.json`, `spintronics.json`, `probabilistic.json`, `analogue.json`, whose grade-C figures cite Huang (2026), the user's monograph, read only as the profiles quote it [S]. {txt}
- `research/literature/reports/Neuromorphic machines, their simulation and their energy.md` (2026-12-06), Part 3, §§3.2, 3.7 and 3.14, the source of rows S1–S4 [S]. {txt}

## Part 3. The Environmental Accounting of Computing

*Standards for the carbon of a result; the grid's carbon intensity, its kinds and its sources with their licences; the embodied carbon of hardware; the energy and water of data centres; tools that estimate the carbon of computation; carbon-aware scheduling; materials, consumables and the end of life; rebound and the energy of networks. The part serves the design's §6 (the account of impact) and §10 (the edge), and the decision of Gate A on the sources of carbon intensity (the idea record's §4, decision 5; design §12.1, decision 5).*

### 3.1 Method, Markers and Scope

**Markers.** Every bibliographic record in the list at the end carries one marker:

- [V]: verified this session against a primary record (the Crossref API, the DOI resolver, a publisher's page, arXiv, an official page of terms or a repository holding the text);
- [S]: known only from a secondary source, which is named at the place of use;
- [M]: from memory, with no verified identifier or text.

After each claim a code says how it was obtained: {txt} the full text, or the whole operative passage, was read this session; {abs} only the abstract or title was read; {mem} from memory. A [V] attests the record, not every figure attributed to it. A figure enters a fixture only with {txt} or {abs}; a figure marked {mem} is context, to be checked before use.

**Licences.** Every licence and term of use in §3.4 was read on 12 December 2026 at the address given, and the operative words are quoted. Where the primary page could not be read (an HTTP 403 or 400 to an automated reader), the fact is stated, the secondary source is named, and the verdict is marked as provisional. Terms change; the date of reading is part of the record.

**Grades.** The design grades every figure A (measured by the infrastructure), B (read from a publication, with its passage) or C (declared, scaled or assumed) (design §7.1; `physical_computing::computer::overheads::Grade`). A factor of carbon intensity read from a dataset is of grade B for the place and hour it describes and of grade C when carried to another place, hour or year. An emission factor by fuel taken from a review (IPCC 2014, Annex III) is of grade C for a particular plant.

**Scope.** The part concerns the accounting of what a result of computation costs the environment: the standards that say how, the factors and data that enter, and the tools that implement them. It does not survey the energy of emerging devices (Part 2) or of climate models (Part 1). It reads the repository's code where the design touches it: `domains/industrial-ecology/lca/include/industrial_ecology/lca/lca.hpp` (the matrix method, Monte Carlo on lognormal coefficients, structural paths), `domains/physical-computing/computer/include/physical_computing/computer/overheads.hpp` (the eleven stages, PUE on the electrical stages, embodied energy in joules) and `materials.hpp` (the 34 critical raw materials of Regulation (EU) 2024/1252, Annex II).

*Rationale.* An account of impact is only as good as the provenance of its factors. The part therefore records, for every factor and every source, what it measures (average or marginal; direct or lifecycle; production or consumption), at what resolution, from which method, and under what licence the infrastructure may keep it.

### 3.2 Standards and Frameworks for the Carbon of a Result

#### 3.2.1 ISO 14040 and ISO 14044: Life-Cycle Assessment

ISO 14040:2006 states the principles and framework of life-cycle assessment and ISO 14044:2006 its requirements; both have been amended (ISO 14044 in 2017 and 2020, ISO 14040 in 2020) {mem}. The ISO pages returned HTTP 403 to this session's reader, so their text was not read; what follows is the standard reading of the framework {mem}. An assessment has four phases: the definition of goal and scope (the *functional unit* that quantifies the function delivered, the *reference flow* that delivers it, and the system boundary), the life-cycle inventory (LCI: the elementary flows exchanged with the environment per functional unit), the life-cycle impact assessment (LCIA: classification and characterisation of the inventory into impact categories, for example global warming potential over 100 years) and interpretation. Where a process yields several products, ISO 14044 §4.3.4 orders the remedies: avoid allocation by subdivision or by system expansion first, then allocate by an underlying physical relationship, then by another relationship such as economic value {mem}. The repository's `lca.hpp` cites the same clause and offers both `partition` and `substitute` without choosing between them {txt}.

*Per result.* Under ISO 14040/14044 the platform's functional unit is *one verified result of a declared workload at a declared accuracy*, which is exactly what `overheads.hpp` books ("The account is per result, not per operation") {txt}. The eleven stages are the foreground inventory; the electricity they draw, the devices' manufacture, the consumables and the end of life are background processes, each linked to its own inventory; characterisation turns the inventory into impacts. The standard does not prescribe the factors (it is a framework), so a per-result carbon figure under it is defined only once the background data and the characterisation method (for example IPCC AR6 GWP100) are declared.

#### 3.2.2 The GHG Protocol: Scope 2, the Product Standard and the ICT Sector Guidance

**Scope 2 (2015).** The GHG Protocol's *Scope 2 Guidance* (January 2015) amends the Corporate Standard for purchased electricity, steam, heat and cooling {txt}. It defines two methods: "A location-based method reflects the average emissions intensity of grids on which energy consumption occurs (using mostly grid-average emission factor data). A market-based method reflects emissions from electricity that companies have purposefully chosen (or their lack of choice). It derives emission factors from contractual instruments" (§1.5) {txt}. Companies with operations in markets that offer contractual instruments "shall report scope 2 emissions in two ways and label each result according to the method", termed "dual reporting" (§1.5.1) {txt}. On marginal factors it is explicit: "Grid average emission factors should represent all the emissions from energy generation occurring within a defined geographic region, and thereby best represent the purpose of the location-based method. By contrast, marginal emission factors only represent the emissions from those power plants operating 'at the margin,' which can be more useful for avoided emissions analyses. Companies shall not use marginal emission factors such as those provided by CDM for a location-based scope 2 calculation" (§6.10) {txt}. On boundaries it prefers grid regions that "approximate regions of energy distribution and use, such as balancing areas", with net imports and exports taken into account (§6.10.1) {txt}, and it notes that the publication lag of grid-average factors (2–3 years for eGRID or the IEA) weakens their temporal representativeness {txt}.

**The revision of Scope 2 (2025–2027).** The GHG Protocol's page states that "The public consultation period began on October 20, 2025 and ended on January 31, 2026" {txt}. Its announcement of 29 September 2025 describes the proposals {txt}: for the location-based method, a hierarchy of emission factors in which spatial precision is prioritised first and temporal granularity next (its example: given a national hourly factor and a local annual one, "the second emission factor should be selected"), and "consumption-based factors prioritized" over production-based ones; for the market-based method, a requirement "that all contractual instruments used in the market-based method be matched on an hourly basis", sourced from generation "deemed deliverable to the consuming load", with exemptions for smaller organisations; "a continuation of the dual reporting requirement"; and publication of the revised standard "anticipated in late 2027". A summary of feedback dated 29 July 2026 reports low support among respondents for hourly matching and deliverability as drafted {abs} (read only through a search summary; [S]).

**Product level.** Scope 2 is a corporate inventory over a year; the carbon of one result is a product footprint. The GHG Protocol's *Product Life Cycle Accounting and Reporting Standard* (2011) {mem} governs that, and its sector supplement for ICT, the *ICT Sector Guidance* (July 2017), was "developed by the Carbon Trust and the Global e-Sustainability Initiative (GeSI)" for "calculating life-cycle GHG emissions for ICT products, with a focus on ICT services", in chapters on telecommunications network services, desktop managed services, cloud and data centre services, hardware and software {txt} (the GHG Protocol's page of guidance built on its standards). Its text was not read this session.

*Per result.* Under the GHG Protocol a per-result figure is a product footprint (Product Standard with the ICT Sector Guidance), whose use-stage electricity is booked with a grid factor; the corporate rule against marginal factors applies to scope 2 inventories, not to avoided-emission or consequential analyses, which the guidance itself says marginal factors serve.

#### 3.2.3 ITU-T L.1410, L.1450 and ETSI ES 203 199

ITU-T L.1410, "Methodology for environmental life cycle assessments of information and communication technology goods, networks and services", exists in three versions: 03/12, 12/14 (both superseded) and 11/24, in force, approved on 6 November 2024, its English PDF freely available {txt} (the ITU's page of the Recommendation). ITU-T L.1450, "Methodologies for the assessment of the environmental impact of the information and communication technology sector", exists as 09/18 (superseded) and 12/25, in force {txt}. The texts were not read (the session was interrupted before the PDF of L.1410 could be read). From memory: L.1410 is aligned with ISO 14040/14044 and specifies how to apply them to ICT goods, networks and services, and in a second part how to compare an ICT-enabled service against a reference product system; it was developed jointly with ETSI, whose ES 203 199 is its technical equivalent {mem}. L.1450 assesses the ICT sector as a whole (its footprint as a sum of end-user goods, networks and data centres) rather than one product {mem}. ITU-T L.1470 (2020) sets trajectories of the sector's emissions compatible with the Paris Agreement {mem}.

*Per result.* L.1410 gives the ICT-specific choices ISO 14044 leaves open (life-cycle stages of ICT goods, the allocation of a network's burden to the services that share it, the treatment of data centres); a per-result figure under it is an ISO 14044 assessment of a service whose functional unit is the result.

#### 3.2.4 The Software Carbon Intensity Specification (ISO/IEC 21031:2024)

ISO/IEC 21031:2024, "Information technology — Software Carbon Intensity (SCI) specification", edition 1.0, was published on 22 March 2024 by ISO/IEC JTC 1; 9 pages {txt} (the IEC webstore's record). That it was prepared from the Linux Foundation's SCI Specification v1.0 is stated by a search summary of the ISO record ([S]) {abs}. The specification's current text in the Green Software Foundation's repository is version 1.1.0 (`SPEC.md`, read in full) {txt}; its materials other than source code are "Copyright (c) 2021 Joint Development Foundation Projects, LLC, GSF Series and its contributors. All rights reserved", and its source code is under the MIT licence {txt}.

What it defines {txt}:

- **A rate.** "SCI = (O + M) per R", with O = E · I the operational emissions, E the energy "consumed by a software system for a functional unit of work" in kWh, I the "region-specific carbon intensity" in gCO2eq/kWh, M the embodied emissions in gCO2eq and R the functional unit.
- **The intensity.** "If the electricity consumption is connected to a grid, the short run marginal, long run marginal, or average emissions grid intensity of that grid shall be used, which excludes any market-based measures." Granularity: "the highest granularity data available should be used to compute each of O, E, I, and M. In cases where temporal granular data is not available, annual values shall be used which are the lowest acceptable level of granularity."
- **Energy.** "The energy consumption should include all energy consumed by hardware reserved or provisioned, not just the hardware actually used"; where the boundary includes a data centre, E "should take into account the efficiency of the data center … usually available as a PUE".
- **Embodied.** Embodied carbon is "the amount of carbon emitted during the creation and disposal of a hardware device", allocated by "M = TE * (TiR/EL) * (RR/ToR)": total embodied emissions TE, time reserved TiR over expected lifespan EL, resources reserved RR over total resources ToR. Its worked example: 1000 kg over four years, reserved for one hour, gives "around 28 g".
- **Exclusions.** "Only actions that eliminate emissions reduce an SCI score"; market-based measures (offsets, RECs, EACs, PPAs and others) are excluded from both O and M.
- **Baselines.** A baseline "shall be calculated using an identical methodology … except excluding the proposed action(s)".

*Per result.* The SCI is the nearest existing standard to the platform's account: a rate per functional unit, operational plus embodied, location-based, PUE included, provisioned (idle) energy included, baseline computed by the same method. The platform's account goes beyond it in four ways: consumables (a reagent or a culture medium is not hardware, and the SCI has no place for it), water, materials, and intervals with grades (the SCI asks for "the most granular data possible" but defines no uncertainty). It also differs in one: the SCI's M is a time-and-resource share of the device's life, whereas `overheads.hpp` spreads embodied energy over results "over the lifetime" through the utilisation u {txt}; the two agree when the device is reserved for the workload for the whole of its active time.

#### 3.2.5 The Carbon of One Result under Each Framework

| Framework | Unit | Operational carbon | Grid factor permitted | Embodied | Consumables, water | Uncertainty |
|---|---|---|---|---|---|---|
| ISO 14040/14044 | functional unit, declared | inventory × characterisation | any, declared in the scope | in scope if within the boundary | in scope | data quality requirements; no prescribed method {mem} |
| GHG Protocol Scope 2 | organisation, year | location-based and market-based, both reported | grid average; marginal forbidden for location-based {txt} | scope 3 (purchased and capital goods) {mem} | scope 3 | qualitative |
| GHG Protocol Product Standard and ICT Sector Guidance | product or service | use stage with a grid factor | not read | cradle to grave | in scope | uncertainty reporting required {mem} |
| ITU-T L.1410 (11/24), ETSI ES 203 199 | ICT good, network or service | ISO 14044 for ICT | not read | in scope | in scope | not read |
| SCI (ISO/IEC 21031:2024; v1.1.0) | functional unit R | E · I, E with PUE and provisioned hardware | short-run marginal, long-run marginal or average; no market-based {txt} | M = TE · TiR/EL · RR/ToR {txt} | outside the specification | none defined |

### 3.3 Operational Carbon and the Grid's Carbon Intensity

#### 3.3.1 Average and Marginal Intensity

The *average* intensity of a grid at an hour is the emissions of the generation serving it divided by the energy delivered. The *marginal* intensity is the change in emissions per unit change in demand: short-run marginal when the plant fleet is fixed and only dispatch changes, long-run marginal when the change in demand also changes what is built and retired. The two answer different questions. The average attributes the existing emissions among consumers (accounting: what share of the grid's emissions is mine); the marginal estimates the consequence of a decision (what would change if I drew this energy, or drew it at another hour). The GHG Protocol keeps the first for inventories and grants the second to "avoided emissions analyses" (§3.2.2) {txt}; the SCI admits either (§3.2.4) {txt}.

Marginal factors are not observed; they are estimated. Hawkes (2010) estimated marginal CO2 rates for Great Britain's system from the relation between changes in demand and changes in emissions {mem}; Siler-Evans, Azevedo and Morgan (2012) estimated marginal factors for the United States' interconnections by regressing hourly changes in emissions on changes in fossil generation, finding them distinct from the averages by region, hour and season {mem}. Short-run marginal signals of commercial providers (WattTime's marginal operating emissions rate) come from such regressions or from dispatch models, and their methods are not fully public (§3.3.4). The disagreement over which signal carbon-aware computing should follow is taken up in §3.8.

#### 3.3.2 Production, Consumption and Resolution

A grid's intensity can be computed from the generation within its boundary (production-based) or from what is consumed there, imports traced to their sources (consumption-based). Tranberg et al. (2019) gave a flow-tracing method for the European markets that underlies Electricity Maps' signal {mem}. De Chalendar, Taggart and Benson (2019) adapted the economic input–output model "to track emissions flows through electric grids … for the 66 continental US Balancing Authorities", hourly for 2016, and found that "40% of the carbon emissions related to electricity consumption in California's main BA were produced in a different region" {abs}. The EIA now publishes both measures hourly for every balancing authority, the consumption-based one by "a multiregional input-output model" (§3.3.4) {txt}, and the proposed revision of Scope 2 would prefer consumption-based factors (§3.2.2) {txt}.

Resolution matters in both directions. Spatially, a national average hides the difference between, for example, Scotland's and London's grids (the GB API gives 14 regions, §3.3.4); temporally, an annual factor hides the diurnal swing that carbon-aware scheduling exploits. The SCI accepts annual values as "the lowest acceptable level of granularity" {txt}; the proposed Scope 2 hierarchy ranks spatial precision above temporal (§3.2.2) {txt}.

#### 3.3.3 Lifecycle and Direct Factors

A *direct* factor counts the CO2 (or CO2e) emitted at the stack per kWh generated; a *lifecycle* factor adds the upstream chain (fuel extraction and transport, methane leakage), the construction and decommissioning of the plant, and other gases. Nuclear, wind, solar and hydro have zero direct factors and small but non-zero lifecycle factors. The sources in §3.3.4 differ in which they use:

| Fuel | IPCC AR5 Annex III lifecycle median (via Electricity Maps' defaults) | Electricity Maps direct default | NESO (GB) factor, CO2 only |
|---|---|---|---|
| Coal | 820 | 760 | 937 |
| Gas (combined cycle) | 490 | 370 | 394 (open cycle 651) |
| Oil | 650 (UK POST 2014) | 406 (EIA 2020 / BEIS 2021) | 935 |
| Biomass | 230 | 0 (BEIS 2021) | 120 |
| Geothermal | 38 | 0 | — |
| Hydro | 24 | 0 | 0 |
| Nuclear | 12 | 0 | 0 |
| Solar | 45 | 0 | 0 |
| Wind | 11 | 0 | 0 |
| Unknown or other | 700 (thermal assumed) | 575 (thermal assumed) | 300 |

Units are gCO2eq/kWh (gCO2/kWh for NESO). The first two columns were read from `config/defaults.yaml` of the repository `electricitymaps/electricitymaps-contrib` (GNU AGPLv3), which names each value's source {txt}; the IPCC's Annex III itself returned HTTP 403 and was not read, so its values are [S] (Electricity Maps; Ember). The NESO column was read from NESO's *Carbon Intensity Forecast Methodology* (issue of May 2024), Table 1, whose factors "are based on the output-weight average efficiency of generation in GB and DUKES CO2 emission factors for fuels" {txt}.

Ember's methodology (v1.6, read in full) is lifecycle throughout but not uniform in source {txt}: "These figures aim to include full lifecycle emissions including upstream methane, supply chain and manufacturing emissions, and include all gases, converted into CO2 equivalent over a 100-year timescale"; coal by country and year from Gibon et al. (2022, UNECE) and the Global Energy Monitor's plant tracker; gas by country from Jordaan et al. (2022) for 2017; nuclear and wind from UNECE by region; and "Bioenergy: 230 g/kWh; Hydro: 24 g/kWh; Solar: 48 g/kWh; Other renewables: 38 g/kWh; Other fossil: 700/kWh" from IPCC AR5 WG3 Annex III. Its caveats are themselves material: upstream methane is computed "assuming methane is 21 times as potent as CO2" (a potential older than AR5's), the bioenergy value "is very likely to be a significant underestimate", and wind and solar values "may therefore be higher than reality" {txt}.

*Remark.* The same hour of the same grid can therefore carry three defensible numbers that differ by tens of per cent for a gas-dominated grid and by an order of magnitude for a nuclear- or wind-dominated one (zero direct against 11–12 g lifecycle). An account that does not name the kind of factor is not reproducible.

#### 3.3.4 The Sources of the Grid's Carbon Intensity

**Ember** (yearly and monthly electricity data). Generation, emissions and "emissions intensity (gCO2e/kWh)" for "over 200 geographies" yearly and "88 geographies representing more than 90% of global power demand" monthly, as CSV, "updated twice a month" {txt} (Ember's pages of yearly and monthly data). Intensity is lifecycle (§3.3.3) and production-based (generation multiplied by factors) {txt}. "The bulk of our monthly European power data is sourced from the ENTSO-E transparency platform" {txt} (methodology v1.6). No hourly data.

**The Carbon Intensity API** (Great Britain). Run by the National Energy System Operator (NESO; formerly National Grid ESO) "in partnership with Environmental Defense Fund Europe and WWF", with forecasts by the University of Oxford's method and the Met Office's weather {txt}. National and regional (14 regions after the distribution network operators' areas, with England, Scotland and Wales) intensity per half hour, estimated "from metered generation" and forecast ahead (the methodology says 48 hours; the website says 96+ hours); history from 26 September 2017, downloadable 30 days at a time {txt}. Intensity is direct CO2 only: "it is only CO2 emissions related to electricity generation that are included", with imports through interconnectors from ENTSO-E's data and transmission and distribution losses, and embedded generation not seen by NESO excluded {txt}.

**The EIA's Hourly Electric Grid Monitor** (Form EIA-930, United States). Hourly demand, the day-ahead demand forecast, net generation by energy source, interchange between balancing authorities, and estimated CO2 emissions {txt} (EIA's *About the EIA-930 data*). Collection began 1 July 2015; generation by source and hourly CO2 from 1 July 2018; the API and interactive pages from 1 January 2019; yesterday's emissions by source are typically available by 16:00 Eastern {txt}. CO2 is estimated from fuel consumption reported on Form EIA-923 with EPA average CO2 factors per MMBtu, a fleet-average annual factor per BA for coal, gas and petroleum, CHP excluded, imports from Canada and Mexico at the US average rate; "two hourly intensities are calculated for each BA: production-based (generation) and consumption-based (load)", the latter by a multiregional input–output model {txt}. These are combustion factors; the page does not say "direct", but factors per MMBtu of fuel burnt exclude upstream emissions (an inference). Data are published "exactly as we received the data", without imputation at the level of the BA {txt}.

**The ENTSO-E Transparency Platform** (Europe). Mandated by Regulation (EU) No 543/2013 and launched on 5 January 2015 {txt} (ENTSO-E's page *Electricity Market Transparency*); it publishes, among much else, actual generation per production type (article 16.1.B&C) by bidding zone at 15-, 30- or 60-minute resolution {mem}. It publishes generation, not intensity; intensity must be computed with declared factors (design §6.4). Machine access through its RESTful API requires a registered account and a security token granted on request by e-mail to the platform's helpdesk, typically within three working days ([S]: a search summary of ENTSO-E's help article; and Voltstack's guide). Data for generation units of 100 MW or more only for the inventory of units ([S]: search summary of ENTSO-E's *Power Statistics* page).

**Electricity Maps.** A commercial service whose open-source parsers and default factors are public (`electricitymaps-contrib`, GNU AGPLv3 since v1.5.0) {txt}. Its signal is consumption-based by flow tracing (Tranberg et al. 2019) {mem}, in both direct and lifecycle forms (the defaults file holds both, §3.3.3) {txt}. Hourly and finer data are sold; historical datasets are offered for download on an account (§3.4).

**WattTime.** A non-profit provider of a short-run marginal signal ("CO2" and "Human Health" signals) {txt}. The free "Basic" plan covers "All signals & endpoints for one region: CAISO_NORTH", with "2+ years of history" and a "72-hour rolling" forecast "updated every 5 minutes" {txt} (WattTime's page of data plans). Its method of estimating marginal rates is described in its own documents, not read this session.

### 3.4 Licences of the Sources of Carbon Intensity

The design's rule is that "a source whose terms forbid the cache is not used" (design §14) and that terms are read "before anything is cached" (design §6.4; schedule, Phase 0). The data library keeps fetched data in `data/cache/`, never committed (CLAUDE.md §7, Licences). Three uses must be distinguished for each source: (a) fetching and keeping a local cache for the infrastructure's own computation; (b) publishing derived products (a per-result carbon figure, a figure in a paper, a table of hourly factors); (c) redistributing the series itself. Every page below was read on 12 December 2026.

#### 3.4.1 Ember

- **Terms read.** The pages of yearly and of monthly electricity data (`https://ember-energy.org/data/yearly-electricity-data/`, `https://ember-energy.org/data/monthly-electricity-data/`): "All content is released under a Creative Commons Attribution Licence (CC-BY-4.0)." {txt} The monthly page adds: "'Ember' is a trademark held at the United Kingdom and European Union Intellectual Property Offices." {txt} The methodology (v1.6) adds that the data are "available to download for free" and "provided on an 'as is' basis" {txt}.
- **Verdict.** CC BY 4.0 permits copying, adaptation and redistribution for any purpose, commercial included, on condition of attribution, a link to the licence and an indication of changes {mem}. Caching (a), derived products (b) and redistribution (c) are all permitted with attribution. *Caveat.* Ember's monthly European figures are drawn from ENTSO-E's platform (§3.3.4) {txt}; the CC BY 4.0 grant is Ember's representation for its compilation, and the infrastructure relies on it as such.
- **Resolution.** Country, month (88 geographies) and year (over 200) {txt}; lifecycle factors (§3.3.3).

#### 3.4.2 The Carbon Intensity API of Great Britain (NESO)

- **Terms read.** The site (`https://carbonintensity.org.uk/`): "Our API is licensed under the CC BY 4.0 license" {txt}. Its Terms of Use (`http://terms.carbonintensity.org.uk`, which redirects to `https://github.com/carbon-intensity/terms/`; the README read in full) state "License: CC BY 4.0", "You can use it anywhere in the world", "Your use is non-exclusive", and list what one cannot do, among them: "Sell, lease, or sublicense the Carbon Intensity API or access to it"; "Use the Carbon Intensity API for any application that substantially replaces the core user experience of National Energy System Operator's websites, apps, or the Carbon Intensity API"; use it "in a way that undermines the stability of the host servers … National Energy System Operator applies a rate limit and may block applications that make a large number of calls to the API." Also: "Either party can end the license any time for any or no reason"; "National Energy System Operator is currently providing you the Carbon Intensity API for free"; the API is provided "as is"; English law governs {txt}.
- **Verdict.** Caching (a): permitted; the rate limit argues for a cache fetched once and kept. Derived products (b): permitted under CC BY 4.0 with attribution. Redistribution (c): the data may be redistributed under CC BY 4.0, but not as a service that sells or sublicenses access or "substantially replaces" the API; a dataset kept in the cache and a derived table in a paper do neither. The termination clause concerns the licence to use the API; material already received under CC BY 4.0 is ordinarily irrevocable as licensed {mem}, a point the terms do not address.
- **Resolution.** Half-hourly, national and 14 regions, from 26 September 2017, actual and forecast; direct CO2 only, imports included (§3.3.4) {txt}.

#### 3.4.3 The EIA's Hourly Electric Grid Monitor (EIA-930)

- **Terms read.** *Copyrights and Reuse* (`https://www.eia.gov/about/copyrights_reuse.php`): "U.S. government publications are in the public domain and are not subject to copyright protection. You may use and/or distribute any of our data, files, databases, reports, graphs, charts …"; an acknowledgment "which includes the publication date" is requested; third-party material and photographs are excepted {txt}. The *API Terms of Service* (`https://www.eia.gov/opendata/terms-of-service.php`): "You should use the 'EIA' or the 'U.S. Energy Information Administration' names in order to identify the source"; "You may not modify or falsely represent content accessed through the API and still claim the source is the EIA"; use "may be subject to certain limitations on access, calls, or use"; no restriction on caching or redistribution is stated {txt}. Access to the API requires registration for a key {mem}; the Grid Monitor's files can also be downloaded as flat files from the start of collection {txt}.
- **Verdict.** Caching, derived products and redistribution are all permitted, with acknowledgment and without misrepresenting modified data as the EIA's.
- **Resolution.** Hourly, by balancing authority, production- and consumption-based CO2 from 1 July 2018; combustion factors (§3.3.4) {txt}.

#### 3.4.4 The ENTSO-E Transparency Platform

- **Terms read.** The *General Terms and Conditions for the Use of the ENTSO-E Transparency Platform*, "APPROVED by the ENTSO-E Market Committee on 8 November 2018" (`https://eepublicdownloads.entsoe.eu/clean-documents/mc-documents/transparency-platform/ENTSOE_Transparency_Terms_Conditions.pdf`, read in full) {txt}. Clause 5 requires the Data User to "mention the ENTSO-E Transparency Platform as the source of publication of the data", and to "not cause prejudice to the copyright or related right on a Transparency Platform Data, which may be owned by the concerned Primary Owner of Data. In case of a risk to cause prejudice to said right, the Data User shall seek the prior agreement of the holder of the copyright or related right. Notwithstanding this requirement, as a facilitation for the Data User, ENTSO-E publishes on the Transparency Platform and regularly updates the list of the Transparency Platform Data which can be freely re-used with no need to seek for the prior agreement of the respective Primary Owner of Data. The Data User has responsibility to check this list before each re-use." Clause 8: the rights to use the platform are "granted on a non-exclusive and worldwide basis, for an unlimited term" and are "not sub-licensable or transferrable" {txt}. The platform's data-protection policy (24 February 2022) refers to "the possible requirement for an agreement of the Primary Owners of Data to the reuse of the data published on the Transparency Platform" {txt}.
- **Terms not read.** The platform's current terms page and help centre returned HTTP 400 and 403 to this session's reader. A secondary source (Voltstack's slides *Can you republish European power prices?*) reports "Terms of Use in force from 1 November 2023" and a "List of Data Available for Free Re-use, 18 October 2023" whose items are re-usable "under CC BY 4.0", and states that day-ahead prices (article 12.1.d) are not on it; it does not say whether actual generation per production type (16.1.B&C) is {txt of the secondary}. Open Power System Data's page *Legal issues* quotes older ENTSO-E terms permitting download "only for non-commercial, personal use" ([S], undated) {txt of the secondary}.
- **Token.** Machine access requires an account and a security token granted on an e-mail request ([S], §3.3.4). None was requested.
- **Verdict (provisional).** Caching for the infrastructure's own computation (a) is within the terms. Derived products (b) and redistribution (c) depend on whether 16.1.B&C is on the current list of free re-use; until the list is read, the generation series and any table of hourly factors computed from it are to be kept in the cache only and not published as data, and figures derived from them are to cite the platform as the terms require. The token is the user's to request (Gate A, decision 5).

#### 3.4.5 Electricity Maps

- **Terms not read at the source.** Electricity Maps' terms of use, terms of service, data portal and help centre redirected to pages that returned HTTP 403 or 404 to this session's reader. What follows is [S]. The Green Web Foundation's documentation of CO2.js: "The annual grid intensity data is republished from Electricity Maps under the Open Database License (ODbL)", with the obligations to credit Electricity Maps and "Share-Alike: Keep derivative works under the same license", for "The calendar years 2021, 2022, 2023, 2024, and 2025" {txt of the secondary}. A search summary of Electricity Maps' own pages reports that its terms of use authorise "the historical data database accessible on the Data Portal under the conditions of the Open Database License (ODbL)", that a newer *Terms of Service* (last updated 21 October 2025) governs the API and CSV downloads, and that a help-centre article states that the datasets product has been "sunset … for general users" while academic users may download CSV datasets for approved research and may not use them in commercial products {abs of the secondary}. The parsers and default factors are GNU AGPLv3 {txt}.
- **Verdict (provisional).** The annual ODbL datasets may be cached and used; a derived *database* made public would have to be released under ODbL (share-alike), whereas a produced work (a per-result figure, a paper's table) needs only the notice {mem}. Hourly data are not open to general users. Not adopted for the cache until its current terms are read at the source.

#### 3.4.6 WattTime

- **Terms read.** The *Noncommercial Agreement* (`https://watttime.org/?p=2148`): a "non-exclusive, non-transferable license, without the right to sublicense", "in connection with a research or non-commercial purpose" approved by WattTime; "Licensee may not use the WattTime Data for any commercial application"; the licensee "shall not permit any third party to, copy, distribute, sell, or otherwise make available the Software, the WattTime Data"; scholarly results may be published "provided the WattTime Data itself is not disclosed or directly re-distributed"; the data reports are within the definition of Confidential Information, and on termination the licensee will "cease use of WattTime Data and will not retain any copies"; terms of six months (individuals) or twelve (research) {txt}. The free plan covers one region, CAISO_NORTH {txt}.
- **Verdict.** A cache kept beyond the agreement's term, derived tables of the signal, and redistribution are all excluded; the marginal signal can enter the infrastructure only as a user's own key, used at the edge, its values never kept in a shared cache.

#### 3.4.7 Summary of the Verdicts

| Source | Licence or terms | Cache (a) | Derived products (b) | Redistribution (c) | Resolution | Kind of factor |
|---|---|---|---|---|---|---|
| Ember | CC BY 4.0 {txt} | yes | yes, attributed | yes, attributed | country; month, year | lifecycle, production-based |
| NESO Carbon Intensity API | CC BY 4.0 with terms of use {txt} | yes, within the rate limit | yes, attributed | yes, not as a rival service or sold access | GB and 14 regions; half hour | direct CO2, imports included |
| EIA-930 | public domain {txt} | yes | yes, acknowledged | yes | balancing authority; hour | combustion CO2; production- and consumption-based |
| ENTSO-E Transparency Platform | terms of 2018 read; 2023 terms and re-use list not read; token required | yes, own use | only for items on the re-use list (unconfirmed for 16.1.B&C) | not until the list is read | bidding zone; 15–60 min | generation only; factors declared |
| Electricity Maps | ODbL for annual historical data ([S]); hourly commercial | annual only, provisionally | yes, with notice | ODbL share-alike for a database | zone; year (open), hour (paid) | direct and lifecycle, consumption-based |
| WattTime | noncommercial agreement, confidential {txt} | no | results only, data not disclosed | no | one free region; 5 min | short-run marginal |

### 3.5 The Embodied Carbon of Computing Hardware

#### 3.5.1 The Share of Manufacture

Gupta et al. (2021) moved the attention of computer architecture from the energy of use to the carbon of manufacture {txt}. From corporate sustainability reports they found that hardware manufacture and infrastructure, not operational energy, dominate the footprint of computing:

- **Apple.** "Manufacturing accounts for 74% of total emissions, and hardware use accounts for 19%"; the hardware life cycle (manufacture, transport, use, recycling) is "over 98%" of the total; integrated circuits are about 33% of Apple's total output {txt}.
- **The iPhone.** The share of manufacture in an iPhone's footprint rose "from 49% for the iPhone 3GS to 86% for the iPhone 11" {txt}.
- **Facebook in 2019.** Capital and supply-chain emissions were 23 times its operational emissions {txt}. That ratio rests on market-based accounting of operational electricity (renewable purchases), and a location-based account would give a smaller one (an inference from §3.2.2).
- **The fab.** Energy produces "over 63% of the emissions from manufacturing 12-inch wafers at TSMC", and "nearly 30%" is from PFCs, chemicals and gases {txt}. A 3 nm fab is projected to consume "up to 7.7 billion kilowatt-hours annually" {txt}.

The paper's operational examples use a grid of 380 gCO2/kWh for the United States {txt}.

*Remark.* The roughly 30% of a wafer's emissions that come from process gases are not energy. An account that books embodied impact as *embodied energy × a grid factor* omits them at any grid factor. This bears directly on `overheads.hpp`, which books the stage *embodied* in joules (§3.11).

#### 3.5.2 The ACT Model and Its Parameters

ACT (Gupta et al. 2022) models the embodied carbon of a system on chip from its area, process node and fab. Its repository (`facebookresearch/ACT`, read this session) states the model and carries its parameters {txt}:

$$E_{\mathrm{SoC}} = \frac{\mathrm{Area}\,\left(\mathrm{CI}_{\mathrm{fab}}\cdot\mathrm{EPA} + \mathrm{GPA} + \mathrm{MPA}\right)}{Y}.$$

The terms are:

- EPA, the fab's energy per unit area;
- CI_fab, the carbon intensity of the fab's electricity;
- GPA, the emissions of process gases per area, after a declared abatement;
- MPA, the emissions of procuring materials per area;
- Y, the yield (the examples use 0.87 to 0.92).

Memory and storage are given per gigabyte. The repository's licence is "Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0)" {txt}.

| Node | EPA (kWh/cm²) | GPA, 95% abatement (g/cm²) | GPA, 99% abatement (g/cm²) | MPA (g/cm²) | imec "netzero" (kg/cm²) | imec "ap_model" (kg/cm²) |
|---|---|---|---|---|---|---|
| 28 nm | 0.90 | 175 | 100 | 500 | 0.91 | 3.59 |
| 20 nm | 1.20 | 190 | 110 | 500 | 0.91 | 3.61 |
| 14 nm | 1.20 | 200 | 125 | 500 | 0.97 | 3.80 |
| 10 nm | 1.475 | 240 | 150 | 500 | 1.09 | 4.27 |
| 8 nm | 1.52 | 240 | 150 | 500 | — | — |
| 7 nm | 2.15 | 350 | 200 | 500 | 1.44 | 5.48 (EUV 4.94) |
| 5 nm | 2.75 | 430 | 225 | 500 | 1.54 | 5.73 |
| 3 nm | 3.25 | 470 | 275 | 500 | 1.75 | 6.40 |

All values were read from the repository's parameter files {txt}. The two imec-attributed columns differ by a factor of 3.7 to 3.9 at every node. The files read do not say what boundary each column draws, and imec's sources were not read.

Memory and storage, also from the repository {txt}:

| Kind | Embodied carbon (g/GB) |
|---|---|
| DDR3, 50 nm | 600 |
| DDR3, 40 nm | 315 |
| DDR3, 30 nm | 230 |
| LPDDR3, 30 nm | 201 |
| LPDDR3, 20 nm | 184 |
| LPDDR2, 20 nm | 159 |
| LPDDR4 | 48 |
| DDR4, 10 nm | 65 |
| NAND, 30 nm | 31 |
| NAND, 20 nm | 15 |
| NAND, 10 nm | 10 |
| TLC, 1z | 5.6 |
| TLC, V3 | 6.3 |

The repository's operational model takes one yearly intensity per region, from Ember. Its example of hourly operational carbon reads EIA-930's consumption-based hourly CO2 in lb/kWh and converts it at 453.59237 g/lb, noting that this is combustion CO2, unlike Ember's lifecycle CO2e {txt}. Its own table of source intensities matches §3.3.3's lifecycle column except for solar (41 g/kWh) {txt}.

*An illustration, not a datum.* At 7 nm, with the 95% abatement and a declared CI_fab of 0.5 kg/kWh:

- per unit area, (2.15 × 500 + 350 + 500)/0.875 ≈ 2,200 g/cm²;
- per cm² of die, about 2.2 kg CO2e;
- that is about 1.5 times imec's "netzero" figure and 0.4 times its "ap_model" figure.

CI_fab is this survey's declaration (grade C), chosen only to show the arithmetic.

*Caveat on the licence.* ACT's parameter files are CC BY-NC 4.0. The infrastructure is MIT-licensed, and its derived products may be used commercially. The files must therefore not be vendored into the repository. The infrastructure may cite ACT's published figures (from the ISCA paper) as grade-B figures with their passages, and may write its own model of the same form.

#### 3.5.3 Life-Cycle Assessments of Chips and Devices

**The fab.**

- Boyd (2012) is the standard monograph on the LCA of semiconductors. It treats logic and memory by node, with process energy, gases and chemicals {mem}.
- Garcia Bardon et al. (2020) at imec added an environmental score to design–technology co-optimisation. Their figures for energy, water and greenhouse gases per wafer run from node iN28 to iN3 and rise with each node {abs}.
- Pirson et al. (2023) reviewed 27 sources on IC production {abs}. They found that the footprint per cm² of silicon has risen below 0.13 µm, without the fall from 1980–2010 values that efficiency gains might suggest. Silicon area produced grows by about 3.6% a year {abs}.

**Products.**

- Teehan and Kandlikar (2013) compared the embodied emissions of desktops, laptops, tablets and other electronics. They found integrated circuits the largest and the least certain contributor {mem}.
- Clément, Jacquemotte and Hilty (2020) traced the variation among LCAs of smartphones and tablets to scope, data and method, not to the products {mem}.
- Pirson and Bol (2021) built a parametric, bottom-up, cradle-to-gate model for IoT edge devices {abs}:
  - footprints vary by more than 150 times between simple and complex devices;
  - edge devices were projected at 22–562 MtCO2eq a year in 2027;
  - bottom-up estimates that truncate the bill of materials undershoot.

  This matters for design §10.

**Tools and systems.**

- Kline et al. (2019, GreenChip) combined embodied and operational carbon of a computing system into a break-even analysis {mem}.
- Tannu and Nair (2023) argued that the embodied carbon of SSDs exceeds that of HDDs per byte by a wide margin, and makes storage a large share of a server's embodied carbon {mem}.
- Switzer et al. (2023, Junkyard Computing) showed that discarded smartphones reused as servers can have a lower total footprint than new servers, because their embodied carbon is already spent {mem}.
- Li et al. (2023) estimated the operational and embodied carbon of HPC systems {mem}.
- Acun et al. (2023, Carbon Explorer) designed data centres for 24/7 carbon-free operation by trading renewable investment, storage and scheduling against embodied carbon {mem}.

**Vendors' reports.** Apple publishes product environmental reports from ISO 14040/14044 LCAs {mem}. Dell's product carbon footprints use a streamlined model, the PAIA tool developed with MIT, which reports a central value with a range {mem}. Neither method's documents were read this session; both are [M].

#### 3.5.4 Uncertainty in Embodied Carbon

Embodied figures are uncertain in at least four ways:

1. **Boundary.** Cradle to gate or to grave; packaging, transport, facilities and fab construction included or not. This is what makes the imec columns in §3.5.2 differ.
2. **The fab's electricity.** CI_fab ranges from a coal-heavy grid to contracted renewables, a factor of up to 30 (Gupta et al. 2021: green energy "up to 30× fewer GHG emissions") {txt}.
3. **Gases.** These depend on the abatement assumed (95% against 99% abatement differ by up to 1.8 times in GPA) {txt}.
4. **Yield and die area.** These are seldom published for commercial devices.

Allocation over a device's life then adds the uncertainty of its lifetime and utilisation. These enter linearly in the SCI's M = TE·TiR/EL·RR/ToR and in `overheads.hpp`'s spread over results.

No source read gives embodied carbon as an interval with a stated coverage. The vendors' ranges are model ranges, and ACT is deterministic. The infrastructure's intervals with grades (design §7.1) are therefore a contribution, not a borrowing. Each parameter of the ACT form is monotone increasing in the embodied total (area, EPA, CI_fab, GPA, MPA increasing; Y decreasing), so the two-corner exactness of `overheads.hpp` carries over to it.

### 3.6 The Energy and Water of Data Centres

#### 3.6.1 Energy

Masanet et al. (2020) recalibrated global data-centre energy use. They estimated data centres at "around 1% of worldwide electricity use" and found growth "more modest" than extrapolations from demand for services, because of efficiency gains {abs}. From memory: 205 TWh in 2018, about 6% more than in 2010, against a rise of about 550% in compute instances {mem}. Mytton and Ashtine (2022) reviewed the sources of published estimates of data-centre energy {abs: title only}. From memory, they found that many estimates rest on a few underlying sources and models, with assumptions often undisclosed {mem}.

For the United States, Siddik, Shehabi and Marston (2021) estimated data centres at about 1.8% of national electricity and about 0.5% of national greenhouse gas emissions {abs}. Lei and Masanet (2022) estimated climate- and technology-specific PUE and WUE for US data centres by a hybrid statistical and thermodynamic model {abs: title}. Their figures were not read.

**Metrics of The Green Grid.**

- **PUE** is the ratio of a facility's total energy to the energy delivered to its IT equipment (≥ 1; standardised as ISO/IEC 30134-2) {mem}.
- **WUE** is "annual site water usage" in litres divided by IT equipment energy in kWh (The Green Grid's White Paper #35, March 2011, [S] via secondary pages). WUE_source adds the water consumed in generating the electricity (ISO/IEC 30134-9) {mem}.
- **CUE** is the CO2 of the facility's total energy per kWh of IT energy, equal to the grid factor times PUE {mem}.

PUE multiplies the electrical stages in `overheads.hpp` {txt}, as the SCI asks (§3.2.4) {txt}. PUE depends on climate, load and season, so an annual PUE applied to an hour is a factor of grade C.

#### 3.6.2 Water

Mytton (2021) set out data-centre water as direct (cooling, on site) and indirect (in the generation of the electricity) {abs}:

- data centres' water is "in some cases 57% sourced from potable water";
- US data centres were estimated to consume 1.7 billion litres a day, against a US total of 1,218 billion litres a day;
- "less than a third of data centre operators" measure water consumption.

Siddik, Shehabi and Marston (2021) found {abs}:

- one fifth of US data-centre servers' direct water footprint drawn from moderately or highly water-stressed watersheds;
- nearly half of servers powered, in part, from power plants in water-stressed regions.

**Indirect water** is the water intensity of electricity. Macknick et al. (2012) reviewed operational water *consumption* and *withdrawal* factors by generating technology and cooling system {abs: title}. Withdrawal is water taken and returned. Consumption is water evaporated or otherwise not returned {mem}. Their factors span orders of magnitude between, for example, once-through cooled thermal plants (large withdrawal) and wind or photovoltaics (near zero) {mem}. The water of electricity therefore depends on the generating mix at the place and hour, as carbon does. It can be computed from the same generation series (EIA-930, ENTSO-E) with declared factors per technology. Evaporation from hydropower reservoirs is a contested term that some reviews include and others omit {mem}.

*Caveat.* No source in §3.3.4 publishes water intensity. A water account for the platform needs:

- a site WUE (declared or measured);
- a generation mix;
- factors per technology (grade C for a particular plant);
- a statement of whether withdrawal or consumption is meant.

Design §6.2's water term needs all four.

### 3.7 Tools That Estimate the Carbon of Computation

#### 3.7.1 The Tools

| Tool | Energy | Carbon intensity | Embodied | Kind of record |
|---|---|---|---|---|
| Green Algorithms (Lannelongue, Grealey and Inouye 2021) | modelled: runtime × (cores × power per core × usage + memory × power per GB) × PUE × a multiplicative factor for repeated runs {mem} | by country or cloud region, annual average {mem} | no | online calculator and framework {abs}; the site carries a CC BY 4.0 badge {txt} |
| CodeCarbon | measured where counters exist (RAPL on Linux, EMI on Windows 11, NVML for GPUs), otherwise "A CPU model's catalogue TDP scaled by CPU load" or half the TDP {txt} | in order: a cloud region's table; "Live grid intensity from Electricity Maps" with a token, or NESO's for Great Britain; regional tables (eGRID2023 by state in the US; provincial factors in China); a country's value from Our World in Data, which is Ember's lifecycle intensity, most recent year; otherwise "The 475 gCO₂eq/kWh world average" from the IEA {txt} | no | Python library, MIT licence {txt} |
| carbontracker (Anthony, Kanding and Selvan 2020) | measured (RAPL, NVML) {mem} | live where an API exists (Great Britain, Denmark), otherwise a default {mem} | no | Python library; predicts a training run's total from its first epochs {abs} |
| experiment-impact-tracker (Henderson et al. 2020) | measured, with "realtime energy consumption" and standardised online appendices {abs} | regional {mem} | no | Python library and a leaderboard {abs} |
| ML CO2 Impact (Lacoste et al. 2019) | modelled from hardware, time and provider {abs} | by provider's region {abs} | no | web calculator {abs} |

Bannour et al. (2021) compared six of these tools on the same NLP workloads {abs}; they are the source in which to read how far apart the tools' estimates fall {mem}. Bouza, Bugeau and Lannelongue (2023) gave a guide to estimating the carbon of training a deep model and reviewed the tools {abs}. Lannelongue and Inouye (2023) set out the method of estimation as a primer {abs: title}, and the GREENER principles (Lannelongue et al. 2023) state what environmentally sustainable computational science should report {abs: title}. Applications include bioinformatics (Grealey et al. 2022) and medical image analysis (Selvan et al. 2022) {abs: title}.

#### 3.7.2 Studies of Machine Learning

- **Strubell, Ganesh and McCallum (2019)** estimated the energy and carbon of training NLP models, including a neural architecture search, and drew public attention to the subject {mem}.
- **Schwartz et al. (2020, *Green AI*)** asked that efficiency be reported beside accuracy {mem}.
- **Patterson et al. (2021)** made four points {abs}:
  - sparse networks can use less than a tenth of the energy of dense ones;
  - the CO2e of a training run varies by about 5 to 10 times with the data centre's location and energy mix;
  - cloud data centres can be about 1.4 to 2 times more energy-efficient than typical ones;
  - accelerators designed for ML can be about 2 to 5 times more effective than off-the-shelf systems.
- **Patterson et al. (2022)** made three points {abs}:
  - four practices can reduce the energy of training by up to 100 times and its CO2e by up to 1,000 times;
  - ML was under 15% of Google's total energy over three years;
  - published estimates for papers that did not report emissions were off by 100 to 100,000 times.
- **Luccioni, Viguier and Ligozat (2022)** estimated BLOOM's final training {abs}:
  - 24.7 t CO2eq counting dynamic power consumption only;
  - 50.5 t accounting for "all processes ranging from equipment manufacturing to energy-based operational consumption".

  The difference, about a factor of two, is the case for the platform's eleven stages in miniature.
- **Dodge et al. (2022)** proposed measuring operational software carbon intensity "by using location-based and time-specific marginal emissions data per energy unit" on Azure {abs}. They confirmed that region choice has the largest effect, found that time of day matters, and evaluated pausing above a marginal threshold.

#### 3.7.3 Omissions of the Tools

Read against the platform's account (design §6), the tools share five limits:

1. **Scope.** They book the chip's energy (CPU, GPU, sometimes DRAM), with PUE as an optional multiplier (CodeCarbon's default PUE is 1.0, "meaning no overhead assumed" {txt}). They do not book the readout, control, cooling beyond PUE, consumables, verification or the idle between results.
2. **Counters.** RAPL and NVML report package- or board-level power, not the energy of one process on a shared machine. Process attribution is modelled. When counters are absent, TDP × load or half the TDP is a declaration, not a measurement.
3. **Factors.** They take an annual country average, mostly. CodeCarbon's country values are lifecycle CO2eq (Ember via Our World in Data), its US regional values eGRID's, its live values Electricity Maps' consumption-based signal, and its fallback the IEA's world average, all within one tool. "Nothing in the output states which case applied to `C`" {txt}. This is precisely the loss of provenance that design §6.5 forbids.
4. **Embodied carbon.** None of the five tools books it. Luccioni et al. (2022) and the SCI (§3.2.4) do, by hand.
5. **Uncertainty.** None reports an interval. A result booked at 475 g/kWh because the place was unknown is printed as precisely as one booked from a live signal.

*Remark.* CodeCarbon also derives water consumption from the post-PUE energy {txt}. The method was not read further, and the factors behind it are not known to this survey.

### 3.8 Carbon-Aware Scheduling

#### 3.8.1 Shifting in Time and Space

Wiesner et al. (2021) studied the temporal shifting of delay-tolerant workloads under the average intensity of four grids in 2020, from Electricity Maps (accessed 21 September 2021) {txt}:

- **Weekends.** Intensity falls at weekends: in Germany by 25.9% (328.7 to 243.7 gCO2/kWh), in Great Britain by 20.7%, in France by 22.2% and in California by 6.2% {txt}.
- **A window of ±8 hours.** At a forecast error of 5%, shifting saves 4.1% in France, 7.4% in Great Britain, 11.2% in Germany and 33.7% in California {txt}.
- **A window of ±6 hours.** California saves 13.1% {txt}.
- **Working hours.** Within constraints of working hours, savings are about 5% {txt}.

Radovanović et al. (2023) described Google's Carbon-Intelligent Compute Management system, in production {abs}:

- it forecasts the next day's carbon intensity;
- for temporally flexible workloads, it caps each cluster's hourly capacity by "Virtual Capacity Curves" while ensuring that the flexible work completes within the day.

Sukprasert et al. (2024) asked what temporal and spatial shifting can achieve across 123 regions {abs}:

- the practical upper bounds on reduction are limited;
- simple policies capture most of what is possible;
- the benefit decreases as grids decarbonise.

CarbonScaler (Hanafy et al. 2023) scales elastic batch workloads up when intensity is low and down when it is high. It reports 51% carbon savings over carbon-agnostic execution and 37% over suspend–resume policies {abs}. Ecovisor (Souza et al. 2023) gives applications a virtual energy system, with visibility of the grid's intensity, local renewables and a battery {mem}. Carbon Explorer (Acun et al. 2023) designs a data centre's renewable supply, storage and scheduling together against operational and embodied carbon {mem}.

#### 3.8.2 Marginal or Average: The Controversy

Which signal should a scheduler follow?

**For the marginal.** The argument is consequential. Moving load to an hour changes the output of whichever plant follows load at that hour. The average at that hour does not measure that change, so a scheduler following the average may move load to hours whose marginal plant is fossil even when the average is low. Dodge et al. (2022) adopt "location-based and time-specific marginal emissions data" for this reason {abs}, and the GHG Protocol reserves marginal factors for "avoided emissions analyses" (§3.2.2) {txt}.

**Against the short-run marginal.** Two objections run in parallel:

1. **Practice.** Wiesner et al. (2021): "After reviewing marginal data provided by electricityMap, we consider marginal carbon intensity to be no practical signal for demand management at this point due to high uncertainties". They note that Google's system also uses average intensity {txt}.
2. **Principle.** Gagnon and Cole (2022) argue that both the short-run marginal and the average "neglect how changes in electricity demand can influence the structural evolution of the grid (the building and retiring of capital assets, such as generators)". In their modelling the long-run marginal emission rate "can outperform the other two metrics at anticipating the emissions induced by a range of interventions" {abs}. Gagnon et al. (2022) state in their title that "Short-run marginal emission rates omit important impacts of electric-sector interventions" {abs: title}.

**Observability.** Marginal rates are not observed. Each provider estimates them by its own regression or dispatch model, and the methods are not fully public (§3.3.1, §3.4.6). Their values cannot be cached under WattTime's terms (§3.4.6). Hourly marginal data from Electricity Maps are not open to general users (§3.4.5).

**The standards.** The SCI admits short-run marginal, long-run marginal or average (§3.2.4) {txt}. The proposed revision of Scope 2 moves the location-based method toward hourly, consumption-based averages (§3.2.2) {txt}.

*Assessment.* For an account (what did this result cost?), the hourly consumption-based average is the attributional quantity, consistent with the GHG Protocol and admitted by the SCI. For a decision (when and where should this run be made?), the marginal is the consequential quantity. The short-run marginal answers for a single job on a fixed fleet. The long-run marginal answers for a platform whose aggregate demand changes what is built. Because the marginal cannot be observed or cached openly, the infrastructure can hold it only as a declared reading beside the average, never in its place.

#### 3.8.3 The Minimum over a Window

Design §6.3 books operational carbon for a start time chosen within a window W, as the minimum over W. This is the quantity Wiesner et al. (2021) and Radovanović et al. (2023) exploit. Two remarks follow.

**Exactness.** The minimum preserves the two-corner exactness. Each stage's energy is non-negative and enters linearly. The carbon of a fixed start time is therefore monotone in every energy and in every hour's intensity, and a minimum of monotone functions is monotone. The lower corner of every interval gives the lower bound of the minimum, and the upper corner the upper bound.

**What the minimum assumes.** It assumes a forecast as good as hindsight. Wiesner et al. model a forecast error of 5% {txt}, and Radovanović et al. schedule on day-ahead forecasts {abs}. A minimum booked from the realised series is an optimistic bound on what scheduling achieves. An account should therefore report:

- the carbon at the start actually taken;
- the minimum over W, as the attainable bound;
- the forecast, if one was used.

Of these, only the first is the result's carbon.

### 3.9 Materials, Consumables and the End of Life

#### 3.9.1 Critical Raw Materials

The European Commission's page on critical raw materials states that the fifth list, of 2023, holds 34 critical raw materials {txt}. Copper and nickel "do not meet the CRM thresholds but are included on the CRM list as strategic raw materials" {txt}. The list appears as Annex II of the proposal COM(2023) 160 and passed into the Critical Raw Materials Act, Regulation (EU) 2024/1252 {txt}. The page states that "The Commission is committed to updating the list at least every 3 years" {txt}.

`materials.hpp` holds the 34 entries of the Regulation's Annex II, Section 1 {txt}. They agree one for one with the 34 the Commission's page names, with two adaptations:

- "bauxite" is entered as "aluminium" (the Regulation's "bauxite/alumina/aluminium", as the header says);
- "nickel" is entered as "nickel (battery grade)".

The header guards against confusing "silicon metal" with silicone {txt}.

Criticality is an economic and supply-risk classification of the European Union, not an environmental impact. It belongs among the platform's marks, not in its carbon or water account, which is how `materials.hpp` treats it. A next list is due by the Regulation's three-year cycle {mem}; the mark should carry the list's year.

#### 3.9.2 Consumables and the Background Databases of LCA

Chemical, molecular and biological substrates consume reagents per run: a BZ medium's malonic acid and bromate, DNA strands, culture media, microfluidic chips. The design books their impacts through industrial ecology's `lca` (design §6.2). That needs a background inventory, and the licence of the inventory decides what the infrastructure may keep and publish.

- **ecoinvent.** Licensed. ecoinvent's support FAQ (published 27 September 2023, read this session) states: "It is allowed to share Calculated Data with third parties (=non-license holders) statically", and "It is not allowed to share the results of calculations with third parties in an automated way". A "tool" "could be any software tool, Software as a Service (SaaS) platform, or web-based tool" {txt}. The EULA itself (at `ecoinvent.org/gdpr-eula/`, per the FAQ) was not read. A search summary quotes a version: "Licensee is not entitled … to publish or otherwise disclose, internally for own use or externally to third parties, any translating or extracting of the Licensed Data" ([S]). *Verdict.* ecoinvent data may not enter the data library's cache for general use, and results computed from them may not be served by the API or a work's page, which are tools in the FAQ's sense. A person holding a licence may compute with them locally and publish static results.
- **The Federal LCA Commons and USLCI.** The Commons' Data Submission Handbook (read this session) states that "datasets submitted to the LCA Commons should be placed in the public domain under the terms of the" CC0 1.0 Universal licence, and "For USLCI data submissions and data use, please review the legal code of the CC0 1.0 Universal license" {txt}. It also refers to a "Data Use Disclaimer Agreement" and a "Data Provider's Content License Agreement", whose terms were not read {txt}. *Verdict.* Cache, derive and redistribute, subject to the two agreements, which must be read before adoption. This is the open background the industrial ecology domain's README names as a candidate {txt}.
- **Agribalyse.** ADEME's French database of food and agricultural LCIs. According to a search summary of its documentation and of data.gouv.fr, it is published under Etalab's *Licence Ouverte* (version 2.0, compatible with CC BY), with attribution of source and date, *except* for the ecoinvent processes it embeds, which require an ecoinvent licence ([S]). It holds few of the processes a laboratory substrate consumes {mem}.
- **openLCA Nexus.** A repository of free and licensed databases for openLCA, each under its own terms {mem}.

**Uncertainty.** `lca.hpp` propagates uncertainty by Monte Carlo on lognormal coefficients with a geometric standard deviation, after ecoinvent's guideline (Weidema et al. 2013), and gives elasticities and structural paths {txt}. It does not propagate intervals. Its impact h = C·B·A⁻¹·f is monotone in the coefficients of A only while A⁻¹ ≥ 0, and in B and C only while they are non-negative. Substitution, which credits avoided products by negative entries, or a negative characterisation factor (biogenic uptake) breaks the monotonicity. The two-corner exactness of design §6.3 then fails (§3.11).

**Water and materials in LCA.** The background databases carry water flows and mineral resource use per process. Their characterisation (for example AWARE for water scarcity, or abiotic depletion for minerals) is a choice of method in the sense of ISO 14044 {mem}. The platform's water term (§3.6.2) and its material marks (§3.9.1) are thus two views of quantities an LCA would also give: one physical and direct, one characterised.

#### 3.9.3 The End of Life

The Global E-waste Monitor 2024, from ITU and UNITAR, reports that "A record 62 million tonnes (Mt) of e-waste was produced in 2022". "less than one quarter (22.3%)" was documented as properly collected and recycled, and the total is "on track to reach 82 million tonnes by 2030" {txt} (the Monitor's page; the report itself and its licence not read). The report's authorship (Baldé et al.) is [M].

LCAs of electronics often model the end of life with credits for recovered metals {mem}. Credits are negative entries and bring the monotonicity problem of §3.9.2. The design's rule (design §6.2) is the right default when nothing is declared: an end of life that is not declared is *missing*, "never nought". When it is declared, the burden and any credit should be booked as two separate lines, each with its interval, so that each stays monotone. ISO 14044's hierarchy (§3.2.1) makes the credit a choice of the declared method.

### 3.10 Rebound, System Effects and the Energy of Networks

#### 3.10.1 Rebound

An efficiency gain lowers the cost of a service and can raise its use. When the rise outweighs the saving, the result is Jevons' paradox, or "backfire". Sorrell (2009) reviewed the evidence for backfire from improved energy efficiency {mem}. For ICT:

- Gossart (2015) reviewed rebound effects and ICT {mem}.
- Horner, Shehabi and Azevedo (2016) found the indirect energy effects of ICT (substitution, rebound, induced demand) large and poorly bounded, the "known unknowns" of their title {abs: title}.
- Lange, Pohl and Santarius (2020) concluded that digitalisation has so far raised energy demand rather than lowered it, because effects of rebound and of growth outweigh those of efficiency and substitution {mem}.
- Freitag et al. (2021) estimated ICT at 1.8–2.8% of global greenhouse gas emissions, or 2.1–3.9% once the truncation of supply chains is adjusted for {abs}. They criticised projections that assume efficiency will hold emissions flat while demand grows {mem}.

For the platform, rebound is a property of the system, not of a result. An account per result cannot show that cheaper results will be bought in greater number. A claim that a substrate "saves" carbon is therefore a claim about a result, which must not be read as a claim about the sector. Design §6 should say so where it reports a verdict per result (§3.13).

#### 3.10.2 The ICT Sector's Footprint

The sector's estimates disagree by more than their stated uncertainties:

- Malmodin and Lundén (2018) found the footprints of ICT and of entertainment and media shrinking from 2010 to 2015 {abs}.
- Andrae and Edler (2015) projected, in their worst case, communication technology at 51% of global electricity in 2030 and up to 23% of greenhouse gas emissions {abs}.
- Belkhir and Elmeligi (2018) projected ICT's share of global emissions to rise steeply to 2040 {mem}.

Freitag et al. (2021) trace the disagreement to boundaries, data and assumptions about efficiency {mem}. Mytton and Ashtine (2022) do the same for data centres (§3.6.1) {mem}.

#### 3.10.3 The Energy of Networks per Bit

Aslan et al. (2018) estimated the electricity intensity of transmission over the Internet's core and fixed-line access networks at 0.06 kWh/GB for 2015. They found it halving about every two years since 2000 {abs}.

Coroama and Hilty (2014) reviewed the methods behind estimates that span orders of magnitude {mem}, and Schien and Preist (2014) set out the approaches {mem}. Both stress three distinctions:

- **Top-down against bottom-up.** Some estimates divide a network's total energy by its traffic; others build up from the devices.
- **Attributional against consequential.** The energy of a network's equipment depends little on its load in the short run. An average per bit is therefore an allocation of a largely fixed burden, not the energy an additional bit causes.
- **The boundary.** Core, access, customer premises and end devices.

The same distinction between average and marginal as in §3.8.2 applies.

**The edge.** Low-power wide-area networks are the edge's medium. Casals et al. (2017) modelled the energy of a LoRaWAN end device: current per state, message duration by spreading factor, acknowledgements {mem}. A device with a 2400 mAh battery lasts about one year sending a message every five minutes, and at most about six years as messages become rare {abs}. That is the device's side. The gateway's and the network server's energy are shared infrastructure, attributed per message only by an allocation.

*Remark for design §10.* A communication stage per result has two parts of different kinds:

1. the radio of the device, measurable and causal (grade A or B);
2. a share of the network, an allocated average (grade C, carrying its year, since Aslan's halving time makes a figure several years old wrong by a factor of several).

### 3.11 Insufficiency in the Infrastructure

The repository was read where the design touches it (§3.1). Against the account of design §6, it lacks the following.

1. **No product of the grid's carbon intensity.** The data library has no product of intensity by place and hour, and no reader of Ember, NESO or EIA-930. The design names the product (design §6.4); none of it exists.
2. **No record of the kind of factor.** Nothing in `overheads.hpp` or `lca.hpp` records the kind of a grid factor: direct or lifecycle; production or consumption; average, short-run marginal or long-run marginal; and the year, place and resolution. Without that record, two accounts cannot be compared (§3.3.3, Remark).
3. **Embodied impact is booked in joules.** The stage *embodied* in `overheads.hpp` is (fabrication energy + materials energy) per result {txt}. Carbon multiplied from it by a grid factor would miss the process gases, about 30% of a wafer's emissions (§3.5.1) {txt}, and would apply the *use* site's grid to the *fab's* energy. Embodied carbon must be a figure of its own in CO2e, not derived from embodied energy.
4. **No water.** Nothing books water: no site WUE, no water intensity of generation, and no distinction between withdrawal and consumption (§3.6.2).
5. **`lca` has no intervals.** It propagates uncertainty by Monte Carlo on lognormals {txt}, not by the intervals and grades the design requires. Its result is monotone, and so exact at two corners, only without substitution credits and without negative characterisation factors (§3.9.2). Neither condition is checked.
6. **No open background inventory.** The industrial ecology domain holds the method but no data for consumables; its README names an open background as a candidate {txt}. ecoinvent cannot serve a tool's results (§3.9.2).
7. **No stage of communication.** The eleven stages have none (design §10; Gate C). `memory_io` is not a network.
8. **No written form of impact.** `noetarium.impact/1` (design §6.5) does not exist, and no schema carries a factor's kind, grade, source, licence and date of reading.
9. **Criticality has no year.** The list in `materials.hpp` is the 2023 list, as the Regulation adopted it. The mark carries no year, though the list is revised at least every three years (§3.9.1).

### 3.12 Insufficiency in the Field

1. **The marginal is unobservable and mostly closed.** Short-run marginal rates are estimated by models whose methods are not fully public. The open hourly signals (NESO, EIA-930) are averages, and WattTime's terms forbid keeping the marginal (§3.4.6). No open, cacheable, hourly marginal signal exists for the three regions of decision 5.
2. **Factors disagree by kind and are seldom labelled.** Direct and lifecycle values differ by tens of per cent for gas and by an order of magnitude for low-carbon grids (§3.3.3). Ember's lifecycle factors carry acknowledged biases (an older methane potential; bioenergy "very likely" underestimated) {txt}. Tools mix kinds within one run without saying so (§3.7.3).
3. **Embodied carbon has no common boundary.** imec-attributed figures for the same node differ by about four times (§3.5.2). LCAs of devices vary with scope more than with product (Clément et al. 2020) {mem}. Vendors' figures come from undisclosed or streamlined models.
4. **No standard carries uncertainty into a per-result figure.** The SCI defines none (§3.2.4). ISO 14044 asks for data quality but prescribes no propagation {mem}. Tools print point values (§3.7.3).
5. **Unconventional substrates have no LCAs.** No LCA was found for the reagents of a BZ reactor, oligonucleotide synthesis at the scales of DNA computing, culture media for biological substrates, or cryogens per result. This is an absence in what this survey read, not a proof that none exist.
6. **Data-centre water is scarcely measured.** Less than a third of operators measure it (Mytton 2021) {abs}. Water factors of generation are reviews with wide ranges (Macknick et al. 2012) {mem}.
7. **Network energy per bit is an allocation.** Averages per GB age quickly (halving about every two years; Aslan et al. 2018) {abs}. They are not marginal (§3.10.3).
8. **Rebound is outside every per-result standard.** It is real at the level of the sector and invisible at the level of a result (§3.10.1).

### 3.13 Consequences for the Design

Each item corrects or confirms a numbered section of the design record (`2026-12-12-emerging-computing-for-the-climate/design.md`) or of the idea record's Gate A as decided (its §6).

1. **§6.2, operational carbon (confirmed, with a default stated).** The default intensity I(ℓ, t) should be the *average*, location-based intensity, consumption-based where the source provides it, at the finest resolution available. This is attributional, consistent with the GHG Protocol's location-based method and admitted by the SCI (§3.2.2, §3.2.4, §3.8.2). A marginal intensity (short- or long-run), where a user supplies one, is a second, declared, *consequential* reading. It is reported beside the default and never replaces it, and it is never cached from a source whose terms forbid it (§3.4.6). Market-based instruments are excluded, as the SCI excludes them.
2. **§6.5, the written form (a correction).** `noetarium.impact/1` must record for every factor:
   - its kind: direct or lifecycle; production or consumption; average, short-run marginal or long-run marginal;
   - its greenhouse gases and the GWP horizon;
   - its place, period and resolution;
   - its source, the source's licence and the date the terms were read.

   Without these, an impact is not reproducible (§3.3.3, §3.12 item 2).
3. **§7.1, grades of factors (a rule to adopt).** A factor read from a dataset for the place and hour it describes is grade B. A factor carried to another place, hour or year (a national value for a region, an annual value for an hour, last year's value for this year) is grade C. A factor computed from generation by type with fuel factors from a review is grade C for the factors, even when the generation is grade B. The fallback of an unknown place (a world average) is grade C and must be marked as a fallback, not silently used (§3.7.3).
4. **§6.4 and Gate A decision 5, the first sources (confirmed, with an order).**
   - First, Ember's yearly and monthly data: CC BY 4.0; cache, derive and redistribute with attribution; global coverage; lifecycle, production-based.
   - Second, NESO's Carbon Intensity API: CC BY 4.0 with terms; cache within the rate limit; not as a rival service; half-hourly; direct CO2; imports included.
   - Third, EIA-930: public domain; hourly; balancing authorities; combustion CO2, production- and consumption-based.

   ENTSO-E is not used, as Gate A decided (no token). If later adopted, its generation series is kept for the infrastructure's own computation, and derived hourly factors are not published until the current list of data for free re-use is read and found to include actual generation per production type (§3.4.4). WattTime is excluded from the cache. Electricity Maps is not adopted until its current terms are read at the source (§3.4.5). The three adopted sources use three kinds of factor, so their values must not be pooled without the kind recorded (item 2).
5. **§6.2, embodied carbon (a correction).** Embodied carbon is booked as CO2e per device from graded assessments. It is not derived from the embodied energy of `overheads.hpp` times a grid factor, which omits the process gases and uses the wrong grid (§3.5.1, §3.11 item 3). The ACT form is monotone in its parameters and can be the model, its figures graded B from the ISCA paper's passages (§3.5.2).
6. **§6.2, ACT's licence (a correction).** ACT's parameter files are CC BY-NC 4.0 (§3.5.2). They must not be vendored into the MIT-licensed repository. The infrastructure writes its own model of the same form and cites published figures with their passages.
7. **§6.1, the SCI as a reporting form (a recommendation).** The SCI (ISO/IEC 21031:2024) is the nearest standard (§3.2.4). The account should report an SCI-compatible rate (O + M per R, location-based, PUE and provisioned hardware included). It should state where it goes further: consumables, water, materials, intervals and grades. Its allocation of embodied carbon should be stated in the SCI's terms (TiR/EL, RR/ToR) beside the utilisation form of `overheads.hpp`.
8. **§6.3, exactness (confirmed, with a caveat).** Exactness at two corners holds for operational and embodied carbon and for the minimum over the window (§3.8.3). It fails in `lca` when substitution credits or negative characterisation factors enter. Burdens and credits must then be booked as separate non-negative lines, each exact at its corners, and their difference reported as an interval computed from the corners crosswise (§3.9.2, §3.9.3).
9. **§6.3, the window (a refinement).** The minimum over W should be reported as an attainable bound beside the carbon at the start actually taken. If a forecast drove the choice, the forecast should be reported too. A minimum computed from the realised series assumes perfect foresight (§3.8.3).
10. **§6.2, water (a specification).** Water is the site's WUE (declared, grade C, unless measured), plus the water intensity of the electricity, computed from the same generation mix as carbon with per-technology factors (Macknick et al. 2012; grade C). The account must state whether withdrawal or consumption is meant (§3.6.2).
11. **§6.2, consumables (a constraint).** Consumables need an open background inventory. The Federal LCA Commons, USLCI among it (CC0 for submissions, subject to two agreements to be read), is the first candidate. ecoinvent cannot serve results through the API or a work's page (§3.9.2). Where no inventory exists for a reagent, the impact is missing, as a missing stage is (design §6.2).
12. **§6.2, the end of life (confirmed).** "Missing where nothing is declared, never nought" is right. A declared end of life books its burden and any recovery credit as separate lines (item 8).
13. **§10 and Gate C, communication (a recommendation).** Communication should become the twelfth stage. It has two parts of different grade: the device's radio, measured or modelled from the link's parameters (LoRaWAN after Casals et al. 2017; grade A or B); and an allocated share of the network per bit (grade C, with its year, given Aslan et al.'s halving time of about two years). The two must not be summed without their grades.
14. **§4 and §6, verdicts per result (a caveat to add).** A per-result verdict that a substrate emits less is not a claim that adopting it lowers the sector's emissions, because of rebound (§3.10.1). The workbench should say so where it shows verdicts.
15. **§6.2, materials (a refinement).** The critical-raw-material mark should carry the list's year (2023), since the list is revised at least every three years (§3.9.1).

### References for Part 3

Official pages and documents marked [V] were read on 12 December 2026 at the address given. A [V] attests the record, not every figure attributed to it in the text; the codes {txt}, {abs} and {mem} in the text say how each claim was obtained.

- ACT repository: facebookresearch/ACT, *Architectural Carbon Modeling Tool*, parameter files and examples; licence CC BY-NC 4.0. https://github.com/facebookresearch/ACT [V]
- Acun, B., Lee, B., Kazhamiaka, F., Maeng, K., Gupta, U., Chakkaravarthy, M., Brooks, D. and Wu, C.-J. (2023). Carbon Explorer: a holistic framework for designing carbon aware datacenters. *Proceedings of ASPLOS '23*, vol. 2, 118–132. https://doi.org/10.1145/3575693.3575754 [V]
- ADEME. AGRIBALYSE, published on data.gouv.fr under Etalab's Licence Ouverte 2.0, with ecoinvent processes excepted. https://www.data.gouv.fr/fr/datasets/agribalyse/ [S] (search summaries of the dataset's page and documentation)
- Andrae, A. and Edler, T. (2015). On global electricity usage of communication technology: trends to 2030. *Challenges* 6(1), 117–157. https://doi.org/10.3390/challe6010117 [V]
- Anthony, L. F. W., Kanding, B. and Selvan, R. (2020). Carbontracker: tracking and predicting the carbon footprint of training deep learning models. arXiv:2007.03051. https://arxiv.org/abs/2007.03051 [V]
- Aslan, J., Mayers, K., Koomey, J. G. and France, C. (2018). Electricity intensity of Internet data transmission: untangling the estimates. *Journal of Industrial Ecology* 22(4), 785–798. https://doi.org/10.1111/jiec.12630 [V]
- Baldé, C. P. et al. (2024). *The Global E-waste Monitor 2024*. ITU and UNITAR. Authorship and licence not verified. [M]
- Bannour, N., Ghannay, S., Névéol, A. and Ligozat, A.-L. (2021). Evaluating the carbon footprint of NLP methods: a survey and analysis of existing tools. *Proceedings of the Second Workshop on Simple and Efficient Natural Language Processing*, 11–21. https://doi.org/10.18653/v1/2021.sustainlp-1.2 [V]
- Belkhir, L. and Elmeligi, A. (2018). Assessing ICT global emissions footprint: trends to 2040 and recommendations. *Journal of Cleaner Production* 177, 448–463. https://doi.org/10.1016/j.jclepro.2017.12.239 [V]
- Bouza, L., Bugeau, A. and Lannelongue, L. (2023). How to estimate carbon footprint when training deep learning models? A guide and review. *Environmental Research Communications* 5(11), 115014. https://doi.org/10.1088/2515-7620/acf81b [V]
- Boyd, S. B. (2012). *Life-Cycle Assessment of Semiconductors*. Springer. https://doi.org/10.1007/978-1-4419-9988-7 [V]
- Carbon Intensity API (NESO, with Environmental Defense Fund Europe, WWF and the University of Oxford). Website and licence statement. https://carbonintensity.org.uk/ [V]
- Carbon Intensity API. Terms of Use (README). https://github.com/carbon-intensity/terms/ (redirected from http://terms.carbonintensity.org.uk) [V]
- Casals, L., Mir, B., Vidal, R. and Gomez, C. (2017). Modeling the energy performance of LoRaWAN. *Sensors* 17(10), 2364. https://doi.org/10.3390/s17102364 [V]
- Clément, L.-P. P.-V. P., Jacquemotte, Q. E. S. and Hilty, L. M. (2020). Sources of variation in life cycle assessments of smartphones and tablet computers. *Environmental Impact Assessment Review* 84, 106416. https://doi.org/10.1016/j.eiar.2020.106416 [V]
- CodeCarbon. *Methodology* (docs/explanation/methodology.md) and LICENSE (MIT; "Copyright (c) 2019 Mila, BCG Gamma, CometML, Haverford College"). https://github.com/mlco2/codecarbon [V]
- Coroama, V. C. and Hilty, L. M. (2014). Assessing Internet energy intensity: a review of methods and results. *Environmental Impact Assessment Review* 45, 63–68. https://doi.org/10.1016/j.eiar.2013.12.004 [V]
- de Chalendar, J. A., Taggart, J. and Benson, S. M. (2019). Tracking emissions in the US electricity system. *Proceedings of the National Academy of Sciences* 116(51), 25497–25502. https://doi.org/10.1073/pnas.1912950116 [V]
- Dodge, J., Prewitt, T., Tachet des Combes, R., Odmark, E., Schwartz, R., Strubell, E., Luccioni, A. S., Smith, N. A., DeCario, N. and Buchanan, W. (2022). Measuring the carbon intensity of AI in cloud instances. *2022 ACM Conference on Fairness, Accountability, and Transparency*, 1877–1894. https://doi.org/10.1145/3531146.3533234 [V]
- ecoinvent. End User License Agreement. https://ecoinvent.org/gdpr-eula/ (per the support article; not read). The clause quoted in §3.9.2 is from a search summary of copies of the EULA. [S]
- ecoinvent. Support article on the EULA: sharing calculated data (published 27 September 2023). https://support.ecoinvent.org/eula [V]
- Electricity Maps. electricitymaps-contrib (parsers and `config/defaults.yaml`; GNU AGPLv3). https://github.com/electricitymaps/electricitymaps-contrib [V]
- Electricity Maps. Terms of use, terms of service and datasets (pages returned HTTP 403 or 404 to this session's reader). https://www.electricitymaps.com/ [S] (via the Green Web Foundation's CO2.js documentation and search summaries)
- Ember. *Electricity data methodology*, v1.6. https://files.ember-energy.org/public-downloads/ember_electricity_data_methodology.pdf [V]
- Ember. *Yearly electricity data* and *Monthly electricity data* (licence: CC BY 4.0). https://ember-energy.org/data/yearly-electricity-data/ ; https://ember-energy.org/data/monthly-electricity-data/ [V]
- ENTSO-E (2018). *General Terms and Conditions for the Use of the ENTSO-E Transparency Platform*, approved by the Market Committee on 8 November 2018. https://eepublicdownloads.entsoe.eu/clean-documents/mc-documents/transparency-platform/ENTSOE_Transparency_Terms_Conditions.pdf [V]
- ENTSO-E (2022). *Personal Data Protection Policy, Transparency Platform*, last modified 24 February 2022. https://transparencyplatform.zendesk.com/hc/en-us/article_attachments/41837498327057 [V]
- ENTSO-E (2023). Terms of Use in force from 1 November 2023, and the *List of Data Available for Free Re-use* of 18 October 2023. Not read. [S] (Voltstack, below)
- ENTSO-E. *Electricity Market Transparency*. https://www.entsoe.eu/data/transparency-platform/ [V]
- ETSI ES 203 199. Methodology for environmental life cycle assessment (LCA) of ICT goods, networks and services. [M]
- European Commission. *Critical raw materials* (the 2023 list of 34; COM(2023) 160, Annex II; the Critical Raw Materials Act). https://single-market-economy.ec.europa.eu/sectors/raw-materials/areas-specific-interest/critical-raw-materials_en [V]
- European Union (2024). Regulation (EU) 2024/1252 establishing a framework for ensuring a secure and sustainable supply of critical raw materials (Critical Raw Materials Act), Annexes I and II. Official Journal L, 2024/1252. Not read this session; cited through the Commission's page and `materials.hpp`. [S]
- Federal LCA Commons. *Data Submission Handbook* (CC0 1.0 for submitted datasets; USLCI). https://flcac-admin.github.io/FLCAC-docs/datasubmissionhandbook [V]
- Freitag, C., Berners-Lee, M., Widdicks, K., Knowles, B., Blair, G. S. and Friday, A. (2021). The real climate and transformative impact of ICT: a critique of estimates, trends, and regulations. *Patterns* 2(9), 100340. https://doi.org/10.1016/j.patter.2021.100340 [V]
- Gagnon, P. and Cole, W. (2022). Planning for the evolution of the electric grid with a long-run marginal emission rate. *iScience* 25(3), 103915. https://doi.org/10.1016/j.isci.2022.103915 [V]
- Gagnon, P. J., Bistline, J. E. T., Alexander, M. H. and Cole, W. J. (2022). Short-run marginal emission rates omit important impacts of electric-sector interventions. *Proceedings of the National Academy of Sciences* 119(49), e2211624119. https://doi.org/10.1073/pnas.2211624119 [V]
- Garcia Bardon, M., Wuytens, P., Ragnarsson, L.-A., Mirabelli, G., Jang, D., Willems, G., Mallik, A., Spessot, A., Ryckaert, J. and Parvais, B. (2020). DTCO including sustainability: power-performance-area-cost-environmental score (PPACE) analysis for logic technologies. *2020 IEEE International Electron Devices Meeting (IEDM)*, 41.4.1–41.4.4. https://doi.org/10.1109/IEDM13553.2020.9372004 [V]
- GHG Protocol (2011). *Product Life Cycle Accounting and Reporting Standard*. World Resources Institute and WBCSD. [M]
- GHG Protocol (2015). *Scope 2 Guidance: An amendment to the GHG Protocol Corporate Standard*. https://ghgprotocol.org/sites/default/files/2023-03/Scope%202%20Guidance.pdf [V]
- GHG Protocol (2017). *ICT Sector Guidance built on the GHG Protocol Product Life Cycle Accounting and Reporting Standard*, Carbon Trust and GeSI (described on the page of guidance built on the GHG Protocol; text not read). https://ghgprotocol.org/guidance-built-ghg-protocol [V]
- GHG Protocol (2025). *Upcoming Scope 2 public consultation: overview of revisions* (29 September 2025) and the Scope 2 Guidance page (consultation 20 October 2025 to 31 January 2026). https://ghgprotocol.org/blog/upcoming-scope-2-public-consultation-overview-revisions ; https://ghgprotocol.org/scope-2-guidance [V]
- GHG Protocol (2026). *Scope 2 Public Consultation: Summary of Feedback*, 29 July 2026. https://ghgprotocol.org/sites/default/files/2026-07/S2-PublicConsultationSummaryofFeedback-2026.07.29.pdf [S] (read through a search summary)
- Gibon, T. et al. (2022). UNECE life-cycle assessment of electricity sources, cited by Ember's methodology v1.6 as "Gibon et al. 2022 (UNECE)" for lifecycle factors by REMIND region for 2020; the title was not read. [S]
- Global E-waste Monitor 2024 (ITU and UNITAR). Page of the report. https://ewastemonitor.info/the-global-e-waste-monitor-2024/ [V]
- Gossart, C. (2015). Rebound effects and ICT: a review of the literature. In Hilty and Aebischer (eds), *ICT Innovations for Sustainability*, 435–448. https://doi.org/10.1007/978-3-319-09228-7_26 [V]
- Grealey, J., Lannelongue, L., Saw, W.-Y., Marten, J., Méric, G., Ruiz-Carmona, S. and Inouye, M. (2022). The carbon footprint of bioinformatics. *Molecular Biology and Evolution* 39(3), msac034. https://doi.org/10.1093/molbev/msac034 [V]
- Green Algorithms. Calculator website (a CC BY 4.0 badge in the footer). https://green-algorithms.org/ [V]
- Green Web Foundation. CO2.js documentation: *Electricity Maps* data (annual data republished under ODbL). https://developers.thegreenwebfoundation.org/co2js/data/electricity-maps/ [V] (the secondary source for Electricity Maps' licence)
- Gupta, U., Elgamal, M., Hills, G., Wei, G.-Y., Lee, H.-H. S., Brooks, D. and Wu, C.-J. (2022). ACT: designing sustainable computer systems with an architectural carbon modeling tool. *Proceedings of the 49th Annual International Symposium on Computer Architecture (ISCA '22)*, 784–799. https://doi.org/10.1145/3470496.3527408 [V] (Crossref gives the title as "ACT"; the subtitle is {mem})
- Gupta, U., Kim, Y. G., Lee, S., Tse, J., Lee, H.-H. S., Wei, G.-Y., Brooks, D. and Wu, C.-J. (2021). Chasing carbon: the elusive environmental footprint of computing. *2021 IEEE International Symposium on High-Performance Computer Architecture (HPCA)*, 854–867. https://doi.org/10.1109/HPCA51647.2021.00076 ; full text arXiv:2011.02839 [V]
- Hanafy, W. A., Liang, Q., Bashir, N., Irwin, D. and Shenoy, P. (2023). CarbonScaler: leveraging cloud workload elasticity for optimizing carbon-efficiency. *Proceedings of the ACM on Measurement and Analysis of Computing Systems* 7(3), 1–28. https://doi.org/10.1145/3626788 [V]
- Hawkes, A. D. (2010). Estimating marginal CO2 emissions rates for national electricity systems. *Energy Policy* 38(10), 5977–5987. https://doi.org/10.1016/j.enpol.2010.05.053 [V]
- Henderson, P., Hu, J., Romoff, J., Brunskill, E., Jurafsky, D. and Pineau, J. (2020). Towards the systematic reporting of the energy and carbon footprints of machine learning. arXiv:2002.05651. https://arxiv.org/abs/2002.05651 [V]
- Hilty, L. M. and Aebischer, B. (eds) (2015). *ICT Innovations for Sustainability*. Advances in Intelligent Systems and Computing 310. Springer. https://doi.org/10.1007/978-3-319-09228-7 [V]
- Horner, N. C., Shehabi, A. and Azevedo, I. L. (2016). Known unknowns: indirect energy effects of information and communication technology. *Environmental Research Letters* 11(10), 103001. https://doi.org/10.1088/1748-9326/11/10/103001 [V]
- IEC Webstore. ISO/IEC 21031:2024, *Information technology — Software Carbon Intensity (SCI) specification*, edition 1.0, 22 March 2024. https://webstore.iec.ch/publication/93436 [V]
- IPCC (2014). Annex III: Technology-specific cost and performance parameters (Schlömer, S. et al.). In *Climate Change 2014: Mitigation of Climate Change*, Working Group III. https://www.ipcc.ch/site/assets/uploads/2018/02/ipcc_wg3_ar5_annex-iii.pdf (HTTP 403 to this session's reader) [S] (Electricity Maps' defaults; Ember's methodology)
- ISO 14040:2006. *Environmental management — Life cycle assessment — Principles and framework* (amended 2020). [M]
- ISO 14044:2006. *Environmental management — Life cycle assessment — Requirements and guidelines* (amended 2017, 2020). [M]
- ISO/IEC 30134-2 (PUE) and ISO/IEC 30134-9 (WUE). *Information technology — Data centres — Key performance indicators*. [M]
- ITU-T L.1410. *Methodology for environmental life cycle assessments of information and communication technology goods, networks and services* (03/12, 12/14, 11/24). https://www.itu.int/rec/T-REC-L.1410 [V] (the record; the text not read)
- ITU-T L.1450. *Methodologies for the assessment of the environmental impact of the information and communication technology sector* (09/18, 12/25). https://www.itu.int/rec/T-REC-L.1450 [V] (the record; the text not read)
- ITU-T L.1470 (2020). *Greenhouse gas emissions trajectories for the information and communication technology sector compatible with the UNFCCC Paris Agreement*. [M]
- Jordaan, S. M. et al. (2022). Cited by Ember's methodology v1.6 as "Jordaan et al. 2022" for country-level lifecycle factors of gas for 2017; the title was not read. [S]
- Kline, D., Parshook, N., Ge, X., Brunvand, E., Melhem, R., Chrysanthis, P. K. and Jones, A. K. (2019). GreenChip: a tool for evaluating holistic sustainability of modern computing systems. *Sustainable Computing: Informatics and Systems* 22, 322–332. https://doi.org/10.1016/j.suscom.2017.10.001 [V]
- Lacoste, A., Luccioni, A., Schmidt, V. and Dandres, T. (2019). Quantifying the carbon emissions of machine learning. arXiv:1910.09700. https://arxiv.org/abs/1910.09700 [V]
- Lange, S., Pohl, J. and Santarius, T. (2020). Digitalization and energy consumption. Does ICT reduce energy demand? *Ecological Economics* 176, 106760. https://doi.org/10.1016/j.ecolecon.2020.106760 [V]
- Lannelongue, L. and Inouye, M. (2023). Carbon footprint estimation for computational research. *Nature Reviews Methods Primers* 3, 9. https://doi.org/10.1038/s43586-023-00202-5 [V]
- Lannelongue, L., Aronson, H.-E. G., Bateman, A., Birney, E., Caplan, T., Juckes, M., McEntyre, J., Morris, A. D., Reilly, G. and Inouye, M. (2023). GREENER principles for environmentally sustainable computational science. *Nature Computational Science* 3(6), 514–521. https://doi.org/10.1038/s43588-023-00461-y [V]
- Lannelongue, L., Grealey, J. and Inouye, M. (2021). Green Algorithms: quantifying the carbon footprint of computation. *Advanced Science* 8(12), 2100707. https://doi.org/10.1002/advs.202100707 [V]
- Lei, N. and Masanet, E. (2022). Climate- and technology-specific PUE and WUE estimations for U.S. data centers using a hybrid statistical and thermodynamics-based approach. *Resources, Conservation and Recycling* 182, 106323. https://doi.org/10.1016/j.resconrec.2022.106323 [V]
- Li, B., Basu Roy, R., Wang, D., Samsi, S., Gadepally, V. and Tiwari, D. (2023). Toward sustainable HPC: carbon footprint estimation and environmental implications of HPC systems. *Proceedings of SC '23*, 1–15. https://doi.org/10.1145/3581784.3607035 [V]
- Luccioni, A. S., Viguier, S. and Ligozat, A.-L. (2022). Estimating the carbon footprint of BLOOM, a 176B parameter language model. arXiv:2211.02001. https://arxiv.org/abs/2211.02001 [V]
- Macknick, J., Newmark, R., Heath, G. and Hallett, K. C. (2012). Operational water consumption and withdrawal factors for electricity generating technologies: a review of existing literature. *Environmental Research Letters* 7(4), 045802. https://doi.org/10.1088/1748-9326/7/4/045802 [V]
- Malmodin, J. and Lundén, D. (2018). The energy and carbon footprint of the global ICT and E&M sectors 2010–2015. *Sustainability* 10(9), 3027. https://doi.org/10.3390/su10093027 [V]
- Masanet, E., Shehabi, A., Lei, N., Smith, S. and Koomey, J. (2020). Recalibrating global data center energy-use estimates. *Science* 367(6481), 984–986. https://doi.org/10.1126/science.aba3758 [V]
- Mytton, D. (2021). Data centre water consumption. *npj Clean Water* 4, 11. https://doi.org/10.1038/s41545-021-00101-w [V]
- Mytton, D. and Ashtine, M. (2022). Sources of data center energy estimates: a comprehensive review. *Joule* 6(9), 2032–2056. https://doi.org/10.1016/j.joule.2022.07.011 [V]
- NESO (2024). *Carbon Intensity Forecast Methodology* (national), issue of May 2024. https://api.neso.energy/dataset/f406810a-1a36-48d2-b542-1dfb1348096e/resource/36638178-e993-4d34-afdc-4ada83993585/download/neso-ci-national-methodology_v2.pdf [V]
- Open Power System Data. *Legal issues* (quoting older ENTSO-E terms). https://open-power-system-data.org/legal [V] (the secondary source for older ENTSO-E terms)
- Patterson, D., Gonzalez, J., Hölzle, U., Le, Q., Liang, C., Munguia, L.-M., Rothchild, D., So, D. R., Texier, M. and Dean, J. (2022). The carbon footprint of machine learning training will plateau, then shrink. *Computer* 55(7), 18–28. https://doi.org/10.1109/MC.2022.3148714 ; arXiv:2204.05149 [V]
- Patterson, D., Gonzalez, J., Le, Q., Liang, C., Munguia, L.-M., Rothchild, D., So, D., Texier, M. and Dean, J. (2021). Carbon emissions and large neural network training. arXiv:2104.10350. https://arxiv.org/abs/2104.10350 [V]
- Pirson, T. and Bol, D. (2021). Assessing the embodied carbon footprint of IoT edge devices with a bottom-up life-cycle approach. *Journal of Cleaner Production* 322, 128966. https://doi.org/10.1016/j.jclepro.2021.128966 ; arXiv:2105.02082 [V]
- Pirson, T., Delhaye, T. P., Pip, A. G., Le Brun, G., Raskin, J.-P. and Bol, D. (2023). The environmental footprint of IC production: review, analysis, and lessons from historical trends. *IEEE Transactions on Semiconductor Manufacturing* 36(1), 56–67. https://doi.org/10.1109/TSM.2022.3228311 [V]
- Radovanović, A., Koningstein, R., Schneider, I., Chen, B., Duarte, A., Roy, B., Xiao, D., Haridasan, M., Hung, P., Care, N., Talukdar, S., Mullen, E., Smith, K., Cottman, M. and Cirne, W. (2023). Carbon-aware computing for datacenters. *IEEE Transactions on Power Systems* 38(2), 1270–1280. https://doi.org/10.1109/TPWRS.2022.3173250 [V]
- Schien, D. and Preist, C. (2014). Approaches to energy intensity of the internet. *IEEE Communications Magazine* 52(11), 130–137. https://doi.org/10.1109/MCOM.2014.6957153 [V]
- Schwartz, R., Dodge, J., Smith, N. A. and Etzioni, O. (2020). Green AI. *Communications of the ACM* 63(12), 54–63. https://doi.org/10.1145/3381831 [V]
- SCI Specification. Green Software Foundation, `SPEC.md`, version 1.1.0, and `LICENCE.md`. https://github.com/Green-Software-Foundation/sci [V]
- Selvan, R., Bhagwat, N., Wolff Anthony, L. F., Kanding, B. and Dam, E. B. (2022). Carbon footprint of selecting and training deep learning models for medical image analysis. *MICCAI 2022*, Lecture Notes in Computer Science, 506–516. https://doi.org/10.1007/978-3-031-16443-9_49 [V]
- Siddik, M. A. B., Shehabi, A. and Marston, L. (2021). The environmental footprint of data centers in the United States. *Environmental Research Letters* 16(6), 064017. https://doi.org/10.1088/1748-9326/abfba1 [V]
- Siler-Evans, K., Azevedo, I. L. and Morgan, M. G. (2012). Marginal emissions factors for the U.S. electricity system. *Environmental Science & Technology* 46(9), 4742–4748. https://doi.org/10.1021/es300145v [V]
- Sorrell, S. (2009). Jevons' paradox revisited: the evidence for backfire from improved energy efficiency. *Energy Policy* 37(4), 1456–1469. https://doi.org/10.1016/j.enpol.2008.12.003 [V]
- Souza, A., Bashir, N., Murillo, J., Hanafy, W., Liang, Q., Irwin, D. and Shenoy, P. (2023). Ecovisor: a virtual energy system for carbon-efficient applications. *Proceedings of ASPLOS '23*, vol. 2, 252–265. https://doi.org/10.1145/3575693.3575709 [V]
- Strubell, E., Ganesh, A. and McCallum, A. (2019). Energy and policy considerations for deep learning in NLP. *Proceedings of the 57th Annual Meeting of the ACL*, 3645–3650. https://doi.org/10.18653/v1/P19-1355 [V]
- Sukprasert, T., Souza, A., Bashir, N., Irwin, D. and Shenoy, P. (2024). On the limitations of carbon-aware temporal and spatial workload shifting in the cloud. *Proceedings of EuroSys '24*, 924–941. https://doi.org/10.1145/3627703.3650079 [V]
- Switzer, J., Marcano, G., Kastner, R. and Pannuto, P. (2023). Junkyard computing: repurposing discarded smartphones to minimize carbon. *Proceedings of ASPLOS '23*, vol. 2, 400–412. https://doi.org/10.1145/3575693.3575710 [V]
- Tannu, S. and Nair, P. J. (2023). The dirty secret of SSDs: embodied carbon. *ACM SIGEnergy Energy Informatics Review* 3(3), 4–9. https://doi.org/10.1145/3630614.3630616 [V]
- Teehan, P. and Kandlikar, M. (2013). Comparing embodied greenhouse gas emissions of modern computing and electronics products. *Environmental Science & Technology* 47(9), 3997–4003. https://doi.org/10.1021/es303012r [V]
- The Green Grid (2011). *Water Usage Effectiveness (WUE): A Green Grid Data Center Sustainability Metric*, White Paper #35. [S] (secondary web pages; not read)
- Tranberg, B., Corradi, O., Lajoie, B., Gibon, T., Staffell, I. and Andresen, G. B. (2019). Real-time carbon accounting method for the European electricity markets. *Energy Strategy Reviews* 26, 100367. https://doi.org/10.1016/j.esr.2019.100367 [V]
- U.S. Energy Information Administration. *About the EIA-930 data*. https://www.eia.gov/electricity/930-content/about.html [V]
- U.S. Energy Information Administration. *API Terms of Service*. https://www.eia.gov/opendata/terms-of-service.php [V]
- U.S. Energy Information Administration. *Copyrights and Reuse*. https://www.eia.gov/about/copyrights_reuse.php [V]
- Voltstack. *Can you republish European power prices?* (slides). https://speakerdeck.com/voltstack/can-you-republish-european-power-prices [V] (the secondary source for ENTSO-E's 2023 terms and re-use list)
- WattTime. *Data plans*. https://watttime.org/docs-dev/data-plans/ [V]
- WattTime. *Noncommercial Agreement*. https://watttime.org/?p=2148 [V]
- Weidema, B. P. et al. (2013). *Overview and methodology: data quality guideline for the ecoinvent database version 3*. ecoinvent report 1 (v3). [S] (cited in `lca.hpp`)
- Wiesner, P., Behnke, I., Scheinert, D., Gontarska, K. and Thamsen, L. (2021). Let's wait awhile: how temporal workload shifting can reduce carbon emissions in the cloud. *Proceedings of the 22nd International Middleware Conference*, 260–272. https://doi.org/10.1145/3464298.3493399 ; full text arXiv:2110.13234 [V]

## Part 4. Closures of Lorenz-96 and Their Evaluation

### 4.1 Method, Markers and Scope

This part surveys what is known about closing the fast scale of Lorenz's two-scale system (Lorenz-96, L96), and about judging the closed model. It serves the first milestone of the design record `development/ideas/2026-12-12-emerging-computing-for-the-climate/design.md` (cited below as "the design", by its section numbers). That milestone places computing substrates inside two-scale L96 as closures of its fast scale and compares them with digital closures at matched skill.

**Markers on references.**
- **[V]** The reference was verified in this session against a primary record: the Crossref API (queried with the generic agent string `doi-check/1.0` and nothing else), the publisher's page, or arXiv.
- **[S]** The reference is known only from a secondary source, which is named.
- **[M]** The reference is from memory and unverified.

**Codes on claims.** Each factual claim carries one of three codes:
- **{txt}**: read in the full text in this session, with its location where it matters;
- **{abs}**: read in the abstract or title only;
- **{mem}**: from memory.

**Codes on parameter values.** Every parameter value in the tables of §4.3 is {txt}, with its page, section, table or equation, unless it is marked otherwise. Where a value comes from a secondary source, that source is named.

**Derivations.** A derivation of mine, such as the equivalence of two conventions or a memory time computed from a published coefficient, is labelled *own derivation*. It is not a claim of the cited paper.

**Versions read.** Several texts were read in a version other than the published one, and this is stated where it matters:
- Arnold, Moroz and Palmer (2013): the authors' submitted manuscript, hosted on a Harvard course page, since the publisher's site refused automated reading.
- Gagne et al. (2020): its arXiv preprint (1909.04711).
- Crommelin and Vanden-Eijnden (2008): the CWI preprint of the revised manuscript.
- Pyle et al. (2021): the Europe PMC full text.
- Lorenz (1996): ECMWF's scan of the seminar proceedings, read as page images (pp. 4–5, 11–14).
- Wilks (2005): not obtained in full (the publisher refused access). Its parameters are given from three secondary sources, which agree, and are marked [S].

**Scope.** In scope:
- the equations and their conventions;
- the configurations used in the literature;
- deterministic, stochastic and learned closures;
- reservoir computing on L96 and related geophysical systems;
- noise as a resource;
- the measures by which a closed model has been judged, with their sampling error;
- the theory of error propagation.

Out of scope: data assimilation on L96 (the design's kernel K2) and the substrates themselves (Parts 1–3).

### 4.2 The Two-Scale System and Its Conventions

#### 4.2.1 Lorenz's Form

Lorenz introduced the two-scale system in his 1995 ECMWF seminar, published in 1996 (Lorenz 1996, eqs. 2–3, p. 11) {txt}:

$$\frac{dX_k}{dt} = -X_{k-1}(X_{k-2} - X_{k+1}) - X_k + F - \frac{hc}{b}\sum_{j=1}^{J} Y_{j,k},$$
$$\frac{dY_{j,k}}{dt} = -cb\,Y_{j+1,k}(Y_{j+2,k} - Y_{j-1,k}) - c\,Y_{j,k} + \frac{hc}{b}\,X_k ,$$

for $k = 1,\dots,K$ and $j = 1,\dots,J$. Both families are cyclic: the fast variables form one ring of $KJ$, with $Y_{j+J,k} = Y_{j,k+1}$ {txt}.

Two remarks on the printed text:
- **The forcing term.** In the scan read here, equation (2) on p. 11 is printed without the term $+F$, although the text beside it says "Our chosen value F = 10.0" {txt}. Every later author includes $+F$ {txt: Arnold manuscript eq. 2.1a; Gagne §2.1; Rasp eq. 2}. Whether the 2006 Cambridge reprint (Lorenz 2006) corrects the misprint was not checked.
- **The meaning of the constants.**
  - $c$ is the ratio of time scales;
  - $b$ is the ratio of amplitudes;
  - $h$ is the coupling;
  - $J$ is the number of fast variables per slow one.

  Lorenz's 1996 choice was $K = 36$, $J = 10$, $c = 10$, $b = 10$, $h = 1$ (p. 11) {txt}.

The design (§3.1) states exactly this form, with $+F$, and defines the fast forcing as $B_k = -(hc/b)\sum_j Y_{j,k}$ (§3.2). The climate domain's `detail::lorenz96_rhs` (`domains/climate/predictability/include/climate/predictability/predictability.hpp`) implements the same form, the fast index wrapping over the whole ring of $KJ$ {txt}.

#### 4.2.2 Three Further Forms and Their Equivalence

Three further forms are in use. Results written in different forms are comparable only after conversion. The conversions below are own derivations, checked against the values the papers themselves state.

**The Schneider form** (Schneider et al. 2017, as used by Rasp 2020, eqs. 2–3, §4.1) {txt}:

$$\dot X_k = -X_{k-1}(X_{k-2} - X_{k+1}) - X_k + F - h_S\,c\,\bar Y_k, \qquad \frac{1}{c}\dot Y_{j,k} = -b\,Y_{j+1,k}(Y_{j+2,k} - Y_{j-1,k}) - Y_{j,k} + \frac{h_S}{J} X_k ,$$

where $\bar Y_k$ is the mean of the $J$ fast variables of sector $k$. Multiplying the second equation by $c$ and writing $\bar Y_k = J^{-1}\sum_j Y_{j,k}$ gives Lorenz's form exactly, with $h_L = h_S\,b/J$ and the same $b$, $c$ and $Y$ (own derivation). For $J = b$ the two values of $h$ coincide. So Rasp's configuration ($K = 36$, $J = 10$, $h = 1$, $F = c = b = 10$) is Lorenz's 1996 configuration exactly (own derivation).

**The Fatkullin–Vanden-Eijnden form** (Fatkullin and Vanden-Eijnden 2004; used by Crommelin and Vanden-Eijnden 2008, §2) {txt for Crommelin}:

$$\dot X_k = X_{k-1}(X_{k+1} - X_{k-2}) - X_k + F + \frac{h_x}{J}\sum_j y_{j,k}, \qquad \dot y_{j,k} = \frac{1}{\varepsilon}\left[y_{j+1,k}(y_{j-1,k} - y_{j+2,k}) - y_{j,k} + h_y X_k\right].$$

Setting $y = bY$ maps Lorenz's form onto this one exactly, with $\varepsilon = 1/c$, $h_y = h$ and $h_x = -hcJ/b^2$ (own derivation). The mapping reproduces the values Crommelin and Vanden-Eijnden state:
- Lorenz's 1996 configuration is $(\varepsilon, K, J, F, h_x, h_y) = (0.1, 36, 10, 10, -1, 1)$ (§2) {txt};
- Wilks's is $h_x = -3.2$ with $K = 8$, $J = 32$ (§2) {txt}.

**The forced-fast-scale form** (Hu, Bódai and Lucarini 2019) adds a forcing $F_y$ to the fast equation and sets it independently {txt}. It is not reducible to Lorenz's form unless $F_y = 0$.

**The three-tier form** (Thornes, Düben and Palmer 2017; used by Dueben and Bauer 2018, eqs. 1–3, §2.1, and by Chattopadhyay et al. 2020, eq. 1, §2.1) adds a third ring $Z_{i,j,k}$ coupled to $Y$ as $Y$ is to $X$ {txt}. A misprint matters here: Chattopadhyay et al.'s printed equation for $X$ lacks the damping term $-X_k$, as the page image shows {txt}. Dueben and Bauer's equation (1) includes it {txt}. The source code was not inspected, so which form was integrated is unknown.

| Form | Slow coupling | Fast equation | Mapping to Lorenz's form |
|---|---|---|---|
| Lorenz (1996) | $-(hc/b)\sum_j Y_{j,k}$ | $\dot Y = -cbY_{j+1}(Y_{j+2}-Y_{j-1}) - cY + (hc/b)X$ | identity |
| Schneider et al. (2017); Rasp (2020) | $-h_S c \bar Y_k$ | $c^{-1}\dot Y = -bY_{j+1}(Y_{j+2}-Y_{j-1}) - Y + (h_S/J)X$ | $h_L = h_S b/J$ |
| Fatkullin and Vanden-Eijnden (2004); Crommelin and Vanden-Eijnden (2008) | $(h_x/J)\sum_j y_{j,k}$ | $\dot y = \varepsilon^{-1}[y_{j+1}(y_{j-1}-y_{j+2}) - y + h_y X]$ | $y = bY$, $\varepsilon = 1/c$, $h_y = h$, $h_x = -hcJ/b^2$ |
| Hu, Bódai and Lucarini (2019) | as Lorenz | as Lorenz with $+F_y$ | none unless $F_y = 0$ |
| Thornes et al. (2017) three-tier | as Lorenz | as Lorenz with $-(he/d)\sum_i Z_{i,j,k}$ | the $X$–$Y$ pair as Lorenz |

#### 4.2.3 The Forcing of the Fast Scale: Instantaneous and Diagnosed

What a closure is trained to reproduce is defined in two ways in the literature, and the difference matters for the milestone.

**The instantaneous coupling.** The target is $B_k(t) = -(hc/b)\sum_j Y_{j,k}(t)$, read from the truth at one instant. Users:
- Lorenz's form;
- Rasp (2020, eq. 4) {txt};
- Crommelin and Vanden-Eijnden (2008, §3) {txt};
- the climate domain's `fit_renormalized_subgrid_parameterization`, which reads $g_k = (hc/b)\sum_j Y_{j,k}$ at each macro step {txt}.

**The diagnosed tendency.** The target is the part of the slow tendency that the resolved terms do not explain, over a step $\Delta t$:

$$U_k(t) = \left[-X_{k-1}(X_{k-2}-X_{k+1}) - X_k + F\right] - \frac{X_k(t+\Delta t) - X_k(t)}{\Delta t}.$$

Users:
- Arnold et al. (eq. 3.3) {txt};
- Gagne et al. (§2.1) {txt};
- Kühbacher et al. (§2) {txt}.

Kühbacher et al. state that $U$ "represents a time-averaged (aggregated) subgrid tendency over the interval $\Delta t$, rather than the instantaneous coupling term", consistent with how tendencies are diagnosed in numerical models {txt}. The diagnosed tendency absorbs the truncation error of the forecast model's integrator at $\Delta t$ as well as the fast forcing (own derivation: the forward difference of the true $X$ differs from the true right-hand side at $t$ by $O(\Delta t)$). A closure trained on it therefore partly corrects the time-stepping of the coarse model. A closure trained on the instantaneous term does not.

In both definitions the closure enters the slow equation as $\dot X_k = \dots + F - U_k$, so $U_k = -B_k$ in the design's notation (§3.2). Published fits of the two kinds are not interchangeable, even in one configuration.

#### 4.2.4 The Time Unit and the Time Scales

Lorenz equated one model time unit (MTU) with five days, and found a doubling time of errors of about 2.1 days in the single-scale system with $K = 36$, $F = 8$, and 1.5 days with $F = 10$ (Lorenz 1996, p. 5) {txt}. Arnold et al. describe the convention as "deduced by comparing the error doubling time of the model to that observed in the atmosphere" (§2) {txt}.

In the two-scale system the errors of the small scale double in about 6 h and those of the large scale in about 1.6 days (pp. 13–14, Figs. 3–4) {txt}.

Most later authors keep "1 MTU ≈ 5 days":
- Arnold et al. (§2) {txt};
- Gagne et al. (§2.1) {txt};
- Kühbacher et al. (§2) {txt}.

Chattopadhyay et al. instead define 1 MTU ≈ 3.75 days for their three-tier system, from its own leading Lyapunov exponent (1 MTU $= 200\,\Delta t \approx 4.5/\lambda_{\max}$; §2.1) {txt}. Days are therefore not comparable across papers unless the conversion is stated.

### 4.3 Standard Configurations

#### 4.3.1 Two-Scale Configurations

The table gives each configuration as its paper states it, converted to Lorenz's form where the paper uses another (§4.2.2). Columns:
- $\Delta t_{\rm truth}$: the step of the integrator of the full system;
- $\Delta t_{\rm fc}$: the step of the closed (forecast) model;
- "Target": the forcing the closure is trained on (§4.2.3).

| Source (location) | K | J | F | h | b | c | $\Delta t_{\rm truth}$, integrator | $\Delta t_{\rm fc}$, integrator | Target | Data and spin-up | MTU |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Lorenz 1996 (p. 11; pp. 4–5) | 36 | 10 | 10 | 1 | 10 | 10 | 0.005 (36 min); RK4 stated for the single-scale runs (p. 5) | — | — | single-scale spin-up 14 400 steps of 0.05 (10 years); 250 runs (p. 5) | 5 days (p. 5) |
| Wilks 2005 [S] | 8 | 32 | 18 or 20 [S: Crommelin §2] | 1 | 10 | 10 [S: Arnold et al. §3] | [S] | 0.005 [S: Hu et al. §2.1] | polynomial plus AR(1) [S: Arnold et al. §3; Hu et al. §2.1] | not read | 5 days [S] |
| Arnold et al. 2013 (Table 1; §3(a)–(b); Fig. 2) | 8 | 32 | 20 | 1 | 10 | 4 and 10 | ≤ 0.001, adaptive RK4 | 0.005, adaptive RK2, noise held constant over the step | diagnosed (eq. 3.3) | fit: 3000 MTU sampled every 0.125 MTU (Fig. 2); 300 initial states every 10 MTU; climate 10 000 MTU | 5 days (§2) |
| Gagne et al. 2020 (§2.1; §3) | 8 | 32 | 20 | 1 | 10 | 10 | 0.001, RK4 | 0.005, RK2 | diagnosed | truth 20 000 MTU; train on the first 2000, test on 18 000; burn-in 2 MTU; 751 initial states, 40 members; climate runs 10 000 MTU | 5 days |
| Kühbacher et al. 2026 (§2, Tab. 1; §3; App. E) | 8 | 32 | 20 | 1 | 10 | 10 | 0.001, RK4, output every 0.005 | 0.005, RK2 | diagnosed | 20 000 MTU, first 3000 for training; 300 initial states spaced 20 MTU, 20 members; climate 10 × 10 000 MTU | 5 days |
| Rasp 2020 (§4.1, eqs. 2–3) | 36 | 10 | 10 | 1 (Schneider form; 1 in Lorenz's) | 10 | 10 | 0.001, RK4 | 0.01 (10 truth steps) | instantaneous (eq. 4) | "wrong" pre-training at $F = 7$, $h = 2$, $c = b = 5$; nudging $\tau = 0.1$; update every 10 steps | — |
| Crommelin and Vanden-Eijnden 2008 (§2; §5) | 18 | 20 | 10 | 1 (Lorenz-form $h = 1$ with $c = 2$) | see note | 2 ($\varepsilon = 0.5$) | 0.001 | 0.01 | instantaneous | $10^3$ time units stored every 0.01 ($10^5$ points) | — |
| Hu, Bódai and Lucarini 2019 (§2, §2.1) | 10 | 10 | 10, $F_y = 6$ | 1 | 10 | 10 | adaptive | 0.005 (noise of the Wilks scheme) | instantaneous (§2.1) | $3.2\times10^5$ adaptive steps | — |
| Climate domain `SubgridClosureParams` | 8 | 10 | 20 | 1 | 10 | 10 | 0.005, RK4 | 0.01, RK4, noise held over the step | instantaneous | spin-up 15, training 40, 28 hindcasts spaced 1.0, 20 members, horizon 2.5 | — |

Notes to the table:

1. **Crommelin and Vanden-Eijnden's coupling.** They state $(\varepsilon, K, J, F, h_x, h_y) = (0.5, 18, 20, 10, -1, 1)$ (§5) {txt}. In Lorenz's form $\varepsilon = 0.5$ is $c = 2$. Their $h_x = -1$ then fixes $hc J/b^2 = 1$, i.e. $b^2 = 40$, $b \approx 6.3$ with $h = h_y = 1$ (own derivation). The configuration is therefore not one of Lorenz's family with $b = 10$, and its weak scale separation ("hardly any time-scale separation", §5) {txt} is its purpose. They also report the case $\varepsilon = 0.1$, where the differences between closures are minor (§5) {txt}.
2. **Arnold's integration.** The truth is integrated with an adaptive fourth-order Runge–Kutta scheme of maximum step 0.001 (§3(a)) {txt}. The forecast model is integrated by "a piecewise deterministic, adaptive second order Runge-Kutta scheme, in which the stochastic noise term is held constant over the timestep", with forecast step 0.005 (§3(b)) {txt}. Arnold et al. take $c = 4$ as the case of weak time-scale separation and $c = 10$ as that of strong separation (Table 1) {txt}.
3. **Wilks's values** are given by Arnold et al. (§3: $K = 8$, $J = 32$, and "The c = 10 case was also considered by Wilks") {txt for Arnold's statement}, by Crommelin and Vanden-Eijnden ($\varepsilon = 0.1$, $K = 8$, $J = 32$, $h_x = -3.2$, $h_y = 1$, $F = 18$ or $20$; §2) {txt for Crommelin's statement}, and by Hu, Bódai and Lucarini (a polynomial with an AR(1) residual at $dt = 0.005$, quartic in their own fit, §2.1) {txt for Hu's statement}. They are consistent with one another under the mapping of §4.2.2. Wilks's own text was not read; his abstract was {abs}.
4. **The climate domain's defaults** match no published configuration exactly. Its $J = 10$ is Lorenz's and Rasp's, while $K = 8$ and $F = 20$ are Wilks's and Arnold's. Its forecast step is 0.01 against the 0.005 of Wilks, Arnold, Gagne and Kühbacher, and its target is instantaneous where theirs is diagnosed (§4.2.3).

#### 4.3.2 Three-Tier and Single-Scale Configurations Used for Emulation

Emulation (learning the whole slow dynamics, the design's K5) uses other configurations:

| Source (location) | Tiers and sizes | F | Other constants | $\Delta t$, integrator | Data | MTU |
|---|---|---|---|---|---|---|
| Dueben and Bauer 2018 (§2.1) | X 8, Y 64, Z 512 | 20 | $h = 1$, $c = b = e = d = 10$, $g_Z = 1$ | 0.005, RK4 | 2 000 000 pairs, separated by 1 MTU | — |
| Chattopadhyay et al. 2020 (§2.1; §3) | X 8, Y 64, Z 512 ($I = J = K = 8$) | 20 | $b = c = d = e = g = 10$, $h = 1$ | 0.005, RK4, $10^8$ steps | 100 training/test sets, $N = 500\,000$ training steps, tests of 2000 steps | 3.75 days ($200\,\Delta t$) |
| Pyle et al. 2021 (methods and results) | as Chattopadhyay et al. | 20 | as Chattopadhyay et al. | as Chattopadhyay et al. | 500 000 training steps; 100 trials of 2000 steps | as Chattopadhyay et al. |
| Barbosa and Gauthier 2022 (eq. 1 and text) | X 36, Y and Z with $J = I = 10$ | 20 | $h = 1$, $b = c = d = e = g = 10$ | 0.001, RK4, saved every 0.01 | — | 5 days |
| Vlachas et al. 2020 (§4.1, arXiv numbering) | single-scale, $J = 40$ | 8 and 10 | — | 0.01, RK4 | $T = 2000$ after 1000 transient; the first $10^5$ samples for training | — |

Vlachas et al. give the leading Lyapunov exponents of the single-scale system as $\Lambda_1 \approx 1.68$ ($F = 8$) and $2.27$ ($F = 10$) {txt}.

#### 4.3.3 The Configuration Common to the Stochastic Literature

One configuration recurs in the stochastic-closure literature: $K = 8$, $J = 32$, $F = 20$, $h = 1$, $b = 10$, $c = 10$, a truth step of 0.001 by RK4 and a forecast step of 0.005. It is used by:
- Wilks (2005) [S];
- Arnold et al. (2013), at $c = 10$ {txt};
- Gagne et al. (2020) {txt};
- Kühbacher et al. (2026) {txt}.

Those papers publish its fitted coefficients, distances and skill scores, and those numbers are anchors against which a new implementation can be checked.
- **Arnold's cubic fits** (Fig. 2) {txt}:
  - $c = 4$: $U_{\rm det}(X) = -0.000223X^3 - 0.00550X^2 + 0.575X - 0.198$;
  - $c = 10$: $U_{\rm det}(X) = -0.00235X^3 - 0.0136X^2 + 1.30X + 0.341$.
- **Arnold's stochastic parameters** (Table 2), in §4.4.2.
- **Kühbacher's distances** (Table A1) {txt}: the Hellinger distance (with the square root, App. E, eq. 11) of the marginal law of $X$ from the truth is 0.0416 for the deterministic cubic and 0.0311 for the cubic with AR(1) residual. The Kolmogorov–Smirnov statistics are 0.0160 and 0.0124.

No published configuration of this kind uses $J = 10$ with $K = 8$.

### 4.4 Deterministic and Stochastic Closures

#### 4.4.1 The Polynomial Closure

The deterministic closure most used is a polynomial in the local slow variable, $\hat U(X_k) = \sum_{m=0}^{M} a_m X_k^m$, fitted by least squares to pairs from the truth. Degrees and fits in use:
- **Cubic**: Arnold et al. (Fig. 2, coefficients in §4.3.3) {txt}; Gagne et al. (§2.3) {txt}; Kühbacher et al. {txt}.
- **Quartic**: Hu, Bódai and Lucarini (§2.1), fitted to the instantaneous coupling, $a_0 = -1.81$, $a_1 = -0.1467$, $a_2 = 0.001357$, $a_3 = -0.001446$, $a_4 = 0.0001313$ {txt}.
- **Fifth degree**: Crommelin and Vanden-Eijnden, for their deterministic scheme DTM (§5) {txt}.
- **Linear**: Rasp's offline baseline, $B_k = aX_k + b$ with $a = -0.31$, $b = -0.20$ (§4.2) {txt}.

**Why the polynomial works and where it does not.** The polynomial works because, in the configurations of §4.3, the forcing of the fast scale is a strongly nonlinear but nearly single-valued function of $X_k$, with a scatter about it (Arnold Fig. 2; Hu §2.1) {txt}. Its residual has three properties:
- it is strongly autocorrelated in time (§4.4.2);
- its spatial correlation between neighbouring $k$ is close to zero (Arnold §3) {txt};
- the scatter widens with $|X_k|$ and does not vanish where $U_{\rm det}$ does, which is why Arnold et al. make the noise state-dependent or add an additive part to a multiplicative one (§3(c)) {txt}.

**Extrapolation.** The closure enters as $\dot X_k = \dots - X_k + F - U(X_k)$ (Arnold eq. 3.1) {txt}. Near the attractor's centre the fitted $U$ has a positive slope (1.30 at $c = 10$), so it adds damping. Arnold's cubic, however, has a negative leading coefficient ($-0.00235$ at $c = 10$, $-0.000223$ at $c = 4$) {txt}, so $-U(X)X \approx 0.00235X^4$ for large $|X|$: the fitted closure is anti-dissipative in its far field (own derivation). Ignoring advection, the local tendency $-U_{\rm det}(X) - X + F$ with Arnold's $c = 10$ cubic and $F = 20$ has roots at $X \approx 10.3$ (stable), $21.6$ and $-37.7$ (unstable), so a local excursion above about 21.6 or below about $-37.7$ is no longer pulled back by the closure and damping; with the $c = 4$ cubic the unstable roots lie at about $63.8$ and $-102$ (own arithmetic). Advection redistributes energy among the $X_k$, so this is a heuristic threshold, not a proof. Whether the attractor reaches near these thresholds was not read.

Hu et al.'s quartic is fitted to $B = -U$ with leading coefficient $+0.0001313$ {txt}, so $B\,X$ grows as $X^5$ and is anti-dissipative for large positive $X$ (own derivation).

Closures of this form are nonetheless bounded in all the free runs reported (Arnold §6; Gagne §3.5; Kühbacher Table A1) {txt}. The climate domain's fit evaluates the cubic with linear extrapolation beyond 1.5 times the attractor's span {txt, `predictability.hpp`}. That replaces the anti-dissipative far field by a linear one: a safeguard that no published closure takes, which differs from them only on excursions beyond the attractor.

#### 4.4.2 Additive, State-Dependent and Multiplicative Noise

**Wilks.** Wilks (2005) showed on L96 that stochastic closures improve the climatology and "all ensemble verification measures", while degrading the accuracy of single integrations. He also found the result depends strongly on the amplitude and the time scale of the noise and weakly on its spatial scale, with no single optimum (abstract) {abs}.

**Arnold's four schemes.** Arnold et al. (§3(c)) take the cubic $U_{\rm det}$ and add one of four noise models (eqs. 3.6–3.18) {txt}:
- additive (A): $U_p = U_{\rm det} + e(t)$;
- state-dependent (SD): the standard deviation of the noise is $\sigma_0 + \sigma_1|X_k|$;
- multiplicative (M): $U_p = (1 + e(t))U_{\rm det}$;
- multiplicative and additive (MA): $U_p = U_{\rm det} + (\sigma_m |U_{\rm det}| + \sigma_a)\,e(t)$, with one AR(1) variable of unit variance per $X_k$ serving both terms.

Each comes as white noise or as AR(1) red noise:

$$e(t) = \phi\, e(t-\Delta t) + \sigma (1-\phi^2)^{1/2} z(t), \qquad z(t) \sim \mathcal N(0,1),$$

with $\Delta t = 0.005$ and the noise held constant over each step of the RK2 integrator {txt}.

The fitted parameters are those of Table 2 {txt}:

| Scheme | $c = 4$ | $c = 10$ |
|---|---|---|
| A, AR(1) | $\phi = 0.993$, $\sigma = 2.12$ | $\phi = 0.986$, $\sigma = 1.99$ |
| SD, AR(1) | $\phi = 0.993$, $\sigma_0 = 1.62$, $\sigma_1 = 0.0780$ | $\phi = 0.989$, $\sigma_0 = 1.47$, $\sigma_1 = 0.0873$ |
| M, AR(1) | $\phi = 0.950$, $\sigma = 0.746$ | $\phi = 0.940$, $\sigma = 0.469$ |
| MA, AR(1) | $\phi = 0.993$, $\sigma_m = 0.177$, $\sigma_a = 1.55$ | $\phi = 0.988$, $\sigma_m = 0.101$, $\sigma_a = 1.37$ |

**Memory times.** The e-folding time of the residual's memory is $\tau = -\Delta t/\ln\phi$ (own derivation from the AR(1) form):
- 0.36 MTU for $\phi = 0.986$ at $c = 10$;
- 0.71 MTU for $\phi = 0.993$ at $c = 4$;
- 17 MTU for Hu, Bódai and Lucarini's $\phi = 0.9997$ (§2.1) {txt for $\phi$}, whose fast scale is forced by $F_y = 6$.

The memory therefore reaches the time scale of the slow variables (Lorenz's large-scale doubling time is about 1.6 days, or 0.32 MTU) {txt for the doubling time}. This is why white noise loses.

**Arnold's findings:**
1. **Red noise and white noise.** "A significant improvement in the skill of the forecast models was observed when the stochastic parametrisations included temporal autocorrelation in the noise term" (§8) {txt}. This holds both in weather skill (RPSS and IGNSS at a lead of 0.6 MTU, 40 members, 300 initial states; §4) and in climate (§6) {txt}.
2. **The four kinds of noise.** At $c = 4$ "the more complicated parametrisations show a significant improvement over simple additive, especially the multiplicative noise"; at $c = 10$ they "show little improvement over simple additive AR(1) noise" (§4) {txt}. Differences between pairs were tested by a Monte Carlo technique (§4) {txt}.
3. **Stability.** The multiplicative scheme is "numerically unstable for high σ > 2σ_meas" (Fig. 5 caption) {txt}. Perturbed-parameter ensembles whose cubic coefficients are scaled by $S > 2.4$ ($c = 4$) or $S > 1.2$ ($c = 10$) "are numerically unstable over long integrations, so a climatology could not be calculated" (Fig. 15 caption) {txt}. These are the only reports of instability of a polynomial-family closure on L96 found in this survey. The instability arises from amplified or perturbed coefficients, not from the fitted closure.
4. **Weather skill and climate skill.** Weather skill and climate skill are correlated, which supports seamless verification. At $c = 10$, however, "the peak in RPSS is offset slightly from the minimum in Hellinger Distance giving two branches in the scatter plot", so that RPSS alone "could be misleading" as a test of climate (§6) {txt}.

**The cost of random numbers.** Arnold et al. chose MA's single random variable for a reason of cost: in a weather or climate model, generating "spatially and temporally correlated fields of random numbers is comparatively expensive, and two separate generators must be used if two such fields are required. It is therefore desirable to use only one random number per timestep" (§3(c), point 1) {txt}.

#### 4.4.3 Conditional Markov Chains, Cluster-Weighted Models and Memory Kernels

**Conditional Markov chains.** Crommelin and Vanden-Eijnden (2008) replace the AR(1) residual by a Markov chain on bins of $B_k$, conditioned on the transition of $X_k$ between bins (§3–4) {txt}. At their configuration of weak separation they use 16 intervals of $X$ and $N_B = 4$ bins of $B$ (§5) {txt}. Compared with a fifth-degree deterministic polynomial (DTM) and with the polynomial plus AR(1) (σ 0.88, e-folding time 4.3), the conditional chain (CMC) behaves as follows (§5) {txt}:
- all schemes reproduce the marginal PDF of $X_k$;
- CMC is clearly better on the autocorrelation, the cross-correlation of $X_k$ with $X_{k+1}$, and the statistics of the travelling waves (variance and mean amplitude by wavenumber, with the correct peak at wavenumber 3);
- AR(1) was not better than DTM in their tests, even with Wilks's parameters;
- at $\varepsilon = 0.1$ ($c = 10$) the differences between schemes are minor.

They also give a split scheme in which $B$ is updated once every $N_t$ steps from data at the coarser interval, cheaper and slightly less accurate (§4) {txt}.

**Cluster-weighted Markov chains.** Kwasniok (2012) conditions local Markov models on clusters in the space of the resolved variables, estimated together with the clusters. On L96 the scheme "clearly outperforms simple parametrization schemes and compares favourably with" the conditional Markov chains (abstract) {abs}.

**Memory kernels.** The Mori–Zwanzig formalism writes the exact reduced dynamics as a Markovian term, a memory integral and a noise orthogonal to the resolved variables. Chorin, Hald and Kupferman (2002) gave a practical form of it ("optimal prediction with memory") {mem}. Wouters and Lucarini (2012) derived the corresponding second-order expansion in the coupling for multilevel systems: a mean field, a correlated noise and a memory term {mem}. Vissio and Lucarini (2018) applied it to L96 as a scale-adaptive closure {mem}. Hu, Bódai and Lucarini (2019) compared the empirical Wilks scheme with this theory-based closure. Both reproduce the law of a local observable ($X_k$) better than those of global ones ($\sum_k X_k^2$ and $\sum_k X_k$); the Wilks scheme reproduces the local observable better; and agreement with the truth is "in general worse when looking at extremes rather than at the bulk of the statistics" (abstract; §3) {txt}. The AR(1) residual is the simplest discrete memory term of this expansion, and the delay polynomial of the design (§3.2) is a deterministic memory kernel truncated at a few lags (own reading).

#### 4.4.4 Learned Stochastic Closures

**Generative adversarial networks.** Gagne et al. (2020) train conditional GANs (two hidden layers of 16, white or AR(1) latent noise held constant over a step; batch 1024, Adam with learning rate $10^{-4}$, 30 epochs; §2.2) on the configuration of §4.3.3, against the cubic-plus-AR(1) baseline {txt}. Results (§3.4–3.6, §5) {txt}:
- the GANs are named by their inputs ($X_{t-1,k}$ alone, "X", or with $U_{t-1,k}$, "XU"), the standard deviation of the Gaussian noise injected before each hidden layer (1, 0.1, 0.01, 0.001: "lrg", "med", "sml", "tny"), white or red noise, and an asterisk where no noise is added before the output layer (Table 1);
- several GANs match or beat the polynomial in weather RMSE and in climate (Hellinger distance, spatial and temporal correlations, regimes), X-sml-w* "particularly well" (§3.5);
- XU-sml-w and XU-sml-r produce a climate whose law of $X$ is too wide and "too symmetric", with no separation into regimes (§3.5);
- "noise standard deviations that are too small can result in the system becoming trapped within one regime and never escaping" (§5).

**Normalising flows.** Kühbacher et al. (2026) compare the deterministic cubic, the cubic with AR(1) residual, a Bayesian polynomial and several conditional normalising flows on the same configuration (§3) {txt}. In climate, the cubic with AR(1) residual is best (Hellinger 0.0311 against 0.0416 for the deterministic cubic and 0.0517 to 0.0915 for the flows; Table A1) {txt}. The flows' extra flexibility buys no better invariant law.

#### 4.4.5 The Best Closure by Measure

| Measure | Best reported | Against | Source |
|---|---|---|---|
| weather skill (RPSS, IGNSS at 0.6 MTU) | red noise; at $c = 4$ multiplicative especially; at $c = 10$ additive AR(1) nearly as good as any | white noise; deterministic; perturbed parameters | Arnold §4, §7–8 {txt} |
| marginal law of $X_k$ (Hellinger) | red noise schemes; some GANs; cubic + AR(1) | deterministic cubic; flows | Arnold §6; Gagne §3.5; Kühbacher Table A1 {txt} |
| autocorrelation, cross-correlation, waves | conditional Markov chain | polynomial, AR(1) | Crommelin and Vanden-Eijnden §5 {txt} |
| spatio-temporal correlation and regimes | GAN X-sml-w*; cubic + AR(1) | GANs XU-sml-w and XU-sml-r | Gagne §3.5 {txt} |
| law of a local observable, bulk and extremes | Wilks scheme | Wouters–Lucarini response closure | Hu et al. abstract, §3 {txt} |
| reliability (spread–error) | red-noise GANs | white-noise GANs | Gagne §3.4, §5 {txt} |

No single closure is best on every measure. The ranking depends on the time-scale separation ($c$), and at $c = 10$ the differences between good stochastic closures are small compared with the gap from deterministic or white-noise closures (Arnold §8; Crommelin §5) {txt}.

### 4.5 Machine-Learned Closures and Online Stability

#### 4.5.1 The Scope of Rasp (2020)

Rasp (2020) states the problem of coupled instability and proposes coupled online learning: the learned parametrisation runs in a low-resolution model nudged towards a high-resolution one run in parallel, and is updated from their departures (§3, §5) {txt}. The L96 experiment is introduced as a demonstration only. In §4.4 he writes that L96 "does not exhibit any of the issues that require a coupled learning approach in the first place; an offline parameterization for the L96 model is stable and does not show major biases", and treats the experiment as a sanity check that online learning recovers a good parametrisation from a deliberately wrong one {txt}.

His network has two hidden layers of 32 with ELU (1153 parameters). It is pre-trained on a "wrong" configuration ($F = 7$, $h = 2$, $c = b = 5$) and corrected online with nudging time $\tau = 0.1$ and updates every $M = 10$ steps (§4.2–4.4) {txt}.

The instabilities that motivate the method are those of general circulation models:
- the neural network in SPCAM of Rasp, Pritchard and Gentine (2018) {txt in Rasp 2020 §2.1};
- the networks of Brenowitz and Bretherton (2018, 2019), trained on a near-global cloud-resolving simulation at 4 km coarse-grained to 160 km {abs}.

The design's §3.3 attributes to Rasp (2020) a finding that networks on L96 are "stable alone and unstable once coupled". The text says the opposite for L96 (§4.12, item 1).

#### 4.5.2 Evidence on the Stability of Coupled Closures

- **Multi-step loss.** Brenowitz and Bretherton (2018) obtained "a numerically stable scheme … by minimizing the prediction error over multiple time steps rather than single one" in a single-column model (abstract) {abs}.
- **Feedbacks in the coupled model.** In the coupled general circulation model, "feedbacks between NN and GCM components cause spatially-extended simulations to crash within a few days". The network had learned "to exploit a strong synchrony between precipitation and the atmospheric state above 10 km", and removing those inputs stabilised the simulations, though "the mean state slowly drifts" (Brenowitz and Bretherton 2019, abstract) {abs}.
- **Linearised diagnosis.** Brenowitz et al. (2020) coupled the linearised response of such networks to gravity-wave dynamics. They found that instability occurs when the coupled waves are unstable with phase speeds above 5 m s$^{-1}$, while standing unstable modes "do not cause catastrophic instability" (abstract) {abs}.

The common lesson is that stability is a property of the linearisation of the coupled system, not of the closure's error. A closure can have a small error and still destabilise the coupled model through its Jacobian with respect to the resolved state.

- **Iterated emulators.** Dueben and Bauer (2018) report that "none of the network configurations that we tested allowed stable simulations for integrations of more than 2 weeks" for their global toy model (conclusions) {txt}. Their three-tier L96 experiment is a short-range emulation, not a closure (§2.1) {txt}.
- **Reservoirs on reduced observables.** Vlachas et al. (2020) find that "large scale RC models can be unstable" on reduced-order observables of single-scale L96, where gated recurrent networks stay stable (abstract; §4.2, arXiv) {txt}.

For substrate closures this is the relevant failure: a reservoir closure is a learned memory closure of exactly this kind.

#### 4.5.3 Offline and Online Training as the Design Uses Them

Rasp's online method needs a truth run in parallel with the closed model; on L96 the truth is cheap. The design's online mode (§3.3) corrects $W$ from departures of the closed model from the truth over a window. That is Rasp's algorithm with nudging. Rasp's own view is that it is unnecessary on L96 for networks. Whether it is needed for a substrate whose state drifts with its device (the design's §9) is an open question that the milestone can answer, but no published result answers it.

### 4.6 Reservoir Computing for Lorenz-96 and Geophysics

#### 4.6.1 Reservoirs as Emulators

**Lorenz 63 and Kuramoto–Sivashinsky.** Pathak et al. (2017) showed that an echo state network trained on Lorenz 63 and on the Kuramoto–Sivashinsky equation reproduces the attractor and its Lyapunov exponents {txt}. Pathak et al. (2018, PRL) extended this to large spatiotemporal systems by parallel reservoirs, each predicting a local region from its neighbourhood (title) {abs}; the details are {mem}.

**Three-tier L96.** On the three-tier L96 (§4.3.2), Chattopadhyay et al. (2020) compare an echo state network, a feed-forward network and an LSTM, all trained on $X$ alone {txt}:
- the echo state network has $D = 5000$, spectral radius $\rho = 0.1$ and a nonlinear transformation of the readout;
- the feed-forward network has four hidden layers of 100 and steps by Adams–Bashforth;
- the LSTM has $q = 3$.

Their results (§3) {txt}:
- the echo state network predicts best: a horizon at error $e = 0.3$ of 2.3 MTU for the best initial state and 0.7 MTU for the worst, against best horizons of 1.2 for the feed-forward network and 1.7 for the LSTM;
- its error falls by a factor of three from $D = 500$ to $D = 5000$ and saturates by $D = 20\,000$;
- the cost is 16 GB and about 6 CPU hours at $D = 5000$, and 64 GB and about 18 CPU hours at $D = 20\,000$.

In free runs of $4\times10^6$ steps, the PDFs of the echo state network and the LSTM match the truth "even at the tails", with deviations "comparable to the deviations of the pdf's obtained from true data using the same number of samples", while the feed-forward network's tails deviate (§3.4) {txt}.

**Single-scale L96.** Vlachas et al. (2020) find reservoirs best on the full state of single-scale L96, with a valid prediction time of about 2.31 at $F = 8$ and 2.35 at $F = 10$ (§4.2, arXiv) {txt}. When only a reduced-order observable is available, however, "iterative forecasts of RC suffer from instabilities" while gated networks stay stable (Fig. 3 caption) {txt}. In parallel form, "RCs with $d_h \in \{6000, 12000\}$ nodes are needed to match the predictive performance of an LSTM with 100 nodes" (Fig. 10 caption, arXiv) {txt}.

**Global atmospheric models.** Arcomano et al. (2020) built a parallel reservoir model of the global atmosphere at low resolution. It beats persistence and climatology for three days in mid-latitudes but not in the tropics (abstract) {abs}.

#### 4.6.2 The Reservoir Reduced to a Polynomial

**Next-generation reservoir computing (NG-RC).** Gauthier et al. (2021) replace the reservoir by a feature vector of the input at $k$ time-delayed samples spaced by $s$, with its quadratic monomials, and a linear readout {txt}. On Lorenz 63 with $k = 2$, $s = 1$, 28 features and 400 training points at $dt = 0.025$, it trains in under 10 ms and forecasts for about five Lyapunov times {txt}. The arXiv version claims a cost 33 to 162 times lower than a traditional reservoir and more than $10^6$ times lower than a high-accuracy one {txt}.

**NG-RC on three-tier L96.** Barbosa and Gauthier (2022) use one local NG-RC per slow variable: two neighbours on each side, $k = 3$ delays, quadratic monomials, 136 features, ridge $\alpha = 10^{-2}$ {txt}. They reach a mean horizon of $0.66 \pm 0.15$ MTU over 100 initial conditions, about $3.2 \pm 0.7$ days, with training 3 to 4 orders of magnitude faster than a traditional reservoir {txt}.

**Polynomial regression against echo state networks.** Pyle et al. (2021) show that an echo state network of low spectral radius ("LSR-ESN") reduces, in the limit that makes it work, to a polynomial regression on the current state. Their words: "state-of-the-art LSR-ESNs reduce to a polynomial regression model" (abstract; §4) {txt}. They compare it directly with a quartic polynomial regression (D2R2) on Chattopadhyay et al.'s data (§5) {txt}:
- **Horizons.** D2R2 reaches a mean horizon of $1.60 \pm 0.53$ MTU against 1.25 for LSR-ESN.
- **Cost.** D2R2 costs 9178 FLOPs per step against 4 547 992 for the ESN with $N = 1500$, a factor of 496 (77.7 on Lorenz 63).
- **Precision.** At 16-bit precision D2R2 falls by 13.1% to 1.39 MTU, while LSR-ESN falls by 55% to 0.563 MTU and HSR-ESN by 76%.

For the milestone, this is the direct evidence for the design's H1: on two-tier and three-tier L96 a digital polynomial on the slow state is at least as accurate as an echo state network and several hundred times cheaper.

#### 4.6.3 Hybrids

Pathak et al. (2018, Chaos) combine a reservoir with an imperfect knowledge-based model. On Lorenz 63 and Kuramoto–Sivashinsky the hybrid predicts "for a much longer period of time than either its machine-learning component or its model-based component alone" (abstract) {abs}. Wikner et al. (2020) make the hybrid parallel (CHyPP) and use it explicitly as a subgrid-scale closure: Lorenz's Model III as truth, Model II (without the small-scale component) as the imperfect model {txt}. Arcomano et al. (2022) apply CHyPP to a low-resolution atmospheric general circulation model {abs}:
- it gives better forecasts than the host model for 7 to 8 days;
- it beats a hybrid with linear regression in place of the reservoir;
- a ten-year hybrid simulation has "substantially smaller systematic errors and more realistic variability than the host AGCM".

This is the only report found of a reservoir closure run for climate-length times in a general circulation model.

#### 4.6.4 Physical Reservoirs and Their Noise

**Capacity under noise.** Dambre et al. (2012) define the information-processing capacity of a dynamical system and show that noise reduces the usable capacity, the more so for more nonlinear functions (Fig. 4) {txt}.

**Noise as the limiting factor.** Tanaka et al. (2019), reviewing physical reservoirs, write that "a critical limiting factor for reservoir prototypes is the impact of noise on performance" {txt}.

**Sensitivity of the readout.** Platt et al. (2022, §5.8) find that a reservoir forecasting L96 is "quite sensitive to additive noise", with "a sharp decrease in prediction quality with even a small amount of noise". This is consistent with their observation that "even casting double precision floating point numbers in $W_{\rm out}$ to single precision can cause similar degradation" {txt}. They also find that the noise-as-regulariser effect reported elsewhere "is not true in general" {txt}. They read the stability of the autonomous reservoir from the eigenvalues of the Jacobian of its map at its fixed point, and its fitness as a driven system from the conditional Lyapunov exponents of its synchronisation manifold {txt}.

**An optical reservoir.** Rafayelyan et al. (2020) built an optical reservoir of up to 50 000 nodes on Kuramoto–Sivashinsky {txt}:
- the optics are parallel, but "the computation time of our optical scheme is only linearly dependent on the number of photonic nodes of the network, which is due to electronic overheads" (abstract);
- the light modulator and camera run at about 50 and 64 Hz (App. A).

At 50 Hz a closure called once per forecast step of 0.005 MTU would take 4 s per MTU per member, and a climate run of 10 000 MTU about 11 h per member (own arithmetic, one call per step; RK2 doubles it if the closure is evaluated at both stages). The run lengths of §4.8.5 bound which slow substrates can be judged on climate at all.

No paper found places a physical reservoir, with its noise, inside a coupled L96 or any coupled climate model. The closest are noiseless digital reservoirs used as closures (Wikner et al. 2020; Arcomano et al. 2022) {abs/txt as above}.

### 4.7 Noise as a Resource and the Demand for Random Numbers

**The case for stochastic models.** Palmer (2019) argues that weather and climate models should be stochastic, with noise representing unresolved scales and permitting reduced precision (title) {abs}; the content is {mem}. Berner et al. (2017) review stochastic parametrisation: it gives "more reliable probabilistic forecasts of weather and climate" and "reduces systematic model bias" (abstract) {abs}.

**Reduced precision and stochastic rounding.**
- **Paxton et al. (2022).** On Lorenz 63, a shallow-water model and SPEEDY, single precision is "more than enough" for climate statistics and half precision is "often sufficient", and stochastic rounding "can mitigate rounding error across a range of applications" (abstract) {abs}. Their Lorenz test is the three-variable Lorenz 63 system, not L96 {txt}. Five control and five competing runs of 220 000 time units each, the first 20 000 discarded, were integrated by RK4 at $dt = 0.002$ (§2) {txt}. They judged the competitor by its ensemble-mean Wasserstein distance from the controls, against the distance between two double-precision runs from different initial states as the floor (§2) {txt}. They also note that the Wasserstein-1 distance bounds the error of every Lipschitz observable, by the Kantorovich–Rubinstein duality (App. A) {txt}.
- **Kimpson et al. (2023)** extend this to climate change at reduced precision with stochastic rounding (title) {abs}.
- **Croci et al. (2022)** review the implementation and error analysis of stochastic rounding (title) {abs}.

**The demand for random numbers in the milestone** (own arithmetic, from the schemes of §4.4.2):
- an additive or SD AR(1) closure draws one normal variate per slow variable per forecast step, $K$ per step per member;
- Arnold's MA draws one per variable per step for two terms;
- with $K = 8$ and $\Delta t = 0.005$, that is $1600$ normal variates per MTU per member;
- a climate run of 10 000 MTU needs $1.6 \times 10^7$;
- a hindcast set of 300 initial states × 40 members × 2 MTU needs $3.8\times10^7$.

These are small numbers for a digital generator. The cost of noise in the closed model is therefore dominated by conversion and control, not by generation (the design's H3 already says so). The stringent property is the law of the variates: Gaussian, independent across $k$, and correlated in time only through the AR(1) recursion. A p-bit gives Bernoulli variates, which must be summed or shaped into normals. Camsari et al. (2017) and Borders et al. (2019) give the device (titles) {abs}; their rates and correlations are the subject of Parts 1–3.

**Low-precision arithmetic.** Klöwer, Düben and Palmer (2020) give the related evidence that 16-bit arithmetic suffices in a shallow-water model with error mitigation (title) {abs}. Thornes, Düben and Palmer (2017) give it for scale-dependent precision on the three-tier L96 (cited by Dueben and Bauer §2.1 and Chattopadhyay §2.1) {S}.

### 4.8 Evaluation of a Closed Model

#### 4.8.1 Short-Range Skill

**Ensemble-mean error and spread.** The papers judge an ensemble by the RMSE of its mean at fixed leads (Gagne eq. 7; Kühbacher §3) {txt} and by the spread–error relation. For an unbiased, reliable ensemble of $M$ members, $\frac{M}{M-1}\,\overline{\text{ensemble variance}} = \frac{M}{M+1}\,\overline{\text{squared error of the mean}}$ (Gagne eq. 8, after Leutbecher and Palmer 2008) {txt}. Gagne et al. use 40 members, for which the factors are near one {txt}. Kühbacher et al. add a pattern correlation (ANCR) that "quantifies spatial pattern agreement" {txt}.

**Probabilistic scores.** Arnold et al. score at a lead of 0.6 MTU ("3 atmospheric days") (§4) {txt}:
- the ranked probability skill score on the ten climatological deciles;
- the ignorance skill score, with Roulston and Smith's $N+1$ categories;
- the Brier score for the upper tercile, which "gave very similar results to the RPS".

**The CRPS.** The CRPS, which the design names (§3.4) and the climate domain computes, is not used by the L96 closure papers read here. It is a strictly proper score (Gneiting and Raftery 2007) {mem}, and its reliability–resolution decomposition for ensembles is Hersbach's (2000) {mem}. Its use on L96 would be new, and unobjectionable.

**Horizons.** Emulation papers report a horizon: the first time the normalised error passes a threshold.
- **Threshold 0.3.** Chattopadhyay et al. use $e = 0.3$ (§3.1) {txt}, Barbosa and Gauthier NRMSE $= 0.3$ {txt}, and Platt et al. 0.3 {txt}.
- **Threshold 0.5.** Vlachas et al. use 0.5, which Platt et al. note when comparing their results with Vlachas et al.'s {txt}.

Horizons from different thresholds are not comparable.

#### 4.8.2 Long-Run Statistics

**The marginal law of $X_k$** is the "climate" of every closure paper (Arnold §6; Gagne §3.5; Kühbacher App. E; Crommelin §5) {txt}. Its distance from the truth's is measured in several ways.

- **Hellinger distance, in three normalisations:**
  - Arnold et al. define $H^2(p,q) = \frac12\int(\sqrt p - \sqrt q)^2\,dx$ (eq. 6.2) and plot that quantity {txt}.
  - Gagne et al. write the same integral and call it $H$ (eq. 9) {txt}.
  - Kühbacher et al. take its square root (App. E, eq. 11) {txt}.
  - tyche's `multivariate/dissimilarity.hpp` computes $\sqrt{\sum(\sqrt{p_b} - \sqrt{q_b})^2}$ without the factor $\tfrac12$ (Legendre and Legendre's D17), which is $\sqrt2$ times Kühbacher's {txt}.

  A tolerance on "the Hellinger distance" means nothing until the normalisation is declared.
- **Kullback–Leibler divergence.** It gave "very similar results" to Hellinger in Arnold et al. (§6, Fig. 8) and "no additional information" in Gagne et al. (§3.1) {txt}.
- **Kolmogorov–Smirnov statistic.** It was used by Wilks (cited by Arnold §6) {txt}. Arnold et al. dropped it as less smooth than Hellinger {txt}; Kühbacher et al. report it beside Hellinger (Table A1) {txt}.
- **Wasserstein-1 distance.** It is not used in the L96 closure papers read here. Paxton et al. (2022) use it for climate statistics at reduced precision, with the Kantorovich–Rubinstein duality as its interpretation: it bounds the difference of the expectation of every 1-Lipschitz observable (App. A) {txt}. The design's choice of $W_1$ (§3.4) has that justification, which Hellinger lacks. Hellinger and KL have the advantage of insensitivity to the units of $X$, and of direct comparability with the published anchors.

**Estimation of the densities.** The estimators differ:
- kernel density estimates in Gagne et al. and Chattopadhyay et al. {txt};
- histograms on shared bins in Kühbacher et al. {txt};
- for $W_1$ in one dimension, sorted samples in the design (no estimator needed).

**Space and time.** Further measures:
- the spatial and temporal correlations of $X$ (Gagne Fig. 7) {txt};
- the autocorrelation of $X_k$, the cross-correlation of $X_k$ with $X_{k+1}$, and the variance and mean amplitude of the travelling waves by wavenumber (Crommelin §5) {txt};
- wavelet power spectra (Gagne §3.6), which "revealed that some of the GANs added energy to the system either at long periods or across all periods" (§5) {txt}.

**Regimes.** Christensen, Moroz and Palmer (2015) found, for this configuration, two regimes: a common one (frequency about 80%) of wave-2 behaviour and a rarer one of wave-1 behaviour (as reported by Gagne §3.1) {S: Gagne et al.}. Gagne et al. classify states by a two-state hidden Markov model on the norms of the projections of $X$ on wavenumbers 1 to 4. They compare the conditional joint laws and the stochastic matrix of transitions (§3.5) {txt}. In their results, GANs switch regimes slightly more often than the truth, and the polynomial slightly less (§3.5) {txt}.

**Extremes and global observables.** Hu, Bódai and Lucarini (2019) examine:
- the global observables $\sum_k X_k^2$ and $\sum_k X_k$ as well as the local $X_k$;
- extremes by block maxima and peaks over thresholds, from $3.2\times10^5$ steps ($3.2\times10^6$ samples of the local observable) (§3–4) {txt}.

#### 4.8.3 Stability

No paper read here reports, for L96, a share of runs that stay bounded or a time to the first unbounded run. Stability on L96 appears only as a qualitative failure:
- Arnold's multiplicative noise at large amplitude and perturbed-parameter models (§4.4.2) {txt};
- Gagne's GANs "trapped within one regime" (§5) {txt};
- Vlachas's reservoir forecasts that diverge on reduced observables {txt}.

Elsewhere it appears as a time to failure:
- Dueben and Bauer's two weeks {txt};
- Brenowitz and Bretherton's "few days" {abs}.

**Collapse rather than divergence.** Paxton et al. report that a Lorenz 63 integration in Float16 is forced "into an early periodic orbit" and one in BFloat16 "collapsed on a point attractor", both improved by stochastic rounding (§2) {txt}. That is a failure of fidelity, not of boundedness. The proposition of §4.9.3 shows that, in continuous time and with a stable integrator, it is the only kind of failure open to a closure of bounded output on L96.

#### 4.8.4 Metrics by Paper

| Paper | Short range | Long run | Stability | Sampling floor shown |
|---|---|---|---|---|
| Arnold et al. 2013 | RPSS, IGNSS, BS at 0.6 MTU; reliability | $H^2$, KL (KS dropped) | qualitative | no |
| Gagne et al. 2020 | RMSE and spread at leads to 2 MTU | "$H$" ($=H^2$ above), KL, spatial and temporal correlation, HMM regimes, wavelet spectra | regime trapping | yes: pairs $X_j$, $X_k$ |
| Kühbacher et al. 2026 | RMSE, ANCR, spread–error, spread decomposed | $H$ (square root), KS | — | no |
| Crommelin and Vanden-Eijnden 2008 | ensemble mean and spread | PDF, ACF, CCF, wave statistics | — | no |
| Hu, Bódai and Lucarini 2019 | — | PDFs of local and global observables, extremes (GEV, GPD) | — | error bars from 10 variables |
| Rasp 2020 | — | convergence of the learned $X$–$B$ curve to the offline fit (Fig. 4) | stable by statement (§4.4) | no |
| Chattopadhyay et al. 2020 | horizon at $e = 0.3$, mean error $E$ | KDE of PDFs and tails, by quartile of the run | — | yes: truth sets of $10^6$ samples |
| Pyle et al. 2021 | horizon | — | — | 100 trials |
| Paxton et al. 2022 (Lorenz 63) | — | $W_1$ of the 3-D law, Sinkhorn divergence, 1-D marginals | collapse to orbit or point | yes: two high-precision runs |

All entries are {txt}.

#### 4.8.5 Sampling Error and Run Lengths

**Run lengths in the literature:**
- **Climate runs:** 10 000 MTU (about 140 "atmospheric years") in Arnold et al. (§6) and Gagne et al. (§3.5); ten independent runs of 10 000 MTU in Kühbacher et al. (App. E); $4\times10^6$ steps of 0.005 (20 000 MTU) in Chattopadhyay et al. (§3.4) {txt}.
- **Hindcasts:** 300 initial states spaced 10 MTU (Arnold §3(a)) or 20 MTU (Kühbacher §3); 751 states (Gagne) {txt}. Arnold et al. chose their spacing "to ensure adjacent initial conditions are uncorrelated — the temporal autocorrelation of the X variables is close to zero after 10 MTU" (§3(a)) {txt}.
- **Training:** 2000 MTU (Gagne), 3000 MTU (Kühbacher), 3000 MTU for Arnold's fit (Fig. 2) {txt}.

**Sampling floors.** Two practices give a sampling floor for a long-run distance:
1. **Between variables.** By symmetry the $K$ slow variables are identically distributed, so the distance between the laws of $X_j$ and $X_k$ in the truth, $j \neq k$, estimates the floor for one variable's law at the run's length (Gagne Fig. 4(b), Fig. 6) {txt}.
2. **Between independent runs.** The distance between two independent truth runs (or truth subsets) of the same length as the model's run is the floor (Chattopadhyay Fig. 9; Paxton §2, where the "Float64 competitor" plays this part) {txt}.

**A scaling for the floor** (own derivation, to first order). Take a histogram with $B$ bins of a stationary sequence of $N$ samples. Its effective size is $N_{\rm eff} \approx N/(1 + 2\sum_{l\ge1}\rho_l)$, with $\rho_l$ the autocorrelation at lag $l$ of the bin indicators, approximated by that of $X_k$. The expected squared Hellinger distance (square-root normalisation) between the empirical and the true law is then approximately $(B-1)/(8N_{\rm eff})$, and between two independent empirical laws of equal size about $(B-1)/(4N_{\rm eff})$. This follows from the multinomial variance and $\sqrt{\hat p} - \sqrt p \approx (\hat p - p)/(2\sqrt p)$. The floor of the distance itself therefore falls only as $T^{-1/2}$ in the run length $T$. Halving a tolerance on $H$ requires four times the run.

Arnold et al. bound the decorrelation of $X_k$ only from above (near zero after 10 MTU) {txt}; its integrated autocorrelation time was not read in any paper and must be measured. The formula fixes how run length and tolerance trade, not their values.

**Tolerances should be multiples of the floor.** The anchors differ by about 0.01 in Kühbacher's normalisation (0.0416 deterministic, 0.0311 cubic with AR(1)) {txt}. For a tolerance to separate closures of that quality, the floor at the chosen length must be well below 0.01. Gagne's crosses and Chattopadhyay's green lines show the floor directly, and the milestone should do the same rather than rely on the scaling.

**Short-range skill.** For Gaussian errors the relative standard error of a mean squared error over $n$ independent values is $\sqrt{2/n}$ (own arithmetic). That is about 8% for 300 initial states and one variable, and about 3% if the $K = 8$ variables of each state are pooled as independent, which their near-zero spatial correlation of residuals makes plausible but does not prove. Differences between closures smaller than that are not resolved. Comparing closures on the same initial states and the same noise seeds (paired differences) reduces the error further.

### 4.9 Theory: Error Propagation, Shadowing and Coupled Stability

#### 4.9.1 Grönwall's Bound and Its Reach

Let $x(t)$ solve $\dot x = f(x) + B(x,y)$ (the truth projected on the slow variables) and $\hat x(t)$ the closed model $\dot{\hat x} = f(\hat x) + \hat B(\hat x)$. Suppose $f + \hat B$ is Lipschitz with constant $L$ on a set containing both trajectories, and the closure's error along the truth is $|B(x(t), y(t)) - \hat B(x(t))| \le \varepsilon$. Then $e = \hat x - x$ satisfies $|\dot e| \le L|e| + \varepsilon$, and with $e(0) = 0$,

$$|e(t)| \le \frac{\varepsilon}{L}\left(e^{Lt} - 1\right).$$

This is the design's P1. Two remarks qualify it (own derivations):

1. **The constant $L$ is that of the closed model.** It contains the closure's Jacobian $\partial\hat B/\partial X$ as well as the advection. A closure whose Jacobian is large, such as a reservoir readout with large weights, enlarges $L$ even when $\varepsilon$ is small. This is the mechanism by which Platt et al.'s single-precision readout degrades forecasts (§4.6.4).
2. **The bound has a short reach.** The leading exponent of the slow dynamics corresponds to a doubling time of about 1.6 days, or 0.32 MTU (Lorenz 1996, p. 14) {txt}, i.e. $L \gtrsim \ln 2/0.32 \approx 2.2$ per MTU. The bound grows by $e^{2.2} \approx 9$ per MTU. With $\varepsilon$ the residual's scale (Arnold's $\sigma \approx 2$, Table 2) {txt}, the bound is 1.8 at 0.5 MTU and 7.3 at 1 MTU (own arithmetic): several units of $X$ within one MTU. It says little at the leads of the hindcasts and nothing about climate.

For a stochastic closure the comparison is in law, not pathwise, and the bound does not apply at all. The error of a stochastic closure is $O(\sigma)$ by construction, and its merit is the law it induces.

#### 4.9.2 Shadowing and the Invariant Measure

Hammel, Yorke and Grebogi (1987) showed that numerical orbits of a chaotic map can be shadowed by true orbits for long times (title) {abs}; their theorem's hypotheses are {mem}. The shadowing lemma of uniformly hyperbolic systems gives, for every pseudo-orbit with small one-step errors, a true orbit that stays close for all time {mem}. It follows that the invariant measure of a small perturbation is close to the original's when the system is structurally stable {mem}.

Two-scale L96 is not known to be uniformly hyperbolic {mem}. Without hyperbolicity, small perturbations can change the attractor and its statistics discontinuously. The relevant theory is then linear response, which Wouters and Lucarini (2012) use to build the closure of §4.4.3 {mem}.

The practical consequence is that nothing in the theory guarantees that a closure with a small one-step error has a nearby invariant measure. Fidelity of climate must be measured in the coupled runs, as the design (§3.5) already states. Empirically the literature does find weather skill and climate fidelity correlated on L96:
- Arnold et al. §6 and §8 {txt};
- Gagne et al. §5, "Models which produce weather forecasts with a lower RMSE also show good statistics on climate timescales", while reliability "is a poor predictor of climate performance" {txt}.

Arnold's two branches show the correlation is not a theorem {txt}.

#### 4.9.3 Boundedness of the Closed Lorenz-96 System

**Proposition** (own derivation). Let $E = \frac12\sum_k X_k^2$. The advection term of L96 conserves $E$: $\sum_k X_k X_{k-1}(X_{k+1} - X_{k-2}) = 0$ by cyclic reindexing {mem for the identity; it is standard}. For the closed model $\dot X_k = -X_{k-1}(X_{k-2}-X_{k+1}) - X_k + F + \hat B_k$,

$$\dot E = -2E + \sum_k (F + \hat B_k) X_k \le -2E + \lVert F\mathbf 1 + \hat B\rVert\,\sqrt{2E}.$$

Hence, if $\lVert\hat B\rVert \le \beta$ for all time, $\limsup_{t\to\infty}\sqrt{2E} \le \sqrt K\,|F| + \beta$. Every closure whose output is bounded therefore yields a bounded closed model in continuous time, whatever its state, noise or drift. Such closures include:
- a reservoir read through a converter of finite range;
- a network with saturating output;
- a clipped polynomial;
- additive noise with bounded increments.

**Consequences:**
1. **Where unboundedness can come from.** More generally, the same estimate bounds the closed model whenever $\hat B(X)\cdot X \le (1-\delta)\lVert X\rVert^2 + C$ for some $\delta > 0$ and $C$. In continuous time, unboundedness requires a closure that grows at least linearly in $|X|$ with a sign that defeats the damping.
2. **The published cubic violates the hypothesis.** The cubic fits of §4.4.1 are unbounded and anti-dissipative in their far field, so the reference closure is bounded only while its trajectory stays where the linear term dominates (own derivation). Arnold's instabilities fit this reading (own reading; Arnold et al. give no mechanism):
   - multiplicative noise $U_p = (1 + e)U_{\rm det}$ amplifies the anti-dissipative far field when $e > 0$ is large;
   - when $e < -1$ it reverses the damping of the linear part near the attractor. Under a Gaussian law of $e$ with $\sigma = 0.469$ ($c = 10$) that happens with probability $\Phi(-2.13) \approx 0.017$ per draw, and with $\sigma = 0.94$ with probability $\Phi(-1.06) \approx 0.14$;
   - this is consistent with the instability Arnold et al. report above $2\sigma_{\rm meas}$, and with the perturbed-parameter models that fail at large scale factors.
3. **The integrator.** In discrete time the explicit integrator adds a separate condition: the step must keep $\Delta t\,\lambda$ inside the stability region for the eigenvalues $\lambda$ of the closed model's Jacobian. A closure with a large Jacobian can violate it at $\Delta t = 0.005$ though the continuous model is bounded.

For the design, "the share of runs that stay bounded" (§3.4) is then identically one for every bounded-output substrate closure, if the integrator is stable. The failures to be measured are those of fidelity: collapse onto a fixed point or a periodic orbit (Paxton), trapping in one regime (Gagne), and drift of the invariant law.

#### 4.9.4 Stability of a Coupled Learned Closure with Memory

For a closure with state, $\dot s = F_C(s, X)$, $\hat B = G_C(s, X)$, the closed model's linearisation about a trajectory is

$$\frac{d}{dt}\begin{pmatrix}\delta X\\ \delta s\end{pmatrix} = \begin{pmatrix} Df + \partial_X G_C & \partial_s G_C\\ \partial_X F_C & \partial_s F_C\end{pmatrix}\begin{pmatrix}\delta X\\ \delta s\end{pmatrix}.$$

The echo-state property of the reservoir alone concerns $\partial_s F_C$ (contraction, or negative conditional Lyapunov exponents; Platt et al.) {txt for the conditional exponents}. Brenowitz et al. (2020) diagnose the coupled block on a linearised wave model {abs}.

The loop $\partial_X F_C$ followed by $\partial_s G_C$ can make the coupled system unstable when each part is stable alone. A small-gain condition (the product of the parts' gains below one) suffices for stability of the loop {mem: Zames's small-gain theorem}, but it is conservative.

For L96, §4.9.3 shows that such instability cannot produce unbounded $X$ if $G_C$ is bounded. It can produce spurious attractors. Those are what Vlachas et al. describe as reservoir instability on reduced observables {txt}, and what a physical reservoir with noise is expected to show (H4).

### 4.10 Insufficiency in the Infrastructure

**The climate domain's `predictability` module** (ADR 0195; `domains/climate/predictability/include/climate/predictability/predictability.hpp`) holds the two-scale system and one closure experiment. It is insufficient for the milestone in seven ways (all {txt} from the header):

1. **No interface for an external closure.** The closure is an internal lambda of `fit_renormalized_subgrid_parameterization`. No interface lets an external closure (a substrate, a network, a delay polynomial) be called once per forecast step with $X$ and return $\hat B$.
2. **No published configuration.** Its configuration (`SubgridClosureParams`: $K = 8$, $J = 10$, $F = 20$, $\Delta t_{\rm truth} = 0.005$, $\Delta t_{\rm fc} = 0.01$, instantaneous target) matches none of §4.3. Its numbers cannot be checked against Arnold's coefficients or Kühbacher's distances.
3. **One closure only.** The closure is fixed as a cubic with AR(1) residual. There is no white, state-dependent, multiplicative or MA noise, no conditional Markov chain, no delay polynomial, no network.
4. **A clamp on memory.** $\phi$ is clamped to $[0, 0.995]$. At $\Delta t_{\rm fc} = 0.01$ that caps the residual's memory at $-0.01/\ln 0.995 \approx 2.0$ MTU (own arithmetic). This is harmless for Arnold's 0.36–0.71 MTU, but it would cut Hu et al.'s 17 MTU by a factor of eight.
5. **A different far field.** The cubic is extrapolated linearly beyond 1.5 times the attractor's span. This replaces the cubic's anti-dissipative far field (§4.4.1). It is a sound safeguard, but it should be declared, since it makes the closure differ from every published one on excursions.
6. **No long-run statistics.** There are no long free runs, distances between invariant laws, correlations, wave statistics, regimes, or sampling floors. There is no measure of stability or collapse.
7. **Short-range skill is present.** RMSE, CRPS, spread–skill ratio, ACC and an error-growth horizon are computed (`evaluate_ensemble_skill_by_lead`), which covers §4.8.1 except reliability diagrams and IGNSS.

**tyche.** `multivariate/dissimilarity.hpp` has a Hellinger distance between abundance vectors, normalised as $\sqrt{\sum(\sqrt p - \sqrt q)^2}$. That is $\sqrt 2$ times Kühbacher's and the square root of twice Arnold's $H^2$ {txt}. No two-sample Kolmogorov–Smirnov statistic, Wasserstein-1 distance between empirical laws, KL divergence between densities, or kernel density estimate was found by a search of the foundations' headers. kinesis's `transitions/space.hpp` uses $W_2$ through quantile charts for histograms {txt for the comment}, which is close but not the design's $W_1$.

**kinesis `coupling`.** `composite.hpp` merges flows exactly, joins actions, or co-simulates parts by an explicit Jacobi scheme with inputs held over a communication step $H$, first-order in $H$ (Kübler and Schiehlen 2000; Gomes et al. 2018, as cited there) {txt}. Its parts must be systems declared in kinesis's script language. A C++ substrate simulator of the physical-computing domain is not such a part. The closed model of the design therefore needs:
- a part that wraps a foreign stepper;
- $H$ equal to the forecast step, with the closure's output held over the step as Arnold et al. hold their noise (§4.4.2).

Stochastic parts are already stepped by Euler–Maruyama from their own streams {txt, `composite.hpp` lines 17–19}, so reproducible noise per part is present.

### 4.11 Insufficiency in the Field

1. **No physical substrate has been coupled.** No paper found places a physical computing substrate, with its noise, drift and converters, inside a coupled L96 or any coupled climate model. Physical reservoirs have been judged only as open-loop forecasters (Rafayelyan et al. 2020 on Kuramoto–Sivashinsky) or as digital reservoirs (Arcomano et al. 2022) {txt/abs}.
2. **No energy per simulated time unit.** No closure paper reports the energy or time per simulated time unit of the closed model at matched skill:
   - Pyle et al. count FLOPs per step {txt};
   - Chattopadhyay et al. report training memory and CPU hours {txt};
   - Gauthier and Barbosa report training times {txt}.

   The design's measure (§4.1) has no published counterpart.
3. **No common protocol.** There is no common evaluation protocol:
   - Hellinger is defined three ways (§4.8.2);
   - the time unit is 5 days or 3.75 days (§4.2.4);
   - horizons use thresholds of 0.3 or 0.5 (§4.8.1);
   - the target is instantaneous or diagnosed (§4.2.3);
   - sampling floors are shown in a minority of papers (§4.8.4).
4. **L96 does not test stability.** For deterministic networks, Rasp (2020) says offline closures on L96 are stable and unbiased, and his footnote links a blog titled "Lorenz 96 is too easy" {txt}. Instability results come from general circulation models, not L96.
5. **Weak separation is little studied.** Only Arnold et al. ($c = 4$) and Crommelin and Vanden-Eijnden ($\varepsilon = 0.5$) study weak time-scale separation. Learned closures are almost all tested at $c = 10$ {txt}.
6. **Robustness to perturbation is reported rarely.** It appears only in Pyle et al. (16-bit precision) and Platt et al. (additive noise; single precision) {txt}. Noise is otherwise studied as a parameter of a stochastic closure, not as a defect of the hardware that computes a deterministic one.
7. **Matched-skill comparisons with cost are rare.** Pyle et al. alone compare closures or emulators at stated cost and skill on L96 {txt}.

### 4.12 Consequences for the Design

The numbers refer to the design's sections.

1. **§3.3, correction.** The sentence "Rasp (2020) showed this for networks on Lorenz-96" is not supported. Rasp writes that on L96 "an offline parameterization … is stable and does not show major biases", and uses L96 only to check that online learning recovers a good closure from a wrong one (§4.4) {txt}. The evidence for instability once coupled comes from general circulation models:
   - Rasp, Pritchard and Gentine 2018;
   - Brenowitz and Bretherton 2018, 2019;
   - Brenowitz et al. 2020.

   For reservoirs, there is Vlachas et al. 2020 on reduced observables of L96. The online mode should be kept for substrates that drift (§9, P4), where it answers a question no paper has asked. It should not be presented as needed for networks on L96.
2. **§3.1, configuration of the milestone.** Take as the reference configuration the one shared by Wilks, Arnold, Gagne and Kühbacher:
   - **Parameters:** $K = 8$, $J = 32$, $F = 20$, $h = 1$, $b = 10$, $c = 10$, with $c = 4$ as the hard case of weak separation;
   - **Integration:** truth by RK4 at 0.001 (Arnold: adaptive, maximum 0.001), forecast model by RK2 at 0.005, noise held over each step;
   - **Data:** fit on 2000–3000 MTU.

   This makes every published number an acceptance check:
   - Arnold's cubic coefficients and Table 2;
   - Kühbacher's $H = 0.0416$ and $0.0311$ and KS $= 0.0160$ and $0.0124$ (square-root normalisation);
   - Gagne's RMSE curves.

   The domain's present defaults ($J = 10$, $\Delta t_{\rm fc} = 0.01$) should become a declared variant, not the reference. For network closures and for comparison with Rasp, add Lorenz's own $K = 36$, $J = 10$, $F = 10$ (§4.2.2).
3. **§3.2, the target.** The design defines $B_k$ as the instantaneous coupling. The anchors of item 2 use the diagnosed tendency over $\Delta t$ (§4.2.3), which also absorbs the integrator's error at that step. The design should:
   - declare which target each closure is trained on;
   - train on the diagnosed tendency for the reference configuration, so that the anchors apply;
   - note that a closure trained so is specific to its $\Delta t$ and integrator.
4. **§3.4, long-run measures.** Declare the normalisation of every distance. Recommended set:
   - Hellinger with the square root (Kühbacher eq. 11) and KS, for comparison with the anchors;
   - $W_1$, for its duality with Lipschitz observables (Paxton);
   - the autocorrelation of $X_k$ and the cross-correlation of $X_k$, $X_{k+1}$ (Crommelin);
   - wave variance by wavenumber;
   - the two-regime HMM on the norms of wavenumbers 1–4 with its transition matrix (Gagne; Christensen);
   - the global observables $\sum X_k^2$ and $\sum X_k$ (Hu).

   The energy spectrum the design names is the wave variance by wavenumber.
5. **§3.4, tolerances.** State every long-run tolerance as a multiple of the sampling floor at the run's length. Measure the floor as the distance between independent truth runs (or between $X_j$ and $X_k$) of equal length (Gagne; Chattopadhyay; Paxton). The floor falls as $T^{-1/2}$ (§4.8.5), so a tolerance fixes a run length, and P3's upper confidence bound should be computed from replicate runs, not from one.
6. **§3.4, run lengths.**
   - **Climate:** at least 10 000 MTU per closure, preferably ten independent runs of that length (Kühbacher).
   - **Hindcasts:** at least 300 initial states spaced at least 10–20 MTU, with 20–40 members.
   - **Training:** 2000–3000 MTU, disjoint from the test data.

   For slow physical substrates this is decisive. At 50 Hz (Rafayelyan's modulator), one run of 10 000 MTU at $\Delta t = 0.005$ takes about 11 hours per member (§4.6.4). The design should state how slow substrates are judged on climate: in full, in emulation with a measured noise model, or not at all.
7. **§3.4, stability.** By the proposition of §4.9.3, every closure of bounded output gives a bounded closed L96 in continuous time. "The share of runs that stay bounded" then measures only the integrator's stability and closures that are unbounded. Among those are the published cubic fits themselves, whose far field is anti-dissipative (§4.4.1), and multiplicative noise. Replace or supplement it with:
   - collapse onto a fixed point or periodic orbit (Paxton);
   - trapping in one regime (Gagne);
   - drift of the invariant law between the halves of a run;
   - for discrete time, violation of the integrator's stability region.
8. **§3.5, P1.** State $L$ as the Lipschitz constant of the closed model, including the closure's Jacobian. Add that for a stochastic closure the comparison is in law, so P1 does not apply. Add P5: the boundedness proposition of §4.9.3 with its hypothesis (bounded closure output, or $\hat B\cdot X \le (1-\delta)\lVert X\rVert^2 + C$), so that the platform can certify boundedness before a run. Note that the reference cubic does not satisfy it globally, and that the climate domain's linear extrapolation makes it do so.
9. **§13, H1** is well posed and has direct support. Pyle et al. find a quartic regression more accurate than an echo state network on three-tier L96 at 496 times fewer FLOPs, and more robust to 16-bit precision. Barbosa and Gauthier find a local delay polynomial adequate {txt}. "Matched skill" must be read in law for stochastic closures.
10. **§13, H2** is well posed but may be vacuous on L96. The networks that suffice there are tiny:
    - Gagne: two hidden layers of 16; "adding neurons in each hidden layer did not improve performance";
    - Rasp: 1153 parameters {txt}.

    A crossover in $P$ is unlikely to be reachable at matched skill on L96, because a larger network does not improve skill. The design should say that H2 is tested on L96 only by forcing $P$, and properly in the later kernels (§5).
11. **§13, H3** is well posed, but the demand it concerns is small: $K$ Gaussian variates per step per member, 1600 per MTU at $K = 8$, $\Delta t = 0.005$ (§4.7). The test must fix the law required: Gaussian, independent across $k$ and across steps before the AR(1) recursion. A p-bit's Bernoulli output has to be shaped into it, and that shaping is part of the account.
12. **§13, H4** is well posed and supported in its premise:
    - Dambre: noise costs capacity;
    - Tanaka: noise is "a critical limiting factor";
    - Platt: a reservoir is "quite sensitive to additive noise", and single precision in the readout degrades it;
    - Pyle: the ESN loses 55% of its horizon at 16 bits.

    Two refinements follow:
    - "unstable" should be replaced by the failures of item 7;
    - the "delay polynomial" against which the reservoir's gain is measured should be specified as the local NG-RC of Barbosa and Gauthier (two neighbours, $k = 3$ delays, quadratic monomials, 136 features), the strongest digital memory closure of its kind on L96.
13. **§3.6, placement.**
    - **tyche** needs $W_1$ between empirical laws, the two-sample KS statistic, and a Hellinger distance between densities with a declared normalisation (its D17 differs from the climate literature's by $\sqrt2$).
    - **kinesis's `closures`** needs a part that wraps a foreign stepper and holds its output over the forecast step; its co-simulation already draws each stochastic part's noise from its own stream.
    - **The climate domain** needs the reference configuration, the diagnosed target, a per-step closure interface and the long-run measures of item 4, or these must be placed in kinesis and tyche and composed by the API.
14. **§5, K1 and K5 kept apart.** Chattopadhyay et al., Pyle et al., Barbosa and Gauthier, and Vlachas et al. emulate the slow dynamics (K5); they are not closures (K1). Their horizons are not comparable with closure skill and should not be cited as K1 results.
15. **§3.1, the time unit.** Declare 1 MTU = 5 days as Lorenz's convention, for reporting only. Note that Chattopadhyay et al. use 3.75 days for their three-tier system, so days reported in different papers are not comparable.

### References for Part 4

Every DOI marked [V] was resolved through the Crossref API in this session. Where a text was read in a version other than the published one, the version is named.

- Arcomano, T., Szunyogh, I., Pathak, J., Wikner, A., Hunt, B. R. and Ott, E. 2020. A machine learning-based global atmospheric forecast model. *Geophysical Research Letters* 47(9), e2020GL087776. doi:10.1029/2020GL087776 [V] (abstract read).
- Arcomano, T., Szunyogh, I., Wikner, A., Pathak, J., Hunt, B. R. and Ott, E. 2022. A hybrid approach to atmospheric modeling that combines machine learning with a physics-based numerical model. *Journal of Advances in Modeling Earth Systems* 14(3), e2021MS002712. doi:10.1029/2021MS002712 [V] (abstract read).
- Arnold, H. M., Moroz, I. M. and Palmer, T. N. 2013. Stochastic parametrizations and model uncertainty in the Lorenz '96 system. *Philosophical Transactions of the Royal Society A* 371(1991), 20110479. doi:10.1098/rsta.2011.0479 [V] (read in full in the authors' submitted manuscript; section, equation, table and figure numbers are the manuscript's).
- Barbosa, W. A. S. and Gauthier, D. J. 2022. Learning spatiotemporal chaos using next-generation reservoir computing. *Chaos* 32(9), 093137. doi:10.1063/5.0098707 [V] (read in full, arXiv:2203.13294).
- Berner, J., Achatz, U., Batté, L., Bengtsson, L., de la Cámara, A., Christensen, H. M., Colangeli, M., Coleman, D. R. B., Crommelin, D., Dolaptchiev, S. I., Franzke, C. L. E., Friederichs, P., Imkeller, P., Järvinen, H., Juricke, S., Kitsios, V., Lott, F., Lucarini, V., Mahajan, S., Palmer, T. N., Penland, C., Sakradzija, M., von Storch, J.-S., Weisheimer, A., Weniger, M., Williams, P. D. and Yano, J.-I. 2017. Stochastic parameterization: toward a new view of weather and climate models. *Bulletin of the American Meteorological Society* 98(3), 565–588. doi:10.1175/BAMS-D-15-00268.1 [V] (abstract read, arXiv:1510.08682).
- Borders, W. A., Pervaiz, A. Z., Fukami, S., Camsari, K. Y., Ohno, H. and Datta, S. 2019. Integer factorization using stochastic magnetic tunnel junctions. *Nature* 573(7774), 390–393. doi:10.1038/s41586-019-1557-9 [V] (title only).
- Brenowitz, N. D. and Bretherton, C. S. 2018. Prognostic validation of a neural network unified physics parameterization. *Geophysical Research Letters* 45(12), 6289–6298. doi:10.1029/2018GL078510 [V] (abstract read).
- Brenowitz, N. D. and Bretherton, C. S. 2019. Spatially extended tests of a neural network parametrization trained by coarse-graining. *Journal of Advances in Modeling Earth Systems* 11(8), 2728–2744. doi:10.1029/2019MS001711 [V] (abstract read, arXiv:1904.03327).
- Brenowitz, N. D., Beucler, T., Pritchard, M. and Bretherton, C. S. 2020. Interpreting and stabilizing machine-learning parametrizations of convection. *Journal of the Atmospheric Sciences* 77(12), 4357–4375. doi:10.1175/JAS-D-20-0082.1 [V] (abstract read, arXiv:2003.06549).
- Camsari, K. Y., Faria, R., Sutton, B. M. and Datta, S. 2017. Stochastic p-bits for invertible logic. *Physical Review X* 7(3), 031014. doi:10.1103/PhysRevX.7.031014 [V] (title only).
- Chattopadhyay, A., Hassanzadeh, P. and Subramanian, D. 2020. Data-driven predictions of a multiscale Lorenz 96 chaotic system using machine-learning methods: reservoir computing, artificial neural network, and long short-term memory network. *Nonlinear Processes in Geophysics* 27(3), 373–389. doi:10.5194/npg-27-373-2020 [V] (read in full).
- Chorin, A. J., Hald, O. H. and Kupferman, R. 2002. Optimal prediction with memory. *Physica D* 166(3–4), 239–257. doi:10.1016/S0167-2789(02)00446-3 [V] (record only; content {mem}).
- Christensen, H. M., Moroz, I. M. and Palmer, T. N. 2015. Simulating weather regimes: impact of stochastic and perturbed parameter schemes in a simple atmospheric model. *Climate Dynamics* 44(7–8), 2195–2214. doi:10.1007/s00382-014-2239-9 [V] (record only; its findings [S: Gagne et al. 2020, §3.1]).
- Croci, M., Fasi, M., Higham, N. J., Mary, T. and Mikaitis, M. 2022. Stochastic rounding: implementation, error analysis and applications. *Royal Society Open Science* 9(3), 211631. doi:10.1098/rsos.211631 [V] (title only).
- Crommelin, D. and Vanden-Eijnden, E. 2008. Subgrid-scale parameterization with conditional Markov chains. *Journal of the Atmospheric Sciences* 65(8), 2661–2675. doi:10.1175/2008JAS2566.1 [V] (read in full in the CWI preprint of the revised manuscript). The design's §15 does not list it; another DOI tried for it in this session (10.1175/2007JAS2223.1) belongs to an unrelated paper.
- Dambre, J., Verstraeten, D., Schrauwen, B. and Massar, S. 2012. Information processing capacity of dynamical systems. *Scientific Reports* 2, 514. doi:10.1038/srep00514 [V] (read in full).
- Dueben, P. D. and Bauer, P. 2018. Challenges and design choices for global weather and climate models based on machine learning. *Geoscientific Model Development* 11(10), 3999–4009. doi:10.5194/gmd-11-3999-2018 [V] (read in full).
- Fatkullin, I. and Vanden-Eijnden, E. 2004. A computational strategy for multiscale systems with applications to Lorenz 96 model. *Journal of Computational Physics* 200(2), 605–638. doi:10.1016/j.jcp.2004.04.013 [V] (record only; its form of the equations [S: Crommelin and Vanden-Eijnden 2008, §2]).
- Gagne, D. J., II, Christensen, H. M., Subramanian, A. C. and Monahan, A. H. 2020. Machine learning for stochastic parameterization: generative adversarial networks in the Lorenz '96 model. *Journal of Advances in Modeling Earth Systems* 12(3), e2019MS001896. doi:10.1029/2019MS001896 [V] (read in full in arXiv:1909.04711, the version submitted to the journal).
- Gauthier, D. J., Bollt, E., Griffith, A. and Barbosa, W. A. S. 2021. Next generation reservoir computing. *Nature Communications* 12, 5564. doi:10.1038/s41467-021-25801-2 [V] (read in full, with arXiv:2106.07688).
- Gneiting, T. and Raftery, A. E. 2007. Strictly proper scoring rules, prediction, and estimation. *Journal of the American Statistical Association* 102(477), 359–378. doi:10.1198/016214506000001437 [V] (record only; content {mem}).
- Gomes, C. et al. 2018. *ACM Computing Surveys* 51, 49 [S: cited so in kinesis's `coupling/composite.hpp`, line 20; title not checked].
- Hammel, S. M., Yorke, J. A. and Grebogi, C. 1987. Do numerical orbits of chaotic dynamical processes represent true orbits? *Journal of Complexity* 3(2), 136–145. doi:10.1016/0885-064X(87)90024-0 [V] (title only; content {mem}).
- Hersbach, H. 2000. Decomposition of the continuous ranked probability score for ensemble prediction systems. *Weather and Forecasting* 15(5), 559–570. doi:10.1175/1520-0434(2000)015<0559:DOTCRP>2.0.CO;2 [V] (record only; content {mem}).
- Hu, G., Bódai, T. and Lucarini, V. 2019. Effects of stochastic parametrization on extreme value statistics. *Chaos* 29(8), 083102. doi:10.1063/1.5095756 [V] (read in full, arXiv:1903.05514).
- Kimpson, T., Paxton, E. A., Chantry, M. and Palmer, T. 2023. Climate-change modelling at reduced floating-point precision with stochastic rounding. *Quarterly Journal of the Royal Meteorological Society* 149(752), 843–855. doi:10.1002/qj.4435 [V] (title only).
- Klöwer, M., Düben, P. D. and Palmer, T. N. 2020. Number formats, error mitigation, and scope for 16-bit arithmetics in weather and climate modeling analyzed with a shallow water model. *Journal of Advances in Modeling Earth Systems* 12(10), e2020MS002246. doi:10.1029/2020MS002246 [V] (title only).
- Kübler, R. and Schiehlen, W. 2000. *Mathematical and Computer Modelling of Dynamical Systems* 6, 93–113 [S: cited so in kinesis's `coupling/composite.hpp`, line 20; title not checked].
- Kühbacher, B., Crommelin, D. and Kilbertus, N. 2026. Decomposing ensemble spread in Lorenz '96 with learned stochastic parameterizations. arXiv:2605.22242v3, accepted at UAI 2026 [V] (read in full on arXiv; no DOI).
- Kwasniok, F. 2012. Data-based stochastic subgrid-scale parametrization: an approach using cluster-weighted modelling. *Philosophical Transactions of the Royal Society A* 370(1962), 1061–1086. doi:10.1098/rsta.2011.0384 [V] (abstract read).
- Legendre, P. and Legendre, L. 2012. *Numerical Ecology*, 3rd English edn. Elsevier [S: cited in tyche's `multivariate/dissimilarity.hpp`].
- Leutbecher, M. and Palmer, T. N. 2008. Ensemble forecasting. *Journal of Computational Physics* 227(7), 3515–3539. doi:10.1016/j.jcp.2007.02.014 [V] (record only; cited for the spread–error relation as Gagne et al. use it).
- Lorenz, E. N. 1996. Predictability: a problem partly solved. In *Proceedings of the Seminar on Predictability*, 4–8 September 1995, vol. 1, ECMWF, Reading [V] (read in ECMWF's scan, pp. 4–5 and 11–14, as page images; no DOI).
- Lorenz, E. N. 2006. Predictability – a problem partly solved. In Palmer, T. and Hagedorn, R. (eds), *Predictability of Weather and Climate*, Cambridge University Press, 40–58. doi:10.1017/CBO9780511617652.004 [V] (record only; whether it corrects the missing $+F$ in eq. 2 is unknown).
- Palmer, T. N. 2019. Stochastic weather and climate models. *Nature Reviews Physics* 1(7), 463–471. doi:10.1038/s42254-019-0062-2 [V] (title only; content {mem}).
- Pathak, J., Lu, Z., Hunt, B. R., Girvan, M. and Ott, E. 2017. Using machine learning to replicate chaotic attractors and calculate Lyapunov exponents from data. *Chaos* 27(12), 121102. doi:10.1063/1.5010300 [V] (read in full, arXiv:1710.07313).
- Pathak, J., Hunt, B., Girvan, M., Lu, Z. and Ott, E. 2018a. Model-free prediction of large spatiotemporally chaotic systems from data: a reservoir computing approach. *Physical Review Letters* 120(2), 024102. doi:10.1103/PhysRevLett.120.024102 [V] (title only; content {mem}).
- Pathak, J., Wikner, A., Fussell, R., Chandra, S., Hunt, B. R., Girvan, M. and Ott, E. 2018b. Hybrid forecasting of chaotic processes: using machine learning in conjunction with a knowledge-based model. *Chaos* 28(4), 041101. doi:10.1063/1.5028373 [V] (abstract read, arXiv:1803.04779).
- Paxton, E. A., Chantry, M., Klöwer, M., Saffin, L. and Palmer, T. 2022. Climate modeling in low precision: effects of both deterministic and stochastic rounding. *Journal of Climate* 35(4), 1215–1229. doi:10.1175/JCLI-D-21-0343.1 [V] (read in arXiv:2104.15076; §2 and App. A in full).
- Platt, J. A., Penny, S. G., Smith, T. A., Chen, T.-C. and Abarbanel, H. D. I. 2022. A systematic exploration of reservoir computing for forecasting complex spatiotemporal dynamics. *Neural Networks* 153, 530–552. doi:10.1016/j.neunet.2022.06.025 [V] (read in full, arXiv:2201.08910).
- Pyle, R., Jovanovic, N., Subramanian, D., Palem, K. V. and Patel, A. B. 2021. Domain-driven models yield better predictions at lower cost than reservoir computers in Lorenz systems. *Philosophical Transactions of the Royal Society A* 379(2194), 20200246. doi:10.1098/rsta.2020.0246 [V] (read in full, Europe PMC PMC7898131).
- Rafayelyan, M., Dong, J., Tan, Y., Krzakala, F. and Gigan, S. 2020. Large-scale optical reservoir computing for spatiotemporal chaotic systems prediction. *Physical Review X* 10(4), 041037. doi:10.1103/PhysRevX.10.041037 [V] (read in full, arXiv:2001.09131).
- Rasp, S. 2020. Coupled online learning as a way to tackle instabilities and biases in neural network parameterizations: general algorithms and Lorenz 96 case study (v1.0). *Geoscientific Model Development* 13(5), 2185–2196. doi:10.5194/gmd-13-2185-2020 [V] (read in full).
- Rasp, S., Pritchard, M. S. and Gentine, P. 2018. Deep learning to represent subgrid processes in climate models. *Proceedings of the National Academy of Sciences* 115(39), 9684–9689. doi:10.1073/pnas.1810286115 [V] (abstract read, arXiv:1806.04731).
- Roulston, M. S. and Smith, L. A. 2002. Evaluating probabilistic forecasts using information theory. *Monthly Weather Review* 130(6), 1653–1660 [S: Arnold et al. 2013, §4 and reference 30].
- Schneider, T., Lan, S., Stuart, A. and Teixeira, J. 2017. Earth system modeling 2.0: a blueprint for models that learn from observations and targeted high-resolution simulations. *Geophysical Research Letters* 44(24). doi:10.1002/2017GL076101 [V] (abstract read, arXiv:1709.00037; its form of L96 [S: Rasp 2020, §4.1]).
- Tanaka, G., Yamane, T., Héroux, J. B., Nakane, R., Kanazawa, N., Takeda, S., Numata, H., Nakano, D. and Hirose, A. 2019. Recent advances in physical reservoir computing: a review. *Neural Networks* 115, 100–123. doi:10.1016/j.neunet.2019.03.005 [V] (read in full, arXiv:1808.04962).
- Thornes, T., Düben, P. and Palmer, T. 2017. On the use of scale-dependent precision in Earth System modelling. *Quarterly Journal of the Royal Meteorological Society* 143(703), 897–908. doi:10.1002/qj.2974 [V] (record only; its three-tier model [S: Dueben and Bauer 2018, §2.1; Chattopadhyay et al. 2020, §2.1]).
- Vissio, G. and Lucarini, V. 2018. A proof of concept for scale-adaptive parametrizations: the case of the Lorenz '96 model. *Quarterly Journal of the Royal Meteorological Society* 144(710), 63–75. doi:10.1002/qj.3184 [V] (record only; content {mem}).
- Vlachas, P. R., Pathak, J., Hunt, B. R., Sapsis, T. P., Girvan, M., Ott, E. and Koumoutsakos, P. 2020. Backpropagation algorithms and reservoir computing in recurrent neural networks for the forecasting of complex spatiotemporal dynamics. *Neural Networks* 126, 191–217. doi:10.1016/j.neunet.2020.02.016 [V] (read in full, arXiv:1910.05266; section numbers are the arXiv version's).
- Wikner, A., Pathak, J., Hunt, B., Girvan, M., Arcomano, T., Szunyogh, I., Pomerance, A. and Ott, E. 2020. Combining machine learning with knowledge-based modeling for scalable forecasting and subgrid-scale closure of large, complex, spatiotemporal systems. *Chaos* 30(5), 053111. doi:10.1063/5.0005541 [V] (read in arXiv:2002.05514; abstract and the section on subgrid-scale closure).
- Wilks, D. S. 2005. Effects of stochastic parametrizations in the Lorenz '96 system. *Quarterly Journal of the Royal Meteorological Society* 131(606), 389–407. doi:10.1256/qj.04.03 [V] (abstract read; full text refused by the publisher; its configuration [S: Arnold et al. 2013, §3; Crommelin and Vanden-Eijnden 2008, §2; Hu et al. 2019, §2.1]).
- Wouters, J. and Lucarini, V. 2012. Disentangling multi-level systems: averaging, correlations and memory. *Journal of Statistical Mechanics: Theory and Experiment* 2012(03), P03003. doi:10.1088/1742-5468/2012/03/P03003 [V] (record only; content {mem}).
- Zames, G. 1966. On the input-output stability of time-varying nonlinear feedback systems. Part one: conditions derived using concepts of loop gain, conicity, and positivity. *IEEE Transactions on Automatic Control* 11(2), 228–238. doi:10.1109/TAC.1966.1098316 [V] (record only; the small-gain theorem {mem}).
