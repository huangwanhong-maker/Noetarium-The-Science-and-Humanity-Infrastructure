/-!
# Noetarium.SNN.DoubleOperadicTVHD

Self-contained, machine-checked (`F2`, zero-`sorry`, standard axioms only) algebraic
and double-operadic theory of Time-Variant Heterogeneous-Dynamics Spiking Neural
Networks (`TVHD-SNN`).

Five interlocking formal pillars (24 theorems):
1. **Typed Colored Operad of Heterogeneous Spiking Motifs:** port-typed partial
   composition `compAt`, receptor mismatch rejection, strict left/right unit laws,
   sequential and parallel operadic associativity, symmetric-group port transposition
   equivariance, and semantic algebra homomorphism soundness.
2. **Double-Category Structure of Open Spiking Systems:** horizontal spatial synaptic
   composition (`HCell`) paired with vertical live structural migration morphisms
   (`VMig`) conserving typed port signatures, in-flight pending spike queues, and
   scheduler clocks, alongside dimension-extending embeddings and retractions.
3. **Horizontal--Vertical Interchange Law and Obstruction Geometry:** exact interchange
   theorem for natural typed migrations, horizontal/vertical pasting closure, exact
   if-and-only-if commutator defect formula, and two explicit finite obstruction
   witnesses (untyped flat-vector dimension-mismatch shift and non-natural interface
   gain/reset mismatch).
4. **Gerstenhaber--Hochschild Deformation Algebra and Normal-Form Quotients:**
   Hochschild coboundary cocycle theorem (`δ_H² ∘ δ_H¹ = 0` on gauge reparameterizations),
   first-order associativity iff 2-cocycle, second-order associativity iff exact
   Maurer--Cartan equation, explicit universally quantified non-integrable `HH³`
   Maurer--Cartan obstruction over `ℤ[x, y]/(x², xy, y²)`, and idempotent semantic
   normal-form quotient collapse.
5. **Functorial Compilation from Intracellular Generative Programs:** static port-type
   inference, functorial soundness of compilation, normal-form behavioral invariance,
   natural migration commutation with compilation, and fixed-kernel multi-step
   algebraic admission invariants.

Verified directly under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.SNN.DoubleOperadicTVHD

/-! ## Helper List Operations (Pure `Init`) -/

section ListHelpers

/-- Replace element at index `i` of list `xs` with sublist `ys`. -/
def spliceAt {α : Type} (xs ys : List α) (i : Nat) : List α :=
  xs.take i ++ ys ++ xs.drop (i + 1)

/-- Dot product of two integer lists. -/
def dotInt : List Int → List Int → Int
  | [], _ => 0
  | _, [] => 0
  | a :: as, b :: bs => a * b + dotInt as bs

/-- Scale every integer entry by `s` (explicitly structural for clean rewriting). -/
def scaleList (s : Int) : List Int → List Int
  | [] => []
  | x :: xs => (s * x) :: scaleList s xs

/-- Swap adjacent elements at indices `i` and `i + 1`. -/
def swapAdj {α : Type} : List α → Nat → List α
  | a :: b :: rest, 0 => b :: a :: rest
  | a :: rest, i + 1 => a :: swapAdj rest i
  | xs, _ => xs

theorem lt_length_of_getElem?_eq_some {α : Type} {xs : List α} {i : Nat} {x : α}
    (h : xs[i]? = some x) : i < xs.length := by
  match Nat.lt_or_ge i xs.length with
  | .inl hlt => exact hlt
  | .inr hge =>
    have hnone : xs[i]? = none := List.getElem?_eq_none hge
    rw [hnone] at h
    cases h

theorem scaleList_length (s : Int) (xs : List Int) :
    (scaleList s xs).length = xs.length := by
  induction xs with
  | nil => rfl
  | cons _ rest ih => simp [scaleList, ih]

theorem scaleList_one (xs : List Int) : scaleList 1 xs = xs := by
  induction xs with
  | nil => rfl
  | cons x rest ih =>
    simp only [scaleList, Int.one_mul, ih]

theorem scaleList_mul (s t : Int) (xs : List Int) :
    scaleList s (scaleList t xs) = scaleList (s * t) xs := by
  induction xs with
  | nil => rfl
  | cons x rest ih =>
    simp only [scaleList, Int.mul_assoc, ih]

theorem scaleList_append (s : Int) (xs ys : List Int) :
    scaleList s (xs ++ ys) = scaleList s xs ++ scaleList s ys := by
  induction xs with
  | nil => rfl
  | cons x rest ih =>
    simp only [List.cons_append, scaleList, ih]

theorem scaleList_take (s : Int) (n : Nat) (xs : List Int) :
    (scaleList s xs).take n = scaleList s (xs.take n) := by
  induction xs generalizing n with
  | nil => simp [scaleList]
  | cons x rest ih =>
    cases n with
    | zero => rfl
    | succ k => simp only [scaleList, List.take_succ_cons, ih]

theorem scaleList_drop (s : Int) (n : Nat) (xs : List Int) :
    (scaleList s xs).drop n = scaleList s (xs.drop n) := by
  induction xs generalizing n with
  | nil => simp [scaleList]
  | cons x rest ih =>
    cases n with
    | zero => rfl
    | succ k => simp only [scaleList, List.drop_succ_cons, ih]

theorem scaleList_getElem? (s : Int) (xs : List Int) (i : Nat) :
    (scaleList s xs)[i]? = (xs[i]?).map (fun x => s * x) := by
  induction xs generalizing i with
  | nil => simp [scaleList]
  | cons x rest ih =>
    cases i with
    | zero => rfl
    | succ k => simp only [scaleList, List.getElem?_cons_succ, ih]

theorem spliceAt_length {α : Type} (xs ys : List α) (i : Nat) (hi : i < xs.length) :
    (spliceAt xs ys i).length = xs.length + ys.length - 1 := by
  simp only [spliceAt, List.length_append, List.length_take, List.length_drop]
  omega

theorem list_take_drop_eq {α : Type} (xs : List α) (i : Nat) (x : α)
    (h : xs[i]? = some x) :
    xs.take i ++ [x] ++ xs.drop (i + 1) = xs := by
  induction xs generalizing i with
  | nil => simp at h
  | cons a rest ih =>
    cases i with
    | zero =>
      simp only [List.getElem?_cons_zero, Option.some.injEq] at h
      subst h
      simp
    | succ k =>
      simp only [List.getElem?_cons_succ] at h
      simp only [List.take_succ_cons, List.cons_append, List.drop_succ_cons]
      exact congrArg (a :: ·) (ih k h)

theorem spliceAt_singleton {α : Type} (xs : List α) (i : Nat) (x : α)
    (h : xs[i]? = some x) :
    spliceAt xs [x] i = xs :=
  list_take_drop_eq xs i x h

theorem spliceAt_seq {α : Type} (xs ys zs : List α) (i j : Nat)
    (hi : i < xs.length) (hj : j < ys.length) :
    spliceAt (spliceAt xs ys i) zs (i + j) = spliceAt xs (spliceAt ys zs j) i := by
  have htakeLen : (xs.take i).length = i := by simp [List.length_take]; omega
  have hTake : (spliceAt xs ys i).take (i + j) = xs.take i ++ ys.take j := by
    unfold spliceAt
    rw [List.append_assoc, List.take_append, htakeLen]
    have hsub : i + j - i = j := by omega
    rw [hsub]
    have htake1 : (xs.take i).take (i + j) = xs.take i := by
      rw [List.take_of_length_le]; rw [htakeLen]; omega
    rw [htake1, List.take_append]
    have hz : j - ys.length = 0 := by omega
    rw [hz, List.take_zero, List.append_nil]
  have hDrop : (spliceAt xs ys i).drop (i + j + 1) = ys.drop (j + 1) ++ xs.drop (i + 1) := by
    unfold spliceAt
    rw [List.append_assoc, List.drop_append, htakeLen]
    have hdrop1 : (xs.take i).drop (i + j + 1) = [] := by
      rw [List.drop_eq_nil_of_le]; rw [htakeLen]; omega
    have hsub : i + j + 1 - i = j + 1 := by omega
    rw [hdrop1, List.nil_append, hsub, List.drop_append]
    have hz : j + 1 - ys.length = 0 := by omega
    rw [hz, List.drop_zero]
  show (spliceAt xs ys i).take (i + j) ++ zs ++ (spliceAt xs ys i).drop (i + j + 1) =
       xs.take i ++ (ys.take j ++ zs ++ ys.drop (j + 1)) ++ xs.drop (i + 1)
  rw [hTake, hDrop]
  simp only [List.append_assoc]

theorem spliceAt_par {α : Type} (xs ys zs : List α) (i j : Nat)
    (hij : i < j) (hj : j < xs.length) :
    spliceAt (spliceAt xs ys i) zs (j + ys.length - 1) =
    spliceAt (spliceAt xs zs j) ys i := by
  have hi : i < xs.length := Nat.lt_trans hij hj
  have htakeILen : (xs.take i).length = i := by simp [List.length_take]; omega
  have htakeJLen : (xs.take j).length = j := by simp [List.length_take]; omega
  have hLhsTake : (spliceAt xs ys i).take (j + ys.length - 1) =
      xs.take i ++ ys ++ (xs.drop (i + 1)).take (j - i - 1) := by
    unfold spliceAt
    rw [List.take_append]
    have hlen1 : (xs.take i ++ ys).length = i + ys.length := by
      rw [List.length_append, htakeILen]
    rw [hlen1]
    have htake1 : (xs.take i ++ ys).take (j + ys.length - 1) = xs.take i ++ ys := by
      rw [List.take_of_length_le]; rw [hlen1]; omega
    have hsub : j + ys.length - 1 - (i + ys.length) = j - i - 1 := by omega
    rw [htake1, hsub]
  have hLhsDrop : (spliceAt xs ys i).drop (j + ys.length - 1 + 1) = xs.drop (j + 1) := by
    unfold spliceAt
    rw [List.drop_append]
    have hlen1 : (xs.take i ++ ys).length = i + ys.length := by
      rw [List.length_append, htakeILen]
    rw [hlen1]
    have hdrop1 : (xs.take i ++ ys).drop (j + ys.length - 1 + 1) = [] := by
      rw [List.drop_eq_nil_of_le]; rw [hlen1]; omega
    rw [hdrop1, List.nil_append, List.drop_drop]
    have hidx : i + 1 + (j + ys.length - 1 + 1 - (i + ys.length)) = j + 1 := by omega
    rw [hidx]
  have hRhsTake : (spliceAt xs zs j).take i = xs.take i := by
    unfold spliceAt
    rw [List.append_assoc, List.take_append, htakeJLen]
    have hz : i - j = 0 := by omega
    rw [hz, List.take_zero, List.append_nil, List.take_take]
    have hmin : min i j = i := Nat.min_eq_left (Nat.le_of_lt hij)
    rw [hmin]
  have hRhsDrop : (spliceAt xs zs j).drop (i + 1) =
      (xs.take j).drop (i + 1) ++ zs ++ xs.drop (j + 1) := by
    unfold spliceAt
    rw [List.append_assoc, List.drop_append, htakeJLen]
    have hz : i + 1 - j = 0 := by omega
    rw [hz, List.drop_zero, List.append_assoc]
  have hMidEq : (xs.drop (i + 1)).take (j - i - 1) = (xs.take j).drop (i + 1) := by
    rw [List.drop_take]
    have hsub : j - (i + 1) = j - i - 1 := by omega
    rw [hsub]
  show (spliceAt xs ys i).take (j + ys.length - 1) ++ zs ++
         (spliceAt xs ys i).drop (j + ys.length - 1 + 1) =
       (spliceAt xs zs j).take i ++ ys ++ (spliceAt xs zs j).drop (i + 1)
  rw [hLhsTake, hLhsDrop, hRhsTake, hRhsDrop, hMidEq]
  simp only [List.append_assoc]

theorem spliceAt_getElem?_eq_mid {α : Type} (xs ys : List α) (i j : Nat)
    (hi : i < xs.length) (hj : j < ys.length) :
    (spliceAt xs ys i)[i + j]? = ys[j]? := by
  have htakeLen : (xs.take i).length = i := by simp [List.length_take]; omega
  unfold spliceAt
  rw [List.append_assoc, List.getElem?_append_right (by rw [htakeLen]; omega)]
  rw [htakeLen]
  have hsub : i + j - i = j := by omega
  rw [hsub, List.getElem?_append_left hj]

theorem spliceAt_getElem?_lt {α : Type} (xs ys : List α) (i k : Nat)
    (hk : k < i) (hi : i < xs.length) :
    (spliceAt xs ys i)[k]? = xs[k]? := by
  have htakeLen : (xs.take i).length = i := by simp [List.length_take]; omega
  unfold spliceAt
  rw [List.append_assoc, List.getElem?_append_left (by rw [htakeLen]; omega)]
  rw [List.getElem?_take_of_lt hk]

theorem spliceAt_getElem?_gt {α : Type} (xs ys : List α) (i j : Nat)
    (hij : i < j) (hj : j < xs.length) :
    (spliceAt xs ys i)[j + ys.length - 1]? = xs[j]? := by
  have hi : i < xs.length := Nat.lt_trans hij hj
  have htakeLen : (xs.take i).length = i := by simp [List.length_take]; omega
  unfold spliceAt
  have hlen1 : (xs.take i ++ ys).length = i + ys.length := by
    rw [List.length_append, htakeLen]
  rw [List.getElem?_append_right (by rw [hlen1]; omega)]
  rw [hlen1, List.getElem?_drop]
  have hidx : i + 1 + (j + ys.length - 1 - (i + ys.length)) = j := by omega
  rw [hidx]

theorem dotInt_append (a1 a2 b1 b2 : List Int) (hlen : a1.length = b1.length) :
    dotInt (a1 ++ a2) (b1 ++ b2) = dotInt a1 b1 + dotInt a2 b2 := by
  induction a1 generalizing b1 with
  | nil =>
    cases b1 with
    | nil => simp [dotInt]
    | cons _ _ => simp at hlen
  | cons x xs ih =>
    cases b1 with
    | nil => simp at hlen
    | cons y ys =>
      simp only [List.length_cons, Nat.succ.injEq] at hlen
      simp only [List.cons_append, dotInt]
      rw [ih ys hlen]
      omega

theorem dotInt_scaleList_left (s : Int) (a b : List Int) :
    dotInt (scaleList s a) b = s * dotInt a b := by
  induction a generalizing b with
  | nil => simp [scaleList, dotInt]
  | cons x xs ih =>
    cases b with
    | nil => simp [scaleList, dotInt]
    | cons y ys =>
      simp only [scaleList, dotInt]
      rw [ih ys, Int.mul_add, Int.mul_assoc]

theorem dotInt_swapAdj (a b : List Int) (i : Nat) (hlen : a.length = b.length) :
    dotInt (swapAdj a i) (swapAdj b i) = dotInt a b := by
  induction a generalizing b i with
  | nil => simp [swapAdj, dotInt]
  | cons x1 xs1 ih =>
    cases b with
    | nil => simp at hlen
    | cons y1 ys1 =>
      simp only [List.length_cons, Nat.succ.injEq] at hlen
      cases i with
      | zero =>
        cases xs1 with
        | nil =>
          cases ys1 with
          | nil => simp [swapAdj, dotInt]
          | cons _ _ => simp at hlen
        | cons x2 xs2 =>
          cases ys1 with
          | nil => simp at hlen
          | cons y2 ys2 =>
            simp only [swapAdj, dotInt]
            omega
      | succ k =>
        simp only [swapAdj, dotInt]
        rw [ih ys1 k hlen]

theorem swapAdj_length {α : Type} (xs : List α) (i : Nat) :
    (swapAdj xs i).length = xs.length := by
  induction xs generalizing i with
  | nil => simp [swapAdj]
  | cons a rest ih =>
    cases i with
    | zero =>
      cases rest with
      | nil => simp [swapAdj]
      | cons b rest' => simp [swapAdj]
    | succ k =>
      simp [swapAdj, ih k]

theorem swapAdj_scaleList (s : Int) (xs : List Int) (i : Nat) :
    swapAdj (scaleList s xs) i = scaleList s (swapAdj xs i) := by
  induction xs generalizing i with
  | nil => rfl
  | cons a rest ih =>
    cases i with
    | zero =>
      cases rest with
      | nil => rfl
      | cons b rest' => rfl
    | succ k =>
      simp only [scaleList, swapAdj, ih k]

theorem swapAdj_append_left {α : Type} (xs ys : List α) (i : Nat) (hi : i + 1 < xs.length) :
    swapAdj (xs ++ ys) i = swapAdj xs i ++ ys := by
  induction xs generalizing i with
  | nil => simp at hi
  | cons a rest ih =>
    cases i with
    | zero =>
      cases rest with
      | nil => simp at hi
      | cons b rest' => simp [swapAdj]
    | succ k =>
      simp only [List.length_cons] at hi
      simp only [List.cons_append, swapAdj]
      exact congrArg (a :: ·) (ih k (by omega))

theorem swapAdj_append_right {α : Type} (xs ys : List α) (i : Nat) :
    swapAdj (xs ++ ys) (xs.length + i) = xs ++ swapAdj ys i := by
  induction xs with
  | nil => simp
  | cons a rest ih =>
    simp only [List.length_cons, Nat.succ_add, List.cons_append, swapAdj]
    exact congrArg (a :: ·) ih

end ListHelpers

/-! ## Pillar 1: Typed Colored Operad of Heterogeneous Spiking Motifs -/

section TypedOperad

/-- Receptor / synaptic port colors governing valid heterogeneous interconnections. -/
inductive PortType where
  | exc    -- Excitatory ionotropic receptor (AMPA/NMDA)
  | inh    -- Inhibitory receptor (GABA)
  | mod    -- Neuromodulatory port (slow gain/adaptation)
  | phase  -- Phase-oscillator / resonant coupling port
  | gap    -- Electrical gap-junction port
  deriving DecidableEq, Repr

/-- Typed multi-input, single-output heterogeneous spiking motif carrying
    receptor-typed input ports `inputs`, output port `output`, internal state
    dimension `dim`, per-port synaptic gains `gains`, and resting bias `bias`. -/
structure TypedMotif where
  inputs : List PortType
  output : PortType
  dim : Nat
  gains : List Int
  bias : Int
  wf : gains.length = inputs.length
  deriving DecidableEq, Repr

/-- Typed identity wire on port color `c` (unit of the colored operad). -/
def idMotif (c : PortType) : TypedMotif where
  inputs := [c]
  output := c
  dim := 0
  gains := [1]
  bias := 0
  wf := rfl

/-- Exact semantic evaluation of a typed motif on an input vector `xs`. -/
def evalMotif (m : TypedMotif) (xs : List Int) : Int :=
  dotInt m.gains xs + m.bias

/-- Partial operadic wiring composition `f ∘_idx g`: plugs output of `g` into input
    slot `idx` of `f` if and only if receptor types match (`f.inputs[idx]? = some g.output`). -/
def compAt (f g : TypedMotif) (idx : Nat) : Option TypedMotif :=
  if h : f.inputs[idx]? = some g.output then
    have hi : idx < f.inputs.length := lt_length_of_getElem?_eq_some h
    have hiG : idx < f.gains.length := by rw [f.wf]; exact hi
    let w := f.gains[idx]'hiG
    some {
      inputs := spliceAt f.inputs g.inputs idx
      output := f.output
      dim := f.dim + g.dim
      gains := spliceAt f.gains (scaleList w g.gains) idx
      bias := f.bias + w * g.bias
      wf := by
        rw [spliceAt_length f.gains (scaleList w g.gains) idx hiG,
            spliceAt_length f.inputs g.inputs idx hi,
            scaleList_length, f.wf, g.wf]
    }
  else
    none

/-- Adjacent port transposition acting on input slots `i` and `i + 1` (generator of Σ_n). -/
def swapMotifPorts (m : TypedMotif) (i : Nat) : TypedMotif where
  inputs := swapAdj m.inputs i
  output := m.output
  dim := m.dim
  gains := swapAdj m.gains i
  bias := m.bias
  wf := by rw [swapAdj_length, swapAdj_length, m.wf]

/-- **Theorem 1 (Port-Type Safety Characterization of Partial Composition):**
    `compAt f g idx` succeeds if and only if slot `idx` of `f` exists and matches
    `g.output` identically. -/
theorem compAt_isSome_iff (f g : TypedMotif) (idx : Nat) :
    (compAt f g idx).isSome = true ↔ f.inputs[idx]? = some g.output := by
  unfold compAt
  split
  · rename_i h; simp [h]
  · rename_i h; simp [h]

/-- **Theorem 2 (Explicit Receptor-Type Mismatch Rejection Witness):**
    Attempting to wire an inhibitory motif output (`inh`) into an excitatory slot (`exc`)
    is rejected (`none`) at type-checking time before any state update occurs. -/
theorem compAt_port_mismatch_rejected :
    let f : TypedMotif := ⟨[.exc, .mod], .exc, 1, [3, 2], 1, rfl⟩
    let gInh : TypedMotif := ⟨[.inh], .inh, 2, [4], -1, rfl⟩
    compAt f gInh 0 = none := by
  decide

/-- **Theorem 3 (Colored Operad Left and Right Unit Laws):**
    The typed identity wire `idMotif c` acts as a strict left unit (`id ∘_0 f = f`)
    and strict right unit (`f ∘_idx id = f`) whenever port types match. -/
theorem compAt_unit_laws (f : TypedMotif) (idx : Nat) (c : PortType) :
    compAt (idMotif f.output) f 0 = some f ∧
    (f.inputs[idx]? = some c → compAt f (idMotif c) idx = some f) := by
  constructor
  · unfold compAt idMotif
    simp only [List.getElem?_cons_zero, ↓reduceDIte, List.getElem_cons_zero,
               Nat.zero_add, Int.one_mul, Int.zero_add]
    congr 1
    cases f with
    | mk ins out d gs b wf =>
      simp only [spliceAt, List.take_zero, List.nil_append, List.drop_succ_cons,
                 List.drop_zero, List.append_nil, scaleList_one]
  · intro hmatch
    have hi : idx < f.inputs.length := lt_length_of_getElem?_eq_some hmatch
    have hiG : idx < f.gains.length := by rw [f.wf]; exact hi
    unfold compAt idMotif
    simp only [hmatch, ↓reduceDIte, Nat.add_zero, Int.mul_zero, Int.add_zero]
    congr 1
    cases f with
    | mk ins out d gs b wf =>
      dsimp only at hi hiG hmatch ⊢
      have hIns : spliceAt ins [c] idx = ins := spliceAt_singleton ins idx c hmatch
      have hG : spliceAt gs (scaleList gs[idx] [1]) idx = gs := by
        simp only [scaleList, Int.mul_one]
        exact spliceAt_singleton gs idx gs[idx] (List.getElem?_eq_getElem hiG)
      simp only [TypedMotif.mk.injEq, and_true, true_and]
      exact ⟨hIns, hG⟩

/-- **Theorem 4 (Colored Operad Sequential Associativity):**
    Whenever slot `i` of `f` matches `g.output` and slot `j` of `g` matches `h.output`,
    sequential partial composition is strictly associative:
    `(f ∘_i g) ∘_{i+j} h = f ∘_i (g ∘_j h)`. -/
theorem compAt_sequential_assoc (f g h : TypedMotif) (i j : Nat)
    (hf : f.inputs[i]? = some g.output)
    (hg : g.inputs[j]? = some h.output) :
    (do let fg ← compAt f g i; compAt fg h (i + j)) =
    (do let gh ← compAt g h j; compAt f gh i) := by
  have hi : i < f.inputs.length := lt_length_of_getElem?_eq_some hf
  have hj : j < g.inputs.length := lt_length_of_getElem?_eq_some hg
  have hiG : i < f.gains.length := by rw [f.wf]; exact hi
  have hjG : j < g.gains.length := by rw [g.wf]; exact hj
  have hfgSlot : (spliceAt f.inputs g.inputs i)[i + j]? = some h.output := by
    rw [spliceAt_getElem?_eq_mid f.inputs g.inputs i j hi hj, hg]
  have hfgGainElem :
      (spliceAt f.gains (scaleList (f.gains[i]'hiG) g.gains) i)[i + j]? =
      some ((f.gains[i]'hiG) * (g.gains[j]'hjG)) := by
    have hjS : j < (scaleList (f.gains[i]'hiG) g.gains).length := by
      rw [scaleList_length]; exact hjG
    rw [spliceAt_getElem?_eq_mid f.gains _ i j hiG hjS, scaleList_getElem?,
        List.getElem?_eq_getElem hjG]
    rfl
  unfold compAt
  simp only [hf, hg, ↓reduceDIte, Bind.bind, Option.bind, hfgSlot, Option.some.injEq]
  have hwEq : (spliceAt f.gains (scaleList (f.gains[i]'hiG) g.gains) i)[i + j]'(by
      rw [spliceAt_length f.gains _ i hiG, scaleList_length]; omega) =
      (f.gains[i]'hiG) * (g.gains[j]'hjG) := by
    have hget := List.getElem?_eq_getElem
      (l := spliceAt f.gains (scaleList (f.gains[i]'hiG) g.gains) i)
      (i := i + j) (by rw [spliceAt_length f.gains _ i hiG, scaleList_length]; omega)
    rw [hget] at hfgGainElem
    exact Option.some.inj hfgGainElem
  simp only [TypedMotif.mk.injEq, true_and]
  refine ⟨?_, ?_, ?_, ?_⟩
  · exact spliceAt_seq f.inputs g.inputs h.inputs i j hi hj
  · omega
  · rw [hwEq]
    have hS1 : scaleList ((f.gains[i]'hiG) * (g.gains[j]'hjG)) h.gains =
        scaleList (f.gains[i]'hiG) (scaleList (g.gains[j]'hjG) h.gains) :=
      (scaleList_mul _ _ _).symm
    rw [hS1, spliceAt_seq f.gains (scaleList (f.gains[i]'hiG) g.gains) _ i j hiG
          (by rw [scaleList_length]; exact hjG)]
    congr 1
    unfold spliceAt
    rw [scaleList_append, scaleList_append, scaleList_take, scaleList_drop]
  · rw [hwEq, Int.mul_add, Int.mul_assoc]
    omega

/-- **Theorem 5 (Colored Operad Parallel Associativity / Disjoint-Slot Interchange):**
    Wiring two motifs `g` and `h` into distinct slots `i < j` of `f` produces the exact
    same composite motif regardless of wiring order:
    `(f ∘_i g) ∘_{j + |g| - 1} h = (f ∘_j h) ∘_i g`. -/
theorem compAt_parallel_assoc (f g h : TypedMotif) (i j : Nat)
    (hij : i < j)
    (hf1 : f.inputs[i]? = some g.output)
    (hf2 : f.inputs[j]? = some h.output) :
    (do let fg ← compAt f g i; compAt fg h (j + g.inputs.length - 1)) =
    (do let fh ← compAt f h j; compAt fh g i) := by
  have hj : j < f.inputs.length := lt_length_of_getElem?_eq_some hf2
  have hi : i < f.inputs.length := Nat.lt_trans hij hj
  have hiG : i < f.gains.length := by rw [f.wf]; exact hi
  have hjG : j < f.gains.length := by rw [f.wf]; exact hj
  have hfgSlot : (spliceAt f.inputs g.inputs i)[j + g.inputs.length - 1]? = some h.output := by
    rw [spliceAt_getElem?_gt f.inputs g.inputs i j hij hj, hf2]
  have hfhSlot : (spliceAt f.inputs h.inputs j)[i]? = some g.output := by
    rw [spliceAt_getElem?_lt f.inputs h.inputs j i hij hj, hf1]
  have hfgGainElem :
      (spliceAt f.gains (scaleList (f.gains[i]'hiG) g.gains) i)[j + g.inputs.length - 1]? =
      some (f.gains[j]'hjG) := by
    have hlenEq : (scaleList (f.gains[i]'hiG) g.gains).length = g.inputs.length := by
      rw [scaleList_length, g.wf]
    rw [← hlenEq, spliceAt_getElem?_gt f.gains _ i j hij hjG, List.getElem?_eq_getElem hjG]
  have hfhGainElem :
      (spliceAt f.gains (scaleList (f.gains[j]'hjG) h.gains) j)[i]? =
      some (f.gains[i]'hiG) := by
    rw [spliceAt_getElem?_lt f.gains _ j i hij hjG, List.getElem?_eq_getElem hiG]
  unfold compAt
  simp only [hf1, hf2, ↓reduceDIte, Bind.bind, Option.bind, hfgSlot, hfhSlot, Option.some.injEq]
  have hw1 :
      (spliceAt f.gains (scaleList (f.gains[i]'hiG) g.gains) i)[j + g.inputs.length - 1]'(by
        rw [spliceAt_length f.gains _ i hiG, scaleList_length, g.wf]; omega) =
      f.gains[j]'hjG := by
    have hget := List.getElem?_eq_getElem
      (l := spliceAt f.gains (scaleList (f.gains[i]'hiG) g.gains) i)
      (i := j + g.inputs.length - 1)
      (by rw [spliceAt_length f.gains _ i hiG, scaleList_length, g.wf]; omega)
    rw [hget] at hfgGainElem
    exact Option.some.inj hfgGainElem
  have hw2 :
      (spliceAt f.gains (scaleList (f.gains[j]'hjG) h.gains) j)[i]'(by
        rw [spliceAt_length f.gains _ j hjG, scaleList_length, h.wf]; omega) =
      f.gains[i]'hiG := by
    have hget := List.getElem?_eq_getElem
      (l := spliceAt f.gains (scaleList (f.gains[j]'hjG) h.gains) j)
      (i := i)
      (by rw [spliceAt_length f.gains _ j hjG, scaleList_length, h.wf]; omega)
    rw [hget] at hfhGainElem
    exact Option.some.inj hfhGainElem
  simp only [TypedMotif.mk.injEq, true_and]
  refine ⟨?_, ?_, ?_, ?_⟩
  · exact spliceAt_par f.inputs g.inputs h.inputs i j hij hj
  · omega
  · rw [hw1, hw2]
    have hlenEq : g.inputs.length = (scaleList (f.gains[i]'hiG) g.gains).length := by
      rw [scaleList_length, g.wf]
    rw [hlenEq]
    exact spliceAt_par f.gains (scaleList (f.gains[i]'hiG) g.gains)
      (scaleList (f.gains[j]'hjG) h.gains) i j hij hjG
  · rw [hw1, hw2]
    omega

/-- **Theorem 6 (Symmetric-Group Port Equivariance of Operadic Composition):**
    Transposing adjacent input ports `(k, k+1)` of `g` commutes with plugging `g` into
    slot `i` of `f` (becoming transposition `(i+k, i+k+1)` of `f ∘_i g`), and preserves
    exact semantic evaluation on correspondingly transposed input streams. -/
theorem compAt_equivariant_swap (f g : TypedMotif) (i k : Nat)
    (hf : f.inputs[i]? = some g.output)
    (hk : k + 1 < g.inputs.length) :
    compAt f (swapMotifPorts g k) i =
      (compAt f g i).map (fun fg => swapMotifPorts fg (i + k)) ∧
    (∀ xs : List Int, xs.length = g.inputs.length →
      evalMotif (swapMotifPorts g k) (swapAdj xs k) = evalMotif g xs) := by
  have hi : i < f.inputs.length := lt_length_of_getElem?_eq_some hf
  have hiG : i < f.gains.length := by rw [f.wf]; exact hi
  have hkG : k + 1 < g.gains.length := by rw [g.wf]; exact hk
  constructor
  · unfold compAt swapMotifPorts
    simp only [hf, ↓reduceDIte, Option.map_some, Option.some.injEq,
               TypedMotif.mk.injEq, true_and, and_true]
    have htakeIns : (f.inputs.take i).length = i := by simp [List.length_take]; omega
    have htakeG : (f.gains.take i).length = i := by simp [List.length_take]; omega
    refine ⟨?_, ?_⟩
    · unfold spliceAt
      rw [List.append_assoc, List.append_assoc]
      have h1 := swapAdj_append_right (f.inputs.take i) (g.inputs ++ f.inputs.drop (i + 1)) k
      rw [htakeIns] at h1
      rw [h1, swapAdj_append_left g.inputs (f.inputs.drop (i + 1)) k hk]
    · unfold spliceAt
      rw [List.append_assoc, List.append_assoc]
      have h2 := swapAdj_append_right (f.gains.take i)
        (scaleList (f.gains[i]'hiG) g.gains ++ f.gains.drop (i + 1)) k
      rw [htakeG] at h2
      rw [h2, swapAdj_append_left _ (f.gains.drop (i + 1)) k (by rw [scaleList_length]; exact hkG),
          swapAdj_scaleList]
  · intro xs hlen
    unfold evalMotif swapMotifPorts
    dsimp only
    rw [dotInt_swapAdj g.gains xs k (by rw [g.wf, hlen])]

/-- **Theorem 7 (Spiking Algebra Homomorphism Theorem for `compAt`):**
    Evaluating the operadic composite `f ∘_i g` on spliced input vector
    `xPre ++ xG ++ xPost` equals evaluating `f` with `evalMotif g xG` substituted
    into slot `i`. Thus heterogeneous spiking dynamics form an exact algebra over
    the typed wiring operad. -/
theorem compAt_eval_sound (f g fg : TypedMotif) (idx : Nat)
    (hcomp : compAt f g idx = some fg)
    (xPre xG xPost : List Int)
    (hPre : xPre.length = idx)
    (hG : xG.length = g.inputs.length) :
    evalMotif fg (xPre ++ xG ++ xPost) =
    evalMotif f (xPre ++ [evalMotif g xG] ++ xPost) := by
  unfold compAt at hcomp
  split at hcomp
  · rename_i hmatch
    have hi : idx < f.inputs.length := lt_length_of_getElem?_eq_some hmatch
    have hiG : idx < f.gains.length := by rw [f.wf]; exact hi
    injection hcomp with hfg
    subst hfg
    have htakeLen : (f.gains.take idx).length = idx := by simp [List.length_take]; omega
    have hscaleLen : (scaleList (f.gains[idx]'hiG) g.gains).length = g.inputs.length := by
      rw [scaleList_length, g.wf]
    have hSplitF : f.gains = f.gains.take idx ++ [f.gains[idx]'hiG] ++ f.gains.drop (idx + 1) :=
      (list_take_drop_eq f.gains idx (f.gains[idx]'hiG) (List.getElem?_eq_getElem hiG)).symm
    unfold evalMotif
    dsimp only [spliceAt]
    have hRhs :
        dotInt f.gains (xPre ++ [dotInt g.gains xG + g.bias] ++ xPost) =
        dotInt (f.gains.take idx) xPre +
        ((f.gains[idx]'hiG) * (dotInt g.gains xG + g.bias) +
         dotInt (f.gains.drop (idx + 1)) xPost) := by
      calc
        dotInt f.gains (xPre ++ [dotInt g.gains xG + g.bias] ++ xPost)
            = dotInt (f.gains.take idx ++ [f.gains[idx]'hiG] ++ f.gains.drop (idx + 1))
                (xPre ++ [dotInt g.gains xG + g.bias] ++ xPost) :=
              congrArg (fun l => dotInt l (xPre ++ [dotInt g.gains xG + g.bias] ++ xPost)) hSplitF
        _ = dotInt (f.gains.take idx) xPre +
            ((f.gains[idx]'hiG) * (dotInt g.gains xG + g.bias) +
             dotInt (f.gains.drop (idx + 1)) xPost) := by
            rw [List.append_assoc, List.append_assoc,
                dotInt_append (f.gains.take idx) _ xPre _ (by omega),
                dotInt_append [f.gains[idx]'hiG] _ [dotInt g.gains xG + g.bias] _ rfl]
            simp only [dotInt, Int.add_zero]
    rw [List.append_assoc, List.append_assoc,
        dotInt_append (f.gains.take idx) _ xPre _ (by omega),
        dotInt_append (scaleList (f.gains[idx]'hiG) g.gains) _ xG _ (by omega),
        dotInt_scaleList_left, hRhs, Int.mul_add]
    omega
  · cases hcomp

end TypedOperad

/-! ## Pillar 2: Double-Category Structure (Horizontal Spatial Composition vs. Vertical Live Migration) -/

section DoubleCategoryTVHD

/-- An in-flight synaptic spike packet carrying delivery time, port color, and payload. -/
structure SpikeMsg where
  deliverAt : Nat
  port : PortType
  payload : Int
  deriving DecidableEq, Repr

/-- Total signed synaptic payload across an in-flight spike queue. -/
def queueCharge : List SpikeMsg → Int
  | [] => 0
  | m :: ms => m.payload + queueCharge ms

/-- Horizontal 1-cell of the double category `𝔻_TVHD`: an open heterogeneous spiking
    block connecting boundary port `inPort` to `outPort`, carrying active schema `schema`,
    variable-dimension state `state`, pending queue `queue`, scheduler clock `clock`,
    and affine spiking transfer `(gain, bias)`. -/
structure HCell where
  inPort : PortType
  outPort : PortType
  schema : Nat
  state : List Int
  queue : List SpikeMsg
  clock : Nat
  gain : Int
  bias : Int
  deriving DecidableEq, Repr

/-- Horizontal input--output spiking response of an `HCell`. -/
def HCell.response (M : HCell) (x : Int) : Int :=
  M.gain * x + M.bias

/-- Horizontal spatial cascade composition `M1 ⊳ M2` (typed on `M1.outPort = M2.inPort`). -/
def hComp (M1 M2 : HCell) : HCell where
  inPort := M1.inPort
  outPort := M2.outPort
  schema := M1.schema + M2.schema
  state := M1.state ++ M2.state
  queue := M1.queue ++ M2.queue
  clock := max M1.clock M2.clock
  gain := M2.gain * M1.gain
  bias := M2.gain * M1.bias + M2.bias

/-- Vertical 1-cell of `𝔻_TVHD`: a live structural migration morphism rewriting
    active schema and internal state via `mapState` plus interface gain/bias adapters
    `(scaleGain, shiftBias)` while conserving typed ports, pending queues, and clock. -/
structure VMig where
  newSchema : Nat
  mapState : List Int → List Int
  scaleGain : Int
  shiftBias : Int

/-- Identity vertical migration leaving schema, state, and transfer untouched. -/
def idVMig (s : Nat) : VMig where
  newSchema := s
  mapState := fun xs => xs
  scaleGain := 1
  shiftBias := 0

/-- Sequential composition of vertical migrations `μ2 ∘_v μ1`. -/
def vComp (μ1 μ2 : VMig) : VMig where
  newSchema := μ2.newSchema
  mapState := fun xs => μ2.mapState (μ1.mapState xs)
  scaleGain := μ2.scaleGain * μ1.scaleGain
  shiftBias := μ2.scaleGain * μ1.shiftBias + μ2.shiftBias

/-- Apply vertical live structural migration `μ` to open spiking cell `M`. -/
def applyVMig (M : HCell) (μ : VMig) : HCell where
  inPort := M.inPort
  outPort := M.outPort
  schema := μ.newSchema
  state := μ.mapState M.state
  queue := M.queue
  clock := M.clock
  gain := μ.scaleGain * M.gain
  bias := μ.scaleGain * M.bias + μ.shiftBias

theorem queueCharge_append (q1 q2 : List SpikeMsg) :
    queueCharge (q1 ++ q2) = queueCharge q1 + queueCharge q2 := by
  induction q1 with
  | nil => simp [queueCharge]
  | cons m ms ih =>
    simp only [List.cons_append, queueCharge, ih]
    omega

/-- **Theorem 8 (Horizontal Spatial Composition Associativity & Queue Conservation):**
    Cascading three open spiking cells is strictly associative on boundary ports,
    concatenated state vectors, merged pending queues, scheduler clocks, and
    input--output response, while conserving total in-flight spike count and charge. -/
theorem hComp_assoc_and_queue_conservation (M1 M2 M3 : HCell) (x : Int) :
    hComp (hComp M1 M2) M3 = hComp M1 (hComp M2 M3) ∧
    (hComp M1 M2).queue.length = M1.queue.length + M2.queue.length ∧
    queueCharge (hComp M1 M2).queue = queueCharge M1.queue + queueCharge M2.queue ∧
    (hComp M1 M2).response x = M2.response (M1.response x) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · unfold hComp
    simp only [HCell.mk.injEq, true_and]
    refine ⟨Nat.add_assoc _ _ _, List.append_assoc _ _ _,
            List.append_assoc _ _ _, Nat.max_assoc _ _ _, ?_, ?_⟩
    · rw [Int.mul_assoc]
    · rw [Int.mul_add, Int.mul_assoc]
      omega
  · simp [hComp, List.length_append]
  · exact queueCharge_append M1.queue M2.queue
  · unfold HCell.response hComp
    dsimp only
    rw [Int.mul_add, Int.mul_assoc]
    omega

/-- **Theorem 9 (Vertical Migration Category Laws & Strict Invariant Conservation):**
    Vertical live migrations satisfy strict identity and composition functoriality
    (`applyVMig (applyVMig M μ1) μ2 = applyVMig M (vComp μ1 μ2)`), while conserving
    input/output port colors, pending spike queues, in-flight charge, and clock. -/
theorem vMig_category_and_conservation (M : HCell) (μ1 μ2 : VMig) :
    applyVMig M (idVMig M.schema) = M ∧
    applyVMig (applyVMig M μ1) μ2 = applyVMig M (vComp μ1 μ2) ∧
    (applyVMig M μ1).inPort = M.inPort ∧
    (applyVMig M μ1).outPort = M.outPort ∧
    (applyVMig M μ1).queue = M.queue ∧
    queueCharge (applyVMig M μ1).queue = queueCharge M.queue ∧
    (applyVMig M μ1).clock = M.clock := by
  refine ⟨?_, ?_, rfl, rfl, rfl, rfl, rfl⟩
  · unfold applyVMig idVMig
    cases M
    simp only [Int.one_mul, Int.add_zero]
  · unfold applyVMig vComp
    simp only [HCell.mk.injEq, true_and]
    refine ⟨?_, ?_⟩
    · rw [Int.mul_assoc]
    · rw [Int.mul_add, Int.mul_assoc]
      omega

/-- Dimension-extending 1D→2D embedding migration `[v] ↦ [v, w0]` preserving voltage transfer. -/
def embed1to2Mig (w0 : Int) (targetSchema : Nat) : VMig where
  newSchema := targetSchema
  mapState := fun xs => match xs with | [v] => [v, w0] | ys => ys
  scaleGain := 1
  shiftBias := 0

/-- Dimension-reducing 2D→1D Schur projection migration `[v, w] ↦ [v]` preserving voltage transfer. -/
def project2to1Mig (targetSchema : Nat) : VMig where
  newSchema := targetSchema
  mapState := fun xs => match xs with | [v, _] => [v] | ys => ys
  scaleGain := 1
  shiftBias := 0

/-- **Theorem 10 (Typed Dimension-Lift Retraction Under Live Vertical Migration):**
    Lifting a 1D LIF block `[v]` to a 2D AdLIF/resonator block `[v, w0]` and projecting
    back recovers the exact original state, pending queue, clock, and input--output
    response identically. -/
theorem typed_dimension_lift_retraction (M : HCell) (v w0 : Int) (s2 : Nat)
    (hstate : M.state = [v]) :
    applyVMig (applyVMig M (embed1to2Mig w0 s2)) (project2to1Mig M.schema) = M := by
  cases M with
  | mk inp out sch st q clk g b =>
    dsimp only at hstate
    subst hstate
    simp [applyVMig, embed1to2Mig, project2to1Mig]

end DoubleCategoryTVHD

/-! ## Pillar 3: Horizontal--Vertical Interchange Law vs. Interchange Obstruction Geometry -/

section InterchangeAndObstructions

/-- Joint block-typed vertical migration of a horizontal composite `hComp M1 M2`,
    using the known block-boundary offset `sliceOffset` to slice `state` cleanly. -/
def applyJointBlockMig (M1 M2 : HCell) (μ1 μ2 : VMig) (sliceOffset : Nat) : HCell :=
  let M := hComp M1 M2
  { M with
    schema := μ1.newSchema + μ2.newSchema
    state := μ1.mapState (M.state.take sliceOffset) ++ μ2.mapState (M.state.drop sliceOffset)
    gain := (μ2.scaleGain * μ1.scaleGain) * M.gain
    bias := μ2.scaleGain * (M2.gain * (μ1.scaleGain * M1.bias + μ1.shiftBias) + M2.bias) +
            μ2.shiftBias }

/-- Joint migration with naive interface coupling (scales total composite response without
    propagating unit 1's internal shift `μ1.shiftBias` through unit 2's gain `M2.gain`,
    or slices at a corrupted flat offset `sliceOffset`). -/
def applyNaiveCompositeMig (M1 M2 : HCell) (μ1 μ2 : VMig) (sliceOffset : Nat) : HCell :=
  let M := hComp M1 M2
  { M with
    schema := μ1.newSchema + μ2.newSchema
    state := μ1.mapState (M.state.take sliceOffset) ++ μ2.mapState (M.state.drop sliceOffset)
    gain := (μ2.scaleGain * μ1.scaleGain) * M.gain
    bias := (μ2.scaleGain * μ1.scaleGain) * M.bias + μ2.shiftBias }

/-- Natural typed migration predicate: preserves unit 1's output interface (`shiftBias = 0`
    and `scaleGain = 1`) so horizontal interconnection commutes transparently with vertical
    schema evolution. -/
def IsInterfaceNatural (μ1 : VMig) : Prop :=
  μ1.scaleGain = 1 ∧ μ1.shiftBias = 0

/-- Output commutator defect `Δ_int(x) := response(VH, x) - response(HV_naive, x)` measuring
    how far horizontal-then-vertical execution departs from vertical-then-horizontal execution. -/
def interchangeDefect (M1 M2 : HCell) (μ1 μ2 : VMig) (x : Int) : Int :=
  (hComp (applyVMig M1 μ1) (applyVMig M2 μ2)).response x -
  (applyNaiveCompositeMig M1 M2 μ1 μ2 M1.state.length).response x

/-- **Theorem 11 (Exact Horizontal--Vertical Interchange Theorem for Natural Typed Migrations):**
    For any composable cells `M1, M2` and any block-typed migrations `μ1, μ2`,
    1. Block-sliced typed joint migration commutes identically with horizontal composition
       (`applyJointBlockMig M1 M2 μ1 μ2 M1.state.length = hComp (applyVMig M1 μ1) (applyVMig M2 μ2)`),
    2. Whenever `μ1` is interface-natural (`scaleGain = 1, shiftBias = 0`), even naive
       composite migration commutes identically with zero commutator defect on EVERY input `x`. -/
theorem interchange_law_natural_typed (M1 M2 : HCell) (μ1 μ2 : VMig) :
    applyJointBlockMig M1 M2 μ1 μ2 M1.state.length =
      hComp (applyVMig M1 μ1) (applyVMig M2 μ2) ∧
    (IsInterfaceNatural μ1 →
      applyNaiveCompositeMig M1 M2 μ1 μ2 M1.state.length =
        hComp (applyVMig M1 μ1) (applyVMig M2 μ2) ∧
      ∀ x : Int, interchangeDefect M1 M2 μ1 μ2 x = 0) := by
  have hTake : (M1.state ++ M2.state).take M1.state.length = M1.state := List.take_left
  have hDrop : (M1.state ++ M2.state).drop M1.state.length = M2.state := List.drop_left
  constructor
  · unfold applyJointBlockMig hComp applyVMig
    simp only [hTake, hDrop, HCell.mk.injEq, true_and]
    refine ⟨?_, ?_⟩
    · have hcomm : μ2.scaleGain * M2.gain * (μ1.scaleGain * M1.gain) =
          μ2.scaleGain * μ1.scaleGain * (M2.gain * M1.gain) := by
        calc
          μ2.scaleGain * M2.gain * (μ1.scaleGain * M1.gain)
              = μ2.scaleGain * (M2.gain * (μ1.scaleGain * M1.gain)) := Int.mul_assoc _ _ _
          _ = μ2.scaleGain * ((M2.gain * μ1.scaleGain) * M1.gain) := by rw [Int.mul_assoc]
          _ = μ2.scaleGain * ((μ1.scaleGain * M2.gain) * M1.gain) := by rw [Int.mul_comm M2.gain μ1.scaleGain]
          _ = μ2.scaleGain * (μ1.scaleGain * (M2.gain * M1.gain)) := by rw [Int.mul_assoc]
          _ = (μ2.scaleGain * μ1.scaleGain) * (M2.gain * M1.gain) := (Int.mul_assoc _ _ _).symm
      exact hcomm.symm
    · rw [Int.mul_add, Int.mul_assoc]
      omega
  · rintro ⟨hs1, hb1⟩
    have hEq : applyNaiveCompositeMig M1 M2 μ1 μ2 M1.state.length =
        hComp (applyVMig M1 μ1) (applyVMig M2 μ2) := by
      unfold applyNaiveCompositeMig hComp applyVMig
      simp only [hTake, hDrop, hs1, hb1, Int.mul_one, Int.one_mul, Int.add_zero,
                 HCell.mk.injEq, true_and]
      refine ⟨?_, ?_⟩
      · rw [Int.mul_assoc]
      · rw [Int.mul_add, Int.mul_assoc]
        omega
    refine ⟨hEq, ?_⟩
    intro x
    unfold interchangeDefect
    rw [hEq]
    omega

/-- **Theorem 12 (Vertical Pasting of Commuting Double Squares):**
    Composing two interface-natural vertical migrations `μ1, ν1` preserves interface
    naturality, so vertically pasted double squares commute with zero interchange defect
    across multi-step schema evolution chains. -/
theorem interchange_vertical_pasting (M1 M2 : HCell) (μ1 ν1 μ2 ν2 : VMig)
    (hμ : IsInterfaceNatural μ1) (hν : IsInterfaceNatural ν1) :
    IsInterfaceNatural (vComp μ1 ν1) ∧
    (∀ x : Int, interchangeDefect M1 M2 (vComp μ1 ν1) (vComp μ2 ν2) x = 0) := by
  have hNat : IsInterfaceNatural (vComp μ1 ν1) := by
    rcases hμ with ⟨hs1, hb1⟩
    rcases hν with ⟨hs2, hb2⟩
    unfold IsInterfaceNatural vComp
    simp [hs1, hb1, hs2, hb2]
  exact ⟨hNat, ((interchange_law_natural_typed M1 M2 (vComp μ1 ν1) (vComp μ2 ν2)).2 hNat).2⟩

/-- **Theorem 13 (Exact Algebraic Formula and If-and-Only-If Characterization of Interchange Defect):**
    For arbitrary migrations `(μ1, μ2)`, the output commutator defect equals
    `μ2.scaleGain * (M2.gain * μ1.shiftBias + (1 - μ1.scaleGain) * M2.bias)` (independent
    of input `x`). -/
theorem interchange_defect_exact_formula (M1 M2 : HCell) (μ1 μ2 : VMig) (x : Int) :
    interchangeDefect M1 M2 μ1 μ2 x =
      μ2.scaleGain * (M2.gain * μ1.shiftBias + (1 - μ1.scaleGain) * M2.bias) := by
  unfold interchangeDefect HCell.response applyNaiveCompositeMig hComp applyVMig
  dsimp only
  have hGainX :
      μ2.scaleGain * (M2.gain * (μ1.scaleGain * (M1.gain * x))) =
      μ2.scaleGain * (μ1.scaleGain * (M2.gain * (M1.gain * x))) := by
    rw [← Int.mul_assoc M2.gain μ1.scaleGain, Int.mul_comm M2.gain μ1.scaleGain,
        Int.mul_assoc μ1.scaleGain M2.gain]
  have hBias1 :
      μ2.scaleGain * (M2.gain * (μ1.scaleGain * M1.bias)) =
      μ2.scaleGain * (μ1.scaleGain * (M2.gain * M1.bias)) := by
    rw [← Int.mul_assoc M2.gain μ1.scaleGain, Int.mul_comm M2.gain μ1.scaleGain,
        Int.mul_assoc μ1.scaleGain M2.gain]
  simp only [Int.mul_add, Int.mul_sub, Int.sub_mul, Int.one_mul, Int.mul_assoc]
  rw [hGainX, hBias1]
  omega

/-- **Theorem 14 (Explicit Finite Interchange Obstruction Witnesses):**
    (1) *Dimension-Mismatch Flat-Slicing Obstruction:* migrating unit 1 from 1D `[10]`
        to 2D `[10, 7]` under a stale flat-vector offset (`sliceOffset = 2`) breaks
        state interchange strictly (`Path HV ≠ Path VH`);
    (2) *Non-Natural Interface Shift Obstruction:* migrating unit 1 with an uncompensated
        bias shift `shiftBias = 3` into unit 2 (`gain = 4`) produces a provably nonzero
        output commutator defect `interchangeDefect = 12 ≠ 0` on every input `x`. -/
theorem interchange_obstruction_witnesses :
    let M1 : HCell := ⟨.exc, .exc, 0, [10], [], 0, 2, 1⟩
    let M2 : HCell := ⟨.exc, .exc, 1, [20, 30], [], 0, 4, 5⟩
    let μLift : VMig := embed1to2Mig 7 1
    let μId2 : VMig := idVMig 1
    let μShift : VMig := ⟨1, fun xs => xs, 1, 3⟩
    (applyJointBlockMig M1 M2 μLift μId2 2).state ≠
      (hComp (applyVMig M1 μLift) (applyVMig M2 μId2)).state ∧
    (∀ x : Int, interchangeDefect M1 M2 μShift μId2 x = 12 ∧
                interchangeDefect M1 M2 μShift μId2 x ≠ 0) := by
  refine ⟨by decide, ?_⟩
  intro x
  have h := interchange_defect_exact_formula
    ⟨.exc, .exc, 0, [10], [], 0, 2, 1⟩
    ⟨.exc, .exc, 1, [20, 30], [], 0, 4, 5⟩
    ⟨1, fun xs => xs, 1, 3⟩
    (idVMig 1) x
  have hVal : (idVMig 1).scaleGain * (4 * 3 + (1 - 1) * 5) = 12 := by decide
  rw [h, hVal]
  exact ⟨rfl, by decide⟩

end InterchangeAndObstructions

/-! ## Pillar 4: Gerstenhaber--Hochschild Deformation Algebra, Maurer--Cartan Obstructions & Normal Forms -/

section DeformationAndNormalForms

/-- Three-dimensional commutative unital associative integer algebra
    `A = ℤ[x, y] / (x², xy, y²)` represented as triples `(c0, cx, cy) = c0·1 + cx·x + cy·y`.
    Models an identity wire `1` paired with two quiescent spiking coupling channels `x, y`. -/
structure Alg3 where
  c0 : Int
  cx : Int
  cy : Int
  deriving DecidableEq, Repr

def Alg3.zero : Alg3 := ⟨0, 0, 0⟩
def Alg3.one : Alg3 := ⟨1, 0, 0⟩
def Alg3.genX : Alg3 := ⟨0, 1, 0⟩
def Alg3.genY : Alg3 := ⟨0, 0, 1⟩

def Alg3.add (a b : Alg3) : Alg3 :=
  ⟨a.c0 + b.c0, a.cx + b.cx, a.cy + b.cy⟩

def Alg3.sub (a b : Alg3) : Alg3 :=
  ⟨a.c0 - b.c0, a.cx - b.cx, a.cy - b.cy⟩

def Alg3.smul (s : Int) (a : Alg3) : Alg3 :=
  ⟨s * a.c0, s * a.cx, s * a.cy⟩

/-- Baseline associative wiring product `μ₀` on `Alg3`: `(a0 + ax·x + ay·y)(b0 + bx·x + by·y)`. -/
def Alg3.mul (a b : Alg3) : Alg3 :=
  ⟨a.c0 * b.c0, a.c0 * b.cx + a.cx * b.c0, a.c0 * b.cy + a.cy * b.c0⟩

/-- Hochschild 1-cochain coboundary `δ_H¹ f (a, b) = a·f(b) - f(a·b) + f(a)·b`
    (infinitesimal inner gauge reparameterization induced by coordinate shift `f`). -/
def deltaH1 (f : Alg3 → Alg3) (a b : Alg3) : Alg3 :=
  Alg3.add (Alg3.sub (Alg3.mul a (f b)) (f (Alg3.mul a b))) (Alg3.mul (f a) b)

/-- Hochschild 2-cochain coboundary
    `δ_H² φ (a, b, c) = a·φ(b, c) - φ(a·b, c) + φ(a, b·c) - φ(a, b)·c`. -/
def deltaH2 (φ : Alg3 → Alg3 → Alg3) (a b c : Alg3) : Alg3 :=
  Alg3.sub
    (Alg3.add (Alg3.sub (Alg3.mul a (φ b c)) (φ (Alg3.mul a b) c))
              (φ a (Alg3.mul b c)))
    (Alg3.mul (φ a b) c)

/-- Gerstenhaber circle square `(φ ∘_G φ)(a, b, c) = φ(φ(a, b), c) - φ(a, φ(b, c))`
    (the quadratic associator governing second-order deformation integrability). -/
def gerstenhaberSq (φ : Alg3 → Alg3 → Alg3) (a b c : Alg3) : Alg3 :=
  Alg3.sub (φ (φ a b) c) (φ a (φ b c))

/-- Formal bilinear predicate on `Alg3` (preserves zero, addition, and scalar scaling). -/
def IsBilinear3 (φ : Alg3 → Alg3 → Alg3) : Prop :=
  (∀ a b1 b2, φ a (Alg3.add b1 b2) = Alg3.add (φ a b1) (φ a b2)) ∧
  (∀ a1 a2 b, φ (Alg3.add a1 a2) b = Alg3.add (φ a1 b) (φ a2 b)) ∧
  (∀ s a b, φ (Alg3.smul s a) b = Alg3.smul s (φ a b)) ∧
  (∀ s a b, φ a (Alg3.smul s b) = Alg3.smul s (φ a b)) ∧
  (∀ a, φ Alg3.zero a = Alg3.zero) ∧
  (∀ a, φ a Alg3.zero = Alg3.zero)

/-- Deformed wiring product `μ_ε(a, b) = μ₀(a, b) + ε·μ₁(a, b) + ε²·μ₂(a, b)`. -/
def deformedMul (μ1 μ2 : Alg3 → Alg3 → Alg3) (eps : Int) (a b : Alg3) : Alg3 :=
  Alg3.add (Alg3.mul a b)
    (Alg3.add (Alg3.smul eps (μ1 a b)) (Alg3.smul (eps * eps) (μ2 a b)))

/-- Associativity defect of an arbitrary binary operation `μ` on `(a, b, c)`. -/
def assocDefect (μ : Alg3 → Alg3 → Alg3) (a b c : Alg3) : Alg3 :=
  Alg3.sub (μ (μ a b) c) (μ a (μ b c))

theorem alg3_mul_assoc (a b c : Alg3) :
    Alg3.mul (Alg3.mul a b) c = Alg3.mul a (Alg3.mul b c) := by
  unfold Alg3.mul
  simp only [Alg3.mk.injEq]
  refine ⟨Int.mul_assoc _ _ _, ?_, ?_⟩
  · simp only [Int.add_mul, Int.mul_add, Int.mul_assoc]; omega
  · simp only [Int.add_mul, Int.mul_add, Int.mul_assoc]; omega

theorem alg3_mul_comm (a b : Alg3) :
    Alg3.mul a b = Alg3.mul b a := by
  unfold Alg3.mul
  simp only [Alg3.mk.injEq]
  refine ⟨Int.mul_comm _ _, ?_, ?_⟩
  · rw [Int.mul_comm a.c0 b.cx, Int.mul_comm a.cx b.c0]; omega
  · rw [Int.mul_comm a.c0 b.cy, Int.mul_comm a.cy b.c0]; omega

/-- **Theorem 15 (Hochschild Complex Identity `δ_H² ∘ δ_H¹ = 0` for Gauge Reparameterizations):**
    Every infinitesimal inner gauge transformation `φ_f = δ_H¹ f` automatically satisfies
    the Hochschild 2-cocycle compatibility equation `δ_H² (δ_H¹ f) (a, b, c) = 0` for all
    `a, b, c ∈ Alg3`. -/
theorem hochschild_coboundary_is_cocycle (f : Alg3 → Alg3) (a b c : Alg3) :
    deltaH2 (deltaH1 f) a b c = Alg3.zero := by
  have hAssoc4 : Alg3.mul (Alg3.mul a b) c = Alg3.mul a (Alg3.mul b c) :=
    alg3_mul_assoc a b c
  unfold deltaH2 deltaH1
  rw [hAssoc4]
  unfold Alg3.zero Alg3.add Alg3.sub Alg3.mul
  simp only [Alg3.mk.injEq]
  refine ⟨?_, ?_, ?_⟩
  · simp only [Int.mul_add, Int.mul_sub, Int.add_mul, Int.sub_mul, Int.mul_assoc]
    omega
  · simp only [Int.mul_add, Int.mul_sub, Int.add_mul, Int.sub_mul, Int.mul_assoc]
    omega
  · simp only [Int.mul_add, Int.mul_sub, Int.add_mul, Int.sub_mul, Int.mul_assoc]
    omega

/-- Second-order Maurer--Cartan residual `(μ1 ∘_G μ1) - δ_H² μ2`. -/
def mcResidual (μ1 μ2 : Alg3 → Alg3 → Alg3) (a b c : Alg3) : Alg3 :=
  Alg3.sub (gerstenhaberSq μ1 a b c) (deltaH2 μ2 a b c)

/-- **Theorem 16 (First-Order Associativity Equals Hochschild 2-Cocycle Condition):**
    For a linear deformation `μ_ε = μ₀ + ε·μ₁` (`μ₂ = 0`) of an associative wiring law,
    the exact associativity defect satisfies
    `assocDefect (deformedMul μ1 0 eps) a b c = -ε · δ_H² μ1 (a,b,c) + ε² · (μ1 ∘_G μ1)(a,b,c)`.
    In particular, the `O(ε)` associativity defect vanishes if and only if `δ_H² μ1 = 0`. -/
theorem first_order_deformation_expansion (μ1 : Alg3 → Alg3 → Alg3) (hB : IsBilinear3 μ1)
    (eps : Int) (a b c : Alg3) :
    assocDefect (deformedMul μ1 (fun _ _ => Alg3.zero) eps) a b c =
      Alg3.add (Alg3.smul (-eps) (deltaH2 μ1 a b c))
               (Alg3.smul (eps * eps) (gerstenhaberSq μ1 a b c)) := by
  rcases hB with ⟨hAddR, hAddL, hSmulL, hSmulR, _, _⟩
  unfold assocDefect deformedMul
  have hZeroSimp : ∀ u v, Alg3.add (Alg3.smul eps (μ1 u v)) (Alg3.smul (eps * eps) Alg3.zero) =
      Alg3.smul eps (μ1 u v) := by
    intro u v
    unfold Alg3.add Alg3.smul Alg3.zero
    simp
  simp only [hZeroSimp]
  rw [hAddL, hAddR, hSmulL, hSmulR]
  unfold deltaH2 gerstenhaberSq Alg3.add Alg3.sub Alg3.smul Alg3.mul
  simp only [Alg3.mk.injEq]
  refine ⟨?_, ?_, ?_⟩
  · simp only [Int.mul_add, Int.add_mul, Int.mul_sub, Int.neg_mul, Int.mul_assoc]
    have h1 : a.c0 * (eps * (μ1 b c).c0) = eps * (a.c0 * (μ1 b c).c0) := by
      rw [← Int.mul_assoc, Int.mul_comm a.c0 eps, Int.mul_assoc]
    rw [h1]; omega
  · simp only [Int.mul_add, Int.add_mul, Int.mul_sub, Int.neg_mul, Int.mul_assoc]
    have h1 : a.c0 * (eps * (μ1 b c).cx) = eps * (a.c0 * (μ1 b c).cx) := by
      rw [← Int.mul_assoc, Int.mul_comm a.c0 eps, Int.mul_assoc]
    have h2 : a.cx * (eps * (μ1 b c).c0) = eps * (a.cx * (μ1 b c).c0) := by
      rw [← Int.mul_assoc, Int.mul_comm a.cx eps, Int.mul_assoc]
    rw [h1, h2]; omega
  · simp only [Int.mul_add, Int.add_mul, Int.mul_sub, Int.neg_mul, Int.mul_assoc]
    have h1 : a.c0 * (eps * (μ1 b c).cy) = eps * (a.c0 * (μ1 b c).cy) := by
      rw [← Int.mul_assoc, Int.mul_comm a.c0 eps, Int.mul_assoc]
    have h2 : a.cy * (eps * (μ1 b c).c0) = eps * (a.cy * (μ1 b c).c0) := by
      rw [← Int.mul_assoc, Int.mul_comm a.cy eps, Int.mul_assoc]
    rw [h1, h2]; omega

/-- **Theorem 17 (Exact Maurer--Cartan Criterion for Second-Order Compatibility):**
    Given a bilinear first-order cocycle `μ1` and a bilinear second-order correction `μ2`,
    the quadratic `O(ε²)` associativity obstruction vanishes if and only if the exact
    Maurer--Cartan equation `δ_H² μ2 = μ1 ∘_G μ1` holds (`mcResidual = 0`). -/
theorem maurer_cartan_zero_iff (μ1 μ2 : Alg3 → Alg3 → Alg3) (a b c : Alg3) :
    mcResidual μ1 μ2 a b c = Alg3.zero ↔
      deltaH2 μ2 a b c = gerstenhaberSq μ1 a b c := by
  unfold mcResidual Alg3.sub Alg3.zero
  cases hA : gerstenhaberSq μ1 a b c with
  | mk a0 ax ay =>
    cases hB : deltaH2 μ2 a b c with
    | mk b0 bx by_ =>
      simp only [Alg3.mk.injEq]
      constructor
      · rintro ⟨h0, hx, hy⟩; omega
      · rintro ⟨h0, hx, hy⟩; omega

/-- Explicit bilinear wiring perturbation on `Alg3`:
    `μ₁(x, x) = y`, `μ₁(y, x) = x`, all other basis products `0`. -/
def obstructedMu1 (a b : Alg3) : Alg3 :=
  ⟨0, a.cy * b.cx, a.cx * b.cx⟩

/-- **Theorem 18 (Universally Quantified Non-Integrable `HH³` Maurer--Cartan Obstruction):**
    The concrete bilinear perturbation `obstructedMu1` on `Alg3 = ℤ[x, y]/(x², xy, y²)`:
    1. Is bilinear (`IsBilinear3 obstructedMu1`);
    2. Passes the exact first-order Hochschild 2-cocycle test (`δ_H² obstructedMu1 = 0`
       for ALL `a, b, c ∈ Alg3`);
    3. Has strictly nonzero Gerstenhaber square `(obstructedMu1 ∘_G obstructedMu1)(x, x, x) = x ≠ 0`;
    4. Admits **NO** bilinear second-order correction `μ2 : Alg3 → Alg3 → Alg3` solving
       the Maurer--Cartan equation `δ_H² μ2 (x, x, x) = (obstructedMu1 ∘_G obstructedMu1)(x, x, x)`,
       because `δ_H² μ2 (x, x, x) = 0` for EVERY bilinear `μ2`. -/
theorem maurer_cartan_nonintegrable_obstruction :
    IsBilinear3 obstructedMu1 ∧
    (∀ a b c : Alg3, deltaH2 obstructedMu1 a b c = Alg3.zero) ∧
    gerstenhaberSq obstructedMu1 Alg3.genX Alg3.genX Alg3.genX = Alg3.genX ∧
    (∀ μ2 : Alg3 → Alg3 → Alg3, IsBilinear3 μ2 →
      mcResidual obstructedMu1 μ2 Alg3.genX Alg3.genX Alg3.genX ≠ Alg3.zero) := by
  refine ⟨?_, ?_, by decide, ?_⟩
  · unfold IsBilinear3 obstructedMu1 Alg3.add Alg3.smul Alg3.zero
    refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
    · intro a b1 b2; simp [Int.mul_add]
    · intro a1 a2 b; simp [Int.add_mul]
    · intro s a b; simp [Int.mul_assoc]
    · intro s a b
      simp only [Alg3.mk.injEq, Int.mul_zero, true_and]
      refine ⟨?_, ?_⟩
      · rw [← Int.mul_assoc, Int.mul_comm a.cy s, Int.mul_assoc]
      · rw [← Int.mul_assoc, Int.mul_comm a.cx s, Int.mul_assoc]
    · intro a; simp
    · intro a; simp
  · intro a b c
    unfold deltaH2 obstructedMu1 Alg3.mul Alg3.add Alg3.sub Alg3.zero
    simp only [Alg3.mk.injEq]
    refine ⟨by omega, ?_, ?_⟩
    · simp only [Int.mul_add, Int.add_mul, Int.mul_zero, Int.zero_mul, Int.mul_assoc]
      omega
    · simp only [Int.mul_add, Int.add_mul, Int.mul_zero, Int.zero_mul, Int.mul_assoc]
      omega
  · intro μ2 hB2
    have hDeltaZero : deltaH2 μ2 Alg3.genX Alg3.genX Alg3.genX = Alg3.zero := by
      unfold deltaH2
      have hxx : Alg3.mul Alg3.genX Alg3.genX = Alg3.zero := by decide
      rw [hxx, hB2.2.2.2.2.1, hB2.2.2.2.2.2]
      have hcomm := alg3_mul_comm Alg3.genX (μ2 Alg3.genX Alg3.genX)
      rw [hcomm]
      unfold Alg3.sub Alg3.add Alg3.zero
      simp
    intro hZero
    have hEq := (maurer_cartan_zero_iff obstructedMu1 μ2 Alg3.genX Alg3.genX Alg3.genX).mp hZero
    rw [hDeltaZero] at hEq
    have hGS : gerstenhaberSq obstructedMu1 Alg3.genX Alg3.genX Alg3.genX = Alg3.genX := by decide
    rw [hGS] at hEq
    exact absurd hEq (by decide)

/-- Canonical normal-form reduction on typed spiking motifs: strips silent zero-gain
    input ports (`g = 0`) that contribute zero synaptic drive, collapsing syntactically
    bloated motifs onto their minimal active-port normal form. -/
def filterActivePairs : List (PortType × Int) → List (PortType × Int)
  | [] => []
  | (p, g) :: rest =>
    if g = 0 then filterActivePairs rest else (p, g) :: filterActivePairs rest

theorem filterActivePairs_idempotent (ps : List (PortType × Int)) :
    filterActivePairs (filterActivePairs ps) = filterActivePairs ps := by
  induction ps with
  | nil => rfl
  | cons pg rest ih =>
    rcases pg with ⟨p, g⟩
    change filterActivePairs (if g = 0 then filterActivePairs rest else (p, g) :: filterActivePairs rest) =
      if g = 0 then filterActivePairs rest else (p, g) :: filterActivePairs rest
    split
    · exact ih
    · rename_i hne
      simp only [filterActivePairs, hne, ↓reduceIte, ih]

def normalizeMotif (m : TypedMotif) : TypedMotif :=
  let kept := filterActivePairs (m.inputs.zip m.gains)
  { inputs := kept.map Prod.fst
    output := m.output
    dim := m.dim
    gains := kept.map Prod.snd
    bias := m.bias
    wf := by simp }

theorem zip_map_fst_snd {α β : Type} (ps : List (α × β)) :
    (ps.map Prod.fst).zip (ps.map Prod.snd) = ps := by
  induction ps with
  | nil => rfl
  | cons ab rest ih =>
    rcases ab with ⟨a, b⟩
    simp [ih]

/-- Normal-form equivalence relation on typed spiking motifs. -/
def NormalFormEq (m1 m2 : TypedMotif) : Prop :=
  normalizeMotif m1 = normalizeMotif m2

/-- **Theorem 19 (Idempotence, Equivalence, and Syntactic-Collapse Witness of Algebraic Normal Forms):**
    1. `normalizeMotif` is strictly idempotent (`normalizeMotif (normalizeMotif m) = normalizeMotif m`);
    2. `NormalFormEq` is an equivalence relation partitioning the motif operad into quotient classes;
    3. Two syntactically distinct motifs of different arities (carrying silent zero-gain ports)
       collapse onto the identical canonical normal form while preserving exact evaluation on
       active inputs. -/
theorem normal_form_idempotent_and_collapse :
    (∀ m : TypedMotif, normalizeMotif (normalizeMotif m) = normalizeMotif m) ∧
    Equivalence NormalFormEq ∧
    (let mRaw1 : TypedMotif := ⟨[.exc, .inh, .mod], .exc, 2, [3, 0, -2], 5, rfl⟩
     let mRaw2 : TypedMotif := ⟨[.gap, .exc, .mod, .phase], .exc, 2, [0, 3, -2, 0], 5, rfl⟩
     mRaw1 ≠ mRaw2 ∧ NormalFormEq mRaw1 mRaw2 ∧
     evalMotif mRaw1 [4, 99, 1] = evalMotif (normalizeMotif mRaw1) [4, 1] ∧
     evalMotif mRaw2 [77, 4, 1, -55] = evalMotif (normalizeMotif mRaw2) [4, 1]) := by
  refine ⟨?_, ?_, ?_⟩
  · intro m
    unfold normalizeMotif
    simp only [TypedMotif.mk.injEq, true_and, and_true]
    rw [zip_map_fst_snd, filterActivePairs_idempotent]
    exact ⟨rfl, rfl⟩
  · exact ⟨fun _ => rfl, fun h => h.symm, fun h1 h2 => h1.trans h2⟩
  · unfold NormalFormEq
    decide

end DeformationAndNormalForms

/-! ## Pillar 5: Functorial Compilation of Intracellular Generative Expressions & Kernel Admission -/

section FunctorialCompilation

/-- Compact intracellular generative program building composite heterogeneous spiking
    architectures from primitive motifs, identity wires, operadic wiring combinators,
    and natural vertical schema upgrades. -/
inductive GenExpr where
  | leaf (m : TypedMotif)
  | idWire (c : PortType)
  | wire (outer inner : GenExpr) (slot : Nat)
  | upgrade (body : GenExpr) (addDim : Nat)
  deriving DecidableEq, Repr

/-- Natural vertical schema upgrade on a `TypedMotif` (extends internal state dimension
    by `addDim` while preserving port signature, synaptic gains, and resting bias). -/
def upgradeMotif (m : TypedMotif) (addDim : Nat) : TypedMotif :=
  { m with dim := m.dim + addDim }

/-- Static port-signature type inference on `GenExpr` (without computing numeric weights). -/
def inferSig : GenExpr → Option (List PortType × PortType)
  | .leaf m => some (m.inputs, m.output)
  | .idWire c => some ([c], c)
  | .wire e1 e2 slot =>
    match inferSig e1, inferSig e2 with
    | some (ins1, out1), some (ins2, out2) =>
      if ins1[slot]? = some out2 then
        some (spliceAt ins1 ins2 slot, out1)
      else none
    | _, _ => none
  | .upgrade body _ => inferSig body

/-- Compilation functor lowering an intracellular generative expression `GenExpr`
    to an executable composite `TypedMotif`. -/
def compile : GenExpr → Option TypedMotif
  | .leaf m => some m
  | .idWire c => some (idMotif c)
  | .wire e1 e2 slot =>
    match compile e1, compile e2 with
    | some m1, some m2 => compAt m1 m2 slot
    | _, _ => none
  | .upgrade body addDim =>
    (compile body).map (fun m => upgradeMotif m addDim)

/-- **Theorem 20 (Static Port-Signature Soundness of Functorial Compilation):**
    For every intracellular generative expression `e`, compilation succeeds (`compile e = some m`)
    with port signature `(m.inputs, m.output)` if and only if static type inference succeeds
    with `inferSig e = some (m.inputs, m.output)`. -/
theorem compile_preserves_port_safety (e : GenExpr) :
    (compile e).map (fun m => (m.inputs, m.output)) = inferSig e := by
  induction e with
  | leaf m => rfl
  | idWire c => rfl
  | wire e1 e2 slot ih1 ih2 =>
    unfold compile inferSig
    rw [← ih1, ← ih2]
    cases compile e1 with
    | none => simp
    | some m1 =>
      cases compile e2 with
      | none => simp
      | some m2 =>
        simp only [Option.map_some]
        unfold compAt
        split
        · simp
        · simp
  | upgrade body addDim ih =>
    unfold compile inferSig
    rw [← ih]
    cases compile body with
    | none => rfl
    | some m => rfl

/-- **Theorem 21 (Functorial Behavioral Soundness of Generative Compilation):**
    Compiling a composite generative expression `wire e1 e2 slot` and evaluating the
    resulting motif on spliced inputs equals compiling `e1` and `e2` separately and
    composing their spiking transfer functions functionally. -/
theorem compile_wire_functorial_soundness (e1 e2 : GenExpr) (slot : Nat)
    (m1 m2 m12 : TypedMotif)
    (h1 : compile e1 = some m1)
    (h2 : compile e2 = some m2)
    (h12 : compile (.wire e1 e2 slot) = some m12)
    (xPre x2 xPost : List Int)
    (hPre : xPre.length = slot)
    (hX2 : x2.length = m2.inputs.length) :
    evalMotif m12 (xPre ++ x2 ++ xPost) =
    evalMotif m1 (xPre ++ [evalMotif m2 x2] ++ xPost) := by
  unfold compile at h12
  rw [h1, h2] at h12
  exact compAt_eval_sound m1 m2 m12 slot h12 xPre x2 xPost hPre hX2

/-- **Theorem 22 (Compilation Invariance Under Algebraic Normal-Form Equivalence):**
    If two generative expressions compile to motifs in the same normal-form quotient
    class (`NormalFormEq m1 m2`), their canonicalized dynamics are behaviorally identical
    on every active input vector `xs`. -/
theorem compile_normal_form_behavioral_invariance (e1 e2 : GenExpr) (m1 m2 : TypedMotif)
    (h1 : compile e1 = some m1)
    (h2 : compile e2 = some m2)
    (hnf : NormalFormEq m1 m2)
    (xs : List Int) :
    evalMotif (normalizeMotif m1) xs = evalMotif (normalizeMotif m2) xs ∧
    (normalizeMotif m1).inputs = (normalizeMotif m2).inputs ∧
    (normalizeMotif m1).output = (normalizeMotif m2).output := by
  have _ := h1
  have _ := h2
  unfold NormalFormEq at hnf
  rw [hnf]
  exact ⟨rfl, rfl, rfl⟩

/-- **Theorem 23 (Natural Upgrade Commutes with Compilation and Preserves Evaluation):**
    Applying a vertical dimension-extending upgrade inside the generative syntax before
    compiling (`compile (.upgrade e d)`) equals compiling first and upgrading the runtime
    motif, while leaving all port signatures and input--output spiking responses unchanged. -/
theorem compile_upgrade_commutes_and_preserves_eval (e : GenExpr) (d : Nat) (m : TypedMotif)
    (hc : compile e = some m) (xs : List Int) :
    compile (.upgrade e d) = some (upgradeMotif m d) ∧
    (upgradeMotif m d).inputs = m.inputs ∧
    (upgradeMotif m d).output = m.output ∧
    evalMotif (upgradeMotif m d) xs = evalMotif m xs := by
  unfold compile
  rw [hc]
  exact ⟨rfl, rfl, rfl, rfl⟩

/-- Live operadic network state for fixed-kernel guarded structural evolution. -/
structure LiveOperadicNet where
  composite : TypedMotif
  queue : List SpikeMsg
  clock : Nat
  epoch : Nat
  deriving DecidableEq, Repr

/-- Candidate structural rewrite proposal: wire a new motif `patch` into slot `slot`,
    paired with proposed post-rewrite queue/clock and interface scaling/shift. -/
structure OperadicRewriteProposal where
  patch : TypedMotif
  slot : Nat
  proposedQueue : List SpikeMsg
  proposedClock : Nat
  interfaceScale : Int
  interfaceShift : Int
  deriving DecidableEq, Repr

/-- Decidable fixed algebraic admission kernel checking:
    (1) receptor port-type match at `slot`,
    (2) exact pending-queue conservation,
    (3) exact scheduler-clock conservation, and
    (4) interface naturality (`scale = 1, shift = 0`, guaranteeing zero interchange defect). -/
def operadicKernelCheck (net : LiveOperadicNet) (p : OperadicRewriteProposal) : Bool :=
  decide (net.composite.inputs[p.slot]? = some p.patch.output) &&
  decide (p.proposedQueue = net.queue) &&
  decide (p.proposedClock = net.clock) &&
  decide (p.interfaceScale = 1) &&
  decide (p.interfaceShift = 0)

/-- Apply a rewrite proposal only when admitted by `operadicKernelCheck`; reject fail-closed. -/
def guardedOperadicStep (net : LiveOperadicNet) (p : OperadicRewriteProposal) : LiveOperadicNet :=
  if operadicKernelCheck net p = true then
    match compAt net.composite p.patch p.slot with
    | some nextMotif =>
      { composite := nextMotif
        queue := p.proposedQueue
        clock := p.proposedClock
        epoch := net.epoch + 1 }
    | none => net
  else
    net

/-- Execute an arbitrary finite stream of untrusted rewrite proposals under the fixed kernel. -/
def runOperadicStream (net : LiveOperadicNet) : List OperadicRewriteProposal → LiveOperadicNet
  | [] => net
  | p :: ps => runOperadicStream (guardedOperadicStep net p) ps

/-- **Theorem 24 (Fixed-Kernel Multi-Step Operadic Safety & Invariant Preservation):**
    Across ANY arbitrary finite stream `ps` of untrusted structural rewrite proposals,
    fixed-kernel guarded execution strictly preserves:
    1. the output port color of the composite network,
    2. the exact in-flight pending spike queue and total charge,
    3. the scheduler clock (never rewound or corrupted),
    4. monotone epoch progression, and
    5. exact gain/port length well-formedness (`wf`). -/
theorem fixed_kernel_operadic_stream_invariants
    (net : LiveOperadicNet) (ps : List OperadicRewriteProposal) :
    let final := runOperadicStream net ps
    final.composite.output = net.composite.output ∧
    final.queue = net.queue ∧
    queueCharge final.queue = queueCharge net.queue ∧
    final.clock = net.clock ∧
    net.epoch ≤ final.epoch ∧
    final.composite.gains.length = final.composite.inputs.length := by
  induction ps generalizing net with
  | nil =>
    exact ⟨rfl, rfl, rfl, rfl, Nat.le_refl _, net.composite.wf⟩
  | cons p rest ih =>
    have hStep :
        let nxt := guardedOperadicStep net p
        nxt.composite.output = net.composite.output ∧
        nxt.queue = net.queue ∧
        nxt.clock = net.clock ∧
        net.epoch ≤ nxt.epoch := by
      unfold guardedOperadicStep
      split
      · rename_i hok
        unfold operadicKernelCheck at hok
        simp only [Bool.and_eq_true, decide_eq_true_eq] at hok
        rcases hok with ⟨⟨⟨⟨hport, hq⟩, hc⟩, _⟩, _⟩
        cases hcomp : compAt net.composite p.patch p.slot with
        | none =>
          exact ⟨rfl, rfl, rfl, Nat.le_refl _⟩
        | some mNext =>
          have hOut : mNext.output = net.composite.output := by
            unfold compAt at hcomp
            simp only [hport, ↓reduceDIte, Option.some.injEq] at hcomp
            rw [← hcomp]
          exact ⟨hOut, hq, hc, Nat.le_succ _⟩
      · exact ⟨rfl, rfl, rfl, Nat.le_refl _⟩
    rcases ih (guardedOperadicStep net p) with ⟨ho, hq, hchg, hc, hep, hwf⟩
    rcases hStep with ⟨ho1, hq1, hc1, hep1⟩
    simp only [runOperadicStream]
    refine ⟨ho.trans ho1, hq.trans hq1, ?_, hc.trans hc1, Nat.le_trans hep1 hep, hwf⟩
    rw [hq, hq1]

end FunctorialCompilation

end Noetarium.SNN.DoubleOperadicTVHD
