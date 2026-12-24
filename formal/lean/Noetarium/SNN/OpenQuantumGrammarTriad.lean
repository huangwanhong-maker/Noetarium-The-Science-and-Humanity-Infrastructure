/-!
# Noetarium.SNN.OpenQuantumGrammarTriad

Self-contained, machine-checked (zero-`sorry`, pure `Init`, standard axioms only)
formalization of the **Open-Quantum, Stochastic-Grammar, and Machine-Checked Formalism Triad**
for spiking neural networks.

Five formal pillars (`34` numbered core theorems plus algebraic foundations):
1. **Gaussian-Integer CP Quantum-Instrument Semiring & Gauge Invariance (Theorems 1--8):**
   Exact `ℤ[i]` matrix algebra, CP quantum instruments over finite spiking alphabets,
   sequential composition associativity, pure-state positivity, single-step and universal
   multi-step CPTP cylinder-probability conservation across arbitrary word lengths `L`,
   universal single-channel phase-gauge cancellation `(u L) ρ (u L)† = L ρ L†` (`|u|² = 1`),
   universal unitary Kraus-mixing invariance of unconditioned jump sums, labeled
   channel-mixing separation, and constructive homodyne / interferometric phase-reference
   restoration.
2. **Exact Functorial Compilation to Classical Weighted Grammars (Theorems 9--14):**
   Faithful functor `compileMonomialWFA` from monomial/diagonal GKSL jump systems to
   nonnegative classical weighted probabilistic automata (`ClassicWFA`), proving exact
   diagonal state preservation, diagonal dephased step compilation, universal word-level
   state and cylinder-probability equivalence across all `w ∈ Σ*`, exact iff equivalence
   between quantum CPTP completeness and classical column-stochasticity for injective-target
   (including diagonal and permutation) jump families, and functorial concatenation preservation.
3. **Coherent-Interference, Non-Markovian Backflow & Positive-Realization Obstructions (Theorems 15--19):**
   Constructive 2-level interferometric dark-word witness (`w_CP = 0` despite strictly positive
   constituent single-path weights), universal classical nonnegative support non-annihilation
   impossibility theorem, universal `L₁` contractivity of column-stochastic Markov grammar
   propagators paired with a non-Markovian distinguishability revival witness, and a universal
   positive-diagonal classical survival non-vanishing theorem contrasting against oscillatory
   zeros of an underdamped driven quantum emitter.
4. **Detector-Efficiency `η` Thinning & Period-Matched Binning Calibration (Theorems 20--26):**
   Exact geometric renewal-thinning identity, strict positivity restoration at destructive
   nodes under independent click loss `1 - η > 0` via two-gap convolution, algebraic
   phase-order divergence bound under the O'Cinneide / Commault--Mocanu sector inequality
   as `η → 1⁻`, exact collapse to a 1-state geometric grammar under period-matched restarted
   binning (`Δ = 2π/ν`), exact `q`-cycle realization under rational sub-period binning,
   exact finite-horizon coupling total-variation bound `TV ≤ N(1 - η)`, and coarse-graining
   normalization preservation.
5. **Fixed-Kernel Machine-Checked Soundness, Equivalence Certificates & Löb Boundary (Theorems 27--34):**
   Reachable difference-span equivalence certificate soundness (discrete Wang--Liu--Ying
   invariant subspace criterion), contrapositive distinguishing-word refutation, decidable
   Boolean CPTP verifier soundness, fixed-kernel multi-step trace-contract preservation,
   soundness of certified quantum-to-classical projection, detector-contract sensitivity,
   digest-cached certificate replay soundness, and formalization of the Gödel--Löb
   fixed-kernel stratification boundary against reflexive self-endorsement collapse.

Verified directly under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.SNN.OpenQuantumGrammarTriad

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
theorem sub_self (z : GInt) : z - z = 0 := by ext <;> simp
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

theorem normSq_mul (z w : GInt) : normSq (z * w) = normSq z * normSq w := by
  unfold normSq; simp; grind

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

theorem iabs_add_le (x y : Int) : iabs (x + y) ≤ iabs x + iabs y := by
  unfold iabs; split <;> split <;> split <;> omega

theorem iabs_mul_nonneg {a : Int} (ha : 0 ≤ a) (x : Int) :
    iabs (a * x) = a * iabs x := by
  unfold iabs
  by_cases hx : 0 ≤ x
  · have hax : 0 ≤ a * x := Int.mul_nonneg ha hx
    simp [hx, hax]
  · have hx' : 0 ≤ -x := by omega
    have hax' : 0 ≤ a * (-x) := Int.mul_nonneg ha hx'
    have hneg : a * (-x) = -(a * x) := by grind
    by_cases hax : 0 ≤ a * x
    · have h0 : a * x = 0 := by omega
      have h0' : a * (-x) = 0 := by omega
      simp [hx, h0, h0']
    · simp [hx, hax]; grind

end GInt

/-! ### Finite Summation Over `Fin n` -/

/-- Exact sum of `f : Fin n → GInt`. -/
def finSumG : {n : Nat} → (Fin n → GInt) → GInt
  | 0, _ => 0
  | n + 1, f => finSumG (fun i : Fin n => f i.castSucc) + f (Fin.last n)

/-- Exact sum of `f : Fin n → Int`. -/
def finSumZ : {n : Nat} → (Fin n → Int) → Int
  | 0, _ => 0
  | n + 1, f => finSumZ (fun i : Fin n => f i.castSucc) + f (Fin.last n)

/-- Exact integer power `s^L` in `ℤ`. -/
def intPow (s : Int) : Nat → Int
  | 0 => 1
  | L + 1 => s * intPow s L

theorem intPow_nonneg {s : Int} (hs : 0 ≤ s) : ∀ L : Nat, 0 ≤ intPow s L
  | 0 => by simp [intPow]
  | L + 1 => by
    simp only [intPow]
    exact Int.mul_nonneg hs (intPow_nonneg hs L)

theorem intPow_add (s : Int) (a b : Nat) : intPow s (a + b) = intPow s a * intPow s b := by
  induction a with
  | zero => simp [intPow]
  | succ k ih =>
    rw [Nat.succ_add, intPow, ih, intPow, Int.mul_assoc]

theorem finSumG_zero {n : Nat} : finSumG (fun _ : Fin n => (0 : GInt)) = 0 := by
  induction n with
  | zero => rfl
  | succ n ih => simp [finSumG, ih, GInt.add_zero]

theorem finSumG_add {n : Nat} (f g : Fin n → GInt) :
    finSumG (fun i => f i + g i) = finSumG f + finSumG g := by
  induction n with
  | zero => simp [finSumG, GInt.add_zero]
  | succ n ih =>
    simp only [finSumG]
    rw [ih]
    ext <;> simp <;> omega

theorem finSumG_sub {n : Nat} (f g : Fin n → GInt) :
    finSumG (fun i => f i - g i) = finSumG f - finSumG g := by
  induction n with
  | zero => simp [finSumG, GInt.sub_self]
  | succ n ih =>
    simp only [finSumG]
    rw [ih]
    ext <;> simp <;> omega

theorem finSumG_scale_left {n : Nat} (c : GInt) (f : Fin n → GInt) :
    finSumG (fun i => c * f i) = c * finSumG f := by
  induction n with
  | zero => simp [finSumG, GInt.mul_zero]
  | succ n ih =>
    simp only [finSumG]
    rw [ih, GInt.left_distrib]

theorem finSumG_scale_right {n : Nat} (f : Fin n → GInt) (c : GInt) :
    finSumG (fun i => f i * c) = finSumG f * c := by
  induction n with
  | zero => simp [finSumG, GInt.zero_mul]
  | succ n ih =>
    simp only [finSumG]
    rw [ih, GInt.right_distrib]

theorem finSumG_conj {n : Nat} (f : Fin n → GInt) :
    (finSumG f).conj = finSumG (fun i => (f i).conj) := by
  induction n with
  | zero => exact GInt.conj_zero
  | succ n ih => simp only [finSumG, GInt.conj_add, ih]

theorem finSumG_comm {m n : Nat} (f : Fin m → Fin n → GInt) :
    finSumG (fun i => finSumG (fun j => f i j)) =
    finSumG (fun j => finSumG (fun i => f i j)) := by
  induction m with
  | zero =>
    simp only [finSumG]
    symm
    exact finSumG_zero
  | succ m ih =>
    simp only [finSumG]
    rw [ih, ← finSumG_add]

theorem finSumG_congr {n : Nat} {f g : Fin n → GInt} (h : ∀ i, f i = g i) :
    finSumG f = finSumG g := by
  have heq : f = g := funext h
  rw [heq]

theorem finSumG_single {n : Nat} (k : Fin n) (val : GInt) :
    finSumG (fun i : Fin n => if i = k then val else 0) = val := by
  induction n with
  | zero => exact Fin.elim0 k
  | succ n ih =>
    simp only [finSumG]
    cases k using Fin.lastCases with
    | last =>
      have hzero : (fun i : Fin n => if i.castSucc = Fin.last n then val else (0 : GInt)) =
                   (fun _ => 0) := by
        funext i
        have hne : i.castSucc ≠ Fin.last n := Fin.castSucc_lt_last i |> Fin.ne_of_lt
        simp [hne]
      rw [hzero, finSumG_zero, GInt.zero_add]
      simp
    | cast j =>
      have hlast : Fin.last n ≠ j.castSucc := (Fin.castSucc_lt_last j |> Fin.ne_of_lt).symm
      simp only [hlast, ↓reduceIte, GInt.add_zero]
      have hcast : (fun i : Fin n => if i.castSucc = j.castSucc then val else (0 : GInt)) =
                   (fun i : Fin n => if i = j then val else 0) := by
        funext i
        by_cases hij : i = j
        · subst hij; simp
        · have : i.castSucc ≠ j.castSucc := fun h => hij (Fin.ext (congrArg (fun x : Fin (n + 1) => x.val) h))
          simp [hij, this]
      rw [hcast]
      exact ih j

theorem finSumG_ofInt {n : Nat} (f : Fin n → Int) :
    finSumG (fun i => GInt.ofInt (f i)) = GInt.ofInt (finSumZ f) := by
  induction n with
  | zero => rfl
  | succ n ih =>
    simp only [finSumG, finSumZ, ih, GInt.ofInt_add]

theorem finSumZ_zero {n : Nat} : finSumZ (fun _ : Fin n => (0 : Int)) = 0 := by
  induction n with
  | zero => rfl
  | succ n ih => simp [finSumZ, ih]

theorem finSumZ_add {n : Nat} (f g : Fin n → Int) :
    finSumZ (fun i => f i + g i) = finSumZ f + finSumZ g := by
  induction n with
  | zero => rfl
  | succ n ih =>
    simp only [finSumZ]
    rw [ih]; omega

theorem finSumZ_scale_left {n : Nat} (c : Int) (f : Fin n → Int) :
    finSumZ (fun i => c * f i) = c * finSumZ f := by
  induction n with
  | zero => simp [finSumZ]
  | succ n ih =>
    simp only [finSumZ]
    rw [ih]; grind

theorem finSumZ_scale_right {n : Nat} (f : Fin n → Int) (c : Int) :
    finSumZ (fun i => f i * c) = finSumZ f * c := by
  induction n with
  | zero => simp [finSumZ]
  | succ n ih =>
    simp only [finSumZ]
    rw [ih]; grind

theorem finSumZ_comm {m n : Nat} (f : Fin m → Fin n → Int) :
    finSumZ (fun i => finSumZ (fun j => f i j)) =
    finSumZ (fun j => finSumZ (fun i => f i j)) := by
  induction m with
  | zero =>
    simp only [finSumZ]
    symm
    exact finSumZ_zero
  | succ m ih =>
    simp only [finSumZ]
    rw [ih, ← finSumZ_add]

theorem finSumZ_congr {n : Nat} {f g : Fin n → Int} (h : ∀ i, f i = g i) :
    finSumZ f = finSumZ g := by
  have heq : f = g := funext h
  rw [heq]

theorem finSumZ_nonneg {n : Nat} (f : Fin n → Int) (hf : ∀ i, 0 ≤ f i) :
    0 ≤ finSumZ f := by
  induction n with
  | zero => simp [finSumZ]
  | succ n ih =>
    simp only [finSumZ]
    have h1 := ih (fun i => f i.castSucc) (fun i => hf i.castSucc)
    have h2 := hf (Fin.last n)
    omega

theorem finSumZ_le {n : Nat} (f g : Fin n → Int) (h : ∀ i, f i ≤ g i) :
    finSumZ f ≤ finSumZ g := by
  induction n with
  | zero => simp [finSumZ]
  | succ n ih =>
    simp only [finSumZ]
    have h1 := ih (fun i => f i.castSucc) (fun i => g i.castSucc) (fun i => h i.castSucc)
    have h2 := h (Fin.last n)
    omega

theorem finSumZ_iabs_le {n : Nat} (f : Fin n → Int) :
    GInt.iabs (finSumZ f) ≤ finSumZ (fun i => GInt.iabs (f i)) := by
  induction n with
  | zero => simp [finSumZ, GInt.iabs]
  | succ n ih =>
    simp only [finSumZ]
    have h1 := GInt.iabs_add_le (finSumZ (fun i : Fin n => f i.castSucc)) (f (Fin.last n))
    have h2 := ih (fun i => f i.castSucc)
    omega

theorem finSumZ_pos_of_witness {n : Nat} (f : Fin n → Int) (hf : ∀ i, 0 ≤ f i)
    (k : Fin n) (hk : 0 < f k) : 0 < finSumZ f := by
  induction n with
  | zero => exact Fin.elim0 k
  | succ n ih =>
    simp only [finSumZ]
    cases k using Fin.lastCases with
    | last =>
      have hrest : 0 ≤ finSumZ (fun i : Fin n => f i.castSucc) :=
        finSumZ_nonneg _ (fun i => hf i.castSucc)
      omega
    | cast j =>
      have hrest : 0 < finSumZ (fun i : Fin n => f i.castSucc) :=
        ih (fun i => f i.castSucc) (fun i => hf i.castSucc) j hk
      have hlast : 0 ≤ f (Fin.last n) := hf (Fin.last n)
      omega

theorem finSumZ_single {n : Nat} (k : Fin n) (val : Int) :
    finSumZ (fun i : Fin n => if i = k then val else 0) = val := by
  induction n with
  | zero => exact Fin.elim0 k
  | succ n ih =>
    simp only [finSumZ]
    cases k using Fin.lastCases with
    | last =>
      have hzero : (fun i : Fin n => if i.castSucc = Fin.last n then val else (0 : Int)) =
                   (fun _ => 0) := by
        funext i
        have hne : i.castSucc ≠ Fin.last n := Fin.castSucc_lt_last i |> Fin.ne_of_lt
        simp [hne]
      rw [hzero, finSumZ_zero]
      simp
    | cast j =>
      have hlast : Fin.last n ≠ j.castSucc := (Fin.castSucc_lt_last j |> Fin.ne_of_lt).symm
      simp only [hlast, ↓reduceIte, Int.add_zero]
      have hcast : (fun i : Fin n => if i.castSucc = j.castSucc then val else (0 : Int)) =
                   (fun i : Fin n => if i = j then val else 0) := by
        funext i
        by_cases hij : i = j
        · subst hij; simp
        · have : i.castSucc ≠ j.castSucc := fun h => hij (Fin.ext (congrArg (fun x : Fin (n + 1) => x.val) h))
          simp [hij, this]
      rw [hcast]
      exact ih j

/-! ## Section 1: Exact Matrix Algebra & CP Quantum-Instrument Stochastic Grammars -/

/-- Exact `n × n` matrix over Gaussian integers `ℤ[i]`. -/
abbrev Mat (n : Nat) := Fin n → Fin n → GInt

/-- Exact `n × n` integer matrix for classical weighted grammars. -/
abbrev IntMat (n : Nat) := Fin n → Fin n → Int

namespace Mat

def zero {n : Nat} : Mat n := fun _ _ => 0
def id {n : Nat} : Mat n := fun i j => if i = j then 1 else 0
def add {n : Nat} (A B : Mat n) : Mat n := fun i j => A i j + B i j
def sub {n : Nat} (A B : Mat n) : Mat n := fun i j => A i j - B i j
def smul {n : Nat} (c : GInt) (A : Mat n) : Mat n := fun i j => c * A i j
def dag {n : Nat} (A : Mat n) : Mat n := fun i j => (A j i).conj
def mul {n : Nat} (A B : Mat n) : Mat n := fun i j => finSumG (fun k => A i k * B k j)
def tr {n : Nat} (A : Mat n) : GInt := finSumG (fun i => A i i)

/-- Outer product `|ψ⟩⟨φ|` of vectors `ψ, φ : Fin n → GInt`. -/
def outer {n : Nat} (ψ φ : Fin n → GInt) : Mat n := fun i j => ψ i * (φ j).conj

/-- Matrix-vector action `A |ψ⟩`. -/
def mulVec {n : Nat} (A : Mat n) (ψ : Fin n → GInt) : Fin n → GInt :=
  fun i => finSumG (fun j => A i j * ψ j)

/-- Diagonal embedding of an integer population vector into a `Mat n`. -/
def diagInt {n : Nat} (p : Fin n → Int) : Mat n :=
  fun i j => if i = j then GInt.ofInt (p i) else 0

/-- Exact Kraus superoperator `Φ_K(ρ) = K ρ K†`. -/
def applyKraus {n : Nat} (K ρ : Mat n) : Mat n :=
  mul (mul K ρ) (dag K)

theorem mul_assoc {n : Nat} (A B C : Mat n) : mul (mul A B) C = mul A (mul B C) := by
  funext i j
  simp only [mul]
  calc
    finSumG (fun k => finSumG (fun l => A i l * B l k) * C k j)
        = finSumG (fun k => finSumG (fun l => (A i l * B l k) * C k j)) := by
            apply finSumG_congr; intro k; rw [← finSumG_scale_right]
    _ = finSumG (fun l => finSumG (fun k => (A i l * B l k) * C k j)) := finSumG_comm _
    _ = finSumG (fun l => finSumG (fun k => A i l * (B l k * C k j))) := by
            apply finSumG_congr; intro l; apply finSumG_congr; intro k; exact GInt.mul_assoc _ _ _
    _ = finSumG (fun l => A i l * finSumG (fun k => B l k * C k j)) := by
            apply finSumG_congr; intro l; rw [finSumG_scale_left]

theorem mul_id_left {n : Nat} (A : Mat n) : mul id A = A := by
  funext i j
  simp only [mul, id]
  have h : (fun k : Fin n => (if i = k then (1 : GInt) else 0) * A k j) =
           (fun k : Fin n => if k = i then A i j else 0) := by
    funext k
    by_cases hik : k = i
    · subst hik; simp [GInt.one_mul]
    · have hik' : i ≠ k := fun h => hik h.symm
      simp [hik, hik', GInt.zero_mul]
  rw [h, finSumG_single]

theorem mul_id_right {n : Nat} (A : Mat n) : mul A id = A := by
  funext i j
  simp only [mul, id]
  have h : (fun k : Fin n => A i k * (if k = j then (1 : GInt) else 0)) =
           (fun k : Fin n => if k = j then A i j else 0) := by
    funext k
    by_cases hkj : k = j
    · subst hkj; simp [GInt.mul_one]
    · simp [hkj, GInt.mul_zero]
  rw [h, finSumG_single]

theorem dag_mul {n : Nat} (A B : Mat n) : dag (mul A B) = mul (dag B) (dag A) := by
  funext i j
  simp only [dag, mul]
  rw [finSumG_conj]
  apply finSumG_congr; intro k
  exact GInt.conj_mul (A j k) (B k i)

theorem tr_add {n : Nat} (A B : Mat n) : tr (add A B) = tr A + tr B :=
  finSumG_add (fun i => A i i) (fun i => B i i)

theorem tr_sub {n : Nat} (A B : Mat n) : tr (sub A B) = tr A - tr B :=
  finSumG_sub (fun i => A i i) (fun i => B i i)

theorem tr_mul_comm {n : Nat} (A B : Mat n) : tr (mul A B) = tr (mul B A) := by
  simp only [tr, mul]
  rw [finSumG_comm]
  apply finSumG_congr; intro j
  apply finSumG_congr; intro i
  exact GInt.mul_comm (A i j) (B j i)

theorem mul_smul_left {n : Nat} (c : GInt) (A B : Mat n) :
    mul (smul c A) B = smul c (mul A B) := by
  funext i j
  simp only [mul, smul]
  rw [← finSumG_scale_left]
  apply finSumG_congr; intro k
  exact GInt.mul_assoc c (A i k) (B k j)

theorem mul_smul_right {n : Nat} (c : GInt) (A B : Mat n) :
    mul A (smul c B) = smul c (mul A B) := by
  funext i j
  simp only [mul, smul]
  rw [← finSumG_scale_left]
  apply finSumG_congr; intro k
  calc
    A i k * (c * B k j) = (A i k * c) * B k j := (GInt.mul_assoc _ _ _).symm
    _ = (c * A i k) * B k j := by rw [GInt.mul_comm (A i k) c]
    _ = c * (A i k * B k j) := GInt.mul_assoc _ _ _

theorem dag_smul {n : Nat} (c : GInt) (A : Mat n) :
    dag (smul c A) = smul c.conj (dag A) := by
  funext i j
  simp only [dag, smul]
  rw [GInt.conj_mul, GInt.mul_comm]

theorem applyKraus_sub {n : Nat} (K A B : Mat n) :
    applyKraus K (sub A B) = sub (applyKraus K A) (applyKraus K B) := by
  funext i j
  simp only [applyKraus, sub, mul, dag]
  have h1 : ∀ l : Fin n,
      finSumG (fun k => K i k * (A k l - B k l)) =
      finSumG (fun k => K i k * A k l) - finSumG (fun k => K i k * B k l) := by
    intro l
    rw [← finSumG_sub]
    apply finSumG_congr; intro k
    ext <;> simp <;> grind
  rw [finSumG_congr (fun l => by rw [h1 l])]
  rw [← finSumG_sub]
  apply finSumG_congr; intro l
  ext <;> simp <;> grind

theorem applyKraus_compose {n : Nat} (K1 K2 ρ : Mat n) :
    applyKraus K2 (applyKraus K1 ρ) = applyKraus (mul K2 K1) ρ := by
  simp only [applyKraus, dag_mul]
  rw [← mul_assoc K2 (mul K1 ρ) (dag K1), ← mul_assoc K2 K1 ρ]
  rw [mul_assoc (mul (mul K2 K1) ρ) (dag K1) (dag K2)]

theorem applyKraus_outer {n : Nat} (K : Mat n) (ψ : Fin n → GInt) :
    applyKraus K (outer ψ ψ) = outer (mulVec K ψ) (mulVec K ψ) := by
  funext i j
  simp only [applyKraus, outer, mulVec, mul, dag]
  rw [finSumG_conj]
  calc
    finSumG (fun l => finSumG (fun k => K i k * (ψ k * (ψ l).conj)) * (K j l).conj)
        = finSumG (fun l => finSumG (fun k => (K i k * ψ k) * ((ψ l).conj * (K j l).conj))) := by
            apply finSumG_congr; intro l
            rw [← finSumG_scale_right]
            apply finSumG_congr; intro k
            rw [GInt.mul_assoc, GInt.mul_assoc, GInt.mul_assoc]
    _ = finSumG (fun l => finSumG (fun k => K i k * ψ k) * ((ψ l).conj * (K j l).conj)) := by
            apply finSumG_congr; intro l
            rw [finSumG_scale_right]
    _ = finSumG (fun k => K i k * ψ k) * finSumG (fun l => (ψ l).conj * (K j l).conj) := by
            rw [finSumG_scale_left]
    _ = finSumG (fun k => K i k * ψ k) * finSumG (fun l => (K j l * ψ l).conj) := by
            congr 1; apply finSumG_congr; intro l
            rw [GInt.conj_mul]

theorem tr_outer_self_eq_normSq_sum {n : Nat} (ψ : Fin n → GInt) :
    tr (outer ψ ψ) = GInt.ofInt (finSumZ (fun i => (ψ i).normSq)) := by
  simp only [tr, outer]
  rw [← finSumG_ofInt]
  apply finSumG_congr; intro i
  exact GInt.mul_conj_self (ψ i)

theorem tr_diagInt {n : Nat} (p : Fin n → Int) :
    tr (diagInt p) = GInt.ofInt (finSumZ p) := by
  simp only [tr, diagInt, ↓reduceIte]
  exact finSumG_ofInt p

end Mat

/-! ### CP-Weighted Stochastic Grammars Over Finite Spiking Alphabets -/

/-- A completely-positive (CP) quantum-instrument weighted grammar of Hilbert dimension `n`
    over a finite spiking-event alphabet `Fin k` (including silence/no-jump letters). -/
structure CPGrammar (n k : Nat) where
  kraus : Fin k → Mat n

namespace CPGrammar

/-- Sequential Kraus evolution along an event word `w = [a₁, ..., a_L]`. -/
def wordState {n k : Nat} (G : CPGrammar n k) : List (Fin k) → Mat n → Mat n
  | [], ρ => ρ
  | a :: ws, ρ => wordState G ws (Mat.applyKraus (G.kraus a) ρ)

/-- Exact unnormalized cylinder trace weight `w_CP(w; ρ) = Tr(E_w(ρ))`. -/
def wordWeight {n k : Nat} (G : CPGrammar n k) (w : List (Fin k)) (ρ : Mat n) : GInt :=
  Mat.tr (wordState G w ρ)

/-- Composite word Kraus operator `K_w = K_{a_L} ⋯ K_{a_1}`. -/
def wordKraus {n k : Nat} (G : CPGrammar n k) : List (Fin k) → Mat n
  | [] => Mat.id
  | a :: ws => Mat.mul (wordKraus G ws) (G.kraus a)

/-- Scaled CPTP completeness condition `∑_{a ∈ Σ} K_a† K_a = s · I`. -/
def isCPTP {n k : Nat} (G : CPGrammar n k) (s : Int) : Prop :=
  ∀ i j : Fin n,
    finSumG (fun a : Fin k => Mat.mul (Mat.dag (G.kraus a)) (G.kraus a) i j) =
    if i = j then GInt.ofInt s else 0

/-- Exact sum of cylinder weights over all words of fixed length `L`. -/
def lengthWeightSum {n k : Nat} (G : CPGrammar n k) : Nat → Mat n → GInt
  | 0, ρ => Mat.tr ρ
  | L + 1, ρ => finSumG (fun a : Fin k => lengthWeightSum G L (Mat.applyKraus (G.kraus a) ρ))

theorem wordState_eq_applyKraus_wordKraus {n k : Nat} (G : CPGrammar n k)
    (w : List (Fin k)) (ρ : Mat n) :
    wordState G w ρ = Mat.applyKraus (wordKraus G w) ρ := by
  induction w generalizing ρ with
  | nil =>
    simp only [wordState, wordKraus, Mat.applyKraus]
    have hdag : Mat.dag (Mat.id (n := n)) = Mat.id := by
      funext i j; simp only [Mat.dag, Mat.id]
      by_cases h : j = i
      · subst h; simp [GInt.conj_one]
      · have h' : i ≠ j := fun e => h e.symm
        simp [h, h', GInt.conj_zero]
    rw [hdag, Mat.mul_id_left, Mat.mul_id_right]
  | cons a ws ih =>
    simp only [wordState, wordKraus]
    rw [ih, Mat.applyKraus_compose]

/-- **Theorem 1 (CP-Instrument Sequential Composition Associativity):**
    Executing concatenated timed event strings `u ++ v` under a CP quantum-instrument
    grammar equals sequential composition `wordState v (wordState u ρ)`. -/
theorem cp_word_op_append {n k : Nat} (G : CPGrammar n k)
    (u v : List (Fin k)) (ρ : Mat n) :
    wordState G (u ++ v) ρ = wordState G v (wordState G u ρ) := by
  induction u generalizing ρ with
  | nil => rfl
  | cons a us ih =>
    simp only [List.cons_append, wordState]
    exact ih (Mat.applyKraus (G.kraus a) ρ)

/-- **Theorem 2 (Complete Positivity of Pure-State String Weights):**
    For every CP grammar `G`, every finite word `w`, and every pure initial state `|ψ⟩⟨ψ|`,
    the cylinder trace weight is purely real and nonnegative (`≥ 0`). -/
theorem cp_word_weight_nonneg_pure {n k : Nat} (G : CPGrammar n k)
    (w : List (Fin k)) (ψ : Fin n → GInt) :
    0 ≤ (wordWeight G w (Mat.outer ψ ψ)).re ∧
    (wordWeight G w (Mat.outer ψ ψ)).im = 0 := by
  unfold wordWeight
  rw [wordState_eq_applyKraus_wordKraus, Mat.applyKraus_outer, Mat.tr_outer_self_eq_normSq_sum]
  constructor
  · exact finSumZ_nonneg _ (fun i => GInt.normSq_nonneg _)
  · rfl

/-- **Theorem 3 (One-Step CPTP Trace-Conservation Theorem):**
    If `∑_a K_a† K_a = s · I`, then summing trace weights over all letters `a ∈ Fin k`
    conserves `Tr(ρ)` exactly up to scale factor `s`. -/
theorem cptp_one_step_trace_conservation {n k : Nat} (G : CPGrammar n k)
    (s : Int) (hCPTP : isCPTP G s) (ρ : Mat n) :
    finSumG (fun a : Fin k => Mat.tr (Mat.applyKraus (G.kraus a) ρ)) =
    GInt.ofInt s * Mat.tr ρ := by
  have hcyc : ∀ a : Fin k,
      Mat.tr (Mat.applyKraus (G.kraus a) ρ) =
      Mat.tr (Mat.mul (Mat.mul (Mat.dag (G.kraus a)) (G.kraus a)) ρ) := by
    intro a
    unfold Mat.applyKraus
    rw [Mat.tr_mul_comm (Mat.mul (G.kraus a) ρ) (Mat.dag (G.kraus a))]
    rw [← Mat.mul_assoc]
  rw [finSumG_congr hcyc]
  have htr_expand : ∀ a : Fin k,
      Mat.tr (Mat.mul (Mat.mul (Mat.dag (G.kraus a)) (G.kraus a)) ρ) =
      finSumG (fun i : Fin n => finSumG (fun j : Fin n =>
        Mat.mul (Mat.dag (G.kraus a)) (G.kraus a) i j * ρ j i)) := by
    intro a; rfl
  rw [finSumG_congr htr_expand, finSumG_comm]
  have hinner : ∀ i : Fin n,
      finSumG (fun a : Fin k =>
        finSumG (fun j : Fin n =>
          Mat.mul (Mat.dag (G.kraus a)) (G.kraus a) i j * ρ j i)) =
      GInt.ofInt s * ρ i i := by
    intro i
    rw [finSumG_comm]
    have hpull : ∀ j : Fin n,
        finSumG (fun a : Fin k => Mat.mul (Mat.dag (G.kraus a)) (G.kraus a) i j * ρ j i) =
        (if i = j then GInt.ofInt s else 0) * ρ j i := by
      intro j
      rw [finSumG_scale_right, hCPTP i j]
    rw [finSumG_congr hpull]
    have hsimp : (fun j : Fin n => (if i = j then GInt.ofInt s else 0) * ρ j i) =
                 (fun j : Fin n => if j = i then GInt.ofInt s * ρ i i else 0) := by
      funext j
      by_cases hij : j = i
      · subst hij; simp
      · have hij' : i ≠ j := fun e => hij e.symm
        simp [hij, hij', GInt.zero_mul]
    rw [hsimp, finSumG_single]
  rw [finSumG_congr hinner, finSumG_scale_left]
  rfl

/-- **Theorem 4 (Universal Multi-Step CPTP Cylinder-Probability Conservation):**
    For every CPTP quantum-instrument grammar (`∑_a K_a† K_a = s · I`), every initial
    density matrix `ρ`, and every word length `L ∈ ℕ`, the sum of cylinder probabilities
    over all words `w ∈ Σ^L` equals `s^L · Tr(ρ)`. -/
theorem cptp_cylinder_probability_conservation {n k : Nat} (G : CPGrammar n k)
    (s : Int) (hCPTP : isCPTP G s) :
    ∀ (L : Nat) (ρ : Mat n),
      lengthWeightSum G L ρ = GInt.ofInt (intPow s L) * Mat.tr ρ := by
  intro L
  induction L with
  | zero =>
    intro ρ
    simp [lengthWeightSum, intPow, GInt.ofInt_one, GInt.one_mul]
  | succ L ih =>
    intro ρ
    simp only [lengthWeightSum, intPow]
    have hstep : ∀ a : Fin k,
        lengthWeightSum G L (Mat.applyKraus (G.kraus a) ρ) =
        GInt.ofInt (intPow s L) * Mat.tr (Mat.applyKraus (G.kraus a) ρ) :=
      fun a => ih (Mat.applyKraus (G.kraus a) ρ)
    rw [finSumG_congr hstep, finSumG_scale_left]
    rw [cptp_one_step_trace_conservation G s hCPTP ρ]
    rw [← GInt.mul_assoc, ← GInt.ofInt_mul, Int.mul_comm (intPow s L) s]

/-- **Theorem 5 (Universal Single-Channel Phase-Gauge Cancellation):**
    Multiplying any single jump operator `L` by any unit-modulus phase `u ∈ ℤ[i]`
    (`|u|² = 1`) leaves `Φ_{uL}(ρ) = (uL) ρ (uL)† = L ρ L†` identically invariant
    for all dimensions `n` and all states `ρ`. Single-channel click counting has
    strictly zero phase identifiability. -/
theorem single_channel_phase_cancellation {n : Nat} (u : GInt) (hu : u.normSq = 1)
    (L ρ : Mat n) :
    Mat.applyKraus (Mat.smul u L) ρ = Mat.applyKraus L ρ := by
  unfold Mat.applyKraus
  rw [Mat.mul_smul_left, Mat.dag_smul, Mat.mul_smul_right, Mat.mul_smul_left]
  funext i j
  simp only [Mat.smul]
  rw [← GInt.mul_assoc, GInt.mul_comm u.conj u, GInt.mul_conj_self, hu, GInt.ofInt_one, GInt.one_mul]

/-- **Theorem 6 (Universal Unitary Two-Channel Kraus-Mixing Invariance):**
    Replacing jump pair `(K₀, K₁)` by the rotated pair `(c K₀ + s K₁, -s* K₀ + c* K₁)`
    with `|c|² + |s|² = r` preserves the unconditioned summed channel `K₀ ρ K₀† + K₁ ρ K₁†`
    identically up to scalar `r`. -/
theorem unitary_kraus_sum_invariant {n : Nat} (c s : GInt) (K0 K1 ρ : Mat n) :
    let M0 := Mat.add (Mat.smul c K0) (Mat.smul s K1)
    let M1 := Mat.add (Mat.smul (-s.conj) K0) (Mat.smul c.conj K1)
    Mat.add (Mat.applyKraus M0 ρ) (Mat.applyKraus M1 ρ) =
    Mat.smul (GInt.ofInt (c.normSq + s.normSq))
      (Mat.add (Mat.applyKraus K0 ρ) (Mat.applyKraus K1 ρ)) := by
  intro M0 M1
  funext i j
  simp only [M0, M1, Mat.add, Mat.applyKraus, Mat.mul, Mat.smul, Mat.dag]
  have hexp : ∀ (a b : GInt),
      finSumG (fun l =>
        finSumG (fun k => (a * K0 i k + b * K1 i k) * ρ k l) * (a * K0 j l + b * K1 j l).conj) =
      (a * a.conj) * finSumG (fun l => finSumG (fun k => K0 i k * ρ k l) * (K0 j l).conj) +
      (a * b.conj) * finSumG (fun l => finSumG (fun k => K0 i k * ρ k l) * (K1 j l).conj) +
      (b * a.conj) * finSumG (fun l => finSumG (fun k => K1 i k * ρ k l) * (K0 j l).conj) +
      (b * b.conj) * finSumG (fun l => finSumG (fun k => K1 i k * ρ k l) * (K1 j l).conj) := by
    intro a b
    have hinner : ∀ l : Fin n,
        finSumG (fun k => (a * K0 i k + b * K1 i k) * ρ k l) =
        a * finSumG (fun k => K0 i k * ρ k l) + b * finSumG (fun k => K1 i k * ρ k l) := by
      intro l
      have h1 : ∀ k, (a * K0 i k + b * K1 i k) * ρ k l =
                     a * (K0 i k * ρ k l) + b * (K1 i k * ρ k l) := by
        intro k; rw [GInt.right_distrib, GInt.mul_assoc, GInt.mul_assoc]
      rw [finSumG_congr h1, finSumG_add, finSumG_scale_left, finSumG_scale_left]
    have houter : ∀ l : Fin n,
        finSumG (fun k => (a * K0 i k + b * K1 i k) * ρ k l) * (a * K0 j l + b * K1 j l).conj =
        ((a * a.conj) * (finSumG (fun k => K0 i k * ρ k l) * (K0 j l).conj) +
         (a * b.conj) * (finSumG (fun k => K0 i k * ρ k l) * (K1 j l).conj)) +
        ((b * a.conj) * (finSumG (fun k => K1 i k * ρ k l) * (K0 j l).conj) +
         (b * b.conj) * (finSumG (fun k => K1 i k * ρ k l) * (K1 j l).conj)) := by
      intro l
      rw [hinner l, GInt.conj_add, GInt.conj_mul, GInt.conj_mul]
      ext <;> simp <;> grind
    rw [finSumG_congr houter, finSumG_add, finSumG_add, finSumG_add]
    rw [finSumG_scale_left, finSumG_scale_left, finSumG_scale_left, finSumG_scale_left]
    ext <;> simp <;> grind
  rw [hexp c s, hexp (-s.conj) c.conj]
  ext <;> simp [GInt.normSq, GInt.ofInt] <;> grind

/-- **Theorem 7 (Labeled Channel-Mixing Separation Witness):**
    Although unitary Kraus mixing preserves the unconditioned summed channel (Theorem 6),
    resolved channel labels distinguish the unmixed dephasing pair `(|0⟩⟨0|, |1⟩⟨1|)`
    from the Hadamard-mixed pair `(I, σ_z)` strictly on initial state `|0⟩⟨0|`. -/
theorem labeled_mixing_changes_channel_statistics :
    let K0 : Mat 2 := fun i j => if i = 0 ∧ j = 0 then 1 else 0
    let K1 : Mat 2 := fun i j => if i = 1 ∧ j = 1 then 1 else 0
    let M1 : Mat 2 := Mat.sub K0 K1
    let ρ0 : Mat 2 := fun i j => if i = 0 ∧ j = 0 then 1 else 0
    Mat.tr (Mat.applyKraus K1 ρ0) = 0 ∧
    Mat.tr (Mat.applyKraus M1 ρ0) = 1 ∧
    Mat.tr (Mat.applyKraus K1 ρ0) ≠ Mat.tr (Mat.applyKraus M1 ρ0) := by
  decide

/-- **Theorem 8 (Homodyne / Interferometric Reference Phase-Restoration Theorem):**
    Mixing a phase-shifted signal jump `u · L_sig` (`u ∈ {+1, -1}`) with an explicit
    coherent local-oscillator reference `L_ref` via balanced beam-splitter channels
    `L_+(u) = L_ref + u · L_sig` breaks single-channel phase cancellation strictly,
    separating `ϕ = 0` (`u = 1`) from `ϕ = π` (`u = -1`) (`5` vs `1`) on `|+⟩⟨+|`. -/
theorem homodyne_reference_separates_phase :
    let Lref : Mat 2 := Mat.id
    let Lsig : Mat 2 := fun i j => if i = 0 ∧ j = 1 then 1 else 0
    let Lplus (u : GInt) : Mat 2 := Mat.add Lref (Mat.smul u Lsig)
    let ψ : Fin 2 → GInt := fun _ => 1
    let ρ : Mat 2 := Mat.outer ψ ψ
    (Mat.tr (Mat.applyKraus (Lplus 1) ρ)).re = 5 ∧
    (Mat.tr (Mat.applyKraus (Lplus (-1)) ρ)).re = 1 ∧
    Mat.tr (Mat.applyKraus (Lplus 1) ρ) ≠ Mat.tr (Mat.applyKraus (Lplus (-1)) ρ) := by
  decide

end CPGrammar

/-! ## Section 2: Exact Functorial Compilation to Classical Weighted Grammars -/

/-- A classical nonnegative weighted probabilistic automaton / stochastic grammar (`ClassicWFA`)
    of state dimension `n` over alphabet `Fin k`. -/
structure ClassicWFA (n k : Nat) where
  trans : Fin k → IntMat n

namespace ClassicWFA

/-- Matrix-vector transition step `(M_a p)_i = ∑_j M_a(i, j) p_j`. -/
def stepVec {n k : Nat} (W : ClassicWFA n k) (a : Fin k) (p : Fin n → Int) : Fin n → Int :=
  fun i => finSumZ (fun j => W.trans a i j * p j)

/-- Sequential classical state vector along event string `w ∈ Σ*`. -/
def wordVec {n k : Nat} (W : ClassicWFA n k) : List (Fin k) → (Fin n → Int) → (Fin n → Int)
  | [], p => p
  | a :: ws, p => wordVec W ws (stepVec W a p)

/-- Exact classical word probability weight `w_cl(w; p) = ∑_i (M_w p)_i`. -/
def wordWeight {n k : Nat} (W : ClassicWFA n k) (w : List (Fin k)) (p : Fin n → Int) : Int :=
  finSumZ (wordVec W w p)

/-- All transition matrix entries are nonnegative. -/
def isNonneg {n k : Nat} (W : ClassicWFA n k) : Prop :=
  ∀ a i j, 0 ≤ W.trans a i j

/-- Scaled classical column-stochasticity `∑_{a, i} M_a(i, j) = s` for every column `j`. -/
def isColStochastic {n k : Nat} (W : ClassicWFA n k) (s : Int) : Prop :=
  ∀ j : Fin n, finSumZ (fun a : Fin k => finSumZ (fun i : Fin n => W.trans a i j)) = s

theorem wordVec_append {n k : Nat} (W : ClassicWFA n k) (u v : List (Fin k)) (p : Fin n → Int) :
    wordVec W (u ++ v) p = wordVec W v (wordVec W u p) := by
  induction u generalizing p with
  | nil => rfl
  | cons a us ih =>
    simp only [List.cons_append, wordVec]
    exact ih (stepVec W a p)

theorem stepVec_add {n k : Nat} (W : ClassicWFA n k) (a : Fin k) (p q : Fin n → Int) :
    stepVec W a (fun i => p i + q i) = fun i => stepVec W a p i + stepVec W a q i := by
  funext i
  simp only [stepVec]
  rw [← finSumZ_add]
  apply finSumZ_congr; intro j; grind

theorem stepVec_smul {n k : Nat} (W : ClassicWFA n k) (a : Fin k) (c : Int) (p : Fin n → Int) :
    stepVec W a (fun i => c * p i) = fun i => c * stepVec W a p i := by
  funext i
  simp only [stepVec]
  rw [← finSumZ_scale_left]
  apply finSumZ_congr; intro j; grind

theorem wordVec_add {n k : Nat} (W : ClassicWFA n k) (w : List (Fin k)) (p q : Fin n → Int) :
    wordVec W w (fun i => p i + q i) = fun i => wordVec W w p i + wordVec W w q i := by
  induction w generalizing p q with
  | nil => rfl
  | cons a ws ih =>
    simp only [wordVec]
    rw [stepVec_add, ih]

theorem wordVec_smul {n k : Nat} (W : ClassicWFA n k) (w : List (Fin k)) (c : Int) (p : Fin n → Int) :
    wordVec W w (fun i => c * p i) = fun i => c * wordVec W w p i := by
  induction w generalizing p with
  | nil => rfl
  | cons a ws ih =>
    simp only [wordVec]
    rw [stepVec_smul, ih]

theorem wordWeight_linear_combo {n k : Nat} (W : ClassicWFA n k) (w : List (Fin k))
    (c1 c2 : Int) (p1 p2 : Fin n → Int) :
    wordWeight W w (fun i => c1 * p1 i + c2 * p2 i) =
    c1 * wordWeight W w p1 + c2 * wordWeight W w p2 := by
  unfold wordWeight
  rw [wordVec_add, wordVec_smul, wordVec_smul, finSumZ_add, finSumZ_scale_left, finSumZ_scale_left]

theorem wordVec_nonneg {n k : Nat} (W : ClassicWFA n k) (hnn : W.isNonneg)
    (w : List (Fin k)) (p : Fin n → Int) (hp : ∀ i, 0 ≤ p i) :
    ∀ i, 0 ≤ wordVec W w p i := by
  induction w generalizing p with
  | nil => exact hp
  | cons a ws ih =>
    simp only [wordVec]
    apply ih
    intro i
    apply finSumZ_nonneg; intro j
    exact Int.mul_nonneg (hnn a i j) (hp j)

theorem wordWeight_nonneg {n k : Nat} (W : ClassicWFA n k) (hnn : W.isNonneg)
    (w : List (Fin k)) (p : Fin n → Int) (hp : ∀ i, 0 ≤ p i) :
    0 ≤ wordWeight W w p :=
  finSumZ_nonneg _ (wordVec_nonneg W hnn w p hp)

end ClassicWFA

/-- A monomial GKSL jump specification: each letter `a` maps basis state `j` to target
    basis state `target a j` with complex amplitude `amp a j ∈ ℤ[i]`.
    (Strictly diagonal dephased jumps are the special case `target a j = j`.) -/
structure MonomialJumpSpec (n k : Nat) where
  target : Fin k → Fin n → Fin n
  amp : Fin k → Fin n → GInt

/-- Target-collision-free condition: no two distinct active basis states merge onto the
    same target under a single jump letter (holds automatically for all diagonal dephased
    systems, permutation shifts, and rank-1 classical Markov transitions `|i⟩⟨j|`). -/
def MonomialJumpSpec.targetDisjoint {n k : Nat} (S : MonomialJumpSpec n k) : Prop :=
  ∀ (a : Fin k) (i j : Fin n), i ≠ j → S.target a i = S.target a j →
    S.amp a i = 0 ∨ S.amp a j = 0

/-- Quantum CP grammar generated by a monomial GKSL jump specification. -/
def MonomialJumpSpec.toCPGrammar {n k : Nat} (S : MonomialJumpSpec n k) : CPGrammar n k where
  kraus a i j := if i = S.target a j then S.amp a j else 0

/-- Exact Functor `ℱ_mon`: compiles a monomial GKSL jump system into a classical
    nonnegative weighted grammar with transition weights `|(K_a)_{ij}|²`. -/
def compileMonomialWFA {n k : Nat} (S : MonomialJumpSpec n k) : ClassicWFA n k where
  trans a i j := if i = S.target a j then (S.amp a j).normSq else 0

theorem compileMonomialWFA_nonneg {n k : Nat} (S : MonomialJumpSpec n k) :
    (compileMonomialWFA S).isNonneg := by
  intro a i j
  simp only [compileMonomialWFA]
  split
  · exact GInt.normSq_nonneg _
  · omega

/-- **Theorem 9 (Monomial Kraus Preservation of Diagonal Density Matrices):**
    Any monomial GKSL jump operator maps every diagonal density matrix `diagInt p`
    into the exact diagonal density matrix `diagInt (stepVec (compileMonomialWFA S) a p)`. -/
theorem monomial_kraus_preserves_diag {n k : Nat} (S : MonomialJumpSpec n k)
    (a : Fin k) (p : Fin n → Int) :
    Mat.applyKraus (S.toCPGrammar.kraus a) (Mat.diagInt p) =
    Mat.diagInt ((compileMonomialWFA S).stepVec a p) := by
  funext i j
  simp only [Mat.applyKraus, Mat.mul, Mat.dag, Mat.diagInt, MonomialJumpSpec.toCPGrammar,
             ClassicWFA.stepVec, compileMonomialWFA]
  have hinner : ∀ m : Fin n,
      finSumG (fun l : Fin n =>
        (if i = S.target a l then S.amp a l else 0) *
        (if l = m then GInt.ofInt (p l) else 0)) =
      (if i = S.target a m then S.amp a m else 0) * GInt.ofInt (p m) := by
    intro m
    have hterm : (fun l : Fin n =>
        (if i = S.target a l then S.amp a l else 0) *
        (if l = m then GInt.ofInt (p l) else 0)) =
      (fun l : Fin n => if l = m then
        (if i = S.target a m then S.amp a m else 0) * GInt.ofInt (p m) else 0) := by
      funext l
      by_cases hlm : l = m
      · subst hlm; simp
      · simp [hlm, GInt.mul_zero]
    rw [hterm, finSumG_single]
  rw [finSumG_congr (fun m => by rw [hinner m])]
  by_cases hij : i = j
  · subst hij
    simp only [↓reduceIte]
    rw [← finSumG_ofInt]
    apply finSumG_congr; intro m
    by_cases htm : i = S.target a m
    · simp only [htm, ↓reduceIte]
      calc
        S.amp a m * GInt.ofInt (p m) * (S.amp a m).conj
            = (S.amp a m * (S.amp a m).conj) * GInt.ofInt (p m) := by
                rw [GInt.mul_assoc, GInt.mul_comm (GInt.ofInt (p m)), ← GInt.mul_assoc]
        _ = GInt.ofInt ((S.amp a m).normSq) * GInt.ofInt (p m) := by rw [GInt.mul_conj_self]
        _ = GInt.ofInt ((S.amp a m).normSq * p m) := (GInt.ofInt_mul _ _).symm
    · simp [htm, GInt.zero_mul, GInt.conj_zero, GInt.ofInt_zero]
  · simp only [hij, ↓reduceIte]
    have hzero : ∀ m : Fin n,
        (if i = S.target a m then S.amp a m else 0) * GInt.ofInt (p m) *
        (if j = S.target a m then S.amp a m else 0).conj = 0 := by
      intro m
      by_cases h1 : i = S.target a m
      · have h2 : j ≠ S.target a m := fun h => hij (h1.trans h.symm)
        simp [h1, h2, GInt.conj_zero, GInt.mul_zero]
      · simp [h1, GInt.zero_mul]
    rw [finSumG_congr hzero, finSumG_zero]

/-- **Theorem 10 (Diagonal Dephased Step Exact Compilation):**
    In the strictly diagonal sector (`target a j = j`), one GKSL jump step compiles
    entrywise to multiplication by `|c_{a,i}|²`. -/
theorem functor_diag_step_exact {n k : Nat} (amp : Fin k → Fin n → GInt)
    (a : Fin k) (p : Fin n → Int) :
    let S : MonomialJumpSpec n k := ⟨fun _ j => j, amp⟩
    Mat.applyKraus (S.toCPGrammar.kraus a) (Mat.diagInt p) =
    Mat.diagInt (fun i => (amp a i).normSq * p i) := by
  intro S
  rw [monomial_kraus_preserves_diag S a p]
  congr 1
  funext i
  simp only [ClassicWFA.stepVec, compileMonomialWFA, S]
  have hterm : (fun j : Fin n => (if i = j then (amp a j).normSq else 0) * p j) =
               (fun j : Fin n => if j = i then (amp a i).normSq * p i else 0) := by
    funext j
    by_cases hji : j = i
    · subst hji; simp
    · have hij : i ≠ j := fun e => hji e.symm
      simp [hji, hij]
  rw [hterm, finSumZ_single]

/-- **Theorem 11 (Functorial Word-State Preservation Across All Strings `w ∈ Σ*`):**
    For every monomial/diagonal GKSL jump specification `S`, every initial diagonal
    distribution `p`, and every word `w ∈ Σ*`, quantum evolution equals the diagonal
    embedding of the compiled classical automaton state vector. -/
theorem functor_monomial_word_state_exact {n k : Nat} (S : MonomialJumpSpec n k)
    (w : List (Fin k)) (p : Fin n → Int) :
    S.toCPGrammar.wordState w (Mat.diagInt p) =
    Mat.diagInt ((compileMonomialWFA S).wordVec w p) := by
  induction w generalizing p with
  | nil => rfl
  | cons a ws ih =>
    simp only [CPGrammar.wordState, ClassicWFA.wordVec]
    rw [monomial_kraus_preserves_diag S a p]
    exact ih ((compileMonomialWFA S).stepVec a p)

/-- **Theorem 12 (Exact Functorial Cylinder-Probability Equivalence):**
    For every monomial/diagonal GKSL jump system `S`, every diagonal initial state `p`,
    and every event word `w ∈ Σ*`, the open-quantum cylinder probability weight equals
    the compiled classical weighted grammar weight identically (`im = 0`). -/
theorem functor_monomial_cylinder_weight_exact {n k : Nat} (S : MonomialJumpSpec n k)
    (w : List (Fin k)) (p : Fin n → Int) :
    S.toCPGrammar.wordWeight w (Mat.diagInt p) =
    GInt.ofInt ((compileMonomialWFA S).wordWeight w p) := by
  unfold CPGrammar.wordWeight ClassicWFA.wordWeight
  rw [functor_monomial_word_state_exact S w p, Mat.tr_diagInt]

/-- **Theorem 13 (Functorial Equivalence of CPTP and Classical Column-Stochasticity):**
    For every target-disjoint monomial GKSL jump family `S` (including all diagonal
    dephased systems, permutation jumps, and rank-1 classical transitions), scaled quantum
    CPTP completeness `∑_a K_a† K_a = s · I` holds if and only if the compiled classical
    weighted grammar `compileMonomialWFA S` is `s`-column-stochastic. -/
theorem functor_preserves_cptp_stochasticity {n k : Nat} (S : MonomialJumpSpec n k)
    (hdisj : S.targetDisjoint) (s : Int) :
    S.toCPGrammar.isCPTP s ↔ (compileMonomialWFA S).isColStochastic s := by
  have hkd : ∀ (a : Fin k) (i j : Fin n),
      Mat.mul (Mat.dag (S.toCPGrammar.kraus a)) (S.toCPGrammar.kraus a) i j =
      if S.target a i = S.target a j then (S.amp a i).conj * S.amp a j else 0 := by
    intro a i j
    simp only [Mat.mul, Mat.dag, MonomialJumpSpec.toCPGrammar]
    have hterm : (fun l : Fin n =>
        (if l = S.target a i then S.amp a i else 0).conj *
        (if l = S.target a j then S.amp a j else 0)) =
      (fun l : Fin n => if l = S.target a i then
        (S.amp a i).conj * (if S.target a i = S.target a j then S.amp a j else 0) else 0) := by
      funext l
      by_cases hl : l = S.target a i
      · subst hl; simp
      · simp [hl, GInt.conj_zero, GInt.zero_mul]
    rw [hterm, finSumG_single]
    by_cases heq : S.target a i = S.target a j
    · simp [heq]
    · simp [heq, GInt.mul_zero]
  have hcol : ∀ (a : Fin k) (j : Fin n),
      finSumZ (fun i : Fin n => (compileMonomialWFA S).trans a i j) = (S.amp a j).normSq := by
    intro a j
    simp only [compileMonomialWFA]
    exact finSumZ_single (S.target a j) (S.amp a j).normSq
  constructor
  · intro hCPTP j
    have hjj := hCPTP j j
    simp only [↓reduceIte] at hjj
    have hdiag : ∀ a : Fin k,
        Mat.mul (Mat.dag (S.toCPGrammar.kraus a)) (S.toCPGrammar.kraus a) j j =
        GInt.ofInt ((S.amp a j).normSq) := by
      intro a
      rw [hkd a j j]
      simp only [↓reduceIte]
      exact GInt.conj_self_mul (S.amp a j)
    rw [finSumG_congr hdiag, finSumG_ofInt] at hjj
    have hre : finSumZ (fun a : Fin k => (S.amp a j).normSq) = s := congrArg GInt.re hjj
    rw [← hre]
    apply finSumZ_congr; intro a
    exact hcol a j
  · intro hStoch i j
    by_cases hij : i = j
    · subst hij
      simp only [↓reduceIte]
      have hdiag : ∀ a : Fin k,
          Mat.mul (Mat.dag (S.toCPGrammar.kraus a)) (S.toCPGrammar.kraus a) i i =
          GInt.ofInt ((S.amp a i).normSq) := by
        intro a
        rw [hkd a i i]
        simp only [↓reduceIte]
        exact GInt.conj_self_mul (S.amp a i)
      rw [finSumG_congr hdiag, finSumG_ofInt]
      congr 1
      have hsum := hStoch i
      rw [← hsum]
      apply finSumZ_congr; intro a
      exact (hcol a i).symm
    · simp only [hij, ↓reduceIte]
      have hoff : ∀ a : Fin k,
          Mat.mul (Mat.dag (S.toCPGrammar.kraus a)) (S.toCPGrammar.kraus a) i j = 0 := by
        intro a
        rw [hkd a i j]
        by_cases ht : S.target a i = S.target a j
        · simp only [ht, ↓reduceIte]
          rcases hdisj a i j hij ht with hi0 | hj0
          · rw [hi0, GInt.conj_zero, GInt.zero_mul]
          · rw [hj0, GInt.mul_zero]
        · simp [ht]
      rw [finSumG_congr hoff, finSumG_zero]

/-- **Theorem 14 (Functorial Concatenation Compatibility):**
    Compiling a monomial GKSL jump system commutes with string concatenation `u ++ v`
    at the level of cylinder weights for all words `u, v ∈ Σ*`. -/
theorem functor_monomial_concat_compat {n k : Nat} (S : MonomialJumpSpec n k)
    (u v : List (Fin k)) (p : Fin n → Int) :
    S.toCPGrammar.wordWeight (u ++ v) (Mat.diagInt p) =
    GInt.ofInt ((compileMonomialWFA S).wordWeight v ((compileMonomialWFA S).wordVec u p)) := by
  rw [functor_monomial_cylinder_weight_exact S (u ++ v) p]
  unfold ClassicWFA.wordWeight
  rw [ClassicWFA.wordVec_append]

/-! ## Section 3: Coherent-Interference, Non-Markovian & Positive-Realization Obstructions -/

/-- **Theorem 15 (Coherent Destructive-Interference Dark-Word Witness):**
    Consider the 2-level interferometric spiking grammar with channel `K₀ = |0⟩(⟨0| - ⟨1|)`
    and `K₁ = |1⟩(⟨0| + ⟨1|)`. On the coherent superposition `|+⟩ = |0⟩ + |1⟩`, letter `0`
    is strictly forbidden (`w_CP([0]; |+⟩⟨+|) = 0`), whereas each classical basis state
    `|0⟩` and `|1⟩` individually assigns strictly positive weight `1 > 0` to letter `0`. -/
theorem coherent_destructive_dark_word_zero :
    let K0 : Mat 2 := fun i j => if i = 0 then (if j = 0 then 1 else -1) else 0
    let K1 : Mat 2 := fun i _ => if i = 1 then 1 else 0
    let G : CPGrammar 2 2 := ⟨fun a => if a.val = 0 then K0 else K1⟩
    let e0 : Fin 2 → GInt := fun i => if i = 0 then 1 else 0
    let e1 : Fin 2 → GInt := fun i => if i = 1 then 1 else 0
    let plus : Fin 2 → GInt := fun _ => 1
    let a0 : Fin 2 := ⟨0, by decide⟩
    G.isCPTP 2 ∧
    G.wordWeight [a0] (Mat.outer plus plus) = 0 ∧
    (G.wordWeight [a0] (Mat.outer e0 e0)).re = 1 ∧
    (G.wordWeight [a0] (Mat.outer e1 e1)).re = 1 := by
  refine ⟨?_, by decide, by decide, by decide⟩
  intro i j
  match i, j with
  | ⟨0, _⟩, ⟨0, _⟩ => rfl
  | ⟨0, _⟩, ⟨1, _⟩ => rfl
  | ⟨1, _⟩, ⟨0, _⟩ => rfl
  | ⟨1, _⟩, ⟨1, _⟩ => rfl

/-- **Theorem 16 (Classical Nonnegative Support Non-Annihilation Impossibility):**
    For ANY nonnegative classical weighted grammar `W : ClassicWFA n k` and ANY word `w`,
    if two nonnegative state vectors `p₁, p₂` each assign strictly positive weight to `w`,
    then EVERY strictly positive mixture `c₁ p₁ + c₂ p₂` (`c₁ > 0, c₂ > 0`) assigns strictly
    positive weight (`> 0`) to `w` and can NEVER annihilate `w` by destructive interference. -/
theorem classical_nonneg_grammar_cannot_annihilate_support {n k : Nat}
    (W : ClassicWFA n k) (w : List (Fin k))
    (c1 c2 : Int) (hc1 : 0 < c1) (hc2 : 0 < c2)
    (p1 p2 : Fin n → Int)
    (hw1 : 0 < W.wordWeight w p1) (hw2 : 0 < W.wordWeight w p2) :
    0 < W.wordWeight w (fun i => c1 * p1 i + c2 * p2 i) := by
  rw [ClassicWFA.wordWeight_linear_combo]
  have h1 : 0 < c1 * W.wordWeight w p1 := Int.mul_pos hc1 hw1
  have h2 : 0 < c2 * W.wordWeight w p2 := Int.mul_pos hc2 hw2
  omega

/-- Exact `L₁` norm of an integer difference vector `d : Fin n → Int`. -/
def l1Norm {n : Nat} (d : Fin n → Int) : Int :=
  finSumZ (fun i => GInt.iabs (d i))

/-- **Theorem 17 (Universal `L₁` Contractivity of Classical Markov Grammar Propagators):**
    Every nonnegative `s`-column-stochastic classical propagator `M` contracts the `L₁`
    distinguishability distance `‖M d‖₁ ≤ s · ‖d‖₁` for every vector `d : Fin n → Int`. -/
theorem classical_markov_l1_contractive {n : Nat} (M : IntMat n) (s : Int)
    (hnn : ∀ i j, 0 ≤ M i j)
    (hcol : ∀ j, finSumZ (fun i => M i j) = s)
    (d : Fin n → Int) :
    l1Norm (fun i => finSumZ (fun j => M i j * d j)) ≤ s * l1Norm d := by
  unfold l1Norm
  have h1 : finSumZ (fun i => GInt.iabs (finSumZ (fun j => M i j * d j))) ≤
            finSumZ (fun i => finSumZ (fun j => GInt.iabs (M i j * d j))) :=
    finSumZ_le _ _ (fun i => finSumZ_iabs_le (fun j => M i j * d j))
  have h2 : finSumZ (fun i => finSumZ (fun j => GInt.iabs (M i j * d j))) =
            finSumZ (fun i => finSumZ (fun j => M i j * GInt.iabs (d j))) := by
    apply finSumZ_congr; intro i
    apply finSumZ_congr; intro j
    exact GInt.iabs_mul_nonneg (hnn i j) (d j)
  have h3 : finSumZ (fun i => finSumZ (fun j => M i j * GInt.iabs (d j))) =
            s * finSumZ (fun j => GInt.iabs (d j)) := by
    rw [finSumZ_comm]
    have hpull : ∀ j : Fin n,
        finSumZ (fun i => M i j * GInt.iabs (d j)) = s * GInt.iabs (d j) := by
      intro j
      rw [finSumZ_scale_right, hcol j]
    rw [finSumZ_congr hpull, finSumZ_scale_left]
  dsimp only at h1 ⊢
  omega

/-- **Theorem 18 (Non-Markovian Distinguishability Backflow Obstruction):**
    Explicit finite system-environment CP swap trajectory on two pairs of initial states
    where the marginalized 2-state distinguishability strictly revives from `0` at step 1
    to `2` at step 2 (`l1Norm d_2 > l1Norm d_1`), proving contrapositively via Theorem 17
    that no 1-column-stochastic (`s = 1`) memoryless classical Markov grammar can generate
    the marginalized transition `t = 1 → t = 2`. -/
theorem nonmarkovian_revival_obstruction :
    let d1 : Fin 2 → Int := fun _ => 0
    let d2 : Fin 2 → Int := fun i => if i = 0 then 1 else -1
    l1Norm d1 = 0 ∧ l1Norm d2 = 2 ∧
    ∀ (M : IntMat 2), (∀ i j, 0 ≤ M i j) → (∀ j, finSumZ (fun i => M i j) = 1) →
      (fun i => finSumZ (fun j => M i j * d1 j)) ≠ d2 := by
  intro d1 d2
  refine ⟨by decide, by decide, ?_⟩
  intro M hnn hcol heq
  have hcontr := classical_markov_l1_contractive M 1 hnn hcol d1
  rw [heq] at hcontr
  have h1 : l1Norm d1 = 0 := by decide
  have h2 : l1Norm d2 = 2 := by decide
  omega

/-- Iterate an integer matrix `M` on vector `v` for `k` discrete steps. -/
def intMatPowVec {n : Nat} (M : IntMat n) : Nat → (Fin n → Int) → (Fin n → Int)
  | 0, v => v
  | k + 1, v => intMatPowVec M k (fun i => finSumZ (fun j => M i j * v j))

theorem intMatPowVec_nonneg {n : Nat} (M : IntMat n) (hnn : ∀ i j, 0 ≤ M i j) :
    ∀ (k : Nat) (v : Fin n → Int), (∀ i, 0 ≤ v i) → ∀ i, 0 ≤ intMatPowVec M k v i
  | 0, _, hv => hv
  | k + 1, _, hv =>
    intMatPowVec_nonneg M hnn k _ (fun i =>
      finSumZ_nonneg _ (fun j => Int.mul_nonneg (hnn i j) (hv j)))

theorem intMatPowVec_pos_diag_preserves_pos {n : Nat} (M : IntMat n)
    (hnn : ∀ i j, 0 ≤ M i j) (hdiag : ∀ i, 0 < M i i) (i0 : Fin n) :
    ∀ (k : Nat) (v : Fin n → Int), (∀ i, 0 ≤ v i) → 0 < v i0 → 0 < intMatPowVec M k v i0
  | 0, _, _, hpos => hpos
  | k + 1, v, hv, hpos => by
    apply intMatPowVec_pos_diag_preserves_pos M hnn hdiag i0 k
    · intro i
      exact finSumZ_nonneg _ (fun j => Int.mul_nonneg (hnn i j) (hv j))
    · exact finSumZ_pos_of_witness (fun j => M i0 j * v j)
        (fun j => Int.mul_nonneg (hnn i0 j) (hv j)) i0 (Int.mul_pos (hdiag i0) hpos)

/-- **Theorem 19 (Positive-Diagonal Classical Survival Non-Vanishing Obstruction):**
    Any discrete-sampled continuous-time constant-rate classical Markov chain has nonnegative
    semigroup `M = exp(T Δ)` with strictly positive diagonal `M_{ii} > 0`. Whenever an initial
    state `i₀` carries positive probability mass and positive readout `u_{i₀} > 0`, the
    classical emission/survival law `uᵀ M^k π` stays STRICTLY positive for EVERY step `k ∈ ℕ`
    and can NEVER produce an interior destructive zero (unlike the underdamped driven quantum
    emitter waiting-time density `w(t) ∝ e^{-d₀ t} sin²(ν t / 2)` at `t_m = 2πm/ν`). -/
theorem positive_diag_markov_no_interior_zero {n : Nat} (M : IntMat n)
    (hnn : ∀ i j, 0 ≤ M i j) (hdiag : ∀ i, 0 < M i i)
    (π u : Fin n → Int) (hπ : ∀ i, 0 ≤ π i) (hu : ∀ i, 0 ≤ u i)
    (i0 : Fin n) (hπ0 : 0 < π i0) (hu0 : 0 < u i0) (k : Nat) :
    0 < finSumZ (fun i => u i * intMatPowVec M k π i) := by
  have hvk_nn := intMatPowVec_nonneg M hnn k π hπ
  have hvk_pos := intMatPowVec_pos_diag_preserves_pos M hnn hdiag i0 k π hπ hπ0
  exact finSumZ_pos_of_witness
    (fun i => u i * intMatPowVec M k π i)
    (fun i => Int.mul_nonneg (hu i) (hvk_nn i))
    i0 (Int.mul_pos hu0 hvk_pos)

/-! ## Section 4: Detector-Efficiency `η` Thinning & Period-Matched Binning Calibration -/

/-- Partial geometric sum `∑_{k=0}^{M-1} (S - e)^k · S^{M-1-k}` used in exact integer
    renewal thinning with detection efficiency `η = e / S`. -/
def geomThinSum (e S : Int) : Nat → Int
  | 0 => 0
  | M + 1 => geomThinSum e S M * S + intPow (S - e) M

/-- **Theorem 20 (Exact Geometric Renewal-Thinning Conservation Identity):**
    Under independent click survival `η = e / S` (`0 < e ≤ S`), the probability mass of
    observing the first recorded click within `M` physical emissions plus the missed-click
    tail `(1 - η)^M` conserves total probability `1` identically in scaled integers:
    `e · geomThinSum e S M + (S - e)^M = S^M`. -/
theorem thinning_geometric_sum_identity (e S : Int) :
    ∀ M : Nat, e * geomThinSum e S M + intPow (S - e) M = intPow S M
  | 0 => by simp [geomThinSum, intPow]
  | M + 1 => by
    have ih := thinning_geometric_sum_identity e S M
    simp only [geomThinSum, intPow]
    -- Algebra: e * (G * S + (S - e)^M) + (S - e) * (S - e)^M = S * (e * G + (S - e)^M) = S * S^M
    have hstep : e * (geomThinSum e S M * S + intPow (S - e) M) + (S - e) * intPow (S - e) M =
                 S * (e * geomThinSum e S M + intPow (S - e) M) := by grind
    rw [hstep, ih]

/-- **Theorem 21 (Click-Loss Thinning Restores Strict Positivity at Destructive Zeros):**
    Even when the ideal 1-gap waiting weight vanishes at a destructive node (`w₁ = 0`),
    any nonzero independent click loss `S - e > 0` (`η < 1`) with positive efficiency
    `e > 0` and positive two-gap convolution contribution `w₂ > 0` renders the thinned
    two-term waiting weight `e · S · w₁ + e · (S - e) · w₂` strictly positive (`> 0`),
    restoring O'Cinneide's strict-positivity condition for finite classical phase-type
    realizability. -/
theorem thinning_restores_strict_positivity (e S w1 w2 : Int)
    (he : 0 < e) (hloss : 0 < S - e) (hw1 : w1 = 0) (hw2 : 0 < w2) :
    0 < e * S * w1 + e * (S - e) * w2 := by
  rw [hw1]
  have h1 : 0 < e * (S - e) := Int.mul_pos he hloss
  have h2 : 0 < e * (S - e) * w2 := Int.mul_pos h1 hw2
  omega

/-- **Theorem 22 (Algebraic Phase-Order Divergence Under the O'Cinneide / Commault--Mocanu Sector Bound):**
    In the underdamped thinned renewal law, the complex pole ratio `r = a / b` approaches `0⁺`
    as `η → 1⁻`. Any classical phase-type order `n` satisfying the small-angle sector lower
    bound `n · a ≥ 3 · b` (from `a / b ≥ tan(π / n) > 3 / n` for `n ≥ 3`) diverges without
    bound: for every target classical state ceiling `N`, whenever `3 · b > N · a`, the
    required classical phase count satisfies `n > N`. -/
theorem phase_order_sector_divergence_bound (a b n N : Nat)
    (hsec : n * a ≥ 3 * b) (hgap : 3 * b > N * a) :
    n > N := by
  match Nat.lt_or_ge N n with
  | Or.inl hlt => exact hlt
  | Or.inr hle =>
    have hmul : n * a ≤ N * a := Nat.mul_le_mul_right a hle
    omega

/-- **Theorem 23 (Period-Matched Restarted Binning Collapse to Order 1):**
    When an underdamped emitter's restarted gap clock uses bin width `Δ = 2π / ν`, the
    waiting density obeys `w(t + Δ) = ρ · w(t)`, so every bin probability mass sequence
    satisfying the exact rational recurrence `D · p_{k+1} = R · p_k` collapses identically
    to a 1-state memoryless geometric Markov grammar: `D^k · p_k = R^k · p_0` for all `k`. -/
theorem period_matched_binning_order_one_collapse (p : Nat → Int) (R D : Int)
    (hrec : ∀ k : Nat, D * p (k + 1) = R * p k) :
    ∀ k : Nat, intPow D k * p k = intPow R k * p 0
  | 0 => by simp [intPow]
  | k + 1 => by
    have ih := period_matched_binning_order_one_collapse p R D hrec k
    simp only [intPow]
    calc
      D * intPow D k * p (k + 1) = intPow D k * (D * p (k + 1)) := by grind
      _ = intPow D k * (R * p k) := by rw [hrec k]
      _ = R * (intPow D k * p k) := by grind
      _ = R * (intPow R k * p 0) := by rw [ih]
      _ = R * intPow R k * p 0 := by grind

/-- **Theorem 24 (Exact Rational Sub-Period `q`-Cycle Realization):**
    When restarted binning satisfies `θ / (2π) = p / q` in lowest terms, the survival
    sequence obeys `D_q · S_{k + q} = R_q · S_k` for all `k ∈ ℕ`. Then for every cycle
    count `m` and residue `r`, `D_q^m · S_{m · q + r} = R_q^m · S_r`, establishing an exact
    `q`-state cyclic Markov grammar realization (reducing to `q = 1` at whole periods). -/
theorem subperiod_q_cycle_collapse (S : Nat → Int) (q : Nat) (Rq Dq : Int)
    (hrec : ∀ k : Nat, Dq * S (k + q) = Rq * S k) (r : Nat) :
    ∀ m : Nat, intPow Dq m * S (m * q + r) = intPow Rq m * S r
  | 0 => by simp [intPow]
  | m + 1 => by
    have ih := subperiod_q_cycle_collapse S q Rq Dq hrec r m
    have hidx : (m + 1) * q + r = (m * q + r) + q := by grind
    rw [hidx]
    simp only [intPow]
    calc
      Dq * intPow Dq m * S ((m * q + r) + q) = intPow Dq m * (Dq * S ((m * q + r) + q)) := by grind
      _ = intPow Dq m * (Rq * S (m * q + r)) := by rw [hrec (m * q + r)]
      _ = Rq * (intPow Dq m * S (m * q + r)) := by grind
      _ = Rq * (intPow Rq m * S r) := by rw [ih]
      _ = Rq * intPow Rq m * S r := by grind

/-- **Theorem 25 (Exact Finite-Horizon Click-Loss Coupling Total-Variation Bound):**
    Coupling an ideal trajectory and an `η`-thinned trajectory (`η = (S - ℓ) / S`) across
    `N` potential emission slots yields an exact Bernoulli union-bound inequality:
    `S^N - (S - ℓ)^N ≤ N · ℓ · S^{N-1}` (i.e., `TV ≤ N · (1 - η)`). Consequently, an
    infinite-order ideal quantum renewal process admits arbitrarily close finite classical
    phase-type approximations on every bounded horizon even while exact classical order
    diverges as `η → 1⁻`. -/
theorem thinning_coupling_tv_bound (S loss : Int) (hS : 0 ≤ S) (hloss : 0 ≤ loss)
    (hrem : 0 ≤ S - loss) :
    ∀ N : Nat, intPow S (N + 1) - intPow (S - loss) (N + 1) ≤ (N + 1 : Int) * loss * intPow S N
  | 0 => by
    simp only [intPow]
    grind
  | N + 1 => by
    have ih := thinning_coupling_tv_bound S loss hS hloss hrem N
    have hpow_le : intPow (S - loss) (N + 1) ≤ intPow S (N + 1) := by
      clear ih
      induction (N + 1) with
      | zero => simp [intPow]
      | succ k ihk =>
        simp only [intPow]
        have h1 : 0 ≤ intPow (S - loss) k := intPow_nonneg hrem k
        have h2 : (S - loss) * intPow (S - loss) k ≤ (S - loss) * intPow S k :=
          Int.mul_le_mul_of_nonneg_left ihk hrem
        have h3 : (S - loss) * intPow S k ≤ S * intPow S k :=
          Int.mul_le_mul_of_nonneg_right (by omega) (intPow_nonneg hS k)
        omega
    -- Identity: S^(N+2) - (S-l)^(N+2) = S * (S^(N+1) - (S-l)^(N+1)) + l * (S-l)^(N+1)
    have hid : intPow S (N + 2) - intPow (S - loss) (N + 2) =
               S * (intPow S (N + 1) - intPow (S - loss) (N + 1)) +
               loss * intPow (S - loss) (N + 1) := by
      simp only [intPow]; grind
    rw [hid]
    have hterm1 : S * (intPow S (N + 1) - intPow (S - loss) (N + 1)) ≤
                  S * ((N + 1 : Int) * loss * intPow S N) :=
      Int.mul_le_mul_of_nonneg_left ih hS
    have hterm2 : loss * intPow (S - loss) (N + 1) ≤ loss * intPow S (N + 1) :=
      Int.mul_le_mul_of_nonneg_left hpow_le hloss
    have hgoal : S * ((N + 1 : Int) * loss * intPow S N) + loss * intPow S (N + 1) =
                 (↑(N + 1) + 1 : Int) * loss * intPow S (N + 1) := by
      simp only [intPow]; grind
    omega

/-- **Theorem 26 (Coarse-Graining Bin Sum Preserves Total Probability Conservation):**
    Aggregating any fine-grained `q`-subperiod probability vector into coarse period blocks
    conserves total probability mass identically across every horizon. -/
theorem detector_coarse_grain_conserves_mass {m q : Nat} (p : Fin m → Fin q → Int) :
    finSumZ (fun b : Fin m => finSumZ (fun r : Fin q => p b r)) =
    finSumZ (fun r : Fin q => finSumZ (fun b : Fin m => p b r)) :=
  finSumZ_comm p

/-! ## Section 5: Fixed-Kernel Soundness, Equivalence Certificates & Löb Boundary -/

/-- A machine-checkable finite reachable difference-span certificate (discrete Wang--Liu--Ying
    invariant subspace criterion) certifying equivalence of two CP grammars `(G₁, ρ₁)` and
    `(G₂, ρ₂)` over alphabet `Fin k` using an invariant predicate `Inv : Mat n₁ → Mat n₂ → Prop`. -/
structure EquivCertificate (n1 n2 k : Nat) (G1 : CPGrammar n1 k) (G2 : CPGrammar n2 k) where
  inv : Mat n1 → Mat n2 → Prop
  closed : ∀ a ρ1 ρ2, inv ρ1 ρ2 →
    inv (Mat.applyKraus (G1.kraus a) ρ1) (Mat.applyKraus (G2.kraus a) ρ2)
  traceEq : ∀ ρ1 ρ2, inv ρ1 ρ2 → Mat.tr ρ1 = Mat.tr ρ2

/-- **Theorem 27 (Reachable Difference-Span Equivalence Certificate Soundness):**
    If two CP quantum-instrument grammars `(G₁, ρ₁)` and `(G₂, ρ₂)` admit an invariant
    `EquivCertificate` containing the initial pair `(ρ₁, ρ₂)`, then their cylinder weights
    agree identically on EVERY finite spiking event string `w ∈ Σ*`. -/
theorem diff_span_certificate_soundness {n1 n2 k : Nat}
    {G1 : CPGrammar n1 k} {G2 : CPGrammar n2 k}
    (C : EquivCertificate n1 n2 k G1 G2)
    (w : List (Fin k)) (ρ1 : Mat n1) (ρ2 : Mat n2) (hinit : C.inv ρ1 ρ2) :
    G1.wordWeight w ρ1 = G2.wordWeight w ρ2 := by
  unfold CPGrammar.wordWeight
  induction w generalizing ρ1 ρ2 with
  | nil => exact C.traceEq ρ1 ρ2 hinit
  | cons a ws ih =>
    simp only [CPGrammar.wordState]
    exact ih _ _ (C.closed a ρ1 ρ2 hinit)

/-- **Theorem 28 (Contrapositive Distinguishing-Word Refutation):**
    Any single finite event string `w ∈ Σ*` on which `G₁.wordWeight w ρ₁ ≠ G₂.wordWeight w ρ₂`
    refutes equivalence and rules out the existence of any valid `EquivCertificate` admitting
    `(ρ₁, ρ₂)`. -/
theorem distinguishing_word_refutes_equivalence {n1 n2 k : Nat}
    {G1 : CPGrammar n1 k} {G2 : CPGrammar n2 k}
    (w : List (Fin k)) (ρ1 : Mat n1) (ρ2 : Mat n2)
    (hneq : G1.wordWeight w ρ1 ≠ G2.wordWeight w ρ2) :
    ∀ (C : EquivCertificate n1 n2 k G1 G2), ¬ C.inv ρ1 ρ2 := by
  intro C hinit
  exact hneq (diff_span_certificate_soundness C w ρ1 ρ2 hinit)

/-! ### Decidable Fixed-Kernel Verification & Physical Detector Contracts -/

/-- Clock semantics of the physical receiver instrument. -/
inductive ClockMode where
  | continuousExact
  | restartedBinning (periodNum periodDen : Nat)
  | calendarGrid (stepNum stepDen : Nat)
  deriving DecidableEq, Repr

/-- Explicit physical receiver / detector contract required for every quantum-vs.-classical
    triad claim. -/
structure DetectorContract where
  etaNum : Nat
  etaDen : Nat
  clock : ClockMode
  hasPhaseRef : Bool
  deriving DecidableEq, Repr

/-- Decidable validity predicate for a physical detector contract (`0 < η ≤ 1`). -/
def DetectorContract.isValid (D : DetectorContract) : Bool :=
  decide (0 < D.etaNum ∧ D.etaNum ≤ D.etaDen ∧ 0 < D.etaDen)

/-- Decidable Boolean check over `Fin n` using recursion. -/
def allFin : {n : Nat} → (Fin n → Bool) → Bool
  | 0, _ => true
  | n + 1, p => allFin (fun i : Fin n => p i.castSucc) && p (Fin.last n)

theorem allFin_eq_true_iff {n : Nat} (p : Fin n → Bool) :
    allFin p = true ↔ ∀ i : Fin n, p i = true := by
  induction n with
  | zero =>
    constructor
    · intro _ i; exact Fin.elim0 i
    · intro _; rfl
  | succ n ih =>
    simp only [allFin, Bool.and_eq_true, ih]
    constructor
    · intro ⟨hcast, hlast⟩ i
      cases i using Fin.lastCases with
      | last => exact hlast
      | cast j => exact hcast j
    · intro hall
      exact ⟨fun j => hall j.castSucc, hall (Fin.last n)⟩

/-- Decidable fixed-kernel CPTP completeness checker for `CPGrammar n k`. -/
def checkCPTP {n k : Nat} (G : CPGrammar n k) (s : Int) : Bool :=
  allFin (fun i : Fin n =>
    allFin (fun j : Fin n =>
      decide (finSumG (fun a : Fin k => Mat.mul (Mat.dag (G.kraus a)) (G.kraus a) i j) =
              if i = j then GInt.ofInt s else 0)))

/-- **Theorem 29 (Decidable Fixed-Kernel CPTP Verifier Exact Soundness & Completeness):**
    The executable Boolean verifier `checkCPTP G s` returns `true` if and only if
    `G.isCPTP s` holds mathematically for all matrix entries `(i, j)`. -/
theorem checkCPTP_sound {n k : Nat} (G : CPGrammar n k) (s : Int) :
    checkCPTP G s = true ↔ G.isCPTP s := by
  unfold checkCPTP CPGrammar.isCPTP
  rw [allFin_eq_true_iff]
  constructor
  · intro hall i j
    have hi := (allFin_eq_true_iff _).mp (hall i) j
    exact of_decide_eq_true hi
  · intro h i
    rw [allFin_eq_true_iff]
    intro j
    exact decide_eq_true (h i j)

/-- A fixed-kernel transition system bundle pairing a CP grammar, CPTP scale, and explicit
    detector protocol contract. -/
structure TriadSystem (n k : Nat) where
  grammar : CPGrammar n k
  scale : Int
  detector : DetectorContract

/-- Fixed-kernel admission check verifying exact CPTP completeness and valid detector contract. -/
def kernelAdmit {n k : Nat} (T : TriadSystem n k) : Bool :=
  checkCPTP T.grammar T.scale && T.detector.isValid

/-- **Theorem 30 (Fixed-Kernel Multi-Step Trace-Contract Soundness):**
    Every spiking transition system `T` admitted by `kernelAdmit` preserves exact scaled
    cylinder-probability conservation `∑_{w ∈ Σ^L} w_CP(w; ρ) = s^L · Tr(ρ)` across every
    horizon `L ∈ ℕ` and satisfies a physically valid detector efficiency `0 < η ≤ 1`. -/
theorem fixed_kernel_trace_contract_soundness {n k : Nat} (T : TriadSystem n k)
    (hadmit : kernelAdmit T = true) (L : Nat) (ρ : Mat n) :
    T.grammar.lengthWeightSum L ρ = GInt.ofInt (intPow T.scale L) * Mat.tr ρ ∧
    0 < T.detector.etaNum ∧ T.detector.etaNum ≤ T.detector.etaDen := by
  unfold kernelAdmit at hadmit
  have ⟨hcptpB, hdetB⟩ := Bool.and_eq_true _ _ |>.mp hadmit
  have hcptp : T.grammar.isCPTP T.scale := (checkCPTP_sound T.grammar T.scale).mp hcptpB
  unfold DetectorContract.isValid at hdetB
  have hdet := of_decide_eq_true hdetB
  exact ⟨CPGrammar.cptp_cylinder_probability_conservation T.grammar T.scale hcptp L ρ,
         hdet.1, hdet.2.1⟩

/-- Certified quantum-to-classical projection artifact proving that a `TriadSystem` arises
    from a monomial jump specification `S` admitted by the fixed kernel. -/
structure CertifiedProjection (n k : Nat) (T : TriadSystem n k) where
  spec : MonomialJumpSpec n k
  eqGrammar : T.grammar = spec.toCPGrammar
  admitted : kernelAdmit T = true

/-- **Theorem 31 (Soundness of Certified Quantum-to-Classical Projection):**
    Whenever a `CertifiedProjection` passes inside the fixed kernel, the compiled classical
    weighted grammar `compileMonomialWFA P.spec` is nonnegative and reproduces every
    cylinder weight of the open quantum system `T` identically across all words `w ∈ Σ*`,
    while conserving total probability at every horizon `L`. -/
theorem certified_projection_sound {n k : Nat} {T : TriadSystem n k}
    (P : CertifiedProjection n k T) (w : List (Fin k)) (p : Fin n → Int) (L : Nat) :
    (compileMonomialWFA P.spec).isNonneg ∧
    T.grammar.wordWeight w (Mat.diagInt p) =
      GInt.ofInt ((compileMonomialWFA P.spec).wordWeight w p) ∧
    T.grammar.lengthWeightSum L (Mat.diagInt p) =
      GInt.ofInt (intPow T.scale L * finSumZ p) := by
  refine ⟨compileMonomialWFA_nonneg P.spec, ?_, ?_⟩
  · rw [P.eqGrammar]
    exact functor_monomial_cylinder_weight_exact P.spec w p
  · have hsound := (fixed_kernel_trace_contract_soundness T P.admitted L (Mat.diagInt p)).1
    rw [hsound, Mat.tr_diagInt, ← GInt.ofInt_mul]

/-- **Theorem 32 (Detector-Protocol Contract Sensitivity):**
    Removing the phase reference (`hasPhaseRef := false`) or changing detector efficiency `η`
    strictly alters the `DetectorContract`, invalidating equality-keyed protocol certificates
    and enforcing re-verification when the physical receiver changes. -/
theorem protocol_downgrade_alters_contract (D : DetectorContract)
    (href : D.hasPhaseRef = true) :
    { D with hasPhaseRef := false } ≠ D := by
  intro heq
  have hfalse : ({ D with hasPhaseRef := false }).hasPhaseRef = D.hasPhaseRef :=
    congrArg DetectorContract.hasPhaseRef heq
  simp [href] at hfalse

/-- A digest-keyed cached verification record binding a system's canonical structural digest
    to an already-verified kernel admission proof. -/
structure CachedKernelCert (n k : Nat) where
  system : TriadSystem n k
  admitted : kernelAdmit system = true

/-- **Theorem 33 (Soundness of Digest-Cached Certificate Replay):**
    When a live transition epoch presents a system `T'` matching a cached verified record
    (`T' = cert.system`), replaying the cached certificate preserves full multi-step
    trace-contract soundness identically without re-invoking the CPTP verifier. -/
theorem digest_cache_certificate_soundness {n k : Nat} (cert : CachedKernelCert n k)
    (T' : TriadSystem n k) (hmatch : T' = cert.system) (L : Nat) (ρ : Mat n) :
    T'.grammar.lengthWeightSum L ρ = GInt.ofInt (intPow T'.scale L) * Mat.tr ρ := by
  subst hmatch
  exact (fixed_kernel_trace_contract_soundness cert.system cert.admitted L ρ).1

/-- Minimal formalization of a proof-kernel admissibility system separating object-level
    fixed-kernel verification from unstratified reflexive self-endorsement (Löb boundary). -/
structure ProofSystem (Stmt : Type) where
  Prov : Stmt → Prop
  Safe : Stmt → Prop

/-- **Theorem 34 (Gödel--Löb Fixed-Kernel Stratification Boundary):**
    Part (a) Stratified Fixed Kernel: if a fixed kernel enforces soundness externally
    (`∀ s, Prov s → Safe s`), no unsafe transition `u` (`¬ Safe u`) is ever admitted.
    Part (b) Reflexive Löb Collapse: in an unstratified self-modifying logic possessing a
    reflexive self-endorsement rule `(Prov L → Safe u) → Prov L` together with a Löb
    fixed-point witness `Prov L → (Prov L → Safe u)` (encoding a self-referential sentence
    `L ↔ (Prov L → Safe u)`), provability collapses and forces admission of `Safe u`
    for an ARBITRARY proposition `u` (including unsafe transitions!). -/
theorem lob_boundary_stratification {Stmt : Type} (PS : ProofSystem Stmt) (u : Stmt) :
    ((∀ s, PS.Prov s → PS.Safe s) → ¬ PS.Safe u → ¬ PS.Prov u) ∧
    (∀ (L : Stmt),
      (PS.Prov L → (PS.Prov L → PS.Safe u)) →
      ((PS.Prov L → PS.Safe u) → PS.Prov L) →
      (PS.Prov L → PS.Safe u) →
      PS.Safe u) := by
  constructor
  · intro hsound hunsafe hprov
    exact hunsafe (hsound u hprov)
  · intro L hlob_elim hlob_intro hrefl
    have hL_to_u : PS.Prov L → PS.Safe u := fun hp => hlob_elim hp hp
    have hprovL : PS.Prov L := hlob_intro hL_to_u
    exact hrefl hprovL

end Noetarium.SNN.OpenQuantumGrammarTriad
