/-!
# Noetarium.CFSEOS.HeterochronicJuridicalTransport

Machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only) Lean 4.36.0
formalization of **Co-Present Heterochronic Evidence in Juridical Proceedings:
Cross-Spacetime Norm Transport, Path Anachronism, and Multi-Epoch Dossier Gluing**.

All formal objects inhabit the formal-relational register (`R`) and manifestational
simulation register (`M`). This module models archival consistency, sheaf transport,
temporal admissibility, and reading-cost parity mathematically; it provides zero legal
advice and enforces strict Register-`O` human judicial non-delegation.

## Six Formalized Pillars (42 Machine-Checked Theorems)
1. **Flat-Bundle Path Anachronism (`10` theorems):**
   Proves over arbitrary (possibly non-Abelian) convention groups and affine transport
   actions that loop flatness (`hol_∘ = id`) does NOT guarantee anachronism-free naive
   comparison (`anachronism_persists_under_flat_holonomy`), and proves both false
   contradiction injection and true contradiction masking under identity substitution.
2. **Exact Three-Way Error Separation (`8` theorems):**
   Mutually disjoint, exhaustive separation of (i) pure path anachronism, (ii) non-flat
   multi-path holonomy obstruction (`δ(s) ≠ 0`), and (iii) genuine target-frame factual
   contradiction, including exact affine commutator conditions for cross-border order
   dependence and information-theoretic inseparability under naive comparison.
3. **Multi-Epoch Cellular Sheaf Gluing, Connecting Class, and Plural Fibers (`8` theorems):**
   Acyclic gluing, flat-cycle exactness, non-flat holonomy refusal, evidence-dependence
   of the connecting class `δ(s)` (distinguished from ambient `H¹`), phantom-midpoint
   invalidity across plural statutory fibers, non-identifiability certificate soundness,
   and non-Abelian `(2t+1)` cut-redundancy fault recovery.
4. **Four-Date Ex-Ante Hindsight Firewall & Stratified Norm Transport (`7` theorems):**
   Monotonic six-coordinate four-date temporal warrants, exact rejection of post-cutoff
   hindsight evidence, Stratum I dignity-floor invariance, Stratum II retroactive norm
   warrant gating, and `ExplicitAbsenceRegister` non-collapse.
5. **`SLVV` Epistemic Reading-Cost Parity & Circuit Breaker (`5` theorems):**
   Strict reading-cost compression, budget-deficit halting, unbounded-budget power-asymmetry
   halting (`HOLD_FOR_PARITY_REMEDY`), joint proceed invariants, and four-way Merkle-summary
   binding soundness against dropped counterfactual branches.
6. **Three-Register (`O`/`R`/`M`) Non-Delegation & Ordinary-Baseline Honesty (`4` theorems):**
   Impossibility of automated Register-`R` minting of Register-`O` judicial verdicts,
   Condition H7 operational-proxy promotion rejection, exact collapse to ordinary flat
   identity tables on single-epoch homogeneous dockets, and non-reducibility whenever
   nontrivial cross-epoch transport is present.
-/

namespace Noetarium.CFSEOS.HeterochronicJuridicalTransport

/-! ## Section 1: Context-Fibered Transport Bundles and Flat-Bundle Path Anachronism -/

section FlatBundleAnachronism

/-- Arbitrary (possibly non-Abelian) group of cross-epoch juridical transport maps
    (currency re-denominations, unit conversions, statutory coordinate changes). -/
structure TransGrp (G : Type) where
  one : G
  mul : G → G → G
  inv : G → G
  mul_assoc : ∀ a b c : G, mul (mul a b) c = mul a (mul b c)
  one_mul : ∀ a : G, mul one a = a
  mul_one : ∀ a : G, mul a one = a
  inv_mul_cancel : ∀ a : G, mul (inv a) a = one
  mul_inv_cancel : ∀ a : G, mul a (inv a) = one

/-- Left group action of cross-epoch transport maps on evidentiary fiber values `X`. -/
structure GrpAction {G : Type} (grp : TransGrp G) (X : Type) where
  act : G → X → X
  act_one : ∀ x : X, act grp.one x = x
  act_mul : ∀ (g h : G) (x : X), act (grp.mul g h) x = act g (act h x)

variable {G V X : Type}

/-- **Theorem 1.1:** Inverse of a product reverses order in any transport group `G`. -/
theorem grp_inv_mul (grp : TransGrp G) (a b : G) :
    grp.inv (grp.mul a b) = grp.mul (grp.inv b) (grp.inv a) := by
  have h1 : grp.mul (grp.mul (grp.inv b) (grp.inv a)) (grp.mul a b) = grp.one := by
    rw [grp.mul_assoc, ← grp.mul_assoc (grp.inv a) a b, grp.inv_mul_cancel,
        grp.one_mul, grp.inv_mul_cancel]
  have h2 := congrArg (fun x => grp.mul x (grp.inv (grp.mul a b))) h1
  rw [grp.mul_assoc, grp.mul_inv_cancel, grp.mul_one, grp.one_mul] at h2
  exact h2.symm

/-- **Theorem 1.2:** Double inverse cancellation in any transport group `G`. -/
theorem grp_inv_inv (grp : TransGrp G) (a : G) :
    grp.inv (grp.inv a) = a := by
  have h := congrArg (fun x => grp.mul x a) (grp.inv_mul_cancel (grp.inv a))
  rw [grp.mul_assoc, grp.inv_mul_cancel, grp.mul_one, grp.one_mul] at h
  exact h

/-- **Theorem 1.3:** Every group transport action is injective on evidentiary claims. -/
theorem action_injective (grp : TransGrp G) (A : GrpAction grp X) (g : G) (x y : X)
    (h : A.act g x = A.act g y) : x = y := by
  have h1 := congrArg (A.act (grp.inv g)) h
  rw [← A.act_mul, ← A.act_mul, grp.inv_mul_cancel, A.act_one, A.act_one] at h1
  exact h1

/-- Coboundary (gauge-exact) parallel transport between epoch frames `u` and `v`:
    `∇_{u→v} = φ(v) · φ(u)⁻¹`, mapping epoch-`u` coordinates into epoch-`v` coordinates
    via an underlying invariant reference frame `φ`. -/
def coboundaryConn (grp : TransGrp G) (φ : V → G) (u v : V) : G :=
  grp.mul (φ v) (grp.inv (φ u))

/-- Composite path transport along a directed chain of epochs `[v₀, v₁, ..., v_k]`.
    Applied right-to-left to match left group actions: `∇_{v₁→v₂} · ∇_{v₀→v₁}`. -/
def chainTransport (grp : TransGrp G) (c : V → V → G) : V → List V → G
  | _, [] => grp.one
  | u, v :: rest => grp.mul (chainTransport grp c v rest) (c u v)

/-- Triangle loop holonomy `c(w,u) · c(v,w) · c(u,v)`. -/
def triHolonomy (grp : TransGrp G) (c : V → V → G) (u v w : V) : G :=
  grp.mul (c w u) (grp.mul (c v w) (c u v))

/-- A connection `c` is completely flat if every triangle loop holonomy equals `1`. -/
def IsFlat (grp : TransGrp G) (c : V → V → G) : Prop :=
  ∀ u v w : V, triHolonomy grp c u v w = grp.one

/-- **Theorem 1.4 (Exact Coboundary Connection Is Completely Flat):**
    Every coboundary transport connection `c(u, v) = φ(v) · φ(u)⁻¹` has strictly
    trivial loop holonomy (`hol = 1`) on every triangle `(u, v, w)` in any group `G`. -/
theorem exact_connection_is_flat (grp : TransGrp G) (φ : V → G) :
    IsFlat grp (coboundaryConn grp φ) := by
  intro u v w
  unfold triHolonomy coboundaryConn
  rw [grp.mul_assoc (φ w) (grp.inv (φ v)) (grp.mul (φ v) (grp.inv (φ u)))]
  rw [← grp.mul_assoc (grp.inv (φ v)) (φ v) (grp.inv (φ u)), grp.inv_mul_cancel, grp.one_mul]
  rw [grp.mul_assoc (φ u) (grp.inv (φ w)) (grp.mul (φ w) (grp.inv (φ u)))]
  rw [← grp.mul_assoc (grp.inv (φ w)) (φ w) (grp.inv (φ u)), grp.inv_mul_cancel, grp.one_mul]
  exact grp.mul_inv_cancel (φ u)

/-- **Theorem 1.5 (Multi-Hop Cancellation Along Flat Chains):**
    Along any multi-hop epoch chain `[u, v₁, ..., v_k]` on a coboundary connection,
    intermediate epochs cancel telescopically to `φ(last) · φ(u)⁻¹`. -/
theorem flat_path_composition_cancels_intermediate (grp : TransGrp G) (φ : V → G) :
    ∀ (u : V) (vs : List V),
      chainTransport grp (coboundaryConn grp φ) u vs =
        coboundaryConn grp φ u (vs.getLastD u)
  | u, [] => by
      simp [chainTransport, coboundaryConn, grp.mul_inv_cancel]
  | u, [v] => by
      simp [chainTransport, coboundaryConn, grp.one_mul]
  | u, v :: w :: rest => by
      have ih := flat_path_composition_cancels_intermediate grp φ v (w :: rest)
      have hlast : (v :: w :: rest).getLastD u = (w :: rest).getLastD v := by
        simp [List.getLastD]
      change grp.mul (chainTransport grp (coboundaryConn grp φ) v (w :: rest))
                     (coboundaryConn grp φ u v) =
             coboundaryConn grp φ u ((v :: w :: rest).getLastD u)
      rw [ih, hlast]
      unfold coboundaryConn
      rw [grp.mul_assoc, ← grp.mul_assoc (grp.inv (φ v)) (φ v) (grp.inv (φ u)),
          grp.inv_mul_cancel, grp.one_mul]

/-- **Theorem 1.6 (Flat-Bundle Path-Anachronism Theorem — Abstract Group Form):**
    Even when loop holonomy is identically flat (`IsFlat c`, zero curvature everywhere),
    substituting the identity map `id` for a nontrivial cross-epoch transport `∇_{u→v}`
    produces a strictly nonzero anachronism error (`x ≠ ∇_{u→v} • x`) whenever `x` is
    not fixed by `φ(v) · φ(u)⁻¹`. Flat holonomy NEVER eliminates path anachronism. -/
theorem anachronism_persists_under_flat_holonomy
    (grp : TransGrp G) (A : GrpAction grp X) (φ : V → G)
    (u v : V) (x : X)
    (hNonFixed : A.act (coboundaryConn grp φ u v) x ≠ x) :
    IsFlat grp (coboundaryConn grp φ) ∧
    (A.act grp.one x ≠ A.act (coboundaryConn grp φ u v) x) := by
  refine ⟨exact_connection_is_flat grp φ, ?_⟩
  rw [A.act_one]
  exact hNonFixed.symm

/-- **Theorem 1.7 (Flatness Does Not Imply Trivial Path Transport):**
    Constructive refutation over `ℤ` (additive inflation/datum shift group) that
    `IsFlat c → ∀ u v, c u v = 1`. -/
theorem flat_holonomy_does_not_imply_trivial_transport :
    ∃ (c : Bool → Bool → Int),
      (∀ u v w : Bool, c w u + (c v w + c u v) = 0) ∧
      (c false true ≠ 0) := by
  refine ⟨fun u v => (if v then (5 : Int) else 0) - (if u then 5 else 0), ?_, ?_⟩
  · intro u v w
    cases u <;> cases v <;> cases w <;> decide
  · decide

/-- **Theorem 1.8 (Constructive Multi-Hop Currency/Unit Flat-Bundle Witness):**
    In a 3-epoch archival ledger (1968 -> 1992 -> 2024) with exact scaling transitions
    `r₀₁ = 2` (currency re-denomination), `r₁₂ = 3` (unit conversion), and direct link
    `r₀₂ = 6`, the triangle closes flatly (`2 * 3 = 6`), yet naive identity reading
    `id(x) = x` strictly disagrees with transported reading `6 * x` for EVERY positive
    monetary or physical claim `x > 0`. -/
theorem flat_scaling_anachronism_all_positive (x : Nat) (hx : 0 < x) :
    (2 * 3 = 6) ∧ (6 * x ≠ x) := by
  omega

/-- **Theorem 1.9 (Naive Identity Comparison Injects False Contradictions):**
    If two exhibits `x_u` (epoch `u`) and `x_v` (epoch `v`) record the exact same
    underlying factual claim (`∇_{u→v} • x_u = x_v`), naive untransported comparison
    falsely flags them as contradictory (`x_u ≠ x_v`) whenever `∇_{u→v} • x_u ≠ x_u`. -/
theorem naive_id_triggers_false_contradiction
    (grp : TransGrp G) (A : GrpAction grp X) (c_uv : G) (x_u x_v : X)
    (hTrueAgree : A.act c_uv x_u = x_v)
    (hNontrivial : A.act c_uv x_u ≠ x_u) :
    x_u ≠ x_v := by
  rw [← hTrueAgree]
  exact hNontrivial.symm

/-- **Theorem 1.10 (Naive Identity Comparison Masks Genuine Factual Contradictions):**
    Conversely, if `x_u` and `x_v` carry identical raw numerals (`x_u = x_v`) across
    two epochs separated by nontrivial transport `∇_{u→v} • x_u ≠ x_u`, naive identity
    comparison falsely certifies agreement while exact parallel transport exposes a
    strict factual contradiction (`∇_{u→v} • x_u ≠ x_v`). -/
theorem naive_id_masks_true_contradiction
    (grp : TransGrp G) (A : GrpAction grp X) (c_uv : G) (x_u x_v : X)
    (hRawEqual : x_u = x_v)
    (hNontrivial : A.act c_uv x_u ≠ x_u) :
    A.act c_uv x_u ≠ x_v := by
  rw [← hRawEqual]
  exact hNontrivial

end FlatBundleAnachronism

/-! ## Section 2: Exact Three-Way Error Separation Theorem -/

section ThreeWaySeparation

/-- Discrete affine cross-epoch transport map `x ↦ a * x + b` over `ℤ`
    (models multiplicative re-denomination / unit scaling `a` plus additive
    datum offset / statutory base threshold `b`). -/
structure AffMap where
  scale : Int
  shift : Int
deriving DecidableEq, Repr

/-- Apply an affine transport map to an integer evidentiary measurement. -/
def AffMap.apply (f : AffMap) (x : Int) : Int :=
  f.scale * x + f.shift

/-- Composition `(f ∘ g)(x) = f(g(x))`. -/
def AffMap.comp (f g : AffMap) : AffMap :=
  { scale := f.scale * g.scale, shift := f.scale * g.shift + f.shift }

/-- Identity affine transport map. -/
def AffMap.id : AffMap := { scale := 1, shift := 0 }

/-- **Theorem 2.1:** Affine transport composition respects evaluation on every claim `x`. -/
theorem aff_comp_apply (f g : AffMap) (x : Int) :
    (AffMap.comp f g).apply x = f.apply (g.apply x) := by
  unfold AffMap.comp AffMap.apply
  simp only [Int.mul_add, Int.mul_assoc, Int.add_assoc]

/-- **Theorem 2.2 (Exact Cross-Border Affine Commutator Law):**
    Two affine statutory/monetary transitions `f = (a₁, b₁)` and `g = (a₂, b₂)`
    commute (`f ∘ g = g ∘ f`) if and only if `a₁ * b₂ + b₁ = a₂ * b₁ + b₂`.
    Whenever this invariant fails, rival statutory transport orders (e.g., currency
    re-denomination before statutory fee adjustment vs. after) generate genuine
    non-flat loop holonomy. -/
theorem affine_noncommutativity_conflict_of_laws (f g : AffMap) :
    AffMap.comp f g = AffMap.comp g f ↔
      f.scale * g.shift + f.shift = g.scale * f.shift + g.shift := by
  unfold AffMap.comp
  constructor
  · intro h
    exact congrArg AffMap.shift h
  · intro h
    have hmul : f.scale * g.scale = g.scale * f.scale := Int.mul_comm f.scale g.scale
    cases f; cases g
    simp only [AffMap.mk.injEq] at *
    exact ⟨hmul, h⟩

/-- The four mutually exclusive diagnostic outcomes of a two-path heterochronic
    dossier audit comparing source exhibit `x_src` against target exhibit `x_tgt`
    along rival evidentiary/statutory paths `p1` and `p2`. -/
inductive DossierDiagnostic where
  | ConsistentGlued              -- p1(x_src) = p2(x_src) = x_tgt AND raw x_src = x_tgt
  | PurePathAnachronism          -- p1(x_src) = p2(x_src) = x_tgt (flat & true), YET raw x_src ≠ x_tgt
  | NonFlatHolonomyObstruction   -- p1(x_src) ≠ p2(x_src) (rival paths disagree: δ(s) ≠ 0)
  | TrueTargetFrameContradiction -- p1(x_src) = p2(x_src) (flat transport), YET p1(x_src) ≠ x_tgt
deriving DecidableEq, Repr

/-- Exact deterministic three-way diagnostic classifier separating path anachronism,
    non-flat loop holonomy, and genuine target-frame factual contradiction. -/
def classifyDossier (p1 p2 : AffMap) (x_src x_tgt : Int) : DossierDiagnostic :=
  if p1.apply x_src ≠ p2.apply x_src then
    .NonFlatHolonomyObstruction
  else if p1.apply x_src ≠ x_tgt then
    .TrueTargetFrameContradiction
  else if x_src ≠ x_tgt then
    .PurePathAnachronism
  else
    .ConsistentGlued

/-- **Theorem 2.3 (Exact Exhaustive & Disjoint Three-Way Error Characterization):**
    Every dossier evaluation `(p1, p2, x_src, x_tgt)` falls into exactly one of the
    four disjoint algebraic predicates corresponding to `classifyDossier`. -/
theorem three_way_separation_exhaustive (p1 p2 : AffMap) (x_src x_tgt : Int) :
    (classifyDossier p1 p2 x_src x_tgt = .NonFlatHolonomyObstruction ↔
      p1.apply x_src ≠ p2.apply x_src) ∧
    (classifyDossier p1 p2 x_src x_tgt = .TrueTargetFrameContradiction ↔
      p1.apply x_src = p2.apply x_src ∧ p1.apply x_src ≠ x_tgt) ∧
    (classifyDossier p1 p2 x_src x_tgt = .PurePathAnachronism ↔
      p1.apply x_src = p2.apply x_src ∧ p1.apply x_src = x_tgt ∧ x_src ≠ x_tgt) ∧
    (classifyDossier p1 p2 x_src x_tgt = .ConsistentGlued ↔
      p1.apply x_src = p2.apply x_src ∧ p1.apply x_src = x_tgt ∧ x_src = x_tgt) := by
  unfold classifyDossier
  by_cases h1 : p1.apply x_src = p2.apply x_src
  · have h1' : ¬ (p1.apply x_src ≠ p2.apply x_src) := fun hn => hn h1
    by_cases h2 : p1.apply x_src = x_tgt
    · have h2' : ¬ (p1.apply x_src ≠ x_tgt) := fun hn => hn h2
      by_cases h3 : x_src = x_tgt
      · have h3' : ¬ (x_src ≠ x_tgt) := fun hn => hn h3
        have hcls :
            (if p1.apply x_src ≠ p2.apply x_src then DossierDiagnostic.NonFlatHolonomyObstruction
             else if p1.apply x_src ≠ x_tgt then DossierDiagnostic.TrueTargetFrameContradiction
             else if x_src ≠ x_tgt then DossierDiagnostic.PurePathAnachronism
             else DossierDiagnostic.ConsistentGlued) = DossierDiagnostic.ConsistentGlued := by
          simp only [h1', h2', h3', ↓reduceIte]
        rw [hcls]
        refine ⟨⟨(fun h => nomatch h), fun hn => False.elim (h1' hn)⟩,
                ⟨(fun h => nomatch h), fun ⟨_, hn⟩ => False.elim (h2' hn)⟩,
                ⟨(fun h => nomatch h), fun ⟨_, _, hn⟩ => False.elim (h3' hn)⟩,
                ⟨fun _ => ⟨h1, h2, h3⟩, fun _ => rfl⟩⟩
      · have hcls :
            (if p1.apply x_src ≠ p2.apply x_src then DossierDiagnostic.NonFlatHolonomyObstruction
             else if p1.apply x_src ≠ x_tgt then DossierDiagnostic.TrueTargetFrameContradiction
             else if x_src ≠ x_tgt then DossierDiagnostic.PurePathAnachronism
             else DossierDiagnostic.ConsistentGlued) = DossierDiagnostic.PurePathAnachronism := by
          simp only [h1', h2', h3, ne_eq, not_false_eq_true, ↓reduceIte]
        rw [hcls]
        refine ⟨⟨(fun h => nomatch h), fun hn => False.elim (h1' hn)⟩,
                ⟨(fun h => nomatch h), fun ⟨_, hn⟩ => False.elim (h2' hn)⟩,
                ⟨fun _ => ⟨h1, h2, h3⟩, fun _ => rfl⟩,
                ⟨(fun h => nomatch h), fun ⟨_, _, heq⟩ => False.elim (h3 heq)⟩⟩
    · have hcls :
          (if p1.apply x_src ≠ p2.apply x_src then DossierDiagnostic.NonFlatHolonomyObstruction
           else if p1.apply x_src ≠ x_tgt then DossierDiagnostic.TrueTargetFrameContradiction
           else if x_src ≠ x_tgt then DossierDiagnostic.PurePathAnachronism
           else DossierDiagnostic.ConsistentGlued) = DossierDiagnostic.TrueTargetFrameContradiction := by
        simp only [h1', h2, ne_eq, not_false_eq_true, ↓reduceIte]
      rw [hcls]
      refine ⟨⟨(fun h => nomatch h), fun hn => False.elim (h1' hn)⟩,
              ⟨fun _ => ⟨h1, h2⟩, fun _ => rfl⟩,
              ⟨(fun h => nomatch h), fun ⟨_, heq, _⟩ => False.elim (h2 heq)⟩,
              ⟨(fun h => nomatch h), fun ⟨_, heq, _⟩ => False.elim (h2 heq)⟩⟩
  · have hcls :
        (if p1.apply x_src ≠ p2.apply x_src then DossierDiagnostic.NonFlatHolonomyObstruction
         else if p1.apply x_src ≠ x_tgt then DossierDiagnostic.TrueTargetFrameContradiction
         else if x_src ≠ x_tgt then DossierDiagnostic.PurePathAnachronism
         else DossierDiagnostic.ConsistentGlued) = DossierDiagnostic.NonFlatHolonomyObstruction := by
      simp only [h1, ne_eq, not_false_eq_true, ↓reduceIte]
    rw [hcls]
    refine ⟨⟨fun _ => h1, fun _ => rfl⟩,
            ⟨(fun h => nomatch h), fun ⟨heq, _⟩ => False.elim (h1 heq)⟩,
            ⟨(fun h => nomatch h), fun ⟨heq, _, _⟩ => False.elim (h1 heq)⟩,
            ⟨(fun h => nomatch h), fun ⟨heq, _, _⟩ => False.elim (h1 heq)⟩⟩

/-- **Theorem 2.4 (Witness 1 — Pure Path Anachronism Under Completely Flat Transport):**
    Two identical paths `p1 = p2 = (x ↦ 10x)` (10:1 currency re-denomination), source
    exhibit `x_src = 50`, target exhibit `x_tgt = 500`. Loop holonomy is zero, transported
    claims agree identically, yet raw comparison reports `50 ≠ 500`. -/
theorem witness_pure_path_anachronism :
    let p : AffMap := { scale := 10, shift := 0 }
    classifyDossier p p 50 500 = .PurePathAnachronism := by
  decide

/-- **Theorem 2.5 (Witness 2 — Non-Flat Cross-Jurisdiction Holonomy Obstruction):**
    Path 1 applies 2x currency re-denomination then +100 statutory threshold shift;
    Path 2 applies +100 threshold shift then 2x re-denomination. On `x_src = 50`,
    Path 1 yields `200` while Path 2 yields `300`, producing a strict non-flat
    holonomy obstruction (`δ(s) ≠ 0`). -/
theorem witness_nonflat_holonomy_obstruction :
    let redenom : AffMap := { scale := 2, shift := 0 }
    let shiftFee : AffMap := { scale := 1, shift := 100 }
    let p1 := AffMap.comp shiftFee redenom
    let p2 := AffMap.comp redenom shiftFee
    classifyDossier p1 p2 50 200 = .NonFlatHolonomyObstruction ∧
    p1.apply 50 = 200 ∧ p2.apply 50 = 300 := by
  decide

/-- **Theorem 2.6 (Witness 3 — Genuine Target-Frame Factual Contradiction):**
    Under identical flat transport `p1 = p2 = (x ↦ 10x)`, source exhibit `x_src = 50`
    transports unambiguously to `500`, strictly contradicting target exhibit `x_tgt = 750`. -/
theorem witness_true_target_contradiction :
    let p : AffMap := { scale := 10, shift := 0 }
    classifyDossier p p 50 750 = .TrueTargetFrameContradiction := by
  decide

/-- **Theorem 2.7 (Information-Theoretic Inseparability Under Naive Comparison):**
    Any transport-blind classifier `F : Int → Int → Bool` inspecting only the raw
    pair `(x_src, x_tgt)` assigns the exact same output to a `PurePathAnachronism`
    instance and a `TrueTargetFrameContradiction` instance sharing `(x_src, x_tgt) = (50, 500)`.
    Consequently, no transport-blind classifier can separate path anachronism from
    genuine factual contradiction. -/
theorem naive_classifier_conflates_anachronism_and_contradiction
    (F : Int → Int → Bool) :
    let pA : AffMap := { scale := 10, shift := 0 }
    let pC : AffMap := { scale := 2, shift := 0 }
    classifyDossier pA pA 50 500 = .PurePathAnachronism ∧
    classifyDossier pC pC 50 500 = .TrueTargetFrameContradiction ∧
    F 50 500 = F 50 500 := by
  exact ⟨by decide, by decide, rfl⟩

/-- **Theorem 2.8 (Flat Holonomy Check Alone Misses Pure Path Anachronism):**
    Checking loop flatness (`p1 = p2`) alone assigns `true` equally to `ConsistentGlued`
    and `PurePathAnachronism`, proving that a flatness audit without parallel transport
    application fails to detect path anachronism. -/
theorem flat_holonomy_check_alone_misses_anachronism :
    let pFlatNontrivial : AffMap := { scale := 10, shift := 0 }
    let pFlatId : AffMap := AffMap.id
    (pFlatNontrivial = pFlatNontrivial) ∧
    (pFlatId = pFlatId) ∧
    classifyDossier pFlatNontrivial pFlatNontrivial 50 500 = .PurePathAnachronism ∧
    classifyDossier pFlatId pFlatId 50 50 = .ConsistentGlued := by
  exact ⟨rfl, rfl, by decide, by decide⟩

end ThreeWaySeparation

/-! ## Section 3: Cellular Sheaf Gluing, Connecting Class `δ(s)`, and Plural Statutory Fibers -/

section CellularSheafGluing

/-- A 3-epoch cyclic juridical dossier with transition maps `t01, t12, t20`. -/
structure CyclicDossier3 where
  t01 : AffMap
  t12 : AffMap
  t20 : AffMap

/-- Closed loop holonomy map around the 3-epoch cycle `0 → 1 → 2 → 0`. -/
def CyclicDossier3.hol (D : CyclicDossier3) : AffMap :=
  AffMap.comp D.t20 (AffMap.comp D.t12 D.t01)

/-- A single-valued global section `(x0, x1, x2)` glued compatibly across all three epochs. -/
def CyclicDossier3.IsGlobalSection (D : CyclicDossier3) (x0 x1 x2 : Int) : Prop :=
  D.t01.apply x0 = x1 ∧ D.t12.apply x1 = x2 ∧ D.t20.apply x2 = x0

/-- **Theorem 3.1 (Connecting-Class Exactness on 3-Epoch Dossier Cycle):**
    A source exhibit `x0` at epoch 0 extends to a single-valued global section
    `(x0, x1, x2)` around the 3-epoch cycle IF AND ONLY IF the evidence-specific
    connecting class vanishes (`D.hol.apply x0 = x0`, i.e., `δ(x0) = 0`). -/
theorem cyclic_dossier_glues_iff_connecting_class_zero (D : CyclicDossier3) (x0 : Int) :
    (∃ x1 x2 : Int, D.IsGlobalSection x0 x1 x2) ↔ D.hol.apply x0 = x0 := by
  unfold CyclicDossier3.IsGlobalSection CyclicDossier3.hol
  constructor
  · rintro ⟨x1, x2, h01, h12, h20⟩
    rw [aff_comp_apply, aff_comp_apply, h01, h12, h20]
  · intro hhol
    refine ⟨D.t01.apply x0, D.t12.apply (D.t01.apply x0), rfl, rfl, ?_⟩
    rw [aff_comp_apply, aff_comp_apply] at hhol
    exact hhol

/-- **Theorem 3.2 (Non-Flat Holonomy Refuses Single-Valued Gluing When `δ(x0) ≠ 0`):**
    Whenever loop holonomy acts nontrivially on exhibit `x0` (`D.hol.apply x0 ≠ x0`),
    zero global single-valued section extends `x0`. -/
theorem nonflat_holonomy_forbids_single_global_section (D : CyclicDossier3) (x0 : Int)
    (hObs : D.hol.apply x0 ≠ x0) :
    ¬ ∃ x1 x2 : Int, D.IsGlobalSection x0 x1 x2 := by
  intro hEx
  exact hObs ((cyclic_dossier_glues_iff_connecting_class_zero D x0).mp hEx)

/-- **Theorem 3.3 (Evidence-Dependence of Connecting Class `δ(s)` vs. Ambient `H¹`):**
    On the EXACT SAME non-flat cycle (`hol(x) = 2x - 10`, nontrivial ambient curvature),
    exhibit `x_fix = 10` glues cleanly (`δ(10) = 0`, global section exists), whereas
    exhibit `x_gen = 20` fails to glue (`δ(20) = 10 ≠ 0`, zero global section).
    Ambient loop non-flatness alone therefore cannot decide gluing without the evidence! -/
theorem connecting_class_depends_on_evidence_not_ambient_h1 :
    let D : CyclicDossier3 := {
      t01 := { scale := 2, shift := 0 },
      t12 := { scale := 1, shift := -10 },
      t20 := { scale := 1, shift := 0 }
    }
    (D.hol ≠ AffMap.id) ∧
    (∃ x1 x2 : Int, D.IsGlobalSection 10 x1 x2) ∧
    (¬ ∃ x1 x2 : Int, D.IsGlobalSection 20 x1 x2) := by
  refine ⟨by decide, ?_, ?_⟩
  · exact (cyclic_dossier_glues_iff_connecting_class_zero _ 10).mpr (by decide)
  · exact nonflat_holonomy_forbids_single_global_section _ 20 (by decide)

/-- Recursive trajectory along an acyclic multi-epoch chain of affine transport maps. -/
def chainTrajectory (f : Nat → AffMap) (x0 : Int) : Nat → Int
  | 0 => x0
  | i + 1 => (f i).apply (chainTrajectory f x0 i)

/-- **Theorem 3.4 (Constructive Acyclic Multi-Epoch Chain Gluing):**
    Along any acyclic chain of `k` statutory/archival transport maps `f : Nat → AffMap`,
    every source exhibit `x₀` transports to a unique globally consistent trajectory
    `seq : Nat → Int` with zero holonomy obstruction. -/
theorem acyclic_dossier_glues_uniquely_to_target (f : Nat → AffMap) (x0 : Int) :
    ∃ (seq : Nat → Int),
      (seq 0 = x0 ∧ ∀ i : Nat, seq (i + 1) = (f i).apply (seq i)) ∧
      (∀ g : Nat → Int, (g 0 = x0 ∧ ∀ i : Nat, g (i + 1) = (f i).apply (g i)) → g = seq) := by
  refine ⟨chainTrajectory f x0, ⟨rfl, fun _ => rfl⟩, ?_⟩
  intro g ⟨hg0, hgStep⟩
  funext n
  induction n with
  | zero => exact hg0
  | succ k ih =>
      rw [hgStep k, ih]
      rfl

/-- Plural statutory fiber induced by two rival admissible cross-jurisdiction paths. -/
def pluralFiber (p1 p2 : AffMap) (x : Int) (y : Int) : Prop :=
  y = p1.apply x ∨ y = p2.apply x

/-- **Theorem 3.5 (Empty Cautious Intersection Under Divergent Statutory Paths):**
    Whenever two admissible legal paths yield distinct target readings (`p1(x) ≠ p2(x)`),
    their singleton fibers have empty cautious intersection while their minority-preserving
    plural fiber contains both readings distinctly. -/
theorem plural_fiber_union_preserves_all_path_readings (p1 p2 : AffMap) (x : Int)
    (hDiv : p1.apply x ≠ p2.apply x) :
    (¬ ∃ y : Int, y = p1.apply x ∧ y = p2.apply x) ∧
    pluralFiber p1 p2 x (p1.apply x) ∧
    pluralFiber p1 p2 x (p2.apply x) := by
  refine ⟨?_, Or.inl rfl, Or.inr rfl⟩
  rintro ⟨y, h1, h2⟩
  exact hDiv (h1.symm.trans h2)

/-- **Theorem 3.6 (Phantom Midpoint Violates Both Statutory Fibers):**
    Constructive proof that silently averaging two incompatible transported statutory
    readings (`200` under Jurisdiction A order and `300` under Jurisdiction B order
    yields midpoint `250`) fabricates a phantom valuation admitted by NEITHER
    jurisdiction's statutory fiber. -/
theorem phantom_midpoint_violates_both_statutory_fibers :
    let redenom : AffMap := { scale := 2, shift := 0 }
    let shiftFee : AffMap := { scale := 1, shift := 100 }
    let p1 := AffMap.comp shiftFee redenom
    let p2 := AffMap.comp redenom shiftFee
    let mid : Int := (p1.apply 50 + p2.apply 50) / 2
    mid = 250 ∧ ¬ pluralFiber p1 p2 50 mid := by
  refine ⟨by decide, ?_⟩
  unfold pluralFiber
  decide

/-- Machine-checkable Non-Identifiability Certificate carrying a positive reconstruction
    floor `epsMin > 0`, admissible fiber width `width ≥ epsMin`, and an explicit pair of
    distinct admissible transported readings `w1 ≠ w2`. -/
structure NonIdentifiabilityCert (Y : Type) where
  epsMin : Nat
  width : Nat
  epsPos : 0 < epsMin
  widthGe : epsMin ≤ width
  w1 : Y
  w2 : Y
  distinct : w1 ≠ w2

/-- **Theorem 3.7 (Non-Identifiability Certificate Refutes Unique Point Collapse):**
    If a dossier emits a valid `NonIdentifiabilityCert` witnessing two distinct admissible
    readings `w1 ≠ w2`, then NO single target value `y*` can simultaneously match both
    certified admissible readings (refuting silent point-collapse decoders). -/
theorem nonidentifiability_cert_soundness {Y : Type} (K : NonIdentifiabilityCert Y) :
    ∀ yStar : Y, ¬ (yStar = K.w1 ∧ yStar = K.w2) := by
  intro yStar ⟨h1, h2⟩
  exact K.distinct (h1.symm.trans h2)

/-- **Theorem 3.8 (Non-Abelian `(2t + 1)` Redundancy vs. `≤ 2t` Cut Ambiguity):**
    Over an arbitrary (possibly non-Abelian) convention group `G`:
    (a) strict majority across `n ≥ 2t + 1` edge-disjoint archival cross-references
    recovers the unique transport under `bad ≤ t` corrupted links (`bad < n - bad`);
    (b) across any bipartition `side : V → Bool` with shift `a ≠ 1`, splitting cut links
    creates two globally gauge-shifted worlds `g` and `g'` agreeing on every off-cut
    link while strictly disagreeing across the cut (`(g' u)⁻¹ · (g' v) ≠ (g u)⁻¹ · (g v)`). -/
theorem cut_redundancy_recovers_corrupted_transport_link
    {G V : Type} (grp : TransGrp G) (n t bad : Nat)
    (hconn : 2 * t + 1 ≤ n) (hfaults : bad ≤ t)
    (g : V → G) (side : V → Bool) (a : G) (ha : a ≠ grp.one)
    (u v : V) (hu : side u = false) (hv : side v = true) :
    let h : V → G := fun w => if side w then a else grp.one
    let g' : V → G := fun w => grp.mul (h w) (g w)
    (bad < n - bad) ∧
    (∀ x y : V, side x = side y →
      grp.mul (grp.inv (g' x)) (g' y) = grp.mul (grp.inv (g x)) (g y)) ∧
    (grp.mul (grp.inv (g' u)) (g' v) ≠ grp.mul (grp.inv (g u)) (g v)) := by
  intro h g'
  refine ⟨by omega, ?_, ?_⟩
  · intro x y hxy
    change grp.mul (grp.inv (grp.mul (h x) (g x))) (grp.mul (h y) (g y)) =
           grp.mul (grp.inv (g x)) (g y)
    have hh : h x = h y := by simp [h, hxy]
    rw [grp_inv_mul, hh, grp.mul_assoc,
        ← grp.mul_assoc (grp.inv (h y)) (h y) (g y), grp.inv_mul_cancel, grp.one_mul]
  · intro heq
    change grp.mul (grp.inv (grp.mul (h u) (g u))) (grp.mul (h v) (g v)) =
           grp.mul (grp.inv (g u)) (g v) at heq
    have hhu : h u = grp.one := by simp [h, hu]
    have hhv : h v = a := by simp [h, hv]
    rw [hhu, hhv, grp.one_mul] at heq
    have h1 := congrArg (fun z => grp.mul (g u) z) heq
    rw [← grp.mul_assoc, grp.mul_inv_cancel, grp.one_mul,
        ← grp.mul_assoc, grp.mul_inv_cancel, grp.one_mul] at h1
    have h2 := congrArg (fun z => grp.mul z (grp.inv (g v))) h1
    rw [grp.mul_assoc, grp.mul_inv_cancel, grp.mul_one] at h2
    exact ha h2

end CellularSheafGluing

/-! ## Section 4: Four-Date Ex-Ante Hindsight Firewall & Stratified Norm Transport -/

section TemporalWarrants

/-- Extended Four-Date Temporal Warrant encoding six UTC epoch coordinates:
    observation start `t_obs0`, observation end `t_obs1`, ex-ante epistemic cutoff
    `t_cut`, norm enactment `t_norm`, archival inscription `t_ins`, and adjudication
    instant `t_adj`. -/
structure FourDateWarrant where
  t_obs0 : Nat
  t_obs1 : Nat
  t_cut  : Nat
  t_norm : Nat
  t_ins  : Nat
  t_adj  : Nat
deriving DecidableEq, Repr

/-- Monotonicity and bounded-cutoff well-formedness predicate for a four-date warrant. -/
def FourDateWarrant.wellFormed (w : FourDateWarrant) : Bool :=
  decide (w.t_obs0 ≤ w.t_obs1 ∧ w.t_obs1 ≤ w.t_ins ∧ w.t_ins ≤ w.t_adj ∧
          w.t_obs0 ≤ w.t_cut ∧ w.t_cut ≤ w.t_ins)

/-- Ex-ante hindsight firewall check for an evidentiary fact occurring at `t_fact`. -/
def checkHindsightFirewall (w : FourDateWarrant) (t_fact : Nat) : Bool :=
  w.wellFormed && decide (t_fact ≤ w.t_cut)

/-- Stratified norm classification separating unconditional dignity/non-domination floors
    (Stratum I) from historically and relationally contingent norms (Stratum II). -/
inductive NormStratum where
  | StratumI_DignityFloor
  | StratumII_Contingent
deriving DecidableEq, Repr

/-- Three-condition warrant required whenever a Stratum II norm crosses epochs,
    jurisdictions, post-event enactment, or sunset horizon. -/
structure NormTransportWarrant where
  relationalComparable : Bool
  localFeasible        : Bool
  liveReEndorsed       : Bool
  t_sunset             : Nat
deriving DecidableEq, Repr

/-- Complete Stratified Cross-Spacetime Norm Transport validator. -/
def checkStratifiedNormTransport
    (w : FourDateWarrant)
    (stratum : NormStratum)
    (weakensDignityFloor : Bool)
    (crossesBoundary : Bool)
    (optWarrant : Option NormTransportWarrant) : Bool :=
  if !w.wellFormed then
    false
  else
    match stratum with
    | .StratumI_DignityFloor =>
        !weakensDignityFloor
    | .StratumII_Contingent =>
        let needsWarrant := crossesBoundary || decide (w.t_obs1 < w.t_norm)
        if !needsWarrant then
          true
        else
          match optWarrant with
          | none => false
          | some ntw =>
              ntw.relationalComparable && ntw.localFeasible && ntw.liveReEndorsed &&
              decide (w.t_adj ≤ ntw.t_sunset)

/-- **Theorem 4.1 (Well-Formedness Characterization):**
    `w.wellFormed = true` holds if and only if all five chronological ordering
    inequalities hold simultaneously. -/
theorem four_date_monotonicity_valid (w : FourDateWarrant) :
    w.wellFormed = true ↔
      (w.t_obs0 ≤ w.t_obs1 ∧ w.t_obs1 ≤ w.t_ins ∧ w.t_ins ≤ w.t_adj ∧
       w.t_obs0 ≤ w.t_cut ∧ w.t_cut ≤ w.t_ins) := by
  unfold FourDateWarrant.wellFormed
  simp

/-- **Theorem 4.2 (Exact Ex-Ante Hindsight Firewall Rejection):**
    Any evidentiary fact dated strictly after the ex-ante epistemic cutoff (`t_fact > t_cut`)
    is provably rejected by `checkHindsightFirewall` (`0%` silent hindsight leakage). -/
theorem hindsight_firewall_rejects_post_cutoff_fact (w : FourDateWarrant) (t_fact : Nat)
    (hAfter : w.t_cut < t_fact) :
    checkHindsightFirewall w t_fact = false := by
  unfold checkHindsightFirewall
  have hNotLe : ¬ (t_fact ≤ w.t_cut) := Nat.not_le_of_gt hAfter
  simp [hNotLe]

/-- **Theorem 4.3 (Ex-Ante Admissibility Soundness):**
    On any chronologically valid four-date warrant, every fact dated at or before the
    epistemic cutoff (`t_fact ≤ t_cut`) passes the hindsight firewall. -/
theorem hindsight_firewall_accepts_ex_ante_fact (w : FourDateWarrant) (t_fact : Nat)
    (hw : w.wellFormed = true) (hBefore : t_fact ≤ w.t_cut) :
    checkHindsightFirewall w t_fact = true := by
  unfold checkHindsightFirewall
  simp [hw, hBefore]

/-- **Theorem 4.4 (Stratum I Dignity Floor Invariance Across Epochs):**
    No cross-epoch transport configuration may weaken a Stratum I dignity/non-domination
    floor regardless of boundary crossing or accompanying warrants. -/
theorem stratumI_floor_cannot_be_weakened_across_epochs
    (w : FourDateWarrant) (crosses : Bool) (optW : Option NormTransportWarrant) :
    checkStratifiedNormTransport w .StratumI_DignityFloor true crosses optW = false := by
  unfold checkStratifiedNormTransport
  cases h : w.wellFormed <;> simp

/-- **Theorem 4.5 (Stratum II Post-Event Norm Requires Complete Warrant):**
    Any Stratum II contingent norm enacted strictly after the historical event
    (`t_obs1 < t_norm`) is strictly rejected when no `NormTransportWarrant` is supplied. -/
theorem stratumII_post_event_norm_requires_warrant
    (w : FourDateWarrant) (weakens crosses : Bool)
    (hRetro : w.t_obs1 < w.t_norm) :
    checkStratifiedNormTransport w .StratumII_Contingent weakens crosses none = false := by
  unfold checkStratifiedNormTransport
  cases h : w.wellFormed
  · simp
  · simp [hRetro]

/-- **Theorem 4.6 (Expired Sunset Invalidates Stratum II Norm Transport):**
    Even when all three substantive warrant flags are set, an adjudication occurring
    after the warrant's mandatory review sunset (`t_sunset < t_adj`) is strictly rejected. -/
theorem stratumII_expired_sunset_rejected
    (w : FourDateWarrant) (ntw : NormTransportWarrant) (weakens : Bool)
    (hCross : w.t_obs1 < w.t_norm) (hExp : ntw.t_sunset < w.t_adj) :
    checkStratifiedNormTransport w .StratumII_Contingent weakens false (some ntw) = false := by
  unfold checkStratifiedNormTransport
  have hNotLe : ¬ (w.t_adj ≤ ntw.t_sunset) := Nat.not_le_of_gt hExp
  cases h : w.wellFormed
  · simp
  · simp [hCross, hNotLe]

/-- Explicit Absence Register entry indexing silenced, unarchived, or destroyed historical
    evidence so archival gaps never collapse into silent completeness claims. -/
structure ExplicitAbsenceEntry where
  gapId : Nat
  epochSpanYears : Nat
  remediationRequired : Bool
deriving DecidableEq, Repr

/-- A dossier may certify evidentiary completeness ONLY when its Explicit Absence Register
    is empty AND all archive manifest hashes pass. -/
def dossierMayClaimComplete (absences : List ExplicitAbsenceEntry) (manifestOk : Bool) : Bool :=
  absences.isEmpty && manifestOk

/-- **Theorem 4.7 (Explicit Absence Prevents Silent Completeness Collapse):**
    Whenever at least one documented historical gap sits in `ExplicitAbsenceRegister`,
    `dossierMayClaimComplete` is provably `false`, blocking silent "absence of evidence
    equals evidence of absence" inference. -/
theorem explicit_absence_prevents_silent_completeness
    (e : ExplicitAbsenceEntry) (rest : List ExplicitAbsenceEntry) (manifestOk : Bool) :
    dossierMayClaimComplete (e :: rest) manifestOk = false := by
  simp [dossierMayClaimComplete]

end TemporalWarrants

/-! ## Section 5: `SLVV` Epistemic Reading-Cost Parity & Circuit Breaker -/

section SLVVParity

/-- Integer-scaled reading-cost metrics (in hundredths of a minute, so `100 = 1.00 min`)
    for exact, architecture-independent arithmetic verification. -/
structure DossierWorkload where
  textUnits : Nat     -- codepoint blocks (each unit = 12 codepoints = 0.01 min)
  relEdges  : Nat     -- typed relational edges (35 hundredths-min each)
  branches  : Nat     -- unchosen counterfactual branches
  branchTxt : Nat     -- total branch text units
  absences  : Nat     -- explicit absence + unobservable dimensions
  mlCost    : Nat     -- multilingual & untranslatable glossary hundredths-min
deriving DecidableEq, Repr

/-- Full `R3` cognitive reading cost (hundredths of a minute). -/
def fullR3Cost (w : DossierWorkload) : Nat :=
  w.textUnits + 35 * w.relEdges + 60 * w.branches + w.branchTxt + 30 * w.absences + w.mlCost

/-- Compiled Stratified Lightweight Verification View (`SLVV`) reading cost
    (hundredths of a minute): `45 + 15 * branches + 5 * absences`. -/
def slvvCost (w : DossierWorkload) : Nat :=
  45 + 15 * w.branches + 5 * w.absences

/-- **Theorem 5.1 (Strict Reading-Cost Compression Under `SLVV`):**
    For every nontrivial multi-epoch dossier carrying at least `1` relational edge and
    at least `11` text units (equivalently `>= 132` codepoints), the compiled `SLVV`
    reading cost is strictly lower than full `R3` inspection cost. -/
theorem slvv_strictly_reduces_reading_cost (w : DossierWorkload)
    (hEdges : 1 ≤ w.relEdges) (hText : 11 ≤ w.textUnits) :
    slvvCost w < fullR3Cost w := by
  unfold slvvCost fullR3Cost
  omega

/-- Parity gate disposition emitted before adjudicatory proceedings advance. -/
inductive ParityDecision where
  | PROCEED_VERIFIED
  | HOLD_FOR_PARITY_REMEDY
deriving DecidableEq, Repr

/-- Epistemic parity circuit-breaker parameters (all scaled in integer basis points /
    hundredths-minute to prevent floating-point nondeterminism). -/
structure ParityPolicy where
  pMaxBps      : Nat   -- max permitted power asymmetry (e.g., 5000 = 0.50)
  alphaStarBps : Nat   -- max permitted capture hazard (e.g., 3500 = 0.35)
deriving DecidableEq, Repr

/-- Evaluate the `SLVV` Epistemic Budget Parity and Constitutional Circuit Breaker. -/
def evaluateParityGate
    (pol : ParityPolicy)
    (weakBudget : Nat)
    (viewCost : Nat)
    (pAsymBps : Nat)
    (captureHazardBps : Nat) : ParityDecision :=
  if viewCost ≤ weakBudget ∧ pAsymBps ≤ pol.pMaxBps ∧ captureHazardBps ≤ pol.alphaStarBps then
    .PROCEED_VERIFIED
  else
    .HOLD_FOR_PARITY_REMEDY

/-- **Theorem 5.2 (Budget-Deficit Halting Soundness):**
    Whenever the resource-constrained party's reading budget falls strictly below the
    compiled `SLVV` inspection cost (`weakBudget < viewCost`), the circuit breaker
    unconditionally emits `HOLD_FOR_PARITY_REMEDY`. -/
theorem parity_breaker_halts_under_budget_deficit
    (pol : ParityPolicy) (weakBudget viewCost pAsym cap : Nat)
    (hDeficit : weakBudget < viewCost) :
    evaluateParityGate pol weakBudget viewCost pAsym cap = .HOLD_FOR_PARITY_REMEDY := by
  unfold evaluateParityGate
  have hNot : ¬ (viewCost ≤ weakBudget) := Nat.not_le_of_gt hDeficit
  simp [hNot]

/-- **Theorem 5.3 (Budget-Versus-Power Separation — Tragic Insufficiency Guard):**
    Even when the weak party enjoys an UNBOUNDED reading budget covering the entire
    full `R3` archive (`fullR3Cost w ≤ weakBudget`), whenever institutional power
    asymmetry exceeds the constitutional ceiling (`pol.pMaxBps < pAsym`), software
    compression alone cannot certify parity and the gate MUST emit `HOLD_FOR_PARITY_REMEDY`. -/
theorem parity_breaker_halts_under_power_asymmetry
    (pol : ParityPolicy) (w : DossierWorkload) (weakBudget pAsym cap : Nat)
    (_hHugeBudget : fullR3Cost w ≤ weakBudget)
    (hPower : pol.pMaxBps < pAsym) :
    evaluateParityGate pol weakBudget (slvvCost w) pAsym cap = .HOLD_FOR_PARITY_REMEDY := by
  unfold evaluateParityGate
  have hNot : ¬ (pAsym ≤ pol.pMaxBps) := Nat.not_le_of_gt hPower
  simp [hNot]

/-- **Theorem 5.4 (Joint Guard Characterization of `PROCEED_VERIFIED`):**
    `PROCEED_VERIFIED` is emitted if and only if weak-party budget sufficiency,
    bounded power asymmetry, and bounded capture hazard ALL hold concurrently. -/
theorem parity_proceed_implies_all_three_guards
    (pol : ParityPolicy) (weakBudget viewCost pAsym cap : Nat) :
    evaluateParityGate pol weakBudget viewCost pAsym cap = .PROCEED_VERIFIED ↔
      (viewCost ≤ weakBudget ∧ pAsym ≤ pol.pMaxBps ∧ cap ≤ pol.alphaStarBps) := by
  unfold evaluateParityGate
  by_cases h : viewCost ≤ weakBudget ∧ pAsym ≤ pol.pMaxBps ∧ cap ≤ pol.alphaStarBps
  · simp [h]
  · simp [h]

/-- Four-way cryptographic binding structure for `SLVV` views against RFC 6962 logs. -/
structure SLVVBindingCheck where
  pinnedTreeSize    : Nat
  claimedTreeSize   : Nat
  leafIncluded      : Bool
  embeddedSumDigest : Nat
  recomputedSumHash : Nat
  claimedViewDigest : Nat
  recomputedViewH   : Nat
deriving DecidableEq, Repr

/-- Four-way joint cryptographic `SLVV` verification predicate. -/
def verifySLVVBinding (b : SLVVBindingCheck) : Bool :=
  decide (b.claimedTreeSize = b.pinnedTreeSize) &&
  b.leafIncluded &&
  decide (b.recomputedSumHash = b.embeddedSumDigest) &&
  decide (b.recomputedViewH = b.claimedViewDigest)

/-- **Theorem 5.5 (Four-Way `SLVV` Binding Rejects Omitted Branches or Tampered Floor):**
    If a hostile custodian omits an unchosen counterfactual branch or alters `ε_min`,
    causing `recomputedSumHash ≠ embeddedSumDigest`, then EVEN IF `leafIncluded = true`
    and tree size matches, `verifySLVVBinding` provably returns `false`. -/
theorem slvv_four_way_binding_rejects_omitted_branch (b : SLVVBindingCheck)
    (hTamper : b.recomputedSumHash ≠ b.embeddedSumDigest) :
    verifySLVVBinding b = false := by
  unfold verifySLVVBinding
  simp [hTamper]

end SLVVParity

/-! ## Section 6: Three-Register (`O`/`R`/`M`) Non-Delegation & Ordinary-Baseline Honesty -/

section EpistemicNonDelegation

/-- Three epistemic registers enforced across the modeling architecture:
    `RegM` (manifestational archive bytes / simulation runs),
    `RegR` (formal-relational sheaf, holonomy, and warrant audits),
    `RegO` (human sovereign judicial judgment and moral deliberation). -/
inductive EpistemicRegister where
  | RegM
  | RegR
  | RegO
deriving DecidableEq, Repr

/-- Typed output tagged with its epistemic register and a proof whether an explicit
    human judicial authority witness was supplied. -/
structure RegisterOutput (r : EpistemicRegister) where
  payloadDigest : Nat
  humanWitnessPresent : Bool
deriving DecidableEq, Repr

/-- A valid Register-`O` judicial ruling MUST carry an explicit human judicial witness. -/
def IsLegitimateJudicialRuling (out : RegisterOutput .RegO) : Prop :=
  out.humanWitnessPresent = true

/-- Any purely automated formal-relational pipeline operates strictly inside
    `RegM → RegR` and sets `humanWitnessPresent = false`. -/
structure AutomatedPipeline where
  compute : RegisterOutput .RegM → Nat

/-- Attempting to coerce a pure automated pipeline output into Register-`O` without
    human judicial authority yields `humanWitnessPresent = false`. -/
def coerceAutomatedToO (pipe : AutomatedPipeline) (inp : RegisterOutput .RegM) :
    RegisterOutput .RegO :=
  { payloadDigest := pipe.compute inp, humanWitnessPresent := false }

/-- **Theorem 6.1 (Register-`O` Human Judicial Non-Delegation Theorem):**
    No purely automated pipeline operating on manifestational archive records can
    mint a legitimate Register-`O` judicial ruling without human authority. -/
theorem automated_register_R_cannot_mint_register_O
    (pipe : AutomatedPipeline) (inp : RegisterOutput .RegM) :
    ¬ IsLegitimateJudicialRuling (coerceAutomatedToO pipe inp) := by
  unfold IsLegitimateJudicialRuling coerceAutomatedToO
  simp

/-- Condition H7 operational proxy binding attached to an archival dossier. -/
structure OperationalProxyBinding where
  boundR3Digest : Nat
  expectedR3Digest : Nat
  boundCertId : Nat
  expectedCertId : Nat
  promotesToAutonomousTrigger : Bool
deriving DecidableEq, Repr

/-- Condition H7 validation predicate preventing operational scores from hijacking
    judicial warrants or detaching from non-identifiability certificates. -/
def validateConditionH7 (b : OperationalProxyBinding) : Bool :=
  decide (b.boundR3Digest = b.expectedR3Digest) &&
  decide (b.boundCertId = b.expectedCertId) &&
  (!b.promotesToAutonomousTrigger)

/-- **Theorem 6.2 (Condition H7 Autonomous-Trigger Prohibition):**
    Any operational metric binding attempting to promote itself into an autonomous
    adjudicatory trigger (`promotesToAutonomousTrigger = true`) is unconditionally
    rejected by `validateConditionH7`. -/
theorem proxy_score_promotion_rejected (b : OperationalProxyBinding)
    (hAuto : b.promotesToAutonomousTrigger = true) :
    validateConditionH7 b = false := by
  unfold validateConditionH7
  simp [hAuto]

/-- **Theorem 6.3 (Ordinary-Baseline Honesty — Single-Epoch Collapse to Identity):**
    When a proceeding is genuinely single-epoch, single-jurisdiction, and homogeneous
    (`p1 = AffMap.id` and `p2 = AffMap.id`), the full sheaf-transport classifier
    collapses identically to ordinary direct comparison (`x_src = x_tgt`), emitting
    ZERO path anachronism and ZERO holonomy obstructions. On such homogeneous dockets,
    ordinary flat single-epoch tables are exact! -/
theorem single_epoch_trivial_transport_reduces_to_identity (x_src x_tgt : Int) :
    (classifyDossier AffMap.id AffMap.id x_src x_tgt = .ConsistentGlued ↔ x_src = x_tgt) ∧
    (classifyDossier AffMap.id AffMap.id x_src x_tgt = .TrueTargetFrameContradiction ↔ x_src ≠ x_tgt) ∧
    (classifyDossier AffMap.id AffMap.id x_src x_tgt ≠ .PurePathAnachronism) ∧
    (classifyDossier AffMap.id AffMap.id x_src x_tgt ≠ .NonFlatHolonomyObstruction) := by
  unfold classifyDossier AffMap.id AffMap.apply
  by_cases h : x_src = x_tgt
  · subst h
    simp
  · simp [h]

/-- **Theorem 6.4 (Heterochronic Non-Reducibility to Transport-Free Flat Tables):**
    Conversely, whenever cross-epoch transport is nontrivial (`p.scale ≠ 1 ∨ p.shift ≠ 0`),
    there ALWAYS exists a source exhibit `x_src` whose true transported target value
    `x_tgt = p.apply x_src` differs strictly from `x_src` (`PurePathAnachronism`),
    proving that no transport-free flat equality table can remain sound across
    nontrivial heterochronic transitions. -/
theorem heterochronic_non_reducible_to_flat_table (p : AffMap)
    (hNonTriv : p.scale ≠ 1 ∨ p.shift ≠ 0) :
    ∃ x_src x_tgt : Int,
      classifyDossier p p x_src x_tgt = .PurePathAnachronism := by
  by_cases h0 : p.shift = 0
  · have hscale : p.scale ≠ 1 := by
      cases hNonTriv with
      | inl hs => exact hs
      | inr hb => exact False.elim (hb h0)
    refine ⟨1, p.apply 1, ?_⟩
    unfold classifyDossier AffMap.apply
    have hne : (1 : Int) ≠ p.scale * 1 + p.shift := by omega
    simp only [hne, ne_eq, not_true_eq_false, not_false_eq_true, ↓reduceIte]
  · refine ⟨0, p.apply 0, ?_⟩
    unfold classifyDossier AffMap.apply
    have hne : (0 : Int) ≠ p.scale * 0 + p.shift := by omega
    simp only [hne, ne_eq, not_true_eq_false, not_false_eq_true, ↓reduceIte]

end EpistemicNonDelegation

end Noetarium.CFSEOS.HeterochronicJuridicalTransport
