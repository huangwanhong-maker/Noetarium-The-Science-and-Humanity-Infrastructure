import Noetarium.Kernel.Verdict

/-!
# Noetarium.Field.ProofSpacetime

Field-theoretic and dynamical formalisation of proof spacetime over a rigid
kernel (ADR 0219):
1. `ProofComplex`: finite causal 2-complex (0-cells propositions, 1-cells
   derivations, 2-cells proof homotopies) with oriented integer boundary maps
   and machine-checked `∂₁ ∘ ∂₂ = 0` on arbitrary formal 2-chains.
2. `FieldAction`, `GeodesicProof`, and `WardSoundness`: non-negative kinetic
   plus interaction action `S = S_kin + S_int`, geodesic optimality and strict
   action-gap uniqueness, and Ward-Takahashi symmetry/subject-reduction
   invariance under derivation composition and iterated reduction.
3. `InvariantFiberSystem`: coupled evolving state `S_t = (G_t, X_t)` with
   invariant map `I : G × X → A`, fiber `I⁻¹(I₀)`, trajectory invariance, and
   exact formal separation between `ConservativeClosure` (`Sem(S_t) ⊆ Sem(K₀)`)
   and `OpenEmergence` (`¬ (Sem(S_{t+1}) ⊆ Sem(S_t))` while `I(S_{t+1}) = I₀`).
-/

universe u v w z

namespace Noetarium.Field

/-! ## 1. Elementary Finite Integer Sums for Discrete Homology -/

/-- Exact integer sum of `f` over a finite list of cells. -/
def sumInt {α : Type u} : List α → (α → Int) → Int
  | [], _ => 0
  | x :: xs, f => f x + sumInt xs f

theorem sumInt_zero {α : Type u} (xs : List α) :
    sumInt xs (fun _ => 0) = 0 := by
  induction xs with
  | nil => rfl
  | cons _ rest ih =>
    simp only [sumInt, ih]
    omega

theorem sumInt_congr {α : Type u} (xs : List α) (f g : α → Int)
    (h : ∀ x : α, f x = g x) :
    sumInt xs f = sumInt xs g := by
  induction xs with
  | nil => rfl
  | cons x rest ih =>
    simp only [sumInt, h x, ih]

theorem sumInt_add {α : Type u} (xs : List α) (f g : α → Int) :
    sumInt xs (fun x => f x + g x) = sumInt xs f + sumInt xs g := by
  induction xs with
  | nil =>
    simp only [sumInt]
    omega
  | cons x rest ih =>
    simp only [sumInt, ih]
    omega

theorem sumInt_mul_left {α : Type u} (xs : List α) (k : Int) (f : α → Int) :
    sumInt xs (fun x => k * f x) = k * sumInt xs f := by
  induction xs with
  | nil =>
    simp only [sumInt]
    exact (Int.mul_zero k).symm
  | cons x rest ih =>
    simp only [sumInt]
    rw [ih, ← Int.mul_add]

theorem sumInt_mul_right {α : Type u} (xs : List α) (f : α → Int) (k : Int) :
    sumInt xs (fun x => f x * k) = sumInt xs f * k := by
  induction xs with
  | nil =>
    simp only [sumInt]
    exact (Int.zero_mul k).symm
  | cons x rest ih =>
    simp only [sumInt]
    rw [ih, ← Int.add_mul]

theorem sumInt_swap {α : Type u} {β : Type v}
    (xs : List α) (ys : List β) (h : α → β → Int) :
    sumInt xs (fun x => sumInt ys (fun y => h x y)) =
    sumInt ys (fun y => sumInt xs (fun x => h x y)) := by
  induction xs with
  | nil =>
    simp only [sumInt]
    exact (sumInt_zero ys).symm
  | cons x rest ih =>
    simp only [sumInt]
    rw [ih, ← sumInt_add]

/-! ## 2. Causal Proof 2-Complex and `∂₁ ∘ ∂₂ = 0` -/

/-- A finite causal 2-complex representing a proof spacetime:
    - 0-cells `V` are propositions carrying a strict causal rank `causalRank`;
    - 1-cells `E` are oriented derivations from `src e` to `tgt e` with integer
      incidence `d1 e v`;
    - 2-cells `F` are proof homotopies between derivation paths with integer
      incidence `d2 f e` satisfying the chain-complex law `∂₁ ∘ ∂₂ = 0`. -/
structure ProofComplex (V : Type u) (E : Type v) (F : Type w) where
  vertices : List V
  edges : List E
  faces : List F
  causalRank : V → Nat
  src : E → V
  tgt : E → V
  causal_strict : ∀ e : E, e ∈ edges → causalRank (src e) < causalRank (tgt e)
  d1 : E → V → Int
  d2 : F → E → Int
  boundary_sq_zero : ∀ (f : F) (v : V), sumInt edges (fun e => d2 f e * d1 e v) = 0

/-- Boundary operator `∂₁ : C₁(K; ℤ) → C₀(K; ℤ)` on formal 1-chains. -/
def ProofComplex.boundary1 {V : Type u} {E : Type v} {F : Type w}
    (K : ProofComplex V E F) (c1 : E → Int) (v : V) : Int :=
  sumInt K.edges (fun e => c1 e * K.d1 e v)

/-- Boundary operator `∂₂ : C₂(K; ℤ) → C₁(K; ℤ)` on formal 2-chains. -/
def ProofComplex.boundary2 {V : Type u} {E : Type v} {F : Type w}
    (K : ProofComplex V E F) (c2 : F → Int) (e : E) : Int :=
  sumInt K.faces (fun f => c2 f * K.d2 f e)

/-- **Causal Acyclicity of Derivations:** no derivation 1-cell in a causal
    `ProofComplex` can form a self-loop `src e = tgt e`. -/
theorem ProofComplex.causal_no_self_loop {V : Type u} {E : Type v} {F : Type w}
    (K : ProofComplex V E F) (e : E) (he : e ∈ K.edges) :
    K.src e ≠ K.tgt e := by
  intro hEq
  have hLt : K.causalRank (K.src e) < K.causalRank (K.tgt e) := K.causal_strict e he
  rw [hEq] at hLt
  omega

/-- **Linearity of `∂₁`:** the 1-chain boundary operator is additive. -/
theorem ProofComplex.boundary1_add {V : Type u} {E : Type v} {F : Type w}
    (K : ProofComplex V E F) (c1 c1' : E → Int) (v : V) :
    K.boundary1 (fun e => c1 e + c1' e) v = K.boundary1 c1 v + K.boundary1 c1' v := by
  unfold ProofComplex.boundary1
  have hSplit :
      sumInt K.edges (fun e => (c1 e + c1' e) * K.d1 e v) =
      sumInt K.edges (fun e => c1 e * K.d1 e v + c1' e * K.d1 e v) :=
    sumInt_congr K.edges _ _ (fun e => Int.add_mul (c1 e) (c1' e) (K.d1 e v))
  rw [hSplit, sumInt_add]

/-- **Chain-Complex Theorem (`∂₁ ∘ ∂₂ = 0` on Arbitrary 2-Chains):**
    every proof-homotopy 2-chain `c2 : F → Int` maps to a 1-cycle whose
    0-boundary vanishes identically at every proposition `v : V`. -/
theorem ProofComplex.boundary1_boundary2_eq_zero {V : Type u} {E : Type v} {F : Type w}
    (K : ProofComplex V E F) (c2 : F → Int) (v : V) :
    K.boundary1 (K.boundary2 c2) v = 0 := by
  unfold ProofComplex.boundary1 ProofComplex.boundary2
  have h1 :
      sumInt K.edges (fun e => sumInt K.faces (fun f => c2 f * K.d2 f e) * K.d1 e v) =
      sumInt K.edges (fun e => sumInt K.faces (fun f => (c2 f * K.d2 f e) * K.d1 e v)) :=
    sumInt_congr K.edges _ _
      (fun e => (sumInt_mul_right K.faces (fun f => c2 f * K.d2 f e) (K.d1 e v)).symm)
  rw [h1, sumInt_swap]
  have h2 :
      sumInt K.faces (fun f => sumInt K.edges (fun e => (c2 f * K.d2 f e) * K.d1 e v)) =
      sumInt K.faces (fun f => c2 f * sumInt K.edges (fun e => K.d2 f e * K.d1 e v)) :=
    sumInt_congr K.faces _ _ (fun f => by
      rw [← sumInt_mul_left]
      exact sumInt_congr K.edges _ _ (fun e => Int.mul_assoc (c2 f) (K.d2 f e) (K.d1 e v)))
  rw [h2]
  have h3 :
      sumInt K.faces (fun f => c2 f * sumInt K.edges (fun e => K.d2 f e * K.d1 e v)) =
      sumInt K.faces (fun _ => 0) :=
    sumInt_congr K.faces _ _ (fun f => by
      rw [K.boundary_sq_zero f v, Int.mul_zero])
  rw [h3, sumInt_zero]

/-! ### Concrete Verified Causal 2-Complex Witness -/

inductive TriVertex : Type where
  | p0 | p1 | p2
  deriving DecidableEq, Repr

inductive TriEdge : Type where
  | e01 | e12 | e02
  deriving DecidableEq, Repr

inductive TriFace : Type where
  | h012
  deriving DecidableEq, Repr

/-- Concrete causal triangle proof complex: two derivations `p0 → p1 → p2`
    homotopic via 2-cell `h012` to the direct lemma `p0 → p2`. -/
def triangleProofComplex : ProofComplex TriVertex TriEdge TriFace where
  vertices := [.p0, .p1, .p2]
  edges := [.e01, .e12, .e02]
  faces := [.h012]
  causalRank
    | .p0 => 0
    | .p1 => 1
    | .p2 => 2
  src
    | .e01 => .p0
    | .e12 => .p1
    | .e02 => .p0
  tgt
    | .e01 => .p1
    | .e12 => .p2
    | .e02 => .p2
  causal_strict := by
    intro e _
    cases e <;> decide
  d1
    | .e01, .p0 => -1
    | .e01, .p1 => 1
    | .e01, .p2 => 0
    | .e12, .p0 => 0
    | .e12, .p1 => -1
    | .e12, .p2 => 1
    | .e02, .p0 => -1
    | .e02, .p1 => 0
    | .e02, .p2 => 1
  d2
    | .h012, .e01 => 1
    | .h012, .e12 => 1
    | .h012, .e02 => -1
  boundary_sq_zero := by
    intro f v
    cases f <;> cases v <;> decide

theorem triangleProofComplex_homotopy_cycle (v : TriVertex) :
    triangleProofComplex.boundary1
      (triangleProofComplex.boundary2 (fun _ => 1)) v = 0 :=
  triangleProofComplex.boundary1_boundary2_eq_zero (fun _ => 1) v

/-! ## 3. Field Action Functional, Geodesic Proofs, and Ward-Takahashi Soundness -/

/-- Non-negative field-theoretic action functional `S = S_kin + S_int`
    assigning kinetic (propagator/step) and interaction (rule/merge) weights
    to derivations in `D`. -/
structure FieldAction (D : Type u) where
  sKin : D → Nat
  sInt : D → Nat

/-- Total action `S(d) = S_kin(d) + S_int(d)`. -/
def FieldAction.total {D : Type u} (A : FieldAction D) (d : D) : Nat :=
  A.sKin d + A.sInt d

/-- A derivation `d` is a geodesic proof (`δS = 0` global minimizer) over an
    admissible proof class `Adm` when `d` is admissible and attains minimal
    total action. -/
def GeodesicProof {D : Type u} (A : FieldAction D) (Adm : D → Prop) (d : D) : Prop :=
  Adm d ∧ ∀ d' : D, Adm d' → A.total d ≤ A.total d'

/-- Strict action gap around `dStar`: every distinct admissible derivation
    strictly exceeds `A.total dStar`. -/
def HasStrictActionGap {D : Type u} (A : FieldAction D) (Adm : D → Prop) (dStar : D) : Prop :=
  Adm dStar ∧ ∀ d' : D, Adm d' → d' ≠ dStar → A.total dStar < A.total d'

/-- **Action Non-Negativity Decomposition:** both kinetic and interaction terms
    are bounded above by the total action `S = S_kin + S_int`. -/
theorem FieldAction.components_le_total {D : Type u} (A : FieldAction D) (d : D) :
    A.sKin d ≤ A.total d ∧ A.sInt d ≤ A.total d := by
  unfold FieldAction.total
  omega

/-- **Minimal Action Uniqueness:** any two geodesic proofs of the same admissible
    judgment class achieve the exact same total action. -/
theorem geodesic_action_unique {D : Type u} (A : FieldAction D) (Adm : D → Prop)
    {d₁ d₂ : D} (h1 : GeodesicProof A Adm d₁) (h2 : GeodesicProof A Adm d₂) :
    A.total d₁ = A.total d₂ := by
  have h12 : A.total d₁ ≤ A.total d₂ := h1.2 d₂ h2.1
  have h21 : A.total d₂ ≤ A.total d₁ := h2.2 d₁ h1.1
  omega

/-- **Geodesic Optimality Uniqueness under Strict Action Gap:** if `dStar`
    enjoys a strict action gap over `Adm`, then `dStar` is a geodesic proof and
    is the UNIQUE geodesic proof in `Adm`. -/
theorem geodesic_unique_of_strict_gap {D : Type u} (A : FieldAction D) (Adm : D → Prop)
    {dStar : D} (hGap : HasStrictActionGap A Adm dStar) :
    GeodesicProof A Adm dStar ∧ ∀ d : D, GeodesicProof A Adm d → d = dStar := by
  constructor
  · refine ⟨hGap.1, ?_⟩
    intro d' hd'
    by_cases hEq : d' = dStar
    · rw [hEq]
      exact Nat.le_refl _
    · have hLt : A.total dStar < A.total d' := hGap.2 d' hd' hEq
      omega
  · intro d hd
    by_cases hEq : d = dStar
    · exact hEq
    · have hLt : A.total dStar < A.total d := hGap.2 d hd.1 hEq
      have hLe : A.total d ≤ A.total dStar := hd.2 dStar hGap.1
      omega

/-- **Ward-Takahashi Soundness (Symmetry Invariance = Subject Reduction):**
    a derivation transformation `sym : D → D` is Ward-sound over typing map
    `typeOf : D → Ty` and field action `A` when it preserves the target judgment
    type (subject reduction) and leaves the total action invariant (gauge
    symmetry). -/
structure WardSoundness {D : Type u} {Ty : Type v}
    (typeOf : D → Ty) (A : FieldAction D) (sym : D → D) : Prop where
  subject_reduction : ∀ d : D, typeOf (sym d) = typeOf d
  action_invariant : ∀ d : D, A.total (sym d) = A.total d

/-- Iterate a symmetry / reduction operator `n` times. -/
def iterateSym {D : Type u} (f : D → D) : Nat → D → D
  | 0, d => d
  | n + 1, d => f (iterateSym f n d)

/-- **Ward Composition Invariance Theorem:** composing two Ward-sound
    transformations produces a Ward-sound composite preserving both judgment
    types and field action. -/
theorem ward_comp_invariant {D : Type u} {Ty : Type v}
    {typeOf : D → Ty} {A : FieldAction D} {f g : D → D}
    (hf : WardSoundness typeOf A f) (hg : WardSoundness typeOf A g) :
    WardSoundness typeOf A (fun d => g (f d)) where
  subject_reduction := fun d => (hg.subject_reduction (f d)).trans (hf.subject_reduction d)
  action_invariant := fun d => (hg.action_invariant (f d)).trans (hf.action_invariant d)

/-- **Iterated Subject Reduction and Action Conservation:** any finite number of
    Ward-sound steps preserves both the judgment type and total field action. -/
theorem ward_iterate_invariant {D : Type u} {Ty : Type v}
    {typeOf : D → Ty} {A : FieldAction D} {f : D → D}
    (hf : WardSoundness typeOf A f) (n : Nat) (d : D) :
    typeOf (iterateSym f n d) = typeOf d ∧ A.total (iterateSym f n d) = A.total d := by
  induction n with
  | zero => exact ⟨rfl, rfl⟩
  | succ k ih =>
    simp only [iterateSym]
    exact ⟨(hf.subject_reduction _).trans ih.1, (hf.action_invariant _).trans ih.2⟩

/-- **Ward Geodesic Preservation:** a Ward-sound bijection/endomorphism mapping
    an admissible class into itself sends every geodesic proof to a geodesic
    proof with identical action. -/
theorem ward_preserves_geodesic {D : Type u} {Ty : Type v}
    {typeOf : D → Ty} {A : FieldAction D} {Adm : D → Prop} {f : D → D}
    (hf : WardSoundness typeOf A f)
    (hAdm : ∀ d : D, Adm d → Adm (f d))
    {d : D} (hGeo : GeodesicProof A Adm d) :
    GeodesicProof A Adm (f d) := by
  refine ⟨hAdm d hGeo.1, ?_⟩
  intro d' hd'
  rw [hf.action_invariant d]
  exact hGeo.2 d' hd'

/-! ## 4. Invariant Fiber Systems: Conservative Closure vs. Open Emergence -/

/-- Coupled dynamical proof/grammar system `S_t = (G_t, X_t)` carrying:
    - an invariant map `inv : G × X → A` and target kernel fiber level `i0 : A`;
    - a transition relation `step : (G × X) → (G × X) → Prop`;
    - a semantic derivability map `sem : (G × X) → Sem → Prop`;
    - a fixed baseline kernel semantics `kernelSem : Sem → Prop` (`Sem(K₀)`). -/
structure InvariantFiberSystem (G : Type u) (X : Type v) (A : Type w) (Sem : Type z) where
  inv : G × X → A
  i0 : A
  step : (G × X) → (G × X) → Prop
  sem : (G × X) → Sem → Prop
  kernelSem : Sem → Prop

namespace InvariantFiberSystem

/-- Membership in the conserved invariant fiber `I⁻¹(I₀)`. -/
def InFiber {G : Type u} {X : Type v} {A : Type w} {Sem : Type z}
    (sys : InvariantFiberSystem G X A Sem) (s : G × X) : Prop :=
  sys.inv s = sys.i0

/-- Multi-step reachability along transitions `sys.step`. -/
inductive Reachable {G : Type u} {X : Type v} {A : Type w} {Sem : Type z}
    (sys : InvariantFiberSystem G X A Sem) (s₀ : G × X) : (G × X) → Prop where
  | refl : Reachable sys s₀ s₀
  | tail {s₁ s₂ : G × X} : Reachable sys s₀ s₁ → sys.step s₁ s₂ → Reachable sys s₀ s₂

/-- **Conservative Closure (Lean's Kernel Regime):** every state reachable from
    `s₀` remains semantically contained inside the fixed kernel baseline
    `Sem(S_t) ⊆ Sem(K₀)`. -/
def ConservativeClosure {G : Type u} {X : Type v} {A : Type w} {Sem : Type z}
    (sys : InvariantFiberSystem G X A Sem) (s₀ : G × X) : Prop :=
  ∀ (s : G × X), sys.Reachable s₀ s → ∀ (m : Sem), sys.sem s m → sys.kernelSem m

/-- **Open Emergence on the Fiber:** there exists a fiber-preserving transition
    `s₁ → s₂` inside `I⁻¹(I₀)` that strictly expands semantic derivability
    (`¬ (Sem(s₂) ⊆ Sem(s₁))`). -/
def OpenEmergence {G : Type u} {X : Type v} {A : Type w} {Sem : Type z}
    (sys : InvariantFiberSystem G X A Sem) : Prop :=
  ∃ (s₁ s₂ : G × X),
    sys.step s₁ s₂ ∧
    sys.InFiber s₁ ∧
    sys.InFiber s₂ ∧
    ¬ (∀ m : Sem, sys.sem s₂ m → sys.sem s₁ m)

/-- **Invariant Preservation Along Reachable States:** if every transition
    preserves `sys.inv`, then starting inside `I⁻¹(I₀)` keeps every reachable
    state inside `I⁻¹(I₀)`. -/
theorem fiber_preserved_along_reachable
    {G : Type u} {X : Type v} {A : Type w} {Sem : Type z}
    (sys : InvariantFiberSystem G X A Sem)
    (hStep : ∀ (s₁ s₂ : G × X), sys.step s₁ s₂ → sys.inv s₂ = sys.inv s₁)
    {s₀ s : G × X} (h0 : sys.InFiber s₀) (hReach : sys.Reachable s₀ s) :
    sys.InFiber s := by
  induction hReach with
  | refl => exact h0
  | tail _ hTrans ih =>
    unfold InFiber at *
    exact (hStep _ _ hTrans).trans ih

/-- **Invariant Preservation Along Discrete-Time Trajectories:** any infinite
    trajectory `traj : Nat → G × X` initiated in `I⁻¹(I₀)` under
    invariant-preserving steps stays on the fiber for all `t : Nat`. -/
theorem fiber_preserved_along_trajectory
    {G : Type u} {X : Type v} {A : Type w} {Sem : Type z}
    (sys : InvariantFiberSystem G X A Sem)
    (hStep : ∀ (s₁ s₂ : G × X), sys.step s₁ s₂ → sys.inv s₂ = sys.inv s₁)
    (traj : Nat → G × X)
    (h0 : sys.InFiber (traj 0))
    (hTraj : ∀ t : Nat, sys.step (traj t) (traj (t + 1))) :
    ∀ t : Nat, sys.InFiber (traj t) := by
  intro t
  induction t with
  | zero => exact h0
  | succ k ih =>
    unfold InFiber at *
    exact (hStep _ _ (hTraj k)).trans ih

/-- **Conservative Closure Obstruction to Saturated Emergence:** if a system
    satisfies `ConservativeClosure` from `s₀` and a reachable state `s₁`
    already saturates `kernelSem`, then no step from `s₁` can strictly
    expand semantics beyond `Sem(s₁)`. -/
theorem conservative_blocks_emergence_at_saturated
    {G : Type u} {X : Type v} {A : Type w} {Sem : Type z}
    (sys : InvariantFiberSystem G X A Sem) {s₀ s₁ s₂ : G × X}
    (hCons : sys.ConservativeClosure s₀)
    (hReach1 : sys.Reachable s₀ s₁)
    (hStep : sys.step s₁ s₂)
    (hSat : ∀ m : Sem, sys.kernelSem m → sys.sem s₁ m) :
    ∀ m : Sem, sys.sem s₂ m → sys.sem s₁ m := by
  intro m hm2
  have hReach2 : sys.Reachable s₀ s₂ := Reachable.tail hReach1 hStep
  exact hSat m (hCons s₂ hReach2 m hm2)

end InvariantFiberSystem

/-- Concrete open-emergence fiber system where kernel validity (`Bool = true`)
    is strictly conserved while each surface generation unlocks strictly new
    derivable theorems `m ≤ g`. -/
def openEmergenceWitness : InvariantFiberSystem Nat Bool Bool Nat where
  inv := fun s => s.2
  i0 := true
  step := fun s₁ s₂ => s₁.2 = true ∧ s₂.2 = true ∧ s₂.1 = s₁.1 + 1
  sem := fun s m => m ≤ s.1
  kernelSem := fun m => m = 0

/-- **Strict Separation Theorem (Conservative Closure vs. Open Emergence):**
    `openEmergenceWitness` preserves the fiber invariant `I(S_t) = true` along
    every transition AND exhibits `OpenEmergence`, yet provably violates
    `ConservativeClosure` over its initial kernel baseline `s₀ = (0, true)`. -/
theorem strict_separation_conservative_vs_open :
    (∀ s₁ s₂ : Nat × Bool, openEmergenceWitness.step s₁ s₂ →
      openEmergenceWitness.inv s₂ = openEmergenceWitness.inv s₁) ∧
    openEmergenceWitness.OpenEmergence ∧
    ¬ openEmergenceWitness.ConservativeClosure (0, true) := by
  refine ⟨?_, ?_, ?_⟩
  · intro s₁ s₂ hStep
    exact hStep.2.1.trans hStep.1.symm
  · refine ⟨(0, true), (1, true), ⟨rfl, rfl, rfl⟩, rfl, rfl, ?_⟩
    intro hSub
    have hLe : (1 : Nat) ≤ 0 := hSub 1 (Nat.le_refl 1)
    omega
  · intro hCons
    have hReach : openEmergenceWitness.Reachable (0, true) (1, true) :=
      InvariantFiberSystem.Reachable.tail
        InvariantFiberSystem.Reachable.refl
        ⟨rfl, rfl, rfl⟩
    have hZero : (1 : Nat) = 0 := hCons (1, true) hReach 1 (Nat.le_refl 1)
    omega

end Noetarium.Field
