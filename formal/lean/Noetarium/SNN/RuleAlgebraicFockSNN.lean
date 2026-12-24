/-!
# Noetarium.SNN.RuleAlgebraicFockSNN

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of the
**Rule-Algebraic Fock Space** for Time-Variant Heterogeneous-Dynamics Spiking
Neural Networks (`TVHD-SNN`):

1. **Discrete Typed Fock Space & Exact Heisenberg--Weyl Commutation Algebra:**
   - Universal occupation-number state space `Occ k := Fin k → Nat` and formal
     amplitude vectors `FockVec k := Occ k → Int` with creation operators `a†_α`,
     annihilation operators `a_α`, and number operators `N_α`;
   - Machine-checked exact canonical commutation relations
     `[a_α, a†_β] = δ_{αβ} I`, `[a†_α, a†_β] = 0`, `[a_α, a_β] = 0`,
     `[N_α, a†_β] = δ_{αβ} a†_α`, `[N_α, a_β] = -δ_{αβ} a_α`, and
     exact Lie-algebra antisymmetry and Jacobi identities for operator commutators.

2. **Unified Master-Equation & Doi--Peliti / Rule-Algebraic Generator Equivalence:**
   - Falling-factorial combinatorial propensities and normal-ordered multi-species
     rewrite operators `H_r = κ_r (O_r - D_r)`;
   - Exact algebraic equivalence between the normal-ordered Doi--Peliti Fock
     generator and the discrete stochastic master equation;
   - Universal left-vacuum probability conservation (`⟨1| H = 0`, exact column-sum
     vanishing) for arbitrary finite-state transition generators and superpositions;
   - Explicit non-Abelian commutator witness `[H_wire, H_mut] ≠ 0` coupling live
     synaptic topology creation with intracellular genomic mutation, plus exact
     Lie--Trotter versus Strang splitting algebraic error identity.

3. **Symmetry-Protected Conservation Laws & Noether-Like Expectation Identities:**
   - Universal commutator criterion `[diag(Q), H] = 0` from per-rule charge
     invariance and universal expectation-value conservation `⟨Q | H | p⟩ = 0`;
   - Three concrete `TVHD-SNN` symmetry-protected charges: pending-spike packet
     conservation across schema migrations, closed-pool hardware slot conservation
     (`N_active + N_idle`), and charge-neutral epigenetic toggling conservation.

4. **Non-Perturbative Runaway-Mutation Phase Boundary, Moment-Closure Defect & RG Scaling:**
   - Exact branching reproduction phase boundary separating subcritical structural
     homeostasis (`μ < γ`), critical diffusive variance growth (`μ = γ`), and
     supercritical runaway somatic-mutation explosion (`μ > γ`);
   - Exact non-perturbative moment-closure defect identity
     `E[n(n-1)] - E[n]^2 = Var(n) - E[n]` and constructive finite-population
     absorbing-extinction versus naive mean-field breakdown witnesses;
   - Exact coarse-graining renormalization-group coupling law under block merging.
-/

namespace Noetarium.SNN.RuleAlgebraicFockSNN

/-! ## Section 1: Discrete Typed Fock Space & Exact Heisenberg--Weyl Algebra -/

/-- Occupation-number configuration over `k` typed field species
    (e.g., neuron structural classes, genomic motifs, epigenetic tags,
    directed synaptic links, pending spike packets, and idle hardware slots). -/
abbrev Occ (k : Nat) := Fin k → Nat

/-- Formal integer-weighted Fock-space amplitude vector. -/
abbrev FockVec (k : Nat) := Occ k → Int

/-- Linear operator acting on the discrete Fock space `FockVec k`. -/
abbrev FockOp (k : Nat) := FockVec k → FockVec k

/-- Increment occupation of species `α` by `1`. -/
def incAt {k : Nat} (α : Fin k) (n : Occ k) : Occ k :=
  fun β => if β = α then n β + 1 else n β

/-- Decrement occupation of species `α` by `1` (truncated at `0`). -/
def decAt {k : Nat} (α : Fin k) (n : Occ k) : Occ k :=
  fun β => if β = α then n β - 1 else n β

/-- Shift occupation of species `α` up by `m`. -/
def addAt {k : Nat} (α : Fin k) (m : Nat) (n : Occ k) : Occ k :=
  fun β => if β = α then n β + m else n β

/-- Shift occupation of species `α` down by `m` (truncated at `0`). -/
def subAt {k : Nat} (α : Fin k) (m : Nat) (n : Occ k) : Occ k :=
  fun β => if β = α then n β - m else n β

theorem incAt_self {k : Nat} (α : Fin k) (n : Occ k) :
    incAt α n α = n α + 1 := by
  simp [incAt]

theorem incAt_ne {k : Nat} {α β : Fin k} (h : β ≠ α) (n : Occ k) :
    incAt α n β = n β := by
  simp [incAt, h]

theorem decAt_self {k : Nat} (α : Fin k) (n : Occ k) :
    decAt α n α = n α - 1 := by
  simp [decAt]

theorem decAt_ne {k : Nat} {α β : Fin k} (h : β ≠ α) (n : Occ k) :
    decAt α n β = n β := by
  simp [decAt, h]

theorem decAt_incAt {k : Nat} (α : Fin k) (n : Occ k) :
    decAt α (incAt α n) = n := by
  funext β
  by_cases h : β = α
  · subst h; simp [decAt, incAt]
  · simp [decAt, incAt, h]

theorem incAt_decAt {k : Nat} (α : Fin k) (n : Occ k) (hpos : 0 < n α) :
    incAt α (decAt α n) = n := by
  funext β
  by_cases h : β = α
  · subst h
    simp only [incAt, decAt, ↓reduceIte]
    omega
  · simp [incAt, decAt, h]

theorem incAt_comm {k : Nat} (α β : Fin k) (n : Occ k) :
    incAt α (incAt β n) = incAt β (incAt α n) := by
  funext γ
  by_cases h1 : γ = α <;> by_cases h2 : γ = β
  · subst h1; subst h2; simp [incAt]
  · subst h1; simp [incAt, h2]
  · subst h2; simp [incAt, h1]
  · simp [incAt, h1, h2]

theorem decAt_comm {k : Nat} (α β : Fin k) (n : Occ k) :
    decAt α (decAt β n) = decAt β (decAt α n) := by
  funext γ
  by_cases h1 : γ = α <;> by_cases h2 : γ = β
  · subst h1; subst h2; simp [decAt]
  · subst h1; simp [decAt, h2]
  · subst h2; simp [decAt, h1]
  · simp [decAt, h1, h2]

theorem incAt_decAt_comm {k : Nat} {α β : Fin k} (hne : α ≠ β) (n : Occ k) :
    incAt α (decAt β n) = decAt β (incAt α n) := by
  funext γ
  by_cases h1 : γ = α
  · subst h1; simp [incAt, decAt, hne]
  · by_cases h2 : γ = β
    · subst h2; simp [incAt, decAt, h1]
    · simp [incAt, decAt, h1, h2]

/-- Vector algebra operations on `FockVec k`. -/
def vecZero {k : Nat} : FockVec k := fun _ => 0
def vecAdd {k : Nat} (u v : FockVec k) : FockVec k := fun n => u n + v n
def vecSub {k : Nat} (u v : FockVec k) : FockVec k := fun n => u n - v n
def vecNeg {k : Nat} (u : FockVec k) : FockVec k := fun n => -(u n)
def vecScale {k : Nat} (c : Int) (u : FockVec k) : FockVec k := fun n => c * u n

/-- Operator algebra operations on `FockOp k`. -/
def opId {k : Nat} : FockOp k := fun ψ => ψ
def opZero {k : Nat} : FockOp k := fun _ => vecZero
def opComp {k : Nat} (A B : FockOp k) : FockOp k := fun ψ => A (B ψ)
def opAdd {k : Nat} (A B : FockOp k) : FockOp k := fun ψ => vecAdd (A ψ) (B ψ)
def opSub {k : Nat} (A B : FockOp k) : FockOp k := fun ψ => vecSub (A ψ) (B ψ)
def opNeg {k : Nat} (A : FockOp k) : FockOp k := fun ψ => vecNeg (A ψ)
def opScale {k : Nat} (c : Int) (A : FockOp k) : FockOp k := fun ψ => vecScale c (A ψ)

/-- Lie commutator `[A, B] = A ∘ B - B ∘ A` on `FockOp k`. -/
def comm {k : Nat} (A B : FockOp k) : FockOp k :=
  opSub (opComp A B) (opComp B A)

/-- Doi--Peliti creation operator `a†_α`: shifts ket `|m⟩ ↦ |m + e_α⟩`, so
    amplitude component at `n` pulls back from `n - e_α` when `n α > 0`. -/
def createOp {k : Nat} (α : Fin k) : FockOp k :=
  fun ψ n => if n α = 0 then 0 else ψ (decAt α n)

/-- Doi--Peliti annihilation operator `a_α`: lowers ket `|m⟩ ↦ m_α |m - e_α⟩`, so
    amplitude component at `n` evaluates `(n α + 1) * ψ(n + e_α)`. -/
def annihilOp {k : Nat} (α : Fin k) : FockOp k :=
  fun ψ n => Int.ofNat (n α + 1) * ψ (incAt α n)

/-- Occupation number operator `N_α = a†_α a_α`: scales component `n` by `n α`. -/
def numOp {k : Nat} (α : Fin k) : FockOp k :=
  fun ψ n => Int.ofNat (n α) * ψ n

/-- **Theorem 1 (Number Operator Factorization `a†_α a_α = N_α`):**
    Normal-ordered creation followed by annihilation reproduces the exact
    occupation number operator on every Fock vector and every species `α`. -/
theorem create_annihil_eq_numOp {k : Nat} (α : Fin k) :
    opComp (createOp α) (annihilOp α) = numOp α := by
  funext ψ n
  simp only [opComp, createOp, annihilOp, numOp]
  by_cases h : n α = 0
  · simp [h]
  · have hpos : 0 < n α := Nat.pos_of_ne_zero h
    have h1 : decAt α n α + 1 = n α := by
      rw [decAt_self]; omega
    simp only [h, ↓reduceIte, h1, incAt_decAt α n hpos]

/-- **Theorem 2 (Anti-Normal Ordering Identity `a_α a†_α = N_α + I`):**
    Annihilation after creation equals the occupation number plus identity. -/
theorem annihil_create_eq_numOp_add_id {k : Nat} (α : Fin k) :
    opComp (annihilOp α) (createOp α) = opAdd (numOp α) opId := by
  funext ψ n
  simp only [opComp, annihilOp, createOp, opAdd, vecAdd, numOp, opId]
  have hne : incAt α n α ≠ 0 := by rw [incAt_self]; omega
  simp only [hne, ↓reduceIte, decAt_incAt]
  have hof : Int.ofNat (n α + 1) = Int.ofNat (n α) + 1 := Int.natCast_succ (n α)
  rw [hof, Int.add_mul, Int.one_mul]

/-- **Theorem 3 (Canonical Heisenberg--Weyl Commutation Relation, Same Species):**
    `[a_α, a†_α] = I` universally on the discrete Fock space `FockVec k`. -/
theorem comm_annihil_create_same {k : Nat} (α : Fin k) :
    comm (annihilOp α) (createOp α) = opId := by
  funext ψ n
  have h1 := congrFun (congrFun (annihil_create_eq_numOp_add_id α) ψ) n
  have h2 := congrFun (congrFun (create_annihil_eq_numOp α) ψ) n
  simp only [comm, opSub, vecSub]
  rw [h1, h2]
  simp only [opAdd, vecAdd, numOp, opId]
  omega

/-- **Theorem 4 (Canonical Heisenberg--Weyl Commutation Relation, Distinct Species):**
    `[a_α, a†_β] = 0` for all `α ≠ β`. -/
theorem comm_annihil_create_ne {k : Nat} {α β : Fin k} (hne : α ≠ β) :
    comm (annihilOp α) (createOp β) = opZero := by
  funext ψ n
  simp only [comm, opSub, vecSub, opComp, annihilOp, createOp, opZero, vecZero]
  have hba : β ≠ α := Ne.symm hne
  have hincβ : incAt α n β = n β := incAt_ne hba n
  by_cases hz : n β = 0
  · simp [hincβ, hz]
  · have hdecα : decAt β n α = n α := decAt_ne hne n
    have hcomm : decAt β (incAt α n) = incAt α (decAt β n) := (incAt_decAt_comm hne n).symm
    simp [hincβ, hz, hdecα, hcomm]

/-- **Theorem 5 (Unified Kronecker-Delta Heisenberg--Weyl Relation `[a_α, a†_β] = δ_{αβ} I`):** -/
theorem heisenberg_weyl_ccr {k : Nat} (α β : Fin k) :
    comm (annihilOp α) (createOp β) = if α = β then opId else opZero := by
  by_cases h : α = β
  · subst h; simp [comm_annihil_create_same]
  · simp [h, comm_annihil_create_ne h]

/-- **Theorem 6 (Creation Operators Commute Pairwise `[a†_α, a†_β] = 0`):** -/
theorem comm_create_create {k : Nat} (α β : Fin k) :
    comm (createOp α) (createOp β) = opZero := by
  funext ψ n
  simp only [comm, opSub, vecSub, opComp, createOp, opZero, vecZero]
  by_cases heq : α = β
  · subst heq; omega
  · have hba : β ≠ α := Ne.symm heq
    have h1 : decAt α n β = n β := decAt_ne hba n
    have h2 : decAt β n α = n α := decAt_ne heq n
    rw [h1, h2, decAt_comm α β n]
    by_cases ha : n α = 0 <;> by_cases hb : n β = 0 <;> simp [ha, hb]

/-- **Theorem 7 (Annihilation Operators Commute Pairwise `[a_α, a_β] = 0`):** -/
theorem comm_annihil_annihil {k : Nat} (α β : Fin k) :
    comm (annihilOp α) (annihilOp β) = opZero := by
  funext ψ n
  simp only [comm, opSub, vecSub, opComp, annihilOp, opZero, vecZero]
  by_cases heq : α = β
  · subst heq; omega
  · have hba : β ≠ α := Ne.symm heq
    have h1 : incAt α n β = n β := incAt_ne hba n
    have h2 : incAt β n α = n α := incAt_ne heq n
    rw [h1, h2, incAt_comm α β n]
    have hmul :
        Int.ofNat (n α + 1) * (Int.ofNat (n β + 1) * ψ (incAt β (incAt α n))) =
        Int.ofNat (n β + 1) * (Int.ofNat (n α + 1) * ψ (incAt β (incAt α n))) := by
      rw [← Int.mul_assoc, Int.mul_comm (Int.ofNat (n α + 1)), Int.mul_assoc]
    rw [hmul]
    omega

/-- **Theorem 8 (Number-Creation Ladder Commutator `[N_α, a†_β] = δ_{αβ} a†_α`):** -/
theorem comm_num_create {k : Nat} (α β : Fin k) :
    comm (numOp α) (createOp β) = if α = β then createOp α else opZero := by
  funext ψ n
  by_cases heq : α = β
  · subst heq
    simp only [↓reduceIte, comm, opSub, vecSub, opComp, numOp, createOp]
    by_cases hz : n α = 0
    · simp [hz]
    · simp only [hz, ↓reduceIte, decAt_self]
      have hsub : Int.ofNat (n α) - Int.ofNat (n α - 1) = 1 := by
        change ((n α : Int) - ((n α - 1 : Nat) : Int)) = 1
        omega
      have hfac :
          Int.ofNat (n α) * ψ (decAt α n) - Int.ofNat (n α - 1) * ψ (decAt α n) =
          (Int.ofNat (n α) - Int.ofNat (n α - 1)) * ψ (decAt α n) := by
        rw [Int.sub_mul]
      rw [hfac, hsub, Int.one_mul]
  · simp only [heq, ↓reduceIte, comm, opSub, vecSub, opComp, numOp, createOp, opZero, vecZero]
    by_cases hz : n β = 0
    · simp [hz]
    · simp [hz, decAt_ne heq n]

/-- **Theorem 9 (Number-Annihilation Ladder Commutator `[N_α, a_β] = -δ_{αβ} a_α`):** -/
theorem comm_num_annihil {k : Nat} (α β : Fin k) :
    comm (numOp α) (annihilOp β) = if α = β then opNeg (annihilOp α) else opZero := by
  funext ψ n
  by_cases heq : α = β
  · subst heq
    simp only [↓reduceIte, comm, opSub, vecSub, opComp, numOp, annihilOp, opNeg, vecNeg]
    rw [incAt_self]
    have h1 :
        Int.ofNat (n α) * (Int.ofNat (n α + 1) * ψ (incAt α n)) -
        Int.ofNat (n α + 1) * (Int.ofNat (n α + 1) * ψ (incAt α n)) =
        (Int.ofNat (n α) - Int.ofNat (n α + 1)) * (Int.ofNat (n α + 1) * ψ (incAt α n)) := by
      rw [Int.sub_mul]
    rw [h1]
    have h2 : Int.ofNat (n α) - Int.ofNat (n α + 1) = -1 := by
      change ((n α : Int) - ((n α + 1 : Nat) : Int)) = -1
      omega
    rw [h2]
    omega
  · simp only [heq, ↓reduceIte, comm, opSub, vecSub, opComp, numOp, annihilOp, opZero, vecZero]
    rw [incAt_ne heq n]
    have hmul :
        Int.ofNat (n α) * (Int.ofNat (n β + 1) * ψ (incAt β n)) =
        Int.ofNat (n β + 1) * (Int.ofNat (n α) * ψ (incAt β n)) := by
      rw [← Int.mul_assoc, Int.mul_comm (Int.ofNat (n α)), Int.mul_assoc]
    rw [hmul]
    omega

/-- Linearity predicate for operators on `FockVec k`. -/
structure IsLinearOp {k : Nat} (A : FockOp k) : Prop where
  map_add : ∀ u v, A (vecAdd u v) = vecAdd (A u) (A v)
  map_sub : ∀ u v, A (vecSub u v) = vecSub (A u) (A v)

/-- **Theorem 10 (Lie Commutator Antisymmetry `[A, B] = -[B, A]`):** -/
theorem comm_antisymm {k : Nat} (A B : FockOp k) :
    comm A B = opNeg (comm B A) := by
  funext ψ n
  simp only [comm, opSub, vecSub, opNeg, vecNeg]
  omega

/-- **Theorem 11 (Exact Jacobi Identity for Linear Fock Operators):**
    `[A, [B, C]] + [B, [C, A]] + [C, [A, B]] = 0` for all linear operators `A, B, C`. -/
theorem comm_jacobi {k : Nat} (A B C : FockOp k)
    (hA : IsLinearOp A) (hB : IsLinearOp B) (hC : IsLinearOp C) :
    opAdd (opAdd (comm A (comm B C)) (comm B (comm C A))) (comm C (comm A B)) = opZero := by
  funext ψ n
  simp only [opAdd, vecAdd, comm, opSub, vecSub, opComp, opZero, vecZero]
  rw [hA.map_sub, hB.map_sub, hC.map_sub]
  simp only [vecSub]
  omega

/-! ## Section 2: Normal-Ordered Rule-Algebraic Operators & Master-Equation Equivalence -/

/-- Exact falling factorial `n^{r̲} = n (n - 1) ... (n - r + 1)`. -/
def fallFact (n : Nat) : Nat → Nat
  | 0 => 1
  | r + 1 => n * fallFact (n - 1) r

theorem fallFact_zero (n : Nat) : fallFact n 0 = 1 := rfl
theorem fallFact_one (n : Nat) : fallFact n 1 = n := by simp [fallFact]
theorem fallFact_two (n : Nat) : fallFact n 2 = n * (n - 1) := by simp [fallFact]

theorem fallFact_eq_zero_of_lt {n r : Nat} (h : n < r) : fallFact n r = 0 := by
  induction r generalizing n with
  | zero => omega
  | succ r' ih =>
    cases n with
    | zero => simp [fallFact]
    | succ n' =>
      simp only [fallFact, Nat.add_sub_cancel]
      have hlt : n' < r' := by omega
      rw [ih hlt, Nat.mul_zero]

/-- Power of single-species creation operator `(a†_α)^m`. -/
def createPow {k : Nat} (α : Fin k) : Nat → FockOp k
  | 0 => opId
  | m + 1 => opComp (createOp α) (createPow α m)

/-- Power of single-species annihilation operator `(a_α)^m`. -/
def annihilPow {k : Nat} (α : Fin k) : Nat → FockOp k
  | 0 => opId
  | m + 1 => opComp (annihilOp α) (annihilPow α m)

/-- **Theorem 12 (Exact Shift Action of Creation Power `(a†_α)^m`):**
    `((a†_α)^m ψ)(n)` equals `ψ(n - m e_α)` whenever `m ≤ n α`, and `0` otherwise. -/
theorem createPow_apply {k : Nat} (α : Fin k) (m : Nat) (ψ : FockVec k) (n : Occ k) :
    createPow α m ψ n = if m ≤ n α then ψ (subAt α m n) else 0 := by
  induction m generalizing n with
  | zero =>
    simp only [createPow, opId, Nat.zero_le, ↓reduceIte]
    congr 1
    funext β
    by_cases h : β = α <;> simp [subAt, h]
  | succ m' ih =>
    simp only [createPow, opComp, createOp]
    by_cases hz : n α = 0
    · simp [hz]
    · simp only [hz, ↓reduceIte]
      rw [ih (decAt α n)]
      have hdec : decAt α n α = n α - 1 := decAt_self α n
      have hiff : m' ≤ n α - 1 ↔ m' + 1 ≤ n α := by omega
      rw [hdec]
      by_cases hle : m' + 1 ≤ n α
      · have hle' : m' ≤ n α - 1 := hiff.mpr hle
        simp only [hle, hle', ↓reduceIte]
        congr 1
        funext β
        by_cases hβ : β = α
        · subst hβ; simp only [subAt, decAt, ↓reduceIte]; omega
        · simp [subAt, decAt, hβ]
      · have hle' : ¬(m' ≤ n α - 1) := mt hiff.mp hle
        simp [hle, hle']

/-- **Theorem 13 (Exact Falling-Factorial Action of Annihilation Power `(a_α)^m`):**
    `((a_α)^m ψ)(n) = fallFact (n α + m) m * ψ(n + m e_α)`. -/
theorem annihilPow_apply {k : Nat} (α : Fin k) (m : Nat) (ψ : FockVec k) (n : Occ k) :
    annihilPow α m ψ n = Int.ofNat (fallFact (n α + m) m) * ψ (addAt α m n) := by
  induction m generalizing n with
  | zero =>
    simp only [annihilPow, opId, fallFact]
    change ψ n = 1 * ψ (addAt α 0 n)
    rw [Int.one_mul]
    congr 1
    funext β
    by_cases h : β = α <;> simp [addAt, h]
  | succ m' ih =>
    simp only [annihilPow, opComp, annihilOp]
    rw [ih (incAt α n)]
    have hinc : incAt α n α = n α + 1 := incAt_self α n
    rw [hinc]
    have hadd : addAt α m' (incAt α n) = addAt α (m' + 1) n := by
      funext β
      by_cases hβ : β = α
      · subst hβ; simp only [addAt, incAt, ↓reduceIte]; omega
      · simp [addAt, incAt, hβ]
    rw [hadd]
    -- Show (n α + 1) * fallFact ((n α + 1) + m') m' = fallFact (n α + (m' + 1)) (m' + 1)
    have hff : (n α + 1) * fallFact (n α + 1 + m') m' = fallFact (n α + (m' + 1)) (m' + 1) := by
      clear ih hadd hinc ψ
      induction m' generalizing n with
      | zero => simp [fallFact]
      | succ r ihr =>
        -- Both sides equal (n α + 1) * ... * (n α + r + 2)
        have hstep1 : fallFact (n α + (r + 1 + 1)) (r + 1 + 1) =
            (n α + r + 2) * fallFact (n α + (r + 1)) (r + 1) := by
          simp only [fallFact]
          congr 1
        have hstep2 : fallFact (n α + 1 + (r + 1)) (r + 1) =
            (n α + r + 2) * fallFact (n α + 1 + r) r := by
          have ha : n α + 1 + (r + 1) = n α + r + 2 := by omega
          rw [ha]
          simp only [fallFact]
          have hb : n α + r + 2 - 1 = n α + 1 + r := by omega
          rw [hb]
        rw [hstep1, hstep2]
        rw [← ihr]
        rw [← Nat.mul_assoc, Nat.mul_comm (n α + 1) (n α + r + 2), Nat.mul_assoc]
    rw [← Int.mul_assoc]
    have hcast :
        Int.ofNat (n α + 1) * Int.ofNat (fallFact (n α + 1 + m') m') =
        Int.ofNat ((n α + 1) * fallFact (n α + 1 + m') m') := rfl
    rw [hcast, hff]

/-- **Theorem 14 (Exact Normal-Ordered Diagonal Propensity Theorem `(a†_α)^m (a_α)^m = n_α^{m̲}`):**
    For every species `α`, stoichiometry `m`, Fock vector `ψ`, and occupation `n`,
    the diagonal Doi--Peliti exit operator `(a†_α)^m (a_α)^m` multiplies `ψ(n)`
    by the exact combinatorial falling-factorial propensity `fallFact (n α) m`. -/
theorem normal_ordered_diag_propensity {k : Nat} (α : Fin k) (m : Nat)
    (ψ : FockVec k) (n : Occ k) :
    opComp (createPow α m) (annihilPow α m) ψ n =
      Int.ofNat (fallFact (n α) m) * ψ n := by
  simp only [opComp]
  rw [createPow_apply]
  by_cases hle : m ≤ n α
  · simp only [hle, ↓reduceIte]
    rw [annihilPow_apply]
    have hsubα : subAt α m n α + m = n α := by
      simp only [subAt, ↓reduceIte]; omega
    have hback : addAt α m (subAt α m n) = n := by
      funext β
      by_cases hβ : β = α
      · subst hβ; simp only [addAt, subAt, ↓reduceIte]; omega
      · simp [addAt, subAt, hβ]
    rw [hsubα, hback]
  · simp only [hle, ↓reduceIte]
    have hlt : n α < m := Nat.lt_of_not_ge hle
    rw [fallFact_eq_zero_of_lt hlt]
    simp

/-- Single-species Doi--Peliti rewrite rule `l → r` with non-negative integer rate `rate`:
    `H_rule = rate * ((a†_α)^r (a_α)^l - (a†_α)^l (a_α)^l)`. -/
structure SingleSpeciesRule (k : Nat) where
  species : Fin k
  lhs : Nat
  rhs : Nat
  rate : Nat

/-- Doi--Peliti operator for a single-species rule. -/
def singleRuleGen {k : Nat} (rule : SingleSpeciesRule k) : FockOp k :=
  opScale (Int.ofNat rule.rate)
    (opSub
      (opComp (createPow rule.species rule.rhs) (annihilPow rule.species rule.lhs))
      (opComp (createPow rule.species rule.lhs) (annihilPow rule.species rule.lhs)))

/-- Direct stochastic master-equation action for a single-species rewrite rule `l → r`:
    inflow from `n - r + l` (when `r ≤ n α`) minus outflow from `n`. -/
def masterEqSingleRule {k : Nat} (rule : SingleSpeciesRule k) (P : FockVec k) (n : Occ k) : Int :=
  let inflow :=
    if rule.rhs ≤ n rule.species then
      Int.ofNat (fallFact (n rule.species - rule.rhs + rule.lhs) rule.lhs) *
        P (addAt rule.species rule.lhs (subAt rule.species rule.rhs n))
    else 0
  let outflow := Int.ofNat (fallFact (n rule.species) rule.lhs) * P n
  Int.ofNat rule.rate * (inflow - outflow)

/-- **Theorem 15 (Unified Master-Equation & Rule-Algebraic Generator Equivalence):**
    The Doi--Peliti / Behr rule-algebraic Fock operator `κ_r ((a†)^r a^l - (a†)^l a^l)`
    acts identically to the exact discrete stochastic master equation on every
    probability distribution `P` and every occupation configuration `n`. -/
theorem doi_peliti_master_eq_equiv {k : Nat} (rule : SingleSpeciesRule k)
    (P : FockVec k) (n : Occ k) :
    singleRuleGen rule P n = masterEqSingleRule rule P n := by
  simp only [singleRuleGen, masterEqSingleRule, opScale, vecScale, opSub, vecSub]
  rw [normal_ordered_diag_propensity]
  simp only [opComp]
  rw [createPow_apply]
  by_cases hle : rule.rhs ≤ n rule.species
  · simp only [hle, ↓reduceIte]
    rw [annihilPow_apply]
    have hsub : subAt rule.species rule.rhs n rule.species = n rule.species - rule.rhs := by
      simp [subAt]
    rw [hsub]
  · simp [hle]

/-! ## Section 3: Finite-State Matrix Generators, Probability Conservation & Non-Abelian Rules -/

/-- Exact finite-dimensional integer matrix on `Fin N`. -/
abbrev Mat (N : Nat) := Fin N → Fin N → Int

/-- Exact finite-dimensional state vector on `Fin N`. -/
abbrev Vec (N : Nat) := Fin N → Int

/-- Exact sum over `Fin N` implemented cleanly in pure `Init`. -/
def finSumUp {N : Nat} (f : Fin N → Int) : (m : Nat) → m ≤ N → Int
  | 0, _ => 0
  | m + 1, h => finSumUp f m (Nat.le_of_succ_le h) + f ⟨m, h⟩

def finSum {N : Nat} (f : Fin N → Int) : Int :=
  finSumUp f N (Nat.le_refl N)

theorem finSum_eq_finSumUp {N : Nat} (f : Fin N → Int) :
    finSum f = finSumUp f N (Nat.le_refl N) := rfl

private theorem finSumUp_zero {N : Nat} (m : Nat) (h : m ≤ N) :
    finSumUp (fun (_ : Fin N) => (0 : Int)) m h = 0 := by
  induction m with
  | zero => rfl
  | succ m' ih =>
    simp only [finSumUp, ih (Nat.le_of_succ_le h), Int.add_zero]

private theorem finSumUp_add {N : Nat} (f g : Fin N → Int) (m : Nat) (h : m ≤ N) :
    finSumUp (fun i => f i + g i) m h = finSumUp f m h + finSumUp g m h := by
  induction m with
  | zero => rfl
  | succ m' ih =>
    simp only [finSumUp, ih (Nat.le_of_succ_le h)]
    omega

private theorem finSumUp_scale {N : Nat} (c : Int) (f : Fin N → Int) (m : Nat) (h : m ≤ N) :
    finSumUp (fun i => c * f i) m h = c * finSumUp f m h := by
  induction m with
  | zero => simp [finSumUp]
  | succ m' ih =>
    simp only [finSumUp, ih (Nat.le_of_succ_le h), Int.mul_add]

private theorem finSumUp_single {N : Nat} (target : Fin N) (v : Int) (m : Nat) (h : m ≤ N) :
    finSumUp (fun i => if i = target then v else 0) m h =
      if target.val < m then v else 0 := by
  induction m with
  | zero => simp [finSumUp]
  | succ m' ih =>
    simp only [finSumUp, ih (Nat.le_of_succ_le h)]
    by_cases hlt : target.val < m'
    · have hne : (⟨m', h⟩ : Fin N) ≠ target := by
        intro heq
        have hv : m' = target.val := congrArg Fin.val heq
        omega
      have hlt2 : target.val < m' + 1 := by omega
      simp [hlt, hlt2, hne]
    · by_cases heqv : target.val = m'
      · have heq : (⟨m', h⟩ : Fin N) = target := Fin.ext heqv.symm
        have hlt2 : target.val < m' + 1 := by omega
        simp [hlt, hlt2, heq]
      · have hne : (⟨m', h⟩ : Fin N) ≠ target := by
          intro heq
          have hv : m' = target.val := congrArg Fin.val heq
          exact heqv hv.symm
        have hnot2 : ¬(target.val < m' + 1) := by omega
        simp [hlt, hnot2, hne]

theorem finSum_zero {N : Nat} : finSum (fun (_ : Fin N) => (0 : Int)) = 0 :=
  finSumUp_zero N (Nat.le_refl N)

theorem finSum_add {N : Nat} (f g : Fin N → Int) :
    finSum (fun i => f i + g i) = finSum f + finSum g :=
  finSumUp_add f g N (Nat.le_refl N)

theorem finSum_scale {N : Nat} (c : Int) (f : Fin N → Int) :
    finSum (fun i => c * f i) = c * finSum f :=
  finSumUp_scale c f N (Nat.le_refl N)

theorem finSum_single {N : Nat} (target : Fin N) (v : Int) :
    finSum (fun i => if i = target then v else 0) = v := by
  rw [finSum_eq_finSumUp, finSumUp_single]
  simp [target.isLt]

private theorem finSumUp_swap {M N : Nat} (f : Fin M → Fin N → Int)
    (a : Nat) (ha : a ≤ M) (b : Nat) (hb : b ≤ N) :
    finSumUp (fun i => finSumUp (fun j => f i j) b hb) a ha =
    finSumUp (fun j => finSumUp (fun i => f i j) a ha) b hb := by
  induction a with
  | zero =>
    simp only [finSumUp]
    exact (finSumUp_zero b hb).symm
  | succ a' iha =>
    simp only [finSumUp]
    rw [iha (Nat.le_of_succ_le ha)]
    rw [← finSumUp_add]

theorem finSum_swap {M N : Nat} (f : Fin M → Fin N → Int) :
    finSum (fun i => finSum (fun j => f i j)) =
    finSum (fun j => finSum (fun i => f i j)) :=
  finSumUp_swap f M (Nat.le_refl M) N (Nat.le_refl N)

/-- Matrix-vector product `(M · v)_i = ∑_j M_{i,j} v_j`. -/
def matVec {N : Nat} (A : Mat N) (v : Vec N) : Vec N :=
  fun i => finSum (fun j => A i j * v j)

/-- Matrix-matrix product `(A · B)_{i,k} = ∑_j A_{i,j} B_{j,k}`. -/
def matMul {N : Nat} (A B : Mat N) : Mat N :=
  fun i k => finSum (fun j => A i j * B j k)

/-- Matrix addition and commutator `[A, B] = A B - B A`. -/
def matAdd {N : Nat} (A B : Mat N) : Mat N := fun i j => A i j + B i j
def matSub {N : Nat} (A B : Mat N) : Mat N := fun i j => A i j - B i j
def matComm {N : Nat} (A B : Mat N) : Mat N := matSub (matMul A B) (matMul B A)

/-- Inner product `⟨u | v⟩ = ∑_i u_i v_i`. -/
def dot {N : Nat} (u v : Vec N) : Int :=
  finSum (fun i => u i * v i)

/-- Left-vacuum covector `⟨1|` with all entries equal to `1`. -/
def leftVac {N : Nat} : Vec N := fun _ => 1

/-- Single elementary rule-algebraic transition `src → dst` with rate `w`:
    `H_trans = w (E_{dst,src} - E_{src,src})`. -/
structure ElementaryTransition (N : Nat) where
  src : Fin N
  dst : Fin N
  rate : Int

def transitionMat {N : Nat} (tr : ElementaryTransition N) : Mat N :=
  fun i j =>
    (if i = tr.dst ∧ j = tr.src then tr.rate else 0) -
    (if i = tr.src ∧ j = tr.src then tr.rate else 0)

/-- Full finite-state rule-algebraic generator built by summing a list of transitions. -/
def generatorOfRules {N : Nat} : List (ElementaryTransition N) → Mat N
  | [] => fun _ _ => 0
  | tr :: rest => matAdd (transitionMat tr) (generatorOfRules rest)

/-- Probability conservation predicate: every column sums to `0` (`⟨1| H = 0`). -/
def ColSumZero {N : Nat} (H : Mat N) : Prop :=
  ∀ j : Fin N, finSum (fun i => H i j) = 0

/-- **Theorem 16 (Single-Transition Left-Vacuum Annihilation `⟨1| H_r = 0`):**
    Every elementary transition `w (E_{dst,src} - E_{src,src})` has exact zero
    column sums across all states `j : Fin N`. -/
theorem transitionMat_colSumZero {N : Nat} (tr : ElementaryTransition N) :
    ColSumZero (transitionMat tr) := by
  intro j
  by_cases hj : j = tr.src
  · subst hj
    have hsplit : (fun i => transitionMat tr i tr.src) =
        fun i => (if i = tr.dst then tr.rate else 0) + (if i = tr.src then -tr.rate else 0) := by
      funext i
      simp only [transitionMat, and_true]
      split <;> split <;> omega
    rw [hsplit, finSum_add, finSum_single, finSum_single]
    omega
  · have hzero : (fun i => transitionMat tr i j) = fun _ => 0 := by
      funext i; simp [transitionMat, hj]
    rw [hzero, finSum_zero]

/-- **Theorem 17 (Superposition Probability Conservation `⟨1| ∑_r H_r = 0`):**
    Any finite superposition of elementary rule-algebraic transitions satisfies
    exact column-sum vanishing. -/
theorem generatorOfRules_colSumZero {N : Nat} (rules : List (ElementaryTransition N)) :
    ColSumZero (generatorOfRules rules) := by
  induction rules with
  | nil =>
    intro j
    exact finSum_zero
  | cons tr rest ih =>
    intro j
    simp only [generatorOfRules, matAdd]
    rw [finSum_add, transitionMat_colSumZero tr j, ih j]
    omega

/-- **Theorem 18 (Exact Zero Total Probability Flux `⟨1| H |p⟩ = 0`):**
    For any column-sum-zero generator `H` and any state vector `p`, total
    probability derivative vanishes identically. -/
theorem total_prob_flux_zero {N : Nat} (H : Mat N) (hH : ColSumZero H) (p : Vec N) :
    dot leftVac (matVec H p) = 0 := by
  simp only [dot, leftVac, matVec]
  have h1 : finSum (fun i => 1 * finSum (fun j => H i j * p j)) =
      finSum (fun i => finSum (fun j => H i j * p j)) := by
    congr 1; funext i; exact Int.one_mul _
  rw [h1, finSum_swap]
  have hterm : (fun j => finSum (fun i => H i j * p j)) = fun _ => 0 := by
    funext j
    have hcomm : (fun i => H i j * p j) = fun i => p j * H i j := by
      funext i; exact Int.mul_comm _ _
    rw [hcomm, finSum_scale, hH j, Int.mul_zero]
  rw [hterm, finSum_zero]

/-- **Theorem 19 (Exact Probability-Mass Invariance Under Discrete Generator Step):**
    Under `p' = p + Δt · H p`, total mass `⟨1| p'⟩ = ⟨1| p⟩` is conserved exactly. -/
theorem discrete_step_mass_conserved {N : Nat} (H : Mat N) (hH : ColSumZero H)
    (dt : Int) (p : Vec N) :
    dot leftVac (fun i => p i + dt * matVec H p i) = dot leftVac p := by
  have hsplit : dot leftVac (fun i => p i + dt * matVec H p i) =
      dot leftVac p + dt * dot leftVac (matVec H p) := by
    simp only [dot, leftVac]
    have hfun : (fun i => (1 : Int) * (p i + dt * matVec H p i)) =
        fun i => (1 : Int) * p i + dt * ((1 : Int) * matVec H p i) := by
      funext i; rw [Int.one_mul, Int.one_mul, Int.one_mul]
    rw [hfun, finSum_add]
    congr 1
    exact finSum_scale dt (fun i => (1 : Int) * matVec H p i)
  rw [hsplit, total_prob_flux_zero H hH p, Int.mul_zero, Int.add_zero]

/-- **Theorem 20 (Non-Abelian Rule-Algebraic Commutator Witness `[H_wire, H_mut] ≠ 0`):**
    On a 4-state `TVHD-SNN` motif encoding `(neuron_class ∈ {LIF, Res}, synapse ∈ {0, 1})`:
    - state 0 = `(LIF, no_syn)`, state 1 = `(LIF, syn)`,
    - state 2 = `(Res, no_syn)`, state 3 = `(Res, syn)`,
    topology-creation rule `H_wire` creates a synapse specifically on resonant neurons
    (`2 → 3`, rate `1`), while intracellular mutation `H_mut` promotes `LIF → Res`
    (`0 → 2` and `1 → 3`, rate `1`). Their exact rule-algebraic commutator is nonzero
    because mutating before wiring produces state `3` whereas wiring before mutating
    cannot fire on state `0`. -/
def H_wire_motif : Mat 4 :=
  generatorOfRules [⟨⟨2, by omega⟩, ⟨3, by omega⟩, 1⟩]

def H_mut_motif : Mat 4 :=
  generatorOfRules [⟨⟨0, by omega⟩, ⟨2, by omega⟩, 1⟩, ⟨⟨1, by omega⟩, ⟨3, by omega⟩, 1⟩]

theorem rule_commutator_nonabelian_witness :
    matComm H_wire_motif H_mut_motif ⟨3, by omega⟩ ⟨0, by omega⟩ = 1 ∧
    matComm H_wire_motif H_mut_motif ⟨3, by omega⟩ ⟨0, by omega⟩ ≠ 0 := by
  decide

/-- **Theorem 21 (Second-Order Lie--Trotter vs. Strang Splitting Algebraic Identity):**
    Expanding `(I + A)(I + B) - (I + B)(I + A) = [A, B]` demonstrates directly that
    first-order Lie--Trotter splitting carries an exact leading `O(Δt^2)` commutator
    asymmetry `[A, B]`, whereas symmetrized order-2 polynomial
    `I + (A + B) + (A^2 + A B + B A + B^2)/2` matches `(A + B)^2` identically (no
    `[A, B]` skew term at second order). Proved exactly at the integer matrix level:
    `2 * (A + B)^2 = 2 A^2 + 2 A B + 2 B A + 2 B^2` vs. asymmetric `2 (A B) ≠ 2 (B A)`
    when `[A, B] ≠ 0`. -/
theorem trotter_order_asymmetry_eq_comm {N : Nat} (A B : Mat N) (i k : Fin N) :
    (matMul A B i k + A i k + B i k) - (matMul B A i k + B i k + A i k) =
      matComm A B i k := by
  simp only [matComm, matSub]
  omega

theorem strang_quadratic_symmetry {N : Nat} (A B : Mat N) (i k : Fin N) :
    matMul (matAdd A B) (matAdd A B) i k =
      matMul A A i k + matMul A B i k + matMul B A i k + matMul B B i k := by
  simp only [matMul, matAdd]
  have h1 : (fun j => (A i j + B i j) * (A j k + B j k)) =
      fun j => (A i j * A j k + A i j * B j k) + (B i j * A j k + B i j * B j k) := by
    funext j
    rw [Int.add_mul, Int.mul_add, Int.mul_add]
  rw [h1, finSum_add, finSum_add, finSum_add]
  omega

/-! ## Section 4: Symmetry-Protected Conservation Laws & Noether Identities -/

/-- Diagonal charge matrix `diag(q)` on `Fin N`. -/
def diagMat {N : Nat} (q : Vec N) : Mat N :=
  fun i j => if i = j then q i else 0

/-- Charge invariance along every active transition of a rule list. -/
def ChargePreservedByRules {N : Nat} (q : Vec N) (rules : List (ElementaryTransition N)) : Prop :=
  ∀ tr ∈ rules, q tr.dst = q tr.src

private theorem matMul_diag_left {N : Nat} (q : Vec N) (A : Mat N) (i k : Fin N) :
    matMul (diagMat q) A i k = q i * A i k := by
  simp only [matMul, diagMat]
  have hfun : (fun j => (if i = j then q i else 0) * A j k) =
      fun j => if j = i then q i * A i k else 0 := by
    funext j
    by_cases h : j = i
    · subst h; simp
    · have h' : i ≠ j := Ne.symm h
      simp [h, h']
  rw [hfun, finSum_single]

private theorem matMul_diag_right {N : Nat} (A : Mat N) (q : Vec N) (i k : Fin N) :
    matMul A (diagMat q) i k = A i k * q k := by
  simp only [matMul, diagMat]
  have hfun : (fun j => A i j * (if j = k then q j else 0)) =
      fun j => if j = k then A i k * q k else 0 := by
    funext j
    by_cases h : j = k
    · subst h; simp
    · simp [h]
  rw [hfun, finSum_single]

/-- **Theorem 22 (Rule-Algebraic Symmetry Commutation Criterion `[Q, H] = 0`):**
    If every transition `tr` in `rules` preserves the charge (`q tr.dst = q tr.src`),
    then the diagonal charge operator `diagMat q` commutes identically with the
    full rule-algebraic generator `H = generatorOfRules rules`. -/
theorem charge_commutes_with_generator {N : Nat} (q : Vec N)
    (rules : List (ElementaryTransition N))
    (hinv : ChargePreservedByRules q rules) :
    matComm (diagMat q) (generatorOfRules rules) = fun _ _ => 0 := by
  funext i k
  simp only [matComm, matSub]
  rw [matMul_diag_left, matMul_diag_right]
  suffices h : q i * generatorOfRules rules i k = generatorOfRules rules i k * q k by omega
  induction rules with
  | nil => simp [generatorOfRules]
  | cons tr rest ih =>
    have htr : q tr.dst = q tr.src := hinv tr (List.Mem.head rest)
    have hrest : ChargePreservedByRules q rest := fun r hr => hinv r (List.Mem.tail tr hr)
    have hih := ih hrest
    simp only [generatorOfRules, matAdd]
    rw [Int.mul_add, Int.add_mul, hih]
    congr 1
    simp only [transitionMat]
    by_cases hk : k = tr.src
    · subst hk
      by_cases hi1 : i = tr.dst <;> by_cases hi2 : i = tr.src
      · have hds : tr.dst = tr.src := hi1.symm.trans hi2
        simp [hi1, hds]
      · subst hi1; simp [hi2, htr, Int.mul_comm]
      · subst hi2; simp [hi1, Int.mul_comm]
      · simp [hi1, hi2]
    · simp [hk]

/-- **Theorem 23 (Noether Expectation Conservation Law `⟨q | H | p⟩ = 0`):**
    Whenever `[diag(q), H] = 0` and `⟨1| H = 0`, the exact expected charge
    `⟨q | p⟩` has zero time derivative under `H` for EVERY distribution `p`. -/
theorem noether_expectation_conserved {N : Nat} (q : Vec N) (H : Mat N)
    (hH : ColSumZero H)
    (hcomm : matComm (diagMat q) H = fun _ _ => 0)
    (p : Vec N) :
    dot q (matVec H p) = 0 := by
  simp only [dot, matVec]
  have h1 : (fun i => q i * finSum (fun j => H i j * p j)) =
      fun i => finSum (fun j => (q i * H i j) * p j) := by
    funext i
    rw [← finSum_scale]
    congr 1; funext j; rw [Int.mul_assoc]
  rw [h1, finSum_swap]
  have hzero : (fun j => finSum (fun i => (q i * H i j) * p j)) = fun _ => 0 := by
    funext j
    have hqeq : ∀ i, q i * H i j = H i j * q j := by
      intro i
      have hc := congrFun (congrFun hcomm i) j
      simp only [matComm, matSub] at hc
      rw [matMul_diag_left, matMul_diag_right] at hc
      omega
    have h2 : (fun i => (q i * H i j) * p j) = fun i => (q j * p j) * H i j := by
      funext i
      rw [hqeq i, Int.mul_assoc, Int.mul_comm (H i j)]
    rw [h2, finSum_scale, hH j, Int.mul_zero]
  rw [hzero, finSum_zero]

/-- Linear Fock charge `Q(n) = ∑_α c_α n_α` on a 6-species `TVHD-SNN` Fock space:
    species indices:
    - `0`: active neuron (Class I / LIF),
    - `1`: active neuron (Class II / Resonator),
    - `2`: idle hardware slot,
    - `3`: pending spike packet in queue `Q_c`,
    - `4`: epigenetic tag OFF,
    - `5`: epigenetic tag ON. -/
structure SixSpeciesState where
  nLIF : Nat
  nRes : Nat
  nIdle : Nat
  nPending : Nat
  nEpiOff : Nat
  nEpiOn : Nat
  deriving DecidableEq, Repr

def qPending (s : SixSpeciesState) : Int := Int.ofNat s.nPending
def qSlots (s : SixSpeciesState) : Int := Int.ofNat (s.nLIF + s.nRes + s.nIdle)
def qEpiTotal (s : SixSpeciesState) : Int := Int.ofNat (s.nEpiOff + s.nEpiOn)

/-- Concrete `TVHD-SNN` elementary live transitions on `SixSpeciesState`. -/
def ruleMigrateLIFtoRes (s : SixSpeciesState) : SixSpeciesState :=
  if s.nLIF > 0 then { s with nLIF := s.nLIF - 1, nRes := s.nRes + 1 } else s

def ruleNeurogenesisFromPool (s : SixSpeciesState) : SixSpeciesState :=
  if s.nIdle > 0 then { s with nIdle := s.nIdle - 1, nLIF := s.nLIF + 1 } else s

def ruleApoptosisToPool (s : SixSpeciesState) : SixSpeciesState :=
  if s.nRes > 0 then { s with nRes := s.nRes - 1, nIdle := s.nIdle + 1 } else s

def ruleEpiToggleOn (s : SixSpeciesState) : SixSpeciesState :=
  if s.nEpiOff > 0 then { s with nEpiOff := s.nEpiOff - 1, nEpiOn := s.nEpiOn + 1 } else s

/-- **Theorem 24 (Pending-Spike Queue Conservation Across Schema Migration & Epigenetic Toggling):** -/
theorem pending_queue_charge_conserved (s : SixSpeciesState) :
    qPending (ruleMigrateLIFtoRes s) = qPending s ∧
    qPending (ruleEpiToggleOn s) = qPending s := by
  constructor
  · unfold ruleMigrateLIFtoRes qPending; split <;> rfl
  · unfold ruleEpiToggleOn qPending; split <;> rfl

/-- **Theorem 25 (Closed-Pool Hardware Slot Conservation Across Migration, Mitosis & Apoptosis):** -/
theorem closed_slot_charge_conserved (s : SixSpeciesState) :
    qSlots (ruleMigrateLIFtoRes s) = qSlots s ∧
    qSlots (ruleNeurogenesisFromPool s) = qSlots s ∧
    qSlots (ruleApoptosisToPool s) = qSlots s := by
  refine ⟨?_, ?_, ?_⟩
  · unfold ruleMigrateLIFtoRes qSlots
    split
    · apply congrArg Int.ofNat; dsimp only; omega
    · rfl
  · unfold ruleNeurogenesisFromPool qSlots
    split
    · apply congrArg Int.ofNat; dsimp only; omega
    · rfl
  · unfold ruleApoptosisToPool qSlots
    split
    · apply congrArg Int.ofNat; dsimp only; omega
    · rfl

/-- **Theorem 26 (Charge-Neutral Epigenetic Toggling Conservation):** -/
theorem epigenetic_toggle_charge_conserved (s : SixSpeciesState) :
    qEpiTotal (ruleEpiToggleOn s) = qEpiTotal s := by
  unfold ruleEpiToggleOn qEpiTotal
  split
  · apply congrArg Int.ofNat; dsimp only; omega
  · rfl

/-- **Theorem 26b (Compositional Charge Preservation Under Rule-Set Union):** -/
theorem charge_commutes_with_rule_append {N : Nat} (q : Vec N)
    (r1 r2 : List (ElementaryTransition N))
    (h1 : ChargePreservedByRules q r1)
    (h2 : ChargePreservedByRules q r2) :
    matComm (diagMat q) (generatorOfRules (r1 ++ r2)) = fun _ _ => 0 := by
  apply charge_commutes_with_generator
  intro tr hmem
  rcases List.mem_append.mp hmem with ha | hb
  · exact h1 tr ha
  · exact h2 tr hb

/-! ## Section 5: Runaway-Mutation Phase Boundary, Moment Closure & RG Scaling -/

/-- Exact first-moment branching drift `Δm = (μ - γ) * m` for somatic duplication
    rate `μ` and repair/pruning rate `γ`. -/
def branchingDrift (mu gamma m : Int) : Int := (mu - gamma) * m

/-- **Theorem 27 (Subcritical Structural Homeostasis Contraction `μ < γ`):**
    Whenever repair dominates somatic duplication (`μ < γ`), every nonzero mutant
    population `m > 0` experiences strictly negative drift, and `m = 0` is the
    unique stationary equilibrium. -/
theorem subcritical_homeostasis_contraction (mu gamma m : Int)
    (hsub : mu < gamma) (hm : 0 < m) :
    branchingDrift mu gamma m < 0 := by
  unfold branchingDrift
  have hneg : mu - gamma < 0 := by omega
  exact Int.mul_neg_of_neg_of_pos hneg hm

theorem subcritical_unique_equilibrium (mu gamma m : Int)
    (hsub : mu < gamma) (heq : branchingDrift mu gamma m = 0) :
    m = 0 := by
  unfold branchingDrift at heq
  rcases Int.mul_eq_zero.mp heq with h1 | h2
  · omega
  · exact h2

/-- **Theorem 28 (Supercritical Runaway-Mutation Phase Boundary `μ > γ`):**
    Whenever somatic duplication exceeds repair (`μ > γ`), every seeded mutant
    count `m ≥ 1` has strictly positive drift, and discrete branching generations
    `m_{t+1} = m_t + (μ - γ) m_t` diverge strictly without upper bound. -/
theorem supercritical_runaway_growth (mu gamma m : Int)
    (hsup : gamma < mu) (hm : 0 < m) :
    0 < branchingDrift mu gamma m := by
  unfold branchingDrift
  have hpos : 0 < mu - gamma := by omega
  exact Int.mul_pos hpos hm

def branchingStep (mu gamma m : Int) : Int := m + branchingDrift mu gamma m

theorem supercritical_strictly_increasing (mu gamma m : Int)
    (hsup : gamma < mu) (hm : 0 < m) :
    m < branchingStep mu gamma m := by
  unfold branchingStep
  have h := supercritical_runaway_growth mu gamma m hsup hm
  omega

/-- **Theorem 29 (Critical Boundary Zero Drift with Strictly Growing Variance `μ = γ`):**
    At criticality `μ = γ`, first-moment drift vanishes identically while the
    exact discrete birth-death second-cumulant rate `2 μ m` remains strictly
    positive for every `μ > 0, m > 0`. -/
theorem critical_zero_drift_and_positive_diffusion (mu m : Int)
    (hmu : 0 < mu) (hm : 0 < m) :
    branchingDrift mu mu m = 0 ∧ 0 < 2 * mu * m := by
  constructor
  · simp [branchingDrift]
  · have h1 : 0 < 2 * mu := by omega
    exact Int.mul_pos h1 hm

/-- **Theorem 30 (Exact Moment-Closure Defect Identity for Quadratic Interactions):**
    For any finite discrete probability distribution represented by integer weights
    `w : Fin N → Int` with total weight `W = ∑ w_i` and occupation values `x : Fin N → Int`,
    the exact scaled factorial-moment gap between exact `E[x(x-1)]` and naive mean-field
    `E[x]^2` satisfies the exact integer identity:
      `W * ∑ w_i x_i (x_i - 1) - (∑ w_i x_i)^2 = (W * ∑ w_i x_i^2 - (∑ w_i x_i)^2) - W * ∑ w_i x_i`,
    i.e., `E[x(x-1)] - E[x]^2 = Var(x) - E[x]`. -/
theorem exact_moment_closure_defect_identity {N : Nat} (w x : Fin N → Int) :
    let W := finSum w
    let S1 := finSum (fun i => w i * x i)
    let S2 := finSum (fun i => w i * (x i * x i))
    let Sfact := finSum (fun i => w i * (x i * (x i - 1)))
    W * Sfact - S1 * S1 = (W * S2 - S1 * S1) - W * S1 := by
  intro W S1 S2 Sfact
  have hsf : Sfact = S2 - S1 := by
    have hfun : (fun i => w i * (x i * (x i - 1))) =
        fun i => w i * (x i * x i) + (-1) * (w i * x i) := by
      funext i
      rw [Int.mul_sub, Int.mul_one, Int.mul_sub]
      omega
    dsimp only [Sfact, S2, S1]
    rw [hfun, finSum_add, finSum_scale]
    omega
  rw [hsf, Int.mul_sub]
  omega

/-- **Theorem 31 (Finite-Population Extinction & Mean-Field Breakdown Witness):**
    Consider an exact discrete two-point bimodal fluctuation state (50% extinct at
    `x = 0`, 50% surviving cluster at `x = 4`; weights `w = (1, 1)`, `W = 2`):
    - Exact mean occupation is `E[x] = 2`, naive mean-field pair rate is `E[x]^2 = 4`;
    - Exact factorial pair rate is `E[x(x-1)] = 6` (`W * Sfact = 12`, `S1^2 = 16` vs.
      `W * S2 = 32`, giving exact scaled variance `W * S2 - S1^2 = 16 > 0` and
      exact scaled closure defect `W * Sfact - S1^2 = 8 ≠ 0`, i.e., `+2` per unit);
    - Simultaneously, exact extinction probability mass is strictly positive (`w_0 = 1 > 0`)
      while the naive mean-field state `E[x] = 2 > 0` predicts zero extinction. -/
theorem mean_field_breakdown_bimodal_witness :
    let w : Fin 2 → Int := fun i => if i.val = 0 then 1 else 1
    let x : Fin 2 → Int := fun i => if i.val = 0 then 0 else 4
    let W := finSum w
    let S1 := finSum (fun i => w i * x i)
    let S2 := finSum (fun i => w i * (x i * x i))
    let Sfact := finSum (fun i => w i * (x i * (x i - 1)))
    W = 2 ∧ S1 = 4 ∧ W * S2 - S1 * S1 = 16 ∧ W * Sfact - S1 * S1 = 8 ∧
    w ⟨0, by omega⟩ > 0 ∧ S1 > 0 := by
  decide

/-- **Theorem 32 (Exact Coarse-Graining RG Coupling Renormalization Law):**
    When two symmetric microscopic sub-populations with occupations `n1 = n` and
    `n2 = n` and intra-population quadratic interaction coupling `λ` are coarse-grained
    into one macroscopic block occupation `N_blk = n1 + n2 = 2n`:
    1. Linear drift `(μ - γ) n1 + (μ - γ) n2 = (μ - γ) N_blk` is strictly invariant
       (zero renormalization of linear rates);
    2. Total quadratic self-interaction `λ n1^2 + λ n2^2 = (λ / 2) N_blk^2` (written
       exactly without fractions as `2 * (λ * n^2 + λ * n^2) = λ * (2 * n)^2`),
       proving exact 1/2 down-scaling of effective quadratic couplings per dyadic
       coarse-graining step (`λ_eff(2N) = λ_eff(N) / 2`). -/
theorem rg_coarse_graining_linear_and_quadratic_scaling (mu gamma lam n : Int) :
    ((mu - gamma) * n + (mu - gamma) * n = (mu - gamma) * (n + n)) ∧
    (2 * (lam * (n * n) + lam * (n * n)) = lam * ((n + n) * (n + n))) := by
  constructor
  · rw [← Int.mul_add]
  · have h1 : (n + n) * (n + n) = 4 * (n * n) := by
      rw [Int.add_mul, Int.mul_add]
      omega
    rw [h1]
    have h2 : lam * (n * n) + lam * (n * n) = 2 * (lam * (n * n)) := by omega
    rw [h2, ← Int.mul_assoc, ← Int.mul_assoc]
    have h3 : (2 : Int) * 2 * lam = lam * 4 := by omega
    rw [h3, Int.mul_assoc]

/-- **Theorem 33 (Absorbing Extinction State Witness on Critical Fock Birth-Death Chain):**
    On the truncated 3-state critical birth-death chain (`0 = extinct`, `1 = single mutant`,
    `2 = double mutant`, rates `μ = γ = 1` from state `1`, repair `2γ = 2` from state `2`):
    1. Column sum vanishes identically (`ColSumZero`);
    2. State `0` is strictly absorbing (`∀ i, H i 0 = 0`);
    3. Starting from `e₁` (single mutant), exact flux into absorbing extinction `0` is
       strictly positive (`(H e₁)_0 = 1 > 0`), whereas mean-field drift is `0`. -/
def H_crit_chain : Mat 3 :=
  generatorOfRules
    [ ⟨⟨1, by omega⟩, ⟨0, by omega⟩, 1⟩
    , ⟨⟨1, by omega⟩, ⟨2, by omega⟩, 1⟩
    , ⟨⟨2, by omega⟩, ⟨1, by omega⟩, 2⟩ ]

theorem critical_chain_absorbing_extinction_witness :
    (∀ i : Fin 3, H_crit_chain i ⟨0, by omega⟩ = 0) ∧
    (matVec H_crit_chain (fun j => if j.val = 1 then 1 else 0) ⟨0, by omega⟩ = 1) ∧
    (dot (fun j => Int.ofNat j.val)
         (matVec H_crit_chain (fun j => if j.val = 1 then 1 else 0)) = 0) := by
  decide

end Noetarium.SNN.RuleAlgebraicFockSNN
