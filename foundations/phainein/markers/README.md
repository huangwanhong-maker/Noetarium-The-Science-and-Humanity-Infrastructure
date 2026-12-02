# markers: Model-Free System Markers from Observable Spacetime Events

*Status: draft (2026-11-29): Method 3 of `phainein` — model-free diagnostics of dynamical attraction, non-equilibrium circulation, shock recovery, cross-context invariance, plural-reading standing, and humanist anti-manipulation safeguards.*

## 1. Concepts

Empirical records of agents, communities, or socio-technical systems arrive as spacetime trajectories $(t, s, c, x, u)$ rather than equations of motion. Imposing a single surrogate law too early risks baking the analyst's inductive bias into every subsequent verdict. `markers` extracts model-free dynamical evidence directly from observable trajectories while enforcing the five identification conditions **I1–I5** and humanist safeguards **H7** and **§3.6** (*Values Formed In History*, Huang 2026; *Attractors of Values and Norms Read from Language*, 2026-11-27).

Four epistemic distinctions govern the module:

1. **Composition versus attraction (I1).** A multimodal cross-sectional density $p_s(x)$ cannot distinguish genuine dynamical attraction from a static mixture of fixed subpopulations under zero drift. `markers` reports cross-sectional modes as empirical wells and tests attraction longitudinally on same-subject trajectories via inward restoring drift toward each well center, guarded by non-overlapping lagged drift $(x_{t+2} - x_{t+1}) \cdot (\mu_W - x_t)$ so neither zero-drift diffusion nor i.i.d. measurement noise around fixed traits produces false confirmation.
2. **Landscape versus circulation (I2).** The stationary landscape $U = -\log(p_s + \varepsilon)$ leaves solenoidal probability currents undetermined (Wang 2015). From longitudinal same-subject transitions on a 1D or 2D state partition (`dim >= 2`), the module constructs the empirical Markov transition matrix $P_{ij}$, solves for its stationary distribution $\pi$, and measures exact detailed-balance breaking via the entropy production rate $\dot{\Sigma}$ and the current-to-traffic ratio (`flux_to_gradient_ratio`).
3. **Plural readings (I3).** Because an estimated attractor moves with the reading $\kappa$, standing is evaluated over the union of admissible readings: `Clear` if every admissible reading finds the attractor, `Arguable` if only some do (with every dissenting pivot reading explicitly named), and `Untenable` otherwise.
4. **Humanist anti-manipulation guard (§3.6, H7 / I4).** Attractors describe what subjects hold and return to; decision variables must remain options of plan or policy. Any search objective that targets a shift in a population's values or consumes unmarked post-decision records is refused by a constitutional check.

*Rationale.* Keeping model-free diagnostics independent of surrogate fitting (`generativity`) allows falsification of dynamical claims before committing to parametric hypotheses, and ensures that safeguards apply uniformly regardless of downstream search or modelling choices.

*Caveat.* Finite-sample Markov partitions suffer from rare boundary transitions; `analyze_landscape_and_flux` uses a Jeffreys half-count floor $\max(\varepsilon, 0.5 / N_{\text{trans}})$ inside the entropy-production logarithm to prevent single-count boundary edges from mimicking circulation.

## 2. Content

`include/phainein/markers/system_markers.hpp` (`namespace phainein::markers`):

| Symbol | Role |
|---|---|
| `SpacetimeSample`, `SpacetimeStream`, `validate_stream` | Core spacetime trajectory container with subject, context, forcing, and `under_decision` marks; validates uniform positive dimension and finiteness |
| `ShockEvent`, `ShockRecoveryReport`, `detect_shock_recovery` | Detects exogenous jumps exceeding $\max(\text{floor}, \text{median} + \sigma \cdot \text{sd}_{\text{robust}})$, tracks post-shock contraction rate $\lambda_{\text{rec}}$, return fidelity $\in [0, 1]$, permanent hysteresis residual, and positive/negative recovery asymmetry |
| `EmpiricalWell`, `LandscapeFluxReport`, `analyze_landscape_and_flux` | Computes smoothed 1D stationary potential $U = -\log(p_s + \varepsilon)$, Kramers-style barrier depth $\Delta U$, empirical Markov chain (2D grid when `dim >= 2`), entropy production rate $\dot{\Sigma}$, flux-to-gradient ratio, and I1 longitudinal attraction confirmation |
| `ContextInvarianceReport`, `measure_cross_context_invariance` | Compares between-context centroid variance against pooled within-context variance (`invariance_score = 1 / (1 + V_between / (V_within + eps))`) to distinguish deep cross-context attractors from context-specific mimicry |
| `AttractorStanding`, `ReadingAttractorEstimate`, `PluralReadingUnionReport`, `evaluate_plural_reading_union` | Evaluates I3 standing (`Clear`, `Arguable`, `Untenable`) across admissible readings and records dissenting pivot readings and depth bounds |
| `SearchObjectiveSpec`, `SafeguardVerdict`, `check_anti_manipulation_guard` | Constitutional §3.6 and H7 / I4 check refusing objectives that target population value shift, consume unmarked post-decision records, or fail to optimize policy options |

## 3. Checks

`check_markers` (22 checks): stream validation and error refusals; I1 separation of a static bimodal mixture (two empirical modes, attraction unconfirmed) from a double-well Langevin trajectory with matching modes (attraction confirmed with positive inward drift in both wells); I2 separation of a 2D reversible gradient well (low entropy production and low flux ratio) from a 2D circulating value cycle (high entropy production and high rotational flux ratio); shock detection, analytical contraction rate recovery ($\lambda = 0.60$), asymmetric well recovery speed contrast, and bistable saddle-crossing hysteresis residual; cross-context invariance for shared versus shifted centroids across four contexts; I3 `Clear`, `Arguable` (exact dissenting pivot named), and `Untenable` standings; and §3.6 / H7 guard admissions and refusals.

## 4. Dependencies

- `calx::linalg` (`Matrix`, `Rectangular`)
- `tyche::descriptive` (`mean`, `standard_deviation`, `median`, `interquartile_range`)
- Pure header-only C++20; zero console, file, or network I/O inside headers.

## 5. References

- Claidière, N., Scott-Phillips, T. C. and Sperber, D. (2014), How Darwinian is cultural evolution?, *Phil. Trans. R. Soc. B* 369, 20130368.
- Huang, W. (2026), *Humanist Evolutionary Evidence-Based Policymaking and Justice*, DOI 10.17613/t6kkr-mgm86.
- Huang, W. (2026), *Values Formed In History*, discussion paper (`docs/reports/2026-11-27-humanist-evolutionary-decision/`).
- Kramers, H. A. (1940), Brownian motion in a field of force and the diffusion model of chemical reactions, *Physica* 7(4), 284–304.
- Wang, J. (2015), Landscape and flux theory of non-equilibrium dynamical systems with application to biology, *Advances in Physics* 64(1), 1–137.

## 6. Open Questions

1. Extending empirical Markov flux partitioning beyond two coordinates via adaptive k-means or Voronoi cells when state spaces have moderate dimension ($d \in [3, 12]$).
2. Design-weighted basin masses (`peira::surveys`) when observation sampling probabilities vary across subpopulations (§3.6).
