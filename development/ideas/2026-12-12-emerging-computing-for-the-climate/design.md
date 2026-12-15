---
title: Emerging computing for the climate — the design
status: seed
date: 2026-12-12
---

# Emerging Computing for the Climate: The Design

## 1. The Request and Its Scope

### 1.1 Three Aims

The request (the record's §1) is read as three aims:

1. **For the climate.** A substrate is judged inside the climate computation it would serve, coupled to it as one dynamical system, by the skill and the statistics of the coupled computation.
2. **On figures that can be trusted.** The figures an account rests on are measured or read from published measurements, the digital baseline is the best hardware running the best algorithm, and every verdict is given at matched accuracy.
3. **Kind to the environment.** The account counts carbon at the place and hour of the electricity, the making of the devices, water, materials, consumables and the end of life.

### 1.2 Reading of the Request

- **"Really dynamical system".** The note treated each substrate as a dynamical system read as a computer. Here the computation it serves is a dynamical system too, and the two are coupled: the substrate's state becomes part of the climate model's phase space. The design takes this literally. The object of study is the coupled system, and its verdicts are read from that system's behaviour.
- **"Platform".** A platform is used by people other than its makers. It needs stable written forms (schemas for profiles, measurements, impacts and claims), a benchmark that others can run, a checker of claims, and a work through which the studies are done and shown.
- **"Environmental-friendly computing".** Energy is one impact among several. A result computed on cheap electricity at night in one grid and on coal-heavy electricity at noon in another differ in carbon by an order of magnitude at the same energy. A substrate that saves energy but needs a fabrication of high carbon, or a medium that is consumed, may lose on the whole.

### 1.3 Out of Scope

- Devices in a laboratory. Measurements by the infrastructure's own instruments wait for the `observation/` edge and a later gate (Gate D). Until then, measurements are of the digital machine at hand and from publications.
- A production climate model. The milestone is a model of intermediate complexity whose behaviour is well studied (two-scale Lorenz-96). Kernels of real models (assimilation, transforms, radiation) follow as kernels, not as whole models.
- Policy, governance and capital (the monograph's chapters 74 to 79, 81 and 82), as in ADR 0218.

## 2. The Note's Findings and Their Demands on the Platform

| Finding of the note | Demand on the platform |
|---|---|
| The primitive is under a hundredth of a verified result in 51 of 92 accounts | judge substrates by the whole account, inside a whole computation (§3, §4) |
| The baseline's standby and arithmetic decide most verdicts; no verdict survives a hard-wired circuit | modern, measured and best-algorithm baselines (§8) |
| Almost every figure is grade C; one measurement could decide 16 of 18 undecided verdicts | measurement and calibration, the baseline first (§7) |
| Accuracy differs between substrates; the crossbar holds 2⁻⁶ only with a converter widening with the tile | verdicts at matched accuracy, in the computation's own metric (§4) |
| Reservoirs mostly lose to their linear twin or a delay line, and every gain above 1 falls below 1 at the smallest noise studied | errors and noise switched on by default (§9); kernels where noise is a feature (sampling, §5) |
| The most promising roles were at the sensor and in computing with what already runs | the edge and communication (§10) |
| The account counts energy | an account of impact (§6) |

## 3. The Coupled Square

### 3.1 The Reference System

The first reference is Lorenz's two-scale system (Lorenz 1996, reprinted 2006), with K slow variables $X_k$ and J fast variables $Y_{j,k}$ for each:

$$\dot X_k = -X_{k-1}(X_{k-2} - X_{k+1}) - X_k + F - \frac{hc}{b}\sum_{j=1}^{J} Y_{j,k},$$
$$\dot Y_{j,k} = -cb\,Y_{j+1,k}(Y_{j+2,k} - Y_{j-1,k}) - c\,Y_{j,k} + \frac{hc}{b}\,X_k .$$

The climate domain's `predictability` module (ADR 0195) already integrates it (`lorenz96_rhs`, `lorenz96_rk4_step`), computes its Lyapunov spectrum and bred vectors, scores ensembles by CRPS and Brier's decomposition, and fits a closure to its fast scale: a cubic polynomial $U(X_k)$ with an AR(1) residual of memory, compared in ensemble hindcasts against the slow model alone. Its default configuration for closures is K = 8, J = 10, F = 20, h = 1, b = c = 10.

**The reference configuration** is not that default. It is the one shared by Wilks (2005), Arnold et al. (2013), Gagne et al. (2020) and Kühbacher et al. (2026), read from their papers in Phase 0 (the survey's §4.3), so that their published numbers become the milestone's acceptance checks:

- **Parameters:** K = 8, J = 32, F = 20, h = 1, b = c = 10, with c = 4 as the harder case of weak separation.
- **Integration:** the truth by RK4 at Δt = 0.001; the forecast model by RK2 at Δt = 0.005, a stochastic closure's noise held over each step.
- **Data:** closures fitted on 2,000 to 3,000 model time units (MTU), disjoint from the data they are judged on.
- **Acceptance checks:**
  - Arnold et al.'s fitted cubics, the closure entering as $-U(X_k)$: $U(X) = -0.00235X^3 - 0.0136X^2 + 1.30X + 0.341$ at c = 10, and $-0.000223X^3 - 0.00550X^2 + 0.575X - 0.198$ at c = 4;
  - Kühbacher et al.'s distances of the marginal law of $X_k$ from the truth's: Hellinger 0.0416 for the deterministic cubic and 0.0311 with the AR(1) residual, Kolmogorov–Smirnov 0.0160 and 0.0124;
  - Gagne et al.'s errors by lead.
- **Variants:** the climate domain's defaults (J = 10, forecast step 0.01), declared as such; Lorenz's own K = 36, J = 10, F = 10, for network closures and the comparison with Rasp (2020).
- **The time unit:** one MTU is reported as 5 days, Lorenz's convention, for reporting only. Papers convert differently (3.75 days for the three-tier system of Chattopadhyay et al.), so days are not compared across papers.

### 3.2 Closures

The slow model alone is $\dot X = f(X) + B(X)$, where $B_k = -(hc/b)\sum_j Y_{j,k}$ is the forcing of the fast scale, unknown to it. A **closure** is a system $C$ with state $s$, input $X$ and output $\hat B$:

$$\dot s = F_C(s, X), \qquad \hat B = G_C(s, X),$$

memoryless when $s$ is empty. The **closed model** is $\dot X = f(X) + G_C(s, X)$, $\dot s = F_C(s, X)$: one dynamical system on the product of the two spaces. The closures studied:

| Closure | Kind | Hardware |
|---|---|---|
| none | $\hat B = 0$ | the slow model alone, the floor of skill |
| exact | the fast system itself | the reference: the closed model is the truth |
| polynomial | $\hat B_k = -U(X_k)$, $U$ cubic, fitted by least squares (the sign as the literature writes it, §3.1) | digital, the climate domain's |
| stochastic | the polynomial with an AR(1) residual | digital, the climate domain's; or noise drawn by p-bits or stochastic junctions |
| delay polynomial | a polynomial of $X$ at a few past steps (next-generation reservoir computing, Gauthier et al. 2021); on Lorenz-96 the local form of Barbosa and Gauthier (2022): two neighbours, three delays, quadratic monomials, 136 features | digital, the delay line of the note's Proposition |
| network | a small neural network $X \mapsto \hat B$ (Gagne et al. 2020; Rasp 2020) | digital; or a crossbar or a phase-change array in memory |
| substrate reservoir | $\hat B = W\,r(s)$, $s$ a substrate's state driven by $e(X)$ | every reservoir family |
| fast scale on a substrate | the exact closure: the fast system $\dot Y$ integrated on an inexact or analogue substrate, $\hat B$ read from it | analogue computers; pruned or stochastic digital arithmetic (Düben et al. 2014a) |

A **substrate closure** is the substrate computer of the note made into a closure: an encoding $e$ maps $X$ to the substrate's drive, the substrate's own dynamics $\dot s = F_S(s, e(X))$ run with its noise, its readout $r$ is read through its converter, and a trained linear map $W$ returns $\hat B$. The closed model then contains the substrate's dynamics: the climate model and the computer are one dynamical system.

**The fast scale on a substrate** differs from the other closures in what it replaces. The others stand in for cheap computations: a cubic costs a few multiply-adds per slow variable. The fast scale is what the reference spends most on: about 75% of the time at J = 32 on a precise processor (Düben et al. 2014a). It also tolerates error. Run with 10–20% error in its arithmetic, it gave a climate whose Hellinger distance from the truth's was 1.03 × 10⁻³, against 4.49 × 10⁻² for the parametrised model (their Table 3). It is the task the literature found both expensive and tolerant, and so the most favourable to a substrate (the survey's §1.10, item 3).

**The target.** $B_k$ above is the instantaneous coupling, read from the truth at one instant; the climate domain fits it so. The anchors of §3.1 are fitted to the *diagnosed* tendency instead: the slow tendency of the resolved terms at $t$, less the forward difference of the true $X_k$ over the forecast step $\Delta t$. That target also absorbs the error of the forecast model's integrator at $\Delta t$. Each closure declares its target. For the reference configuration it is the diagnosed tendency, so that the anchors apply, and a closure so fitted is specific to its $\Delta t$ and its integrator (the survey's §4.2.3).

### 3.3 Offline and Online

A closure trained offline on pairs $(X, B)$ from the truth may fail once coupled. The evidence is from general circulation models: networks trained offline on a superparametrised or a coarse-grained model drove the coupled model to crash or drift (Rasp, Pritchard and Gentine 2018; Brenowitz and Bretherton 2018, 2019), through the closure's Jacobian with respect to the resolved state rather than its error (Brenowitz et al. 2020). On Lorenz-96 it is not so. Rasp (2020) proposed training online, but writes that "an offline parameterization for the L96 model is stable and does not show major biases", and uses Lorenz-96 only to show that online learning recovers a good closure from a wrong one. (An earlier draft of this design said Rasp had shown instability on Lorenz-96; the survey corrected it, its §4.5.1, and the paper was read again.) The platform runs both:

- **offline:** $W$ fitted by ridge regression on states recorded from the substrate driven by the truth's $X$ (the note's readout, tyche's decision 0037);
- **online:** the closed model run, and $W$ corrected from its departures from the truth over a window, as Rasp (2020) describes.

The case for the online mode here is a substrate's drift (§9, P4). A readout fitted at programming loses accuracy as the device's conductances or phases drift; correcting $W$ online, or recalibrating, keeps it within the tolerance. No paper has asked this of a closure.

### 3.4 Commuting within a Tolerance

The closed model commutes with the truth within a tolerance when its behaviour lies within declared distances of the truth's, on measures fixed before the run. Every distance declares its normalisation, since the literature's differ (tyche's Hellinger distance is √2 times Kühbacher et al.'s).

- **Short-range skill.** RMSE and CRPS of an ensemble at declared leads, against hindcasts of the truth (the climate domain's `evaluate_ensemble_skill_by_lead`). Also the error at one MTU as a function of the substrate's relative error, which Düben et al. (2014a) found growing roughly as its cube root: the measured counterpart of P1's constant.
- **Long-run statistics,** on the marginal law and the dynamics of $X$:
  - the Hellinger distance of binned laws with the square root (Kühbacher et al., eq. 11) and the two-sample Kolmogorov–Smirnov statistic, for comparison with the anchors of §3.1;
  - the Wasserstein-1 distance between empirical laws, exact in one dimension from sorted samples, for its duality with Lipschitz observables (Paxton et al. 2022);
  - the autocorrelation of $X_k$ and the cross-correlation of $X_k$ and $X_{k+1}$ over declared lags (Crommelin and Vanden-Eijnden 2008);
  - the variance of each wavenumber, which is what an energy spectrum means here;
  - the two regimes, read by a hidden Markov model on the norms of wavenumbers 1 to 4, with their transition matrix (Christensen et al. 2015; Gagne et al. 2020);
  - two global observables, $\sum_k X_k^2$ and $\sum_k X_k$ (Hu et al. 2019).
- **Failures of fidelity.** Every closure of bounded output gives a bounded closed model (P5), so the share of runs that stay bounded measures only the integrator and closures that grow without bound. The platform measures instead:
  - collapse onto a fixed point or a periodic orbit (Paxton et al. 2022);
  - trapping in one regime (Gagne et al. 2020);
  - drift of the invariant law between the halves of a run;
  - in discrete time, a step that leaves the integrator's region of stability.
- **Faithfulness of the closure.** One-step error of $\hat B$ against its target on held-out states.

A run that fails in fidelity fails, whatever its skill before.

**Tolerances relative to a floor.** The climate literature sets a tolerance as indistinguishability from an error the model already carries (the survey's §1.4). Every tolerance is therefore declared as a multiple of a floor measured at the same run length, never as a bare number:

- the *sampling floor*, the distance between two independent truth runs of that length;
- the *floor of model error*, the distance between the truth and the best digital closure.

The sampling floor falls as $T^{-1/2}$, so a tolerance fixes a run length. A perfect-model setting overstates the cost of imprecision (Hatfield et al. 2018), so verdicts are given both against the truth and against a truth perturbed by a declared model error.

**Run lengths** (the survey's §4.8.5):

- **climate:** at least 10,000 MTU per closed model, and ten independent runs of that length where they can be afforded (Kühbacher et al.);
- **hindcasts:** at least 300 initial states spaced 10–20 MTU apart, with 20 to 40 members;
- **training:** 2,000 to 3,000 MTU, disjoint from the data a closure is judged on.

**Slow substrates.** A substrate read at 50 Hz (the optical modulator of Rafayelyan et al. 2020) takes 4 s per MTU at Δt = 0.005, so one climate run takes about 11 hours per member. A substrate too slow for the run lengths is judged on climate in emulation, with a model of its noise measured or read from its publication and graded. Otherwise it is judged on short-range skill alone, and its verdict says so.

### 3.5 Propositions to Establish

Phase 1 states and proves these, or reports where they fail:

- **P1 (the reach of one-step accuracy).** If $f + B$ is Lipschitz with constant $L$ along the truth and the closure's error is at most $\varepsilon$ along the closed trajectory, the closed model departs from the truth by at most $(\varepsilon/L)(e^{Lt} - 1)$ (Grönwall). With $L$ near the leading Lyapunov exponent, the bound is useful only for $t$ below a few e-folding times. No bound follows for the invariant measure in general. Hence the verdict is read from the coupled system and cannot be deduced from the closure's one-step error. Here $L$ is the Lipschitz constant of the closed model, the closure's Jacobian included: in general circulation models a closure of small error destabilised the coupled model through that Jacobian (Brenowitz et al. 2020). For a stochastic closure the comparison is in law, and P1 does not apply.
- **P2 (exactness of the coupled account).** The energy of a simulated time unit is the cost of the slow model's steps plus the closure's account per call times the calls per unit. Each is monotone in each declared figure, so the coupled account is exact at two corners of the box (the note's Proposition on the account, extended to a sum of accounts that share no figure). Where they share a figure (the converter of a shared controller), it is an enclosure with its attained interval.
- **P3 (matched accuracy).** If a substrate's error on the declared measure decreases in a cost knob (converter bits, reservoir size, repetitions) and its energy increases in it, the least costly configuration meeting the tolerance is the least knob meeting it. Where error is estimated from finite runs, it is the least knob whose upper confidence bound meets the tolerance (tyche), the bound computed from replicate runs, not from one.
- **P4 (lifetime).** If an error drifts as $e(t) = e_0 + d\,t^{\nu}$ and recalibration restores $e_0$ at energy $E_{\rm cal}$, the longest interval between recalibrations keeping $e \le \tau$ is $T_c = ((\tau - e_0)/d)^{1/\nu}$, and recalibration adds $E_{\rm cal}/(T_c\,\rho)$ to each result at rate $\rho$. Both are monotone in the declared figures.
- **P5 (boundedness of the closed Lorenz-96).** With $E = \tfrac12\sum_k X_k^2$, advection conserves $E$, so $\dot E \le -2E + \lVert F\mathbf 1 + \hat B\rVert\sqrt{2E}$. A closure with $\lVert\hat B\rVert \le \beta$ for all time therefore gives $\limsup_{t\to\infty}\lVert X\rVert \le \sqrt K\,|F| + \beta$ (the survey's §4.9.3). More generally the closed model is bounded whenever $\hat B(X)\cdot X \le (1-\delta)\lVert X\rVert^2 + C$ for some $\delta > 0$ and $C$.
  - A reservoir read through a converter of finite range, a network with saturating output and a clipped polynomial all satisfy the hypothesis, so the platform can certify boundedness before a run.
  - The published cubic does not satisfy it globally. Entering as $-U$ with a negative leading coefficient, it is anti-dissipative far from the attractor.
  - Whether the climate domain's linear extrapolation beyond 1.5 times the fitted span satisfies it (the extrapolated $\hat B_k$ growing with slope below 1 at both ends) is checked in Phase 1.

### 3.6 Placement

The closed model names no substrate and no climate: a part of a declared system stood in for by another system, run online and judged by skill and invariant statistics. That is general and belongs to kinesis, as a module `closures` on its `coupling` (merged where every part is a flow, co-simulated otherwise). The distances between empirical laws belong to tyche. Phase 0 found it lacking the Wasserstein-1 distance and the two-sample Kolmogorov–Smirnov statistic, and holding a Hellinger distance √2 times the climate literature's; Phase 2 adds the first two and a Hellinger distance with a declared normalisation. kinesis's `closures` needs, beside its parts, one that wraps a foreign stepper (the climate domain's, or a substrate's simulator) and holds its output over the forecast step. Its co-simulation already draws each stochastic part's noise from its own stream. Two-scale Lorenz-96 is declared in kinesis's catalogue of models at the reference configuration, and the climate domain's closure report is held to it as a cross-check. A public step with a closure supplied by the caller is proposed to the climate domain's owner (Gate A, decision 7). The composition of a substrate with the climate model names both and belongs to the API: `api/cpp/science/climate_computing.hpp`, on `science/physical_computing.hpp` and the climate domain. The experiments are a work's or a research record's. No domain need depend upward.

## 4. Verdicts at Matched Climate Accuracy

### 4.1 Cost of a Simulated Time Unit

Climate modelling reports its computational cost per simulated year: the CPMIP metrics (Balaji et al. 2017), with energy and storage costed for CMIP6 by Acosta et al. (2024). The platform reports, for each closed model, the energy and the carbon of one simulated time unit of Lorenz-96 (and, for later kernels, of one simulated day or year), booked as:

- the slow model's steps on the digital baseline;
- the closure's calls, each a verified result of the substrate's account (or the digital closure's);
- the conversions at the boundary between them, booked once (the note found that conversions often dominate).

It reports CPMIP's metrics by analogy, so that its figures read as climate modelling's do:

- simulated time units per wall-clock day, after SYPD;
- device-seconds per simulated time unit, after CHSY;
- joules measured per simulated time unit. This is the measured quantity CPMIP proposed as AJPSY and did not define operationally, not JPSY's apportionment of a facility's energy by core hours.

Every energy states its boundary: the processor's package (RAPL), the GPU's board (`nvidia-smi`), the stages of the substrate's account, or the wall plug. A facility's PUE (§6.2) multiplies only energy measured inside it, never an apportionment that already contains its cooling (the survey's §1.3).

### 4.2 The Comparison

For a declared tolerance $\tau$ on a declared measure:

1. for each digital closure, the least costly configuration meeting $\tau$ (precision, polynomial degree, network width);
2. for each substrate closure, the least costly configuration meeting $\tau$ (size, converter bits, repetitions), with its errors and noise switched on, and its accuracy taken after the drift it undergoes over the service period declared for the result, not at programming;
3. the verdict between each pair, superior, inferior or undecided, as the note gives it, at the core and at the wall plug, in energy and in carbon.

A closure that cannot meet $\tau$ at any configuration studied is out of reach at $\tau$, and is said to be.

A verdict per result is not a claim about a sector. A substrate that emits less per result can raise a sector's emissions if it makes results cheap enough to multiply: this is rebound (the survey's §3.10.1). Wherever the work shows verdicts in carbon, it says so.

### 4.3 Expected Outcome of the Comparison

The design states its hypotheses before the runs (§13), so that the runs can refute them.

## 5. Climate Kernels beyond Lorenz-96

| Kernel | Computation | Suited families | Reference of the field |
|---|---|---|---|
| K1 closure of a fast scale | deterministic and stochastic closures, and the fast scale itself on a substrate (§3) | reservoirs, crossbars, phase-change arrays, p-bits, analogue computers | Wilks 2005; Arnold et al. 2013; Düben et al. 2014a; Gagne et al. 2020; Rasp 2020; Kühbacher et al. 2026 |
| K2 ensemble data assimilation | the ensemble Kalman filter's update on Lorenz-96: products of matrices, a small linear solve, perturbations | meshes, crossbars, thermodynamic linear algebra, p-bits for the perturbations | Evensen 1994; Hatfield et al. 2018 on its precision, the tolerance to reproduce |
| K3 a dynamical core's step at reduced precision | shallow water on physis's flux form | analogue computers, digital at 16 bits | Düben and Palmer 2014; Klöwer et al. 2020 |
| K4 spectral transforms | Fourier and Legendre transforms as linear maps | meshes, crossbars, diffractive optics | Bauer et al. 2015; their share measured by Müller et al. 2019 (about 15% of the time at 18 km), with an optical processor tried for them, slower at the precision needed |
| K5 emulation of the whole slow dynamics | a reservoir forecasting the model's state | every reservoir | Pathak et al. 2018; Chattopadhyay et al. 2020; Arcomano et al. 2020 |
| K6 at the sensor | detecting an event or compressing a field before conversion and transmission | pre-conversion optics, chemical early warning, analogue filters | Zhou and Chai 2020 |
| K7 emulation of radiation | a network standing in for a radiation scheme, column by column | crossbars, phase-change arrays, meshes | Ukkonen et al. 2020: heating rates within 0.1 K day⁻¹ and forcing within 0.5 W m⁻² |

Sampling (K1's stochastic closure, K2's perturbations) is where a substrate's noise is a resource, not a fault (Palmer 2019; Berner et al. 2017). K2 and K4 are where the crossbar and the mesh of the note's one task meet a climate computation. K7 has networks large enough to test H2 at a realistic number of weights (§13).

K1 and K5 are kept apart. Emulators of the slow dynamics forecast the state (Chattopadhyay et al. 2020; Vlachas et al. 2020; Pyle et al. 2021; Barbosa and Gauthier 2022). They are not closures, and their horizons are not comparable with a closure's skill.

Three kernels need a digital reference the infrastructure lacks before any substrate is judged on them:

- K2 needs an ensemble Kalman filter and an LETKF with localisation and inflation, in tyche or kinesis;
- K4 needs a spherical harmonic transform in C++ from calx's FFT and Legendre functions;
- K7 needs a reference radiation scheme.

## 6. The Account of Impact

### 6.1 Inventory and Assessment

The note's account is an inventory: for each of eleven stages, the energy drawn, and through `computer/materials.hpp`, the materials. The assessment turns an inventory into impacts. The split follows life-cycle assessment's own (ISO 14040 and 14044): the inventory stays in physical computing; the characterisation is industrial ecology's `lca` (the matrix method, with Monte Carlo and structural paths), composed at the API.

Beside its own account, it reports a rate compatible with the Software Carbon Intensity specification (ISO/IEC 21031:2024), the nearest standard: operational and embodied carbon per functional unit, location-based, with PUE and provisioned hardware included. Its allocation of embodied carbon is stated in the specification's terms beside the utilisation form of `overheads.hpp`. It says where it goes further: consumables, water, materials, intervals and grades.

### 6.2 The Impacts

For a verified result at place $\ell$ and starting hour $t$:

- **Operational carbon:** $\sum_{s\ \text{electrical}} E_s \cdot \mathrm{PUE} \cdot I(\ell, t_s)$, with $I$ the grid's carbon intensity at the hours $t_s$ the stage draws, from the data library.
  - *Default:* the *average* intensity of the location, consumption-based where the source gives it, at the finest resolution available. This is attributional, as the GHG Protocol's location-based method and the SCI admit.
  - *Marginal:* a marginal intensity, where a user supplies one, is a declared consequential reading beside the default, never in its place.
  - *Excluded:* market-based instruments.
  - *PUE* multiplies only energy measured inside the facility (§4.1).
- **Embodied carbon:** the carbon of manufacture of each device in CO2e, spread over its life's results as the note spreads embodied energy.
  - It is booked from graded assessments, not derived from embodied energy times a grid factor. That product would miss the process gases (about 30% of a wafer's emissions) and use the wrong grid.
  - The model has the form of ACT (Gupta et al. 2022), monotone in its parameters, written here with figures graded from the paper's passages (Gupta et al. 2021, 2022).
  - ACT's parameter files (CC BY-NC 4.0) are not vendored.
- **Water:** the site's water use per unit of energy (declared, grade C, unless measured; Mytton 2021), plus the water intensity of the electricity. The latter comes from the same mix of generation as carbon, with factors by technology (Macknick et al. 2012). Withdrawal or consumption is stated.
- **Materials:** critical raw materials by stage, as now, with their quantities where declared; the list marked with its year (2023).
- **Consumables:** each consumable's own inventory through `lca` (reagents, culture media, cryogens), not its energy alone.
  - The inventory is from an open background database: the Federal LCA Commons, USLCI among it.
  - ecoinvent's terms do not allow results to be served through the API or a work's page.
  - Where no inventory exists for a reagent, the impact is missing.
- **End of life:** declared, and missing where nothing is declared, never nought. A recovery credit is booked as its own line beside the burden.

Each figure is an interval with a grade and a source. A missing impact is missing, as a missing stage is.

### 6.3 Exactness and Time

Carbon is a sum of products of nonnegative figures, each entering in one direction, so the impact account inherits the note's exactness at two corners (P2). For a deferrable computation with a window of start hours $W$, the least carbon $\min_{t \in W} C(t, p)$ is monotone in each figure $p$ in the same direction as $C$, and is therefore also exact at two corners. This makes carbon-aware scheduling (Wiesner et al. 2021; Radovanović et al. 2023) a part of the account and not an afterthought.

Two qualifications (the survey's §3.8.3, §3.9.2):

- **Credits.** Exactness fails in `lca` where substitution credits or negative characterisation factors enter. Burdens and credits are then booked as separate nonnegative lines, each exact at its corners, and their difference reported as an interval from the corners taken crosswise.
- **The window.** The minimum over $W$ is reported as an attainable bound beside the carbon at the start actually taken, with the forecast that drove the choice, since a minimum over the realised series assumes perfect foresight.

### 6.4 Data

The data library gains a product of the grid's carbon intensity by place and hour. The terms were read in Phase 0 (the survey's §3.4), and the sources are taken in this order:

1. **Ember's yearly and monthly data by country:** CC BY 4.0, so it may be cached, derived and redistributed with attribution; lifecycle factors, production-based.
2. **The Carbon Intensity API of Great Britain's grid:** CC BY 4.0 with terms, so it is cached within its rate limit and not offered as a rival service; half-hourly, direct CO2, imports included.
3. **The EIA's hourly grid monitor, EIA-930:** public domain; hourly, by balancing authority, combustion CO2, production- and consumption-based.

The sources not taken:

- **ENTSO-E** is not used (no token; Gate A).
- **Electricity Maps** is not adopted until its current terms are read at the source.
- **WattTime** is excluded from the cache.

The three sources give three kinds of factor, so their values are never pooled without the kind recorded. Where a source gives generation only, intensity is computed from generation by type with declared factors. Those factors are grade C even where the generation is grade B.

### 6.5 Written Form

`noetarium.impact/1`: for each stage, each impact with its interval, grade and source; the place and hours; the factors used. For every factor it records:

- its kind: direct or lifecycle; production or consumption; average, short-run marginal or long-run marginal;
- its gases and the horizon of their global warming potential;
- its place, period and resolution;
- its source, the source's licence and the date the terms were read.

Without these an impact is not reproducible. It is read and written by the API and checked by the workbench.

## 7. Measured Figures

### 7.1 Measurements as Records

`noetarium.measurement/1` records one measurement of one figure: what was measured, on what device and under what conditions, by what instrument and method, the value with its uncertainty, the number of repetitions, the date, and who made it. A measurement made by the infrastructure is grade A; one read from a publication is grade B, with the passage, table or figure it was read from (and whether it was read from a plot).

Three further fields make a published figure bookable (the survey's §2.2):

- its *boundary*, the stages of the account it covers;
- its *operation*, what is counted, and the factor to multiply-accumulates or to results;
- its *utilisation*, peak or sustained, with the workload.

The same chip is published at three boundaries (Ambrogio et al. 2023: 20.0, 12.4 and 6.94 TOPS/W), and a figure booked against the wrong stages counts its idle or its converters twice or not at all.

**Factors** of the impact account are graded by one rule (the survey's §3.13, item 3):

- a factor read from a dataset for the place and hour it describes is grade B;
- one carried to another place, hour or year is grade C;
- a factor computed from generation by type with fuel factors from a review is grade C for its factors;
- the fallback of an unknown place is grade C and marked as a fallback.

### 7.2 The Digital Baseline First

The note found that the baseline decides most verdicts and that its utilisation narrows the ratio most in 70 of 112 comparisons. The first measurements are therefore of the digital baseline, on the machine at hand (Intel Core i7-11370H, NVIDIA RTX 3050 Ti Laptop GPU):

- **The GPU first,** since its readings need no root. Its board power is read through the driver (`nvidia-smi`) under Yang et al.'s (2024) practice:
  - at least 32 iterations or 5 s of work;
  - four trials with randomised delays;
  - the rise after a wake discarded;
  - the sensor's period of update measured before integrating.

  A reading is booked within ±5% (not ±5 W). The 3.3 V rail is not captured, and on recent parts only a quarter of the runtime is sampled.
- **The processor** by its RAPL counters of package and core energy (`/sys/class/powercap/intel-rapl:*`), whose accuracy and limits are studied by Khan et al. (2018).
  - They are readable by root alone, since CVE-2020-8694: Gate A, decision 4.
  - They are partly modelled rather than measured (Hackenberg et al. 2015; Desrochers et al. 2016).
  - Where a meter at the wall plug is available, they are checked against it before being graded A, since on-chip sensors' dynamic energy has been found wrong by up to 73% on average (Fahad et al. 2019). Readings not so checked say so.
- **The protocol:**
  - idle power measured first and booked as the idle stage, not subtracted, so that totals compare with the total figures of accelerators rather than their incremental ones (Jouppi et al. 2017);
  - repetitions until the interval of the mean is narrow;
  - the governor and frequency recorded;
  - the same closure run as the substrate's comparison.

### 7.3 Published Measurements

Grade B figures from the literature for the families nearest deployment, fifty of them adopted with their passages and conditions in the survey's §2.13:

- compute-in-memory on RRAM (Wan et al. 2022) and on phase-change memory (Joshi et al. 2020; Le Gallo et al. 2023; Ambrogio et al. 2023);
- photonic meshes and accelerators (Harris et al. 2014; Bandyopadhyay et al. 2024; Hua et al. 2025). Shen et al. (2017) give a holding power and a fidelity but no measured energy per operation;
- oscillator Ising machines (Ahmed et al. 2021; Graber and Hofmann 2024) and spintronic devices (Torrejon et al. 2017; Singh et al. 2024);
- converters from Murmann's survey (BSD 3-Clause; read by the data library), at the resolution and rate needed. It replaces a single figure of merit after Walden (1999);
- accelerators (Jouppi et al. 2017).

Each enters a profile with its passage and the conditions it was measured under, which may differ from the platform's use; the difference is stated. Estimates, projections and simulations in the same papers stay grade C and are listed apart (Sze et al. 2020 on why TOPS/W alone misleads). No source read measures the energy of programming or calibration, and no physical reservoir read reports its energy.

### 7.4 Calibration

A profile's interval is updated from measurements: the interval of a figure becomes the measurement's interval where it is grade A or B, and the declared interval is kept beside it, so that the change of every verdict is traceable to the measurement that moved it. Where a model's parameter is fitted to measurements (a drift exponent, a converter's figure of merit), the fit and its interval are tyche's. An interval of efficiency or of conversion energy is indexed by precision, tabulated at the points measured. NeuRRAM's efficiency falls from 46 to 5.5 TOPS/W as its input and output precisions rise (Wan et al. 2022), and a converter's energy rises with its resolution.

## 8. Baselines

The note used one scalar core at 45 nm in two precisions, Horowitz's figures (2014), grade C. The platform's baselines:

- **Measured on the machine at hand** (§7.2), the processor and the GPU.
- **Modern published figures:** a current processor node, a GPU, a systolic accelerator, an FPGA, each graded.
  - Horowitz's 45 nm figures stay for isolated operations, with 7 nm values as their lower ends.
  - A measured accelerator system gives idle power, utilisation and proportionality: the TPU v1 draws 28 W idle and 40 W busy, runs at 3–93% of its peak by workload, and draws 88% of its full power at 10% load (Jouppi et al. 2017).
  - The digital profiles' declared idle and control power, 56 to 560 times below the TPU v1's idle, are replaced.
- **A hard-wired circuit** at a declared node, estimated by an architecture-level method of the kind of Accelergy (Wu et al. 2019; within 5% of post-layout) and Timeloop (Parashar et al. 2019): the note found that no verdict survives this baseline. McPAT (Li et al. 2009), with errors of 17–40%, is not used where a verdict turns on less than a factor of 1.5.
- **Reduced precision:** the climate community's own path to energy (Düben et al. 2014a; Palmer 2015; Klöwer et al. 2020).
  - Half precision on the GPU is a baseline every substrate must beat.
  - On the processor it needs an emulator of reduced precision with stochastic rounding in calx, after rpe (Dawson and Düben 2017), which does not exist.
  - Klöwer et al.'s (2022) 3.6 to 3.8 times in Float16 on A64FX is speed, not energy, and is not booked as energy.
- **Inexact digital arithmetic:** pruned or stochastic adders and multipliers as Düben et al. (2014a) synthesised them. It is the strongest digital competitor of an analogue fast scale (§3.2), a baseline graded C and estimated by the architecture-level method above.
- **The best algorithm:**
  - *For a closure:* the polynomial, the delay polynomial (the local form of Barbosa and Gauthier 2022) and a network, each at its least costly configuration meeting the tolerance.
  - *For a forecast:* a machine-learned model where one exists (Pangu-Weather, Bi et al. 2023, already in the infrastructure; GraphCast, Lam et al. 2023; NeuralGCM, Kochkov et al. 2024). It is measured for inference on the machine at hand, its training amortised over a declared number of forecasts, and the assimilation that gives its initial state booked. Published ratios of energy are not used.
- **A projection:** each baseline carried to a declared year by declared scaling, graded C, so that a substrate's verdict against the digital hardware of its own arrival can be read.

## 9. Errors, Drift and Calibration in Every Family

The note switched errors on for two substrates. Every simulator gains a common description of its non-idealities:

- **fabrication spread**, drawn once per device from a declared law;
- **noise per operation**, drawn per call;
- **drift in time**, with a declared law (for resistive memories a power law in time, after the phase-change literature);
- **calibration**, with its energy, its duration and how far it restores the device.

Defaults are taken from the literature, graded, and are on unless the experiment says it studies the ideal case. Verified programming of a memory (write, read, rewrite until within tolerance) is booked as a stage with its iterations, and recalibration over a device's life as P4 gives it.

The measured defaults (the survey's §2.14, grade B):

- **phase-change memory:** a drift exponent ν ≈ 0.06; a spread of conductance σ < 1.2 µS at 11 levels; read noise in 1/f^1.21;
- **RRAM:** σ ≈ 2 µS after three iterations of verified programming, inference after at least 30 minutes of relaxation;
- **meshes of Mach–Zehnder interferometers:** a fidelity of 0.900 before calibration and 0.987 after, on six modes;
- **ring oscillators in CMOS:** a spread of free-running frequency σ of 6.7 MHz, 0.33 MHz after the calibration needed at every power-up.

The energy of calibration has no measured default and stays grade C. Verified programming takes its iteration counts from the sources (three for NeuRRAM). The period of recalibration is computed from the drift law and the tolerance by P4, not declared. For phase-change memory, a week of drift raised Ambrogio et al.'s word error rate from 9.26–9.48% to 9.89%, which bounds the period to days or weeks.

## 10. The Edge: Sensing, Conversion and Communication

For environmental monitoring the computation sits beside a sensor, and the cost of a result is usually dominated by conversion and transmission. The platform books the chain:

- **sensing**, the transducer's energy per sample;
- **conversion**, by the energy per conversion read from Murmann's survey at the resolution and rate the task needs, not by one constant. At 6–8 bits it is 12–181 fJ per step between the 10th and 90th percentiles, about 1–36 pJ per conversion.
- **communication**, a twelfth stage, in two parts of different grade never summed without their grades:
  - the device's radio, measured or modelled from the link's parameters (LoRaWAN after Casals et al. 2017, cellular, Wi-Fi; grade A or B), bits per result at its energy per bit with its duty cycle;
  - an allocated share of the network per bit (grade C, with its year, since the average halves about every two years; Aslan et al. 2018).
- **the computation**, at the sensor (a substrate before conversion, or a microcontroller) or remote, and what computing at the sensor saves in bits sent.

The cases already simulated (pre-conversion optics, chemical early warning) are the first to be booked so, on a declared deployment.

## 11. Later Strands

- **An intermediate representation and a compiler.** A versioned text form of a kernel (a linear map, a recurrence, a sampling, an optimisation problem, an integration) with its tolerance, lowered to families by their capabilities; and the division of a workload's graph between digital hardware and substrates, with the cost of conversion on every cut edge, searched by heuresis. This is the IR the domain marks optional and future, and calx's decision.
- **Transient thermal models driven by weather.** Zones as thermal networks on physis's heat conduction, with ambient temperature from the data library's weather and from climate projections, so that the cooling a warming climate adds to computing is booked.
- **Device-level systems for every family**, after the three of ADR 0224.
- **The missing families and laws:** phase-change memory first (nearest deployment, and needed for its drift law); artificial spin ice; swarms (robotics's `swarm`); neural cultures (neuroscience).
- **The neuromorphic machines** of ADR 0216, joined through the bridge ADR 0224 §6 leaves open, so that spiking machines are compared on the same kernels.
- **Openness:** a public registry of graded profiles and measurements; the note's reporting standard as a checker of claims (`noetarium.energy-claim/1`: stages booked, grades, missing stages, baseline, accuracy, carbon); a benchmark of the climate kernels with results ranked by carbon at matched accuracy.

## 12. Decisions for the User

### 12.1 Before Any Code (Gate A)

Decided provisionally on 2026-12-12 as recommended (the record's §6).

1. **Placement of the coupling.**
   - (a) Recommended: kinesis `closures` (general), the API's `science/climate_computing.hpp` (the composition), the workbench's view. It needs kinesis's decision and no new domain.
   - (b) A bridge `climate-computing` at height 5 over climate and physical computing. It suits a future in which the coupled square gains laws of its own; for now nothing in it would name both and stay general.
2. **Placement of the impact account.**
   - (a) Recommended: inventory in physical computing, assessment in industrial ecology, composed at the API.
   - (b) Physical computing declares industrial ecology and rises to height 2.
3. **The first milestone.** (a) Recommended: K1 on Lorenz-96. (b) K2. (c) K1's stochastic part alone, with p-bits.
4. **Measurement on this machine:** root for RAPL; or measurements run by hand; or the GPU first. The reader of counters at the `observation/` edge (proposed: `observation/energy/`).
5. **Sources of carbon intensity**, and whether to request an ENTSO-E token.
6. **Names:** `closures`, `climate_computing`, the view, the schemas.
7. **The climate domain's code:** used through its interface; changes proposed to its owner (ADR 0195's session), not made.

### 12.2 Later (Gates B to D)

- **Gate B,** after the milestone: which kernels next, and whether a bridge is now warranted.
- **Gate C,** after the impact account: whether `noetarium.impact/1` and the measurement record become the domain's convention, and the eleven stages with communication a twelfth.
- **Gate D,** before devices: instruments, a laboratory, partners, cost.

## 13. Hypotheses the Milestone Tests

Stated before the runs, each refutable by them:

- **H1.** For a polynomial closure, no substrate is superior at matched skill: the polynomial costs a few multiply-adds per slow variable per step, while a substrate pays at least one conversion in and one out per slow variable per call. The literature supports it: a quartic regression beat an echo state network on three-tier Lorenz-96 with 496 times fewer operations per step, and lost far less at 16 bits (Pyle et al. 2021; counted, not measured). For stochastic closures, matched skill is read in law.
- **H2.** For a network closure of $P$ weights, a crossbar or a phase-change array may be superior at large $P$, because its cost grows with its conversions (about $K$ plus the layers' widths) where the digital network's grows with $P$, provided its accuracy holds under its spread and drift. The networks that suffice on Lorenz-96 are small (two hidden layers of 16, Gagne et al. 2020; 1,153 weights, Rasp 2020), and larger ones do not improve skill. On Lorenz-96, H2 is therefore tested only by forcing $P$; it is tested properly on K7, the emulation of radiation (§5).
- **H3.** For the stochastic closure, p-bits or stochastic junctions drawing the residual's noise are superior to a digital generator at the core, and their verdict at the wall plug is decided by their control and conversion.
  - *The demand is small:* $K$ Gaussian variates per step per member, 1,600 per MTU at K = 8 and Δt = 0.005.
  - *The law is fixed before the test:* Gaussian, independent across $k$ and across steps before the AR(1) recursion. Shaping a p-bit's Bernoulli output into it is booked.
  - *The noise's share is measured first:* its share of a simulated time unit's cost. A substrate can win at the core and save almost nothing of the whole (Amdahl).
- **H4.** A physical reservoir as a memory closure fails in fidelity (§3.4) or is inferior once its noise is on, as the note found for its tasks. The exception would be a gain over the delay polynomial (the local form of Barbosa and Gauthier 2022) that exceeds the loss the noise causes; the note's proposition on noise bounds the latter. The literature supports the premise:
  - noise costs a reservoir capacity (Dambre et al. 2012);
  - digital reservoirs are sensitive to additive noise and to single precision in the readout (Platt et al. 2022);
  - an echo state network lost 55% of its horizon at 16 bits (Pyle et al. 2021).
- **H5.** For the fast scale computed on a substrate (§3.2), an analogue or inexact substrate can be superior at matched climate accuracy. The fast scale is most of the reference's cost and tolerates 10–20% error in its arithmetic (Düben et al. 2014a). Its conversions are the same $K$ in and $K$ out per step as a closure's, but they are set against the work of $K J$ fast variables rather than a cubic's. Inexact digital arithmetic (§8), which pays no conversion, is the competitor that decides it.

## 14. Risks

- **Grade B read from plots.** Figures read from a published plot carry the error of the reading, which is stated.
- **RAPL's limits.** Package energy includes what else the processor does and is partly modelled. The protocol books idle, pins frequency, checks the counters against a meter at the wall plug where one is available, and states what it cannot separate (Khan et al. 2018; Desrochers et al. 2016).
- **Slow substrates.** A substrate read at tens of hertz cannot run the climate's run lengths. It is judged in emulation with a graded model of its noise, or on short range alone, and says so (§3.4).
- **Data terms.** A source whose terms forbid the cache is not used.
- **Lorenz-96 is a toy.** Its verdicts say what a substrate does in a chaotic two-scale system, not in a climate model, and its networks are too small to test H2. The kernels K2 to K7 carry the platform toward real computations, and the claim of each result is limited to its kernel.
- **Scope.** Eleven strands are more than a season's work; the schedule's gates keep each phase small and stoppable.
- **Another session's code.** The climate domain's `predictability` is used, not changed.

## 15. References

Every DOI below was resolved against Crossref on 12 December 2026, and every volume number given was checked against the record it returned. The entries marked † were added from the survey's lists of references, where each is marked verified against its primary record; a preprint, a standard and a data collection are given by their identifiers.

- Acosta, M. C. et al. 2024. The computational and energy cost of simulation and storage for climate science: lessons from CMIP6. *Geosci. Model Dev.* 17, 3081. doi:10.5194/gmd-17-3081-2024
- Ahmed, I. et al. 2021. A probabilistic compute fabric based on coupled ring oscillators for solving combinatorial optimization problems. *IEEE J. Solid-State Circuits* 56, 2870. doi:10.1109/JSSC.2021.3062821 †
- Ambrogio, S. et al. 2023. An analog-AI chip for energy-efficient speech recognition and transcription. *Nature* 620. doi:10.1038/s41586-023-06337-5
- Arcomano, T. et al. 2020. A machine learning-based global atmospheric forecast model. *Geophys. Res. Lett.* doi:10.1029/2020GL087776
- Arcomano, T. et al. 2022. A hybrid approach to atmospheric modeling that combines machine learning with a physics-based numerical model. *J. Adv. Model. Earth Syst.* doi:10.1029/2021MS002712
- Arnold, H. M., Moroz, I. M. and Palmer, T. N. 2013. Stochastic parametrizations and model uncertainty in the Lorenz '96 system. *Phil. Trans. R. Soc. A* 371. doi:10.1098/rsta.2011.0479
- Aslan, J. et al. 2018. Electricity intensity of Internet data transmission: untangling the estimates. *J. Ind. Ecol.* 22, 785. doi:10.1111/jiec.12630 †
- Balaji, V. et al. 2017. CPMIP: measurements of real computational performance of Earth system models in CMIP6. *Geosci. Model Dev.* 10, 19. doi:10.5194/gmd-10-19-2017
- Bandyopadhyay, S. et al. 2024. Single-chip photonic deep neural network with forward-only training. *Nat. Photonics* 18, 1335. doi:10.1038/s41566-024-01567-z †
- Barbosa, W. A. S. and Gauthier, D. J. 2022. Learning spatiotemporal chaos using next-generation reservoir computing. *Chaos* 32, 093137. doi:10.1063/5.0098707 †
- Bauer, P., Thorpe, A. and Brunet, G. 2015. The quiet revolution of numerical weather prediction. *Nature* 525. doi:10.1038/nature14956
- Bauer, P. et al. 2021. The digital revolution of Earth-system science. *Nat. Comput. Sci.* 1. doi:10.1038/s43588-021-00023-0
- Berner, J. et al. 2017. Stochastic parameterization: toward a new view of weather and climate models. *Bull. Am. Meteorol. Soc.* 98. doi:10.1175/BAMS-D-15-00268.1
- Bi, K. et al. 2023. Accurate medium-range global weather forecasting with 3D neural networks. *Nature* 619. doi:10.1038/s41586-023-06185-3
- Brenowitz, N. D. and Bretherton, C. S. 2018. Prognostic validation of a neural network unified physics parameterization. *Geophys. Res. Lett.* 45, 6289. doi:10.1029/2018GL078510 †
- Brenowitz, N. D. and Bretherton, C. S. 2019. Spatially extended tests of a neural network parametrization trained by coarse-graining. *J. Adv. Model. Earth Syst.* 11, 2728. doi:10.1029/2019MS001711 †
- Brenowitz, N. D. et al. 2020. Interpreting and stabilizing machine-learning parametrizations of convection. *J. Atmos. Sci.* 77, 4357. doi:10.1175/JAS-D-20-0082.1 †
- Casals, L. et al. 2017. Modeling the energy performance of LoRaWAN. *Sensors* 17, 2364. doi:10.3390/s17102364
- Chattopadhyay, A., Hassanzadeh, P. and Subramanian, D. 2020. Data-driven predictions of a multiscale Lorenz 96 chaotic system using machine-learning methods: reservoir computing, artificial neural network, and long short-term memory network. *Nonlin. Processes Geophys.* 27, 373. doi:10.5194/npg-27-373-2020
- Christensen, H. M., Moroz, I. M. and Palmer, T. N. 2015. Simulating weather regimes: impact of stochastic and perturbed parameter schemes in a simple atmospheric model. *Clim. Dyn.* 44, 2195. doi:10.1007/s00382-014-2239-9 †
- Crommelin, D. and Vanden-Eijnden, E. 2008. Subgrid-scale parameterization with conditional Markov chains. *J. Atmos. Sci.* 65, 2661. doi:10.1175/2008JAS2566.1 †
- Dambre, J. et al. 2012. Information processing capacity of dynamical systems. *Sci. Rep.* 2, 514. doi:10.1038/srep00514
- Dawson, A. and Düben, P. D. 2017. rpe v5: an emulator for reduced floating-point precision in large numerical simulations. *Geosci. Model Dev.* 10, 2221. doi:10.5194/gmd-10-2221-2017 †
- Desrochers, S., Paradis, C. and Weaver, V. M. 2016. A validation of DRAM RAPL power measurements. *MEMSYS '16*, 455. doi:10.1145/2989081.2989088 †
- Düben, P. D. et al. 2014a. On the use of inexact, pruned hardware in atmospheric modelling. *Phil. Trans. R. Soc. A* 372. doi:10.1098/rsta.2013.0276
- Düben, P. D. and Palmer, T. N. 2014. Benchmark tests for numerical weather forecasts on inexact hardware. *Mon. Weather Rev.* 142. doi:10.1175/MWR-D-14-00110.1
- Evensen, G. 1994. Sequential data assimilation with a nonlinear quasi-geostrophic model using Monte Carlo methods to forecast error statistics. *J. Geophys. Res.* 99. doi:10.1029/94JC00572
- Fahad, M. et al. 2019. A comparative study of methods for measurement of energy of computing. *Energies* 12, 2204. doi:10.3390/en12112204 †
- Freitag, C. et al. 2021. The real climate and transformative impact of ICT: a critique of estimates, trends, and regulations. *Patterns* 2. doi:10.1016/j.patter.2021.100340
- Fuhrer, O. et al. 2018. Near-global climate simulation at 1 km resolution: establishing a performance baseline on 4888 GPUs with COSMO 5.0. *Geosci. Model Dev.* 11, 1665. doi:10.5194/gmd-11-1665-2018
- Gagne, D. J. et al. 2020. Machine learning for stochastic parameterization: generative adversarial networks in the Lorenz '96 model. *J. Adv. Model. Earth Syst.* 12. doi:10.1029/2019MS001896
- Gauthier, D. J. et al. 2021. Next generation reservoir computing. *Nat. Commun.* 12, 5564. doi:10.1038/s41467-021-25801-2
- Graber, M. and Hofmann, K. 2024. An integrated coupled oscillator network to solve optimization problems. *Commun. Eng.* 3, 116. doi:10.1038/s44172-024-00261-w †
- Gupta, U. et al. 2021. Chasing carbon: the elusive environmental footprint of computing. *HPCA 2021*. doi:10.1109/HPCA51647.2021.00076
- Gupta, U. et al. 2022. ACT: designing sustainable computer systems with an architectural carbon modeling tool. *ISCA 2022*. doi:10.1145/3470496.3527408
- Hackenberg, D. et al. 2015. An energy efficiency feature survey of the Intel Haswell processor. *IPDPSW 2015*, 896. doi:10.1109/IPDPSW.2015.70 †
- Harris, N. C. et al. 2014. Efficient, compact and low loss thermo-optic phase shifter in silicon. *Opt. Express* 22, 10487. doi:10.1364/OE.22.010487 †
- Hatfield, S. et al. 2018. Choosing the optimal numerical precision for data assimilation in the presence of model error. *J. Adv. Model. Earth Syst.* 10. doi:10.1029/2018MS001341
- Horowitz, M. 2014. Computing's energy problem (and what we can do about it). *ISSCC 2014*. doi:10.1109/ISSCC.2014.6757323
- Hu, G., Bódai, T. and Lucarini, V. 2019. Effects of stochastic parametrization on extreme value statistics. *Chaos* 29, 083102. doi:10.1063/1.5095756 †
- Hua, S. et al. 2025. An integrated large-scale photonic accelerator with ultralow latency. *Nature* 640, 361. doi:10.1038/s41586-025-08786-6 †
- ISO/IEC 21031:2024. *Information technology — Software Carbon Intensity (SCI) specification.* Edition 1.0 †
- Joshi, V. et al. 2020. Accurate deep neural network inference using computational phase-change memory. *Nat. Commun.* 11. doi:10.1038/s41467-020-16108-9
- Jouppi, N. P. et al. 2017. In-datacenter performance analysis of a tensor processing unit. *ISCA 2017*. doi:10.1145/3079856.3080246
- Khan, K. N. et al. 2018. RAPL in action: experiences in using RAPL for power measurements. *ACM Trans. Model. Perform. Eval. Comput. Syst.* 3. doi:10.1145/3177754
- Klöwer, M. et al. 2022. Fluid simulations accelerated with 16 bits: approaching 4x speedup on A64FX by squeezing ShallowWaters.jl into Float16. *J. Adv. Model. Earth Syst.* 14, e2021MS002684. doi:10.1029/2021MS002684 †
- Klöwer, M., Düben, P. D. and Palmer, T. N. 2020. Number formats, error mitigation, and scope for 16-bit arithmetics in weather and climate modeling analyzed with a shallow water model. *J. Adv. Model. Earth Syst.* 12. doi:10.1029/2020MS002246
- Kochkov, D. et al. 2024. Neural general circulation models for weather and climate. *Nature* 632. doi:10.1038/s41586-024-07744-y
- Kühbacher, B., Crommelin, D. and Kilbertus, N. 2026. Decomposing ensemble spread in Lorenz '96 with learned stochastic parameterizations. arXiv:2605.22242 (UAI 2026) †
- Lam, R. et al. 2023. Learning skillful medium-range global weather forecasting. *Science* 382. doi:10.1126/science.adi2336
- Lannelongue, L., Grealey, J. and Inouye, M. 2021. Green Algorithms: quantifying the carbon footprint of computation. *Adv. Sci.* 8. doi:10.1002/advs.202100707
- Le Gallo, M. et al. 2023. A 64-core mixed-signal in-memory compute chip based on phase-change memory for deep neural network inference. *Nat. Electron.* 6. doi:10.1038/s41928-023-01010-1
- Li, S. et al. 2009. McPAT: an integrated power, area, and timing modeling framework for multicore and manycore architectures. *MICRO 42*. doi:10.1145/1669112.1669172
- Lorenz, E. N. 2006. Predictability – a problem partly solved. In *Predictability of Weather and Climate*, ed. T. Palmer and R. Hagedorn, Cambridge University Press (first presented in 1996). doi:10.1017/CBO9780511617652.004
- Macknick, J. et al. 2012. Operational water consumption and withdrawal factors for electricity generating technologies: a review of existing literature. *Environ. Res. Lett.* 7, 045802. doi:10.1088/1748-9326/7/4/045802 †
- Masanet, E. et al. 2020. Recalibrating global data center energy-use estimates. *Science* 367. doi:10.1126/science.aba3758
- Müller, A. et al. 2019. The ESCAPE project: Energy-efficient Scalable Algorithms for Weather Prediction at Exascale. *Geosci. Model Dev.* 12, 4425. doi:10.5194/gmd-12-4425-2019 †
- Murmann, B. 2026. ADC Performance Survey 1997–2026. https://github.com/bmurmann/ADC-survey, revision of 2026-08-01, BSD 3-Clause †
- Mytton, D. 2021. Data centre water consumption. *npj Clean Water* 4. doi:10.1038/s41545-021-00101-w
- Mytton, D. and Ashtine, M. 2022. Sources of data center energy estimates: a comprehensive review. *Joule* 6. doi:10.1016/j.joule.2022.07.011
- Palmer, T. N. 2015. Modelling: build imprecise supercomputers. *Nature* 526. doi:10.1038/526032a
- Palmer, T. N. 2019. Stochastic weather and climate models. *Nat. Rev. Phys.* 1. doi:10.1038/s42254-019-0062-2
- Parashar, A. et al. 2019. Timeloop: a systematic approach to DNN accelerator evaluation. *ISPASS 2019*. doi:10.1109/ISPASS.2019.00042
- Pathak, J. et al. 2018. Model-free prediction of large spatiotemporally chaotic systems from data: a reservoir computing approach. *Phys. Rev. Lett.* 120, 024102. doi:10.1103/PhysRevLett.120.024102
- Patterson, D. et al. 2022. The carbon footprint of machine learning training will plateau, then shrink. *Computer* 55. doi:10.1109/MC.2022.3148714
- Paxton, E. A. et al. 2022. Climate modeling in low precision: effects of both deterministic and stochastic rounding. *J. Clim.* 35, 1215. doi:10.1175/JCLI-D-21-0343.1 †
- Platt, J. A. et al. 2022. A systematic exploration of reservoir computing for forecasting complex spatiotemporal dynamics. *Neural Netw.* 153, 530. doi:10.1016/j.neunet.2022.06.025 †
- Pyle, R. et al. 2021. Domain-driven models yield better predictions at lower cost than reservoir computers in Lorenz systems. *Phil. Trans. R. Soc. A* 379, 20200246. doi:10.1098/rsta.2020.0246 †
- Radovanović, A. et al. 2023. Carbon-aware computing for datacenters. *IEEE Trans. Power Syst.* 38. doi:10.1109/TPWRS.2022.3173250
- Rafayelyan, M. et al. 2020. Large-scale optical reservoir computing for spatiotemporal chaotic systems prediction. *Phys. Rev. X* 10, 041037. doi:10.1103/PhysRevX.10.041037 †
- Rasp, S. 2020. Coupled online learning as a way to tackle instabilities and biases in neural network parameterizations: general algorithms and Lorenz 96 case study. *Geosci. Model Dev.* 13, 2185. doi:10.5194/gmd-13-2185-2020
- Rasp, S., Pritchard, M. S. and Gentine, P. 2018. Deep learning to represent subgrid processes in climate models. *Proc. Natl Acad. Sci. USA* 115, 9684. doi:10.1073/pnas.1810286115 †
- Schär, C. et al. 2020. Kilometer-scale climate models: prospects and challenges. *Bull. Am. Meteorol. Soc.* 101. doi:10.1175/BAMS-D-18-0167.1
- Schneider, T. et al. 2017. Earth system modeling 2.0: a blueprint for models that learn from observations and targeted high-resolution simulations. *Geophys. Res. Lett.* 44. doi:10.1002/2017GL076101
- Shen, Y. et al. 2017. Deep learning with coherent nanophotonic circuits. *Nat. Photonics* 11. doi:10.1038/nphoton.2017.93
- Singh, N. S. et al. 2024. CMOS plus stochastic nanomagnets enabling heterogeneous computers for probabilistic inference and learning. *Nat. Commun.* 15, 2685. doi:10.1038/s41467-024-46645-6 †
- Sze, V. et al. 2020. How to evaluate deep neural network processors: TOPS/W (alone) considered harmful. *IEEE Solid-State Circuits Mag.* 12, 28. doi:10.1109/MSSC.2020.3002140 †
- Tanaka, G. et al. 2019. Recent advances in physical reservoir computing: a review. *Neural Netw.* 115. doi:10.1016/j.neunet.2019.03.005
- Torrejon, J. et al. 2017. Neuromorphic computing with nanoscale spintronic oscillators. *Nature* 547, 428. doi:10.1038/nature23011 †
- Ukkonen, P. et al. 2020. Accelerating radiation computations for dynamical models with targeted machine learning and code optimization. *J. Adv. Model. Earth Syst.* 12, e2020MS002226. doi:10.1029/2020MS002226 †
- Vlachas, P. R. et al. 2020. Backpropagation algorithms and reservoir computing in recurrent neural networks for the forecasting of complex spatiotemporal dynamics. *Neural Netw.* 126. doi:10.1016/j.neunet.2020.02.016
- Walden, R. H. 1999. Analog-to-digital converter survey and analysis. *IEEE J. Sel. Areas Commun.* 17. doi:10.1109/49.761034
- Wan, W. et al. 2022. A compute-in-memory chip based on resistive random-access memory. *Nature* 608. doi:10.1038/s41586-022-04992-8
- Wiesner, P. et al. 2021. Let's wait awhile: how temporal workload shifting can reduce carbon emissions in the cloud. *Middleware 2021*. doi:10.1145/3464298.3493399
- Wilks, D. S. 2005. Effects of stochastic parametrizations in the Lorenz '96 system. *Q. J. R. Meteorol. Soc.* 131. doi:10.1256/qj.04.03
- Wu, Y. N., Emer, J. S. and Sze, V. 2019. Accelergy: an architecture-level energy estimation methodology for accelerator designs. *ICCAD 2019*. doi:10.1109/ICCAD45719.2019.8942149
- Yang, Z., Adámek, K. and Armour, W. 2024. Accurate and convenient energy measurements for GPUs: a detailed study of NVIDIA GPU's built-in power sensor. *SC24*. doi:10.1109/SC41406.2024.00028 †
- Zhou, F. and Chai, Y. 2020. Near-sensor and in-sensor computing. *Nat. Electron.* 3. doi:10.1038/s41928-020-00501-9
