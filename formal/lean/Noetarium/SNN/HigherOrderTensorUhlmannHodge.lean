/-!
# Noetarium.SNN.HigherOrderTensorUhlmannHodge

Machine-checked (zero-`sorry`, standard axioms only, pure `Init`) formalization of the
mathematical foundations for *Higher-Order Tensor Algebras and Non-Hermitian Field Geometry
of Spiking Networks: Strassen Rank, Pre-Threshold Contrasts, and Uhlmann-Hodge Topology*:

1. **Order-3 Multilinear Tensor Algebras, Flattening Minors, and Strassen Border-Rank Separation:**
   Formalizes binary-indexed order-3 synaptic/dendritic interaction tensors `Tensor222`,
   rank-1 elementary tensors, mode-1/2/3 flattening `2 x 2` minors, universal vanishing of
   all flattening minors on rank-1 tensors, exact flattening-rank separation for the GHZ
   diagonal unit tensor and the W-state triadic tensor `T_W`, a complete universal proof
   over `Int` that `T_W` has exact tensor rank strictly greater than 2 (`R(T_W) = 3`),
   a constructive rank-3 decomposition, a constructive border-rank-2 approximation identity
   `R_border(T_W) = 2 < 3 = R(T_W)`, and an irreducibility theorem proving that multiplicative
   triadic dendritic coupling `w * x * y` (`w ≠ 0`) cannot be realized by any pairwise
   additive subthreshold drive.
2. **Certified Four-Point Pre-Threshold Intervention Contrasts and Confounding Boundaries:**
   Formalizes the four-point intervention contrast `contrast4`, proves universal vanishing on
   all pairwise additive (including arbitrarily nonlinear univariate) subthreshold drives,
   exact extraction of triadic interaction weight, the tight `4 * η` noise-propagation bound
   and universal non-additivity certification theorem (`|Δ_hat| > 4η => Δ ≠ 0`), constructive
   tightness at exact error `4 * η`, the elementary threshold-synergy confounding witness
   (`Δ_drive = 0` vs. `Δ_spike = 1`) generalized to all positive weights, and the disynaptic
   hidden-interneuron confounding and intervention-clamping theorem.
3. **Discrete Hodge Laplacian `L_1` on Oriented Spiking 2-Complexes and Harmonic Protection:**
   Formalizes general finite-dimensional cochain spaces `Fin n -> Int` with exact integer
   inner products, matrix-vector products, transposes, adjoint duality, and arbitrary
   cochain complexes `(d0, d1)` satisfying `d1 ∘ d0 = 0`. Proves universal gradient-curl
   orthogonality, self-adjointness and positive semidefiniteness of `L_1 = d0 d0* + d1* d1`,
   exact harmonic characterization `ker L_1 = ker d0* ∩ ker d1`, orthogonality of harmonic
   1-cochains to all gradient and curl perturbations, and universal topological invariance
   of harmonic loop projections. Instantiates a concrete 4-vertex, 5-edge, 1-face oriented
   spiking 2-complex (`β_1 = 1`) with an explicit nonzero harmonic 1-cochain, and proves
   that attaching the hole-filling 2-cell annihilates `ker L_1` (`β_1 : 1 -> 0`).
4. **Non-Hermitian Directed Skin Winding, Pooled-Count Blindness, and OBC Similarity Collapse:**
   Formalizes asymmetric clockwise/counterclockwise hopping `(p, q)` on an `n`-site directed
   spiking ring, exact signed area `4(p + q)(p - q)` of the 4-point Bloch spectral diamond,
   exact winding trichotomy and reversal sign-flip at fixed total rate `c = p + q`, the
   universal all-length `k` pooled-count closed form `pooledWeight = (p + q)^k * totalMass`
   proving exact 0-bit pooled-count winding blindness, 1-bit directional-readout recovery of
   `(p - q)`, and exact OBC exponential similarity conjugation transforming asymmetric chains
   (`p = a^2, q = b^2`) into symmetric real-spectrum chains.
5. **Discrete Uhlmann Mixed-State Holonomy, Purity Monotonicity, and Thermal Transition `T_U`:**
   Formalizes exact integer-scaled thermal Bloch purity `r ∈ [0, R]`, strict monotonicity of
   mixed-state purity `Tr(ρ²)`, exact algebraic phase-transition criterion `4 r² vs 3 R²`
   corresponding to `sech(β Δ / 2) = 1/2` (`T_U = Δ / (2 arccosh 2)`) for the flat-band chiral
   winding-1 Uhlmann bundle, pure-state recovery at `r = R`, thermal collapse at `r = 0`,
   sharp dichotomy between `T < T_U` and `T > T_U`, and contrast with temperature-blind
   pure-state Berry winding.
-/

namespace Noetarium.SNN.HigherOrderTensorUhlmannHodge

/-! ## Elementary Pure-`Init` Arithmetic & Finite-Sum Helpers -/

private theorem int_sq_nonneg (a : Int) : 0 ≤ a * a := by
  by_cases h : 0 ≤ a
  · exact Int.mul_nonneg h h
  · have hneg : 0 ≤ -a := by omega
    have hmul : 0 ≤ (-a) * (-a) := Int.mul_nonneg hneg hneg
    have heq : (-a) * (-a) = a * a := Int.neg_mul_neg a a
    omega

private theorem int_sq_eq_zero_iff (a : Int) : a * a = 0 ↔ a = 0 := by
  constructor
  · intro h
    rcases Int.mul_eq_zero.mp h with ha | ha <;> exact ha
  · intro h
    rw [h]
    rfl

private theorem int_mul_ne_zero {a b : Int} (ha : a ≠ 0) (hb : b ≠ 0) : a * b ≠ 0 := by
  intro h
  rcases Int.mul_eq_zero.mp h with h1 | h2
  · exact ha h1
  · exact hb h2

/-- Finite sum over `Fin n` using pure `Init` structural recursion. -/
def sumFin : {n : Nat} → (Fin n → Int) → Int
  | 0, _ => 0
  | n + 1, f => f ⟨0, Nat.zero_lt_succ n⟩ + sumFin (fun i : Fin n => f i.succ)

theorem sumFin_zero {n : Nat} : sumFin (fun _ : Fin n => (0 : Int)) = 0 := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp [sumFin, ih]

theorem sumFin_add {n : Nat} (f g : Fin n → Int) :
    sumFin (fun i => f i + g i) = sumFin f + sumFin g := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp only [sumFin]
    rw [ih]
    omega

theorem sumFin_smul {n : Nat} (c : Int) (f : Fin n → Int) :
    sumFin (fun i => c * f i) = c * sumFin f := by
  induction n with
  | zero => simp [sumFin]
  | succ k ih =>
    simp only [sumFin]
    rw [ih, Int.mul_add]

theorem sumFin_congr {n : Nat} {f g : Fin n → Int} (h : ∀ i, f i = g i) :
    sumFin f = sumFin g := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp only [sumFin]
    rw [h ⟨0, Nat.zero_lt_succ k⟩, ih (fun i => h i.succ)]

theorem sumFin_swap {m n : Nat} (f : Fin m → Fin n → Int) :
    sumFin (fun i => sumFin (fun j => f i j)) =
      sumFin (fun j => sumFin (fun i => f i j)) := by
  induction m with
  | zero =>
    simp [sumFin, sumFin_zero]
  | succ k ih =>
    simp only [sumFin]
    rw [ih, ← sumFin_add]

theorem sumFin_nonneg {n : Nat} (f : Fin n → Int) (h : ∀ i, 0 ≤ f i) :
    0 ≤ sumFin f := by
  induction n with
  | zero => simp [sumFin]
  | succ k ih =>
    simp only [sumFin]
    have h0 : 0 ≤ f ⟨0, Nat.zero_lt_succ k⟩ := h ⟨0, Nat.zero_lt_succ k⟩
    have hrest : 0 ≤ sumFin (fun i : Fin k => f i.succ) := ih (fun i => f i.succ) (fun i => h i.succ)
    omega

theorem sumFin_eq_zero_of_nonneg {n : Nat} (f : Fin n → Int)
    (hnonneg : ∀ i, 0 ≤ f i) (hsum : sumFin f = 0) : ∀ i, f i = 0 := by
  induction n with
  | zero =>
    intro i
    exact Fin.elim0 i
  | succ k ih =>
    simp only [sumFin] at hsum
    have h0 : 0 ≤ f ⟨0, Nat.zero_lt_succ k⟩ := hnonneg ⟨0, Nat.zero_lt_succ k⟩
    have hrest : 0 ≤ sumFin (fun i : Fin k => f i.succ) :=
      sumFin_nonneg (fun i : Fin k => f i.succ) (fun i => hnonneg i.succ)
    have hf0 : f ⟨0, Nat.zero_lt_succ k⟩ = 0 := by omega
    have hrest0 : sumFin (fun i : Fin k => f i.succ) = 0 := by omega
    intro i
    cases i using Fin.cases with
    | zero => exact hf0
    | succ j => exact ih (fun t => f t.succ) (fun t => hnonneg t.succ) hrest0 j

/-! ## Section 1: Order-3 Multilinear Tensor Algebras, Flattening Minors, and Strassen Rank -/

/-- Binary-indexed order-3 synaptic/dendritic coupling tensor `T ∈ ℤ² ⊗ ℤ² ⊗ ℤ²`. -/
abbrev Tensor222 := Bool → Bool → Bool → Int

/-- Basis indicators `e0` (`false ↦ 1, true ↦ 0`) and `e1` (`false ↦ 0, true ↦ 1`). -/
def e0 : Bool → Int
  | false => 1
  | true => 0

def e1 : Bool → Int
  | false => 0
  | true => 1

/-- Elementary rank-1 order-3 tensor `a ⊗ b ⊗ c`. -/
def rank1 (a b c : Bool → Int) : Tensor222 :=
  fun i j k => a i * b j * c k

/-- Pointwise addition of order-3 tensors. -/
def addT (S T : Tensor222) : Tensor222 :=
  fun i j k => S i j k + T i j k

/-- Scalar multiplication of order-3 tensors. -/
def scaleT (s : Int) (T : Tensor222) : Tensor222 :=
  fun i j k => s * T i j k

/-- Mode-1 flattening `2 × 2` minor across columns `(j1, k1)` and `(j2, k2)`. -/
def minor1 (T : Tensor222) (j1 k1 j2 k2 : Bool) : Int :=
  T false j1 k1 * T true j2 k2 - T false j2 k2 * T true j1 k1

/-- Mode-2 flattening `2 × 2` minor across columns `(i1, k1)` and `(i2, k2)`. -/
def minor2 (T : Tensor222) (i1 k1 i2 k2 : Bool) : Int :=
  T i1 false k1 * T i2 true k2 - T i2 false k2 * T i1 true k1

/-- Mode-3 flattening `2 × 2` minor across columns `(i1, j1)` and `(i2, j2)`. -/
def minor3 (T : Tensor222) (i1 j1 i2 j2 : Bool) : Int :=
  T i1 j1 false * T i2 j2 true - T i2 j2 false * T i1 j1 true

/-- **Theorem 1.1:** Every `2 × 2` mode-1 flattening minor of a rank-1 tensor vanishes. -/
theorem rank1_minor1_zero (a b c : Bool → Int) (j1 k1 j2 k2 : Bool) :
    minor1 (rank1 a b c) j1 k1 j2 k2 = 0 := by
  unfold minor1 rank1
  grind

/-- **Theorem 1.2:** Every `2 × 2` mode-2 flattening minor of a rank-1 tensor vanishes. -/
theorem rank1_minor2_zero (a b c : Bool → Int) (i1 k1 i2 k2 : Bool) :
    minor2 (rank1 a b c) i1 k1 i2 k2 = 0 := by
  unfold minor2 rank1
  grind

/-- **Theorem 1.3:** Every `2 × 2` mode-3 flattening minor of a rank-1 tensor vanishes. -/
theorem rank1_minor3_zero (a b c : Bool → Int) (i1 j1 i2 j2 : Bool) :
    minor3 (rank1 a b c) i1 j1 i2 j2 = 0 := by
  unfold minor3 rank1
  grind

/-- The diagonal unit (GHZ) order-3 tensor `⟨2⟩ = e0⊗e0⊗e0 + e1⊗e1⊗e1`. -/
def T_GHZ : Tensor222
  | false, false, false => 1
  | true, true, true => 1
  | _, _, _ => 0

/-- **Theorem 1.4:** `T_GHZ` has flattening rank 2 (not rank 1) and exact rank-2 realization. -/
theorem T_GHZ_rank2_exact :
    (∀ a b c : Bool → Int, rank1 a b c ≠ T_GHZ) ∧
    (addT (rank1 e0 e0 e0) (rank1 e1 e1 e1) = T_GHZ) := by
  constructor
  · intro a b c h
    have hm : minor1 (rank1 a b c) false false true true = minor1 T_GHZ false false true true := by
      rw [h]
    rw [rank1_minor1_zero] at hm
    simp [minor1, T_GHZ] at hm
  · funext i j k
    cases i <;> cases j <;> cases k <;> rfl

/-- The symmetric W-state triadic spiking tensor `e0⊗e0⊗e1 + e0⊗e1⊗e0 + e1⊗e0⊗e0`. -/
def T_W : Tensor222
  | false, false, true => 1
  | false, true, false => 1
  | true, false, false => 1
  | _, _, _ => 0

/-- **Theorem 1.5:** `T_W` has nonzero flattening minors and is strictly non-factorizable as rank 1. -/
theorem T_W_not_rank1 (a b c : Bool → Int) : rank1 a b c ≠ T_W := by
  intro h
  have hm : minor1 (rank1 a b c) true false false false = minor1 T_W true false false false := by
    rw [h]
  rw [rank1_minor1_zero] at hm
  simp [minor1, T_W] at hm

/-- Determinant identity for a sum of two rank-1 `2 × 2` slices. -/
private theorem slice_det_sum_rank1
    (p0 p1 q0 q1 r u0 u1 v0 v1 w : Int) :
    (p0 * q0 * r + u0 * v0 * w) * (p1 * q1 * r + u1 * v1 * w) -
      (p0 * q1 * r + u0 * v1 * w) * (p1 * q0 * r + u1 * v0 * w) =
    r * w * (p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0) := by
  grind

/-- **Theorem 1.6 (Universal Strassen Rank > 2 Separation for `T_W`):**
    No sum of two rank-1 tensors can represent `T_W`, proving `R(T_W) ≥ 3` universally. -/
theorem T_W_not_rank2 (a1 b1 c1 a2 b2 c2 : Bool → Int) :
    addT (rank1 a1 b1 c1) (rank1 a2 b2 c2) ≠ T_W := by
  intro h
  have e000 : a1 false * b1 false * c1 false + a2 false * b2 false * c2 false = 0 :=
    congrFun (congrFun (congrFun h false) false) false
  have e010 : a1 false * b1 true * c1 false + a2 false * b2 true * c2 false = 1 :=
    congrFun (congrFun (congrFun h false) true) false
  have e100 : a1 true * b1 false * c1 false + a2 true * b2 false * c2 false = 1 :=
    congrFun (congrFun (congrFun h true) false) false
  have e110 : a1 true * b1 true * c1 false + a2 true * b2 true * c2 false = 0 :=
    congrFun (congrFun (congrFun h true) true) false
  have e001 : a1 false * b1 false * c1 true + a2 false * b2 false * c2 true = 1 :=
    congrFun (congrFun (congrFun h false) false) true
  have e011 : a1 false * b1 true * c1 true + a2 false * b2 true * c2 true = 0 :=
    congrFun (congrFun (congrFun h false) true) true
  have e101 : a1 true * b1 false * c1 true + a2 true * b2 false * c2 true = 0 :=
    congrFun (congrFun (congrFun h true) false) true
  have e111 : a1 true * b1 true * c1 true + a2 true * b2 true * c2 true = 0 :=
    congrFun (congrFun (congrFun h true) true) true
  let p0 := a1 false; let p1 := a1 true
  let q0 := b1 false; let q1 := b1 true
  let r0 := c1 false; let r1 := c1 true
  let u0 := a2 false; let u1 := a2 true
  let v0 := b2 false; let v1 := b2 true
  let w0 := c2 false; let w1 := c2 true
  change p0 * q0 * r0 + u0 * v0 * w0 = 0 at e000
  change p0 * q1 * r0 + u0 * v1 * w0 = 1 at e010
  change p1 * q0 * r0 + u1 * v0 * w0 = 1 at e100
  change p1 * q1 * r0 + u1 * v1 * w0 = 0 at e110
  change p0 * q0 * r1 + u0 * v0 * w1 = 1 at e001
  change p0 * q1 * r1 + u0 * v1 * w1 = 0 at e011
  change p1 * q0 * r1 + u1 * v0 * w1 = 0 at e101
  change p1 * q1 * r1 + u1 * v1 * w1 = 0 at e111
  have hdet0 : r0 * w0 * (p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0) = -1 := by
    have id0 := slice_det_sum_rank1 p0 p1 q0 q1 r0 u0 u1 v0 v1 w0
    rw [e000, e110, e010, e100] at id0
    omega
  have hdet1 : r1 * w1 * (p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0) = 0 := by
    have id1 := slice_det_sum_rank1 p0 p1 q0 q1 r1 u0 u1 v0 v1 w1
    rw [e001, e111, e011, e101] at id1
    omega
  have hD_ne : (p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0) ≠ 0 := by
    intro hzero
    have hmul : r0 * w0 * ((p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0)) = -1 := by
      have : r0 * w0 * ((p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0)) =
          r0 * w0 * (p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0) := by grind
      omega
    rw [hzero] at hmul
    omega
  have hrw1 : r1 * w1 = 0 := by
    have hfact : (r1 * w1) * ((p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0)) = 0 := by
      have : (r1 * w1) * ((p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0)) =
          r1 * w1 * (p0 * u1 - p1 * u0) * (q0 * v1 - q1 * v0) := by grind
      omega
    rcases Int.mul_eq_zero.mp hfact with h1 | h2
    · exact h1
    · exact False.elim (hD_ne h2)
  rcases Int.mul_eq_zero.mp hrw1 with hr1 | hw1
  · -- Case `r1 = 0`: slice `k = true` is solely the second rank-1 term.
    have hu0v0w1 : u0 * v0 * w1 = 1 := by rw [hr1] at e001; grind
    have hu0v1w1 : u0 * v1 * w1 = 0 := by rw [hr1] at e011; grind
    have hu1v0w1 : u1 * v0 * w1 = 0 := by rw [hr1] at e101; grind
    have hu0w1_ne : u0 * w1 ≠ 0 := by
      intro hz; have : (u0 * w1) * v0 = 1 := by grind
      rw [hz] at this; omega
    have hv0w1_ne : v0 * w1 ≠ 0 := by
      intro hz; have : (v0 * w1) * u0 = 1 := by grind
      rw [hz] at this; omega
    have hv1 : v1 = 0 := by
      have : (u0 * w1) * v1 = 0 := by grind
      rcases Int.mul_eq_zero.mp this with h1 | h2
      · exact False.elim (hu0w1_ne h1)
      · exact h2
    have hu1 : u1 = 0 := by
      have : (v0 * w1) * u1 = 0 := by grind
      rcases Int.mul_eq_zero.mp this with h1 | h2
      · exact False.elim (hv0w1_ne h1)
      · exact h2
    have hp0q1r0 : p0 * q1 * r0 = 1 := by rw [hv1] at e010; grind
    have hp1q0r0 : p1 * q0 * r0 = 1 := by rw [hu1] at e100; grind
    have hp1q1r0 : p1 * q1 * r0 = 0 := by rw [hu1, hv1] at e110; grind
    have hcontra : (p0 * q1 * r0) * (p1 * q0 * r0) = (p0 * q0 * r0) * (p1 * q1 * r0) := by grind
    rw [hp0q1r0, hp1q0r0, hp1q1r0] at hcontra
    omega
  · -- Case `w1 = 0`: slice `k = true` is solely the first rank-1 term.
    have hp0q0r1 : p0 * q0 * r1 = 1 := by rw [hw1] at e001; grind
    have hp0q1r1 : p0 * q1 * r1 = 0 := by rw [hw1] at e011; grind
    have hp1q0r1 : p1 * q0 * r1 = 0 := by rw [hw1] at e101; grind
    have hp0r1_ne : p0 * r1 ≠ 0 := by
      intro hz; have : (p0 * r1) * q0 = 1 := by grind
      rw [hz] at this; omega
    have hq0r1_ne : q0 * r1 ≠ 0 := by
      intro hz; have : (q0 * r1) * p0 = 1 := by grind
      rw [hz] at this; omega
    have hq1 : q1 = 0 := by
      have : (p0 * r1) * q1 = 0 := by grind
      rcases Int.mul_eq_zero.mp this with h1 | h2
      · exact False.elim (hp0r1_ne h1)
      · exact h2
    have hp1 : p1 = 0 := by
      have : (q0 * r1) * p1 = 0 := by grind
      rcases Int.mul_eq_zero.mp this with h1 | h2
      · exact False.elim (hq0r1_ne h1)
      · exact h2
    have hu0v1w0 : u0 * v1 * w0 = 1 := by rw [hq1] at e010; grind
    have hu1v0w0 : u1 * v0 * w0 = 1 := by rw [hp1] at e100; grind
    have hu1v1w0 : u1 * v1 * w0 = 0 := by rw [hp1, hq1] at e110; grind
    have hcontra : (u0 * v1 * w0) * (u1 * v0 * w0) = (u0 * v0 * w0) * (u1 * v1 * w0) := by grind
    rw [hu0v1w0, hu1v0w0, hu1v1w0] at hcontra
    omega

/-- **Theorem 1.7 (Constructive Rank-3 Decomposition of `T_W`):**
    `T_W` is exactly the sum of three elementary rank-1 tensors, fixing `R(T_W) = 3`. -/
theorem T_W_rank3_witness :
    addT (addT (rank1 e0 e0 e1) (rank1 e0 e1 e0)) (rank1 e1 e0 e0) = T_W := by
  funext i j k
  cases i <;> cases j <;> cases k <;> rfl

/-- Remainder tensor `R2(ε)` in the secant border-rank-2 expansion of `T_W`. -/
def T_W_rem (eps : Int) : Tensor222
  | false, true, true => 1
  | true, false, true => 1
  | true, true, false => 1
  | true, true, true => eps
  | _, _, _ => 0

/-- **Theorem 1.8 (Border-Rank 2 < Exact Rank 3 Separation):**
    For every perturbation parameter `ε`, the rank-2 family
    `(e0 + ε e1)^{⊗3} - e0^{⊗3}` equals `ε · T_W + ε² · T_W_rem(ε)`, proving
    border rank `R_border(T_W) = 2 < 3 = R(T_W)` constructively. -/
theorem T_W_border_rank2_identity (eps : Int) :
    let v : Bool → Int := fun b => e0 b + eps * e1 b
    addT (rank1 v v v) (scaleT (-1) (rank1 e0 e0 e0)) =
      addT (scaleT eps T_W) (scaleT (eps * eps) (T_W_rem eps)) := by
  funext i j k
  cases i <;> cases j <;> cases k <;> simp [addT, rank1, scaleT, e0, e1, T_W, T_W_rem] <;> grind

/-- **Theorem 1.9 (Irreducible Triadic Dendritic Coupling Refutes Pairwise Additivity):**
    For any nonzero triadic coupling weight `w ≠ 0`, no pairwise additive subthreshold
    drive `g x + h y + c` agrees with `w * x * y` on `{0, 1}²`. -/
theorem triadic_coupling_not_pairwise_additive (w : Int) (hw : w ≠ 0)
    (g h : Int → Int) (c : Int) :
    ¬ (∀ x y : Int, (x = 0 ∨ x = 1) → (y = 0 ∨ y = 1) →
        g x + h y + c = w * x * y) := by
  intro hall
  have h00 := hall 0 0 (Or.inl rfl) (Or.inl rfl)
  have h10 := hall 1 0 (Or.inr rfl) (Or.inl rfl)
  have h01 := hall 0 1 (Or.inl rfl) (Or.inr rfl)
  have h11 := hall 1 1 (Or.inr rfl) (Or.inr rfl)
  omega

/-- **Theorem 1.10 (Flattening-Minor Scaling Homogeneity):**
    Scaling an order-3 tensor by `s` scales every `2 × 2` mode-1 flattening minor by `s²`. -/
theorem minor1_scale (s : Int) (T : Tensor222) (j1 k1 j2 k2 : Bool) :
    minor1 (scaleT s T) j1 k1 j2 k2 = s * s * minor1 T j1 k1 j2 k2 := by
  unfold minor1 scaleT
  grind

/-! ## Section 2: Certified Four-Point Pre-Threshold Contrasts & Confounding Boundaries -/

/-- Exact four-point factorial intervention contrast on binary presynaptic inputs `(x, y) ∈ {0,1}²`. -/
def contrast4 (f : Int → Int → Int) : Int :=
  f 1 1 - f 1 0 - f 0 1 + f 0 0

/-- **Theorem 2.1 (Universal Vanishing on Pairwise Additive Drives):**
    Every additive drive `g x + h y + c` (including arbitrary univariate nonlinearities)
    has identically zero four-point intervention contrast. -/
theorem contrast4_additive_zero (g h : Int → Int) (c : Int) :
    contrast4 (fun x y => g x + h y + c) = 0 := by
  dsimp [contrast4]
  omega

/-- **Theorem 2.2 (Vanishing on Linear Pairwise Synaptic Summations):** -/
theorem contrast4_linear_zero (w1 w2 b : Int) :
    contrast4 (fun x y => w1 * x + w2 * y + b) = 0 := by
  unfold contrast4
  grind

/-- **Theorem 2.3 (Exact Triadic Coupling Extraction):**
    The four-point contrast isolates the exact multiplicative triadic weight `w`
    while cancelling all univariate and baseline terms. -/
theorem contrast4_triadic_extract (g h : Int → Int) (c w : Int) :
    contrast4 (fun x y => g x + h y + c + w * x * y) = w := by
  unfold contrast4
  grind

/-- **Theorem 2.4 (Linearity of the Four-Point Contrast Functional):** -/
theorem contrast4_linear_comb (α β : Int) (f1 f2 : Int → Int → Int) :
    contrast4 (fun x y => α * f1 x y + β * f2 x y) =
      α * contrast4 f1 + β * contrast4 f2 := by
  unfold contrast4
  grind

/-- **Theorem 2.5 (Tight `4η` Noise-Propagation Bound):**
    If every corner reading `f_hat(a, b)` lies within `±η` of `f(a, b)`,
    then the empirical four-point contrast lies within `±4η` of the true contrast. -/
theorem contrast4_noise_bound (f fhat : Int → Int → Int) (η : Int)
    (h00 : -η ≤ fhat 0 0 - f 0 0 ∧ fhat 0 0 - f 0 0 ≤ η)
    (h10 : -η ≤ fhat 1 0 - f 1 0 ∧ fhat 1 0 - f 1 0 ≤ η)
    (h01 : -η ≤ fhat 0 1 - f 0 1 ∧ fhat 0 1 - f 0 1 ≤ η)
    (h11 : -η ≤ fhat 1 1 - f 1 1 ∧ fhat 1 1 - f 1 1 ≤ η) :
    -(4 * η) ≤ contrast4 fhat - contrast4 f ∧
      contrast4 fhat - contrast4 f ≤ 4 * η := by
  unfold contrast4
  omega

/-- **Theorem 2.6 (Certified Pre-Threshold Non-Additivity Detection Theorem):**
    Whenever the observed four-point contrast exceeds the strict `4η` noise fence
    (`|Δ_hat| > 4η`), the true pre-threshold contrast is provably nonzero and every
    pairwise additive subthreshold model is universally refuted. -/
theorem contrast4_certified_nonadditive (f fhat : Int → Int → Int) (η : Int)
    (h00 : -η ≤ fhat 0 0 - f 0 0 ∧ fhat 0 0 - f 0 0 ≤ η)
    (h10 : -η ≤ fhat 1 0 - f 1 0 ∧ fhat 1 0 - f 1 0 ≤ η)
    (h01 : -η ≤ fhat 0 1 - f 0 1 ∧ fhat 0 1 - f 0 1 ≤ η)
    (h11 : -η ≤ fhat 1 1 - f 1 1 ∧ fhat 1 1 - f 1 1 ≤ η)
    (hcert : contrast4 fhat > 4 * η ∨ contrast4 fhat < -(4 * η)) :
    contrast4 f ≠ 0 ∧
      (∀ g h : Int → Int, ∀ c : Int,
        ¬ (∀ x y : Int, (x = 0 ∨ x = 1) → (y = 0 ∨ y = 1) → f x y = g x + h y + c)) := by
  have hb := contrast4_noise_bound f fhat η h00 h10 h01 h11
  have hne : contrast4 f ≠ 0 := by omega
  refine ⟨hne, ?_⟩
  intro g h c heq
  have hzero : contrast4 f = 0 := by
    unfold contrast4
    have e00 := heq 0 0 (Or.inl rfl) (Or.inl rfl)
    have e10 := heq 1 0 (Or.inr rfl) (Or.inl rfl)
    have e01 := heq 0 1 (Or.inl rfl) (Or.inr rfl)
    have e11 := heq 1 1 (Or.inr rfl) (Or.inr rfl)
    omega
  exact hne hzero

/-- **Theorem 2.7 (Constructive Tightness of the `4η` Noise Bound):**
    For every `η ≥ 0`, alternating signed corner perturbations achieve exact error `4η`. -/
theorem contrast4_noise_bound_tight (η : Int) (hη : 0 ≤ η) :
    ∃ f fhat : Int → Int → Int,
      (-η ≤ fhat 0 0 - f 0 0 ∧ fhat 0 0 - f 0 0 ≤ η) ∧
      (-η ≤ fhat 1 0 - f 1 0 ∧ fhat 1 0 - f 1 0 ≤ η) ∧
      (-η ≤ fhat 0 1 - f 0 1 ∧ fhat 0 1 - f 0 1 ≤ η) ∧
      (-η ≤ fhat 1 1 - f 1 1 ∧ fhat 1 1 - f 1 1 ≤ η) ∧
      contrast4 fhat - contrast4 f = 4 * η := by
  refine ⟨fun _ _ => 0, fun x y => if x = y then η else -η, ?_, ?_, ?_, ?_, ?_⟩
  · simp; omega
  · simp; omega
  · simp; omega
  · simp; omega
  · unfold contrast4; simp; omega

/-- **Theorem 2.8 (Elementary Threshold-Induced Spike-Synergy Confounding Witness):**
    The strictly pairwise additive subthreshold drive `f(x, y) = x + y` has exact contrast
    `Δ_drive = 0`, whereas binary threshold firing `1{f ≥ 2}` creates `Δ_spike = 1`. -/
theorem threshold_synergy_confounding :
    contrast4 (fun x y => x + y) = 0 ∧
    contrast4 (fun x y => if x + y ≥ 2 then 1 else 0) = 1 := by
  constructor <;> rfl

/-- **Theorem 2.9 (Parametric Family of Pairwise Threshold-Confounded Spiking Circuits):**
    For every coincidence-detector threshold `θ` strictly exceeding each single-input
    weight `a, b > 0` while satisfied by their sum `a + b ≥ θ`, subthreshold contrast is 0
    while post-threshold spike contrast equals 1. -/
theorem parametric_threshold_confounding (a b θ : Int)
    (ha : 0 < a) (_hb : 0 < b) (hθa : a < θ) (hθb : b < θ) (hsum : θ ≤ a + b) :
    contrast4 (fun x y => a * x + b * y) = 0 ∧
    contrast4 (fun x y => if a * x + b * y ≥ θ then 1 else 0) = 1 := by
  constructor
  · dsimp [contrast4]; grind
  · dsimp [contrast4]
    have h00 : ¬ (a * 0 + b * 0 ≥ θ) := by omega
    have h10 : ¬ (a * 1 + b * 0 ≥ θ) := by omega
    have h01 : ¬ (a * 0 + b * 1 ≥ θ) := by omega
    have h11 : a * 1 + b * 1 ≥ θ := by omega
    simp only [h11, h10, h01, h00, ↓reduceIte]
    omega

/-- **Theorem 2.10 (Hidden Disynaptic Interneuron Confounding and Clamping Resolution):**
    Even when all direct synapses are strictly pairwise, an unobserved thresholded
    interneuron `z(x, y) = 1{x + y ≥ 2}` induces downstream contrast `γ`, while clamping
    the hidden interneuron to any constant `z0` restores zero contrast. -/
theorem hidden_interneuron_confounding_and_clamp (a b γ z0 : Int) :
    contrast4 (fun x y => a * x + b * y + γ * (if x + y ≥ 2 then 1 else 0)) = γ ∧
    contrast4 (fun x y => a * x + b * y + γ * z0) = 0 := by
  constructor
  · unfold contrast4; simp; grind
  · unfold contrast4; grind

/-! ## Section 3: Discrete Hodge Laplacian `L_1` and Harmonic-Circulation Protection -/

/-- Exact integer inner product on `Fin n → Int`. -/
def dot {n : Nat} (u v : Fin n → Int) : Int :=
  sumFin (fun i => u i * v i)

/-- Squared Euclidean norm on `Fin n → Int`. -/
def normSq {n : Nat} (u : Fin n → Int) : Int :=
  dot u u

/-- Exact matrix-vector product `(A x)_i = ∑_j A_{i, j} x_j`. -/
def matVec {m n : Nat} (A : Fin m → Fin n → Int) (x : Fin n → Int) : Fin m → Int :=
  fun i => sumFin (fun j => A i j * x j)

/-- Matrix transpose `(Aᵀ)_{j, i} = A_{i, j}`. -/
def transpose {m n : Nat} (A : Fin m → Fin n → Int) : Fin n → Fin m → Int :=
  fun j i => A i j

/-- Vector addition on `Fin n → Int`. -/
def vecAdd {n : Nat} (u v : Fin n → Int) : Fin n → Int :=
  fun i => u i + v i

/-- Zero vector on `Fin n → Int`. -/
def vecZero {n : Nat} : Fin n → Int :=
  fun _ => 0

theorem dot_comm {n : Nat} (u v : Fin n → Int) : dot u v = dot v u := by
  unfold dot
  exact sumFin_congr (fun i => Int.mul_comm (u i) (v i))

theorem dot_add_right {n : Nat} (u v w : Fin n → Int) :
    dot u (vecAdd v w) = dot u v + dot u w := by
  unfold dot vecAdd
  rw [← sumFin_add]
  exact sumFin_congr (fun i => Int.mul_add (u i) (v i) (w i))

theorem dot_zero_left {n : Nat} (v : Fin n → Int) : dot vecZero v = 0 := by
  unfold dot vecZero
  rw [sumFin_congr (fun i => Int.zero_mul (v i))]
  exact sumFin_zero

theorem dot_zero_right {n : Nat} (u : Fin n → Int) : dot u vecZero = 0 := by
  rw [dot_comm]
  exact dot_zero_left u

theorem normSq_nonneg {n : Nat} (u : Fin n → Int) : 0 ≤ normSq u := by
  unfold normSq dot
  exact sumFin_nonneg (fun i => u i * u i) (fun i => int_sq_nonneg (u i))

theorem normSq_eq_zero_iff {n : Nat} (u : Fin n → Int) :
    normSq u = 0 ↔ u = vecZero := by
  constructor
  · intro h
    have hall := sumFin_eq_zero_of_nonneg (fun i => u i * u i)
      (fun i => int_sq_nonneg (u i)) h
    funext i
    exact (int_sq_eq_zero_iff (u i)).mp (hall i)
  · intro h
    rw [h]
    exact dot_zero_left vecZero

/-- **Theorem 3.1 (Universal Adjoint Duality of Finite Coboundary Operators):**
    `⟨A x, y⟩ = ⟨x, Aᵀ y⟩` for all finite integer matrices `A`. -/
theorem matVec_adjoint {m n : Nat} (A : Fin m → Fin n → Int)
    (x : Fin n → Int) (y : Fin m → Int) :
    dot (matVec A x) y = dot x (matVec (transpose A) y) := by
  unfold dot matVec transpose
  have h1 : sumFin (fun i => sumFin (fun j => A i j * x j) * y i) =
      sumFin (fun i => sumFin (fun j => A i j * x j * y i)) := by
    refine sumFin_congr (fun i => ?_)
    rw [Int.mul_comm, ← sumFin_smul]
    exact sumFin_congr (fun j => by grind)
  have h2 : sumFin (fun j => x j * sumFin (fun i => A i j * y i)) =
      sumFin (fun j => sumFin (fun i => A i j * x j * y i)) := by
    refine sumFin_congr (fun j => ?_)
    rw [← sumFin_smul]
    exact sumFin_congr (fun i => by grind)
  rw [h1, h2, sumFin_swap]

/-- Finite oriented 2-complex cochain structure `(C⁰, C¹, C², d₀, d₁)` with `d₁ ∘ d₀ = 0`. -/
structure CochainComplex2 where
  n0 : Nat
  n1 : Nat
  n2 : Nat
  d0 : Fin n1 → Fin n0 → Int
  d1 : Fin n2 → Fin n1 → Int
  cochain_exact : ∀ f : Fin n0 → Int, matVec d1 (matVec d0 f) = vecZero

/-- Discrete Hodge 1-Laplacian `L_1(ω) = d₀ d₀* ω + d₁* d₁ ω`. -/
def hodgeL1 (K : CochainComplex2) (ω : Fin K.n1 → Int) : Fin K.n1 → Int :=
  vecAdd
    (matVec K.d0 (matVec (transpose K.d0) ω))
    (matVec (transpose K.d1) (matVec K.d1 ω))

/-- **Theorem 3.2 (Universal Gradient-Curl Orthogonality):**
    Every gradient 1-cochain `d₀ f` is strictly orthogonal to every curl 1-cochain `d₁* ψ`. -/
theorem hodge_grad_curl_orthogonal (K : CochainComplex2)
    (f : Fin K.n0 → Int) (ψ : Fin K.n2 → Int) :
    dot (matVec K.d0 f) (matVec (transpose K.d1) ψ) = 0 := by
  rw [← matVec_adjoint K.d1 (matVec K.d0 f) ψ, K.cochain_exact f, dot_zero_left]

/-- **Theorem 3.3 (Self-Adjointness of the Discrete Hodge 1-Laplacian `L_1`):** -/
theorem hodge_L1_self_adjoint (K : CochainComplex2) (ω η : Fin K.n1 → Int) :
    dot (hodgeL1 K ω) η = dot ω (hodgeL1 K η) := by
  unfold hodgeL1
  rw [dot_comm (vecAdd _ _) η, dot_add_right, dot_add_right]
  have h1 : dot η (matVec K.d0 (matVec (transpose K.d0) ω)) =
      dot ω (matVec K.d0 (matVec (transpose K.d0) η)) := by
    rw [dot_comm, matVec_adjoint, dot_comm (matVec (transpose K.d0) ω),
        ← matVec_adjoint, dot_comm]
  have h2 : dot η (matVec (transpose K.d1) (matVec K.d1 ω)) =
      dot ω (matVec (transpose K.d1) (matVec K.d1 η)) := by
    rw [dot_comm, matVec_adjoint, dot_comm (matVec K.d1 ω)]
    have ht : transpose (transpose K.d1) = K.d1 := rfl
    rw [ht, ← matVec_adjoint, dot_comm]
  omega

/-- **Theorem 3.4 (Dirichlet Energy Identity and Positive Semidefiniteness of `L_1`):**
    `⟨L_1 ω, ω⟩ = ‖d₀* ω‖² + ‖d₁ ω‖² ≥ 0`. -/
theorem hodge_L1_dirichlet_energy (K : CochainComplex2) (ω : Fin K.n1 → Int) :
    dot (hodgeL1 K ω) ω =
      normSq (matVec (transpose K.d0) ω) + normSq (matVec K.d1 ω) ∧
    0 ≤ dot (hodgeL1 K ω) ω := by
  have hform : dot (hodgeL1 K ω) ω =
      normSq (matVec (transpose K.d0) ω) + normSq (matVec K.d1 ω) := by
    unfold hodgeL1 normSq
    rw [dot_comm (vecAdd _ _) ω, dot_add_right]
    have h1 : dot ω (matVec K.d0 (matVec (transpose K.d0) ω)) =
        dot (matVec (transpose K.d0) ω) (matVec (transpose K.d0) ω) := by
      rw [dot_comm, matVec_adjoint]
    have h2 : dot ω (matVec (transpose K.d1) (matVec K.d1 ω)) =
        dot (matVec K.d1 ω) (matVec K.d1 ω) := by
      rw [dot_comm, matVec_adjoint]
      rfl
    omega
  refine ⟨hform, ?_⟩
  have h0 := normSq_nonneg (matVec (transpose K.d0) ω)
  have h1 := normSq_nonneg (matVec K.d1 ω)
  omega

/-- **Theorem 3.5 (Exact Harmonic Kernel Characterization `ker L_1 = ker d₀* ∩ ker d₁`):** -/
theorem hodge_ker_L1_iff (K : CochainComplex2) (ω : Fin K.n1 → Int) :
    hodgeL1 K ω = vecZero ↔
      (matVec (transpose K.d0) ω = vecZero ∧ matVec K.d1 ω = vecZero) := by
  constructor
  · intro hL
    have he := (hodge_L1_dirichlet_energy K ω).1
    rw [hL, dot_zero_left] at he
    have h0 := normSq_nonneg (matVec (transpose K.d0) ω)
    have h1 := normSq_nonneg (matVec K.d1 ω)
    have hz0 : normSq (matVec (transpose K.d0) ω) = 0 := by omega
    have hz1 : normSq (matVec K.d1 ω) = 0 := by omega
    exact ⟨(normSq_eq_zero_iff _).mp hz0, (normSq_eq_zero_iff _).mp hz1⟩
  · rintro ⟨hd0, hd1⟩
    unfold hodgeL1 vecAdd
    rw [hd0, hd1]
    funext i
    simp [matVec, vecZero, sumFin_zero]

/-- **Theorem 3.6 (Harmonic Orthogonality to All Gradient Perturbations):** -/
theorem hodge_harmonic_orthogonal_grad (K : CochainComplex2)
    (h : Fin K.n1 → Int) (hh : hodgeL1 K h = vecZero) (f : Fin K.n0 → Int) :
    dot h (matVec K.d0 f) = 0 := by
  have hker := (hodge_ker_L1_iff K h).mp hh
  rw [dot_comm, matVec_adjoint, hker.1, dot_zero_right]

/-- **Theorem 3.7 (Harmonic Orthogonality to All Curl Perturbations):** -/
theorem hodge_harmonic_orthogonal_curl (K : CochainComplex2)
    (h : Fin K.n1 → Int) (hh : hodgeL1 K h = vecZero) (ψ : Fin K.n2 → Int) :
    dot h (matVec (transpose K.d1) ψ) = 0 := by
  have hker := (hodge_ker_L1_iff K h).mp hh
  rw [← matVec_adjoint K.d1 h ψ, hker.2, dot_zero_left]

/-- **Theorem 3.8 (Topological Protection of Harmonic Spiking Circulation Loops):**
    The harmonic loop projection `⟨h, ω⟩` is strictly invariant under arbitrary additive
    gradient (`d₀ f`) and curl (`d₁* ψ`) synaptic perturbations. -/
theorem hodge_harmonic_loop_protection (K : CochainComplex2)
    (h : Fin K.n1 → Int) (hh : hodgeL1 K h = vecZero)
    (ω : Fin K.n1 → Int) (f : Fin K.n0 → Int) (ψ : Fin K.n2 → Int) :
    dot h (vecAdd ω (vecAdd (matVec K.d0 f) (matVec (transpose K.d1) ψ))) = dot h ω := by
  rw [dot_add_right, dot_add_right,
      hodge_harmonic_orthogonal_grad K h hh f,
      hodge_harmonic_orthogonal_curl K h hh ψ]
  omega

/-- Concrete 4-vertex, 5-edge, 1-face oriented spiking 2-complex (`β_1 = 1`):
    edges `e0=(0,1), e1=(1,2), e2=(0,2), e3=(2,3), e4=(3,0)`, filled face `f0 = +e0 + e1 - e2`. -/
def diamD0 (e : Fin 5) (v : Fin 4) : Int :=
  match e.val, v.val with
  | 0, 0 => -1
  | 0, 1 => 1
  | 1, 1 => -1
  | 1, 2 => 1
  | 2, 0 => -1
  | 2, 2 => 1
  | 3, 2 => -1
  | 3, 3 => 1
  | 4, 3 => -1
  | 4, 0 => 1
  | _, _ => 0

def diamD1 (f : Fin 1) (e : Fin 5) : Int :=
  match f.val, e.val with
  | 0, 0 => 1
  | 0, 1 => 1
  | 0, 2 => -1
  | _, _ => 0

/-- **Theorem 3.9 (Exact Cochain Complex Verification on the Oriented 4-Vertex Complex):** -/
theorem diamond_cochain_exact : ∀ f : Fin 4 → Int, matVec diamD1 (matVec diamD0 f) = vecZero := by
  intro f
  funext i
  match i with
  | ⟨0, _⟩ =>
    simp [matVec, sumFin, diamD1, diamD0, vecZero]
    omega

def diamondComplex : CochainComplex2 :=
  ⟨4, 5, 1, diamD0, diamD1, diamond_cochain_exact⟩

/-- Explicit integer harmonic 1-cochain `h = (1, 1, 2, 3, 3)` circulating around the unfilled loop. -/
def diamHarmonic (e : Fin 5) : Int :=
  match e.val with
  | 0 => 1
  | 1 => 1
  | 2 => 2
  | 3 => 3
  | 4 => 3
  | _ => 0

/-- **Theorem 3.10 (Nonzero Harmonic Spiking Circulation Witness for `β_1 = 1`):** -/
theorem diamond_harmonic_witness :
    hodgeL1 diamondComplex diamHarmonic = vecZero ∧
    normSq diamHarmonic = 24 := by
  constructor
  · apply (hodge_ker_L1_iff diamondComplex diamHarmonic).mpr
    constructor
    · funext v
      match v with
      | ⟨0, _⟩ => rfl
      | ⟨1, _⟩ => rfl
      | ⟨2, _⟩ => rfl
      | ⟨3, _⟩ => rfl
    · funext f
      match f with
      | ⟨0, _⟩ => rfl
  · rfl

/-- Adding the second oriented 2-cell `f1 = +e2 + e3 + e4` fills the remaining 1-cycle. -/
def diamD1Filled (f : Fin 2) (e : Fin 5) : Int :=
  match f.val, e.val with
  | 0, 0 => 1
  | 0, 1 => 1
  | 0, 2 => -1
  | 1, 2 => 1
  | 1, 3 => 1
  | 1, 4 => 1
  | _, _ => 0

theorem diamond_filled_cochain_exact :
    ∀ f : Fin 4 → Int, matVec diamD1Filled (matVec diamD0 f) = vecZero := by
  intro f
  funext i
  match i with
  | ⟨0, _⟩ =>
    change 1 * ((-1) * f 0 + (1 * f 1 + (0 * f 2 + (0 * f 3 + 0)))) +
           (1 * (0 * f 0 + ((-1) * f 1 + (1 * f 2 + (0 * f 3 + 0)))) +
           ((-1) * ((-1) * f 0 + (0 * f 1 + (1 * f 2 + (0 * f 3 + 0)))) +
           (0 * (0 * f 0 + (0 * f 1 + ((-1) * f 2 + (1 * f 3 + 0)))) +
           (0 * (1 * f 0 + (0 * f 1 + (0 * f 2 + ((-1) * f 3 + 0)))) + 0)))) = 0
    omega
  | ⟨1, _⟩ =>
    change 0 * ((-1) * f 0 + (1 * f 1 + (0 * f 2 + (0 * f 3 + 0)))) +
           (0 * (0 * f 0 + ((-1) * f 1 + (1 * f 2 + (0 * f 3 + 0)))) +
           (1 * ((-1) * f 0 + (0 * f 1 + (1 * f 2 + (0 * f 3 + 0)))) +
           (1 * (0 * f 0 + (0 * f 1 + ((-1) * f 2 + (1 * f 3 + 0)))) +
           (1 * (1 * f 0 + (0 * f 1 + (0 * f 2 + ((-1) * f 3 + 0)))) + 0)))) = 0
    omega

def diamondFilledComplex : CochainComplex2 :=
  ⟨4, 5, 2, diamD0, diamD1Filled, diamond_filled_cochain_exact⟩

/-- **Theorem 3.11 (2-Cell Hole-Filling Surgery Collapses `ker L_1` from `β_1 = 1` to `β_1 = 0`):** -/
theorem diamond_filled_destroys_harmonic (ω : Fin 5 → Int)
    (hh : hodgeL1 diamondFilledComplex ω = vecZero) : ω = vecZero := by
  have hker := (hodge_ker_L1_iff diamondFilledComplex ω).mp hh
  have hv0 : (matVec (transpose diamD0) ω) ⟨0, by decide⟩ = 0 := congrFun hker.1 ⟨0, by decide⟩
  have hv1 : (matVec (transpose diamD0) ω) ⟨1, by decide⟩ = 0 := congrFun hker.1 ⟨1, by decide⟩
  have hv2 : (matVec (transpose diamD0) ω) ⟨2, by decide⟩ = 0 := congrFun hker.1 ⟨2, by decide⟩
  have hv3 : (matVec (transpose diamD0) ω) ⟨3, by decide⟩ = 0 := congrFun hker.1 ⟨3, by decide⟩
  have hf0 : (matVec diamD1Filled ω) ⟨0, by decide⟩ = 0 := congrFun hker.2 ⟨0, by decide⟩
  have hf1 : (matVec diamD1Filled ω) ⟨1, by decide⟩ = 0 := congrFun hker.2 ⟨1, by decide⟩
  change (-1) * ω 0 + (0 * ω 1 + ((-1) * ω 2 + (0 * ω 3 + (1 * ω 4 + 0)))) = 0 at hv0
  change 1 * ω 0 + ((-1) * ω 1 + (0 * ω 2 + (0 * ω 3 + (0 * ω 4 + 0)))) = 0 at hv1
  change 0 * ω 0 + (1 * ω 1 + (1 * ω 2 + ((-1) * ω 3 + (0 * ω 4 + 0)))) = 0 at hv2
  change 0 * ω 0 + (0 * ω 1 + (0 * ω 2 + (1 * ω 3 + ((-1) * ω 4 + 0)))) = 0 at hv3
  change 1 * ω 0 + (1 * ω 1 + ((-1) * ω 2 + (0 * ω 3 + (0 * ω 4 + 0)))) = 0 at hf0
  change 0 * ω 0 + (0 * ω 1 + (1 * ω 2 + (1 * ω 3 + (1 * ω 4 + 0)))) = 0 at hf1
  funext e
  match e with
  | ⟨0, _⟩ => change ω 0 = 0; omega
  | ⟨1, _⟩ => change ω 1 = 0; omega
  | ⟨2, _⟩ => change ω 2 = 0; omega
  | ⟨3, _⟩ => change ω 3 = 0; omega
  | ⟨4, _⟩ => change ω 4 = 0; omega

/-! ## Section 4: Non-Hermitian Directed Skin Winding vs. Pooled-Count Blindness -/

/-- Doubled signed area of the 4-point Bloch spectral diamond at `k ∈ {0, π/2, π, 3π/2}`
    around base point `-(p + q)` for asymmetric hopping rates `(p, q)`. -/
def blochDiamondArea2 (p q : Int) : Int :=
  let c := p + q
  let d := p - q
  -- Vertices: (c, 0), (0, d), (-c, 0), (0, -d)
  (c * d - 0 * 0) + (0 * 0 - d * (-c)) + ((-c) * (-d) - 0 * 0) + (0 * 0 - (-d) * c)

/-- **Theorem 4.1 (Exact Bloch Winding Signed Area Formula):** -/
theorem bloch_diamond_signed_area (p q : Int) :
    blochDiamondArea2 p q = 4 * (p + q) * (p - q) := by
  unfold blochDiamondArea2
  grind

/-- **Theorem 4.2 (Bloch Spectral Winding Sign Trichotomy):**
    For positive total escape rate `p + q > 0`, the oriented spectral area has the exact
    sign of the hopping asymmetry `p - q`, vanishing iff the ring is Hermitian (`p = q`). -/
theorem bloch_winding_sign_trichotomy (p q : Int) (hc : 0 < p + q) :
    (0 < blochDiamondArea2 p q ↔ q < p) ∧
    (blochDiamondArea2 p q < 0 ↔ p < q) ∧
    (blochDiamondArea2 p q = 0 ↔ p = q) := by
  rw [bloch_diamond_signed_area]
  have h4c : 0 < 4 * (p + q) := by omega
  refine ⟨?_, ?_, ?_⟩
  · constructor
    · intro h
      by_cases hlt : q < p
      · exact hlt
      · have hnonpos : p - q ≤ 0 := by omega
        have hmul : 4 * (p + q) * (p - q) ≤ 0 := Int.mul_nonpos_of_nonneg_of_nonpos (by omega) hnonpos
        omega
    · intro h
      exact Int.mul_pos h4c (by omega)
  · constructor
    · intro h
      by_cases hlt : p < q
      · exact hlt
      · have hnonneg : 0 ≤ p - q := by omega
        have hmul : 0 ≤ 4 * (p + q) * (p - q) := Int.mul_nonneg (by omega) hnonneg
        omega
    · intro h
      have hpos : 0 < 4 * (p + q) * (q - p) := Int.mul_pos h4c (by omega)
      have heq : 4 * (p + q) * (p - q) = -(4 * (p + q) * (q - p)) := by grind
      omega
  · constructor
    · intro h
      rcases Int.mul_eq_zero.mp h with h1 | h2
      · omega
      · omega
    · intro h
      rw [h]
      grind

/-- **Theorem 4.3 (Reversal Sign-Flip at Constant Total Escape Rate):** -/
theorem bloch_reversal_flips_winding_keeps_rate (p q : Int) :
    blochDiamondArea2 q p = -blochDiamondArea2 p q ∧
    q + p = p + q := by
  rw [bloch_diamond_signed_area, bloch_diamond_signed_area]
  constructor <;> grind

/-- Clockwise cyclic step operator on an `(m + 1)`-site ring scaled by rate `p`. -/
def ringStepPos {m : Nat} (p : Int) (μ : Fin (m + 1) → Int) : Fin (m + 1) → Int :=
  fun i => p * μ ⟨(i.val + m) % (m + 1), Nat.mod_lt _ (Nat.succ_pos m)⟩

/-- Counterclockwise cyclic step operator on an `(m + 1)`-site ring scaled by rate `q`. -/
def ringStepNeg {m : Nat} (q : Int) (μ : Fin (m + 1) → Int) : Fin (m + 1) → Int :=
  fun i => q * μ ⟨(i.val + 1) % (m + 1), Nat.mod_lt _ (Nat.succ_pos m)⟩

/-- Auxiliary snoc decomposition splitting off the last element of `Fin (n + 1)`. -/
private theorem sumFin_snoc {n : Nat} (f : Fin (n + 1) → Int) :
    sumFin f = sumFin (fun i : Fin n => f ⟨i.val, Nat.lt_succ_of_lt i.isLt⟩) + f ⟨n, Nat.lt_succ_self n⟩ := by
  induction n with
  | zero =>
    simp [sumFin]
  | succ k ih =>
    have h1 : sumFin f = f ⟨0, Nat.zero_lt_succ (k + 1)⟩ + sumFin (fun i : Fin (k + 1) => f i.succ) := rfl
    have h2 : sumFin (fun i : Fin (k + 1) => f ⟨i.val, Nat.lt_succ_of_lt i.isLt⟩) =
        f ⟨0, Nat.zero_lt_succ (k + 1)⟩ +
          sumFin (fun i : Fin k => f ⟨i.succ.val, Nat.lt_succ_of_lt i.succ.isLt⟩) := rfl
    have htail := ih (fun i : Fin (k + 1) => f i.succ)
    have hcongr :
        sumFin (fun i : Fin k => f (⟨i.val, Nat.lt_succ_of_lt i.isLt⟩ : Fin (k + 1)).succ) =
        sumFin (fun i : Fin k => f ⟨i.succ.val, Nat.lt_succ_of_lt i.succ.isLt⟩) :=
      sumFin_congr (fun _ => rfl)
    have hlast : f (⟨k, Nat.lt_succ_self k⟩ : Fin (k + 1)).succ = f ⟨k + 1, Nat.lt_succ_self (k + 1)⟩ := rfl
    rw [h1, htail, hcongr, hlast, h2]
    omega

/-- Auxiliary lemma: rotating a finite array by `+1 mod (m + 1)` preserves `sumFin`. -/
private theorem sumFin_rotate_succ {m : Nat} (f : Fin (m + 1) → Int) :
    sumFin (fun i : Fin (m + 1) =>
      f ⟨(i.val + 1) % (m + 1), Nat.mod_lt _ (Nat.succ_pos m)⟩) = sumFin f := by
  let rot : Fin (m + 1) → Int := fun i =>
    f ⟨(i.val + 1) % (m + 1), Nat.mod_lt _ (Nat.succ_pos m)⟩
  rw [sumFin_snoc rot]
  have hlast : rot ⟨m, Nat.lt_succ_self m⟩ = f ⟨0, Nat.succ_pos m⟩ := by
    dsimp [rot]
    congr 1
    apply Fin.ext
    exact Nat.mod_self (m + 1)
  have hprefix :
      sumFin (fun i : Fin m => rot ⟨i.val, Nat.lt_succ_of_lt i.isLt⟩) =
      sumFin (fun i : Fin m => f i.succ) := by
    refine sumFin_congr (fun i => ?_)
    dsimp [rot]
    congr 1
    apply Fin.ext
    exact Nat.mod_eq_of_lt (Nat.succ_lt_succ i.isLt)
  rw [hlast, hprefix]
  simp only [sumFin]
  omega

/-- Rotating a finite array by `-1 ≡ +m mod (m + 1)` preserves `sumFin`. -/
private theorem sumFin_rotate_pred {m : Nat} (f : Fin (m + 1) → Int) :
    sumFin (fun i : Fin (m + 1) =>
      f ⟨(i.val + m) % (m + 1), Nat.mod_lt _ (Nat.succ_pos m)⟩) = sumFin f := by
  let g : Fin (m + 1) → Int := fun i =>
    f ⟨(i.val + m) % (m + 1), Nat.mod_lt _ (Nat.succ_pos m)⟩
  have hback : (fun i : Fin (m + 1) =>
      g ⟨(i.val + 1) % (m + 1), Nat.mod_lt _ (Nat.succ_pos m)⟩) = f := by
    funext i
    dsimp [g]
    congr 1
    apply Fin.ext
    have hmod : ((i.val + 1) % (m + 1) + m) % (m + 1) = i.val := by
      have hi : i.val < m + 1 := i.isLt
      by_cases h : i.val < m
      · have h1 : (i.val + 1) % (m + 1) = i.val + 1 := Nat.mod_eq_of_lt (Nat.succ_lt_succ h)
        rw [h1]
        have h2 : i.val + 1 + m = i.val + (m + 1) := by omega
        rw [h2, Nat.add_mod_right, Nat.mod_eq_of_lt hi]
      · have heq : i.val = m := by omega
        rw [heq, Nat.mod_self, Nat.zero_add, Nat.mod_eq_of_lt (by omega)]
    exact hmod
  have hs := sumFin_rotate_succ g
  rw [hback] at hs
  exact hs.symm

/-- Total pooled trajectory weight across all `2^k` directional jump words of length `k`. -/
def pooledWeight {m : Nat} (p q : Int) : Nat → (Fin (m + 1) → Int) → Int
  | 0, μ => sumFin μ
  | k + 1, μ => pooledWeight p q k (ringStepPos p μ) + pooledWeight p q k (ringStepNeg q μ)

/-- **Theorem 4.4 (Exact All-Length Pooled-Count Closed Form):**
    For every ring size `m + 1`, arbitrary hopping rates `(p, q)`, every jump count `k`,
    and every initial distribution `μ`, the pooled trajectory weight equals `(p + q)^k · ∑ μ`. -/
theorem pooled_weight_closed_form {m : Nat} (p q : Int) (k : Nat) (μ : Fin (m + 1) → Int) :
    pooledWeight p q k μ = (p + q) ^ k * sumFin μ := by
  induction k generalizing μ with
  | zero =>
    simp [pooledWeight]
  | succ r ih =>
    simp only [pooledWeight]
    rw [ih (ringStepPos p μ), ih (ringStepNeg q μ)]
    have hp : sumFin (ringStepPos p μ) = p * sumFin μ := by
      unfold ringStepPos
      rw [sumFin_smul, sumFin_rotate_pred]
    have hq : sumFin (ringStepNeg q μ) = q * sumFin μ := by
      unfold ringStepNeg
      rw [sumFin_smul, sumFin_rotate_succ]
    rw [hp, hq, Int.pow_succ]
    grind

/-- **Theorem 4.5 (Universal Pooled-Count Winding-Blindness Obstruction):**
    Any two directed rings sharing the same total escape rate `p1 + q1 = p2 + q2`
    (including opposite non-Hermitian windings `(p, q)` vs. `(q, p)` and the reciprocal
    Hermitian ring) generate bit-for-bit identical pooled trajectory weights at ALL orders `k`. -/
theorem pooled_count_winding_blindness {m : Nat} (p1 q1 p2 q2 : Int)
    (hrate : p1 + q1 = p2 + q2) (k : Nat) (μ : Fin (m + 1) → Int) :
    pooledWeight p1 q1 k μ = pooledWeight p2 q2 k μ := by
  rw [pooled_weight_closed_form, pooled_weight_closed_form, hrate]

/-- **Theorem 4.6 (1-Bit Directional Readout Recovers Spectral Winding):**
    Recording one clockwise/counterclockwise bit per jump extracts exact signed drift
    `(p - q) · ∑ μ`, strictly separating opposite windings whenever `p ≠ q` and `∑ μ ≠ 0`. -/
theorem directional_readout_recovers_winding {m : Nat} (p q : Int) (μ : Fin (m + 1) → Int) :
    sumFin (ringStepPos p μ) - sumFin (ringStepNeg q μ) = (p - q) * sumFin μ := by
  have hp : sumFin (ringStepPos p μ) = p * sumFin μ := by
    unfold ringStepPos; rw [sumFin_smul, sumFin_rotate_pred]
  have hq : sumFin (ringStepNeg q μ) = q * sumFin μ := by
    unfold ringStepNeg; rw [sumFin_smul, sumFin_rotate_succ]
  rw [hp, hq]
  grind

/-- OBC Hatano-Nelson asymmetric chain hopping operator (`p = a²`, `q = b²`) on `n` sites. -/
def obcAsymOp {n : Nat} (a b : Int) (u : Fin n → Int) : Fin n → Int :=
  fun i =>
    (if h : i.val > 0 then (a * a) * u ⟨i.val - 1, by omega⟩ else 0) +
    (if h : i.val + 1 < n then (b * b) * u ⟨i.val + 1, h⟩ else 0)

/-- OBC symmetric real-spectrum chain operator with uniform hopping `a * b`. -/
def obcSymOp {n : Nat} (a b : Int) (v : Fin n → Int) : Fin n → Int :=
  fun i =>
    (if h : i.val > 0 then (a * b) * v ⟨i.val - 1, by omega⟩ else 0) +
    (if h : i.val + 1 < n then (a * b) * v ⟨i.val + 1, h⟩ else 0)

/-- Exponential skin-localization similarity gauge `S(v)_i = a^i · b^(n - 1 - i) · v_i`. -/
def skinGauge {n : Nat} (a b : Int) (v : Fin n → Int) : Fin n → Int :=
  fun i => a ^ i.val * b ^ (n - 1 - i.val) * v i

/-- **Theorem 4.7 (Exact OBC Non-Hermitian Skin Similarity Conjugation Theorem):**
    Under open boundary conditions, the asymmetric directed hopping chain (`p = a²`, `q = b²`)
    is conjugated identically via the exponential skin gauge `S` to the symmetric real-spectrum
    chain `H_sym`, proving both real OBC spectral collapse and exponential boundary localization. -/
theorem obc_skin_similarity_conjugation {n : Nat} (a b : Int) (v : Fin n → Int) :
    obcAsymOp a b (skinGauge a b v) = skinGauge a b (obcSymOp a b v) := by
  funext i
  dsimp only [obcAsymOp, obcSymOp, skinGauge]
  have hleft :
      (if h : i.val > 0 then a * a * (a ^ (i.val - 1) * b ^ (n - 1 - (i.val - 1)) * v ⟨i.val - 1, by omega⟩) else 0) =
      a ^ i.val * b ^ (n - 1 - i.val) *
        (if h : i.val > 0 then a * b * v ⟨i.val - 1, by omega⟩ else 0) := by
    by_cases h : i.val > 0
    · simp only [h, ↓reduceDIte]
      have haPow : a ^ i.val = a ^ (i.val - 1) * a := by
        rw [← Int.pow_succ]
        congr 1
        omega
      have hbPow : b ^ (n - 1 - (i.val - 1)) = b ^ (n - 1 - i.val) * b := by
        rw [← Int.pow_succ]
        congr 1
        omega
      rw [haPow, hbPow]
      grind
    · simp only [h, ↓reduceDIte, Int.mul_zero]
  have hright :
      (if h : i.val + 1 < n then b * b * (a ^ (i.val + 1) * b ^ (n - 1 - (i.val + 1)) * v ⟨i.val + 1, h⟩) else 0) =
      a ^ i.val * b ^ (n - 1 - i.val) *
        (if h : i.val + 1 < n then a * b * v ⟨i.val + 1, h⟩ else 0) := by
    by_cases h : i.val + 1 < n
    · simp only [h, ↓reduceDIte]
      have hbPow : b ^ (n - 1 - i.val) = b ^ (n - 1 - (i.val + 1)) * b := by
        rw [← Int.pow_succ]
        congr 1
        omega
      rw [Int.pow_succ, hbPow]
      grind
    · simp only [h, ↓reduceDIte, Int.mul_zero]
  rw [hleft, hright, ← Int.mul_add]

/-! ## Section 5: Discrete Uhlmann Mixed-State Holonomy & Finite-Temperature Transition `T_U` -/

/-- Integer-scaled mixed-state purity `2 R² Tr(ρ²) = R² + r²` for Bloch radius `r ∈ [0, R]`. -/
def purityScaled (R r : Int) : Int :=
  R * R + r * r

/-- **Theorem 5.1 (Strict Monotonicity and Extremal Bounds of Mixed-State Purity):**
    Purity increases strictly with Bloch radius `r ∈ [0, R]`, attaining `1/2` at the
    maximally mixed thermal limit (`r = 0`) and `1` at the pure-state limit (`r = R`). -/
theorem purity_strict_monotonicity (R r1 r2 : Int)
    (hr1 : 0 ≤ r1) (hlt : r1 < r2) :
    purityScaled R r1 < purityScaled R r2 ∧
    purityScaled R 0 = R * R ∧
    purityScaled R R = 2 * (R * R) := by
  unfold purityScaled
  have hdiff : r2 * r2 - r1 * r1 = (r2 - r1) * (r2 + r1) := by grind
  have hpos : 0 < (r2 - r1) * (r2 + r1) := Int.mul_pos (by omega) (by omega)
  refine ⟨by omega, by grind, by grind⟩

/-- Exact algebraic Uhlmann topological phase indicator for a flat-band chiral 1D loop
    with winding `nu ∈ {0, 1}` and integer-scaled thermal Bloch radius `r ∈ [0, R]`:
    For `nu = 1`, `sech(βΔ/2) = √(1 - r²/R²) < 1/2 ⟺ 4 r² > 3 R²` (`T < T_U`, phase `π`),
    `4 r² = 3 R²` (`T = T_U`, critical visibility zero), `4 r² < 3 R²` (`T > T_U`, phase `0`). -/
inductive UhlmannPhase where
  | topologicalPi
  | criticalZero
  | trivialZero
  deriving DecidableEq, Repr

/-- Exact algebraic Uhlmann phase classifier derived from `cos(π · nu · (1 - sech(βΔ/2)))`. -/
def classifyUhlmann (nu : Nat) (R r : Int) : UhlmannPhase :=
  if nu % 2 = 0 then UhlmannPhase.trivialZero
  else if 4 * (r * r) > 3 * (R * R) then UhlmannPhase.topologicalPi
  else if 4 * (r * r) = 3 * (R * R) then UhlmannPhase.criticalZero
  else UhlmannPhase.trivialZero

/-- Pure-state Berry/Zak phase classifier depends strictly on Hamiltonian winding `nu mod 2`,
    independent of bath temperature / Bloch radius `r`. -/
def classifyBerry (nu : Nat) : UhlmannPhase :=
  if nu % 2 = 0 then UhlmannPhase.trivialZero else UhlmannPhase.topologicalPi

/-- **Theorem 5.2 (Pure-State Recovery at `T = 0` and Thermal Collapse at `T → ∞`):**
    For nontrivial winding (`nu = 1`) and any positive scale `R > 0`, the pure state (`r = R`)
    realizes the topological `π`-phase while the maximally mixed state (`r = 0`) collapses to `0`. -/
theorem uhlmann_pure_vs_thermal_limits (R : Int) (hR : 0 < R) :
    classifyUhlmann 1 R R = UhlmannPhase.topologicalPi ∧
    classifyUhlmann 1 R 0 = UhlmannPhase.trivialZero := by
  have hR2 : 0 < R * R := Int.mul_pos hR hR
  constructor
  · unfold classifyUhlmann
    have hgt : 4 * (R * R) > 3 * (R * R) := by omega
    simp only [show ¬ ((1 : Nat) % 2 = 0) by decide, hgt, ↓reduceIte]
  · unfold classifyUhlmann
    have hlt : ¬ (4 * ((0 : Int) * 0) > 3 * (R * R)) := by omega
    have hne : ¬ (4 * ((0 : Int) * 0) = 3 * (R * R)) := by omega
    simp only [show ¬ ((1 : Nat) % 2 = 0) by decide, hlt, hne, ↓reduceIte]

/-- **Theorem 5.3 (Sharp Finite-Temperature Uhlmann Topological Phase Transition Dichotomy):**
    Every thermal state with purity above the critical boundary `4 r² > 3 R²` (`T < T_U`)
    lies strictly in the `π`-holonomic phase, whereas every state below `4 r² < 3 R²`
    (`T > T_U`) collapses strictly to the trivial phase, with critical visibility vanishing
    precisely on the transition boundary `4 r² = 3 R²`. -/
theorem uhlmann_thermal_transition_dichotomy (R rLow rHigh : Int)
    (hLow : 4 * (rLow * rLow) < 3 * (R * R))
    (hHigh : 4 * (rHigh * rHigh) > 3 * (R * R)) :
    classifyUhlmann 1 R rHigh = UhlmannPhase.topologicalPi ∧
    classifyUhlmann 1 R rLow = UhlmannPhase.trivialZero ∧
    classifyUhlmann 1 R rHigh ≠ classifyUhlmann 1 R rLow := by
  unfold classifyUhlmann
  have h1 : ¬ (4 * (rLow * rLow) > 3 * (R * R)) := by omega
  have h2 : ¬ (4 * (rLow * rLow) = 3 * (R * R)) := by omega
  simp only [show ¬ ((1 : Nat) % 2 = 0) by decide, hHigh, h1, h2, ↓reduceIte]
  exact ⟨trivial, trivial, by decide⟩

/-- **Theorem 5.4 (Pure-State Berry Blindness vs. Mixed-State Uhlmann Collapse):**
    For winding `nu = 1`, pure-state Berry classification stays locked at `topologicalPi`
    regardless of bath temperature, disagreeing strictly with Uhlmann holonomy throughout
    the entire high-temperature regime `T > T_U` (`4 r² < 3 R²`). -/
theorem berry_blind_to_uhlmann_thermal_collapse (R r : Int)
    (hThermal : 4 * (r * r) < 3 * (R * R)) :
    classifyBerry 1 = UhlmannPhase.topologicalPi ∧
    classifyUhlmann 1 R r = UhlmannPhase.trivialZero ∧
    classifyBerry 1 ≠ classifyUhlmann 1 R r := by
  unfold classifyBerry classifyUhlmann
  have h1 : ¬ (4 * (r * r) > 3 * (R * R)) := by omega
  have h2 : ¬ (4 * (r * r) = 3 * (R * R)) := by omega
  simp only [show ¬ ((1 : Nat) % 2 = 0) by decide, h1, h2, ↓reduceIte]
  exact ⟨trivial, trivial, by decide⟩

/-- **Theorem 5.5 (Trivial-Band Uhlmann Stability Across All Temperatures):**
    Whenever the Hamiltonian winding is even (`nu % 2 = 0`), both Berry and Uhlmann phases
    remain identically trivial across all temperatures `r`. -/
theorem uhlmann_trivial_band_all_temperatures (nu : Nat) (heven : nu % 2 = 0) (R r : Int) :
    classifyUhlmann nu R r = UhlmannPhase.trivialZero ∧
    classifyBerry nu = UhlmannPhase.trivialZero := by
  unfold classifyUhlmann classifyBerry
  simp [heven]

/-- **Theorem 5.6 (Monotonicity of Phase Preservation Under Cooling):**
    Cooling a topological state (`0 ≤ r1 ≤ r2`) never destroys an already-certified
    Uhlmann topological `π`-phase. -/
theorem uhlmann_cooling_preserves_topological_phase (R r1 r2 : Int)
    (hr1 : 0 ≤ r1) (hle : r1 ≤ r2)
    (htop : classifyUhlmann 1 R r1 = UhlmannPhase.topologicalPi) :
    classifyUhlmann 1 R r2 = UhlmannPhase.topologicalPi := by
  unfold classifyUhlmann at htop ⊢
  simp only [show ¬ ((1 : Nat) % 2 = 0) by decide, ↓reduceIte] at htop ⊢
  by_cases h1 : 4 * (r1 * r1) > 3 * (R * R)
  · have hsq : r1 * r1 ≤ r2 * r2 := by
      have hd : r2 * r2 - r1 * r1 = (r2 - r1) * (r2 + r1) := by grind
      have hnn : 0 ≤ (r2 - r1) * (r2 + r1) := Int.mul_nonneg (by omega) (by omega)
      omega
    have h2 : 4 * (r2 * r2) > 3 * (R * R) := by omega
    simp only [h2, ↓reduceIte]
  · simp only [h1, ↓reduceIte] at htop
    split at htop <;> cases htop

/-- **Theorem 5.7 (Exact Critical Transition Witness `4 r² = 3 R²`):**
    On the critical purity boundary `4 r² = 3 R²`, the Uhlmann holonomy phase classifier
    evaluates strictly to `criticalZero`, separating the topological and trivial phases. -/
theorem uhlmann_critical_boundary_witness (R r : Int)
    (hcrit : 4 * (r * r) = 3 * (R * R)) :
    classifyUhlmann 1 R r = UhlmannPhase.criticalZero := by
  unfold classifyUhlmann
  rw [hcrit]
  have hgt : ¬ (3 * (R * R) > 3 * (R * R)) := by omega
  simp only [show ¬ ((1 : Nat) % 2 = 0) by decide, hgt, ↓reduceIte]

end Noetarium.SNN.HigherOrderTensorUhlmannHodge
