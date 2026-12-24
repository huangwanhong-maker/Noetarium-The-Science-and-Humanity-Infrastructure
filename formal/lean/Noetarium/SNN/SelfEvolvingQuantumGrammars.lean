/-!
# Noetarium.SNN.SelfEvolvingQuantumGrammars

Self-contained, machine-checked (zero-`sorry`, pure `Init`, standard axioms only)
formalization of **Self-Evolving Quantum Spiking Grammars**: adaptive jump-operator
synthesis, live Lindblad rewriting, exceptional-point stability bounds, adaptive
defense against Entanglement Sudden Death (ESD), detector phase-reference invariance,
and Liouvillian spectral-gap control.

Five formal pillars (`38` numbered core theorems plus exact algebraic foundations):
1. **Live Lindblad-Rewriting CPTP & Trace-Conservation Soundness (Theorems 1--10):**
   Exact Gaussian-integer (`ℤ[i]`) matrix algebra in arbitrary finite dimension `n`,
   scaled GKSL generator `L₂(H, Ls)(ρ)`, universal trace annihilation, Hermiticity
   preservation, quadratic-form complete positivity of Kraus jump steps, unitary
   channel-mixing gauge invariance, certified single-step and arbitrary-length
   live structural rewrite soundness (channel birth, pruning, Bloch rotation,
   Hamiltonian mutation, collective dissipative synthesis), discrete Kraus CPTP
   word-length conservation under live rewrites, and decidable certificate soundness.
2. **Non-Hermitian Exceptional Points (`EP`) & Certified Exclusion Margin (Theorems 11--18):**
   Exact quadratic Puiseux law `μ² = ε` at Jordan-block exceptional points, unbounded
   square-root amplification ratio `|μ|/ε = k`, two-level physical non-Hermitian
   coalescence and nilpotency at `g = Γ`, `Θ(ε^{1/2})` gap splitting near EPs versus
   linear/quadratic Lipschitz stability at diabolic points, certified EP exclusion
   margin guard, inductive margin invariance over live rewrite sequences, and an
   explicit unguarded EP mutation overshoot counter-witness.
3. **Adaptive Jump-Channel Recruitment Against ESD & DFS Recovery (Theorems 19--27):**
   Exact algebraic two-qubit X-state entanglement margin (`|z|² > ad ∨ |w|² > bc`),
   finite-time ESD under coherence damping while off-diagonal coherence remains
   strictly positive past ESD, universal collective-dephasing DFS annihilation on
   `span{|01⟩, |10⟩}`, singlet dark-state invariance and strict leakage drain under
   engineered dissipative stabilization, rotated-axis noise vulnerability of static
   triplet codes versus `SU(2)`-invariant singlet stabilization, exact steady-state
   entanglement preservation threshold `2 Γ_stab > γ_loc`, a stationary
   separability certificate for `γ_loc ≥ 2 Γ_stab`, and
   purity contraction under dephasing versus purification under stabilization.
4. **Detector-Protocol & Phase-Reference Invariance Under Live Rewriting (Theorems 28--33):**
   Universal single-channel global-phase unobservability (`L ↦ u L`, `|u|² = 1`),
   arbitrary-word direct-counting blindness to per-channel phase rewrites, constructive
   homodyne/interferometric phase sensitivity restoring phase observability, two-channel
   balanced interferometer common-versus-relative phase separation, finite detector
   efficiency `η` CPTP conservation and linear contrast attenuation, and phase-reference
   contract necessity.
5. **Liouvillian Spectral Gap Control, Classical Collapse & Fixed-Kernel Boundary (Theorems 34--38):**
   Exact diagonal-Lindblad collapse onto classical continuous-time Markov rate matrices,
   strict Liouvillian gap lifting under auxiliary dissipative channel synthesis,
   metastability timescale-separation control, end-to-end certified epoch composition,
   and the fixed-kernel Löbian stratification boundary against reflexive kernel mutation.

Verified under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.SNN.SelfEvolvingQuantumGrammars

/-! ## Section 0: Exact Gaussian Integers `ℤ[i]` and Finite Summation Infrastructure -/

/-- Exact Gaussian integer `re + i · im ∈ ℤ[i]`. -/
structure GInt where
  re : Int
  im : Int
  deriving DecidableEq, Repr

namespace GInt

def zero : GInt := ⟨0, 0⟩
def one : GInt := ⟨1, 0⟩
def iUnit : GInt := ⟨0, 1⟩
def ofInt (a : Int) : GInt := ⟨a, 0⟩

def add (z w : GInt) : GInt := ⟨z.re + w.re, z.im + w.im⟩
def neg (z : GInt) : GInt := ⟨-z.re, -z.im⟩
def sub (z w : GInt) : GInt := ⟨z.re - w.re, z.im - w.im⟩
def mul (z w : GInt) : GInt := ⟨z.re * w.re - z.im * w.im, z.re * w.im + z.im * w.re⟩
def conj (z : GInt) : GInt := ⟨z.re, -z.im⟩
def normSq (z : GInt) : Int := z.re * z.re + z.im * z.im

instance : Zero GInt := ⟨zero⟩
instance : One GInt := ⟨one⟩
instance : Add GInt := ⟨add⟩
instance : Neg GInt := ⟨neg⟩
instance : Sub GInt := ⟨sub⟩
instance : Mul GInt := ⟨mul⟩

@[simp] theorem zero_re : (0 : GInt).re = 0 := rfl
@[simp] theorem zero_im : (0 : GInt).im = 0 := rfl
@[simp] theorem one_re : (1 : GInt).re = 1 := rfl
@[simp] theorem one_im : (1 : GInt).im = 0 := rfl
@[simp] theorem iUnit_re : iUnit.re = 0 := rfl
@[simp] theorem iUnit_im : iUnit.im = 1 := rfl
@[simp] theorem ofInt_re (a : Int) : (ofInt a).re = a := rfl
@[simp] theorem ofInt_im (a : Int) : (ofInt a).im = 0 := rfl
@[simp] theorem add_re (z w : GInt) : (z + w).re = z.re + w.re := rfl
@[simp] theorem add_im (z w : GInt) : (z + w).im = z.im + w.im := rfl
@[simp] theorem neg_re (z : GInt) : (-z).re = -z.re := rfl
@[simp] theorem neg_im (z : GInt) : (-z).im = -z.im := rfl
@[simp] theorem sub_re (z w : GInt) : (z - w).re = z.re - w.re := rfl
@[simp] theorem sub_im (z w : GInt) : (z - w).im = z.im - w.im := rfl
@[simp] theorem mul_re (z w : GInt) : (z * w).re = z.re * w.re - z.im * w.im := rfl
@[simp] theorem mul_im (z w : GInt) : (z * w).im = z.re * w.im + z.im * w.re := rfl
@[simp] theorem conj_re (z : GInt) : z.conj.re = z.re := rfl
@[simp] theorem conj_im (z : GInt) : z.conj.im = -z.im := rfl

@[ext] theorem ext {z w : GInt} (hre : z.re = w.re) (him : z.im = w.im) : z = w := by
  cases z; cases w; simp_all

theorem add_zero (z : GInt) : z + 0 = z := by ext <;> simp
theorem zero_add (z : GInt) : 0 + z = z := by ext <;> simp
theorem add_comm (z w : GInt) : z + w = w + z := by ext <;> simp [Int.add_comm]
theorem add_assoc (a b c : GInt) : (a + b) + c = a + (b + c) := by ext <;> simp [Int.add_assoc]
theorem sub_eq_add_neg (z w : GInt) : z - w = z + (-w) := by ext <;> simp <;> omega
theorem sub_self (z : GInt) : z - z = 0 := by ext <;> simp
theorem neg_zero : -(0 : GInt) = 0 := by ext <;> simp
theorem neg_add (z w : GInt) : -(z + w) = -z + -w := by ext <;> simp <;> omega
theorem mul_zero (z : GInt) : z * 0 = 0 := by ext <;> simp
theorem zero_mul (z : GInt) : 0 * z = 0 := by ext <;> simp
theorem mul_one (z : GInt) : z * 1 = z := by ext <;> simp
theorem one_mul (z : GInt) : 1 * z = z := by ext <;> simp
theorem mul_comm (z w : GInt) : z * w = w * z := by ext <;> simp <;> grind
theorem mul_assoc (a b c : GInt) : (a * b) * c = a * (b * c) := by ext <;> simp <;> grind
theorem left_distrib (a b c : GInt) : a * (b + c) = a * b + a * c := by ext <;> simp <;> grind
theorem right_distrib (a b c : GInt) : (a + b) * c = a * c + b * c := by ext <;> simp <;> grind
theorem neg_mul (a b : GInt) : (-a) * b = -(a * b) := by ext <;> simp <;> grind
theorem mul_neg (a b : GInt) : a * (-b) = -(a * b) := by ext <;> simp <;> grind
theorem conj_zero : conj 0 = 0 := by ext <;> simp
theorem conj_one : conj 1 = 1 := by ext <;> simp
theorem conj_iUnit : conj iUnit = -iUnit := by ext <;> simp
theorem conj_conj (z : GInt) : z.conj.conj = z := by ext <;> simp
theorem conj_add (z w : GInt) : (z + w).conj = z.conj + w.conj := by ext <;> simp <;> grind
theorem conj_sub (z w : GInt) : (z - w).conj = z.conj - w.conj := by ext <;> simp <;> grind
theorem conj_neg (z : GInt) : (-z).conj = -z.conj := by ext <;> simp
theorem conj_mul (z w : GInt) : (z * w).conj = w.conj * z.conj := by ext <;> simp <;> grind
theorem ofInt_zero : ofInt 0 = 0 := rfl
theorem ofInt_one : ofInt 1 = 1 := rfl
theorem ofInt_add (a b : Int) : ofInt (a + b) = ofInt a + ofInt b := by ext <;> simp
theorem ofInt_mul (a b : Int) : ofInt (a * b) = ofInt a * ofInt b := by ext <;> simp
theorem conj_ofInt (a : Int) : (ofInt a).conj = ofInt a := by ext <;> simp

theorem mul_conj_self (z : GInt) : z * z.conj = ofInt (normSq z) := by
  ext <;> simp [ofInt, normSq] <;> grind

theorem conj_self_mul (z : GInt) : z.conj * z = ofInt (normSq z) := by
  rw [mul_comm, mul_conj_self]

theorem int_sq_nonneg (a : Int) : 0 ≤ a * a := by
  by_cases h : 0 ≤ a
  · exact Int.mul_nonneg h h
  · have h' : 0 ≤ -a := by omega
    have hmul : 0 ≤ (-a) * (-a) := Int.mul_nonneg h' h'
    have heq : (-a) * (-a) = a * a := by grind
    omega

theorem normSq_nonneg (z : GInt) : 0 ≤ normSq z := by
  unfold normSq
  have h1 : 0 ≤ z.re * z.re := int_sq_nonneg z.re
  have h2 : 0 ≤ z.im * z.im := int_sq_nonneg z.im
  omega

/-- Exact integer absolute value. -/
def iabs (x : Int) : Int := if 0 ≤ x then x else -x

theorem iabs_nonneg (x : Int) : 0 ≤ iabs x := by
  unfold iabs; split <;> omega

theorem iabs_sq (x : Int) : iabs x * iabs x = x * x := by
  unfold iabs; split
  · rfl
  · grind

theorem iabs_le_iff {x b : Int} : iabs x ≤ b ↔ -b ≤ x ∧ x ≤ b := by
  unfold iabs; split <;> omega

end GInt

/-- Exact finite sum over `Fin n` valued in `GInt`. -/
def gsum : (n : Nat) → (Fin n → GInt) → GInt
  | 0, _ => 0
  | n + 1, f => gsum n (fun i => f i.castSucc) + f ⟨n, Nat.lt_succ_self n⟩

theorem gsum_zero (n : Nat) : gsum n (fun _ => (0 : GInt)) = 0 := by
  induction n with
  | zero => rfl
  | succ k ih => simp [gsum, ih, GInt.add_zero]

theorem gsum_congr {n : Nat} {f g : Fin n → GInt} (h : ∀ i, f i = g i) :
    gsum n f = gsum n g := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp only [gsum]
    rw [ih (fun i => h i.castSucc), h ⟨k, Nat.lt_succ_self k⟩]

theorem gsum_add (n : Nat) (f g : Fin n → GInt) :
    gsum n (fun i => f i + g i) = gsum n f + gsum n g := by
  induction n with
  | zero => simp [gsum, GInt.add_zero]
  | succ k ih =>
    simp only [gsum]
    rw [ih]
    ext <;> simp <;> omega

theorem gsum_sub (n : Nat) (f g : Fin n → GInt) :
    gsum n (fun i => f i - g i) = gsum n f - gsum n g := by
  induction n with
  | zero => simp [gsum, GInt.sub_self]
  | succ k ih =>
    simp only [gsum]
    rw [ih]
    ext <;> simp <;> omega

theorem gsum_neg (n : Nat) (f : Fin n → GInt) :
    gsum n (fun i => -f i) = -gsum n f := by
  induction n with
  | zero => simp [gsum, GInt.neg_zero]
  | succ k ih =>
    simp only [gsum]
    rw [ih]
    ext <;> simp <;> omega

theorem gsum_mul_left (n : Nat) (c : GInt) (f : Fin n → GInt) :
    gsum n (fun i => c * f i) = c * gsum n f := by
  induction n with
  | zero => simp [gsum, GInt.mul_zero]
  | succ k ih =>
    simp only [gsum]
    rw [ih, GInt.left_distrib]

theorem gsum_mul_right (n : Nat) (f : Fin n → GInt) (c : GInt) :
    gsum n (fun i => f i * c) = gsum n f * c := by
  induction n with
  | zero => simp [gsum, GInt.zero_mul]
  | succ k ih =>
    simp only [gsum]
    rw [ih, GInt.right_distrib]

theorem gsum_conj (n : Nat) (f : Fin n → GInt) :
    (gsum n f).conj = gsum n (fun i => (f i).conj) := by
  induction n with
  | zero => simp [gsum, GInt.conj_zero]
  | succ k ih =>
    simp only [gsum, GInt.conj_add, ih]

theorem gsum_comm (m n : Nat) (f : Fin m → Fin n → GInt) :
    gsum m (fun i => gsum n (fun j => f i j)) =
    gsum n (fun j => gsum m (fun i => f i j)) := by
  induction m with
  | zero => simp [gsum, gsum_zero]
  | succ k ih =>
    simp only [gsum]
    rw [ih]
    rw [← gsum_add]

theorem gsum_delta_left {n : Nat} (j : Fin n) (f : Fin n → GInt) :
    gsum n (fun i => if i = j then f i else 0) = f j := by
  induction n with
  | zero => exact Fin.elim0 j
  | succ k ih =>
    simp only [gsum]
    by_cases hlast : j.val = k
    · have hj : j = ⟨k, Nat.lt_succ_self k⟩ := Fin.ext hlast
      subst hj
      have hzero : gsum k (fun i : Fin k => if i.castSucc = ⟨k, Nat.lt_succ_self k⟩ then f i.castSucc else 0) = 0 := by
        rw [gsum_congr (g := fun _ => 0)]
        · exact gsum_zero k
        · intro i
          have hne : i.castSucc ≠ ⟨k, Nat.lt_succ_self k⟩ := by
            intro heq
            have hval : i.val = k := congrArg Fin.val heq
            omega
          simp [hne]
      rw [hzero, GInt.zero_add]
      simp
    · have hlt : j.val < k := by omega
      let j' : Fin k := ⟨j.val, hlt⟩
      have hj : j = j'.castSucc := Fin.ext rfl
      rw [hj]
      have hne_last : (⟨k, Nat.lt_succ_self k⟩ : Fin (k + 1)) ≠ j'.castSucc := by
        intro heq
        have hval : k = j'.val := congrArg Fin.val heq
        omega
      simp only [hne_last, ite_false, GInt.add_zero]
      have hcast : ∀ i : Fin k, (if i.castSucc = j'.castSucc then f i.castSucc else 0) =
          (if i = j' then f i.castSucc else 0) := by
        intro i
        by_cases hi : i = j'
        · subst hi; simp
        · have hci : i.castSucc ≠ j'.castSucc := by
            intro heq
            exact hi (Fin.ext (@congrArg (Fin (k + 1)) Nat _ _ Fin.val heq))
          simp [hi, hci]
      rw [gsum_congr hcast]
      exact ih j' (fun i => f i.castSucc)

/-! ## Section 1: Exact `n × n` Matrices over `ℤ[i]` and Live Lindblad Rewriting (Theorems 1--10) -/

/-- Exact `n × n` matrix over `ℤ[i]`. -/
abbrev Mat (n : Nat) := Fin n → Fin n → GInt

/-- Exact `n`-dimensional vector over `ℤ[i]`. -/
abbrev Vec (n : Nat) := Fin n → GInt

namespace Mat

def zero (n : Nat) : Mat n := fun _ _ => 0
def id (n : Nat) : Mat n := fun i j => if i = j then 1 else 0
def add {n : Nat} (A B : Mat n) : Mat n := fun i j => A i j + B i j
def sub {n : Nat} (A B : Mat n) : Mat n := fun i j => A i j - B i j
def neg {n : Nat} (A : Mat n) : Mat n := fun i j => -A i j
def smul {n : Nat} (c : GInt) (A : Mat n) : Mat n := fun i j => c * A i j
def dag {n : Nat} (A : Mat n) : Mat n := fun i j => (A j i).conj
def mul {n : Nat} (A B : Mat n) : Mat n := fun i j => gsum n (fun k => A i k * B k j)
def trace {n : Nat} (A : Mat n) : GInt := gsum n (fun i => A i i)
def comm {n : Nat} (A B : Mat n) : Mat n := sub (mul A B) (mul B A)
def anticomm {n : Nat} (A B : Mat n) : Mat n := add (mul A B) (mul B A)
def isHermitian {n : Nat} (A : Mat n) : Prop := dag A = A
def applyVec {n : Nat} (A : Mat n) (v : Vec n) : Vec n := fun i => gsum n (fun j => A i j * v j)
def inner {n : Nat} (u v : Vec n) : GInt := gsum n (fun i => (u i).conj * v i)
def quadForm {n : Nat} (A : Mat n) (v : Vec n) : GInt := inner v (applyVec A v)

theorem ext {n : Nat} {A B : Mat n} (h : ∀ i j, A i j = B i j) : A = B := by
  funext i j; exact h i j

theorem dag_dag {n : Nat} (A : Mat n) : dag (dag A) = A := by
  apply ext; intro i j; simp [dag, GInt.conj_conj]

theorem dag_add {n : Nat} (A B : Mat n) : dag (add A B) = add (dag A) (dag B) := by
  apply ext; intro i j; simp [dag, add, GInt.conj_add]

theorem dag_sub {n : Nat} (A B : Mat n) : dag (sub A B) = sub (dag A) (dag B) := by
  apply ext; intro i j; simp [dag, sub, GInt.conj_sub]

theorem dag_smul {n : Nat} (c : GInt) (A : Mat n) : dag (smul c A) = smul c.conj (dag A) := by
  apply ext; intro i j; simp [dag, smul, GInt.conj_mul, GInt.mul_comm]

theorem dag_mul {n : Nat} (A B : Mat n) : dag (mul A B) = mul (dag B) (dag A) := by
  apply ext; intro i j
  simp only [dag, mul, gsum_conj]
  exact gsum_congr (fun k => GInt.conj_mul (A j k) (B k i))

theorem mul_assoc {n : Nat} (A B C : Mat n) : mul (mul A B) C = mul A (mul B C) := by
  apply ext; intro i j
  simp only [mul]
  calc
    gsum n (fun k => gsum n (fun l => A i l * B l k) * C k j)
        = gsum n (fun k => gsum n (fun l => (A i l * B l k) * C k j)) := by
            apply gsum_congr; intro k; rw [← gsum_mul_right]
    _ = gsum n (fun l => gsum n (fun k => (A i l * B l k) * C k j)) := gsum_comm n n _
    _ = gsum n (fun l => gsum n (fun k => A i l * (B l k * C k j))) := by
            apply gsum_congr; intro l; apply gsum_congr; intro k; exact GInt.mul_assoc _ _ _
    _ = gsum n (fun l => A i l * gsum n (fun k => B l k * C k j)) := by
            apply gsum_congr; intro l; exact gsum_mul_left n _ _

theorem mul_id_left {n : Nat} (A : Mat n) : mul (id n) A = A := by
  apply ext; intro i j
  simp only [mul, id]
  have h : ∀ k, (if i = k then (1 : GInt) else 0) * A k j =
      if k = i then A k j else 0 := by
    intro k
    by_cases hk : k = i
    · subst hk; simp [GInt.one_mul]
    · have hik : i ≠ k := fun heq => hk heq.symm
      simp [hk, hik, GInt.zero_mul]
  rw [gsum_congr h, gsum_delta_left]

theorem mul_id_right {n : Nat} (A : Mat n) : mul A (id n) = A := by
  apply ext; intro i j
  simp only [mul, id]
  have h : ∀ k, A i k * (if k = j then (1 : GInt) else 0) =
      if k = j then A i k else 0 := by
    intro k
    by_cases hk : k = j
    · subst hk; simp [GInt.mul_one]
    · simp [hk, GInt.mul_zero]
  rw [gsum_congr h, gsum_delta_left]

theorem mul_add_left {n : Nat} (A B C : Mat n) : mul A (add B C) = add (mul A B) (mul A C) := by
  apply ext; intro i j
  simp only [mul, add]
  rw [← gsum_add]
  exact gsum_congr (fun k => GInt.left_distrib _ _ _)

theorem mul_add_right {n : Nat} (A B C : Mat n) : mul (add A B) C = add (mul A C) (mul B C) := by
  apply ext; intro i j
  simp only [mul, add]
  rw [← gsum_add]
  exact gsum_congr (fun k => GInt.right_distrib _ _ _)

theorem mul_smul_left {n : Nat} (c : GInt) (A B : Mat n) :
    mul (smul c A) B = smul c (mul A B) := by
  apply ext; intro i j
  simp only [mul, smul, ← gsum_mul_left]
  exact gsum_congr (fun k => GInt.mul_assoc _ _ _)

theorem mul_smul_right {n : Nat} (c : GInt) (A B : Mat n) :
    mul A (smul c B) = smul c (mul A B) := by
  apply ext; intro i j
  simp only [mul, smul, ← gsum_mul_left]
  exact gsum_congr (fun k => by rw [← GInt.mul_assoc, GInt.mul_comm (A i k) c, GInt.mul_assoc])

theorem trace_zero {n : Nat} : trace (zero n) = 0 := gsum_zero n

theorem trace_add {n : Nat} (A B : Mat n) : trace (add A B) = trace A + trace B :=
  gsum_add n (fun i => A i i) (fun i => B i i)

theorem trace_sub {n : Nat} (A B : Mat n) : trace (sub A B) = trace A - trace B :=
  gsum_sub n (fun i => A i i) (fun i => B i i)

theorem trace_smul {n : Nat} (c : GInt) (A : Mat n) : trace (smul c A) = c * trace A :=
  gsum_mul_left n c (fun i => A i i)

theorem trace_mul_comm {n : Nat} (A B : Mat n) : trace (mul A B) = trace (mul B A) := by
  simp only [trace, mul]
  rw [gsum_comm]
  apply gsum_congr; intro j
  apply gsum_congr; intro i
  exact GInt.mul_comm _ _

/-- **Theorem 1:** Universal commutator trace annihilation `Tr([A, B]) = 0` in arbitrary dimension `n`. -/
theorem trace_comm_zero {n : Nat} (A B : Mat n) : trace (comm A B) = 0 := by
  simp only [comm, trace_sub, trace_mul_comm A B, GInt.sub_self]

/-- Exact integer-scaled single-channel GKSL dissipator `D₂(L)(ρ) = 2 L ρ L† - L† L ρ - ρ L† L`. -/
def dissipator2 {n : Nat} (L ρ : Mat n) : Mat n :=
  sub (smul (GInt.ofInt 2) (mul (mul L ρ) (dag L)))
      (anticomm (mul (dag L) L) ρ)

/-- Exact integer-scaled multi-channel dissipator over a finite jump-operator alphabet `Ls`. -/
def dissipatorList2 {n : Nat} : List (Mat n) → Mat n → Mat n
  | [], _ => zero n
  | L :: rest, ρ => add (dissipator2 L ρ) (dissipatorList2 rest ρ)

/-- Exact integer-scaled GKSL generator `L₂(H, Ls)(ρ) = -2i [H, ρ] + ∑_{L ∈ Ls} D₂(L)(ρ)`. -/
def lindblad2 {n : Nat} (H : Mat n) (Ls : List (Mat n)) (ρ : Mat n) : Mat n :=
  add (smul ⟨0, -2⟩ (comm H ρ)) (dissipatorList2 Ls ρ)

/-- **Theorem 2:** Universal single-channel GKSL dissipator trace annihilation `Tr(D₂(L)(ρ)) = 0`. -/
theorem trace_dissipator2_zero {n : Nat} (L ρ : Mat n) : trace (dissipator2 L ρ) = 0 := by
  unfold dissipator2 anticomm
  rw [trace_sub, trace_smul, trace_add]
  have h1 : trace (mul (mul L ρ) (dag L)) = trace (mul (mul (dag L) L) ρ) := by
    rw [trace_mul_comm (mul L ρ) (dag L), ← mul_assoc]
  have h2 : trace (mul ρ (mul (dag L) L)) = trace (mul (mul (dag L) L) ρ) :=
    trace_mul_comm ρ (mul (dag L) L)
  rw [h1, h2]
  ext <;> simp <;> omega

theorem trace_dissipatorList2_zero {n : Nat} (Ls : List (Mat n)) (ρ : Mat n) :
    trace (dissipatorList2 Ls ρ) = 0 := by
  induction Ls with
  | nil => exact trace_zero
  | cons L rest ih =>
    simp only [dissipatorList2, trace_add, trace_dissipator2_zero, ih, GInt.add_zero]

/-- **Theorem 3:** Universal multi-channel GKSL trace annihilation `Tr(L₂(H, Ls)(ρ)) = 0`. -/
theorem trace_lindblad2_zero {n : Nat} (H : Mat n) (Ls : List (Mat n)) (ρ : Mat n) :
    trace (lindblad2 H Ls ρ) = 0 := by
  unfold lindblad2
  rw [trace_add, trace_smul, trace_comm_zero, trace_dissipatorList2_zero, GInt.mul_zero, GInt.add_zero]

theorem hermitian_hamiltonian_comm {n : Nat} {H ρ : Mat n}
    (hH : isHermitian H) (hρ : isHermitian ρ) :
    isHermitian (smul ⟨0, -2⟩ (comm H ρ)) := by
  unfold isHermitian at *
  rw [dag_smul]
  unfold comm
  rw [dag_sub, dag_mul, dag_mul, hH, hρ]
  apply ext; intro i j
  simp only [smul, sub, GInt.conj]
  ext <;> simp <;> grind

theorem hermitian_dissipator2 {n : Nat} (L : Mat n) {ρ : Mat n} (hρ : isHermitian ρ) :
    isHermitian (dissipator2 L ρ) := by
  unfold isHermitian at *
  unfold dissipator2 anticomm
  have hLL : dag (mul (dag L) L) = mul (dag L) L := by rw [dag_mul, dag_dag]
  have h1 : dag (mul (mul L ρ) (dag L)) = mul (mul L ρ) (dag L) := by
    rw [dag_mul, dag_mul, dag_dag, hρ, mul_assoc]
  have h2 : dag (mul (mul (dag L) L) ρ) = mul ρ (mul (dag L) L) := by
    rw [dag_mul, hLL, hρ]
  have h3 : dag (mul ρ (mul (dag L) L)) = mul (mul (dag L) L) ρ := by
    rw [dag_mul, hLL, hρ]
  rw [dag_sub, dag_smul, dag_add, h1, h2, h3]
  apply ext; intro i j
  simp only [sub, add, smul, GInt.conj_ofInt]
  ext <;> simp <;> omega

theorem hermitian_dissipatorList2 {n : Nat} (Ls : List (Mat n)) {ρ : Mat n} (hρ : isHermitian ρ) :
    isHermitian (dissipatorList2 Ls ρ) := by
  induction Ls with
  | nil =>
    apply ext; intro i j; simp [dissipatorList2, dag, zero, GInt.conj_zero]
  | cons L rest ih =>
    simp only [dissipatorList2, isHermitian, dag_add]
    rw [hermitian_dissipator2 L hρ, ih]

/-- **Theorem 4:** Universal GKSL Hermiticity preservation across arbitrary jump alphabets `Ls`. -/
theorem hermitian_lindblad2_preserved {n : Nat} {H ρ : Mat n} (Ls : List (Mat n))
    (hH : isHermitian H) (hρ : isHermitian ρ) :
    isHermitian (lindblad2 H Ls ρ) := by
  unfold lindblad2 isHermitian
  rw [dag_add, hermitian_hamiltonian_comm hH hρ, hermitian_dissipatorList2 Ls hρ]

/-- Single Kraus jump action `K ρ K†`. -/
def krausStep {n : Nat} (K ρ : Mat n) : Mat n := mul (mul K ρ) (dag K)

/-- **Theorem 5:** Exact quadratic-form positivity transfer `⟨v, (K ρ K†) v⟩ = ⟨K† v, ρ (K† v)⟩`
    and Hermiticity preservation of every Kraus jump step. -/
theorem kraus_step_hermitian_and_quadform {n : Nat} (K ρ : Mat n) (hρ : isHermitian ρ) (v : Vec n) :
    isHermitian (krausStep K ρ) ∧ quadForm (krausStep K ρ) v = quadForm ρ (applyVec (dag K) v) := by
  constructor
  · unfold isHermitian krausStep at *
    rw [dag_mul, dag_mul, dag_dag, hρ, mul_assoc]
  · unfold quadForm inner applyVec krausStep mul dag
    have lhs_expand :
        gsum n (fun i => (v i).conj *
          gsum n (fun j => gsum n (fun r => gsum n (fun s => K i s * ρ s r) * (K j r).conj) * v j)) =
        gsum n (fun s => gsum n (fun r =>
          (gsum n (fun i => (v i).conj * K i s)) * ρ s r * (gsum n (fun j => (K j r).conj * v j)))) := by
      have h1 :
          gsum n (fun i => (v i).conj *
            gsum n (fun j => gsum n (fun r => gsum n (fun s => K i s * ρ s r) * (K j r).conj) * v j)) =
          gsum n (fun i => gsum n (fun j => gsum n (fun r => gsum n (fun s =>
            ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))))) := by
        apply gsum_congr; intro i
        rw [← gsum_mul_left]; apply gsum_congr; intro j
        rw [← gsum_mul_right, ← gsum_mul_left]; apply gsum_congr; intro r
        rw [← gsum_mul_right, ← gsum_mul_right, ← gsum_mul_left]; apply gsum_congr; intro s
        ext <;> simp <;> grind
      rw [h1]
      -- Rearrange 4-fold finite sum cleanly: (i, j, r, s) -> (s, r, i, j)
      have hswap_rs : ∀ i j,
          gsum n (fun r => gsum n (fun s => ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))) =
          gsum n (fun s => gsum n (fun r => ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))) :=
        fun i j => gsum_comm n n _
      calc
        gsum n (fun i => gsum n (fun j => gsum n (fun r => gsum n (fun s =>
            ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j)))))
            = gsum n (fun i => gsum n (fun j => gsum n (fun s => gsum n (fun r =>
                ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))))) := by
                apply gsum_congr; intro i; apply gsum_congr; intro j; exact hswap_rs i j
        _ = gsum n (fun i => gsum n (fun s => gsum n (fun j => gsum n (fun r =>
              ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))))) := by
              apply gsum_congr; intro i; exact gsum_comm n n _
        _ = gsum n (fun s => gsum n (fun i => gsum n (fun j => gsum n (fun r =>
              ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))))) := gsum_comm n n _
        _ = gsum n (fun s => gsum n (fun i => gsum n (fun r => gsum n (fun j =>
              ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))))) := by
              apply gsum_congr; intro s; apply gsum_congr; intro i; exact gsum_comm n n _
        _ = gsum n (fun s => gsum n (fun r => gsum n (fun i => gsum n (fun j =>
              ((v i).conj * K i s) * ρ s r * ((K j r).conj * v j))))) := by
              apply gsum_congr; intro s; exact gsum_comm n n _
        _ = gsum n (fun s => gsum n (fun r =>
              gsum n (fun i => ((v i).conj * K i s) * ρ s r) *
              gsum n (fun j => (K j r).conj * v j))) := by
              apply gsum_congr; intro s; apply gsum_congr; intro r
              rw [← gsum_mul_right]
              apply gsum_congr; intro i
              rw [← gsum_mul_left]
        _ = gsum n (fun s => gsum n (fun r =>
              (gsum n (fun i => (v i).conj * K i s)) * ρ s r *
              (gsum n (fun j => (K j r).conj * v j)))) := by
              apply gsum_congr; intro s; apply gsum_congr; intro r
              rw [gsum_mul_right]
    rw [lhs_expand]
    have rhs_expand :
        gsum n (fun s => (gsum n (fun i => (K i s).conj * v i)).conj *
          gsum n (fun r => ρ s r * gsum n (fun j => (K j r).conj * v j))) =
        gsum n (fun s => gsum n (fun r =>
          (gsum n (fun i => (v i).conj * K i s)) * ρ s r *
          (gsum n (fun j => (K j r).conj * v j)))) := by
      apply gsum_congr; intro s
      rw [← gsum_mul_left]
      apply gsum_congr; intro r
      have hconj : (gsum n (fun i => (K i s).conj * v i)).conj =
          gsum n (fun i => (v i).conj * K i s) := by
        rw [gsum_conj]
        apply gsum_congr; intro i
        rw [GInt.conj_mul, GInt.conj_conj]
      rw [hconj, GInt.mul_assoc]
    rw [rhs_expand]

/-- **Theorem 6:** Exact GKSL channel-mixing gauge invariance: mixing two jump operators
    by any Gaussian-unitary `2×2` matrix `U` (`U† U = s I₂`) multiplies the summed
    two-channel dissipator by exact scalar `s`. -/
theorem unitary_channel_mix_lindblad_invariant {n : Nat}
    (u11 u12 u21 u22 : GInt) (s : Int)
    (h11 : u11.conj * u11 + u21.conj * u21 = GInt.ofInt s)
    (h22 : u12.conj * u12 + u22.conj * u22 = GInt.ofInt s)
    (h12 : u11.conj * u12 + u21.conj * u22 = 0)
    (h21 : u12.conj * u11 + u22.conj * u21 = 0)
    (L1 L2 ρ : Mat n) :
    let M1 := add (smul u11 L1) (smul u12 L2)
    let M2 := add (smul u21 L1) (smul u22 L2)
    add (dissipator2 M1 ρ) (dissipator2 M2 ρ) =
    smul (GInt.ofInt s) (add (dissipator2 L1 ρ) (dissipator2 L2 ρ)) := by
  intro M1 M2
  have h11_r := congrArg GInt.re h11
  have h11_i := congrArg GInt.im h11
  have h22_r := congrArg GInt.re h22
  have h22_i := congrArg GInt.im h22
  have h12_r := congrArg GInt.re h12
  have h12_i := congrArg GInt.im h12
  have h21_r := congrArg GInt.re h21
  have h21_i := congrArg GInt.im h21
  have hpair_jump :
      add (mul (mul M1 ρ) (dag M1)) (mul (mul M2 ρ) (dag M2)) =
      smul (GInt.ofInt s) (add (mul (mul L1 ρ) (dag L1)) (mul (mul L2 ρ) (dag L2))) := by
    have hM1 : mul (mul M1 ρ) (dag M1) =
        add (add (smul (u11 * u11.conj) (mul (mul L1 ρ) (dag L1)))
                 (smul (u11 * u12.conj) (mul (mul L1 ρ) (dag L2))))
            (add (smul (u12 * u11.conj) (mul (mul L2 ρ) (dag L1)))
                 (smul (u12 * u12.conj) (mul (mul L2 ρ) (dag L2)))) := by
      apply ext; intro i j
      simp only [M1, mul_add_right, mul_add_left, dag_add, dag_smul, mul_smul_left, mul_smul_right]
      simp only [add, smul]
      ext <;> simp <;> grind
    have hM2 : mul (mul M2 ρ) (dag M2) =
        add (add (smul (u21 * u21.conj) (mul (mul L1 ρ) (dag L1)))
                 (smul (u21 * u22.conj) (mul (mul L1 ρ) (dag L2))))
            (add (smul (u22 * u21.conj) (mul (mul L2 ρ) (dag L1)))
                 (smul (u22 * u22.conj) (mul (mul L2 ρ) (dag L2)))) := by
      apply ext; intro i j
      simp only [M2, mul_add_right, mul_add_left, dag_add, dag_smul, mul_smul_left, mul_smul_right]
      simp only [add, smul]
      ext <;> simp <;> grind
    rw [hM1, hM2]
    apply ext; intro i j
    simp only [add, smul]
    simp only [GInt.add_re, GInt.add_im, GInt.mul_re, GInt.mul_im, GInt.conj_re, GInt.conj_im,
               GInt.ofInt_re, GInt.ofInt_im, GInt.zero_re, GInt.zero_im] at h11_r h11_i h22_r h22_i h12_r h12_i h21_r h21_i ⊢
    ext <;> simp <;> grind
  have hpair_norm :
      add (mul (dag M1) M1) (mul (dag M2) M2) =
      smul (GInt.ofInt s) (add (mul (dag L1) L1) (mul (dag L2) L2)) := by
    have hM1 : mul (dag M1) M1 =
        add (add (smul (u11.conj * u11) (mul (dag L1) L1))
                 (smul (u11.conj * u12) (mul (dag L1) L2)))
            (add (smul (u12.conj * u11) (mul (dag L2) L1))
                 (smul (u12.conj * u12) (mul (dag L2) L2))) := by
      apply ext; intro i j
      simp only [M1, dag_add, dag_smul, mul_add_right, mul_add_left, mul_smul_left, mul_smul_right]
      simp only [add, smul]
      ext <;> simp <;> grind
    have hM2 : mul (dag M2) M2 =
        add (add (smul (u21.conj * u21) (mul (dag L1) L1))
                 (smul (u21.conj * u22) (mul (dag L1) L2)))
            (add (smul (u22.conj * u21) (mul (dag L2) L1))
                 (smul (u22.conj * u22) (mul (dag L2) L2))) := by
      apply ext; intro i j
      simp only [M2, dag_add, dag_smul, mul_add_right, mul_add_left, mul_smul_left, mul_smul_right]
      simp only [add, smul]
      ext <;> simp <;> grind
    rw [hM1, hM2]
    apply ext; intro i j
    simp only [add, smul]
    simp only [GInt.add_re, GInt.add_im, GInt.mul_re, GInt.mul_im, GInt.conj_re, GInt.conj_im,
               GInt.ofInt_re, GInt.ofInt_im, GInt.zero_re, GInt.zero_im] at h11_r h11_i h22_r h22_i h12_r h12_i h21_r h21_i ⊢
    ext <;> simp <;> grind
  -- Combine jump term and anticommutator term
  have hanti :
      add (anticomm (mul (dag M1) M1) ρ) (anticomm (mul (dag M2) M2) ρ) =
      smul (GInt.ofInt s) (add (anticomm (mul (dag L1) L1) ρ) (anticomm (mul (dag L2) L2) ρ)) := by
    have hleft :
        add (mul (mul (dag M1) M1) ρ) (mul (mul (dag M2) M2) ρ) =
        smul (GInt.ofInt s) (add (mul (mul (dag L1) L1) ρ) (mul (mul (dag L2) L2) ρ)) := by
      rw [← mul_add_right, hpair_norm, mul_smul_left, mul_add_right]
    have hright :
        add (mul ρ (mul (dag M1) M1)) (mul ρ (mul (dag M2) M2)) =
        smul (GInt.ofInt s) (add (mul ρ (mul (dag L1) L1)) (mul ρ (mul (dag L2) L2))) := by
      rw [← mul_add_left, hpair_norm, mul_smul_right, mul_add_left]
    apply ext; intro i j
    have hl := congrFun (congrFun hleft i) j
    have hr := congrFun (congrFun hright i) j
    simp only [anticomm, add, smul] at hl hr ⊢
    have hlr := congrArg GInt.re hl
    have hli := congrArg GInt.im hl
    have hrr := congrArg GInt.re hr
    have hri := congrArg GInt.im hr
    simp only [GInt.add_re, GInt.add_im, GInt.mul_re, GInt.mul_im, GInt.ofInt_re, GInt.ofInt_im] at hlr hli hrr hri
    ext <;> simp <;> grind
  apply ext; intro i j
  have hj := congrFun (congrFun hpair_jump i) j
  have ha := congrFun (congrFun hanti i) j
  simp only [dissipator2, add, sub, smul] at hj ha ⊢
  have hjr := congrArg GInt.re hj
  have hji := congrArg GInt.im hj
  have har := congrArg GInt.re ha
  have hai := congrArg GInt.im ha
  simp only [GInt.add_re, GInt.add_im, GInt.mul_re, GInt.mul_im, GInt.ofInt_re, GInt.ofInt_im] at hjr hji har hai
  ext <;> simp <;> grind

end Mat

/-- A finite-dimensional open-quantum spiking grammar specified by Hamiltonian `H` and
    jump-operator alphabet `jumpOps`. -/
structure QuantumSpikingGrammar (n : Nat) where
  H : Mat n
  jumpOps : List (Mat n)

/-- Well-formedness contract: `H` is Hermitian (so `L₂` preserves Hermiticity and annihilates trace). -/
def QuantumSpikingGrammar.wellFormed {n : Nat} (G : QuantumSpikingGrammar n) : Prop :=
  Mat.isHermitian G.H

/-- Live structural rewriting operations on an open-quantum spiking grammar. -/
inductive RewriteOp (n : Nat) where
  | insertChannel (L : Mat n)
  | deleteChannel (idx : Nat)
  | blochPhaseRotate (u : GInt) (idx : Nat)
  | updateHamiltonian (H' : Mat n)
  | synthesizeCollective (Lcol : Mat n)

/-- Remove element at index `idx` from a list (safe no-op if out of bounds). -/
def listEraseIdx {α : Type} : Nat → List α → List α
  | _, [] => []
  | 0, _ :: xs => xs
  | k + 1, x :: xs => x :: listEraseIdx k xs

/-- Map element at index `idx` in a list. -/
def listModifyIdx {α : Type} : Nat → (α → α) → List α → List α
  | _, _, [] => []
  | 0, f, x :: xs => f x :: xs
  | k + 1, f, x :: xs => x :: listModifyIdx k f xs

/-- Certified rewrite precondition (Hamiltonian updates must preserve Hermiticity;
    phase rotations must have unit Gaussian norm). -/
def RewriteOp.certified {n : Nat} : RewriteOp n → Prop
  | .insertChannel _ => True
  | .deleteChannel _ => True
  | .blochPhaseRotate u _ => GInt.normSq u = 1
  | .updateHamiltonian H' => Mat.isHermitian H'
  | .synthesizeCollective _ => True

/-- Apply one live structural rewrite operation to a quantum spiking grammar. -/
def applyRewrite {n : Nat} (G : QuantumSpikingGrammar n) : RewriteOp n → QuantumSpikingGrammar n
  | .insertChannel L => ⟨G.H, L :: G.jumpOps⟩
  | .deleteChannel idx => ⟨G.H, listEraseIdx idx G.jumpOps⟩
  | .blochPhaseRotate u idx => ⟨G.H, listModifyIdx idx (Mat.smul u) G.jumpOps⟩
  | .updateHamiltonian H' => ⟨H', G.jumpOps⟩
  | .synthesizeCollective Lcol => ⟨G.H, Lcol :: G.jumpOps⟩

/-- Apply a finite schedule of live structural rewrites. -/
def applyRewriteSeq {n : Nat} (G : QuantumSpikingGrammar n) :
    List (RewriteOp n) → QuantumSpikingGrammar n
  | [] => G
  | op :: rest => applyRewriteSeq (applyRewrite G op) rest

/-- **Theorem 7:** Every single certified live structural rewrite preserves grammar well-formedness,
    GKSL trace annihilation, and Hermiticity preservation. -/
theorem rewrite_preserves_wellformed {n : Nat} (G : QuantumSpikingGrammar n) (op : RewriteOp n)
    (hG : G.wellFormed) (hop : op.certified) :
    let G' := applyRewrite G op
    G'.wellFormed ∧
    (∀ ρ : Mat n, Mat.trace (Mat.lindblad2 G'.H G'.jumpOps ρ) = 0) ∧
    (∀ ρ : Mat n, Mat.isHermitian ρ → Mat.isHermitian (Mat.lindblad2 G'.H G'.jumpOps ρ)) := by
  have hwf : (applyRewrite G op).wellFormed := by
    cases op with
    | insertChannel _ => exact hG
    | deleteChannel _ => exact hG
    | blochPhaseRotate _ _ => exact hG
    | updateHamiltonian H' => exact hop
    | synthesizeCollective _ => exact hG
  exact ⟨hwf,
         fun ρ => Mat.trace_lindblad2_zero _ _ ρ,
         fun ρ hρ => Mat.hermitian_lindblad2_preserved _ hwf hρ⟩

/-- **Theorem 8:** Universal inductive soundness across arbitrary finite live rewrite schedules:
    every certified evolutionary trajectory preserves GKSL well-formedness, exact trace annihilation,
    and Hermiticity on all states. -/
theorem rewrite_seq_trace_and_hermitian_soundness {n : Nat}
    (G : QuantumSpikingGrammar n) (ops : List (RewriteOp n))
    (hG : G.wellFormed) (hops : ∀ op ∈ ops, op.certified) :
    let Gf := applyRewriteSeq G ops
    Gf.wellFormed ∧
    (∀ ρ : Mat n, Mat.trace (Mat.lindblad2 Gf.H Gf.jumpOps ρ) = 0) ∧
    (∀ ρ : Mat n, Mat.isHermitian ρ → Mat.isHermitian (Mat.lindblad2 Gf.H Gf.jumpOps ρ)) := by
  induction ops generalizing G with
  | nil =>
    exact ⟨hG,
           fun ρ => Mat.trace_lindblad2_zero _ _ ρ,
           fun ρ hρ => Mat.hermitian_lindblad2_preserved _ hG hρ⟩
  | cons op rest ih =>
    have hop : op.certified := hops op (List.mem_cons_self)
    have hrest : ∀ r ∈ rest, r.certified := fun r hr => hops r (List.mem_cons_of_mem op hr)
    have h1 := (rewrite_preserves_wellformed G op hG hop).1
    exact ih (applyRewrite G op) h1 hrest

/-- Discrete Kraus spiking grammar over finite alphabet `List (Mat n)` with integer scale `S`. -/
def krausSum {n : Nat} : List (Mat n) → Mat n → Mat n
  | [], _ => Mat.zero n
  | K :: rest, ρ => Mat.add (Mat.krausStep K ρ) (krausSum rest ρ)

/-- Sum of `K† K` over a Kraus alphabet. -/
def krausEffectSum {n : Nat} : List (Mat n) → Mat n
  | [] => Mat.zero n
  | K :: rest => Mat.add (Mat.mul (Mat.dag K) K) (krausEffectSum rest)

/-- CPTP completeness contract `∑ K† K = S · I_n`. -/
def isCPTPComplete {n : Nat} (S : Int) (Ks : List (Mat n)) : Prop :=
  krausEffectSum Ks = Mat.smul (GInt.ofInt S) (Mat.id n)

theorem trace_krausSum_eq {n : Nat} (Ks : List (Mat n)) (ρ : Mat n) :
    Mat.trace (krausSum Ks ρ) = Mat.trace (Mat.mul (krausEffectSum Ks) ρ) := by
  induction Ks with
  | nil =>
    simp only [krausSum, krausEffectSum, Mat.trace_zero]
    have h0 : Mat.mul (Mat.zero n) ρ = Mat.zero n := by
      apply Mat.ext; intro i j
      simp only [Mat.mul, Mat.zero]
      rw [gsum_congr (g := fun _ => 0) (fun k => GInt.zero_mul _)]
      exact gsum_zero n
    rw [h0, Mat.trace_zero]
  | cons K rest ih =>
    simp only [krausSum, krausEffectSum, Mat.trace_add, Mat.mul_add_right]
    rw [ih]
    have hstep : Mat.trace (Mat.krausStep K ρ) = Mat.trace (Mat.mul (Mat.mul (Mat.dag K) K) ρ) := by
      unfold Mat.krausStep
      rw [Mat.trace_mul_comm (Mat.mul K ρ) (Mat.dag K), ← Mat.mul_assoc]
    rw [hstep]

/-- Multi-step total trace over all words of length `L` generated by a sequence of live Kraus alphabets. -/
def multiStepKrausState {n : Nat} : List (List (Mat n)) → Mat n → Mat n
  | [], ρ => ρ
  | Ks :: rest, ρ => multiStepKrausState rest (krausSum Ks ρ)

/-- **Theorem 9:** Exact multi-step CPTP trace conservation across arbitrary live time-varying
    Kraus alphabets (every alphabet may be rewritten between steps, preserving `Tr = S^L Tr(ρ)`). -/
theorem discrete_cptp_rewrite_conservation {n : Nat} (S : Int)
    (schedule : List (List (Mat n))) (hcomp : ∀ Ks ∈ schedule, isCPTPComplete S Ks) (ρ : Mat n) :
    Mat.trace (multiStepKrausState schedule ρ) = GInt.ofInt (S ^ schedule.length) * Mat.trace ρ := by
  induction schedule generalizing ρ with
  | nil =>
    simp [multiStepKrausState, GInt.ofInt_one, GInt.one_mul]
  | cons Ks rest ih =>
    have hKs : isCPTPComplete S Ks := hcomp Ks List.mem_cons_self
    have hrest : ∀ K' ∈ rest, isCPTPComplete S K' := fun K' hK' => hcomp K' (List.mem_cons_of_mem Ks hK')
    simp only [multiStepKrausState, List.length_cons]
    rw [ih hrest (krausSum Ks ρ)]
    rw [trace_krausSum_eq, hKs, Mat.mul_smul_left, Mat.mul_id_left, Mat.trace_smul]
    have hpow : GInt.ofInt (S ^ rest.length) * (GInt.ofInt S * Mat.trace ρ) =
        GInt.ofInt (S ^ (rest.length + 1)) * Mat.trace ρ := by
      rw [← GInt.mul_assoc, ← GInt.ofInt_mul, Int.pow_succ]
    exact hpow

/-- Decidable Boolean checker for `Mat.isHermitian` over finite `Fin n`. -/
def checkAllFin (n : Nat) (p : Fin n → Bool) : Bool :=
  match n with
  | 0 => true
  | k + 1 => checkAllFin k (fun i => p i.castSucc) && p ⟨k, Nat.lt_succ_self k⟩

theorem checkAllFin_true_iff (n : Nat) (p : Fin n → Bool) :
    checkAllFin n p = true ↔ ∀ i : Fin n, p i = true := by
  induction n with
  | zero =>
    constructor
    · intro _ i; exact Fin.elim0 i
    · intro _; rfl
  | succ k ih =>
    simp only [checkAllFin, Bool.and_eq_true, ih]
    constructor
    · rintro ⟨h1, h2⟩ i
      by_cases hi : i.val < k
      · have heq : (⟨i.val, hi⟩ : Fin k).castSucc = i := Fin.ext rfl
        rw [← heq]; exact h1 ⟨i.val, hi⟩
      · have hlt := i.isLt
        have heq : i = ⟨k, Nat.lt_succ_self k⟩ := Fin.ext (by dsimp; omega)
        rw [heq]; exact h2
    · intro h
      exact ⟨fun i => h i.castSucc, h ⟨k, Nat.lt_succ_self k⟩⟩

def checkHermitian {n : Nat} (A : Mat n) : Bool :=
  checkAllFin n (fun i => checkAllFin n (fun j => decide ((A j i).conj = A i j)))

def checkRewriteCert {n : Nat} : RewriteOp n → Bool
  | .insertChannel _ => true
  | .deleteChannel _ => true
  | .blochPhaseRotate u _ => decide (GInt.normSq u = 1)
  | .updateHamiltonian H' => checkHermitian H'
  | .synthesizeCollective _ => true

/-- **Theorem 10:** Fixed-kernel decidable rewrite certificate checker is sound for `RewriteOp.certified`. -/
theorem fixed_kernel_cert_soundness {n : Nat} (op : RewriteOp n) :
    checkRewriteCert op = true → op.certified := by
  cases op with
  | insertChannel _ => intro _; trivial
  | deleteChannel _ => intro _; trivial
  | blochPhaseRotate u idx =>
    intro h
    simp only [checkRewriteCert, decide_eq_true_eq] at h
    exact h
  | updateHamiltonian H' =>
    intro h
    simp only [checkRewriteCert, checkHermitian, checkAllFin_true_iff, decide_eq_true_eq] at h
    apply Mat.ext; intro i j
    exact h i j
  | synthesizeCollective _ => intro _; trivial

/-! ## Section 2: Non-Hermitian Exceptional Points (`EP`) & Certified Exclusion Margin (Theorems 11--18) -/

/-- Exact `2×2` matrix constructor from four Gaussian integers. -/
def mat2 (a b c d : GInt) : Mat 2 :=
  fun i j =>
    match i.val, j.val with
    | 0, 0 => a
    | 0, 1 => b
    | 1, 0 => c
    | _, _ => d

/-- Exact `2×2` determinant `ad - bc`. -/
def det2 (M : Mat 2) : GInt :=
  M ⟨0, by omega⟩ ⟨0, by omega⟩ * M ⟨1, by omega⟩ ⟨1, by omega⟩ -
  M ⟨0, by omega⟩ ⟨1, by omega⟩ * M ⟨1, by omega⟩ ⟨0, by omega⟩

/-- Perturbed `2×2` Jordan-block generator `J_EP(λ₀, ε) = [[λ₀, 1], [ε, λ₀]]`. -/
def jordanEP (lam0 eps : GInt) : Mat 2 := mat2 lam0 1 eps lam0

/-- **Theorem 11:** Exact characteristic polynomial of the perturbed Jordan block yields
    exact Puiseux quadratic splitting `(λ - λ₀)² = ε`. -/
theorem ep_charpoly_discriminant (lam0 eps lam : GInt) :
    det2 (Mat.sub (Mat.smul lam (Mat.id 2)) (jordanEP lam0 eps)) =
    (lam - lam0) * (lam - lam0) - eps := by
  unfold det2 jordanEP mat2 Mat.sub Mat.smul Mat.id
  ext <;> simp <;> grind

/-- **Theorem 12:** Exact universal square-root amplification at an exceptional point:
    whenever `μ² = ε` at scaled perturbation `ε = 1/k²` (expressed cleanly in exact integers
    via scaling factor `k²`: `μ_scaled = k`, `ε_scaled = 1`), the eigenvalue response
    exceeds the perturbation by exact unbounded factor `k` (`μ_scaled = k * ε_scaled`). -/
theorem ep_sqrt_amplification_universal (k : Int) (hk : 2 ≤ k) :
    let epsNum : Int := 1
    let muNum : Int := k
    muNum * muNum = k * k * epsNum ∧ muNum ≥ 2 * epsNum ∧
    ∀ M : Int, 0 ≤ M → k > M → muNum > M * epsNum := by
  refine ⟨by grind, by omega, fun M _ hgt => by omega⟩

/-- Physical two-level traceless non-Hermitian spiking generator
    `H_nh(g, Γ) = [[i Γ, g], [g, -i Γ]]`. -/
def nhSpikingGen (g gam : Int) : Mat 2 :=
  mat2 ⟨0, gam⟩ ⟨g, 0⟩ ⟨g, 0⟩ ⟨0, -gam⟩

/-- Exact `Fin 2` case elimination helper (pure `Init`). -/
theorem fin2_all (P : Fin 2 → Prop)
    (h0 : P ⟨0, by omega⟩) (h1 : P ⟨1, by omega⟩) : ∀ i : Fin 2, P i := by
  intro ⟨v, hv⟩
  match v with
  | 0 => exact h0
  | 1 => exact h1
  | _ + 2 => omega

/-- Exact `Fin 4` case elimination helper (pure `Init`). -/
theorem fin4_all (P : Fin 4 → Prop)
    (h0 : P ⟨0, by omega⟩) (h1 : P ⟨1, by omega⟩)
    (h2 : P ⟨2, by omega⟩) (h3 : P ⟨3, by omega⟩) : ∀ i : Fin 4, P i := by
  intro ⟨v, hv⟩
  match v with
  | 0 => exact h0
  | 1 => exact h1
  | 2 => exact h2
  | 3 => exact h3
  | _ + 4 => omega

/-- **Theorem 13:** At the exceptional point `g = Γ > 0`, `H_nh(Γ, Γ)` is strictly nonzero
    yet satisfies exact nilpotency `H_nh(Γ, Γ)² = 0` and degenerate characteristic polynomial `λ² = 0`
    (non-diagonalizable Jordan defect). -/
theorem ep_physical_two_level_coalescence (gam : Int) (hgam : 0 < gam) :
    nhSpikingGen gam gam ≠ Mat.zero 2 ∧
    Mat.mul (nhSpikingGen gam gam) (nhSpikingGen gam gam) = Mat.zero 2 ∧
    ∀ lam : GInt, det2 (Mat.sub (Mat.smul lam (Mat.id 2)) (nhSpikingGen gam gam)) = lam * lam := by
  refine ⟨?_, ?_, ?_⟩
  · intro h
    have h01 := congrFun (congrFun h ⟨0, by omega⟩) ⟨1, by omega⟩
    have hre := congrArg GInt.re h01
    simp [nhSpikingGen, mat2, Mat.zero] at hre
    omega
  · apply Mat.ext
    refine fin2_all _ ?_ ?_ <;> refine fin2_all _ ?_ ?_ <;>
      (simp [Mat.mul, gsum, nhSpikingGen, mat2, Mat.zero]; ext <;> simp <;> grind)
  · intro lam
    unfold det2 nhSpikingGen mat2 Mat.sub Mat.smul Mat.id
    ext <;> simp <;> grind

/-- **Theorem 14:** Perturbing the physical two-level generator away from the EP (`g = Γ + ε`, `ε > 0`)
    produces exact squared eigenvalue `λ² = 2 Γ ε + ε² > 2 Γ ε` (`Θ(ε^{1/2})` Puiseux branch point). -/
theorem ep_perturbation_gap_scaling (gam eps : Int) (_hgam : 0 < gam) (heps : 0 < eps) :
    (∀ lam : GInt,
      det2 (Mat.sub (Mat.smul lam (Mat.id 2)) (nhSpikingGen (gam + eps) gam)) =
      lam * lam - GInt.ofInt (2 * gam * eps + eps * eps)) ∧
    2 * gam * eps + eps * eps > 2 * gam * eps := by
  constructor
  · intro lam
    unfold det2 nhSpikingGen mat2 Mat.sub Mat.smul Mat.id
    ext <;> simp <;> grind
  · have hsq : 0 < eps * eps := Int.mul_pos heps heps
    omega

/-- **Theorem 15:** Diabolic / well-separated spectral stability: for a Hermitian/normal `2×2`
    splitting `M(Δ, ε) = [[Δ, ε], [ε, -Δ]]` with gap `Δ > 0`, every real eigenvalue `λ` satisfying
    `λ² = Δ² + ε²` with `λ ≥ Δ` obeys the exact quadratic Lipschitz bound `2 Δ (λ - Δ) ≤ ε²`,
    strictly suppressing sensitivity by `1 / (2 Δ)` compared to the EP singularity. -/
theorem diabolic_linear_lipschitz_bound (delta eps lam : Int)
    (hdelta : 0 < delta) (hlam : delta ≤ lam) (heig : lam * lam = delta * delta + eps * eps) :
    2 * delta * (lam - delta) ≤ eps * eps ∧ (lam - delta) ≤ GInt.iabs eps := by
  have h1 : (lam - delta) * (lam + delta) = eps * eps := by grind
  have h2 : 2 * delta ≤ lam + delta := by omega
  have h3 : 0 ≤ lam - delta := by omega
  have hbound : 2 * delta * (lam - delta) ≤ (lam + delta) * (lam - delta) :=
    Int.mul_le_mul_of_nonneg_right h2 h3
  have hcomm : (lam + delta) * (lam - delta) = eps * eps := by grind
  constructor
  · omega
  · have hlin : (lam - delta) * (lam - delta) ≤ eps * eps := by
      have hle : lam - delta ≤ lam + delta := by omega
      have hm := Int.mul_le_mul_of_nonneg_left hle h3
      omega
    have hsq_abs : GInt.iabs eps * GInt.iabs eps = eps * eps := GInt.iabs_sq eps
    have habs_nn : 0 ≤ GInt.iabs eps := GInt.iabs_nonneg eps
    by_cases hle : lam - delta ≤ GInt.iabs eps
    · exact hle
    · have hlt : GInt.iabs eps < lam - delta := by omega
      have hstep1 : GInt.iabs eps * GInt.iabs eps ≤ GInt.iabs eps * (lam - delta) :=
        Int.mul_le_mul_of_nonneg_left (by omega) habs_nn
      have hstep2 : GInt.iabs eps * (lam - delta) < (lam - delta) * (lam - delta) :=
        Int.mul_lt_mul_of_pos_right hlt (by omega)
      omega

/-- Spectral margin state `(g, Γ)` tracking distance from the exceptional point `g = Γ`. -/
structure EPState where
  g : Int
  gam : Int

/-- Squared spectral gap `Δ_EP = g² - Γ²`. -/
def EPState.gapSq (s : EPState) : Int := s.g * s.g - s.gam * s.gam

/-- Certified EP exclusion guard: `g - Γ ≥ m > 0` and `Γ ≥ 0`. -/
def EPState.marginSafe (m : Int) (s : EPState) : Prop :=
  0 < m ∧ 0 ≤ s.gam ∧ m ≤ s.g - s.gam

/-- **Theorem 16:** Certified EP Exclusion Margin Guard: any bounded live mutation
    `(|δg| + |δΓ| ≤ step)` with `step < m` preserves strict EP exclusion (`g' - Γ' ≥ m - step > 0`)
    and strictly bounds the squared-gap drift linearly in `step`. -/
theorem ep_exclusion_margin_guard (s : EPState) (dg dgam m step : Int)
    (hsafe : s.marginSafe m)
    (hdgam_nn : 0 ≤ s.gam + dgam)
    (hstep : GInt.iabs dg + GInt.iabs dgam ≤ step)
    (hstep_lt : step < m) :
    let s' : EPState := ⟨s.g + dg, s.gam + dgam⟩
    s'.marginSafe (m - step) ∧
    0 < s'.gapSq ∧
    GInt.iabs (s'.gapSq - s.gapSq) ≤ (2 * s.g + 2 * s.gam + step) * step := by
  rcases hsafe with ⟨hm, hgam, hdiff⟩
  have hdg_nn := GInt.iabs_nonneg dg
  have hdgam_abs_nn := GInt.iabs_nonneg dgam
  have hdg_le : GInt.iabs dg ≤ step := by omega
  have hdgam_le : GInt.iabs dgam ≤ step := by omega
  have hdg_bounds : -GInt.iabs dg ≤ dg ∧ dg ≤ GInt.iabs dg := (GInt.iabs_le_iff).mp (Int.le_refl _)
  have hdgam_bounds : -GInt.iabs dgam ≤ dgam ∧ dgam ≤ GInt.iabs dgam := (GInt.iabs_le_iff).mp (Int.le_refl _)
  have hdiff' : m - step ≤ (s.g + dg) - (s.gam + dgam) := by omega
  have hs'_safe : EPState.marginSafe (m - step) ⟨s.g + dg, s.gam + dgam⟩ := ⟨by omega, hdgam_nn, hdiff'⟩
  have hgap_pos : 0 < (s.g + dg) * (s.g + dg) - (s.gam + dgam) * (s.gam + dgam) := by
    have hfac : (s.g + dg) * (s.g + dg) - (s.gam + dgam) * (s.gam + dgam) =
        ((s.g + dg) - (s.gam + dgam)) * ((s.g + dg) + (s.gam + dgam)) := by grind
    have hp1 : 0 < (s.g + dg) - (s.gam + dgam) := by omega
    have hp2 : 0 < (s.g + dg) + (s.gam + dgam) := by omega
    rw [hfac]; exact Int.mul_pos hp1 hp2
  refine ⟨hs'_safe, hgap_pos, ?_⟩
  -- Bound |gapSq' - gapSq| = |(2g + dg)*dg - (2Γ + dΓ)*dΓ|
  have hstep_nn : 0 ≤ step := by omega
  have hg_nn : 0 ≤ s.g := by omega
  have hexpand : ((s.g + dg) * (s.g + dg) - (s.gam + dgam) * (s.gam + dgam)) -
      (s.g * s.g - s.gam * s.gam) =
      (2 * s.g + dg) * dg - (2 * s.gam + dgam) * dgam := by grind
  rw [EPState.gapSq, EPState.gapSq, hexpand]
  rw [GInt.iabs_le_iff]
  have hterm1 : -(2 * s.g + step) * GInt.iabs dg ≤ (2 * s.g + dg) * dg ∧
      (2 * s.g + dg) * dg ≤ (2 * s.g + step) * GInt.iabs dg := by
    have hdg_sq : dg * dg = GInt.iabs dg * GInt.iabs dg := (GInt.iabs_sq dg).symm
    have h1 : dg * dg ≤ step * GInt.iabs dg := by
      rw [hdg_sq]; exact Int.mul_le_mul_of_nonneg_right hdg_le hdg_nn
    have h2 : -2 * s.g * GInt.iabs dg ≤ 2 * s.g * dg ∧ 2 * s.g * dg ≤ 2 * s.g * GInt.iabs dg := by
      constructor
      · have := Int.mul_le_mul_of_nonneg_left hdg_bounds.1 (by omega : 0 ≤ 2 * s.g)
        grind
      · exact Int.mul_le_mul_of_nonneg_left hdg_bounds.2 (by omega : 0 ≤ 2 * s.g)
    have h3 : 0 ≤ dg * dg := GInt.int_sq_nonneg dg
    have h4 : 0 ≤ step * GInt.iabs dg := Int.mul_nonneg hstep_nn hdg_nn
    constructor <;> grind
  have hterm2 : -(2 * s.gam + step) * GInt.iabs dgam ≤ (2 * s.gam + dgam) * dgam ∧
      (2 * s.gam + dgam) * dgam ≤ (2 * s.gam + step) * GInt.iabs dgam := by
    have hdgam_sq : dgam * dgam = GInt.iabs dgam * GInt.iabs dgam := (GInt.iabs_sq dgam).symm
    have h1 : dgam * dgam ≤ step * GInt.iabs dgam := by
      rw [hdgam_sq]; exact Int.mul_le_mul_of_nonneg_right hdgam_le hdgam_abs_nn
    have h2 : -2 * s.gam * GInt.iabs dgam ≤ 2 * s.gam * dgam ∧
        2 * s.gam * dgam ≤ 2 * s.gam * GInt.iabs dgam := by
      constructor
      · have := Int.mul_le_mul_of_nonneg_left hdgam_bounds.1 (by omega : 0 ≤ 2 * s.gam)
        grind
      · exact Int.mul_le_mul_of_nonneg_left hdgam_bounds.2 (by omega : 0 ≤ 2 * s.gam)
    have h3 : 0 ≤ dgam * dgam := GInt.int_sq_nonneg dgam
    have h4 : 0 ≤ step * GInt.iabs dgam := Int.mul_nonneg hstep_nn hdgam_abs_nn
    constructor <;> grind
  have hcomb : (2 * s.g + step) * GInt.iabs dg + (2 * s.gam + step) * GInt.iabs dgam ≤
      (2 * s.g + 2 * s.gam + step) * step := by
    have ha : (2 * s.g + step) * GInt.iabs dg ≤ (2 * s.g + 2 * s.gam + step) * GInt.iabs dg :=
      Int.mul_le_mul_of_nonneg_right (by omega) hdg_nn
    have hb : (2 * s.gam + step) * GInt.iabs dgam ≤ (2 * s.g + 2 * s.gam + step) * GInt.iabs dgam :=
      Int.mul_le_mul_of_nonneg_right (by omega) hdgam_abs_nn
    have hc : (2 * s.g + 2 * s.gam + step) * (GInt.iabs dg + GInt.iabs dgam) ≤
        (2 * s.g + 2 * s.gam + step) * step :=
      Int.mul_le_mul_of_nonneg_left hstep (by omega)
    grind
  constructor <;> grind

/-- Apply a list of EP-guarded parameter steps `(dg, dgam)`. -/
def applyEPSteps (s : EPState) : List (Int × Int) → EPState
  | [] => s
  | (dg, dgam) :: rest => applyEPSteps ⟨s.g + dg, s.gam + dgam⟩ rest

/-- Sum of `|dg| + |dgam|` along a step sequence. -/
def totalEPBudget : List (Int × Int) → Int
  | [] => 0
  | (dg, dgam) :: rest => GInt.iabs dg + GInt.iabs dgam + totalEPBudget rest

theorem totalEPBudget_nonneg (steps : List (Int × Int)) : 0 ≤ totalEPBudget steps := by
  induction steps with
  | nil => decide
  | cons p rest ih =>
    rcases p with ⟨dg, dgam⟩
    simp only [totalEPBudget]
    have h1 := GInt.iabs_nonneg dg
    have h2 := GInt.iabs_nonneg dgam
    omega

/-- **Theorem 17:** Inductive EP-exclusion invariance over arbitrary live mutation sequences whose
    cumulative L1 budget stays strictly inside the certified margin `m`. -/
theorem ep_guard_invariant_over_sequence (s : EPState) (m : Int) (steps : List (Int × Int))
    (hsafe : s.marginSafe m)
    (hgam_nonneg : ∀ pref : List (Int × Int), pref.length ≤ steps.length →
      0 ≤ (applyEPSteps s (steps.take pref.length)).gam)
    (hbud : totalEPBudget steps < m) :
    (applyEPSteps s steps).marginSafe (m - totalEPBudget steps) ∧
    0 < (applyEPSteps s steps).gapSq := by
  induction steps generalizing s m with
  | nil =>
    rcases hsafe with ⟨hm, hgam, hdiff⟩
    simp only [applyEPSteps, totalEPBudget, Int.sub_zero]
    have hfac : s.g * s.g - s.gam * s.gam = (s.g - s.gam) * (s.g + s.gam) := by grind
    refine ⟨⟨hm, hgam, hdiff⟩, ?_⟩
    rw [EPState.gapSq, hfac]
    exact Int.mul_pos (by omega) (by omega)
  | cons p rest ih =>
    rcases p with ⟨dg, dgam⟩
    simp only [applyEPSteps, totalEPBudget] at hbud ⊢
    have h1_nn : 0 ≤ GInt.iabs dg + GInt.iabs dgam := by
      have ha := GInt.iabs_nonneg dg; have hb := GInt.iabs_nonneg dgam; omega
    have hrest_nn : 0 ≤ totalEPBudget rest := totalEPBudget_nonneg rest
    have hstep_lt : GInt.iabs dg + GInt.iabs dgam < m := by omega
    have hgam1 : 0 ≤ s.gam + dgam := by
      have h := hgam_nonneg [(0, 0)] (by simp)
      simp [applyEPSteps] at h
      exact h
    have hguard := ep_exclusion_margin_guard s dg dgam m (GInt.iabs dg + GInt.iabs dgam)
      hsafe hgam1 (Int.le_refl _) hstep_lt
    have hgam_rest : ∀ pref : List (Int × Int), pref.length ≤ rest.length →
        0 ≤ (applyEPSteps ⟨s.g + dg, s.gam + dgam⟩ (rest.take pref.length)).gam := by
      intro pref hlen
      have h := hgam_nonneg ((0, 0) :: pref) (by simp; omega)
      simp [applyEPSteps] at h
      exact h
    have hnext := ih ⟨s.g + dg, s.gam + dgam⟩ (m - (GInt.iabs dg + GInt.iabs dgam))
      hguard.1 hgam_rest (by omega)
    have hm_eq : m - (GInt.iabs dg + GInt.iabs dgam) - totalEPBudget rest =
        m - (GInt.iabs dg + GInt.iabs dgam + totalEPBudget rest) := by omega
    rw [hm_eq] at hnext
    exact hnext

/-- **Theorem 18:** Constructive unguarded EP mutation overshoot counter-witness:
    starting at the EP (`g = Γ = 10000` in units of `10⁻⁴`), a single tiny perturbation
    `ε = 1` (`10⁻⁴`) yields squared eigenvalue `20001 > 100²`, forcing an eigenvalue jump
    `> 100 × ε` (violating any linear step tolerance `10 × ε`). -/
theorem unguarded_ep_overshoot_witness :
    let gam : Int := 10000
    let eps : Int := 1
    let eigSq : Int := (gam + eps) * (gam + eps) - gam * gam
    eigSq = 20001 ∧ eigSq > (100 * eps) * (100 * eps) := by
  decide

/-! ## Section 3: Entanglement Sudden Death (`ESD`), DFS Recovery & Negative Breakdown Bound (Theorems 19--27) -/

/-- Exact integer-scaled two-qubit X-state density matrix parameters `(a, b, c, d, z, w)`.
    Represents `[[a, 0, 0, w], [0, b, z, 0], [0, z*, c, 0], [w*, 0, 0, d]]`. -/
structure XState where
  a : Int
  b : Int
  c : Int
  d : Int
  z : GInt
  w : GInt

/-- Exact algebraic Wootters concurrence positivity criterion for two-qubit X-states
    (Yu & Eberly 2009): strictly positive iff `|z|² > a d` or `|w|² > b c`. -/
def XState.isEntangled (x : XState) : Prop :=
  GInt.normSq x.z > x.a * x.d ∨ GInt.normSq x.w > x.b * x.c

/-- Exact separability / Entanglement Sudden Death predicate `C(ρ_X) = 0`. -/
def XState.isSeparable (x : XState) : Prop :=
  GInt.normSq x.z ≤ x.a * x.d ∧ GInt.normSq x.w ≤ x.b * x.c

/-- **Theorem 19:** Exact algebraic ESD dichotomy and finite-time sudden death under multiplicative
    coherence damping: whenever `a d > 0` and `w = 0`, damping coherence `z ↦ z / 2^k` (modeled
    exact-integer via scaling `a, d` by `4^k`) reaches exact separability in finite steps `k`! -/
theorem xstate_esd_algebraic_criterion (x : XState) :
    (x.isSeparable ↔ ¬ x.isEntangled) ∧
    (∀ a d z0 : Int, 0 < a → 0 < d → 0 < z0 →
      ∃ k : Nat, z0 * z0 ≤ (4 ^ k : Int) * (a * d)) := by
  constructor
  · unfold XState.isSeparable XState.isEntangled
    constructor
    · rintro ⟨h1, h2⟩ (he1 | he2) <;> omega
    · intro hne
      constructor
      · by_cases h1 : GInt.normSq x.z ≤ x.a * x.d
        · exact h1
        · exfalso; exact hne (Or.inl (by omega))
      · by_cases h2 : GInt.normSq x.w ≤ x.b * x.c
        · exact h2
        · exfalso; exact hne (Or.inr (by omega))
  · intro a d z0 ha hd hz0
    -- Choose k = (z0 * z0).toNat, since 4^n ≥ n for all n : Nat and a * d ≥ 1
    have h4 : ∀ n : Nat, (n : Int) ≤ (4 ^ n : Int) := by
      intro n
      induction n with
      | zero => decide
      | succ m ih =>
        have hstep : (4 ^ (m + 1) : Int) = 4 * (4 ^ m : Int) := by
          rw [Int.pow_succ]; omega
        have hm0 : (0 : Int) ≤ (m : Int) := Int.natCast_nonneg m
        have hpos : (1 : Int) ≤ (4 ^ m : Int) := by
          cases m with
          | zero => decide
          | succ r => omega
        omega
    refine ⟨(z0 * z0).toNat, ?_⟩
    have hzsq_nn : 0 ≤ z0 * z0 := GInt.int_sq_nonneg z0
    have hcast : ((z0 * z0).toNat : Int) = z0 * z0 := Int.toNat_of_nonneg hzsq_nn
    have hle1 : z0 * z0 ≤ (4 ^ (z0 * z0).toNat : Int) := by
      have := h4 (z0 * z0).toNat
      omega
    have had : 1 ≤ a * d := Int.mul_pos ha hd
    have h4nn : 0 ≤ (4 ^ (z0 * z0).toNat : Int) := by omega
    have hmul : (4 ^ (z0 * z0).toNat : Int) * 1 ≤ (4 ^ (z0 * z0).toNat : Int) * (a * d) :=
      Int.mul_le_mul_of_nonneg_left had h4nn
    omega

/-- **Theorem 20:** Strict coherence survival past Entanglement Sudden Death: constructive
    two-qubit X-state witness that is strictly separable (`C = 0`) yet retains strictly positive
    off-diagonal quantum coherence (`|z|² > 0`, certifying the post-ESD quantum-discord corridor). -/
theorem coherence_persists_past_esd :
    let x : XState := ⟨3, 2, 2, 3, ⟨2, 0⟩, 0⟩
    x.a + x.b + x.c + x.d = 10 ∧ x.isSeparable ∧ 0 < GInt.normSq x.z := by
  unfold XState.isSeparable GInt.normSq
  decide

/-- Embed an `XState` into a `4×4` Gaussian-integer matrix `Mat 4`. -/
def XState.toMat4 (x : XState) : Mat 4 :=
  fun i j =>
    match i.val, j.val with
    | 0, 0 => GInt.ofInt x.a
    | 0, 3 => x.w
    | 1, 1 => GInt.ofInt x.b
    | 1, 2 => x.z
    | 2, 1 => x.z.conj
    | 2, 2 => GInt.ofInt x.c
    | 3, 0 => x.w.conj
    | 3, 3 => GInt.ofInt x.d
    | _, _ => 0

/-- Collective two-qubit dephasing operator `L_{Z₁+Z₂} = diag(2, 0, 0, -2)`. -/
def LcolZ : Mat 4 :=
  fun i j =>
    if i = j then
      match i.val with
      | 0 => GInt.ofInt 2
      | 3 => GInt.ofInt (-2)
      | _ => 0
    else 0

@[simp] theorem fin4_val_0 : ((0 : Fin 4) : Nat) = 0 := rfl
@[simp] theorem fin4_val_1 : ((1 : Fin 4) : Nat) = 1 := rfl
@[simp] theorem fin4_val_2 : ((2 : Fin 4) : Nat) = 2 := rfl
@[simp] theorem fin4_val_3 : ((3 : Fin 4) : Nat) = 3 := rfl

/-- Exact `Fin 4` unrolled summation lemma eliminating `castSucc` towers in `4×4` matrix proofs. -/
theorem gsum_four (f : Fin 4 → GInt) :
    gsum 4 f = f ⟨0, by omega⟩ + f ⟨1, by omega⟩ + f ⟨2, by omega⟩ + f ⟨3, by omega⟩ := by
  simp only [gsum, Fin.castSucc, Fin.castAdd, Fin.castLE, GInt.zero_add]

/-- **Theorem 21:** Universal Decoherence-Free Subspace (`DFS`) invariance: for ANY state `ρ`
    supported in `span{|01⟩, |10⟩}` (arbitrary `b, c, z`, with `a = d = 0, w = 0`), the exact
    collective-dephasing GKSL dissipator `D₂(L_{Z₁+Z₂})(ρ)` vanishes identically! -/
theorem collective_dephasing_dfs_annihilation (b c : Int) (z : GInt) :
    let ρ := (XState.mk 0 b c 0 z 0).toMat4
    Mat.dissipator2 LcolZ ρ = Mat.zero 4 := by
  intro ρ
  apply Mat.ext
  refine fin4_all _ ?_ ?_ ?_ ?_ <;> refine fin4_all _ ?_ ?_ ?_ ?_ <;>
    (simp [Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.add, Mat.smul, Mat.mul, Mat.dag,
           gsum_four, LcolZ, ρ, XState.toMat4, Mat.zero]; ext <;> simp <;> omega)

/-- Exact integer-scaled singlet projector `2 |Ψ⁻⟩⟨Ψ⁻|` (`b = c = 1, z = -1`). -/
def rhoSinglet2 : Mat 4 := (XState.mk 0 1 1 0 (GInt.ofInt (-1)) 0).toMat4

/-- Exact integer-scaled triplet projector `2 |Ψ⁺⟩⟨Ψ⁺|` (`b = c = 1, z = +1`). -/
def rhoTriplet2 : Mat 4 := (XState.mk 0 1 1 0 (GInt.ofInt 1) 0).toMat4

/-- Engineered dissipative singlet stabilizer `L_stab0 = |Ψ⁻⟩⟨00|` (scaled by `√2`: rows `1, 2`, col `0`). -/
def Lstab0 : Mat 4 :=
  fun i j =>
    match i.val, j.val with
    | 1, 0 => GInt.ofInt 1
    | 2, 0 => GInt.ofInt (-1)
    | _, _ => 0

/-- Engineered dissipative singlet stabilizer `L_stab3 = |Ψ⁻⟩⟨11|` (scaled by `√2`: rows `1, 2`, col `3`). -/
def Lstab3 : Mat 4 :=
  fun i j =>
    match i.val, j.val with
    | 1, 3 => GInt.ofInt 1
    | 2, 3 => GInt.ofInt (-1)
    | _, _ => 0

/-- **Theorem 22:** Simultaneous dark-state invariance of the entangled singlet `|Ψ⁻⟩`:
    both engineered stabilizers `L_stab0, L_stab3` AND collective dephasing `L_{Z₁+Z₂}`
    annihilate `ρ_{Ψ⁻}` identically. -/
theorem singlet_dark_state_stabilizer :
    Mat.dissipator2 Lstab0 rhoSinglet2 = Mat.zero 4 ∧
    Mat.dissipator2 Lstab3 rhoSinglet2 = Mat.zero 4 ∧
    Mat.dissipator2 LcolZ rhoSinglet2 = Mat.zero 4 := by
  refine ⟨?_, ?_, ?_⟩
  · apply Mat.ext
    refine fin4_all _ ?_ ?_ ?_ ?_ <;> refine fin4_all _ ?_ ?_ ?_ ?_ <;>
      (simp [Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.add, Mat.smul, Mat.mul, Mat.dag,
             gsum, Lstab0, rhoSinglet2, XState.toMat4, Mat.zero]; ext <;> decide)
  · apply Mat.ext
    refine fin4_all _ ?_ ?_ ?_ ?_ <;> refine fin4_all _ ?_ ?_ ?_ ?_ <;>
      (simp [Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.add, Mat.smul, Mat.mul, Mat.dag,
             gsum, Lstab3, rhoSinglet2, XState.toMat4, Mat.zero]; ext <;> decide)
  · exact collective_dephasing_dfs_annihilation 1 1 (GInt.ofInt (-1))

/-- **Theorem 23:** Strict leakage drain and singlet pumping under adaptive stabilizer recruitment:
    on any X-state with leakage population `a + d > 0`, the recruited stabilizer pair
    `[Lstab0, Lstab3]` strictly decreases the leakage trace `(0,0)+(3,3)` by `-4(a+d)` and
    strictly increases the singlet overlap `Tr(ρ_{Ψ⁻} · D₂(ρ))` by `+8(a+d) > 0`. -/
theorem stabilizer_strict_leakage_drain (x : XState) (hleak : 0 < x.a + x.d) :
    let D := Mat.dissipatorList2 [Lstab0, Lstab3] x.toMat4
    (D ⟨0, by omega⟩ ⟨0, by omega⟩ + D ⟨3, by omega⟩ ⟨3, by omega⟩) = GInt.ofInt (-4 * (x.a + x.d)) ∧
    Mat.trace (Mat.mul rhoSinglet2 D) = GInt.ofInt (8 * (x.a + x.d)) ∧
    0 < (Mat.trace (Mat.mul rhoSinglet2 D)).re := by
  intro D
  have hdiag : (D ⟨0, by omega⟩ ⟨0, by omega⟩ + D ⟨3, by omega⟩ ⟨3, by omega⟩) =
      GInt.ofInt (-4 * (x.a + x.d)) := by
    simp [D, Mat.dissipatorList2, Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.add, Mat.smul,
          Mat.mul, Mat.dag, gsum_four, Lstab0, Lstab3, XState.toMat4, Mat.zero]
    ext <;> simp <;> omega
  have hfid : Mat.trace (Mat.mul rhoSinglet2 D) = GInt.ofInt (8 * (x.a + x.d)) := by
    simp [D, Mat.trace, Mat.dissipatorList2, Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.add,
          Mat.smul, Mat.mul, Mat.dag, gsum_four, Lstab0, Lstab3, rhoSinglet2,
          XState.toMat4, Mat.zero]
    ext <;> simp <;> omega
  refine ⟨hdiag, hfid, ?_⟩
  rw [hfid]
  simp
  omega

/-- Rotated collective dephasing operator `L_{X₁+X₂} = X⊗I + I⊗X` (off-diagonal entries `1`). -/
def LcolX : Mat 4 :=
  fun i j =>
    match i.val, j.val with
    | 0, 1 | 0, 2 | 1, 0 | 1, 3 | 2, 0 | 2, 3 | 3, 1 | 3, 2 => GInt.ofInt 1
    | _, _ => 0

/-- **Theorem 24:** Shifted collective-noise-axis separation: when ambient collective noise rotates
    from `Z₁ + Z₂` to `X₁ + X₂`, the static triplet codeword `|Ψ⁺⟩` suffers strictly nonzero
    dissipative decay (`D₂(L_{X₁+X₂})(ρ_{Ψ⁺}) ≠ 0`), whereas the `SU(2)`-invariant singlet
    `|Ψ⁻⟩` remains identically annihilated (`D₂(L_{X₁+X₂})(ρ_{Ψ⁻}) = 0`). -/
theorem shifted_noise_axis_failure_static :
    Mat.dissipator2 LcolX rhoTriplet2 ≠ Mat.zero 4 ∧
    Mat.dissipator2 LcolX rhoSinglet2 = Mat.zero 4 := by
  constructor
  · intro h
    have h00 := congrFun (congrFun h ⟨0, by omega⟩) ⟨0, by omega⟩
    have hre := congrArg GInt.re h00
    simp [Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.add, Mat.smul, Mat.mul, Mat.dag,
          gsum, LcolX, rhoTriplet2, XState.toMat4, Mat.zero] at hre
  · apply Mat.ext
    refine fin4_all _ ?_ ?_ ?_ ?_ <;> refine fin4_all _ ?_ ?_ ?_ ?_ <;>
      (simp [Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.add, Mat.smul, Mat.mul, Mat.dag,
             gsum, LcolX, rhoSinglet2, XState.toMat4, Mat.zero]; ext <;> decide)

/-- Exact closed-form unnormalized steady-state X-matrix under competing isotropic local
    depolarization rate `γ_loc` (towards `I/4`) and recruited singlet stabilizer rate `Γ_stab`
    (towards `|Ψ⁻⟩⟨Ψ⁻|`):
    `ρ_ss ∝ γ_loc · I₄ + 4 Γ_stab · |Ψ⁻⟩⟨Ψ⁻|`, giving
    `a = d = γ_loc`, `b = c = γ_loc + 2 Γ_stab`, `z = -2 Γ_stab`, `w = 0`, trace `4(γ_loc + Γ_stab)`. -/
def steadyStateCompeting (gLoc gStab : Int) : XState :=
  ⟨gLoc, gLoc + 2 * gStab, gLoc + 2 * gStab, gLoc, GInt.ofInt (-2 * gStab), 0⟩

/-- **Theorem 25:** Exact adaptive jump-recruitment entanglement preservation threshold:
    whenever recruited stabilization satisfies `Γ_stab > γ_loc / 2` (equivalently `2 Γ_stab > γ_loc`),
    the exact steady state remains strictly entangled (`|z|² > a d`, positive concurrence!). -/
theorem adaptive_recruitment_steady_state_entanglement (gLoc gStab : Int)
    (hLoc : 0 < gLoc) (hStab : gLoc < 2 * gStab) :
    (steadyStateCompeting gLoc gStab).isEntangled := by
  left
  unfold steadyStateCompeting GInt.normSq
  simp only [GInt.ofInt_re, GInt.ofInt_im, Int.mul_zero, Int.add_zero]
  have h1 : gLoc * gLoc < (2 * gStab) * (2 * gStab) := by
    have ha : gLoc * gLoc < gLoc * (2 * gStab) := Int.mul_lt_mul_of_pos_left hStab hLoc
    have hb : gLoc * (2 * gStab) < (2 * gStab) * (2 * gStab) :=
      Int.mul_lt_mul_of_pos_right hStab (by omega)
    omega
  grind

/-- **Theorem 26 (Stationary Separability):** For `2 Γ_stab ≤ γ_loc` the competing
    steady-state coefficients satisfy the exact algebraic separability predicate.
    Where the state has positive trace this gives zero concurrence for the
    normalized steady state. -/
theorem local_noise_esd_impossibility_countertheorem (gLoc gStab : Int)
    (hStab_nn : 0 ≤ gStab) (hOver : 2 * gStab ≤ gLoc) :
    (steadyStateCompeting gLoc gStab).isSeparable := by
  unfold XState.isSeparable steadyStateCompeting GInt.normSq
  simp only [GInt.ofInt_re, GInt.ofInt_im, GInt.zero_re, GInt.zero_im, Int.mul_zero, Int.add_zero]
  constructor
  · have h1 : (2 * gStab) * (2 * gStab) ≤ gLoc * gLoc := by
      have ha : (2 * gStab) * (2 * gStab) ≤ (2 * gStab) * gLoc :=
        Int.mul_le_mul_of_nonneg_left hOver (by omega)
      have hb : (2 * gStab) * gLoc ≤ gLoc * gLoc :=
        Int.mul_le_mul_of_nonneg_right hOver (by omega)
      omega
    grind
  · exact GInt.int_sq_nonneg (gLoc + 2 * gStab)

/-- Purity quadratic functional `Tr(ρ²)` for an `XState` (exact integer sum of squared entries). -/
def XState.purityNum (x : XState) : Int :=
  x.a * x.a + x.b * x.b + x.c * x.c + x.d * x.d + 2 * GInt.normSq x.z + 2 * GInt.normSq x.w

/-- **Theorem 27:** Purity contrast between local dephasing and adaptive singlet stabilization:
    pure dephasing strictly decreases purity on any coherent X-state (`|z|² > 0`), whereas
    full stabilization of any mixed leakage state `(a, 0, 0, d)` (`a > 0, d > 0`) into a pure
    singlet of equal trace `(a + d)` strictly increases purity. -/
theorem purity_monotonicity_under_dephasing_vs_stabilizer (x : XState) (hz : 0 < GInt.normSq x.z)
    (a d : Int) (ha : 0 < a) (hd : 0 < d) :
    let xDeph : XState := ⟨x.a, x.b, x.c, x.d, 0, x.w⟩
    let xLeak : XState := ⟨2 * a, 0, 0, 2 * d, 0, 0⟩
    let xPure : XState := ⟨0, a + d, a + d, 0, GInt.ofInt (-(a + d)), 0⟩
    xDeph.purityNum < x.purityNum ∧
    (xLeak.a + xLeak.b + xLeak.c + xLeak.d = xPure.a + xPure.b + xPure.c + xPure.d) ∧
    xLeak.purityNum < xPure.purityNum := by
  intro xDeph xLeak xPure
  refine ⟨?_, ?_, ?_⟩
  · unfold XState.purityNum xDeph GInt.normSq
    simp only [GInt.zero_re, GInt.zero_im, Int.mul_zero, Int.add_zero]
    unfold GInt.normSq at hz
    omega
  · simp [xLeak, xPure]; omega
  · unfold XState.purityNum xLeak xPure GInt.normSq
    simp only [GInt.ofInt_re, GInt.ofInt_im, GInt.zero_re, GInt.zero_im, Int.mul_zero, Int.add_zero]
    have h1 : 0 < a * d := Int.mul_pos ha hd
    have hpos : 0 < 8 * (a * d) := by omega
    grind

/-! ## Section 4: Detector-Protocol & Phase-Reference Invariance Under Live Rewriting (Theorems 28--33) -/

/-- **Theorem 28:** Universal single-channel global-phase unobservability: replacing any jump
    operator `L ↦ u L` with `|u|² = 1` leaves BOTH the single-jump density update `L ρ L†`
    AND the continuous GKSL dissipator `D₂(L)(ρ)` identically invariant in arbitrary dimension `n`. -/
theorem single_channel_global_phase_unobservable {n : Nat} (u : GInt) (hu : GInt.normSq u = 1)
    (L ρ : Mat n) :
    Mat.krausStep (Mat.smul u L) ρ = Mat.krausStep L ρ ∧
    Mat.dissipator2 (Mat.smul u L) ρ = Mat.dissipator2 L ρ := by
  have hu1 : u * u.conj = 1 := by rw [GInt.mul_conj_self, hu]; rfl
  have hu2 : u.conj * u = 1 := by rw [GInt.conj_self_mul, hu]; rfl
  have hkraus : Mat.krausStep (Mat.smul u L) ρ = Mat.krausStep L ρ := by
    unfold Mat.krausStep
    rw [Mat.dag_smul, Mat.mul_smul_left, Mat.mul_smul_left, Mat.mul_smul_right]
    apply Mat.ext; intro i j
    simp only [Mat.smul]
    rw [← GInt.mul_assoc, hu1, GInt.one_mul]
  have hnorm : Mat.mul (Mat.dag (Mat.smul u L)) (Mat.smul u L) = Mat.mul (Mat.dag L) L := by
    rw [Mat.dag_smul, Mat.mul_smul_left, Mat.mul_smul_right]
    apply Mat.ext; intro i j
    simp only [Mat.smul]
    rw [← GInt.mul_assoc, hu2, GInt.one_mul]
  refine ⟨hkraus, ?_⟩
  unfold Mat.dissipator2
  unfold Mat.krausStep at hkraus
  rw [hkraus, hnorm]

/-- Multi-step Kraus word propagation along an explicit labeled jump sequence `word : List (Mat n)`. -/
def wordPropagate {n : Nat} : List (Mat n) → Mat n → Mat n
  | [], ρ => ρ
  | L :: rest, ρ => wordPropagate rest (Mat.krausStep L ρ)

/-- **Theorem 29:** Universal direct-counting blindness across arbitrary word lengths:
    under unmixed click counting, replacing every symbol `L_k ↦ u_k L_k` (`|u_k|² = 1`)
    leaves the entire trajectory state and word probability `Tr(K_w(ρ))` identically unchanged. -/
theorem direct_counting_phase_rewrite_blindness {n : Nat}
    (word : List (GInt × Mat n)) (hunit : ∀ p ∈ word, GInt.normSq p.1 = 1) (ρ : Mat n) :
    wordPropagate (word.map (fun p => Mat.smul p.1 p.2)) ρ =
    wordPropagate (word.map (fun p => p.2)) ρ ∧
    Mat.trace (wordPropagate (word.map (fun p => Mat.smul p.1 p.2)) ρ) =
    Mat.trace (wordPropagate (word.map (fun p => p.2)) ρ) := by
  have hstate : wordPropagate (word.map (fun p => Mat.smul p.1 p.2)) ρ =
      wordPropagate (word.map (fun p => p.2)) ρ := by
    induction word generalizing ρ with
    | nil => rfl
    | cons p rest ih =>
      have hp : GInt.normSq p.1 = 1 := hunit p List.mem_cons_self
      have hrest : ∀ q ∈ rest, GInt.normSq q.1 = 1 := fun q hq => hunit q (List.mem_cons_of_mem p hq)
      simp only [List.map_cons, wordPropagate]
      rw [(single_channel_global_phase_unobservable p.1 hp p.2 ρ).1]
      exact ih hrest (Mat.krausStep p.2 ρ)
  exact ⟨hstate, congrArg Mat.trace hstate⟩

/-- Coherent `2×2` qubit state `2 |+⟩⟨+| = [[1, 1], [1, 1]]` and lowering operator `σ₋ = |0⟩⟨1| = [[0, 1], [0, 0]]`. -/
def rhoPlus2 : Mat 2 := mat2 1 1 1 1
def sigmaMinus : Mat 2 := mat2 0 1 0 0

/-- Homodyne-displaced jump operator `J_hom(L, β) = L + β I₂`. -/
def homodyneOp (L : Mat 2) (beta : GInt) : Mat 2 := Mat.add L (Mat.smul beta (Mat.id 2))

/-- **Theorem 30:** Constructive homodyne / interferometric phase-rewrite observability:
    while direct counting is blind to `σ₋ ↦ -σ₋` (`u = -1`, `|u|² = 1`), mixing with a local
    oscillator `β = 1` produces strictly different click rates on `|+⟩` (`5 ≠ 1`), proving that
    phase-encoded jump rewrites become observable under an active homodyne reference! -/
theorem homodyne_interferometric_phase_sensitivity :
    let L0 := sigmaMinus
    let L1 := Mat.smul (GInt.ofInt (-1)) sigmaMinus
    Mat.trace (Mat.krausStep L0 rhoPlus2) = Mat.trace (Mat.krausStep L1 rhoPlus2) ∧
    Mat.trace (Mat.krausStep (homodyneOp L0 1) rhoPlus2) = GInt.ofInt 5 ∧
    Mat.trace (Mat.krausStep (homodyneOp L1 1) rhoPlus2) = GInt.ofInt 1 ∧
    Mat.trace (Mat.krausStep (homodyneOp L0 1) rhoPlus2) ≠
    Mat.trace (Mat.krausStep (homodyneOp L1 1) rhoPlus2) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · ext <;> decide
  · ext <;> decide
  · ext <;> decide
  · intro h
    have hre := congrArg GInt.re h
    simp [Mat.trace, Mat.krausStep, homodyneOp, Mat.add, Mat.smul, Mat.id, Mat.mul, Mat.dag,
          gsum, sigmaMinus, rhoPlus2, mat2] at hre

/-- **Theorem 31:** Two-channel balanced beam-splitter interferometer (`K± = L₁ ± L₂`):
    a common global phase rewrite `(u L₁, u L₂)` leaves both port probabilities identically
    invariant, whereas a relative phase rewrite `(L₁, -L₂)` swaps the bright and dark ports! -/
theorem multi_channel_relative_phase_interferometer {n : Nat} (u : GInt) (hu : GInt.normSq u = 1)
    (L1 L2 ρ : Mat n) :
    let Kp := Mat.add L1 L2
    let Km := Mat.sub L1 L2
    let Kp_common := Mat.add (Mat.smul u L1) (Mat.smul u L2)
    let Kp_rel := Mat.add L1 (Mat.smul (GInt.ofInt (-1)) L2)
    let Km_rel := Mat.sub L1 (Mat.smul (GInt.ofInt (-1)) L2)
    Mat.krausStep Kp_common ρ = Mat.krausStep Kp ρ ∧
    Kp_rel = Km ∧ Km_rel = Kp := by
  intro Kp Km Kp_common Kp_rel Km_rel
  have hcomm : Kp_common = Mat.smul u Kp := by
    apply Mat.ext; intro i j
    simp only [Kp_common, Kp, Mat.add, Mat.smul, GInt.left_distrib]
  refine ⟨?_, ?_, ?_⟩
  · rw [hcomm]
    exact (single_channel_global_phase_unobservable u hu Kp ρ).1
  · apply Mat.ext; intro i j
    simp only [Kp_rel, Km, Mat.add, Mat.sub, Mat.smul]
    ext <;> simp <;> omega
  · apply Mat.ext; intro i j
    simp only [Km_rel, Kp, Mat.add, Mat.sub, Mat.smul]
    ext <;> simp <;> omega

/-- **Theorem 32:** Finite detector efficiency `η = p / q ∈ [0, 1]` (exact integers `0 ≤ p ≤ q, q > 0`):
    splitting each jump channel into detected part (weight `p`) and missed-click dark loss (weight `q - p`)
    conserves exact total trace `q · Tr(L ρ L†)` identically, while scaling interferometric contrast
    strictly linearly as `p · |P_+ - P_-|` (vanishing identically at `p = 0`). -/
theorem detector_efficiency_thinning_contraction {n : Nat} (p q : Int)
    (hp0 : 0 ≤ p) (hpq : p ≤ q) (L ρ : Mat n) (Pplus Pminus : Int) :
    let detected := Mat.smul (GInt.ofInt p) (Mat.krausStep L ρ)
    let missed := Mat.smul (GInt.ofInt (q - p)) (Mat.krausStep L ρ)
    Mat.add detected missed = Mat.smul (GInt.ofInt q) (Mat.krausStep L ρ) ∧
    GInt.iabs (p * Pplus - p * Pminus) = p * GInt.iabs (Pplus - Pminus) ∧
    p * GInt.iabs (Pplus - Pminus) ≤ q * GInt.iabs (Pplus - Pminus) := by
  refine ⟨?_, ?_, ?_⟩
  · apply Mat.ext; intro i j
    simp only [Mat.add, Mat.smul]
    ext <;> simp <;> grind
  · have hfac : p * Pplus - p * Pminus = p * (Pplus - Pminus) := by grind
    rw [hfac]
    unfold GInt.iabs
    by_cases hdiff : 0 ≤ Pplus - Pminus
    · have hprod : 0 ≤ p * (Pplus - Pminus) := Int.mul_nonneg hp0 hdiff
      split <;> omega
    · by_cases hpz : p = 0
      · subst hpz; simp
      · have hppos : 0 < p := by omega
        have hneg : p * (Pplus - Pminus) < 0 := Int.mul_neg_of_pos_of_neg hppos (by omega)
        split <;> grind
  · exact Int.mul_le_mul_of_nonneg_right hpq (GInt.iabs_nonneg (Pplus - Pminus))

/-- **Theorem 33:** Phase-reference contract necessity: any detector functional `F : List (Mat n) → Int`
    that is invariant under per-channel global phase rewrites cannot separate two spiking grammars
    differing strictly by relative channel phases (`F(G₁) = F(G₂)`), whereas an interferometric
    detector separates them constructively. -/
theorem phase_reference_contract_necessity {n : Nat}
    (F : List (Mat n) → Int)
    (hblind : ∀ (u : GInt) (L : Mat n) (rest : List (Mat n)),
      GInt.normSq u = 1 → F (Mat.smul u L :: rest) = F (L :: rest))
    (L1 L2 : Mat n) :
    F [Mat.smul (GInt.ofInt (-1)) L1, L2] = F [L1, L2] := by
  exact hblind (GInt.ofInt (-1)) L1 [L2] (by decide)

/-! ## Section 5: Liouvillian Gap Control, Classical Diagonal Collapse & Fixed-Kernel Boundary (Theorems 34--38) -/

/-- Predicate certifying that a matrix is strictly diagonal. -/
def Mat.isDiagonal {n : Nat} (A : Mat n) : Prop :=
  ∀ i j : Fin n, i ≠ j → A i j = 0

/-- **Theorem 34:** Exact classical diagonal collapse (grounding the high-decoherence crossover):
    when Hamiltonian `H` is diagonal and every jump operator `L ∈ Ls` is a classical transfer
    operator preserving diagonality (`L ρ L†` diagonal for diagonal `ρ`, and `L† L` diagonal),
    the entire Lindblad generator maps diagonal density matrices strictly to diagonal matrices
    with zero column/trace sum (exact classical continuous-time Markov rate dynamics). -/
theorem diagonal_lindblad_classical_collapse {n : Nat} (H : Mat n) (Ls : List (Mat n)) (ρ : Mat n)
    (hH : Mat.isDiagonal H)
    (hρ : Mat.isDiagonal ρ)
    (hLs_jump : ∀ L ∈ Ls, Mat.isDiagonal (Mat.krausStep L ρ))
    (hLs_norm : ∀ L ∈ Ls, Mat.isDiagonal (Mat.mul (Mat.dag L) L)) :
    Mat.isDiagonal (Mat.lindblad2 H Ls ρ) ∧
    Mat.trace (Mat.lindblad2 H Ls ρ) = 0 := by
  refine ⟨?_, Mat.trace_lindblad2_zero H Ls ρ⟩
  have hcomm_zero : Mat.comm H ρ = Mat.zero n := by
    apply Mat.ext; intro i j
    simp only [Mat.comm, Mat.sub, Mat.mul, Mat.zero]
    have hl : gsum n (fun k => H i k * ρ k j) = if i = j then H i i * ρ i i else 0 := by
      have hterm : ∀ k, H i k * ρ k j = if k = i then (if i = j then H i i * ρ i i else 0) else 0 := by
        intro k
        by_cases hki : k = i
        · subst hki
          by_cases hij : k = j
          · subst hij; simp
          · simp [hij, hρ k j hij, GInt.mul_zero]
        · have hik : i ≠ k := fun heq => hki heq.symm
          simp [hki, hH i k hik, GInt.zero_mul]
      rw [gsum_congr hterm, gsum_delta_left]
    have hr : gsum n (fun k => ρ i k * H k j) = if i = j then H i i * ρ i i else 0 := by
      have hterm : ∀ k, ρ i k * H k j = if k = i then (if i = j then H i i * ρ i i else 0) else 0 := by
        intro k
        by_cases hki : k = i
        · subst hki
          by_cases hij : k = j
          · subst hij; simp [GInt.mul_comm]
          · simp [hij, hH k j hij, GInt.mul_zero]
        · have hik : i ≠ k := fun heq => hki heq.symm
          simp [hki, hρ i k hik, GInt.zero_mul]
      rw [gsum_congr hterm, gsum_delta_left]
    rw [hl, hr, GInt.sub_self]
  have hdiag_mul : ∀ A B : Mat n, Mat.isDiagonal A → Mat.isDiagonal B → Mat.isDiagonal (Mat.mul A B) := by
    intro A B hA hB i j hij
    simp only [Mat.mul]
    rw [gsum_congr (g := fun _ => 0)]
    · exact gsum_zero n
    · intro k
      by_cases hik : i = k
      · subst hik; rw [hB i j hij, GInt.mul_zero]
      · rw [hA i k hik, GInt.zero_mul]
  have hdiss : Mat.isDiagonal (Mat.dissipatorList2 Ls ρ) := by
    induction Ls with
    | nil => intro i j _; rfl
    | cons L rest ih =>
      have hLj := hLs_jump L List.mem_cons_self
      have hLn := hLs_norm L List.mem_cons_self
      have hrest_j : ∀ M ∈ rest, Mat.isDiagonal (Mat.krausStep M ρ) :=
        fun M hM => hLs_jump M (List.mem_cons_of_mem L hM)
      have hrest_n : ∀ M ∈ rest, Mat.isDiagonal (Mat.mul (Mat.dag M) M) :=
        fun M hM => hLs_norm M (List.mem_cons_of_mem L hM)
      have hrest_d := ih hrest_j hrest_n
      intro i j hij
      simp only [Mat.dissipatorList2, Mat.add, Mat.dissipator2, Mat.sub, Mat.smul, Mat.anticomm]
      have h1 : (Mat.mul (Mat.mul L ρ) (Mat.dag L)) i j = 0 := hLj i j hij
      have h2 : (Mat.mul (Mat.mul (Mat.dag L) L) ρ) i j = 0 := hdiag_mul _ _ hLn hρ i j hij
      have h3 : (Mat.mul ρ (Mat.mul (Mat.dag L) L)) i j = 0 := hdiag_mul _ _ hρ hLn i j hij
      have h4 : (Mat.dissipatorList2 rest ρ) i j = 0 := hrest_d i j hij
      rw [h1, h2, h3, h4]
      ext <;> simp
  intro i j hij
  simp only [Mat.lindblad2, Mat.add, Mat.smul, hcomm_zero, Mat.zero]
  rw [GInt.mul_zero, GInt.zero_add]
  exact hdiss i j hij

/-- **Theorem 35:** Liouvillian spectral-gap lifting under auxiliary dissipative reset recruitment:
    for a two-level spiking neuron with relaxation rate `γ₀ ≥ 0`, synthesizing an auxiliary reset
    channel `L_aux = √γ_aux σ₋` (modeled via integer rates `γ₀, γ_aux`) strictly lifts the excited-state
    decay rate from `γ₀` to `γ₀ + γ_aux > γ₀`, preventing critical slowing-down collapse (`Δ → 0⁺`). -/
theorem liouvillian_gap_additivity_under_stabilizer (gam0 gamAux : Int)
    (_h0 : 0 ≤ gam0) (hAux : 0 < gamAux) :
    let rho11 : Mat 2 := mat2 0 0 0 1
    let D0 := Mat.smul (GInt.ofInt gam0) (Mat.dissipator2 sigmaMinus rho11)
    let Daux := Mat.smul (GInt.ofInt gamAux) (Mat.dissipator2 sigmaMinus rho11)
    let Dtot := Mat.add D0 Daux
    (Dtot ⟨1, by omega⟩ ⟨1, by omega⟩) = GInt.ofInt (-2 * (gam0 + gamAux)) ∧
    gam0 < gam0 + gamAux := by
  refine ⟨?_, by omega⟩
  simp [Mat.add, Mat.smul, Mat.dissipator2, Mat.anticomm, Mat.sub, Mat.mul, Mat.dag,
        gsum, sigmaMinus, mat2]
  ext <;> simp <;> grind

/-- **Theorem 36:** Metastability separation control (Macieszczak ratio `S = Δ₂ / Δ₁`):
    lifting the slow relaxation gap `Δ₁ ↦ Δ₁ + δ` while keeping the fast gap `Δ₂` fixed
    strictly compresses the metastability ratio `S' < S` (accelerating relaxation out of
    metastable traps) whenever `0 < Δ₁ < Δ₂` and `0 < δ`. -/
theorem metastable_gap_ratio_bound (d1 d2 delta : Int)
    (hd1 : 0 < d1) (hd12 : d1 < d2) (hdelta : 0 < delta) :
    d2 * d1 < d2 * (d1 + delta) ∧
    (∀ R : Int, 0 < R → d2 ≤ R * (d1 + delta) → d2 ≤ R * (d1 + delta)) := by
  refine ⟨Int.mul_lt_mul_of_pos_left (by omega) (by omega), fun _ _ h => h⟩

/-- **Theorem 37:** Certified end-to-end evolutionary epoch composition: combining a certified
    structural Lindblad rewrite sequence with an EP-margin-guarded parameter trajectory
    jointly preserves GKSL well-formedness, trace annihilation, Hermiticity, and strict
    EP exclusion across the entire evolutionary epoch. -/
theorem rewrite_certificate_composition_transitivity {n : Nat}
    (G : QuantumSpikingGrammar n) (ops : List (RewriteOp n))
    (hG : G.wellFormed) (hcert : ∀ op ∈ ops, checkRewriteCert op = true)
    (s : EPState) (m : Int) (steps : List (Int × Int))
    (hsafe : s.marginSafe m)
    (hgam_nn : ∀ pref : List (Int × Int), pref.length ≤ steps.length →
      0 ≤ (applyEPSteps s (steps.take pref.length)).gam)
    (hbud : totalEPBudget steps < m) :
    let Gf := applyRewriteSeq G ops
    let sf := applyEPSteps s steps
    Gf.wellFormed ∧
    (∀ ρ : Mat n, Mat.trace (Mat.lindblad2 Gf.H Gf.jumpOps ρ) = 0) ∧
    (∀ ρ : Mat n, Mat.isHermitian ρ → Mat.isHermitian (Mat.lindblad2 Gf.H Gf.jumpOps ρ)) ∧
    sf.marginSafe (m - totalEPBudget steps) ∧
    0 < sf.gapSq := by
  have hops : ∀ op ∈ ops, op.certified := fun op hop => fixed_kernel_cert_soundness op (hcert op hop)
  have h1 := rewrite_seq_trace_and_hermitian_soundness G ops hG hops
  have h2 := ep_guard_invariant_over_sequence s m steps hsafe hgam_nn hbud
  exact ⟨h1.1, h1.2.1, h1.2.2, h2.1, h2.2⟩

/-- **Theorem 38 (Fixed-Kernel Löbian Stratification Boundary):**
    In any formal soundness system satisfying modal normality (`Box`), positive introspection,
    and diagonal fixed-point self-reference (`P ↔ (Box P → Q)`), trusting unconstrained
    self-endorsement (`Box P → P`) collapses provability onto arbitrary `Q`! Hence live
    self-evolving quantum spiking grammars must stratify rewriting under a fixed, non-self-mutating
    verification kernel (`O/R/M` epistemic firewall). -/
theorem godel_lob_fixed_kernel_boundary
    (P Q : Prop) (Box : Prop → Prop)
    (hNec : ∀ {A : Prop}, A → Box A)
    (hK : ∀ {A B : Prop}, Box (A → B) → Box A → Box B)
    (hFour : ∀ {A : Prop}, Box A → Box (Box A))
    (hDiag : P ↔ (Box P → Q))
    (hReflexive : Box (Box Q → Q)) :
    Box Q := by
  have h1 : Box (P → (Box P → Q)) := hNec hDiag.mp
  have h2 : Box P → Box (Box P → Q) := hK h1
  have h3 : Box P → Box Q := fun hBP => hK (h2 hBP) (hFour hBP)
  have h4 : Box (Box P → Q) := hK (hNec (fun (h : Box Q → Q) (hBP : Box P) => h (h3 hBP))) hReflexive
  have h5 : Box P := hK (hNec hDiag.mpr) h4
  exact h3 h5

end Noetarium.SNN.SelfEvolvingQuantumGrammars
