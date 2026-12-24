/-!
# Noetarium.CFSEOS.CausalSiteVolume

Machine-checked (`F2`, zero-`sorry`, standard axioms only, pure `Init`) formalization of
**Background-Independent Causal Sites, Past-Cone Co-Presence, and Foliation-Invariant
Causal-Volume Complexity**:

1. **Finite Background-Independent Causal Sites (Christensen--Crane Axioms):**
   - Abstract causal-site axioms `(R, ⊆, ≺)` pairing partial-order containment `⊆` with
     irreflexive, transitive strict causal precedence `≺` and monotone compatibility
     (`A ⊆ B ≺ C → A ≺ C` and `A ≺ B ⊆ C → A ≺ C`).
   - Derived asymmetry, superset non-precedence (`B ⊆ A → ¬ A ≺ B`), and constructive
     lifting of any finite strict causal poset `(Fin n, lt)` to its nonempty-region
     causal site via constructive existence of maximal elements, together with the
     universal Christensen--Crane cutting property.

2. **Past-Cone Co-Presence, Causal Diamonds, and Spacelike Commutation:**
   - Monotonicity and downward closure of closed past cones `J⁻(x)`.
   - Causal convexity of Alexandrov causal diamonds `J⁺(x) ∩ J⁻(y)`.
   - Exact prefix-inclusion of strict past cones under every valid causal linearization
     and preservation of validity under adjacent concurrent (spacelike) swaps.

3. **Mazurkiewicz Trace Equivalence and Foliation-Invariant Semantics:**
   - Constructive proof that ANY two valid causal linearizations of a finite causal site
     are Mazurkiewicz trace-equivalent (connected by adjacent concurrent swaps).
   - **Foliation-Invariant Terminal Semantics Theorem:** under Einstein/Mazurkiewicz
     locality (concurrent event operators commute), every valid external global-clock
     linearization produces the identical terminal state.
   - Exact invariance of localized past-cone observables across global foliations,
     contrasted with a constructive counterexample showing unlatched forward-clock
     streaming reducers break foliation invariance on a 4-event causal diamond.

4. **Causal-Volume Complexity, Dilworth/Mirsky Sandwich Bounds, and Foliation Distortion:**
   - Exact conservation identity `∑_t w_t = V(P)` and **Foliation-Induced Distortion
     Identity** `k · W(F) = V(P) + Padding(F)`, proving synchronous barrier padding is
     strictly nonnegative and vanishes iff the foliation is perfectly uniform.
   - Constructive Mirsky height-foliation theorem (`height(x)` partitions `P` into
     `D(P)` antichains) yielding the general **Causal-Volume Sandwich Inequalities**
     `D(P) ≤ V(P) ≤ D(P) · W(P)` for every finite causal site.
   - **Unbounded Foliation-Distortion Family `BurstSite(m)`:** proves constructively that
     a single causal site of volume `2m` admits contrasting `(Time, PeakSpace)` foliation
     profiles (`(m+1, m)` with quadratic grid area `m(m+1)` and padding `m² - m` versus
     `(2m, 1)` sequential depth doubling) while leaving `V(P)`, `D(P)`, `W(P)`, and
     terminal semantics strictly invariant.

5. **Plurimetric Separation, Lamport Flattening Distortion, and Past-Cone Exactness:**
   - Verification that symmetric Lorentzian light cones induce causal sites.
   - Constructive finite separation witness proving asymmetric plurimetric institutional
     causal sites satisfy every pre-metric causal-site axiom yet admit NO symmetric
     uniform-speed Lorentzian coordinate embedding.
   - Soundness and mandatory false-ordering injection of scalar Lamport clocks on every
     concurrent pair, contrasted with the **Exact Closed-Past-Cone Isomorphism**
     `x ≺ y ↔ J⁻(x) ⊂ J⁻(y)` achieving zero false causal orderings.
   - Closure of causal sites under channel intersection versus a finite causal-cycle
     paradox under naive union of conflicting multi-jurisdictional clocks.
-/

namespace Noetarium.CFSEOS.CausalSiteVolume

/-! ## Section 1: Background-Independent Causal Sites & Region Lifting -/

section CausalSiteAxioms

/-- Abstract background-independent causal site `(R, sub, prec)` inspired by
    Christensen and Crane (2005): containment `sub` is a partial order, strict causal
    precedence `prec` is irreflexive and transitive, and the two relations obey left
    and right monotone compatibility (`A ⊆ B ≺ C → A ≺ C` and `A ≺ B ⊆ C → A ≺ C`). -/
structure CausalSite (R : Type) where
  sub  : R → R → Prop
  prec : R → R → Prop
  sub_refl     : ∀ a, sub a a
  sub_antisymm : ∀ {a b}, sub a b → sub b a → a = b
  sub_trans    : ∀ {a b c}, sub a b → sub b c → sub a c
  prec_irrefl  : ∀ a, ¬ prec a a
  prec_trans   : ∀ {a b c}, prec a b → prec b c → prec a c
  prec_of_sub_prec : ∀ {a b c}, sub a b → prec b c → prec a c
  prec_of_prec_sub : ∀ {a b c}, prec a b → sub b c → prec a c

/-- **Theorem 1.1 (Asymmetry of Strict Causal Precedence):**
    In every causal site, `a ≺ b` implies `¬ (b ≺ a)`. -/
theorem causalSite_prec_asymm {R : Type} (S : CausalSite R) {a b : R}
    (hab : S.prec a b) : ¬ S.prec b a := by
  intro hba
  exact S.prec_irrefl a (S.prec_trans hab hba)

/-- **Theorem 1.2 (Superset Non-Precedence):**
    No region in a causal site can strictly causally precede any of its own subregions:
    `b ⊆ a → ¬ (a ≺ b)`. -/
theorem causalSite_no_prec_of_superset {R : Type} (S : CausalSite R) {a b : R}
    (hba : S.sub b a) : ¬ S.prec a b := by
  intro hab
  exact S.prec_irrefl a (S.prec_of_prec_sub hab hba)

/-- A finite strict causal event poset on `Fin n` with a Boolean decision procedure `lt`
    satisfying irreflexivity and transitivity. -/
structure FiniteCausalPoset (n : Nat) where
  lt        : Fin n → Fin n → Bool
  lt_irrefl : ∀ x : Fin n, lt x x = false
  lt_trans  : ∀ {x y z : Fin n}, lt x y = true → lt y z = true → lt x z = true

/-- **Theorem 1.3 (Asymmetry of Finite Causal Event Posets):** -/
theorem fcp_lt_asymm {n : Nat} (P : FiniteCausalPoset n) {x y : Fin n}
    (hxy : P.lt x y = true) : P.lt y x = false := by
  cases hyx : P.lt y x
  · rfl
  · have hxx := P.lt_trans hxy hyx
    rw [P.lt_irrefl x] at hxx
    exact Bool.noConfusion hxx

/-- **Theorem 1.4 (Singleton Event Causal Site Embedding):**
    Every finite causal event poset `(Fin n, lt)` embeds directly as an atomic causal
    site with equality as containment and `P.lt · · = true` as strict precedence. -/
def eventCausalSite {n : Nat} (P : FiniteCausalPoset n) : CausalSite (Fin n) where
  sub := Eq
  prec := fun x y => P.lt x y = true
  sub_refl := fun _ => rfl
  sub_antisymm := fun h _ => h
  sub_trans := fun h1 h2 => h1.trans h2
  prec_irrefl := fun x h => by rw [P.lt_irrefl x] at h; exact Bool.noConfusion h
  prec_trans := fun h1 h2 => P.lt_trans h1 h2
  prec_of_sub_prec := fun h1 h2 => h1 ▸ h2
  prec_of_prec_sub := fun h1 h2 => h2 ▸ h1

/-- Region inclusion on finite event lists representing discrete spacetime regions. -/
def regionSub {n : Nat} (A B : List (Fin n)) : Prop :=
  ∀ x, x ∈ A → x ∈ B

/-- Christensen--Crane region causal precedence: every event in `A` strictly precedes
    at least one event in `B` (`A ⊆ I⁻(B)`). -/
def regionPrec {n : Nat} (P : FiniteCausalPoset n) (A B : List (Fin n)) : Prop :=
  ∀ a, a ∈ A → ∃ b, b ∈ B ∧ P.lt a b = true

/-- Helper: every nonempty finite list of events in a strict poset possesses a
    causally maximal element (an element with no strict future inside the list). -/
theorem exists_maximal_in_list {n : Nat} (P : FiniteCausalPoset n) :
    ∀ (L : List (Fin n)), L ≠ [] → ∃ m, m ∈ L ∧ ∀ y, y ∈ L → P.lt m y = false := by
  intro L
  induction L with
  | nil =>
      intro hne
      exact absurd rfl hne
  | cons a rest ih =>
      intro _
      cases rest with
      | nil =>
          refine ⟨a, List.Mem.head _, ?_⟩
          intro y hy
          cases hy with
          | head => exact P.lt_irrefl a
          | tail _ hmem => cases hmem
      | cons b rest' =>
          have hne : (b :: rest') ≠ [] := List.cons_ne_nil b rest'
          obtain ⟨m, hm_in, hm_max⟩ := ih hne
          cases hma : P.lt m a
          · refine ⟨m, List.Mem.tail a hm_in, ?_⟩
            intro y hy
            cases hy with
            | head => exact hma
            | tail _ hy' => exact hm_max y hy'
          · refine ⟨a, List.Mem.head _, ?_⟩
            intro y hy
            cases hy with
            | head => exact P.lt_irrefl a
            | tail _ hy' =>
                cases hay : P.lt a y
                · rfl
                · have hmy := P.lt_trans hma hay
                  have hfalse := hm_max y hy'
                  rw [hfalse] at hmy
                  exact Bool.noConfusion hmy

/-- **Theorem 1.5 (Nonempty Region Causal-Site Verification):**
    For EVERY finite causal event poset `P`, region containment `regionSub` and
    Christensen--Crane region precedence `regionPrec P` over nonempty event regions
    satisfy reflexivity and transitivity of containment, strict irreflexivity and
    transitivity of precedence, and both monotone cutting-compatibility axioms. -/
theorem region_causal_site_axioms {n : Nat} (P : FiniteCausalPoset n) :
    (∀ A : List (Fin n), regionSub A A) ∧
    (∀ A B C : List (Fin n), regionSub A B → regionSub B C → regionSub A C) ∧
    (∀ A : List (Fin n), A ≠ [] → ¬ regionPrec P A A) ∧
    (∀ A B C : List (Fin n), regionPrec P A B → regionPrec P B C → regionPrec P A C) ∧
    (∀ A B C : List (Fin n), regionSub A B → regionPrec P B C → regionPrec P A C) ∧
    (∀ A B C : List (Fin n), regionPrec P A B → regionSub B C → regionPrec P A C) := by
  refine ⟨fun _ _ h => h,
          fun _ _ _ h1 h2 x hx => h2 x (h1 x hx),
          ?_, ?_, ?_, ?_⟩
  · intro A hne hprec
    obtain ⟨m, hm_in, hm_max⟩ := exists_maximal_in_list P A hne
    obtain ⟨y, hy_in, hmy⟩ := hprec m hm_in
    have hfalse := hm_max y hy_in
    rw [hfalse] at hmy
    exact Bool.noConfusion hmy
  · intro A B C hab hbc a ha
    obtain ⟨b, hb, hlt1⟩ := hab a ha
    obtain ⟨c, hc, hlt2⟩ := hbc b hb
    exact ⟨c, hc, P.lt_trans hlt1 hlt2⟩
  · intro A B C hab hbc a ha
    exact hbc a (hab a ha)
  · intro A B C hab hbc a ha
    obtain ⟨b, hb, hlt⟩ := hab a ha
    exact ⟨b, hbc b hb, hlt⟩

/-- Constructive Christensen--Crane causal cut `cut(A, B) = { a ∈ A | ∃ b ∈ B, a ≺ b }`. -/
def regionCut {n : Nat} (P : FiniteCausalPoset n) (A B : List (Fin n)) : List (Fin n) :=
  A.filter (fun a => B.any (fun b => P.lt a b))

/-- **Theorem 1.6 (Universal Property of the Christensen--Crane Causal Cut):**
    For any regions `A, B` and any subregion `C ⊆ A`, `C ≺ B` holds if and only if
    `C ⊆ regionCut P A B`. In particular, `regionCut P A B` is the unique maximal
    subregion of `A` causally preceding `B`. -/
theorem region_cut_universal {n : Nat} (P : FiniteCausalPoset n)
    (A B C : List (Fin n)) (hCA : regionSub C A) :
    regionPrec P C B ↔ regionSub C (regionCut P A B) := by
  constructor
  · intro hprec x hxC
    have hxA : x ∈ A := hCA x hxC
    obtain ⟨b, hbB, hxb⟩ := hprec x hxC
    unfold regionCut
    rw [List.mem_filter]
    refine ⟨hxA, ?_⟩
    rw [List.any_eq_true]
    exact ⟨b, hbB, hxb⟩
  · intro hsub x hxC
    have hxCut := hsub x hxC
    unfold regionCut at hxCut
    rw [List.mem_filter] at hxCut
    rw [List.any_eq_true] at hxCut
    exact hxCut.2

/-- 2-event strict causal chain `0 ≺ 1`. -/
def chain2Poset : FiniteCausalPoset 2 where
  lt := fun x y => decide (x.val < y.val)
  lt_irrefl := fun x => by simp
  lt_trans := fun {x y z} hxy hyz => by
    simp only [decide_eq_true_eq] at hxy hyz ⊢
    omega

/-- **Theorem 1.7 (Proper Sub-History Precedence Compatibility Witness):**
    Unlike universal all-pairs precedence, Christensen--Crane region precedence
    genuinely permits a proper early sub-history `A ⊂ B` to satisfy `A ≺ B` while
    forbidding `B ≺ A`. Witnessed on the 2-event causal chain `0 ≺ 1`. -/
theorem proper_subhistory_precedence_witness :
    let A : List (Fin 2) := [⟨0, by decide⟩]
    let B : List (Fin 2) := [⟨0, by decide⟩, ⟨1, by decide⟩]
    regionSub A B ∧ regionPrec chain2Poset A B ∧ ¬ regionPrec chain2Poset B A := by
  dsimp only
  refine ⟨?_, ?_, ?_⟩
  · intro x hx
    cases hx with
    | head => exact List.Mem.head _
    | tail _ h => cases h
  · intro a ha
    cases ha with
    | head =>
        refine ⟨⟨1, by decide⟩, List.Mem.tail _ (List.Mem.head _), by decide⟩
    | tail _ h => cases h
  · intro hba
    obtain ⟨b, hb, h1b⟩ := hba ⟨1, by decide⟩ (List.Mem.tail _ (List.Mem.head _))
    cases hb with
    | head => exact Bool.noConfusion h1b
    | tail _ h => cases h

end CausalSiteAxioms

/-! ## Section 2: Past-Cone Co-Presence, Causal Diamonds & Spacelike Commutation -/

section PastConeAndDiamonds

/-- Strict causal past cone `I⁻(x) = { y | y ≺ x }`. -/
def inStrictPast {n : Nat} (P : FiniteCausalPoset n) (x y : Fin n) : Prop :=
  P.lt y x = true

/-- Closed causal past cone `J⁻(x) = { y | y = x ∨ y ≺ x }` (the co-presence horizon
    of an observer located at reception event `x`). -/
def inPastCone {n : Nat} (P : FiniteCausalPoset n) (x y : Fin n) : Prop :=
  y = x ∨ P.lt y x = true

/-- Closed causal future cone `J⁺(x) = { y | x = y ∨ x ≺ y }`. -/
def inFutureCone {n : Nat} (P : FiniteCausalPoset n) (x y : Fin n) : Prop :=
  x = y ∨ P.lt x y = true

/-- Alexandrov causal diamond `D(x, y) = J⁺(x) ∩ J⁻(y)`. -/
def inCausalDiamond {n : Nat} (P : FiniteCausalPoset n) (x y z : Fin n) : Prop :=
  inFutureCone P x z ∧ inPastCone P y z

/-- Spacelike concurrency relation: `a ∥ b` iff `a ≠ b`, `¬ (a ≺ b)`, and `¬ (b ≺ a)`. -/
def concurrent {n : Nat} (P : FiniteCausalPoset n) (a b : Fin n) : Prop :=
  a ≠ b ∧ P.lt a b = false ∧ P.lt b a = false

theorem concurrent_symm {n : Nat} {P : FiniteCausalPoset n} {a b : Fin n}
    (h : concurrent P a b) : concurrent P b a :=
  ⟨Ne.symm h.1, h.2.2, h.2.1⟩

/-- **Theorem 2.1 (Strict Monotonicity of Past Cones):**
    Whenever `x ≺ y`, the closed past cone of `x` is a STRICT subset of the closed
    past cone of `y`: `J⁻(x) ⊆ J⁻(y)` and `y ∈ J⁻(y) \ J⁻(x)`. -/
theorem pastCone_strict_monotone {n : Nat} (P : FiniteCausalPoset n) {x y : Fin n}
    (hxy : P.lt x y = true) :
    (∀ z, inPastCone P x z → inPastCone P y z) ∧
    inPastCone P y y ∧
    ¬ inPastCone P x y := by
  refine ⟨?_, Or.inl rfl, ?_⟩
  · intro z hz
    cases hz with
    | inl hzx => exact Or.inr (hzx ▸ hxy)
    | inr hzx => exact Or.inr (P.lt_trans hzx hxy)
  · intro hyx
    cases hyx with
    | inl h =>
        subst h
        rw [P.lt_irrefl y] at hxy
        exact Bool.noConfusion hxy
    | inr h =>
        have hfalse := fcp_lt_asymm P hxy
        rw [hfalse] at h
        exact Bool.noConfusion h

/-- **Theorem 2.2 (Downward Closure of Past Cones):**
    If `z ∈ J⁻(x)` and `w ≺ z`, then `w ∈ J⁻(x)`. -/
theorem pastCone_downward_closed {n : Nat} (P : FiniteCausalPoset n) {x z w : Fin n}
    (hz : inPastCone P x z) (hwz : P.lt w z = true) : inPastCone P x w := by
  cases hz with
  | inl hzx => exact Or.inr (hzx ▸ hwz)
  | inr hzx => exact Or.inr (P.lt_trans hwz hzx)

/-- **Theorem 2.3 (Causal Convexity of Alexandrov Causal Diamonds):**
    Every event `c` lying causally between two events `a, b ∈ J⁺(x) ∩ J⁻(y)` belongs
    to the same causal diamond `J⁺(x) ∩ J⁻(y)`. -/
theorem causalDiamond_convex {n : Nat} (P : FiniteCausalPoset n) {x y a b c : Fin n}
    (ha : inCausalDiamond P x y a) (hb : inCausalDiamond P x y b)
    (hac : P.lt a c = true) (hcb : P.lt c b = true) :
    inCausalDiamond P x y c := by
  constructor
  · cases ha.1 with
    | inl hxa => exact Or.inr (hxa ▸ hac)
    | inr hxa => exact Or.inr (P.lt_trans hxa hac)
  · cases hb.2 with
    | inl hby => exact Or.inr (hby ▸ hcb)
    | inr hby => exact Or.inr (P.lt_trans hcb hby)

/-- A list `l : List (Fin n)` respects the causal order `P` (no event appears before
    any element of its strict causal past). -/
inductive RespectsOrder {n : Nat} (P : FiniteCausalPoset n) : List (Fin n) → Prop where
  | nil : RespectsOrder P []
  | cons {a : Fin n} {rest : List (Fin n)} :
      (∀ b, b ∈ rest → P.lt b a = false) →
      RespectsOrder P rest →
      RespectsOrder P (a :: rest)

/-- A valid global causal linearization (topological schedule) of a finite causal site `P`
    is a duplicate-free list containing every event of `Fin n` in an order respecting `P`. -/
structure ValidLinearization {n : Nat} (P : FiniteCausalPoset n) (l : List (Fin n)) : Prop where
  nodup    : l.Nodup
  complete : ∀ x : Fin n, x ∈ l
  respects : RespectsOrder P l

theorem respectsOrder_append_iff {n : Nat} (P : FiniteCausalPoset n)
    (l1 l2 : List (Fin n)) :
    RespectsOrder P (l1 ++ l2) ↔
      RespectsOrder P l1 ∧ RespectsOrder P l2 ∧
      (∀ a, a ∈ l1 → ∀ b, b ∈ l2 → P.lt b a = false) := by
  induction l1 with
  | nil =>
      constructor
      · intro h
        exact ⟨RespectsOrder.nil, h, fun _ ha => by cases ha⟩
      · intro ⟨_, h2, _⟩
        exact h2
  | cons hd xs ih =>
      constructor
      · intro h
        cases h with
        | cons hhead htail =>
            have ⟨h1, h2, hcross⟩ := ih.mp htail
            refine ⟨RespectsOrder.cons (fun b hb => hhead b (List.mem_append_left l2 hb)) h1,
                    h2, ?_⟩
            intro a ha b hb
            cases ha with
            | head => exact hhead b (List.mem_append_right xs hb)
            | tail _ hxs => exact hcross a hxs b hb
      · intro ⟨h1, h2, hcross⟩
        cases h1 with
        | cons hhead hxs =>
            refine RespectsOrder.cons ?_ (ih.mpr ⟨hxs, h2, fun a ha => hcross a (List.Mem.tail hd ha)⟩)
            intro b hb
            rcases List.mem_append.mp hb with hb1 | hb2
            · exact hhead b hb1
            · exact hcross hd (List.Mem.head xs) b hb2

/-- **Theorem 2.4 (Past-Cone Prefix Invariance Under Every Linearization):**
    For EVERY valid causal linearization `l = pre ++ [x] ++ post` of `P`, every event
    in the strict causal past cone `I⁻(x)` MUST already occur in the prefix `pre`. -/
theorem pastCone_prefix_invariance {n : Nat} (P : FiniteCausalPoset n)
    (pre post : List (Fin n)) (x : Fin n)
    (hlin : ValidLinearization P (pre ++ [x] ++ post)) :
    ∀ y, inStrictPast P x y → y ∈ pre := by
  intro y hyx
  have hmem : y ∈ pre ++ [x] ++ post := hlin.complete y
  have hresp := hlin.respects
  rw [List.append_assoc] at hresp hmem
  have ⟨_, htail, _⟩ := (respectsOrder_append_iff P pre (x :: post)).mp hresp
  cases htail with
  | cons hno_after _ =>
      rcases List.mem_append.mp hmem with hy_pre | hy_xpost
      · exact hy_pre
      · cases hy_xpost with
        | head =>
            unfold inStrictPast at hyx
            rw [P.lt_irrefl x] at hyx
            exact Bool.noConfusion hyx
        | tail _ hy_post =>
            have hfalse := hno_after y hy_post
            unfold inStrictPast at hyx
            rw [hfalse] at hyx
            exact Bool.noConfusion hyx

/-- **Theorem 2.5 (Spacelike Swap Preserves Causal Linearization Validity):**
    Swapping any two adjacent spacelike-concurrent events `a, b` inside a valid
    linearization produces another valid linearization of the same causal site. -/
theorem spacelike_swap_preserves_valid {n : Nat} (P : FiniteCausalPoset n)
    (l1 l2 : List (Fin n)) (a b : Fin n)
    (hconc : concurrent P a b)
    (hvalid : ValidLinearization P (l1 ++ [a, b] ++ l2)) :
    ValidLinearization P (l1 ++ [b, a] ++ l2) := by
  have hresp := hvalid.respects
  rw [List.append_assoc] at hresp
  have ⟨h1, hab2, hcross1⟩ := (respectsOrder_append_iff P l1 (a :: b :: l2)).mp hresp
  cases hab2 with
  | cons ha_all hb2 =>
      cases hb2 with
      | cons hb_all h2 =>
          have hresp' : RespectsOrder P (l1 ++ [b, a] ++ l2) := by
            rw [List.append_assoc]
            refine (respectsOrder_append_iff P l1 (b :: a :: l2)).mpr ⟨h1, ?_, ?_⟩
            · refine RespectsOrder.cons ?_ (RespectsOrder.cons ?_ h2)
              · intro z hz
                cases hz with
                | head => exact hconc.2.1
                | tail _ hz2 => exact hb_all z hz2
              · intro z hz2
                exact ha_all z (List.Mem.tail b hz2)
            · intro u hu v hv
              cases hv with
              | head => exact hcross1 u hu b (List.Mem.tail a (List.Mem.head l2))
              | tail _ hv' =>
                  cases hv' with
                  | head => exact hcross1 u hu a (List.Mem.head (b :: l2))
                  | tail _ hv2 => exact hcross1 u hu v (List.Mem.tail a (List.Mem.tail b hv2))
          have hcomp' : ∀ x : Fin n, x ∈ l1 ++ [b, a] ++ l2 := by
            intro x
            have hx := hvalid.complete x
            rw [List.append_assoc] at hx ⊢
            rcases List.mem_append.mp hx with hx1 | hxrest
            · exact List.mem_append_left _ hx1
            · apply List.mem_append_right
              cases hxrest with
              | head => exact List.Mem.tail b (List.Mem.head l2)
              | tail _ hxrest' =>
                  cases hxrest' with
                  | head => exact List.Mem.head (a :: l2)
                  | tail _ hx2 => exact List.Mem.tail b (List.Mem.tail a hx2)
          have hnodup' : (l1 ++ [b, a] ++ l2).Nodup := by
            have hnd := hvalid.nodup
            rw [List.append_assoc] at hnd ⊢
            rw [List.nodup_append] at hnd ⊢
            obtain ⟨hnd1, hndab2, hdisj⟩ := hnd
            cases hndab2 with
            | cons ha_not_b2 hndb2 =>
                cases hndb2 with
                | cons hb_not_2 hnd2 =>
                    refine ⟨hnd1, ?_, ?_⟩
                    · refine List.Pairwise.cons ?_ (List.Pairwise.cons ?_ hnd2)
                      · intro z hz
                        cases hz with
                        | head => exact Ne.symm hconc.1
                        | tail _ hz2 => exact hb_not_2 z hz2
                      · intro z hz2
                        exact ha_not_b2 z (List.Mem.tail b hz2)
                    · intro u hu v hv
                      cases hv with
                      | head => exact hdisj u hu b (List.Mem.tail a (List.Mem.head l2))
                      | tail _ hv' =>
                          cases hv' with
                          | head => exact hdisj u hu a (List.Mem.head (b :: l2))
                          | tail _ hv2 => exact hdisj u hu v (List.Mem.tail a (List.Mem.tail b hv2))
          exact ⟨hnodup', hcomp', hresp'⟩

end PastConeAndDiamonds

/-! ## Section 3: Mazurkiewicz Trace Equivalence & Foliation-Invariant Semantics -/

section MazurkiewiczFoliationInvariance

/-- Mazurkiewicz trace equivalence on event schedules of `P`: reflexive, symmetric,
    transitive closure of swapping adjacent spacelike-concurrent events. -/
inductive TraceEquiv {n : Nat} (P : FiniteCausalPoset n) :
    List (Fin n) → List (Fin n) → Prop where
  | refl (l : List (Fin n)) : TraceEquiv P l l
  | swap (l1 l2 : List (Fin n)) (a b : Fin n) :
      concurrent P a b →
      TraceEquiv P (l1 ++ [a, b] ++ l2) (l1 ++ [b, a] ++ l2)
  | symm {l1 l2 : List (Fin n)} : TraceEquiv P l1 l2 → TraceEquiv P l2 l1
  | trans {l1 l2 l3 : List (Fin n)} :
      TraceEquiv P l1 l2 → TraceEquiv P l2 l3 → TraceEquiv P l1 l3

theorem traceEquiv_cons {n : Nat} {P : FiniteCausalPoset n} (x : Fin n)
    {l1 l2 : List (Fin n)} (h : TraceEquiv P l1 l2) :
    TraceEquiv P (x :: l1) (x :: l2) := by
  induction h with
  | refl l => exact TraceEquiv.refl (x :: l)
  | swap u v a b hconc =>
      simpa only [List.cons_append] using TraceEquiv.swap (x :: u) v a b hconc
  | symm _ ih => exact TraceEquiv.symm ih
  | trans _ _ ih1 ih2 => exact TraceEquiv.trans ih1 ih2

/-- Execute a local transition kernel `step : Fin n → St → St` along a schedule `l`. -/
def execSchedule {n : Nat} {St : Type} (step : Fin n → St → St) :
    List (Fin n) → St → St
  | [], s => s
  | e :: rest, s => execSchedule step rest (step e s)

theorem execSchedule_append {n : Nat} {St : Type} (step : Fin n → St → St)
    (l1 l2 : List (Fin n)) (s : St) :
    execSchedule step (l1 ++ l2) s = execSchedule step l2 (execSchedule step l1 s) := by
  induction l1 generalizing s with
  | nil => rfl
  | cons e rest ih => exact ih (step e s)

/-- Einstein / Mazurkiewicz locality condition: spacelike-concurrent events act via
    commuting operators on the state space `St`. -/
def EinsteinLocal {n : Nat} {St : Type} (P : FiniteCausalPoset n)
    (step : Fin n → St → St) : Prop :=
  ∀ a b : Fin n, concurrent P a b → ∀ s : St, step b (step a s) = step a (step b s)

/-- **Theorem 3.1 (Mazurkiewicz Trace-Equivalence Operational Invariance):**
    Under Einstein locality, any two trace-equivalent schedules yield the exact same
    terminal state from every initial state `s₀`. -/
theorem mazurkiewicz_trace_invariance {n : Nat} {St : Type}
    (P : FiniteCausalPoset n) (step : Fin n → St → St)
    (hloc : EinsteinLocal P step) {l1 l2 : List (Fin n)}
    (htr : TraceEquiv P l1 l2) (s0 : St) :
    execSchedule step l1 s0 = execSchedule step l2 s0 := by
  induction htr generalizing s0 with
  | refl _ => rfl
  | swap u v a b hconc =>
      simp only [List.append_assoc, execSchedule_append, execSchedule]
      rw [hloc a b hconc (execSchedule step u s0)]
  | symm _ ih => exact (ih s0).symm
  | trans _ _ ih1 ih2 => exact (ih1 s0).trans (ih2 s0)

/-- Helper lemma: bubbling an event `a` to the front past a prefix `pre` of events
    all concurrent with `a` is a valid Mazurkiewicz trace equivalence. -/
theorem traceEquiv_bubble_front {n : Nat} (P : FiniteCausalPoset n)
    (pre post : List (Fin n)) (a : Fin n)
    (hconc : ∀ x, x ∈ pre → concurrent P x a) :
    TraceEquiv P (pre ++ a :: post) (a :: (pre ++ post)) := by
  induction pre with
  | nil => exact TraceEquiv.refl (a :: post)
  | cons x xs ih =>
      have hxa : concurrent P x a := hconc x (List.Mem.head xs)
      have hxs : ∀ y, y ∈ xs → concurrent P y a := fun y hy => hconc y (List.Mem.tail x hy)
      have step1 : TraceEquiv P (x :: (xs ++ a :: post)) (x :: (a :: (xs ++ post))) :=
        traceEquiv_cons x (ih hxs)
      have step2 : TraceEquiv P (x :: a :: (xs ++ post)) (a :: x :: (xs ++ post)) := by
        simpa only [List.nil_append, List.cons_append] using
          TraceEquiv.swap [] (xs ++ post) x a hxa
      exact TraceEquiv.trans step1 step2

/-- Helper lemma: deleting an element `a` from a duplicate-free list that respects `P`
    yields a duplicate-free list respecting `P`. -/
theorem respectsOrder_erase_middle {n : Nat} (P : FiniteCausalPoset n)
    (pre post : List (Fin n)) (a : Fin n)
    (hresp : RespectsOrder P (pre ++ a :: post)) :
    RespectsOrder P (pre ++ post) := by
  have ⟨h1, hapost, hcross⟩ := (respectsOrder_append_iff P pre (a :: post)).mp hresp
  cases hapost with
  | cons _ h2 =>
      exact (respectsOrder_append_iff P pre post).mpr
        ⟨h1, h2, fun u hu v hv => hcross u hu v (List.Mem.tail a hv)⟩

theorem nodup_erase_middle {α : Type} (pre post : List α) (a : α)
    (hnd : (pre ++ a :: post).Nodup) :
    (pre ++ post).Nodup := by
  rw [List.nodup_append] at hnd ⊢
  obtain ⟨h1, ha2, hdisj⟩ := hnd
  cases ha2 with
  | cons _ h2 =>
      exact ⟨h1, h2, fun u hu v hv => hdisj u hu v (List.Mem.tail a hv)⟩

/-- Helper lemma: constructive induction showing ANY two duplicate-free, order-respecting
    lists with identical element sets are Mazurkiewicz trace-equivalent. -/
theorem traceEquiv_of_same_elements {n : Nat} (P : FiniteCausalPoset n) :
    ∀ (k : Nat) (l1 l2 : List (Fin n)),
      l1.length = k →
      l1.Nodup → l2.Nodup →
      RespectsOrder P l1 → RespectsOrder P l2 →
      (∀ x, x ∈ l1 ↔ x ∈ l2) →
      TraceEquiv P l1 l2 := by
  intro k
  induction k with
  | zero =>
      intro l1 l2 hlen _ _ _ _ hsame
      cases l1 with
      | nil =>
          cases l2 with
          | nil => exact TraceEquiv.refl []
          | cons b _ =>
              have hb : b ∈ ([] : List (Fin n)) := (hsame b).mpr (List.Mem.head _)
              cases hb
      | cons _ _ => cases hlen
  | succ k' ih =>
      intro l1 l2 hlen hnd1 hnd2 hr1 hr2 hsame
      cases l1 with
      | nil => cases hlen
      | cons a t1 =>
          simp only [List.length_cons, Nat.add_right_cancel_iff] at hlen
          cases hnd1 with
          | cons ha_not_t1 hndt1 =>
              cases hr1 with
              | cons ha_min hrt1 =>
                  have ha_in_l2 : a ∈ l2 := (hsame a).mp (List.Mem.head t1)
                  obtain ⟨pre, post, hl2_eq⟩ := List.append_of_mem ha_in_l2
                  subst hl2_eq
                  have hconc_pre : ∀ x, x ∈ pre → concurrent P x a := by
                    intro x hx_pre
                    have hnd_app := List.nodup_append.mp hnd2
                    have hxa_ne : x ≠ a := hnd_app.2.2 x hx_pre a (List.Mem.head post)
                    have hx_in_l1 : x ∈ a :: t1 :=
                      (hsame x).mpr (List.mem_append_left (a :: post) hx_pre)
                    have hx_in_t1 : x ∈ t1 := by
                      cases hx_in_l1 with
                      | head => exact absurd rfl hxa_ne
                      | tail _ h => exact h
                    have hlt_xa : P.lt x a = false := ha_min x hx_in_t1
                    have ⟨_, _, hcross⟩ :=
                      (respectsOrder_append_iff P pre (a :: post)).mp hr2
                    have hlt_ax : P.lt a x = false := hcross x hx_pre a (List.Mem.head post)
                    exact ⟨hxa_ne, hlt_xa, hlt_ax⟩
                  have hbubble : TraceEquiv P (pre ++ a :: post) (a :: (pre ++ post)) :=
                    traceEquiv_bubble_front P pre post a hconc_pre
                  have hnd_rem : (pre ++ post).Nodup := nodup_erase_middle pre post a hnd2
                  have hr_rem : RespectsOrder P (pre ++ post) :=
                    respectsOrder_erase_middle P pre post a hr2
                  have hsame_rem : ∀ y, y ∈ t1 ↔ y ∈ pre ++ post := by
                    intro y
                    have hnd_app := List.nodup_append.mp hnd2
                    constructor
                    · intro hyt1
                      have hya_ne : y ≠ a := fun h => by
                        subst h; exact ha_not_t1 y hyt1 rfl
                      have hy_l2 : y ∈ pre ++ a :: post := (hsame y).mp (List.Mem.tail a hyt1)
                      rcases List.mem_append.mp hy_l2 with hy1 | hy2
                      · exact List.mem_append_left post hy1
                      · cases hy2 with
                        | head => exact absurd rfl hya_ne
                        | tail _ hyp => exact List.mem_append_right pre hyp
                    · intro hyrem
                      have hya_ne : y ≠ a := by
                        intro hEq
                        subst hEq
                        rcases List.mem_append.mp hyrem with hy1 | hy2
                        · exact hnd_app.2.2 y hy1 y (List.Mem.head post) rfl
                        · cases hnd_app.2.1 with
                          | cons ha_not_post _ => exact ha_not_post y hy2 rfl
                      have hy_l2 : y ∈ pre ++ a :: post := by
                        rcases List.mem_append.mp hyrem with hy1 | hy2
                        · exact List.mem_append_left (a :: post) hy1
                        · exact List.mem_append_right pre (List.Mem.tail a hy2)
                      have hy_l1 : y ∈ a :: t1 := (hsame y).mpr hy_l2
                      cases hy_l1 with
                      | head => exact absurd rfl hya_ne
                      | tail _ hyt1 => exact hyt1
                  have htail_equiv : TraceEquiv P t1 (pre ++ post) :=
                    ih t1 (pre ++ post) hlen hndt1 hnd_rem hrt1 hr_rem hsame_rem
                  exact TraceEquiv.trans (traceEquiv_cons a htail_equiv) (TraceEquiv.symm hbubble)

/-- **Theorem 3.2 (Universal Mazurkiewicz Trace Equivalence of Causal Linearizations):**
    ANY two valid global causal linearizations `l1, l2` of the same finite causal site `P`
    are Mazurkiewicz trace-equivalent (connected by a finite chain of spacelike swaps). -/
theorem all_linearizations_trace_equiv {n : Nat} (P : FiniteCausalPoset n)
    {l1 l2 : List (Fin n)}
    (h1 : ValidLinearization P l1) (h2 : ValidLinearization P l2) :
    TraceEquiv P l1 l2 :=
  traceEquiv_of_same_elements P l1.length l1 l2 rfl h1.nodup h2.nodup
    h1.respects h2.respects (fun x => ⟨fun _ => h2.complete x, fun _ => h1.complete x⟩)

/-- **Theorem 3.3 (Foliation-Invariant Terminal Semantics Theorem):**
    Under Einstein locality, EVERY valid global clock linearization of a finite causal
    site `P` produces the exact same terminal state `execSchedule step l1 s0 = execSchedule step l2 s0`. -/
theorem foliation_invariant_terminal_semantics {n : Nat} {St : Type}
    (P : FiniteCausalPoset n) (step : Fin n → St → St)
    (hloc : EinsteinLocal P step) {l1 l2 : List (Fin n)}
    (h1 : ValidLinearization P l1) (h2 : ValidLinearization P l2) (s0 : St) :
    execSchedule step l1 s0 = execSchedule step l2 s0 :=
  mazurkiewicz_trace_invariance P step hloc (all_linearizations_trace_equiv P h1 h2) s0

/-- **Theorem 3.4 (Past-Cone Observable Foliation Invariance):**
    Any observable readout `obs : St → Out` evaluated on a causal-site semantics obeying
    Einstein locality yields the exact same value across every pair of valid global
    foliations, regardless of how events spacelike to `x` are ordered relative to `x`. -/
theorem pastCone_observable_foliation_invariant {n : Nat} {St Out : Type}
    (P : FiniteCausalPoset n) (step : Fin n → St → St) (obs : St → Out)
    (hloc : EinsteinLocal P step) {l1 l2 : List (Fin n)}
    (h1 : ValidLinearization P l1) (h2 : ValidLinearization P l2) (s0 : St) :
    obs (execSchedule step l1 s0) = obs (execSchedule step l2 s0) := by
  rw [foliation_invariant_terminal_semantics P step hloc h1 h2 s0]

/-- Concrete 4-event causal diamond: `0 ≺ 1`, `0 ≺ 2`, `1 ≺ 3`, `2 ≺ 3`, `0 ≺ 3`,
    with `1 ∥ 2` spacelike concurrent. -/
def diamond4Lt (x y : Fin 4) : Bool :=
  match x.val, y.val with
  | 0, 1 => true
  | 0, 2 => true
  | 0, 3 => true
  | 1, 3 => true
  | 2, 3 => true
  | _, _ => false

theorem diamond4Lt_irrefl : ∀ x : Fin 4, diamond4Lt x x = false := by decide
theorem diamond4Lt_trans : ∀ x y z : Fin 4,
    diamond4Lt x y = true → diamond4Lt y z = true → diamond4Lt x z = true := by decide

def diamond4Poset : FiniteCausalPoset 4 where
  lt := diamond4Lt
  lt_irrefl := diamond4Lt_irrefl
  lt_trans := fun {x y z} => diamond4Lt_trans x y z

def diamondLinA : List (Fin 4) := [⟨0, by decide⟩, ⟨1, by decide⟩, ⟨2, by decide⟩, ⟨3, by decide⟩]
def diamondLinB : List (Fin 4) := [⟨0, by decide⟩, ⟨2, by decide⟩, ⟨1, by decide⟩, ⟨3, by decide⟩]

/-- Non-commuting unlatched streaming clock update `s ↦ 2·s + tag(e)` (arrival-order sensitive). -/
def streamingStep (e : Fin 4) (s : Nat) : Nat :=
  2 * s + (e.val + 1)

theorem diamondLinA_complete : ∀ x : Fin 4, x ∈ diamondLinA := by decide
theorem diamondLinB_complete : ∀ x : Fin 4, x ∈ diamondLinB := by decide

/-- **Theorem 3.5 (Unlatched Streaming-Clock Foliation-Breaking Witness):**
    On the 4-event causal diamond, both `diamondLinA = [0,1,2,3]` and
    `diamondLinB = [0,2,1,3]` are valid causal linearizations (`1 ∥ 2`), yet the
    unlatched streaming forward-clock reducer `streamingStep` produces strictly
    divergent outputs (`26 ≠ 28`), witnessing schedule non-invariance whenever
    Einstein locality is violated. -/
theorem streaming_clock_noninvariance_witness :
    ValidLinearization diamond4Poset diamondLinA ∧
    ValidLinearization diamond4Poset diamondLinB ∧
    concurrent diamond4Poset ⟨1, by decide⟩ ⟨2, by decide⟩ ∧
    execSchedule streamingStep diamondLinA 0 ≠ execSchedule streamingStep diamondLinB 0 := by
  refine ⟨?_, ?_, ?_, by decide⟩
  · refine ⟨by decide, diamondLinA_complete, ?_⟩
    refine RespectsOrder.cons ?_ (RespectsOrder.cons ?_ (RespectsOrder.cons ?_
      (RespectsOrder.cons (fun _ h => by cases h) RespectsOrder.nil)))
    · intro b hb; rcases hb with _ | ⟨_, _ | ⟨_, _ | ⟨_, h⟩⟩⟩ <;> first | rfl | cases h
    · intro b hb; rcases hb with _ | ⟨_, _ | ⟨_, h⟩⟩ <;> first | rfl | cases h
    · intro b hb; rcases hb with _ | ⟨_, h⟩ <;> first | rfl | cases h
  · refine ⟨by decide, diamondLinB_complete, ?_⟩
    refine RespectsOrder.cons ?_ (RespectsOrder.cons ?_ (RespectsOrder.cons ?_
      (RespectsOrder.cons (fun _ h => by cases h) RespectsOrder.nil)))
    · intro b hb; rcases hb with _ | ⟨_, _ | ⟨_, _ | ⟨_, h⟩⟩⟩ <;> first | rfl | cases h
    · intro b hb; rcases hb with _ | ⟨_, _ | ⟨_, h⟩⟩ <;> first | rfl | cases h
    · intro b hb; rcases hb with _ | ⟨_, h⟩ <;> first | rfl | cases h
  · exact ⟨by decide, rfl, rfl⟩

end MazurkiewiczFoliationInvariance

/-! ## Section 4: Causal-Volume Complexity, Mirsky/Dilworth Bounds & Foliation Distortion -/

section CausalVolumeComplexity

/-- A valid `k`-layer foliation (antichain time-slicing) `F : Fin n → Fin k` of a finite
    causal site `P` assigns strictly increasing clock slices along every causal edge. -/
def ValidFoliation {n k : Nat} (P : FiniteCausalPoset n) (F : Fin n → Fin k) : Prop :=
  ∀ x y : Fin n, P.lt x y = true → (F x).val < (F y).val

/-- **Theorem 4.1 (Every Foliation Slice Is an Antichain):**
    No two events assigned to the same foliation slice `F x = F y` are causally ordered. -/
theorem foliation_slice_antichain {n k : Nat} {P : FiniteCausalPoset n}
    {F : Fin n → Fin k} (hF : ValidFoliation P F) {x y : Fin n}
    (heq : F x = F y) : P.lt x y = false := by
  cases hlt : P.lt x y
  · rfl
  · have hstrict := hF x y hlt
    rw [heq] at hstrict
    exact absurd hstrict (Nat.lt_irrefl _)

/-- Count of events in `List (Fin n)` assigned to foliation slice `t : Fin k`. -/
def countInSlice {n k : Nat} (F : Fin n → Fin k) (t : Fin k) (L : List (Fin n)) : Nat :=
  (L.filter (fun x => decide (F x = t))).length

/-- Width `w_t` of slice `t` under foliation `F` across all `n` events of `Fin n`. -/
def sliceWidth {n k : Nat} (F : Fin n → Fin k) (t : Fin k) : Nat :=
  countInSlice F t (List.finRange n)

/-- Sum of a natural-valued function over a list. -/
def sumList {α : Type} (f : α → Nat) : List α → Nat
  | [] => 0
  | a :: rest => f a + sumList f rest

/-- Maximum of a natural-valued function over a list. -/
def maxList {α : Type} (f : α → Nat) : List α → Nat
  | [] => 0
  | a :: rest => Nat.max (f a) (maxList f rest)

theorem le_maxList {α : Type} (f : α → Nat) {L : List α} {x : α} (hx : x ∈ L) :
    f x ≤ maxList f L := by
  induction L with
  | nil => cases hx
  | cons a rest ih =>
      cases hx with
      | head => exact Nat.le_max_left _ _
      | tail _ h => exact Nat.le_trans (ih h) (Nat.le_max_right _ _)

theorem maxList_le_of_all {α : Type} (f : α → Nat) (M : Nat) (L : List α)
    (hall : ∀ x, x ∈ L → f x ≤ M) : maxList f L ≤ M := by
  induction L with
  | nil => exact Nat.zero_le M
  | cons a rest ih =>
      simp only [maxList]
      exact Nat.max_le.mpr
        ⟨hall a (List.Mem.head rest), ih (fun x hx => hall x (List.Mem.tail a hx))⟩

theorem exists_mem_eq_maxList {α : Type} (f : α → Nat) :
    ∀ (L : List α), L ≠ [] → ∃ x, x ∈ L ∧ f x = maxList f L := by
  intro L
  induction L with
  | nil => intro hne; exact absurd rfl hne
  | cons a rest ih =>
      intro _
      cases rest with
      | nil =>
          refine ⟨a, List.Mem.head _, ?_⟩
          simp [maxList]
      | cons b rest' =>
          obtain ⟨m, hm_in, hm_eq⟩ := ih (List.cons_ne_nil b rest')
          by_cases hcmp : f a ≥ f m
          · refine ⟨a, List.Mem.head _, ?_⟩
            change f a = Nat.max (f a) (maxList f (b :: rest'))
            rw [← hm_eq]
            exact (Nat.max_eq_left hcmp).symm
          · refine ⟨m, List.Mem.tail a hm_in, ?_⟩
            change f m = Nat.max (f a) (maxList f (b :: rest'))
            rw [← hm_eq]
            exact (Nat.max_eq_right (Nat.le_of_not_ge hcmp)).symm

theorem exists_mem_ge_of_le_maxList {α : Type} (f : α → Nat) (d : Nat) :
    ∀ (L : List α), L ≠ [] → d ≤ maxList f L → ∃ x, x ∈ L ∧ d ≤ f x := by
  intro L hne hle
  obtain ⟨m, hm_in, hm_eq⟩ := exists_mem_eq_maxList f L hne
  exact ⟨m, hm_in, hm_eq.symm ▸ hle⟩

theorem sumList_add {α : Type} (f g : α → Nat) (L : List α) :
    sumList (fun x => f x + g x) L = sumList f L + sumList g L := by
  induction L with
  | nil => rfl
  | cons a rest ih =>
      simp only [sumList, ih]
      omega

theorem sumList_const {α : Type} (c : Nat) (L : List α) :
    sumList (fun _ => c) L = L.length * c := by
  induction L with
  | nil => simp [sumList]
  | cons a rest ih =>
      simp only [sumList, List.length_cons, ih]
      rw [Nat.add_mul, Nat.one_mul, Nat.add_comm]

theorem sumList_le_of_le {α : Type} (f g : α → Nat) (L : List α)
    (hle : ∀ x, x ∈ L → f x ≤ g x) :
    sumList f L ≤ sumList g L := by
  induction L with
  | nil => exact Nat.le_refl 0
  | cons a rest ih =>
      simp only [sumList]
      exact Nat.add_le_add (hle a (List.Mem.head rest))
        (ih (fun x hx => hle x (List.Mem.tail a hx)))

theorem sumList_eq_zero_iff {α : Type} (f : α → Nat) (L : List α) :
    sumList f L = 0 ↔ ∀ x, x ∈ L → f x = 0 := by
  induction L with
  | nil =>
      constructor
      · intro _ _ h; cases h
      · intro _; rfl
  | cons a rest ih =>
      simp only [sumList]
      constructor
      · intro h x hx
        have ha : f a = 0 := by omega
        have hrest : sumList f rest = 0 := by omega
        cases hx with
        | head => exact ha
        | tail _ hr => exact (ih.mp hrest) x hr
      · intro hall
        have ha : f a = 0 := hall a (List.Mem.head rest)
        have hrest : sumList f rest = 0 := ih.mpr (fun x hx => hall x (List.Mem.tail a hx))
        omega

/-- Helper: summing the indicator of `target = t` across `List.finRange k` equals `1`. -/
theorem sumList_indicator_eq_one {k : Nat} (target : Fin k) :
    ∀ (L : List (Fin k)), L.Nodup → target ∈ L →
      sumList (fun t => if target = t then 1 else 0) L = 1 := by
  intro L
  induction L with
  | nil => intro _ h; cases h
  | cons a rest ih =>
      intro hnd hmem
      cases hnd with
      | cons ha_not_rest hnd_rest =>
          simp only [sumList]
          cases hmem with
          | head =>
              have hzero : sumList (fun t => if target = t then 1 else 0) rest = 0 := by
                apply (sumList_eq_zero_iff _ rest).mpr
                intro t ht
                have hne : target ≠ t := ha_not_rest t ht
                simp [hne]
              simp only [↓reduceIte, hzero]
          | tail _ hrest =>
              have hne : target ≠ a := fun h => by
                subst h; exact ha_not_rest target hrest rfl
              simp only [hne, ↓reduceIte, Nat.zero_add]
              exact ih hnd_rest hrest

/-- Helper: double-counting identity over any list of events `E : List (Fin n)`. -/
theorem sum_countInSlice_eq_length {n k : Nat} (F : Fin n → Fin k)
    (E : List (Fin n)) :
    sumList (fun t => countInSlice F t E) (List.finRange k) = E.length := by
  induction E with
  | nil =>
      have h0 : ∀ t ∈ List.finRange k, countInSlice F t ([] : List (Fin n)) = 0 :=
        fun _ _ => rfl
      exact (sumList_eq_zero_iff _ _).mpr h0
  | cons x rest ih =>
      have hstep : ∀ t : Fin k,
          countInSlice F t (x :: rest) =
            (if F x = t then 1 else 0) + countInSlice F t rest := by
        intro t
        unfold countInSlice
        by_cases h : F x = t
        · simp [h, Nat.add_comm]
        · simp [h]
      have hfun : (fun t => countInSlice F t (x :: rest)) =
                  (fun t => (if F x = t then 1 else 0) + countInSlice F t rest) :=
        funext hstep
      rw [hfun, sumList_add, ih]
      have h1 : sumList (fun t => if F x = t then 1 else 0) (List.finRange k) = 1 :=
        sumList_indicator_eq_one (F x) (List.finRange k)
          (List.nodup_finRange k) (List.mem_finRange (F x))
      rw [h1, List.length_cons, Nat.add_comm]

/-- Peak space (maximum simultaneous slice width) of foliation `F`. -/
def peakSpace {n k : Nat} (F : Fin n → Fin k) : Nat :=
  maxList (sliceWidth F) (List.finRange k)

/-- Synchronous space-time grid area `k · W(F)` required by a global clock barrier. -/
def syncArea {n k : Nat} (F : Fin n → Fin k) : Nat :=
  k * peakSpace F

/-- Total foliation-induced idle padding `∑_{t < k} (W(F) - w_t)`. -/
def idlePadding {n k : Nat} (F : Fin n → Fin k) : Nat :=
  sumList (fun t => peakSpace F - sliceWidth F t) (List.finRange k)

/-- **Theorem 4.2 (Conservation of Intrinsic Causal Volume Across Every Foliation):**
    For EVERY foliation `F : Fin n → Fin k` (regardless of slice count `k` or clock gauge),
    the sum of slice widths equals the intrinsic causal volume `V(P) = n`. -/
theorem foliation_volume_conservation {n k : Nat} (F : Fin n → Fin k) :
    sumList (sliceWidth F) (List.finRange k) = n := by
  unfold sliceWidth
  rw [sum_countInSlice_eq_length F (List.finRange n), List.length_finRange]

/-- **Theorem 4.3 (Exact Foliation-Induced Space-Time Distortion Identity):**
    For EVERY `k`-slice foliation `F` of a causal site of volume `n`:
    1. `syncArea F = n + idlePadding F` (exact accounting of synchronous grid overhead);
    2. `n ≤ syncArea F` (intrinsic causal volume is a universal lower bound);
    3. `idlePadding F = 0 ↔ ∀ t : Fin k, sliceWidth F t = peakSpace F`
       (synchronous barrier overhead vanishes if and only if every slice has identical width). -/
theorem foliation_distortion_identity {n k : Nat} (F : Fin n → Fin k) :
    syncArea F = n + idlePadding F ∧
    n ≤ syncArea F ∧
    (idlePadding F = 0 ↔ ∀ t : Fin k, sliceWidth F t = peakSpace F) := by
  have hle : ∀ t : Fin k, sliceWidth F t ≤ peakSpace F :=
    fun t => le_maxList (sliceWidth F) (List.mem_finRange t)
  have hsum : sumList (fun t => sliceWidth F t + (peakSpace F - sliceWidth F t))
                (List.finRange k) = k * peakSpace F := by
    have hEq : (fun t => sliceWidth F t + (peakSpace F - sliceWidth F t)) =
               (fun _ => peakSpace F) := by
      funext t
      have ht := hle t
      omega
    rw [hEq, sumList_const, List.length_finRange]
  rw [sumList_add, foliation_volume_conservation F] at hsum
  have hident : syncArea F = n + idlePadding F := by
    unfold syncArea idlePadding
    exact hsum.symm
  refine ⟨hident, by omega, ?_⟩
  unfold idlePadding
  rw [sumList_eq_zero_iff]
  constructor
  · intro hzero t
    have ht0 := hzero t (List.mem_finRange t)
    have htle := hle t
    omega
  · intro hunif t _
    rw [hunif t]
    omega

/-- A strict causal chain in `P`: consecutive elements satisfy `P.lt a b = true`. -/
inductive IsCausalChain {n : Nat} (P : FiniteCausalPoset n) : List (Fin n) → Prop where
  | nil : IsCausalChain P []
  | single (a : Fin n) : IsCausalChain P [a]
  | cons {a b : Fin n} {rest : List (Fin n)} :
      P.lt a b = true → IsCausalChain P (b :: rest) → IsCausalChain P (a :: b :: rest)

/-- Helper: under any `k`-layer foliation `F`, a strict causal chain starting at `a`
    cannot exceed `k - (F a).val` elements. -/
theorem causal_chain_tail_bound {n k : Nat} {P : FiniteCausalPoset n}
    {F : Fin n → Fin k} (hF : ValidFoliation P F) :
    ∀ {c : List (Fin n)} {a : Fin n},
      IsCausalChain P (a :: c) → (F a).val + (a :: c).length ≤ k := by
  intro c
  induction c with
  | nil =>
      intro a _
      simp only [List.length_singleton]
      exact (F a).isLt
  | cons b rest ih =>
      intro a hchain
      cases hchain with
      | cons hab hrest =>
          have hlt := hF a b hab
          have hb := ih hrest
          simp only [List.length_cons] at hb ⊢
          omega

/-- **Theorem 4.4 (Causal-Depth Lower Bound on Every Foliation):**
    Every strict causal chain `c` in `P` satisfies `c.length ≤ k` for every valid
    `k`-layer foliation `F : Fin n → Fin k`. -/
theorem causal_chain_le_foliation_depth {n k : Nat} {P : FiniteCausalPoset n}
    {F : Fin n → Fin k} (hF : ValidFoliation P F) {c : List (Fin n)}
    (hc : IsCausalChain P c) : c.length ≤ k := by
  cases c with
  | nil => exact Nat.zero_le k
  | cons a rest =>
      have h := causal_chain_tail_bound hF hc
      omega

/-- Helper: every strict causal chain in `P` is duplicate-free (`Nodup`). -/
theorem causal_chain_lt_all {n : Nat} {P : FiniteCausalPoset n} :
    ∀ {a : Fin n} {rest : List (Fin n)},
      IsCausalChain P (a :: rest) → ∀ y, y ∈ rest → P.lt a y = true := by
  intro a rest
  induction rest generalizing a with
  | nil => intro _ _ hy; cases hy
  | cons b rest' ih =>
      intro hc y hy
      cases hc with
      | cons hab hrest =>
          cases hy with
          | head => exact hab
          | tail _ hy' => exact P.lt_trans hab (ih hrest y hy')

theorem causal_chain_nodup {n : Nat} {P : FiniteCausalPoset n} :
    ∀ {c : List (Fin n)}, IsCausalChain P c → c.Nodup := by
  intro c hc
  induction hc with
  | nil => exact List.Pairwise.nil
  | single a => exact List.Pairwise.cons (fun _ h => by cases h) List.Pairwise.nil
  | @cons a b rest hab hrest ih =>
      refine List.Pairwise.cons ?_ ih
      intro y hy heq
      subst heq
      have hlt := causal_chain_lt_all (IsCausalChain.cons hab hrest) a hy
      rw [P.lt_irrefl a] at hlt
      exact Bool.noConfusion hlt

/-- Helper: filtering a duplicate-free list preserves `Nodup`. -/
theorem nodup_filter_self {α : Type} (p : α → Bool) :
    ∀ {L : List α}, L.Nodup → (L.filter p).Nodup := by
  intro L hnd
  induction L with
  | nil => exact List.Pairwise.nil
  | cons a rest ih =>
      cases hnd with
      | cons ha hnd_r =>
          simp only [List.filter]
          cases p a
          · exact ih hnd_r
          · refine List.Pairwise.cons ?_ (ih hnd_r)
            intro y hy
            exact ha y (List.mem_filter.mp hy).1

/-- Helper: length of a duplicate-free sublist of `M` is at most `M.length`. -/
theorem nodup_length_le_of_subset {α : Type} [DecidableEq α] :
    ∀ {L M : List α}, L.Nodup → (∀ x, x ∈ L → x ∈ M) → L.length ≤ M.length
  | [], _, _, _ => Nat.zero_le _
  | a :: rest, M, hnd, hsub => by
      cases hnd with
      | cons ha_not_rest hnd_rest =>
          have haM : a ∈ M := hsub a (List.Mem.head rest)
          have hsub' : ∀ x, x ∈ rest → x ∈ M.erase a := by
            intro x hx
            have hxa : x ≠ a := fun h => by subst h; exact ha_not_rest x hx rfl
            exact (List.mem_erase_of_ne hxa).mpr (hsub x (List.Mem.tail a hx))
          have ih := nodup_length_le_of_subset hnd_rest hsub'
          have hlen_er := List.length_erase_of_mem haM
          have hpos : 0 < M.length := List.length_pos_of_mem haM
          simp only [List.length_cons]
          omega

theorem nodup_length_le_fin {n : Nat} (L : List (Fin n)) (hnd : L.Nodup) : L.length ≤ n := by
  have hlen := nodup_length_le_of_subset hnd (fun x _ => List.mem_finRange x)
  simpa only [List.length_finRange] using hlen

/-- **Theorem 4.5 (Chain Length Bounded by Intrinsic Causal Volume):**
    Every strict causal chain `c` in `P` satisfies `c.length ≤ n`. -/
theorem causal_chain_le_volume {n : Nat} {P : FiniteCausalPoset n}
    {c : List (Fin n)} (hc : IsCausalChain P c) : c.length ≤ n :=
  nodup_length_le_fin c (causal_chain_nodup hc)

/-- Bounded-fuel dynamic-programming computation of canonical causal height (0-indexed
    length of the longest strict causal chain ending at `x`). On a finite DAG of `n`
    events, `n` fuel steps always reach the exact fixed point. -/
def causalHeightAux {n : Nat} (P : FiniteCausalPoset n) : Nat → Fin n → Nat
  | 0, _ => 0
  | fuel + 1, x =>
      let preds := (List.finRange n).filter (fun y => P.lt y x)
      match preds with
      | [] => 0
      | _  => 1 + maxList (causalHeightAux P fuel) preds

/-- Exact canonical causal height `h(x)` of event `x` in `P`. -/
def causalHeight {n : Nat} (P : FiniteCausalPoset n) (x : Fin n) : Nat :=
  causalHeightAux P n x

theorem causalHeightAux_le_fuel {n : Nat} (P : FiniteCausalPoset n) :
    ∀ (f : Nat) (x : Fin n), causalHeightAux P f x ≤ f := by
  intro f
  induction f with
  | zero => intro _; exact Nat.le_refl 0
  | succ f' ih =>
      intro x
      simp only [causalHeightAux]
      generalize (List.finRange n).filter (fun y => P.lt y x) = preds
      cases preds with
      | nil => exact Nat.zero_le _
      | cons p ps =>
          dsimp only
          have hmax : maxList (causalHeightAux P f') (p :: ps) ≤ f' :=
            maxList_le_of_all (causalHeightAux P f') f' (p :: ps) (fun a _ => ih a)
          omega

/-- Helper: every `causalHeightAux P f x` is witnessed by an actual strict causal chain
    ending at `x` of length `causalHeightAux P f x + 1`. -/
theorem causalHeightAux_witness_chain {n : Nat} (P : FiniteCausalPoset n) :
    ∀ (f : Nat) (x : Fin n),
      ∃ c : List (Fin n), IsCausalChain P c ∧ c.length = causalHeightAux P f x + 1 ∧
        ∀ z, z ∈ c → z = x ∨ P.lt z x = true := by
  intro f
  induction f with
  | zero =>
      intro x
      exact ⟨[x], IsCausalChain.single x, rfl, fun z hz => by
        cases hz with
        | head => exact Or.inl rfl
        | tail _ h => cases h⟩
  | succ f' ih =>
      intro x
      simp only [causalHeightAux]
      generalize hpreds : (List.finRange n).filter (fun y => P.lt y x) = preds
      cases preds with
      | nil =>
          exact ⟨[x], IsCausalChain.single x, rfl, fun z hz => by
            cases hz with
            | head => exact Or.inl rfl
            | tail _ h => cases h⟩
      | cons p ps =>
          dsimp only
          obtain ⟨y, hy_in, hy_eq⟩ :=
            exists_mem_eq_maxList (causalHeightAux P f') (p :: ps) (List.cons_ne_nil p ps)
          have hy_lt : P.lt y x = true := by
            have hy_filt : y ∈ (List.finRange n).filter (fun z => P.lt z x) := by
              rw [hpreds]; exact hy_in
            exact (List.mem_filter.mp hy_filt).2
          obtain ⟨cy, hcy_chain, hcy_len, hcy_sub⟩ := ih y
          have happend : ∀ (L : List (Fin n)), IsCausalChain P L → L ≠ [] →
              (∀ z, z ∈ L → z = y ∨ P.lt z y = true) →
              IsCausalChain P (L ++ [x]) := by
            intro L hL
            induction hL with
            | nil => intro hne _; exact absurd rfl hne
            | single a =>
                intro _ hsub
                have hax : P.lt a x = true := by
                  rcases hsub a (List.Mem.head []) with rfl | hay
                  · exact hy_lt
                  · exact P.lt_trans hay hy_lt
                exact IsCausalChain.cons hax (IsCausalChain.single x)
            | @cons a b rest hab hrest ihL =>
                intro _ hsub
                have hne : b :: rest ≠ [] := List.cons_ne_nil b rest
                have hsub' : ∀ z, z ∈ b :: rest → z = y ∨ P.lt z y = true :=
                  fun z hz => hsub z (List.Mem.tail a hz)
                exact IsCausalChain.cons hab (ihL hne hsub')
          have hcy_ne : cy ≠ [] := by
            intro hnil; rw [hnil] at hcy_len; cases hcy_len
          refine ⟨cy ++ [x], happend cy hcy_chain hcy_ne hcy_sub, ?_, ?_⟩
          · rw [List.length_append, List.length_singleton, hcy_len, hy_eq]
            omega
          · intro z hz
            rcases List.mem_append.mp hz with hz1 | hz2
            · rcases hcy_sub z hz1 with rfl | hzy
              · exact Or.inr hy_lt
              · exact Or.inr (P.lt_trans hzy hy_lt)
            · cases hz2 with
              | head => exact Or.inl rfl
              | tail _ h => cases h

/-- Helper: `causalHeightAux` is monotone in fuel. -/
theorem causalHeightAux_mono {n : Nat} (P : FiniteCausalPoset n) :
    ∀ (f : Nat) (x : Fin n), causalHeightAux P f x ≤ causalHeightAux P (f + 1) x := by
  intro f
  induction f with
  | zero => intro _; exact Nat.zero_le _
  | succ f' ih =>
      intro x
      change (match (List.finRange n).filter (fun y => P.lt y x) with
              | [] => 0
              | _ => 1 + maxList (causalHeightAux P f') ((List.finRange n).filter (fun y => P.lt y x))) ≤
             (match (List.finRange n).filter (fun y => P.lt y x) with
              | [] => 0
              | _ => 1 + maxList (causalHeightAux P (f' + 1)) ((List.finRange n).filter (fun y => P.lt y x)))
      generalize (List.finRange n).filter (fun y => P.lt y x) = preds
      cases preds with
      | nil => exact Nat.le_refl 0
      | cons p ps =>
          dsimp only
          have hle : maxList (causalHeightAux P f') (p :: ps) ≤
                     maxList (causalHeightAux P (f' + 1)) (p :: ps) :=
            maxList_le_of_all (causalHeightAux P f')
              (maxList (causalHeightAux P (f' + 1)) (p :: ps)) (p :: ps)
              (fun a ha => Nat.le_trans (ih a) (le_maxList (causalHeightAux P (f' + 1)) ha))
          exact Nat.add_le_add_left hle 1

/-- Helper: `causalHeightAux` stabilizes by fuel `n`. -/
theorem causalHeightAux_stable {n : Nat} (P : FiniteCausalPoset n) :
    ∀ (f : Nat) (x : Fin n), n ≤ f → causalHeightAux P f x = causalHeightAux P (f + 1) x := by
  intro f x hf
  have hge : causalHeightAux P f x ≤ causalHeightAux P (f + 1) x := causalHeightAux_mono P f x
  suffices hle : causalHeightAux P (f + 1) x ≤ causalHeightAux P f x by omega
  have hbound : ∀ (g : Nat) (y : Fin n), causalHeightAux P g y < n := by
    intro g y
    obtain ⟨c, hc, hlen, _⟩ := causalHeightAux_witness_chain P g y
    have hclen := causal_chain_le_volume hc
    omega
  have hreach : ∀ (d g : Nat) (y : Fin n),
      d ≤ causalHeightAux P g y → d ≤ causalHeightAux P d y := by
    intro d
    induction d with
    | zero => intro _ _ _; exact Nat.zero_le _
    | succ d' ihd =>
        intro g y hdg
        cases g with
        | zero => simp [causalHeightAux] at hdg
        | succ g' =>
            simp only [causalHeightAux] at hdg ⊢
            generalize (List.finRange n).filter (fun z => P.lt z y) = preds at hdg ⊢
            cases preds with
            | nil => cases hdg
            | cons p ps =>
                dsimp only at hdg ⊢
                have hmax_ge : d' ≤ maxList (causalHeightAux P g') (p :: ps) := by omega
                obtain ⟨w, hw_in, hwd⟩ :=
                  exists_mem_ge_of_le_maxList (causalHeightAux P g') d' (p :: ps)
                    (List.cons_ne_nil p ps) hmax_ge
                have hwd' : d' ≤ causalHeightAux P d' w := ihd g' w hwd
                have hle_max : causalHeightAux P d' w ≤ maxList (causalHeightAux P d') (p :: ps) :=
                  le_maxList (causalHeightAux P d') hw_in
                omega
  have hmono_le : ∀ {a b : Nat} (y : Fin n), a ≤ b →
      causalHeightAux P a y ≤ causalHeightAux P b y := by
    intro a b y hab
    induction hab with
    | refl => exact Nat.le_refl _
    | step _ ih => exact Nat.le_trans ih (causalHeightAux_mono P _ y)
  have hlt_n : causalHeightAux P (f + 1) x < n := hbound (f + 1) x
  have h1 := hreach (causalHeightAux P (f + 1) x) (f + 1) x (Nat.le_refl _)
  have h2 := hmono_le x (show causalHeightAux P (f + 1) x ≤ f by omega)
  exact Nat.le_trans h1 h2

/-- Intrinsic causal depth `D(P)` = maximum causal chain length (`1 + max_x causalHeight(x)`
    for nonempty `n > 0`). -/
def causalDepth {n : Nat} (P : FiniteCausalPoset n) : Nat :=
  if n = 0 then 0 else 1 + maxList (causalHeight P) (List.finRange n)

/-- **Theorem 4.6 (Constructive Mirsky Canonical Height Foliation):**
    For every nonempty finite causal site `P` (`n > 0`):
    1. `causalHeight P x < causalDepth P` for every event `x`;
    2. `P.lt x y = true → causalHeight P x < causalHeight P y` (strict monotonicity);
    3. Hence `x ↦ ⟨causalHeight P x, _⟩` is a valid `D(P)`-layer foliation of `P`
       whose slices partition `P` into `D(P)` antichains;
    4. `D(P)` is attained by an actual strict causal chain in `P` (exactness!). -/
theorem mirsky_canonical_foliation {n : Nat} (P : FiniteCausalPoset n) (hn : 0 < n) :
    (∀ x : Fin n, causalHeight P x < causalDepth P) ∧
    (∀ x y : Fin n, P.lt x y = true → causalHeight P x < causalHeight P y) ∧
    (∃ c : List (Fin n), IsCausalChain P c ∧ c.length = causalDepth P) := by
  have hne : n ≠ 0 := by omega
  have hdepth_eq : causalDepth P = 1 + maxList (causalHeight P) (List.finRange n) := by
    unfold causalDepth; simp [hne]
  refine ⟨?_, ?_, ?_⟩
  · intro x
    rw [hdepth_eq]
    have hle := le_maxList (causalHeight P) (List.mem_finRange x)
    omega
  · intro x y hxy
    have hstab : causalHeight P y = causalHeightAux P (n + 1) y :=
      causalHeightAux_stable P n y (Nat.le_refl n)
    rw [hstab]
    unfold causalHeight
    simp only [causalHeightAux]
    have hx_in : x ∈ (List.finRange n).filter (fun z => P.lt z y) := by
      rw [List.mem_filter]
      exact ⟨List.mem_finRange x, hxy⟩
    generalize (List.finRange n).filter (fun z => P.lt z y) = preds at hx_in ⊢
    cases preds with
    | nil => cases hx_in
    | cons p ps =>
        dsimp only
        have hle := le_maxList (causalHeightAux P n) hx_in
        omega
  · have hrange_ne : List.finRange n ≠ [] := by
      intro hnil
      have hlen := List.length_finRange (n := n)
      rw [hnil] at hlen
      simp at hlen
      omega
    obtain ⟨x0, _, hx0⟩ := exists_mem_eq_maxList (causalHeight P) (List.finRange n) hrange_ne
    obtain ⟨c, hc_chain, hc_len, _⟩ := causalHeightAux_witness_chain P n x0
    refine ⟨c, hc_chain, ?_⟩
    rw [hdepth_eq, ← hx0]
    unfold causalHeight
    omega

/-- **Theorem 4.7 (Fundamental Dilworth/Mirsky Causal-Volume Sandwich Theorem):**
    For EVERY nonempty finite causal site `P` of volume `V(P) = n` and causal depth
    `D(P) = causalDepth P`, if `W` is any upper bound on antichain sizes of `P`
    (in particular the maximum antichain width `W(P)`), then:
    `D(P) ≤ V(P) ≤ D(P) · W`. -/
theorem causal_volume_sandwich {n : Nat} (P : FiniteCausalPoset n) (hn : 0 < n)
    (W : Nat)
    (hW : ∀ A : List (Fin n), A.Nodup → (∀ x ∈ A, ∀ y ∈ A, P.lt x y = false) → A.length ≤ W) :
    causalDepth P ≤ n ∧ n ≤ causalDepth P * W := by
  obtain ⟨hbound, hmono, ⟨c, hc_chain, hc_len⟩⟩ := mirsky_canonical_foliation P hn
  constructor
  · rw [← hc_len]
    exact causal_chain_le_volume hc_chain
  · let F : Fin n → Fin (causalDepth P) := fun x => ⟨causalHeight P x, hbound x⟩
    have hF : ValidFoliation P F := fun x y hxy => hmono x y hxy
    have hslice_le : ∀ t : Fin (causalDepth P), sliceWidth F t ≤ W := by
      intro t
      unfold sliceWidth countInSlice
      apply hW
      · exact nodup_filter_self _ (List.nodup_finRange n)
      · intro x hx y hy
        have hFx : F x = t := decide_eq_true_eq.mp (List.mem_filter.mp hx).2
        have hFy : F y = t := decide_eq_true_eq.mp (List.mem_filter.mp hy).2
        exact foliation_slice_antichain hF (hFx.trans hFy.symm)
    have hvol := foliation_volume_conservation F
    have hsum_le := sumList_le_of_le (sliceWidth F) (fun _ => W) (List.finRange (causalDepth P))
      (fun t _ => hslice_le t)
    rw [hvol, sumList_const, List.length_finRange] at hsum_le
    exact hsum_le

/-- Parametric causal-site family `BurstSite(m)` on `2m` events (`m ≥ 1`):
    - Events `0, 1, ..., m - 1` form a strict causal spine `0 ≺ 1 ≺ ... ≺ m - 1`;
    - Events `m, m + 1, ..., 2m - 1` form a concurrent burst antichain of width `m`
      all causally downstream of the spine (`i < m ≤ j → i ≺ j`). -/
def burstSite (m : Nat) : FiniteCausalPoset (2 * m) where
  lt := fun x y => decide ((x.val < m ∧ y.val < m ∧ x.val < y.val) ∨ (x.val < m ∧ m ≤ y.val))
  lt_irrefl := fun x => by
    simp only [decide_eq_false_iff_not]
    omega
  lt_trans := fun {x y z} hxy hyz => by
    simp only [decide_eq_true_eq] at hxy hyz ⊢
    omega

/-- Minimum-depth foliation of `BurstSite(m)` into `m + 1` slices:
    spine event `i < m` maps to slice `i`; all `m` burst events `j ≥ m` map to slice `m`. -/
def burstMinDepthFol (m : Nat) (x : Fin (2 * m)) : Fin (m + 1) :=
  if h : x.val < m then ⟨x.val, by omega⟩ else ⟨m, by omega⟩

/-- Sequential (width-1) foliation of `BurstSite(m)` into `2m` slices:
    every event occupies its own unit-width slice (`x ↦ x`). -/
def burstSeqFol (m : Nat) (x : Fin (2 * m)) : Fin (2 * m) := x

/-- Helper: counting filter matches in `List.finRange N` for a single target index. -/
theorem count_eq_one_finRange {N : Nat} (target : Fin N) :
    ((List.finRange N).filter (fun x => decide (x = target))).length = 1 := by
  have hperm : ∀ (L : List (Fin N)), L.Nodup → target ∈ L →
      (L.filter (fun x => decide (x = target))).length = 1 := by
    intro L
    induction L with
    | nil => intro _ h; cases h
    | cons a rest ih =>
        intro hnd hmem
        cases hnd with
        | cons ha hnd_r =>
            cases hmem with
            | head =>
                have hzero : rest.filter (fun x => decide (x = target)) = [] := by
                  apply List.filter_eq_nil_iff.mpr
                  intro x hx
                  have hne : target ≠ x := ha x hx
                  simp [Ne.symm hne]
                simp only [List.filter, decide_true, hzero, List.length_singleton]
            | tail _ hmem_r =>
                have hne : a ≠ target := ha target hmem_r
                simp only [List.filter, decide_eq_false hne]
                exact ih hnd_r hmem_r
  exact hperm (List.finRange N) (List.nodup_finRange N) (List.mem_finRange target)

/-- Helper: `map Fin.val (List.finRange k) = List.range k`. -/
theorem map_val_finRange (k : Nat) : (List.finRange k).map Fin.val = List.range k := by
  induction k with
  | zero => rfl
  | succ k' ih =>
      rw [List.finRange_succ_last, List.map_append, List.map_map]
      have hcomp : (Fin.val ∘ Fin.castSucc) = (Fin.val : Fin k' → Nat) := rfl
      rw [hcomp, ih, List.range_succ]
      simp

/-- Helper: counting elements with `m ≤ x.val` in `List.finRange (2 * m)` equals `m`. -/
theorem count_ge_m_finRange (m : Nat) :
    ((List.finRange (2 * m)).filter (fun x => decide (m ≤ x.val))).length = m := by
  have haux : ∀ k : Nat, ((List.range k).filter (fun i => decide (m ≤ i))).length = k - m := by
    intro k
    induction k with
    | zero => simp
    | succ k' ih =>
        rw [List.range_succ, List.filter_append, List.length_append, ih]
        by_cases h : m ≤ k'
        · simp [h]; omega
        · simp [h]; omega
  have hmap : ((List.finRange (2 * m)).filter (fun x => decide (m ≤ x.val))).length =
              ((List.range (2 * m)).filter (fun i => decide (m ≤ i))).length := by
    rw [← map_val_finRange (2 * m), List.filter_map, List.length_map]
    rfl
  rw [hmap, haux (2 * m)]
  omega

/-- **Theorem 4.8 (Unbounded Foliation-Induced Space-Time Distortion Theorem):**
    For EVERY `m ≥ 1`, on the single causal site `BurstSite(m)` of intrinsic causal
    volume `V = 2m`:
    1. Both `burstMinDepthFol m` (depth `m + 1`) and `burstSeqFol m` (depth `2m`) are
       valid foliations of the identical causal site;
    2. Under `burstMinDepthFol m`, peak space is at least `m`, so synchronous global-clock
       barrier area satisfies `syncArea ≥ m(m + 1)` and idle padding satisfies
       `idlePadding ≥ m² - m` (quadratic wasted space-time area relative to volume `2m`!);
    3. Under `burstSeqFol m`, peak space is `1`, idle padding is `0`, and synchronous area
       equals exact volume `2m` at the price of doubling global step depth from `m + 1` to `2m`. -/
theorem unbounded_foliation_distortion (m : Nat) (hm : 1 ≤ m) :
    ValidFoliation (burstSite m) (burstMinDepthFol m) ∧
    ValidFoliation (burstSite m) (burstSeqFol m) ∧
    m * (m + 1) ≤ syncArea (burstMinDepthFol m) ∧
    m * m - m ≤ idlePadding (burstMinDepthFol m) ∧
    peakSpace (burstSeqFol m) = 1 ∧
    idlePadding (burstSeqFol m) = 0 := by
  have hvalid1 : ValidFoliation (burstSite m) (burstMinDepthFol m) := by
    intro x y hxy
    simp only [burstSite, decide_eq_true_eq] at hxy
    unfold burstMinDepthFol
    rcases hxy with ⟨hxm, hym, hlt⟩ | ⟨hxm, hym⟩
    · simp [hxm, hym, hlt]
    · have hy_not : ¬ (y.val < m) := by omega
      simp [hxm, hy_not]
  have hvalid2 : ValidFoliation (burstSite m) (burstSeqFol m) := by
    intro x y hxy
    simp only [burstSite, decide_eq_true_eq] at hxy
    unfold burstSeqFol
    omega
  have hslice_m : sliceWidth (burstMinDepthFol m) ⟨m, by omega⟩ = m := by
    unfold sliceWidth countInSlice
    have hpred : (fun x : Fin (2 * m) => decide (burstMinDepthFol m x = ⟨m, by omega⟩)) =
                 (fun x : Fin (2 * m) => decide (m ≤ x.val)) := by
      funext x
      unfold burstMinDepthFol
      by_cases hx : x.val < m
      · have hne : (⟨x.val, by omega⟩ : Fin (m + 1)) ≠ ⟨m, by omega⟩ := by
          intro h; injection h with hv; omega
        have hnot : ¬ (m ≤ x.val) := by omega
        simp [hx, hne, hnot]
      · have hge : m ≤ x.val := by omega
        simp [hx, hge]
    rw [hpred]
    exact count_ge_m_finRange m
  have hpeak1 : m ≤ peakSpace (burstMinDepthFol m) := by
    have hle := le_maxList (sliceWidth (burstMinDepthFol m)) (List.mem_finRange (⟨m, by omega⟩ : Fin (m + 1)))
    rw [hslice_m] at hle
    exact hle
  have harea1 : m * (m + 1) ≤ syncArea (burstMinDepthFol m) := by
    unfold syncArea
    rw [Nat.mul_comm m (m + 1)]
    exact Nat.mul_le_mul_left (m + 1) hpeak1
  have hpad1 : m * m - m ≤ idlePadding (burstMinDepthFol m) := by
    have hdist := (foliation_distortion_identity (burstMinDepthFol m)).1
    have hmul : m * (m + 1) = m * m + m := by
      rw [Nat.mul_add, Nat.mul_one]
    omega
  have hslice_seq : ∀ t : Fin (2 * m), sliceWidth (burstSeqFol m) t = 1 := by
    intro t
    unfold sliceWidth countInSlice burstSeqFol
    exact count_eq_one_finRange t
  have hpeak_seq : peakSpace (burstSeqFol m) = 1 := by
    unfold peakSpace
    have hle1 : maxList (sliceWidth (burstSeqFol m)) (List.finRange (2 * m)) ≤ 1 :=
      maxList_le_of_all (sliceWidth (burstSeqFol m)) 1 (List.finRange (2 * m))
        (fun t _ => by rw [hslice_seq t]; exact Nat.le_refl 1)
    have hge1 : 1 ≤ maxList (sliceWidth (burstSeqFol m)) (List.finRange (2 * m)) := by
      have hle := le_maxList (sliceWidth (burstSeqFol m)) (List.mem_finRange (⟨0, by omega⟩ : Fin (2 * m)))
      rw [hslice_seq ⟨0, by omega⟩] at hle
      exact hle
    omega
  have hpad_seq : idlePadding (burstSeqFol m) = 0 := by
    apply (foliation_distortion_identity (burstSeqFol m)).2.2.mpr
    intro t
    rw [hslice_seq t, hpeak_seq]
  exact ⟨hvalid1, hvalid2, harea1, hpad1, hpeak_seq, hpad_seq⟩

end CausalVolumeComplexity

/-! ## Section 5: Plurimetric Separation, Lamport Flattening & Past-Cone Exactness -/

section PlurimetricAndClocks

/-- Symmetric distance metric on a discrete spatial carrier `Loc`. -/
structure SymmetricSpace (Loc : Type) where
  dist : Loc → Loc → Nat
  dist_self : ∀ x, dist x x = 0
  dist_symm : ∀ x y, dist x y = dist y x
  dist_tri  : ∀ x y z, dist x z ≤ dist x y + dist y z

/-- **Theorem 5.1 (Lorentzian Cone Induces a Causal Site):**
    For any symmetric metric space `S`, finite signal speed `c : Nat`, and coordinate
    assignment `(loc, t)` on `Fin n`, the discrete Lorentzian light-cone relation
    `t x < t y ∧ dist (loc x) (loc y) ≤ c * (t y - t x)` is irreflexive and transitive,
    inducing a valid `FiniteCausalPoset n`. -/
def lorentzianPoset {n : Nat} {Loc : Type} (S : SymmetricSpace Loc) (c : Nat)
    (loc : Fin n → Loc) (t : Fin n → Nat) : FiniteCausalPoset n where
  lt := fun x y => decide (t x < t y ∧ S.dist (loc x) (loc y) ≤ c * (t y - t x))
  lt_irrefl := fun x => by
    simp only [decide_eq_false_iff_not]
    omega
  lt_trans := fun {x y z} hxy hyz => by
    simp only [decide_eq_true_eq] at hxy hyz ⊢
    refine ⟨Nat.lt_trans hxy.1 hyz.1, ?_⟩
    have htri := S.dist_tri (loc x) (loc y) (loc z)
    have hsum : c * (t y - t x) + c * (t z - t y) = c * (t z - t x) := by
      rw [← Nat.mul_add]
      congr 1
      omega
    omega

/-- A finite causal poset `P` on `Fin n` is **Lorentzian-embeddable at two spatial sites**
    `(site : Fin n → Bool)` with uniform clock `t : Fin n → Nat` if there exists a
    symmetric inter-site distance `D : Nat` and uniform speed `c : Nat` such that
    for all events `x, y`, `P.lt x y = true ↔ t x < t y ∧ (if site x = site y then 0 else D) ≤ c * (t y - t x)`. -/
def TwoSiteLorentzianEmbeddable {n : Nat} (P : FiniteCausalPoset n)
    (site : Fin n → Bool) (t : Fin n → Nat) : Prop :=
  ∃ D c : Nat, ∀ x y : Fin n,
    P.lt x y = true ↔
      t x < t y ∧ (if site x = site y then 0 else D) ≤ c * (t y - t x)

/-- Concrete 4-event asymmetric **Plurimetric Institutional Causal Site**:
    Site `false` (Agency A) has events `0` (time 0) and `2` (time 2);
    Site `true` (Agency B) has events `1` (time 0) and `3` (time 2).
    Agency A sends to Agency B with latency `1` (`0 ≺ 3` at Δt = 2), while
    Agency B's reverse statutory channel to A has latency `5` (`¬ (1 ≺ 2)` at Δt = 2!).
    Intra-agency memory links `0 ≺ 2` and `1 ≺ 3`. -/
def pluriLt (x y : Fin 4) : Bool :=
  match x.val, y.val with
  | 0, 2 => true
  | 1, 3 => true
  | 0, 3 => true
  | _, _ => false

theorem pluriLt_irrefl : ∀ x : Fin 4, pluriLt x x = false := by decide
theorem pluriLt_trans : ∀ x y z : Fin 4,
    pluriLt x y = true → pluriLt y z = true → pluriLt x z = true := by decide

def pluriSite : FiniteCausalPoset 4 where
  lt := pluriLt
  lt_irrefl := pluriLt_irrefl
  lt_trans := fun {x y z} => pluriLt_trans x y z

def pluriAgency : Fin 4 → Bool
  | ⟨0, _⟩ => false
  | ⟨1, _⟩ => true
  | ⟨2, _⟩ => false
  | ⟨3, _⟩ => true

def pluriTime : Fin 4 → Nat
  | ⟨0, _⟩ => 0
  | ⟨1, _⟩ => 0
  | ⟨2, _⟩ => 2
  | ⟨3, _⟩ => 2

/-- **Theorem 5.2 (Plurimetric vs. Lorentzian Separation Theorem):**
    `pluriSite` is a valid pre-metric causal site (`FiniteCausalPoset 4`), yet it is
    STRICTLY NOT embeddable into ANY symmetric uniform-speed Lorentzian cone over
    the two agencies at coordinate times `pluriTime` (even for arbitrary `D, c : Nat`). -/
theorem plurimetric_not_lorentzian_embeddable :
    ¬ TwoSiteLorentzianEmbeddable pluriSite pluriAgency pluriTime := by
  intro ⟨D, c, hemb⟩
  have h03 : pluriSite.lt ⟨0, by decide⟩ ⟨3, by decide⟩ = true := rfl
  have h12 : pluriSite.lt ⟨1, by decide⟩ ⟨2, by decide⟩ = false := rfl
  have hfwd := (hemb ⟨0, by decide⟩ ⟨3, by decide⟩).mp h03
  simp only [pluriAgency, pluriTime] at hfwd
  have hrev := (hemb ⟨1, by decide⟩ ⟨2, by decide⟩).mpr (by
    simp only [pluriAgency, pluriTime]
    exact hfwd)
  rw [h12] at hrev
  exact Bool.noConfusion hrev

/-- A scalar Lamport clock `C : Fin n → Nat` respects causal precedence `P.lt`. -/
def IsLamportClock {n : Nat} (P : FiniteCausalPoset n) (C : Fin n → Nat) : Prop :=
  ∀ x y : Fin n, P.lt x y = true → C x < C y

/-- **Theorem 5.3 (Lamport Scalar Clock Soundness & Mandatory False-Ordering Injection):**
    Whenever a scalar Lamport clock `C` totally orders events (injective tie-breaking),
    every single concurrent pair `a ∥ b` suffers a spurious strict clock ordering
    (`C a < C b ∨ C b < C a` despite `¬ a ≺ b` and `¬ b ≺ a`). -/
theorem lamport_clock_false_ordering_injection {n : Nat} (P : FiniteCausalPoset n)
    (C : Fin n → Nat) (hC : IsLamportClock P C)
    (hinj : ∀ x y, C x = C y → x = y)
    {a b : Fin n} (hconc : concurrent P a b) :
    (C a < C b ∨ C b < C a) ∧ P.lt a b = false ∧ P.lt b a = false := by
  have _ := hC
  have hne : C a ≠ C b := fun h => hconc.1 (hinj a b h)
  exact ⟨by omega, hconc.2.1, hconc.2.2⟩

/-- Strict subset relation on closed past cones `J⁻(x) ⊂ J⁻(y)`. -/
def pastConeStrictSub {n : Nat} (P : FiniteCausalPoset n) (x y : Fin n) : Prop :=
  (∀ z, inPastCone P x z → inPastCone P y z) ∧
  (∃ w, inPastCone P y w ∧ ¬ inPastCone P x w)

/-- **Theorem 5.4 (Exact Closed-Past-Cone Isomorphism / Zero False-Ordering Theorem):**
    In EVERY finite causal site `P`, strict causal precedence, equality, and spacelike
    concurrency are characterized EXACTLY (with ZERO false causal orderings) by
    inclusion of closed past cones `J⁻(x)`:
    1. `P.lt x y = true ↔ J⁻(x) ⊂ J⁻(y)`;
    2. `x = y ↔ (∀ z, J⁻(x) z ↔ J⁻(y) z)`;
    3. `concurrent P x y ↔ (¬ J⁻(x) ⊆ J⁻(y)) ∧ (¬ J⁻(y) ⊆ J⁻(x))`. -/
theorem exact_pastCone_isomorphism {n : Nat} (P : FiniteCausalPoset n) (x y : Fin n) :
    (P.lt x y = true ↔ pastConeStrictSub P x y) ∧
    (x = y ↔ ∀ z, inPastCone P x z ↔ inPastCone P y z) ∧
    (concurrent P x y ↔
      (¬ ∀ z, inPastCone P x z → inPastCone P y z) ∧
      (¬ ∀ z, inPastCone P y z → inPastCone P x z)) := by
  have hsub_iff : ∀ a b : Fin n,
      (∀ z, inPastCone P a z → inPastCone P b z) ↔ (a = b ∨ P.lt a b = true) := by
    intro a b
    constructor
    · intro hsub
      exact hsub a (Or.inl rfl)
    · intro hab z hz
      cases hab with
      | inl heq => exact heq ▸ hz
      | inr hlt => exact (pastCone_strict_monotone P hlt).1 z hz
  refine ⟨?_, ?_, ?_⟩
  · constructor
    · intro hxy
      obtain ⟨hsub, hyy, hnyx⟩ := pastCone_strict_monotone P hxy
      exact ⟨hsub, ⟨y, hyy, hnyx⟩⟩
    · intro ⟨hsub, ⟨w, hwy, hnwx⟩⟩
      rcases (hsub_iff x y).mp hsub with rfl | hxy
      · exact absurd hwy hnwx
      · exact hxy
  · constructor
    · intro heq z; subst heq; exact Iff.rfl
    · intro hiff
      have hxy := (hsub_iff x y).mp (fun z hz => (hiff z).mp hz)
      have hyx := (hsub_iff y x).mp (fun z hz => (hiff z).mpr hz)
      rcases hxy with rfl | h1
      · rfl
      · rcases hyx with rfl | h2
        · rfl
        · have hfalse := fcp_lt_asymm P h1
          rw [hfalse] at h2
          exact Bool.noConfusion h2
  · constructor
    · intro ⟨hne, hxy, hyx⟩
      constructor
      · intro hsub
        rcases (hsub_iff x y).mp hsub with rfl | h1
        · exact hne rfl
        · rw [hxy] at h1; exact Bool.noConfusion h1
      · intro hsub
        rcases (hsub_iff y x).mp hsub with rfl | h2
        · exact hne rfl
        · rw [hyx] at h2; exact Bool.noConfusion h2
    · intro ⟨hn1, hn2⟩
      refine ⟨?_, ?_, ?_⟩
      · intro heq; subst heq; exact hn1 (fun _ h => h)
      · cases h : P.lt x y
        · rfl
        · exact absurd ((hsub_iff x y).mpr (Or.inr h)) hn1
      · cases h : P.lt y x
        · rfl
        · exact absurd ((hsub_iff y x).mpr (Or.inr h)) hn2

/-- **Theorem 5.5 (Consensus Intersection Closure of Causal Sites):**
    The intersection of any two causal sites `P₁, P₂` on `Fin n` (retaining only causal
    relations certified by both channels/jurisdictions) is always a valid causal site. -/
def causalIntersection {n : Nat} (P1 P2 : FiniteCausalPoset n) : FiniteCausalPoset n where
  lt := fun x y => P1.lt x y && P2.lt x y
  lt_irrefl := fun x => by simp [P1.lt_irrefl x]
  lt_trans := fun {x y z} hxy hyz => by
    simp only [Bool.and_eq_true] at hxy hyz ⊢
    exact ⟨P1.lt_trans hxy.1 hyz.1, P2.lt_trans hxy.2 hyz.2⟩

/-- Reversed 2-event causal chain `1 ≺ 0`. -/
def revChain2Poset : FiniteCausalPoset 2 where
  lt := fun x y => decide (y.val < x.val)
  lt_irrefl := fun x => by simp
  lt_trans := fun {x y z} hxy hyz => by
    simp only [decide_eq_true_eq] at hxy hyz ⊢
    omega

/-- **Theorem 5.6 (Conflicting-Clock Union Cycle Paradox Witness):**
    Two valid causal orders `P_A` (`0 ≺ 1`) and `P_B` (`1 ≺ 0`) on `Fin 2` yield a
    cyclic (non-asymmetric) naive union `lt_union x y := P_A.lt x y || P_B.lt x y`,
    whereas their consensus intersection cleanly yields an antichain with zero cycles. -/
theorem conflicting_clock_union_cycle_witness :
    let u := fun x y : Fin 2 => chain2Poset.lt x y || revChain2Poset.lt x y
    u ⟨0, by decide⟩ ⟨1, by decide⟩ = true ∧
    u ⟨1, by decide⟩ ⟨0, by decide⟩ = true ∧
    (causalIntersection chain2Poset revChain2Poset).lt ⟨0, by decide⟩ ⟨1, by decide⟩ = false ∧
    (causalIntersection chain2Poset revChain2Poset).lt ⟨1, by decide⟩ ⟨0, by decide⟩ = false := by
  decide

end PlurimetricAndClocks

end Noetarium.CFSEOS.CausalSiteVolume
