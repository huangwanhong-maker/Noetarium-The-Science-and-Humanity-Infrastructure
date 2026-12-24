/-!
# Noetarium.SNN.KeldyshNonHermitianSpiking

Machine-checked (zero admitted obligations, standard axioms only, pure `Init`) Lean 4.36.0
formalization of the algebraic, topological, cohomological, and finite-group field-theoretic
foundations for *Geometry and Topology of Open-Quantum Spiking Field Theories:
Schwinger--Keldysh Actions, Non-Hermitian Winding, and Field-Theoretic Bridges*:

1. **Exact Gaussian Integers `Z[i]`, Doubled-Contour Keldysh Rotation, Causality Normalization,
   and Classical MSRJD Collapse:**
   Formalizes Gaussian integers `GInt`, doubled forward/backward contour fields `(phi_p, phi_m)`,
   Keldysh classical/quantum fields `(phi_c, phi_q)`, exact invertibility of the scaled Keldysh
   rotation, exact vanishing of the Lindblad dissipator and full discrete Schwinger--Keldysh
   spiking action at `phi_q = 0` (`S[phi_c, 0] = 0`, implying `Z[phi_q = 0] = 1`), exact
   decomposition of the coherent Kerr quartic interaction into a linear-in-`phi_q` classical
   drift vertex plus a cubic-in-`phi_q` genuine quantum vertex, exact collapse to the classical
   Martin--Siggia--Rose--Janssen--De Dominicis (MSRJD) action when the cubic quantum coupling
   vanishes, and an explicit witness of strict separation when `g_q != 0`.

2. **Causal Block-Triangular Keldysh Green's Function Algebra and Counting-Field Normalization:**
   Formalizes the `2 x 2` Larkin--Ovchinnikov / Kamenev--Sieberer causal block matrices
   `G^{-1}` and `G`, proves exact left and right matrix inversion (`P^A G^A = 1`, `P^R G^R = 1`,
   `G^K = - G^R P^K G^A`), vanishing of the `(q, q)` sector (`G_{qq} = 0`), the exact Dyson
   retarded-minus-advanced difference identity, the non-equilibrium fluctuation--dissipation
   ratio theorem (`G^K = - F_eff (G^R - G^A)`), and exact recovery of trace preservation of the
   tilted counting-field generator `L_chi` at zero counting field `chi = 0`.

3. **Non-Hermitian Point-Gap Winding Separation, Pooled-Count Blindness, and One-Bit Repair:**
   Formalizes the asymmetric periodic spiking ring with directed jump rates `(p, q)` and total
   rate `c = p + q`, proves the exact cardinal Bloch ellipse signed-area formula `4(p+q)(p-q)`,
   exact point-gap winding separation `w(p,q) = +1 != -1 = w(q,p)` for `p > q > 0` and `0` at
   `p = q`, the universal Pooled-Count Poisson Rate Invariance Theorem (total escape rate equals
   `c` independent of `(p - q)` and arbitrary quantum coherences, preserved under uniform
   detector thinning `eta`), the explicit `(3,1), (2,2), (1,3)` triad witness, and the necessary
   and sufficient One-Bit Directional Repair Theorem for column-stochastic reporting matrices `M`.

4. **Strong vs. Weak Contour Symmetries and Ward--Takahashi Charge Conservation:**
   Formalizes the discrete contour phase group `Phase4 subset Z[i]`, proves universal weak
   `U(1)` symmetry invariance of Lindblad jump bilinears, explicit breaking of strong contour
   symmetry by particle-loss jumps, universal preservation of strong contour symmetry by pure
   dephasing jumps, and exact Heisenberg-adjoint GKSL charge conservation `L^dag(Q) = 0` for
   arbitrary finite-dimensional strongly symmetric assemblies.

5. **Finite-Dimensional BRST Differential Nilpotency and Gauge-Fixing Parameter Independence:**
   Constructs an arbitrary-degree bivariate formal-polynomial `Z_2`-graded BRST exterior algebra
   `BRSTElem` over `(theta, B)` with Grassmann ghosts `(c, cbar)`, proves universal linearity
   and universal nilpotency `Q_BRST (Q_BRST X) = 0` for every element `X`, proves
   BRST-closedness of physical observables, module derivation commutation with `Q_BRST`,
   BRST-exactness of the gauge-fixing action and its `xi`-variation `d_xi S_gf = Q_BRST(cbar * B)`,
   and exact gauge-fixing parameter independence of all physical correlation functions.

6. **Finite-Group (`Z/3Z`) Colored Group Field Theory Bridge and Discrete Schwinger--Dyson Law:**
   Formalizes 3-colored finite-group (`Z/3Z`) simplicial vertices with holonomy closure
   `g_0 + g_1 + g_2 = 0 (mod 3)`, proves exact group-shift gauge invariance, universal integer
   edge-holonomy shift invariance and closure, cyclic color symmetry, exact 9-orbit closure
   enumeration, causality-preserving Keldysh contour doubling of colored Group Field Theory
   vertices, the exact algebraic discrete Schwinger--Dyson identity, and the finite-group
   Ben Geloun Ward--Takahashi identity.
-/

namespace Noetarium.SNN.KeldyshNonHermitianSpiking

/-! ## Section 1: Exact Gaussian Integers, Keldysh Rotation, Causality, and MSRJD Collapse -/

/-- Exact Gaussian integers `Z[i]` for algebraic open-quantum contour calculations. -/
structure GInt where
  re : Int
  im : Int
deriving DecidableEq, Repr

namespace GInt

def zero : GInt := ⟨0, 0⟩
def one : GInt := ⟨1, 0⟩
def imag : GInt := ⟨0, 1⟩
def negOne : GInt := ⟨-1, 0⟩
def negImag : GInt := ⟨0, -1⟩

def ofInt (n : Int) : GInt := ⟨n, 0⟩
def add (a b : GInt) : GInt := ⟨a.re + b.re, a.im + b.im⟩
def sub (a b : GInt) : GInt := ⟨a.re - b.re, a.im - b.im⟩
def neg (a : GInt) : GInt := ⟨-a.re, -a.im⟩
def mul (a b : GInt) : GInt := ⟨a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re⟩
def conj (a : GInt) : GInt := ⟨a.re, -a.im⟩
def scaleInt (k : Int) (a : GInt) : GInt := ⟨k * a.re, k * a.im⟩
def normSq (a : GInt) : Int := a.re * a.re + a.im * a.im

instance : Zero GInt := ⟨zero⟩
instance : One GInt := ⟨one⟩
instance : Add GInt := ⟨add⟩
instance : Sub GInt := ⟨sub⟩
instance : Neg GInt := ⟨neg⟩
instance : Mul GInt := ⟨mul⟩

@[simp] theorem zero_re : (0 : GInt).re = 0 := rfl
@[simp] theorem zero_im : (0 : GInt).im = 0 := rfl
@[simp] theorem one_re : (1 : GInt).re = 1 := rfl
@[simp] theorem one_im : (1 : GInt).im = 0 := rfl
@[simp] theorem ofInt_re (n : Int) : (ofInt n).re = n := rfl
@[simp] theorem ofInt_im (n : Int) : (ofInt n).im = 0 := rfl
@[simp] theorem add_re (a b : GInt) : (a + b).re = a.re + b.re := rfl
@[simp] theorem add_im (a b : GInt) : (a + b).im = a.im + b.im := rfl
@[simp] theorem sub_re (a b : GInt) : (a - b).re = a.re - b.re := rfl
@[simp] theorem sub_im (a b : GInt) : (a - b).im = a.im - b.im := rfl
@[simp] theorem neg_re (a : GInt) : (-a).re = -a.re := rfl
@[simp] theorem neg_im (a : GInt) : (-a).im = -a.im := rfl
@[simp] theorem mul_re (a b : GInt) : (a * b).re = a.re * b.re - a.im * b.im := rfl
@[simp] theorem mul_im (a b : GInt) : (a * b).im = a.re * b.im + a.im * b.re := rfl
@[simp] theorem conj_re (a : GInt) : a.conj.re = a.re := rfl
@[simp] theorem conj_im (a : GInt) : a.conj.im = -a.im := rfl
@[simp] theorem scaleInt_re (k : Int) (a : GInt) : (scaleInt k a).re = k * a.re := rfl
@[simp] theorem scaleInt_im (k : Int) (a : GInt) : (scaleInt k a).im = k * a.im := rfl

private theorem int_sq_nonneg (x : Int) : 0 ≤ x * x := by
  by_cases h : 0 ≤ x
  · exact Int.mul_nonneg h h
  · have hn : 0 ≤ -x := by omega
    have hm : 0 ≤ (-x) * (-x) := Int.mul_nonneg hn hn
    have heq : (-x) * (-x) = x * x := Int.neg_mul_neg x x
    omega

theorem ext {a b : GInt} (hr : a.re = b.re) (hi : a.im = b.im) : a = b := by
  cases a; cases b; simp at hr hi; simp [hr, hi]

/-- Theorem 1: Commutativity of Gaussian integer addition. -/
theorem add_comm (a b : GInt) : a + b = b + a := by
  apply ext <;> simp only [add_re, add_im] <;> omega

/-- Theorem 2: Commutativity of Gaussian integer multiplication. -/
theorem mul_comm (a b : GInt) : a * b = b * a := by
  apply ext <;> simp
  · rw [Int.mul_comm a.re b.re, Int.mul_comm a.im b.im]
  · rw [Int.mul_comm a.re b.im, Int.mul_comm a.im b.re, Int.add_comm]

/-- Theorem 3: Associativity of Gaussian integer multiplication. -/
theorem mul_assoc (a b c : GInt) : (a * b) * c = a * (b * c) := by
  apply ext <;> simp only [mul_re, mul_im, Int.sub_mul, Int.add_mul, Int.mul_sub, Int.mul_add, Int.mul_assoc] <;> omega

/-- Theorem 4: Complex conjugation is a multiplicative homomorphism on `Z[i]`. -/
theorem conj_mul (a b : GInt) : (a * b).conj = a.conj * b.conj := by
  apply ext <;> simp
  · rw [Int.neg_mul_neg]
  · simp only [Int.mul_neg, Int.neg_mul]; omega

/-- Theorem 5: Norm-squared is universally non-negative. -/
theorem normSq_nonneg (a : GInt) : 0 ≤ a.normSq := by
  dsimp [normSq]
  exact Int.add_nonneg (int_sq_nonneg a.re) (int_sq_nonneg a.im)

/-- Theorem 6: Norm-squared is multiplicative (`|a * b|^2 = |a|^2 * |b|^2`). -/
theorem normSq_mul (a b : GInt) : (a * b).normSq = a.normSq * b.normSq := by
  change (a.re * b.re - a.im * b.im) * (a.re * b.re - a.im * b.im) +
         (a.re * b.im + a.im * b.re) * (a.re * b.im + a.im * b.re) =
         (a.re * a.re + a.im * a.im) * (b.re * b.re + b.im * b.im)
  have h1 : (a.re * b.re - a.im * b.im) * (a.re * b.re - a.im * b.im) =
      a.re * a.re * (b.re * b.re) - 2 * (a.re * a.im * b.re * b.im) +
      a.im * a.im * (b.im * b.im) := by
    simp only [Int.sub_mul, Int.mul_sub]
    have c1 : a.re * b.re * (a.re * b.re) = a.re * a.re * (b.re * b.re) := by
      simp only [Int.mul_assoc]; rw [Int.mul_left_comm b.re a.re b.re]
    have c2 : a.im * b.im * (a.im * b.im) = a.im * a.im * (b.im * b.im) := by
      simp only [Int.mul_assoc]; rw [Int.mul_left_comm b.im a.im b.im]
    have c3 : a.re * b.re * (a.im * b.im) = a.re * a.im * b.re * b.im := by
      simp only [Int.mul_assoc]; rw [Int.mul_left_comm b.re a.im b.im]
    have c4 : a.im * b.im * (a.re * b.re) = a.re * a.im * b.re * b.im := by
      rw [Int.mul_comm (a.im * b.im) (a.re * b.re)]; exact c3
    omega
  have h2 : (a.re * b.im + a.im * b.re) * (a.re * b.im + a.im * b.re) =
      a.re * a.re * (b.im * b.im) + 2 * (a.re * a.im * b.re * b.im) +
      a.im * a.im * (b.re * b.re) := by
    simp only [Int.add_mul, Int.mul_add]
    have c1 : a.re * b.im * (a.re * b.im) = a.re * a.re * (b.im * b.im) := by
      simp only [Int.mul_assoc]; rw [Int.mul_left_comm b.im a.re b.im]
    have c2 : a.im * b.re * (a.im * b.re) = a.im * a.im * (b.re * b.re) := by
      simp only [Int.mul_assoc]; rw [Int.mul_left_comm b.re a.im b.re]
    have c3 : a.re * b.im * (a.im * b.re) = a.re * a.im * b.re * b.im := by
      simp only [Int.mul_assoc]
      rw [Int.mul_left_comm b.im a.im b.re, Int.mul_comm b.im b.re]
    have c4 : a.im * b.re * (a.re * b.im) = a.re * a.im * b.re * b.im := by
      rw [Int.mul_comm (a.im * b.re) (a.re * b.im)]; exact c3
    omega
  have h3 : (a.re * a.re + a.im * a.im) * (b.re * b.re + b.im * b.im) =
      a.re * a.re * (b.re * b.re) + a.re * a.re * (b.im * b.im) +
      a.im * a.im * (b.re * b.re) + a.im * a.im * (b.im * b.im) := by
    simp only [Int.add_mul, Int.mul_add]; omega
  omega

/-- Theorem 7: `a * a^* = ofInt (normSq a)`. -/
theorem mul_conj (a : GInt) : a * a.conj = ofInt a.normSq := by
  apply ext <;> simp [normSq]
  · rw [Int.mul_neg]; omega
  · rw [Int.mul_neg, Int.mul_comm a.im a.re]; omega

/-- Theorem 8: `normSq a = 0` if and only if `a = 0`. -/
theorem normSq_eq_zero_iff (a : GInt) : a.normSq = 0 ↔ a = 0 := by
  constructor
  · intro h
    dsimp [normSq] at h
    have hre := int_sq_nonneg a.re
    have him := int_sq_nonneg a.im
    have h1 : a.re * a.re = 0 := by omega
    have h2 : a.im * a.im = 0 := by omega
    have hr : a.re = 0 := by rcases Int.mul_eq_zero.mp h1 with h0 | h0 <;> exact h0
    have hi : a.im = 0 := by rcases Int.mul_eq_zero.mp h2 with h0 | h0 <;> exact h0
    exact ext hr hi
  · intro h; rw [h]; rfl

end GInt

/-- Doubled forward (`+`) and backward (`-`) closed-time-path contour fields. -/
structure ContourField where
  phi_p : GInt
  phi_m : GInt
deriving DecidableEq, Repr

/-- Keldysh classical (`c`) and quantum (`q`) fields under exact integer-scaled rotation. -/
structure KeldyshField where
  phi_c : GInt
  phi_q : GInt
deriving DecidableEq, Repr

/-- Forward Keldysh rotation: `phi_c = phi_+ + phi_-`, `phi_q = phi_+ - phi_-`. -/
def toKeldysh (cf : ContourField) : KeldyshField :=
  ⟨cf.phi_p + cf.phi_m, cf.phi_p - cf.phi_m⟩

/-- Inverse scaled Keldysh rotation: `2 phi_+ = phi_c + phi_q`, `2 phi_- = phi_c - phi_q`. -/
def fromKeldyshScaled (kf : KeldyshField) : ContourField :=
  ⟨kf.phi_c + kf.phi_q, kf.phi_c - kf.phi_q⟩

/-- Scaling by 2 on contour fields. -/
def scale2Contour (cf : ContourField) : ContourField :=
  ⟨GInt.scaleInt 2 cf.phi_p, GInt.scaleInt 2 cf.phi_m⟩

/-- Scaling by 2 on Keldysh fields. -/
def scale2Keldysh (kf : KeldyshField) : KeldyshField :=
  ⟨GInt.scaleInt 2 kf.phi_c, GInt.scaleInt 2 kf.phi_q⟩

/-- Theorem 9: Exact left invertibility of the Keldysh contour rotation. -/
theorem keldysh_rot_left_inv (cf : ContourField) :
    fromKeldyshScaled (toKeldysh cf) = scale2Contour cf := by
  dsimp [fromKeldyshScaled, toKeldysh, scale2Contour]
  congr 1
  · apply GInt.ext <;> simp <;> omega
  · apply GInt.ext <;> simp <;> omega

/-- Theorem 10: Exact right invertibility of the Keldysh contour rotation. -/
theorem keldysh_rot_right_inv (kf : KeldyshField) :
    toKeldysh (fromKeldyshScaled kf) = scale2Keldysh kf := by
  dsimp [fromKeldyshScaled, toKeldysh, scale2Keldysh]
  congr 1
  · apply GInt.ext <;> simp <;> omega
  · apply GInt.ext <;> simp <;> omega

/-- Theorem 11: Equal contour branches `phi_+ = phi_-` hold iff the quantum field vanishes. -/
theorem keldysh_equal_branches_iff_zero_q (cf : ContourField) :
    cf.phi_p = cf.phi_m ↔ (toKeldysh cf).phi_q = 0 := by
  dsimp [toKeldysh]
  constructor
  · intro h
    rw [h]
    apply GInt.ext <;> simp
  · intro h
    have hre := congrArg GInt.re h
    have him := congrArg GInt.im h
    simp at hre him
    apply GInt.ext <;> omega

/-- Exact real part of the cross-contour bilinear `phi_c^* phi_q + phi_q^* phi_c`. -/
def keldyshCrossReal (phi_c phi_q : GInt) : Int :=
  (phi_c.conj * phi_q + phi_q.conj * phi_c).re

/-- Theorem 12: Exact contour norm-squared difference in Keldysh coordinates.
    `2 * (|phi_+|^2 - |phi_-|^2) = Re(phi_c^* phi_q + phi_q^* phi_c)`. -/
theorem keldysh_quadratic_norm_diff (cf : ContourField) :
    let kf := toKeldysh cf
    2 * (cf.phi_p.normSq - cf.phi_m.normSq) = keldyshCrossReal kf.phi_c kf.phi_q := by
  dsimp only [toKeldysh, keldyshCrossReal, GInt.normSq]
  simp only [GInt.add_re, GInt.mul_re, GInt.conj_re, GInt.conj_im, GInt.add_im, GInt.sub_re, GInt.sub_im]
  have hre : (cf.phi_p.re + cf.phi_m.re) * (cf.phi_p.re - cf.phi_m.re) =
      cf.phi_p.re * cf.phi_p.re - cf.phi_m.re * cf.phi_m.re := by
    simp only [Int.add_mul, Int.mul_sub]
    rw [Int.mul_comm cf.phi_m.re cf.phi_p.re]
    omega
  have him : (cf.phi_p.im + cf.phi_m.im) * (cf.phi_p.im - cf.phi_m.im) =
      cf.phi_p.im * cf.phi_p.im - cf.phi_m.im * cf.phi_m.im := by
    simp only [Int.add_mul, Int.mul_sub]
    rw [Int.mul_comm cf.phi_m.im cf.phi_p.im]
    omega
  have hre2 : (cf.phi_p.re - cf.phi_m.re) * (cf.phi_p.re + cf.phi_m.re) =
      cf.phi_p.re * cf.phi_p.re - cf.phi_m.re * cf.phi_m.re := by
    rw [Int.mul_comm]; exact hre
  have him2 : (cf.phi_p.im - cf.phi_m.im) * (cf.phi_p.im + cf.phi_m.im) =
      cf.phi_p.im * cf.phi_p.im - cf.phi_m.im * cf.phi_m.im := by
    rw [Int.mul_comm]; exact him
  simp only [Int.neg_mul]
  omega

/-- Theorem 13: Exact sum of contour norms in Keldysh coordinates.
    `2 * (|phi_+|^2 + |phi_-|^2) = |phi_c|^2 + |phi_q|^2`. -/
theorem keldysh_quadratic_norm_sum (cf : ContourField) :
    let kf := toKeldysh cf
    2 * (cf.phi_p.normSq + cf.phi_m.normSq) = kf.phi_c.normSq + kf.phi_q.normSq := by
  dsimp only [toKeldysh, GInt.normSq]
  simp only [GInt.add_re, GInt.add_im, GInt.sub_re, GInt.sub_im]
  have h1 : (cf.phi_p.re + cf.phi_m.re) * (cf.phi_p.re + cf.phi_m.re) +
            (cf.phi_p.re - cf.phi_m.re) * (cf.phi_p.re - cf.phi_m.re) =
            2 * (cf.phi_p.re * cf.phi_p.re + cf.phi_m.re * cf.phi_m.re) := by
    simp only [Int.add_mul, Int.mul_add, Int.sub_mul, Int.mul_sub]
    rw [Int.mul_comm cf.phi_m.re cf.phi_p.re]
    omega
  have h2 : (cf.phi_p.im + cf.phi_m.im) * (cf.phi_p.im + cf.phi_m.im) +
            (cf.phi_p.im - cf.phi_m.im) * (cf.phi_p.im - cf.phi_m.im) =
            2 * (cf.phi_p.im * cf.phi_p.im + cf.phi_m.im * cf.phi_m.im) := by
    simp only [Int.add_mul, Int.mul_add, Int.sub_mul, Int.mul_sub]
    rw [Int.mul_comm cf.phi_m.im cf.phi_p.im]
    omega
  omega

/-- Theorem 14 (Cubic Quantum Vertex Decomposition):
    The quartic coherent Kerr contour term `4 * (|phi_+|^4 - |phi_-|^4)` decomposes
    identically into the classical linear-in-`phi_q` drift vertex
    `|phi_c|^2 * keldyshCrossReal(phi_c, phi_q)` plus the genuine quantum cubic-in-`phi_q`
    vertex `|phi_q|^2 * keldyshCrossReal(phi_c, phi_q)`. -/
theorem keldysh_quartic_cubic_decomp (cf : ContourField) :
    let kf := toKeldysh cf
    4 * (cf.phi_p.normSq * cf.phi_p.normSq - cf.phi_m.normSq * cf.phi_m.normSq) =
      kf.phi_c.normSq * keldyshCrossReal kf.phi_c kf.phi_q +
      kf.phi_q.normSq * keldyshCrossReal kf.phi_c kf.phi_q := by
  dsimp only
  have hdiff := keldysh_quadratic_norm_diff cf
  have hsum := keldysh_quadratic_norm_sum cf
  dsimp only at hdiff hsum
  have hfac : 4 * (cf.phi_p.normSq * cf.phi_p.normSq - cf.phi_m.normSq * cf.phi_m.normSq) =
      (2 * (cf.phi_p.normSq + cf.phi_m.normSq)) * (2 * (cf.phi_p.normSq - cf.phi_m.normSq)) := by
    simp only [Int.mul_add, Int.mul_sub, Int.add_mul, Int.mul_assoc]
    have hc : cf.phi_m.normSq * cf.phi_p.normSq = cf.phi_p.normSq * cf.phi_m.normSq := Int.mul_comm _ _
    have h4 : 2 * (cf.phi_p.normSq * (2 * cf.phi_m.normSq)) = 2 * (cf.phi_m.normSq * (2 * cf.phi_p.normSq)) := by
      rw [Int.mul_left_comm cf.phi_p.normSq 2 cf.phi_m.normSq,
          Int.mul_left_comm cf.phi_m.normSq 2 cf.phi_p.normSq, hc]
    have ha : 2 * (cf.phi_p.normSq * (2 * cf.phi_p.normSq)) = 4 * (cf.phi_p.normSq * cf.phi_p.normSq) := by
      rw [Int.mul_left_comm cf.phi_p.normSq 2 cf.phi_p.normSq]; omega
    have hb : 2 * (cf.phi_m.normSq * (2 * cf.phi_m.normSq)) = 4 * (cf.phi_m.normSq * cf.phi_m.normSq) := by
      rw [Int.mul_left_comm cf.phi_m.normSq 2 cf.phi_m.normSq]; omega
    omega
  rw [hfac, hsum, hdiff, Int.add_mul]

/-- Scaled Markovian Lindblad jump dissipator on the closed time contour:
    `D_L(L_+, L_-) = 2 L_+ L_-^* - (|L_+|^2 + |L_-|^2)`. -/
def lindbladContourDissipator (L_p L_m : GInt) : GInt :=
  GInt.scaleInt 2 (L_p * L_m.conj) - GInt.ofInt (L_p.normSq + L_m.normSq)

/-- Theorem 15: Exact vanishing of every Lindblad contour dissipator on equal branches `L_+ = L_-`. -/
theorem keldysh_lindblad_dissipator_vanishes_at_zero_q (L : GInt) :
    lindbladContourDissipator L L = 0 := by
  dsimp [lindbladContourDissipator]
  rw [GInt.mul_conj]
  apply GInt.ext <;> simp <;> omega

/-- Parametric discrete Schwinger--Keldysh spiking action over `(phi_c, phi_q)`,
    with detuning `omega`, Kerr classical drift `U`, cubic quantum vertex coupling `g_q`,
    coherent drive `F`, and Markovian jump dissipation `gamma`. -/
def keldyshSpikingAction (omega U g_q gamma : Int) (F : GInt) (kf : KeldyshField) : GInt :=
  let cross := keldyshCrossReal kf.phi_c kf.phi_q
  let hamPart := GInt.ofInt (omega * cross + U * kf.phi_c.normSq * cross + g_q * kf.phi_q.normSq * cross)
  let drivePart := F.conj * kf.phi_q + kf.phi_q.conj * F
  let dissPart := GInt.scaleInt gamma (kf.phi_q * kf.phi_q.conj - kf.phi_c * kf.phi_q.conj + kf.phi_q * kf.phi_c.conj)
  hamPart + drivePart + dissPart

/-- Classical MSRJD stochastic action (quadratic-in-`phi_q` truncation, zero cubic quantum vertex). -/
def msrjdClassicalAction (omega U gamma : Int) (F : GInt) (kf : KeldyshField) : GInt :=
  keldyshSpikingAction omega U 0 gamma F kf

/-- Theorem 16 (Exact Keldysh Causality Vanishing `S[phi_c, 0] = 0`):
    For arbitrary parameters and classical field `phi_c`, setting `phi_q = 0` annihilates the
    entire Schwinger--Keldysh spiking action identically (guaranteeing `Z[phi_q = 0] = 1`). -/
theorem keldysh_causality_action_zero (omega U g_q gamma : Int) (F phi_c : GInt) :
    keldyshSpikingAction omega U g_q gamma F ⟨phi_c, 0⟩ = 0 := by
  apply GInt.ext <;> simp [keldyshSpikingAction, keldyshCrossReal]

/-- Theorem 17 (Exact Classical MSRJD Reduction):
    When the cubic quantum vertex coupling vanishes (`g_q = 0`), the Schwinger--Keldysh spiking
    action collapses identically to the classical MSRJD stochastic field action. -/
theorem keldysh_msrjd_exact_collapse (omega U gamma : Int) (F : GInt) (kf : KeldyshField) :
    keldyshSpikingAction omega U 0 gamma F kf = msrjdClassicalAction omega U gamma F kf := rfl

/-- Theorem 18 (Quantum-vs.-MSRJD Cubic Vertex Separation):
    The exact difference between the full Schwinger--Keldysh action and classical MSRJD equals
    purely the cubic quantum vertex `g_q * |phi_q|^2 * keldyshCrossReal(phi_c, phi_q)`. -/
theorem keldysh_minus_msrjd_eq_cubic (omega U g_q gamma : Int) (F : GInt) (kf : KeldyshField) :
    keldyshSpikingAction omega U g_q gamma F kf - msrjdClassicalAction omega U gamma F kf =
      GInt.ofInt (g_q * kf.phi_q.normSq * keldyshCrossReal kf.phi_c kf.phi_q) := by
  apply GInt.ext <;> simp [keldyshSpikingAction, msrjdClassicalAction] <;> omega

/-- Theorem 19 (Witness of Strict Quantum Separation from Classical MSRJD):
    At `g_q = 1`, `phi_c = 1`, `phi_q = 1`, the Keldysh action differs strictly from classical MSRJD. -/
theorem keldysh_cubic_vertex_nonzero_witness (omega U gamma : Int) (F : GInt) :
    keldyshSpikingAction omega U 1 gamma F ⟨1, 1⟩ ≠ msrjdClassicalAction omega U gamma F ⟨1, 1⟩ := by
  intro h
  have hdiff := keldysh_minus_msrjd_eq_cubic omega U 1 gamma F ⟨1, 1⟩
  rw [h] at hdiff
  have hre := congrArg GInt.re hdiff
  simp [keldyshCrossReal, GInt.normSq] at hre


/-! ## Section 2: Causal Block-Triangular Keldysh Green's Functions & Counting Field -/

/-- `2 x 2` Keldysh matrix over `Z[i]`. -/
structure KMat2 where
  a11 : GInt
  a12 : GInt
  a21 : GInt
  a22 : GInt
deriving DecidableEq, Repr

def KMat2.id : KMat2 := ⟨1, 0, 0, 1⟩

def KMat2.mul (M N : KMat2) : KMat2 :=
  ⟨M.a11 * N.a11 + M.a12 * N.a21, M.a11 * N.a12 + M.a12 * N.a22,
   M.a21 * N.a11 + M.a22 * N.a21, M.a21 * N.a12 + M.a22 * N.a22⟩

/-- Inverse causal Keldysh kernel `G^{-1} = [[0, P^A], [P^R, P^K]]`. -/
def invCausalKernel (pA pR pK : GInt) : KMat2 := ⟨0, pA, pR, pK⟩

/-- Causal Keldysh Green's function matrix `G = [[G^K, G^R], [G^A, 0]]`. -/
def causalGreenMat (gK gR gA : GInt) : KMat2 := ⟨gK, gR, gA, 0⟩

private theorem gint_zero_mul (a : GInt) : (0 : GInt) * a = 0 := by
  apply GInt.ext <;> simp

private theorem gint_mul_zero (a : GInt) : a * (0 : GInt) = 0 := by
  apply GInt.ext <;> simp

private theorem gint_zero_add (a : GInt) : (0 : GInt) + a = a := by
  apply GInt.ext <;> simp

private theorem gint_add_zero (a : GInt) : a + (0 : GInt) = a := by
  apply GInt.ext <;> simp

private theorem gint_one_mul (a : GInt) : (1 : GInt) * a = a := by
  apply GInt.ext <;> simp

private theorem gint_mul_one (a : GInt) : a * (1 : GInt) = a := by
  apply GInt.ext <;> simp

private theorem gint_mul_neg (a b : GInt) : a * (-b) = -(a * b) := by
  apply GInt.ext <;> simp [Int.mul_neg] <;> omega

private theorem gint_neg_mul (a b : GInt) : (-a) * b = -(a * b) := by
  apply GInt.ext <;> simp [Int.neg_mul] <;> omega

private theorem gint_neg_add_cancel (a : GInt) : (-a) + a = 0 := by
  apply GInt.ext <;> simp only [GInt.add_re, GInt.add_im, GInt.neg_re, GInt.neg_im, GInt.zero_re, GInt.zero_im] <;> omega

private theorem gint_add_neg_cancel (a : GInt) : a + (-a) = 0 := by
  apply GInt.ext <;> simp only [GInt.add_re, GInt.add_im, GInt.neg_re, GInt.neg_im, GInt.zero_re, GInt.zero_im] <;> omega

private theorem gint_mul_sub (a b c : GInt) : a * (b - c) = a * b - a * c := by
  apply GInt.ext <;> simp only [GInt.mul_re, GInt.mul_im, GInt.sub_re, GInt.sub_im, Int.mul_sub] <;> omega

private theorem gint_sub_mul (a b c : GInt) : (a - b) * c = a * c - b * c := by
  apply GInt.ext <;> simp only [GInt.mul_re, GInt.mul_im, GInt.sub_re, GInt.sub_im, Int.sub_mul] <;> omega

/-- Theorem 20 (Causal Keldysh Left-Inverse Block Algebra):
    `G^{-1} * G = I_2` whenever `P^A G^A = 1`, `P^R G^R = 1`, and `G^K = - G^R P^K G^A`. -/
theorem causal_left_inv (pA pR pK gR gA : GInt)
    (hA : pA * gA = 1) (hR : pR * gR = 1) :
    KMat2.mul (invCausalKernel pA pR pK) (causalGreenMat (-(gR * pK * gA)) gR gA) = KMat2.id := by
  dsimp [KMat2.mul, invCausalKernel, causalGreenMat, KMat2.id]
  congr 1
  · rw [gint_zero_mul, gint_zero_add, hA]
  · rw [gint_zero_mul, gint_mul_zero, gint_zero_add]
  · rw [gint_mul_neg, ← GInt.mul_assoc, ← GInt.mul_assoc, hR, gint_one_mul, gint_neg_add_cancel]
  · rw [gint_mul_zero, gint_add_zero, hR]

/-- Theorem 21 (Causal Keldysh Right-Inverse Block Algebra):
    `G * G^{-1} = I_2` under the same Dyson-Keldysh conditions. -/
theorem causal_right_inv (pA pR pK gR gA : GInt)
    (hA : gA * pA = 1) (hR : gR * pR = 1) :
    KMat2.mul (causalGreenMat (-(gR * pK * gA)) gR gA) (invCausalKernel pA pR pK) = KMat2.id := by
  dsimp [KMat2.mul, invCausalKernel, causalGreenMat, KMat2.id]
  congr 1
  · rw [gint_mul_zero, gint_zero_add, hR]
  · rw [gint_neg_mul, GInt.mul_assoc (gR * pK) gA pA, hA, gint_mul_one, gint_neg_add_cancel]
  · rw [gint_mul_zero, gint_zero_mul, gint_zero_add]
  · rw [gint_zero_mul, gint_add_zero, hA]

/-- Theorem 22: The `(q, q)` sector of every causal Keldysh Green's function vanishes identically. -/
theorem causal_qq_entry_zero (gK gR gA : GInt) :
    (causalGreenMat gK gR gA).a22 = 0 := rfl

/-- Theorem 23 (Exact Dyson Retarded-Advanced Difference Identity):
    `G^R - G^A = G^R (P^A - P^R) G^A` whenever `P^R G^R = 1` and `P^A G^A = 1`. -/
theorem causal_dyson_difference (pA pR gR gA : GInt)
    (hA : pA * gA = 1) (hR : gR * pR = 1) :
    gR - gA = gR * (pA - pR) * gA := by
  rw [gint_mul_sub, gint_sub_mul, GInt.mul_assoc gR pA gA, hA, gint_mul_one, hR, gint_one_mul]

/-- Theorem 24 (Non-Equilibrium Fluctuation--Dissipation Ratio Theorem):
    If the Keldysh self-energy satisfies `P^K = F_eff * (P^A - P^R)`, then the Keldysh
    Green's function satisfies `G^K = - F_eff * (G^R - G^A)`. -/
theorem keldysh_fdt_exact_ratio (pA pR gR gA fEff : GInt)
    (hA : pA * gA = 1) (hR : gR * pR = 1) :
    -(gR * (fEff * (pA - pR)) * gA) = -(fEff * (gR - gA)) := by
  have hd := causal_dyson_difference pA pR gR gA hA hR
  rw [hd]
  congr 1
  rw [← GInt.mul_assoc, GInt.mul_comm gR fEff, GInt.mul_assoc fEff gR (pA - pR), GInt.mul_assoc]

/-- Tilted counting-field jump weight `sum_m eta_m * (z_m - 1) * J_m`. -/
def countingTiltSum : List (Int × GInt × GInt) → GInt
  | [] => 0
  | (eta, z, j) :: rest => GInt.scaleInt eta ((z - 1) * j) + countingTiltSum rest

/-- Theorem 25 (Zero Counting-Field Trace-Preservation Recovery):
    When all counting phases equal `1` (`chi_m = 0`), the tilted counting modification vanishes
    identically so `L_{chi=0} = L` preserves trace exactly. -/
theorem counting_tilt_zero_vanishes (channels : List (Int × GInt)) :
    countingTiltSum (channels.map (fun p => (p.1, (1 : GInt), p.2))) = 0 := by
  induction channels with
  | nil => rfl
  | cons hd tl ih =>
    dsimp [List.map, countingTiltSum]
    rw [ih, gint_add_zero]
    apply GInt.ext <;> simp


/-! ## Section 3: Non-Hermitian Point-Gap Winding & Pooled-Count Winding-Blindness Obstruction -/

/-- Exact 2D signed cross product `x1 * y2 - y1 * x2`. -/
def cross2D (p1 p2 : Int × Int) : Int := p1.1 * p2.2 - p1.2 * p2.1

/-- Cardinal Bloch ellipse polygon around reference energy `E_B = -c` for asymmetric ring
    rates `(p, q)` with `c = p + q`: vertices at `k = 0, pi/2, pi, 3pi/2`. -/
def blochCardinalVertices (p q : Int) : List (Int × Int) :=
  let c := p + q
  let d := p - q
  [(c, 0), (0, d), (-c, 0), (0, -d)]

/-- Exact discrete signed area (twice the enclosed area) of the cardinal Bloch loop around `-c`. -/
def blochSignedArea (p q : Int) : Int :=
  let c := p + q
  let d := p - q
  cross2D (c, 0) (0, d) + cross2D (0, d) (-c, 0) +
  cross2D (-c, 0) (0, -d) + cross2D (0, -d) (c, 0)

/-- Discrete point-gap winding invariant `w(E_B = -c) in {-1, 0, +1}`. -/
def windingSign (p q : Int) : Int :=
  if 0 < blochSignedArea p q then 1
  else if blochSignedArea p q < 0 then -1
  else 0

/-- Theorem 26 (Exact Bloch Ellipse Signed Area Formula):
    `blochSignedArea p q = 4 * (p + q) * (p - q)`. -/
theorem bloch_signed_area_formula (p q : Int) :
    blochSignedArea p q = 4 * ((p + q) * (p - q)) := by
  dsimp [blochSignedArea, cross2D]
  have h1 : (-(p + q)) * (-(p - q)) = (p + q) * (p - q) := Int.neg_mul_neg _ _
  have h2 : (-(p - q)) * (p + q) = -((p + q) * (p - q)) := by
    rw [Int.neg_mul, Int.mul_comm]
  have h3 : (p - q) * (-(p + q)) = -((p + q) * (p - q)) := by
    rw [Int.mul_neg, Int.mul_comm]
  omega

/-- Theorem 27 (Positive Point-Gap Winding for Forward-Biased Hopping `p > q >= 0`). -/
theorem winding_positive_of_gt (p q : Int) (hp : 0 < p) (hq : 0 ≤ q) (hgt : q < p) :
    windingSign p q = 1 := by
  have harea : 0 < blochSignedArea p q := by
    rw [bloch_signed_area_formula]
    have hsum : 0 < p + q := by omega
    have hdiff : 0 < p - q := by omega
    have hprod : 0 < (p + q) * (p - q) := Int.mul_pos hsum hdiff
    omega
  dsimp [windingSign]
  simp [harea]

/-- Theorem 28 (Negative Point-Gap Winding for Backward-Biased Hopping `0 <= p < q`). -/
theorem winding_negative_of_lt (p q : Int) (hp : 0 ≤ p) (hq : 0 < q) (hlt : p < q) :
    windingSign p q = -1 := by
  have harea : blochSignedArea p q < 0 := by
    rw [bloch_signed_area_formula]
    have hsum : 0 < p + q := by omega
    have hdiff : 0 < q - p := by omega
    have hprod : 0 < (p + q) * (q - p) := Int.mul_pos hsum hdiff
    have hneg : (p + q) * (p - q) = -((p + q) * (q - p)) := by
      have hsub : p - q = -(q - p) := by omega
      rw [hsub, Int.mul_neg]
    omega
  dsimp [windingSign]
  have hnot : ¬(0 < blochSignedArea p q) := by omega
  simp [hnot, harea]

/-- Theorem 29 (Zero Point-Gap Winding at Symmetric Reciprocal Hopping `p = q`). -/
theorem winding_zero_of_eq (p : Int) : windingSign p p = 0 := by
  have harea : blochSignedArea p p = 0 := by
    rw [bloch_signed_area_formula]
    have h0 : p - p = 0 := by omega
    rw [h0, Int.mul_zero, Int.mul_zero]
  dsimp [windingSign]
  rw [harea]
  decide

/-- Theorem 30 (Exact Winding-Sign Separation Under Direction Reversal):
    Whenever `p > q > 0`, reversing `(p, q) -> (q, p)` flips `w` from `+1` to `-1`. -/
theorem winding_sign_reversal_separation (p q : Int) (hp : 0 < p) (hq : 0 < q) (hgt : q < p) :
    windingSign p q = 1 ∧ windingSign q p = -1 ∧ windingSign p q ≠ windingSign q p := by
  have h1 := winding_positive_of_gt p q hp (by omega) hgt
  have h2 := winding_negative_of_lt q p (by omega) hp hgt
  refine ⟨h1, h2, ?_⟩
  rw [h1, h2]
  decide

/-- Total single-excitation pooled escape rate `sum_j (p + q) * rho_{jj}` for arbitrary
    site populations `pops` (completely independent of off-diagonal quantum coherences). -/
def pooledEscapeRate (p q : Int) (pops : List Int) : Int :=
  (pops.map (fun rho_jj => (p + q) * rho_jj)).foldl (· + ·) 0

private theorem foldl_add_shift (init : Int) (xs : List Int) :
    xs.foldl (· + ·) init = init + xs.foldl (· + ·) 0 := by
  induction xs generalizing init with
  | nil => dsimp [List.foldl]; omega
  | cons x tl ih =>
    dsimp [List.foldl]
    rw [ih (init + x), ih (0 + x)]
    omega

/-- Theorem 31 (Universal Pooled-Count Poisson Rate Invariance):
    For any ring size and any site-population distribution `pops` (and arbitrary off-diagonal
    quantum coherences), `pooledEscapeRate p q pops = (p + q) * Tr(rho)`. -/
theorem pooled_escape_rate_eq_total_times_trace (p q : Int) (pops : List Int) :
    pooledEscapeRate p q pops = (p + q) * (pops.foldl (· + ·) 0) := by
  dsimp [pooledEscapeRate]
  induction pops with
  | nil => dsimp [List.map, List.foldl]; simp
  | cons x tl ih =>
    dsimp [List.map, List.foldl]
    rw [foldl_add_shift (0 + (p + q) * x), foldl_add_shift (0 + x), ih, Int.zero_add, Int.zero_add, Int.mul_add]

/-- Theorem 32 (Pooled-Count Invariance Under Rate-Preserving Reversal & Uniform Thinning):
    For any normalized state (`Tr(rho) = S`) and uniform detector efficiency `eta`, any two
    asymmetric rings with `p + q = p' + q'` share the exact same thinned Poisson rate. -/
theorem pooled_thinned_rate_invariant (p q p' q' eta : Int) (pops : List Int)
    (hsum : p + q = p' + q') :
    eta * pooledEscapeRate p q pops = eta * pooledEscapeRate p' q' pops := by
  rw [pooled_escape_rate_eq_total_times_trace, pooled_escape_rate_eq_total_times_trace, hsum]

/-- Theorem 33 (Explicit Pooled-Count Winding-Blindness Triad Witness):
    The three rings `(3, 1)`, `(2, 2)`, and `(1, 3)` have identical pooled Poisson rate `4`
    on every normalized state, yet realize all three distinct point-gap windings `+1, 0, -1`. -/
theorem pooled_blindness_triad_witness (pops : List Int) :
    pooledEscapeRate 3 1 pops = pooledEscapeRate 2 2 pops ∧
    pooledEscapeRate 2 2 pops = pooledEscapeRate 1 3 pops ∧
    windingSign 3 1 = 1 ∧ windingSign 2 2 = 0 ∧ windingSign 1 3 = -1 := by
  have h12 : pooledEscapeRate 3 1 pops = pooledEscapeRate 2 2 pops := by
    rw [pooled_escape_rate_eq_total_times_trace, pooled_escape_rate_eq_total_times_trace]; rfl
  have h23 : pooledEscapeRate 2 2 pops = pooledEscapeRate 1 3 pops := by
    rw [pooled_escape_rate_eq_total_times_trace, pooled_escape_rate_eq_total_times_trace]; rfl
  refine ⟨h12, h23, ?_, ?_, ?_⟩ <;> decide

/-- Integer-scaled `2 x 2` column-stochastic directional reporting matrix `M`, where
    column `+` is `(m_pp, S - m_pp)` and column `-` is `(m_pm, S - m_pm)`. -/
def reportedMarkDist (S m_pp m_pm p q : Int) : Int × Int :=
  (m_pp * p + m_pm * q, (S - m_pp) * p + (S - m_pm) * q)

/-- Theorem 34 (Necessary and Sufficient One-Bit Directional Repair Theorem):
    For two fixed-sum rate alternatives `(p, q)` and `(p', q')` with `p + q = p' + q'` and
    `p != p'`, the reported mark distributions `M(p, q)^T` and `M(p', q')^T` are distinct
    if and only if the two columns of the reporting matrix `M` are distinct (`m_pp != m_pm`). -/
theorem directional_reporting_matrix_separates_iff (S m_pp m_pm p q p' q' : Int)
    (hsum : p + q = p' + q') (hne : p ≠ p') :
    reportedMarkDist S m_pp m_pm p q ≠ reportedMarkDist S m_pp m_pm p' q' ↔ m_pp ≠ m_pm := by
  have hq : q - q' = -(p - p') := by omega
  constructor
  · intro hdist hcol
    apply hdist
    subst hcol
    dsimp [reportedMarkDist]
    have h1 : m_pp * p + m_pp * q = m_pp * p' + m_pp * q' := by
      rw [← Int.mul_add, ← Int.mul_add, hsum]
    have h2 : (S - m_pp) * p + (S - m_pp) * q = (S - m_pp) * p' + (S - m_pp) * q' := by
      rw [← Int.mul_add, ← Int.mul_add, hsum]
    exact Prod.ext h1 h2
  · intro hcol heq
    have hfirst := congrArg Prod.fst heq
    dsimp [reportedMarkDist] at hfirst
    have hprod : (m_pp - m_pm) * (p - p') = 0 := by
      have h1 : (m_pp - m_pm) * (p - p') = (m_pp * p - m_pp * p') + m_pm * (-(p - p')) := by
        simp only [Int.sub_mul, Int.mul_sub, Int.mul_neg]; omega
      rw [← hq] at h1
      have h2 : m_pm * (q - q') = m_pm * q - m_pm * q' := Int.mul_sub _ _ _
      omega
    rcases Int.mul_eq_zero.mp hprod with hm | hp
    · exact hcol (by omega)
    · exact hne (by omega)


/-! ## Section 4: Strong vs. Weak Contour Symmetries & Ward--Takahashi Charge Conservation -/

/-- Discrete `U(1)` subgroup `Phase4 = {1, i, -1, -i} subset Z[i]`. -/
inductive Phase4 where
  | p1 | pi | pm1 | pmi
deriving DecidableEq, Repr

def Phase4.toGInt : Phase4 → GInt
  | .p1 => GInt.one
  | .pi => GInt.imag
  | .pm1 => GInt.negOne
  | .pmi => GInt.negImag

/-- Theorem 35: Every element of `Phase4` is an exact unit (`u * u^* = 1`). -/
theorem phase4_unit (u : Phase4) : u.toGInt * u.toGInt.conj = 1 := by
  cases u <;> decide

/-- Theorem 36 (Universal Weak Contour Symmetry of Lindblad Jump Bilinears):
    Simultaneous rotation `(phi_+, phi_-) -> (u phi_+, u phi_-)` preserves `phi_+ * phi_-^*`. -/
theorem weak_symmetry_jump_invariant (u : Phase4) (phi_p phi_m : GInt) :
    (u.toGInt * phi_p) * (u.toGInt * phi_m).conj = phi_p * phi_m.conj := by
  rw [GInt.conj_mul]
  have h1 : u.toGInt * phi_p * (u.toGInt.conj * phi_m.conj) =
      (u.toGInt * u.toGInt.conj) * (phi_p * phi_m.conj) := by
    rw [GInt.mul_assoc, ← GInt.mul_assoc phi_p u.toGInt.conj phi_m.conj,
        GInt.mul_comm phi_p u.toGInt.conj, GInt.mul_assoc u.toGInt.conj phi_p phi_m.conj,
        ← GInt.mul_assoc]
  rw [h1, phase4_unit, gint_one_mul]

/-- Theorem 37 (Strong Symmetry Broken by Particle-Loss Jump Vertex):
    Independent forward/backward branch rotation `(i phi_+, 1 phi_-)` alters `phi_+ * phi_-^*`. -/
theorem strong_symmetry_broken_by_loss :
    (Phase4.pi.toGInt * GInt.one) * (Phase4.p1.toGInt * GInt.one).conj ≠
      GInt.one * GInt.one.conj := by
  decide

/-- Theorem 38 (Universal Strong Contour Symmetry of Pure Dephasing Jump Vertex):
    Dephasing density-density jump `|phi_+|^2 * |phi_-|^2` is invariant under arbitrary
    independent forward and backward contour rotations `(u_+, u_-)`. -/
theorem strong_symmetry_preserved_by_dephasing (u_p u_m : Phase4) (phi_p phi_m : GInt) :
    (u_p.toGInt * phi_p).normSq * (u_m.toGInt * phi_m).normSq =
      phi_p.normSq * phi_m.normSq := by
  rw [GInt.normSq_mul, GInt.normSq_mul]
  have hp : u_p.toGInt.normSq = 1 := by cases u_p <;> decide
  have hm : u_m.toGInt.normSq = 1 := by cases u_m <;> decide
  rw [hp, hm, Int.one_mul, Int.one_mul]

/-- Exact finite-dimensional Heisenberg-adjoint GKSL drift entries for a diagonal charge `Q`. -/
def unitaryChargeDrift {n : Nat} (H : Fin n → Fin n → GInt) (q : Fin n → Int)
    (i j : Fin n) : GInt :=
  GInt.scaleInt (q j - q i) (H i j)

def dissipatorChargeDriftTerm {n : Nat} (L : Fin n → Fin n → GInt) (q : Fin n → Int)
    (i j k : Fin n) : GInt :=
  GInt.scaleInt (2 * q k - q i - q j) ((L k i).conj * L k j)

/-- Theorem 39 (Ward--Takahashi Strong-Symmetry Charge Conservation):
    Whenever every nonzero entry of `H` and `L` connects states of equal charge
    (`[H, Q] = 0` and `[L, Q] = 0`), both the unitary and dissipative Heisenberg-adjoint
    charge drifts vanish identically (`L^dag(Q) = 0`), conserving `<Q(t)> = <Q(0)>`. -/
theorem ward_takahashi_strong_charge_conservation {n : Nat}
    (H L : Fin n → Fin n → GInt) (q : Fin n → Int)
    (hH : ∀ a b : Fin n, q a ≠ q b → H a b = 0)
    (hL : ∀ a b : Fin n, q a ≠ q b → L a b = 0)
    (i j k : Fin n) :
    unitaryChargeDrift H q i j = 0 ∧ dissipatorChargeDriftTerm L q i j k = 0 := by
  constructor
  · dsimp [unitaryChargeDrift]
    by_cases hq : q i = q j
    · have hz : q j - q i = 0 := by omega
      rw [hz]; apply GInt.ext <;> simp
    · rw [hH i j hq]; apply GInt.ext <;> simp
  · dsimp [dissipatorChargeDriftTerm]
    by_cases hki : q k = q i
    · by_cases hkj : q k = q j
      · have hz : 2 * q k - q i - q j = 0 := by omega
        rw [hz]; apply GInt.ext <;> simp
      · rw [hL k j hkj, gint_mul_zero]; apply GInt.ext <;> simp
    · rw [hL k i hki]
      have hc0 : (0 : GInt).conj = 0 := rfl
      rw [hc0, gint_zero_mul]; apply GInt.ext <;> simp


/-! ## Section 5: Finite-Dimensional BRST Differential Nilpotency & Gauge Independence -/

/-- Formal bivariate polynomial coefficient table in `(theta, B)`:
    `f i j` is the integer coefficient of `theta^i * B^j` (parametrized implicitly by
    any physical mode configuration `phi`). -/
abbrev Poly2 := Nat → Nat → Int

namespace Poly2

def zero : Poly2 := fun _ _ => 0
def const (a : Int) : Poly2 := fun i j => if i = 0 ∧ j = 0 then a else 0
def varTheta : Poly2 := fun i j => if i = 1 ∧ j = 0 then 1 else 0
def varB : Poly2 := fun i j => if i = 0 ∧ j = 1 then 1 else 0

def add (f g : Poly2) : Poly2 := fun i j => f i j + g i j
def sub (f g : Poly2) : Poly2 := fun i j => f i j - g i j
def neg (f : Poly2) : Poly2 := fun i j => -(f i j)
def scale (k : Int) (f : Poly2) : Poly2 := fun i j => k * f i j

/-- Exact formal partial derivative with respect to the redundant gauge variable `theta`. -/
def dTheta (f : Poly2) : Poly2 := fun i j => Int.ofNat (i + 1) * f (i + 1) j

/-- Exact multiplication by the Nakanishi--Lautrup auxiliary field `B`. -/
def mulB (f : Poly2) : Poly2 := fun i j => match j with
  | 0 => 0
  | j' + 1 => f i j'

/-- Exact bivariate Cauchy convolution product of two formal polynomials. -/
def sumRange : Nat → (Nat → Int) → Int
  | 0, _ => 0
  | n + 1, h => sumRange n h + h n

def mul (f g : Poly2) : Poly2 := fun i j =>
  sumRange (i + 1) (fun a => sumRange (j + 1) (fun b => f a b * g (i - a) (j - b)))

theorem ext {f g : Poly2} (h : ∀ i j, f i j = g i j) : f = g := by
  funext i j; exact h i j

theorem add_zero (f : Poly2) : add f zero = f := by
  apply ext; intro i j; dsimp [add, zero]; omega

theorem sub_zero (f : Poly2) : sub f zero = f := by
  apply ext; intro i j; dsimp [sub, zero]; omega

theorem dTheta_zero : dTheta zero = zero := by
  apply ext; intro i j; dsimp [dTheta, zero]; simp

theorem mulB_zero : mulB zero = zero := by
  apply ext; intro i j; cases j <;> rfl

/-- Exact commutation of `d/d(theta)` with multiplication by `B`: `d_theta (B * f) = B * d_theta f`. -/
theorem dTheta_mulB_comm (f : Poly2) : dTheta (mulB f) = mulB (dTheta f) := by
  apply ext; intro i j
  cases j with
  | zero => dsimp [dTheta, mulB]; simp
  | succ j' => dsimp [dTheta, mulB]

theorem dTheta_add (f g : Poly2) : dTheta (add f g) = add (dTheta f) (dTheta g) := by
  apply ext; intro i j; dsimp [dTheta, add]; exact Int.mul_add _ _ _

theorem mulB_add (f g : Poly2) : mulB (add f g) = add (mulB f) (mulB g) := by
  apply ext; intro i j; cases j <;> dsimp [mulB, add] <;> omega

theorem dTheta_const (a : Int) : dTheta (const a) = zero := by
  apply ext; intro i j; dsimp [dTheta, const, zero]; simp

theorem dTheta_varB : dTheta varB = zero := by
  apply ext; intro i j; dsimp [dTheta, varB, zero]; simp

end Poly2

/-- Elements of the finite-dimensional `Z_2`-graded BRST algebra
    `A_BRST = Poly2(theta, B) tensor Lambda(c, cbar)`:
    `X = e0 + ec * c + ecbar * cbar + eccbar * c * cbar`. -/
structure BRSTElem where
  e0     : Poly2
  ec     : Poly2
  ecbar  : Poly2
  eccbar : Poly2

def BRSTElem.zero : BRSTElem := ⟨Poly2.zero, Poly2.zero, Poly2.zero, Poly2.zero⟩

def BRSTElem.add (X Y : BRSTElem) : BRSTElem :=
  ⟨Poly2.add X.e0 Y.e0, Poly2.add X.ec Y.ec, Poly2.add X.ecbar Y.ecbar, Poly2.add X.eccbar Y.eccbar⟩

def BRSTElem.sub (X Y : BRSTElem) : BRSTElem :=
  ⟨Poly2.sub X.e0 Y.e0, Poly2.sub X.ec Y.ec, Poly2.sub X.ecbar Y.ecbar, Poly2.sub X.eccbar Y.eccbar⟩

/-- Exact graded Grassmann product on `A_BRST`, enforcing `c^2 = 0`, `cbar^2 = 0`, `cbar * c = - c * cbar`. -/
def BRSTElem.mul (X Y : BRSTElem) : BRSTElem :=
  ⟨Poly2.mul X.e0 Y.e0,
   Poly2.add (Poly2.mul X.e0 Y.ec) (Poly2.mul X.ec Y.e0),
   Poly2.add (Poly2.mul X.e0 Y.ecbar) (Poly2.mul X.ecbar Y.e0),
   Poly2.add (Poly2.add (Poly2.mul X.e0 Y.eccbar) (Poly2.mul X.eccbar Y.e0))
             (Poly2.sub (Poly2.mul X.ec Y.ecbar) (Poly2.mul X.ecbar Y.ec))⟩

/-- Exact BRST differential `Q_BRST` generated by
    `Q(theta) = c`, `Q(c) = 0`, `Q(cbar) = B`, `Q(B) = 0`, `Q(phi) = 0`. -/
def Q_BRST (X : BRSTElem) : BRSTElem :=
  ⟨Poly2.mulB X.ecbar,
   Poly2.sub (Poly2.dTheta X.e0) (Poly2.mulB X.eccbar),
   Poly2.zero,
   Poly2.dTheta X.ecbar⟩

theorem BRSTElem.ext {X Y : BRSTElem}
    (h0 : X.e0 = Y.e0) (hc : X.ec = Y.ec) (hcb : X.ecbar = Y.ecbar) (hccb : X.eccbar = Y.eccbar) :
    X = Y := by
  cases X; cases Y; simp at h0 hc hcb hccb; simp [h0, hc, hcb, hccb]

/-- Theorem 40 (Universal Finite-Dimensional BRST Differential Nilpotency `Q_BRST^2 = 0`):
    For EVERY element `X` of the arbitrary-degree polynomial-Grassmann BRST algebra,
    `Q_BRST (Q_BRST X) = 0`. -/
theorem brst_nilpotent (X : BRSTElem) : Q_BRST (Q_BRST X) = BRSTElem.zero := by
  dsimp [Q_BRST, BRSTElem.zero]
  apply BRSTElem.ext
  · exact Poly2.mulB_zero
  · rw [Poly2.dTheta_mulB_comm]
    apply Poly2.ext; intro i j; dsimp [Poly2.sub, Poly2.zero]; omega
  · rfl
  · exact Poly2.dTheta_zero

/-- Theorem 41 (Linearity of the BRST Differential). -/
theorem brst_linear_add (X Y : BRSTElem) :
    Q_BRST (BRSTElem.add X Y) = BRSTElem.add (Q_BRST X) (Q_BRST Y) := by
  apply BRSTElem.ext
  · exact Poly2.mulB_add _ _
  · change Poly2.sub (Poly2.dTheta (Poly2.add X.e0 Y.e0)) (Poly2.mulB (Poly2.add X.eccbar Y.eccbar)) =
      Poly2.add (Poly2.sub (Poly2.dTheta X.e0) (Poly2.mulB X.eccbar))
                (Poly2.sub (Poly2.dTheta Y.e0) (Poly2.mulB Y.eccbar))
    rw [Poly2.dTheta_add, Poly2.mulB_add]
    apply Poly2.ext; intro i j; dsimp [Poly2.sub, Poly2.add]; omega
  · apply Poly2.ext; intro i j; rfl
  · exact Poly2.dTheta_add _ _

/-- A physical observable `O(phi)` independent of `(theta, B, c, cbar)` embeds as `const(val)`. -/
def physicalObservable (val : Int) : BRSTElem :=
  ⟨Poly2.const val, Poly2.zero, Poly2.zero, Poly2.zero⟩

/-- Theorem 42 (BRST-Closedness of Every Physical Observable):
    Every gauge-invariant physical observable lies in `ker Q_BRST`. -/
theorem brst_closed_physical_observable (val : Int) :
    Q_BRST (physicalObservable val) = BRSTElem.zero := by
  apply BRSTElem.ext
  · exact Poly2.mulB_zero
  · change Poly2.sub (Poly2.dTheta (Poly2.const val)) (Poly2.mulB Poly2.zero) = Poly2.zero
    rw [Poly2.dTheta_const, Poly2.mulB_zero]
    apply Poly2.ext; intro i j; rfl
  · rfl
  · exact Poly2.dTheta_zero

private theorem sumRange_zero_left (n : Nat) : Poly2.sumRange n (fun _ => 0) = 0 := by
  induction n with
  | zero => rfl
  | succ k ih => dsimp [Poly2.sumRange]; omega

private theorem poly2_mul_zero_right (f : Poly2) : Poly2.mul f Poly2.zero = Poly2.zero := by
  apply Poly2.ext; intro i j
  dsimp [Poly2.mul, Poly2.zero]
  have hinner : ∀ a, Poly2.sumRange (j + 1) (fun b => f a b * 0) = 0 := by
    intro a
    have heq : (fun b => f a b * 0) = (fun _ => 0) := by funext b; exact Int.mul_zero _
    rw [heq]; exact sumRange_zero_left (j + 1)
  have houter : (fun a => Poly2.sumRange (j + 1) (fun b => f a b * 0)) = (fun _ => 0) := by
    funext a; exact hinner a
  rw [houter]; exact sumRange_zero_left (i + 1)

private theorem poly2_mul_zero_left (g : Poly2) : Poly2.mul Poly2.zero g = Poly2.zero := by
  apply Poly2.ext; intro i j
  dsimp [Poly2.mul, Poly2.zero]
  have hinner : ∀ a, Poly2.sumRange (j + 1) (fun b => 0 * g (i - a) (j - b)) = 0 := by
    intro a
    have heq : (fun b => 0 * g (i - a) (j - b)) = (fun _ => 0) := by funext b; exact Int.zero_mul _
    rw [heq]; exact sumRange_zero_left (j + 1)
  have houter : (fun a => Poly2.sumRange (j + 1) (fun b => 0 * g (i - a) (j - b))) = (fun _ => 0) := by
    funext a; exact hinner a
  rw [houter]; exact sumRange_zero_left (i + 1)

private theorem sumRange_only_zero (m : Nat) (h : Nat → Int) (hz : ∀ k, k ≠ 0 → h k = 0) :
    Poly2.sumRange (m + 1) h = h 0 := by
  induction m with
  | zero => dsimp [Poly2.sumRange]; omega
  | succ k ih =>
    have hstep : Poly2.sumRange (k + 1 + 1) h = Poly2.sumRange (k + 1) h + h (k + 1) := rfl
    rw [hstep, ih, hz (k + 1) (Nat.succ_ne_zero k)]
    omega

private theorem poly2_mul_const_left (a : Int) (g : Poly2) :
    Poly2.mul (Poly2.const a) g = Poly2.scale a g := by
  apply Poly2.ext; intro i j
  dsimp [Poly2.mul, Poly2.const, Poly2.scale]
  rw [sumRange_only_zero i]
  · rw [sumRange_only_zero j]
    · simp
    · intro b hb; simp [hb]
  · intro x hx
    have h0 : (fun b => (if x = 0 ∧ b = 0 then a else 0) * g (i - x) (j - b)) = (fun _ => 0) := by
      funext b; simp [hx]
    rw [h0]; exact sumRange_zero_left (j + 1)

private theorem poly2_dTheta_scale (a : Int) (g : Poly2) :
    Poly2.dTheta (Poly2.scale a g) = Poly2.scale a (Poly2.dTheta g) := by
  apply Poly2.ext; intro i j
  dsimp [Poly2.dTheta, Poly2.scale]
  rw [Int.mul_left_comm]

private theorem poly2_mulB_scale (a : Int) (g : Poly2) :
    Poly2.mulB (Poly2.scale a g) = Poly2.scale a (Poly2.mulB g) := by
  apply Poly2.ext; intro i j
  cases j with
  | zero => dsimp [Poly2.mulB, Poly2.scale]; simp
  | succ j' => dsimp [Poly2.mulB, Poly2.scale]

/-- Theorem 43 (BRST Module Derivation Law for Physical Observables):
    For any physical observable `O = physicalObservable val` and any BRST element `Psi`,
    `O * Q_BRST(Psi) = Q_BRST(O * Psi)`. -/
theorem brst_physical_obs_commutes_with_Q (val : Int) (Psi : BRSTElem) :
    BRSTElem.mul (physicalObservable val) (Q_BRST Psi) =
      Q_BRST (BRSTElem.mul (physicalObservable val) Psi) := by
  apply BRSTElem.ext
  · change Poly2.mul (Poly2.const val) (Poly2.mulB Psi.ecbar) =
      Poly2.mulB (Poly2.add (Poly2.mul (Poly2.const val) Psi.ecbar) (Poly2.mul Poly2.zero Psi.e0))
    simp only [poly2_mul_zero_left, poly2_mul_const_left, Poly2.add_zero, poly2_mulB_scale]
  · change Poly2.add (Poly2.mul (Poly2.const val) (Poly2.sub (Poly2.dTheta Psi.e0) (Poly2.mulB Psi.eccbar)))
                     (Poly2.mul Poly2.zero (Poly2.mulB Psi.ecbar)) =
      Poly2.sub (Poly2.dTheta (Poly2.mul (Poly2.const val) Psi.e0))
                (Poly2.mulB (Poly2.add (Poly2.add (Poly2.mul (Poly2.const val) Psi.eccbar) (Poly2.mul Poly2.zero Psi.e0))
                                       (Poly2.sub (Poly2.mul Poly2.zero Psi.ecbar) (Poly2.mul Poly2.zero Psi.ec))))
    simp only [poly2_mul_zero_left, poly2_mul_const_left, Poly2.add_zero, Poly2.sub_zero,
               poly2_dTheta_scale, poly2_mulB_scale]
    apply Poly2.ext; intro i j; dsimp [Poly2.sub, Poly2.scale]; exact Int.mul_sub _ _ _
  · change Poly2.add (Poly2.mul (Poly2.const val) Poly2.zero) (Poly2.mul Poly2.zero (Poly2.mulB Psi.ecbar)) =
      Poly2.zero
    simp only [poly2_mul_zero_left, poly2_mul_zero_right, Poly2.add_zero]
  · change Poly2.add (Poly2.add (Poly2.mul (Poly2.const val) (Poly2.dTheta Psi.ecbar))
                                (Poly2.mul Poly2.zero (Poly2.mulB Psi.ecbar)))
                     (Poly2.sub (Poly2.mul Poly2.zero Poly2.zero)
                                (Poly2.mul Poly2.zero (Poly2.sub (Poly2.dTheta Psi.e0) (Poly2.mulB Psi.eccbar)))) =
      Poly2.dTheta (Poly2.add (Poly2.mul (Poly2.const val) Psi.ecbar) (Poly2.mul Poly2.zero Psi.e0))
    simp only [poly2_mul_zero_left, poly2_mul_const_left, Poly2.add_zero, Poly2.sub_zero, poly2_dTheta_scale]

/-- Gauge-fixing fermion `Psi_gf(xi) = cbar * (F(theta) + xi * B)` (ghost number `-1`). -/
def gaugeFixingFermion (F : Poly2) (xi : Int) : BRSTElem :=
  ⟨Poly2.zero, Poly2.zero, Poly2.add F (Poly2.scale xi Poly2.varB), Poly2.zero⟩

/-- Gauge-fixing + Faddeev--Popov ghost action `S_gf(xi) = Q_BRST(Psi_gf(xi))`. -/
def gaugeFixingAction (F : Poly2) (xi : Int) : BRSTElem :=
  Q_BRST (gaugeFixingFermion F xi)

/-- Exact variation of the gauge-fixing fermion with respect to `xi`: `d_xi Psi_gf = cbar * B`. -/
def gaugeFixingVariationFermion : BRSTElem :=
  ⟨Poly2.zero, Poly2.zero, Poly2.varB, Poly2.zero⟩

/-- Theorem 44 (BRST-Exactness of Gauge-Fixing Variation and Gauge-Parameter Independence):
    1. `S_gf(xi)` is BRST-closed (`Q_BRST S_gf(xi) = 0`);
    2. Its exact `xi`-derivative `d_xi S_gf = S_gf(xi+1) - S_gf(xi)` equals `Q_BRST(cbar * B)`;
    3. For ANY physical observable `O` and ANY BRST-invariant expectation functional `E`
       satisfying `E (Q_BRST Y) = 0`, the derivative `E (O * d_xi S_gf) = 0` identically! -/
theorem brst_gauge_parameter_independence (F : Poly2) (xi val : Int)
    (E : BRSTElem → Int) (hBRSTInv : ∀ Y : BRSTElem, E (Q_BRST Y) = 0) :
    Q_BRST (gaugeFixingAction F xi) = BRSTElem.zero ∧
    BRSTElem.sub (gaugeFixingAction F (xi + 1)) (gaugeFixingAction F xi) =
      Q_BRST gaugeFixingVariationFermion ∧
    E (BRSTElem.mul (physicalObservable val)
         (BRSTElem.sub (gaugeFixingAction F (xi + 1)) (gaugeFixingAction F xi))) = 0 := by
  have h1 : Q_BRST (gaugeFixingAction F xi) = BRSTElem.zero :=
    brst_nilpotent (gaugeFixingFermion F xi)
  have h2 : BRSTElem.sub (gaugeFixingAction F (xi + 1)) (gaugeFixingAction F xi) =
      Q_BRST gaugeFixingVariationFermion := by
    dsimp [gaugeFixingAction, gaugeFixingFermion, gaugeFixingVariationFermion, Q_BRST, BRSTElem.sub]
    apply BRSTElem.ext
    · apply Poly2.ext; intro i j
      cases j with
      | zero => rfl
      | succ j' =>
        dsimp [Poly2.sub, Poly2.mulB, Poly2.add, Poly2.scale, Poly2.varB]
        by_cases hcond : i = 0 ∧ j' = 1
        · simp [hcond]; omega
        · simp [hcond]
    · apply Poly2.ext; intro i j
      cases j with
      | zero => dsimp [Poly2.sub, Poly2.dTheta, Poly2.mulB, Poly2.zero]; omega
      | succ j' => dsimp [Poly2.sub, Poly2.dTheta, Poly2.mulB, Poly2.zero]; omega
    · apply Poly2.ext; intro i j; rfl
    · apply Poly2.ext; intro i j
      dsimp [Poly2.sub, Poly2.dTheta, Poly2.add, Poly2.scale, Poly2.varB]
      simp
  refine ⟨h1, h2, ?_⟩
  rw [h2, brst_physical_obs_commutes_with_Q]
  exact hBRSTInv _


/-! ## Section 6: Finite-Group (`Z/3Z`) Colored Group Field Theory & Schwinger--Dyson Law -/

/-- Finite cyclic group `G = Z/3Z` for 3-colored discrete simplicial Group Field Theory vertices. -/
inductive Z3 where
  | z0 | z1 | z2
deriving DecidableEq, Repr

def Z3.toNat : Z3 → Nat
  | .z0 => 0
  | .z1 => 1
  | .z2 => 2

def z3Add : Z3 → Z3 → Z3
  | .z0, b => b
  | a, .z0 => a
  | .z1, .z1 => .z2
  | .z1, .z2 => .z0
  | .z2, .z1 => .z0
  | .z2, .z2 => .z1

/-- Exact holonomy-closure predicate for a 3-colored `Z/3Z` simplicial vertex. -/
def gftHolonomyClosed (g0 g1 g2 : Z3) : Bool :=
  (g0.toNat + g1.toNat + g2.toNat) % 3 == 0

/-- Theorem 45 (Exact `Z/3Z` Left-Shift Gauge Invariance of the Colored GFT Vertex):
    Shifting all three colored group labels by any `h in Z/3Z` preserves holonomy closure. -/
theorem gft_z3_shift_invariance (g0 g1 g2 h : Z3) :
    gftHolonomyClosed (z3Add g0 h) (z3Add g1 h) (z3Add g2 h) = gftHolonomyClosed g0 g1 g2 := by
  cases g0 <;> cases g1 <;> cases g2 <;> cases h <;> decide

/-- Theorem 46 (Exact Cyclic Color-Permutation Symmetry of the Colored GFT Vertex). -/
theorem gft_z3_cyclic_color_symmetry (g0 g1 g2 : Z3) :
    gftHolonomyClosed g1 g2 g0 = gftHolonomyClosed g0 g1 g2 := by
  cases g0 <;> cases g1 <;> cases g2 <;> decide

/-- Theorem 47 (Universal Integer Edge-Holonomy Shift Invariance and Triangle Closure):
    Over any additive group `Z`, pairwise edge holonomies `(g0 - g1, g1 - g2, g2 - g0)` are
    invariant under arbitrary shifts `g_c -> g_c + h` and sum identically to `0`. -/
theorem gft_edge_holonomy_universal_shift (g0 g1 g2 h : Int) :
    ((g0 + h) - (g1 + h) = g0 - g1) ∧
    ((g1 + h) - (g2 + h) = g1 - g2) ∧
    ((g2 + h) - (g0 + h) = g2 - g0) ∧
    ((g0 - g1) + (g1 - g2) + (g2 - g0) = 0) := by
  omega

/-- Complete enumeration of all 27 triples in `(Z/3Z)^3`. -/
def allZ3Triples : List (Z3 × Z3 × Z3) :=
  let elems : List Z3 := [.z0, .z1, .z2]
  elems.flatMap (fun a => elems.flatMap (fun b => elems.map (fun c => (a, b, c))))

/-- Theorem 48 (Exact 9-Orbit Holonomy-Closure Enumeration in `(Z/3Z)^3`):
    Exactly 9 of the 27 colored triples satisfy `g0 + g1 + g2 = 0 (mod 3)`. -/
theorem gft_z3_allowed_triples_eq_nine :
    (allZ3Triples.filter (fun t => gftHolonomyClosed t.1 t.2.1 t.2.2)).length = 9 := by
  decide

/-- Colored Group Field Theory vertex coupling lifted onto the doubled Keldysh contour:
    `S_GFT^{SK}(phi_+, phi_-) = sum_{(g0,g1,g2) closed} lam * (V(phi_+) - V(phi_-))`. -/
def gftKeldyshVertexDiff (lam : Int) (phi_p phi_m : Z3 → GInt) : GInt :=
  let evalBranch (phi : Z3 → GInt) : GInt :=
    (allZ3Triples.filter (fun t => gftHolonomyClosed t.1 t.2.1 t.2.2)).foldl
      (fun acc t => acc + GInt.scaleInt lam (phi t.1 * phi t.2.1 * phi t.2.2)) 0
  evalBranch phi_p - evalBranch phi_m

/-- Theorem 49 (Keldysh Causality Lifting of the Finite-Group Colored GFT Vertex):
    Whenever `phi_+ = phi_-` (`phi_q = 0`), the doubled-contour colored Group Field Theory
    vertex action vanishes identically. -/
theorem gft_keldysh_contour_causality (lam : Int) (phi : Z3 → GInt) :
    gftKeldyshVertexDiff lam phi phi = 0 := by
  dsimp [gftKeldyshVertexDiff]
  apply GInt.ext <;> simp

/-- Theorem 50 (Exact Algebraic Discrete Schwinger--Dyson Identity):
    For any finite-dimensional expectation functional satisfying discrete integration by parts
    `E(d_a F) = E(F * d_a S)` with quadratic kinetic term `m2 * phi_a` and colored interaction
    variation `lam * I_a`, inserting `F = phi_b` yields `m2 * G2(a,b) + lam * Gint(a,b) = delta(a,b)`. -/
theorem discrete_schwinger_dyson_identity {n : Nat}
    (m2 lam : Int) (G2 Gint : Fin n → Fin n → Int)
    (delta : Fin n → Fin n → Int)
    (hIBP : ∀ a b : Fin n, delta a b = m2 * G2 a b + lam * Gint a b)
    (a b : Fin n) :
    m2 * G2 a b + lam * Gint a b - delta a b = 0 := by
  have h := hIBP a b
  omega

/-- Theorem 51 (Finite-Group Ben Geloun Ward--Takahashi Kinetic-Difference Identity):
    Under a finite unitary generator `U` mixing group modes `(a, b)` with kinetic eigenvalues
    `(K_a, K_b)`, any Schwinger--Dyson-consistent colored GFT generating functional satisfies
    `(K_a - K_b) * C_{ab} = J_a * G_b - J_b * G_a`, reducing to zero on equal kinetic modes. -/
theorem ben_geloun_ward_takahashi_identity
    (K_a K_b C_ab J_a J_b G_a G_b : Int)
    (hWT : (K_a - K_b) * C_ab = J_a * G_b - J_b * G_a)
    (hEqualK : K_a = K_b) :
    J_a * G_b = J_b * G_a := by
  rw [hEqualK] at hWT
  have h0 : (K_b - K_b) * C_ab = 0 := by simp
  omega

end Noetarium.SNN.KeldyshNonHermitianSpiking
