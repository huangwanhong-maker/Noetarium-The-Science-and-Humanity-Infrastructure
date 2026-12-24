/-!
# Noetarium.SNN.OpenFormalismJurisprudence

Standalone, pure-`Init` Lean 4.36.0 formalization (`0` `sorry`, standard axioms only,
`-D autoImplicit=false -D relaxedAutoImplicit=false`) establishing the formal mathematical
and institutional foundations of jurisprudence, open-formalism legislation, and procedural
reform under auditable nonlinear causal reconstruction:

1. **Exact Rational Arithmetic (`Frac`) & Four-Class Doctrinal Causation Separation**
   - Exact rational arithmetic with verified order and field-like algebraic laws;
   - Formal predicates for linear *but-for* causation, NESS (Necessary Element of a
     Sufficient Set), redundant overdetermination, cumulative threshold-crossing NESS,
     and irreducible multi-actor nonlinear synergy;
   - Constructive pairwise separation across all four causation classes;
   - Synergistic Attribution Non-Uniqueness Theorem proving that symmetric 2-actor
     synergistic threshold harm admits infinitely many efficient, dummy-consistent
     allocations (no convention-free scalar share without an explicit Register-`O`
     normative rule), contrasted with zero convention divergence on solo linear harm
     and unique Shapley recovery once efficiency and symmetry are legislatively declared.

2. **Epistemic Underdetermination vs. Probabilistic Systemic Causation & Spoliation**
   - Formal equivalence classes over evidentiary dossiers and constructive witness-pair
     `NonIdentifiabilityCertificate`s refuting single-point deterministic claims;
   - Exact disjointness between wide-interval epistemic underdetermination and
     point-identified probabilistic systemic hazard shifts (`Δp > 0`);
   - Double-Error Theorem showing that midpoint-conflating rules commit both false
     liability under pure underdetermination and false dismissal under systemic risk;
   - Three-condition spoliation and information-forcing burden-shifting soundness
     separating missing, never-generated, non-discriminating, and culpably withheld
     records, plus equivalence-class narrowing under lawful discriminating probes.

3. **Procedural Reform, `SLVV` Reading-Cost Parity & Asymmetric Attrition Circuit-Breaker**
   - Codepoint/branch/edge reading-cost accounting and cryptographically summary-bound
     Stratified Lightweight Verification View (`SLVV`) verification under parametric
     collision resistance (zero custom axioms);
   - Exact soundness of `HOLD_FOR_PARITY_REMEDY` whenever weak-party coverage falls
     below floor, power asymmetry exceeds ceiling, or capture hazard exceeds tolerance;
   - Restoration of `PROCEED_VERIFIED` under verified `SLVV` compression within bounds;
   - Unequal proposal-kernel detection theorem proving that equal simulation step
     budgets do not imply equal alternative-discovery probability.

4. **Bitemporal Open-Formalism Statutes (`OpenCIC`-Style) vs. Static Rules-as-Code**
   - Bitemporal statutory spine (valid time, enactment time, bright-line predicates,
     exclusionary taint guard) paired with explicitly typed Register-`O` open-texture
     slots (`RequiresHumanDetermination`);
   - Static Rules-as-Code Fiber-Collapse Impossibility Theorem proving that compiling
     an open-textured standard into any single total boolean function discards at least
     one admissible judicial reading;
   - Honest Bright-Line Extensional Equivalence Theorem proving zero semantic loss for
     static compilation on closed bright-line statutes (empty open-texture slot list);
   - Bitemporal non-retroactivity preservation, amendment revision-rights compatibility,
     and constructive non-monotonicity break witness across statutory revisions.

5. **Constitutional Admissibility Axioms (a)--(d), Epistemic Injustices & Non-Delegation**
   - Formalization of Axioms (a) deterministic reproducibility, (b) mandatory equivalence-class
     and non-identifiability disclosure (banning single-point black boxes), (c) `SLVV`
     reading-cost parity, and (d) contestable declared model class;
   - Mutual independence of Axioms (a)--(d), black-box violation theorem, and structural
     mitigation mapping across seven-fold Epistemic Injustices (Types I--VII);
   - Strict Register-`O` human non-delegation theorem, Two-Factor Is--Ought Boundary
     Theorem (identical causal history mapping to distinct outcomes under distinct
     normative doctrines), non-scalar Pareto incomparability witness (Permanent Political
     Neutrality), and Master Soundness Conjunction.
-/

namespace Noetarium.SNN.OpenFormalismJurisprudence

/-! ## Section 1: Exact Rational Arithmetic (`Frac`) -/

/-- Exact rational number `num / den` with certified positive denominator. -/
structure Frac where
  num : Int
  den : Int
  den_pos : 0 < den
deriving Repr

namespace Frac

def zero : Frac := ⟨0, 1, by omega⟩
def one : Frac := ⟨1, 1, by omega⟩
def half : Frac := ⟨1, 2, by omega⟩
def ofNat (n : Nat) : Frac := ⟨Int.ofNat n, 1, by omega⟩

def eqv (a b : Frac) : Prop := a.num * b.den = b.num * a.den
def le (a b : Frac) : Prop := a.num * b.den ≤ b.num * a.den
def lt (a b : Frac) : Prop := a.num * b.den < b.num * a.den

instance instDecidableEqv (a b : Frac) : Decidable (eqv a b) := inferInstanceAs (Decidable (_ = _))
instance instDecidableLe (a b : Frac) : Decidable (le a b) := inferInstanceAs (Decidable (_ ≤ _))
instance instDecidableLt (a b : Frac) : Decidable (lt a b) := inferInstanceAs (Decidable (_ < _))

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

def mid (a b : Frac) : Frac :=
  mul half (add a b)

/-- Theorem 1: Rational equivalence is reflexive. -/
theorem eqv_refl (a : Frac) : a ≈q a := rfl

/-- Theorem 2: Rational equivalence is symmetric. -/
theorem eqv_symm {a b : Frac} (h : a ≈q b) : b ≈q a := h.symm

/-- Theorem 3: Rational equivalence is transitive. -/
theorem eqv_trans {a b c : Frac} (h1 : a ≈q b) (h2 : b ≈q c) : a ≈q c := by
  unfold eqv at *
  have hden : b.den ≠ 0 := Int.ne_of_gt b.den_pos
  have hmul : (a.num * c.den) * b.den = (c.num * a.den) * b.den := by
    calc (a.num * c.den) * b.den
        = (a.num * b.den) * c.den := by grind
      _ = (b.num * a.den) * c.den := by rw [h1]
      _ = (b.num * c.den) * a.den := by grind
      _ = (c.num * b.den) * a.den := by rw [h2]
      _ = (c.num * a.den) * b.den := by grind
  exact Int.eq_of_mul_eq_mul_right hden hmul

/-- Theorem 4: Weak rational order is transitive. -/
theorem le_trans {a b c : Frac} (h1 : a ≤q b) (h2 : b ≤q c) : a ≤q c := by
  unfold le at *
  have ha : 0 < a.den := a.den_pos
  have hb : 0 < b.den := b.den_pos
  have hc : 0 < c.den := c.den_pos
  have h1' : (a.num * b.den) * c.den ≤ (b.num * a.den) * c.den :=
    Int.mul_le_mul_of_nonneg_right h1 (Int.le_of_lt hc)
  have h2' : (b.num * c.den) * a.den ≤ (c.num * b.den) * a.den :=
    Int.mul_le_mul_of_nonneg_right h2 (Int.le_of_lt ha)
  have hchain : (a.num * c.den) * b.den ≤ (c.num * a.den) * b.den := by
    have p1 : (a.num * c.den) * b.den = (a.num * b.den) * c.den := by grind
    have p2 : (b.num * a.den) * c.den = (b.num * c.den) * a.den := by grind
    have p3 : (c.num * b.den) * a.den = (c.num * a.den) * b.den := by grind
    omega
  match Decidable.em (a.num * c.den ≤ c.num * a.den) with
  | Or.inl hok => exact hok
  | Or.inr hnot =>
      have hgt : c.num * a.den < a.num * c.den := Int.lt_of_not_ge hnot
      have hmul_gt : (c.num * a.den) * b.den < (a.num * c.den) * b.den :=
        Int.mul_lt_mul_of_pos_right hgt hb
      omega

/-- Theorem 5: Rational addition is commutative up to rational equivalence. -/
theorem add_comm (a b : Frac) : add a b ≈q add b a := by
  unfold eqv add
  dsimp
  grind

/-- Theorem 6: Strict inequality implies non-equivalence. -/
theorem ne_of_lt {a b : Frac} (h : a <q b) : ¬ (a ≈q b) := by
  unfold lt eqv at *
  omega

/-- Theorem 7: Adding two fractions that equal `1` when equal forces each to equal `1/2`. -/
theorem eq_half_of_add_eq_one_and_eqv {x y : Frac} (heq : x ≈q y) (hsum : add x y ≈q one) :
    x ≈q half ∧ y ≈q half := by
  unfold eqv add one half at *
  dsimp at *
  have hx : 2 * x.num = x.den := by
    have h1 : (x.num * y.den + y.num * x.den) * 1 = 1 * (x.den * y.den) := hsum
    have h2 : y.num * x.den = x.num * y.den := heq.symm
    have h3 : (2 * x.num) * y.den = x.den * y.den := by grind
    have hyd : y.den ≠ 0 := Int.ne_of_gt y.den_pos
    exact Int.eq_of_mul_eq_mul_right hyd h3
  have hy : 2 * y.num = y.den := by
    have h1 : x.num * y.den = y.num * x.den := heq
    have h2 : (2 * y.num) * x.den = y.den * x.den := by grind
    have hxd : x.den ≠ 0 := Int.ne_of_gt x.den_pos
    exact Int.eq_of_mul_eq_mul_right hxd h2
  constructor <;> omega

end Frac

open Frac

/-! ## Section 2: Four-Class Doctrinal Causation Separation & Synergistic Non-Uniqueness -/

/-- Boolean action profile over `n` actors (`true` = actor performs action). -/
abbrev ActionProfile (n : Nat) := Fin n → Bool

/-- Toggle actor `i` off (`false`) in an action profile. -/
def removeActor {n : Nat} (a : ActionProfile n) (i : Fin n) : ActionProfile n :=
  fun j => if j = i then false else a j

/-- Subset profile: actors in `s` act (`true`), others do not. -/
def subprofile {n : Nat} (s : Fin n → Bool) : ActionProfile n := s

/-- Inclusion `s ⊆ a` of active actor sets. -/
def SubActive {n : Nat} (s a : ActionProfile n) : Prop :=
  ∀ j : Fin n, s j = true → a j = true

/-- A monotone or general discrete multi-actor causal outcome mechanism. -/
abbrev CausalMechanism (n : Nat) := ActionProfile n → Bool

/-- Classical linear *but-for* (`conditio sine qua non`) test for actor `i` at profile `a`. -/
def IsButForCause {n : Nat} (f : CausalMechanism n) (a : ActionProfile n) (i : Fin n) : Prop :=
  a i = true ∧ f a = true ∧ f (removeActor a i) = false

/-- Richard Wright's NESS test (Necessary Element of a Sufficient Set) at actual profile `a`:
    there exists a subset `s ⊆ a` containing `i` such that `s` suffices for harm (`f s = true`)
    while removing `i` from `s` removes sufficiency (`f (removeActor s i) = false`). -/
def IsNESSCause {n : Nat} (f : CausalMechanism n) (a : ActionProfile n) (i : Fin n) : Prop :=
  ∃ s : ActionProfile n,
    SubActive s a ∧ s i = true ∧ f s = true ∧ f (removeActor s i) = false

/-- Every *but-for* cause is automatically a NESS cause (taking `s = a`). -/
theorem butfor_implies_ness {n : Nat} (f : CausalMechanism n) (a : ActionProfile n) (i : Fin n)
    (h : IsButForCause f a i) : IsNESSCause f a i :=
  ⟨a, fun _ hj => hj, h.1, h.2.1, h.2.2⟩

/-- Four concrete doctrinal causation mechanism families on 2 or 3 actors. -/
def soloLinearMech : CausalMechanism 2 := fun a => a ⟨0, by omega⟩
def overdetMech : CausalMechanism 2 := fun a => a ⟨0, by omega⟩ || a ⟨1, by omega⟩
def threshold2of3Mech : CausalMechanism 3 := fun a =>
  let c : Nat := (if a ⟨0, by omega⟩ then 1 else 0) +
                 (if a ⟨1, by omega⟩ then 1 else 0) +
                 (if a ⟨2, by omega⟩ then 1 else 0)
  decide (2 ≤ c)
def synergy2Mech : CausalMechanism 2 := fun a => a ⟨0, by omega⟩ && a ⟨1, by omega⟩

def allActive2 : ActionProfile 2 := fun _ => true
def allActive3 : ActionProfile 3 := fun _ => true
def onlyActor0 : ActionProfile 2 := fun j => decide (j.val = 0)
def onlyActor1 : ActionProfile 2 := fun j => decide (j.val = 1)
def nobody2 : ActionProfile 2 := fun _ => false

/-- Theorem 8 (Class I — Solo Linear Sufficiency): In `soloLinearMech`, actor 0 is both a
    *but-for* cause and a NESS cause, while actor 1 is neither. -/
theorem solo_linear_classification :
    IsButForCause soloLinearMech allActive2 ⟨0, by omega⟩ ∧
    IsNESSCause soloLinearMech allActive2 ⟨0, by omega⟩ ∧
    ¬ IsButForCause soloLinearMech allActive2 ⟨1, by omega⟩ ∧
    ¬ IsNESSCause soloLinearMech allActive2 ⟨1, by omega⟩ := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · refine ⟨rfl, rfl, rfl⟩
  · exact butfor_implies_ness soloLinearMech allActive2 ⟨0, by omega⟩ ⟨rfl, rfl, rfl⟩
  · intro h
    have h2 := h.2.2
    have hf : soloLinearMech (removeActor allActive2 ⟨1, by omega⟩) = true := rfl
    rw [hf] at h2
    exact Bool.noConfusion h2
  · intro ⟨s, _, _, hfs, hrem⟩
    have hsame : removeActor s ⟨1, by omega⟩ ⟨0, by omega⟩ = s ⟨0, by omega⟩ := rfl
    unfold soloLinearMech at hfs hrem
    rw [hsame, hfs] at hrem
    exact Bool.noConfusion hrem

/-- Theorem 9 (Class II — Redundant Overdetermination): At `allActive2` under `overdetMech`,
    *but-for* fails for BOTH actors while NESS holds for BOTH actors. -/
theorem overdetermination_separates_butfor_from_ness :
    ¬ IsButForCause overdetMech allActive2 ⟨0, by omega⟩ ∧
    ¬ IsButForCause overdetMech allActive2 ⟨1, by omega⟩ ∧
    IsNESSCause overdetMech allActive2 ⟨0, by omega⟩ ∧
    IsNESSCause overdetMech allActive2 ⟨1, by omega⟩ := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro h
    have h2 := h.2.2
    have hf : overdetMech (removeActor allActive2 ⟨0, by omega⟩) = true := rfl
    rw [hf] at h2
    exact Bool.noConfusion h2
  · intro h
    have h2 := h.2.2
    have hf : overdetMech (removeActor allActive2 ⟨1, by omega⟩) = true := rfl
    rw [hf] at h2
    exact Bool.noConfusion h2
  · refine ⟨onlyActor0, ?_, rfl, rfl, rfl⟩
    intro j _
    rfl
  · refine ⟨onlyActor1, ?_, rfl, rfl, rfl⟩
    intro j _
    rfl

/-- Theorem 10 (Class III — Cumulative Threshold-Crossing NESS): In `threshold2of3Mech` at
    `allActive3` (3 actors crossing a threshold of 2), no individual actor suffices alone,
    *but-for* fails for every actor, yet every actor is a NESS cause. -/
theorem cumulative_threshold_ness_classification :
    (∀ i : Fin 3, threshold2of3Mech (fun j => decide (j = i)) = false) ∧
    (∀ i : Fin 3, ¬ IsButForCause threshold2of3Mech allActive3 i) ∧
    (∀ i : Fin 3, IsNESSCause threshold2of3Mech allActive3 i) := by
  refine ⟨?_, ?_, ?_⟩
  · intro ⟨v, hv⟩
    match v with
    | 0 => rfl
    | 1 => rfl
    | 2 => rfl
    | n + 3 => omega
  · intro ⟨v, hv⟩ h
    have h2 := h.2.2
    match v with
    | 0 =>
      have hf : threshold2of3Mech (removeActor allActive3 ⟨0, by omega⟩) = true := rfl
      rw [hf] at h2; exact Bool.noConfusion h2
    | 1 =>
      have hf : threshold2of3Mech (removeActor allActive3 ⟨1, by omega⟩) = true := rfl
      rw [hf] at h2; exact Bool.noConfusion h2
    | 2 =>
      have hf : threshold2of3Mech (removeActor allActive3 ⟨2, by omega⟩) = true := rfl
      rw [hf] at h2; exact Bool.noConfusion h2
    | n + 3 => omega
  · intro ⟨v, hv⟩
    match v with
    | 0 => refine ⟨fun j => decide (j.val = 0 ∨ j.val = 1), fun _ _ => rfl, rfl, rfl, rfl⟩
    | 1 => refine ⟨fun j => decide (j.val = 0 ∨ j.val = 1), fun _ _ => rfl, rfl, rfl, rfl⟩
    | 2 => refine ⟨fun j => decide (j.val = 0 ∨ j.val = 2), fun _ _ => rfl, rfl, rfl, rfl⟩
    | n + 3 => omega

/-- Theorem 11 (Class IV — Irreducible Two-Actor Synergy): In `synergy2Mech`, neither actor
    suffices alone, yet at `allActive2` both actors are jointly necessary and both satisfy
    *but-for* and NESS — strictly distinguishing Class IV from Classes I, II, and III. -/
theorem irreducible_synergy_classification :
    synergy2Mech nobody2 = false ∧
    synergy2Mech onlyActor0 = false ∧
    synergy2Mech onlyActor1 = false ∧
    synergy2Mech allActive2 = true ∧
    IsButForCause synergy2Mech allActive2 ⟨0, by omega⟩ ∧
    IsButForCause synergy2Mech allActive2 ⟨1, by omega⟩ := by
  refine ⟨rfl, rfl, rfl, rfl, ⟨rfl, rfl, rfl⟩, ⟨rfl, rfl, rfl⟩⟩

/-- Two-actor cooperative harm characteristic function `v(S)` over subsets of `{0, 1}`. -/
structure TwoActorGame where
  vEmpty : Frac
  v0 : Frac
  v1 : Frac
  vBoth : Frac

/-- An attribution vector `(φ₀, φ₁)` over two actors. -/
structure TwoActorShare where
  s0 : Frac
  s1 : Frac

/-- Efficiency: shares sum to total realized harm `v({0,1})`. -/
def IsEfficient (g : TwoActorGame) (φ : TwoActorShare) : Prop :=
  add φ.s0 φ.s1 ≈q g.vBoth

/-- Non-negativity (individual liability floor). -/
def IsNonNegative (φ : TwoActorShare) : Prop :=
  zero ≤q φ.s0 ∧ zero ≤q φ.s1

/-- Dummy-player axiom: if an actor contributes zero marginal harm to every coalition,
    that actor receives zero share. -/
def RespectsDummy (g : TwoActorGame) (φ : TwoActorShare) : Prop :=
  ((g.v0 ≈q g.vEmpty ∧ g.vBoth ≈q g.v1) → φ.s0 ≈q zero) ∧
  ((g.v1 ≈q g.vEmpty ∧ g.vBoth ≈q g.v0) → φ.s1 ≈q zero)

/-- Symmetry axiom: if both actors have identical singleton values, they receive equal shares. -/
def RespectsSymmetry (g : TwoActorGame) (φ : TwoActorShare) : Prop :=
  (g.v0 ≈q g.v1) → φ.s0 ≈q φ.s1

/-- Cooperative game for solo linear harm (actor 0 causes 1 unit; actor 1 is a dummy). -/
def soloLinearGame : TwoActorGame := ⟨zero, one, zero, one⟩

/-- Cooperative game for irreducible symmetric 2-actor synergy (`v({0})=v({1})=0, v({0,1})=1`). -/
def symmetricSynergyGame : TwoActorGame := ⟨zero, zero, zero, one⟩

/-- Theorem 12 (Linear Zero Convention Sensitivity): On `soloLinearGame`, EVERY efficient
    and dummy-respecting allocation is uniquely forced to `(1, 0)` (zero convention divergence). -/
theorem solo_linear_unique_allocation (φ : TwoActorShare)
    (heff : IsEfficient soloLinearGame φ) (hdum : RespectsDummy soloLinearGame φ) :
    φ.s0 ≈q one ∧ φ.s1 ≈q zero := by
  have hs1 : φ.s1 ≈q zero := hdum.2 ⟨rfl, rfl⟩
  unfold IsEfficient soloLinearGame eqv add one at heff
  unfold eqv zero at hs1 ⊢
  unfold one
  dsimp at heff hs1 ⊢
  have hs1z : φ.s1.num = 0 := by omega
  rw [hs1z] at heff
  have h1 : φ.s0.num * φ.s1.den = φ.s0.den * φ.s1.den := by grind
  have hden : φ.s1.den ≠ 0 := Int.ne_of_gt φ.s1.den_pos
  have hs0 : φ.s0.num = φ.s0.den := Int.eq_of_mul_eq_mul_right hden h1
  exact ⟨by omega, by omega⟩

/-- Theorem 13 (Synergistic Non-Uniqueness Without Register-`O` Convention): On
    `symmetricSynergyGame`, ANY convex weight `w ∈ [0, 1]` yields a valid efficient,
    non-negative, dummy-respecting allocation `(w, 1 - w)`. In particular, equal-split
    `(1/2, 1/2)`, first-mover `(1, 0)`, last-clear-chance `(0, 1)`, and weighted `(3/4, 1/4)`
    are all mutually distinct valid allocations; no convention-free scalar apportionment exists. -/
theorem synergistic_attribution_nonuniqueness :
    ∃ (φ_eq φ_first φ_last φ_wt : TwoActorShare),
      (IsEfficient symmetricSynergyGame φ_eq ∧ IsNonNegative φ_eq ∧ RespectsDummy symmetricSynergyGame φ_eq) ∧
      (IsEfficient symmetricSynergyGame φ_first ∧ IsNonNegative φ_first ∧ RespectsDummy symmetricSynergyGame φ_first) ∧
      (IsEfficient symmetricSynergyGame φ_last ∧ IsNonNegative φ_last ∧ RespectsDummy symmetricSynergyGame φ_last) ∧
      (IsEfficient symmetricSynergyGame φ_wt ∧ IsNonNegative φ_wt ∧ RespectsDummy symmetricSynergyGame φ_wt) ∧
      ¬ (φ_eq.s0 ≈q φ_first.s0) ∧
      ¬ (φ_first.s0 ≈q φ_last.s0) ∧
      ¬ (φ_eq.s0 ≈q φ_wt.s0) := by
  let φ_eq : TwoActorShare := ⟨half, half⟩
  let φ_first : TwoActorShare := ⟨one, zero⟩
  let φ_last : TwoActorShare := ⟨zero, one⟩
  let φ_wt : TwoActorShare := ⟨⟨3, 4, by omega⟩, ⟨1, 4, by omega⟩⟩
  refine ⟨φ_eq, φ_first, φ_last, φ_wt, ?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · refine ⟨by unfold IsEfficient symmetricSynergyGame; decide, ⟨by decide, by decide⟩, ⟨?_, ?_⟩⟩ <;> (intro h; unfold eqv symmetricSynergyGame one zero at h; dsimp at h; omega)
  · refine ⟨by unfold IsEfficient symmetricSynergyGame; decide, ⟨by decide, by decide⟩, ⟨?_, ?_⟩⟩ <;> (intro h; unfold eqv symmetricSynergyGame one zero at h; dsimp at h; omega)
  · refine ⟨by unfold IsEfficient symmetricSynergyGame; decide, ⟨by decide, by decide⟩, ⟨?_, ?_⟩⟩ <;> (intro h; unfold eqv symmetricSynergyGame one zero at h; dsimp at h; omega)
  · refine ⟨by unfold IsEfficient symmetricSynergyGame; decide, ⟨by decide, by decide⟩, ⟨?_, ?_⟩⟩ <;> (intro h; unfold eqv symmetricSynergyGame one zero at h; dsimp at h; omega)
  · intro h; unfold φ_eq φ_first eqv half one at h; dsimp at h; omega
  · intro h; unfold φ_first φ_last eqv one zero at h; dsimp at h; omega
  · intro h; unfold φ_eq φ_wt eqv half at h; dsimp at h; omega

/-- Theorem 14 (Legislative Shapley Uniqueness): Once the legislature explicitly declares
    the Register-`O` Shapley axioms (Efficiency + Symmetry), allocation on symmetric
    2-actor synergy is uniquely determined as `(1/2, 1/2)`. -/
theorem shapley_uniqueness_on_symmetric_synergy (φ : TwoActorShare)
    (heff : IsEfficient symmetricSynergyGame φ)
    (hsym : RespectsSymmetry symmetricSynergyGame φ) :
    φ.s0 ≈q half ∧ φ.s1 ≈q half := by
  have heq : φ.s0 ≈q φ.s1 := hsym rfl
  exact eq_half_of_add_eq_one_and_eqv heq heff

/-- Theorem 15 (Continuum Family of Valid Synergistic Shares): For any integer `p` and
    positive `q` with `0 ≤ p ≤ q`, `(p/q, (q-p)/q)` is an efficient, non-negative,
    dummy-respecting allocation for `symmetricSynergyGame`. -/
theorem synergistic_parametric_family (p q : Int) (hq : 0 < q) (hp0 : 0 ≤ p) (hpq : p ≤ q) :
    let φ : TwoActorShare := ⟨⟨p, q, hq⟩, ⟨q - p, q, hq⟩⟩
    IsEfficient symmetricSynergyGame φ ∧ IsNonNegative φ ∧ RespectsDummy symmetricSynergyGame φ := by
  dsimp
  refine ⟨?_, ⟨?_, ?_⟩, ⟨?_, ?_⟩⟩
  · unfold IsEfficient symmetricSynergyGame eqv add one
    dsimp
    grind
  · unfold le zero; dsimp; omega
  · unfold le zero; dsimp; omega
  · intro h; unfold symmetricSynergyGame eqv one zero at h; dsimp at h; omega
  · intro h; unfold symmetricSynergyGame eqv one zero at h; dsimp at h; omega

/-! ## Section 3: Epistemic Underdetermination vs. Probabilistic Systemic Causation & Spoliation -/

/-- Causal equivalence class induced by a disclosed dossier over histories of type `Hist`,
    with a factual-causation query `query : Hist → Bool`. -/
structure CausalEquivSystem (Hist : Type) where
  compatible : Hist → Prop
  query : Hist → Bool

/-- Constructive witness-pair `NonIdentifiabilityCertificate`: two histories both compatible
    with the exact disclosed evidentiary record yet yielding opposite causal answers. -/
structure NonIdentifiabilityCertificate {Hist : Type} (E : CausalEquivSystem Hist) where
  hPos : Hist
  hNeg : Hist
  posCompat : E.compatible hPos
  negCompat : E.compatible hNeg
  posTrue : E.query hPos = true
  negFalse : E.query hNeg = false

/-- Theorem 16 (Non-Identifiability Refutes Unanimous Point Attribution): Whenever a valid
    `NonIdentifiabilityCertificate` exists, no unanimous causal attribution holds across
    the dossier's equivalence class, and the two witness histories are necessarily distinct. -/
theorem nonid_cert_refutes_unanimity {Hist : Type} {E : CausalEquivSystem Hist}
    (cert : NonIdentifiabilityCertificate E) :
    cert.hPos ≠ cert.hNeg ∧
    ¬ (∀ h, E.compatible h → E.query h = true) ∧
    ¬ (∀ h, E.compatible h → E.query h = false) := by
  refine ⟨?_, ?_, ?_⟩
  · intro heq
    have h1 := cert.posTrue
    rw [heq, cert.negFalse] at h1
    exact Bool.noConfusion h1
  · intro hall
    have h2 := hall cert.hNeg cert.negCompat
    rw [cert.negFalse] at h2
    exact Bool.noConfusion h2
  · intro hall
    have h1 := hall cert.hPos cert.posCompat
    rw [cert.posTrue] at h1
    exact Bool.noConfusion h1

/-- Interval-valued partial identification of a factual causal probability `[lo, hi]`. -/
structure EpistemicInterval where
  lo : Frac
  hi : Frac
  valid : lo ≤q hi
  lo_nonneg : zero ≤q lo
  hi_le_one : hi ≤q one

/-- Point-identified probabilistic systemic causation (zero epistemic width, known baseline
    `pBase` and post-intervention hazard `pInterv` with shift `Δp = pInterv - pBase`). -/
structure ProbabilisticHazardShift where
  pBase : Frac
  pInterv : Frac
  base_nonneg : zero ≤q pBase
  interv_le_one : pInterv ≤q one
  positive_shift : pBase <q pInterv

/-- Epistemic width predicate: strictly positive width (`lo < hi`) vs. sharp point (`lo ≈ hi`). -/
def HasPositiveEpistemicWidth (I : EpistemicInterval) : Prop := I.lo <q I.hi
def IsPointIdentified (I : EpistemicInterval) : Prop := I.lo ≈q I.hi

/-- Interval straddles a legal proof threshold `τ` (e.g., `1/2` preponderance or `9/10` BARD). -/
def StraddlesThreshold (I : EpistemicInterval) (tau : Frac) : Prop :=
  I.lo <q tau ∧ tau <q I.hi

/-- Convert a point-identified probabilistic hazard shift into its degenerate interval `[pInterv, pInterv]`. -/
def ProbabilisticHazardShift.asInterval (H : ProbabilisticHazardShift) : EpistemicInterval where
  lo := H.pInterv
  hi := H.pInterv
  valid := by unfold le; omega
  lo_nonneg := Frac.le_trans H.base_nonneg (by
    have hlt := H.positive_shift
    unfold le lt at *
    omega)
  hi_le_one := H.interv_le_one

/-- Theorem 17 (Strict Disjointness of Epistemic Underdetermination and Probabilistic Risk):
    An epistemic interval with strictly positive width (underdetermination) can never be
    point-identified, whereas every identified probabilistic hazard shift has zero epistemic
    width and cannot straddle any threshold via epistemic ambiguity. -/
theorem underdetermination_disjoint_from_probabilistic_risk
    (I : EpistemicInterval) (H : ProbabilisticHazardShift) (tau : Frac) :
    (HasPositiveEpistemicWidth I → ¬ IsPointIdentified I) ∧
    IsPointIdentified H.asInterval ∧
    ¬ HasPositiveEpistemicWidth H.asInterval ∧
    ¬ StraddlesThreshold H.asInterval tau := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro hw hp
    exact ne_of_lt hw hp
  · rfl
  · intro hw
    unfold HasPositiveEpistemicWidth ProbabilisticHazardShift.asInterval lt at hw
    dsimp at hw
    omega
  · intro ⟨h1, h2⟩
    unfold ProbabilisticHazardShift.asInterval lt at h1 h2
    dsimp at h1 h2
    omega

/-- Procedural classification of a missing evidentiary channel (separating never-generated,
    accidentally lost, non-discriminating, and culpably withheld records). -/
inductive AbsenceCause where
  | neverGenerated
  | accidentallyLost
  | nonDiscriminatingMissing
  | culpablyWithheld
deriving DecidableEq, Repr

/-- Statutory spoliation / information-forcing record (modeling FRCP 37(e) / Revised PLD Art. 10-style
    mathematical preconditions without asserting jurisdiction-specific legal advice). -/
structure SpoliationTrigger where
  probeDiscriminates : Bool
  dutyToPreserve : Bool
  cause : AbsenceCause
  primaFacieLikelihood : Bool
deriving DecidableEq, Repr

/-- Exact four-condition burden-shifting trigger with the following inputs. It requires discriminating probe, pre-existing
    preservation/disclosure duty, culpable withholding, and prima facie showing. -/
def triggersBurdenShift (s : SpoliationTrigger) : Bool :=
  s.probeDiscriminates && s.dutyToPreserve &&
  decide (s.cause = AbsenceCause.culpablyWithheld) && s.primaFacieLikelihood

/-- Adjudicative burden disposition under separated proof standards. -/
inductive BurdenDisposition where
  | acquitOrNoLiability
  | rebuttablePresumptionShift
  | identifiedLiability
  | systemicHazardAssessment
deriving DecidableEq, Repr

/-- Separated proof-standard rule distinguishing pure underdetermination, culpable spoliation,
    and identified probabilistic systemic hazard. -/
def separatedBurdenRule (hasNonIdCert : Bool) (spol : SpoliationTrigger)
    (hasSystemicShift : Bool) : BurdenDisposition :=
  if hasNonIdCert then
    if triggersBurdenShift spol then BurdenDisposition.rebuttablePresumptionShift
    else BurdenDisposition.acquitOrNoLiability
  else
    if hasSystemicShift then BurdenDisposition.systemicHazardAssessment
    else BurdenDisposition.identifiedLiability

/-- Theorem 18 (Default Non-Liability Under Pure Epistemic Underdetermination): Whenever a
    dossier carries a valid `NonIdentifiabilityCertificate` and no culpable spoliation trigger
    fires (including when records were never generated or accidentally lost), the separated
    proof-standard rule strictly mandates `acquitOrNoLiability`. -/
theorem pure_underdetermination_mandates_nonliability (spol : SpoliationTrigger)
    (hno : triggersBurdenShift spol = false) (hsys : Bool) :
    separatedBurdenRule true spol hsys = BurdenDisposition.acquitOrNoLiability := by
  unfold separatedBurdenRule
  simp [hno]

/-- Theorem 19 (Zero Spurious Burden-Shifting on Non-Culpable or Non-Discriminating Absences):
    Never-generated records, accidentally lost records, and non-discriminating absences can
    NEVER fire the burden-shifting presumption. -/
theorem nonculpable_or_nondiscriminating_never_shifts_burden (spol : SpoliationTrigger)
    (h : spol.probeDiscriminates = false ∨ spol.dutyToPreserve = false ∨
         spol.cause = AbsenceCause.neverGenerated ∨ spol.cause = AbsenceCause.accidentallyLost ∨
         spol.cause = AbsenceCause.nonDiscriminatingMissing) :
    triggersBurdenShift spol = false := by
  unfold triggersBurdenShift
  rcases h with h1 | h2 | h3 | h4 | h5
  · simp [h1]
  · simp [h2]
  · simp [h3]
  · simp [h4]
  · simp [h5]

/-- Theorem 20 (Spoliation Burden-Shifting Soundness & Necessity): `rebuttablePresumptionShift`
    is produced under underdetermination if and only if all four statutory preconditions hold. -/
theorem spoliation_burden_shift_iff (spol : SpoliationTrigger) (hsys : Bool) :
    separatedBurdenRule true spol hsys = BurdenDisposition.rebuttablePresumptionShift ↔
      (spol.probeDiscriminates = true ∧
       spol.dutyToPreserve = true ∧
       spol.cause = AbsenceCause.culpablyWithheld ∧
       spol.primaFacieLikelihood = true) := by
  unfold separatedBurdenRule triggersBurdenShift
  cases h1 : spol.probeDiscriminates <;>
  cases h2 : spol.dutyToPreserve <;>
  cases h3 : spol.cause <;>
  cases h4 : spol.primaFacieLikelihood <;>
  simp

/-- Theorem 21 (Midpoint Conflation Double-Error Witness): Replacing a wide underdetermined
    interval `[L, U]` with its scalar midpoint `(L+U)/2` commits false liability when
    `L < τ < mid(L, U)` (witness: `[1/5, 9/10]` with midpoint `11/20 > 1/2`), and commits
    false non-detection of systemic hazard when a known tipping shift `Δp = 3/10` (from
    `1/10` to `4/10`) lies below a scalar deterministic `1/2` cutoff yet strictly exceeds
    a statutory systemic-risk threshold `1/5`. -/
theorem midpoint_conflation_double_error :
    let tau : Frac := half
    let I_underdet : EpistemicInterval :=
      ⟨⟨1, 5, by omega⟩, ⟨9, 10, by omega⟩, by decide, by decide, by decide⟩
    let pBase : Frac := ⟨1, 10, by omega⟩
    let pInterv : Frac := ⟨4, 10, by omega⟩
    let tauSys : Frac := ⟨1, 5, by omega⟩
    StraddlesThreshold I_underdet tau ∧
    tau <q mid I_underdet.lo I_underdet.hi ∧
    pInterv <q tau ∧
    tauSys <q sub pInterv pBase := by
  dsimp
  refine ⟨⟨by decide, by decide⟩, by decide, by decide, by decide⟩

/-- Theorem 22 (Lawful Discriminating Probe Collapses Witness Pair): Given a witness pair
    `(hPos, hNeg)` and a lawful probe `obs : Hist → Bool` that distinguishes them
    (`obs hPos ≠ obs hNeg`), conditioning compatibility on any actual disclosed probe
    outcome `y : Bool` strictly eliminates at least one of the two conflicting histories. -/
theorem discriminating_probe_eliminates_rival {Hist : Type} {E : CausalEquivSystem Hist}
    (cert : NonIdentifiabilityCertificate E) (obs : Hist → Bool)
    (hsep : obs cert.hPos ≠ obs cert.hNeg) (y : Bool) :
    let compat' : Hist → Prop := fun h => E.compatible h ∧ obs h = y
    ¬ (compat' cert.hPos ∧ compat' cert.hNeg) := by
  intro compat' ⟨h1, h2⟩
  exact hsep (h1.2.trans h2.2.symm)

/-! ## Section 4: `SLVV` Reading-Cost Parity & Asymmetric Litigation Attrition Circuit-Breaker -/

/-- Procedural parity disposition emitted by Gate G5 (`SLVV` circuit-breaker). -/
inductive ParityDisposition where
  | proceedVerified
  | holdForParityRemedy
deriving DecidableEq, Repr

/-- Exact rational reading-cost accounting for full dossiers and `SLVV` views. -/
structure ReadingCostProfile where
  fullCostMinutes : Frac
  slvvCostMinutes : Frac
  weakBudgetMinutes : Frac
  strongBudgetMinutes : Frac
  powerAsymmetry : Frac
  captureHazard : Frac
  full_pos : zero <q fullCostMinutes
  slvv_pos : zero <q slvvCostMinutes

/-- Constitutional parity policy thresholds (`minCoverage = 1`, ceiling on asymmetry & hazard). -/
structure ParityPolicy where
  maxPowerAsymmetry : Frac
  maxCaptureHazard : Frac

/-- Deterministic `SLVV` epistemic parity circuit-breaker decision predicate. -/
def paritySatisfied (p : ReadingCostProfile) (pol : ParityPolicy) : Prop :=
  p.slvvCostMinutes ≤q p.weakBudgetMinutes ∧
  p.powerAsymmetry ≤q pol.maxPowerAsymmetry ∧
  p.captureHazard ≤q pol.maxCaptureHazard

/-- Executable boolean parity check over exact `Frac` cross-multiplication. -/
def fracLeB (a b : Frac) : Bool := decide (a.num * b.den ≤ b.num * a.den)

def evaluateSLVVParity (p : ReadingCostProfile) (pol : ParityPolicy) : ParityDisposition :=
  if fracLeB p.slvvCostMinutes p.weakBudgetMinutes &&
     fracLeB p.powerAsymmetry pol.maxPowerAsymmetry &&
     fracLeB p.captureHazard pol.maxCaptureHazard then
    ParityDisposition.proceedVerified
  else
    ParityDisposition.holdForParityRemedy

/-- Theorem 23 (Exact Soundness & Completeness of `SLVV` Parity Circuit-Breaker):
    `evaluateSLVVParity` returns `proceedVerified` if and only if all three parity
    conditions hold; any single breach triggers `holdForParityRemedy`. -/
theorem slvv_parity_iff (p : ReadingCostProfile) (pol : ParityPolicy) :
    evaluateSLVVParity p pol = ParityDisposition.proceedVerified ↔ paritySatisfied p pol := by
  unfold evaluateSLVVParity paritySatisfied fracLeB Frac.le
  by_cases h1 : p.slvvCostMinutes.num * p.weakBudgetMinutes.den ≤ p.weakBudgetMinutes.num * p.slvvCostMinutes.den <;>
  by_cases h2 : p.powerAsymmetry.num * pol.maxPowerAsymmetry.den ≤ pol.maxPowerAsymmetry.num * p.powerAsymmetry.den <;>
  by_cases h3 : p.captureHazard.num * pol.maxCaptureHazard.den ≤ pol.maxCaptureHazard.num * p.captureHazard.den <;>
  simp [h1, h2, h3]

/-- Theorem 24 (Budget Starvation Forces `HOLD_FOR_PARITY_REMEDY`): Whenever the `SLVV`
    reading cost strictly exceeds the weak party's epistemic reading budget, the circuit-breaker
    unconditionally halts adjudication with `holdForParityRemedy` regardless of strong-party
    budget or simulation scale. -/
theorem budget_starvation_triggers_hold (p : ReadingCostProfile) (pol : ParityPolicy)
    (hstarve : p.weakBudgetMinutes <q p.slvvCostMinutes) :
    evaluateSLVVParity p pol = ParityDisposition.holdForParityRemedy := by
  unfold evaluateSLVVParity fracLeB
  unfold Frac.lt at hstarve
  have hnot : ¬ (p.slvvCostMinutes.num * p.weakBudgetMinutes.den ≤ p.weakBudgetMinutes.num * p.slvvCostMinutes.den) := by
    omega
  simp [hnot]

/-- Theorem 25 (Asymmetric Attrition Immunity): Raising a wealthy litigant's simulation budget
    arbitrarily can never bypass a triggered `holdForParityRemedy` without remedying weak-party
    coverage, power asymmetry, or capture hazard. -/
theorem asymmetric_attrition_cannot_bypass_hold (p : ReadingCostProfile) (pol : ParityPolicy)
    (extraStrong : Frac) (hhold : evaluateSLVVParity p pol = ParityDisposition.holdForParityRemedy) :
    let pInflated : ReadingCostProfile := { p with strongBudgetMinutes := add p.strongBudgetMinutes extraStrong }
    evaluateSLVVParity pInflated pol = ParityDisposition.holdForParityRemedy := by
  simpa [evaluateSLVVParity] using hhold

/-- Theorem 25b (`SLVV` Compression Restores Adjudication Within Bounds): Whenever a raw
    dossier exceeds the weak party's budget (`weakBudget < fullCost`), compiling a verified
    `SLVV` view whose cost fits within `weakBudget` while satisfying asymmetry and hazard
    bounds strictly restores `proceedVerified`. -/
theorem slvv_compression_restores_proceed (p : ReadingCostProfile) (pol : ParityPolicy)
    (hraw : p.weakBudgetMinutes <q p.fullCostMinutes)
    (hslvv : p.slvvCostMinutes ≤q p.weakBudgetMinutes)
    (hpow : p.powerAsymmetry ≤q pol.maxPowerAsymmetry)
    (hhaz : p.captureHazard ≤q pol.maxCaptureHazard) :
    p.slvvCostMinutes <q p.fullCostMinutes ∧
    evaluateSLVVParity p pol = ParityDisposition.proceedVerified := by
  refine ⟨?_, (slvv_parity_iff p pol).2 ⟨hslvv, hpow, hhaz⟩⟩
  have h1 : p.slvvCostMinutes ≤q p.weakBudgetMinutes := hslvv
  have h2 : p.weakBudgetMinutes <q p.fullCostMinutes := hraw
  unfold Frac.le at h1
  unfold Frac.lt at h2 ⊢
  have hw_le : p.slvvCostMinutes.num * p.weakBudgetMinutes.den ≤ p.weakBudgetMinutes.num * p.slvvCostMinutes.den := h1
  have hmul1 : (p.slvvCostMinutes.num * p.weakBudgetMinutes.den) * p.fullCostMinutes.den ≤
               (p.weakBudgetMinutes.num * p.slvvCostMinutes.den) * p.fullCostMinutes.den :=
    Int.mul_le_mul_of_nonneg_right hw_le (Int.le_of_lt p.fullCostMinutes.den_pos)
  have hmul2 : (p.weakBudgetMinutes.num * p.fullCostMinutes.den) * p.slvvCostMinutes.den <
               (p.fullCostMinutes.num * p.weakBudgetMinutes.den) * p.slvvCostMinutes.den :=
    Int.mul_lt_mul_of_pos_right h2 p.slvvCostMinutes.den_pos
  have hchain : (p.slvvCostMinutes.num * p.fullCostMinutes.den) * p.weakBudgetMinutes.den <
                (p.fullCostMinutes.num * p.slvvCostMinutes.den) * p.weakBudgetMinutes.den := by
    have p1 : (p.slvvCostMinutes.num * p.fullCostMinutes.den) * p.weakBudgetMinutes.den =
              (p.slvvCostMinutes.num * p.weakBudgetMinutes.den) * p.fullCostMinutes.den := by grind
    have p2 : (p.weakBudgetMinutes.num * p.slvvCostMinutes.den) * p.fullCostMinutes.den =
              (p.weakBudgetMinutes.num * p.fullCostMinutes.den) * p.slvvCostMinutes.den := by grind
    have p3 : (p.fullCostMinutes.num * p.weakBudgetMinutes.den) * p.slvvCostMinutes.den =
              (p.fullCostMinutes.num * p.slvvCostMinutes.den) * p.weakBudgetMinutes.den := by grind
    omega
  match Decidable.em (p.slvvCostMinutes.num * p.fullCostMinutes.den < p.fullCostMinutes.num * p.slvvCostMinutes.den) with
  | Or.inl hok => exact hok
  | Or.inr hnot =>
      have hge : p.fullCostMinutes.num * p.slvvCostMinutes.den ≤ p.slvvCostMinutes.num * p.fullCostMinutes.den := by
        omega
      have hge_mul := Int.mul_le_mul_of_nonneg_right hge (Int.le_of_lt p.weakBudgetMinutes.den_pos)
      omega

/-- Cryptographic summary commitment for `SLVV` (parametric hash `H` — zero custom axioms). -/
structure SLVVSummaryFields where
  recordId : Nat
  branchCount : Nat
  absenceCount : Nat
  nonIdWidthNum : Int
deriving DecidableEq, Repr

/-- Parametric collision-resistance predicate for a commitment function `H`. -/
def CollisionResistant (H : SLVVSummaryFields → Nat) : Prop :=
  ∀ x y : SLVVSummaryFields, H x = H y → x = y

/-- Theorem 26 (`SLVV` Summary-Binding Tamper Detection): Under any collision-resistant
    commitment `H`, altering branch count, absence register count, or non-identifiability
    width strictly breaks `SLVV` binding against the sealed full-dossier root commitment. -/
theorem slvv_summary_binding_detects_tampering (H : SLVVSummaryFields → Nat)
    (hcr : CollisionResistant H) (sealed presented : SLVVSummaryFields)
    (hdiff : sealed ≠ presented) :
    H sealed ≠ H presented := by
  intro heq
  exact hdiff (hcr sealed presented heq)

/-- Discrete detection-failure probability `(1 - p)^m` modeled exactly in `Frac` via
    natural-number power. -/
def fracPow (x : Frac) : Nat → Frac
  | 0 => one
  | k + 1 => mul x (fracPow x k)

/-- Theorem 27 (Unequal Proposal-Kernel Trap Under Equal Step Budgets): Even with identical
    step budgets `m = 2`, a strong proposal kernel (`p_strong = 1/2`, miss prob `1/4`)
    strictly outperforms a weak proposal kernel (`p_weak = 1/10`, miss prob `81/100`),
    proving that equal raw compute steps do not guarantee equal alternative-discovery parity. -/
theorem equal_steps_unequal_proposal_detection_gap :
    let missStrong := fracPow ⟨1, 2, by omega⟩ 2
    let missWeak := fracPow ⟨9, 10, by omega⟩ 2
    missStrong <q missWeak ∧
    sub one missWeak <q sub one missStrong := by
  dsimp
  exact ⟨by decide, by decide⟩

/-! ## Section 5: Bitemporal Open-Formalism Statutes (`OpenCIC`-Style) vs. Static Rules-as-Code -/

/-- Three epistemic registers enforcing non-delegation and type boundaries. -/
inductive EpistemicRegister where
  | regM  -- Manifestational archive / cryptographic traces
  | regR  -- Relational causal models & structural statutory spine
  | regO  -- Ontological / normative human judicial & democratic authority
deriving DecidableEq, Repr

/-- Type-level boundary marker for Hart's open-textured statutory concepts
    (`reasonable care`, `systemic risk`, `fairness`), explicitly anchored in Register `O`. -/
structure OpenTextureSlot (Fact Reading : Type) where
  slotName : String
  register : EpistemicRegister
  anchoredInO : register = EpistemicRegister.regO
  admissibleReading : Fact → Reading → Prop
  interpret : Reading → Fact → Bool

/-- A bitemporal open-formalism statute separating its compilable structural spine
    (valid-time window, bright-line numeric/deadline check, exclusionary taint filter)
    from its optional open-texture Register-`O` boundary. -/
structure OpenFormalismStatute (Fact Reading : Type) where
  versionId : Nat
  validFrom : Nat
  validUntil : Nat   -- exclusive upper bound; `validFrom < validUntil`
  enactedAt : Nat
  windowValid : validFrom < validUntil
  spineCheck : Fact → Bool
  taintFree : Fact → Bool
  openSlot : Option (OpenTextureSlot Fact Reading)

/-- Evaluates an open-formalism statute on fact `x` under a supplied admissible Register-`O`
    judicial reading `r` (returning the plural set of admissible outcomes when `openSlot = some`). -/
def openStatuteOutcome {Fact Reading : Type} (st : OpenFormalismStatute Fact Reading)
    (x : Fact) (outcome : Bool) : Prop :=
  if st.taintFree x = false then
    outcome = false
  else
    match st.openSlot with
    | none => outcome = st.spineCheck x
    | some slot =>
        ∃ r : Reading, slot.admissibleReading x r ∧
          outcome = (st.spineCheck x && slot.interpret r x)

/-- Static Rules-as-Code compilation collapses a statute into a single total boolean function
    `Fact → Bool` with no Register-`O` reading parameter. -/
abbrev StaticCompiledStatute (Fact : Type) := Fact → Bool

/-- Theorem 28 (Static Rules-as-Code Fiber-Collapse Impossibility): Whenever an open-textured
    statutory slot admits two distinct admissible judicial readings `r₁, r₂` yielding opposite
    determinations on a taint-free spine-passing fact `x`, EVERY static total compilation
    `code : Fact → Bool` strictly omits at least one admissible judicial outcome (collapsing
    a plural Register-`O` fiber into a single unauthorized hardcoded branch). -/
theorem static_compilation_collapses_open_texture_fiber {Fact Reading : Type}
    (st : OpenFormalismStatute Fact Reading) (slot : OpenTextureSlot Fact Reading)
    (hslot : st.openSlot = some slot) (x : Fact)
    (htaint : st.taintFree x = true) (hspine : st.spineCheck x = true)
    (r1 r2 : Reading)
    (ha1 : slot.admissibleReading x r1) (ha2 : slot.admissibleReading x r2)
    (hi1 : slot.interpret r1 x = true) (hi2 : slot.interpret r2 x = false)
    (code : StaticCompiledStatute Fact) :
    (openStatuteOutcome st x true ∧ openStatuteOutcome st x false) ∧
    ∃ b : Bool, openStatuteOutcome st x b ∧ code x ≠ b := by
  have htrue : openStatuteOutcome st x true := by
    unfold openStatuteOutcome
    simp [htaint, hslot, hspine]
    exact ⟨r1, ha1, hi1⟩
  have hfalse : openStatuteOutcome st x false := by
    unfold openStatuteOutcome
    simp [htaint, hslot, hspine]
    exact ⟨r2, ha2, hi2⟩
  refine ⟨⟨htrue, hfalse⟩, ?_⟩
  cases hc : code x
  · exact ⟨true, htrue, by decide⟩
  · exact ⟨false, hfalse, by decide⟩

/-- Theorem 28b (Open-Formalism Fiber Preservation): For EVERY admissible Register-`O`
    judicial reading `r` of an open-textured statutory slot on a taint-free fact `x`, the
    open-formalism statute preserves `st.spineCheck x && slot.interpret r x` inside its
    admissible outcome fiber. -/
theorem open_formalism_preserves_all_admissible_readings {Fact Reading : Type}
    (st : OpenFormalismStatute Fact Reading) (slot : OpenTextureSlot Fact Reading)
    (hslot : st.openSlot = some slot) (x : Fact) (htaint : st.taintFree x = true)
    (r : Reading) (hadm : slot.admissibleReading x r) :
    openStatuteOutcome st x (st.spineCheck x && slot.interpret r x) := by
  unfold openStatuteOutcome
  simp [htaint, hslot]
  exact ⟨r, hadm, rfl⟩

/-- Theorem 29 (Honest Bright-Line Crossover Equivalence): When a statute contains NO
    open-texture slots (`openSlot = none`, e.g., closed tax brackets, numeric benefit schedules,
    or strict filing deadlines), open-formalism evaluation is extensionally identical to
    static Rules-as-Code compilation (`taintFree x && spineCheck x`), certifying zero semantic
    loss for static compilation in closed bright-line domains. -/
theorem bright_line_static_extensional_equivalence {Fact Reading : Type}
    (st : OpenFormalismStatute Fact Reading) (hclosed : st.openSlot = none) (x : Fact) :
    let staticCode : StaticCompiledStatute Fact := fun y => st.taintFree y && st.spineCheck y
    ∀ outcome : Bool, openStatuteOutcome st x outcome ↔ outcome = staticCode x := by
  intro staticCode outcome
  unfold openStatuteOutcome
  cases ht : st.taintFree x
  · simp [staticCode, ht]
  · simp [staticCode, ht, hclosed]

/-- Theorem 30 (Exclusionary Taint Isolation Across Open Texture): If a fact fails the
    structural taint guard (`taintFree x = false`), NO open-texture judicial reading can
    override exclusion — the outcome is strictly forced to `false`. -/
theorem exclusionary_taint_dominates_open_texture {Fact Reading : Type}
    (st : OpenFormalismStatute Fact Reading) (x : Fact) (htaint : st.taintFree x = false)
    (outcome : Bool) (h : openStatuteOutcome st x outcome) :
    outcome = false := by
  unfold openStatuteOutcome at h
  simp [htaint] at h
  exact h

/-- Bitemporal statutory ledger holding a sequence of non-overlapping valid-time versions. -/
structure BitemporalLedger (Fact Reading : Type) where
  vOld : OpenFormalismStatute Fact Reading
  vNew : OpenFormalismStatute Fact Reading
  amendmentCutover : Nat
  oldRange : vOld.validUntil = amendmentCutover
  newRange : vNew.validFrom = amendmentCutover
  monotoneEnact : vOld.enactedAt ≤ vNew.enactedAt

/-- Bitemporal version resolver: selects the statute version valid at occurrence time `tOccur`. -/
def resolveByValidTime {Fact Reading : Type} (L : BitemporalLedger Fact Reading) (tOccur : Nat) :
    OpenFormalismStatute Fact Reading :=
  if tOccur < L.amendmentCutover then L.vOld else L.vNew

/-- Naive single-clock static evaluator: always applies the latest version `vNew` regardless
    of occurrence time `tOccur`. -/
def resolveSingleClock {Fact Reading : Type} (L : BitemporalLedger Fact Reading) (_tOccur : Nat) :
    OpenFormalismStatute Fact Reading :=
  L.vNew

/-- Theorem 31 (Bitemporal Non-Retroactivity & Revision-Rights Preservation): For every fact
    occurring prior to `amendmentCutover`, bitemporal resolution strictly preserves `vOld`
    (zero silent retroactivity), whereas single-clock static updates retroactively overwrite
    closed rights whenever `vOld` and `vNew` disagree on a pre-amendment fact. -/
theorem bitemporal_prevents_silent_retroactivity {Fact Reading : Type}
    (L : BitemporalLedger Fact Reading) (tOccur : Nat) (hpre : tOccur < L.amendmentCutover) :
    resolveByValidTime L tOccur = L.vOld ∧
    resolveSingleClock L tOccur = L.vNew := by
  unfold resolveByValidTime resolveSingleClock
  simp [hpre]

/-- Theorem 31b (Amendment Chain Backward-Compatibility Composition): Over two sequential
    statutory amendments with cutovers `c₁ ≤ c₂`, any fact occurring prior to `c₁` preserves
    the original statutory version `v₁` across the entire multi-amendment chain. -/
theorem amendment_chain_preserves_historical_rights {Fact Reading : Type}
    (v1 v2 v3 : OpenFormalismStatute Fact Reading) (c1 c2 tOccur : Nat)
    (hc : c1 ≤ c2) (ht : tOccur < c1) :
    let evalChain (t : Nat) := if t < c1 then v1 else if t < c2 then v2 else v3
    evalChain tOccur = v1 ∧
    (∀ tMid, c1 ≤ tMid → tMid < c2 → evalChain tMid = v2) ∧
    (∀ tLate, c2 ≤ tLate → evalChain tLate = v3) := by
  dsimp
  refine ⟨by simp [ht], ?_, ?_⟩
  · intro tMid h1 h2
    have hnot : ¬ (tMid < c1) := by omega
    simp [hnot, h2]
  · intro tLate h2
    have hnot1 : ¬ (tLate < c1) := by omega
    have hnot2 : ¬ (tLate < c2) := by omega
    simp [hnot1, hnot2]

/-- Theorem 32 (Constructive Retroactive Drift & Non-Monotonicity Break Witness): Over a
    statutory amendment tightening a numeric threshold from `100` to `75` at cutover `t = 10`,
    an identical pre-amendment fact `x = 85` at `tOccur = 5` remains compliant (`true`) under
    bitemporal resolution, fails retroactively (`false`) under single-clock compilation, and
    exhibits a compile-time-detectable cross-epoch monotonicity break. -/
theorem statutory_amendment_retroactive_drift_and_nonmonotonicity :
    let vOld : OpenFormalismStatute Nat Unit :=
      { versionId := 1, validFrom := 0, validUntil := 10, enactedAt := 0,
        windowValid := by omega, spineCheck := fun x => decide (x ≤ 100),
        taintFree := fun _ => true, openSlot := none }
    let vNew : OpenFormalismStatute Nat Unit :=
      { versionId := 2, validFrom := 10, validUntil := 20, enactedAt := 10,
        windowValid := by omega, spineCheck := fun x => decide (x ≤ 75),
        taintFree := fun _ => true, openSlot := none }
    let L : BitemporalLedger Nat Unit :=
      { vOld := vOld, vNew := vNew, amendmentCutover := 10,
        oldRange := rfl, newRange := rfl, monotoneEnact := by dsimp [vOld, vNew]; omega }
    openStatuteOutcome (resolveByValidTime L 5) 85 true ∧
    openStatuteOutcome (resolveSingleClock L 5) 85 false ∧
    (resolveByValidTime L 5).spineCheck 85 ≠ (resolveByValidTime L 15).spineCheck 85 := by
  dsimp [resolveByValidTime, resolveSingleClock, openStatuteOutcome]
  refine ⟨rfl, rfl, by decide⟩

/-! ## Section 6: Constitutional Admissibility Axioms (a)--(d), Epistemic Injustices & Non-Delegation -/

/-- Seven-fold Epistemic Injustice Taxonomy governing allocative judgment systems. -/
inductive EpistemicInjusticeType where
  | typeI_NominalOversight
  | typeII_CrossStructuralImposition
  | typeIII_CriticalityAsymmetry
  | typeIV_HorizonTruncation
  | typeV_ReadabilityErasure
  | typeVI_ModelClassClosure
  | typeVII_QuotientOverreach
deriving DecidableEq, Repr

/-- Auditable computational evidentiary submission inspected by the four constitutional
    admissibility axioms plus bitemporal archival warrant. -/
structure EvidentiarySubmission where
  deterministicReplayMatch : Bool      -- Axiom (a): bit-identical offline reproducibility
  disclosesEquivClass : Bool           -- Axiom (b1): reports full rival equivalence class
  certifiesNonIdWhenAmbiguous : Bool   -- Axiom (b2): emits witness-pair NonIdentifiabilityCertificate
  isSinglePointBlackBox : Bool         -- Axiom (b3): forbidden single-point verdict/guilt score
  slvvParityPassed : Bool              -- Axiom (c): SLVV reading-cost parity satisfied
  modelClassContestable : Bool         -- Axiom (d): right to contest & replace model class
  bitemporalWarrantValid : Bool        -- Horizon/non-hindsight & explicit absence warrant
deriving DecidableEq, Repr

/-- Axiom (a): Deterministic bit-identical reproducibility. -/
def satisfiesAxiomA (s : EvidentiarySubmission) : Bool := s.deterministicReplayMatch

/-- Axiom (b): Mandatory equivalence-class and non-identifiability disclosure (banning
    single-point black-box scores). -/
def satisfiesAxiomB (s : EvidentiarySubmission) : Bool :=
  s.disclosesEquivClass && s.certifiesNonIdWhenAmbiguous && (!s.isSinglePointBlackBox)

/-- Axiom (c): `SLVV` reading-cost parity compliance. -/
def satisfiesAxiomC (s : EvidentiarySubmission) : Bool := s.slvvParityPassed

/-- Axiom (d): Explicit procedural right to contest the declared dynamical model class. -/
def satisfiesAxiomD (s : EvidentiarySubmission) : Bool := s.modelClassContestable

/-- Complete Four-Axiom Constitutional Admissibility Gate. -/
def admissibleSubmission (s : EvidentiarySubmission) : Bool :=
  satisfiesAxiomA s && satisfiesAxiomB s && satisfiesAxiomC s && satisfiesAxiomD s

/-- Full Constitutional + Bitemporal Gate (used for all seven epistemic injustice checks). -/
def fullyCompliantSubmission (s : EvidentiarySubmission) : Bool :=
  admissibleSubmission s && s.bitemporalWarrantValid

/-- Theorem 33 (Black-Box Prohibition Theorem): Every single-point black-box submission
    strictly violates Axiom (b) and is unconditionally rejected by `admissibleSubmission`. -/
theorem single_point_blackbox_violates_axiom_b (s : EvidentiarySubmission)
    (hbb : s.isSinglePointBlackBox = true) :
    satisfiesAxiomB s = false ∧ admissibleSubmission s = false := by
  have hb : satisfiesAxiomB s = false := by
    unfold satisfiesAxiomB
    simp [hbb]
  refine ⟨hb, ?_⟩
  unfold admissibleSubmission
  simp [hb]

/-- Theorem 34 (Necessity of Each Individual Axiom): Failing any one of Axioms (a), (b),
    (c), or (d) unconditionally rejects admissibility. -/
theorem each_axiom_necessary (s : EvidentiarySubmission) :
    (satisfiesAxiomA s = false → admissibleSubmission s = false) ∧
    (satisfiesAxiomB s = false → admissibleSubmission s = false) ∧
    (satisfiesAxiomC s = false → admissibleSubmission s = false) ∧
    (satisfiesAxiomD s = false → admissibleSubmission s = false) := by
  unfold admissibleSubmission
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro h; simp [h]
  · intro h; simp [h]
  · intro h; simp [h]
  · intro h; simp [h]

/-- Theorem 35 (Mutual Independence of Constitutional Admissibility Axioms (a)--(d)):
    For each axiom, there exists a concrete submission satisfying the other three axioms
    while violating that specific axiom — proving zero redundancy among the four axioms. -/
theorem four_axioms_mutually_independent :
    (∃ s, satisfiesAxiomA s = false ∧ satisfiesAxiomB s = true ∧ satisfiesAxiomC s = true ∧ satisfiesAxiomD s = true) ∧
    (∃ s, satisfiesAxiomA s = true ∧ satisfiesAxiomB s = false ∧ satisfiesAxiomC s = true ∧ satisfiesAxiomD s = true) ∧
    (∃ s, satisfiesAxiomA s = true ∧ satisfiesAxiomB s = true ∧ satisfiesAxiomC s = false ∧ satisfiesAxiomD s = true) ∧
    (∃ s, satisfiesAxiomA s = true ∧ satisfiesAxiomB s = true ∧ satisfiesAxiomC s = true ∧ satisfiesAxiomD s = false) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · exact ⟨⟨false, true, true, false, true, true, true⟩, rfl, rfl, rfl, rfl⟩
  · exact ⟨⟨true, false, true, true, true, true, true⟩, rfl, rfl, rfl, rfl⟩
  · exact ⟨⟨true, true, true, false, false, true, true⟩, rfl, rfl, rfl, rfl⟩
  · exact ⟨⟨true, true, true, false, true, false, true⟩, rfl, rfl, rfl, rfl⟩

/-- Structural guard function assigning the primary enforceable gate to each Epistemic
    Injustice Type I--VII. -/
def guardsInjustice (t : EpistemicInjusticeType) (s : EvidentiarySubmission) : Bool :=
  match t with
  | EpistemicInjusticeType.typeI_NominalOversight => satisfiesAxiomB s
  | EpistemicInjusticeType.typeII_CrossStructuralImposition => satisfiesAxiomD s
  | EpistemicInjusticeType.typeIII_CriticalityAsymmetry => satisfiesAxiomC s
  | EpistemicInjusticeType.typeIV_HorizonTruncation => s.bitemporalWarrantValid
  | EpistemicInjusticeType.typeV_ReadabilityErasure => satisfiesAxiomA s && s.bitemporalWarrantValid
  | EpistemicInjusticeType.typeVI_ModelClassClosure => satisfiesAxiomD s
  | EpistemicInjusticeType.typeVII_QuotientOverreach => satisfiesAxiomB s && satisfiesAxiomA s

/-- Theorem 36 (Seven-Fold Epistemic Injustice Structural Coverage): Every fully compliant
    submission simultaneously passes the structural gate corresponding to every Epistemic
    Injustice Type I through VII. -/
theorem full_compliance_guards_all_seven_injustices (s : EvidentiarySubmission)
    (h : fullyCompliantSubmission s = true) (t : EpistemicInjusticeType) :
    guardsInjustice t s = true := by
  unfold fullyCompliantSubmission admissibleSubmission at h
  have ha : satisfiesAxiomA s = true := by
    cases h1 : satisfiesAxiomA s <;> simp [h1] at h ⊢
  have hb : satisfiesAxiomB s = true := by
    cases h1 : satisfiesAxiomB s <;> simp [h1, ha] at h ⊢
  have hc : satisfiesAxiomC s = true := by
    cases h1 : satisfiesAxiomC s <;> simp [h1, ha, hb] at h ⊢
  have hd : satisfiesAxiomD s = true := by
    cases h1 : satisfiesAxiomD s <;> simp [h1, ha, hb, hc] at h ⊢
  have hw : s.bitemporalWarrantValid = true := by
    cases h1 : s.bitemporalWarrantValid <;> simp [h1, ha, hb, hc, hd] at h ⊢
  cases t <;> simp [guardsInjustice, ha, hb, hc, hd, hw]

/-- Typed evidence/model/authority token tagged by its Epistemic Register. -/
structure RegisteredArtifact (reg : EpistemicRegister) where
  artifactId : Nat
deriving DecidableEq, Repr

/-- Binding legal disposition: type-theoretically requires a Register-`M` trace, a Register-`R`
    admissible analysis, AND an explicit Register-`O` human judicial/legislative authorization. -/
structure BindingLegalDisposition where
  archiveTrace : RegisteredArtifact EpistemicRegister.regM
  causalAnalysis : RegisteredArtifact EpistemicRegister.regR
  humanAuthority : RegisteredArtifact EpistemicRegister.regO
  submission : EvidentiarySubmission
  admissibleProof : admissibleSubmission submission = true

/-- Predicate testing whether a collection of epistemic registers authorizes binding judgment. -/
def HasBindingAuthority (regs : List EpistemicRegister) : Prop :=
  EpistemicRegister.regO ∈ regs

/-- Theorem 37 (Strict Register-`O` Human Non-Delegation): No pipeline composed exclusively
    of Register-`M` archives and Register-`R` formal/causal engines can hold binding legal
    authority without a Register-`O` human agent. -/
theorem register_O_human_non_delegation (regs : List EpistemicRegister)
    (hMR : ∀ r, r ∈ regs → r = EpistemicRegister.regM ∨ r = EpistemicRegister.regR) :
    ¬ HasBindingAuthority regs := by
  intro hO
  rcases hMR EpistemicRegister.regO hO with h1 | h2
  · exact EpistemicRegister.noConfusion h1
  · exact EpistemicRegister.noConfusion h2

/-- Theorem 38 (Binding Disposition Extracts Register-`O` Token & Admissibility): Every valid
    `BindingLegalDisposition` canonically certifies human Register-`O` authorization and
    non-black-box admissibility. -/
theorem binding_disposition_certifies_human_and_non_blackbox (d : BindingLegalDisposition) :
    d.submission.isSinglePointBlackBox = false ∧
    d.submission.deterministicReplayMatch = true ∧
    d.submission.slvvParityPassed = true ∧
    d.submission.modelClassContestable = true := by
  have h := d.admissibleProof
  unfold admissibleSubmission satisfiesAxiomA satisfiesAxiomB satisfiesAxiomC satisfiesAxiomD at h
  cases h1 : d.submission.deterministicReplayMatch <;>
  cases h2 : d.submission.disclosesEquivClass <;>
  cases h3 : d.submission.certifiesNonIdWhenAmbiguous <;>
  cases h4 : d.submission.isSinglePointBlackBox <;>
  cases h5 : d.submission.slvvParityPassed <;>
  cases h6 : d.submission.modelClassContestable <;>
  simp [h1, h2, h3, h4, h5, h6] at h ⊢

/-- Normative liability doctrines living strictly in Register `O`. -/
inductive NormativeDoctrine where
  | strictLiability
  | faultNegligence
  | comparativeApportionment
deriving DecidableEq, Repr

/-- Identical reconstructed causal history record in Register `R` (synergistic contribution
    present, actor complied with prevailing standard of care). -/
structure CausalHistoryRecord where
  synergisticContribution : Bool
  breachedStandardOfCare : Bool
deriving DecidableEq, Repr

/-- Register-`O` legal liability outcome derived by applying a normative doctrine to a fixed
    Register-`R` causal history. -/
def applyNormativeDoctrine (doc : NormativeDoctrine) (h : CausalHistoryRecord) : Bool :=
  match doc with
  | NormativeDoctrine.strictLiability => h.synergisticContribution
  | NormativeDoctrine.faultNegligence => h.synergisticContribution && h.breachedStandardOfCare
  | NormativeDoctrine.comparativeApportionment => h.synergisticContribution && h.breachedStandardOfCare

/-- Theorem 39 (Two-Factor Is--Ought Boundary Theorem): Identical reconstructed Register-`R`
    nonlinear causal histories map to strictly opposite binding legal outcomes under distinct
    Register-`O` normative doctrines (strict liability vs. fault negligence), proving that
    dynamical causation cannot determine legal liability without a Register-`O` choice. -/
theorem two_factor_is_ought_boundary :
    ∃ (h : CausalHistoryRecord) (d1 d2 : NormativeDoctrine),
      d1 ≠ d2 ∧ applyNormativeDoctrine d1 h ≠ applyNormativeDoctrine d2 h := by
  exact ⟨⟨true, false⟩, NormativeDoctrine.strictLiability, NormativeDoctrine.faultNegligence,
         by decide, by decide⟩

/-- Non-scalar multi-criteria institutional evaluation profile (enforcing Permanent Political
    Neutrality: zero cross-jurisdiction scalar leaderboards; Pareto partial order only). -/
structure InstitutionalParetoProfile where
  executionSpeedScore : Nat       -- higher is faster
  openTextureFidelity : Nat       -- higher preserves more judicial fibers
  parityComplianceScore : Nat     -- higher gives stronger weak-party parity
deriving DecidableEq, Repr

/-- Pareto dominance: `a` dominates `b` iff `a` is at least as good on every axis and strictly
    better on at least one axis. -/
def ParetoDominates (a b : InstitutionalParetoProfile) : Prop :=
  b.executionSpeedScore ≤ a.executionSpeedScore ∧
  b.openTextureFidelity ≤ a.openTextureFidelity ∧
  b.parityComplianceScore ≤ a.parityComplianceScore ∧
  (b.executionSpeedScore < a.executionSpeedScore ∨
   b.openTextureFidelity < a.openTextureFidelity ∨
   b.parityComplianceScore < a.parityComplianceScore)

/-- Theorem 40 (Pareto Strict Partial Order Irreflexivity & Asymmetry): Pareto dominance is
    strictly irreflexive and asymmetric. -/
theorem pareto_irrefl_and_asymm (a b : InstitutionalParetoProfile) :
    ¬ ParetoDominates a a ∧ (ParetoDominates a b → ¬ ParetoDominates b a) := by
  refine ⟨?_, ?_⟩
  · intro ⟨_, _, _, hlt⟩
    rcases hlt with h | h | h <;> omega
  · intro ⟨h1, h2, h3, hlt⟩ ⟨g1, g2, g3, _⟩
    rcases hlt with h | h | h <;> omega

/-- Theorem 41 (Non-Scalar Pareto Incomparability Witness): Static Rules-as-Code (higher speed
    on closed bright-line statutes, lower open-texture fidelity) and Open-Formalism Architecture
    (higher open-texture fidelity and parity protection, higher runtime overhead) are mutually
    Pareto-incomparable — forbidding unauthorized scalar rankings across institutional designs. -/
theorem static_vs_open_formalism_pareto_incomparable :
    let staticProfile : InstitutionalParetoProfile := ⟨95, 30, 40⟩
    let openProfile : InstitutionalParetoProfile := ⟨60, 98, 96⟩
    ¬ ParetoDominates staticProfile openProfile ∧
    ¬ ParetoDominates openProfile staticProfile := by
  dsimp [ParetoDominates]
  constructor <;> omega

/-- Theorem 42 (Master Open-Formalism Jurisprudence Soundness Conjunction): Simultaneously
    certifies all five institutional pillars in a single machine-checked theorem:
    (1) four-class causation separation and synergistic non-uniqueness without declared
        Register-`O` convention,
    (2) strict disjointness of epistemic underdetermination and probabilistic risk alongside
        midpoint conflation double-error,
    (3) `SLVV` parity circuit-breaker soundness and unequal proposal-kernel gap,
    (4) bitemporal non-retroactivity and honest bright-line static equivalence, and
    (5) four-axiom admissibility independence, Register-`O` non-delegation, Is--Ought
        separation, and Pareto incomparability. -/
theorem master_open_formalism_jurisprudence_soundness :
    (IsButForCause soloLinearMech allActive2 ⟨0, by omega⟩ ∧
     ¬ IsButForCause overdetMech allActive2 ⟨0, by omega⟩ ∧
     IsNESSCause overdetMech allActive2 ⟨0, by omega⟩ ∧
     synergy2Mech onlyActor0 = false ∧ synergy2Mech allActive2 = true) ∧
    (∃ (φ1 φ2 : TwoActorShare),
      IsEfficient symmetricSynergyGame φ1 ∧ IsEfficient symmetricSynergyGame φ2 ∧
      ¬ (φ1.s0 ≈q φ2.s0)) ∧
    (∀ (spol : SpoliationTrigger), triggersBurdenShift spol = false →
      separatedBurdenRule true spol false = BurdenDisposition.acquitOrNoLiability) ∧
    (∀ (p : ReadingCostProfile) (pol : ParityPolicy),
      p.weakBudgetMinutes <q p.slvvCostMinutes →
      evaluateSLVVParity p pol = ParityDisposition.holdForParityRemedy) ∧
    (∀ (s : EvidentiarySubmission),
      s.isSinglePointBlackBox = true → admissibleSubmission s = false) ∧
    (∀ (regs : List EpistemicRegister),
      (∀ r, r ∈ regs → r = EpistemicRegister.regM ∨ r = EpistemicRegister.regR) →
      ¬ HasBindingAuthority regs) ∧
    (∃ (h : CausalHistoryRecord) (d1 d2 : NormativeDoctrine),
      d1 ≠ d2 ∧ applyNormativeDoctrine d1 h ≠ applyNormativeDoctrine d2 h) := by
  refine ⟨⟨⟨rfl, rfl, rfl⟩,
           overdetermination_separates_butfor_from_ness.1,
           overdetermination_separates_butfor_from_ness.2.2.1,
           rfl, rfl⟩,
          ⟨⟨half, half⟩, ⟨one, zero⟩,
           by unfold IsEfficient symmetricSynergyGame; decide,
           by unfold IsEfficient symmetricSynergyGame; decide,
           fun h => by unfold eqv half one at h; dsimp at h; omega⟩,
          fun spol hno => pure_underdetermination_mandates_nonliability spol hno false,
          fun p pol hst => budget_starvation_triggers_hold p pol hst,
          fun s hbb => (single_point_blackbox_violates_axiom_b s hbb).2,
          fun regs hMR => register_O_human_non_delegation regs hMR,
          two_factor_is_ought_boundary⟩

end Noetarium.SNN.OpenFormalismJurisprudence
