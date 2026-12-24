/-!
# Noetarium.CFSEOS.HigherGaugeFactorization

Machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only) Lean 4.36.0
formalization of **Higher Gauge Theory for Heterogeneous Context-Fibered Evidence**:

1. **Crossed Modules `(H_2g --∂--> G, α)` & Strict 2-Group Equivalence:**
   - Abstract group axioms and arbitrary finite/infinite crossed modules obeying
     equivariance (`∂(α_g(h)) = g · ∂(h) · g⁻¹`) and the Peiffer identity
     (`α_{∂(h)}(h') = h · h' · h⁻¹`).
   - Universal structural proofs: `ker(∂)` is strictly central and Abelian in `H_2g`,
     `im(∂)` is normal in `G`, and `im(∂)` acts trivially on `ker(∂)` so `A = ker(∂)`
     inherits a canonical `Q = G / im(∂)`-module structure.
   - Constructive equivalence with strict 2-groups (Brown--Spencer; Baez--Lauda):
     vertical and horizontal 2-morphism composition, exact **Eckmann--Hilton /
     Middle-Four Interchange Law** derived from Peiffer, converse derivation of
     Peiffer from interchange, and Eckmann--Hilton commutativity on identity 2-loops.
   - Direct-product crossed-module functor `cmProd` preserving all crossed-module axioms.

2. **Discrete 2-Connections, Fake-Flatness, 1-Gauge & 2-Gauge Covariance, and 2-Group Bianchi Identity:**
   - Simplicial triangle fake-curvature `fc(g₀₁, g₁₂, g₀₂; h₀₁₂) = ∂(h₀₁₂) g₀₁ g₁₂ g₀₂⁻¹`
     and non-Abelian tetrahedral 3-curvature `δ_α = h₀₁₃ · α_{g₀₁}(h₁₂₃) · h₀₁₂⁻¹ · h₀₂₃⁻¹`.
   - Exact off-shell **Vertex 1-Gauge Covariance** and **Edge 2-Gauge (Thin-Homotopy /
     Surface Re-Whiskering) Covariance** preserving fake-flatness identically.
   - Universal **Discrete Non-Abelian 2-Group Bianchi Identity** (`∂(δ_α) = 1_G`),
     forcing every fake-flat tetrahedral 3-cell defect into the central kernel `A = ker(∂)`.
   - Exact **1-Gauge Covariance** (`δ_α' = α_{v₀}(δ_α)`) and **Strict Edge 2-Gauge Invariance**
     (`δ_α' = δ_α` identically!) of the tetrahedral 3-cell defect on fake-flat 3-simplices.
   - Constructive witness showing naive un-whiskered edge updates break fake-flatness.

3. **Postnikov `H³(Q, A)` Classification, Mac Lane--Whitehead 3-Cocycle & Finite Witnesses:**
   - Universal proof that the Mac Lane--Whitehead Postnikov 3-cochain `κ : Q³ → A`
     built from any section `(s, f)` of any crossed module lies in `ker(∂)` and obeys
     the exact inhomogeneous **3-Cocycle Identity** (`δ³ κ = 1`) in `Z³(Q, A)`.
   - Proof that changing the 2-cochain lift `f ↦ a · f` shifts `κ` strictly by a
     3-coboundary `δ² a ∈ B³(Q, A)`, making `[κ] ∈ H³(Q, A)` canonical.
   - Concrete finite crossed-module instances verified completely:
     - `cmZ4Twist`: `(ℤ/4 --2--> ℤ/4, α_g(h) = (-1)^g h)` with proved non-coboundary
       Postnikov class `[κ] ≠ 0 ∈ H³(ℤ/2, ℤ/2)` (checked over ALL 2-cochains `b : (ℤ/2)² → A`);
     - `cmZ4Triv`: `(ℤ/4 --2--> ℤ/4, α_g(h) = h)` with vanishing Postnikov class `[κ] = 0`;
     - `cmS3Inner`: non-Abelian inner crossed module `(S₃ --id--> S₃, conj)`;
     - `cmS3NormalZ3`: non-Abelian normal-subgroup crossed module `(A₃ ↪ S₃, conj)`;
     - `cmQ8Inner` & `cmQ8CentralV4`: non-Abelian quaternion crossed modules `(Q₈ → Q₈)`
       and `(Q₈ → V₄)` with nontrivial central kernel `Z(Q₈) = {±1} ≅ ℤ/2`;
     - `cmProd cmZ4Twist cmS3Inner`: strictly non-Abelian crossed module with non-vanishing
       Postnikov 3-cocycle obstruction.

4. **Discrete Causal Factorization Algebras & Postnikov Gluing Obstruction:**
   - Finite causal sites `(Fin n, ≺)`, causal convexity, causal diamonds, spacelike
     disjointness, and Benini--Perin--Schenkel time-orderable disjoint patch pairs.
   - Discrete causal prefactorization algebras of 2-gauge-invariant local observables
     with exact associativity, unitality, Einstein spacelike commutativity, and
     1-gauge and edge 2-gauge equivariance.
   - Constructive **Postnikov Factorization Gluing Obstruction Theorem**: on the 3-simplex
     over `cmZ4Twist`, all four boundary face patches carry compatible fake-flat local
     2-connections agreeing on every shared edge, yet NO defect-free global bulk
     2-connection (even modulo arbitrary edge 2-gauge transformations!) exists, while
     the untwisted/trivial-action model glues with zero residual.
-/

namespace Noetarium.CFSEOS.HigherGaugeFactorization

/-! ## Section 1: Abstract Groups, Crossed Modules & Strict 2-Groups -/

section CrossedModulesAnd2Groups

/-- Abstract group structure `(α, mul, one, inv)` in pure `Init`. -/
structure Grp (α : Type) where
  mul : α → α → α
  one : α
  inv : α → α
  mul_assoc : ∀ a b c : α, mul (mul a b) c = mul a (mul b c)
  one_mul : ∀ a : α, mul one a = a
  mul_one : ∀ a : α, mul a one = a
  inv_mul_cancel : ∀ a : α, mul (inv a) a = one
  mul_inv_cancel : ∀ a : α, mul a (inv a) = one

theorem grp_cancel_left {α : Type} (G : Grp α) {a b c : α}
    (h : G.mul a b = G.mul a c) : b = c := by
  have h1 : G.mul (G.inv a) (G.mul a b) = G.mul (G.inv a) (G.mul a c) :=
    congrArg (G.mul (G.inv a)) h
  rw [← G.mul_assoc, ← G.mul_assoc, G.inv_mul_cancel, G.one_mul, G.one_mul] at h1
  exact h1

theorem grp_cancel_right {α : Type} (G : Grp α) {a b c : α}
    (h : G.mul a c = G.mul b c) : a = b := by
  have h1 : G.mul (G.mul a c) (G.inv c) = G.mul (G.mul b c) (G.inv c) :=
    congrArg (fun x => G.mul x (G.inv c)) h
  rw [G.mul_assoc, G.mul_assoc, G.mul_inv_cancel, G.mul_one, G.mul_one] at h1
  exact h1

theorem grp_eq_inv_of_mul_eq_one {α : Type} (G : Grp α) {a b : α}
    (h : G.mul a b = G.one) : b = G.inv a := by
  apply grp_cancel_left G (a := a)
  rw [h, G.mul_inv_cancel]

theorem grp_inv_one {α : Type} (G : Grp α) : G.inv G.one = G.one := by
  symm
  exact grp_eq_inv_of_mul_eq_one G (G.one_mul G.one)

theorem grp_inv_inv {α : Type} (G : Grp α) (a : α) : G.inv (G.inv a) = a := by
  symm
  exact grp_eq_inv_of_mul_eq_one G (G.inv_mul_cancel a)

theorem grp_mul_inv_rev {α : Type} (G : Grp α) (a b : α) :
    G.inv (G.mul a b) = G.mul (G.inv b) (G.inv a) := by
  symm
  apply grp_eq_inv_of_mul_eq_one G
  rw [G.mul_assoc, ← G.mul_assoc b (G.inv b), G.mul_inv_cancel, G.one_mul, G.mul_inv_cancel]

/-- A Whitehead **Crossed Module** `(H_2g --∂--> G, α)`:
    two groups `H_2g` and `G`, a boundary homomorphism `bdry : H_2g → G`, and a left
    automorphism action `act : G → H_2g → H_2g` satisfying Equivariance (CM1) and
    the Peiffer Identity (CM2). -/
structure CrossedModule (H G : Type) where
  grpH : Grp H
  grpG : Grp G
  bdry : H → G
  act  : G → H → H
  bdry_mul : ∀ h1 h2 : H, bdry (grpH.mul h1 h2) = grpG.mul (bdry h1) (bdry h2)
  act_one : ∀ h : H, act grpG.one h = h
  act_mul_g : ∀ g1 g2 : G, ∀ h : H, act (grpG.mul g1 g2) h = act g1 (act g2 h)
  act_mul_h : ∀ g : G, ∀ h1 h2 : H, act g (grpH.mul h1 h2) = grpH.mul (act g h1) (act g h2)
  equivariance : ∀ g : G, ∀ h : H,
    bdry (act g h) = grpG.mul (grpG.mul g (bdry h)) (grpG.inv g)
  peiffer : ∀ h h' : H,
    act (bdry h) h' = grpH.mul (grpH.mul h h') (grpH.inv h)

/-- **Theorem 1.1 (Boundary Homomorphism Preserves Identity and Inverses):** -/
theorem cm_bdry_one {H G : Type} (M : CrossedModule H G) :
    M.bdry M.grpH.one = M.grpG.one := by
  have h := M.bdry_mul M.grpH.one M.grpH.one
  rw [M.grpH.one_mul] at h
  have h2 : M.grpG.mul (M.bdry M.grpH.one) M.grpG.one =
            M.grpG.mul (M.bdry M.grpH.one) (M.bdry M.grpH.one) := by
    rw [M.grpG.mul_one]; exact h
  exact (grp_cancel_left M.grpG h2).symm

theorem cm_bdry_inv {H G : Type} (M : CrossedModule H G) (h : H) :
    M.bdry (M.grpH.inv h) = M.grpG.inv (M.bdry h) := by
  apply grp_eq_inv_of_mul_eq_one M.grpG
  rw [← M.bdry_mul, M.grpH.mul_inv_cancel, cm_bdry_one]

theorem cm_act_one_h {H G : Type} (M : CrossedModule H G) (g : G) :
    M.act g M.grpH.one = M.grpH.one := by
  have h := M.act_mul_h g M.grpH.one M.grpH.one
  rw [M.grpH.one_mul] at h
  have h2 : M.grpH.mul (M.act g M.grpH.one) M.grpH.one =
            M.grpH.mul (M.act g M.grpH.one) (M.act g M.grpH.one) := by
    rw [M.grpH.mul_one]; exact h
  exact (grp_cancel_left M.grpH h2).symm

theorem cm_act_inv_h {H G : Type} (M : CrossedModule H G) (g : G) (h : H) :
    M.act g (M.grpH.inv h) = M.grpH.inv (M.act g h) := by
  apply grp_eq_inv_of_mul_eq_one M.grpH
  rw [← M.act_mul_h, M.grpH.mul_inv_cancel, cm_act_one_h]

/-- Predicate characterizing the kernel `A = ker(∂) ⊆ H_2g`. -/
def InKer {H G : Type} (M : CrossedModule H G) (a : H) : Prop :=
  M.bdry a = M.grpG.one

/-- Predicate characterizing the image `im(∂) ⊆ G`. -/
def InIm {H G : Type} (M : CrossedModule H G) (g : G) : Prop :=
  ∃ h : H, M.bdry h = g

/-- **Theorem 1.2 (Centrality of `ker(∂)` in Every Crossed Module):**
    For every `a ∈ ker(∂)` and every `h ∈ H_2g`, `a · h = h · a`.
    In particular `A = ker(∂) ⊆ Z(H_2g)` is ALWAYS an Abelian central subgroup. -/
theorem cm_ker_central {H G : Type} (M : CrossedModule H G) {a : H}
    (ha : InKer M a) (h : H) :
    M.grpH.mul a h = M.grpH.mul h a := by
  have hp := M.peiffer a h
  unfold InKer at ha
  rw [ha, M.act_one] at hp
  have hmul := congrArg (fun x => M.grpH.mul x a) hp.symm
  rw [M.grpH.mul_assoc, M.grpH.inv_mul_cancel, M.grpH.mul_one] at hmul
  exact hmul

/-- **Theorem 1.3 (Kernel `A = ker(∂)` Is a Canonical `Q = G / im(∂)`-Module):**
    `ker(∂)` is closed under multiplication, inversion, and the `G`-action `α`,
    and every element of `im(∂)` acts trivially on `ker(∂)`. -/
theorem cm_ker_module_structure {H G : Type} (M : CrossedModule H G) :
    (InKer M M.grpH.one) ∧
    (∀ a b : H, InKer M a → InKer M b → InKer M (M.grpH.mul a b)) ∧
    (∀ a : H, InKer M a → InKer M (M.grpH.inv a)) ∧
    (∀ g : G, ∀ a : H, InKer M a → InKer M (M.act g a)) ∧
    (∀ h a : H, InKer M a → M.act (M.bdry h) a = a) := by
  refine ⟨cm_bdry_one M, ?_, ?_, ?_, ?_⟩
  · intro a b ha hb
    unfold InKer at *
    rw [M.bdry_mul, ha, hb, M.grpG.one_mul]
  · intro a ha
    unfold InKer at *
    rw [cm_bdry_inv, ha, grp_inv_one]
  · intro g a ha
    unfold InKer at *
    rw [M.equivariance, ha, M.grpG.mul_one, M.grpG.mul_inv_cancel]
  · intro h a ha
    rw [M.peiffer, ← cm_ker_central M ha h, M.grpH.mul_assoc, M.grpH.mul_inv_cancel, M.grpH.mul_one]

/-- **Theorem 1.4 (Normality of `im(∂)` in `G`):**
    For every `g ∈ G` and `x ∈ im(∂)`, `g · x · g⁻¹ ∈ im(∂)`. -/
theorem cm_im_normal {H G : Type} (M : CrossedModule H G) (g : G) {x : G}
    (hx : InIm M x) :
    InIm M (M.grpG.mul (M.grpG.mul g x) (M.grpG.inv g)) := by
  rcases hx with ⟨h, rfl⟩
  exact ⟨M.act g h, M.equivariance g h⟩

/-! ### Strict 2-Group Constructed From a Crossed Module (Brown--Spencer; Baez--Lauda) -/

/-- A 2-morphism in the strict 2-group associated to `(H_2g --∂--> G, α)`:
    pair `(src, cell) ∈ G × H_2g` representing `src ⇒ ∂(cell) · src`. -/
structure TwoMor (H G : Type) where
  src  : G
  cell : H
  deriving DecidableEq, Repr

/-- Target 1-morphism `tgt(g, h) = ∂(h) · g`. -/
def twoTgt {H G : Type} (M : CrossedModule H G) (u : TwoMor H G) : G :=
  M.grpG.mul (M.bdry u.cell) u.src

/-- Identity 2-morphism `id_g = (g, 1_H) : g ⇒ g`. -/
def twoId {H G : Type} (M : CrossedModule H G) (g : G) : TwoMor H G :=
  ⟨g, M.grpH.one⟩

/-- Vertical composition `u₂ ∘_v u₁` of composable 2-morphisms (`u₂.src = twoTgt M u₁`):
    `(g₁, h₂ · h₁) : g₁ ⇒ ∂(h₂) ∂(h₁) g₁`. -/
def twoVComp {H G : Type} (M : CrossedModule H G) (u2 u1 : TwoMor H G) : TwoMor H G :=
  ⟨u1.src, M.grpH.mul u2.cell u1.cell⟩

/-- Horizontal composition `u ∘_h v` in the semidirect product `G ⋉_α H_2g`:
    `(g₁ · g₂, h₁ · α_{g₁}(h₂))`. -/
def twoHComp {H G : Type} (M : CrossedModule H G) (u v : TwoMor H G) : TwoMor H G :=
  ⟨M.grpG.mul u.src v.src, M.grpH.mul u.cell (M.act u.src v.cell)⟩

/-- **Theorem 1.5 (Functoriality of Vertical and Horizontal Target Maps):** -/
theorem strict2grp_vcomp_hcomp_tgt {H G : Type} (M : CrossedModule H G)
    (u1 u2 v : TwoMor H G) (hcomp : u2.src = twoTgt M u1) :
    twoTgt M (twoVComp M u2 u1) = twoTgt M u2 ∧
    twoTgt M (twoHComp M u1 v) = M.grpG.mul (twoTgt M u1) (twoTgt M v) := by
  constructor
  · unfold twoTgt twoVComp at *
    rw [M.bdry_mul, M.grpG.mul_assoc, ← hcomp]
  · unfold twoTgt twoHComp
    rw [M.bdry_mul, M.equivariance]
    calc
      M.grpG.mul (M.grpG.mul (M.bdry u1.cell) (M.grpG.mul (M.grpG.mul u1.src (M.bdry v.cell)) (M.grpG.inv u1.src)))
        (M.grpG.mul u1.src v.src)
          = M.grpG.mul (M.bdry u1.cell)
              (M.grpG.mul (M.grpG.mul (M.grpG.mul u1.src (M.bdry v.cell)) (M.grpG.inv u1.src))
                (M.grpG.mul u1.src v.src)) := M.grpG.mul_assoc _ _ _
      _ = M.grpG.mul (M.bdry u1.cell)
              (M.grpG.mul (M.grpG.mul u1.src (M.bdry v.cell))
                (M.grpG.mul (M.grpG.inv u1.src) (M.grpG.mul u1.src v.src))) := by
            rw [M.grpG.mul_assoc (M.grpG.mul u1.src (M.bdry v.cell))]
      _ = M.grpG.mul (M.bdry u1.cell)
              (M.grpG.mul (M.grpG.mul u1.src (M.bdry v.cell)) v.src) := by
            rw [← M.grpG.mul_assoc (M.grpG.inv u1.src) u1.src v.src, M.grpG.inv_mul_cancel, M.grpG.one_mul]
      _ = M.grpG.mul (M.grpG.mul (M.bdry u1.cell) u1.src) (M.grpG.mul (M.bdry v.cell) v.src) := by
            rw [M.grpG.mul_assoc u1.src (M.bdry v.cell) v.src, ← M.grpG.mul_assoc (M.bdry u1.cell) u1.src]

/-- **Theorem 1.6 (Associativity of Vertical and Horizontal 2-Morphism Composition):** -/
theorem strict2grp_vcomp_hcomp_assoc {H G : Type} (M : CrossedModule H G)
    (u v w : TwoMor H G) :
    twoVComp M (twoVComp M u v) w = twoVComp M u (twoVComp M v w) ∧
    twoHComp M (twoHComp M u v) w = twoHComp M u (twoHComp M v w) := by
  constructor
  · unfold twoVComp
    rw [M.grpH.mul_assoc]
  · unfold twoHComp
    simp only [TwoMor.mk.injEq]
    constructor
    · exact M.grpG.mul_assoc u.src v.src w.src
    · rw [M.act_mul_h, M.act_mul_g, M.grpH.mul_assoc]

/-- **Theorem 1.7 (Middle-Four Interchange Law of a Strict 2-Group):**
    For EVERY crossed module `(H_2g --∂--> G, α)` and ANY four vertically composable
    2-morphisms `u₁ ⇒ u₂` (`u2.src = ∂(u1.cell) · u1.src`) and `v₁ ⇒ v₂`,
    horizontal and vertical composition obey the exact interchange law:
    `(u₂ ∘_v u₁) ∘_h (v₂ ∘_v v₁) = (u₂ ∘_h v₂) ∘_v (u₁ ∘_h v₁)`. -/
theorem strict2grp_interchange_law {H G : Type} (M : CrossedModule H G)
    (u1 u2 v1 v2 : TwoMor H G)
    (hu : u2.src = twoTgt M u1) :
    twoHComp M (twoVComp M u2 u1) (twoVComp M v2 v1) =
    twoVComp M (twoHComp M u2 v2) (twoHComp M u1 v1) := by
  unfold twoHComp twoVComp twoTgt at *
  congr 1
  rw [hu, M.act_mul_h, M.act_mul_g, M.peiffer]
  calc
    M.grpH.mul (M.grpH.mul u2.cell u1.cell) (M.grpH.mul (M.act u1.src v2.cell) (M.act u1.src v1.cell))
        = M.grpH.mul u2.cell (M.grpH.mul u1.cell (M.grpH.mul (M.act u1.src v2.cell) (M.act u1.src v1.cell))) :=
          M.grpH.mul_assoc _ _ _
    _ = M.grpH.mul u2.cell (M.grpH.mul (M.grpH.mul u1.cell (M.act u1.src v2.cell)) (M.act u1.src v1.cell)) := by
          rw [← M.grpH.mul_assoc u1.cell]
    _ = M.grpH.mul u2.cell
          (M.grpH.mul (M.grpH.mul (M.grpH.mul (M.grpH.mul u1.cell (M.act u1.src v2.cell)) (M.grpH.inv u1.cell)) u1.cell)
            (M.act u1.src v1.cell)) := by
          rw [M.grpH.mul_assoc (M.grpH.mul u1.cell (M.act u1.src v2.cell)) (M.grpH.inv u1.cell) u1.cell,
              M.grpH.inv_mul_cancel, M.grpH.mul_one]
    _ = M.grpH.mul (M.grpH.mul u2.cell (M.grpH.mul (M.grpH.mul u1.cell (M.act u1.src v2.cell)) (M.grpH.inv u1.cell)))
          (M.grpH.mul u1.cell (M.act u1.src v1.cell)) := by
          rw [M.grpH.mul_assoc (M.grpH.mul (M.grpH.mul u1.cell (M.act u1.src v2.cell)) (M.grpH.inv u1.cell)),
              ← M.grpH.mul_assoc u2.cell]

/-- **Theorem 1.8 (Converse: Middle-Four Interchange Forces the Peiffer Identity):**
    For any pre-crossed module (`bdry`, `act` satisfying homomorphism and action laws),
    requiring the interchange law for all 2-morphisms forces the exact Peiffer identity
    `α_{∂(h)}(h') = h · h' · h⁻¹`. -/
theorem peiffer_from_interchange {H G : Type} (grpH : Grp H) (grpG : Grp G)
    (bdry : H → G) (act : G → H → H)
    (act_one : ∀ h : H, act grpG.one h = h)
    (hInter : ∀ (h1 h2 h1' h2' : H) (g1 : G),
      grpH.mul (grpH.mul h2 h1) (act g1 (grpH.mul h2' h1')) =
      grpH.mul (grpH.mul h2 (act (grpG.mul (bdry h1) g1) h2')) (grpH.mul h1 (act g1 h1'))) :
    ∀ h h' : H, act (bdry h) h' = grpH.mul (grpH.mul h h') (grpH.inv h) := by
  intro h h'
  have hi := hInter h grpH.one grpH.one h' grpG.one
  rw [grpH.one_mul, grpH.mul_one, grpH.one_mul, grpG.mul_one, act_one, act_one, grpH.mul_one] at hi
  have hmul := congrArg (fun x => grpH.mul x (grpH.inv h)) hi.symm
  rw [grpH.mul_assoc, grpH.mul_inv_cancel, grpH.mul_one] at hmul
  exact hmul

/-- **Theorem 1.9 (Eckmann--Hilton Commutativity on Identity 2-Endomorphisms):**
    On 2-cells `u = (1_G, a), v = (1_G, b)` with `a ∈ ker(∂)`, horizontal and vertical
    composition coincide and commute (`u ∘_h v = u ∘_v v = v ∘_v u`). -/
theorem eckmann_hilton_kernel_comm {H G : Type} (M : CrossedModule H G)
    (a b : H) (ha : InKer M a) :
    let u : TwoMor H G := ⟨M.grpG.one, a⟩
    let v : TwoMor H G := ⟨M.grpG.one, b⟩
    twoHComp M u v = twoVComp M u v ∧
    twoVComp M u v = twoVComp M v u := by
  dsimp only
  unfold twoHComp twoVComp
  constructor
  · congr 1
    · exact M.grpG.one_mul M.grpG.one
    · rw [M.act_one]
  · congr 1
    exact cm_ker_central M ha b

/-- Direct product of two groups `G₁ × G₂`. -/
def grpProd {A B : Type} (G1 : Grp A) (G2 : Grp B) : Grp (A × B) where
  mul := fun x y => (G1.mul x.1 y.1, G2.mul x.2 y.2)
  one := (G1.one, G2.one)
  inv := fun x => (G1.inv x.1, G2.inv x.2)
  mul_assoc := fun a b c => by simp [G1.mul_assoc, G2.mul_assoc]
  one_mul := fun a => by simp [G1.one_mul, G2.one_mul]
  mul_one := fun a => by simp [G1.mul_one, G2.mul_one]
  inv_mul_cancel := fun a => by simp [G1.inv_mul_cancel, G2.inv_mul_cancel]
  mul_inv_cancel := fun a => by simp [G1.mul_inv_cancel, G2.mul_inv_cancel]

/-- **Theorem 1.10 (Direct Product Crossed-Module Functor):**
    The Cartesian product `M₁ × M₂` of any two crossed modules is a crossed module. -/
def cmProd {H1 G1 H2 G2 : Type} (M1 : CrossedModule H1 G1) (M2 : CrossedModule H2 G2) :
    CrossedModule (H1 × H2) (G1 × G2) where
  grpH := grpProd M1.grpH M2.grpH
  grpG := grpProd M1.grpG M2.grpG
  bdry := fun h => (M1.bdry h.1, M2.bdry h.2)
  act := fun g h => (M1.act g.1 h.1, M2.act g.2 h.2)
  bdry_mul := fun h1 h2 => by simp [grpProd, M1.bdry_mul, M2.bdry_mul]
  act_one := fun h => by simp [grpProd, M1.act_one, M2.act_one]
  act_mul_g := fun g1 g2 h => by simp [grpProd, M1.act_mul_g, M2.act_mul_g]
  act_mul_h := fun g h1 h2 => by simp [grpProd, M1.act_mul_h, M2.act_mul_h]
  equivariance := fun g h => by simp [grpProd, M1.equivariance, M2.equivariance]
  peiffer := fun h h' => by simp [grpProd, M1.peiffer, M2.peiffer]

end CrossedModulesAnd2Groups

/-! ## Section 2: Discrete 2-Connections, Fake-Flatness, 1-Gauge & 2-Gauge Covariance, and Bianchi Identity -/

section DiscreteHigherGaugeTheory

/-- Triangle fake-curvature anchored at base vertex `0`:
    `fc(g₀₁, g₁₂, g₀₂; h₀₁₂) = ∂(h₀₁₂) · g₀₁ · g₁₂ · g₀₂⁻¹ ∈ G`. -/
def triFakeCurv {H G : Type} (M : CrossedModule H G) (g01 g12 g02 : G) (h012 : H) : G :=
  M.grpG.mul (M.grpG.mul (M.grpG.mul (M.bdry h012) g01) g12) (M.grpG.inv g02)

/-- Fake-flatness predicate on an oriented triangle `(0, 1, 2)`:
    `∂(h₀₁₂) · g₀₁ · g₁₂ · g₀₂⁻¹ = 1_G`. -/
def IsFakeFlatTri {H G : Type} (M : CrossedModule H G) (g01 g12 g02 : G) (h012 : H) : Prop :=
  triFakeCurv M g01 g12 g02 h012 = M.grpG.one

/-- Equivalent characterization of fake-flatness: `∂(h₀₁₂) · (g₀₁ · g₁₂) = g₀₂`. -/
theorem fakeFlat_iff_bdry_mul {H G : Type} (M : CrossedModule H G)
    (g01 g12 g02 : G) (h012 : H) :
    IsFakeFlatTri M g01 g12 g02 h012 ↔
    M.grpG.mul (M.bdry h012) (M.grpG.mul g01 g12) = g02 := by
  unfold IsFakeFlatTri triFakeCurv
  constructor
  · intro h
    have h1 := congrArg (fun x => M.grpG.mul x g02) h
    rw [M.grpG.mul_assoc, M.grpG.inv_mul_cancel, M.grpG.mul_one, M.grpG.one_mul,
        M.grpG.mul_assoc (M.bdry h012) g01 g12] at h1
    exact h1
  · intro h
    rw [M.grpG.mul_assoc (M.bdry h012) g01 g12, h, M.grpG.mul_inv_cancel]

/-- Equivalent characterization: `∂(h₀₁₂) = g₀₂ · g₁₂⁻¹ · g₀₁⁻¹`. -/
theorem fakeFlat_bdry_eq {H G : Type} (M : CrossedModule H G)
    {g01 g12 g02 : G} {h012 : H} (hff : IsFakeFlatTri M g01 g12 g02 h012) :
    M.bdry h012 = M.grpG.mul (M.grpG.mul g02 (M.grpG.inv g12)) (M.grpG.inv g01) := by
  have h1 := (fakeFlat_iff_bdry_mul M g01 g12 g02 h012).mp hff
  have h2 := congrArg (fun x => M.grpG.mul x (M.grpG.inv (M.grpG.mul g01 g12))) h1
  rw [M.grpG.mul_assoc, M.grpG.mul_inv_cancel, M.grpG.mul_one, grp_mul_inv_rev, ← M.grpG.mul_assoc] at h2
  exact h2

/-- Vertex 1-gauge transformation of an edge holonomy: `g_{ij}' = v_i · g_{ij} · v_j⁻¹`. -/
def gauge1Edge {H G : Type} (M : CrossedModule H G) (vi vj gij : G) : G :=
  M.grpG.mul (M.grpG.mul vi gij) (M.grpG.inv vj)

/-- Vertex 1-gauge transformation of a face 2-holonomy anchored at `i`: `h_{ijk}' = α_{v_i}(h_{ijk})`. -/
def gauge1Face {H G : Type} (M : CrossedModule H G) (vi : G) (hijk : H) : H :=
  M.act vi hijk

/-- **Theorem 2.1 (Off-Shell Vertex 1-Gauge Covariance & Invariance of Fake-Flatness):**
    Under arbitrary vertex 1-gauge parameters `(v₀, v₁, v₂) ∈ G³`, the triangle
    fake-curvature transforms by conjugation `v₀ · fc · v₀⁻¹`, preserving fake-flatness
    strictly. -/
theorem fakeFlat_1gauge_covariant {H G : Type} (M : CrossedModule H G)
    (v0 v1 v2 g01 g12 g02 : G) (h012 : H) :
    triFakeCurv M (gauge1Edge M v0 v1 g01) (gauge1Edge M v1 v2 g12) (gauge1Edge M v0 v2 g02)
      (gauge1Face M v0 h012) =
    M.grpG.mul (M.grpG.mul v0 (triFakeCurv M g01 g12 g02 h012)) (M.grpG.inv v0) := by
  unfold triFakeCurv gauge1Edge gauge1Face
  rw [M.equivariance, grp_mul_inv_rev, grp_mul_inv_rev, grp_inv_inv]
  have hcancel : ∀ a b c : G,
      M.grpG.mul (M.grpG.mul a (M.grpG.inv b)) (M.grpG.mul b c) = M.grpG.mul a c := by
    intro a b c
    rw [M.grpG.mul_assoc a (M.grpG.inv b), ← M.grpG.mul_assoc (M.grpG.inv b) b c,
        M.grpG.inv_mul_cancel, M.grpG.one_mul]
  have step1 :
      M.grpG.mul (M.grpG.mul (M.grpG.mul v0 (M.bdry h012)) (M.grpG.inv v0))
        (M.grpG.mul (M.grpG.mul v0 g01) (M.grpG.inv v1)) =
      M.grpG.mul (M.grpG.mul (M.grpG.mul v0 (M.bdry h012)) g01) (M.grpG.inv v1) := by
    rw [M.grpG.mul_assoc v0 g01 (M.grpG.inv v1), hcancel, ← M.grpG.mul_assoc]
  have step2 :
      M.grpG.mul (M.grpG.mul (M.grpG.mul (M.grpG.mul v0 (M.bdry h012)) g01) (M.grpG.inv v1))
        (M.grpG.mul (M.grpG.mul v1 g12) (M.grpG.inv v2)) =
      M.grpG.mul (M.grpG.mul (M.grpG.mul (M.grpG.mul v0 (M.bdry h012)) g01) g12) (M.grpG.inv v2) := by
    rw [M.grpG.mul_assoc v1 g12 (M.grpG.inv v2), hcancel, ← M.grpG.mul_assoc]
  rw [step1, step2, hcancel]
  repeat rw [M.grpG.mul_assoc]

theorem fakeFlat_1gauge_invariant {H G : Type} (M : CrossedModule H G)
    (v0 v1 v2 g01 g12 g02 : G) (h012 : H)
    (hff : IsFakeFlatTri M g01 g12 g02 h012) :
    IsFakeFlatTri M (gauge1Edge M v0 v1 g01) (gauge1Edge M v1 v2 g12)
      (gauge1Edge M v0 v2 g02) (gauge1Face M v0 h012) := by
  unfold IsFakeFlatTri at *
  rw [fakeFlat_1gauge_covariant, hff, M.grpG.mul_one, M.grpG.mul_inv_cancel]

/-- Edge 2-gauge transformation (thin-homotopy / surface re-whiskering) on edge `(i,j)`:
    `g_{ij}' = ∂(η_{ij}) · g_{ij}`. -/
def gauge2Edge {H G : Type} (M : CrossedModule H G) (eta : H) (gij : G) : G :=
  M.grpG.mul (M.bdry eta) gij

/-- Edge 2-gauge transformation on triangle `(i,j,k)` anchored at `i`:
    `h_{ijk}' = η_{ik} · h_{ijk} · α_{g_{ij}}(η_{jk}⁻¹) · η_{ij}⁻¹`. -/
def gauge2Face {H G : Type} (M : CrossedModule H G)
    (gij : G) (eta_ij eta_jk eta_ik hijk : H) : H :=
  M.grpH.mul (M.grpH.mul (M.grpH.mul eta_ik hijk) (M.act gij (M.grpH.inv eta_jk))) (M.grpH.inv eta_ij)

/-- **Theorem 2.2 (Off-Shell Edge 2-Gauge Covariance & Strict Invariance of Fake-Flatness):**
    Under ANY edge 2-gauge parameters `(η₀₁, η₁₂, η₀₂) ∈ H_2g³`, the triangle
    fake-curvature conjugates by `∂(η₀₂)`, preserving fake-flatness strictly. -/
theorem fakeFlat_2gauge_covariant {H G : Type} (M : CrossedModule H G)
    (g01 g12 g02 : G) (h012 eta01 eta12 eta02 : H) :
    triFakeCurv M (gauge2Edge M eta01 g01) (gauge2Edge M eta12 g12) (gauge2Edge M eta02 g02)
      (gauge2Face M g01 eta01 eta12 eta02 h012) =
    M.grpG.mul (M.grpG.mul (M.bdry eta02) (triFakeCurv M g01 g12 g02 h012)) (M.grpG.inv (M.bdry eta02)) := by
  unfold triFakeCurv gauge2Edge gauge2Face
  rw [M.bdry_mul, M.bdry_mul, M.bdry_mul, M.equivariance, cm_bdry_inv, cm_bdry_inv, grp_mul_inv_rev]
  have hcancel : ∀ a b c : G,
      M.grpG.mul (M.grpG.mul a (M.grpG.inv b)) (M.grpG.mul b c) = M.grpG.mul a c := by
    intro a b c
    rw [M.grpG.mul_assoc a (M.grpG.inv b), ← M.grpG.mul_assoc (M.grpG.inv b) b c,
        M.grpG.inv_mul_cancel, M.grpG.one_mul]
  have s1 :
      M.grpG.mul
        (M.grpG.mul
          (M.grpG.mul (M.grpG.mul (M.bdry eta02) (M.bdry h012))
            (M.grpG.mul (M.grpG.mul g01 (M.grpG.inv (M.bdry eta12))) (M.grpG.inv g01)))
          (M.grpG.inv (M.bdry eta01)))
        (M.grpG.mul (M.bdry eta01) g01) =
      M.grpG.mul (M.grpG.mul (M.grpG.mul (M.bdry eta02) (M.bdry h012)) g01) (M.grpG.inv (M.bdry eta12)) := by
    rw [hcancel, M.grpG.mul_assoc (M.grpG.mul (M.bdry eta02) (M.bdry h012)),
        M.grpG.mul_assoc (M.grpG.mul g01 (M.grpG.inv (M.bdry eta12))) (M.grpG.inv g01) g01,
        M.grpG.inv_mul_cancel, M.grpG.mul_one, ← M.grpG.mul_assoc]
  rw [s1, hcancel]
  repeat rw [M.grpG.mul_assoc]

theorem fakeFlat_2gauge_invariant {H G : Type} (M : CrossedModule H G)
    (g01 g12 g02 : G) (h012 eta01 eta12 eta02 : H)
    (hff : IsFakeFlatTri M g01 g12 g02 h012) :
    IsFakeFlatTri M (gauge2Edge M eta01 g01) (gauge2Edge M eta12 g12)
      (gauge2Edge M eta02 g02) (gauge2Face M g01 eta01 eta12 eta02 h012) := by
  unfold IsFakeFlatTri at *
  rw [fakeFlat_2gauge_covariant, hff, M.grpG.mul_one, M.grpG.mul_inv_cancel]

/-- **Theorem 2.2b (Strict Group Action Law of Edge 2-Gauge Transformations):**
    Successive edge 2-gauge transformations `η` followed by `η'` compose strictly
    according to pointwise multiplication `η' · η` in `H_2g` on both edges and faces,
    even off-shell without assuming fake-flatness. -/
theorem edge_2gauge_group_action {H G : Type} (M : CrossedModule H G)
    (g01 : G) (h012 eta01 eta12 eta02 eta01' eta12' eta02' : H) :
    gauge2Edge M eta01' (gauge2Edge M eta01 g01) =
      gauge2Edge M (M.grpH.mul eta01' eta01) g01 ∧
    gauge2Face M (gauge2Edge M eta01 g01) eta01' eta12' eta02'
      (gauge2Face M g01 eta01 eta12 eta02 h012) =
      gauge2Face M g01 (M.grpH.mul eta01' eta01) (M.grpH.mul eta12' eta12)
        (M.grpH.mul eta02' eta02) h012 := by
  constructor
  · unfold gauge2Edge
    rw [M.bdry_mul, M.grpG.mul_assoc]
  · unfold gauge2Face gauge2Edge
    rw [M.act_mul_g, M.peiffer, grp_mul_inv_rev, grp_mul_inv_rev, M.act_mul_h]
    have hC : ∀ x y z : H, M.grpH.mul (M.grpH.mul x (M.grpH.inv y)) (M.grpH.mul y z) = M.grpH.mul x z := by
      intro x y z
      rw [M.grpH.mul_assoc x (M.grpH.inv y), ← M.grpH.mul_assoc (M.grpH.inv y) y z,
          M.grpH.inv_mul_cancel, M.grpH.one_mul]
    calc
      M.grpH.mul
        (M.grpH.mul
          (M.grpH.mul eta02'
            (M.grpH.mul (M.grpH.mul (M.grpH.mul eta02 h012) (M.act g01 (M.grpH.inv eta12))) (M.grpH.inv eta01)))
          (M.grpH.mul (M.grpH.mul eta01 (M.act g01 (M.grpH.inv eta12'))) (M.grpH.inv eta01)))
        (M.grpH.inv eta01')
          = M.grpH.mul
              (M.grpH.mul
                (M.grpH.mul
                  (M.grpH.mul (M.grpH.mul (M.grpH.mul eta02' eta02) h012) (M.act g01 (M.grpH.inv eta12)))
                  (M.act g01 (M.grpH.inv eta12')))
                (M.grpH.inv eta01))
              (M.grpH.inv eta01') := by
            congr 1
            rw [← M.grpH.mul_assoc (M.grpH.mul eta02' _) (M.grpH.mul eta01 (M.act g01 (M.grpH.inv eta12'))) (M.grpH.inv eta01)]
            congr 1
            rw [← M.grpH.mul_assoc eta02' (M.grpH.mul (M.grpH.mul eta02 h012) (M.act g01 (M.grpH.inv eta12))) (M.grpH.inv eta01),
                hC]
            repeat rw [M.grpH.mul_assoc]
      _ = M.grpH.mul
            (M.grpH.mul (M.grpH.mul (M.grpH.mul eta02' eta02) h012)
              (M.grpH.mul (M.act g01 (M.grpH.inv eta12)) (M.act g01 (M.grpH.inv eta12'))))
            (M.grpH.mul (M.grpH.inv eta01) (M.grpH.inv eta01')) := by
            repeat rw [M.grpH.mul_assoc]

/-- Non-Abelian tetrahedral 3-curvature (2-holonomy defect) anchored at vertex `0`:
    `δ_α = h₀₁₃ · α_{g₀₁}(h₁₂₃) · h₀₁₂⁻¹ · h₀₂₃⁻¹ ∈ H_2g`. -/
def tetraCurv {H G : Type} (M : CrossedModule H G)
    (g01 : G) (h012 h013 h023 h123 : H) : H :=
  M.grpH.mul (M.grpH.mul (M.grpH.mul h013 (M.act g01 h123)) (M.grpH.inv h012)) (M.grpH.inv h023)

/-- **Theorem 2.3 (Universal Discrete Non-Abelian 2-Group Bianchi Identity):**
    For EVERY crossed module `(H_2g --∂--> G, α)` and ANY tetrahedron `(0,1,2,3)`
    whose four boundary faces are fake-flat, the boundary image of the tetrahedral
    3-curvature vanishes identically: `∂(δ_α) = 1_G`.
    Consequently every fake-flat 3-cell defect lives strictly inside the central
    Abelian kernel `A = ker(∂) ⊆ Z(H_2g)`. -/
theorem discrete_2group_bianchi_identity {H G : Type} (M : CrossedModule H G)
    (g01 g12 g23 g02 g13 g03 : G) (h012 h013 h023 h123 : H)
    (hff012 : IsFakeFlatTri M g01 g12 g02 h012)
    (hff023 : IsFakeFlatTri M g02 g23 g03 h023)
    (hff013 : IsFakeFlatTri M g01 g13 g03 h013)
    (hff123 : IsFakeFlatTri M g12 g23 g13 h123) :
    InKer M (tetraCurv M g01 h012 h013 h023 h123) := by
  unfold InKer tetraCurv
  have hb012 := fakeFlat_bdry_eq M hff012
  have hb023 := fakeFlat_bdry_eq M hff023
  have hb013 := fakeFlat_bdry_eq M hff013
  have hb123 := fakeFlat_bdry_eq M hff123
  have hLHS : M.bdry (M.grpH.mul h013 (M.act g01 h123)) =
              M.grpG.mul (M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g23)) (M.grpG.inv g12)) (M.grpG.inv g01) := by
    rw [M.bdry_mul, M.equivariance, hb013, hb123]
    calc
      M.grpG.mul (M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g13)) (M.grpG.inv g01))
        (M.grpG.mul (M.grpG.mul g01 (M.grpG.mul (M.grpG.mul g13 (M.grpG.inv g23)) (M.grpG.inv g12))) (M.grpG.inv g01))
          = M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g13))
              (M.grpG.mul (M.grpG.inv g01)
                (M.grpG.mul g01 (M.grpG.mul (M.grpG.mul (M.grpG.mul g13 (M.grpG.inv g23)) (M.grpG.inv g12)) (M.grpG.inv g01)))) := by
            repeat rw [M.grpG.mul_assoc]
      _ = M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g13))
            (M.grpG.mul (M.grpG.mul (M.grpG.mul g13 (M.grpG.inv g23)) (M.grpG.inv g12)) (M.grpG.inv g01)) := by
            rw [← M.grpG.mul_assoc (M.grpG.inv g01) g01, M.grpG.inv_mul_cancel, M.grpG.one_mul]
      _ = M.grpG.mul g03
            (M.grpG.mul (M.grpG.inv g13)
              (M.grpG.mul g13 (M.grpG.mul (M.grpG.mul (M.grpG.inv g23) (M.grpG.inv g12)) (M.grpG.inv g01)))) := by
            repeat rw [M.grpG.mul_assoc]
      _ = M.grpG.mul (M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g23)) (M.grpG.inv g12)) (M.grpG.inv g01) := by
            rw [← M.grpG.mul_assoc (M.grpG.inv g13) g13, M.grpG.inv_mul_cancel, M.grpG.one_mul]
            repeat rw [M.grpG.mul_assoc]
  have hRHS : M.bdry (M.grpH.mul h023 h012) =
              M.grpG.mul (M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g23)) (M.grpG.inv g12)) (M.grpG.inv g01) := by
    rw [M.bdry_mul, hb023, hb012]
    calc
      M.grpG.mul (M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g23)) (M.grpG.inv g02))
        (M.grpG.mul (M.grpG.mul g02 (M.grpG.inv g12)) (M.grpG.inv g01))
          = M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g23))
              (M.grpG.mul (M.grpG.inv g02) (M.grpG.mul g02 (M.grpG.mul (M.grpG.inv g12) (M.grpG.inv g01)))) := by
            repeat rw [M.grpG.mul_assoc]
      _ = M.grpG.mul (M.grpG.mul (M.grpG.mul g03 (M.grpG.inv g23)) (M.grpG.inv g12)) (M.grpG.inv g01) := by
            rw [← M.grpG.mul_assoc (M.grpG.inv g02) g02, M.grpG.inv_mul_cancel, M.grpG.one_mul]
            repeat rw [M.grpG.mul_assoc]
  rw [M.grpH.mul_assoc (M.grpH.mul h013 (M.act g01 h123)) (M.grpH.inv h012) (M.grpH.inv h023),
      ← grp_mul_inv_rev M.grpH h023 h012, M.bdry_mul, cm_bdry_inv, hLHS, hRHS, M.grpG.mul_inv_cancel]

/-- **Theorem 2.4 (Vertex 1-Gauge Covariance of Tetrahedral 3-Curvature):**
    Under arbitrary vertex 1-gauge transformations `(v₀, v₁, v₂, v₃)`, the tetrahedral
    3-curvature transforms strictly covariantly: `δ_α' = α_{v₀}(δ_α)`. -/
theorem tetraDefect_1gauge_covariant {H G : Type} (M : CrossedModule H G)
    (v0 v1 g01 : G) (h012 h013 h023 h123 : H) :
    tetraCurv M (gauge1Edge M v0 v1 g01)
      (gauge1Face M v0 h012) (gauge1Face M v0 h013)
      (gauge1Face M v0 h023) (gauge1Face M v1 h123) =
    M.act v0 (tetraCurv M g01 h012 h013 h023 h123) := by
  unfold tetraCurv gauge1Edge gauge1Face
  rw [M.act_mul_h, M.act_mul_h, M.act_mul_h, cm_act_inv_h, cm_act_inv_h]
  congr 2; congr 1
  rw [← M.act_mul_g, M.grpG.mul_assoc (M.grpG.mul v0 g01) (M.grpG.inv v1) v1,
      M.grpG.inv_mul_cancel, M.grpG.mul_one, M.act_mul_g]

/-- **Theorem 2.5 (Strict Edge 2-Gauge Invariance of Fake-Flat Tetrahedral 3-Curvature):**
    For EVERY crossed module `(H_2g --∂--> G, α)` (Abelian or non-Abelian!) and EVERY
    fake-flat tetrahedron `(0,1,2,3)`, applying arbitrary edge 2-gauge transformations
    `(η₀₁, η₁₂, η₂₃, η₀₂, η₁₃, η₀₃) ∈ H_2g⁶` leaves the tetrahedral 3-curvature
    IDENTICALLY UNCHANGED: `δ_α' = δ_α`! -/
theorem tetraDefect_2gauge_strictly_invariant {H G : Type} (M : CrossedModule H G)
    (g01 g12 g23 g02 g13 g03 : G) (h012 h013 h023 h123 : H)
    (eta01 eta12 eta23 eta02 eta13 eta03 : H)
    (hff012 : IsFakeFlatTri M g01 g12 g02 h012)
    (hff023 : IsFakeFlatTri M g02 g23 g03 h023)
    (hff013 : IsFakeFlatTri M g01 g13 g03 h013)
    (hff123 : IsFakeFlatTri M g12 g23 g13 h123) :
    tetraCurv M (gauge2Edge M eta01 g01)
      (gauge2Face M g01 eta01 eta12 eta02 h012)
      (gauge2Face M g01 eta01 eta13 eta03 h013)
      (gauge2Face M g02 eta02 eta23 eta03 h023)
      (gauge2Face M g12 eta12 eta23 eta13 h123) =
    tetraCurv M g01 h012 h013 h023 h123 := by
  have hBianchi : InKer M (tetraCurv M g01 h012 h013 h023 h123) :=
    discrete_2group_bianchi_identity M g01 g12 g23 g02 g13 g03 h012 h013 h023 h123
      hff012 hff023 hff013 hff123
  let W : H := M.grpH.mul (M.grpH.mul (M.act (M.grpG.mul g01 g12) (M.grpH.inv eta23))
                 (M.act g01 (M.grpH.inv eta12))) (M.grpH.inv eta01)
  have hTop :
      M.grpH.mul (gauge2Face M g01 eta01 eta13 eta03 h013)
        (M.act (gauge2Edge M eta01 g01) (gauge2Face M g12 eta12 eta23 eta13 h123)) =
      M.grpH.mul (M.grpH.mul eta03 (M.grpH.mul h013 (M.act g01 h123))) W := by
    unfold gauge2Face gauge2Edge
    rw [M.act_mul_g, M.peiffer]
    rw [M.act_mul_h, M.act_mul_h, M.act_mul_h, ← M.act_mul_g]
    have hinv13 : M.act g01 (M.grpH.inv eta13) = M.grpH.inv (M.act g01 eta13) := cm_act_inv_h M g01 eta13
    rw [hinv13]
    have hC : ∀ x y z : H, M.grpH.mul (M.grpH.mul x (M.grpH.inv y)) (M.grpH.mul y z) = M.grpH.mul x z := by
      intro x y z
      rw [M.grpH.mul_assoc x (M.grpH.inv y), ← M.grpH.mul_assoc (M.grpH.inv y) y z,
          M.grpH.inv_mul_cancel, M.grpH.one_mul]
    calc
      M.grpH.mul
        (M.grpH.mul (M.grpH.mul (M.grpH.mul eta03 h013) (M.grpH.inv (M.act g01 eta13))) (M.grpH.inv eta01))
        (M.grpH.mul
          (M.grpH.mul eta01
            (M.grpH.mul
              (M.grpH.mul (M.grpH.mul (M.act g01 eta13) (M.act g01 h123))
                (M.act (M.grpG.mul g01 g12) (M.grpH.inv eta23)))
              (M.act g01 (M.grpH.inv eta12))))
          (M.grpH.inv eta01))
          = M.grpH.mul
              (M.grpH.mul (M.grpH.mul (M.grpH.mul eta03 h013) (M.grpH.inv (M.act g01 eta13)))
                (M.grpH.mul
                  (M.grpH.mul (M.grpH.mul (M.act g01 eta13) (M.act g01 h123))
                    (M.act (M.grpG.mul g01 g12) (M.grpH.inv eta23)))
                  (M.act g01 (M.grpH.inv eta12))))
              (M.grpH.inv eta01) := by
            rw [← M.grpH.mul_assoc (M.grpH.mul _ (M.grpH.inv eta01)) (M.grpH.mul eta01 _) (M.grpH.inv eta01),
                hC]
      _ = M.grpH.mul
            (M.grpH.mul
              (M.grpH.mul
                (M.grpH.mul (M.grpH.mul eta03 h013) (M.act g01 h123))
                (M.act (M.grpG.mul g01 g12) (M.grpH.inv eta23)))
              (M.act g01 (M.grpH.inv eta12)))
            (M.grpH.inv eta01) := by
            congr 1
            rw [M.grpH.mul_assoc (M.grpH.mul (M.act g01 eta13) (M.act g01 h123)),
                M.grpH.mul_assoc (M.act g01 eta13) (M.act g01 h123),
                hC]
            repeat rw [M.grpH.mul_assoc]
      _ = M.grpH.mul (M.grpH.mul eta03 (M.grpH.mul h013 (M.act g01 h123))) W := by
            dsimp only [W]
            repeat rw [M.grpH.mul_assoc]
  have hBot :
      M.grpH.mul (gauge2Face M g02 eta02 eta23 eta03 h023)
        (gauge2Face M g01 eta01 eta12 eta02 h012) =
      M.grpH.mul (M.grpH.mul eta03 (M.grpH.mul h023 h012)) W := by
    unfold gauge2Face
    have hg02 : g02 = M.grpG.mul (M.bdry h012) (M.grpG.mul g01 g12) :=
      ((fakeFlat_iff_bdry_mul M g01 g12 g02 h012).mp hff012).symm
    have hPeif : M.act g02 (M.grpH.inv eta23) =
        M.grpH.mul (M.grpH.mul h012 (M.act (M.grpG.mul g01 g12) (M.grpH.inv eta23))) (M.grpH.inv h012) := by
      rw [hg02, M.act_mul_g, M.peiffer]
    have hC : ∀ x y z : H, M.grpH.mul (M.grpH.mul x (M.grpH.inv y)) (M.grpH.mul y z) = M.grpH.mul x z := by
      intro x y z
      rw [M.grpH.mul_assoc x (M.grpH.inv y), ← M.grpH.mul_assoc (M.grpH.inv y) y z,
          M.grpH.inv_mul_cancel, M.grpH.one_mul]
    calc
      M.grpH.mul
        (M.grpH.mul (M.grpH.mul (M.grpH.mul eta03 h023) (M.act g02 (M.grpH.inv eta23))) (M.grpH.inv eta02))
        (M.grpH.mul (M.grpH.mul (M.grpH.mul eta02 h012) (M.act g01 (M.grpH.inv eta12))) (M.grpH.inv eta01))
          = M.grpH.mul
              (M.grpH.mul
                (M.grpH.mul (M.grpH.mul eta03 h023) (M.act g02 (M.grpH.inv eta23)))
                (M.grpH.mul h012 (M.act g01 (M.grpH.inv eta12))))
              (M.grpH.inv eta01) := by
            rw [← M.grpH.mul_assoc (M.grpH.mul _ (M.grpH.inv eta02)) _ (M.grpH.inv eta01),
                M.grpH.mul_assoc eta02 h012 (M.act g01 (M.grpH.inv eta12)), hC]
      _ = M.grpH.mul
            (M.grpH.mul
              (M.grpH.mul (M.grpH.mul (M.grpH.mul eta03 h023) h012)
                (M.act (M.grpG.mul g01 g12) (M.grpH.inv eta23)))
              (M.act g01 (M.grpH.inv eta12)))
            (M.grpH.inv eta01) := by
            congr 1
            rw [hPeif]
            rw [← M.grpH.mul_assoc (M.grpH.mul eta03 h023), hC]
            repeat rw [M.grpH.mul_assoc]
      _ = M.grpH.mul (M.grpH.mul eta03 (M.grpH.mul h023 h012)) W := by
            dsimp only [W]
            repeat rw [M.grpH.mul_assoc]
  have hMain :
      tetraCurv M (gauge2Edge M eta01 g01)
        (gauge2Face M g01 eta01 eta12 eta02 h012)
        (gauge2Face M g01 eta01 eta13 eta03 h013)
        (gauge2Face M g02 eta02 eta23 eta03 h023)
        (gauge2Face M g12 eta12 eta23 eta13 h123) =
      M.grpH.mul (M.grpH.mul eta03 (tetraCurv M g01 h012 h013 h023 h123)) (M.grpH.inv eta03) := by
    unfold tetraCurv
    rw [M.grpH.mul_assoc (M.grpH.mul (gauge2Face M g01 eta01 eta13 eta03 h013) _),
        ← grp_mul_inv_rev M.grpH (gauge2Face M g02 eta02 eta23 eta03 h023) (gauge2Face M g01 eta01 eta12 eta02 h012),
        hTop, hBot,
        grp_mul_inv_rev M.grpH _ W,
        grp_mul_inv_rev M.grpH eta03 (M.grpH.mul h023 h012)]
    rw [← M.grpH.mul_assoc (M.grpH.mul (M.grpH.mul eta03 (M.grpH.mul h013 (M.act g01 h123))) W) (M.grpH.inv W),
        M.grpH.mul_assoc (M.grpH.mul eta03 (M.grpH.mul h013 (M.act g01 h123))) W (M.grpH.inv W),
        M.grpH.mul_inv_cancel, M.grpH.mul_one]
    rw [grp_mul_inv_rev M.grpH h023 h012]
    repeat rw [M.grpH.mul_assoc]
  rw [hMain, ← cm_ker_central M hBianchi eta03, M.grpH.mul_assoc, M.grpH.mul_inv_cancel, M.grpH.mul_one]

end DiscreteHigherGaugeTheory

/-! ## Section 3: Postnikov `H³(Q, A)` Classification, Mac Lane--Whitehead 3-Cocycle & Finite Witnesses -/

section PostnikovTheory

/-- A section and 2-cochain lift `(s, f)` from a quotient group `Q` into a crossed module
    `(H_2g --∂--> G, α)` satisfying the fake-flatness lifting condition
    `∂(f(q₁, q₂)) · s(q₁) · s(q₂) = s(q₁ q₂)` for all `q₁, q₂ ∈ Q`. -/
structure CrossedSection {H G Q : Type} (M : CrossedModule H G) (grpQ : Grp Q) where
  sec  : Q → G
  lift : Q → Q → H
  lift_bdry : ∀ q1 q2 : Q,
    M.grpG.mul (M.bdry (lift q1 q2)) (M.grpG.mul (sec q1) (sec q2)) = sec (grpQ.mul q1 q2)

/-- The **Mac Lane--Whitehead Postnikov 3-cochain** `κ : Q³ → H_2g` defined as the
    tetrahedral 3-curvature on the bar 3-simplex `(1, q₁, q₁q₂, q₁q₂q₃)`:
    `κ(q₁, q₂, q₃) = f(q₁, q₂q₃) · α_{s(q₁)}(f(q₂, q₃)) · f(q₁, q₂)⁻¹ · f(q₁q₂, q₃)⁻¹`. -/
def postnikovK {H G Q : Type} {M : CrossedModule H G} {grpQ : Grp Q}
    (S : CrossedSection M grpQ) (q1 q2 q3 : Q) : H :=
  tetraCurv M (S.sec q1)
    (S.lift q1 q2) (S.lift q1 (grpQ.mul q2 q3))
    (S.lift (grpQ.mul q1 q2) q3) (S.lift q2 q3)

/-- **Theorem 3.1 (Postnikov 3-Cochain Lies Strictly in the Central Kernel `A = ker(∂)`):** -/
theorem postnikov_k_in_ker {H G Q : Type} {M : CrossedModule H G} {grpQ : Grp Q}
    (S : CrossedSection M grpQ) (q1 q2 q3 : Q) :
    InKer M (postnikovK S q1 q2 q3) := by
  unfold postnikovK
  apply discrete_2group_bianchi_identity M
    (S.sec q1) (S.sec q2) (S.sec q3)
    (S.sec (grpQ.mul q1 q2)) (S.sec (grpQ.mul q2 q3))
    (S.sec (grpQ.mul (grpQ.mul q1 q2) q3))
  · exact (fakeFlat_iff_bdry_mul M _ _ _ _).mpr (S.lift_bdry q1 q2)
  · exact (fakeFlat_iff_bdry_mul M _ _ _ _).mpr (S.lift_bdry (grpQ.mul q1 q2) q3)
  · have hq := S.lift_bdry q1 (grpQ.mul q2 q3)
    rw [← grpQ.mul_assoc q1 q2 q3] at hq
    exact (fakeFlat_iff_bdry_mul M _ _ _ _).mpr hq
  · exact (fakeFlat_iff_bdry_mul M _ _ _ _).mpr (S.lift_bdry q2 q3)

/-- Key rewriting equation defining `postnikovK`:
    `f(a, bc) · α_{s(a)}(f(b, c)) = κ(a, b, c) · f(ab, c) · f(a, b)`. -/
theorem postnikov_k_rewrite {H G Q : Type} {M : CrossedModule H G} {grpQ : Grp Q}
    (S : CrossedSection M grpQ) (a b c : Q) :
    M.grpH.mul (S.lift a (grpQ.mul b c)) (M.act (S.sec a) (S.lift b c)) =
    M.grpH.mul (postnikovK S a b c) (M.grpH.mul (S.lift (grpQ.mul a b) c) (S.lift a b)) := by
  unfold postnikovK tetraCurv
  rw [M.grpH.mul_assoc (M.grpH.mul (S.lift a (grpQ.mul b c)) (M.act (S.sec a) (S.lift b c))),
      ← grp_mul_inv_rev M.grpH (S.lift (grpQ.mul a b) c) (S.lift a b),
      M.grpH.mul_assoc, M.grpH.inv_mul_cancel, M.grpH.mul_one]

/-- **Theorem 3.2 (Mac Lane--Whitehead Postnikov 3-Cocycle Theorem — Universal):**
    For EVERY crossed module `(H_2g --∂--> G, α)` and EVERY valid section `(s, f)`,
    the Postnikov 3-cochain `κ : Q³ → A = ker(∂)` obeys the exact inhomogeneous
    group-cohomology 3-cocycle identity `δ³ κ = 1` in `Z³(Q, A)`. -/
theorem postnikov_k_is_3cocycle {H G Q : Type} {M : CrossedModule H G} {grpQ : Grp Q}
    (S : CrossedSection M grpQ) (q1 q2 q3 q4 : Q) :
    M.grpH.mul (M.grpH.mul (M.act (S.sec q1) (postnikovK S q2 q3 q4))
      (postnikovK S q1 (grpQ.mul q2 q3) q4)) (postnikovK S q1 q2 q3) =
    M.grpH.mul (postnikovK S q1 q2 (grpQ.mul q3 q4)) (postnikovK S (grpQ.mul q1 q2) q3 q4) := by
  let k234 := postnikovK S q2 q3 q4
  let k1_23_4 := postnikovK S q1 (grpQ.mul q2 q3) q4
  let k123 := postnikovK S q1 q2 q3
  let k1_2_34 := postnikovK S q1 q2 (grpQ.mul q3 q4)
  let k12_3_4 := postnikovK S (grpQ.mul q1 q2) q3 q4
  have hk234 : InKer M (M.act (S.sec q1) k234) :=
    (cm_ker_module_structure M).2.2.2.1 (S.sec q1) k234 (postnikov_k_in_ker S q2 q3 q4)
  have hk123 : InKer M k123 := postnikov_k_in_ker S q1 q2 q3
  let Tail := M.grpH.mul (M.grpH.mul (S.lift (grpQ.mul (grpQ.mul q1 q2) q3) q4)
                (S.lift (grpQ.mul q1 q2) q3)) (S.lift q1 q2)
  let P := M.grpH.mul (M.grpH.mul (S.lift q1 (grpQ.mul q2 (grpQ.mul q3 q4)))
             (M.act (S.sec q1) (S.lift q2 (grpQ.mul q3 q4))))
             (M.act (M.grpG.mul (S.sec q1) (S.sec q2)) (S.lift q3 q4))
  have hWay1 : P = M.grpH.mul (M.grpH.mul (M.grpH.mul (M.act (S.sec q1) k234) k1_23_4) k123) Tail := by
    have hstep1 :
        M.grpH.mul (M.act (S.sec q1) (S.lift q2 (grpQ.mul q3 q4)))
          (M.act (M.grpG.mul (S.sec q1) (S.sec q2)) (S.lift q3 q4)) =
        M.grpH.mul (M.act (S.sec q1) k234)
          (M.grpH.mul (M.act (S.sec q1) (S.lift (grpQ.mul q2 q3) q4)) (M.act (S.sec q1) (S.lift q2 q3))) := by
      rw [M.act_mul_g, ← M.act_mul_h, postnikov_k_rewrite S q2 q3 q4, M.act_mul_h, M.act_mul_h]
    have hq234 : grpQ.mul q2 (grpQ.mul q3 q4) = grpQ.mul (grpQ.mul q2 q3) q4 := (grpQ.mul_assoc q2 q3 q4).symm
    have hq123 : grpQ.mul q1 (grpQ.mul q2 q3) = grpQ.mul (grpQ.mul q1 q2) q3 := (grpQ.mul_assoc q1 q2 q3).symm
    dsimp only [P, Tail]
    rw [M.grpH.mul_assoc (S.lift q1 (grpQ.mul q2 (grpQ.mul q3 q4))), hstep1]
    rw [← M.grpH.mul_assoc (S.lift q1 _) (M.act (S.sec q1) k234),
        ← cm_ker_central M hk234 (S.lift q1 _),
        M.grpH.mul_assoc (M.act (S.sec q1) k234)]
    rw [hq234, ← M.grpH.mul_assoc (S.lift q1 (grpQ.mul (grpQ.mul q2 q3) q4))
          (M.act (S.sec q1) (S.lift (grpQ.mul q2 q3) q4)),
        postnikov_k_rewrite S q1 (grpQ.mul q2 q3) q4]
    rw [M.grpH.mul_assoc k1_23_4, M.grpH.mul_assoc (S.lift (grpQ.mul q1 (grpQ.mul q2 q3)) q4),
        postnikov_k_rewrite S q1 q2 q3]
    rw [← M.grpH.mul_assoc (S.lift (grpQ.mul q1 (grpQ.mul q2 q3)) q4) k123,
        ← cm_ker_central M hk123 (S.lift (grpQ.mul q1 (grpQ.mul q2 q3)) q4),
        hq123]
    repeat rw [M.grpH.mul_assoc]
  have hWay2 : P = M.grpH.mul (M.grpH.mul k1_2_34 k12_3_4) Tail := by
    have hPeifComm :
        M.grpH.mul (S.lift q1 q2) (M.act (M.grpG.mul (S.sec q1) (S.sec q2)) (S.lift q3 q4)) =
        M.grpH.mul (M.act (S.sec (grpQ.mul q1 q2)) (S.lift q3 q4)) (S.lift q1 q2) := by
      have hp := M.peiffer (S.lift q1 q2) (M.act (M.grpG.mul (S.sec q1) (S.sec q2)) (S.lift q3 q4))
      rw [← M.act_mul_g, S.lift_bdry q1 q2] at hp
      have hmul := congrArg (fun x => M.grpH.mul x (S.lift q1 q2)) hp.symm
      rw [M.grpH.mul_assoc, M.grpH.inv_mul_cancel, M.grpH.mul_one] at hmul
      exact hmul
    dsimp only [P, Tail]
    rw [postnikov_k_rewrite S q1 q2 (grpQ.mul q3 q4)]
    rw [M.grpH.mul_assoc k1_2_34, M.grpH.mul_assoc (S.lift (grpQ.mul q1 q2) (grpQ.mul q3 q4)),
        hPeifComm,
        ← M.grpH.mul_assoc (S.lift (grpQ.mul q1 q2) (grpQ.mul q3 q4))
          (M.act (S.sec (grpQ.mul q1 q2)) (S.lift q3 q4)),
        postnikov_k_rewrite S (grpQ.mul q1 q2) q3 q4]
    repeat rw [M.grpH.mul_assoc]
  exact grp_cancel_right M.grpH (hWay1.symm.trans hWay2)

/-- Group-cohomology 3-coboundary `(δ² b)(q₁, q₂, q₃)` of a 2-cochain `b : Q² → A = ker(∂)`:
    `δ² b(q₁, q₂, q₃) = b(q₁, q₂q₃) · α_{s(q₁)}(b(q₂, q₃)) · b(q₁, q₂)⁻¹ · b(q₁q₂, q₃)⁻¹`. -/
def coboundary3 {H G Q : Type} (M : CrossedModule H G) (grpQ : Grp Q)
    (sec : Q → G) (b : Q → Q → H) (q1 q2 q3 : Q) : H :=
  M.grpH.mul (M.grpH.mul (M.grpH.mul (b q1 (grpQ.mul q2 q3)) (M.act (sec q1) (b q2 q3)))
    (M.grpH.inv (b q1 q2))) (M.grpH.inv (b (grpQ.mul q1 q2) q3))

/-- **Theorem 3.3 (Canonical Cohomology Class Under Lift Shifts `f ↦ b · f`):**
    Multiplying a lift `f` by any kernel-valued 2-cochain `b : Q² → ker(∂)` yields a
    valid lift whose Postnikov 3-cocycle shifts strictly by the 3-coboundary `δ² b`. -/
theorem postnikov_k_lift_cohomologous {H G Q : Type} {M : CrossedModule H G} {grpQ : Grp Q}
    (S : CrossedSection M grpQ) (b : Q → Q → H)
    (hb : ∀ q1 q2 : Q, InKer M (b q1 q2)) :
    let S' : CrossedSection M grpQ :=
      { sec := S.sec
        lift := fun q1 q2 => M.grpH.mul (b q1 q2) (S.lift q1 q2)
        lift_bdry := fun q1 q2 => by
          rw [M.bdry_mul, hb q1 q2, M.grpG.one_mul, S.lift_bdry] }
    ∀ q1 q2 q3 : Q,
      postnikovK S' q1 q2 q3 = M.grpH.mul (coboundary3 M grpQ S.sec b q1 q2 q3) (postnikovK S q1 q2 q3) := by
  intro S' q1 q2 q3
  dsimp only [S', postnikovK, tetraCurv, coboundary3]
  have hb2 : InKer M (M.act (S.sec q1) (b q2 q3)) :=
    (cm_ker_module_structure M).2.2.2.1 (S.sec q1) (b q2 q3) (hb q2 q3)
  have hb3 : InKer M (M.grpH.inv (b q1 q2)) :=
    (cm_ker_module_structure M).2.2.1 (b q1 q2) (hb q1 q2)
  have hb4 : InKer M (M.grpH.inv (b (grpQ.mul q1 q2) q3)) :=
    (cm_ker_module_structure M).2.2.1 (b (grpQ.mul q1 q2) q3) (hb (grpQ.mul q1 q2) q3)
  rw [M.act_mul_h, grp_mul_inv_rev, grp_mul_inv_rev]
  have hmid : ∀ {z : H} (hz : InKer M z) (p q r : H),
      M.grpH.mul (M.grpH.mul p q) (M.grpH.mul r z) =
      M.grpH.mul (M.grpH.mul p z) (M.grpH.mul q r) := by
    intro z hz p q r
    rw [← M.grpH.mul_assoc (M.grpH.mul p q) r z, M.grpH.mul_assoc p q r,
        M.grpH.mul_assoc p (M.grpH.mul q r) z,
        ← cm_ker_central M hz (M.grpH.mul q r), ← M.grpH.mul_assoc p z (M.grpH.mul q r)]
  have hswap : ∀ {z : H} (hz : InKer M z) (p q r : H),
      M.grpH.mul (M.grpH.mul p q) (M.grpH.mul z r) =
      M.grpH.mul (M.grpH.mul p z) (M.grpH.mul q r) := by
    intro z hz p q r
    rw [M.grpH.mul_assoc p q (M.grpH.mul z r), ← M.grpH.mul_assoc q z r,
        ← cm_ker_central M hz q, M.grpH.mul_assoc z q r, ← M.grpH.mul_assoc p z]
  rw [hswap hb2, hmid hb3, hmid hb4]

/-! ### Explicit Finite Crossed-Module Instances (Abelian & Non-Abelian) -/

/-- `ℤ/2` (`Fin 2`) additive group. -/
def grpZ2 : Grp (Fin 2) where
  mul := fun a b => ⟨(a.val + b.val) % 2, Nat.mod_lt _ (by decide)⟩
  one := ⟨0, by decide⟩
  inv := fun a => a
  mul_assoc := by decide
  one_mul := by decide
  mul_one := by decide
  inv_mul_cancel := by decide
  mul_inv_cancel := by decide

/-- `ℤ/3` (`Fin 3`) additive group. -/
def grpZ3 : Grp (Fin 3) where
  mul := fun a b => ⟨(a.val + b.val) % 3, Nat.mod_lt _ (by decide)⟩
  one := ⟨0, by decide⟩
  inv := fun a => ⟨(3 - a.val) % 3, Nat.mod_lt _ (by decide)⟩
  mul_assoc := by decide
  one_mul := by decide
  mul_one := by decide
  inv_mul_cancel := by decide
  mul_inv_cancel := by decide

/-- `ℤ/4` (`Fin 4`) additive group. -/
def grpZ4 : Grp (Fin 4) where
  mul := fun a b => ⟨(a.val + b.val) % 4, Nat.mod_lt _ (by decide)⟩
  one := ⟨0, by decide⟩
  inv := fun a => ⟨(4 - a.val) % 4, Nat.mod_lt _ (by decide)⟩
  mul_assoc := by decide
  one_mul := by decide
  mul_one := by decide
  inv_mul_cancel := by decide
  mul_inv_cancel := by decide

/-- Klein four-group `V₄ ≅ ℤ/2 × ℤ/2` encoded on `Fin 4` via bitwise XOR. -/
def grpV4 : Grp (Fin 4) where
  mul := fun a b => ⟨(a.val ^^^ b.val) % 4, Nat.mod_lt _ (by decide)⟩
  one := ⟨0, by decide⟩
  inv := fun a => a
  mul_assoc := by decide
  one_mul := by decide
  mul_one := by decide
  inv_mul_cancel := by decide
  mul_inv_cancel := by decide

/-- **Finite Instance 1 (`cmZ4Twist`):** `(ℤ/4 --2--> ℤ/4, α_g(h) = (-1)^g h)`
    with nontrivial sign-flip Peiffer action and non-vanishing Postnikov class. -/
def cmZ4Twist : CrossedModule (Fin 4) (Fin 4) where
  grpH := grpZ4
  grpG := grpZ4
  bdry := fun h => ⟨(2 * h.val) % 4, Nat.mod_lt _ (by decide)⟩
  act  := fun g h => if g.val % 2 = 0 then h else grpZ4.inv h
  bdry_mul := by decide
  act_one := by decide
  act_mul_g := by decide
  act_mul_h := by decide
  equivariance := by decide
  peiffer := by decide

/-- **Finite Instance 2 (`cmZ4Triv`):** `(ℤ/4 --2--> ℤ/4, α_g(h) = h)`
    with identical `(H_2g, G, ∂)` yet trivial action and vanishing Postnikov class. -/
def cmZ4Triv : CrossedModule (Fin 4) (Fin 4) where
  grpH := grpZ4
  grpG := grpZ4
  bdry := fun h => ⟨(2 * h.val) % 4, Nat.mod_lt _ (by decide)⟩
  act  := fun _ h => h
  bdry_mul := by decide
  act_one := by decide
  act_mul_g := by decide
  act_mul_h := by decide
  equivariance := by decide
  peiffer := by decide

/-- Concrete section `(s, f)` of `Q = ℤ/2` into `ℤ/4`: `s(0) = 0, s(1) = 1`, `f(1,1) = 1`. -/
def secZ4Twist : CrossedSection cmZ4Twist grpZ2 where
  sec := fun q => if q.val = 0 then ⟨0, by decide⟩ else ⟨1, by decide⟩
  lift := fun q1 q2 => if q1.val = 1 ∧ q2.val = 1 then ⟨1, by decide⟩ else ⟨0, by decide⟩
  lift_bdry := by decide

def secZ4Triv : CrossedSection cmZ4Triv grpZ2 where
  sec := fun q => if q.val = 0 then ⟨0, by decide⟩ else ⟨1, by decide⟩
  lift := fun q1 q2 => if q1.val = 1 ∧ q2.val = 1 then ⟨1, by decide⟩ else ⟨0, by decide⟩
  lift_bdry := by decide

private theorem z4_ker_cases (v : Fin 4) (hv : cmZ4Twist.bdry v = grpZ4.one) :
    v = ⟨0, by decide⟩ ∨ v = ⟨2, by decide⟩ := by
  rcases v with ⟨vv, hlt⟩
  match vv, hlt with
  | 0, _ => exact Or.inl rfl
  | 1, _ => simp [cmZ4Twist, grpZ4] at hv
  | 2, _ => exact Or.inr rfl
  | 3, _ => simp [cmZ4Twist, grpZ4] at hv

/-- **Theorem 3.4 (Non-Coboundary Postnikov Separation in `H³(ℤ/2, ℤ/2)`):**
    1. For `cmZ4Twist`, `postnikovK secZ4Twist 1 1 1 = 2 ≠ 0`, and for EVERY
       kernel-valued 2-cochain `b : (ℤ/2)² → {0, 2}`, `postnikovK secZ4Twist ≠ δ² b`.
       Thus `[κ_twist] ≠ 0 ∈ H³(ℤ/2, ℤ/2)`.
    2. For `cmZ4Triv`, `postnikovK secZ4Triv = 0` identically (`[κ_triv] = 0`).
    Therefore `cmZ4Twist` and `cmZ4Triv` represent strictly non-equivalent 2-groups
    despite having identical `H_2g`, `G`, `∂`, `π₁ = ℤ/2`, and `π₂ = ℤ/2`. -/
theorem z4_postnikov_noncoboundary_separation :
    (postnikovK secZ4Twist ⟨1, by decide⟩ ⟨1, by decide⟩ ⟨1, by decide⟩ = ⟨2, by decide⟩) ∧
    (∀ b : Fin 2 → Fin 2 → Fin 4,
      (∀ x y : Fin 2, cmZ4Twist.bdry (b x y) = grpZ4.one) →
      ∃ q1 q2 q3 : Fin 2,
        postnikovK secZ4Twist q1 q2 q3 ≠ coboundary3 cmZ4Twist grpZ2 secZ4Twist.sec b q1 q2 q3) ∧
    (∀ q1 q2 q3 : Fin 2, postnikovK secZ4Triv q1 q2 q3 = grpZ4.one) := by
  refine ⟨by decide, ?_, by decide⟩
  intro b hb
  have h00 := z4_ker_cases (b 0 0) (hb 0 0)
  have h01 := z4_ker_cases (b 0 1) (hb 0 1)
  have h10 := z4_ker_cases (b 1 0) (hb 1 0)
  have h11 := z4_ker_cases (b 1 1) (hb 1 1)
  by_cases eq01 : b 0 1 = b 0 0
  · by_cases eq10 : b 1 0 = b 0 0
    · refine ⟨1, 1, 1, ?_⟩
      rcases h00 with c00 | c00 <;> rcases h11 with c11 | c11 <;>
        simp [postnikovK, tetraCurv, coboundary3, secZ4Twist, cmZ4Twist, grpZ4, grpZ2] <;>
        rw [eq01, eq10, c00, c11] <;> decide
    · refine ⟨1, 0, 0, ?_⟩
      rcases h00 with c00 | c00 <;> rcases h10 with c10 | c10
      · exact absurd (c10.trans c00.symm) eq10
      · simp [postnikovK, tetraCurv, coboundary3, secZ4Twist, cmZ4Twist, grpZ4, grpZ2]; rw [c00, c10]; decide
      · simp [postnikovK, tetraCurv, coboundary3, secZ4Twist, cmZ4Twist, grpZ4, grpZ2]; rw [c00, c10]; decide
      · exact absurd (c10.trans c00.symm) eq10
  · refine ⟨0, 0, 1, ?_⟩
    rcases h00 with c00 | c00 <;> rcases h01 with c01 | c01
    · exact absurd (c01.trans c00.symm) eq01
    · simp [postnikovK, tetraCurv, coboundary3, secZ4Twist, cmZ4Twist, grpZ4, grpZ2]; rw [c00, c01]; decide
    · simp [postnikovK, tetraCurv, coboundary3, secZ4Twist, cmZ4Twist, grpZ4, grpZ2]; rw [c00, c01]; decide
    · exact absurd (c01.trans c00.symm) eq01

/-! ### Non-Abelian Finite Groups `S₃` (`Fin 6`) and `Q₈` (`Fin 8`) -/

/-- Non-Abelian symmetric group `S₃ = ⟨r, s | r³ = s² = 1, s r s = r²⟩` encoded on `Fin 6`
    via `x = rot + 3 * flip` (`rot = x % 3`, `flip = x / 3 ∈ {0, 1}`). -/
abbrev S3 := Fin 6

def s3Mul (x y : S3) : S3 :=
  let a := x.val % 3; let b := x.val / 3
  let c := y.val % 3; let d := y.val / 3
  let c' := if b = 1 then (3 - c) % 3 else c
  let rot := (a + c') % 3
  let fl := (b + d) % 2
  ⟨rot + 3 * fl, by omega⟩

def s3Inv (x : S3) : S3 :=
  let a := x.val % 3; let b := x.val / 3
  if b = 1 then x else ⟨(3 - a) % 3, by omega⟩

def grpS3 : Grp S3 where
  mul := s3Mul
  one := ⟨0, by decide⟩
  inv := s3Inv
  mul_assoc := by decide
  one_mul := by decide
  mul_one := by decide
  inv_mul_cancel := by decide
  mul_inv_cancel := by decide

/-- **Theorem 3.5 (`S₃` Is Strictly Non-Abelian):** -/
theorem grpS3_nonabelian :
    grpS3.mul ⟨1, by decide⟩ ⟨3, by decide⟩ ≠ grpS3.mul ⟨3, by decide⟩ ⟨1, by decide⟩ := by
  decide

/-- **Finite Instance 3 (`cmS3Inner`):** Strictly non-Abelian inner crossed module
    `(S₃ --id--> S₃, conj)` with nontrivial Peiffer conjugation in `H_2g = S₃`. -/
def cmS3Inner : CrossedModule S3 S3 where
  grpH := grpS3
  grpG := grpS3
  bdry := fun h => h
  act  := fun g h => grpS3.mul (grpS3.mul g h) (grpS3.inv g)
  bdry_mul := by decide
  act_one := by decide
  act_mul_g := by decide
  act_mul_h := by decide
  equivariance := by decide
  peiffer := by decide

/-- **Finite Instance 4 (`cmS3NormalZ3`):** Non-Abelian normal-subgroup crossed module
    `(A₃ ≅ ℤ/3 ↪ S₃, conj)` where odd elements of `S₃` invert `A₃`. -/
def cmS3NormalZ3 : CrossedModule (Fin 3) S3 where
  grpH := grpZ3
  grpG := grpS3
  bdry := fun h => ⟨h.val, by omega⟩
  act  := fun g h => if g.val / 3 = 1 then grpZ3.inv h else h
  bdry_mul := by decide
  act_one := by decide
  act_mul_g := by decide
  act_mul_h := by decide
  equivariance := by decide
  peiffer := by decide

/-- Non-Abelian quaternion group `Q₈ = {±1, ±i, ±j, ±k}` encoded on `Fin 8` via
    `x = 2 * axis + sign` (`axis ∈ {0:1, 1:i, 2:j, 3:k}`, `sign ∈ {0:+, 1:-}`). -/
abbrev Q8 := Fin 8

def q8AxisMul (ax ay : Nat) : Nat :=
  if ax = 0 then ay % 4
  else if ay = 0 then ax % 4
  else if ax = ay then 0
  else match ax, ay with
    | 1, 2 => 3
    | 2, 3 => 1
    | 3, 1 => 2
    | 2, 1 => 3
    | 3, 2 => 1
    | _, _ => 2

def q8ExtraSign (ax ay : Nat) : Nat :=
  if ax = 0 || ay = 0 then 0
  else if ax = ay then 1
  else match ax, ay with
    | 1, 2 => 0
    | 2, 3 => 0
    | 3, 1 => 0
    | _, _ => 1

def q8Mul (x y : Q8) : Q8 :=
  let ax := x.val / 2; let sx := x.val % 2
  let ay := y.val / 2; let sy := y.val % 2
  let az := q8AxisMul ax ay % 4
  let ex := q8ExtraSign ax ay
  ⟨2 * az + (sx + sy + ex) % 2, by omega⟩

def q8Inv (x : Q8) : Q8 :=
  let ax := x.val / 2; let sx := x.val % 2
  if ax = 0 then x else ⟨2 * ax + (1 - sx), by omega⟩

def grpQ8 : Grp Q8 where
  mul := q8Mul
  one := ⟨0, by decide⟩
  inv := q8Inv
  mul_assoc := by decide
  one_mul := by decide
  mul_one := by decide
  inv_mul_cancel := by decide
  mul_inv_cancel := by decide

/-- **Theorem 3.6 (`Q₈` Is Strictly Non-Abelian and Central Quotient Yields `V₄`):**
    The central-extension crossed module `cmQ8CentralV4 : (Q₈ → V₄, conj)` satisfies all
    crossed-module axioms with strictly non-Abelian `H_2g = Q₈` and central kernel
    `A = {+1, -1} ≅ ℤ/2`. -/
def cmQ8CentralV4 : CrossedModule Q8 (Fin 4) where
  grpH := grpQ8
  grpG := grpV4
  bdry := fun h => ⟨h.val / 2, by omega⟩
  act  := fun g h =>
    -- Conjugate by representative `2*g` in Q₈ (independent of sign since ±1 is central!)
    let rep : Q8 := ⟨2 * g.val, by omega⟩
    grpQ8.mul (grpQ8.mul rep h) (grpQ8.inv rep)
  bdry_mul := by decide
  act_one := by decide
  act_mul_g := by decide
  act_mul_h := by decide
  equivariance := by decide
  peiffer := by decide

theorem grpQ8_nonabelian_and_central_ker :
    (grpQ8.mul ⟨2, by decide⟩ ⟨4, by decide⟩ ≠ grpQ8.mul ⟨4, by decide⟩ ⟨2, by decide⟩) ∧
    (∀ h : Q8, cmQ8CentralV4.bdry h = grpV4.one ↔ (h = ⟨0, by decide⟩ ∨ h = ⟨1, by decide⟩)) := by
  decide

/-- **Finite Instance 6 (`cmNonAbelianPostnikov`):** Direct product
    `cmZ4Twist × cmS3Inner` — a strictly non-Abelian crossed module in BOTH `H_2g` and `G`
    whose Postnikov 3-cocycle is strictly non-vanishing! -/
def cmNonAbelianPostnikov := cmProd cmZ4Twist cmS3Inner

def secNonAbelianPostnikov : CrossedSection cmNonAbelianPostnikov grpZ2 where
  sec := fun q => (secZ4Twist.sec q, ⟨0, by decide⟩)
  lift := fun q1 q2 => (secZ4Twist.lift q1 q2, ⟨0, by decide⟩)
  lift_bdry := by decide

/-- **Theorem 3.7 (Strictly Non-Abelian 2-Group With Non-Vanishing Postnikov Obstruction):**
    `cmNonAbelianPostnikov = cmZ4Twist × cmS3Inner` is non-Abelian in both `H_2g` and `G`
    AND carries a strictly nonzero Postnikov 3-cocycle value `(2, 0) ≠ (0, 0)` at `(1, 1, 1)`. -/
theorem nonabelian_2group_nontrivial_postnikov :
    let x : Fin 4 × S3 := (⟨0, by decide⟩, ⟨1, by decide⟩)
    let y : Fin 4 × S3 := (⟨0, by decide⟩, ⟨3, by decide⟩)
    cmNonAbelianPostnikov.grpH.mul x y ≠ cmNonAbelianPostnikov.grpH.mul y x ∧
    postnikovK secNonAbelianPostnikov ⟨1, by decide⟩ ⟨1, by decide⟩ ⟨1, by decide⟩ ≠
      cmNonAbelianPostnikov.grpH.one := by
  decide

/-- **Theorem 3.8 (Naive Un-Whiskered Edge Update Breaks Fake-Flatness Witness):**
    On `cmS3Inner`, updating edge `g₁₂` by `∂(η₁₂)` without the whiskered face
    factor `α_{g₀₁}(η₁₂⁻¹)` strictly violates fake-flatness on an initially fake-flat
    triangle, whereas the whiskered 2-gauge transform preserves fake-flatness! -/
theorem unwhiskered_2gauge_breaks_fakeFlat_witness :
    let g01 : S3 := ⟨3, by decide⟩
    let g12 : S3 := ⟨1, by decide⟩
    let g02 : S3 := grpS3.mul g01 g12
    let h012 : S3 := ⟨0, by decide⟩
    let eta01 : S3 := ⟨0, by decide⟩
    let eta12 : S3 := ⟨1, by decide⟩
    let eta02 : S3 := ⟨0, by decide⟩
    IsFakeFlatTri cmS3Inner g01 g12 g02 h012 ∧
    IsFakeFlatTri cmS3Inner (gauge2Edge cmS3Inner eta01 g01) (gauge2Edge cmS3Inner eta12 g12)
      (gauge2Edge cmS3Inner eta02 g02) (gauge2Face cmS3Inner g01 eta01 eta12 eta02 h012) ∧
    ¬ IsFakeFlatTri cmS3Inner (gauge2Edge cmS3Inner eta01 g01) (gauge2Edge cmS3Inner eta12 g12)
      (gauge2Edge cmS3Inner eta02 g02)
      (grpS3.mul (grpS3.mul eta02 h012) (grpS3.inv eta12)) := by
  refine ⟨?_, ?_, ?_⟩
  · unfold IsFakeFlatTri triFakeCurv cmS3Inner; decide
  · apply fakeFlat_2gauge_invariant cmS3Inner
    unfold IsFakeFlatTri triFakeCurv cmS3Inner; decide
  · unfold IsFakeFlatTri triFakeCurv gauge2Edge cmS3Inner; decide

end PostnikovTheory

/-! ## Section 4: Discrete Causal Factorization Algebras & Postnikov Gluing Obstruction -/

section CausalFactorizationAlgebras

/-- Finite strict causal site `(Fin n, lt)` with irreflexive, transitive causal precedence. -/
structure FiniteCausalSite (n : Nat) where
  lt        : Fin n → Fin n → Bool
  lt_irrefl : ∀ x : Fin n, lt x x = false
  lt_trans  : ∀ {x y z : Fin n}, lt x y = true → lt y z = true → lt x z = true

/-- A discrete spacetime region represented as a decidable predicate `Fin n → Bool`. -/
abbrev Reg (n : Nat) := Fin n → Bool

def regSub {n : Nat} (U V : Reg n) : Prop :=
  ∀ x : Fin n, U x = true → V x = true

def regDisjoint {n : Nat} (U1 U2 : Reg n) : Prop :=
  ∀ x : Fin n, ¬ (U1 x = true ∧ U2 x = true)

/-- Causal convexity of a region `U`: every event lying causally between two events
    of `U` belongs to `U`. -/
def IsCausallyConvex {n : Nat} (P : FiniteCausalSite n) (U : Reg n) : Prop :=
  ∀ x y z : Fin n, U x = true → U z = true → P.lt x y = true → P.lt y z = true → U y = true

/-- Benini--Perin--Schenkel time-orderable disjoint pair `(U₁, U₂)`:
    disjoint regions with NO causal paths from `U₂` to `U₁`. -/
def TimeOrderable {n : Nat} (P : FiniteCausalSite n) (U1 U2 : Reg n) : Prop :=
  regDisjoint U1 U2 ∧ ∀ x y : Fin n, U1 x = true → U2 y = true → P.lt y x = false

/-- Einstein spacelike causal disjointness: disjoint regions with NO causal paths in
    either direction between `U₁` and `U₂`. -/
def CausallyDisjoint {n : Nat} (P : FiniteCausalSite n) (U1 U2 : Reg n) : Prop :=
  regDisjoint U1 U2 ∧
  (∀ x y : Fin n, U1 x = true → U2 y = true → P.lt x y = false ∧ P.lt y x = false)

/-- **Theorem 4.1 (Spacelike Disjointness Implies Bilateral Time-Orderability):** -/
theorem causallyDisjoint_iff_bilateral_timeOrderable {n : Nat} (P : FiniteCausalSite n)
    (U1 U2 : Reg n) :
    CausallyDisjoint P U1 U2 ↔ (TimeOrderable P U1 U2 ∧ TimeOrderable P U2 U1) := by
  unfold CausallyDisjoint TimeOrderable regDisjoint
  constructor
  · intro ⟨hdisj, hno⟩
    refine ⟨⟨hdisj, fun x y hx hy => (hno x y hx hy).2⟩,
            ⟨fun x ⟨h2, h1⟩ => hdisj x ⟨h1, h2⟩, fun x y hx hy => (hno y x hy hx).1⟩⟩
  · intro ⟨⟨hdisj, h21⟩, ⟨_, h12⟩⟩
    exact ⟨hdisj, fun x y hx hy => ⟨h12 y x hy hx, h21 x y hx hy⟩⟩

/-- Closed Alexandrov causal diamond `D(a, b) = { z | (a = z ∨ a ≺ z) ∧ (z = b ∨ z ≺ b) }`. -/
def causalDiamond {n : Nat} (P : FiniteCausalSite n) (a b : Fin n) : Reg n :=
  fun z => ((a == z) || P.lt a z) && ((z == b) || P.lt z b)

/-- **Theorem 4.2 (Every Alexandrov Causal Diamond Is Causally Convex):** -/
theorem causalDiamond_is_convex {n : Nat} (P : FiniteCausalSite n) (a b : Fin n) :
    IsCausallyConvex P (causalDiamond P a b) := by
  intro x y z hx hz hxy hyz
  unfold causalDiamond at *
  simp only [Bool.and_eq_true, Bool.or_eq_true, beq_iff_eq] at hx hz ⊢
  constructor
  · cases hx.1 with
    | inl hax => exact Or.inr (hax ▸ hxy)
    | inr hax => exact Or.inr (P.lt_trans hax hxy)
  · cases hz.2 with
    | inl hzb => exact Or.inr (hzb ▸ hyz)
    | inr hzb => exact Or.inr (P.lt_trans hyz hzb)

/-- Abstract **Discrete Causal Prefactorization Algebra** over a finite causal site `P`
    valued in observable spaces `Obs : Reg n → Type` with unit elements, extension maps,
    and binary factorization products over time-orderable disjoint pairs. -/
structure CausalPrefactAlg {n : Nat} (P : FiniteCausalSite n) where
  Obs      : Reg n → Type
  unit     : ∀ U : Reg n, Obs U
  ext      : ∀ {U V : Reg n}, regSub U V → Obs U → Obs V
  factMul  : ∀ {U1 U2 V : Reg n}, TimeOrderable P U1 U2 → regSub U1 V → regSub U2 V →
               Obs U1 → Obs U2 → Obs V
  ext_refl : ∀ (U : Reg n) (a : Obs U), ext (fun _ h => h) a = a
  ext_comp : ∀ {U V W : Reg n} (hUV : regSub U V) (hVW : regSub V W) (a : Obs U),
               ext hVW (ext hUV a) = ext (fun x hx => hVW x (hUV x hx)) a
  fact_unit_left : ∀ {U1 U2 V : Reg n} (hto : TimeOrderable P U1 U2)
               (h1 : regSub U1 V) (h2 : regSub U2 V) (b : Obs U2),
               factMul hto h1 h2 (unit U1) b = ext h2 b
  fact_unit_right : ∀ {U1 U2 V : Reg n} (hto : TimeOrderable P U1 U2)
               (h1 : regSub U1 V) (h2 : regSub U2 V) (a : Obs U1),
               factMul hto h1 h2 a (unit U2) = ext h1 a
  fact_assoc : ∀ {U1 U2 U3 W12 W23 V : Reg n}
               (h12 : TimeOrderable P U1 U2) (h23 : TimeOrderable P U2 U3)
               (h12_3 : TimeOrderable P W12 U3) (h1_23 : TimeOrderable P U1 W23)
               (s1W : regSub U1 W12) (s2W : regSub U2 W12) (sW12V : regSub W12 V)
               (s2W' : regSub U2 W23) (s3W' : regSub U3 W23) (sW23V : regSub W23 V)
               (s1V : regSub U1 V) (s3V : regSub U3 V)
               (a : Obs U1) (b : Obs U2) (c : Obs U3),
               factMul h12_3 sW12V s3V (factMul h12 s1W s2W a b) c =
               factMul h1_23 s1V sW23V a (factMul h23 s2W' s3W' b c)
  spacelike_comm : ∀ {U1 U2 V : Reg n} (hcd : CausallyDisjoint P U1 U2)
               (h1 : regSub U1 V) (h2 : regSub U2 V) (a : Obs U1) (b : Obs U2),
               factMul ((causallyDisjoint_iff_bilateral_timeOrderable P U1 U2).mp hcd).1 h1 h2 a b =
               factMul ((causallyDisjoint_iff_bilateral_timeOrderable P U1 U2).mp hcd).2 h2 h1 b a

/-- A local 2-gauge-invariant observable functional `f : Cfg → Int` invariant under a
    higher-gauge equivalence relation `GaugeEq`. -/
structure LocalGaugeObs (Cfg : Type) (GaugeEq : Cfg → Cfg → Prop) where
  eval      : Cfg → Int
  gauge_inv : ∀ {c1 c2 : Cfg}, GaugeEq c1 c2 → eval c1 = eval c2

/-- **Theorem 4.3 (Constructive 2-Gauge-Invariant Causal Factorization Algebra):**
    Over ANY finite causal site `P` and ANY higher-gauge configuration space `Cfg`
    modulo 1-gauge and edge 2-gauge equivalence `GaugeEq`, the family of
    2-gauge-invariant local observable algebras forms a bona fide discrete
    `CausalPrefactAlg P` obeying exact functoriality, unitality, associativity,
    and Einstein spacelike commutativity! -/
def higherGaugeFactorizationAlgebra {n : Nat} (P : FiniteCausalSite n)
    (Cfg : Type) (GaugeEq : Cfg → Cfg → Prop) : CausalPrefactAlg P where
  Obs := fun _ => LocalGaugeObs Cfg GaugeEq
  unit := fun _ => ⟨fun _ => 1, fun _ => rfl⟩
  ext := fun _ a => a
  factMul := fun _ _ _ a b =>
    ⟨fun c => a.eval c * b.eval c, fun h => by rw [a.gauge_inv h, b.gauge_inv h]⟩
  ext_refl := fun _ _ => rfl
  ext_comp := fun _ _ _ => rfl
  fact_unit_left := fun _ _ _ b => by
    cases b with
    | mk ev gi =>
        congr 1; funext c; exact Int.one_mul (ev c)
  fact_unit_right := fun _ _ _ a => by
    cases a with
    | mk ev gi =>
        congr 1; funext c; exact Int.mul_one (ev c)
  fact_assoc := fun _ _ _ _ _ _ _ _ _ _ _ _ a b c => by
    cases a; cases b; cases c
    congr 1; funext x; exact Int.mul_assoc _ _ _
  spacelike_comm := fun _ _ _ a b => by
    cases a; cases b
    congr 1; funext x; exact Int.mul_comm _ _

/-- **Theorem 4.4 (2-Gauge Equivariance of Factored Observables):**
    For any two local 2-gauge-invariant observables `O₁ ∈ F(U₁)` and `O₂ ∈ F(U₂)`,
    their factorization product evaluates identically on any 1-gauge or edge 2-gauge
    equivalent higher-gauge configurations `c₁ ∼ c₂`. -/
theorem higherGauge_fact_equivariant {n : Nat} (P : FiniteCausalSite n)
    {Cfg : Type} {GaugeEq : Cfg → Cfg → Prop}
    {U1 U2 V : Reg n} (hto : TimeOrderable P U1 U2)
    (h1 : regSub U1 V) (h2 : regSub U2 V)
    (a : (higherGaugeFactorizationAlgebra P Cfg GaugeEq).Obs U1)
    (b : (higherGaugeFactorizationAlgebra P Cfg GaugeEq).Obs U2)
    {c1 c2 : Cfg} (heq : GaugeEq c1 c2) :
    ((higherGaugeFactorizationAlgebra P Cfg GaugeEq).factMul hto h1 h2 a b).eval c1 =
    ((higherGaugeFactorizationAlgebra P Cfg GaugeEq).factMul hto h1 h2 a b).eval c2 :=
  ((higherGaugeFactorizationAlgebra P Cfg GaugeEq).factMul hto h1 h2 a b).gauge_inv heq

/-! ### Tetrahedral Boundary Patch Gluing vs. Postnikov Factorization Obstruction -/

/-- A 2-connection on the 3-simplex `Δ³ = (0, 1, 2, 3)` over a crossed module `M`:
    6 edge 1-connections `g_ij ∈ G` and 4 face 2-connections `h_ijk ∈ H_2g`. -/
structure Simplex2Conn (H G : Type) where
  g01  : G
  g12  : G
  g23  : G
  g02  : G
  g13  : G
  g03  : G
  h012 : H
  h013 : H
  h023 : H
  h123 : H

/-- Local boundary patch admissibility: all four triangular boundary faces of `Δ³`
    satisfy fake-flatness individually AND agree on every shared edge. -/
def BoundaryLocallyAdmissible {H G : Type} (M : CrossedModule H G) (C : Simplex2Conn H G) : Prop :=
  IsFakeFlatTri M C.g01 C.g12 C.g02 C.h012 ∧
  IsFakeFlatTri M C.g02 C.g23 C.g03 C.h023 ∧
  IsFakeFlatTri M C.g01 C.g13 C.g03 C.h013 ∧
  IsFakeFlatTri M C.g12 C.g23 C.g13 C.h123

/-- Global bulk gluing admissibility: the 2-connection is locally admissible on all four
    boundary faces AND has vanishing bulk tetrahedral 3-curvature (`δ_α = 1_H`). -/
def BulkGloballyAdmissible {H G : Type} (M : CrossedModule H G) (C : Simplex2Conn H G) : Prop :=
  BoundaryLocallyAdmissible M C ∧
  tetraCurv M C.g01 C.h012 C.h013 C.h023 C.h123 = M.grpH.one

/-- Apply an arbitrary edge 2-gauge transformation `η ∈ H_2g⁶` to a `Simplex2Conn`. -/
def applySimplex2Gauge {H G : Type} (M : CrossedModule H G)
    (C : Simplex2Conn H G) (e01 e12 e23 e02 e13 e03 : H) : Simplex2Conn H G where
  g01 := gauge2Edge M e01 C.g01
  g12 := gauge2Edge M e12 C.g12
  g23 := gauge2Edge M e23 C.g23
  g02 := gauge2Edge M e02 C.g02
  g13 := gauge2Edge M e13 C.g13
  g03 := gauge2Edge M e03 C.g03
  h012 := gauge2Face M C.g01 e01 e12 e02 C.h012
  h013 := gauge2Face M C.g01 e01 e13 e03 C.h013
  h023 := gauge2Face M C.g02 e02 e23 e03 C.h023
  h123 := gauge2Face M C.g12 e12 e23 e13 C.h123

/-- **Theorem 4.5 (Universal 2-Gauge Invariance of Bulk Factorization Admissibility):**
    For EVERY crossed module `M`, a 3-simplex configuration `C` is globally bulk-admissible
    if and only if every edge 2-gauge transform `applySimplex2Gauge M C η` is globally
    bulk-admissible. -/
theorem bulk_admissible_2gauge_preserved {H G : Type} (M : CrossedModule H G)
    (C : Simplex2Conn H G) (e01 e12 e23 e02 e13 e03 : H)
    (hbul : BulkGloballyAdmissible M C) :
    BulkGloballyAdmissible M (applySimplex2Gauge M C e01 e12 e23 e02 e13 e03) := by
  rcases hbul with ⟨⟨h1, h2, h3, h4⟩, hcurv⟩
  refine ⟨⟨fakeFlat_2gauge_invariant M _ _ _ _ _ _ _ h1,
           fakeFlat_2gauge_invariant M _ _ _ _ _ _ _ h2,
           fakeFlat_2gauge_invariant M _ _ _ _ _ _ _ h3,
           fakeFlat_2gauge_invariant M _ _ _ _ _ _ _ h4⟩, ?_⟩
  dsimp only [applySimplex2Gauge]
  rw [tetraDefect_2gauge_strictly_invariant M _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ h1 h2 h3 h4]
  exact hcurv

/-- Concrete boundary 2-connection on `Δ³` over `ℤ/4` witnessing the Postnikov
    factorization gluing obstruction. -/
def obstructedBoundaryZ4 : Simplex2Conn (Fin 4) (Fin 4) where
  g01 := ⟨1, by decide⟩; g12 := ⟨1, by decide⟩; g23 := ⟨1, by decide⟩
  g02 := ⟨0, by decide⟩; g13 := ⟨0, by decide⟩; g03 := ⟨1, by decide⟩
  h012 := ⟨1, by decide⟩; h013 := ⟨0, by decide⟩
  h023 := ⟨0, by decide⟩; h123 := ⟨1, by decide⟩

/-- **Theorem 4.6 (Postnikov Factorization Gluing Obstruction & 2-Gauge Irreducibility):**
    On `obstructedBoundaryZ4` over `cmZ4Twist`:
    1. Every individual boundary face patch satisfies fake-flatness (`BoundaryLocallyAdmissible`);
    2. NO edge 2-gauge transformation `η ∈ (ℤ/4)⁶` can glue these boundary patches into
       a defect-free global bulk configuration (`¬ BulkGloballyAdmissible (applySimplex2Gauge ...)`);
    3. Under the trivial-action model `cmZ4Triv` (and any 1-gauge-only audit), the EXACT
       same boundary data glues globally with zero residual (`BulkGloballyAdmissible cmZ4Triv`). -/
theorem postnikov_blocks_global_bulk_factorization :
    BoundaryLocallyAdmissible cmZ4Twist obstructedBoundaryZ4 ∧
    (∀ e01 e12 e23 e02 e13 e03 : Fin 4,
      ¬ BulkGloballyAdmissible cmZ4Twist
          (applySimplex2Gauge cmZ4Twist obstructedBoundaryZ4 e01 e12 e23 e02 e13 e03)) ∧
    BulkGloballyAdmissible cmZ4Triv obstructedBoundaryZ4 := by
  have hLocTwist : BoundaryLocallyAdmissible cmZ4Twist obstructedBoundaryZ4 := by
    unfold BoundaryLocallyAdmissible IsFakeFlatTri triFakeCurv obstructedBoundaryZ4 cmZ4Twist
    decide
  refine ⟨hLocTwist, ?_, ?_⟩
  · intro e01 e12 e23 e02 e13 e03 hbul
    rcases hLocTwist with ⟨h1, h2, h3, h4⟩
    have hcurv := hbul.2
    dsimp only [applySimplex2Gauge] at hcurv
    rw [tetraDefect_2gauge_strictly_invariant cmZ4Twist _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ h1 h2 h3 h4] at hcurv
    have hne : tetraCurv cmZ4Twist obstructedBoundaryZ4.g01 obstructedBoundaryZ4.h012
        obstructedBoundaryZ4.h013 obstructedBoundaryZ4.h023 obstructedBoundaryZ4.h123 ≠
        cmZ4Twist.grpH.one := by
      unfold tetraCurv obstructedBoundaryZ4 cmZ4Twist; decide
    exact hne hcurv
  · unfold BulkGloballyAdmissible BoundaryLocallyAdmissible IsFakeFlatTri triFakeCurv
      tetraCurv obstructedBoundaryZ4 cmZ4Triv
    decide

/-- Compensated vanishing-defect boundary 2-connection on `Δ³` over `cmZ4Twist`. -/
def glueableBoundaryZ4 : Simplex2Conn (Fin 4) (Fin 4) where
  g01 := ⟨1, by decide⟩; g12 := ⟨1, by decide⟩; g23 := ⟨1, by decide⟩
  g02 := ⟨0, by decide⟩; g13 := ⟨0, by decide⟩; g03 := ⟨1, by decide⟩
  h012 := ⟨1, by decide⟩; h013 := ⟨2, by decide⟩
  h023 := ⟨0, by decide⟩; h123 := ⟨1, by decide⟩

/-- **Theorem 4.7 (Constructive Gluing Criterion Under Vanishing Defect):**
    When the 3-cell defect vanishes (`h₀₁₃ = 2` compensating the Postnikov sign flip),
    the local boundary patches glue cleanly into a defect-free global bulk configuration
    on `cmZ4Twist` whose entire edge 2-gauge orbit remains globally bulk-admissible. -/
theorem vanishing_defect_glues_bulk_factorization :
    BulkGloballyAdmissible cmZ4Twist glueableBoundaryZ4 ∧
    (∀ e01 e12 e23 e02 e13 e03 : Fin 4,
      BulkGloballyAdmissible cmZ4Twist
        (applySimplex2Gauge cmZ4Twist glueableBoundaryZ4 e01 e12 e23 e02 e13 e03)) := by
  have hBase : BulkGloballyAdmissible cmZ4Twist glueableBoundaryZ4 := by
    unfold BulkGloballyAdmissible BoundaryLocallyAdmissible IsFakeFlatTri triFakeCurv
      tetraCurv glueableBoundaryZ4 cmZ4Twist
    decide
  exact ⟨hBase, fun e01 e12 e23 e02 e13 e03 =>
    bulk_admissible_2gauge_preserved cmZ4Twist glueableBoundaryZ4 e01 e12 e23 e02 e13 e03 hBase⟩

/-- Projection forgetting 2-cell surface holonomies and retaining only the 1-skeleton
    edge 1-connections `(g₀₁, g₁₂, g₂₃, g₀₂, g₁₃, g₀₃)`. -/
def forgetToOneGauge {H G : Type} (C : Simplex2Conn H G) : G × G × G × G × G × G :=
  (C.g01, C.g12, C.g23, C.g02, C.g13, C.g03)

/-- **Theorem 4.8 (1-Gauge Blindness to Postnikov Factorization Obstructions):**
    `obstructedBoundaryZ4` and `glueableBoundaryZ4` have BIT-FOR-BIT IDENTICAL
    1-skeleton edge connections (`forgetToOneGauge`), so ANY diagnostic depending
    exclusively on 1-form edge connections (including every ordinary 1-gauge cellular
    sheaf audit over `G`) outputs identical verdicts on an obstructed and an unobstructed
    3-simplex! -/
theorem one_gauge_blindness_to_postnikov :
    forgetToOneGauge obstructedBoundaryZ4 = forgetToOneGauge glueableBoundaryZ4 ∧
    (∀ {Out : Type} (diag : (Fin 4 × Fin 4 × Fin 4 × Fin 4 × Fin 4 × Fin 4) → Out),
      diag (forgetToOneGauge obstructedBoundaryZ4) = diag (forgetToOneGauge glueableBoundaryZ4)) ∧
    ¬ BulkGloballyAdmissible cmZ4Twist obstructedBoundaryZ4 ∧
    BulkGloballyAdmissible cmZ4Twist glueableBoundaryZ4 := by
  have hEq : forgetToOneGauge obstructedBoundaryZ4 = forgetToOneGauge glueableBoundaryZ4 := rfl
  refine ⟨hEq, fun diag => congrArg diag hEq, ?_, vanishing_defect_glues_bulk_factorization.1⟩
  intro hOb
  have hNo := postnikov_blocks_global_bulk_factorization.2.1
    ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩
  have hId : applySimplex2Gauge cmZ4Twist obstructedBoundaryZ4
      ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩ ⟨0, by decide⟩ =
      obstructedBoundaryZ4 := rfl
  rw [hId] at hNo
  exact hNo hOb

end CausalFactorizationAlgebras

end Noetarium.CFSEOS.HigherGaugeFactorization

/-! ## Axiom Verification Audit (Standard Lean 4 Axioms Only) -/
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.strict2grp_interchange_law
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.edge_2gauge_group_action
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.discrete_2group_bianchi_identity
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.tetraDefect_2gauge_strictly_invariant
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.postnikov_k_is_3cocycle
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.z4_postnikov_noncoboundary_separation
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.postnikov_blocks_global_bulk_factorization
#print axioms Noetarium.CFSEOS.HigherGaugeFactorization.one_gauge_blindness_to_postnikov
