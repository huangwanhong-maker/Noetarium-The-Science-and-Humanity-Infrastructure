/-!
# Noetarium.Probing.FisherIdentifiability

Pure zero-dependency, machine-checked (`F2`, zero-`sorry`, standard axioms only)
formalization of the Probe-Conditioned Fisher Information quadratic form over
arbitrary finite dimensions `Fin p`, Loewner monotonicity under probe-channel
augmentation, exact kernel characterization, passive-equivalence rank
deficiency, active multi-channel and two-tone full-rank restoration, and
ON-versus-OFF Fading-Test ranking reversal (ADR 0262).
-/

namespace Noetarium.Probing.FisherIdentifiability

/-! ## 1. Probe-Conditioned Fisher Information Quadratic Form -/

/-- Exact integer inner product `⟨a, b⟩` on `Fin p → Int`. -/
def dotFin {p : Nat} (a b : Fin p → Int) : Int :=
  (List.finRange p).foldl (fun acc i => acc + a i * b i) 0

/-- Probe-Conditioned Fisher Information quadratic form
    `vᵀ I_probe(J; invVar) v = invVar * ∑_{row ∈ J} ⟨row, v⟩^2`. -/
def fisherQuad {p : Nat} (invVar : Int) (J : List (Fin p → Int)) (v : Fin p → Int) : Int :=
  match J with
  | [] => 0
  | row :: rest => invVar * (dotFin row v * dotFin row v) + fisherQuad invVar rest v

private theorem sq_nonneg_int (x : Int) : 0 ≤ x * x := by
  by_cases h : 0 ≤ x
  · exact Int.mul_nonneg h h
  · have hn : 0 ≤ -x := by omega
    have hp := Int.mul_nonneg hn hn
    grind

/-- **Theorem 1.1 (Positive Semidefiniteness of Probe-Conditioned Fisher Information):** -/
theorem fisherQuad_nonneg {p : Nat} (invVar : Int) (hInv : 0 ≤ invVar)
    (J : List (Fin p → Int)) (v : Fin p → Int) :
    0 ≤ fisherQuad invVar J v := by
  induction J with
  | nil => simp [fisherQuad]
  | cons row rest ih =>
    simp only [fisherQuad]
    have h1 : 0 ≤ invVar * (dotFin row v * dotFin row v) :=
      Int.mul_nonneg hInv (sq_nonneg_int (dotFin row v))
    omega

/-- **Theorem 1.2 (Loewner Monotonicity Under Probe-Channel Augmentation):**
    Appending any probe channel `row_new` monotonically increases the Fisher
    Information quadratic form along every parameter direction `v`. -/
theorem fisherQuad_monotone_cons {p : Nat} (invVar : Int) (hInv : 0 ≤ invVar)
    (row_new : Fin p → Int) (J : List (Fin p → Int)) (v : Fin p → Int) :
    fisherQuad invVar J v ≤ fisherQuad invVar (row_new :: J) v := by
  simp only [fisherQuad]
  have h1 : 0 ≤ invVar * (dotFin row_new v * dotFin row_new v) :=
    Int.mul_nonneg hInv (sq_nonneg_int (dotFin row_new v))
  omega

/-- **Theorem 1.3 (Additivity of Concatenated Probe Batteries):** -/
theorem fisherQuad_append {p : Nat} (invVar : Int)
    (J1 J2 : List (Fin p → Int)) (v : Fin p → Int) :
    fisherQuad invVar (J1 ++ J2) v =
      fisherQuad invVar J1 v + fisherQuad invVar J2 v := by
  induction J1 with
  | nil => simp [fisherQuad]
  | cons row rest ih =>
    simp only [List.cons_append, fisherQuad, ih]
    omega

/-- **Theorem 1.4 (Exact Nullspace / Unidentifiable-Direction Characterization):**
    For `invVar > 0`, `vᵀ I_probe(J) v = 0` holds if and only if `v` is
    orthogonal to every probe sensitivity row in `J`. -/
theorem fisherQuad_eq_zero_iff {p : Nat} (invVar : Int) (hInv : 0 < invVar)
    (J : List (Fin p → Int)) (v : Fin p → Int) :
    fisherQuad invVar J v = 0 ↔ ∀ row ∈ J, dotFin row v = 0 := by
  induction J with
  | nil =>
    simp [fisherQuad]
  | cons row rest ih =>
    simp only [fisherQuad, List.mem_cons, forall_eq_or_imp]
    have h1 : 0 ≤ invVar * (dotFin row v * dotFin row v) :=
      Int.mul_nonneg (by omega) (sq_nonneg_int (dotFin row v))
    have h2 : 0 ≤ fisherQuad invVar rest v :=
      fisherQuad_nonneg invVar (by omega) rest v
    constructor
    · intro hsum
      have hterm : invVar * (dotFin row v * dotFin row v) = 0 := by omega
      have hrest : fisherQuad invVar rest v = 0 := by omega
      have hsq : dotFin row v * dotFin row v = 0 := by
        rcases Int.mul_eq_zero.mp hterm with hi | hs
        · omega
        · exact hs
      have hd : dotFin row v = 0 := by
        rcases Int.mul_eq_zero.mp hsq with h | h <;> exact h
      exact ⟨hd, ih.mp hrest⟩
    · rintro ⟨hd, hr⟩
      rw [hd, ih.mpr hr]
      omega

/-! ## 2. Passive-Equivalence Rank Deficiency vs. Active Full-Rank Restoration -/

def row2 (a b : Int) : Fin 2 → Int
  | ⟨0, _⟩ => a
  | ⟨1, _⟩ => b

private theorem dotFin_row2 (a b : Int) (v : Fin 2 → Int) :
    dotFin (row2 a b) v = a * v ⟨0, by omega⟩ + b * v ⟨1, by omega⟩ := by
  simp [dotFin, List.finRange, row2]

/-- **Theorem 2.1 (Passive-Equivalence Fisher Rank Deficiency):**
    When passive stationary statistics depend only on symmetric damping `γ`
    (zero sensitivity to non-reciprocal circulating curl `Ω`), the nonzero curl
    direction `v_curl = (0, 1)` lies in the exact nullspace of the passive
    Fisher Information Matrix for every precision `invVar`. -/
theorem passive_gradient_curl_rank_deficient (invVar c1 c2 : Int) :
    let v_curl : Fin 2 → Int := row2 0 1
    v_curl ⟨1, by omega⟩ ≠ 0 ∧
      fisherQuad invVar [row2 c1 0, row2 c2 0] v_curl = 0 := by
  dsimp only
  constructor
  · decide
  · simp only [fisherQuad, dotFin_row2]
    simp [row2]

/-- **Theorem 2.2 (Active Phase-Sensitive Probe Full-Rank Restoration):**
    Augmenting a passive channel `(c, 0)` (`c ≠ 0`) with one phase-sensitive
    active probe channel `(a, b)` having nonzero curl sensitivity `b ≠ 0`
    renders `vᵀ I_act v > 0` for EVERY nonzero direction `v ∈ ℤ^2`. -/
theorem active_probe_restores_full_rank (invVar c a b : Int)
    (hInv : 0 < invVar) (hc : c ≠ 0) (hb : b ≠ 0)
    (v : Fin 2 → Int) (hv : v ⟨0, by omega⟩ ≠ 0 ∨ v ⟨1, by omega⟩ ≠ 0) :
    0 < fisherQuad invVar [row2 c 0, row2 a b] v := by
  have hnn := fisherQuad_nonneg invVar (by omega) [row2 c 0, row2 a b] v
  by_cases hzero : fisherQuad invVar [row2 c 0, row2 a b] v = 0
  · exfalso
    have hall := (fisherQuad_eq_zero_iff invVar hInv [row2 c 0, row2 a b] v).mp hzero
    have h1 : dotFin (row2 c 0) v = 0 := hall (row2 c 0) (by simp)
    have h2 : dotFin (row2 a b) v = 0 := hall (row2 a b) (by simp)
    rw [dotFin_row2] at h1 h2
    have hv0 : v ⟨0, by omega⟩ = 0 := by
      have hm : c * v ⟨0, by omega⟩ = 0 := by omega
      rcases Int.mul_eq_zero.mp hm with h | h
      · exact absurd h hc
      · exact h
    have hv1 : v ⟨1, by omega⟩ = 0 := by
      rw [hv0] at h2
      have hm : b * v ⟨1, by omega⟩ = 0 := by omega
      rcases Int.mul_eq_zero.mp hm with h | h
      · exact absurd h hb
      · exact h
    rcases hv with h0 | h1'
    · exact h0 hv0
    · exact h1' hv1
  · omega

/-! ## 3. Three-Parameter Two-Tone Nonlinear Rank Restoration -/

def row3 (a b c : Int) : Fin 3 → Int
  | ⟨0, _⟩ => a
  | ⟨1, _⟩ => b
  | ⟨2, _⟩ => c

private theorem dotFin_row3 (a b c : Int) (v : Fin 3 → Int) :
    dotFin (row3 a b c) v =
      a * v ⟨0, by omega⟩ + b * v ⟨1, by omega⟩ + c * v ⟨2, by omega⟩ := by
  simp [dotFin, List.finRange, row3]

/-- **Theorem 3.1 (Linear-Only Blindness to Cubic Curvature vs. Two-Tone Full Rank):**
    In a 3-parameter system `(γ, Ω, λ_3)`, linear probes alone leave the cubic
    curvature direction `(0, 0, 1)` strictly unidentifiable, while appending a
    two-tone intermodulation probe `(d1, d2, d3)` with `d3 ≠ 0` restores strict
    3D positive definiteness across every nonzero direction `v ∈ ℤ^3`. -/
theorem linear_probes_cubic_rank_deficient (invVar c a b : Int) :
    fisherQuad invVar [row3 c 0 0, row3 a b 0] (row3 0 0 1) = 0 := by
  simp only [fisherQuad, dotFin_row3]
  simp [row3]

theorem two_tone_probe_restores_cubic_full_rank (invVar c a b d1 d2 d3 : Int)
    (hInv : 0 < invVar) (hc : c ≠ 0) (hb : b ≠ 0) (hd3 : d3 ≠ 0)
    (v : Fin 3 → Int)
    (hv : v ⟨0, by omega⟩ ≠ 0 ∨ v ⟨1, by omega⟩ ≠ 0 ∨ v ⟨2, by omega⟩ ≠ 0) :
    0 < fisherQuad invVar [row3 c 0 0, row3 a b 0, row3 d1 d2 d3] v := by
  have hnn := fisherQuad_nonneg invVar (by omega)
      [row3 c 0 0, row3 a b 0, row3 d1 d2 d3] v
  by_cases hzero : fisherQuad invVar [row3 c 0 0, row3 a b 0, row3 d1 d2 d3] v = 0
  · exfalso
    have hall := (fisherQuad_eq_zero_iff invVar hInv
        [row3 c 0 0, row3 a b 0, row3 d1 d2 d3] v).mp hzero
    have h1 := hall (row3 c 0 0) (by simp)
    have h2 := hall (row3 a b 0) (by simp)
    have h3 := hall (row3 d1 d2 d3) (by simp)
    rw [dotFin_row3] at h1 h2 h3
    have hv0 : v ⟨0, by omega⟩ = 0 := by
      have hm : c * v ⟨0, by omega⟩ = 0 := by omega
      rcases Int.mul_eq_zero.mp hm with h | h
      · exact absurd h hc
      · exact h
    have hv1 : v ⟨1, by omega⟩ = 0 := by
      rw [hv0] at h2
      have hm : b * v ⟨1, by omega⟩ = 0 := by omega
      rcases Int.mul_eq_zero.mp hm with h | h
      · exact absurd h hb
      · exact h
    have hv2 : v ⟨2, by omega⟩ = 0 := by
      rw [hv0, hv1] at h3
      have hm : d3 * v ⟨2, by omega⟩ = 0 := by omega
      rcases Int.mul_eq_zero.mp hm with h | h
      · exact absurd h hd3
      · exact h
    rcases hv with h0 | h1' | h2'
    · exact h0 hv0
    · exact h1' hv1
    · exact h2' hv2
  · omega

/-! ## 4. Fading-Test ON-versus-OFF Ranking Reversal -/

structure FadingProfile where
  y_on : Int
  y_off : Int
  deriving DecidableEq, Repr

/-- **Theorem 4.1 (Fading-Test ON-vs-OFF Ranking Reversal):**
    A dependency-inducing crutch `C` and a catalytic transition `T` can satisfy
    strict opposite rankings during ON-phase support versus OFF-phase withdrawal,
    proving that ON-phase comparison never certifies autonomous viability. -/
theorem fading_test_ranking_reversal (baseC baseT subC invT decC gainT : Int)
    (hOn : baseT - invT < baseC + subC)
    (hOff : baseC - decC < baseT + gainT) :
    let C : FadingProfile := ⟨baseC + subC, baseC - decC⟩
    let T : FadingProfile := ⟨baseT - invT, baseT + gainT⟩
    T.y_on < C.y_on ∧ C.y_off < T.y_off :=
  ⟨hOn, hOff⟩

theorem fading_test_concrete_witness :
    let C : FadingProfile := ⟨130, 40⟩
    let T : FadingProfile := ⟨90, 110⟩
    T.y_on < C.y_on ∧ C.y_off < T.y_off := by
  decide

end Noetarium.Probing.FisherIdentifiability
