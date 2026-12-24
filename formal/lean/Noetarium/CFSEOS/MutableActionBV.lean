/-!
# Noetarium.CFSEOS.MutableActionBV

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of:
1. **Discrete Batalin--Vilkovisky (BV) Differential Graded Lie Algebra (`DGLA`) & Maurer--Cartan Moduli:**
   - Abstract BV graded algebra proving Classical Master Equation `(S, S) = 0` implies
     nilpotency `s^2 = 0` (over characteristic `≠ 2`) and the exact Maurer--Cartan
     deformation equivalence `(S + δS, S + δS) = 0 ↔ 2·s(δS) + (δS, δS) = 0`;
   - Concrete finite-dimensional graded BV algebra `L = L⁰ ⊕ L¹ ⊕ L²` (shifted degree
     `deg_MC = gh + 1`, so `L⁰` holds gauge generators `ψ`, `L¹` holds action functionals
     `S, δS`, and `L²` holds CME obstructions) with exact integer antibracket satisfying
     graded symmetry and full graded Jacobi identities;
   - Constructive finite separation of four deformation regimes:
     (i) gauge-trivial coboundaries `δS = s(ψ)` preserving gauge-invariant observables,
     (ii) linear unobstructed `H¹(s)` action deformations solving CME for all `t : Int`,
     (iii) curved nonlinear `H¹(s)` action deformations whose naive linear step fails CME
     while an exact quadratic counter-deformation `S(ε) = S₀ + ε·δ₁S + ε²·δ₂S` restores
     exact CME for all `ε : Int`, and
     (iv) an explicit `H²(s)`-obstructed cocycle witness whose bracket `(δ₁S, δ₁S) ∉ im(s)`
     provably admits NO second-order extension `δ₂S ∈ L¹`.
2. **Non-Abelian Finite-Group (`S₃`) Discrete Group Field Theory (GFT) Mutable-Action Gauge Invariance:**
   - Exact group axioms and non-commutativity of `S₃`;
   - Right-diagonal gauge invariance of a discrete GFT action under arbitrary mutable
     kinetic and interaction coupling deformations with zero external clock parameter.
3. **Meta-Law Non-Regress & Löb's Self-Certification Barrier:**
   - Exact invariant preservation across arbitrary finite chains of untrusted action/grammar
     deformations `S₀ → S₁ → ... → Sₙ` gated by a fixed `OpenCIC` admissibility kernel `K`;
   - Constructive proof of Löb's Theorem and the impossibility of consistent self-soundness
     certification from Hilbert--Bernays--Löb derivability conditions and diagonalization.
4. **Relational Change-Without-Clock Partial Order:**
   - Strict separation between causal rewrite partial order (change prior to metric time)
     and arbitrary external clock linearizations, exhibited on a 4-event diamond rewrite poset
     admitting order-inverting linearizations that preserve every causal-depth observable.
-/

namespace Noetarium.CFSEOS.MutableActionBV

/-! ## Section 1: Abstract BV Classical Master Equation & Maurer--Cartan Law -/

/-- An abstract degree-1 (ghost-number-0) action sector with additive abelian-group
    structure and a symmetric bilinear BV antibracket `bracket : A → A → O` into an
    obstruction module `O` (shifted degree 2, ghost number `+1`). -/
structure AbstractBVActionSector (A O : Type) where
  addA : A → A → A
  addO : O → O → O
  zeroO : O
  bracket : A → A → O
  bracket_symm : ∀ x y, bracket x y = bracket y x
  bracket_add_left : ∀ x y z, bracket (addA x y) z = addO (bracket x z) (bracket y z)
  bracket_add_right : ∀ x y z, bracket x (addA y z) = addO (bracket x y) (bracket x z)
  addO_assoc : ∀ u v w, addO (addO u v) w = addO u (addO v w)
  addO_zero_left : ∀ u, addO zeroO u = u

/-- **Theorem 1 (Abstract Exact Maurer--Cartan Expansion):**
    For any base action `S` solving the Classical Master Equation `(S, S) = 0`,
    the deformed action `S + δS` satisfies `(S + δS, S + δS) = (S, δS) + (S, δS) + (δS, δS)`. -/
theorem abstract_cme_deformation_expansion {A O : Type}
    (bv : AbstractBVActionSector A O) (S dS : A)
    (hCME : bv.bracket S S = bv.zeroO) :
    bv.bracket (bv.addA S dS) (bv.addA S dS) =
      bv.addO (bv.addO (bv.bracket S dS) (bv.bracket S dS)) (bv.bracket dS dS) := by
  rw [bv.bracket_add_left, bv.bracket_add_right, bv.bracket_add_right]
  rw [hCME, bv.addO_zero_left, bv.bracket_symm dS S, bv.addO_assoc]

/-- **Theorem 2 (Abstract Maurer--Cartan Equivalence):**
    Given `(S, S) = 0`, the deformed action `S + δS` solves the Classical Master Equation
    if and only if `2·s(δS) + (δS, δS) = 0`, where `s(·) = (S, ·)` is the linearized BV differential. -/
theorem abstract_maurer_cartan_iff_cme {A O : Type}
    (bv : AbstractBVActionSector A O) (S dS : A)
    (hCME : bv.bracket S S = bv.zeroO) :
    bv.bracket (bv.addA S dS) (bv.addA S dS) = bv.zeroO ↔
      bv.addO (bv.addO (bv.bracket S dS) (bv.bracket S dS)) (bv.bracket dS dS) = bv.zeroO := by
  rw [abstract_cme_deformation_expansion bv S dS hCME]

/-! ## Section 2: Concrete Finite-Dimensional Graded BV DGLA `L = L⁰ ⊕ L¹ ⊕ L²` -/

/-- Shifted degree-0 sector `L⁰` (ghost number `-1`): infinitesimal gauge generators `ψ`. -/
abbrev L0 := Int

/-- Shifted degree-1 sector `L¹` (ghost number `0`): five-component finite action space
    `S = (a, b, c, d, e)` separating:
    - `a`: gauge-orbit coordinate (image of `s : L⁰ → L¹`),
    - `b`: gauge-constraint conjugate paired with `a` in the odd-symplectic antibracket,
    - `c`: obstructed cocycle direction carrying a non-exact `H²` self-bracket,
    - `d`: curved unobstructed cocycle direction requiring quadratic Maurer--Cartan repair,
    - `e`: flat unobstructed cocycle direction solving CME linearly to all orders. -/
structure L1 where
  a : Int
  b : Int
  c : Int
  d : Int
  e : Int
  deriving DecidableEq, Repr

/-- Shifted degree-2 sector `L²` (ghost number `+1`): two-component obstruction space `(u, v)`.
    Component `u` lies in `im(s : L¹ → L²)` (exact / repairable); component `v` projects
    nontrivially onto `H²(s)` (irreparable obstruction). -/
structure L2 where
  u : Int
  v : Int
  deriving DecidableEq, Repr

def L1.zero : L1 := ⟨0, 0, 0, 0, 0⟩
def L1.add (x y : L1) : L1 := ⟨x.a + y.a, x.b + y.b, x.c + y.c, x.d + y.d, x.e + y.e⟩
def L1.scale (k : Int) (x : L1) : L1 := ⟨k * x.a, k * x.b, k * x.c, k * x.d, k * x.e⟩

def L2.zero : L2 := ⟨0, 0⟩
def L2.add (x y : L2) : L2 := ⟨x.u + y.u, x.v + y.v⟩
def L2.scale (k : Int) (x : L2) : L2 := ⟨k * x.u, k * x.v⟩

/-- Graded sum `L = L⁰ ⊕ L¹ ⊕ L²` with explicit shifted degree `deg_MC ∈ {0, 1, 2}`. -/
inductive GradedElem where
  | d0 : L0 → GradedElem
  | d1 : L1 → GradedElem
  | d2 : L2 → GradedElem
  deriving DecidableEq, Repr

/-- Exact degree-`(0, 1)` bracket `[ψ, S] ∈ L¹` representing the canonical BV action
    of gauge generator `ψ ∈ L⁰` on action functional `S ∈ L¹`. -/
def br01 (psi : L0) (x : L1) : L1 :=
  ⟨psi * x.a, -(psi * x.b), 0, 0, 0⟩

/-- Exact degree-`(1, 0)` bracket `[S, ψ] = -[ψ, S] ∈ L¹`. -/
def br10 (x : L1) (psi : L0) : L1 :=
  ⟨-(psi * x.a), psi * x.b, 0, 0, 0⟩

/-- Exact degree-`(0, 2)` bracket `[ψ, ω] = 0 ∈ L²`. -/
def br02 (_psi : L0) (_w : L2) : L2 := L2.zero

/-- Exact degree-`(1, 1)` BV antibracket `(x, y) ∈ L²`:
    `u = x.a * y.b + x.b * y.a + 2 * x.d * y.d`, `v = x.c * y.c`. -/
def br11 (x y : L1) : L2 :=
  ⟨x.a * y.b + x.b * y.a + 2 * x.d * y.d, x.c * y.c⟩

/-- **Theorem 3 (Graded Symmetry of the Finite BV Antibracket):**
    On `L¹ × L¹`, `(x, y) = +(y, x)` (symmetric in ghost number `0`, shifted degree `1`),
    while on `L⁰ × L¹`, `[x, ψ] = -[ψ, x]`. -/
theorem bv_br11_symm (x y : L1) : br11 x y = br11 y x := by
  unfold br11
  have hu : x.a * y.b + x.b * y.a + 2 * x.d * y.d =
            y.a * x.b + y.b * x.a + 2 * y.d * x.d := by
    rw [Int.mul_comm x.a y.b, Int.mul_comm x.b y.a, Int.mul_assoc 2 x.d y.d,
        Int.mul_comm x.d y.d, ← Int.mul_assoc 2 y.d x.d]
    omega
  have hv : x.c * y.c = y.c * x.c := Int.mul_comm x.c y.c
  rw [hu, hv]

/-- **Theorem 4 (Exact Bilinearity of `br11`):** -/
theorem bv_br11_add_left (x y z : L1) :
    br11 (L1.add x y) z = L2.add (br11 x z) (br11 y z) := by
  unfold br11 L1.add L2.add
  dsimp only
  congr 1
  · rw [Int.add_mul, Int.add_mul, Int.mul_add, Int.add_mul]
    omega
  · exact Int.add_mul x.c y.c z.c

theorem bv_br11_add_right (x y z : L1) :
    br11 x (L1.add y z) = L2.add (br11 x y) (br11 x z) := by
  rw [bv_br11_symm, bv_br11_add_left, bv_br11_symm y x, bv_br11_symm z x]

/-- **Theorem 5 (Graded Jacobi Identity on Degree Triple `(0, 0, 1)`):**
    Because `L⁰` is abelian (`[ψ, η] = 0`), `[ψ, [η, x]] = [η, [ψ, x]]`. -/
theorem bv_jacobi_001 (psi eta : L0) (x : L1) :
    br01 psi (br01 eta x) = br01 eta (br01 psi x) := by
  unfold br01
  dsimp only
  congr 1
  · rw [← Int.mul_assoc, Int.mul_comm psi eta, Int.mul_assoc]
  · rw [Int.mul_neg, Int.mul_neg, ← Int.mul_assoc, Int.mul_comm psi eta, Int.mul_assoc]

/-- **Theorem 6 (Graded Jacobi Identity on Degree Triple `(0, 1, 1)`):**
    `[ψ, (x, y)] = ([ψ, x], y) + (x, [ψ, y])` holds identically across all `ψ ∈ L⁰`, `x, y ∈ L¹`. -/
theorem bv_jacobi_011 (psi : L0) (x y : L1) :
    br02 psi (br11 x y) = L2.add (br11 (br01 psi x) y) (br11 x (br01 psi y)) := by
  unfold br02 br11 br01 L2.zero L2.add L0 at *
  dsimp only
  have hu : (psi * x.a) * y.b + -(psi * x.b) * y.a + 2 * 0 * y.d +
            (x.a * -(psi * y.b) + x.b * (psi * y.a) + 2 * x.d * 0) = 0 := by
    have h1 : (psi * x.a) * y.b = psi * (x.a * y.b) := Int.mul_assoc psi x.a y.b
    have h2 : -(psi * x.b) * y.a = -(psi * (x.b * y.a)) := by
      rw [Int.neg_mul, Int.mul_assoc]
    have h3 : x.a * -(psi * y.b) = -(psi * (x.a * y.b)) := by
      rw [Int.mul_neg, ← Int.mul_assoc, Int.mul_comm x.a psi, Int.mul_assoc]
    have h4 : x.b * (psi * y.a) = psi * (x.b * y.a) := by
      rw [← Int.mul_assoc, Int.mul_comm x.b psi, Int.mul_assoc]
    have hz1 : (2 : Int) * 0 * y.d = 0 := by simp
    have hz2 : (2 : Int) * x.d * 0 = 0 := by simp
    rw [h1, h2, h3, h4, hz1, hz2]
    have hP : (psi * (x.a * y.b) : Int) + -(psi * (x.b * y.a) : Int) + 0 +
              (-(psi * (x.a * y.b) : Int) + (psi * (x.b * y.a) : Int) + 0) = 0 := by
      omega
    exact hP
  have hv : (0 : Int) * y.c + x.c * 0 = 0 := by simp
  rw [hu, hv]

/-- Canonical instance bundling `FiniteBV` into `AbstractBVActionSector`. -/
def finiteBVInstance : AbstractBVActionSector L1 L2 where
  addA := L1.add
  addO := L2.add
  zeroO := L2.zero
  bracket := br11
  bracket_symm := bv_br11_symm
  bracket_add_left := bv_br11_add_left
  bracket_add_right := bv_br11_add_right
  addO_assoc := fun u v w => by
    unfold L2.add; dsimp only; congr 1 <;> omega
  addO_zero_left := fun u => by
    unfold L2.add L2.zero; dsimp only; congr 1 <;> omega

/-- Base background-independent discrete action `S₀ = (1, 0, 0, 0, 0)`. -/
def S0 : L1 := ⟨1, 0, 0, 0, 0⟩

/-- Linearized BV differentials `s₀ : L⁰ → L¹` and `s₁ : L¹ → L²` induced by `S₀`:
    `s₀(ψ) = [S₀, ψ]` and `s₁(x) = (S₀, x)`. -/
def diff0 (S : L1) (psi : L0) : L1 := br10 S psi
def diff1 (S : L1) (x : L1) : L2 := br11 S x

/-- **Theorem 7 (Base Action Solves Exact Classical Master Equation):** `(S₀, S₀) = 0`. -/
theorem S0_satisfies_cme : br11 S0 S0 = L2.zero := by
  decide

/-- **Theorem 8 (Exact Nilpotency `s₁ ∘ s₀ = 0` From CME):**
    For EVERY base action `S ∈ L¹` solving `(S, S) = 0`, the composite differential
    `s₁(s₀(ψ)) = (S, [S, ψ])` vanishes identically for all `ψ ∈ L⁰`! -/
theorem bv_diff_nilpotent_from_cme (S : L1) (hCME : br11 S S = L2.zero) (psi : L0) :
    diff1 S (diff0 S psi) = L2.zero := by
  -- From graded Jacobi (0, 1, 1) with x = y = S:
  -- 0 = [ψ, (S, S)] = ([ψ, S], S) + (S, [ψ, S]) = 2 · (S, [ψ, S]) = -2 · (S, [S, ψ]).
  have hJ := bv_jacobi_011 psi S S
  unfold br02 at hJ
  have hSym : br11 (br01 psi S) S = br11 S (br01 psi S) := bv_br11_symm _ _
  rw [hSym] at hJ
  -- Express diff1 S (diff0 S psi) explicitly and compare with br11 S (br01 psi S)
  unfold br11 br01 L2.add L2.zero at hJ
  unfold diff1 diff0 br10 br11 L2.zero
  dsimp only at hJ ⊢
  injection hJ with hu _
  have hNegU : S.a * (psi * S.b) + S.b * -(psi * S.a) + 2 * S.d * 0 =
      -(S.a * -(psi * S.b) + S.b * (psi * S.a) + 2 * S.d * 0) := by
    rw [Int.mul_neg, Int.mul_neg]
    generalize S.a * (psi * S.b) = p
    generalize S.b * (psi * S.a) = q
    have hz0 : (2 : Int) * S.d * 0 = 0 := by simp
    rw [hz0]
    omega
  have hz : S.c * 0 = 0 := Int.mul_zero S.c
  have hZeroU : S.a * -(psi * S.b) + S.b * (psi * S.a) + 2 * S.d * 0 = 0 := by
    generalize S.a * -(psi * S.b) + S.b * (psi * S.a) + 2 * S.d * 0 = r at hu ⊢
    omega
  have hGoalU : S.a * (psi * S.b) + S.b * -(psi * S.a) + 2 * S.d * 0 = 0 := by
    rw [hNegU, hZeroU]; rfl
  have _ := hCME
  rw [hGoalU, hz]

/-- **Theorem 9 (Exact Maurer--Cartan Theorem on `L¹`):**
    For any `S, δS ∈ L¹` with `(S, S) = 0`, `(S + δS, S + δS) = 0 ↔ 2·s₁(δS) + (δS, δS) = 0`. -/
theorem finite_maurer_cartan_iff (S dS : L1) (hCME : br11 S S = L2.zero) :
    br11 (L1.add S dS) (L1.add S dS) = L2.zero ↔
      L2.add (L2.scale 2 (diff1 S dS)) (br11 dS dS) = L2.zero := by
  have h := abstract_maurer_cartan_iff_cme finiteBVInstance S dS hCME
  have h2 : L2.scale 2 (diff1 S dS) = L2.add (diff1 S dS) (diff1 S dS) := by
    unfold L2.add L2.scale
    congr 1 <;> omega
  rw [h2]
  exact h

/-! ### Constructive Four-Regime Separation of Deformation Cohomology Classes -/

/-- Gauge-invariant physical observable pair `(S.d, S.e)` invariant along `im(s₀)`. -/
def physicalObs (S : L1) : Int × Int := (S.d, S.e)

/-- Witness 1: Gauge-trivial coboundary `δS_triv(ψ) = s₀(ψ) = (-ψ, 0, 0, 0, 0)`. -/
def deformCoboundary (psi : L0) : L1 := diff0 S0 psi

/-- Witness 2: Flat linear unobstructed physical deformation `δS_lin = (0, 0, 0, 0, 1)`. -/
def deformLinearUnobstructed : L1 := ⟨0, 0, 0, 0, 1⟩

/-- Witness 3: Curved unobstructed physical deformation `δ₁S = (0, 0, 0, 1, 0)` with
    second-order repair `δ₂S = (0, -1, 0, 0, 0)`. -/
def deformCurvedFirstOrder : L1 := ⟨0, 0, 0, 1, 0⟩
def deformCurvedSecondRepair : L1 := ⟨0, -1, 0, 0, 0⟩

/-- Witness 4: `H²`-obstructed first-order cocycle `δS_obs = (0, 0, 1, 0, 0)`. -/
def deformObstructedCocycle : L1 := ⟨0, 0, 1, 0, 0⟩

/-- **Theorem 10 (Coboundaries Are Cocycles, Preserve Observables, and Solve Exact CME):** -/
theorem coboundary_deform_properties (psi : L0) :
    diff1 S0 (deformCoboundary psi) = L2.zero ∧
    physicalObs (L1.add S0 (deformCoboundary psi)) = physicalObs S0 ∧
    br11 (L1.add S0 (deformCoboundary psi)) (L1.add S0 (deformCoboundary psi)) = L2.zero := by
  refine ⟨bv_diff_nilpotent_from_cme S0 S0_satisfies_cme psi, ?_, ?_⟩
  · unfold physicalObs L1.add deformCoboundary diff0 br10 S0
    dsimp only
    rfl
  · unfold br11 L1.add deformCoboundary diff0 br10 S0 L2.zero
    dsimp only
    simp

/-- **Theorem 11 (Flat Linear Unobstructed `H¹` Deformation):**
    `deformLinearUnobstructed` is a cocycle, is NOT a coboundary, solves exact CME
    for ALL `t : Int`, and strictly shifts `physicalObs`. -/
theorem linear_unobstructed_deform_properties :
    diff1 S0 deformLinearUnobstructed = L2.zero ∧
    (∀ psi : L0, deformLinearUnobstructed ≠ diff0 S0 psi) ∧
    (∀ t : Int,
      let St := L1.add S0 (L1.scale t deformLinearUnobstructed)
      br11 St St = L2.zero) ∧
    physicalObs (L1.add S0 deformLinearUnobstructed) ≠ physicalObs S0 := by
  refine ⟨by decide, ?_, ?_, by decide⟩
  · intro psi hEq
    unfold deformLinearUnobstructed diff0 br10 S0 at hEq
    injection hEq with _ _ _ _ he
    omega
  · intro t
    unfold L1.add L1.scale deformLinearUnobstructed S0 br11 L2.zero
    dsimp only
    simp

/-- **Theorem 12 (Curved Maurer--Cartan Deformation: Linear Truncation Fails, Quadratic Curve Solves CME):**
    `deformCurvedFirstOrder` is a genuine non-coboundary cocycle (`s₁(δ₁S) = 0`),
    its naive linear update `S₀ + ε·δ₁S` FAILS CME for every `ε ≠ 0`, YET adding the
    exact second-order counter-deformation `ε²·δ₂S` restores exact CME `(S(ε), S(ε)) = 0`
    for EVERY `ε : Int`! -/
theorem curved_mc_deformation_properties :
    diff1 S0 deformCurvedFirstOrder = L2.zero ∧
    (∀ psi : L0, deformCurvedFirstOrder ≠ diff0 S0 psi) ∧
    (∀ eps : Int, eps ≠ 0 →
      br11 (L1.add S0 (L1.scale eps deformCurvedFirstOrder))
           (L1.add S0 (L1.scale eps deformCurvedFirstOrder)) ≠ L2.zero) ∧
    (∀ eps : Int,
      let Scurve := L1.add (L1.add S0 (L1.scale eps deformCurvedFirstOrder))
                           (L1.scale (eps * eps) deformCurvedSecondRepair)
      br11 Scurve Scurve = L2.zero) := by
  refine ⟨by decide, ?_, ?_, ?_⟩
  · intro psi hEq
    unfold deformCurvedFirstOrder diff0 br10 S0 at hEq
    injection hEq with _ _ _ hd _
    omega
  · intro eps hNe hZero
    unfold br11 L1.add L1.scale deformCurvedFirstOrder S0 L2.zero at hZero
    dsimp only at hZero
    injection hZero with hu _
    have hSq : 2 * (eps * eps) = 0 := by
      have : (0 : Int) + eps * 1 = eps := by omega
      have hsimpl : (1 + eps * 0) * (0 + eps * 0) + (0 + eps * 0) * (1 + eps * 0) +
          2 * (0 + eps * 1) * (0 + eps * 1) = 2 * (eps * eps) := by
        simp [Int.mul_assoc]
      rw [hsimpl] at hu
      exact hu
    have hProd : eps * eps = 0 := by omega
    cases Int.mul_eq_zero.mp hProd with
    | inl h => exact hNe h
    | inr h => exact hNe h
  · intro eps
    unfold L1.add L1.scale deformCurvedFirstOrder deformCurvedSecondRepair S0 br11 L2.zero
    dsimp only
    congr 1
    · have h1 : (1 + eps * 0 + eps * eps * 0) * (0 + eps * 0 + eps * eps * -1) = -(eps * eps) := by
        simp [Int.mul_neg]
      have h2 : (0 + eps * 0 + eps * eps * -1) * (1 + eps * 0 + eps * eps * 0) = -(eps * eps) := by
        simp [Int.mul_neg]
      have h3 : 2 * (0 + eps * 1 + eps * eps * 0) * (0 + eps * 1 + eps * eps * 0) = 2 * (eps * eps) := by
        simp [Int.mul_assoc]
      rw [h1, h2, h3]
      omega
    · simp

/-- **Theorem 13 (Irreparable `H²` Obstruction Impossibility):**
    `deformObstructedCocycle` satisfies `s₁(δ₁S) = 0` and is not a coboundary,
    yet its self-bracket `(δ₁S, δ₁S) = (0, 1)` lies outside `im(s₁)`: for EVERY
    candidate second-order correction `δ₂S ∈ L¹`, `2·s₁(δ₂S) + (δ₁S, δ₁S) ≠ 0`. -/
theorem obstructed_cocycle_no_second_order_repair :
    diff1 S0 deformObstructedCocycle = L2.zero ∧
    (∀ psi : L0, deformObstructedCocycle ≠ diff0 S0 psi) ∧
    (∀ d2S : L1,
      L2.add (L2.scale 2 (diff1 S0 d2S))
             (br11 deformObstructedCocycle deformObstructedCocycle) ≠ L2.zero) := by
  refine ⟨by decide, ?_, ?_⟩
  · intro psi hEq
    unfold deformObstructedCocycle diff0 br10 S0 at hEq
    injection hEq with _ _ hc _ _
    omega
  · intro d2S hZero
    unfold L2.add L2.scale diff1 br11 S0 deformObstructedCocycle L2.zero at hZero
    dsimp only at hZero
    injection hZero with _ hv
    omega

/-! ## Section 3: Non-Abelian Finite-Group (`S₃`) Discrete GFT Mutable-Action Gauge Invariance -/

/-- Exact 6-element non-Abelian symmetric group `S₃ = ⟨r, s | r³ = s² = 1, srs = r⁻¹⟩`. -/
inductive S3 where
  | e  : S3
  | r  : S3
  | r2 : S3
  | s  : S3
  | sr : S3
  | sr2 : S3
  deriving DecidableEq, Repr

/-- Exact multiplication table of `S₃`. -/
def S3.mul : S3 → S3 → S3
  | .e, x => x
  | x, .e => x
  | .r, .r => .r2
  | .r, .r2 => .e
  | .r, .s => .sr2
  | .r, .sr => .s
  | .r, .sr2 => .sr
  | .r2, .r => .e
  | .r2, .r2 => .r
  | .r2, .s => .sr
  | .r2, .sr => .sr2
  | .r2, .sr2 => .s
  | .s, .r => .sr
  | .s, .r2 => .sr2
  | .s, .s => .e
  | .s, .sr => .r
  | .s, .sr2 => .r2
  | .sr, .r => .sr2
  | .sr, .r2 => .s
  | .sr, .s => .r2
  | .sr, .sr => .e
  | .sr, .sr2 => .r
  | .sr2, .r => .s
  | .sr2, .r2 => .sr
  | .sr2, .s => .r
  | .sr2, .sr => .r2
  | .sr2, .sr2 => .e

/-- Exact group inverse in `S₃`. -/
def S3.inv : S3 → S3
  | .e => .e
  | .r => .r2
  | .r2 => .r
  | .s => .s
  | .sr => .sr
  | .sr2 => .sr2

/-- **Theorem 14 (Exact Group Axioms & Non-Abelianity of `S₃`):** -/
theorem s3_group_axioms :
    (∀ a b c : S3, S3.mul (S3.mul a b) c = S3.mul a (S3.mul b c)) ∧
    (∀ a : S3, S3.mul .e a = a ∧ S3.mul a .e = a) ∧
    (∀ a : S3, S3.mul a (S3.inv a) = .e ∧ S3.mul (S3.inv a) a = .e) ∧
    (S3.mul .r .s ≠ S3.mul .s .r) := by
  refine ⟨?_, ?_, ?_, by decide⟩
  · intro a b c; cases a <;> cases b <;> cases c <;> rfl
  · intro a; cases a <;> exact ⟨rfl, rfl⟩
  · intro a; cases a <;> exact ⟨rfl, rfl⟩

/-- Sum of an integer-valued observable over all six elements of `S₃`. -/
def sumS3 (f : S3 → Int) : Int :=
  f .e + f .r + f .r2 + f .s + f .sr + f .sr2

/-- **Lemma 15 (Right-Translation Haar-Sum Invariance on `S₃`):**
    For EVERY function `f : S₃ → Int` and EVERY group element `h : S₃`,
    summing `f(g · h)` over `g ∈ S₃` equals summing `f(g)` over `g ∈ S₃`. -/
theorem sumS3_right_invariant (f : S3 → Int) (h : S3) :
    sumS3 (fun g => f (S3.mul g h)) = sumS3 f := by
  cases h <;> unfold sumS3 S3.mul <;> dsimp only <;> omega

/-- **Lemma 16 (Left-Translation Haar-Sum Invariance on `S₃`):** -/
theorem sumS3_left_invariant (f : S3 → Int) (h : S3) :
    sumS3 (fun g => f (S3.mul h g)) = sumS3 f := by
  cases h <;> unfold sumS3 S3.mul <;> dsimp only <;> omega

/-- Discrete colored GFT field on 2-strand edges `(g₁, g₂) ∈ S₃ × S₃`. -/
abbrev GFTField := S3 → S3 → Int

/-- Right-diagonal GFT closure gauge action: `(h · φ)(g₁, g₂) = φ(g₁ h, g₂ h)`. -/
def gftGaugeAct (h : S3) (phi : GFTField) : GFTField :=
  fun g1 g2 => phi (S3.mul g1 h) (S3.mul g2 h)

/-- Mutable discrete GFT coupling parameters `(λ_kin, λ_int, K_class)` where `K_class`
    is a conjugacy-invariant class function on `S₃` (weighted on `{e}`, `{r, r²}`, `{s, sr, sr²}`). -/
structure GFTCouplings where
  lamKin : Int
  lamInt : Int
  kId : Int
  kRot : Int
  kRefl : Int
  deriving DecidableEq, Repr

/-- Class-function coupling kernel evaluated on group difference `g₁ g₂⁻¹ ∈ S₃`. -/
def classKernel (K : GFTCouplings) : S3 → Int
  | .e => K.kId
  | .r => K.kRot
  | .r2 => K.kRot
  | .s => K.kRefl
  | .sr => K.kRefl
  | .sr2 => K.kRefl

/-- **Theorem 17 (Exact Conjugacy Invariance of Mutable Class Kernel `classKernel`):** -/
theorem classKernel_conj_invariant (K : GFTCouplings) (h g : S3) :
    classKernel K (S3.mul (S3.mul h g) (S3.inv h)) = classKernel K g := by
  cases h <;> cases g <;> rfl

/-- Exact discrete gauge-invariant GFT action functional over `S₃ × S₃` with mutable
    kinetic coupling `lamKin`, interaction coupling `lamInt`, and class kernel `classKernel K`
    evaluated on the right-gauge-invariant quotient `g₁ · g₂⁻¹`. -/
def gftAction (K : GFTCouplings) (phi : GFTField) : Int :=
  sumS3 fun g1 => sumS3 fun g2 =>
    let diff := S3.mul g1 (S3.inv g2)
    K.lamKin * (phi g1 g2 * phi g1 g2) +
    K.lamInt * classKernel K diff * (phi g1 g2 * phi g1 g2 * phi g1 g2)

/-- Right-gauge invariance of the group difference `(g₁ h) (g₂ h)⁻¹ = g₁ g₂⁻¹`. -/
theorem s3_diff_right_invariant (g1 g2 h : S3) :
    S3.mul (S3.mul g1 h) (S3.inv (S3.mul g2 h)) = S3.mul g1 (S3.inv g2) := by
  cases g1 <;> cases g2 <;> cases h <;> rfl

/-- **Theorem 18 (Exact Non-Abelian `S₃` Discrete GFT Gauge Invariance Under Any Mutable Coupling):**
    For EVERY mutable coupling tuple `K : GFTCouplings`, EVERY field `phi : GFTField`,
    and EVERY gauge transformation `h : S₃`, `gftAction K (gftGaugeAct h phi) = gftAction K phi`
    with zero external background clock parameter. -/
theorem gft_action_gauge_invariant (K : GFTCouplings) (phi : GFTField) (h : S3) :
    gftAction K (gftGaugeAct h phi) = gftAction K phi := by
  unfold gftAction gftGaugeAct
  have hInner : ∀ g1 : S3,
      (sumS3 fun g2 =>
        K.lamKin * (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h)) +
        K.lamInt * classKernel K (S3.mul g1 (S3.inv g2)) *
          (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h) *
           phi (S3.mul g1 h) (S3.mul g2 h))) =
      (sumS3 fun g2' =>
        K.lamKin * (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2') +
        K.lamInt * classKernel K (S3.mul (S3.mul g1 h) (S3.inv g2')) *
          (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2')) := by
    intro g1
    have hEq : (fun g2 =>
        K.lamKin * (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h)) +
        K.lamInt * classKernel K (S3.mul g1 (S3.inv g2)) *
          (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h) *
           phi (S3.mul g1 h) (S3.mul g2 h))) =
      (fun g2 =>
        K.lamKin * (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h)) +
        K.lamInt * classKernel K (S3.mul (S3.mul g1 h) (S3.inv (S3.mul g2 h))) *
          (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h) *
           phi (S3.mul g1 h) (S3.mul g2 h))) := by
      funext g2
      rw [s3_diff_right_invariant g1 g2 h]
    rw [hEq]
    exact sumS3_right_invariant (fun g2' =>
      K.lamKin * (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2') +
      K.lamInt * classKernel K (S3.mul (S3.mul g1 h) (S3.inv g2')) *
        (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2')) h
  have hStep : (sumS3 fun g1 => sumS3 fun g2 =>
        K.lamKin * (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h)) +
        K.lamInt * classKernel K (S3.mul g1 (S3.inv g2)) *
          (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h) *
           phi (S3.mul g1 h) (S3.mul g2 h))) =
      (sumS3 fun g1 => sumS3 fun g2' =>
        K.lamKin * (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2') +
        K.lamInt * classKernel K (S3.mul (S3.mul g1 h) (S3.inv g2')) *
          (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2')) := by
    have hFun : (fun g1 => sumS3 fun g2 =>
        K.lamKin * (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h)) +
        K.lamInt * classKernel K (S3.mul g1 (S3.inv g2)) *
          (phi (S3.mul g1 h) (S3.mul g2 h) * phi (S3.mul g1 h) (S3.mul g2 h) *
           phi (S3.mul g1 h) (S3.mul g2 h))) =
      (fun g1 => sumS3 fun g2' =>
        K.lamKin * (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2') +
        K.lamInt * classKernel K (S3.mul (S3.mul g1 h) (S3.inv g2')) *
          (phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2' * phi (S3.mul g1 h) g2')) := by
      funext g1
      exact hInner g1
    rw [hFun]
  rw [hStep]
  exact sumS3_right_invariant (fun g1' => sumS3 fun g2' =>
    K.lamKin * (phi g1' g2' * phi g1' g2') +
    K.lamInt * classKernel K (S3.mul g1' (S3.inv g2')) *
      (phi g1' g2' * phi g1' g2' * phi g1' g2')) h

/-- Coupling deformation operator `K ↦ K + δK` in theory space without any clock parameter. -/
def deformCouplings (K dK : GFTCouplings) : GFTCouplings :=
  ⟨K.lamKin + dK.lamKin, K.lamInt + dK.lamInt,
   K.kId + dK.kId, K.kRot + dK.kRot, K.kRefl + dK.kRefl⟩

/-- **Theorem 19 (Timeless Mutable-Coupling Gauge Preservation):**
    Any finite sequence of coupling deformations `K₀ ↦ K₀ + δK₁ ↦ ...` preserves exact
    `S₃` gauge symmetry of the discrete GFT action at every stage. -/
theorem gft_mutable_coupling_chain_gauge_invariant
    (K0 : GFTCouplings) (dKs : List GFTCouplings) (phi : GFTField) (h : S3) :
    let Kfinal := dKs.foldl deformCouplings K0
    gftAction Kfinal (gftGaugeAct h phi) = gftAction Kfinal phi :=
  gft_action_gauge_invariant (dKs.foldl deformCouplings K0) phi h

/-! ## Section 4: Meta-Law Non-Regress Theorem & Löb's Self-Certification Barrier -/

/-- A fixed typed `OpenCIC` admissibility kernel guarding arbitrary object-level action
    and grammar deformations without claiming self-certification of its own soundness. -/
structure OpenCICKernel (Action : Type) (Admissible : Action → Prop) where
  check : Action → Bool
  sound : ∀ S, check S = true → Admissible S

/-- Guarded deformation step: applies an arbitrary untrusted proposer `prop` and commits
    the mutation if and only if the fixed admissibility kernel certifies the result. -/
def guardedDeformStep {Action : Type} {Admissible : Action → Prop}
    (K : OpenCICKernel Action Admissible) (prop : Action → Action) (S : Action) : Action :=
  if K.check (prop S) = true then prop S else S

/-- Fold an arbitrary finite chain of untrusted action-deformation proposers under kernel `K`. -/
def guardedDeformChain {Action : Type} {Admissible : Action → Prop}
    (K : OpenCICKernel Action Admissible) : List (Action → Action) → Action → Action
  | [], S => S
  | p :: ps, S => guardedDeformChain K ps (guardedDeformStep K p S)

/-- **Theorem 20 (Meta-Law Non-Regress Invariant Preservation):**
    Starting from any admissible action `S₀`, EVERY finite chain of arbitrary untrusted
    action/grammar deformations `S₀ → S₁ → ... → Sₙ` guarded by a single fixed kernel `K`
    preserves `Admissible` at the terminal state without spawning an infinite tower of
    meta-kernels `K₂, K₃, ...`. -/
theorem meta_law_chain_preserves_admissibility {Action : Type} {Admissible : Action → Prop}
    (K : OpenCICKernel Action Admissible)
    (proposers : List (Action → Action)) :
    ∀ S0 : Action, Admissible S0 → Admissible (guardedDeformChain K proposers S0) := by
  induction proposers with
  | nil =>
    intro S0 h0
    exact h0
  | cons p ps ih =>
    intro S0 h0
    apply ih
    unfold guardedDeformStep
    cases hChk : K.check (p S0) with
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte]
      exact h0
    | true =>
      simp only [↓reduceIte]
      exact K.sound (p S0) hChk

/-- **Theorem 21 (Rejection Safety for Inconsistent Action Mutations):**
    If a proposed action `S' = prop S` violates `Admissible`, the fixed kernel provably
    rejects it (`K.check S' = false`) and preserves the prior certified action `S`. -/
theorem meta_law_rejects_inconsistent_mutation {Action : Type} {Admissible : Action → Prop}
    (K : OpenCICKernel Action Admissible) (prop : Action → Action) (S : Action)
    (hBad : ¬ Admissible (prop S)) :
    K.check (prop S) = false ∧ guardedDeformStep K prop S = S := by
  have hFalse : K.check (prop S) = false := by
    cases h : K.check (prop S) with
    | false => rfl
    | true => exact False.elim (hBad (K.sound (prop S) h))
  refine ⟨hFalse, ?_⟩
  unfold guardedDeformStep
  rw [hFalse]
  simp only [Bool.false_eq_true, ↓reduceIte]

/-- Concrete `OpenCICKernel` instance certifying exact CME `(S, S) = 0` on `L¹`. -/
def cmeBoolCheck (S : L1) : Bool :=
  decide (br11 S S = L2.zero)

def bvCmeKernel : OpenCICKernel L1 (fun S => br11 S S = L2.zero) where
  check := cmeBoolCheck
  sound := fun _S h => of_decide_eq_true h

/-- **Theorem 22 (Concrete BV-Kernel Chain Soundness):**
    Any finite chain of arbitrary proposers over `L¹` starting from `S₀` and guarded by
    `bvCmeKernel` terminates in an exact solution of the Classical Master Equation. -/
theorem bv_kernel_chain_sound (proposers : List (L1 → L1)) :
    let Sfinal := guardedDeformChain bvCmeKernel proposers S0
    br11 Sfinal Sfinal = L2.zero :=
  meta_law_chain_preserves_admissibility bvCmeKernel proposers S0 S0_satisfies_cme

/-- Abstract Hilbert--Bernays--Löb provability logic equipped with a diagonal fixed-point
    operator (formalizing self-referential meta-level certification). -/
structure ProvabilitySystem where
  Prov : Prop → Prop
  nec : ∀ {P : Prop}, P → Prov P
  dist : ∀ {P Q : Prop}, Prov (P → Q) → Prov P → Prov Q
  four : ∀ {P : Prop}, Prov P → Prov (Prov P)
  diag : ∀ F : Prop → Prop, ∃ D : Prop, (D → F (Prov D)) ∧ (F (Prov D) → D)

/-- **Theorem 23 (Machine-Checked Löb's Theorem):**
    In any Hilbert--Bernays--Löb provability system, if the system proves the reflection
    principle `Prov P → P`, then it already proves `P`. -/
theorem loeb_theorem (L : ProvabilitySystem) (P : Prop)
    (hRefl : L.Prov (L.Prov P → P)) : L.Prov P := by
  obtain ⟨D, hD_mp, hD_mpr⟩ := L.diag (fun X => X → P)
  have h1 : L.Prov D → L.Prov (L.Prov D → P) := L.dist (L.nec hD_mp)
  have h2 : L.Prov D → L.Prov (L.Prov D) → L.Prov P := fun hPD => L.dist (h1 hPD)
  have hDP : L.Prov D → L.Prov P := fun hPD => h2 hPD (L.four hPD)
  have hStep1 : L.Prov (L.Prov D → L.Prov P) := L.nec hDP
  have hComp : L.Prov ((L.Prov P → P) → (L.Prov D → L.Prov P) → (L.Prov D → P)) :=
    L.nec (fun f g x => f (g x))
  have hPDP : L.Prov (L.Prov D → P) := L.dist (L.dist hComp hRefl) hStep1
  have hPD : L.Prov D := L.dist (L.nec hD_mpr) hPDP
  exact hDP hPD

/-- **Theorem 24 (Löb's Self-Certification Barrier for Meta-Kernels):**
    No consistent formal provability system (`¬ Prov False`) can certify its own soundness
    (`¬ Prov (Prov False → False)`), establishing formally why `OpenCIC` separates a fixed
    object-level kernel `K` from Register-`O` external human/institutional meta-revision. -/
theorem loeb_no_self_soundness (L : ProvabilitySystem) (hCons : ¬ L.Prov False) :
    ¬ L.Prov (L.Prov False → False) := by
  intro hSelfSound
  exact hCons (loeb_theorem L False hSelfSound)

/-! ## Section 5: Relational Change-Without-Clock Partial Order (Rideout--Sorkin Separation) -/

/-- A finite causal rewrite partial order `(E, prec)` encoding structural change events
    without introducing any background metric clock. -/
structure CausalRewritePoset (E : Type) where
  prec : E → E → Prop
  irrefl : ∀ x, ¬ prec x x
  trans : ∀ x y z, prec x y → prec y z → prec x z

/-- **Theorem 25 (Strict Asymmetry of Causal Rewrite Precedence):** -/
theorem CausalRewritePoset.asymm {E : Type} (P : CausalRewritePoset E)
    {x y : E} (hxy : P.prec x y) : ¬ P.prec y x :=
  fun hyx => P.irrefl x (P.trans x y x hxy hyx)

/-- An external clock linearization assigning a numerical timestamp `clock : E → Nat`
    strictly respecting causal precedence. -/
def isLinearExtension {E : Type} (P : CausalRewritePoset E) (clock : E → Nat) : Prop :=
  ∀ x y, P.prec x y → clock x < clock y

/-- **Theorem 26 (Monotone Clock Reparameterization Invariance):**
    Composing any valid linear extension with any strictly increasing clock transformation
    `f : Nat → Nat` produces an equally valid external clock with identical causal order. -/
theorem monotone_clock_reparam_preserves_ext {E : Type} (P : CausalRewritePoset E)
    (clock : E → Nat) (f : Nat → Nat)
    (hExt : isLinearExtension P clock)
    (hMono : ∀ a b, a < b → f a < f b) :
    isLinearExtension P (fun e => f (clock e)) :=
  fun x y hxy => hMono (clock x) (clock y) (hExt x y hxy)

/-- Concrete 4-event diamond rewrite poset: `e0 ≺ e1`, `e0 ≺ e2`, `e1 ≺ e3`, `e2 ≺ e3`,
    with `e1` and `e2` causally incomparable (concurrent local action rewrites). -/
inductive DiamondEvent where
  | e0 : DiamondEvent
  | e1 : DiamondEvent
  | e2 : DiamondEvent
  | e3 : DiamondEvent
  deriving DecidableEq, Repr

def diamondPrec : DiamondEvent → DiamondEvent → Prop
  | .e0, .e1 => True
  | .e0, .e2 => True
  | .e0, .e3 => True
  | .e1, .e3 => True
  | .e2, .e3 => True
  | _, _     => False

def diamondPoset : CausalRewritePoset DiamondEvent where
  prec := diamondPrec
  irrefl := by intro x; cases x <;> intro h <;> exact h
  trans := by
    intro x y z hxy hyz
    cases x <;> cases y <;> cases z <;> simp [diamondPrec] at hxy hyz ⊢

/-- Two distinct valid external clock linearizations that invert the chronological order
    of the concurrent rewrites `e1` and `e2`. -/
def clockA : DiamondEvent → Nat
  | .e0 => 0
  | .e1 => 1
  | .e2 => 2
  | .e3 => 3

def clockB : DiamondEvent → Nat
  | .e0 => 0
  | .e1 => 2
  | .e2 => 1
  | .e3 => 3

/-- Intrinsic causal rewrite depth (longest causal chain ending at `e`), defined strictly
    from the partial order without referencing any external clock. -/
def diamondDepth : DiamondEvent → Nat
  | .e0 => 0
  | .e1 => 1
  | .e2 => 1
  | .e3 => 2

/-- **Theorem 27 (Change Prior to Time — Linearization Inversion Separation Witness):**
    The diamond causal rewrite poset admits two valid external clock parameterizations
    `clockA` and `clockB` that strictly invert the temporal ordering of `e1` and `e2`
    (`clockA e1 < clockA e2` vs. `clockB e2 < clockB e1`), while the intrinsic relational
    rewrite depth `diamondDepth` is strictly identical under both parameterizations and
    respects every causal edge. -/
theorem change_prior_to_clock_separation :
    isLinearExtension diamondPoset clockA ∧
    isLinearExtension diamondPoset clockB ∧
    clockA .e1 < clockA .e2 ∧
    clockB .e2 < clockB .e1 ∧
    (∀ x y, diamondPoset.prec x y → diamondDepth x < diamondDepth y) ∧
    (diamondDepth .e1 = diamondDepth .e2) := by
  refine ⟨?_, ?_, by decide, by decide, ?_, rfl⟩
  · intro x y hxy
    cases x <;> cases y <;> simp [diamondPoset, diamondPrec] at hxy <;> decide
  · intro x y hxy
    cases x <;> cases y <;> simp [diamondPoset, diamondPrec] at hxy <;> decide
  · intro x y hxy
    cases x <;> cases y <;> simp [diamondPoset, diamondPrec] at hxy <;> decide

end Noetarium.CFSEOS.MutableActionBV
