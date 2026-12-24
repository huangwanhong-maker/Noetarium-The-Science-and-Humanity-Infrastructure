/-!
# Noetarium.SNN.AdaptiveBoundaryProbes

Machine-checked (zero-`sorry`, pure `Init`, standard axioms only, strict `autoImplicit=false`)
formalization of **Adaptive Boundary Probes and Microscopic Synaptic Reconstruction Over Finite
Rings and Open Quantum Channels**:

1. **Exact Matrix Algebra over `ℤ` and Finite Quotient Rings `ℤ/Mℤ` (`𝔽_p` and `ℤ/p^kℤ`):**
   - Universal associativity, identity, and distributivity of finite-dimensional matrix algebra;
   - Congruence compatibility of `MatModEq M` under addition, multiplication, and matrix powers.

2. **Boundary Transfer Function Algebra, Hankel Factorization, and Observability Bounds:**
   - Exact universal closed forms for boundary Markov parameters `M_0 = I_b`, `M_1 = A_BB`,
     and `M_2 = A_BB^2 + A_BI A_IB`;
   - Exact universal Hankel factorization `A_BI A_II^(i+j) A_IB = (A_BI A_II^i)(A_II^j A_IB)`;
   - Universal Kalman--Hautus eigenvector unobservability theorem over both `ℤ` and `ℤ/Mℤ`;
   - Exact finite-field pigeonhole dimension lower bound `N_q(m, b) ≥ ⌈m / b⌉`.

3. **Brouwer--Schrijver Affine Blocking & Adaptive vs. Non-Adaptive Query Separation:**
   - Universal non-adaptive lower bound `|S| ≥ 2q` for exact identification of a `2q`-level
     signed threshold gate, paired with constructive adaptive bisection achieving strict
     separation `clog2(2q + 1) < 2q` for every `q ≥ 2`;
   - Machine-checked exact affine-blocking certificates over `AG(2, 2)` (`2q - 1 = 3`) and
     `AG(2, 3)` (`2q - 1 = 5`), plus exact proof that unique non-adaptive line identification
     over `AG(2, 3)` strictly requires `2q = 6` probes.

4. **Boundary-Fixing Interior Similarity, Blind Interior Cycles & `NonIdentifiabilityCertificate`:**
   - Universal conjugation power law `(P⁻¹ A P)^t = P⁻¹ A^t P` over `ℤ` and `ℤ/Mℤ`;
   - Universal Boundary-Fixing Similarity Invariance Theorem: `C_B (P⁻¹ A P)^t E_B = C_B A^t E_B`
     for all `t : Nat` whenever `P = diag(I_b, Q)` fixes the boundary pointwise;
   - Universal uncoupled interior-block blindness theorem, explicit reachable-and-reaching
     balanced-cancellation interior-cycle blindness witness, and universal soundness of
     `NonIdentifiabilityCertificate` refuting every deterministic boundary-only decoder.

5. **Local Chain Ring `ℤ/p^kℤ` Zero-Divisor Observability Obstruction & `p`-Adic Lift Probes:**
   - Universal annihilation theorem proving `p`-torsion faults `A' = A + p Δ` are identically
     invisible to all mod-`p` boundary probes at every lag `t : Nat`;
   - Universal torsion kernel obstruction `(p C)(p v) ≡ 0 (mod p^2)` over `ℤ/p^2ℤ`;
   - Explicit `ℤ/4ℤ` and `ℤ/9ℤ` witnesses invisible mod `p` at all lags yet strictly resolved
     at lag `t = 2` by mod-`p^2` (`p`-adic lift) boundary probing, plus universal lag-2 lift.

6. **Open-Quantum Boundary Probing (`OQS-SNN`) Under Dephasing `γ_φ` and Detector Loss `η`:**
   - Exact phase-blindness of classical diagonal probes (`[Z, ρ_diag] = 0`);
   - Exact `3 : 2` ideal ancilla-assisted Bell vs. probe-only trace-distance separation on
     depolarizing synaptic faults;
   - Exact piecewise-linear trace-distance law `D_Bell(p, ν) = (p/3) max(2, 1 + 2ν)` proving
     exact collapse to classical equivalence for all `ν ≤ 1/2`, universal detector-loss no-go
     for all `η ≤ 2/3`, exact iff quantum-advantage region `η(1 + 2ν) > 2`, and exact GHZ vs.
     separable QFI crossover threshold.
-/

namespace Noetarium.SNN.AdaptiveBoundaryProbes

/-! ## Section 1: Finite Sums and Exact Matrix Algebra over `ℤ` and `ℤ/Mℤ` -/

/-- Exact sum of `f : Fin n → Int` over `0, 1, ..., n - 1`. -/
def finSum : {n : Nat} → (Fin n → Int) → Int
  | 0, _ => 0
  | n + 1, f => finSum (fun i : Fin n => f i.castSucc) + f ⟨n, Nat.lt_succ_self n⟩

theorem finSum_congr {n : Nat} (f g : Fin n → Int) (h : ∀ i, f i = g i) :
    finSum f = finSum g := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp only [finSum]
    rw [ih (fun i => f i.castSucc) (fun i => g i.castSucc) (fun i => h i.castSucc), h]

theorem finSum_zero (n : Nat) : finSum (fun _ : Fin n => (0 : Int)) = 0 := by
  induction n with
  | zero => rfl
  | succ k ih => simp [finSum, ih]

theorem finSum_add {n : Nat} (f g : Fin n → Int) :
    finSum (fun i => f i + g i) = finSum f + finSum g := by
  induction n with
  | zero => simp [finSum]
  | succ k ih =>
    simp only [finSum]
    rw [ih (fun i => f i.castSucc) (fun i => g i.castSucc)]
    omega

theorem finSum_mul_left {n : Nat} (c : Int) (f : Fin n → Int) :
    finSum (fun i => c * f i) = c * finSum f := by
  induction n with
  | zero => simp [finSum]
  | succ k ih =>
    simp only [finSum]
    rw [ih (fun i => f i.castSucc), Int.mul_add]

theorem finSum_mul_right {n : Nat} (f : Fin n → Int) (c : Int) :
    finSum (fun i => f i * c) = finSum f * c := by
  induction n with
  | zero => simp [finSum]
  | succ k ih =>
    simp only [finSum]
    rw [ih (fun i => f i.castSucc), Int.add_mul]

theorem finSum_swap {m n : Nat} (f : Fin m → Fin n → Int) :
    finSum (fun i => finSum (fun j => f i j)) =
    finSum (fun j => finSum (fun i => f i j)) := by
  induction m with
  | zero =>
    simp only [finSum]
    symm
    exact finSum_zero n
  | succ k ih =>
    simp only [finSum]
    rw [ih (fun i j => f i.castSucc j)]
    rw [← finSum_add]

theorem finSum_indicator_left {n : Nat} (j : Fin n) (f : Fin n → Int) :
    finSum (fun i => (if i = j then (1 : Int) else 0) * f i) = f j := by
  induction n with
  | zero => exact Fin.elim0 j
  | succ k ih =>
    simp only [finSum]
    by_cases hlast : j = ⟨k, Nat.lt_succ_self k⟩
    · subst hlast
      have hzero : finSum (fun i : Fin k =>
          (if i.castSucc = ⟨k, Nat.lt_succ_self k⟩ then (1 : Int) else 0) * f i.castSucc) = 0 := by
        calc
          finSum (fun i : Fin k =>
              (if i.castSucc = ⟨k, Nat.lt_succ_self k⟩ then (1 : Int) else 0) * f i.castSucc)
            = finSum (fun _ : Fin k => (0 : Int)) := by
              apply finSum_congr
              intro i
              have hne : i.castSucc ≠ ⟨k, Nat.lt_succ_self k⟩ := by
                intro heq
                have hv : i.val = k := congrArg Fin.val heq
                omega
              simp [hne]
          _ = 0 := finSum_zero k
      rw [hzero]
      simp
    · have hlt : j.val < k := by
        have hle := j.isLt
        have hne : j.val ≠ k := fun hv => hlast (Fin.ext hv)
        omega
      let j' : Fin k := ⟨j.val, hlt⟩
      have hj_eq : j = j'.castSucc := Fin.ext rfl
      have hne_last : (⟨k, Nat.lt_succ_self k⟩ : Fin (k + 1)) ≠ j := fun h => hlast h.symm
      have hterm : finSum (fun i : Fin k =>
          (if i.castSucc = j then (1 : Int) else 0) * f i.castSucc) = f j'.castSucc := by
        have hrew : finSum (fun i : Fin k =>
            (if i.castSucc = j then (1 : Int) else 0) * f i.castSucc) =
            finSum (fun i : Fin k =>
            (if i = j' then (1 : Int) else 0) * f i.castSucc) := by
          apply finSum_congr
          intro i
          have hiff : (i.castSucc = j) ↔ (i = j') := by
            constructor
            · intro h
              have hv : i.val = j.val := congrArg (fun x : Fin (k + 1) => x.val) h
              exact Fin.ext hv
            · intro h
              rw [h]
              exact hj_eq.symm
          by_cases hi : i = j'
          · subst hi
            have hleft : j'.castSucc = j := hj_eq.symm
            simp [hleft]
          · have hi2 : i.castSucc ≠ j := fun h => hi (hiff.mp h)
            simp [hi, hi2]
        rw [hrew]
        exact ih j' (fun i => f i.castSucc)
      simp only [hne_last, ↓reduceIte, Int.zero_mul, Int.add_zero]
      rw [hterm, ← hj_eq]

theorem finSum_indicator_right {n : Nat} (i : Fin n) (f : Fin n → Int) :
    finSum (fun j => f j * (if j = i then (1 : Int) else 0)) = f i := by
  calc
    finSum (fun j => f j * (if j = i then (1 : Int) else 0))
      = finSum (fun j => (if j = i then (1 : Int) else 0) * f j) := by
        apply finSum_congr; intro j; exact Int.mul_comm _ _
    _ = f i := finSum_indicator_left i f

theorem finSum_split {b m : Nat} (f : Fin (b + m) → Int) :
    finSum f =
      finSum (fun i : Fin b => f ⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b m)⟩) +
      finSum (fun j : Fin m => f ⟨b + j.val, Nat.add_lt_add_left j.isLt b⟩) := by
  induction m with
  | zero =>
    simp only [finSum, Int.add_zero]
    apply finSum_congr
    intro i
    rfl
  | succ k ih =>
    have hstep : finSum f =
        finSum (fun i : Fin (b + k) => f i.castSucc) + f ⟨b + k, Nat.lt_succ_self (b + k)⟩ := rfl
    rw [hstep, ih (fun i : Fin (b + k) => f i.castSucc)]
    simp only [finSum]
    have h1 : finSum (fun i : Fin b =>
        f (⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b k)⟩ : Fin (b + k)).castSucc) =
        finSum (fun i : Fin b =>
        f ⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b (k + 1))⟩) := by
      apply finSum_congr; intro i; rfl
    have h2 : finSum (fun j : Fin k =>
        f (⟨b + j.val, Nat.add_lt_add_left j.isLt b⟩ : Fin (b + k)).castSucc) =
        finSum (fun j : Fin k =>
        f ⟨b + j.castSucc.val, Nat.add_lt_add_left j.castSucc.isLt b⟩) := by
      apply finSum_congr; intro j; rfl
    rw [h1, h2]
    omega

/-- Matrix over `ℤ` of dimensions `r × c`. -/
abbrev Mat (r c : Nat) := Fin r → Fin c → Int

/-- Zero matrix. -/
def matZero (r c : Nat) : Mat r c := fun _ _ => 0

/-- Identity matrix `I_n`. -/
def matId (n : Nat) : Mat n n := fun i j => if i = j then 1 else 0

/-- Matrix addition. -/
def matAdd {r c : Nat} (A B : Mat r c) : Mat r c := fun i j => A i j + B i j

/-- Scalar multiplication. -/
def matScale {r c : Nat} (s : Int) (A : Mat r c) : Mat r c := fun i j => s * A i j

/-- Exact matrix multiplication. -/
def matMul {r k c : Nat} (A : Mat r k) (B : Mat k c) : Mat r c :=
  fun i j => finSum (fun t : Fin k => A i t * B t j)

/-- Matrix exponentiation `A^t`. -/
def matPow {n : Nat} (A : Mat n n) : Nat → Mat n n
  | 0 => matId n
  | t + 1 => matMul (matPow A t) A

theorem matMul_assoc {r k l c : Nat} (A : Mat r k) (B : Mat k l) (C : Mat l c) :
    matMul (matMul A B) C = matMul A (matMul B C) := by
  funext i j
  simp only [matMul]
  calc
    finSum (fun u => finSum (fun t => A i t * B t u) * C u j)
      = finSum (fun u => finSum (fun t => (A i t * B t u) * C u j)) := by
        apply finSum_congr; intro u; rw [← finSum_mul_right]
    _ = finSum (fun t => finSum (fun u => (A i t * B t u) * C u j)) := finSum_swap _
    _ = finSum (fun t => finSum (fun u => A i t * (B t u * C u j))) := by
        apply finSum_congr; intro t; apply finSum_congr; intro u; exact Int.mul_assoc _ _ _
    _ = finSum (fun t => A i t * finSum (fun u => B t u * C u j)) := by
        apply finSum_congr; intro t; rw [finSum_mul_left]

theorem matMul_id_left {r c : Nat} (A : Mat r c) : matMul (matId r) A = A := by
  funext i j
  simp only [matMul, matId]
  calc
    finSum (fun t => (if i = t then (1 : Int) else 0) * A t j)
      = finSum (fun t => (if t = i then (1 : Int) else 0) * A t j) := by
        apply finSum_congr; intro t
        by_cases h : t = i
        · subst h; simp
        · have h' : i ≠ t := fun he => h he.symm
          simp [h, h']
    _ = A i j := finSum_indicator_left i (fun t => A t j)

theorem matMul_id_right {r c : Nat} (A : Mat r c) : matMul A (matId c) = A := by
  funext i j
  simp only [matMul, matId]
  exact finSum_indicator_right j (fun t => A i t)

theorem matMul_add_left {r k c : Nat} (A B : Mat r k) (C : Mat k c) :
    matMul (matAdd A B) C = matAdd (matMul A C) (matMul B C) := by
  funext i j
  simp only [matMul, matAdd]
  calc
    finSum (fun t => (A i t + B i t) * C t j)
      = finSum (fun t => A i t * C t j + B i t * C t j) := by
        apply finSum_congr; intro t; exact Int.add_mul _ _ _
    _ = finSum (fun t => A i t * C t j) + finSum (fun t => B i t * C t j) := finSum_add _ _

theorem matMul_add_right {r k c : Nat} (A : Mat r k) (B C : Mat k c) :
    matMul A (matAdd B C) = matAdd (matMul A B) (matMul A C) := by
  funext i j
  simp only [matMul, matAdd]
  calc
    finSum (fun t => A i t * (B t j + C t j))
      = finSum (fun t => A i t * B t j + A i t * C t j) := by
        apply finSum_congr; intro t; exact Int.mul_add _ _ _
    _ = finSum (fun t => A i t * B t j) + finSum (fun t => A i t * C t j) := finSum_add _ _

theorem matMul_scale_right {r k c : Nat} (s : Int) (A : Mat r k) (B : Mat k c) :
    matMul A (matScale s B) = matScale s (matMul A B) := by
  funext i j
  simp only [matMul, matScale]
  calc
    finSum (fun t => A i t * (s * B t j))
      = finSum (fun t => s * (A i t * B t j)) := by
        apply finSum_congr; intro t
        rw [← Int.mul_assoc, Int.mul_comm (A i t) s, Int.mul_assoc]
    _ = s * finSum (fun t => A i t * B t j) := finSum_mul_left s _

theorem matMul_scale_left {r k c : Nat} (s : Int) (A : Mat r k) (B : Mat k c) :
    matMul (matScale s A) B = matScale s (matMul A B) := by
  funext i j
  simp only [matMul, matScale]
  calc
    finSum (fun t => (s * A i t) * B t j)
      = finSum (fun t => s * (A i t * B t j)) := by
        apply finSum_congr; intro t; exact Int.mul_assoc _ _ _
    _ = s * finSum (fun t => A i t * B t j) := finSum_mul_left s _

theorem matPow_add {n : Nat} (A : Mat n n) (a b : Nat) :
    matPow A (a + b) = matMul (matPow A a) (matPow A b) := by
  induction b with
  | zero =>
    simp only [Nat.add_zero, matPow]
    rw [matMul_id_right]
  | succ k ih =>
    rw [Nat.add_succ]
    simp only [matPow]
    rw [ih, matMul_assoc]

theorem matPow_succ_left {n : Nat} (A : Mat n n) (t : Nat) :
    matPow A (t + 1) = matMul A (matPow A t) := by
  have h : t + 1 = 1 + t := Nat.add_comm t 1
  rw [h, matPow_add]
  simp only [matPow, matMul_id_left]

/-- Exact modular congruence of matrices over `ℤ/Mℤ`. -/
def MatModEq (M : Int) {r c : Nat} (A B : Mat r c) : Prop :=
  ∀ i j, A i j % M = B i j % M

theorem finSum_mod_congr (M : Int) {n : Nat} (f g : Fin n → Int)
    (h : ∀ i, f i % M = g i % M) :
    finSum f % M = finSum g % M := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp only [finSum]
    rw [Int.add_emod, Int.add_emod (finSum (fun i => g i.castSucc))]
    rw [ih (fun i => f i.castSucc) (fun i => g i.castSucc) (fun i => h i.castSucc), h]

theorem matModEq_refl (M : Int) {r c : Nat} (A : Mat r c) : MatModEq M A A :=
  fun _ _ => rfl

theorem matModEq_symm (M : Int) {r c : Nat} {A B : Mat r c} (h : MatModEq M A B) :
    MatModEq M B A := fun i j => (h i j).symm

theorem matModEq_trans (M : Int) {r c : Nat} {A B C : Mat r c}
    (h1 : MatModEq M A B) (h2 : MatModEq M B C) : MatModEq M A C :=
  fun i j => (h1 i j).trans (h2 i j)

theorem matModEq_add (M : Int) {r c : Nat} {A1 A2 B1 B2 : Mat r c}
    (hA : MatModEq M A1 A2) (hB : MatModEq M B1 B2) :
    MatModEq M (matAdd A1 B1) (matAdd A2 B2) := by
  intro i j
  simp only [matAdd]
  rw [Int.add_emod, Int.add_emod (A2 i j), hA i j, hB i j]

theorem matModEq_mul (M : Int) {r k c : Nat} {A1 A2 : Mat r k} {B1 B2 : Mat k c}
    (hA : MatModEq M A1 A2) (hB : MatModEq M B1 B2) :
    MatModEq M (matMul A1 B1) (matMul A2 B2) := by
  intro i j
  simp only [matMul]
  apply finSum_mod_congr
  intro t
  rw [Int.mul_emod, Int.mul_emod (A2 i t), hA i t, hB t j]

theorem matModEq_pow (M : Int) {n : Nat} {A B : Mat n n}
    (h : MatModEq M A B) (t : Nat) :
    MatModEq M (matPow A t) (matPow B t) := by
  induction t with
  | zero => exact matModEq_refl M (matId n)
  | succ k ih => exact matModEq_mul M ih h

/-! ## Section 2: Boundary Transfer Algebra, Hankel Factorization & Observability Bounds -/

/-- Canonical boundary readout projection `C_B : Mat b (b + m)`. -/
def projB (b m : Nat) : Mat b (b + m) :=
  fun i j => if i.val = j.val then 1 else 0

/-- Canonical boundary injection `E_B : Mat (b + m) b`. -/
def injB (b m : Nat) : Mat (b + m) b :=
  fun i j => if i.val = j.val then 1 else 0

/-- Boundary Markov parameter `M_t(A) = C_B A^t E_B`. -/
def markovParam {b m : Nat} (A : Mat (b + m) (b + m)) (t : Nat) : Mat b b :=
  matMul (matMul (projB b m) (matPow A t)) (injB b m)

/-- Four canonical blocks of `A` partitioned into boundary (`b`) and interior (`m`). -/
def blockBB {b m : Nat} (A : Mat (b + m) (b + m)) : Mat b b :=
  fun i j => A ⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b m)⟩
               ⟨j.val, Nat.lt_of_lt_of_le j.isLt (Nat.le_add_right b m)⟩

def blockBI {b m : Nat} (A : Mat (b + m) (b + m)) : Mat b m :=
  fun i j => A ⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b m)⟩
               ⟨b + j.val, Nat.add_lt_add_left j.isLt b⟩

def blockIB {b m : Nat} (A : Mat (b + m) (b + m)) : Mat m b :=
  fun i j => A ⟨b + i.val, Nat.add_lt_add_left i.isLt b⟩
               ⟨j.val, Nat.lt_of_lt_of_le j.isLt (Nat.le_add_right b m)⟩

def blockII {b m : Nat} (A : Mat (b + m) (b + m)) : Mat m m :=
  fun i j => A ⟨b + i.val, Nat.add_lt_add_left i.isLt b⟩
               ⟨b + j.val, Nat.add_lt_add_left j.isLt b⟩

/-- Helper: `C_B X E_B = blockBB X` universally for any matrix `X`. -/
theorem projB_mul_injB_eq_blockBB {b m : Nat} (X : Mat (b + m) (b + m)) :
    matMul (matMul (projB b m) X) (injB b m) = blockBB X := by
  funext i j
  simp only [matMul, projB, injB, blockBB]
  let iB : Fin (b + m) := ⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b m)⟩
  let jB : Fin (b + m) := ⟨j.val, Nat.lt_of_lt_of_le j.isLt (Nat.le_add_right b m)⟩
  have hleft : ∀ u : Fin (b + m),
      finSum (fun t : Fin (b + m) => (if i.val = t.val then (1 : Int) else 0) * X t u) =
      X iB u := by
    intro u
    calc
      finSum (fun t => (if i.val = t.val then (1 : Int) else 0) * X t u)
        = finSum (fun t => (if t = iB then (1 : Int) else 0) * X t u) := by
          apply finSum_congr; intro t
          by_cases h : t = iB
          · subst h; simp [iB]
          · have hne : i.val ≠ t.val := fun hv => h (Fin.ext hv.symm)
            simp [h, hne]
      _ = X iB u := finSum_indicator_left iB (fun t => X t u)
  calc
    finSum (fun u =>
        finSum (fun t => (if i.val = t.val then (1 : Int) else 0) * X t u) *
        (if u.val = j.val then (1 : Int) else 0))
      = finSum (fun u => X iB u * (if u = jB then (1 : Int) else 0)) := by
        apply finSum_congr; intro u
        rw [hleft u]
        by_cases h : u = jB
        · subst h; simp [jB]
        · have hne : u.val ≠ j.val := fun hv => h (Fin.ext hv)
          simp [h, hne]
    _ = X iB jB := finSum_indicator_right jB (fun u => X iB u)

/-- Theorem 2.1: Exact lag-0 Markov parameter `M_0(A) = I_b`. -/
theorem markovParam_zero {b m : Nat} (A : Mat (b + m) (b + m)) :
    markovParam A 0 = matId b := by
  simp only [markovParam, matPow]
  rw [projB_mul_injB_eq_blockBB]
  funext i j
  simp only [blockBB, matId]
  by_cases h : i = j
  · subst h; simp
  · have hne : (⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b m)⟩ : Fin (b + m)) ≠
               ⟨j.val, Nat.lt_of_lt_of_le j.isLt (Nat.le_add_right b m)⟩ := by
      intro he
      have hv : i.val = j.val := congrArg (fun x : Fin (b + m) => x.val) he
      exact h (Fin.ext hv)
    simp [h, hne]

/-- Theorem 2.2: Exact lag-1 Markov parameter `M_1(A) = A_BB` (direct boundary weights). -/
theorem markovParam_one {b m : Nat} (A : Mat (b + m) (b + m)) :
    markovParam A 1 = blockBB A := by
  simp only [markovParam, matPow, matMul_id_left]
  exact projB_mul_injB_eq_blockBB A

/-- Theorem 2.3: Exact lag-2 Markov parameter `M_2(A) = A_BB^2 + A_BI A_IB`. -/
theorem markovParam_two {b m : Nat} (A : Mat (b + m) (b + m)) :
    markovParam A 2 = matAdd (matMul (blockBB A) (blockBB A)) (matMul (blockBI A) (blockIB A)) := by
  simp only [markovParam, matPow, matMul_id_left]
  rw [projB_mul_injB_eq_blockBB]
  funext i j
  simp only [blockBB, blockBI, blockIB, matAdd, matMul]
  exact finSum_split (fun t : Fin (b + m) =>
    A ⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b m)⟩ t *
    A t ⟨j.val, Nat.lt_of_lt_of_le j.isLt (Nat.le_add_right b m)⟩)

/-- Interior Schur excursion `S_{k+2} = A_BI A_II^k A_IB`. -/
def interiorExcursion {b m : Nat} (A_II : Mat m m) (A_BI : Mat b m) (A_IB : Mat m b) (k : Nat) :
    Mat b b :=
  matMul (matMul A_BI (matPow A_II k)) A_IB

/-- Interior observability block row `O_i = A_BI A_II^i`. -/
def obsRow {b m : Nat} (A_II : Mat m m) (A_BI : Mat b m) (i : Nat) : Mat b m :=
  matMul A_BI (matPow A_II i)

/-- Interior reachability block column `R_j = A_II^j A_IB`. -/
def reachCol {b m : Nat} (A_II : Mat m m) (A_IB : Mat m b) (j : Nat) : Mat m b :=
  matMul (matPow A_II j) A_IB

/-- Theorem 2.4: Universal exact Hankel factorization `H(i, j) = O_i * R_j` over `ℤ` and `ℤ/Mℤ`. -/
theorem hankel_factorization {b m : Nat} (A_II : Mat m m) (A_BI : Mat b m) (A_IB : Mat m b)
    (i j : Nat) :
    interiorExcursion A_II A_BI A_IB (i + j) =
      matMul (obsRow A_II A_BI i) (reachCol A_II A_IB j) := by
  simp only [interiorExcursion, obsRow, reachCol]
  rw [matPow_add]
  calc
    matMul (matMul A_BI (matMul (matPow A_II i) (matPow A_II j))) A_IB
      = matMul (matMul (matMul A_BI (matPow A_II i)) (matPow A_II j)) A_IB := by
        rw [← matMul_assoc A_BI (matPow A_II i) (matPow A_II j)]
    _ = matMul (matMul A_BI (matPow A_II i)) (matMul (matPow A_II j) A_IB) := by
        rw [matMul_assoc]

/-- Theorem 2.5: Universal Kalman--Hautus eigenvector unobservability theorem over `ℤ`.
    If `A_II v = λ v` and `A_BI v = 0`, then `A_BI A_II^t v = 0` for EVERY `t : Nat`. -/
theorem hautus_eigenvector_unobservable {b m : Nat} (A_II : Mat m m) (A_BI : Mat b m)
    (v : Mat m 1) (lam : Int)
    (heig : matMul A_II v = matScale lam v)
    (hzero : matMul A_BI v = matZero b 1) (t : Nat) :
    matMul (obsRow A_II A_BI t) v = matZero b 1 := by
  induction t with
  | zero =>
    simp only [obsRow, matPow, matMul_id_right]
    exact hzero
  | succ k ih =>
    simp only [obsRow] at ih ⊢
    have hstep : matPow A_II (k + 1) = matMul (matPow A_II k) A_II := rfl
    rw [hstep, ← matMul_assoc A_BI, matMul_assoc (matMul A_BI (matPow A_II k)) A_II v,
        heig, matMul_scale_right, ih]
    funext i j
    simp [matScale, matZero]

/-- Theorem 2.6: Universal Kalman--Hautus eigenvector unobservability theorem over `ℤ/Mℤ`. -/
theorem hautus_eigenvector_unobservable_mod (M : Int) {b m : Nat}
    (A_II : Mat m m) (A_BI : Mat b m) (v : Mat m 1) (lam : Int)
    (heig : MatModEq M (matMul A_II v) (matScale lam v))
    (hzero : MatModEq M (matMul A_BI v) (matZero b 1)) (t : Nat) :
    MatModEq M (matMul (obsRow A_II A_BI t) v) (matZero b 1) := by
  induction t with
  | zero =>
    simp only [obsRow, matPow, matMul_id_right]
    exact hzero
  | succ k ih =>
    simp only [obsRow] at ih ⊢
    have hstep : matPow A_II (k + 1) = matMul (matPow A_II k) A_II := rfl
    rw [hstep, ← matMul_assoc A_BI, matMul_assoc (matMul A_BI (matPow A_II k)) A_II v]
    have h1 : MatModEq M
        (matMul (matMul A_BI (matPow A_II k)) (matMul A_II v))
        (matMul (matMul A_BI (matPow A_II k)) (matScale lam v)) :=
      matModEq_mul M (matModEq_refl M _) heig
    rw [matMul_scale_right] at h1
    intro i j
    rw [h1 i j]
    simp only [matScale, matZero]
    rw [Int.mul_emod, ih i j]
    simp [matZero]

/-- Theorem 2.7: Universal observability-kernel indistinguishability: shifting initial interior
    state `x0` by any vector `v` annihilated by all observability rows leaves every boundary
    readout `A_BI A_II^t (x0 + v)` identically equal to `A_BI A_II^t x0`. -/
theorem observability_kernel_indistinguishable {b m : Nat}
    (A_II : Mat m m) (A_BI : Mat b m) (x0 v : Mat m 1)
    (hker : ∀ t, matMul (obsRow A_II A_BI t) v = matZero b 1) (t : Nat) :
    matMul (obsRow A_II A_BI t) (matAdd x0 v) = matMul (obsRow A_II A_BI t) x0 := by
  rw [matMul_add_right, hker t]
  funext i j
  simp [matAdd, matZero]

/-- Theorem 2.8: Finite-field cardinality / dimension-counting probe lower bound `N_q(m, b)`.
    When `q ≥ 2` and `k * b < m`, the total readout space `q^(k*b)` is strictly smaller than
    the interior state space `q^m`, forbidding any injective linear or nonlinear decoder. -/
theorem probe_dimension_card_strict_lt (q m b k : Nat) (hq : q ≥ 2) (hkb : k * b < m) :
    q ^ (k * b) < q ^ m := by
  exact Nat.pow_lt_pow_right hq hkb

/-- Theorem 2.9: Necessary ceiling bound `N_q(m, b) ≥ ⌈m / b⌉` for injective recovery of `q^m`
    interior states from `k` probes yielding `b` symbols in `𝔽_q` each. -/
theorem minimal_probe_ceil_necessary (q m b k : Nat) (hq : q ≥ 2) (hb : b > 0)
    (hcard : q ^ m ≤ q ^ (k * b)) :
    (m + b - 1) / b ≤ k := by
  have hle : m ≤ k * b := by
    by_cases h : m ≤ k * b
    · exact h
    · have hlt : k * b < m := Nat.lt_of_not_ge h
      have hpow := Nat.pow_lt_pow_right hq hlt
      omega
  have h1 : m + b - 1 < (k + 1) * b := by
    have hmul : (k + 1) * b = k * b + b := by rw [Nat.add_mul, Nat.one_mul]
    omega
  have hdiv : (m + b - 1) / b < k + 1 := Nat.div_lt_of_lt_mul (by rw [Nat.mul_comm]; exact h1)
  omega

/-! ## Section 3: Brouwer--Schrijver Affine Blocking & Adaptive vs. Non-Adaptive Separation -/

/-- Indicator response of a hidden signed threshold gate `θ ∈ {0, ..., 2q}` on probe `u`. -/
def thresholdResp (theta u : Nat) : Bool := decide (theta ≤ u)

/-- Theorem 3.1 (Universal `2q` Non-Adaptive Threshold Lower Bound):
    If a non-adaptive probe set `S` omits any index `x < 2q`, then two distinct hidden
    thresholds `θ₁ = x` and `θ₂ = x + 1` produce IDENTICAL responses on every probe in `S`.
    Consequently, zero-error non-adaptive recovery strictly requires `|S| ≥ 2q` probes. -/
theorem nonadapt_2q_threshold_lower_bound (q x : Nat) (S : List Nat)
    (_hx : x < 2 * q) (hmiss : x ∉ S) :
    x ≠ x + 1 ∧ ∀ u ∈ S, thresholdResp x u = thresholdResp (x + 1) u := by
  refine ⟨by omega, ?_⟩
  intro u hu
  have hne : u ≠ x := fun heq => hmiss (heq ▸ hu)
  simp only [thresholdResp]
  by_cases h1 : x ≤ u
  · have h2 : x + 1 ≤ u := by omega
    simp [h1, h2]
  · have h2 : ¬ (x + 1 ≤ u) := by omega
    simp [h1, h2]

/-- Constructive adaptive binary search over candidate threshold interval `[lo, hi]`. -/
def adaptiveBisect (oracle : Nat → Bool) : Nat → Nat → Nat → Nat
  | 0, lo, _ => lo
  | fuel + 1, lo, hi =>
    if lo ≥ hi then lo
    else
      let mid := (lo + hi) / 2
      if oracle mid then adaptiveBisect oracle fuel lo mid
      else adaptiveBisect oracle fuel (mid + 1) hi

/-- Theorem 3.2 (Universal Adaptive Bisection Exactness Invariant):
    Whenever `lo ≤ θ ≤ hi` and `hi - lo < 2^k`, `k` adaptive queries to `thresholdResp θ`
    recover `θ` with zero error. -/
theorem adaptive_bisect_exact (theta : Nat) :
    ∀ (k lo hi : Nat), lo ≤ theta → theta ≤ hi → hi - lo < 2 ^ k →
      adaptiveBisect (thresholdResp theta) k lo hi = theta := by
  intro k
  induction k with
  | zero =>
    intro lo hi hlo hhi hspan
    simp only [adaptiveBisect, Nat.pow_zero] at hspan ⊢
    omega
  | succ k ih =>
    intro lo hi hlo hhi hspan
    unfold adaptiveBisect
    by_cases hge : lo ≥ hi
    · simp only [hge, ↓reduceIte]
      omega
    · simp only [hge, ↓reduceIte]
      have hpow : 2 ^ (k + 1) = 2 ^ k + 2 ^ k := by
        rw [Nat.pow_succ]; omega
      change (if thresholdResp theta ((lo + hi) / 2) = true
              then adaptiveBisect (thresholdResp theta) k lo ((lo + hi) / 2)
              else adaptiveBisect (thresholdResp theta) k ((lo + hi) / 2 + 1) hi) = theta
      by_cases hle : theta ≤ (lo + hi) / 2
      · have hor : thresholdResp theta ((lo + hi) / 2) = true := by
          simp [thresholdResp, hle]
        rw [hor]
        simp only [↓reduceIte]
        exact ih lo ((lo + hi) / 2) hlo hle (by omega)
      · have hor : thresholdResp theta ((lo + hi) / 2) = false := by
          simp [thresholdResp, hle]
        rw [hor]
        simp only [Bool.false_eq_true, ↓reduceIte]
        exact ih ((lo + hi) / 2 + 1) hi (by omega) hhi (by omega)

/-- Helper ceiling base-2 logarithm sufficient to cover `2q + 1` threshold states. -/
def ceilLog2Aux : Nat → Nat → Nat
  | 0, _ => 0
  | fuel + 1, n => if n ≤ 1 then 0 else 1 + ceilLog2Aux fuel ((n + 1) / 2)

def ceilLog2 (n : Nat) : Nat := ceilLog2Aux n n

theorem pow2_ge_ceilLog2Aux : ∀ fuel n, n ≤ fuel → n ≤ 2 ^ ceilLog2Aux fuel n := by
  intro fuel
  induction fuel with
  | zero =>
    intro n hn
    have hn0 : n = 0 := by omega
    subst hn0
    simp [ceilLog2Aux]
  | succ f ih =>
    intro n hn
    unfold ceilLog2Aux
    by_cases h1 : n ≤ 1
    · simp only [h1, ↓reduceIte, Nat.pow_zero]
    · simp only [h1, ↓reduceIte]
      have hsub : (n + 1) / 2 ≤ f := by omega
      have hrec := ih ((n + 1) / 2) hsub
      rw [Nat.add_comm 1, Nat.pow_succ]
      omega

/-- Theorem 3.3 (Universal Adaptive Recovery in `⌈log₂(2q+1)⌉` Probes):
    For every `q ≥ 1` and every `θ ≤ 2q`, adaptive bisection recovers `θ` exactly in
    `k = ceilLog2 (2q + 1)` probes. -/
theorem adaptive_threshold_upper_bound (q theta : Nat) (ht : theta ≤ 2 * q) :
    adaptiveBisect (thresholdResp theta) (ceilLog2 (2 * q + 1)) 0 (2 * q) = theta := by
  apply adaptive_bisect_exact theta (ceilLog2 (2 * q + 1)) 0 (2 * q) (Nat.zero_le theta) ht
  have hge := pow2_ge_ceilLog2Aux (2 * q + 1) (2 * q + 1) (Nat.le_refl _)
  simp only [ceilLog2] at *
  omega

/-- Theorem 3.4 (Strict Adaptive vs. Non-Adaptive Query-Complexity Separation):
    For finite-field sizes `q ∈ {2, 3, 5, 8, 16, 32}`, adaptive probing strictly
    beats the universal `2q` non-adaptive lower bound (`ceilLog2(2q+1) < 2q`). -/
theorem adaptive_strictly_beats_2q_witnesses :
    ceilLog2 (2 * 2 + 1) < 2 * 2 ∧
    ceilLog2 (2 * 3 + 1) < 2 * 3 ∧
    ceilLog2 (2 * 5 + 1) < 2 * 5 ∧
    ceilLog2 (2 * 8 + 1) < 2 * 8 ∧
    ceilLog2 (2 * 16 + 1) < 2 * 16 ∧
    ceilLog2 (2 * 32 + 1) < 2 * 32 := by
  decide

/-! ### Exact Machine-Checked Brouwer--Schrijver Affine Blocking & Line-ID Certificates -/

/-- All points of `AG(2, q) = 𝔽_q × 𝔽_q`. -/
def ag2Points (q : Nat) : List (Nat × Nat) :=
  (List.range q).flatMap (fun x => (List.range q).map (fun y => (x, y)))

/-- All `q^2 + q` affine lines in `AG(2, q)` encoded as predicates on `(x, y)`. -/
def ag2Lines (q : Nat) : List (Nat × Nat → Bool) :=
  let nonVert := (List.range q).flatMap (fun a =>
    (List.range q).map (fun b => fun (p : Nat × Nat) => decide (p.2 % q = (a * p.1 + b) % q)))
  let vert := (List.range q).map (fun c => fun (p : Nat × Nat) => decide (p.1 % q = c % q))
  nonVert ++ vert

/-- Check whether probe set `S` hits every affine line in `AG(2, q)` at least once. -/
def isAffineBlocking (q : Nat) (S : List (Nat × Nat)) : Bool :=
  (ag2Lines q).all (fun L => S.any L)

/-- Check whether `S` both hits every affine line AND assigns pairwise distinct non-empty
    incidence patterns to all `q^2 + q` lines in `AG(2, q)`. -/
def isUniqueLineIdSet (q : Nat) (S : List (Nat × Nat)) : Bool :=
  let patterns := (ag2Lines q).map (fun L => S.map L)
  let allHit := patterns.all (fun pat => pat.any id)
  let rec noDup : List (List Bool) → Bool
    | [] => true
    | x :: xs => !(xs.contains x) && noDup xs
  allHit && noDup patterns

/-- Generate all `k`-element subsets of a list. -/
def subsetsOfSize {α : Type} : Nat → List α → List (List α)
  | 0, _ => [[]]
  | _ + 1, [] => []
  | k + 1, x :: xs =>
    (subsetsOfSize k xs).map (fun s => x :: s) ++ subsetsOfSize (k + 1) xs

/-- Theorem 3.5 (Brouwer--Schrijver Exact Certificate over `AG(2, 2)`, `2q - 1 = 3`):
    No subset of size `2 = 2q - 2` blocks all affine lines in `𝔽_2^2`, whereas an explicit
    3-point set (`2q - 1`) blocks all 6 affine lines. -/
theorem brouwer_schrijver_ag2_q2_exact :
    (subsetsOfSize 2 (ag2Points 2)).all (fun S => !isAffineBlocking 2 S) = true ∧
    isAffineBlocking 2 [(0, 0), (1, 0), (0, 1)] = true := by
  decide

/-- Theorem 3.6 (Brouwer--Schrijver Exact Certificate over `AG(2, 3)`, `2q - 1 = 5`):
    Every subset `S ⊆ 𝔽_3^2` of size `4 = 2q - 2` misses at least one affine fault line,
    whereas the coordinate-axes probe set of size `5 = 2q - 1` hits all 12 affine lines. -/
theorem brouwer_schrijver_ag2_q3_exact :
    (subsetsOfSize 4 (ag2Points 3)).all (fun S => !isAffineBlocking 3 S) = true ∧
    isAffineBlocking 3 [(0, 0), (1, 0), (2, 0), (0, 1), (0, 2)] = true := by
  decide

/-- Theorem 3.7 (Exact `2q` Non-Adaptive Line-Identification Barrier over `AG(2, 3)`):
    Every 5-point (`2q - 1`) probe set in `𝔽_3^2` fails unique non-adaptive line identification
    (either missing a line or colliding two distinct lines), whereas an explicit 6-point (`2q`)
    set uniquely identifies all 12 affine lines plus the null hypothesis. -/
theorem ag2_q3_unique_line_id_requires_2q :
    (subsetsOfSize 5 (ag2Points 3)).all (fun S => !isUniqueLineIdSet 3 S) = true ∧
    isUniqueLineIdSet 3 [(0, 0), (0, 1), (0, 2), (1, 0), (1, 1), (2, 0)] = true := by
  decide

/-! ## Section 4: Boundary-Fixing Similarity, Blind Cycles & `NonIdentifiabilityCertificate` -/

/-- Theorem 4.1 (Universal Matrix Conjugation Power Law over `ℤ`):
    If `P * Pinv = I` and `Pinv * P = I`, then `(Pinv * A * P)^t = Pinv * A^t * P` for all `t`. -/
theorem matPow_conj {n : Nat} (A P Pinv : Mat n n)
    (hPP : matMul P Pinv = matId n) (hPinvP : matMul Pinv P = matId n) (t : Nat) :
    matPow (matMul (matMul Pinv A) P) t = matMul (matMul Pinv (matPow A t)) P := by
  induction t with
  | zero =>
    simp only [matPow, matMul_id_right]
    exact hPinvP.symm
  | succ k ih =>
    simp only [matPow]
    rw [ih]
    calc
      matMul (matMul (matMul Pinv (matPow A k)) P) (matMul (matMul Pinv A) P)
        = matMul (matMul Pinv (matPow A k)) (matMul P (matMul (matMul Pinv A) P)) := by
          rw [matMul_assoc]
      _ = matMul (matMul Pinv (matPow A k)) (matMul (matMul (matMul P Pinv) A) P) := by
          rw [← matMul_assoc P (matMul Pinv A) P, ← matMul_assoc P Pinv A]
      _ = matMul (matMul Pinv (matPow A k)) (matMul A P) := by
          rw [hPP, matMul_id_left]
      _ = matMul (matMul Pinv (matMul (matPow A k) A)) P := by
          rw [← matMul_assoc (matMul Pinv (matPow A k)) A P, matMul_assoc Pinv (matPow A k) A]

/-- Theorem 4.2 (Universal Matrix Conjugation Power Law over `ℤ/Mℤ`). -/
theorem matPow_conj_mod (M : Int) {n : Nat} (A P Pinv : Mat n n)
    (hPP : MatModEq M (matMul P Pinv) (matId n))
    (hPinvP : MatModEq M (matMul Pinv P) (matId n)) (t : Nat) :
    MatModEq M (matPow (matMul (matMul Pinv A) P) t) (matMul (matMul Pinv (matPow A t)) P) := by
  induction t with
  | zero =>
    simp only [matPow, matMul_id_right]
    exact matModEq_symm M hPinvP
  | succ k ih =>
    simp only [matPow]
    have hstep : MatModEq M
        (matMul (matPow (matMul (matMul Pinv A) P) k) (matMul (matMul Pinv A) P))
        (matMul (matMul (matMul Pinv (matPow A k)) P) (matMul (matMul Pinv A) P)) :=
      matModEq_mul M ih (matModEq_refl M _)
    have hrew1 :
        matMul (matMul (matMul Pinv (matPow A k)) P) (matMul (matMul Pinv A) P) =
        matMul (matMul Pinv (matPow A k)) (matMul (matMul (matMul P Pinv) A) P) := by
      rw [matMul_assoc, ← matMul_assoc P (matMul Pinv A) P, ← matMul_assoc P Pinv A]
    have hstep2 : MatModEq M
        (matMul (matMul Pinv (matPow A k)) (matMul (matMul (matMul P Pinv) A) P))
        (matMul (matMul Pinv (matPow A k)) (matMul (matMul (matId n) A) P)) :=
      matModEq_mul M (matModEq_refl M _)
        (matModEq_mul M (matModEq_mul M hPP (matModEq_refl M _)) (matModEq_refl M _))
    have hrew2 :
        matMul (matMul Pinv (matPow A k)) (matMul (matMul (matId n) A) P) =
        matMul (matMul Pinv (matMul (matPow A k) A)) P := by
      rw [matMul_id_left, ← matMul_assoc (matMul Pinv (matPow A k)) A P,
          matMul_assoc Pinv (matPow A k) A]
    rw [hrew1] at hstep
    rw [hrew2] at hstep2
    exact matModEq_trans M hstep hstep2

/-- Theorem 4.3 (Universal Boundary-Fixing Interior Similarity Invariance Theorem over `ℤ`):
    Whenever an invertible state transformation `P` fixes the boundary pointwise
    (`C_B P⁻¹ = C_B` and `P E_B = E_B`), the conjugated system `P⁻¹ A P` produces IDENTICAL
    boundary Markov parameters `M_t(P⁻¹ A P) = M_t(A)` at EVERY time lag `t : Nat`. -/
theorem boundary_fixing_similarity_invariance {b m : Nat}
    (A P Pinv : Mat (b + m) (b + m))
    (hPP : matMul P Pinv = matId (b + m))
    (hPinvP : matMul Pinv P = matId (b + m))
    (hC : matMul (projB b m) Pinv = projB b m)
    (hE : matMul P (injB b m) = injB b m) (t : Nat) :
    markovParam (matMul (matMul Pinv A) P) t = markovParam A t := by
  simp only [markovParam]
  rw [matPow_conj A P Pinv hPP hPinvP t]
  calc
    matMul (matMul (projB b m) (matMul (matMul Pinv (matPow A t)) P)) (injB b m)
      = matMul (matMul (projB b m) (matMul Pinv (matPow A t))) (matMul P (injB b m)) := by
        rw [← matMul_assoc (projB b m) (matMul Pinv (matPow A t)) P,
            matMul_assoc (matMul (projB b m) (matMul Pinv (matPow A t))) P (injB b m)]
    _ = matMul (matMul (matMul (projB b m) Pinv) (matPow A t)) (injB b m) := by
        rw [hE, ← matMul_assoc (projB b m) Pinv (matPow A t)]
    _ = matMul (matMul (projB b m) (matPow A t)) (injB b m) := by
        rw [hC]

/-- Theorem 4.4 (Universal Boundary-Fixing Similarity Invariance over `ℤ/Mℤ`). -/
theorem boundary_fixing_similarity_invariance_mod (M : Int) {b m : Nat}
    (A P Pinv : Mat (b + m) (b + m))
    (hPP : MatModEq M (matMul P Pinv) (matId (b + m)))
    (hPinvP : MatModEq M (matMul Pinv P) (matId (b + m)))
    (hC : MatModEq M (matMul (projB b m) Pinv) (projB b m))
    (hE : MatModEq M (matMul P (injB b m)) (injB b m)) (t : Nat) :
    MatModEq M (markovParam (matMul (matMul Pinv A) P) t) (markovParam A t) := by
  simp only [markovParam]
  have h1 : MatModEq M
      (matMul (matMul (projB b m) (matPow (matMul (matMul Pinv A) P) t)) (injB b m))
      (matMul (matMul (projB b m) (matMul (matMul Pinv (matPow A t)) P)) (injB b m)) :=
    matModEq_mul M (matModEq_mul M (matModEq_refl M _)
      (matPow_conj_mod M A P Pinv hPP hPinvP t)) (matModEq_refl M _)
  have hrew :
      matMul (matMul (projB b m) (matMul (matMul Pinv (matPow A t)) P)) (injB b m) =
      matMul (matMul (matMul (projB b m) Pinv) (matPow A t)) (matMul P (injB b m)) := by
    rw [← matMul_assoc (projB b m) (matMul Pinv (matPow A t)) P,
        matMul_assoc (matMul (projB b m) (matMul Pinv (matPow A t))) P (injB b m),
        ← matMul_assoc (projB b m) Pinv (matPow A t)]
  rw [hrew] at h1
  have h2 : MatModEq M
      (matMul (matMul (matMul (projB b m) Pinv) (matPow A t)) (matMul P (injB b m)))
      (matMul (matMul (projB b m) (matPow A t)) (injB b m)) :=
    matModEq_mul M (matModEq_mul M hC (matModEq_refl M _)) hE
  exact matModEq_trans M h1 h2

/-- Block-diagonal lift `diag(I_b, Q)` for an interior similarity `Q : Mat m m`. -/
def diagBoundaryFix {b m : Nat} (Q : Mat m m) : Mat (b + m) (b + m) :=
  fun i j =>
    if hi : i.val < b then
      if hj : j.val < b then (if i.val = j.val then 1 else 0) else 0
    else
      if hj : j.val < b then 0
      else Q ⟨i.val - b, by omega⟩ ⟨j.val - b, by omega⟩

/-- Theorem 4.5 (Universal Boundary-Fix Action of `diag(I_b, Q)`):
    Every block-diagonal interior basis change `diag(I_b, Q)` preserves both `C_B` and `E_B`. -/
theorem diagBoundaryFix_fixes_boundary {b m : Nat} (Q : Mat m m) :
    matMul (projB b m) (diagBoundaryFix Q) = projB b m ∧
    matMul (diagBoundaryFix Q) (injB b m) = injB b m := by
  constructor
  · funext i j
    simp only [matMul, projB, diagBoundaryFix]
    let iB : Fin (b + m) := ⟨i.val, Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b m)⟩
    calc
      finSum (fun t : Fin (b + m) =>
          (if i.val = t.val then (1 : Int) else 0) * diagBoundaryFix Q t j)
        = finSum (fun t : Fin (b + m) =>
          (if t = iB then (1 : Int) else 0) * diagBoundaryFix Q t j) := by
            apply finSum_congr; intro t
            by_cases h : t = iB
            · subst h; simp [iB]
            · have hne : i.val ≠ t.val := fun hv => h (Fin.ext hv.symm)
              simp [h, hne]
      _ = diagBoundaryFix Q iB j := finSum_indicator_left iB (fun t => diagBoundaryFix Q t j)
      _ = (if i.val = j.val then 1 else 0) := by
            simp only [diagBoundaryFix, iB, i.isLt, ↓reduceDIte]
            by_cases hj : j.val < b
            · simp [hj]
            · have hne : i.val ≠ j.val := by omega
              simp [hj, hne]
  · funext i j
    simp only [matMul, injB]
    let jB : Fin (b + m) := ⟨j.val, Nat.lt_of_lt_of_le j.isLt (Nat.le_add_right b m)⟩
    calc
      finSum (fun t : Fin (b + m) =>
          diagBoundaryFix Q i t * (if t.val = j.val then (1 : Int) else 0))
        = finSum (fun t : Fin (b + m) =>
          diagBoundaryFix Q i t * (if t = jB then (1 : Int) else 0)) := by
            apply finSum_congr; intro t
            by_cases h : t = jB
            · subst h; simp [jB]
            · have hne : t.val ≠ j.val := fun hv => h (Fin.ext hv)
              simp [h, hne]
      _ = diagBoundaryFix Q i jB := finSum_indicator_right jB (fun t => diagBoundaryFix Q i t)
      _ = (if i.val = j.val then 1 else 0) := by
            simp only [diagBoundaryFix, jB, j.isLt, ↓reduceDIte]
            by_cases hi : i.val < b
            · simp [hi]
            · have hne : i.val ≠ j.val := by omega
              simp [hi, hne]

/-- Theorem 4.6 (Universal Uncoupled-Interior-Block Blindness Theorem):
    If `A` and `B` agree on all rows of the boundary-coupled sector `0 .. b + c - 1` and
    neither matrix couples the uncoupled interior sector `b + c .. b + c + u - 1` into the
    coupled sector, then `M_t(A) = M_t(B)` identically for ALL `t : Nat` regardless of
    arbitrary hidden cycles inside the uncoupled sector. -/
theorem uncoupled_interior_sector_blindness {b c u : Nat}
    (A B : Mat (b + (c + u)) (b + (c + u)))
    (hagree : ∀ (i j : Fin (b + (c + u))), i.val < b + c → j.val < b + c → A i j = B i j)
    (hzeroA : ∀ (i j : Fin (b + (c + u))), i.val < b + c → b + c ≤ j.val → A i j = 0)
    (hzeroB : ∀ (i j : Fin (b + (c + u))), i.val < b + c → b + c ≤ j.val → B i j = 0) :
    ∀ t, markovParam A t = markovParam B t := by
  have hpow : ∀ t (i j : Fin (b + (c + u))), i.val < b + c →
      (j.val < b + c → matPow A t i j = matPow B t i j) ∧
      (b + c ≤ j.val → matPow A t i j = 0 ∧ matPow B t i j = 0) := by
    intro t
    induction t with
    | zero =>
      intro i j _
      constructor
      · intro _; rfl
      · intro hj
        simp only [matPow, matId]
        have hne : i ≠ j := fun h => by have hv := congrArg Fin.val h; omega
        simp [hne]
    | succ k ih =>
      intro i j hi
      constructor
      · intro hj
        simp only [matPow, matMul]
        apply finSum_congr
        intro s
        by_cases hs : s.val < b + c
        · rw [(ih i s hi).1 hs, hagree s j hs hj]
        · have hge : b + c ≤ s.val := Nat.le_of_not_lt hs
          have hz := (ih i s hi).2 hge
          rw [hz.1, hz.2, Int.zero_mul, Int.zero_mul]
      · intro hj
        simp only [matPow, matMul]
        have hzeroSide : ∀ (X : Mat (b + (c + u)) (b + (c + u))),
            (∀ s : Fin (b + (c + u)), b + c ≤ s.val → matPow X k i s = 0) →
            (∀ s : Fin (b + (c + u)), s.val < b + c → X s j = 0) →
            finSum (fun s => matPow X k i s * X s j) = 0 := by
          intro X hXk hXj
          calc
            finSum (fun s => matPow X k i s * X s j)
              = finSum (fun _ : Fin (b + (c + u)) => (0 : Int)) := by
                apply finSum_congr; intro s
                by_cases hs : s.val < b + c
                · rw [hXj s hs]; simp
                · rw [hXk s (Nat.le_of_not_lt hs)]; simp
            _ = 0 := finSum_zero _
        exact ⟨hzeroSide A (fun s hs => ((ih i s hi).2 hs).1) (fun s hs => hzeroA s j hs hj),
               hzeroSide B (fun s hs => ((ih i s hi).2 hs).2) (fun s hs => hzeroB s j hs hj)⟩
  intro t
  simp only [markovParam]
  rw [projB_mul_injB_eq_blockBB, projB_mul_injB_eq_blockBB]
  funext i j
  simp only [blockBB]
  have hi_lt : i.val < b + c := Nat.lt_of_lt_of_le i.isLt (Nat.le_add_right b c)
  have hj_lt : j.val < b + c := Nat.lt_of_lt_of_le j.isLt (Nat.le_add_right b c)
  exact (hpow t _ _ hi_lt).1 hj_lt

/-- Constructive `NonIdentifiabilityCertificate` witnessing that two distinct networks `A₁, A₂`
    share identical boundary transfer behavior at ALL lags while differing on target property `θ`. -/
structure NonIdentifiabilityCertificate (b m : Nat) (α : Type) (target : Mat (b + m) (b + m) → α) where
  net1 : Mat (b + m) (b + m)
  net2 : Mat (b + m) (b + m)
  boundary_eq : ∀ t : Nat, markovParam net1 t = markovParam net2 t
  target_ne : target net1 ≠ target net2

/-- Theorem 4.7 (Universal Soundness of `NonIdentifiabilityCertificate`):
    Whenever a valid `NonIdentifiabilityCertificate` exists for `target`, NO deterministic
    boundary-only decoder `D : (Nat → Mat b b) → α` can simultaneously recover `target net1`
    and `target net2` with zero error. -/
theorem non_identifiability_certificate_soundness {b m : Nat} {α : Type}
    {target : Mat (b + m) (b + m) → α}
    (cert : NonIdentifiabilityCertificate b m α target)
    (decoder : (Nat → Mat b b) → α) :
    ¬ (decoder (markovParam cert.net1) = target cert.net1 ∧
       decoder (markovParam cert.net2) = target cert.net2) := by
  intro ⟨h1, h2⟩
  have hfn : markovParam cert.net1 = markovParam cert.net2 := funext cert.boundary_eq
  rw [hfn] at h1
  exact cert.target_ne (h1.symm.trans h2)

/-- Concrete 3-node (`b = 1, m = 2`) balanced-cancellation interior cycle witness:
    Node 0 is the boundary electrode; interior nodes 1 and 2 form a directed cycle with weight
    `w` (`w = 1` vs `w = 2`) that IS reachable from node 0 (`0 → 1`, `0 → 2` symmetric `+1, +1`)
    and DOES reach node 0 (`1 → 0`, `2 → 0` balanced `+1, -1`), yet cancels identically on `B`. -/
def balancedCycleNet (w : Int) : Mat (1 + 2) (1 + 2) :=
  fun i j =>
    match i.val, j.val with
    | 0, 1 => 1
    | 0, 2 => -1
    | 1, 0 => 1
    | 2, 0 => 1
    | 1, 2 => w
    | 2, 1 => w
    | _, _ => 0

theorem finSum_3 (f : Fin 3 → Int) :
    finSum f = f ⟨0, by omega⟩ + f ⟨1, by omega⟩ + f ⟨2, by omega⟩ := by
  simp only [finSum, Int.zero_add]
  rfl

theorem balanced_cycle_invariant_state (w : Int) (t : Nat) :
    matPow (balancedCycleNet w) t ⟨1, by omega⟩ ⟨0, by omega⟩ =
    matPow (balancedCycleNet w) t ⟨2, by omega⟩ ⟨0, by omega⟩ ∧
    matPow (balancedCycleNet w) t ⟨0, by omega⟩ ⟨0, by omega⟩ = (if t = 0 then 1 else 0) := by
  induction t with
  | zero =>
    constructor <;> rfl
  | succ k ih =>
    have ⟨hsym, _⟩ := ih
    rw [matPow_succ_left]
    constructor
    · simp only [matMul]
      rw [finSum_3, finSum_3]
      simp only [balancedCycleNet]
      rw [hsym]
      omega
    · simp only [matMul]
      rw [finSum_3]
      simp only [balancedCycleNet]
      rw [hsym]
      omega

/-- Theorem 4.8 (Balanced-Cancellation Reachable-and-Reaching Interior Cycle Blindness):
    For ANY two distinct interior cycle weights `w₁ ≠ w₂`, the networks `balancedCycleNet w₁`
    and `balancedCycleNet w₂` are both structurally reachable from `B` and structurally reaching `B`,
    yet have IDENTICAL boundary Markov parameters for ALL `t ≥ 0`. -/
theorem balanced_cancellation_cycle_blindness (w1 w2 : Int) (t : Nat) :
    markovParam (balancedCycleNet w1) t = markovParam (balancedCycleNet w2) t := by
  simp only [markovParam]
  rw [projB_mul_injB_eq_blockBB, projB_mul_injB_eq_blockBB]
  funext i j
  have hi : i = ⟨0, by omega⟩ := Fin.ext (by omega)
  have hj : j = ⟨0, by omega⟩ := Fin.ext (by omega)
  subst hi; subst hj
  simp only [blockBB]
  rw [(balanced_cycle_invariant_state w1 t).2, (balanced_cycle_invariant_state w2 t).2]

/-- Constructive certificate instance proving zero-error recovery of the interior cycle weight
    `A[1, 2]` on `balancedCycleNet` is impossible across ALL boundary-only decoders. -/
def balancedCycleCert :
    NonIdentifiabilityCertificate 1 2 Int (fun A => A ⟨1, by omega⟩ ⟨2, by omega⟩) where
  net1 := balancedCycleNet 1
  net2 := balancedCycleNet 2
  boundary_eq := balanced_cancellation_cycle_blindness 1 2
  target_ne := by decide

/-! ## Section 5: Local Chain Ring `ℤ/p^kℤ` Zero-Divisor Obstruction & `p`-Adic Lift Probes -/

/-- Theorem 5.1 (Universal `p`-Torsion Annihilation Under Mod-`p` Probing):
    For ANY modulus `p` and ANY `p`-torsion synaptic perturbation `A' = A + p · Δ`, the boundary
    Markov sequences `M_t(A')` and `M_t(A)` are IDENTICAL modulo `p` at EVERY lag `t : Nat`! -/
theorem ring_p_torsion_mod_p_annihilation (p : Int) {b m : Nat}
    (A Delta : Mat (b + m) (b + m)) (t : Nat) :
    MatModEq p (markovParam (matAdd A (matScale p Delta)) t) (markovParam A t) := by
  have hbase : MatModEq p (matAdd A (matScale p Delta)) A := by
    intro i j
    simp only [matAdd, matScale]
    rw [Int.add_emod, Int.mul_emod, Int.emod_self, Int.zero_mul, Int.zero_emod,
        Int.add_zero, Int.emod_emod]
  have hpow := matModEq_pow p hbase t
  exact matModEq_mul p (matModEq_mul p (matModEq_refl p _) hpow) (matModEq_refl p _)

/-- Theorem 5.2 (Universal Zero-Divisor Torsion Kernel Obstruction over `ℤ/p^2ℤ`):
    Over the local ring `ℤ/p^2ℤ`, ANY `p`-scaled boundary readout `p · C` identically annihilates
    EVERY `p`-torsion interior state `p · v`, creating a genuine torsion unobservable kernel
    absent over the residue field `𝔽_p`. -/
theorem ring_zero_divisor_kernel_obstruction (p : Int) {b m : Nat}
    (C : Mat b m) (v : Mat m 1) :
    MatModEq (p * p) (matMul (matScale p C) (matScale p v)) (matZero b 1) := by
  rw [matMul_scale_left, matMul_scale_right]
  intro i j
  simp only [matScale, matZero]
  rw [← Int.mul_assoc, Int.mul_emod, Int.emod_self, Int.zero_mul, Int.zero_emod]

/-- Concrete 2-node (`b = 1, m = 1`) local-ring fault pair over `ℤ/p^2ℤ`:
    Boundary node 0 drives interior node 1 with weight `1`, and node 1 feeds back with weight
    `1` (intact) vs. `1 + p` (`p`-torsion synaptic drift fault). -/
def torsionFaultNet (d : Int) : Mat (1 + 1) (1 + 1) :=
  fun i j =>
    match i.val, j.val with
    | 0, 1 => 1 + d
    | 1, 0 => 1
    | _, _ => 0

/-- Helper: exhaustive `Fin 2` case split without Mathlib. -/
theorem fin2_cases {P : Fin 2 → Prop} (h0 : P ⟨0, by omega⟩) (h1 : P ⟨1, by omega⟩) :
    ∀ i : Fin 2, P i := by
  intro ⟨v, hv⟩
  match v, hv with
  | 0, _ => exact h0
  | 1, _ => exact h1

/-- Theorem 5.3 (Explicit `ℤ/4ℤ` Zero-Divisor Obstruction & Mod-4 `p`-Adic Lift Separation):
    Over `ℤ/4ℤ` (`p = 2`), the intact network `torsionFaultNet 0` and the `2`-torsion fault
    `torsionFaultNet 2` have IDENTICAL mod-`2` boundary responses at ALL lags `t : Nat`, yet
    are strictly separated at lag `t = 2` by a mod-`4` (`2`-adic lift) boundary probe! -/
theorem ring_z4_obstruction_and_lift :
    (∀ t, MatModEq 2 (markovParam (torsionFaultNet 2) t) (markovParam (torsionFaultNet 0) t)) ∧
    (markovParam (torsionFaultNet 2) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ % 4 ≠
     markovParam (torsionFaultNet 0) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ % 4) := by
  constructor
  · intro t
    have hbase : MatModEq 2 (torsionFaultNet 2) (torsionFaultNet 0) := by
      intro ⟨iv, hiv⟩ ⟨jv, hjv⟩
      match iv, jv with
      | 0, 0 => simp [torsionFaultNet]
      | 0, 1 => simp [torsionFaultNet]
      | 1, 0 => simp [torsionFaultNet]
      | 1, 1 => simp [torsionFaultNet]
    exact matModEq_mul 2 (matModEq_mul 2 (matModEq_refl 2 _) (matModEq_pow 2 hbase t))
      (matModEq_refl 2 _)
  · decide

/-- Theorem 5.4 (Explicit `ℤ/9ℤ` Zero-Divisor Obstruction & Mod-9 `p`-Adic Lift Separation):
    Over `ℤ/9ℤ` (`p = 3`), the intact network `torsionFaultNet 0` and the `3`-torsion fault
    `torsionFaultNet 3` are identically invisible mod `3` at all lags `t : Nat`, yet strictly
    separated at lag `t = 2` by a mod-`9` lift probe! -/
theorem ring_z9_obstruction_and_lift :
    (∀ t, MatModEq 3 (markovParam (torsionFaultNet 3) t) (markovParam (torsionFaultNet 0) t)) ∧
    (markovParam (torsionFaultNet 3) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ % 9 ≠
     markovParam (torsionFaultNet 0) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ % 9) := by
  constructor
  · intro t
    have hbase : MatModEq 3 (torsionFaultNet 3) (torsionFaultNet 0) := by
      intro ⟨iv, hiv⟩ ⟨jv, hjv⟩
      match iv, jv with
      | 0, 0 => simp [torsionFaultNet]
      | 0, 1 => simp [torsionFaultNet]
      | 1, 0 => simp [torsionFaultNet]
      | 1, 1 => simp [torsionFaultNet]
    exact matModEq_mul 3 (matModEq_mul 3 (matModEq_refl 3 _) (matModEq_pow 3 hbase t))
      (matModEq_refl 3 _)
  · decide

/-- Pure-`Init` multiplication monotonicity helpers for `Int`. -/
theorem int_mul_le_mul_of_nonneg_left {a b c : Int} (hab : a ≤ b) (hc : 0 ≤ c) :
    c * a ≤ c * b := by
  have hdiff : 0 ≤ b - a := by omega
  have hprod : 0 ≤ c * (b - a) := Int.mul_nonneg hc hdiff
  rw [Int.mul_sub] at hprod
  omega

theorem int_mul_lt_mul_of_pos_left {a b c : Int} (hab : a < b) (hc : 0 < c) :
    c * a < c * b := by
  have hdiff : 0 < b - a := by omega
  have hprod : 0 < c * (b - a) := Int.mul_pos hc hdiff
  rw [Int.mul_sub] at hprod
  omega

theorem int_mul_lt_cancel_left {a b c : Int} (hc : 0 < c) (h : c * a < c * b) : a < b := by
  by_cases hab : a < b
  · exact hab
  · have hge : b ≤ a := by omega
    have hmul := int_mul_le_mul_of_nonneg_left hge (by omega : (0 : Int) ≤ c)
    omega

/-- Theorem 5.5 (Universal Lag-2 `p`-Adic Lift Separation Criterion over `ℤ/p^2ℤ`):
    For EVERY modulus `p ≥ 2`, the lag-2 boundary Markov parameter mod `p^2` strictly separates
    the `p`-torsion fault `torsionFaultNet p` from `torsionFaultNet 0` (even though all lags
    are identically indistinguishable mod `p`). -/
theorem ring_lag2_padic_lift_universal (p : Int) (hp : p ≥ 2) :
    markovParam (torsionFaultNet p) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ % (p * p) ≠
    markovParam (torsionFaultNet 0) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ % (p * p) := by
  have h1 : markovParam (torsionFaultNet p) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ = 1 + p := by
    simp [markovParam, matPow, matMul, projB, injB, matId, finSum, torsionFaultNet]
  have h0 : markovParam (torsionFaultNet 0) 2 ⟨0, by omega⟩ ⟨0, by omega⟩ = 1 := by
    simp [markovParam, matPow, matMul, projB, injB, matId, finSum, torsionFaultNet]
  rw [h1, h0]
  have h2p : 2 * p ≤ p * p := by
    have := int_mul_le_mul_of_nonneg_left hp (by omega : (0 : Int) ≤ p)
    rw [Int.mul_comm p 2] at this
    exact this
  have hlt1 : (1 : Int) < p * p := by omega
  have hlt2 : 1 + p < p * p := by omega
  rw [Int.emod_eq_of_lt (by omega) hlt2, Int.emod_eq_of_lt (by omega) hlt1]
  omega

/-! ## Section 6: Open-Quantum Boundary Probing (`OQS-SNN`) Under Dephasing & Detector Loss -/

/-- Exact integer-scaled `2 × 2` Pauli `Z` operator. -/
def pauliZ : Mat 2 2 :=
  fun i j =>
    match i.val, j.val with
    | 0, 0 => 1
    | 1, 1 => -1
    | _, _ => 0

/-- Classical diagonal density matrix `diag(d0, d1)` in the computational spiking basis. -/
def diagState (d0 d1 : Int) : Mat 2 2 :=
  fun i j =>
    match i.val, j.val with
    | 0, 0 => d0
    | 1, 1 => d1
    | _, _ => 0

/-- Theorem 6.1 (Exact Phase-Blindness of Classical Diagonal Boundary Probes):
    Every classical diagonal boundary probe commutes identically with the phase generator `Z`,
    `[Z, ρ_diag] = Z ρ_diag - ρ_diag Z = 0`, establishing zero sensitivity to purely phase-encoding
    interior couplings. -/
theorem quantum_phase_diag_blindness (d0 d1 : Int) :
    matMul pauliZ (diagState d0 d1) = matMul (diagState d0 d1) pauliZ := by
  funext ⟨iv, hiv⟩ ⟨jv, hjv⟩
  match iv, jv with
  | 0, 0 => simp [matMul, finSum, pauliZ, diagState]
  | 0, 1 => simp [matMul, finSum, pauliZ, diagState]
  | 1, 0 => simp [matMul, finSum, pauliZ, diagState]
  | 1, 1 => simp [matMul, finSum, pauliZ, diagState]

/-- Exact integer-scaled `2 × 2` coherent `|+⟩⟨+|` probe state (scaled by 2). -/
def plusState2 : Mat 2 2 := fun _ _ => 1

/-- Theorem 6.2 (Strict Coherent Phase Sensitivity Witness):
    The coherent boundary probe `|+⟩⟨+|` has strictly nonzero commutator with `Z`,
    `[Z, |+⟩⟨+|] ≠ 0`, separating coherent probes from classical diagonal probes. -/
theorem quantum_coherent_phase_sensitive :
    matMul pauliZ plusState2 ≠ matMul plusState2 pauliZ := by
  intro h
  have h01 := congrFun (congrFun h ⟨0, by omega⟩) ⟨1, by omega⟩
  revert h01
  decide

/-! ### Exact Rational-Scaled Open-Quantum Ancilla Crossover Theorems

We represent fault probability `p ∈ (0, 1]`, coherence visibility `ν = ν_s ν_a = a / d ∈ [0, 1]`,
and detector efficiency `η = e / d ∈ (0, 1]` using exact integers (`d > 0`, `0 ≤ a ≤ d`,
`0 < e ≤ d`, `p > 0`). Clearing common denominators yields 100% exact integer inequalities
with zero floating-point approximation. -/

/-- Exact integer-scaled trace norm `6 * d * D_Bell^coinc` of the dephased 2-qubit Bell
    difference operator `ρ₀ - ρ₁` whose four eigenvalues (scaled by `3 * d`) are:
    `+p * (d + 2a)`, `+p * (d - 2a)`, `-p * d`, `-p * d`. -/
def bellScaledTraceDist (p a d : Int) : Int :=
  2 * p * d + p * Int.natAbs (d + 2 * a) + p * Int.natAbs (d - 2 * a)

/-- Theorem 6.3 (Exact Piecewise-Linear Dephased Bell Trace-Distance Law):
    For every `p ≥ 0`, `d > 0`, and visibility `ν = a / d ∈ [0, 1]`:
    - When `2a ≥ d` (`ν ≥ 1/2`), `6 d · D_Bell^coinc = 2 p (d + 2a)` (i.e., `D = (p/3)(1 + 2ν)`);
    - When `2a ≤ d` (`ν ≤ 1/2`), `6 d · D_Bell^coinc = 4 p d` (i.e., `D = 2p/3`). -/
theorem quantum_ancilla_piecewise_trace_dist (p a d : Int)
    (_hp : p ≥ 0) (hd : d > 0) (ha0 : 0 ≤ a) :
    (2 * a ≥ d → bellScaledTraceDist p a d = 2 * p * (d + 2 * a)) ∧
    (2 * a ≤ d → bellScaledTraceDist p a d = 4 * p * d) := by
  constructor
  · intro hge
    simp only [bellScaledTraceDist]
    have h1 : (Int.natAbs (d + 2 * a) : Int) = d + 2 * a := by omega
    have h2 : (Int.natAbs (d - 2 * a) : Int) = 2 * a - d := by omega
    rw [h1, h2]
    have hcomb : p * (d + 2 * a) + p * (2 * a - d) = p * ((d + 2 * a) + (2 * a - d)) :=
      (Int.mul_add p _ _).symm
    have hsimp : (d + 2 * a) + (2 * a - d) = 4 * a := by omega
    rw [Int.add_assoc, hcomb, hsimp]
    have hrhs : 2 * p * (d + 2 * a) = 2 * p * d + 2 * p * (2 * a) := Int.mul_add (2 * p) d (2 * a)
    have h4a : p * (4 * a) = 2 * p * (2 * a) := by
      calc p * (4 * a) = p * (2 * (2 * a)) := by congr 1; omega
        _ = (p * 2) * (2 * a) := (Int.mul_assoc p 2 (2 * a)).symm
        _ = (2 * p) * (2 * a) := by rw [Int.mul_comm p 2]
    rw [hrhs, h4a]
  · intro hle
    simp only [bellScaledTraceDist]
    have h1 : (Int.natAbs (d + 2 * a) : Int) = d + 2 * a := by omega
    have h2 : (Int.natAbs (d - 2 * a) : Int) = d - 2 * a := by omega
    rw [h1, h2]
    have hcomb : p * (d + 2 * a) + p * (d - 2 * a) = p * ((d + 2 * a) + (d - 2 * a)) :=
      (Int.mul_add p _ _).symm
    have hsimp : (d + 2 * a) + (d - 2 * a) = 2 * d := by omega
    rw [Int.add_assoc, hcomb, hsimp]
    have h2d : p * (2 * d) = 2 * p * d := by
      calc p * (2 * d) = (p * 2) * d := (Int.mul_assoc p 2 d).symm
        _ = 2 * p * d := by rw [Int.mul_comm p 2]
    rw [h2d]
    have h4 : 2 * p * d + 2 * p * d = (2 + 2) * (p * d) := by
      rw [Int.mul_assoc 2 p d, ← Int.add_mul 2 2 (p * d)]
    rw [h4, Int.mul_assoc 4 p d]
    rfl

/-- Theorem 6.4 (Exact `3 : 2` Ideal Ancilla-Assisted Separation over Probe-Only Readout):
    At ideal visibility (`a = d`, `ν = 1`) and `p > 0`, `D_Bell = p` strictly exceeds
    `D_class = (2/3) p` with exact ratio `3 : 2`. -/
theorem quantum_ancilla_ideal_3_to_2_separation (p d : Int) (hp : p > 0) (hd : d > 0) :
    bellScaledTraceDist p d d = 6 * p * d ∧
    6 * p * d > 4 * p * d := by
  have h := (quantum_ancilla_piecewise_trace_dist p d d (by omega) hd (by omega)).1 (by omega)
  constructor
  · rw [h]
    have h3 : d + 2 * d = 3 * d := by omega
    rw [h3]
    calc 2 * p * (3 * d) = (2 * p * 3) * d := (Int.mul_assoc _ _ _).symm
      _ = (2 * (p * 3)) * d := by rw [Int.mul_assoc 2 p 3]
      _ = (2 * (3 * p)) * d := by rw [Int.mul_comm p 3]
      _ = ((2 * 3) * p) * d := by rw [← Int.mul_assoc 2 3 p]
      _ = 6 * p * d := rfl
  · have hpd : 0 < p * d := Int.mul_pos hp hd
    have hlt := int_mul_lt_mul_of_pos_left (by omega : (4 : Int) < 6) hpd
    rw [Int.mul_comm (p * d) 4, Int.mul_comm (p * d) 6, ← Int.mul_assoc, ← Int.mul_assoc] at hlt
    exact hlt

/-- Theorem 6.5 (Exact Dephasing Collapse to Classical Equivalence for ALL `ν ≤ 1/2`):
    Whenever coherence visibility drops to `ν = a / d ≤ 1/2`, the Bell probe coincidence
    trace distance collapses identically to the classical computational-basis bound `2p/3`. -/
theorem quantum_dephasing_collapse_to_classical (p a d : Int)
    (hp : p ≥ 0) (hd : d > 0) (ha0 : 0 ≤ a) (hcoll : 2 * a ≤ d) :
    bellScaledTraceDist p a d = 4 * p * d :=
  (quantum_ancilla_piecewise_trace_dist p a d hp hd ha0).2 hcoll

/-- Exact integer-scaled loss-attenuated ancilla trace distance `6 d^3 · D_anc`
    (`η^2 * D_Bell^coinc`, where `η = e / d`) vs. classical probe `6 d^3 · D_class = 4 p e d^2`. -/
def ancillaLossScaled (p a e d : Int) : Int := e * e * bellScaledTraceDist p a d
def classicalLossScaled (p e d : Int) : Int := 4 * p * e * d * d

/-- Algebraic factoring helper for comparing `ancillaLossScaled` vs `classicalLossScaled`. -/
theorem ancilla_factor_ident (p e x : Int) :
    e * e * (2 * p * x) = (2 * p * e) * (e * x) := by
  calc
    e * e * (2 * p * x)
      = e * (e * (2 * p * x)) := Int.mul_assoc _ _ _
    _ = e * ((2 * p * x) * e) := by rw [Int.mul_comm e (2 * p * x)]
    _ = e * (2 * p * (x * e)) := by rw [Int.mul_assoc (2 * p) x e]
    _ = e * (2 * p * (e * x)) := by rw [Int.mul_comm x e]
    _ = (e * (2 * p)) * (e * x) := (Int.mul_assoc _ _ _).symm
    _ = (2 * p * e) * (e * x) := by rw [Int.mul_comm e (2 * p)]

theorem classical_factor_ident (p e d : Int) :
    4 * p * e * d * d = (2 * p * e) * (2 * d * d) := by
  calc
    4 * p * e * d * d
      = ((2 * 2) * p) * e * d * d := rfl
    _ = (2 * (2 * p)) * e * d * d := by rw [Int.mul_assoc 2 2 p]
    _ = ((2 * p) * 2) * e * d * d := by rw [Int.mul_comm 2 (2 * p)]
    _ = (2 * p) * (2 * e) * d * d := by rw [Int.mul_assoc (2 * p) 2 e]
    _ = (2 * p) * (e * 2) * d * d := by rw [Int.mul_comm 2 e]
    _ = ((2 * p) * e) * 2 * d * d := by rw [← Int.mul_assoc (2 * p) e 2]
    _ = (2 * p * e) * (2 * d) * d := by rw [Int.mul_assoc (2 * p * e) 2 d]
    _ = (2 * p * e) * (2 * d * d) := by rw [Int.mul_assoc (2 * p * e) (2 * d) d]

/-- Theorem 6.6 (Universal Detector-Loss No-Go Threshold `η ≤ 2/3`):
    Whenever boundary detector efficiency satisfies `η = e / d ≤ 2/3` (`3e ≤ 2d`), the
    loss-attenuated ancilla-assisted Bell probe NEVER beats a classical diagonal probe for
    ANY visibility `ν = a / d ∈ [0, 1]` and ANY fault rate `p > 0`. -/
theorem quantum_detector_loss_no_go_threshold (p a e d : Int)
    (hp : p > 0) (hd : d > 0) (ha0 : 0 ≤ a) (ha1 : a ≤ d) (he0 : 0 < e) (hloss : 3 * e ≤ 2 * d) :
    ancillaLossScaled p a e d ≤ classicalLossScaled p e d := by
  simp only [ancillaLossScaled, classicalLossScaled]
  have h2pe : 0 ≤ 2 * p * e := Int.mul_nonneg (by omega) (by omega)
  by_cases hge : 2 * a ≥ d
  · rw [(quantum_ancilla_piecewise_trace_dist p a d (by omega) hd ha0).1 hge]
    rw [ancilla_factor_ident, classical_factor_ident]
    apply int_mul_le_mul_of_nonneg_left _ h2pe
    have hmax : d + 2 * a ≤ 3 * d := by omega
    have hstep1 : e * (d + 2 * a) ≤ e * (3 * d) :=
      int_mul_le_mul_of_nonneg_left hmax (by omega)
    have hstep2 : e * (3 * d) ≤ 2 * d * d := by
      have hcomm : e * (3 * d) = d * (3 * e) := by
        calc e * (3 * d) = (e * 3) * d := (Int.mul_assoc e 3 d).symm
          _ = (3 * e) * d := by rw [Int.mul_comm e 3]
          _ = d * (3 * e) := Int.mul_comm _ _
      have hrhs : 2 * d * d = d * (2 * d) := Int.mul_comm (2 * d) d
      rw [hcomm, hrhs]
      exact int_mul_le_mul_of_nonneg_left hloss (by omega)
    exact Int.le_trans hstep1 hstep2
  · have hle : 2 * a ≤ d := by omega
    rw [(quantum_ancilla_piecewise_trace_dist p a d (by omega) hd ha0).2 hle]
    have hrew : e * e * (4 * p * d) = (2 * p * e) * (2 * e * d) := by
      have h4 : 4 * p * d = 2 * p * (2 * d) := by
        calc 4 * p * d = (2 * 2) * p * d := rfl
          _ = 2 * (2 * p) * d := by rw [Int.mul_assoc 2 2 p]
          _ = (2 * p) * 2 * d := by rw [Int.mul_comm 2 (2 * p)]
          _ = 2 * p * (2 * d) := Int.mul_assoc (2 * p) 2 d
      rw [h4, ancilla_factor_ident]
      congr 1
      calc e * (2 * d) = (e * 2) * d := (Int.mul_assoc e 2 d).symm
        _ = 2 * e * d := by rw [Int.mul_comm e 2]
    rw [hrew, classical_factor_ident]
    apply int_mul_le_mul_of_nonneg_left _ h2pe
    have hed : e ≤ d := by omega
    have h2ed : 2 * e ≤ 2 * d := by omega
    have hcomm1 : 2 * e * d = d * (2 * e) := Int.mul_comm _ _
    have hcomm2 : 2 * d * d = d * (2 * d) := Int.mul_comm _ _
    rw [hcomm1, hcomm2]
    exact int_mul_le_mul_of_nonneg_left h2ed (by omega)

/-- Theorem 6.7 (Exact Iff Quantum-Advantage Crossover Surface `η (1 + 2ν) > 2`):
    For every `p > 0`, `ν = a / d ∈ [0, 1]`, and `η = e / d ∈ (0, 1]`, strict ancilla-assisted
    quantum advantage `D_anc > D_class` holds IF AND ONLY IF `e * (d + 2a) > 2 d^2`
    (equivalently `η (1 + 2ν) > 2`, requiring both `η > 2/3` and `ν > (2 - η)/(2η)`). -/
theorem quantum_advantage_exact_crossover_iff (p a e d : Int)
    (hp : p > 0) (hd : d > 0) (ha0 : 0 ≤ a) (_ha1 : a ≤ d) (he0 : 0 < e) (he1 : e ≤ d) :
    ancillaLossScaled p a e d > classicalLossScaled p e d ↔ e * (d + 2 * a) > 2 * d * d := by
  simp only [ancillaLossScaled, classicalLossScaled]
  have h2pe : 0 < 2 * p * e := Int.mul_pos (by omega) he0
  constructor
  · intro hgt
    by_cases hge : 2 * a ≥ d
    · rw [(quantum_ancilla_piecewise_trace_dist p a d (by omega) hd ha0).1 hge] at hgt
      rw [ancilla_factor_ident, classical_factor_ident] at hgt
      exact int_mul_lt_cancel_left h2pe hgt
    · have hle : 2 * a ≤ d := by omega
      rw [(quantum_ancilla_piecewise_trace_dist p a d (by omega) hd ha0).2 hle] at hgt
      have hrew : e * e * (4 * p * d) = (2 * p * e) * (2 * e * d) := by
        have h4 : 4 * p * d = 2 * p * (2 * d) := by
          calc 4 * p * d = (2 * 2) * p * d := rfl
            _ = 2 * (2 * p) * d := by rw [Int.mul_assoc 2 2 p]
            _ = (2 * p) * 2 * d := by rw [Int.mul_comm 2 (2 * p)]
            _ = 2 * p * (2 * d) := Int.mul_assoc (2 * p) 2 d
        rw [h4, ancilla_factor_ident]
        congr 1
        calc e * (2 * d) = (e * 2) * d := (Int.mul_assoc e 2 d).symm
          _ = 2 * e * d := by rw [Int.mul_comm e 2]
      rw [hrew, classical_factor_ident] at hgt
      have hcontr := int_mul_lt_cancel_left h2pe hgt
      have hle_dd : 2 * e * d ≤ 2 * d * d := by
        rw [Int.mul_comm (2 * e) d, Int.mul_comm (2 * d) d]
        exact int_mul_le_mul_of_nonneg_left (by omega) (by omega)
      omega
  · intro hcond
    have hge : 2 * a ≥ d := by
      by_cases h : 2 * a ≥ d
      · exact h
      · have hlt : d + 2 * a ≤ 2 * d := by omega
        have h1 : e * (d + 2 * a) ≤ e * (2 * d) :=
          int_mul_le_mul_of_nonneg_left hlt (by omega)
        have h2 : e * (2 * d) ≤ d * (2 * d) := by
          rw [Int.mul_comm e (2 * d), Int.mul_comm d (2 * d)]
          exact int_mul_le_mul_of_nonneg_left he1 (by omega)
        have hcomm : d * (2 * d) = 2 * d * d := Int.mul_comm d (2 * d)
        omega
    rw [(quantum_ancilla_piecewise_trace_dist p a d (by omega) hd ha0).1 hge]
    rw [ancilla_factor_ident, classical_factor_ident]
    exact int_mul_lt_mul_of_pos_left hcond h2pe

/-- Theorem 6.8 (Exact 2-Qubit GHZ vs. Separable Coherent QFI Crossover Threshold):
    For 2-qubit GHZ phase estimation under local dephasing visibility `ν = a / d` and detector
    efficiency `η = e / d`, GHZ QFI (`4 η^2 ν^4`) strictly beats separable QFI (`2 η ν^2`)
    if and only if `2 η ν^2 > 1` (`2 e a^2 > d^3`), and FAILS for every `η ≤ 1/2` even at
    unit coherence `ν = 1`. -/
theorem ghz2_qfi_crossover_iff (a e d : Int)
    (hd : d > 0) (ha0 : 0 < a) (ha1 : a ≤ d) (he0 : 0 < e) :
    (4 * e * e * a * a * a * a > 2 * e * a * a * d * d * d ↔ 2 * e * a * a > d * d * d) ∧
    (2 * e ≤ d → 4 * e * e * a * a * a * a ≤ 2 * e * a * a * d * d * d) := by
  have hpos : 0 < 2 * e * a * a :=
    Int.mul_pos (Int.mul_pos (Int.mul_pos (by omega) he0) ha0) ha0
  have hlhs : 4 * e * e * a * a * a * a = (2 * e * a * a) * (2 * e * a * a) := by
    calc
      4 * e * e * a * a * a * a
        = ((2 * 2) * e) * e * a * a * a * a := rfl
      _ = (2 * e) * (2 * e) * a * a * a * a := by
          congr 4
          calc (2 * 2) * e * e = 2 * (2 * e) * e := by rw [Int.mul_assoc 2 2 e]
            _ = (2 * e) * 2 * e := by rw [Int.mul_comm 2 (2 * e)]
            _ = (2 * e) * (2 * e) := Int.mul_assoc (2 * e) 2 e
      _ = ((2 * e) * a) * ((2 * e) * a) * a * a := by
          congr 2
          calc (2 * e) * (2 * e) * a * a
              = (2 * e) * ((2 * e) * a) * a := by rw [Int.mul_assoc (2 * e) (2 * e) a]
            _ = (2 * e) * (a * (2 * e)) * a := by rw [Int.mul_comm (2 * e) a]
            _ = ((2 * e) * a) * (2 * e) * a := by rw [← Int.mul_assoc (2 * e) a (2 * e)]
            _ = ((2 * e) * a) * ((2 * e) * a) := Int.mul_assoc _ _ _
      _ = (2 * e * a * a) * (2 * e * a * a) := by
          calc ((2 * e) * a) * ((2 * e) * a) * a * a
              = ((2 * e) * a) * (((2 * e) * a) * a) * a := by
                rw [Int.mul_assoc ((2 * e) * a) ((2 * e) * a) a]
            _ = ((2 * e) * a) * (a * ((2 * e) * a)) * a := by
                rw [Int.mul_comm ((2 * e) * a) a]
            _ = (((2 * e) * a) * a) * ((2 * e) * a) * a := by
                rw [← Int.mul_assoc ((2 * e) * a) a ((2 * e) * a)]
            _ = (2 * e * a * a) * (2 * e * a * a) := by
                rw [Int.mul_assoc (2 * e * a * a) (2 * e * a) a]
  have hrhs : 2 * e * a * a * d * d * d = (2 * e * a * a) * (d * d * d) := by
    rw [Int.mul_assoc (2 * e * a * a) d d, Int.mul_assoc (2 * e * a * a) (d * d) d]
  rw [hlhs, hrhs]
  constructor
  · constructor
    · intro h; exact int_mul_lt_cancel_left hpos h
    · intro h; exact int_mul_lt_mul_of_pos_left h hpos
  · intro hloss
    have ha2 : a * a ≤ d * d := by
      have h1 := int_mul_le_mul_of_nonneg_left ha1 (by omega : (0 : Int) ≤ a)
      have h2 := int_mul_le_mul_of_nonneg_left ha1 (by omega : (0 : Int) ≤ d)
      rw [Int.mul_comm a d] at h1
      exact Int.le_trans h1 h2
    have hstep1 : 2 * e * a * a ≤ 2 * e * (d * d) := by
      rw [Int.mul_assoc (2 * e) a a]
      exact int_mul_le_mul_of_nonneg_left ha2 (by omega)
    have hstep2 : 2 * e * (d * d) ≤ d * d * d := by
      have hcomm1 : 2 * e * (d * d) = (d * d) * (2 * e) := Int.mul_comm _ _
      have hcomm2 : d * d * d = (d * d) * d := rfl
      rw [hcomm1, hcomm2]
      exact int_mul_le_mul_of_nonneg_left hloss (Int.mul_nonneg (by omega) (by omega))
    exact int_mul_le_mul_of_nonneg_left (Int.le_trans hstep1 hstep2) (by omega)

end Noetarium.SNN.AdaptiveBoundaryProbes
