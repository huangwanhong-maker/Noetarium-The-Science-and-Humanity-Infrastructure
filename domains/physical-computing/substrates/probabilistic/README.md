# probabilistic: p-bits, Probabilistic Computers and Thermodynamic Computing

*Status: draft (2026-12-10; ADR 0076): simulators 1, 2 and 4 written (58 checks), on physis's Ising model and Langevin dynamics (its decision 0030); proposed, awaiting review (ADR 0218).* Mode: programmed (sampling). **Breadth:** any Boltzmann law on spins with pairwise couplings, and Gaussian laws; strong for criticality and for sampling. Priority: first.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| p-bits and probabilistic computers (Camsari et al. 2017; Borders et al. 2019) | sampling of Boltzmann laws; invertible logic; annealing; learning | stochastic tunnel junctions (the spintronics family's device) or CMOS; room temperature |
| Thermodynamic linear algebra (Aifer et al. 2024) | linear systems solved by the stationary law of coupled noisy units | analogue electronics |
| Thermodynamic sampling units, as Extropic reports them | Gibbs sampling of graphical models in hardware | CMOS. The claims of efficiency are projections, to be read in their primary form; not modelled |

The p-bit here is abstract: a unit whose output is $+1$ with probability $(1 + \tanh\beta I)/2$. The stochastic magnetic tunnel junction that realises one, and its crossbars, are the spintronics family's. The optical coherent Ising machine is the photonics family's.

## 2. The Simulators

Headers are in `include/physical_computing/probabilistic/`, checks in `tests/`. Each simulator is a `runtime::Backend`.

### 2.1 A Network of p-bits (`pbits.hpp`)

**Model.** $m_i = \mathrm{sgn}(\tanh(\beta I_i) - r_i)$, $I_i = \sum_j J_{ij}m_j + h_i$, $r_i$ uniform on $(-1, 1)$: the heat-bath update of $H(m) = -\tfrac12\sum J_{ij}m_im_j - \sum h_im_i$ (Camsari et al. 2017). Schedules:
- sequential, random scan, and colour classes (exact parallel Gibbs);
- simultaneous, which is reversible with respect to Little's and Peretto's law, not Boltzmann's.

Exact one-sweep kernels for $n \le 8$ give each schedule's stationary law.

**Non-idealities:** offsets; reused random numbers (a correlation time); stale inputs with probability $q$ (the synapse delay of the monograph's lemma).

**Built on it:**
- invertible logic: AND, OR, NOT and XOR penalties, a 2 × 2 multiplier of 16 variables, clamping;
- annealing in $\beta$;
- the energy of an effective sample;
- an update's wall-plug account.

It stands on physis `statistical_mechanics/ising.hpp` (exact laws, ground states, QUBO, single-site dynamics) and calx's keyed streams.

**Checks** (32, `check_pbits`):
- the monograph's six-spin instance: $Z$, least and greatest energies, ground state, and its sampled law over 40 replicates;
- each schedule's exact law; Little's law; skew 1 equals the simultaneous sweep; offsets shift $h$;
- samplers against those laws by batch means;
- gate truth tables; the monograph's AND ($J_{ab} = -1$, $J_{ac} = J_{bc} = 2$, $h = (1, 1, -2)$); the clamped AND;
- the multiplier: its zeros, its factors of 6 by sampling and by annealing (20 of 20);
- a 14-spin glass annealed to its ground energy (20 of 20);
- colourings proper;
- the delay lemma's scaling;
- the inconsistent-mass bound and the free-energy sandwich;
- the account.

### 2.2 Thermodynamic Linear Algebra (`thermodynamic_algebra.hpp`)

**Model.** Units in $U(x) = (\kappa/2)x^\top Ax - \kappa b^\top x$, in contact with a bath $k_BT$, overdamped or underdamped. They are stepped exactly by physis's `QuadraticLangevin`, so the samples carry no discretisation error. The stationary law $N(A^{-1}b, (k_BT/\kappa)A^{-1})$ solves the system and inverts $A$.

**Costs in closed form:**
- relaxation time $\kappa(A)/\omega_{\max}$ overdamped, $\sqrt{\kappa(A)}/\omega_{\max}$ at critical friction;
- the averaging error from physis's exact `time_average_covariance`;
- the inverse's bias $-\mathrm{Cov}(\bar x)$;
- the heat of a switch, $\tfrac12\kappa\,\Delta b^\top A^{-1}\Delta b$.

A driven ring stands for the computer's clock: from physis's current statistics, its uncertainty product is $(A/N)\coth(A/2N)$.

**Checks** (18, `check_thermodynamic_algebra`):
- the stationary law, overdamped and underdamped (1e-10);
- relaxation against the spectrum; the scaling slopes 1 and ½ in $\kappa(A)$ (within 0.03);
- averaging against the exact error, falling as $1/T$;
- the inverse against its exact expectation;
- the heat;
- the ring against Barato and Seifert's closed form (1e-9) and the monograph's EC17 Part D table (1e-5).

physis's `langevin.hpp` gained, for it, `time_average_covariance`: $N^2\,\mathrm{Cov}(\bar z) = N\Sigma + M\Sigma + \Sigma M^\top$, with $M = (I - \Phi)^{-2}(NI - (N+1)\Phi + \Phi^{N+1}) - NI$.

### 2.3 Sampling of Graphical Models

Not written (§7).

### 2.4 Boltzmann Learning on p-bits (`boltzmann_learning.hpp`)

**Model.** A Boltzmann machine whose two phases are run on the p-bit network (Ackley, Hinton and Sejnowski 1985):
- the free phase by a persistent chain (Tieleman 2008);
- the clamped phase with the hidden units sampled.

The exact gradient and log-likelihood are enumerated for small models.

**Checks** (8, `check_boltzmann_learning`):
- the exact gradient against finite differences, fully visible and with hidden units;
- recovery of a five-unit model exactly;
- the sampled gradient against the exact one (within four standard errors; largest z 1.26);
- training on p-bits takes the divergence from 0.5635 to 0.0011 nats;
- three-bit parity: the fully visible model is stuck at $\ln 2$; one hidden unit reaches below 0.01 nats from three starts (worst 0.0028).

## 3. Tasks and their Lowering

- **Energy:** an Ising or QUBO problem to $J$ and $h$ (physis `from_qubo`); the schedule anneals $\beta(t)$; the readout is the empirical law or the best state.
- **Functions:** invertible logic (clamped gates and the multiplier); linear algebra (simulator 2).
- **Learning:** the Boltzmann machine (simulator 4).

## 4. What the Foundations Gained

- physis `statistical_mechanics/ising.hpp`: Ising models on graphs, exact laws ($n \le 22$), ground states, MAX-CUT and QUBO, heat-bath and Metropolis updates, Glauber's rates, detailed balance, total variation.
- physis `statistical_mechanics/langevin.hpp`: quadratic Langevin systems stepped exactly, Sekimoto's heat, and the exact covariance of a time average.
- tyche `bayes::diagnose` (effective sample sizes) and calx's streams were used as they stand.

## 5. The Monograph's Claims (Ch. 36 and the p-bit Half of EC6)

**The six-spin instance.** Its $Z = 451.036350$, energies −5.5 and 3.96 and ground state are reproduced. Its stated total variation after its protocol, 0.010709, lies within our 40 replicates (mean 0.0148, range 0.0088–0.0255). It is one draw from that spread, not a property of the sampler.

**Schedules.** Updating every p-bit at once from the same state does not sample Boltzmann's law (total variation 0.295 on the instance). Reading stale inputs half the time gives 0.142. Reusing random numbers ($\rho = 0.5$, 0.9) gives 0.057 and 0.105.

**The delay lemma: not supported as stated.** The divergence from Boltzmann's law grows as $q^{1.983}$ in the probability of a stale read, quadratic and not linear: the kernel is a smooth perturbation and the law is stationary at first order. The lemma's linear bound holds but is loose.

**The inconsistent-mass bound and the sandwich.** Both hold on the multiplier clamped at 6. The bound is vacuous below $\beta \approx 7.6$: at $\beta = 4$ the mass is 0.097 against a bound of 37.5.

**The energy advantage (EC6): held only at the core.** Each sample costs about 15.2 updates, so 228.6 fJ at the declared 15 fJ per update (the monograph's figure, source not checked). The core-only advantage over its declared GPU figure is its 1200×. Reading the unit's 8-bit weights from SRAM, at Horowitz's figure from memory, takes the advantage to 3.59×, with the core 0.3% of the account. The memory traffic, not the device, sets the cost.

**Thermodynamic computing (EC17 Part D).** The ring's product is reproduced from physis's current statistics. A time average of the state is not a current, so the TUR sets no floor on a thermodynamic solver's precision: precision is bought by $\kappa/k_BT$ and by averaging time. The relaxation scales as $\kappa(A)$ overdamped and as $\sqrt{\kappa(A)}$ underdamped.

**Boltzmann learning.** Parity needs hidden units, as the theory says. With three hidden units, one start stalled on a plateau at 0.3524 nats, near $\tfrac12\ln 2$: the likelihood with hidden units is not concave, and a probabilistic computer inherits the same plateaux.

## 6. What Was Not Built, and Why

- **The sampler of general graphical models** (factor graphs with heat-bath units). The pairwise network and the Boltzmann machine already cover what the monograph computes. A factor-graph sampler would add higher-order factors, which no claim here needs.
- **Thermodynamic sampling units** as one company reports them. Their primary figures could not be read.
- **The stochastic junction itself.** It is the spintronics family's.

## 7. The Plan of Simulators Not Yet Written

1. **Sampling of graphical models:** heat-bath updates on factor graphs, checked against exact marginals.
2. **Correlated device noise** in place of the reuse model: an Ornstein–Uhlenbeck threshold, from the junction's measured correlation time.
3. **A thermodynamic solver with fabrication error** in $A$, and its converter at the wall-plug boundary.

## 8. References

From memory, to be checked:
- Ackley, D. H., Hinton, G. E. and Sejnowski, T. J. (1985), A learning algorithm for Boltzmann machines, *Cognitive Science* 9, 147–169.
- Aifer, M. et al. (2024), Thermodynamic linear algebra, *npj Unconventional Computing* 1, 13.
- Barato, A. C. and Seifert, U. (2015), Thermodynamic uncertainty relation for biomolecular processes, *Physical Review Letters* 114, 158101.
- Borders, W. A. et al. (2019), Integer factorization using stochastic magnetic tunnel junctions, *Nature* 573, 390–393.
- Camsari, K. Y., Faria, R., Sutton, B. M. and Datta, S. (2017), Stochastic p-bits for invertible logic, *Physical Review X* 7, 031014.
- Glauber, R. J. (1963), Time-dependent statistics of the Ising model, *Journal of Mathematical Physics* 4, 294–307.
- Horowitz, M. (2014), Computing's energy problem (and what we can do about it), *ISSCC Digest*, 10–14.
- Little, W. A. (1974), The existence of persistent states in the brain, *Mathematical Biosciences* 19, 101–120.
- Peretto, P. (1984), Collective properties of neural networks: a statistical physics approach, *Biological Cybernetics* 50, 51–62.
- Sekimoto, K. (2010), *Stochastic Energetics*, Springer.
- Tieleman, T. (2008), Training restricted Boltzmann machines using approximations to the likelihood gradient, *Proceedings of ICML 2008*, 1064–1071.
