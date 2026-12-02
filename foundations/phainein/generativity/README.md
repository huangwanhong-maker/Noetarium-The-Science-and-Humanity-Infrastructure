# generativity: Multi-Surrogate Reconstruction and Active Oracle Perturbation Tomography

*Status: draft (2026-11-29): Methods 1 and 2 of `phainein` — partial-identification equivalence classes of rival generator families, active discriminating probe synthesis, and reproducible black-box perturbation tomography.*

## 1. Concepts

Passive observation of a dynamical system often underdetermines its underlying generative law (**I5: Equal Manifestations**): two distinct mechanisms can generate indistinguishable trajectories inside a single basin while diverging sharply under off-orbit perturbation. Conversely, when policy decisions enter future records (**I4 / H7: Self-Confirmation**), an unforced model absorbs the decision's forcing and hallucinates endogenous stability.

`generativity` addresses both limits through two complementary methods:

1. **Method 1 — Multi-Surrogate Alignment and Partial Identification (`reconstruct_generativity`).** Five rival generator families are fitted via ridge-regularized Householder QR least squares (`calx::linalg::least_squares`) on the chronological first 75% of same-subject transitions and evaluated out-of-sample on the final 25%:
   - `ZeroDriftStaticMixture` ($v = 0$, the I1 static mixture null);
   - `LinearRestoringWell` ($v_j = c_j - k_j x_j$);
   - `DoubleWellPotential` ($v_j = c_{j,0} + c_{j,1} x_j + c_{j,2} x_j^2 + c_{j,3} x_j^3$);
   - `NonEquilibriumLandscapeFlux` ($v = b + (S + \Omega) x$ with $S = \tfrac{1}{2}(A + A^\top)$ gradient and $\Omega = \tfrac{1}{2}(A - A^\top)$ solenoidal flux; I2);
   - `ForcedSelfConfirmingDrift` ($v_j = c_j - k_j x_j + \beta_j u_t$, separating unforced restoring drift $k_j$ from decision forcing $\beta_j$; I4 / H7).
   All eligible families within the holdout equivalence tolerance form the consistent equivalence class $\mathcal{G}_{\text{cons}}$. When $|\mathcal{G}_{\text{cons}}| \ge 2$, the status is reported honestly as `UnderdeterminedEqualManifestations`, and a deterministic off-orbit search synthesizes `(probe_state, perturbation_delta)` maximizing predicted divergence $\|f_a(x + \delta) - f_b(x + \delta)\|_2$ between the top two rival generators.

2. **Method 2 — Active Oracle Perturbation Tomography (`probe_attractor_oracle`).** When an interactive black-box `StepOracle` is available, deterministic Philox streams (`calx::random::Stream`) execute five structured experiments:
   - a spherical basin-stability sweep measuring return fraction and critical escape radius;
   - a small-perturbation contraction-rate estimate;
   - a quasi-static hysteresis loop ($0 \to +F_{\max} \to 0$ along `probe_a`) measuring hysteresis area and permanent latching;
   - a non-commutative commutator test $[T_A, T_B] = \|x_{AB} - x_{BA}\|_2$ detecting order-dependent framing dynamics;
   - a scaffolding fading test (`scaffolding_strength`: $1.0 \to 0.0$) cleanly separating `DeepGenerativeAttractor` (high retention without scaffolding) from `ThinComplianceAttractor` (collapses when scaffolding fades), `MetastableBistableAttractor` (hysteresis or latching), and `UnstableOrDrift`.

*Rationale.* Pairing augmented Householder QR regularization with chronological holdout prevents ill-conditioned Vandermonde columns on narrow orbits from exploding out of sample, preserving honest equivalence classes under I5.

*Remark.* Every stochastic direction in `probe_attractor_oracle` is drawn from keyed Philox4x32-10 streams with domain-separated stream identifiers, guaranteeing bit-for-bit reproducibility across runs and platforms.

## 2. Content

`include/phainein/generativity/reconstruction.hpp` (`namespace phainein::generativity`):

| Symbol | Role |
|---|---|
| `GeneratorFamily`, `family_name`, `FittedSurrogate` | Five competing surrogate families, fitted parameter vectors, train/holdout RMSE, parsimony score, and admissibility flag |
| `IdentifiabilityStatus`, `identifiability_status_name`, `DiscriminatingProbe`, `GenerativityReport`, `reconstruct_generativity` | Chronological 75/25 multi-surrogate alignment, $\mathcal{G}_{\text{cons}}$ equivalence class construction, I4 unforced/forcing separation, and I5 off-orbit probe synthesis |
| `StepOracle`, `OracleProbeConfig`, `AttractorClass`, `attractor_class_name`, `OracleTomographyReport`, `probe_attractor_oracle` | Active black-box perturbation tomography: basin sweep, escape radius, contraction rate, hysteresis area, latching, commutator $[T_A, T_B]$, and scaffolding fading classification |

## 3. Checks

`check_generativity` (26 checks): I5 passive single-well orbit yielding `UnderdeterminedEqualManifestations` with both `LinearRestoringWell` and `DoubleWellPotential` admissible and a valid off-orbit discriminating probe; global double-well unique identification recovering $c_1 = 1, c_3 = -1$; I1 static mixture identification; I2 2D circulating system uniquely identifying `NonEquilibriumLandscapeFlux` and exact $\|\Omega\|_F = 2\sqrt{2}$; I4 / H7 forced trajectory uniquely identifying `ForcedSelfConfirmingDrift` and accurately recovering $k = 0.35$ and $\beta = 1.25$ while outperforming naive linear regression on holdout; active oracle tomography classifying deep single-well (with exact contraction rate $-\ln 0.6$ and bit-reproducibility), thin compliance (retains at $s = 1$, collapses at $s = 0$), bistable double-well (large hysteresis area, permanent latch, exact critical escape radius $r_{\text{esc}} = 1.0$), unstable drift, and non-commutative versus commuting 2D value-framing commutators; plus invalid configuration refusals.

## 4. Dependencies

- `phainein::markers` (`SpacetimeStream`, `validate_stream`)
- `calx::linalg` (`Matrix`, `Rectangular`, `qr`, `least_squares`)
- `calx::random` (`Stream`)
- Pure header-only C++20; zero console, file, or network I/O inside headers.

## 5. References

- Golub, G. H. and Van Loan, C. F. (2013), *Matrix Computations*, 4th ed., Johns Hopkins University Press, Algorithms 5.1.1 and 5.4.1.
- Huang, W. (2026), *Values Formed In History*, discussion paper (`docs/reports/2026-11-27-humanist-evolutionary-decision/`).
- Menck, P. J., Heitzig, J., Marwan, N. and Kurths, J. (2013), How basin stability complements the linear-stability paradigm, *Nature Physics* 9, 89–92.
- Perez, J. et al. (2024), When LLMs play the telephone game: cultural attractors as conceptual tools to evaluate LLMs in multi-turn settings, *ICLR 2025*.
- Wang, J. (2015), Landscape and flux theory of non-equilibrium dynamical systems with application to biology, *Advances in Physics* 64(1), 1–137.

## 6. Open Questions

1. Sequential active experimental design: feeding the executed result of `recommended_probe` back into `reconstruct_generativity` to shrink $\mathcal{G}_{\text{cons}}$ iteratively until unique identification or budget exhaustion.
2. Coupled multi-dimensional polynomial and radial-basis surrogates for high-dimensional simplex charts ($\Delta^{K-1}$ in isometric log-ratio coordinates).
