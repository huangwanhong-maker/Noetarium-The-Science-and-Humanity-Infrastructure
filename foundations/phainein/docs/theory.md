# Theory of phainein: GR Manifestational IR, Representation Theory, and Bulk–Boundary Duality

*Status: draft (2026-11-29).* `phainein` (*φαίνειν*, to make manifest) formalizes how relational events become manifest as typed 2-dimensional CW complexes, how distinct mathematical and epistemic lenses act on those complexes with explicit loss accounting, and how existing Noetarium foundations compile into this intermediate representation without upstream refactoring.

## 1. The GR Manifestational Intermediate Representation (`phainein::ir`)

A **ManifestComplex** $\mathcal{E} = (V, E, F; \partial, \tau)$ is a finite oriented 2-dimensional CW complex enriched with relational, epistemic, provenance, and deontic annotations:

- **0-cells (`Occasion`):** discrete actual occasions $v \in V$ stamped with time $t(v)$, locus, kind, and open-boundary marker $v \in \partial V$.
- **1-cells (`WorldlineEdge`):** directed carrier worldlines $e = (u \to v) \in E$ carrying carrier identity, provenance `origin_id`, scalar weight $w_e$, and parallel-transport phase $\theta_e \in \mathbb{R}$.
- **2-cells (`RelationalFace`):** oriented faces $f \in F$ attached along closed edge words $W_f = (e_1^{\sigma_1}, \dots, e_k^{\sigma_k})$ starting and ending at `base(f)`.

Every 2-cell belongs to exactly one of three pure Generalized Relational Theory (GRT) primitive kinds:
1. **`Coupling`:** an observational, causal, or interpretive relation linking occasions and carriers.
2. **`Stabilization`:** an independent corroboration, custody, or replication face anchoring couplings; a `Coupling` face is *unstabilized* if it shares no vertex and no edge with any `Stabilization` face.
3. **`BoundaryExclusion`:** an explicit structural absence or exclusion (`SilentGap`, `DefeatedRival`, `DeonticFence`, `PartialIdBound`), ensuring missing channels and normative boundaries remain first-class topological objects rather than silent omissions.

### Topological Integrity & Evolutionary Local Moves

Forgetting annotations yields a lossless projection $\pi_{\mathrm{CW}}(\mathcal{E}) \in \mathrm{CWComplex}$ (`morphe::topology`), guaranteeing exact cellular boundary closure $\partial_1 \partial_2 = 0$, Euler characteristic $\chi(\mathcal{E}) = |V| - |E| + |F|$, and integral homology Betti numbers $\beta_k(\mathcal{E}) = \mathrm{rank}\,H_k(\mathcal{E}; \mathbb{Z})$.

Local generative evolution preserves CW well-formedness:
- **`split_face` (cellular 2-cell subdivision):** given two distinct boundary vertices $a, b$ of a face $f$ with cyclic boundary arcs $P_{a \to b}$ and $P_{b \to a}$, inserting an interior chord $c : a \to b$ replaces $f$ with two closed oriented faces $f_L = P_{a \to b} \cdot c^{-1}$ and $f_R = P_{b \to a} \cdot c$, satisfying
  $$\partial_2 f_L + \partial_2 f_R = \partial_2 f, \qquad \Delta\chi = 0 - 1 + 1 = 0.$$
- **`flip_face_annotation`:** mutates epistemic grade, spin polarity, or standing on a face while invalidating and recomputing the canonical SHA-256 fixity digest (`archeion::fixity::sha256_hex`).
- **`glue` (topological identification):** identifies declared occasion pairs $(v_a \sim v_b)$ across two complexes $\mathcal{E}_1, \mathcal{E}_2$, obeying $\chi(\mathcal{E}_1 \cup_K \mathcal{E}_2) = \chi(\mathcal{E}_1) + \chi(\mathcal{E}_2) - |K|$ and turning multi-point identifications into genuine 1-cycles ($\Delta\beta_1 \ge 1$) while surfacing shared `origin_id` overlaps across glued snowflakes.

### Bulk–Boundary Duality (`ManifestBoundary`)

An event's interior bulk can undergo local refinement (`split_face`), corroboration, or gauge re-parameterization while presenting a stable operational readout on its open boundary $\partial\mathcal{E}$: boundary occasions and edges, meet-semilattice aggregate grade, cautious standing, worst-case vintage lag $\tau_G$, stabilized coupling fraction, silent-gap indicator, deontic hygiene flag, and a canonical SHA-256 boundary digest.

## 2. Representation Theory (`phainein::rep`)

A **representation** is a pure functor $R : \mathrm{ManifestComplex} \to \mathcal{A}$ into a declared algebraic, geometric, epistemic, or coordinate target $\mathcal{A}$, paired with a mandatory **`LossManifest`** enumerating every invariant preserved and every distinction coarsened or discarded (`reversible = true/false`).

### 2.1 Lattice Gauge Representation (`GaugeFieldRep`)

Using `physis::gauge::GaugeField` directly on $\pi_{\mathrm{CW}}(\mathcal{E})$ for $G \in \{\mathbb{Z}_2, \mathbb{Z}_N, \mathrm{U}(1)\}$, each edge phase $\theta_e$ maps to a link element $U_e \in G$ and each face $f$ acquires holonomy $U_f = \prod_{(e, \sigma) \in W_f} U_e^{\sigma}$ and weighted Wilson action
$$S[U] = \beta \sum_{f \in F} w_f \left(1 - \frac{\mathrm{Re}\,\mathrm{tr}\,U_f}{N}\right).$$
A face is *frustrated* whenever $\mathrm{Re}\,\mathrm{tr}\,U_f / N < 1 - 10^{-6}$. Every evaluation self-verifies exact local gauge invariance under a deterministic non-trivial vertex gauge transform $U_e \mapsto g_{\mathrm{tail}(e)} U_e g_{\mathrm{head}(e)}^{-1}$, checking $|S[U^g] - S[U]| = 0$ and per-plaquette trace invariance.

### 2.2 Epistemic Meet-Semilattice & Care-Ethics Deontic Firewall (`EpistemicLatticeRep`)

Epistemic integrity is evaluated strictly without scalar collapse:
- **Monotone Meet Propagation:** over the meet-semilattice $(C < B < A, \wedge)$, whenever a non-exclusion face $f_1$ shares a carrier edge or `carrier_id` with a downstream/simultaneous face $f_2$ ($t_{\min}(f_1) \le t_{\min}(f_2)$), fixed-point propagation enforces $g_{\mathrm{eff}}(f_2) \le g_{\mathrm{eff}}(f_1) \wedge g_{\mathrm{decl}}(f_2)$.
- **Origin Independence:** union-find over shared non-empty `origin_id`s groups double-counted faces into equivalence clusters and counts genuinely independent origin classes.
- **Care-Ethics Deontic Scope Firewall:** any face with `scope == IntimateIdentity`, or any `Conflict`/`BoundaryExclusion` sanctioning an `UnconditionalFloor`, triggers an audited `DeonticViolation` and constitutional `Untenable` floor veto, strictly separated from admissible conflicts in `PublicInfrastructure` or `VoluntaryPool` (`Support` + `Conflict` $\to$ `Arguable`; stabilized unanimous `Support` $\to$ `Clear`).

### 2.3 Discrete Cellular Hodge Representation (`SpectralHodgeRep`)

From the real cellular boundary matrices $\partial_1 \in \mathbb{R}^{|V| \times |E|}$ and $\partial_2 \in \mathbb{R}^{|E| \times |F|}$ satisfying $\|\partial_1 \partial_2\|_F = 0$, the discrete Hodge Laplacians are
$$L_0 = \partial_1 \partial_1^\top, \qquad L_1 = \partial_1^\top \partial_1 + \partial_2 \partial_2^\top, \qquad L_2 = \partial_2^\top \partial_2.$$
By the discrete Hodge theorem, $\dim \ker L_k = \beta_k(\mathcal{E}; \mathbb{R})$ for $k = 0, 1, 2$, and every edge 1-cochain $w \in \mathbb{R}^{|E|}$ admits an exact orthogonal decomposition
$$w = w_{\mathrm{grad}} + w_{\mathrm{curl}} + w_{\mathrm{harm}} \in \mathrm{im}(\partial_1^\top) \oplus^\perp \mathrm{im}(\partial_2) \oplus^\perp \ker(L_1),$$
computed via Householder QR least squares (`calx::linalg::qr`), conserving $\|w_{\mathrm{grad}}\|_2^2 + \|w_{\mathrm{curl}}\|_2^2 + \|w_{\mathrm{harm}}\|_2^2 = \|w\|_2^2$.

### 2.4 Coordinate Chart Projections (`ChartProjectionRep`)

For downstream time-series markers and generativity engines, `ChartProjectionRep` projects time-ordered occasions into:
- **`Euclidean`** ($\mathbb{R}^4$: incident weight, mean transport phase, mean grade, stabilization balance),
- **`SimplexILR`** ($\mathbb{R}^2$: Egozcue orthonormal Helmert Isometric Log-Ratio transform of positive face-kind shares, preserving exact Aitchison distance $d_A(p, q) = \|\mathrm{ilr}(p) - \mathrm{ilr}(q)\|_2$),
- **`StandingVector`** ($\Delta^3$: normalized 4-valued shares over `Clear`, `Arguable`, `Untenable`, `Unknown`).

## 3. Optional Compilation & Cross-Representation Translation (`phainein::compile`)

- **Evidence Snowflakes (`compile_evidence_snowflake`):** lowers structured sightings, expected-channel absences (`SilentGap`), corroboration/custody stabilizations, and interpretive readings into closed 3-primitive triangles around an event–claim spine; channel conflicts, opposing readings, and silent gaps acquire $\pi$ transport phase (immediately detectable as frustrated $\mathbb{Z}_2$ plaquettes), while constitutionally barred scopes compile to `BoundaryExclusion(DeonticFence)`.
- **Syntaxis Foams (`compile_foam`):** lowers live `syntaxis::foams::Foam` complexes into `ManifestComplex` via exact CW isomorphism ($\chi_{\mathrm{IR}} = \chi_{\mathrm{foam}}$, identical Betti numbers).
- **Non-Commutative Perturbation Probes (`compile_perturbation_loop`):** lowers a perturbation quartet ($x_0 \xrightarrow{A} x_A \xrightarrow{B} x_{AB}$ vs. $x_0 \xrightarrow{B} x_B \xrightarrow{A} x_{BA}$) plus hysteresis edge into a 2-cell whose $\mathrm{U}(1)$ holonomy angle is
  $$\theta = \pi \cdot \min\!\left(1,\; \frac{\|x_{AB} - x_{BA}\|_2}{\mathrm{scale}}\right),$$
  establishing the exact equivalence $\|x_{AB} - x_{BA}\|_2 = 0 \iff \mathrm{Re}\,\mathrm{tr}\,U_f = +1$.
- **Explicit Translators:** `translate_epistemic_to_gauge` maps epistemic conflict and grade ordering ($A > B > C$) into gauge phases and Wilson face couplings while emitting an honest `LossManifest` naming lost vintage lag $\tau_G$, standing labels, origin clusters, and deontic semantics; `translate_complex_to_chart` bridges directly into `phainein::markers` and `phainein::generativity`.
