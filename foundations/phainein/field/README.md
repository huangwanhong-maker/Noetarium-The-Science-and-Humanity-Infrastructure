# field: Discrete Scalar–Gauge Field Theory on Manifestational 2-Complexes and Plural Attractor-Metric Policy Evaluation

*Status: draft (2026-11-29): Discrete Ginzburg–Landau + Wilson gauge field theory on `phainein::ir::ManifestComplex` 2-complexes, Noether relational-wealth current Hodge decomposition, and non-scalar plural attractor-metric humanist policy evaluation.*

## 1. Concepts

Urban cultural formation, relational wealth, and plural value deliberation inhabit structured spatial and institutional topologies rather than unstructured point clouds. `phainein::field` pairs two mathematically exact, pure header-only C++20 subsystems:

### Part A — Coupled Scalar–Gauge Value & Cultural Field on a 2-Complex

Given a validated manifestational 2-complex $X = (V, E, F)$ (`phainein::ir::ManifestComplex`), the field configuration consists of:

- **Matter / value-culture field** $\phi_v \in \mathbb{R}^K$ on 0-cells ($v \in V$, $K \ge 1$), e.g., $K = 2$ representing a coupled cultural/value vector such as *(Encounter/Solidarity, Quiet-Passage/Autonomy)* or complex-plane cultural phase.
- **Gauge connection** $\theta_e \in \mathbb{R}$ on 1-cells ($e \in E$), acting as block-diagonal rotations $R(\theta_e) \in \mathrm{SO}(2) \cong \mathrm{U}(1)$ on coordinate pairs $(2p, 2p+1)$ for $K \ge 2$ (leaving any trailing odd component unrotated), or as the $\mathbb{Z}_2$ link factor $\cos\theta_e$ for $K = 1$, representing cross-neighborhood or cross-tradition institutional translation and boundary friction.

The coupled Ginzburg–Landau + Wilson free-energy functional (`compute_field_energy`) is:

$$\mathcal{F}[\phi, \theta] = \sum_{e \in E} \frac{J_e}{2}\|D_e\phi\|_2^2 + \sum_{v \in V} \left(-\frac{r_v}{2}\|\phi_v\|_2^2 + \frac{u_v}{4}\|\phi_v\|_2^4 - h_v \cdot \phi_v\right) + \beta \sum_{f \in F} w_f (1 - \cos\theta_f),$$

where $D_e\phi = R(\theta_e)\phi_{\text{head}(e)} - \phi_{\text{tail}(e)}$ for $K \ge 2$ (and $\|D_e\phi\|_2^2 = \phi_{\text{tail}}^2 + \phi_{\text{head}}^2 - 2\cos(\theta_e)\phi_{\text{tail}}\phi_{\text{head}}$ for $K = 1$), $u_v > 0$, and $\theta_f = \sum_{(e,s) \in \partial f} s\,\theta_e$ is the closed cellular plaquette holonomy.

Key invariants and observables:

1. **Exact Local Gauge Invariance.** When external field bias $h_v = 0$, under arbitrary vertex gauge rotations $\phi_v \mapsto R(\alpha_v)\phi_v$ and $\theta_e \mapsto \theta_e + \alpha_{\text{tail}(e)} - \alpha_{\text{head}(e)}$ (continuous $\alpha_v \in \mathbb{R}$ for $K \ge 2$; $\alpha_v \in \{0, \pi\}$ for $K = 1$), the covariant tension $\|D_e\phi\|_2^2$, every plaquette holonomy $\theta_f$, the total free energy $\mathcal{F}[\phi, \theta]$, and (for $K \ge 2$) the Noether current $J_e^{\text{rel}}$ are invariant to machine precision ($\sim 10^{-15}$). Every call to `compute_field_energy` runs a deterministic Philox non-constant gauge self-check (`gauge_invariance_error`, `flux_gauge_invariance_error`).
2. **Domain Walls, Plaquette Frustration, and Correlation Length.** Identifies spatial cleavage walls (`domain_wall_edges`, where $\|D_e\phi\|_2^2 > \mu + \sigma$), frustrated 2-cells (`frustrated_plaquettes`, where $1 - \cos\theta_f > 0.25$), and the effective spatial correlation length (`cultural_correlation_length`) from Cauchy–Schwarz normalized graph-distance covariance decay across all connected pairs.
3. **Gauge-Invariant Noether Relational-Wealth Flux & Hodge Decomposition.** For $K \ge 2$, the antisymmetric edge 1-cochain
   $$J_e^{\text{rel}} = J_e \langle \phi_{\text{tail}(e)},\, \mathcal{J} R(\theta_e)\phi_{\text{head}(e)} \rangle = -\frac{\partial \mathcal{F}_{\text{kin}}}{\partial \theta_e}$$
   is the exact lattice $\mathrm{U}(1)$ Noether current (and $J_e^{\text{rel}} = J_e(\phi_{\text{head}} - \phi_{\text{tail}})$ for $K = 1$). Orthogonal Hodge decomposition via `phainein::rep::SpectralHodgeRep` separates unidirectional gradient extraction (`flux_gradient_share`), local reciprocal circulation around 2-cell neighborhood commons (`flux_curl_share`), and global topological circulation around non-contractible urban cycles (`flux_harmonic_share`).
4. **Overdamped Langevin & Gradient-Flow Dynamics (`evolve_urban_field`).** Integrates exact analytical gradients (`compute_field_gradients`) with calibrated thermal/cultural noise $\sqrt{2\gamma T \Delta t}\,\xi_t$ from keyed Philox streams (`calx::random::Stream`), guarantees strict monotone free-energy descent at $T = 0$, keeps `frozen_edges` bit-invariant, and measures post-burn-in order-parameter susceptibility $\chi = |V|\,\mathrm{Var}(M)$.

### Part B — Plural Attractor-Metric Humanist Policy Evaluator

`evaluate_attractor_metrics` implements sections 3.4–3.6 of *Attractors of Values and Norms Read from Language* (`development/ideas/2026-11-27-attractors-of-values-and-norms.md`) without scalar collapse:

- **Section 3.6 Anti-Manipulation Safeguard:** Any candidate policy with `targets_population_value_shift == true` is immediately refused (`admitted = false`, recorded in `refused_manipulation_ids`) and excluded from Pareto selection, bridging rankings, and the archive.
- **Ordinal Standing Order:** `Clear (2) > Arguable (1) > Unknown (0) > Untenable (-1)`. Fit outcomes remain separate from normative justification (H3).
- **Exact Pareto Undominated Set:** Product-order maximal admitted options over the vector of per-attractor standings — never summed or mass-weighted.
- **Leximin Bridging Ranking:** Admitted options standing `>= Arguable` under every attractor, ordered descending by their sorted-ascending `leximin_vector`, breaking ties by `reading_robustness` and then `id`.
- **Coverage Paired with Persistent-Minority Protection:** Normalized mass-weighted `threshold_coverage` is always paired with `untenable_persistent_minorities`, explicitly naming every attractor with `barrier_depth >= minority_persistence_floor` left `Untenable`, regardless of how small its population mass is.
- **Quality-Diversity Archive by Value-Kind:** Groups admitted options by their exact `value_kind_signature` (the `"+"`-joined IDs of attractors under which the option stands `Clear`, or `"none"`), preserving minority-serving options that scalarized selection erases.

## 2. Content

`include/phainein/field/urban_field.hpp` (`namespace phainein::field`):

| Symbol | Role |
|---|---|
| `UrbanFieldParams`, `FieldState`, `FieldGradients`, `make_field_state` | Field configuration, 0-cell matter and 1-cell gauge state, analytical gradient bundle, and complex-backed state constructor |
| `apply_gauge_transform`, `compute_field_gradients`, `FieldEnergyReport`, `compute_field_energy` | Local $\mathrm{SO}(2)$/$\mathbb{Z}_2$ vertex gauge transform, exact analytical derivatives, free-energy evaluation, domain walls, plaquette frustration, correlation length, and Hodge-decomposed Noether relational-wealth flux |
| `FieldEvolutionConfig`, `FieldEvolutionReport`, `evolve_urban_field` | Overdamped stochastic Langevin and deterministic $T = 0$ gradient-flow evolution with bit-invariant `frozen_edges` and post-burn-in susceptibility |
| `standing_rank`, `ValueAttractorSpec`, `PolicyOptionProfile`, `AttractorMetricConfig`, `OptionEvaluation`, `AttractorPolicyReport`, `evaluate_attractor_metrics` | Section 3.4–3.6 plural attractor-metric humanist policy evaluator (anti-manipulation guard, exact Pareto set, leximin bridging, persistent-minority protection, and Quality-Diversity value-kind archive) |

## 3. Checks

`check_field` (37 checks, verified under `g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror`):

- Exact local $\mathrm{SO}(2)$ gauge invariance of total free energy, plaquette holonomies, and Noether relational-wealth current for $K = 2$ and odd $K = 3$ ($< 10^{-12}$), and exact local $\mathbb{Z}_2$ gauge invariance for $K = 1$ ($< 10^{-12}$).
- Exact central finite-difference verification of analytical gradients $\nabla_{\phi_v}\mathcal{F}$ and $\partial_{\theta_e}\mathcal{F}$ for $K = 1, 2, 3$ (including self-loops and non-zero $h_v$, error $< 10^{-7}$), plus exact Noether identity $-\partial_{\theta_e}\mathcal{F}_{\text{kin}} = J_e^{\text{rel}}$ ($< 10^{-12}$).
- Deterministic $T = 0$ monotone gradient-flow descent converging to exact symmetry-broken radius $\|\phi^*\| = \sqrt{r/u}$ and ground-state energy $V(-r^2 / (4u))$, plus single-well homogenization ($r < 0 \implies \phi^* = 0$).
- Strict bit-invariance of `frozen_edges` alongside Wilson plaquette relaxation of unfrozen links, and bit-reproducible thermal Langevin susceptibility increasing with $T$.
- Two-neighborhood cultural cleavage detection (exact bridge `domain_wall_edges` and frustrated boundary plaquette), spatial correlation length ordering (`uniform == diameter > two-domain > alternating == 0`), and exact three-way Hodge decomposition of Noether flux across pure curl (filled commons vortex), pure harmonic (unfilled urban ring), pure gradient (tree transfer for $K = 1, 2$), and mixed topology.
- Plural attractor-metric evaluator: section 3.6 manipulation refusal, exact product-order Pareto front, leximin bridging ranking with robustness tie-breaking, explicit naming of small persistent minorities (`mass = 0.04, depth = 1.8`) while excluding shallow minorities (`depth = 0.2`), Quality-Diversity archive preservation of minority niche `"A3"`, and strict input validation refusals.

## 4. Dependencies

- `phainein::ir` (`ManifestComplex`, `Standing`)
- `phainein::rep` (`SpectralHodgeRep`)
- `calx::random` (`Stream`)
- Pure header-only C++20; zero file, console, or network I/O inside headers.

## 5. References

- Huang, W. (2026), *Values Formed In History*, discussion paper (`docs/reports/2026-11-27-humanist-evolutionary-decision/`).
- Noetarium seed note (2026-11-27), *Attractors of Values and Norms Read from Language* (`development/ideas/2026-11-27-attractors-of-values-and-norms.md`, §§3.4–3.6).
- Wilson, K. G. (1974), Confinement of quarks, *Physical Review D* 10(8), 2445–2459.
- Lim, L.-H. (2020), Hodge Laplacians on graphs, *SIAM Review* 62(3), 685–715.
