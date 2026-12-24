/-!
# Noetarium.SNN.EventIdentifiabilityAtlas

Standalone pure-`Init` Lean 4.36.0 formalization (`zero sorry`, standard axioms only,
`-D autoImplicit=false -D relaxedAutoImplicit=false`) of the Four-Boundary
Event-to-Dynamics Identifiability Atlas:

1. **Exact Rational Arithmetic (`Frac`) & General Observational Equivalence:**
   - Exact unreduced rational fractions `num / den` (`0 < den`) with algebraic order,
     field operations, and monotonicity laws;
   - Observation maps `ObsMap`, observational equivalence `ObsEq`, equivalence-class
     identifiability `Identifiable`, and post-processing coarsening monotonicity;
   - Witness-pair `NonIdentifiabilityCertificate` soundness, impossibility of exact
     point decoders, universal randomized `1/2` minimax error lower bound, universal
     metric `Δ/2` minimax error lower bound, and finite binary-menu separation margin.

2. **Boundary 1 (Sampling & Precision-Horizon Blindness):**
   - Memmesheimer--Timme stability-reversal witness: distinct delayed/threshold models
     with opposite stability signs (`|λ_s| < 1` vs. `|λ_u| > 1`) generating identical
     unperturbed discrete event rasters (`NonIdentifiabilityCertificate`);
   - Nearest-tick quantization horizon blindness under micro-perturbations;
   - Exact rational two-pulse effective-state-dimension witness: universal proof that
     every 1D state factorization yields `det J = 0`, paired with a constructive 2D
     leaky-integrator Jacobian satisfying `det J ≠ 0`.

3. **Boundary 2 (Unmarked Interior-Cycle Blindness & Active Boundary Probes):**
   - Concrete `3 × 3` integer linear dynamical systems partitioning boundary and hidden
     interior states: passive boundary readout invariance of a hidden interior cycle
     for all time steps `t : Nat` (`NonIdentifiabilityCertificate`);
   - Active boundary-probe impulse separation restoring cycle identifiability;
   - Silent tensor-factor spectral-gap obstruction (`min(g, 2a)` invisibility).

4. **Boundary 3 (Gauge-Equivalent Lindblad Unravelings & Latent Diffeomorphisms):**
   - Exact `2 × 2` Gaussian-integer (`ℤ[i]`) complex matrix algebra and GKSL Lindblad
     dissipator `2 D[L](ρ) = 2 L ρ L† - L† L ρ - ρ L† L`;
   - Universal trace preservation `Tr(2 D[L](ρ)) = 0`;
   - Universal phase-gauge invariance (`L ↦ u L`, `|u|² = 1`) for dissipator and click rates;
   - Explicit Hadamard-mixed unraveling witness `(L_0, L_1)` vs. `(L_+, L_-)` proving
     identical summed dissipators and total click rates alongside distinct marked-channel
     click probabilities;
   - Universal `2 × 2` similarity-transform (`GL(2)`) latent-coordinate non-identifiability
     alongside exact coordinate-free invariant recovery (`Tr(S A S⁻¹) = Tr(A)` and
     `det(S A S⁻¹) = det(A)`).

5. **Boundary 4a (Recording-vs.-Mechanism Confounding & Dual-Archive Capture--Recapture):**
   - Universal single-archive rate-completeness symmetry (`λ · η = (λ/c) · (c·η)`) and
     constructive witness (`(1000, 2/10)` vs. `(500, 4/10)`);
   - Universal independent dual-archive Lincoln--Petersen exactness `(E1 · E2) / E12 ≈ λ`;
   - Universal copying-archive downward-bias inequality (`p12 = p1·p2 + δ`, `δ > 0`)
     and exact fractional attenuation ratio;
   - Universal negative-dependence upward-bias inequality (`p12 = p1·p2 - δ`, `δ > 0`).

6. **Boundary 4b (Behavioural Structural Index `K_ρ(ε)` & Nested-Reset Changepoints):**
   - Myhill--Nerode exact and `ε`-approximate post-reset behavioral equivalences;
   - Constructive finite post-reset quotient count `countClasses`;
   - Realization invariance (`ObsEq → K_ρ(M1) = K_ρ(M2)`) and state-count lower bound;
   - Universal **Nested-Reset Monotonicity Theorem** (`ρ₂` coarsens `ρ₁` `→ K_{ρ₂} ≤ K_{ρ₁}`);
   - Exact separation of stationary transient hidden-state excursion (`ΔK_ρ = 0`) from
     genuine structural-law rewiring (`K_ρ` strict increase).

7. **Composite Atlas Master Soundness Theorem.**
-/

namespace Noetarium.SNN.EventIdentifiabilityAtlas

/-! ## Section 1: Exact Rational Arithmetic (`Frac`) & Observational Equivalence -/

/-- Exact rational fraction `num / den` with certified positive integer denominator. -/
structure Frac where
  num : Int
  den : Int
  den_pos : 0 < den
deriving Repr

namespace Frac

def zero : Frac := ⟨0, 1, by omega⟩
def one : Frac := ⟨1, 1, by omega⟩
def half : Frac := ⟨1, 2, by omega⟩
def ofInt (z : Int) : Frac := ⟨z, 1, by omega⟩
def mkPos (n d : Int) (hd : 0 < d) : Frac := ⟨n, d, hd⟩

def eqv (a b : Frac) : Prop := a.num * b.den = b.num * a.den
def le (a b : Frac) : Prop := a.num * b.den ≤ b.num * a.den
def lt (a b : Frac) : Prop := a.num * b.den < b.num * a.den

infix:50 " ≈q " => eqv
infix:50 " ≤q " => le
infix:50 " <q " => lt

def add (a b : Frac) : Frac :=
  ⟨a.num * b.den + b.num * a.den, a.den * b.den, Int.mul_pos a.den_pos b.den_pos⟩

def neg (a : Frac) : Frac :=
  ⟨-a.num, a.den, a.den_pos⟩

def sub (a b : Frac) : Frac :=
  add a (neg b)

def mul (a b : Frac) : Frac :=
  ⟨a.num * b.num, a.den * b.den, Int.mul_pos a.den_pos b.den_pos⟩

/-- Exact division by a strictly positive fraction. -/
def divPos (a b : Frac) (hb : 0 < b.num) : Frac :=
  ⟨a.num * b.den, a.den * b.num, Int.mul_pos a.den_pos hb⟩

def maxF (a b : Frac) : Frac :=
  if a.num * b.den ≥ b.num * a.den then a else b

theorem eqv_refl (a : Frac) : a ≈q a := rfl

theorem eqv_symm {a b : Frac} (h : a ≈q b) : b ≈q a := h.symm

theorem eqv_trans {a b c : Frac} (h1 : a ≈q b) (h2 : b ≈q c) : a ≈q c := by
  unfold eqv at *
  have hden : b.den ≠ 0 := Int.ne_of_gt b.den_pos
  have hmul : (a.num * c.den) * b.den = (c.num * a.den) * b.den := by
    calc (a.num * c.den) * b.den
        = (a.num * b.den) * c.den := by
          rw [Int.mul_assoc, Int.mul_comm c.den b.den, ← Int.mul_assoc]
      _ = (b.num * a.den) * c.den := by rw [h1]
      _ = (b.num * c.den) * a.den := by
          rw [Int.mul_assoc, Int.mul_comm a.den c.den, ← Int.mul_assoc]
      _ = (c.num * b.den) * a.den := by rw [h2]
      _ = (c.num * a.den) * b.den := by
          rw [Int.mul_assoc, Int.mul_comm b.den a.den, ← Int.mul_assoc]
  exact Int.eq_of_mul_eq_mul_right hden hmul

theorem le_refl (a : Frac) : a ≤q a := Int.le_refl _

theorem le_of_eqv {a b : Frac} (h : a ≈q b) : a ≤q b := by
  unfold le eqv at *
  omega

/-- Theorem 1 (Half-Sum Max Lower Bound):
    If `a + b ≥ c`, then `2 * max(a, b) ≥ c`, the algebraic core of minimax bounds. -/
theorem two_mul_max_ge_of_add_ge {a b c : Frac}
    (hsum : c ≤q add a b) : c ≤q add (maxF a b) (maxF a b) := by
  unfold le add maxF at *
  dsimp only at *
  split
  · rename_i hge
    have ha : 0 < a.den := a.den_pos
    have hb : 0 < b.den := b.den_pos
    have hc : 0 < c.den := c.den_pos
    have h1 : (a.num * b.den + b.num * a.den) * c.den ≤ (2 * a.num * b.den) * c.den := by
      have hsub : a.num * b.den + b.num * a.den ≤ 2 * a.num * b.den := by grind
      exact Int.mul_le_mul_of_nonneg_right hsub (Int.le_of_lt hc)
    have h2 : c.num * (a.den * b.den) ≤ (2 * a.num * b.den) * c.den :=
      Int.le_trans hsum h1
    have h3 : (c.num * (a.den * a.den)) * b.den ≤ ((a.num * a.den + a.num * a.den) * c.den) * b.den := by
      have hl : (c.num * (a.den * a.den)) * b.den = (c.num * (a.den * b.den)) * a.den := by grind
      have hr : ((a.num * a.den + a.num * a.den) * c.den) * b.den = ((2 * a.num * b.den) * c.den) * a.den := by grind
      rw [hl, hr]
      exact Int.mul_le_mul_of_nonneg_right h2 (Int.le_of_lt ha)
    exact Int.le_of_mul_le_mul_right h3 hb
  · rename_i hlt
    have ha : 0 < a.den := a.den_pos
    have hb : 0 < b.den := b.den_pos
    have hc : 0 < c.den := c.den_pos
    have h1 : (a.num * b.den + b.num * a.den) * c.den ≤ (2 * b.num * a.den) * c.den := by
      have hsub : a.num * b.den + b.num * a.den ≤ 2 * b.num * a.den := by grind
      exact Int.mul_le_mul_of_nonneg_right hsub (Int.le_of_lt hc)
    have h2 : c.num * (a.den * b.den) ≤ (2 * b.num * a.den) * c.den :=
      Int.le_trans hsum h1
    have h3 : (c.num * (b.den * b.den)) * a.den ≤ ((b.num * b.den + b.num * b.den) * c.den) * a.den := by
      have hl : (c.num * (b.den * b.den)) * a.den = (c.num * (a.den * b.den)) * b.den := by grind
      have hr : ((b.num * b.den + b.num * b.den) * c.den) * a.den = ((2 * b.num * a.den) * c.den) * b.den := by grind
      rw [hl, hr]
      exact Int.mul_le_mul_of_nonneg_right h2 (Int.le_of_lt hb)
    exact Int.le_of_mul_le_mul_right h3 ha

/-- Theorem 2 (Randomized Binary Minimax Half Floor):
    For any rational probability `p`, `1/2 ≤ max(p, 1 - p)`. -/
theorem half_le_max_prob_complement (p : Frac) : half ≤q maxF p (sub one p) := by
  unfold half maxF sub add neg one le
  dsimp only
  simp only [Int.one_mul, Int.mul_one]
  split
  · rename_i hge
    have hp : 0 < p.den := p.den_pos
    have hle : (p.den + -p.num) * p.den ≤ p.num * p.den := hge
    have hcore := Int.le_of_mul_le_mul_right hle hp
    omega
  · rename_i hlt
    dsimp only
    have hp : 0 < p.den := p.den_pos
    have hlt' : p.num * p.den < (p.den + -p.num) * p.den := by omega
    have hcore := Int.lt_of_mul_lt_mul_right hlt' (Int.le_of_lt hp)
    omega

end Frac

/-! ### General Observational Protocol, Quotient Identifiability, and Witness Certificates -/

section ObservationalEquivalence

variable {M U Y Y' T : Type}

/-- Two mechanisms `m1, m2` are observationally equivalent under protocol `obs`
    if they produce identical retained records across every admissible experiment `u`. -/
def ObsEq (obs : M → U → Y) (m1 m2 : M) : Prop :=
  ∀ u : U, obs m1 u = obs m2 u

/-- Theorem 3: Observational equivalence is reflexive, symmetric, and transitive. -/
theorem obsEq_refl (obs : M → U → Y) (m : M) : ObsEq obs m m :=
  fun _ => rfl

theorem obsEq_symm (obs : M → U → Y) {m1 m2 : M} (h : ObsEq obs m1 m2) :
    ObsEq obs m2 m1 :=
  fun u => (h u).symm

theorem obsEq_trans (obs : M → U → Y) {m1 m2 m3 : M}
    (h12 : ObsEq obs m1 m2) (h23 : ObsEq obs m2 m3) : ObsEq obs m1 m3 :=
  fun u => Eq.trans (h12 u) (h23 u)

/-- Target dynamical invariant `target : M → T` is identifiable under protocol `obs`
    precisely when it is constant on every observational equivalence class. -/
def Identifiable (obs : M → U → Y) (target : M → T) : Prop :=
  ∀ m1 m2 : M, ObsEq obs m1 m2 → target m1 = target m2

/-- Theorem 4 (Post-Processing Coarsening Theorem):
    Applying any downstream recording or aggregation kernel `κ : Y → Y'` preserves
    observational equivalence, hence coarsening observations can only merge classes. -/
theorem obsEq_postprocess (obs : M → U → Y) (kappa : Y → Y') {m1 m2 : M}
    (h : ObsEq obs m1 m2) : ObsEq (fun m u => kappa (obs m u)) m1 m2 :=
  fun u => congrArg kappa (h u)

/-- Theorem 5 (Identifiability Monotonicity Under Recording Refinement):
    If `target` is identifiable after coarse post-processing `κ ∘ obs`, it is
    identifiable under the uncoarsened protocol `obs`. -/
theorem identifiable_of_postprocess (obs : M → U → Y) (kappa : Y → Y') (target : M → T)
    (hid : Identifiable (fun m u => kappa (obs m u)) target) :
    Identifiable obs target :=
  fun m1 m2 h => hid m1 m2 (obsEq_postprocess obs kappa h)

/-- Theorem 6 (Experiment-Set Restriction Coarsening):
    Restricting the admissible experiment menu along `embed : U' → U` merges
    equivalence classes and can never expand identifiability. -/
theorem identifiable_of_restricted_experiments {U' : Type}
    (obs : M → U → Y) (embed : U' → U) (target : M → T)
    (hid : Identifiable (fun m u' => obs m (embed u')) target) :
    Identifiable obs target :=
  fun m1 m2 h => hid m1 m2 (fun u' => h (embed u'))

/-- Constructive witness-pair certificate proving that `target` is NOT identifiable
    under observation protocol `obs`. -/
structure NonIdentifiabilityCertificate (obs : M → U → Y) (target : M → T) where
  m1 : M
  m2 : M
  obs_eq : ObsEq obs m1 m2
  target_ne : target m1 ≠ target m2

/-- Theorem 7 (Certificate Soundness):
    Any valid `NonIdentifiabilityCertificate` refutes identifiability universally. -/
theorem certificate_refutes_identifiability {obs : M → U → Y} {target : M → T}
    (cert : NonIdentifiabilityCertificate obs target) :
    ¬ Identifiable obs target := by
  intro hid
  exact cert.target_ne (hid cert.m1 cert.m2 cert.obs_eq)

/-- Theorem 8 (Impossibility of Exact Point Decoding on Certified Pairs):
    No deterministic estimator `est : (U → Y) → T` can recover `target` on both
    models of a certified indistinguishable pair. -/
theorem certificate_exact_decoder_impossible {obs : M → U → Y} {target : M → T}
    (cert : NonIdentifiabilityCertificate obs target)
    (est : (U → Y) → T) :
    ¬ (est (obs cert.m1) = target cert.m1 ∧ est (obs cert.m2) = target cert.m2) := by
  intro ⟨h1, h2⟩
  have hfn : obs cert.m1 = obs cert.m2 := funext cert.obs_eq
  rw [hfn] at h1
  exact cert.target_ne (Eq.trans h1.symm h2)

/-- Theorem 9 (Universal Randomized Minimax `1/2` Lower Bound):
    For any randomized binary decision rule assigning probability `prob(record)` to
    predicting `target m1` (hence error `1 - prob` on `m1` and error `prob` on `m2`),
    a certified pair forces worst-case error at least `1/2`. -/
theorem certificate_minimax_half_error {obs : M → U → Y} {target : M → T}
    (cert : NonIdentifiabilityCertificate obs target)
    (prob : (U → Y) → Frac) :
    Frac.le Frac.half
      (Frac.maxF (prob (obs cert.m2)) (Frac.sub Frac.one (prob (obs cert.m1)))) := by
  have hfn : obs cert.m1 = obs cert.m2 := funext cert.obs_eq
  rw [hfn]
  exact Frac.half_le_max_prob_complement (prob (obs cert.m2))

/-- Theorem 10 (Universal Metric Minimax `Δ/2` Lower Bound):
    If `target m1` and `target m2` are separated by metric distance `Δ` and any
    point estimate `t_hat` obeys the triangle inequality `Δ ≤ d(t_hat, t1) + d(t_hat, t2)`,
    then `2 · max(err1, err2) ≥ Δ` for every estimator. -/
theorem certificate_metric_minimax_bound {obs : M → U → Y} {target : M → T}
    (cert : NonIdentifiabilityCertificate obs target)
    (dist : T → T → Frac)
    (est : (U → Y) → T)
    (htri : Frac.le (dist (target cert.m1) (target cert.m2))
      (Frac.add (dist (est (obs cert.m1)) (target cert.m1))
                (dist (est (obs cert.m2)) (target cert.m2)))) :
    Frac.le (dist (target cert.m1) (target cert.m2))
      (Frac.add
        (Frac.maxF (dist (est (obs cert.m1)) (target cert.m1))
                   (dist (est (obs cert.m2)) (target cert.m2)))
        (Frac.maxF (dist (est (obs cert.m1)) (target cert.m1))
                   (dist (est (obs cert.m2)) (target cert.m2)))) :=
  Frac.two_mul_max_ge_of_add_ge htri

/-- Constructive witness-pair certificate for zero-margin finite binary test menus. -/
def finite_menu_zero_margin_certificate {K : Nat}
    (p : M → Fin K → Frac) (target : M → T)
    (m1 m2 : M)
    (hzero : ∀ k : Fin K, p m1 k = p m2 k)
    (hne : target m1 ≠ target m2) :
    NonIdentifiabilityCertificate p target :=
  ⟨m1, m2, hzero, hne⟩

/-- Theorem 11 (Finite-Menu Zero-Margin Non-Identifiability):
    If two models with different targets share identical test probabilities across
    all `K` binary tests, `target` is provably non-identifiable on the test menu. -/
theorem finite_menu_zero_margin_nonidentifiable {K : Nat}
    (p : M → Fin K → Frac) (target : M → T)
    (m1 m2 : M)
    (hzero : ∀ k : Fin K, p m1 k = p m2 k)
    (hne : target m1 ≠ target m2) :
    ¬ Identifiable p target :=
  certificate_refutes_identifiability (finite_menu_zero_margin_certificate p target m1 m2 hzero hne)

/-- Theorem 12 (Finite-Menu Nearest-Row Separation Criterion):
    On integer-scaled probability vectors, if every pair with distinct targets is
    separated in sup-norm by `> 2 · err`, and the empirical frequency vector `f`
    lies within `err` of the true model `m*`, then any model `m_hat` within `err`
    of `f` MUST satisfy `target m_hat = target m*`. -/
theorem finite_menu_nearest_row_exact {K : Nat}
    (p : M → Fin K → Int) (target : M → T)
    (err : Int)
    (hmargin : ∀ m1 m2 : M, target m1 ≠ target m2 →
      ∃ k : Fin K, p m1 k - p m2 k > 2 * err ∨ p m2 k - p m1 k > 2 * err)
    (mStar mHat : M) (f : Fin K → Int)
    (hTrue : ∀ k : Fin K, -err ≤ f k - p mStar k ∧ f k - p mStar k ≤ err)
    (hHat : ∀ k : Fin K, -err ≤ f k - p mHat k ∧ f k - p mHat k ≤ err) :
    target mHat = target mStar := by
  by_cases heq : target mHat = target mStar
  · exact heq
  · exfalso
    obtain ⟨k, hk⟩ := hmargin mHat mStar heq
    have ht := hTrue k
    have hh := hHat k
    omega

end ObservationalEquivalence

/-! ## Section 2: Boundary 1 — Sampling & Precision-Horizon Raster Collision -/

section Boundary1SamplingHorizon

/-- Simple delayed/threshold periodic event model parameterized by period `T > 0`
    and Floquet stability multiplier `floquetNum / 2` (stable when `|floquetNum| < 2`,
    unstable when `|floquetNum| > 2`). -/
structure DelayedSpikeModel where
  period : Int
  period_pos : 0 < period
  floquetNum : Int

/-- Stability classification: `true` if asymptotically contracting (`|λ| < 1`),
    `false` if expanding (`|λ| > 1`). -/
def isStableModel (m : DelayedSpikeModel) : Bool :=
  decide (-2 < m.floquetNum ∧ m.floquetNum < 2)

/-- Unperturbed event time of the `k`-th spike: `t_k = k * period`. -/
def unperturbedRaster (m : DelayedSpikeModel) (k : Nat) : Int :=
  Int.ofNat k * m.period

/-- Quantized event timestamp at integer clock tick width `δ > 0`. -/
def quantizedTick (t δ : Int) : Int := t / δ

/-- Constructive Memmesheimer--Timme pair: identical period `10`, opposite stability
    (`λ = -1/2` contracting vs. `λ = 3/2` expanding). -/
def mtStable : DelayedSpikeModel := ⟨10, by omega, -1⟩
def mtUnstable : DelayedSpikeModel := ⟨10, by omega, 3⟩

/-- Constructive Memmesheimer--Timme witness-pair certificate. -/
def boundary1_passive_raster_collision :
    NonIdentifiabilityCertificate unperturbedRaster isStableModel :=
  ⟨mtStable, mtUnstable, fun _ => rfl, by decide⟩

/-- Theorem 13 (Boundary 1 — Memmesheimer--Timme Passive Raster Collision):
    `mtStable` and `mtUnstable` emit identical unperturbed event rasters across all
    `k : Nat` while possessing opposite stability signs, refuting passive stability
    identifiability. -/
theorem boundary1_passive_stability_nonidentifiable :
    ¬ Identifiable unperturbedRaster isStableModel :=
  certificate_refutes_identifiability boundary1_passive_raster_collision

/-- Theorem 14 (Boundary 1 — Quantization Horizon Blindness):
    For any clock resolution `δ > 0`, two perturbed timestamps `t0 + e1` and `t0 + e2`
    anchored at a tick boundary `t0 = q * δ` with `0 ≤ e1 < δ` and `0 ≤ e2 < δ`
    collapse to the exact same quantized tick. -/
theorem boundary1_quantization_horizon_blindness (q δ e1 e2 : Int)
    (hδ : 0 < δ) (he1 : 0 ≤ e1 ∧ e1 < δ) (he2 : 0 ≤ e2 ∧ e2 < δ) :
    quantizedTick (q * δ + e1) δ = quantizedTick (q * δ + e2) δ := by
  unfold quantizedTick
  have h1 : (q * δ + e1) / δ = q + e1 / δ := by
    rw [Int.add_comm, Int.add_mul_ediv_right e1 q (Int.ne_of_gt hδ), Int.add_comm]
  have h2 : (q * δ + e2) / δ = q + e2 / δ := by
    rw [Int.add_comm, Int.add_mul_ediv_right e2 q (Int.ne_of_gt hδ), Int.add_comm]
  have hz1 : e1 / δ = 0 := Int.ediv_eq_zero_of_lt he1.1 he1.2
  have hz2 : e2 / δ = 0 := Int.ediv_eq_zero_of_lt he2.1 he2.2
  rw [h1, h2, hz1, hz2]

/-- `2 × 2` integer matrix for two-pulse crossing-time Jacobian analysis. -/
structure Mat2Int where
  a11 : Int
  a12 : Int
  a21 : Int
  a22 : Int
deriving DecidableEq, Repr

def Mat2Int.det (J : Mat2Int) : Int :=
  J.a11 * J.a22 - J.a12 * J.a21

def Mat2Int.tr (J : Mat2Int) : Int :=
  J.a11 + J.a22

def Mat2Int.mul (A B : Mat2Int) : Mat2Int :=
  ⟨A.a11 * B.a11 + A.a12 * B.a21, A.a11 * B.a12 + A.a12 * B.a22,
   A.a21 * B.a11 + A.a22 * B.a21, A.a21 * B.a12 + A.a22 * B.a22⟩

def Mat2Int.id : Mat2Int := ⟨1, 0, 0, 1⟩

/-- A `2 × 2` sensitivity matrix factors through a 1D intermediate state cut iff
    `J = u · vᵀ`. -/
def FactorsThrough1D (J : Mat2Int) : Prop :=
  ∃ u1 u2 v1 v2 : Int,
    J.a11 = u1 * v1 ∧ J.a12 = u1 * v2 ∧ J.a21 = u2 * v1 ∧ J.a22 = u2 * v2

/-- Theorem 15 (Universal 1D State-Factorization Rank Obstruction):
    Every `2 × 2` two-pulse sensitivity Jacobian factoring through a 1D intermediate
    state cut necessarily has zero determinant (`det J = 0`). -/
theorem factorsThrough1D_implies_det_zero (J : Mat2Int) (h : FactorsThrough1D J) :
    J.det = 0 := by
  obtain ⟨u1, u2, v1, v2, h11, h12, h21, h22⟩ := h
  unfold Mat2Int.det
  rw [h11, h12, h21, h22]
  grind

/-- Exact integer-scaled (×1000) two-pulse Jacobian for `v' = 1 + w, w' = -w`
    with pulses at `s1 = 0.1, s2 = 0.6` and crossings at `T1 = 1, T2 = 2`. -/
def twoPulseWitnessJ : Mat2Int := ⟨-593, -330, -850, -753⟩

/-- Theorem 16 (Boundary 1 Recovery — Two-Pulse Effective State-Dimension Lower Bound):
    Because `twoPulseWitnessJ.det ≠ 0`, no 1D state realization can reproduce
    the two-pulse crossing-time Jacobian (`¬ FactorsThrough1D twoPulseWitnessJ`),
    certifying effective state dimension `d ≥ 2` despite identical unperturbed rasters. -/
theorem boundary1_two_pulse_refutes_1D :
    ¬ FactorsThrough1D twoPulseWitnessJ := by
  intro h
  have h0 := factorsThrough1D_implies_det_zero twoPulseWitnessJ h
  have hne : twoPulseWitnessJ.det ≠ 0 := by decide
  exact hne h0

/-- Theorem 17 (Exact Perturbation Bound Preservation of Non-Degenerate Rank):
    If a `2 × 2` Jacobian has `detExact > bound`, and estimation/quantization error
    shifts `det` by at most `bound`, the observed determinant remains strictly nonzero. -/
theorem det_remains_nonzero_under_precision_bound (detExact detObs bound : Int)
    (hstrong : detExact > bound) (hclose : detExact - detObs ≤ bound) :
    detObs ≠ 0 := by
  omega

end Boundary1SamplingHorizon

/-! ## Section 3: Boundary 2 — Unmarked Interior-Cycle Blindness & Active Probes -/

section Boundary2InteriorCycles

/-- 3-state linear discrete dynamical network `(x_b, x_i1, x_i2)` where `x_b` is the
    observed boundary state and `(x_i1, x_i2)` form an interior sub-compartment. -/
structure Vec3Int where
  v0 : Int
  v1 : Int
  v2 : Int
deriving DecidableEq, Repr

/-- Two concrete 3-node networks:
    - `acyclic`: boundary `v0` evolves as `v0' = v0 + v2`, interior `(v1, v2)` has zero cycle;
    - `hiddenCycle`: identical boundary dynamics from `(b0, 0, 0)` when `u = 0`,
      but interior carries a hidden feedback cycle `v1' = v2 + u`, `v2' = v1`. -/
inductive InteriorNet where
  | acyclic : InteriorNet
  | hiddenCycle : InteriorNet
deriving DecidableEq, Repr

def hasInteriorCycle : InteriorNet → Bool
  | .acyclic => false
  | .hiddenCycle => true

def stepNet (net : InteriorNet) (s : Vec3Int) (u : Int) : Vec3Int :=
  match net with
  | .acyclic     => ⟨s.v0 + s.v2, u, 0⟩
  | .hiddenCycle => ⟨s.v0 + s.v2, s.v2 + u, s.v1⟩

def runNet (net : InteriorNet) (s0 : Vec3Int) (inputs : List Int) : Vec3Int :=
  match inputs with
  | [] => s0
  | u :: us => runNet net (stepNet net s0 u) us

/-- Passive boundary state at step `t` starting from `(b0, 0, 0)` with `u = 0`. -/
def passiveState (net : InteriorNet) (b0 : Int) : Nat → Vec3Int
  | 0 => ⟨b0, 0, 0⟩
  | t + 1 => stepNet net (passiveState net b0 t) 0

def passiveBoundaryObs (net : InteriorNet) (t : Nat) : Int :=
  (passiveState net 1 t).v0

/-- Lemma: Under passive observation (`u = 0`), interior `(v1, v2)` remains `(0, 0)`
    for all `t : Nat` in both `acyclic` and `hiddenCycle`. -/
theorem passiveState_eq_invariant (net : InteriorNet) (b0 : Int) (t : Nat) :
    passiveState net b0 t = ⟨b0, 0, 0⟩ := by
  induction t with
  | zero => rfl
  | succ k ih =>
    simp only [passiveState, ih]
    cases net <;> simp [stepNet]

/-- Constructive Boundary 2 passive interior-cycle certificate. -/
def boundary2_interior_cycle_passive_blindness :
    NonIdentifiabilityCertificate passiveBoundaryObs hasInteriorCycle :=
  ⟨.acyclic, .hiddenCycle, fun t => by
      unfold passiveBoundaryObs
      rw [passiveState_eq_invariant .acyclic 1 t, passiveState_eq_invariant .hiddenCycle 1 t],
   by decide⟩

/-- Theorem 18 (Boundary 2 — Unmarked Interior-Cycle Passive Blindness):
    `acyclic` and `hiddenCycle` produce identical passive boundary observations for
    all `t : Nat`, refuting passive cycle identifiability. -/
theorem boundary2_interior_cycle_nonidentifiable :
    ¬ Identifiable passiveBoundaryObs hasInteriorCycle :=
  certificate_refutes_identifiability boundary2_interior_cycle_passive_blindness

/-- Active boundary-probe protocol: inject pulse `u = 1` at step 0 followed by
    two silence steps `[1, 0, 0]` and read boundary coordinate `v0`. -/
def activeProbeObs (net : InteriorNet) (_u : Unit) : Int :=
  (runNet net ⟨1, 0, 0⟩ [1, 0, 0]).v0

/-- Theorem 19 (Boundary 2 Recovery — Active Boundary Probe Separation):
    Under the single-pulse active probe `[1, 0, 0]`, `acyclic` returns `1` whereas
    `hiddenCycle` returns `2`, strictly restoring identifiability of `hasInteriorCycle`. -/
theorem boundary2_active_probe_recovers_cycle :
    Identifiable activeProbeObs hasInteriorCycle := by
  intro m1 m2 hobs
  have h0 := hobs ()
  cases m1 <;> cases m2
  · rfl
  · exfalso
    have hne : activeProbeObs .acyclic () ≠ activeProbeObs .hiddenCycle () := by decide
    exact hne h0
  · exfalso
    have hne : activeProbeObs .hiddenCycle () ≠ activeProbeObs .acyclic () := by decide
    exact hne h0
  · rfl

/-- Silent tensor-factor spectral-gap model: observed factor has gap `gObs`,
    uncoupled unmonitored factor has symmetric switching gap `gHid`. -/
structure TensorGapModel where
  gObs : Nat
  gHid : Nat
deriving DecidableEq, Repr

def observedGapOnly (m : TensorGapModel) (_u : Unit) : Nat := m.gObs
def jointSpectralGap (m : TensorGapModel) : Nat := Nat.min m.gObs m.gHid

/-- Constructive Boundary 2 silent tensor-factor spectral-gap certificate. -/
def boundary2_silent_factor_gap_invisibility :
    NonIdentifiabilityCertificate observedGapOnly jointSpectralGap :=
  ⟨⟨5, 10⟩, ⟨5, 1⟩, fun _ => rfl, by decide⟩

/-- Theorem 20 (Boundary 2 — Silent Factor Spectral-Gap Invisibility):
    Adjoining a slow unmonitored tensor factor (`gHid = 1 < gObs = 5`) changes the
    joint spectral gap from `5` to `1` while keeping every observed statistic
    strictly invariant. -/
theorem boundary2_silent_factor_gap_nonidentifiable :
    ¬ Identifiable observedGapOnly jointSpectralGap :=
  certificate_refutes_identifiability boundary2_silent_factor_gap_invisibility

end Boundary2InteriorCycles

/-! ## Section 4: Boundary 3 — Gauge-Equivalent Lindblad Unravelings & Latent Rotations -/

section Boundary3GaugeAndDiffeomorphisms

/-- Exact Gaussian integer `re + i · im` (`ℤ[i]`) for open-quantum linear algebra. -/
structure GInt where
  re : Int
  im : Int
deriving DecidableEq, Repr

namespace GInt

def zero : GInt := ⟨0, 0⟩
def one : GInt := ⟨1, 0⟩
def imag : GInt := ⟨0, 1⟩
def neg (a : GInt) : GInt := ⟨-a.re, -a.im⟩
def add (a b : GInt) : GInt := ⟨a.re + b.re, a.im + b.im⟩
def sub (a b : GInt) : GInt := ⟨a.re - b.re, a.im - b.im⟩
def mul (a b : GInt) : GInt := ⟨a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re⟩
def conj (a : GInt) : GInt := ⟨a.re, -a.im⟩
def normSq (a : GInt) : Int := a.re * a.re + a.im * a.im

theorem conj_mul_self (u : GInt) : mul (conj u) u = ⟨normSq u, 0⟩ := by
  cases u with | mk r i =>
  unfold mul conj normSq
  simp only [GInt.mk.injEq]
  constructor <;> grind

theorem mul_conj_self (u : GInt) : mul u (conj u) = ⟨normSq u, 0⟩ := by
  cases u with | mk r i =>
  unfold mul conj normSq
  simp only [GInt.mk.injEq]
  constructor <;> grind

end GInt

/-- Exact `2 × 2` matrix over `ℤ[i]`. -/
structure CMat2 where
  m00 : GInt
  m01 : GInt
  m10 : GInt
  m11 : GInt
deriving DecidableEq, Repr

namespace CMat2

def add (A B : CMat2) : CMat2 :=
  ⟨GInt.add A.m00 B.m00, GInt.add A.m01 B.m01, GInt.add A.m10 B.m10, GInt.add A.m11 B.m11⟩

def sub (A B : CMat2) : CMat2 :=
  ⟨GInt.sub A.m00 B.m00, GInt.sub A.m01 B.m01, GInt.sub A.m10 B.m10, GInt.sub A.m11 B.m11⟩

def smul (c : GInt) (A : CMat2) : CMat2 :=
  ⟨GInt.mul c A.m00, GInt.mul c A.m01, GInt.mul c A.m10, GInt.mul c A.m11⟩

def mul (A B : CMat2) : CMat2 :=
  ⟨GInt.add (GInt.mul A.m00 B.m00) (GInt.mul A.m01 B.m10),
   GInt.add (GInt.mul A.m00 B.m01) (GInt.mul A.m01 B.m11),
   GInt.add (GInt.mul A.m10 B.m00) (GInt.mul A.m11 B.m10),
   GInt.add (GInt.mul A.m10 B.m01) (GInt.mul A.m11 B.m11)⟩

def dagger (A : CMat2) : CMat2 :=
  ⟨GInt.conj A.m00, GInt.conj A.m10, GInt.conj A.m01, GInt.conj A.m11⟩

def tr (A : CMat2) : GInt :=
  GInt.add A.m00 A.m11

/-- Integer-scaled GKSL Lindblad dissipator `2 D[L](ρ) = 2 L ρ L† - L† L ρ - ρ L† L`. -/
def lindblad2 (L ρ : CMat2) : CMat2 :=
  let termJump := mul L (mul ρ (dagger L))
  let twoJump := add termJump termJump
  let LdL := mul (dagger L) L
  sub (sub twoJump (mul LdL ρ)) (mul ρ LdL)

/-- Instantaneous channel click rate `Tr(L† L ρ)`. -/
def clickRate (L ρ : CMat2) : GInt :=
  tr (mul (mul (dagger L) L) ρ)

/-- Theorem 21 (Universal Trace Preservation of `2 × 2` GKSL Lindblad Dissipator):
    `Tr(2 D[L](ρ)) = 0` identically for all jump operators `L` and states `ρ`. -/
theorem boundary3_lindblad_trace_zero (L ρ : CMat2) :
    tr (lindblad2 L ρ) = GInt.zero := by
  cases L with | mk l00 l01 l10 l11 =>
  cases ρ with | mk r00 r01 r10 r11 =>
  cases l00; cases l01; cases l10; cases l11
  cases r00; cases r01; cases r10; cases r11
  unfold tr lindblad2 mul dagger add sub GInt.add GInt.sub GInt.mul GInt.conj GInt.zero
  simp only [GInt.mk.injEq]
  constructor <;> grind

/-- Theorem 22 (Boundary 3 — Universal Phase-Gauge Dissipator Invariance):
    Multiplying any jump operator `L` by a unit-modulus phase `u` (`|u|² = 1`)
    leaves `2 D[u L](ρ) = 2 D[L](ρ)` strictly invariant for every density matrix `ρ`. -/
theorem boundary3_phase_gauge_dissipator_invariance (u : GInt) (hu : GInt.normSq u = 1)
    (L ρ : CMat2) :
    lindblad2 (smul u L) ρ = lindblad2 L ρ := by
  cases u with | mk ur ui =>
  cases L with | mk l00 l01 l10 l11 =>
  cases ρ with | mk r00 r01 r10 r11 =>
  cases l00; cases l01; cases l10; cases l11
  cases r00; cases r01; cases r10; cases r11
  unfold GInt.normSq at hu
  unfold lindblad2 smul mul dagger add sub GInt.add GInt.sub GInt.mul GInt.conj
  simp only [CMat2.mk.injEq, GInt.mk.injEq]
  refine ⟨⟨?_, ?_⟩, ⟨?_, ?_⟩, ⟨?_, ?_⟩, ⟨?_, ?_⟩⟩ <;> grind

/-- Theorem 23 (Boundary 3 — Universal Phase-Gauge Click-Rate Invariance):
    Multiplying `L` by a unit-modulus phase `u` (`|u|² = 1`) leaves every click
    rate `Tr((uL)† (uL) ρ) = Tr(L† L ρ)` strictly invariant. -/
theorem boundary3_phase_gauge_click_invariance (u : GInt) (hu : GInt.normSq u = 1)
    (L ρ : CMat2) :
    clickRate (smul u L) ρ = clickRate L ρ := by
  cases u with | mk ur ui =>
  cases L with | mk l00 l01 l10 l11 =>
  cases ρ with | mk r00 r01 r10 r11 =>
  cases l00; cases l01; cases l10; cases l11
  cases r00; cases r01; cases r10; cases r11
  unfold GInt.normSq at hu
  unfold clickRate tr smul mul dagger GInt.add GInt.mul GInt.conj
  simp only [GInt.mk.injEq]
  constructor <;> grind

/-- Constructive Hadamard-mixed unraveling pair (scaled by `√2` in integer entries
    so `L_0 = √2 |0⟩⟨0|`, `L_1 = √2 |1⟩⟨1|` vs. `L_+ = |0⟩⟨0| + |1⟩⟨1|`, `L_- = |0⟩⟨0| - |1⟩⟨1|`,
    preserving exact `L_0† L_0 + L_1† L_1 = 2 I` and `L_+† L_+ + L_-† L_- = 2 I`!).
    Using scale factor `2` (`2 |0⟩⟨0|` vs. `√2` squared): in exact integers, take
    `L_0_sq = diag(2, 0)`, `L_1_sq = diag(0, 2)` vs. `L_plus = diag(1, 1)`, `L_minus = diag(1, -1)`
    multiplied by `2` on the dissipator side so `2 D[L_0] + 2 D[L_1]` matches
    `2 * (2 D[L_+] + 2 D[L_-])`! Even cleaner: use exact `2`-norm orthogonal pair
    `A0 = diag(1, 0), A1 = diag(0, 1)` scaled by `(1 + i)` (`|1+i|² = 2`):
    `L0 = diag(1+i, 0)`, `L1 = diag(0, 1+i)` vs `Lp = diag(1, 1)`, `Lm = diag(1, -1)`!
    Check: `L0† L0 + L1† L1 = diag(2, 2) = Lp† Lp + Lm† Lm`! Exact over `ℤ[i]`! -/
def L0_diag : CMat2 := ⟨⟨1, 1⟩, GInt.zero, GInt.zero, GInt.zero⟩
def L1_diag : CMat2 := ⟨GInt.zero, GInt.zero, GInt.zero, ⟨1, 1⟩⟩
def Lp_mix  : CMat2 := ⟨GInt.one, GInt.zero, GInt.zero, GInt.one⟩
def Lm_mix  : CMat2 := ⟨GInt.one, GInt.zero, GInt.zero, ⟨-1, 0⟩⟩
def rho0_pure : CMat2 := ⟨GInt.one, GInt.zero, GInt.zero, GInt.zero⟩

/-- Theorem 24 (Boundary 3 — Unitary Unraveling Mixing Blindness Under Unmarked Counters):
    The diagonal unraveling `(L0_diag, L1_diag)` and the Hadamard-mixed unraveling
    `(Lp_mix, Lm_mix)` induce the EXACT same summed GKSL dissipator AND the EXACT same
    total unmarked click rate `Tr((L_a† L_a + L_b† L_b) ρ)` for EVERY `2 × 2` state `ρ`. -/
theorem boundary3_unitary_unraveling_unmarked_equivalence (ρ : CMat2) :
    add (lindblad2 L0_diag ρ) (lindblad2 L1_diag ρ) =
      add (lindblad2 Lp_mix ρ) (lindblad2 Lm_mix ρ) ∧
    GInt.add (clickRate L0_diag ρ) (clickRate L1_diag ρ) =
      GInt.add (clickRate Lp_mix ρ) (clickRate Lm_mix ρ) := by
  cases ρ with | mk r00 r01 r10 r11 =>
  cases r00; cases r01; cases r10; cases r11
  unfold L0_diag L1_diag Lp_mix Lm_mix lindblad2 clickRate tr mul dagger add sub
  unfold GInt.add GInt.sub GInt.mul GInt.conj GInt.zero GInt.one
  simp only [CMat2.mk.injEq, GInt.mk.injEq]
  refine ⟨⟨⟨?_, ?_⟩, ⟨?_, ?_⟩, ⟨?_, ?_⟩, ⟨?_, ?_⟩⟩, ⟨?_, ?_⟩⟩ <;> grind

/-- Theorem 25 (Boundary 3 — Marked Detector Channels Break Unraveling Equivalence):
    On pure state `|0⟩⟨0|`, the diagonal unraveling emits `(2, 0)` across channels `(0, 1)`
    whereas the mixed unraveling emits `(1, 1)`, strictly separating the two unravelings
    once detector channel marks are preserved. -/
theorem boundary3_marked_channels_separate_unravelings :
    (clickRate L0_diag rho0_pure, clickRate L1_diag rho0_pure) ≠
    (clickRate Lp_mix rho0_pure, clickRate Lm_mix rho0_pure) := by
  decide

end CMat2

/-- Latent linear dynamical system `(A, c, x0)` in 2D emitting scalar observation `y_t = cᵀ A^t x0`. -/
structure LatentSys2 where
  A : Mat2Int
  c1 : Int
  c2 : Int
  x1 : Int
  x2 : Int
deriving DecidableEq, Repr

def matVec2 (A : Mat2Int) (x1 x2 : Int) : Int × Int :=
  (A.a11 * x1 + A.a12 * x2, A.a21 * x1 + A.a22 * x2)

def runLatent2 (sys : LatentSys2) : Nat → Int × Int
  | 0 => (sys.x1, sys.x2)
  | t + 1 =>
    let p := runLatent2 sys t
    matVec2 sys.A p.1 p.2

def obsLatent2 (sys : LatentSys2) (t : Nat) : Int :=
  let p := runLatent2 sys t
  sys.c1 * p.1 + sys.c2 * p.2

/-- Exact `SL(2, ℤ)` shear-rotation change of basis `S = [[1, 1], [0, 1]]`, `S⁻¹ = [[1, -1], [0, 1]]`. -/
def shearS : Mat2Int := ⟨1, 1, 0, 1⟩
def shearSInv : Mat2Int := ⟨1, -1, 0, 1⟩

def transformSys (sys : LatentSys2) : LatentSys2 where
  A  := Mat2Int.mul shearS (Mat2Int.mul sys.A shearSInv)
  c1 := sys.c1
  c2 := sys.c2 - sys.c1
  x1 := sys.x1 + sys.x2
  x2 := sys.x2

/-- Lemma: Shear similarity conjugates every state trajectory `x'(t) = S x(t)` identically. -/
theorem transformSys_state_equiv (sys : LatentSys2) (t : Nat) :
    runLatent2 (transformSys sys) t =
      ((runLatent2 sys t).1 + (runLatent2 sys t).2, (runLatent2 sys t).2) := by
  induction t with
  | zero => rfl
  | succ k ih =>
    simp only [runLatent2]
    rw [ih]
    unfold transformSys matVec2 Mat2Int.mul shearS shearSInv
    dsimp only
    refine Prod.ext ?_ ?_ <;> grind

/-- Theorem 26 (Boundary 3 — Latent Basis-Change Observational Equivalence):
    Any 2D latent system `sys` and its basis-transformed twin `transformSys sys` emit
    identical observation streams for all `t : Nat`. -/
theorem boundary3_latent_rotation_obs_eq (sys : LatentSys2) :
    ObsEq obsLatent2 sys (transformSys sys) := by
  intro t
  unfold obsLatent2
  rw [transformSys_state_equiv sys t]
  unfold transformSys
  dsimp only
  grind

def latentDiagWitness : LatentSys2 := ⟨⟨2, 0, 0, 3⟩, 1, 1, 1, 1⟩

def boundary3_latent_coordinates_cert :
    NonIdentifiabilityCertificate obsLatent2 (fun s => s.A) :=
  ⟨latentDiagWitness, transformSys latentDiagWitness,
   boundary3_latent_rotation_obs_eq latentDiagWitness, by decide⟩

/-- Theorem 26b (Boundary 3 — Raw Latent Coordinates Non-Identifiable):
    Witness `A = diag(2, 3)` proves raw latent transition matrices cannot be
    identified from output trajectories alone. -/
theorem boundary3_latent_coordinates_nonidentifiable :
    ¬ Identifiable obsLatent2 (fun s => s.A) :=
  certificate_refutes_identifiability boundary3_latent_coordinates_cert

/-- Theorem 27 (Boundary 3 Recovery — Universal Coordinate-Free Trace & Determinant Invariance):
    Under ANY `2 × 2` invertible similarity transform `S, Sinv` satisfying `S * Sinv = I`
    and `Sinv * S = I` (in particular every `GL(2)` / `O(2)` latent rotation), both
    `Tr(S A S⁻¹) = Tr(A)` and `det(S A S⁻¹) = det(A)` are universally preserved. -/
theorem boundary3_similarity_preserves_trace_and_det (A S Sinv : Mat2Int)
    (hSR : Mat2Int.mul S Sinv = Mat2Int.id)
    (hSL : Mat2Int.mul Sinv S = Mat2Int.id) :
    (Mat2Int.mul S (Mat2Int.mul A Sinv)).tr = A.tr ∧
    (Mat2Int.mul S (Mat2Int.mul A Sinv)).det = A.det := by
  cases A with | mk a11 a12 a21 a22 =>
  cases S with | mk s11 s12 s21 s22 =>
  cases Sinv with | mk i11 i12 i21 i22 =>
  unfold Mat2Int.mul Mat2Int.id at hSR hSL
  simp only [Mat2Int.mk.injEq] at hSR hSL
  obtain ⟨hr1, hr2, hr3, hr4⟩ := hSR
  obtain ⟨hl1, hl2, hl3, hl4⟩ := hSL
  unfold Mat2Int.tr Mat2Int.det Mat2Int.mul
  dsimp only
  constructor
  · -- Tr(S A S⁻¹) = Tr(A S⁻¹ S) = Tr(A I) = Tr(A)
    have htr : (s11 * (a11 * i11 + a12 * i21) + s12 * (a21 * i11 + a22 * i21)) +
               (s21 * (a11 * i12 + a12 * i22) + s22 * (a21 * i12 + a22 * i22)) =
               a11 * (i11 * s11 + i12 * s21) + a12 * (i21 * s11 + i22 * s21) +
               a21 * (i11 * s12 + i12 * s22) + a22 * (i21 * s12 + i22 * s22) := by grind
    rw [htr, hl1, hl2, hl3, hl4]
    grind
  · -- det(S A S⁻¹) = det(S) det(A) det(S⁻¹) = det(S S⁻¹) det(A) = 1 * det(A)
    have hdetS : (s11 * s22 - s12 * s21) * (i11 * i22 - i12 * i21) = 1 := by
      have hmul : (s11 * i11 + s12 * i21) * (s21 * i12 + s22 * i22) -
                  (s11 * i12 + s12 * i22) * (s21 * i11 + s22 * i21) =
                  (s11 * s22 - s12 * s21) * (i11 * i22 - i12 * i21) := by grind
      rw [← hmul, hr1, hr2, hr3, hr4]
      omega
    have hfact :
      (s11 * (a11 * i11 + a12 * i21) + s12 * (a21 * i11 + a22 * i21)) *
      (s21 * (a11 * i12 + a12 * i22) + s22 * (a21 * i12 + a22 * i22)) -
      (s11 * (a11 * i12 + a12 * i22) + s12 * (a21 * i12 + a22 * i22)) *
      (s21 * (a11 * i11 + a12 * i21) + s22 * (a21 * i11 + a22 * i21)) =
      ((s11 * s22 - s12 * s21) * (i11 * i22 - i12 * i21)) * (a11 * a22 - a12 * a21) := by
      grind
    rw [hfact, hdetS, Int.one_mul]

end Boundary3GaugeAndDiffeomorphisms

/-! ## Section 5: Boundary 4a — Single-Archive Confounding & Dual-Archive Capture--Recapture -/

section Boundary4aCaptureRecapture

/-- Single-archive event-reporting model `(λ, η)` with latent rate `λ > 0`
    and reporting completeness `η ∈ (0, 1]`. -/
structure SingleArchiveModel where
  rate : Frac
  eta : Frac
  rate_pos : 0 < rate.num
  eta_pos : 0 < eta.num

/-- Expected single-archive observed event count `E_obs = λ · η`. -/
def singleArchiveExpected (m : SingleArchiveModel) (_u : Unit) : Frac :=
  Frac.mul m.rate m.eta

/-- Theorem 28 (Boundary 4a — Universal Single-Archive Recording-vs.-Mechanism Confounding):
    For any model `(λ, η)` and scaling factor `c > 0`, rescaling the latent world rate
    to `λ / c` while rescaling reporting completeness to `c · η` preserves the observed
    single-archive rate `E_obs` exactly (`(λ / c) · (c · η) ≈q λ · η`). -/
theorem boundary4_single_archive_symmetry (lam eta c : Frac) (hc : 0 < c.num) :
    Frac.mul (Frac.divPos lam c hc) (Frac.mul c eta) ≈q Frac.mul lam eta := by
  unfold Frac.eqv Frac.mul Frac.divPos
  dsimp only
  grind

/-- Constructive single-archive witness:
    - `worldHalf`: `λ = 500`, `η = 4/10` (`E_obs = 200`);
    - `reportHalf`: `λ = 1000`, `η = 2/10` (`E_obs = 200`). -/
def archiveWorldHalf : SingleArchiveModel :=
  ⟨Frac.mkPos 500 1 (by omega), Frac.mkPos 4 10 (by omega), by decide, by decide⟩

def archiveReportHalf : SingleArchiveModel :=
  ⟨Frac.mkPos 1000 1 (by omega), Frac.mkPos 2 10 (by omega), by decide, by decide⟩

/-- Constructive Boundary 4a single-archive certificate. -/
def boundary4_single_archive_certificate :
    NonIdentifiabilityCertificate singleArchiveExpected (fun m => m.rate.num * 1) :=
  ⟨archiveWorldHalf, archiveReportHalf, fun _ => rfl, by decide⟩

/-- Theorem 29 (Boundary 4a — Single-Archive Rate Non-Identifiability):
    `archiveWorldHalf` (`λ = 500, η = 0.4`) and `archiveReportHalf` (`λ = 1000, η = 0.2`)
    yield identical single-archive expected counts while differing by a factor of `2`
    in true latent event rate. -/
theorem boundary4_single_archive_nonidentifiable :
    ¬ Identifiable singleArchiveExpected (fun m => m.rate.num * 1) :=
  certificate_refutes_identifiability boundary4_single_archive_certificate

/-- Exact dual-archive expected-count Lincoln--Petersen estimator `LP(E1, E2, E12) = (E1 * E2) / E12`. -/
def lincolnPetersen (e1 e2 e12 : Frac) (h12 : 0 < e12.num) : Frac :=
  Frac.divPos (Frac.mul e1 e2) e12 h12

/-- Theorem 30 (Boundary 4a Recovery — Independent Dual-Archive Lincoln--Petersen Exactness):
    When two archives record independently (`E1 = λ p1`, `E2 = λ p2`, `E12 = λ p1 p2`
    with `λ, p1, p2 > 0`), the Lincoln--Petersen estimator recovers the exact latent
    world rate `λ` universally (`LP ≈q λ`), completely invariant to `p1` and `p2`. -/
theorem boundary4_dual_archive_lincoln_petersen_exact
    (lam p1 p2 : Frac) (hlam : 0 < lam.num) (hp1 : 0 < p1.num) (hp2 : 0 < p2.num) :
    let e1  := Frac.mul lam p1
    let e2  := Frac.mul lam p2
    let e12 := Frac.mul lam (Frac.mul p1 p2)
    have h12 : 0 < e12.num := Int.mul_pos hlam (Int.mul_pos hp1 hp2)
    lincolnPetersen e1 e2 e12 h12 ≈q lam := by
  intro e1 e2 e12 h12
  change (lam.num * p1.num * (lam.num * p2.num) * (lam.den * (p1.den * p2.den))) * lam.den =
         lam.num * (lam.den * p1.den * (lam.den * p2.den) * (lam.num * (p1.num * p2.num)))
  grind

/-- Theorem 31 (Boundary 4a — Copying-Archive Downward-Bias Inequality):
    When Archive 2 positively copies Archive 1 (`p12 = p1 · p2 + δ` with `δ > 0`),
    the naive Lincoln--Petersen estimator strictly underestimates the true latent
    event rate (`LP_copy <q λ`). -/
theorem boundary4_copying_archive_downward_bias
    (lam p1 p2 delta : Frac)
    (hlam : 0 < lam.num) (hp1 : 0 < p1.num) (hp2 : 0 < p2.num) (hdel : 0 < delta.num) :
    let e1      := Frac.mul lam p1
    let e2      := Frac.mul lam p2
    let p12Copy := Frac.add (Frac.mul p1 p2) delta
    let e12Copy := Frac.mul lam p12Copy
    have hp12 : 0 < p12Copy.num := by
      change 0 < p1.num * p2.num * delta.den + delta.num * (p1.den * p2.den)
      have h1 : 0 < p1.num * p2.num * delta.den :=
        Int.mul_pos (Int.mul_pos hp1 hp2) delta.den_pos
      have h2 : 0 < delta.num * (p1.den * p2.den) :=
        Int.mul_pos hdel (Int.mul_pos p1.den_pos p2.den_pos)
      omega
    have h12 : 0 < e12Copy.num := Int.mul_pos hlam hp12
    Frac.lt (lincolnPetersen e1 e2 e12Copy h12) lam := by
  intro e1 e2 p12Copy e12Copy hp12 h12
  change lam.num * p1.num * (lam.num * p2.num) * (lam.den * (p1.den * p2.den * delta.den)) * lam.den <
         lam.num * (lam.den * p1.den * (lam.den * p2.den) *
           (lam.num * (p1.num * p2.num * delta.den + delta.num * (p1.den * p2.den))))
  have hposA : 0 < lam.num * lam.num := Int.mul_pos hlam hlam
  have hposB : 0 < delta.num * (p1.den * p2.den) :=
    Int.mul_pos hdel (Int.mul_pos p1.den_pos p2.den_pos)
  have hposC : 0 < lam.den * lam.den * p1.den * p2.den :=
    Int.mul_pos (Int.mul_pos (Int.mul_pos lam.den_pos lam.den_pos) p1.den_pos) p2.den_pos
  have hdiff :
      lam.num * (lam.den * p1.den * (lam.den * p2.den) *
        (lam.num * (p1.num * p2.num * delta.den + delta.num * (p1.den * p2.den)))) -
      lam.num * p1.num * (lam.num * p2.num) * (lam.den * (p1.den * p2.den * delta.den)) * lam.den =
      (lam.num * lam.num) * (delta.num * (p1.den * p2.den)) *
      (lam.den * lam.den * p1.den * p2.den) := by
    grind
  have hgt : 0 < (lam.num * lam.num) * (delta.num * (p1.den * p2.den)) *
                 (lam.den * lam.den * p1.den * p2.den) :=
    Int.mul_pos (Int.mul_pos hposA hposB) hposC
  omega

/-- Theorem 32 (Boundary 4a — Exact Copying-Archive Fractional Attenuation Identity):
    Under copying excess `δ > 0`, the ratio `LP_copy / λ` equals the exact attenuation
    factor `(p1 · p2) / (p1 · p2 + δ)`. -/
theorem boundary4_copying_attenuation_exact
    (lam p1 p2 delta : Frac)
    (hlam : 0 < lam.num) (hp1 : 0 < p1.num) (hp2 : 0 < p2.num) (hdel : 0 < delta.num) :
    let e1      := Frac.mul lam p1
    let e2      := Frac.mul lam p2
    let p12Copy := Frac.add (Frac.mul p1 p2) delta
    let e12Copy := Frac.mul lam p12Copy
    have hp12 : 0 < p12Copy.num := by
      change 0 < p1.num * p2.num * delta.den + delta.num * (p1.den * p2.den)
      have h1 : 0 < p1.num * p2.num * delta.den :=
        Int.mul_pos (Int.mul_pos hp1 hp2) delta.den_pos
      have h2 : 0 < delta.num * (p1.den * p2.den) :=
        Int.mul_pos hdel (Int.mul_pos p1.den_pos p2.den_pos)
      omega
    have h12 : 0 < e12Copy.num := Int.mul_pos hlam hp12
    lincolnPetersen e1 e2 e12Copy h12 ≈q
      Frac.mul lam (Frac.divPos (Frac.mul p1 p2) p12Copy hp12) := by
  intro e1 e2 p12Copy e12Copy hp12 h12
  change lam.num * p1.num * (lam.num * p2.num) * (lam.den * (p1.den * p2.den * delta.den)) *
           (lam.den * (p1.den * p2.den * (p1.num * p2.num * delta.den + delta.num * (p1.den * p2.den)))) =
         lam.num * (p1.num * p2.num * (p1.den * p2.den * delta.den)) *
           (lam.den * p1.den * (lam.den * p2.den) *
             (lam.num * (p1.num * p2.num * delta.den + delta.num * (p1.den * p2.den))))
  grind

/-- Theorem 33 (Boundary 4a — Negative-Dependence Upward-Bias Inequality):
    When archives are negatively dependent (territorial specialization:
    `p12 = p1 · p2 - δ` with `0 < δ < p1 · p2`), Lincoln--Petersen strictly
    overestimates the latent rate (`λ <q LP_neg`). -/
theorem boundary4_negative_dependence_upward_bias
    (lam p1 p2 delta : Frac)
    (hlam : 0 < lam.num) (hdel : 0 < delta.num)
    (hrem : 0 < (Frac.sub (Frac.mul p1 p2) delta).num) :
    let e1     := Frac.mul lam p1
    let e2     := Frac.mul lam p2
    let p12Neg := Frac.sub (Frac.mul p1 p2) delta
    let e12Neg := Frac.mul lam p12Neg
    have h12 : 0 < e12Neg.num := Int.mul_pos hlam hrem
    Frac.lt lam (lincolnPetersen e1 e2 e12Neg h12) := by
  intro e1 e2 p12Neg e12Neg h12
  change lam.num * (lam.den * p1.den * (lam.den * p2.den) *
           (lam.num * (p1.num * p2.num * delta.den + -delta.num * (p1.den * p2.den)))) <
         lam.num * p1.num * (lam.num * p2.num) * (lam.den * (p1.den * p2.den * delta.den)) * lam.den
  have hposA : 0 < lam.num * lam.num := Int.mul_pos hlam hlam
  have hposB : 0 < delta.num * (p1.den * p2.den) :=
    Int.mul_pos hdel (Int.mul_pos p1.den_pos p2.den_pos)
  have hposC : 0 < lam.den * lam.den * p1.den * p2.den :=
    Int.mul_pos (Int.mul_pos (Int.mul_pos lam.den_pos lam.den_pos) p1.den_pos) p2.den_pos
  have hdiff :
      lam.num * p1.num * (lam.num * p2.num) * (lam.den * (p1.den * p2.den * delta.den)) * lam.den -
      lam.num * (lam.den * p1.den * (lam.den * p2.den) *
        (lam.num * (p1.num * p2.num * delta.den + -delta.num * (p1.den * p2.den)))) =
      (lam.num * lam.num) * (delta.num * (p1.den * p2.den)) *
      (lam.den * lam.den * p1.den * p2.den) := by
    grind
  have hgt : 0 < (lam.num * lam.num) * (delta.num * (p1.den * p2.den)) *
                 (lam.den * lam.den * p1.den * p2.den) :=
    Int.mul_pos (Int.mul_pos hposA hposB) hposC
  omega

end Boundary4aCaptureRecapture

/-! ## Section 6: Boundary 4b — Behavioural Structural Index `K_ρ(ε)` & Nested-Reset Monotonicity -/

section Boundary4bStructuralIndex

/-- Deterministic state-transition machine with output emission over alphabet `U` and output `Y`. -/
structure Transducer (S U Y : Type) where
  step : S → U → S
  out  : S → U → Y

def runT {S U Y : Type} (M : Transducer S U Y) : S → List U → List Y
  | _, [] => []
  | s, u :: us => M.out s u :: runT M (M.step s u) us

def reachT {S U Y : Type} (M : Transducer S U Y) : S → List U → S
  | s, [] => s
  | s, u :: us => reachT M (M.step s u) us

theorem runT_append {S U Y : Type} (M : Transducer S U Y) (s : S) (w v : List U) :
    runT M s (w ++ v) = runT M s w ++ runT M (reachT M s w) v := by
  induction w generalizing s with
  | nil => rfl
  | cons u us ih =>
    simp only [List.cons_append, runT, reachT]
    rw [ih]

/-- Continuation-suffix behavior after prefix history `w`: `suffixBeh B w v = suffix of B(w ++ v)`.
    For a concrete behavior map `beh : List U → List U → List Y` mapping `(history, probe)`
    to post-history probe output. -/
def postBeh {S U Y : Type} (M : Transducer S U Y) (s0 : S) (w v : List U) : List Y :=
  runT M (reachT M s0 w) v

/-- Exact Myhill--Nerode residual equivalence of two histories `w1, w2` for behavior `B`. -/
def ResidualEq {U Y : Type} (B : List U → List U → Y) (w1 w2 : List U) : Prop :=
  ∀ v : List U, B w1 v = B w2 v

/-- Metric `ε`-approximate post-reset equivalence (for stochastic/noisy spiking streams). -/
def ApproxResidualEq {U Y : Type} (B : List U → List U → Y)
    (distY : Y → Y → Frac) (eps : Frac) (w1 w2 : List U) : Prop :=
  ∀ v : List U, Frac.le (distY (B w1 v) (B w2 v)) eps

/-- Constructive deduplicated class count of a finite list `xs` under decidable equivalence `eq`. -/
def dedupBy {α : Type} (eq : α → α → Bool) : List α → List α
  | [] => []
  | x :: xs =>
    if (dedupBy eq xs).any (fun y => eq x y) then dedupBy eq xs else x :: dedupBy eq xs

def classCount {α : Type} (eq : α → α → Bool) (xs : List α) : Nat :=
  (dedupBy eq xs).length

/-- Lemma: Every element of `dedupBy eq xs` belongs to `xs`. -/
theorem dedupBy_mem_sub {α : Type} (eq : α → α → Bool) (xs : List α) {z : α}
    (hz : z ∈ dedupBy eq xs) : z ∈ xs := by
  induction xs with
  | nil => simp [dedupBy] at hz
  | cons x rest ih =>
    unfold dedupBy at hz
    by_cases hany : (dedupBy eq rest).any (fun y => eq x y) = true
    · simp only [hany, ↓reduceIte] at hz
      exact List.mem_cons_of_mem x (ih hz)
    · simp only [hany] at hz
      cases List.mem_cons.mp hz with
      | inl heq => rw [heq]; exact List.mem_cons_self
      | inr hmem => exact List.mem_cons_of_mem x (ih hmem)

/-- Lemma: Elements of `dedupBy eq xs` are pairwise distinct under `eq`. -/
theorem dedupBy_pairwise_distinct {α : Type} (eq : α → α → Bool)
    (xs : List α) :
    (dedupBy eq xs).Pairwise (fun a b => eq a b = false) := by
  induction xs with
  | nil => exact List.Pairwise.nil
  | cons x rest ih =>
    unfold dedupBy
    by_cases hany : (dedupBy eq rest).any (fun y => eq x y) = true
    · simp only [hany, ↓reduceIte]
      exact ih
    · simp only [hany]
      refine List.Pairwise.cons ?_ ih
      intro y hy
      cases hxy : eq x y with
      | false => rfl
      | true =>
        exfalso
        apply hany
        exact List.any_eq_true.mpr ⟨y, hy, hxy⟩

/-- Lemma: Pigeonhole bound on a pairwise-distinct list mapped into a list `ys` where
    every element matches some member of `ys` via an equivalence relation. -/
theorem length_le_of_equiv_cover {α β : Type}
    (rel : α → β → Prop)
    (eqA : α → α → Bool)
    (htrans : ∀ a1 a2 b, rel a1 b → rel a2 b → eqA a1 a2 = true) :
    ∀ (as : List α) (bs : List β),
      as.Pairwise (fun a1 a2 => eqA a1 a2 = false) →
      (∀ a, a ∈ as → ∃ b, b ∈ bs ∧ rel a b) →
      as.length ≤ bs.length := by
  intro as
  induction as with
  | nil => intro _ _ _; exact Nat.zero_le _
  | cons a rest ih =>
    intro bs hpw hcov
    have ⟨ha_none, hrest_pw⟩ := List.pairwise_cons.mp hpw
    obtain ⟨b, hb_mem, hab⟩ := hcov a List.mem_cons_self
    -- Split `bs` at `b` using `List.append_of_mem`
    obtain ⟨bs1, bs2, hbs_eq⟩ := List.append_of_mem hb_mem
    let bs' := bs1 ++ bs2
    have hcov_rest : ∀ a', a' ∈ rest → ∃ b', b' ∈ bs' ∧ rel a' b' := by
      intro a' ha'
      obtain ⟨b', hb'_mem, ha'b'⟩ := hcov a' (List.mem_cons_of_mem a ha')
      rw [hbs_eq] at hb'_mem
      have hsplit := List.mem_append.mp hb'_mem
      cases hsplit with
      | inl hleft => exact ⟨b', List.mem_append.mpr (Or.inl hleft), ha'b'⟩
      | inr hright =>
        cases List.mem_cons.mp hright with
        | inl hbeq =>
          exfalso
          rw [hbeq] at ha'b'
          have heqT := htrans a a' b hab ha'b'
          have heqF := ha_none a' ha'
          rw [heqT] at heqF
          exact Bool.noConfusion heqF
        | inr htail => exact ⟨b', List.mem_append.mpr (Or.inr htail), ha'b'⟩
    have hle := ih bs' hrest_pw hcov_rest
    have hlen : bs.length = bs'.length + 1 := by
      rw [hbs_eq]
      simp [bs', List.length_append]
      omega
    simp only [List.length_cons]
    omega

/-- Theorem 34 (Boundary 4b — Universal Realization-Invariance of Structural Index `K_ρ`):
    If two behavioral profiles `B1, B2` agree identically on all post-reset histories
    and probe tests, then their finite-probe Structural Indices `K_ρ` are equal. -/
theorem structural_index_realization_invariant {U Y : Type} [DecidableEq Y]
    (B1 B2 : List U → List U → Y)
    (heq : ∀ w v, B1 w v = B2 w v)
    (rho : U) (histories probes : List (List U)) :
    let sig (B : List U → List U → Y) (w : List U) : List Y :=
      probes.map (fun v => B (w ++ [rho]) v)
    classCount (fun w1 w2 => decide (sig B1 w1 = sig B1 w2)) histories =
    classCount (fun w1 w2 => decide (sig B2 w1 = sig B2 w2)) histories := by
  intro sig
  have hsig : ∀ w, sig B1 w = sig B2 w := by
    intro w
    unfold sig
    exact List.map_congr_left (fun v _ => heq (w ++ [rho]) v)
  have hpred : (fun w1 w2 => decide (sig B1 w1 = sig B1 w2)) =
               (fun w1 w2 => decide (sig B2 w1 = sig B2 w2)) := by
    funext w1 w2
    rw [hsig w1, hsig w2]
  rw [hpred]

/-- Theorem 35 (Boundary 4b — Realization State-Space Lower Bound `K_ρ ≤ |PostResetStates|`):
    For any transducer realization `M` and finite history sample `histories`, the
    number of behaviorally distinguishable post-reset classes `K_ρ` cannot exceed the
    number of distinct internal states reached immediately after `ρ`. -/
theorem structural_index_le_post_reset_states {S U Y : Type} [DecidableEq S] [DecidableEq Y]
    (M : Transducer S U Y) (s0 : S) (rho : U)
    (histories probes : List (List U)) :
    let sig (w : List U) : List (List Y) :=
      probes.map (fun v => postBeh M s0 (w ++ [rho]) v)
    let eqH (w1 w2 : List U) : Bool := decide (sig w1 = sig w2)
    let postStates : List S := dedupBy (fun a b => decide (a = b))
      (histories.map (fun w => reachT M s0 (w ++ [rho])))
    classCount eqH histories ≤ postStates.length := by
  intro sig eqH postStates
  unfold classCount
  apply length_le_of_equiv_cover
    (rel := fun w s => reachT M s0 (w ++ [rho]) = s)
    (eqA := eqH)
  · intro w1 w2 s h1 h2
    unfold eqH sig postBeh
    rw [h1, h2]
    exact decide_eq_true rfl
  · exact dedupBy_pairwise_distinct eqH histories
  · intro w hw
    have hw_in : w ∈ histories := dedupBy_mem_sub eqH histories hw
    have hs_in : reachT M s0 (w ++ [rho]) ∈ histories.map (fun w' => reachT M s0 (w' ++ [rho])) :=
      List.mem_map.mpr ⟨w, hw_in, rfl⟩
    -- Any element of a list has an equal representative inside `dedupBy (decide (· = ·))`
    have hrep : ∀ (xs : List S) (x : S), x ∈ xs → x ∈ dedupBy (fun a b => decide (a = b)) xs := by
      intro xs x hx
      induction xs with
      | nil => cases hx
      | cons hd tl ih =>
        unfold dedupBy
        by_cases hany : (dedupBy (fun a b => decide (a = b)) tl).any (fun y => decide (hd = y)) = true
        · simp only [hany, ↓reduceIte]
          cases List.mem_cons.mp hx with
          | inl hxhd =>
            rw [hxhd]
            obtain ⟨y, hy_mem, hy_eq⟩ := List.any_eq_true.mp hany
            have heq : hd = y := of_decide_eq_true hy_eq
            rw [heq]; exact hy_mem
          | inr hxtl => exact ih hxtl
        · simp only [hany]
          cases List.mem_cons.mp hx with
          | inl hxhd => rw [hxhd]; exact List.mem_cons_self
          | inr hxtl => exact List.mem_cons_of_mem hd (ih hxtl)
    exact ⟨reachT M s0 (w ++ [rho]), hrep _ _ hs_in, rfl⟩

/-- Theorem 36 (Boundary 4b — Universal Nested-Reset Monotonicity Theorem `K_{ρ₂} ≤ K_{ρ₁}`):
    Whenever a harder reset `ρ₂` coarsens a softer reset `ρ₁` on a history sample
    (meaning any two histories indistinguishable after `ρ₁` remain indistinguishable
    after `ρ₂`), the behavioural Structural Index is monotonically non-increasing:
    `K_{ρ₂} ≤ K_{ρ₁}`. -/
theorem nested_reset_monotonicity {U Y : Type} [DecidableEq Y]
    (B : List U → List U → Y) (rho1 rho2 : U)
    (histories probes : List (List U))
    (hcoarsen : ∀ w1 w2 : List U,
      probes.map (fun v => B (w1 ++ [rho1]) v) = probes.map (fun v => B (w2 ++ [rho1]) v) →
      probes.map (fun v => B (w1 ++ [rho2]) v) = probes.map (fun v => B (w2 ++ [rho2]) v)) :
    let sig1 (w : List U) : List Y := probes.map (fun v => B (w ++ [rho1]) v)
    let sig2 (w : List U) : List Y := probes.map (fun v => B (w ++ [rho2]) v)
    classCount (fun w1 w2 => decide (sig2 w1 = sig2 w2)) histories ≤
    classCount (fun w1 w2 => decide (sig1 w1 = sig1 w2)) histories := by
  intro sig1 sig2
  unfold classCount
  apply length_le_of_equiv_cover
    (rel := fun w rep => sig1 w = sig1 rep)
    (eqA := fun w1 w2 => decide (sig2 w1 = sig2 w2))
  · intro w1 w2 rep h1 h2
    have h12 : sig1 w1 = sig1 w2 := Eq.trans h1 h2.symm
    exact decide_eq_true (hcoarsen w1 w2 h12)
  · exact dedupBy_pairwise_distinct _ histories
  · intro w hw
    have hw_in : w ∈ histories := dedupBy_mem_sub _ histories hw
    -- Every element of `histories` matches a `sig1`-representative in `dedupBy eq1 histories`
    have hrep : ∀ (xs : List (List U)) (x : List U), x ∈ xs →
        ∃ r, r ∈ dedupBy (fun a b => decide (sig1 a = sig1 b)) xs ∧ sig1 x = sig1 r := by
      intro xs x hx
      induction xs with
      | nil => cases hx
      | cons hd tl ih =>
        unfold dedupBy
        by_cases hany : (dedupBy (fun a b => decide (sig1 a = sig1 b)) tl).any (fun y => decide (sig1 hd = sig1 y)) = true
        · simp only [hany, ↓reduceIte]
          cases List.mem_cons.mp hx with
          | inl hxhd =>
            rw [hxhd]
            obtain ⟨y, hy_mem, hy_eq⟩ := List.any_eq_true.mp hany
            exact ⟨y, hy_mem, of_decide_eq_true hy_eq⟩
          | inr hxtl => exact ih hxtl
        · simp only [hany]
          cases List.mem_cons.mp hx with
          | inl hxhd => rw [hxhd]; exact ⟨hd, List.mem_cons_self, rfl⟩
          | inr hxtl =>
            obtain ⟨r, hr_mem, hr_eq⟩ := ih hxtl
            exact ⟨r, List.mem_cons_of_mem hd hr_mem, hr_eq⟩
    exact hrep histories w hw_in

/-- Concrete two-tier state-and-law system: fast transient state `x : Int` plus
    structural law bit `law : Bool`.
    Input alphabet `ResetU`:
    - `drive k`: drives fast state `x ↦ x + k` (transient state excursion, law unchanged);
    - `rewire`: flips structural law `law ↦ !law`;
    - `resetState`: resets fast state `x ↦ 0` while preserving structural law `law`;
    - `probe`: emits `if law then x + 1 else x + 2` (so at `x = 0`, `false -> 2`, `true -> 1`). -/
inductive ResetU where
  | drive : Int → ResetU
  | rewire : ResetU
  | resetState : ResetU
  | probe : ResetU
deriving DecidableEq, Repr

def twoTierMachine : Transducer (Int × Bool) ResetU Int where
  step := fun ⟨x, l⟩ u =>
    match u with
    | .drive k    => (x + k, l)
    | .rewire     => (x, !l)
    | .resetState => (0, l)
    | .probe      => (x, l)
  out := fun ⟨x, l⟩ u =>
    match u with
    | .probe => if l then x + 1 else x + 2
    | _      => 0

/-- Theorem 37 (Boundary 4b — Reset Invariance Under Stationary Transient State Excursion):
    Any two histories `w1, w2` that drive the fast transient state to arbitrary distinct
    excursions `k1, k2 : Int` without changing the structural law collapse to IDENTICAL
    post-reset behavioral continuations after `resetState` (`ΔK_ρ = 0`). -/
theorem stationary_excursion_reset_invariant (k1 k2 : Int) (v : List ResetU) :
    postBeh twoTierMachine (0, false) ([.drive k1, .resetState]) v =
    postBeh twoTierMachine (0, false) ([.drive k2, .resetState]) v := by
  unfold postBeh reachT twoTierMachine
  rfl

/-- Theorem 38 (Boundary 4b — Strict Jump Detection Under True Dynamical-Law Rewiring):
    When a structural rewiring event `.rewire` occurs, the pre-rewiring history
    `[.drive k1]` and post-rewiring history `[.drive k1, .rewire]` remain strictly
    distinguishable after `.resetState`, raising the finite Structural Index strictly
    from `K_ρ = 1` (excursion-only pair) to `K_ρ = 2` (pre + post rewiring pair). -/
theorem law_rewiring_strict_index_jump (k1 k2 : Int) :
    let B := postBeh twoTierMachine (0, false)
    let probes : List (List ResetU) := [[.probe]]
    let sig (w : List ResetU) := probes.map (fun v => B (w ++ [.resetState]) v)
    let eqH (w1 w2 : List ResetU) := decide (sig w1 = sig w2)
    classCount eqH [[.drive k1], [.drive k2]] = 1 ∧
    classCount eqH [[.drive k1], [.drive k1, .rewire]] = 2 := by
  intro B probes sig eqH
  have hs1 : sig [.drive k1] = [[2]] := rfl
  have hs2 : sig [.drive k2] = [[2]] := rfl
  have hsr : sig [.drive k1, .rewire] = [[1]] := rfl
  constructor
  · unfold classCount dedupBy eqH
    simp [dedupBy, hs1, hs2]
  · unfold classCount dedupBy eqH
    simp [dedupBy, hs1, hsr]

end Boundary4bStructuralIndex

/-! ## Section 7: Composite Four-Boundary Atlas Master Soundness Theorem -/

/-- Theorem 39 (Composite Four-Boundary Event-to-Dynamics Identifiability Atlas Soundness):
    Unifies all four formal identifiability obstructions and positive recovery criteria
    into a single machine-checked conjunction. -/
theorem four_boundary_atlas_master_soundness :
    (¬ Identifiable unperturbedRaster isStableModel ∧ ¬ FactorsThrough1D twoPulseWitnessJ) ∧
    (¬ Identifiable passiveBoundaryObs hasInteriorCycle ∧
     Identifiable activeProbeObs hasInteriorCycle ∧
     ¬ Identifiable observedGapOnly jointSpectralGap) ∧
    (¬ Identifiable obsLatent2 (fun s => s.A) ∧
     (CMat2.clickRate CMat2.L0_diag CMat2.rho0_pure, CMat2.clickRate CMat2.L1_diag CMat2.rho0_pure) ≠
     (CMat2.clickRate CMat2.Lp_mix CMat2.rho0_pure, CMat2.clickRate CMat2.Lm_mix CMat2.rho0_pure)) ∧
    (¬ Identifiable singleArchiveExpected (fun m => m.rate.num * 1)) := by
  refine ⟨⟨boundary1_passive_stability_nonidentifiable,
           boundary1_two_pulse_refutes_1D⟩,
          ⟨boundary2_interior_cycle_nonidentifiable,
           boundary2_active_probe_recovers_cycle,
           boundary2_silent_factor_gap_nonidentifiable⟩,
          ⟨boundary3_latent_coordinates_nonidentifiable,
           CMat2.boundary3_marked_channels_separate_unravelings⟩,
          boundary4_single_archive_nonidentifiable⟩

end Noetarium.SNN.EventIdentifiabilityAtlas
