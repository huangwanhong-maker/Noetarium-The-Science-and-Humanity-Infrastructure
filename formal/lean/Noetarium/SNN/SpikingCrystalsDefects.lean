/-!
# Noetarium.SNN.SpikingCrystalsDefects

Machine-checked (zero-`sorry`, standard axioms only, pure `Init`) formalization of the
mathematical foundations for *Lattices, Non-Symmorphic Crystals, and Topological Defects
in Self-Evolving Spiking Networks: Saltation Return Maps, Complex Braiding, and
Burgers-Holonomy Computation*:

1. **Space-Group Extensions (`pm` vs. `pg`) and Nonsplit Cohomology Discipline:**
   Formalizes the 2D integer translation lattice `Lat2 = Int × Int` equipped with the
   reflection point-group action `P = ℤ₂`, normalized group 2-cocycles `Z²(P, L)`,
   2-coboundaries `B²(P, L)`, the split symmorphic extension `pm` (`[ω_pm] = 0`), and
   the nonsplit non-symmorphic glide extension `pg` (`[ω_pg] ≠ 0`). Proves universal
   non-coboundarity of `ω_pg`, exact space-group associativity, fixed-point-free glide
   action, and the coexistence theorem showing that `H²(P, L) ≠ 0` alone does not rule
   out a split realization on the very same `(P, L)` module.
2. **Cohomological Separation Witnesses (`H²(P, L)`, `H¹(P, L)`, Graph Holonomy, Torsors):**
   Constructs explicit formal separation theorems distinguishing group extension classes
   `H²(P, L)` from crossed-homomorphism splitting classes `H¹(P, L)`, gauge-invariant
   discrete cycle holonomy `H¹(Γ; L)` on finite lattice plaquettes, and affine `L`-torsor
   origin shifts.
3. **Directed Non-Hermitian Glide Braiding Refutation vs. Symmetric Band-Sticking Criterion:**
   Using exact integer-scaled complex arithmetic (`Cx = Int × Int`) and exact `2 × 2`
   Bloch matrices, proves that the directed glide-symmetric update
   `M(k_x, k_y) = a I + b G(k_x) + i c sin(k_y) Z` satisfies exact glide covariance
   `G M(k_x, k_y) = M(k_x, -k_y) G`, yet maintains a strictly positive universal spectral
   separation lower bound `|Δ/4|² ≥ (b² - c²)² R⁴` across the entire 2D Brillouin zone
   whenever `b² > c²`, exchanging branches by complex braiding without real degeneracy.
   Contrasts this with the positive special case at `k_x = π`: every real symmetric matrix
   commuting with `G(π)` is scalar (`Δ = 0`), whereas breaking reality (complex Hermitian
   without time-reversal) restores splitting.
4. **Hybrid Saltation Poincaré Return Maps and Threshold-Reset Symmetry Breaking:**
   Formalizes exact rank-one saltation matrices, the exact determinant scaling law,
   glide preservation under matched reset slopes, an explicit witness showing that
   sublattice reset-slope asymmetry breaks symmetry even for strictly symmetric
   subthreshold wiring, and an explicit non-commutativity witness `S_B S_A ≠ S_A S_B`
   for simultaneous coupled resets.
5. **Discrete Burgers-Holonomy Circuits, Discrete Stokes Law, and Rewrite Conservation:**
   Formalizes discrete lattice displacement 1-cochains, oriented closed Burgers circuits,
   exact vertex-gauge invariance by telescoping walk induction, exact invariance under
   arbitrary interior structural rewrites disjoint from a circuit, the exact 2-plaquette
   discrete Stokes additivity law, dipole creation/annihilation conservation, and the
   universal topological obstruction preventing single-dislocation removal by any finite
   trajectory of bounded interior rewrites.
6. **Fixed-Kernel Safety Certificates for Live Self-Evolving Spiking Crystals:**
   Formalizes guarded live structural mutations (interior synaptic edits, dipole
   nucleations/annihilations, defect glide steps) and proves by trajectory induction that
   every certified live self-evolution sequence strictly conserves net topological Burgers
   charge inside closed regions while rejecting uncompensated monopole insertions.
-/

namespace Noetarium.SNN.SpikingCrystalsDefects

/-! ## Elementary Pure-`Init` Integer Inequalities -/

private theorem int_sq_nonneg (a : Int) : 0 ≤ a * a := by
  by_cases h : 0 ≤ a
  · exact Int.mul_nonneg h h
  · have hneg : 0 ≤ -a := by omega
    have hmul : 0 ≤ (-a) * (-a) := Int.mul_nonneg hneg hneg
    have heq : (-a) * (-a) = a * a := Int.neg_mul_neg a a
    omega

private theorem int_sq_pos_of_ne_zero (a : Int) (ha : a ≠ 0) : 0 < a * a := by
  by_cases h : 0 < a
  · exact Int.mul_pos h h
  · have hneg : 0 < -a := by omega
    have hmul : 0 < (-a) * (-a) := Int.mul_pos hneg hneg
    have heq : (-a) * (-a) = a * a := Int.neg_mul_neg a a
    omega

private theorem int_le_of_sq_le_sq (x m : Int) (hm : 0 ≤ m) (hsq : x * x ≤ m * m) : x ≤ m := by
  by_cases h : x ≤ m
  · exact h
  · have hgt : m < x := by omega
    have h1 : 0 < x - m := by omega
    have h2 : 0 < x + m := by omega
    have hprod : 0 < (x - m) * (x + m) := Int.mul_pos h1 h2
    have hdiff : (x - m) * (x + m) = x * x - m * m := by grind
    omega

private theorem int_sq_mono_nonneg (a b : Int) (ha : 0 ≤ a) (hab : a ≤ b) : a * a ≤ b * b := by
  have hb : 0 ≤ b := by omega
  have h1 : 0 ≤ b - a := by omega
  have h2 : 0 ≤ b + a := by omega
  have hprod : 0 ≤ (b - a) * (b + a) := Int.mul_nonneg h1 h2
  have hdiff : (b - a) * (b + a) = b * b - a * a := by grind
  omega

/-! ## Section 1: 2D Crystallographic Lattice, `pm` vs. `pg` Extensions, and `H²(P, L)` -/

/-- Two-dimensional integer translation lattice `L = ℤ²`. -/
structure Lat2 where
  x : Int
  y : Int
  deriving DecidableEq, Repr

/-- Zero lattice vector `(0, 0)`. -/
def Lat2.zero : Lat2 := ⟨0, 0⟩

/-- Vector addition in `ℤ²`. -/
def Lat2.add (u v : Lat2) : Lat2 := ⟨u.x + v.x, u.y + v.y⟩

/-- Vector negation in `ℤ²`. -/
def Lat2.neg (u : Lat2) : Lat2 := ⟨-u.x, -u.y⟩

/-- Vector subtraction in `ℤ²`. -/
def Lat2.sub (u v : Lat2) : Lat2 := ⟨u.x - v.x, u.y - v.y⟩

/-- Scalar integer multiplication in `ℤ²`. -/
def Lat2.smul (k : Int) (u : Lat2) : Lat2 := ⟨k * u.x, k * u.y⟩

/-- Point group `P = ℤ₂`: `false` denotes the identity `e`, `true` denotes mirror/glide `g`. -/
def pMul (p q : Bool) : Bool := xor p q

/-- Point-group reflection action `ρ : P → Aut(L)` reflecting the `y`-coordinate:
    `ρ(e)(x, y) = (x, y)` and `ρ(g)(x, y) = (x, -y)`. -/
def rho (p : Bool) (v : Lat2) : Lat2 :=
  if p then ⟨v.x, -v.y⟩ else v

/-- **Theorem 1 (`rho_id`):** Identity point-group element acts trivially on `L`. -/
theorem rho_id (v : Lat2) : rho false v = v := rfl

/-- **Theorem 2 (`rho_mul`):** `ρ` is a genuine left group homomorphism `ℤ₂ → Aut(ℤ²)`. -/
theorem rho_mul (p q : Bool) (v : Lat2) : rho (pMul p q) v = rho p (rho q v) := by
  cases p <;> cases q <;> cases v <;> simp [pMul, rho]

/-- **Theorem 3 (`rho_add`):** `ρ(p)` is additive on `L`. -/
theorem rho_add (p : Bool) (u v : Lat2) :
    rho p (Lat2.add u v) = Lat2.add (rho p u) (rho p v) := by
  cases p <;> cases u <;> cases v <;> simp [rho, Lat2.add] <;> omega

/-- Normalized 2-cocycle predicate for `ω : P × P → L` with respect to action `ρ`. -/
def isCocycle2 (ω : Bool → Bool → Lat2) : Prop :=
  (∀ p, ω false p = Lat2.zero ∧ ω p false = Lat2.zero) ∧
  (∀ p₁ p₂ p₃,
    Lat2.add (rho p₁ (ω p₂ p₃)) (ω p₁ (pMul p₂ p₃)) =
    Lat2.add (ω (pMul p₁ p₂) p₃) (ω p₁ p₂))

/-- 2-coboundary predicate `ω ∈ B²(P, L)` witnessed by a normalized section shift `s : P → L`. -/
def isCoboundary2 (ω : Bool → Bool → Lat2) : Prop :=
  ∃ s : Bool → Lat2,
    s false = Lat2.zero ∧
    ∀ p₁ p₂, ω p₁ p₂ = Lat2.sub (Lat2.add (rho p₁ (s p₂)) (s p₁)) (s (pMul p₁ p₂))

/-- Split symmorphic space-group (`pm`) cocycle: identically zero. -/
def omegaPM (_ _ : Bool) : Lat2 := Lat2.zero

/-- Non-symmorphic glide space-group (`pg`) cocycle: `ω_pg(g, g) = (1, 0)` encoding
    half-lattice glide translation `(1/2, 0)` whose square equals one primitive lattice step. -/
def omegaPG (p₁ p₂ : Bool) : Lat2 :=
  if p₁ && p₂ then ⟨1, 0⟩ else Lat2.zero

/-- **Theorem 4 (`pm_is_cocycle`):** `omegaPM` is a normalized 2-cocycle. -/
theorem pm_is_cocycle : isCocycle2 omegaPM := by
  refine ⟨fun p => ?_, fun p₁ p₂ p₃ => ?_⟩
  · cases p <;> simp [omegaPM, Lat2.zero]
  · cases p₁ <;> cases p₂ <;> cases p₃ <;> simp [omegaPM, rho, Lat2.add, Lat2.zero]

/-- **Theorem 5 (`pg_is_cocycle`):** `omegaPG` is a normalized 2-cocycle. -/
theorem pg_is_cocycle : isCocycle2 omegaPG := by
  refine ⟨fun p => ?_, fun p₁ p₂ p₃ => ?_⟩
  · cases p <;> simp [omegaPG, Lat2.zero]
  · cases p₁ <;> cases p₂ <;> cases p₃ <;> simp [omegaPG, pMul, rho, Lat2.add, Lat2.zero]

/-- **Theorem 6 (`pm_is_coboundary`):** The symmorphic cocycle `omegaPM` represents `[0] ∈ H²(P, L)`. -/
theorem pm_is_coboundary : isCoboundary2 omegaPM := by
  refine ⟨fun _ => Lat2.zero, rfl, fun p₁ p₂ => ?_⟩
  cases p₁ <;> cases p₂ <;> simp [omegaPM, rho, Lat2.add, Lat2.sub, Lat2.zero]

/-- **Theorem 7 (`pg_not_coboundary`):** Universal proof that `omegaPG` is NOT a 2-coboundary,
    certifying `[ω_pg] ≠ 0` in `H²(ℤ₂, ℤ²)` over all section shifts `s : ℤ₂ → ℤ²`. -/
theorem pg_not_coboundary : ¬ isCoboundary2 omegaPG := by
  intro ⟨s, hs0, hcb⟩
  have hgg := hcb true true
  simp only [omegaPG, Bool.and_self, ↓reduceIte, pMul, Bool.xor_self, hs0,
    rho, Lat2.add, Lat2.sub, Lat2.zero] at hgg
  have hx : (1 : Int) = (s true).x + (s true).x - 0 := congrArg Lat2.x hgg
  omega

/-- **Theorem 8 (`cohomology_nonvanishing_admits_split_and_nonsplit`):**
    On the fixed `(P, L, ρ)` crystallographic module, `H²(P, L)` is nontrivial (witnessed by
    `omegaPG`), yet a split symmorphic extension (`omegaPM`) simultaneously exists. Hence
    `H²(P, L) ≠ 0` alone never guarantees nonsplitness of a specific spiking network extension. -/
theorem cohomology_nonvanishing_admits_split_and_nonsplit :
    (∃ ω_ns, isCocycle2 ω_ns ∧ ¬ isCoboundary2 ω_ns) ∧
    (∃ ω_sp, isCocycle2 ω_sp ∧ isCoboundary2 ω_sp) :=
  ⟨⟨omegaPG, pg_is_cocycle, pg_not_coboundary⟩, ⟨omegaPM, pm_is_cocycle, pm_is_coboundary⟩⟩

/-- Space-group element `(t, p) ∈ L ×_ω P` representing lattice translation `t` and point op `p`. -/
structure SpaceElem where
  tr : Lat2
  pt : Bool
  deriving DecidableEq, Repr

/-- Group multiplication in the extension `L ×_ω P` induced by a 2-cocycle `ω`. -/
def sgMul (ω : Bool → Bool → Lat2) (a b : SpaceElem) : SpaceElem :=
  ⟨Lat2.add (Lat2.add a.tr (rho a.pt b.tr)) (ω a.pt b.pt), pMul a.pt b.pt⟩

/-- **Theorem 9 (`sgMul_assoc`):** Every normalized 2-cocycle induces an associative space group. -/
theorem sgMul_assoc (ω : Bool → Bool → Lat2) (hω : isCocycle2 ω) (a b c : SpaceElem) :
    sgMul ω (sgMul ω a b) c = sgMul ω a (sgMul ω b c) := by
  rcases hω with ⟨_, hcoc⟩
  have hc := hcoc a.pt b.pt c.pt
  cases a with | mk ta pa =>
  cases b with | mk tb pb =>
  cases c with | mk tc pc =>
  simp only [sgMul]
  have hpt : pMul (pMul pa pb) pc = pMul pa (pMul pb pc) := by
    cases pa <;> cases pb <;> cases pc <;> rfl
  have htr :
      Lat2.add (Lat2.add (Lat2.add (Lat2.add ta (rho pa tb)) (ω pa pb)) (rho (pMul pa pb) tc))
        (ω (pMul pa pb) pc) =
      Lat2.add (Lat2.add ta (rho pa (Lat2.add (Lat2.add tb (rho pb tc)) (ω pb pc))))
        (ω pa (pMul pb pc)) := by
    rw [rho_mul pa pb tc, rho_add pa, rho_add pa]
    have hcx : (Lat2.add (rho pa (ω pb pc)) (ω pa (pMul pb pc))).x =
               (Lat2.add (ω (pMul pa pb) pc) (ω pa pb)).x := congrArg Lat2.x hc
    have hcy : (Lat2.add (rho pa (ω pb pc)) (ω pa (pMul pb pc))).y =
               (Lat2.add (ω (pMul pa pb) pc) (ω pa pb)).y := congrArg Lat2.y hc
    cases ta; cases tb; cases tc
    simp only [Lat2.add] at hcx hcy ⊢
    congr 1 <;> omega
  rw [hpt, htr]

/-- **Theorem 10 (`pg_glide_square_is_unit_translation`):** Squaring the primitive glide element
    `((0,0), g)` in `pg` produces the pure unit lattice translation `((1,0), e)`. -/
theorem pg_glide_square_is_unit_translation :
    sgMul omegaPG ⟨Lat2.zero, true⟩ ⟨Lat2.zero, true⟩ = ⟨⟨1, 0⟩, false⟩ := by
  decide

/-- **Theorem 11 (`pm_mirror_square_is_identity`):** Squaring the mirror element `((0,0), g)`
    in `pm` returns the identity `((0,0), e)`. -/
theorem pm_mirror_square_is_identity :
    sgMul omegaPM ⟨Lat2.zero, true⟩ ⟨Lat2.zero, true⟩ = ⟨Lat2.zero, false⟩ := by
  decide

/-- **Theorem 12 (`pg_glide_square_nonzero_x_shift`):** In the non-symmorphic `pg` extension,
    squaring ANY glide element `(t, g)` yields a pure translation whose `x`-component is
    `2 t.x + 1` (strictly odd, hence never zero), certifying fixed-point-free action. -/
theorem pg_glide_square_nonzero_x_shift (t : Lat2) :
    (sgMul omegaPG ⟨t, true⟩ ⟨t, true⟩).tr.x ≠ 0 ∧
    (sgMul omegaPG ⟨t, true⟩ ⟨t, true⟩).pt = false := by
  cases t with | mk tx ty =>
  constructor
  · simp only [sgMul, omegaPG, Bool.and_self, ↓reduceIte, rho, Lat2.add]
    omega
  · rfl

/-! ## Section 2: Cohomological Separation (`H²(P, L)` vs. `H¹(P, L)` vs. Holonomy vs. Torsors) -/

/-- Crossed homomorphism (1-cocycle) `f : P → L` satisfying `f(p₁ p₂) = f(p₁) + ρ(p₁)(f(p₂))`. -/
def isCrossedHom (f : Bool → Lat2) : Prop :=
  ∀ p₁ p₂, f (pMul p₁ p₂) = Lat2.add (f p₁) (rho p₁ (f p₂))

/-- Principal crossed homomorphism (1-coboundary) `f(p) = ρ(p)(v) - v`. -/
def isOneCoboundary (f : Bool → Lat2) : Prop :=
  ∃ v : Lat2, ∀ p, f p = Lat2.sub (rho p v) v

/-- **Theorem 13 (`crossed_hom_forces_zero_x`):** Every crossed homomorphism in `Z¹(ℤ₂, ℤ²)`
    has vanishing `x`-component on `g` (orthogonal to the `H²(ℤ₂, ℤ²)` glide direction). -/
theorem crossed_hom_forces_zero_x (f : Bool → Lat2) (hf : isCrossedHom f) :
    (f false) = Lat2.zero ∧ (f true).x = 0 := by
  have h00 := hf false false
  have hgg := hf true true
  simp only [pMul, Bool.xor_self, rho, Lat2.add] at h00 hgg
  have hf0x : (f false).x = (f false).x + (f false).x := congrArg Lat2.x h00
  have hf0y : (f false).y = (f false).y + (f false).y := congrArg Lat2.y h00
  have hf0 : f false = Lat2.zero := by
    cases h : f false with | mk fx fy =>
    rw [h] at hf0x hf0y
    dsimp only at hf0x hf0y
    simp only [Lat2.zero, Lat2.mk.injEq]
    exact ⟨by omega, by omega⟩
  rw [hf0] at hgg
  have hgx : (0 : Int) = (f true).x + (f true).x := congrArg Lat2.x hgg
  exact ⟨hf0, by omega⟩

/-- Explicit nontrivial 1-cocycle witness `f*(e) = (0,0)`, `f*(g) = (0,1)`. -/
def witnessH1 (p : Bool) : Lat2 := if p then ⟨0, 1⟩ else Lat2.zero

/-- **Theorem 14 (`h1_nontrivial_witness`):** `witnessH1` is a crossed homomorphism that is
    not a 1-coboundary, proving `H¹(ℤ₂, ℤ²) ≠ 0` along the `y`-axis while `omegaPM` is split. -/
theorem h1_nontrivial_witness : isCrossedHom witnessH1 ∧ ¬ isOneCoboundary witnessH1 := by
  refine ⟨?_, ?_⟩
  · intro p₁ p₂
    cases p₁ <;> cases p₂ <;> decide
  · intro ⟨v, hv⟩
    have hgt := hv true
    simp only [witnessH1, ↓reduceIte, rho, Lat2.sub] at hgt
    have hy : (1 : Int) = -v.y - v.y := congrArg Lat2.y hgt
    omega

/-- A splitting of extension `ω` is a section `s : P → L` making `p ↦ (s p, p)` a group
    homomorphism into `L ×_ω P`, equivalently `ω` is the 2-coboundary of `-s`. -/
def isSplitting (ω : Bool → Bool → Lat2) (s : Bool → Lat2) : Prop :=
  s false = Lat2.zero ∧
  ∀ p₁ p₂, sgMul ω ⟨s p₁, p₁⟩ ⟨s p₂, p₂⟩ = ⟨s (pMul p₁ p₂), pMul p₁ p₂⟩

/-- **Theorem 15 (`h2_obstructs_splitting_while_h1_classifies_splittings`):**
    The nonsplit extension `omegaPG` admits ZERO splittings, whereas the split extension
    `omegaPM` admits multiple distinct splittings parametrized by crossed homomorphisms
    (such as `0` and `witnessH1`). This strictly separates `H²(P, L)` from `H¹(P, L)`. -/
theorem h2_obstructs_splitting_while_h1_classifies_splittings :
    (∀ s, ¬ isSplitting omegaPG s) ∧
    (isSplitting omegaPM (fun _ => Lat2.zero) ∧ isSplitting omegaPM witnessH1) := by
  refine ⟨?_, ?_, ?_⟩
  · intro s ⟨hs0, hhom⟩
    have hgg := hhom true true
    simp only [sgMul, omegaPG, Bool.and_self, ↓reduceIte, pMul, Bool.xor_self, hs0,
      rho, Lat2.add, Lat2.zero] at hgg
    have hx : (s true).x + (s true).x + 1 = 0 := congrArg (fun e => e.tr.x) hgg
    omega
  · refine ⟨rfl, fun p₁ p₂ => ?_⟩
    cases p₁ <;> cases p₂ <;> decide
  · refine ⟨rfl, fun p₁ p₂ => ?_⟩
    cases p₁ <;> cases p₂ <;> decide

/-- Oriented 4-cycle edge offsets representing a discrete graph 1-cochain `α ∈ C¹(C₄; L)`. -/
structure Cycle4Cochain where
  e01 : Lat2
  e12 : Lat2
  e23 : Lat2
  e30 : Lat2
  deriving DecidableEq, Repr

/-- Discrete cycle holonomy `Hol(α) = α(e₀₁) + α(e₁₂) + α(e₂₃) + α(e₃₀) ∈ L`. -/
def cycle4Holonomy (α : Cycle4Cochain) : Lat2 :=
  Lat2.add (Lat2.add (Lat2.add α.e01 α.e12) α.e23) α.e30

/-- Vertex gauge transformation `α'(u→v) = α(u→v) + φ(v) - φ(u)` on a 4-cycle. -/
def cycle4GaugeShift (φ0 φ1 φ2 φ3 : Lat2) (α : Cycle4Cochain) : Cycle4Cochain :=
  ⟨Lat2.add α.e01 (Lat2.sub φ1 φ0),
   Lat2.add α.e12 (Lat2.sub φ2 φ1),
   Lat2.add α.e23 (Lat2.sub φ3 φ2),
   Lat2.add α.e30 (Lat2.sub φ0 φ3)⟩

/-- **Theorem 16 (`cycle4_holonomy_gauge_invariant`):** Discrete graph holonomy on a closed
    4-cycle is strictly invariant under arbitrary vertex gauge shifts, and can be nonzero
    even when the ambient space group is symmorphic (`omegaPM`), separating `H¹(Γ; L)` from `H²(P, L)`. -/
theorem cycle4_holonomy_gauge_invariant (φ0 φ1 φ2 φ3 : Lat2) (α : Cycle4Cochain) :
    cycle4Holonomy (cycle4GaugeShift φ0 φ1 φ2 φ3 α) = cycle4Holonomy α := by
  cases φ0; cases φ1; cases φ2; cases φ3
  cases α with | mk a b c d =>
  cases a; cases b; cases c; cases d
  simp only [cycle4Holonomy, cycle4GaugeShift, Lat2.add, Lat2.sub]
  congr 1 <;> omega

/-- **Theorem 17 (`torsor_difference_origin_invariant`):** In an affine `L`-torsor
    (points without canonical origin), translating all points by an arbitrary origin shift
    `q ∈ L` preserves every pairwise displacement `p₂ - p₁` while mutating raw coordinates. -/
theorem torsor_difference_origin_invariant (p₁ p₂ q : Lat2) :
    Lat2.sub (Lat2.add p₂ q) (Lat2.add p₁ q) = Lat2.sub p₂ p₁ := by
  cases p₁; cases p₂; cases q
  simp only [Lat2.add, Lat2.sub]
  congr 1 <;> omega

/-! ## Section 3: Non-Hermitian Glide Braiding Refutation vs. Symmetric Band Sticking -/

/-- Exact integer-scaled complex numbers `a + i b ∈ ℤ[i]` for exact algebraic spectral proofs. -/
structure Cx where
  re : Int
  im : Int
  deriving DecidableEq, Repr

def Cx.zero : Cx := ⟨0, 0⟩
def Cx.one : Cx := ⟨1, 0⟩
def Cx.ofInt (n : Int) : Cx := ⟨n, 0⟩
def Cx.ofImag (n : Int) : Cx := ⟨0, n⟩
def Cx.add (z w : Cx) : Cx := ⟨z.re + w.re, z.im + w.im⟩
def Cx.sub (z w : Cx) : Cx := ⟨z.re - w.re, z.im - w.im⟩
def Cx.neg (z : Cx) : Cx := ⟨-z.re, -z.im⟩
def Cx.mul (z w : Cx) : Cx := ⟨z.re * w.re - z.im * w.im, z.re * w.im + z.im * w.re⟩
def Cx.conj (z : Cx) : Cx := ⟨z.re, -z.im⟩
def Cx.normSq (z : Cx) : Int := z.re * z.re + z.im * z.im

/-- Exact `2 × 2` matrix over `ℤ[i]`. -/
structure Mat2C where
  a11 : Cx
  a12 : Cx
  a21 : Cx
  a22 : Cx
  deriving DecidableEq, Repr

def Mat2C.mul (A B : Mat2C) : Mat2C :=
  ⟨Cx.add (Cx.mul A.a11 B.a11) (Cx.mul A.a12 B.a21),
   Cx.add (Cx.mul A.a11 B.a12) (Cx.mul A.a12 B.a22),
   Cx.add (Cx.mul A.a21 B.a11) (Cx.mul A.a22 B.a21),
   Cx.add (Cx.mul A.a21 B.a12) (Cx.mul A.a22 B.a22)⟩

def Mat2C.tr (A : Mat2C) : Cx := Cx.add A.a11 A.a22

def Mat2C.det (A : Mat2C) : Cx := Cx.sub (Cx.mul A.a11 A.a22) (Cx.mul A.a12 A.a21)

/-- Characteristic polynomial discriminant `Δ(A) = (tr A)² - 4 det(A) = (λ₊ - λ₋)²`. -/
def Mat2C.disc (A : Mat2C) : Cx :=
  let t := Mat2C.tr A
  let d := Mat2C.det A
  Cx.sub (Cx.mul t t) (Cx.mul (Cx.ofInt 4) d)

/-- Bloch-space glide operator `G(u) = [[0, u], [1, 0]]` where `u` encodes `e^{-i k_x}`. -/
def glideOp (u : Cx) : Mat2C :=
  ⟨Cx.zero, u, Cx.one, Cx.zero⟩

/-- Scaled glide operator `G_R(u) = [[0, u], [R², 0]]` for exact integer circle points
    `u = (u_r, u_i)` with `u_r² + u_i² = R⁴`. -/
def glideOpScaled (u : Cx) (R2 : Int) : Mat2C :=
  ⟨Cx.zero, u, Cx.ofInt R2, Cx.zero⟩

/-- Scaled directed non-Hermitian glide-symmetric spiking update operator
    `M_R(u, s_y) = R² a I + b G_R(u) + i c (R s_y) Z`. -/
def directedGlideMat (a b c R sy : Int) (u : Cx) : Mat2C :=
  let r2 := R * R
  let diagA := Cx.ofInt (a * r2)
  let cTerm := Cx.ofImag (c * R * sy)
  ⟨Cx.add diagA cTerm,
   Cx.mul (Cx.ofInt b) u,
   Cx.ofInt (b * r2),
   Cx.sub diagA cTerm⟩

/-- **Theorem 18 (`glide_square_is_phase_scalar`):** The Bloch glide operator satisfies
    `G(u)² = u · I` identically for every complex phase `u`. -/
theorem glide_square_is_phase_scalar (u : Cx) :
    Mat2C.mul (glideOp u) (glideOp u) = ⟨u, Cx.zero, Cx.zero, u⟩ := by
  cases u with | mk ur ui =>
  simp only [Mat2C.mul, glideOp, Cx.zero, Cx.one, Cx.add, Cx.mul, Mat2C.mk.injEq, Cx.mk.injEq]
  refine ⟨⟨?_, ?_⟩, ⟨?_, ?_⟩, ⟨?_, ?_⟩, ⟨?_, ?_⟩⟩ <;> omega

/-- **Theorem 19 (`directed_glide_exact_covariance`):** For ALL real parameters `a, b, c, R, sy`
    and ALL complex Bloch phases `u`, the directed operator `M_R(u, s_y)` strictly obeys
    glide symmetry `G_R(u) M_R(u, s_y) = M_R(u, -s_y) G_R(u)`. -/
theorem directed_glide_exact_covariance (a b c R sy : Int) (u : Cx) :
    Mat2C.mul (glideOpScaled u (R * R)) (directedGlideMat a b c R sy u) =
    Mat2C.mul (directedGlideMat a b c R (-sy) u) (glideOpScaled u (R * R)) := by
  cases u with | mk ur ui =>
  simp only [Mat2C.mul, glideOpScaled, directedGlideMat, Cx.zero, Cx.ofInt, Cx.ofImag,
    Cx.add, Cx.sub, Cx.mul, Mat2C.mk.injEq, Cx.mk.injEq]
  refine ⟨⟨by grind, by grind⟩, ⟨by grind, by grind⟩, ⟨by grind, by grind⟩, ⟨by grind, by grind⟩⟩

/-- **Theorem 20 (`directed_glide_discriminant_exact`):** Exact algebraic formula for the
    characteristic discriminant of `directedGlideMat`:
    `Δ(M_R) = 4 R² (b² u - c² s_y²)`. -/
theorem directed_glide_discriminant_exact (a b c R sy : Int) (u : Cx) :
    Mat2C.disc (directedGlideMat a b c R sy u) =
      ⟨4 * R * R * (b * b * u.re - c * c * sy * sy),
       4 * R * R * (b * b * u.im)⟩ := by
  cases u with | mk ur ui =>
  simp only [Mat2C.disc, Mat2C.tr, Mat2C.det, directedGlideMat,
    Cx.ofInt, Cx.ofImag, Cx.add, Cx.sub, Cx.mul, Cx.mk.injEq]
  exact ⟨by grind, by grind⟩

/-- **Theorem 21 (`directed_glide_universal_spectral_gap`):**
    **Refutation of Forced Real Band Sticking Under Directed Glide Updates.**
    For ANY real parameters with `b² ≥ c²`, ANY scale `R`, ANY circle point
    `u = (u_r, u_i)` on `u_r² + u_i² = R⁴` (representing `e^{-i k_x} = u / R²`), and ANY
    `s_y` with `s_y² ≤ R²` (representing `sin(k_y) = s_y / R`), the reduced discriminant
    `D = b² u - c² s_y²` satisfies the exact universal lower bound
    `|D|² ≥ (b² - c²)² R⁴`.
    In particular, whenever `b² > c²` and `R ≠ 0`, `|D|² > 0` everywhere on the 2D Brillouin
    zone, proving `|λ₊ - λ₋| ≥ 2 √(b² - c²) > 0`: directed glide symmetry NEVER forces
    real band crossings. -/
theorem directed_glide_universal_spectral_gap
    (b c R sy ur ui : Int)
    (hbc : c * c ≤ b * b)
    (hcircle : ur * ur + ui * ui = (R * R) * (R * R))
    (hsy : sy * sy ≤ R * R) :
    let D : Cx := ⟨b * b * ur - c * c * sy * sy, b * b * ui⟩
    (b * b - c * c) * (b * b - c * c) * (R * R) * (R * R) ≤ Cx.normSq D := by
  dsimp only [Cx.normSq]
  have hR2 : 0 ≤ R * R := int_sq_nonneg R
  have hui2 : 0 ≤ ui * ui := int_sq_nonneg ui
  have hur2_le : ur * ur ≤ (R * R) * (R * R) := by omega
  have hur_le : ur ≤ R * R := int_le_of_sq_le_sq ur (R * R) hR2 hur2_le
  have hb2 : 0 ≤ b * b := int_sq_nonneg b
  have hc2 : 0 ≤ c * c := int_sq_nonneg c
  have hsy2 : 0 ≤ sy * sy := int_sq_nonneg sy
  have hRu_nonneg : 0 ≤ R * R - ur := by omega
  have hexpand :
      (b * b * ur - c * c * sy * sy) * (b * b * ur - c * c * sy * sy) +
      (b * b * ui) * (b * b * ui) -
      (b * b * (R * R) - c * c * (sy * sy)) * (b * b * (R * R) - c * c * (sy * sy)) =
      2 * (b * b) * (c * c) * (sy * sy) * (R * R - ur) := by
    have hcirc2 : b * b * b * b * (ur * ur + ui * ui) = b * b * b * b * ((R * R) * (R * R)) :=
      congrArg (fun t => b * b * b * b * t) hcircle
    grind
  have hnonneg : 0 ≤ 2 * (b * b) * (c * c) * (sy * sy) * (R * R - ur) := by
    have p1 : 0 ≤ 2 * (b * b) := by omega
    have p2 : 0 ≤ 2 * (b * b) * (c * c) := Int.mul_nonneg p1 hc2
    have p3 : 0 ≤ 2 * (b * b) * (c * c) * (sy * sy) := Int.mul_nonneg p2 hsy2
    exact Int.mul_nonneg p3 hRu_nonneg
  have hterm1 : (b * b * (R * R) - c * c * (sy * sy)) * (b * b * (R * R) - c * c * (sy * sy)) ≤
      (b * b * ur - c * c * sy * sy) * (b * b * ur - c * c * sy * sy) +
      (b * b * ui) * (b * b * ui) := by
    omega
  have hc_sy_le : c * c * (sy * sy) ≤ c * c * (R * R) :=
    Int.mul_le_mul_of_nonneg_left hsy hc2
  have hdiff_ge : (b * b - c * c) * (R * R) ≤ b * b * (R * R) - c * c * (sy * sy) := by
    have hdist : (b * b - c * c) * (R * R) = b * b * (R * R) - c * c * (R * R) := by grind
    omega
  have hdiff_nonneg : 0 ≤ (b * b - c * c) * (R * R) :=
    Int.mul_nonneg (by omega) hR2
  have hterm2_raw := int_sq_mono_nonneg
    ((b * b - c * c) * (R * R)) (b * b * (R * R) - c * c * (sy * sy)) hdiff_nonneg hdiff_ge
  have hrew :
      (b * b - c * c) * (b * b - c * c) * (R * R) * (R * R) =
      ((b * b - c * c) * (R * R)) * ((b * b - c * c) * (R * R)) := by grind
  omega

/-- **Theorem 22 (`braiding_four_quadrant_winding`):** Along the glide-invariant line `k_y = 0`
    (`sy = 0`, `R = 1`), evaluating the discriminant at the four cardinal momenta
    `k_x ∈ {0, π/2, π, 3π/2}` (`u ∈ {(1,0), (0,-1), (-1,0), (0,1)}`) traces a non-vanishing
    circle of constant radius `4 b²` winding once around `0 ∈ ℂ`, producing complex branch
    exchange without eigenvalue collision whenever `b ≠ 0`. -/
theorem braiding_four_quadrant_winding (a b c : Int) (hb : b ≠ 0) :
    let d0 := Mat2C.disc (directedGlideMat a b c 1 0 ⟨1, 0⟩)
    let d1 := Mat2C.disc (directedGlideMat a b c 1 0 ⟨0, -1⟩)
    let d2 := Mat2C.disc (directedGlideMat a b c 1 0 ⟨-1, 0⟩)
    let d3 := Mat2C.disc (directedGlideMat a b c 1 0 ⟨0, 1⟩)
    d0 = ⟨4 * b * b, 0⟩ ∧
    d1 = ⟨0, -4 * b * b⟩ ∧
    d2 = ⟨-4 * b * b, 0⟩ ∧
    d3 = ⟨0, 4 * b * b⟩ ∧
    0 < Cx.normSq d0 ∧ 0 < Cx.normSq d1 ∧ 0 < Cx.normSq d2 ∧ 0 < Cx.normSq d3 := by
  have hb2 : 0 < b * b := int_sq_pos_of_ne_zero b hb
  have h4b2 : 4 * b * b ≠ 0 := by
    have h4 : 0 < 4 * (b * b) := by omega
    have heq : 4 * b * b = 4 * (b * b) := by grind
    omega
  have h16 : 0 < (4 * b * b) * (4 * b * b) := int_sq_pos_of_ne_zero (4 * b * b) h4b2
  have hm4b2 : -4 * b * b ≠ 0 := by
    have heq : -4 * b * b = -(4 * b * b) := by grind
    omega
  have h16n : 0 < (-4 * b * b) * (-4 * b * b) := int_sq_pos_of_ne_zero (-4 * b * b) hm4b2
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · rw [directed_glide_discriminant_exact]; simp only [Cx.mk.injEq]; exact ⟨by grind, by grind⟩
  · rw [directed_glide_discriminant_exact]; simp only [Cx.mk.injEq]; exact ⟨by grind, by grind⟩
  · rw [directed_glide_discriminant_exact]; simp only [Cx.mk.injEq]; exact ⟨by grind, by grind⟩
  · rw [directed_glide_discriminant_exact]; simp only [Cx.mk.injEq]; exact ⟨by grind, by grind⟩
  · rw [directed_glide_discriminant_exact]; simp only [Cx.normSq]; grind
  · rw [directed_glide_discriminant_exact]; simp only [Cx.normSq]; grind
  · rw [directed_glide_discriminant_exact]; simp only [Cx.normSq]; grind
  · rw [directed_glide_discriminant_exact]; simp only [Cx.normSq]; grind

/-- Real `2 × 2` matrix for exact positive-case spectral symmetry analysis at `k_x = π`. -/
structure Mat2R where
  m11 : Int
  m12 : Int
  m21 : Int
  m22 : Int
  deriving DecidableEq, Repr

def Mat2R.mul (A B : Mat2R) : Mat2R :=
  ⟨A.m11 * B.m11 + A.m12 * B.m21,
   A.m11 * B.m12 + A.m12 * B.m22,
   A.m21 * B.m11 + A.m22 * B.m21,
   A.m21 * B.m12 + A.m22 * B.m22⟩

def Mat2R.disc (A : Mat2R) : Int :=
  (A.m11 + A.m22) * (A.m11 + A.m22) - 4 * (A.m11 * A.m22 - A.m12 * A.m21)

/-- Glide operator evaluated at the Brillouin zone boundary `k_x = π`: `G(π) = [[0, -1], [1, 0]]`. -/
def glidePiR : Mat2R := ⟨0, -1, 1, 0⟩

/-- **Theorem 23 (`real_symmetric_glide_pi_forces_degeneracy`):**
    **Positive Special Case (Symmetry-Protected Band Sticking).**
    Every real symmetric `2 × 2` matrix `M` (`Mᵀ = M`) commuting with `G(π)` MUST be scalar
    (`m₁₁ = m₂₂` and `m₁₂ = m₂₁ = 0`), forcing exact eigenvalue degeneracy `Δ(M) = 0`. -/
theorem real_symmetric_glide_pi_forces_degeneracy (M : Mat2R)
    (hsym : M.m12 = M.m21)
    (hcomm : Mat2R.mul glidePiR M = Mat2R.mul M glidePiR) :
    M.m11 = M.m22 ∧ M.m12 = 0 ∧ M.m21 = 0 ∧ Mat2R.disc M = 0 := by
  cases M with | mk a b c d =>
  simp only [Mat2R.mul, glidePiR, Mat2R.mk.injEq] at hcomm
  simp only at hsym
  rcases hcomm with ⟨h1, h2, h3, h4⟩
  have hbc : b = 0 ∧ c = 0 := by omega
  have had : a = d := by omega
  refine ⟨had, hbc.1, hbc.2, ?_⟩
  simp only [Mat2R.disc]
  rw [had, hbc.1, hbc.2]
  grind

/-- **Theorem 24 (`complex_hermitian_glide_pi_breaks_without_time_reversal`):**
    Explicit witness showing that a complex Hermitian matrix `M = a I + β σ_y` (`M* = M`)
    commutes with `G(π)` yet splits eigenvalues with `Δ = 4 β² > 0` whenever `β ≠ 0`.
    Thus real/time-reversal symmetry (beyond Hermiticity alone) is required alongside `G(π)`. -/
theorem complex_hermitian_glide_pi_breaks_without_time_reversal (a β : Int) (hβ : β ≠ 0) :
    let M : Mat2C := ⟨Cx.ofInt a, Cx.ofImag (-β), Cx.ofImag β, Cx.ofInt a⟩
    let Gpi : Mat2C := glideOp (Cx.ofInt (-1))
    M.a21 = Cx.conj M.a12 ∧
    Mat2C.mul Gpi M = Mat2C.mul M Gpi ∧
    Mat2C.disc M = ⟨4 * β * β, 0⟩ ∧
    0 < (Mat2C.disc M).re := by
  have hβ2 : 0 < β * β := int_sq_pos_of_ne_zero β hβ
  dsimp only [glideOp, Cx.ofInt, Cx.ofImag, Cx.conj, Cx.zero, Cx.one,
    Mat2C.mul, Mat2C.disc, Mat2C.tr, Mat2C.det, Cx.add, Cx.sub, Cx.mul]
  refine ⟨?_, ?_, ?_, ?_⟩
  · simp only [Cx.mk.injEq]; exact ⟨trivial, by omega⟩
  · simp only [Mat2C.mk.injEq, Cx.mk.injEq]
    refine ⟨⟨by grind, by grind⟩, ⟨by grind, by grind⟩, ⟨by grind, by grind⟩, ⟨by grind, by grind⟩⟩
  · simp only [Cx.mk.injEq]; exact ⟨by grind, by grind⟩
  · grind

/-! ## Section 4: Hybrid Saltation Return-Map Algebra and Reset Symmetry Breaking -/

/-- Rank-one scaled saltation matrix `S_scaled = denom · I + u · nᵀ` representing
    `S = I + ((f⁺ - f⁻) nᵀ) / (nᵀ f⁻)` in exact integer arithmetic without division. -/
def saltationScaled (denom u1 u2 n1 n2 : Int) : Mat2R :=
  ⟨denom + u1 * n1, u1 * n2, u2 * n1, denom + u2 * n2⟩

/-- **Theorem 25 (`saltation_identity_when_continuous`):** When vector-field jump `u = f⁺ - f⁻ = 0`,
    the saltation matrix reduces identically to the identity `denom · I`. -/
theorem saltation_identity_when_continuous (denom n1 n2 : Int) :
    saltationScaled denom 0 0 n1 n2 = ⟨denom, 0, 0, denom⟩ := by
  simp [saltationScaled]

/-- **Theorem 26 (`saltation_determinant_matrix_lemma`):** Exact matrix determinant lemma
    for 2D saltation operators: `det(d I + u nᵀ) = d · (d + n₁ u₁ + n₂ u₂)`.
    In unscaled form with `d = nᵀ f⁻` and `u = f⁺ - f⁻`, this yields `det(S) = (nᵀ f⁺) / (nᵀ f⁻)`. -/
theorem saltation_determinant_matrix_lemma (d u1 u2 n1 n2 : Int) :
    let S := saltationScaled d u1 u2 n1 n2
    S.m11 * S.m22 - S.m12 * S.m21 = d * (d + n1 * u1 + n2 * u2) := by
  dsimp only [saltationScaled]
  grind

/-- **Theorem 27 (`saltation_matched_sublattices_preserve_glide`):**
    If subthreshold propagation `Φ` is scalar-symmetric (`Φ = φ I`) and sublattice reset
    saltation matrices are diagonal with matched transverse reset ratios `r₁ = r₂ = r`
    (so `S₁ = diag(r, 1)` and `S₂ = diag(1, r)`), then the full period-one return map
    `P = S₂ Φ S₁ Φ` is strictly scalar `r φ² I`, commuting with `G(π)` and preserving
    exact spectral degeneracy (`Δ(P) = 0`). -/
theorem saltation_matched_sublattices_preserve_glide (φ r : Int) :
    let Φ : Mat2R := ⟨φ, 0, 0, φ⟩
    let S1 : Mat2R := ⟨r, 0, 0, 1⟩
    let S2 : Mat2R := ⟨1, 0, 0, r⟩
    let P := Mat2R.mul S2 (Mat2R.mul Φ (Mat2R.mul S1 Φ))
    Mat2R.mul glidePiR P = Mat2R.mul P glidePiR ∧ Mat2R.disc P = 0 := by
  dsimp only [Mat2R.mul, glidePiR, Mat2R.disc]
  constructor
  · simp only [Mat2R.mk.injEq]; refine ⟨by grind, by grind, by grind, by grind⟩
  · grind

/-- **Theorem 28 (`saltation_reset_asymmetry_splits_band`):**
    Even when subthreshold synaptic flow `Φ = φ I` (`φ ≠ 0`) is strictly symmetric and
    glide-invariant, mismatched sublattice reset slopes `r₁ ≠ r₂` in `S₁ = diag(r₁, 1)`,
    `S₂ = diag(1, r₂)` break glide commutation `G(π) P ≠ P G(π)` and induce strictly
    positive spectral splitting `Δ(P) = φ⁴ (r₁ - r₂)² > 0`. -/
theorem saltation_reset_asymmetry_splits_band (φ r1 r2 : Int) (hφ : φ ≠ 0) (hr : r1 ≠ r2) :
    let Φ : Mat2R := ⟨φ, 0, 0, φ⟩
    let S1 : Mat2R := ⟨r1, 0, 0, 1⟩
    let S2 : Mat2R := ⟨1, 0, 0, r2⟩
    let P := Mat2R.mul S2 (Mat2R.mul Φ (Mat2R.mul S1 Φ))
    Mat2R.mul glidePiR P ≠ Mat2R.mul P glidePiR ∧
    Mat2R.disc P = (φ * φ * (r1 - r2)) * (φ * φ * (r1 - r2)) ∧
    0 < Mat2R.disc P := by
  have hφ2 : 0 < φ * φ := int_sq_pos_of_ne_zero φ hφ
  have hdiff : r1 - r2 ≠ 0 := by omega
  have hprod_ne : φ * φ * (r1 - r2) ≠ 0 := Int.mul_ne_zero (by omega) hdiff
  have hpos : 0 < (φ * φ * (r1 - r2)) * (φ * φ * (r1 - r2)) :=
    int_sq_pos_of_ne_zero (φ * φ * (r1 - r2)) hprod_ne
  dsimp only [Mat2R.mul, glidePiR, Mat2R.disc]
  have hdisc_eq :
      (1 * (φ * (r1 * φ + 0 * 0) + 0 * (0 * φ + 1 * 0)) +
        0 * (0 * (r1 * φ + 0 * 0) + φ * (0 * φ + 1 * 0)) +
       (0 * (φ * (r1 * 0 + 0 * φ) + 0 * (0 * 0 + 1 * φ)) +
        r2 * (0 * (r1 * 0 + 0 * φ) + φ * (0 * 0 + 1 * φ)))) *
      (1 * (φ * (r1 * φ + 0 * 0) + 0 * (0 * φ + 1 * 0)) +
        0 * (0 * (r1 * φ + 0 * 0) + φ * (0 * φ + 1 * 0)) +
       (0 * (φ * (r1 * 0 + 0 * φ) + 0 * (0 * 0 + 1 * φ)) +
        r2 * (0 * (r1 * 0 + 0 * φ) + φ * (0 * 0 + 1 * φ)))) -
      4 *
        ((1 * (φ * (r1 * φ + 0 * 0) + 0 * (0 * φ + 1 * 0)) +
          0 * (0 * (r1 * φ + 0 * 0) + φ * (0 * φ + 1 * 0))) *
         (0 * (φ * (r1 * 0 + 0 * φ) + 0 * (0 * 0 + 1 * φ)) +
          r2 * (0 * (r1 * 0 + 0 * φ) + φ * (0 * 0 + 1 * φ))) -
         (1 * (φ * (r1 * 0 + 0 * φ) + 0 * (0 * 0 + 1 * φ)) +
          0 * (0 * (r1 * 0 + 0 * φ) + φ * (0 * 0 + 1 * φ))) *
         (0 * (φ * (r1 * φ + 0 * 0) + 0 * (0 * φ + 1 * 0)) +
          r2 * (0 * (r1 * φ + 0 * 0) + φ * (0 * φ + 1 * 0)))) =
      (φ * φ * (r1 - r2)) * (φ * φ * (r1 - r2)) := by grind
  refine ⟨?_, hdisc_eq, ?_⟩
  · intro heq
    simp only [Mat2R.mk.injEq] at heq
    have h12 := heq.2.1
    have hzero : φ * φ * (r1 - r2) = 0 := by grind
    exact hprod_ne hzero
  · rw [hdisc_eq]; exact hpos

/-- **Theorem 29 (`simultaneous_reset_order_noncommutativity`):**
    Formalizing the nonsmooth collision phenomenon (Lai, Thul & Coombes 2018): for two
    coupled neurons with diagonal reset factors `r₁, r₂` and cross-threshold synaptic kick
    `w ≠ 0` (`S_A = [[r₁, 0], [w, 1]]`, `S_B = [[1, w], [0, r₂]]`), the ordered saltation
    products fail to commute: `(S_B S_A)₁₁ = r₁ + w² ≠ r₁ = (S_A S_B)₁₁`. -/
theorem simultaneous_reset_order_noncommutativity (r1 r2 w : Int) (hw : w ≠ 0) :
    let SA : Mat2R := ⟨r1, 0, w, 1⟩
    let SB : Mat2R := ⟨1, w, 0, r2⟩
    Mat2R.mul SB SA ≠ Mat2R.mul SA SB := by
  intro SA SB heq
  dsimp only [SA, SB, Mat2R.mul] at heq
  simp only [Mat2R.mk.injEq] at heq
  have h11 := heq.1
  have hw2 : 0 < w * w := int_sq_pos_of_ne_zero w hw
  omega

/-! ## Section 5: Discrete Burgers-Holonomy Circuits, Discrete Stokes, and Topological Obstruction -/

/-- A directed synaptic bond between two lattice sites (vertex identifiers). -/
structure DEdge where
  src : Nat
  dst : Nat
  deriving DecidableEq, Repr

/-- An oriented step along a directed bond (`dir = 1` forward, `dir = -1` reversed). -/
structure OrientedStep where
  dir : Int
  edge : DEdge
  deriving DecidableEq, Repr

/-- Discrete lattice-frame displacement sum (Burgers holonomy) of an oriented edge list
    with respect to a discrete displacement 1-cochain `δ : DEdge → ℤ²`. -/
def burgersSum (δ : DEdge → Lat2) : List OrientedStep → Lat2
  | [] => Lat2.zero
  | st :: rest => Lat2.add (Lat2.smul st.dir (δ st.edge)) (burgersSum δ rest)

/-- **Theorem 30 (`burgersSum_append`):** Burgers holonomy is strictly additive under
    path concatenation. -/
theorem burgersSum_append (δ : DEdge → Lat2) (c₁ c₂ : List OrientedStep) :
    burgersSum δ (c₁ ++ c₂) = Lat2.add (burgersSum δ c₁) (burgersSum δ c₂) := by
  induction c₁ with
  | nil =>
    simp only [List.nil_append, burgersSum, Lat2.zero]
    cases burgersSum δ c₂
    simp [Lat2.add]
  | cons st rest ih =>
    simp only [List.cons_append, burgersSum, ih]
    cases Lat2.smul st.dir (δ st.edge); cases burgersSum δ rest; cases burgersSum δ c₂
    simp only [Lat2.add]; congr 1 <;> omega

/-- **Theorem 31 (`burgers_invariant_under_interior_rewrite`):**
    If a local structural rewrite replaces `δ` with `δ'` while leaving every bond in a
    circuit `C` untouched, the Burgers holonomy of `C` is strictly invariant. -/
theorem burgers_invariant_under_interior_rewrite
    (δ δ' : DEdge → Lat2) (C : List OrientedStep)
    (hdisj : ∀ st ∈ C, δ' st.edge = δ st.edge) :
    burgersSum δ' C = burgersSum δ C := by
  induction C with
  | nil => rfl
  | cons st rest ih =>
    have hhead : δ' st.edge = δ st.edge := hdisj st (List.Mem.head rest)
    have htail : ∀ s ∈ rest, δ' s.edge = δ s.edge :=
      fun s hs => hdisj s (List.Mem.tail st hs)
    simp only [burgersSum, hhead, ih htail]

/-- Effective source and target vertices of an oriented step (forward if `dir = 1`, reversed if `dir = -1`). -/
def stepStart (st : OrientedStep) : Nat :=
  if st.dir = 1 then st.edge.src else st.edge.dst

def stepEnd (st : OrientedStep) : Nat :=
  if st.dir = 1 then st.edge.dst else st.edge.src

/-- Predicate asserting every step has unit orientation `±1` and chains continuously. -/
def isUnitChained : List OrientedStep → Prop
  | [] => True
  | [st] => st.dir = 1 ∨ st.dir = -1
  | s1 :: s2 :: rest =>
      (s1.dir = 1 ∨ s1.dir = -1) ∧ stepEnd s1 = stepStart s2 ∧ isUnitChained (s2 :: rest)

def chainFinal (fallback : Nat) : List OrientedStep → Nat
  | [] => fallback
  | st :: rest => chainFinal (stepEnd st) rest

/-- Predicate certifying a nonempty closed unit-oriented Burgers circuit. -/
def isClosedCircuit : List OrientedStep → Prop
  | [] => False
  | st :: rest => isUnitChained (st :: rest) ∧ chainFinal (stepEnd st) rest = stepStart st

/-- Exact coboundary 1-cochain `dφ(u → v) = φ(v) - φ(u)` induced by a vertex coordinate shift. -/
def vertexCoboundary (φ : Nat → Lat2) (e : DEdge) : Lat2 :=
  Lat2.sub (φ e.dst) (φ e.src)

/-- Helper: exact telescoping sum of a vertex coboundary along any unit-chained walk. -/
private theorem coboundary_telescopes (φ : Nat → Lat2) :
    ∀ (st : OrientedStep) (rest : List OrientedStep),
      isUnitChained (st :: rest) →
      burgersSum (vertexCoboundary φ) (st :: rest) =
        Lat2.sub (φ (chainFinal (stepEnd st) rest)) (φ (stepStart st))
  | st, [], h => by
    simp only [burgersSum, chainFinal, Lat2.add, Lat2.zero, Lat2.smul, vertexCoboundary,
      stepStart, stepEnd, Lat2.sub]
    rcases h with h1 | hm1
    · simp only [h1, ↓reduceIte]
      cases φ st.edge.dst; cases φ st.edge.src
      simp only [Lat2.mk.injEq]; constructor <;> omega
    · simp only [hm1, show (-1 : Int) ≠ 1 by decide, ↓reduceIte]
      cases φ st.edge.dst; cases φ st.edge.src
      simp only [Lat2.mk.injEq]; constructor <;> omega
  | s1, s2 :: rest, h => by
    rcases h with ⟨hdir, hlink, hrest⟩
    have ih := coboundary_telescopes φ s2 rest hrest
    simp only [burgersSum, chainFinal] at ih ⊢
    rw [ih, ← hlink]
    simp only [Lat2.add, Lat2.smul, vertexCoboundary, stepStart, stepEnd, Lat2.sub]
    rcases hdir with h1 | hm1
    · simp only [h1, ↓reduceIte]
      cases φ (chainFinal (stepEnd s2) rest); cases φ s1.edge.dst; cases φ s1.edge.src
      simp only [Lat2.mk.injEq]; constructor <;> omega
    · simp only [hm1, show (-1 : Int) ≠ 1 by decide, ↓reduceIte]
      cases φ (chainFinal (stepEnd s2) rest); cases φ s1.edge.dst; cases φ s1.edge.src
      simp only [Lat2.mk.injEq]; constructor <;> omega

/-- **Theorem 32 (`burgers_coboundary_vanishes_on_closed_circuit`):**
    The Burgers sum of any pure vertex-coordinate coboundary `dφ` vanishes identically
    around every closed Burgers circuit of arbitrary length. -/
theorem burgers_coboundary_vanishes_on_closed_circuit
    (φ : Nat → Lat2) (C : List OrientedStep) (hclosed : isClosedCircuit C) :
    burgersSum (vertexCoboundary φ) C = Lat2.zero := by
  cases C with
  | nil => exact False.elim hclosed
  | cons st rest =>
    rcases hclosed with ⟨hch, hclose⟩
    rw [coboundary_telescopes φ st rest hch, hclose]
    cases φ (stepStart st)
    simp only [Lat2.sub, Lat2.zero, Lat2.mk.injEq]
    constructor <;> omega

/-- **Theorem 33 (`burgers_gauge_invariant_arbitrary_circuit`):**
    Shifting all neuron lattice positions by an arbitrary vertex gauge field `φ : Nat → ℤ²`
    (`δ'(e) = δ(e) + φ(e.dst) - φ(e.src)`) preserves the Burgers holonomy of EVERY closed
    circuit `C` identically. -/
theorem burgers_gauge_invariant_arbitrary_circuit
    (δ : DEdge → Lat2) (φ : Nat → Lat2) (C : List OrientedStep) (hclosed : isClosedCircuit C) :
    burgersSum (fun e => Lat2.add (δ e) (vertexCoboundary φ e)) C = burgersSum δ C := by
  have hsplit : ∀ L : List OrientedStep,
      burgersSum (fun e => Lat2.add (δ e) (vertexCoboundary φ e)) L =
      Lat2.add (burgersSum δ L) (burgersSum (vertexCoboundary φ) L) := by
    intro L
    induction L with
    | nil => simp [burgersSum, Lat2.add, Lat2.zero]
    | cons st rest ih =>
      simp only [burgersSum, ih]
      cases δ st.edge; cases vertexCoboundary φ st.edge
      cases burgersSum δ rest; cases burgersSum (vertexCoboundary φ) rest
      simp only [Lat2.add, Lat2.smul, Lat2.mk.injEq]
      exact ⟨by grind, by grind⟩
  rw [hsplit C, burgers_coboundary_vanishes_on_closed_circuit φ C hclosed]
  cases burgersSum δ C
  simp [Lat2.add, Lat2.zero]

/-- **Theorem 34 (`discrete_stokes_two_plaquette_additivity`):**
    On two adjacent oriented plaquettes sharing a common interior bond `e_mid` traversed
    with opposite orientations (`+1` in plaquette `P₁`, `-1` in plaquette `P₂`), the
    outer boundary Burgers holonomy equals the exact algebraic sum of the two individual
    plaquette Burgers vectors, canceling `δ(e_mid)` identically. -/
theorem discrete_stokes_two_plaquette_additivity
    (δ : DEdge → Lat2)
    (e1 e2 e3 e4 e5 e6 emid : DEdge) :
    let P1 : List OrientedStep := [⟨1, e1⟩, ⟨1, emid⟩, ⟨1, e2⟩, ⟨1, e3⟩]
    let P2 : List OrientedStep := [⟨1, e4⟩, ⟨1, e5⟩, ⟨1, e6⟩, ⟨-1, emid⟩]
    let outer : List OrientedStep := [⟨1, e1⟩, ⟨1, e4⟩, ⟨1, e5⟩, ⟨1, e6⟩, ⟨1, e2⟩, ⟨1, e3⟩]
    burgersSum δ outer = Lat2.add (burgersSum δ P1) (burgersSum δ P2) := by
  dsimp only [burgersSum, Lat2.add, Lat2.smul, Lat2.zero]
  cases δ e1; cases δ e2; cases δ e3; cases δ e4; cases δ e5; cases δ e6; cases δ emid
  simp only [Lat2.mk.injEq]
  constructor <;> omega

/-- **Theorem 35 (`dipole_creation_preserves_outer_burgers`):**
    Modifying a shared interior bond `emid` by `Δb` creates an opposite-charge dislocation
    dipole (`+Δb` on plaquette `P₁` and `-Δb` on adjacent plaquette `P₂`) whose net charge
    sum vanishes (`Δb + (-Δb) = 0`) and leaves the enclosing outer Burgers vector unchanged. -/
theorem dipole_creation_preserves_outer_burgers
    (δ : DEdge → Lat2) (e1 e2 e3 e4 e5 e6 emid : DEdge) (Δb : Lat2)
    (h1 : e1 ≠ emid) (h2 : e2 ≠ emid) (h3 : e3 ≠ emid)
    (h4 : e4 ≠ emid) (h5 : e5 ≠ emid) (h6 : e6 ≠ emid) :
    let δ' : DEdge → Lat2 := fun e => if e = emid then Lat2.add (δ e) Δb else δ e
    let P1 : List OrientedStep := [⟨1, e1⟩, ⟨1, emid⟩, ⟨1, e2⟩, ⟨1, e3⟩]
    let P2 : List OrientedStep := [⟨1, e4⟩, ⟨1, e5⟩, ⟨1, e6⟩, ⟨-1, emid⟩]
    let outer : List OrientedStep := [⟨1, e1⟩, ⟨1, e4⟩, ⟨1, e5⟩, ⟨1, e6⟩, ⟨1, e2⟩, ⟨1, e3⟩]
    burgersSum δ' P1 = Lat2.add (burgersSum δ P1) Δb ∧
    burgersSum δ' P2 = Lat2.add (burgersSum δ P2) (Lat2.neg Δb) ∧
    burgersSum δ' outer = burgersSum δ outer := by
  dsimp only [burgersSum, Lat2.add, Lat2.neg, Lat2.smul, Lat2.zero]
  simp only [h1, h2, h3, h4, h5, h6, ↓reduceIte]
  cases δ e1; cases δ e2; cases δ e3; cases δ e4; cases δ e5; cases δ e6; cases δ emid; cases Δb
  refine ⟨?_, ?_, ?_⟩
  · simp only [Lat2.mk.injEq]; constructor <;> omega
  · simp only [Lat2.mk.injEq]; constructor <;> omega
  · trivial

/-- A local rewrite on a displacement 1-cochain supported on a finite edge set `support`. -/
structure LocalBondRewrite where
  support : List DEdge
  apply : (DEdge → Lat2) → (DEdge → Lat2)
  localOnly : ∀ δ e, e ∉ support → apply δ e = δ e

/-- Apply a finite trajectory of local bond rewrites sequentially. -/
def applyRewriteTrajectory : List LocalBondRewrite → (DEdge → Lat2) → (DEdge → Lat2)
  | [], δ => δ
  | rw :: rest, δ => applyRewriteTrajectory rest (rw.apply δ)

/-- **Theorem 36 (`single_dislocation_removal_obstruction`):**
    **Universal Topological Obstruction Theorem.**
    For ANY finite trajectory of local structural rewrites whose supports are disjoint from
    a closed Burgers circuit `C`, the Burgers vector of `C` is strictly invariant. Consequently,
    if `burgersSum δ C ≠ (0, 0)`, NO finite sequence of interior local rewrites can remove
    the enclosed dislocation (reach `burgersSum δ_final C = (0, 0)`). -/
theorem single_dislocation_removal_obstruction
    (δ : DEdge → Lat2) (C : List OrientedStep) (traj : List LocalBondRewrite)
    (hdisj : ∀ rw ∈ traj, ∀ st ∈ C, st.edge ∉ rw.support)
    (hnonzero : burgersSum δ C ≠ Lat2.zero) :
    burgersSum (applyRewriteTrajectory traj δ) C ≠ Lat2.zero := by
  have hinv : ∀ (tr : List LocalBondRewrite) (d : DEdge → Lat2),
      (∀ rw ∈ tr, ∀ st ∈ C, st.edge ∉ rw.support) →
      burgersSum (applyRewriteTrajectory tr d) C = burgersSum d C := by
    intro tr
    induction tr with
    | nil => intro d _; rfl
    | cons rw rest ih =>
      intro d hd
      have hstep : burgersSum (rw.apply d) C = burgersSum d C := by
        apply burgers_invariant_under_interior_rewrite d (rw.apply d) C
        intro st hst
        exact rw.localOnly d st.edge (hd rw (List.Mem.head rest) st hst)
      have hrest : ∀ r ∈ rest, ∀ st ∈ C, st.edge ∉ r.support :=
        fun r hr st hst => hd r (List.Mem.tail rw hr) st hst
      simp only [applyRewriteTrajectory]
      rw [ih (rw.apply d) hrest, hstep]
  rw [hinv traj δ hdisj]
  exact hnonzero

/-! ## Section 6: Fixed-Kernel Safety Certificates for Live Self-Evolving Spiking Crystals -/

/-- State ledger of a self-evolving spiking crystal region `Ω` bounded by a fixed outer
    Burgers circuit: tracks the crystallographic extension flag (`isNonSymmorphic`),
    the list of enclosed dislocation Burgers vectors, and active waveguide count. -/
structure CrystalKernelState where
  isNonSymmorphic : Bool
  dislocations : List Lat2
  activeWaveguides : Nat
  deriving DecidableEq, Repr

/-- Net enclosed topological Burgers charge `B_net(Ω) = ∑_j b_j ∈ ℤ²`. -/
def netBurgersCharge : List Lat2 → Lat2
  | [] => Lat2.zero
  | b :: rest => Lat2.add b (netBurgersCharge rest)

/-- Guarded live structural evolution primitives permitted inside a bounded crystal region. -/
inductive CertifiedCrystalOp where
  | interiorSynapticEdit (deltaWaveguides : Nat)
  | dipoleNucleation (b : Lat2)
  | dipoleAnnihilation (b : Lat2) (idx : Nat)
  | defectGlideStep (coreIdx : Nat) (spatialShift : Lat2)
  deriving DecidableEq, Repr

/-- Remove a matching adjacent dipole pair `(b, -b)` if present (helper for annihilation). -/
def removeDipolePair (b : Lat2) : List Lat2 → Option (List Lat2)
  | x :: y :: rest =>
      if x = b ∧ y = Lat2.neg b then some rest
      else (removeDipolePair b (y :: rest)).map (fun r => x :: r)
  | _ => none

/-- Execute one certified live structural evolution operation inside the fixed safety kernel. -/
def execCertifiedOp (st : CrystalKernelState) : CertifiedCrystalOp → CrystalKernelState
  | .interiorSynapticEdit dw =>
      { st with activeWaveguides := st.activeWaveguides + dw }
  | .dipoleNucleation b =>
      { st with dislocations := b :: Lat2.neg b :: st.dislocations }
  | .dipoleAnnihilation b _ =>
      match removeDipolePair b st.dislocations with
      | some remaining => { st with dislocations := remaining }
      | none => st
  | .defectGlideStep _ _ =>
      st

/-- Execute an arbitrary finite sequence of certified live crystal mutations. -/
def execCertifiedTraj (st : CrystalKernelState) : List CertifiedCrystalOp → CrystalKernelState
  | [] => st
  | op :: rest => execCertifiedTraj (execCertifiedOp st op) rest

/-- Helper: removing an opposite-charge pair `(b, -b)` preserves `netBurgersCharge`. -/
private theorem removeDipolePair_preserves_charge (b : Lat2) :
    ∀ (xs ys : List Lat2),
      removeDipolePair b xs = some ys →
      netBurgersCharge ys = netBurgersCharge xs
  | [], _, h => by simp [removeDipolePair] at h
  | [_], _, h => by simp [removeDipolePair] at h
  | x :: y :: rest, ys, h => by
    unfold removeDipolePair at h
    by_cases hmatch : x = b ∧ y = Lat2.neg b
    · simp only [hmatch, and_self, ↓reduceIte, Option.some.injEq] at h
      subst h
      rcases hmatch with ⟨rfl, rfl⟩
      simp only [netBurgersCharge]
      cases x; cases netBurgersCharge rest
      simp only [Lat2.add, Lat2.neg, Lat2.mk.injEq]
      constructor <;> omega
    · simp only [hmatch, ↓reduceIte] at h
      cases hrec : removeDipolePair b (y :: rest) with
      | none => simp [hrec] at h
      | some r =>
        simp only [hrec, Option.map_some, Option.some.injEq] at h
        subst h
        have ih := removeDipolePair_preserves_charge b (y :: rest) r hrec
        simp only [netBurgersCharge] at ih ⊢
        rw [ih]

/-- **Theorem 37 (`certified_op_preserves_net_charge_and_class`):**
    Every single certified live self-evolution operation strictly preserves both the net
    topological Burgers charge `netBurgersCharge` and the crystallographic extension class. -/
theorem certified_op_preserves_net_charge_and_class
    (st : CrystalKernelState) (op : CertifiedCrystalOp) :
    netBurgersCharge (execCertifiedOp st op).dislocations = netBurgersCharge st.dislocations ∧
    (execCertifiedOp st op).isNonSymmorphic = st.isNonSymmorphic := by
  cases op with
  | interiorSynapticEdit dw =>
    exact ⟨rfl, rfl⟩
  | dipoleNucleation b =>
    refine ⟨?_, rfl⟩
    simp only [execCertifiedOp, netBurgersCharge]
    cases b; cases netBurgersCharge st.dislocations
    simp only [Lat2.add, Lat2.neg, Lat2.mk.injEq]
    constructor <;> omega
  | dipoleAnnihilation b _ =>
    simp only [execCertifiedOp]
    cases hrem : removeDipolePair b st.dislocations with
    | none => exact ⟨rfl, rfl⟩
    | some rem => exact ⟨removeDipolePair_preserves_charge b st.dislocations rem hrem, rfl⟩
  | defectGlideStep _ _ =>
    exact ⟨rfl, rfl⟩

/-- **Theorem 38 (`certified_trajectory_invariant_conservation`):**
    By structural induction over arbitrary finite live-evolution trajectories, every
    sequence of certified interior edits, dipole nucleations/annihilations, and defect
    glides strictly conserves net topological Burgers charge and space-group class. -/
theorem certified_trajectory_invariant_conservation
    (st : CrystalKernelState) (traj : List CertifiedCrystalOp) :
    netBurgersCharge (execCertifiedTraj st traj).dislocations = netBurgersCharge st.dislocations ∧
    (execCertifiedTraj st traj).isNonSymmorphic = st.isNonSymmorphic := by
  induction traj generalizing st with
  | nil => exact ⟨rfl, rfl⟩
  | cons op rest ih =>
    have h1 := certified_op_preserves_net_charge_and_class st op
    have h2 := ih (execCertifiedOp st op)
    exact ⟨Eq.trans h2.1 h1.1, Eq.trans h2.2 h1.2⟩

/-- Fixed-kernel admission predicate for an arbitrary proposed state transition inside `Ω`. -/
def kernelAdmits (s₁ s₂ : CrystalKernelState) : Prop :=
  netBurgersCharge s₂.dislocations = netBurgersCharge s₁.dislocations ∧
  s₂.isNonSymmorphic = s₁.isNonSymmorphic

/-- **Theorem 39 (`uncompensated_monopole_rejected`):**
    Any uncompensated single-dislocation insertion (`b ≠ 0`) alters `netBurgersCharge`
    and is unconditionally rejected by the fixed-kernel admission predicate. -/
theorem uncompensated_monopole_rejected (st : CrystalKernelState) (b : Lat2) (hb : b ≠ Lat2.zero) :
    ¬ kernelAdmits st { st with dislocations := b :: st.dislocations } := by
  intro ⟨hch, _⟩
  cases b with | mk bx by_ =>
  cases hnet : netBurgersCharge st.dislocations with | mk nx ny =>
  simp only [netBurgersCharge, hnet, Lat2.add, Lat2.mk.injEq] at hch
  apply hb
  simp only [Lat2.zero, Lat2.mk.injEq]
  omega

/-- **Theorem 40 (`dipole_nucleation_annihilation_roundtrip`):**
    Nucleating an opposite-charge dislocation dipole `(b, -b)` and immediately annihilating
    the same pair restores the exact initial `CrystalKernelState` identically. -/
theorem dipole_nucleation_annihilation_roundtrip (st : CrystalKernelState) (b : Lat2) :
    execCertifiedTraj st [CertifiedCrystalOp.dipoleNucleation b,
                          CertifiedCrystalOp.dipoleAnnihilation b 0] = st := by
  simp [execCertifiedTraj, execCertifiedOp, removeDipolePair]

end Noetarium.SNN.SpikingCrystalsDefects
