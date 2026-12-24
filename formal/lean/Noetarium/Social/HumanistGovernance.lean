import Mathlib.Data.Finset.Card
import Mathlib.Data.Fintype.Card
import Mathlib.Data.Rat.Defs
import Mathlib.Data.Set.Basic
import Mathlib.Tactic

/-!
# Noetarium.Social.HumanistGovernance

Faithful (`F2`) formalization of Humanist Evolutionary Algorithms across the
Language-World Membrane: Standing Under Self-Amendment and Living Values in
Register `O` (Wave 4 Paper P13; ADR 0238; aligned with `foundations/thesmos`
and `Noetarium.Social.SocialFact`):

1. **Dushnik--Miller Order Dimension Obstruction (`Prop 28`):**
   Formalizes arbitrary partial orders, faithful rational scalar embeddings
   (`x ≤ y ↔ f x ≤ f y`), and Dushnik--Miller linear-extension realizers.
   Proves that any poset with two incomparable elements admits no faithful
   scalar representation (`incomparable_no_faithful_scalar`), that any
   faithful scalar embedding forces totality and injectivity
   (`faithful_scalar_total_and_injective`), that any non-total poset requires
   at least two linear extensions (`incomparable_realizer_card_ge_two`), that
   the `2 × 2` plural standing lattice has exact order dimension `2`
   (`plural_standing_order_dim_ge_two`), and that the standard 3-crown
   `S_3^0` has exact order dimension `3` (`crown_S3_order_dim_ge_three`).

2. **Veto-Only vs. Petition/Initiation Agenda Obstruction (Bachrach--Baratz
   1962 / McKelvey 1976):**
   Formalizes menu-based evolutionary governance where an agenda setter
   proposes from `M ⊆ Ω` and a veto-only overseer accepts or reverts to
   status quo `q₀`. Proves that no single-round (`veto_only_cannot_reach_off_menu`)
   or multi-round (`iterated_veto_cannot_reach_off_menu`) veto-only strategy
   can ever reach an off-menu option `ω* ∉ M ∪ {q₀}`, whereas a protected
   petition/initiation channel (`thesmos` `routes.petition`) reaches every
   `ω* ∈ Ω` (`petition_reaches_off_menu`, `strict_agenda_separation`).

3. **Three-History Standing Conflict (List--Pettit 2002 Discursive Dilemma):**
   Formalizes three consistent standing ballots over `(P, Q, P ∧ Q)` and
   proves that componentwise majority produces `(true, true, false)`, which
   is strictly inconsistent (`three_history_ballots_consistent`,
   `discursive_dilemma_majority_inconsistent`), whereas constitutional
   premise-precedence aggregation restores universal consistency while
   diverging from direct conclusion tallying
   (`constitutional_premise_precedence_consistent`,
   `majority_vs_premise_divergence`).

4. **Non-Writable Register-`O` Standing Firewall, Commit + Redact Archive
   Audit, and Administrative Self-Amendment Min-Cut Protection:**
   Proves that unguarded self-amendment can erase human standing
   (`unguarded_self_amendment_erases_standing`), that enforcing a
   non-writable Register-`O` firewall (`ImmutableStanding`) preserves
   standing across arbitrary finite amendment chains
   (`nonwritable_standing_preserved_iterated`), that uncommitted archive
   filtering hides silent pruning while injective commitment strictly
   detects it (`uncommitted_pruning_undetectable`,
   `commit_detects_archive_pruning`), and proves weak Menger vertex-cut and
   edge-cut lower bounds over arbitrary directed institutional approval
   graphs (`amendment_bypass_requires_mincut`,
   `edge_bypass_requires_edge_mincut`, `multichamber_vs_single_gate_mincut`).
-/

universe u v

namespace Noetarium.Social.HumanistGovernance

/-! ## 1. Dushnik--Miller Order Dimension Obstruction (`Prop 28`) -/

section OrderDimension

/-- A faithful scalar representation embeds a partial order `(P, ≤)` into the
    rationals `ℚ` while preserving and reflecting comparability. -/
def FaithfulScalarEmbedding {P : Type u} [PartialOrder P] (f : P → ℚ) : Prop :=
  ∀ x y : P, x ≤ y ↔ f x ≤ f y

/-- Two elements of a partial order are incomparable when neither precedes the other. -/
def Incomparable {P : Type u} [PartialOrder P] (x y : P) : Prop :=
  ¬ (x ≤ y) ∧ ¬ (y ≤ x)

/-- **Theorem 1 (`Prop 28`, Scalar Obstruction):** any partial order containing
    two incomparable elements admits no faithful rational scalar embedding. -/
theorem incomparable_no_faithful_scalar {P : Type u} [PartialOrder P]
    {x y : P} (hInc : Incomparable x y) :
    ¬ ∃ f : P → ℚ, FaithfulScalarEmbedding f := by
  rintro ⟨f, hf⟩
  rcases le_total (f x) (f y) with hxy | hyx
  · exact hInc.1 ((hf x y).mpr hxy)
  · exact hInc.2 ((hf y x).mpr hyx)

/-- **Theorem 2 (Faithful Scalar Forces Totality and Injectivity):** every
    partial order admitting a faithful scalar embedding is totally ordered, and
    the embedding is injective. -/
theorem faithful_scalar_total_and_injective {P : Type u} [PartialOrder P]
    {f : P → ℚ} (hf : FaithfulScalarEmbedding f) :
    (∀ x y : P, x ≤ y ∨ y ≤ x) ∧ Function.Injective f := by
  constructor
  · intro x y
    rcases le_total (f x) (f y) with hxy | hyx
    · exact Or.inl ((hf x y).mpr hxy)
    · exact Or.inr ((hf y x).mpr hyx)
  · intro x y hEq
    have h1 : x ≤ y := (hf x y).mpr (le_of_eq hEq)
    have h2 : y ≤ x := (hf y x).mpr (le_of_eq hEq.symm)
    exact le_antisymm h1 h2

/-- A linear extension of a partial order `(P, ≤)` is a total order relation
    extending `≤`. -/
structure LinearExtension (P : Type u) [PartialOrder P] where
  rel : P → P → Prop
  refl : ∀ x : P, rel x x
  trans : ∀ x y z : P, rel x y → rel y z → rel x z
  antisymm : ∀ x y : P, rel x y → rel y x → x = y
  total : ∀ x y : P, rel x y ∨ rel y x
  extends_le : ∀ x y : P, x ≤ y → rel x y

/-- A Dushnik--Miller realizer of size `k` is a family of `k` linear extensions
    whose intersection coincides exactly with `≤`. -/
def IsRealizer {P : Type u} [PartialOrder P] {k : ℕ}
    (R : Fin k → LinearExtension P) : Prop :=
  ∀ x y : P, x ≤ y ↔ ∀ i : Fin k, (R i).rel x y

/-- **Theorem 3 (General Order-Dimension Lower Bound):** any partial order with
    two incomparable elements requires at least `2` linear extensions in every
    Dushnik--Miller realizer. -/
theorem incomparable_realizer_card_ge_two {P : Type u} [PartialOrder P]
    {x y : P} (hInc : Incomparable x y)
    {k : ℕ} (R : Fin k → LinearExtension P) (hR : IsRealizer R) :
    2 ≤ k := by
  by_contra hLt
  have hk : k = 0 ∨ k = 1 := by omega
  rcases hk with rfl | rfl
  · exact hInc.1 ((hR x y).mpr (fun i => Fin.elim0 i))
  · rcases (R ⟨0, by omega⟩).total x y with hxy | hyx
    · apply hInc.1
      apply (hR x y).mpr
      intro i
      have hi : i = ⟨0, by omega⟩ := Subsingleton.elim i _
      rw [hi]
      exact hxy
    · apply hInc.2
      apply (hR y x).mpr
      intro i
      have hi : i = ⟨0, by omega⟩ := Subsingleton.elim i _
      rw [hi]
      exact hyx

/-- Rank function for the first lexicographic linear extension of `Bool × Bool`. -/
private def lexRank2 : Bool × Bool → ℕ
  | (false, false) => 0
  | (false, true) => 1
  | (true, false) => 2
  | (true, true) => 3

/-- Rank function for the reversed-coordinate lexicographic linear extension of `Bool × Bool`. -/
private def revLexRank2 : Bool × Bool → ℕ
  | (false, false) => 0
  | (true, false) => 1
  | (false, true) => 2
  | (true, true) => 3

private lemma lexRank2_inj : Function.Injective lexRank2 := by
  intro x y h
  rcases x with ⟨a₁, b₁⟩
  rcases y with ⟨a₂, b₂⟩
  cases a₁ <;> cases b₁ <;> cases a₂ <;> cases b₂ <;> simp [lexRank2] at h ⊢

private lemma revLexRank2_inj : Function.Injective revLexRank2 := by
  intro x y h
  rcases x with ⟨a₁, b₁⟩
  rcases y with ⟨a₂, b₂⟩
  cases a₁ <;> cases b₁ <;> cases a₂ <;> cases b₂ <;> simp [revLexRank2] at h ⊢

private def lexExt2 : LinearExtension (Bool × Bool) where
  rel x y := lexRank2 x ≤ lexRank2 y
  refl x := le_refl _
  trans _ _ _ h1 h2 := le_trans h1 h2
  antisymm x y h1 h2 := lexRank2_inj (le_antisymm h1 h2)
  total x y := le_total _ _
  extends_le x y h := by
    rcases x with ⟨a₁, b₁⟩
    rcases y with ⟨a₂, b₂⟩
    revert h
    cases a₁ <;> cases b₁ <;> cases a₂ <;> cases b₂ <;> decide

private def revLexExt2 : LinearExtension (Bool × Bool) where
  rel x y := revLexRank2 x ≤ revLexRank2 y
  refl x := le_refl _
  trans _ _ _ h1 h2 := le_trans h1 h2
  antisymm x y h1 h2 := revLexRank2_inj (le_antisymm h1 h2)
  total x y := le_total _ _
  extends_le x y h := by
    rcases x with ⟨a₁, b₁⟩
    rcases y with ⟨a₂, b₂⟩
    revert h
    cases a₁ <;> cases b₁ <;> cases a₂ <;> cases b₂ <;> decide

/-- **Theorem 4 (Plural Standing `2 × 2` Lattice Exact Order Dimension `= 2`):**
    the two-stakeholder standing lattice `Bool × Bool` requires `dim ≥ 2`
    linear extensions in every realizer and admits an explicit realizer of
    size `2`. -/
theorem plural_standing_order_dim_ge_two :
    (∀ (k : ℕ) (R : Fin k → LinearExtension (Bool × Bool)), IsRealizer R → 2 ≤ k) ∧
    (∃ R : Fin 2 → LinearExtension (Bool × Bool), IsRealizer R) := by
  constructor
  · intro k R hR
    have hInc : Incomparable (true, false) (false, true) := by
      constructor <;> decide
    exact incomparable_realizer_card_ge_two hInc R hR
  · refine ⟨fun i => if i.val = 0 then lexExt2 else revLexExt2, ?_⟩
    intro x y
    constructor
    · intro h i
      by_cases hi : i.val = 0
      · simp only [hi, ↓reduceIte]
        exact lexExt2.extends_le x y h
      · simp only [hi, ↓reduceIte]
        exact revLexExt2.extends_le x y h
    · intro hAll
      have h0 : lexRank2 x ≤ lexRank2 y := by
        simpa [lexExt2] using hAll ⟨0, by omega⟩
      have h1 : revLexRank2 x ≤ revLexRank2 y := by
        simpa [revLexExt2] using hAll ⟨1, by omega⟩
      rcases x with ⟨a₁, b₁⟩
      rcases y with ⟨a₂, b₂⟩
      revert h0 h1
      cases a₁ <;> cases b₁ <;> cases a₂ <;> cases b₂ <;> decide

/-- Standard 3-crown poset `S_3^0` representing a three-stakeholder standing
    conflict where minimal element `a i` lies strictly below `b j` iff `i ≠ j`. -/
inductive Crown3 : Type where
  | a : Fin 3 → Crown3
  | b : Fin 3 → Crown3
  deriving DecidableEq, Repr

/-- Partial order on `Crown3` (`S_3^0`): reflexive pairs plus `a i < b j` for `i ≠ j`. -/
def Crown3.le (x y : Crown3) : Prop :=
  x = y ∨ ∃ i j : Fin 3, x = Crown3.a i ∧ y = Crown3.b j ∧ i ≠ j

instance : PartialOrder Crown3 where
  le := Crown3.le
  le_refl x := Or.inl rfl
  le_trans x y z hxy hyz := by
    rcases hxy with rfl | ⟨i, j, rfl, rfl, hij⟩
    · exact hyz
    · rcases hyz with rfl | ⟨i', j', hContra, _, _⟩
      · exact Or.inr ⟨i, j, rfl, rfl, hij⟩
      · exact nomatch hContra
  le_antisymm x y hxy hyx := by
    rcases hxy with rfl | ⟨i, j, rfl, rfl, _⟩
    · rfl
    · rcases hyx with hEq | ⟨i', j', hContra, _, _⟩
      · exact hEq.symm
      · exact nomatch hContra

/-- Explicit injective rank assignment for linear extension `m : Fin 3` of `Crown3`:
    `a (m+1) < a (m+2) < b m < a m < b (m+1) < b (m+2)`. -/
private def crown3Rank (m : Fin 3) : Crown3 → ℕ
  | Crown3.a i =>
      if i = m then 3
      else if i.val = (m.val + 1) % 3 then 0
      else 1
  | Crown3.b j =>
      if j = m then 2
      else if j.val = (m.val + 1) % 3 then 4
      else 5

private lemma crown3Rank_inj (m : Fin 3) : Function.Injective (crown3Rank m) := by
  intro x y h
  fin_cases m <;> rcases x with i | i <;> rcases y with j | j <;>
    fin_cases i <;> fin_cases j <;> simp [crown3Rank] at h ⊢

private def crown3Ext (m : Fin 3) : LinearExtension Crown3 where
  rel x y := crown3Rank m x ≤ crown3Rank m y
  refl x := le_refl _
  trans _ _ _ h1 h2 := le_trans h1 h2
  antisymm x y h1 h2 := crown3Rank_inj m (le_antisymm h1 h2)
  total x y := le_total _ _
  extends_le x y h := by
    rcases h with rfl | ⟨i, j, rfl, rfl, hij⟩
    · exact le_refl _
    · fin_cases m <;> fin_cases i <;> fin_cases j <;> simp [crown3Rank] at hij ⊢

/-- **Theorem 5 (Standard 3-Crown `S_3^0` Exact Order Dimension `= 3`):**
    every Dushnik--Miller realizer of the 3-stakeholder crown `Crown3` requires
    at least `3` linear extensions, and an explicit 3-extension realizer exists. -/
theorem crown_S3_order_dim_ge_three :
    (∀ (k : ℕ) (R : Fin k → LinearExtension Crown3), IsRealizer R → 3 ≤ k) ∧
    (∃ R : Fin 3 → LinearExtension Crown3, IsRealizer R) := by
  constructor
  · intro k R hR
    by_contra hLt
    have hPick : ∀ i : Fin 3, ∃ m : Fin k, (R m).rel (Crown3.b i) (Crown3.a i) := by
      intro i
      have hNotLe : ¬ (Crown3.a i ≤ Crown3.b i) := by
        rintro (hEq | ⟨i', j', h1, h2, hij⟩)
        · exact nomatch hEq
        · cases h1
          cases h2
          exact hij rfl
      have hNotAll : ¬ ∀ m : Fin k, (R m).rel (Crown3.a i) (Crown3.b i) := by
        intro hAll
        exact hNotLe ((hR _ _).mpr hAll)
      push Not at hNotAll
      rcases hNotAll with ⟨m, hm⟩
      rcases (R m).total (Crown3.a i) (Crown3.b i) with hab | hba
      · exact absurd hab hm
      · exact ⟨m, hba⟩
    rcases hPick (0 : Fin 3) with ⟨m0, hm0⟩
    rcases hPick (1 : Fin 3) with ⟨m1, hm1⟩
    rcases hPick (2 : Fin 3) with ⟨m2, hm2⟩
    have hCollide :
        ∃ (i j : Fin 3) (m : Fin k), i ≠ j ∧
          (R m).rel (Crown3.b i) (Crown3.a i) ∧
          (R m).rel (Crown3.b j) (Crown3.a j) := by
      by_cases h01 : m0 = m1
      · subst h01
        exact ⟨(0 : Fin 3), (1 : Fin 3), m0, by decide, hm0, hm1⟩
      · by_cases h02 : m0 = m2
        · subst h02
          exact ⟨(0 : Fin 3), (2 : Fin 3), m0, by decide, hm0, hm2⟩
        · by_cases h12 : m1 = m2
          · subst h12
            exact ⟨(1 : Fin 3), (2 : Fin 3), m1, by decide, hm1, hm2⟩
          · have h0 : m0.val < k := m0.isLt
            have h1 : m1.val < k := m1.isLt
            have h2 : m2.val < k := m2.isLt
            have hn01 : m0.val ≠ m1.val := fun h => h01 (Fin.ext h)
            have hn02 : m0.val ≠ m2.val := fun h => h02 (Fin.ext h)
            have hn12 : m1.val ≠ m2.val := fun h => h12 (Fin.ext h)
            omega
    rcases hCollide with ⟨i, j, m, hij, hbi, hbj⟩
    have hai_bj : (R m).rel (Crown3.a i) (Crown3.b j) :=
      (R m).extends_le _ _ (Or.inr ⟨i, j, rfl, rfl, hij⟩)
    have haj_bi : (R m).rel (Crown3.a j) (Crown3.b i) :=
      (R m).extends_le _ _ (Or.inr ⟨j, i, rfl, rfl, hij.symm⟩)
    have hbi_bj : (R m).rel (Crown3.b i) (Crown3.b j) :=
      (R m).trans _ _ _ hbi hai_bj
    have hbj_bi : (R m).rel (Crown3.b j) (Crown3.b i) :=
      (R m).trans _ _ _ hbj haj_bi
    have hEqB : Crown3.b i = Crown3.b j := (R m).antisymm _ _ hbi_bj hbj_bi
    cases hEqB
    exact hij rfl
  · refine ⟨crown3Ext, ?_⟩
    intro x y
    constructor
    · intro h m
      exact (crown3Ext m).extends_le x y h
    · intro hAll
      have h0 : crown3Rank ⟨0, by omega⟩ x ≤ crown3Rank ⟨0, by omega⟩ y := hAll ⟨0, by omega⟩
      have h1 : crown3Rank ⟨1, by omega⟩ x ≤ crown3Rank ⟨1, by omega⟩ y := hAll ⟨1, by omega⟩
      have h2 : crown3Rank ⟨2, by omega⟩ x ≤ crown3Rank ⟨2, by omega⟩ y := hAll ⟨2, by omega⟩
      rcases x with i | i <;> rcases y with j | j <;> fin_cases i <;> fin_cases j <;>
        simp [crown3Rank] at h0 h1 h2
      all_goals
        first
        | exact Or.inl rfl
        | exact Or.inr ⟨_, _, rfl, rfl, by decide⟩

end OrderDimension

/-! ## 2. Veto-Only vs. Petition/Initiation Agenda Obstruction -/

section AgendaObstruction

/-- Single-step veto governance outcome: if the overseer accepts (`true`), the
    proposed option is enacted; if the overseer vetoes (`false`), the system
    reverts to status quo `q₀`. -/
def vetoOutcome {Ω : Type u} (q₀ : Ω) (strat : Ω → Bool) (proposal : Ω) : Ω :=
  if strat proposal then proposal else q₀

/-- An option `ω` is reachable under veto-only governance from menu `M` and
    status quo `q₀` if some proposal `m ∈ M` and veto strategy produce `ω`. -/
def ReachableUnderVeto {Ω : Type u} (M : Set Ω) (q₀ ω : Ω) : Prop :=
  ∃ (m : Ω) (strat : Ω → Bool), m ∈ M ∧ vetoOutcome q₀ strat m = ω

/-- **Theorem 6 (Bachrach--Baratz / McKelvey Single-Round Veto Obstruction):**
    no veto-only strategy can ever reach an off-menu option `ω* ∉ M ∪ {q₀}`. -/
theorem veto_only_cannot_reach_off_menu {Ω : Type u}
    (M : Set Ω) (q₀ ω_star : Ω)
    (hNotMem : ω_star ∉ M) (hNeQ : ω_star ≠ q₀) :
    ¬ ReachableUnderVeto M q₀ ω_star := by
  rintro ⟨m, strat, hm, hOut⟩
  unfold vetoOutcome at hOut
  cases hDec : strat m with
  | true =>
    simp only [hDec, ↓reduceIte] at hOut
    rw [← hOut] at hNotMem
    exact hNotMem hm
  | false =>
    simp only [hDec, Bool.false_eq_true, ↓reduceIte] at hOut
    exact hNeQ hOut.symm

/-- Iterated multi-round veto execution over a sequence of `(proposal, vetoStrategy)`
    steps, updating the status quo whenever a proposal is accepted. -/
def iteratedVeto {Ω : Type u} (q₀ : Ω) (steps : List (Ω × (Ω → Bool))) : Ω :=
  steps.foldl (fun q step => vetoOutcome q step.2 step.1) q₀

/-- **Theorem 7 (Multi-Round Veto Obstruction):** across any finite horizon of
    proposals restricted to menu `M`, veto-only governance can never reach an
    off-menu target `ω* ∉ M ∪ {q₀}`. -/
theorem iterated_veto_cannot_reach_off_menu {Ω : Type u}
    (M : Set Ω) (q₀ ω_star : Ω)
    (steps : List (Ω × (Ω → Bool)))
    (hMenu : ∀ s ∈ steps, s.1 ∈ M)
    (hNotMem : ω_star ∉ M) (hNeQ : ω_star ≠ q₀) :
    iteratedVeto q₀ steps ≠ ω_star := by
  induction steps generalizing q₀ with
  | nil =>
    simpa [iteratedVeto] using hNeQ.symm
  | cons hd tl ih =>
    have hHdMem : hd.1 ∈ M := hMenu hd List.mem_cons_self
    have hTlMem : ∀ s ∈ tl, s.1 ∈ M := fun s hs => hMenu s (List.mem_cons_of_mem hd hs)
    have hNextNe : ω_star ≠ vetoOutcome q₀ hd.2 hd.1 := by
      unfold vetoOutcome
      cases hd.2 hd.1 with
      | true =>
        simp only [↓reduceIte]
        intro hEq
        rw [hEq] at hNotMem
        exact hNotMem hHdMem
      | false =>
        simp only [Bool.false_eq_true, ↓reduceIte]
        exact hNeQ
    simpa [iteratedVeto] using ih (vetoOutcome q₀ hd.2 hd.1) hTlMem hNextNe

/-- Protected human petition/initiation channel (`thesmos` `routes.petition`):
    inserts an initiated option into the deliberative menu. -/
def initiate {Ω : Type u} (M : Set Ω) (p : Ω) : Set Ω :=
  insert p M

/-- Reachability when stakeholders hold a protected petition/initiation route
    capable of placing a candidate option onto the menu prior to selection. -/
def ReachableWithPetition {Ω : Type u} (M : Set Ω) (q₀ ω : Ω) : Prop :=
  ∃ p : Ω, ReachableUnderVeto (initiate M p) q₀ ω

/-- **Theorem 8 (Petition/Initiation Universal Reachability):** adding a
    protected petition/initiation channel makes every option `ω* ∈ Ω`
    reachable regardless of whether it appeared on the initial menu `M`. -/
theorem petition_reaches_off_menu {Ω : Type u}
    (M : Set Ω) (q₀ ω_star : Ω) :
    ReachableWithPetition M q₀ ω_star := by
  refine ⟨ω_star, ω_star, (fun _ => true), Set.mem_insert ω_star M, ?_⟩
  simp [vetoOutcome]

/-- **Theorem 9 (Strict Agenda Reachability Separation):** whenever an option
    `ω*` lies outside `M ∪ {q₀}`, petition/initiation strictly separates from
    veto-only governance. -/
theorem strict_agenda_separation {Ω : Type u}
    (M : Set Ω) (q₀ ω_star : Ω)
    (hNotMem : ω_star ∉ M) (hNeQ : ω_star ≠ q₀) :
    ReachableWithPetition M q₀ ω_star ∧ ¬ ReachableUnderVeto M q₀ ω_star :=
  ⟨petition_reaches_off_menu M q₀ ω_star,
   veto_only_cannot_reach_off_menu M q₀ ω_star hNotMem hNeQ⟩

end AgendaObstruction

/-! ## 3. Three-History Standing Conflict (List--Pettit Discursive Dilemma) -/

section DiscursiveDilemma

/-- Individual standing judgment over two normative premises `(p, q)` and their
    conjunction `pq = p ∧ q`. -/
structure JudgmentBallot where
  p : Bool
  q : Bool
  pq : Bool
  deriving DecidableEq, Repr

/-- Logical consistency of an individual or collective judgment ballot. -/
def JudgmentBallot.Consistent (b : JudgmentBallot) : Prop :=
  b.pq = (b.p && b.q)

/-- Boolean 3-voter majority function. -/
def maj3 (a b c : Bool) : Bool :=
  (a && b) || (b && c) || (a && c)

/-- Helper confirming `maj3` equals `true` iff at least two of the three voters vote `true`. -/
lemma maj3_eq_true_iff (a b c : Bool) :
    maj3 a b c = true ↔
      2 ≤ (if a then 1 else 0) + (if b then 1 else 0) + (if c then 1 else 0) := by
  cases a <;> cases b <;> cases c <;> decide

/-- Componentwise proposition-by-proposition majority aggregation across three histories. -/
def componentwiseMajority (b₁ b₂ b₃ : JudgmentBallot) : JudgmentBallot :=
  ⟨maj3 b₁.p b₂.p b₃.p, maj3 b₁.q b₂.q b₃.q, maj3 b₁.pq b₂.pq b₃.pq⟩

/-- Constitutional premise-based precedence aggregation: majorities settle the
    premises `(p, q)`, and the collective conclusion follows by logical closure. -/
def premisePrecedence (b₁ b₂ b₃ : JudgmentBallot) : JudgmentBallot :=
  let mp := maj3 b₁.p b₂.p b₃.p
  let mq := maj3 b₁.q b₂.q b₃.q
  ⟨mp, mq, mp && mq⟩

/-- Standing ballot of History 1: `(true, true, true)`. -/
def history1 : JudgmentBallot := ⟨true, true, true⟩

/-- Standing ballot of History 2: `(true, false, false)`. -/
def history2 : JudgmentBallot := ⟨true, false, false⟩

/-- Standing ballot of History 3: `(false, true, false)`. -/
def history3 : JudgmentBallot := ⟨false, true, false⟩

/-- **Theorem 10 (Individual Consistency of the Three Histories):** each of the
    three standing histories holds an internally consistent judgment set. -/
theorem three_history_ballots_consistent :
    history1.Consistent ∧ history2.Consistent ∧ history3.Consistent := by
  unfold JudgmentBallot.Consistent history1 history2 history3
  decide

/-- **Theorem 11 (List--Pettit 2002 Discursive Dilemma):** componentwise
    majority over the three consistent standing histories yields
    `(true, true, false)`, which is strictly inconsistent. -/
theorem discursive_dilemma_majority_inconsistent :
    componentwiseMajority history1 history2 history3 = ⟨true, true, false⟩ ∧
    ¬ (componentwiseMajority history1 history2 history3).Consistent := by
  unfold componentwiseMajority JudgmentBallot.Consistent maj3 history1 history2 history3
  decide

/-- **Theorem 12 (Constitutional Premise-Precedence Consistency):** for EVERY
    triple of standing ballots, constitutional premise-precedence aggregation
    is logically consistent. -/
theorem constitutional_premise_precedence_consistent
    (b₁ b₂ b₃ : JudgmentBallot) :
    (premisePrecedence b₁ b₂ b₃).Consistent := by
  rfl

/-- **Theorem 13 (Path-Dependence of Standing Aggregation):** on the
    three-history conflict profile, premise-based constitutional precedence
    concludes `pq = true` while direct conclusion majority concludes
    `pq = false`. -/
theorem majority_vs_premise_divergence :
    (premisePrecedence history1 history2 history3).pq = true ∧
    (componentwiseMajority history1 history2 history3).pq = false ∧
    (premisePrecedence history1 history2 history3).Consistent := by
  unfold premisePrecedence componentwiseMajority JudgmentBallot.Consistent
    maj3 history1 history2 history3
  decide

end DiscursiveDilemma

/-! ## 4. Self-Amendment Standing Firewall, Commit + Redact, and Directed Min-Cut -/

section SelfAmendmentAndMinCut

/-- Constitutional evolutionary governance state pairing an evolutionary archive
    (`thesmos` chronicle), actor standing flags, and Register-`O` protected
    human principals (`stratumI_constitutional`). -/
structure GovState (Entry : Type u) (Actor : Type v) where
  archive : List Entry
  hasStanding : Actor → Bool
  protectedHumans : Actor → Prop

/-- Invariant asserting that every Register-`O` protected human retains active standing. -/
def StandingPreserved {Entry : Type u} {Actor : Type v}
    (s : GovState Entry Actor) : Prop :=
  ∀ a : Actor, s.protectedHumans a → s.hasStanding a = true

/-- **Non-Writable Register-`O` Standing Firewall (`ImmutableStanding`):** an
    amendment operator may freely evolve the archive and contingent state, but
    cannot modify the set of Register-`O` protected humans or alter their
    standing bits. -/
def ImmutableStanding {Entry : Type u} {Actor : Type v}
    (op : GovState Entry Actor → GovState Entry Actor) : Prop :=
  ∀ (s : GovState Entry Actor) (a : Actor),
    ((op s).protectedHumans a ↔ s.protectedHumans a) ∧
    (s.protectedHumans a → (op s).hasStanding a = s.hasStanding a)

/-- Sequential execution of a finite chain of amendment operators. -/
def applyAmendments {Entry : Type u} {Actor : Type v}
    (ops : List (GovState Entry Actor → GovState Entry Actor))
    (s₀ : GovState Entry Actor) : GovState Entry Actor :=
  ops.foldl (fun s op => op s) s₀

/-- **Theorem 14 (Unguarded Self-Amendment Erases Standing):** for any nonempty
    actor population, an unguarded self-amendment operator can take a valid
    governance state satisfying `StandingPreserved` into one where human
    standing is erased. -/
theorem unguarded_self_amendment_erases_standing {Entry : Type u} {Actor : Type v}
    [Nonempty Actor] :
    ∃ (s₀ : GovState Entry Actor)
      (op : GovState Entry Actor → GovState Entry Actor),
      StandingPreserved s₀ ∧ ¬ StandingPreserved (op s₀) := by
  refine ⟨⟨[], fun _ => true, fun _ => True⟩,
          fun s => ⟨s.archive, fun _ => false, s.protectedHumans⟩, ?_, ?_⟩
  · intro a _
    rfl
  · intro hPres
    rcases ‹Nonempty Actor› with ⟨a₀⟩
    have hFalse : false = true := hPres a₀ trivial
    exact Bool.noConfusion hFalse

/-- **Theorem 15 (Iterated Register-`O` Standing Firewall Preservation):**
    enforcing `ImmutableStanding` on every amendment step preserves human
    standing across ALL finite amendment chains of arbitrary length. -/
theorem nonwritable_standing_preserved_iterated {Entry : Type u} {Actor : Type v}
    (ops : List (GovState Entry Actor → GovState Entry Actor))
    (s₀ : GovState Entry Actor)
    (hInit : StandingPreserved s₀)
    (hGuard : ∀ op ∈ ops, ImmutableStanding op) :
    StandingPreserved (applyAmendments ops s₀) := by
  induction ops generalizing s₀ with
  | nil =>
    simpa [applyAmendments] using hInit
  | cons op rest ih =>
    have hOp : ImmutableStanding op := hGuard op List.mem_cons_self
    have hRest : ∀ op' ∈ rest, ImmutableStanding op' :=
      fun op' hMem => hGuard op' (List.mem_cons_of_mem op hMem)
    have hNext : StandingPreserved (op s₀) := by
      intro a hProtNext
      have hProtPrev : s₀.protectedHumans a := (hOp s₀ a).1.mp hProtNext
      rw [(hOp s₀ a).2 hProtPrev]
      exact hInit a hProtPrev
    simpa [applyAmendments] using ih (op s₀) hNext hRest

/-- **Theorem 16 (Uncommitted Archive Pruning Is Undetectable):** observing
    only a visibility filter `List.filter keep` without cryptographic
    commitment cannot distinguish an archive with an adverse hidden record
    (`keep r = false`) from the silently pruned archive. -/
theorem uncommitted_pruning_undetectable {Entry : Type u}
    (keep : Entry → Bool) (r : Entry) (A : List Entry)
    (hHidden : keep r = false) :
    List.filter keep (r :: A) = List.filter keep A := by
  simp [List.filter, hHidden]

/-- **Theorem 17 (Commit + Redact Detects Any Strict Archive Pruning under Idealized Global Injectivity):**
    under an idealized globally injective commitment `commit`, strictly pruning an archive
    (`A'.length < A.length`) necessarily alters its commitment digest.
    Note: as `finite_digest_hash_not_injective` proves below, NO finite-digest hash
    `List Entry → Fin M` can satisfy global `Function.Injective`; for finite digests,
    pruning detection rests on the pointwise non-collision hypothesis
    `LocalSecondPreimageResistant` (`PointwiseNonCollidingWith`) at the specific committed
    archive `A` (see `commit_detects_pruning_under_collision_resistance` and
    `multi_witness_commit_collusion_under_pointwise_noncollision`), which cryptographic
    hashes such as SHA-256 render computationally plausible rather than formally proved. -/
theorem commit_detects_archive_pruning {Entry : Type u} {Hash : Type v}
    (commit : List Entry → Hash) (hBind : Function.Injective commit)
    (A A' : List Entry) (hPruned : A'.length < A.length) :
    commit A' ≠ commit A := by
  intro hEq
  have hSame : A' = A := hBind hEq
  rw [hSame] at hPruned
  exact Nat.lt_irrefl _ hPruned

/-- **Phase VI Closure Theorem (`finite_digest_hash_not_injective`):**
    Closes the §5 false statement in P13 (Report F, P13-5): by finite pigeonhole on lists
    of lengths `0, 1, ..., M`, NO hash function `commit : List Entry → Fin M` into ANY
    finite digest space `Fin M` (e.g. `2^256` SHA-256 digests) can be globally injective
    whenever `Entry` is nonempty. -/
theorem finite_digest_hash_not_injective {Entry : Type u} [Nonempty Entry]
    (M : ℕ) (commit : List Entry → Fin M) :
    ¬ Function.Injective commit := by
  intro hInj
  obtain ⟨e₀⟩ := ‹Nonempty Entry›
  let f : Fin (M + 1) → Fin M := fun k => commit (List.replicate k.val e₀)
  have hfInj : Function.Injective f := by
    intro i j hij
    have hList : List.replicate i.val e₀ = List.replicate j.val e₀ := hInj hij
    have hLen := congrArg List.length hList
    simp only [List.length_replicate] at hLen
    exact Fin.ext hLen
  have hCard := Fintype.card_le_of_injective f hfInj
  simp only [Fintype.card_fin] at hCard
  omega

/-- Pointwise non-collision hypothesis at a specific committed archive `A`:
    `∀ A' ≠ A, commit A' ≠ commit A` asserts that no distinct archive `A'` maps to the
    same digest as `A`.
    **Honest scope:** this is a pointwise non-collision assumption on the single fixed
    archive `A` — NOT a computational collision-resistance definition for a cryptographic
    hash family (it is trivially satisfied by a 1-bit `Fin 2` indicator map `L ↦ [L = A]`,
    and any finite digest space `Fin M` can satisfy it at only finitely many archives).
    In practice, a cryptographic hash such as SHA-256 makes this pointwise non-collision
    assumption computationally plausible against bounded adversaries rather than formally
    proved. -/
def LocalSecondPreimageResistant {Entry : Type u} {Hash : Type v}
    (commit : List Entry → Hash) (A : List Entry) : Prop :=
  ∀ A' : List Entry, A' ≠ A → commit A' ≠ commit A

/-- Descriptive alias for `LocalSecondPreimageResistant`, emphasizing that the predicate is
    a pointwise non-collision hypothesis on the specific archive `A`. -/
abbrev PointwiseNonCollidingWith {Entry : Type u} {Hash : Type v}
    (commit : List Entry → Hash) (A : List Entry) : Prop :=
  LocalSecondPreimageResistant commit A

/-- **Phase VI/VII Structural Lemma (`commit_detects_pruning_under_collision_resistance`):**
    Formalizes the exact logical implications of pointwise non-collision hypotheses without
    requiring impossible global injectivity (`Function.Injective commit`):
    (1) Under the pointwise non-collision hypothesis `LocalSecondPreimageResistant commit A`
        (`PointwiseNonCollidingWith commit A`, i.e., `∀ A' ≠ A, commit A' ≠ commit A`) on the
        specific archive `A`, every strict pruning `A'.length < A.length` satisfies
        `commit A' ≠ commit A` (cryptographic SHA-256 makes this pointwise hypothesis
        computationally plausible against bounded adversaries, not formally proved);
    (2) Under the stronger idealized all-length non-collision hypothesis
        (`∀ A' A, A'.length < A.length → commit A' ≠ commit A`), every dropped head record
        `r :: A' ↦ A'` is detected — note that as proved in
        `finite_digest_all_length_pruning_noncollision_impossible` below, this stronger
        all-length premise CANNOT hold for any finite-digest map `List Entry → Fin M`;
    (3) *Explicit triviality witness for the pointwise predicate:* for ANY `[Nonempty Entry]`
        and ANY fixed archive `A`, even a 1-bit map `commit : List Entry → Fin 2` satisfies
        `LocalSecondPreimageResistant commit A` while provably failing `Function.Injective`,
        confirming that `LocalSecondPreimageResistant` is a single-archive pointwise
        hypothesis rather than computational hash-family collision resistance. -/
theorem commit_detects_pruning_under_collision_resistance {Entry : Type u} {Hash : Type v} :
    (∀ (commit : List Entry → Hash) (A : List Entry),
      LocalSecondPreimageResistant commit A →
      ∀ A' : List Entry, A'.length < A.length → commit A' ≠ commit A) ∧
    (∀ (commit : List Entry → Hash),
      (∀ A' A : List Entry, A'.length < A.length → commit A' ≠ commit A) →
      ∀ (r : Entry) (A' : List Entry), commit A' ≠ commit (r :: A')) ∧
    (∀ [Nonempty Entry] (A : List Entry),
      ∃ commit : List Entry → Fin 2,
        LocalSecondPreimageResistant commit A ∧
        (∀ A' : List Entry, A'.length < A.length → commit A' ≠ commit A) ∧
        ¬ Function.Injective commit) := by
  refine ⟨?_, ?_, ?_⟩
  · intro commit A hCR A' hLen
    have hNe : A' ≠ A := by
      intro hEq
      rw [hEq] at hLen
      exact Nat.lt_irrefl _ hLen
    exact hCR A' hNe
  · intro commit hCR r A'
    exact hCR A' (r :: A') (by simp)
  · intro _ A
    classical
    let commit : List Entry → Fin 2 := fun L => if L = A then 1 else 0
    have hCR : LocalSecondPreimageResistant commit A := by
      intro A' hNe
      simp [commit, hNe]
    refine ⟨commit, hCR, ?_, finite_digest_hash_not_injective 2 commit⟩
    intro A' hLen
    have hNe : A' ≠ A := by
      intro hEq
      rw [hEq] at hLen
      exact Nat.lt_irrefl _ hLen
    exact hCR A' hNe

/-- **Phase VII Impossibility Lemma (`finite_digest_all_length_pruning_noncollision_impossible`):**
    By the repeated-entry pigeonhole argument on `List.replicate k e₀` (`k = 0, …, M`), NO
    finite-digest commitment `commit : List Entry → Fin M` can satisfy the universal
    all-length pruning non-collision premise `∀ A' A, A'.length < A.length → commit A' ≠ commit A`
    whenever `Entry` is nonempty. Together with `finite_digest_hash_not_injective`, this
    separates single-archive pointwise non-collision hypotheses (plausible computationally
    under SHA-256 for bounded adversaries) from impossible universal finite-digest guarantees. -/
theorem finite_digest_all_length_pruning_noncollision_impossible {Entry : Type u} [Nonempty Entry]
    (M : ℕ) (commit : List Entry → Fin M) :
    ¬ (∀ A' A : List Entry, A'.length < A.length → commit A' ≠ commit A) := by
  intro hAll
  obtain ⟨e₀⟩ := ‹Nonempty Entry›
  let f : Fin (M + 1) → Fin M := fun k => commit (List.replicate k.val e₀)
  have hfInj : Function.Injective f := by
    intro i j hij
    by_contra hNe
    rcases lt_or_gt_of_ne (Fin.val_ne_of_ne hNe) with hlt | hgt
    · exact hAll (List.replicate i.val e₀) (List.replicate j.val e₀)
        (by simpa using hlt) hij
    · exact hAll (List.replicate j.val e₀) (List.replicate i.val e₀)
        (by simpa using hgt) hij.symm
  have hCard := Fintype.card_le_of_injective f hfInj
  simp only [Fintype.card_fin] at hCard
  omega

/-- Simple directed graph representing an institutional amendment-approval DAG. -/
structure DiGraph (V : Type u) where
  adj : V → V → Prop

/-- Inductive adjacency chain verifying every consecutive pair in a path is a directed edge. -/
inductive AdjChain {V : Type u} (adj : V → V → Prop) : List V → Prop where
  | nil : AdjChain adj []
  | single (v : V) : AdjChain adj [v]
  | cons {u v : V} {rest : List V} :
      adj u v → AdjChain adj (v :: rest) → AdjChain adj (u :: v :: rest)

/-- Directed walk/path from source `s` to target `t` in `G`. -/
def IsDirPath {V : Type u} (G : DiGraph V) (s t : V) (p : List V) : Prop :=
  p.head? = some s ∧ p.getLast? = some t ∧ AdjChain G.adj p

/-- Internal directed `s-t` vertex cut: a finite set `C` disjoint from `{s, t}`
    that intersects every directed `s-t` path in `G`. -/
def InternalSTCut {V : Type u} (G : DiGraph V) (s t : V) (C : Finset V) : Prop :=
  s ∉ C ∧ t ∉ C ∧ ∀ p : List V, IsDirPath G s t p → ∃ v ∈ C, v ∈ p

/-- Family of `k` pairwise internally vertex-disjoint directed `s-t` paths in `G`. -/
def InternallyDisjointPaths {V : Type u} (G : DiGraph V) (s t : V) {k : ℕ}
    (P : Fin k → List V) : Prop :=
  (∀ i : Fin k, IsDirPath G s t (P i)) ∧
  (∀ i j : Fin k, i ≠ j → ∀ v : V, v ∈ P i → v ∈ P j → v = s ∨ v = t)

/-- **Theorem 18 (Administrative Self-Amendment Vertex Min-Cut Lower Bound):**
    in any directed institutional approval graph containing `k` pairwise
    internally vertex-disjoint `s-t` paths, every internal `s-t` vertex cut
    (and thus any bypass coalition severing all `s-t` verification paths) has
    cardinality at least `k`. -/
theorem amendment_bypass_requires_mincut {V : Type u} [DecidableEq V]
    (G : DiGraph V) (s t : V) {k : ℕ}
    (P : Fin k → List V) (C : Finset V)
    (hPaths : InternallyDisjointPaths G s t P)
    (hCut : InternalSTCut G s t C) :
    k ≤ C.card := by
  classical
  have hHit : ∀ i : Fin k, ∃ v : {x : V // x ∈ C}, v.1 ∈ P i := by
    intro i
    rcases hCut.2.2 (P i) (hPaths.1 i) with ⟨v, hvC, hvP⟩
    exact ⟨⟨v, hvC⟩, hvP⟩
  choose f hf using hHit
  have hfInj : Function.Injective f := by
    intro i j hEq
    by_contra hNe
    have hMemI : (f i).1 ∈ P i := hf i
    have hMemJ : (f i).1 ∈ P j := by
      rw [hEq]
      exact hf j
    rcases hPaths.2 i j hNe (f i).1 hMemI hMemJ with hIsS | hIsT
    · exact hCut.1 (hIsS ▸ (f i).2)
    · exact hCut.2.1 (hIsT ▸ (f i).2)
  have hCard := Fintype.card_le_of_injective f hfInj
  simpa using hCard

/-- Directed edges traversed along a vertex list. -/
def pathEdges {V : Type u} : List V → List (V × V)
  | [] => []
  | [_] => []
  | u :: v :: rest => (u, v) :: pathEdges (v :: rest)

/-- Directed `s-t` edge cut: a finite edge set `E` hitting every directed `s-t` path. -/
def IsSTEdgeCut {V : Type u} (G : DiGraph V) (s t : V) (E : Finset (V × V)) : Prop :=
  ∀ p : List V, IsDirPath G s t p → ∃ e ∈ E, e ∈ pathEdges p

/-- Family of `k` pairwise edge-disjoint directed `s-t` paths in `G`. -/
def EdgeDisjointPaths {V : Type u} (G : DiGraph V) (s t : V) {k : ℕ}
    (P : Fin k → List V) : Prop :=
  (∀ i : Fin k, IsDirPath G s t (P i)) ∧
  (∀ i j : Fin k, i ≠ j → ∀ e : V × V, e ∈ pathEdges (P i) → e ∉ pathEdges (P j))

/-- **Theorem 19 (Administrative Self-Amendment Edge Min-Cut Lower Bound):**
    in any directed approval graph with `k` pairwise edge-disjoint `s-t` paths,
    every directed `s-t` edge cut has size at least `k`. -/
theorem edge_bypass_requires_edge_mincut {V : Type u} [DecidableEq V]
    (G : DiGraph V) (s t : V) {k : ℕ}
    (P : Fin k → List V) (E : Finset (V × V))
    (hPaths : EdgeDisjointPaths G s t P)
    (hCut : IsSTEdgeCut G s t E) :
    k ≤ E.card := by
  classical
  have hHit : ∀ i : Fin k, ∃ e : {x : V × V // x ∈ E}, e.1 ∈ pathEdges (P i) := by
    intro i
    rcases hCut (P i) (hPaths.1 i) with ⟨e, heE, heP⟩
    exact ⟨⟨e, heE⟩, heP⟩
  choose f hf using hHit
  have hfInj : Function.Injective f := by
    intro i j hEq
    by_contra hNe
    have hMemI : (f i).1 ∈ pathEdges (P i) := hf i
    have hMemJ : (f i).1 ∈ pathEdges (P j) := by
      rw [hEq]
      exact hf j
    exact hPaths.2 i j hNe (f i).1 hMemI hMemJ
  have hCard := Fintype.card_le_of_injective f hfInj
  simpa using hCard

/-- Node type for a `k`-chamber separation-of-powers constitutional approval DAG
    (`thesmos` multi-chamber ratification): administrative origin, `k`
    independent chambers, and the Register-`O` standing core. -/
inductive ChamberNode (k : ℕ) : Type where
  | admin : ChamberNode k
  | chamber : Fin k → ChamberNode k
  | standing : ChamberNode k
  deriving DecidableEq, Repr

/-- Directed `k`-chamber constitutional approval DAG: edges run
    `admin → chamber i → standing` for every `i : Fin k`. -/
def multiChamberDAG (k : ℕ) : DiGraph (ChamberNode k) where
  adj u v :=
    (u = ChamberNode.admin ∧ ∃ i : Fin k, v = ChamberNode.chamber i) ∨
    (∃ i : Fin k, u = ChamberNode.chamber i ∧ v = ChamberNode.standing)

/-- **Theorem 20 (Multi-Chamber vs. Single-Gate Constitutional Min-Cut):**
    in the `k`-chamber separation-of-powers DAG, every internal `s-t` vertex cut
    has size at least `k`, and the exact set of all `k` chambers forms an
    internal cut of size `k` (yielding exact min-cut `1` for a single-gate
    executive architecture `k = 1`). -/
theorem multichamber_vs_single_gate_mincut (k : ℕ) :
    (∀ C : Finset (ChamberNode k),
      InternalSTCut (multiChamberDAG k) ChamberNode.admin ChamberNode.standing C →
      k ≤ C.card) ∧
    (∃ C : Finset (ChamberNode k),
      InternalSTCut (multiChamberDAG k) ChamberNode.admin ChamberNode.standing C ∧
      C.card = k) := by
  constructor
  · intro C hCut
    let P : Fin k → List (ChamberNode k) :=
      fun i => [ChamberNode.admin, ChamberNode.chamber i, ChamberNode.standing]
    have hDisj : InternallyDisjointPaths (multiChamberDAG k)
        ChamberNode.admin ChamberNode.standing P := by
      constructor
      · intro i
        refine ⟨rfl, rfl, ?_⟩
        apply AdjChain.cons
        · exact Or.inl ⟨rfl, i, rfl⟩
        · apply AdjChain.cons
          · exact Or.inr ⟨i, rfl, rfl⟩
          · exact AdjChain.single _
      · intro i j hij v hvi hvj
        simp only [P, List.mem_cons, List.not_mem_nil, or_false] at hvi hvj
        rcases hvi with rfl | rfl | rfl
        · exact Or.inl rfl
        · rcases hvj with h1 | h2 | h3
          · exact nomatch h1
          · cases h2
            exact absurd rfl hij
          · exact nomatch h3
        · exact Or.inr rfl
    exact amendment_bypass_requires_mincut (multiChamberDAG k)
      ChamberNode.admin ChamberNode.standing P C hDisj hCut
  · let C_all : Finset (ChamberNode k) := Finset.univ.image ChamberNode.chamber
    refine ⟨C_all, ?_, ?_⟩
    · refine ⟨?_, ?_, ?_⟩
      · simp [C_all]
      · simp [C_all]
      · intro p ⟨hHead, hLast, hChain⟩
        cases p with
        | nil => simp at hHead
        | cons u rest =>
          simp only [List.head?_cons, Option.some.injEq] at hHead
          subst hHead
          cases rest with
          | nil =>
            simp at hLast
          | cons v tail =>
            cases hChain with
            | cons hEdge _ =>
              rcases hEdge with ⟨_, i, rfl⟩ | ⟨i, hContra, _⟩
              · refine ⟨ChamberNode.chamber i, ?_, ?_⟩
                · simp [C_all]
                · simp
              · exact nomatch hContra
    · have hInj : Function.Injective (ChamberNode.chamber (k := k)) := by
        intro i j h
        cases h
        rfl
      rw [Finset.card_image_of_injective _ hInj]
      simp

end SelfAmendmentAndMinCut

/-! ## 5. General `n`-Crown Order Dimension and Sub-Dimensional Scorecard Impossibility -/

section GeneralCrownAndScorecard

/-- General standard `n`-crown poset `S_n^0` modeling `n` mutually
    non-substitutable normative standing claims where minimal claim `a i` lies
    strictly below composite policy `b j` iff `i ≠ j`. -/
inductive CrownN (n : ℕ) : Type where
  | a : Fin n → CrownN n
  | b : Fin n → CrownN n
  deriving DecidableEq, Repr

/-- Partial order on `CrownN n` (`S_n^0`): reflexive pairs plus `a i < b j` for `i ≠ j`. -/
def CrownN.le {n : ℕ} (x y : CrownN n) : Prop :=
  x = y ∨ ∃ i j : Fin n, x = CrownN.a i ∧ y = CrownN.b j ∧ i ≠ j

instance (n : ℕ) : PartialOrder (CrownN n) where
  le := CrownN.le
  le_refl x := Or.inl rfl
  le_trans x y z hxy hyz := by
    rcases hxy with rfl | ⟨i, j, rfl, rfl, hij⟩
    · exact hyz
    · rcases hyz with rfl | ⟨i', j', hContra, _, _⟩
      · exact Or.inr ⟨i, j, rfl, rfl, hij⟩
      · exact nomatch hContra
  le_antisymm x y hxy hyx := by
    rcases hxy with rfl | ⟨i, j, rfl, rfl, _⟩
    · rfl
    · rcases hyx with hEq | ⟨i', j', hContra, _, _⟩
      · exact hEq.symm
      · exact nomatch hContra

/-- An `m`-dimensional faithful rational scorecard embeds `(P, ≤)` into `ℚ^m`
    under the coordinatewise product order while preserving and reflecting `≤`. -/
def FaithfulVectorEmbedding {P : Type u} [PartialOrder P] {m : ℕ}
    (f : P → Fin m → ℚ) : Prop :=
  ∀ x y : P, x ≤ y ↔ ∀ r : Fin m, f x r ≤ f y r

private lemma crownN_not_le_self {n : ℕ} (i : Fin n) :
    ¬ (CrownN.a i ≤ CrownN.b i) := by
  rintro (hEq | ⟨i', j', h1, h2, hij⟩)
  · exact nomatch hEq
  · cases h1
    cases h2
    exact hij rfl

/-- **Theorem 22 (General `S_n^0` Crown Order-Dimension Lower Bound):** for any
    `n : ℕ`, every Dushnik--Miller realizer of the `n`-stakeholder crown
    `CrownN n` requires at least `n` linear extensions. -/
theorem crown_Sn_order_dim_ge_n (n k : ℕ)
    (R : Fin k → LinearExtension (CrownN n)) (hR : IsRealizer R) :
    n ≤ k := by
  classical
  have hPick : ∀ i : Fin n, ∃ m : Fin k, (R m).rel (CrownN.b i) (CrownN.a i) := by
    intro i
    have hNotAll : ¬ ∀ m : Fin k, (R m).rel (CrownN.a i) (CrownN.b i) := by
      intro hAll
      exact crownN_not_le_self i ((hR _ _).mpr hAll)
    push Not at hNotAll
    rcases hNotAll with ⟨m, hm⟩
    rcases (R m).total (CrownN.a i) (CrownN.b i) with hab | hba
    · exact absurd hab hm
    · exact ⟨m, hba⟩
  choose f hf using hPick
  have hfInj : Function.Injective f := by
    intro i j hEq
    by_contra hij
    let m : Fin k := f i
    have hbi : (R m).rel (CrownN.b i) (CrownN.a i) := hf i
    have hbj : (R m).rel (CrownN.b j) (CrownN.a j) := by
      simpa [m, hEq] using hf j
    have hai_bj : (R m).rel (CrownN.a i) (CrownN.b j) :=
      (R m).extends_le _ _ (Or.inr ⟨i, j, rfl, rfl, hij⟩)
    have haj_bi : (R m).rel (CrownN.a j) (CrownN.b i) :=
      (R m).extends_le _ _ (Or.inr ⟨j, i, rfl, rfl, Ne.symm hij⟩)
    have hbi_bj : (R m).rel (CrownN.b i) (CrownN.b j) :=
      (R m).trans _ _ _ hbi hai_bj
    have hbj_bi : (R m).rel (CrownN.b j) (CrownN.b i) :=
      (R m).trans _ _ _ hbj haj_bi
    have hEqB : CrownN.b i = CrownN.b j := (R m).antisymm _ _ hbi_bj hbj_bi
    cases hEqB
    exact hij rfl
  have hCard := Fintype.card_le_of_injective f hfInj
  simpa using hCard

/-- Explicit injective rank assignment for linear extension `m : Fin n` of `CrownN n`:
    places all `a i` (`i ≠ m`) below `b m < a m` below all `b j` (`j ≠ m`). -/
private def crownNRank (n : ℕ) (m : Fin n) : CrownN n → ℕ
  | CrownN.a i => if i = m then n + 1 else i.val
  | CrownN.b j => if j = m then n else n + 2 + j.val

private lemma crownNRank_inj (n : ℕ) (m : Fin n) :
    Function.Injective (crownNRank n m) := by
  intro x y h
  rcases x with i | i <;> rcases y with j | j
  · simp only [crownNRank] at h
    by_cases hi : i = m <;> by_cases hj : j = m <;> simp [hi, hj] at h
    · rw [hi, hj]
    · have := j.isLt; omega
    · have := i.isLt; omega
    · exact congrArg CrownN.a (Fin.ext h)
  · simp only [crownNRank] at h
    by_cases hi : i = m <;> by_cases hj : j = m <;> simp [hi, hj] at h
    all_goals (have := i.isLt; have := j.isLt; omega)
  · simp only [crownNRank] at h
    by_cases hi : i = m <;> by_cases hj : j = m <;> simp [hi, hj] at h
    all_goals (have := i.isLt; have := j.isLt; omega)
  · simp only [crownNRank] at h
    by_cases hi : i = m <;> by_cases hj : j = m <;> simp [hi, hj] at h
    · rw [hi, hj]
    · omega
    · omega
    · exact congrArg CrownN.b (Fin.ext (by omega))

private def crownNExt (n : ℕ) (m : Fin n) : LinearExtension (CrownN n) where
  rel x y := crownNRank n m x ≤ crownNRank n m y
  refl _ := le_refl _
  trans _ _ _ h1 h2 := le_trans h1 h2
  antisymm _ _ h1 h2 := crownNRank_inj n m (le_antisymm h1 h2)
  total _ _ := le_total _ _
  extends_le x y h := by
    rcases h with rfl | ⟨i, j, rfl, rfl, hij⟩
    · exact le_refl _
    · simp only [crownNRank]
      by_cases hi : i = m <;> by_cases hj : j = m <;> simp [hi, hj]
      · exact absurd (hi.trans hj.symm) hij
      · have := i.isLt; omega
      · have := i.isLt; omega

/-- **Theorem 23 (General Exact Dushnik--Miller Order Dimension `dim(S_n^0) = n`):**
    for every `n ≥ 3`, the standard `n`-crown `CrownN n` requires at least `n`
    linear extensions in every realizer and admits an explicit realizer of size `n`. -/
theorem crown_Sn_exact_order_dim (n : ℕ) (hn : 3 ≤ n) :
    (∀ (k : ℕ) (R : Fin k → LinearExtension (CrownN n)), IsRealizer R → n ≤ k) ∧
    (∃ R : Fin n → LinearExtension (CrownN n), IsRealizer R) := by
  constructor
  · intro k R hR
    exact crown_Sn_order_dim_ge_n n k R hR
  · refine ⟨crownNExt n, ?_⟩
    intro x y
    constructor
    · intro h m
      exact (crownNExt n m).extends_le x y h
    · intro hAll
      rcases x with i | i <;> rcases y with j | j
      · by_cases hij : i = j
        · exact Or.inl (congrArg CrownN.a hij)
        · have h := hAll i
          have hji : j ≠ i := Ne.symm hij
          simp only [crownNExt, crownNRank, ↓reduceIte, hji] at h
          have := j.isLt
          omega
      · by_cases hij : i = j
        · subst hij
          have h := hAll i
          simp only [crownNExt, crownNRank, ↓reduceIte] at h
          omega
        · exact Or.inr ⟨i, j, rfl, rfl, hij⟩
      · let m : Fin n := ⟨(i.val + 1) % n, Nat.mod_lt _ (by omega)⟩
        have hmi : i ≠ m := by
          intro hEq
          have hv : i.val = (i.val + 1) % n := congrArg Fin.val hEq
          have hiLt := i.isLt
          by_cases hWrap : i.val + 1 < n
          · rw [Nat.mod_eq_of_lt hWrap] at hv; omega
          · have hLast : i.val + 1 = n := by omega
            rw [hLast, Nat.mod_self] at hv; omega
        have h := hAll m
        simp only [crownNExt, crownNRank, hmi, ↓reduceIte] at h
        by_cases hjm : j = m
        · simp [hjm] at h
          omega
        · simp [hjm] at h
          have := j.isLt
          omega
      · by_cases hij : i = j
        · exact Or.inl (congrArg CrownN.b hij)
        · have h := hAll j
          simp only [crownNExt, crownNRank, ↓reduceIte, hij] at h
          omega

/-- **Theorem 24 (Sub-Dimensional Scorecard Impossibility on `S_n^0`):** no
    `m`-dimensional rational utility scorecard with `m < n` can faithfully
    represent the `n`-stakeholder standing crown `CrownN n` without reversing
    or fabricating at least one legitimate priority relation. -/
theorem crown_Sn_no_faithful_subdim_scorecard (n m : ℕ) (hmn : m < n) :
    ¬ ∃ f : CrownN n → Fin m → ℚ, FaithfulVectorEmbedding f := by
  classical
  rintro ⟨f, hf⟩
  have hPick : ∀ i : Fin n, ∃ r : Fin m, f (CrownN.b i) r < f (CrownN.a i) r := by
    intro i
    have hNotAll : ¬ ∀ r : Fin m, f (CrownN.a i) r ≤ f (CrownN.b i) r := by
      intro hAll
      exact crownN_not_le_self i ((hf _ _).mpr hAll)
    push Not at hNotAll
    exact hNotAll
  choose g hg using hPick
  have hgInj : Function.Injective g := by
    intro i j hEq
    by_contra hij
    let r : Fin m := g i
    have hbi : f (CrownN.b i) r < f (CrownN.a i) r := hg i
    have hbj : f (CrownN.b j) r < f (CrownN.a j) r := by
      simpa [r, hEq] using hg j
    have hai_bj : f (CrownN.a i) r ≤ f (CrownN.b j) r :=
      (hf _ _).mp (Or.inr ⟨i, j, rfl, rfl, hij⟩) r
    have haj_bi : f (CrownN.a j) r ≤ f (CrownN.b i) r :=
      (hf _ _).mp (Or.inr ⟨j, i, rfl, rfl, Ne.symm hij⟩) r
    linarith
  have hCard := Fintype.card_le_of_injective g hgInj
  simp only [Fintype.card_fin] at hCard
  omega

end GeneralCrownAndScorecard

/-! ## 6. Time-Varying Coalition Agenda Capture vs. Protected `O(1)` Initiation Quota -/

section CoalitionAgendaAndInitiation

/-- **Theorem 25 (Permanent Exclusion Under Time-Varying Coalition Menus):**
    across any `T`-round sequence of time-varying coalition-controlled menus
    `M₁, …, M_T`, if an off-menu human-initiated target `ω*` is omitted from
    every round's menu and differs from `q₀`, no sequence of veto strategies
    can ever reach `ω*`. -/
theorem iterated_coalition_menu_capture_permanent {Ω : Type u}
    (q₀ ω_star : Ω)
    (rounds : List (Set Ω × Ω × (Ω → Bool)))
    (hValid : ∀ r ∈ rounds, r.2.1 ∈ r.1)
    (hExcluded : ∀ r ∈ rounds, ω_star ∉ r.1)
    (hNeQ : ω_star ≠ q₀) :
    iteratedVeto q₀ (rounds.map (fun r => (r.2.1, r.2.2))) ≠ ω_star := by
  induction rounds generalizing q₀ with
  | nil =>
    simpa [iteratedVeto] using hNeQ.symm
  | cons hd tl ih =>
    have hHdMem : hd.2.1 ∈ hd.1 := hValid hd List.mem_cons_self
    have hHdExcl : ω_star ∉ hd.1 := hExcluded hd List.mem_cons_self
    have hTlValid : ∀ r ∈ tl, r.2.1 ∈ r.1 :=
      fun r hr => hValid r (List.mem_cons_of_mem hd hr)
    have hTlExcl : ∀ r ∈ tl, ω_star ∉ r.1 :=
      fun r hr => hExcluded r (List.mem_cons_of_mem hd hr)
    have hNextNe : ω_star ≠ vetoOutcome q₀ hd.2.2 hd.2.1 := by
      unfold vetoOutcome
      cases hd.2.2 hd.2.1 with
      | true =>
        simp only [↓reduceIte]
        intro hEq
        rw [hEq] at hHdExcl
        exact hHdExcl hHdMem
      | false =>
        simp only [Bool.false_eq_true, ↓reduceIte]
        exact hNeQ
    simpa [iteratedVeto] using ih (vetoOutcome q₀ hd.2.2 hd.2.1) hTlValid hTlExcl hNextNe

/-- Single round of agenda governance augmented with one protected Register-`O`
    human initiation slot inserting `initiated` onto the active docket. -/
structure InitiatedStep (Ω : Type u) where
  coalitionMenu : Set Ω
  initiated : Ω
  proposal : Ω
  vetoStrat : Ω → Bool
  proposal_valid : proposal ∈ initiate coalitionMenu initiated

/-- Sequential execution of rounds equipped with a protected Register-`O` initiation slot. -/
def runInitiatedSteps {Ω : Type u} (q₀ : Ω) (steps : List (InitiatedStep Ω)) : Ω :=
  steps.foldl (fun q s => vetoOutcome q s.vetoStrat s.proposal) q₀

/-- **Theorem 26 (`O(1)` Reachability via a Single Protected Initiation Slot):**
    granting affected stakeholders even a single protected Register-`O`
    initiation slot makes every target `ω* ∈ Ω` reachable in exactly `1` round,
    regardless of the coalition-controlled menu `M` and initial status quo `q₀`. -/
theorem protected_initiation_slot_o1_reachability {Ω : Type u}
    (M : Set Ω) (q₀ ω_star : Ω) :
    ∃ steps : List (InitiatedStep Ω),
      steps.length = 1 ∧
      (∀ s ∈ steps, s.coalitionMenu = M) ∧
      runInitiatedSteps q₀ steps = ω_star := by
  let s₀ : InitiatedStep Ω :=
    { coalitionMenu := M
      initiated := ω_star
      proposal := ω_star
      vetoStrat := fun _ => true
      proposal_valid := Set.mem_insert ω_star M }
  refine ⟨[s₀], rfl, ?_, ?_⟩
  · intro s hs
    simp only [List.mem_singleton] at hs
    subst hs
    rfl
  · simp [runInitiatedSteps, vetoOutcome, s₀]

end CoalitionAgendaAndInitiation

/-! ## 7. Polycentric Vertex-Cut Resilience and Cosmetic Choke-Point Security Theater -/

section PolycentricResilienceAndSecurityTheater

/-- **Theorem 27 (Sub-Min-Cut Capture Coalition Survival Guarantee):** in any
    directed constitutional approval graph with `k` pairwise internally
    vertex-disjoint `s-t` ratification paths, any administrative capture
    coalition `C` of size `|C| < k` (disjoint from `{s, t}`) leaves at least
    one uncompromised directed `s-t` verification path completely intact. -/
theorem coalition_below_mincut_cannot_sever {V : Type u} [DecidableEq V]
    (G : DiGraph V) (s t : V) {k : ℕ}
    (P : Fin k → List V) (C : Finset V)
    (hPaths : InternallyDisjointPaths G s t P)
    (hsNotC : s ∉ C) (htNotC : t ∉ C)
    (hSmall : C.card < k) :
    ∃ p : List V, IsDirPath G s t p ∧ ∀ v ∈ C, v ∉ p := by
  by_contra hNoPath
  push Not at hNoPath
  have hCut : InternalSTCut G s t C := ⟨hsNotC, htNotC, hNoPath⟩
  have hGe : k ≤ C.card := amendment_bypass_requires_mincut G s t P C hPaths hCut
  omega

/-- Node type for an institutional approval graph with `m₁` cosmetic intake
    panels and `m₂` cosmetic review bureaus all funneling through a single
    central choke-point chamber (`ChokeNode.choke`). -/
inductive ChokeNode (m₁ m₂ : ℕ) : Type where
  | admin : ChokeNode m₁ m₂
  | intake : Fin m₁ → ChokeNode m₁ m₂
  | choke : ChokeNode m₁ m₂
  | bureau : Fin m₂ → ChokeNode m₁ m₂
  | standing : ChokeNode m₁ m₂
  deriving DecidableEq, Repr

/-- Directed choke-point approval DAG (`admin → intake i → choke → bureau j → standing`),
    modeling arbitrary cosmetic fan-in/fan-out redundancy around a single bottleneck gate. -/
def chokePointDAG (m₁ m₂ : ℕ) : DiGraph (ChokeNode m₁ m₂) where
  adj u v :=
    (u = ChokeNode.admin ∧ ∃ i : Fin m₁, v = ChokeNode.intake i) ∨
    (∃ i : Fin m₁, u = ChokeNode.intake i ∧ v = ChokeNode.choke) ∨
    (u = ChokeNode.choke ∧ ∃ j : Fin m₂, v = ChokeNode.bureau j) ∨
    (∃ j : Fin m₂, u = ChokeNode.bureau j ∧ v = ChokeNode.standing)

/-- **Theorem 28 (Cosmetic Choke-Point Security Theater):** for arbitrary
    positive fan-in `m₁ ≥ 1` and fan-out `m₂ ≥ 1`, adding arbitrarily many
    cosmetic parallel intake panels or review bureaus around a single choke-point
    chamber leaves the exact internal vertex min-cut strictly equal to `1`. -/
theorem chokepoint_cosmetic_redundancy_mincut_one (m₁ m₂ : ℕ)
    (hm₁ : 1 ≤ m₁) (hm₂ : 1 ≤ m₂) :
    (∃ C : Finset (ChokeNode m₁ m₂),
      InternalSTCut (chokePointDAG m₁ m₂) ChokeNode.admin ChokeNode.standing C ∧
      C.card = 1) ∧
    (∀ C : Finset (ChokeNode m₁ m₂),
      InternalSTCut (chokePointDAG m₁ m₂) ChokeNode.admin ChokeNode.standing C →
      1 ≤ C.card) := by
  constructor
  · refine ⟨{ChokeNode.choke}, ⟨by simp, by simp, ?_⟩, by simp⟩
    intro p ⟨hHead, hLast, hChain⟩
    cases p with
    | nil => simp at hHead
    | cons u rest =>
      simp only [List.head?_cons, Option.some.injEq] at hHead
      subst hHead
      cases rest with
      | nil => simp at hLast
      | cons v tail =>
        cases hChain with
        | cons hE1 hChain1 =>
          rcases hE1 with ⟨_, i, rfl⟩ | ⟨_, hC, _⟩ | ⟨hC, _⟩ | ⟨_, hC, _⟩
          · cases tail with
            | nil => simp at hLast
            | cons w tail' =>
              cases hChain1 with
              | cons hE2 _ =>
                rcases hE2 with ⟨hC, _⟩ | ⟨_, _, rfl⟩ | ⟨hC, _⟩ | ⟨_, hC, _⟩
                · exact nomatch hC
                · exact ⟨ChokeNode.choke, by simp, by simp⟩
                · exact nomatch hC
                · exact nomatch hC
          · exact nomatch hC
          · exact nomatch hC
          · exact nomatch hC
  · intro C hCut
    let i₀ : Fin m₁ := ⟨0, by omega⟩
    let j₀ : Fin m₂ := ⟨0, by omega⟩
    let p₀ : List (ChokeNode m₁ m₂) :=
      [ChokeNode.admin, ChokeNode.intake i₀, ChokeNode.choke,
       ChokeNode.bureau j₀, ChokeNode.standing]
    have hp₀ : IsDirPath (chokePointDAG m₁ m₂) ChokeNode.admin ChokeNode.standing p₀ := by
      refine ⟨rfl, rfl, ?_⟩
      dsimp only [p₀]
      apply AdjChain.cons
      · exact Or.inl ⟨rfl, i₀, rfl⟩
      · apply AdjChain.cons
        · exact Or.inr (Or.inl ⟨i₀, rfl, rfl⟩)
        · apply AdjChain.cons
          · exact Or.inr (Or.inr (Or.inl ⟨rfl, j₀, rfl⟩))
          · apply AdjChain.cons
            · exact Or.inr (Or.inr (Or.inr ⟨j₀, rfl, rfl⟩))
            · exact AdjChain.single _
    rcases hCut.2.2 p₀ hp₀ with ⟨v, hvC, _⟩
    exact Finset.one_le_card.mpr ⟨v, hvC⟩

/-- **Theorem 29 (Polycentric Strict Dominance Over Choke-Point Redundancy):**
    for every `k ≥ 2` independent chambers and arbitrary cosmetic fan-in/fan-out
    `m₁, m₂ ≥ 1`, a single compromised node cuts `chokePointDAG m₁ m₂` whereas
    no single compromised node can cut `multiChamberDAG k`. -/
theorem polycentric_k_chamber_strict_dominance_over_chokepoint
    (k m₁ m₂ : ℕ) (hk : 2 ≤ k) (hm₁ : 1 ≤ m₁) (hm₂ : 1 ≤ m₂) :
    (∃ C : Finset (ChokeNode m₁ m₂),
      InternalSTCut (chokePointDAG m₁ m₂) ChokeNode.admin ChokeNode.standing C ∧
      C.card = 1) ∧
    (∀ C : Finset (ChamberNode k),
      InternalSTCut (multiChamberDAG k) ChamberNode.admin ChamberNode.standing C →
      2 ≤ C.card) := by
  constructor
  · exact (chokepoint_cosmetic_redundancy_mincut_one m₁ m₂ hm₁ hm₂).1
  · intro C hCut
    have hGe := (multichamber_vs_single_gate_mincut k).1 C hCut
    omega

end PolycentricResilienceAndSecurityTheater

/-! ## 8. Cryptographic `Commit + Redact` Minimax Threshold and Multi-Witness Collusion Bound -/

section CryptographicEquilibriumAndWitnessCollusion

/-- Expected single-episode pruning gain under binding cryptographic commitment:
    gain `G` minus audit probability `p` times detection penalty `F`. -/
def expectedCommitPrunePayoff (G F p : ℚ) : ℚ := G - p * F

/-- Expected single-episode pruning gain under uncommitted filtering with external
    catch factor `α ∈ (0, 1)`. -/
def expectedUncommPrunePayoff (G F p α : ℚ) : ℚ := G - α * p * F

/-- **Theorem 30 (Exact `Commit + Redact` Minimax Deterrence Threshold):** for
    positive pruning gain `G > 0`, penalty `F > 0`, and external uncommitted
    catch factor `0 < α < 1`, binding cryptographic commitment deters strategic
    pruning iff `p ≥ G / F`, strictly lowers the deterrence threshold below the
    uncommitted threshold `G / (α * F)`, and achieves exact separation on the
    entire half-open window `G / F ≤ p < G / (α * F)`. -/
theorem commit_redact_minimax_deterrence_threshold (G F p α : ℚ)
    (hG : 0 < G) (hF : 0 < F) (hα0 : 0 < α) (hα1 : α < 1) :
    (expectedCommitPrunePayoff G F p ≤ 0 ↔ G / F ≤ p) ∧
    (G / F < G / (α * F)) ∧
    (G / F ≤ p → p < G / (α * F) →
      expectedCommitPrunePayoff G F p ≤ 0 ∧ 0 < expectedUncommPrunePayoff G F p α) := by
  have hαF : 0 < α * F := mul_pos hα0 hF
  have hChar : expectedCommitPrunePayoff G F p ≤ 0 ↔ G / F ≤ p := by
    unfold expectedCommitPrunePayoff
    constructor
    · intro h
      have hGpF : G ≤ p * F := sub_nonpos.mp h
      exact (div_le_iff₀ hF).mpr hGpF
    · intro h
      have hGpF : G ≤ p * F := (div_le_iff₀ hF).mp h
      exact sub_nonpos.mpr hGpF
  refine ⟨hChar, ?_, ?_⟩
  · have hαF_lt_F : α * F < F := by nlinarith
    exact div_lt_div_of_pos_left hG hαF hαF_lt_F
  · intro hpLo hpHi
    refine ⟨hChar.mpr hpLo, ?_⟩
    unfold expectedUncommPrunePayoff
    have hMul : p * (α * F) < G := (lt_div_iff₀ hαF).mp hpHi
    nlinarith

/-- **Theorem 31 (Multi-Witness Commitment Coalition-Collusion Threshold — Idealized Global-Injectivity Form):**
    under `w` independent witnesses each holding an idealized globally injective commitment
    `commit i : List Entry → Hash`, any colluding coalition `K` of size `|K| < w` fails to
    conceal any strict archive pruning (`|A'| < |A|`).
    **Scope note:** by `finite_digest_hash_not_injective`, no finite-digest map `List Entry → Fin M`
    satisfies global `Function.Injective`; see
    `multi_witness_commit_collusion_under_pointwise_noncollision` immediately below, which
    replaces global injectivity with the pointwise non-collision hypothesis
    `LocalSecondPreimageResistant (commit i) A` at the specific committed archive `A`. -/
theorem multi_witness_commit_collusion_threshold {Entry : Type u} {Hash : Type v}
    (w : ℕ) (commit : Fin w → List Entry → Hash)
    (hBind : ∀ i : Fin w, Function.Injective (commit i))
    (A A' : List Entry) (hPruned : A'.length < A.length) :
    (∀ K : Finset (Fin w), K.card < w →
      ∃ i : Fin w, i ∉ K ∧ commit i A' ≠ commit i A) ∧
    (∀ K : Finset (Fin w), K = Finset.univ →
      ¬ ∃ i : Fin w, i ∉ K) := by
  constructor
  · intro K hK
    have hExistsHonest : ∃ i : Fin w, i ∉ K := by
      by_contra hAllIn
      push Not at hAllIn
      have hSub : (Finset.univ : Finset (Fin w)) ⊆ K := fun i _ => hAllIn i
      have hCardLe : (Finset.univ : Finset (Fin w)).card ≤ K.card :=
        Finset.card_le_card hSub
      simp only [Finset.card_fin] at hCardLe
      omega
    rcases hExistsHonest with ⟨i, hi⟩
    exact ⟨i, hi, commit_detects_archive_pruning (commit i) (hBind i) A A' hPruned⟩
  · intro K hUniv
    rintro ⟨i, hi⟩
    rw [hUniv] at hi
    exact hi (Finset.mem_univ i)

/-- **Phase VII Theorem (Multi-Witness Coalition-Collusion Threshold Under Pointwise Non-Collision):**
    Removes the impossible global `Function.Injective (commit i)` premise from Theorem 31:
    assuming ONLY the pointwise non-collision hypothesis
    `∀ i : Fin w, LocalSecondPreimageResistant (commit i) A` (`PointwiseNonCollidingWith`)
    at the specific committed archive `A` (which is satisfiable by finite-digest maps and
    computationally plausible under SHA-256, rather than formally proved as a hash-family
    property), any colluding coalition `K` of size `|K| < w` leaves at least one honest
    witness `i ∉ K` that detects any strict archive pruning `A'.length < A.length`
    (`commit i A' ≠ commit i A`), whereas full capture `K = Finset.univ` (`|K| = w`)
    eliminates every honest witness. -/
theorem multi_witness_commit_collusion_under_pointwise_noncollision
    {Entry : Type u} {Hash : Type v}
    (w : ℕ) (commit : Fin w → List Entry → Hash)
    (A : List Entry)
    (hNonColl : ∀ i : Fin w, LocalSecondPreimageResistant (commit i) A)
    (A' : List Entry) (hPruned : A'.length < A.length) :
    (∀ K : Finset (Fin w), K.card < w →
      ∃ i : Fin w, i ∉ K ∧ commit i A' ≠ commit i A) ∧
    (∀ K : Finset (Fin w), K = Finset.univ →
      ¬ ∃ i : Fin w, i ∉ K) := by
  have hNe : A' ≠ A := by
    intro hEq
    rw [hEq] at hPruned
    exact Nat.lt_irrefl _ hPruned
  constructor
  · intro K hK
    have hExistsHonest : ∃ i : Fin w, i ∉ K := by
      by_contra hAllIn
      push Not at hAllIn
      have hSub : (Finset.univ : Finset (Fin w)) ⊆ K := fun i _ => hAllIn i
      have hCardLe : (Finset.univ : Finset (Fin w)).card ≤ K.card :=
        Finset.card_le_card hSub
      simp only [Finset.card_fin] at hCardLe
      omega
    rcases hExistsHonest with ⟨i, hi⟩
    exact ⟨i, hi, hNonColl i A' hNe⟩
  · intro K hUniv
    rintro ⟨i, hi⟩
    rw [hUniv] at hi
    exact hi (Finset.mem_univ i)

end CryptographicEquilibriumAndWitnessCollusion

end Noetarium.Social.HumanistGovernance
