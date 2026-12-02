# phainein::rep

Representation Theory (*表现论*) layer for `phainein::ir::ManifestComplex`: pluggable functors satisfying the C++20 `Representation` concept, each paired with an explicit `LossManifest` declaring what structural properties are preserved versus coarsened or discarded.

## Built-in Representations

1. **`GaugeFieldRep`** — Live `physis::gauge::GaugeField` (`Z2`, `ZN`, `U1`) over `complex.to_cw()`, computing per-face holonomy traces and class angles, weighted Wilson action $S[U]$, mean plaquette, frustration indices/ratio, and deterministic non-trivial vertex gauge-transformation invariance error $|S[U^g] - S[U]|$.
2. **`EpistemicLatticeRep`** — Non-scalar epistemic evaluation: monotone meet-semilattice grade propagation ($C < B < A$) across shared carrier edges, worst vintage lag $\tau_G$, shared-origin equivalence clustering, Care-Ethics Deontic Scope Firewall auditing (`IntimateIdentity` and coercive `UnconditionalFloor` vetoes vs. admissible `VoluntaryPool` / `PublicInfrastructure`), and 4-valued Cautious Union Standing.
3. **`SpectralHodgeRep`** — Exact cellular boundary matrices $\partial_1, \partial_2$ with $\|\partial_1 \partial_2\|_F = 0$, discrete Hodge Laplacians $L_0, L_1, L_2$, harmonic kernel dimensions matching Betti numbers, and exact orthogonal Gradient + Curl + Harmonic decomposition of edge 1-cochains via `calx::linalg::qr`.
4. **`ChartProjectionRep`** — Ordered coordinate projections (`Euclidean`, `SimplexILR` via Egozcue orthonormal Helmert basis, and 4-valued `StandingVector` simplex).
5. **`RepresentationRegistry`** — Extensible multi-representation hub pre-populated with `"gauge_z2"`, `"gauge_u1"`, `"epistemic_lattice"`, `"spectral_hodge"`, and `"chart_projection"`.
