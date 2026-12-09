# chemical: The BZ Medium, Reaction Networks as Programs, and Electrochemical Oscillators

*Status: draft (2026-11-06): the four simulators below are written (25 checks), on physis's decision 0022; since 2026-12-10 twelve more, from the chemistry-computing manuscripts and the monograph (§6, 81 checks; ADR 0218, proposed). Found on the way: the Oregonator's kinetics are stiff in a wave's refractory tail and have a pole at u = −q, so the medium is stepped implicitly with non-negative concentrations; and a pulse propagates only where the lattice resolves its front (about √(εD) wide); on a coarser one it is pinned.* Modes: analogue, programmed, reservoir. **Breadth:** the broadest with analogue electronics. Continuous reaction networks realise any polynomial ODE after a dual-rail encoding (Fages et al. 2017), and their exact theory says what they compute (theory note §1.2). Priority: first, on physis's `chemistry`, already written.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| The Belousov–Zhabotinsky medium | oscillations, waves, spirals, Turing patterns, chaos | malonic acid, bromate (a strong oxidiser), a cerium or ferroin catalyst, sulfuric acid; consumed |
| Programmable BZ arrays (Parrilla-Gutierrez et al. 2020) | 5 × 5 cells coupled and controlled; memory and recognition of patterns | as above |
| Reaction networks as programs | stable computation of the semilinear functions; any polynomial ODE by dual rails | ideal networks, realised by [`molecular`](../molecular/) |
| Electrochemical oscillators (Kiss, Zhai and Hudson 2002) | Kuramoto's transition seen on 64 electrodes | nickel in acid; the electrodes dissolve slowly |

## 2. The Simulators

1. **The Oregonator.** Tyson and Fife's two variables, $\varepsilon\dot u = u(1 - u) - fv(u - q)/(u + q)$ and $\dot v = u - v$, and Field and Noyes's three. They run on grids and graphs by physis's `reaction_diffusion`, with a photosensitive term for control by light. Checks:
   - the Hopf points in $f$ found by continuation agree with the zero of the trace at the steady state, solved independently;
   - Turing's condition on a graph agrees with physis;
   - the threshold of excitability under light.
2. **BZ arrays.** Coupled Oregonators on the graph of cells. Check: two coupled cells synchronise in phase or in anti-phase as the phase reduction predicts from the coupling's sign.
3. **Reaction networks as programs.** On physis's networks:
   - semilinear functions (min, max, sums, multiples), checked exactly by the network's Markov chain;
   - dual-rail compilations of polynomial ODEs (Lorenz 63), checked against the ODE.
4. **Electrochemical oscillators.** A phase model with the electrodes' spread of natural frequencies, coupled through a shared resistance; a two-variable model of nickel's electrodissolution comes later, provisional. Check: $K_c = 2/(\pi g(0))$, and $r(K) = \sqrt{1 - K_c/K}$ for Lorentzian frequencies.

## 3. Tasks and their Lowering

- **Flows and functions** (simulator 3): the dual rails, and the network.
- **Phenomena** (simulators 1 and 2): a Hopf point, waves.
- **Filters:** a BZ reservoir, its input as light, its readout from a camera's image.

## 4. What the Foundations Must Gain

- physis `chemistry`: the dual-rail compiler;
- physis `dynamics`: continuation and its Hopf points.

## 5. References

- Field and Noyes (1974); Parrilla-Gutierrez et al. (2020); Chen, Doty and Soloveichik (2014); Fages et al. (2017); Kiss, Zhai and Hudson (2002): in the theory note.
- Field, R. J., Körös, E. and Noyes, R. M. (1972), Oscillations in chemical systems. II. Thorough analysis of temporal oscillation in the bromate–cerium–malonic acid system, *Journal of the American Chemical Society* 94, 8649–8664.
- Tyson, J. J. and Fife, P. C. (1980), Target patterns in a realistic model of the Belousov–Zhabotinskii reaction, *Journal of Chemical Physics* 73, 2224–2237.

## 6. The Chemistry-Computing Manuscripts and EC17 Part C

*Status: draft. Twelve simulators and three foundation files were added from the four chemistry-computing manuscripts, their engines `validate_cc_quartet.py` (CC1–CC12) and `validate_cc_soundness.py` (CC13–CC16), and EC17 Part C of the monograph's extensions. Proposed, awaiting review.*

### 6.1 Substrates

The manuscripts sort chemical computation into three classes, and the simulators follow them.

- **Class A: discrete computation by reaction networks.** Stochastic networks of few molecules, a clock that tests for absence, and the Doi–Peliti algebra of the zero test. The materials are any well-mixed reaction network.
- **Class B: computation by produced dynamics.** Excitable and oscillatory media (the photosensitive Belousov–Zhabotinsky gel) as wave logic and as a reservoir, read by light. The materials are malonic acid, bromate, the ruthenium catalyst in a gel, and light. The medium is consumed and replenished by flow.
- **Class C: hybrids.**
  - A slow library written by a fast oscillator (C1).
  - An exothermic stirred reactor as a thermal latch (C2).
  - Bistable compartments coupled by a bridge (C3).
  - An enzyme whose logic is set by its solution context (C4).
  - A hierarchy of coarse-grained modules (C6).
- **Thermodynamic and control schemes** (CC7, CC11, CC12, CC15).
  - The energy of a chemical language: a polymer grammar whose firings are driven cycles.
  - Field-cycled pumping on a three-state switch, and a clocked pump.
  - Exact aggregation of fast vibrations under a bond.
- **Audits.**
  - A chemical early-warning detector (CC9).
  - The wall-plug energy audit of six workloads (CC8).

### 6.2 Simulators

Each header's opening comment states its model, state, parameters, noise, integrator and limits, and each check's opening comment lists what it holds and at what tolerance.

- **`vacuum.hpp`** (class A; CC1, CC10, CC13).
  - Model:
    - mass action cannot ask whether X is absent (a presence-only lemma, on 200 random networks);
    - a clocked zero test with one-sided error ε(N, Ω) = (1 + γN/Ω)^(−m);
    - a register-machine doubler built on it;
    - the Doi–Peliti vacuum series truncated to order M on a Fock box.
  - Noise: intrinsic, exact laws by physis::chemistry's `absorption` in rationals, and Gillespie paths from calx's streams.
  - Stands on: physis::chemistry `kinetics` and `doi_peliti`, morphe rationals, calx linalg.
  - 10 checks.
- **`wave_gates.hpp`** (class B; CC5, part 2).
  - Model: collision logic in a one-dimensional photosensitive Oregonator channel (the family's `oregonator` and `bz_array`). A gap of light blocks pulses.
  - Noise: none.
  - 6 checks: truth tables, margins, annihilation, mirror symmetry, the gap as a threshold.
- **`bz_reservoir.hpp`** (class B; CC2, CC13).
  - Model: twelve coupled photosensitive Oregonator cells driven by light, read by tyche::learning's readout beside its linear twin and a tapped delay line (§7b).
  - Noise: the input only.
  - Stands on: physis::chemistry `field_kinetics`, calx linalg (`dense`, `expm`, `rectangular`) and random, tyche::learning.
  - 6 checks: rest, echo state, twin as linearisation, Jaeger's bound, no quadratic capacity in the twin, NARMA-10 against the baselines.
- **`coevolution.hpp`** (C1; CC6). The Brusselator writes a slow library under a declared replicator law: a latch on whether the oscillator runs. Noise: none. Stands on physis::dynamics. 5 checks: the Hopf point, the cycle averages, averaging, the latch.
- **`thermochemical.hpp`** (C2; CC6). The exothermic CSTR of Uppal, Ray and Poore as a latch set by the coolant. Noise: none. Stands on physis::dynamics and calx solvers. 7 checks: the steady states, det J, the folds against continuation, the adiabatic invariant, the Hopf point, hysteresis, the latch.
- **`compartments.hpp`** (C3; CC6). Schlögl's bistable network in compartments joined by a bridge of permeability D. Noise: none. Stands on physis::chemistry `kinetics` and `field_kinetics`. 5 checks: the rate law, the two-cell fold D_c, local or spread writing, Huxley's front speed, propagation failure.
- **`context_gated.hpp`** (C4; CC6).
  - Model: a concerted binding polynomial whose context gives OR, AND or XOR.
  - Noise: the binomial count of N enzyme copies.
  - 5 checks: rate law, truth tables, margin, the stationary count by physis's GTH, the exact error against Chernoff's bound.
- **`early_warning.hpp`** (CC9).
  - Model: the noisy fold dx = (μ − x²)dt + σ dW, and filters a reaction network can run (mean, variance, lag covariance).
  - Noise: Wiener increments from calx's keyed stream.
  - 5 checks: the stationary variance and autocorrelation, the detector's mean output and lag covariance in closed form, the engine's ramp.
- **`language_energy.hpp`** (CC7; the Brownian clock of CC15).
  - Model:
    - a polymer grammar;
    - firings as driven unicyclic chains of M sub-steps;
    - the exact entropy production;
    - the TUR ratio (Δμ/2M) coth(Δμ/2M);
    - first-passage precision;
    - the least dissipation 2NM arccoth(ε²NM);
    - the mismatch cost of a channel;
    - a five-term account placed at the core of computer::WallPlugAccount (§7c).
  - Stands on: physis::statistical_mechanics (`fluctuations`, `master_equation`, `first_passage` in the check), physis::units, calx linalg and random, computer::wallplug.
  - 9 checks.
- **`field_control.hpp`** (CC11; CC15).
  - Model: counting statistics of periodically driven chains by tilted monodromy; CC11's context-cycled three-state switch; CC15's clocked pump.
  - Noise: none (exact statistics of the chain).
  - Stands on: physis::chemistry `pumping`, calx linalg and `expm`.
  - 8 checks.
- **`hierarchical.hpp`** (C6; CC12).
  - Model:
    - exact lumping of a six-state module onto three;
    - the closure error and its uniform bound (d/2α)(1 − e^{−αt});
    - composition of levels;
    - a bond with fast vibrations aggregated with π;
    - Ising decimation.
  - Stands on: physis::statistical_mechanics `lumping` and `master_equation`, calx linalg (`eigenvalues`, `expm`).
  - 9 checks.
- **`energy_audit.hpp`** (CC8).
  - Model: the six workloads as wall-plug accounts, with their boundaries, latency ceilings and the crossover, on computer::wallplug.
  - 6 checks.

### 6.3 Tasks Accepted

- `function`: the zero test and the doubler, the gates, the context gate, the latches read as bits.
- `filter`: the reservoir, the early-warning detector.
- `phenomenon`: the latches, the fronts, pumping, the clock.
- `flow`: the reaction networks run as programs.

Lowering is by setting the declared inputs (light, coolant temperature, context, delay, field cycle). No compiler pass is added here.

### 6.4 Foundations Gained

- **physis::chemistry `pumping.hpp`** (15 checks).
  - Arrhenius rate families on loops in parameter space.
  - The geometric charge by Sinitsyn and Nemenman's curvature, against the charge of the exact periodic master equation.
  - Includes calx linalg and physis statistical_mechanics `master_equation`.
- **physis::chemistry `timescales.hpp`** (9 checks).
  - Tikhonov's reduction and its first correction in ε, Michaelis–Menten among the cases.
  - Includes calx linalg (`dense`, `eigenvalues`) and physis::dynamics `flows`.
- **physis::continuum `kuramoto_sivashinsky.hpp`** (6 checks; EC17 Part C).
  - ETDRK4 with Kassam and Trefethen's contour integral, the 2/3 rule, and the largest Lyapunov exponent by two trajectories.
  - Includes calx transforms `fft`.

### 6.5 How the Claims Fared

Every figure below is printed by a check named in §2.

- **Class A (CC1, CC10, CC13).**
  - Mass action cannot test for absence: no propensity fell when a molecule was added, in 129,600 cases.
  - The clocked zero test errs only one way, ε = (1 + γN/Ω)^(−m) exactly. Its error depends on the concentration N/Ω, not on the number of molecules, so a larger volume at the same concentration does not lower it.
  - The doubler is right with probability 0.999422 (N = 6, γ = 50).
  - The truncated vacuum series is δ_{n0} only up to its order. Beyond that its diagonal is (−1)^M C(n − 1, M), which grows like n^M: the projector is exact only on a finite box.
- **Wave logic (CC5, part 2).** The collision gate gives XOR on the Oregonator channel with whole pulses (pulse speed 7.42) and annihilation. The gap of light is a threshold at a width of 0.25. The claim holds.
- **The BZ reservoir (CC2).**
  - On NARMA-10 the reservoir's held-out NRMSE is 0.705. Its linear twin gives 0.583 and a ten-tap delay line 0.785. The twin wins, so the claim that the chemical nonlinearity helps is not supported.
  - The memory capacity is 2.93, against the twin's 3.81.
  - The engine itself integrates a Brusselator under the BZ's name and clips its variables to a box. This simulator runs the Oregonator.
- **C1 (CC6).** The Hopf point is at b = 1 + a². The cycle averages are ⟨x⟩ = a and ⟨x²y⟩ = ab. The averaging error is O(ε): 0.024 at ε = 0.02, 0.013 at 0.01. The latch holds.
- **C2 (CC6).**
  - The folds are at θ_c = −0.107 and −1.787.
  - The ignited branch loses stability at a Hopf point, θ_c = −1.4895, before its fold. In the sweep the reactor extinguishes at −1.527: past the Hopf point and short of the extinction fold.
  - The hysteresis spans 0.81.
- **C3 (CC6).**
  - The two-compartment fold is D_c = 0.03263: a pulse is kept local at 0.9 D_c and recruits the neighbour at 1.1 D_c.
  - Fronts are pinned up to a threshold coupling and move at Huxley's speed beyond it.
  - The claim holds.
- **C4 (CC6).**
  - The truth tables are exact, with a margin of 0.599.
  - Read from N copies, a gate errs below 10⁻⁶ only with 15 (OR), 59 (AND) or 35 (XOR) copies.
  - The engine labels its contexts pH 6.0, 7.2 and 8.4, which makes K_a rise and fall again with pH. One ionisable group cannot do that, so the simulator keeps the contexts as declared pairs.
- **CC9.**
  - The detector's mean output has the closed form σ²τ_m/(2(1 + λτ_m)), so its detrending caps any rise of the warning at 1 + λ₀τ_m.
  - On the engine's ramp the variance doubled (2.10) under the cap 2.48. The alarm came at t = 56.4, before the collapse at 78.8.
- **CC7 and CC15's clock.**
  - Entropy per firing equals Δμ exactly, and the TUR ratio is (Δμ/2M) coth(Δμ/2M).
  - The first-passage precision is ε² = coth(Δμ/2M)/(NM).
  - Precision ε needs at least 1/(Nε²) sub-steps whatever is spent, and the least dissipation tends to 2/ε² kT from above.
  - The mismatch cost lies in [0, D] and equals D only for an erasure. The engine charges the full D. Its comment says the TUR excess subtracts the affinity and mismatch terms, while its code subtracts the affinity only.
  - On the wall-plug account the language's intrinsic energy is the core. Its share of the total is 0.77, 5.5 × 10⁻⁷ and 5.5 × 10⁻¹⁶ for the engine's three peripheral regimes: the reading dominates.
- **CC11.**
  - The geometric charge is 0.124775 and the charges at T = 2000 are 0.125572 and −0.123971, all reproduced.
  - The asymmetry between orientations is the even 1/T part.
  - The variance per period grows with the period (104.7 at T = 2000). The pumped charge therefore emerges from its noise, at a signal-to-noise ratio of 1, only after V/Q² ≈ 6.6 × 10³ periods.
- **CC15's pump.** The stationary ratio σD/J² is below 1 at every frequency (largest 0.862), so the engine's claim that periodic driving beats the stationary TUR holds. The Koyuk–Seifert ratio is at least 2, as it must be (least 5.2).
- **C6 and CC12.**
  - The module lumps exactly.
  - The manuscript's leakage sweep is reproduced on its grid t = 0.1, …, 2.
  - The uniform bound holds, with largest ratio 0.77.
  - The bond's effective free energy is exact in statics. Its relaxation rate is right only to first order in ε (relative errors 7.9 × 10⁻³, 6.6 × 10⁻⁴, 6.5 × 10⁻⁵).
  - The engine's counterterm, whose error is zero, is an identity by construction.
- **CC8.**
  - The engine's log₁₀ advantages are reproduced.
  - On the whole boundary the chemical core is at most 0.44% of the chemical total in every workload. Every account has missing boundaries and rests wholly on declared figures.
  - W5's 1.8 × 10⁵ J is its incubator's 50 Wh alone, with the reading given none.
  - The chemical side wins on W4–W6 within the stated latencies and not on W1–W3. W3 would win 3000-fold without its reading.
  - The crossover N_crit = 10⁶ is of kind `beyond`.
  - W6's digital baseline includes HVAC energy that the hydrogel does not replace, so its baseline is not matched.
- **EC17 Part C.** On L = 22 the foundation's long-run largest Lyapunov exponent is 0.049 (20,000 time units after a transient of 500), the order reported for this domain. The engine's 0.114 is about twice that. It comes from a single window of 80 time units after 20 of transient, by a second-order step without dealiasing.
- **Pumping (foundation).** The switch's curvature at the origin is F₁₂ = α/27, and the master equation's charge tends to ∮A·dλ as 1/T.

### 6.6 Not Built

- **C5's genetic toggle**: the `living` family's.
- **C5's memristor and active-gel rivals**: other families, or no law in the foundations.
- **CC9 part 2's LCA and E-factor tables**: declared figures, not a model.
- **The Arrhenius formula for dark counts**: phenomenological, with no derivation to check.
- **CC15's Chomsky step counts**: bookkeeping, not dynamics.
- **CC4 part 1, the group theory**: morphe's.
- **Monograph ch07–ch11**: read by headings only. Their chemical substrates are those above; nothing further was built from them.

### 6.7 References

Written from memory, to be checked.

- Barato, A. C. and Seifert, U. (2015). Thermodynamic uncertainty relation for biomolecular processes. *Physical Review Letters* 114, 158101.
- Koyuk, T. and Seifert, U. (2019). Operationally accessible bounds on fluctuations and entropy production in periodically driven systems. *Physical Review Letters* 122, 230601.
- Kolchinsky, A. and Wolpert, D. H. (2017). Dependence of dissipation on the initial distribution over states. *Journal of Statistical Mechanics*, 083202.
- Sinitsyn, N. A. and Nemenman, I. (2007). The Berry phase and the pump effect in stochastic chemical kinetics. *EPL* 77, 58001.
- Kemeny, J. G. and Snell, J. L. (1960). *Finite Markov Chains*. Van Nostrand.
- Landauer, R. (1961). Irreversibility and heat generation in the computing process. *IBM Journal of Research and Development* 5, 183.
- Uppal, A., Ray, W. H. and Poore, A. B. (1974). On the dynamic behavior of continuous stirred tank reactors. *Chemical Engineering Science* 29, 967.
- Schlögl, F. (1972). Chemical reaction models for non-equilibrium phase transitions. *Zeitschrift für Physik* 253, 147.
- Field, R. J. and Noyes, R. M. (1974). Oscillations in chemical systems IV. *Journal of Chemical Physics* 60, 1877.
- Prigogine, I. and Lefever, R. (1968). Symmetry breaking instabilities in dissipative systems II. *Journal of Chemical Physics* 48, 1695.
- Soloveichik, D., Cook, M., Winfree, E. and Bruck, J. (2008). Computation with finite stochastic chemical reaction networks. *Natural Computing* 7, 615.
- Doi, M. (1976). Second quantization representation for classical many-particle system. *Journal of Physics A* 9, 1465.
- Peliti, L. (1985). Path integral approach to birth-death processes on a lattice. *Journal de Physique* 46, 1469.
- Jaeger, H. (2001). Short term memory in echo state networks. GMD Report 152.
- Scheffer, M. et al. (2009). Early-warning signals for critical transitions. *Nature* 461, 53.
- Tikhonov, A. N. (1952). Systems of differential equations containing small parameters in the derivatives. *Matematicheskii Sbornik* 31, 575.
- Kuramoto, Y. and Tsuzuki, T. (1976). Persistent propagation of concentration waves in dissipative media far from thermal equilibrium. *Progress of Theoretical Physics* 55, 356.
- Cox, S. M. and Matthews, P. C. (2002). Exponential time differencing for stiff systems. *Journal of Computational Physics* 176, 430.
- Kassam, A.-K. and Trefethen, L. N. (2005). Fourth-order time-stepping for stiff PDEs. *SIAM Journal on Scientific Computing* 26, 1214.
- Cvitanović, P., Davidchack, R. L. and Siminos, E. (2010). On the state space geometry of the Kuramoto–Sivashinsky flow in a periodic domain. *SIAM Journal on Applied Dynamical Systems* 9, 1.
