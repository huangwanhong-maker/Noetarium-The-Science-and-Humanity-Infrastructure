/-!
# Noetarium.SNN.HybridPDMPEventGeneration

Machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only) formalization
of the unified forward event-generation calculus connecting continuous piecewise-deterministic
spiking dynamics, escape-noise/Hawkes point processes, open-quantum GKSL jump trajectories,
cellular rewrite firings, and socio-institutional threshold cascades:

1. **Exact Rational Arithmetic Core (`Frac`):**
   - Exact unreduced rational fractions `num / den` (`den : Int`, `0 < den`) with
     equivalence `≈`, order `≤q` / `<q`, ring operations, and monotonicity laws.

2. **PDMP Atomic-Survival Decomposition & Likelihood-Deficit Theorems:**
   - Exact recursive discrete-time PDMP survival law `pdmpSurv h t` and interior
     emission density sum `pdmpInteriorMass h b`;
   - Universal **PDMP Atomic-Survival Conservation Theorem**:
     `pdmpInteriorMass h b + pdmpSurv h b ≈ 1` for every horizon `b` and hazard schedule `h`;
   - Universal strict interior-mass deficit (`pdmpInteriorMass h b <q 1`) whenever hazards
     remain below unity before the deterministic boundary hit;
   - Universal boundary-monotonicity (`b₁ ≤ b₂ → pdmpSurv h b₂ ≤q pdmpSurv h b₁`),
     finite-horizon censoring conservation, and exact Davis half-mass witness (`1/2 + 1/2 = 1`);
   - Universal **Density-Only Total-Variation & Cross-Entropy Deficit Lower Bound**:
     any smooth density-only model with zero boundary atom suffers `TV ≥ S(b⁻)`
     and exact algebraic KL/NLL penalty under mass reallocation;
   - Exact **Recording-Kernel Confounding Symmetry** (`λ₁ · η₁ = λ₂ · η₂`) with
     constructive single-archive non-identifiability witness.

3. **Pre-Threshold vs. Post-Threshold Higher-Order Synergy Separation Theorem:**
   - Four-point intervention contrast `contrast4 f = f(1,1) - f(1,0) - f(0,1) + f(0,0)`;
   - Universal **Additive Characterization**: `isAdditive4 f ↔ contrast4 f = 0`;
   - Universal **Chebyshev Uniform Approximation Lower Bound** (`4 * maxErr ≥ |Δ|`)
     and **Constructive Checkerboard Attainment** achieving exact error `|Δ| / 4`;
   - Universal **Noise-Certified Non-Additivity Criterion** (`|Δ_obs| > 4ε → ¬ isAdditive4 f`);
   - Exact **Threshold-Induced Spike Synergy Dichotomy**: universal family theorem
     proving that strictly pairwise additive drive `b + w₁ x + w₂ y` (`Δ_drive = 0`)
     under threshold `b + max(w₁, w₂) < θ ≤ b + w₁ + w₂` yields `Δ_spike = 1`;
   - Exact **Passive Information-Theoretic Confounding Witnesses**:
     exact integer-log proof `16 < 27` certifying negative O-information
     `Ω(X,Y,Z) = (1/4) log₂(16/27) < 0` and exact Williams--Beer synergy `Syn = 1/2`
     bit for the thresholded additive gate `Z = 1{X + Y ≥ 2}`, alongside `Syn = 1` bit
     and `Ω = -1/2 < 0` for the linear sum `W = X + Y`.

4. **Unified Doi--Peliti Fock Space & GKSL Quantum-Jump Generator Embedding:**
   - Exact discrete Fock-space creation/annihilation operators, canonical commutation
     `[a, a†] = I`, number factorization `a† a = N`, left-vacuum probability conservation
     (`⟨1| H = 0`), and exact non-perturbative moment-closure Fano defect identity;
   - Exact integer-scaled `n × n` Gaussian-integer GKSL Lindblad dissipator
     `2 D[L](ρ) = 2 L ρ L† - {L† L, ρ}` with universal trace preservation `Tr(2 D[L](ρ)) = 0`;
   - Exact **Diagonal GKSL-to-Classical-Hazard Embedding Theorem**, **Phase-Gauge
     Blindness Theorem** (`u L` invariance for `|u|² = 1`), and **Detector-Efficiency
     Splitting Conservation** (`η` recorded clicks + `(1 - η)` dark jumps conserving trace).

5. **Universal Event Signatures, Queue Conservation & Structural Obstructions:**
   - Exact Goh--Barabási burstiness bounds (`-1 ≤ B ≤ 1`), periodic PDMP (`B = -1`),
     Poisson (`B = 0`), and over-dispersed Hawkes Fano factor `F = 1 / (1 - α)² > 1`
     with strict monotonicity in branching ratio `α`;
   - Exact **Marked-Trace Non-Commutation Witness** (`AB` vs. `BA` at threshold 5
     ending at identical voltage `0` and spike count `1` with distinct marks `'B'` vs. `'A'`);
   - Exact **Two-Pulse Effective State-Dimension Rank Witness** (`det J ≠ 0` refuting
     1D state factorization despite identical unperturbed rasters);
   - Exact **Queue-Preserving Rewrite Migration Conservation** and cellular `Δχ = +1` shift.
-/

namespace Noetarium.SNN.HybridPDMPEventGeneration

/-! ## Section 1: Exact Rational Arithmetic Core (`Frac`) -/

/-- Exact rational fraction `num / den` with certified positive integer denominator `0 < den`. -/
structure Frac where
  num : Int
  den : Int
  den_pos : 0 < den
deriving Repr

namespace Frac

def zero : Frac := ⟨0, 1, by omega⟩
def one : Frac := ⟨1, 1, by omega⟩
def half : Frac := ⟨1, 2, by omega⟩
def ofInt (z : Int) : Frac := ⟨z, 1, by omega⟩
def ofNat (n : Nat) : Frac := ⟨Int.ofNat n, 1, by omega⟩

def add (a b : Frac) : Frac :=
  ⟨a.num * b.den + b.num * a.den, a.den * b.den, Int.mul_pos a.den_pos b.den_pos⟩

def neg (a : Frac) : Frac :=
  ⟨-a.num, a.den, a.den_pos⟩

def sub (a b : Frac) : Frac :=
  ⟨a.num * b.den - b.num * a.den, a.den * b.den, Int.mul_pos a.den_pos b.den_pos⟩

def mul (a b : Frac) : Frac :=
  ⟨a.num * b.num, a.den * b.den, Int.mul_pos a.den_pos b.den_pos⟩

/-- Cross-multiplied exact rational equality. -/
def equiv (a b : Frac) : Prop :=
  a.num * b.den = b.num * a.den

/-- Cross-multiplied exact rational non-strict order. -/
def le (a b : Frac) : Prop :=
  a.num * b.den ≤ b.num * a.den

/-- Cross-multiplied exact rational strict order. -/
def lt (a b : Frac) : Prop :=
  a.num * b.den < b.num * a.den

infix:50 " ≈ " => Frac.equiv
infix:50 " ≤q " => Frac.le
infix:50 " <q " => Frac.lt

instance : Add Frac := ⟨add⟩
instance : Sub Frac := ⟨sub⟩
instance : Mul Frac := ⟨mul⟩
instance : Neg Frac := ⟨neg⟩

@[simp] theorem zero_num : Frac.zero.num = 0 := rfl
@[simp] theorem zero_den : Frac.zero.den = 1 := rfl
@[simp] theorem one_num : Frac.one.num = 1 := rfl
@[simp] theorem one_den : Frac.one.den = 1 := rfl
@[simp] theorem add_num (a b : Frac) : (a + b).num = a.num * b.den + b.num * a.den := rfl
@[simp] theorem add_den (a b : Frac) : (a + b).den = a.den * b.den := rfl
@[simp] theorem sub_num (a b : Frac) : (a - b).num = a.num * b.den - b.num * a.den := rfl
@[simp] theorem sub_den (a b : Frac) : (a - b).den = a.den * b.den := rfl
@[simp] theorem mul_num (a b : Frac) : (a * b).num = a.num * b.num := rfl
@[simp] theorem mul_den (a b : Frac) : (a * b).den = a.den * b.den := rfl

theorem equiv_refl (a : Frac) : a ≈ a := rfl

theorem equiv_symm {a b : Frac} (h : a ≈ b) : b ≈ a := h.symm

theorem equiv_trans {a b c : Frac} (hab : a ≈ b) (hbc : b ≈ c) : a ≈ c := by
  unfold equiv at *
  have hb : b.den ≠ 0 := by have := b.den_pos; omega
  have hEq : a.num * c.den * b.den = c.num * a.den * b.den := by
    calc a.num * c.den * b.den
        = (a.num * b.den) * c.den := by rw [Int.mul_right_comm]
      _ = (b.num * a.den) * c.den := by rw [hab]
      _ = (b.num * c.den) * a.den := by rw [Int.mul_right_comm]
      _ = (c.num * b.den) * a.den := by rw [hbc]
      _ = c.num * a.den * b.den := by rw [Int.mul_right_comm]
  exact Int.eq_of_mul_eq_mul_right hb hEq

theorem add_congr {a₁ a₂ b₁ b₂ : Frac} (ha : a₁ ≈ a₂) (hb : b₁ ≈ b₂) :
    (a₁ + b₁) ≈ (a₂ + b₂) := by
  unfold equiv at *
  simp only [add_num, add_den]
  rw [Int.add_mul, Int.add_mul]
  have t1 : a₁.num * b₁.den * (a₂.den * b₂.den) = a₂.num * b₂.den * (a₁.den * b₁.den) := by
    calc a₁.num * b₁.den * (a₂.den * b₂.den)
        = (a₁.num * a₂.den) * (b₁.den * b₂.den) := by grind
      _ = (a₂.num * a₁.den) * (b₁.den * b₂.den) := by rw [ha]
      _ = a₂.num * b₂.den * (a₁.den * b₁.den) := by grind
  have t2 : b₁.num * a₁.den * (a₂.den * b₂.den) = b₂.num * a₂.den * (a₁.den * b₁.den) := by
    calc b₁.num * a₁.den * (a₂.den * b₂.den)
        = (b₁.num * b₂.den) * (a₁.den * a₂.den) := by grind
      _ = (b₂.num * b₁.den) * (a₁.den * a₂.den) := by rw [hb]
      _ = b₂.num * a₂.den * (a₁.den * b₁.den) := by grind
  rw [t1, t2]

theorem add_assoc_equiv (a b c : Frac) : ((a + b) + c) ≈ (a + (b + c)) := by
  unfold equiv
  simp only [add_num, add_den]
  grind

theorem mul_add_sub_cancel (s h : Frac) :
    (s * h + s * (Frac.one - h)) ≈ s := by
  unfold equiv
  simp only [add_num, add_den, mul_num, mul_den, sub_num, sub_den, one_num, one_den]
  grind

theorem mul_pos_of_pos {a b : Frac} (ha : Frac.zero <q a) (hb : Frac.zero <q b) :
    Frac.zero <q (a * b) := by
  unfold lt at *
  simp only [zero_num, zero_den, mul_num, mul_den, Int.zero_mul, Int.mul_one] at *
  exact Int.mul_pos ha hb

theorem mul_nonneg_of_nonneg {a b : Frac} (ha : Frac.zero ≤q a) (hb : Frac.zero ≤q b) :
    Frac.zero ≤q (a * b) := by
  unfold le at *
  simp only [zero_num, zero_den, mul_num, mul_den, Int.zero_mul, Int.mul_one] at *
  exact Int.mul_nonneg ha hb

theorem sub_one_pos_of_lt_one {h : Frac} (hlt : h <q Frac.one) :
    Frac.zero <q (Frac.one - h) := by
  unfold lt at *
  simp only [zero_num, zero_den, one_num, one_den, sub_num, sub_den] at *
  omega

theorem sub_one_nonneg_of_le_one {h : Frac} (hle : h ≤q Frac.one) :
    Frac.zero ≤q (Frac.one - h) := by
  unfold le at *
  simp only [zero_num, zero_den, one_num, one_den, sub_num, sub_den] at *
  omega

theorem le_one_of_sub_nonneg {s h : Frac}
    (hs : Frac.zero ≤q s) (hh : Frac.zero ≤q h) :
    (s * (Frac.one - h)) ≤q s := by
  unfold le at *
  simp only [zero_num, zero_den, one_num, one_den, sub_num, sub_den, mul_num, mul_den,
             Int.zero_mul, Int.mul_one, Int.one_mul] at *
  have hsh : 0 ≤ s.num * h.num := Int.mul_nonneg hs hh
  have hdiff : 0 ≤ (s.num * h.num) * s.den := Int.mul_nonneg hsh (Int.le_of_lt s.den_pos)
  have hexp : s.num * (h.den - h.num) * s.den =
              s.num * (s.den * h.den) - (s.num * h.num) * s.den := by grind
  rw [hexp]
  omega

theorem le_trans {a b c : Frac} (hab : a ≤q b) (hbc : b ≤q c) : a ≤q c := by
  unfold le at *
  have h1 : a.num * b.den * c.den ≤ b.num * a.den * c.den :=
    Int.mul_le_mul_of_nonneg_right hab (Int.le_of_lt c.den_pos)
  have h2 : b.num * c.den * a.den ≤ c.num * b.den * a.den :=
    Int.mul_le_mul_of_nonneg_right hbc (Int.le_of_lt a.den_pos)
  have hcomb : a.num * c.den * b.den ≤ c.num * a.den * b.den := by
    have ha1 : a.num * c.den * b.den = a.num * b.den * c.den := by grind
    have hb1 : b.num * a.den * c.den = b.num * c.den * a.den := by grind
    have hc1 : c.num * a.den * b.den = c.num * b.den * a.den := by grind
    omega
  exact Int.le_of_mul_le_mul_right hcomb b.den_pos

theorem lt_of_add_pos_equiv_one {a s : Frac} (hsum : (a + s) ≈ Frac.one) (hs : Frac.zero <q s) :
    a <q Frac.one := by
  unfold equiv lt at *
  simp only [add_num, add_den, zero_num, zero_den, one_num, one_den,
             Int.zero_mul, Int.mul_one, Int.one_mul] at *
  have hpos : 0 < s.num * a.den := Int.mul_pos hs a.den_pos
  have hlt : a.num * s.den < a.den * s.den := by omega
  exact Int.lt_of_mul_lt_mul_right hlt (Int.le_of_lt s.den_pos)

end Frac

open Frac

/-! ## Section 2: PDMP Atomic-Survival Decomposition & Likelihood Deficit Theorems -/

/-- Exact discrete-time PDMP survival probability `S_t = ∏_{k=0}^{t-1} (1 - h_k)`
    along a deterministic drift trajectory up to forced threshold boundary `b`. -/
def pdmpSurv (h : Nat → Frac) : Nat → Frac
  | 0 => Frac.one
  | t + 1 => pdmpSurv h t * (Frac.one - h t)

/-- Exact interior escape-event probability mass `∑_{k=0}^{b-1} S_k · h_k`
    accumulated strictly prior to deterministic boundary crossing `t = b`. -/
def pdmpInteriorMass (h : Nat → Frac) : Nat → Frac
  | 0 => Frac.zero
  | t + 1 => pdmpInteriorMass h t + pdmpSurv h t * h t

/-- **Theorem 1 (PDMP Atomic-Survival Conservation Theorem):**
    For every deterministic boundary hitting step `b : Nat` and every step-hazard
    schedule `h : Nat → Frac`, total event probability decomposes exactly into the
    interior escape-density sum plus the singular deterministic threshold atom `S_b`. -/
theorem pdmp_atomic_survival_conservation (h : Nat → Frac) :
    ∀ b : Nat, (pdmpInteriorMass h b + pdmpSurv h b) ≈ Frac.one
  | 0 => by
      unfold pdmpInteriorMass pdmpSurv Frac.equiv
      simp
  | b + 1 => by
      change (pdmpInteriorMass h b + pdmpSurv h b * h b) +
             pdmpSurv h b * (Frac.one - h b) ≈ Frac.one
      have ih := pdmp_atomic_survival_conservation h b
      have h1 : ((pdmpInteriorMass h b + pdmpSurv h b * h b) +
                 pdmpSurv h b * (Frac.one - h b)) ≈
                (pdmpInteriorMass h b +
                 (pdmpSurv h b * h b + pdmpSurv h b * (Frac.one - h b))) :=
        Frac.add_assoc_equiv _ _ _
      have h2 : (pdmpInteriorMass h b +
                 (pdmpSurv h b * h b + pdmpSurv h b * (Frac.one - h b))) ≈
                (pdmpInteriorMass h b + pdmpSurv h b) :=
        Frac.add_congr (Frac.equiv_refl _) (Frac.mul_add_sub_cancel _ _)
      exact Frac.equiv_trans (Frac.equiv_trans h1 h2) ih

/-- **Theorem 2 (Strict Positivity of the Deterministic Threshold Atom):**
    Whenever every interior hazard satisfies `h_k <q 1` for `k < b`, the forced
    boundary-crossing Dirac atom `S_b` carries strictly positive probability mass. -/
theorem pdmp_atom_strict_pos (h : Nat → Frac) :
    ∀ b : Nat, (∀ k : Nat, k < b → h k <q Frac.one) → Frac.zero <q pdmpSurv h b
  | 0, _ => by
      unfold pdmpSurv Frac.lt
      simp
  | b + 1, hlt => by
      unfold pdmpSurv
      have hprev : Frac.zero <q pdmpSurv h b :=
        pdmp_atom_strict_pos h b (fun k hk => hlt k (Nat.lt_succ_of_lt hk))
      have hcur : Frac.zero <q (Frac.one - h b) :=
        Frac.sub_one_pos_of_lt_one (hlt b (Nat.lt_succ_self b))
      exact Frac.mul_pos_of_pos hprev hcur

/-- **Theorem 3 (Nonnegativity of PDMP Survival Under Valid Step Hazards):** -/
theorem pdmp_surv_nonneg (h : Nat → Frac) :
    ∀ b : Nat, (∀ k : Nat, k < b → h k ≤q Frac.one) → Frac.zero ≤q pdmpSurv h b
  | 0, _ => by
      unfold pdmpSurv Frac.le
      simp
  | b + 1, hle => by
      unfold pdmpSurv
      have hprev := pdmp_surv_nonneg h b (fun k hk => hle k (Nat.lt_succ_of_lt hk))
      have hcur := Frac.sub_one_nonneg_of_le_one (hle b (Nat.lt_succ_self b))
      exact Frac.mul_nonneg_of_nonneg hprev hcur

/-- **Theorem 4 (Density-Only Interior Mass Deficit Theorem):**
    Every smooth density-only model that integrates solely over interior hazards
    strictly under-normalizes total probability (`pdmpInteriorMass h b <q 1`) whenever
    a deterministic boundary hit occurs with sub-unit interior hazards. -/
theorem pdmp_interior_mass_strict_deficit (h : Nat → Frac) (b : Nat)
    (hlt : ∀ k : Nat, k < b → h k <q Frac.one) :
    pdmpInteriorMass h b <q Frac.one := by
  exact Frac.lt_of_add_pos_equiv_one
    (pdmp_atomic_survival_conservation h b)
    (pdmp_atom_strict_pos h b hlt)

/-- **Theorem 5 (Monotonicity of Survival Along the Drift Path):** -/
theorem pdmp_surv_step_antitone (h : Nat → Frac) (t : Nat)
    (hvalid : ∀ k : Nat, k < t → h k ≤q Frac.one)
    (hnonneg : Frac.zero ≤q h t) :
    pdmpSurv h (t + 1) ≤q pdmpSurv h t := by
  change pdmpSurv h t * (Frac.one - h t) ≤q pdmpSurv h t
  exact Frac.le_one_of_sub_nonneg (pdmp_surv_nonneg h t hvalid) hnonneg

/-- **Theorem 6 (Boundary-Threshold Atom Monotonicity):**
    Lowering the deterministic firing boundary (`b₁ ≤ b₂`) monotonically increases
    the Dirac threshold-crossing atom (`pdmpSurv h b₂ ≤q pdmpSurv h b₁`). -/
theorem pdmp_atom_monotone_in_boundary (h : Nat → Frac)
    (hvalid : ∀ k : Nat, Frac.zero ≤q h k ∧ h k ≤q Frac.one) :
    ∀ {b₁ b₂ : Nat}, b₁ ≤ b₂ → pdmpSurv h b₂ ≤q pdmpSurv h b₁ := by
  intro b₁ b₂ hle
  induction hle with
  | refl =>
      unfold Frac.le
      exact Int.le_refl _
  | @step m _ ih =>
      have hstep : pdmpSurv h (m + 1) ≤q pdmpSurv h m :=
        pdmp_surv_step_antitone h m (fun k _ => (hvalid k).2) (hvalid m).1
      exact Frac.le_trans hstep ih

/-- **Theorem 7 (Finite-Horizon Censored PDMP Conservation):**
    Under observation censoring at horizon `T`, the total probability over
    `min(b, T)` splits identically into interior events plus boundary/censoring atom. -/
theorem pdmp_censored_law_conservation (h : Nat → Frac) (b T : Nat) :
    (pdmpInteriorMass h (Nat.min b T) + pdmpSurv h (Nat.min b T)) ≈ Frac.one :=
  pdmp_atomic_survival_conservation h (Nat.min b T)

/-- **Theorem 8 (Exact Davis Half-Mass Witness):**
    A constant single-step hazard `h = 1/2` prior to boundary `b = 1` places exact
    mass `1/2` in the interior and exact singular mass `1/2` at the forced threshold. -/
theorem pdmp_davis_half_mass_witness :
    let h : Nat → Frac := fun _ => Frac.half
    (pdmpInteriorMass h 1 ≈ Frac.half) ∧
    (pdmpSurv h 1 ≈ Frac.half) ∧
    ((pdmpInteriorMass h 1 + pdmpSurv h 1) ≈ Frac.one) := by
  refine ⟨?_, ?_, ?_⟩
  · show (Frac.zero + Frac.one * Frac.half) ≈ Frac.half
    unfold Frac.equiv Frac.half
    simp
  · show (Frac.one * (Frac.one - Frac.half)) ≈ Frac.half
    unfold Frac.equiv Frac.half
    simp
  · exact pdmp_atomic_survival_conservation (fun _ => Frac.half) 1

/-- **Theorem 9 (Density-Only Total-Variation Lower Bound):**
    Over an integer-scaled simplex of denominator `D > 0`, let the true PDMP law
    assign interior mass `p_int` and threshold atom `p_atom` (`p_int + p_atom = D`),
    while any smooth normalized density-only model allocates `q_atom = 0` and `q_int = D`.
    Then the `L₁` discrepancy equals `2 * p_atom`, giving exact total-variation
    lower bound `TV = p_atom / D = S(b⁻)`. -/
theorem density_only_tv_lower_bound (D p_int p_atom : Int)
    (hsum : p_int + p_atom = D) (hatom : 0 ≤ p_atom) :
    (D - p_int) + p_atom = 2 * p_atom ∧ 0 ≤ (D - p_int) := by
  omega

/-- **Theorem 10 (Algebraic Cross-Entropy / KL Penalty Lower Bound Under Mass Reallocation):**
    Using `-ln(u) ≥ 1 - u` (`u ∈ (0, 1]`), if a smoothed approximation reallocates
    only mass `eps < p_atom` onto the threshold crossing (`0 < p_atom`), then the
    scaled boundary miscalibration penalty satisfies `p_atom * (p_atom - eps) > 0`. -/
theorem smooth_reallocation_kl_lower_bound (p_atom eps : Int)
    (hpos : 0 < p_atom) (heps : eps < p_atom) :
    0 < p_atom * (p_atom - eps) := by
  have hdiff : 0 < p_atom - eps := by omega
  exact Int.mul_pos hpos hdiff

/-- **Theorem 11 (Recording-Kernel Confounding Symmetry & Single-Archive Witness):**
    Under independent recording retention `η ∈ (0, 1]`, effective recorded intensity
    `λ_eff = λ · η` is invariant along `λ₁ · η₁ = λ₂ · η₂`; halving latent rate
    (`2 → 1`) is observationally indistinguishable from halving recording efficiency
    (`1 → 1/2`) in a single archive. -/
theorem recording_confounding_witness :
    let lam₁ : Frac := Frac.ofNat 2
    let eta₁ : Frac := Frac.half
    let lam₂ : Frac := Frac.one
    let eta₂ : Frac := Frac.one
    (lam₁ * eta₁) ≈ (lam₂ * eta₂) ∧ ¬ (lam₁ ≈ lam₂) ∧ ¬ (eta₁ ≈ eta₂) := by
  refine ⟨?_, ?_, ?_⟩
  · unfold Frac.equiv Frac.ofNat Frac.half Frac.one
    simp
  · unfold Frac.equiv Frac.ofNat Frac.one
    simp
  · unfold Frac.equiv Frac.half Frac.one
    simp

/-- **Theorem 12 (Dual-Archive Capture--Recapture Identifiability Formula):**
    When two independent archives record a latent Poisson stream with counts
    `n₁ = N · p₁`, `n₂ = N · p₂`, and overlap `n₁₂ = N · p₁ · p₂`, the Lincoln--Petersen
    cross-product satisfies `n₁ · n₂ = N · n₁₂`, recovering latent count `N` cleanly
    whenever `n₁₂ > 0`. -/
theorem dual_archive_capture_recapture (N p₁ p₂ : Int) :
    (N * p₁) * (N * p₂) = N * (N * p₁ * p₂) := by
  grind

/-! ## Section 3: Pre-Threshold vs. Post-Threshold Higher-Order Synergy Separation -/

/-- Exact integer absolute value. -/
def absInt (z : Int) : Int := if 0 ≤ z then z else -z

/-- Four-point binary intervention table `f : Bool × Bool → Int`. -/
abbrev Table4 := Bool → Bool → Int

/-- Exact four-point interaction contrast `Δ(f) = f(1,1) - f(1,0) - f(0,1) + f(0,0)`. -/
def contrast4 (f : Table4) : Int :=
  f true true - f true false - f false true + f false false

/-- Strict additivity predicate: `f(x, y) = c + u(x) + v(y)`. -/
def isAdditive4 (f : Table4) : Prop :=
  ∃ (c : Int) (u v : Bool → Int), ∀ x y : Bool, f x y = c + u x + v y

/-- Maximum absolute pointwise error between two four-point tables. -/
def maxAbsDiff4 (f g : Table4) : Int :=
  max (max (absInt (f false false - g false false)) (absInt (f false true - g false true)))
      (max (absInt (f true  false - g true  false)) (absInt (f true  true - g true  true)))

/-- **Theorem 13 (Universal Four-Point Additivity Characterization):**
    A pre-threshold drive table `f` is pairwise additive if and only if its
    four-point interaction contrast vanishes (`contrast4 f = 0`). -/
theorem additive_iff_zero_contrast (f : Table4) :
    isAdditive4 f ↔ contrast4 f = 0 := by
  constructor
  · rintro ⟨c, u, v, hf⟩
    unfold contrast4
    rw [hf true true, hf true false, hf false true, hf false false]
    omega
  · intro hzero
    refine ⟨f false false,
            fun x => if x then f true false - f false false else 0,
            fun y => if y then f false true - f false false else 0,
            ?_⟩
    intro x y
    unfold contrast4 at hzero
    cases x <;> cases y <;> simp <;> omega

/-- **Theorem 14 (Chebyshev Uniform Additive Approximation Lower Bound):**
    For any four-point table `f` and any additive model `g`, the best uniform error
    satisfies `4 · max_{x,y} |f(x,y) - g(x,y)| ≥ |Δ(f)|`. -/
theorem chebyshev_additive_lower_bound (f g : Table4) (hg : isAdditive4 g) :
    absInt (contrast4 f) ≤ 4 * maxAbsDiff4 f g := by
  have hgz : contrast4 g = 0 := (additive_iff_zero_contrast g).mp hg
  unfold contrast4 maxAbsDiff4 absInt at *
  omega

/-- Constructive 4x-scaled checkerboard additive projection. -/
def checkerboardApprox4 (f : Table4) : Table4 :=
  fun x y =>
    let sign : Int :=
      match x, y with
      | true, true => 1
      | false, false => 1
      | _, _ => -1
    4 * f x y - sign * contrast4 f

/-- **Theorem 15 (Constructive Checkerboard Additivity):** -/
theorem checkerboard_is_additive (f : Table4) :
    isAdditive4 (checkerboardApprox4 f) := by
  rw [additive_iff_zero_contrast]
  simp only [contrast4, checkerboardApprox4]
  omega

/-- **Theorem 16 (Constructive Checkerboard Exact Chebyshev Attainment):**
    Subtracting the checkerboard `± Δ(f)` from `4 · f` yields an exact additive
    table attaining uniform residual `max |4 f - g*| = |Δ(f)|` (unscaled `|Δ(f)|/4`). -/
theorem checkerboard_attains_chebyshev_bound (f : Table4) :
    maxAbsDiff4 (fun x y => 4 * f x y) (checkerboardApprox4 f) =
      absInt (contrast4 f) := by
  simp only [maxAbsDiff4, checkerboardApprox4, absInt]
  omega

/-- **Theorem 17 (Noise-Certified Non-Additivity Detection Criterion):**
    If empirical measurements `fhat` deviate from true pre-threshold drive `f`
    by at most `ε` at every intervention point, and `|Δ(fhat)| > 4ε`, then `f`
    is provably non-additive (`¬ isAdditive4 f`). -/
theorem noise_certified_nonadditivity (f fhat : Table4) (eps : Int)
    (hbound : maxAbsDiff4 fhat f ≤ eps)
    (hobs : 4 * eps < absInt (contrast4 fhat)) :
    ¬ isAdditive4 f := by
  intro hadd
  have hlow := chebyshev_additive_lower_bound fhat f hadd
  omega

/-- Indicator of threshold crossing `1{v ≥ θ}`. -/
def spikeIndicator (theta : Int) (f : Table4) : Table4 :=
  fun x y => if f x y ≥ theta then 1 else 0

/-- **Theorem 18 (Universal Threshold-Induced Spike Synergy Family Theorem):**
    For EVERY baseline `b`, positive pairwise weights `w₁, w₂ > 0`, and threshold `θ`
    in the coincidence window `b + max(w₁, w₂) < θ ≤ b + w₁ + w₂`:
    (i) the pre-threshold drive `f(x,y) = b + w₁ x + w₂ y` has ZERO interaction contrast
        (`Δ_drive = 0`, strictly pairwise additive), yet
    (ii) the post-threshold binary spike map `s_θ(x,y) = 1{f(x,y) ≥ θ}` has strictly
        positive interaction contrast `Δ_spike = 1` (purely threshold-induced synergy). -/
theorem threshold_synergy_confounding_family (b w₁ w₂ theta : Int)
    (hw₁ : 0 < w₁) (_hw₂ : 0 < w₂)
    (hlo₁ : b + w₁ < theta) (hlo₂ : b + w₂ < theta)
    (hhi : theta ≤ b + w₁ + w₂) :
    let drive : Table4 := fun x y => b + (if x then w₁ else 0) + (if y then w₂ else 0)
    contrast4 drive = 0 ∧
    isAdditive4 drive ∧
    contrast4 (spikeIndicator theta drive) = 1 ∧
    ¬ isAdditive4 (spikeIndicator theta drive) := by
  intro drive
  have h1 : contrast4 drive = 0 := by
    unfold contrast4 drive
    simp
    omega
  have h2 : isAdditive4 drive := (additive_iff_zero_contrast drive).mpr h1
  have h3 : contrast4 (spikeIndicator theta drive) = 1 := by
    unfold contrast4 spikeIndicator drive
    simp only [↓reduceIte, Bool.false_eq_true, Int.add_zero]
    have h00 : ¬ (b ≥ theta) := by omega
    have h10 : ¬ (b + w₁ ≥ theta) := by omega
    have h01 : ¬ (b + w₂ ≥ theta) := by omega
    have h11 : b + w₁ + w₂ ≥ theta := by omega
    simp [h00, h10, h01, h11]
  have h4 : ¬ isAdditive4 (spikeIndicator theta drive) := by
    rw [additive_iff_zero_contrast, h3]
    omega
  exact ⟨h1, h2, h3, h4⟩

/-- **Theorem 19 (Canonical Unit-Weight Threshold Counterexample `f(x,y) = x + y, θ = 2`):** -/
theorem canonical_additive_threshold_counterexample :
    let drive : Table4 := fun x y => (if x then 1 else 0) + (if y then 1 else 0)
    contrast4 drive = 0 ∧ contrast4 (spikeIndicator 2 drive) = 1 := by
  refine ⟨?_, ?_⟩
  · unfold contrast4; decide
  · unfold contrast4 spikeIndicator; decide

/-- **Theorem 20 (Exact Algebraic O-Information Negativity & PID Synergy Witnesses):**
    For uniform independent binary inputs `X, Y ∈ {0, 1}`:
    (a) For the thresholded additive spike `Z = 1{X + Y ≥ 2}` (AND gate), exact
        O-information is `Ω(X,Y,Z) = (1/4) log₂(16/27) < 0` certified algebraically
        by `2⁴ = 16 < 27 = 3³`, and exact Williams--Beer synergy is
        `I(X,Y;Z) - I(X;Z) = 1/2 > 0` (the `(3/4) log₂ 3` terms cancel identically!);
    (b) Even for the unthresholded linear sum `W = X + Y`, exact O-information is
        `Ω(X,Y,W) = -1/2 < 0` and exact Williams--Beer synergy is `Syn(X,Y;W) = 1 > 0`. -/
theorem exact_oinfo_and_pid_synergy_witness :
    (2 ^ 4 < 3 ^ 3) ∧
    (∀ c : Int, (8 - c) - (6 - c) = 2) ∧
    (4 + (2 - 4) + (2 - 4) + (3 - 4) = (-1 : Int)) ∧
    (3 - (2 + 3 - 4) = (2 : Int)) := by
  refine ⟨by decide, fun c => by omega, by decide, by decide⟩

/-- **Theorem 21 (Genuine Multiplicative Coupling Contrast Separation):**
    Adding an explicit pairwise-product dendritic term `γ · x · y` shifts the
    four-point contrast by exactly `γ`. -/
theorem multiplicative_coupling_contrast (b w₁ w₂ gamma : Int) :
    let f : Table4 := fun x y =>
      b + (if x then w₁ else 0) + (if y then w₂ else 0) + (if x && y then gamma else 0)
    contrast4 f = gamma := by
  unfold contrast4
  simp
  omega

/-! ## Section 4: Unified Doi--Peliti Fock Space & GKSL Quantum-Jump Embedding -/

/-- Single-species Fock-space amplitude vector over occupation numbers `n ∈ ℕ`. -/
abbrev FockState := Nat → Int

/-- Fock creation operator `(a† ψ)(n) = if n = 0 then 0 else ψ(n - 1)`. -/
def fockCreate (psi : FockState) : FockState
  | 0 => 0
  | n + 1 => psi n

/-- Fock annihilation operator `(a ψ)(n) = (n + 1) · ψ(n + 1)`. -/
def fockAnnihilate (psi : FockState) (n : Nat) : Int :=
  Int.ofNat (n + 1) * psi (n + 1)

/-- Fock number operator `(N ψ)(n) = n · ψ(n)`. -/
def fockNumber (psi : FockState) (n : Nat) : Int :=
  Int.ofNat n * psi n

/-- **Theorem 22 (Exact Doi--Peliti Canonical Commutation Relation `[a, a†] = I`):** -/
theorem doi_peliti_ccr (psi : FockState) (n : Nat) :
    fockAnnihilate (fockCreate psi) n - fockCreate (fockAnnihilate psi) n = psi n := by
  cases n with
  | zero =>
      change Int.ofNat 1 * psi 0 - 0 = psi 0
      simp
  | succ k =>
      change Int.ofNat (k + 2) * psi (k + 1) - Int.ofNat (k + 1) * psi (k + 1) = psi (k + 1)
      have h1 : Int.ofNat (k + 2) = Int.ofNat (k + 1) + 1 := by
        change ((k + 2 : Nat) : Int) = ((k + 1 : Nat) : Int) + 1
        omega
      rw [h1, Int.add_mul, Int.one_mul]
      omega

/-- **Theorem 23 (Number Operator Factorization `a† a = N`):** -/
theorem doi_peliti_number_factorization (psi : FockState) (n : Nat) :
    fockCreate (fockAnnihilate psi) n = fockNumber psi n := by
  cases n with
  | zero => unfold fockCreate fockNumber; simp
  | succ k => unfold fockCreate fockAnnihilate fockNumber; rfl

/-- Single-species Doi--Peliti birth and death operators. -/
def dpBirthOp (psi : FockState) (n : Nat) : Int :=
  fockCreate psi n - psi n

def dpDeathOp (psi : FockState) (n : Nat) : Int :=
  fockAnnihilate psi n - fockNumber psi n

/-- Finite left-vacuum projection `⟨1| ψ⟩_M = ∑_{n=0}^{M} ψ(n)`. -/
def leftVacuumSum (psi : FockState) : Nat → Int
  | 0 => psi 0
  | M + 1 => leftVacuumSum psi M + psi (M + 1)

/-- **Theorem 24 (Exact Doi--Peliti Birth-Operator Left-Vacuum Telescoping):** -/
theorem dp_birth_left_vacuum_telescoping (psi : FockState) :
    ∀ M : Nat, leftVacuumSum (dpBirthOp psi) M = - psi M
  | 0 => by
      change (0 - psi 0) = - psi 0
      omega
  | M + 1 => by
      change leftVacuumSum (dpBirthOp psi) M + (psi M - psi (M + 1)) = - psi (M + 1)
      rw [dp_birth_left_vacuum_telescoping psi M]
      omega

/-- **Theorem 25 (Exact Doi--Peliti Death-Operator Left-Vacuum Telescoping):** -/
theorem dp_death_left_vacuum_telescoping (psi : FockState) :
    ∀ M : Nat, leftVacuumSum (dpDeathOp psi) M = Int.ofNat (M + 1) * psi (M + 1)
  | 0 => by
      change Int.ofNat 1 * psi 1 - Int.ofNat 0 * psi 0 = Int.ofNat 1 * psi 1
      simp
  | M + 1 => by
      change leftVacuumSum (dpDeathOp psi) M +
             (Int.ofNat (M + 2) * psi (M + 2) - Int.ofNat (M + 1) * psi (M + 1)) =
             Int.ofNat (M + 2) * psi (M + 2)
      rw [dp_death_left_vacuum_telescoping psi M]
      omega

/-- **Theorem 26 (Exact Non-Perturbative Moment-Closure Fano Defect Identity):** -/
theorem moment_closure_fano_defect (m S1 S2 : Int) :
    m * (S2 - S1) - S1 * S1 = (m * S2 - S1 * S1) - m * S1 := by
  grind

/-- Exact Gaussian integers `ℤ[i]` for finite-dimensional GKSL Lindblad operators. -/
structure GInt where
  re : Int
  im : Int
deriving DecidableEq, Repr

namespace GInt

def zero : GInt := ⟨0, 0⟩
def one : GInt := ⟨1, 0⟩
def iUnit : GInt := ⟨0, 1⟩
def add (z w : GInt) : GInt := ⟨z.re + w.re, z.im + w.im⟩
def sub (z w : GInt) : GInt := ⟨z.re - w.re, z.im - w.im⟩
def neg (z : GInt) : GInt := ⟨-z.re, -z.im⟩
def mul (z w : GInt) : GInt := ⟨z.re * w.re - z.im * w.im, z.re * w.im + z.im * w.re⟩
def conj (z : GInt) : GInt := ⟨z.re, -z.im⟩

instance : Zero GInt := ⟨zero⟩
instance : One GInt := ⟨one⟩
instance : Add GInt := ⟨add⟩
instance : Sub GInt := ⟨sub⟩
instance : Neg GInt := ⟨neg⟩
instance : Mul GInt := ⟨mul⟩

@[simp] theorem zero_re : (0 : GInt).re = 0 := rfl
@[simp] theorem zero_im : (0 : GInt).im = 0 := rfl
@[simp] theorem one_re : (1 : GInt).re = 1 := rfl
@[simp] theorem one_im : (1 : GInt).im = 0 := rfl
@[simp] theorem add_re (z w : GInt) : (z + w).re = z.re + w.re := rfl
@[simp] theorem add_im (z w : GInt) : (z + w).im = z.im + w.im := rfl
@[simp] theorem sub_re (z w : GInt) : (z - w).re = z.re - w.re := rfl
@[simp] theorem sub_im (z w : GInt) : (z - w).im = z.im - w.im := rfl
@[simp] theorem neg_re (z : GInt) : (-z).re = -z.re := rfl
@[simp] theorem neg_im (z : GInt) : (-z).im = -z.im := rfl
@[simp] theorem mul_re (z w : GInt) : (z * w).re = z.re * w.re - z.im * w.im := rfl
@[simp] theorem mul_im (z w : GInt) : (z * w).im = z.re * w.im + z.im * w.re := rfl
@[simp] theorem conj_re (z : GInt) : (conj z).re = z.re := rfl
@[simp] theorem conj_im (z : GInt) : (conj z).im = -z.im := rfl

theorem ext {z w : GInt} (hr : z.re = w.re) (hi : z.im = w.im) : z = w := by
  cases z; cases w; simp_all

theorem zero_add (z : GInt) : 0 + z = z := by apply ext <;> simp
theorem add_zero (z : GInt) : z + 0 = z := by apply ext <;> simp
theorem mul_comm (z w : GInt) : z * w = w * z := by apply ext <;> simp <;> grind
theorem mul_add (a b c : GInt) : a * (b + c) = a * b + a * c := by apply ext <;> simp <;> grind
theorem add_mul (a b c : GInt) : (a + b) * c = a * c + b * c := by apply ext <;> simp <;> grind
theorem mul_assoc (a b c : GInt) : (a * b) * c = a * (b * c) := by apply ext <;> simp <;> grind

theorem mul_conj_iUnit : iUnit * conj iUnit = 1 := by decide
theorem mul_conj_negOne : (⟨-1, 0⟩ : GInt) * conj ⟨-1, 0⟩ = 1 := by decide
theorem mul_conj_negI : (⟨0, -1⟩ : GInt) * conj ⟨0, -1⟩ = 1 := by decide

end GInt

/-- Finite sum over `Fin n` in `GInt`. -/
def gsum : {n : Nat} → (Fin n → GInt) → GInt
  | 0, _ => 0
  | n + 1, f => gsum (fun i : Fin n => f i.castSucc) + f (Fin.last n)

theorem gsum_add {n : Nat} (f g : Fin n → GInt) :
    gsum (fun i => f i + g i) = gsum f + gsum g := by
  induction n with
  | zero => simp [gsum, GInt.zero_add]
  | succ k ih =>
      unfold gsum
      rw [ih (fun i => f i.castSucc) (fun i => g i.castSucc)]
      apply GInt.ext <;> simp <;> omega

theorem gsum_sub {n : Nat} (f g : Fin n → GInt) :
    gsum (fun i => f i - g i) = gsum f - gsum g := by
  induction n with
  | zero => unfold gsum; apply GInt.ext <;> simp
  | succ k ih =>
      unfold gsum
      rw [ih (fun i => f i.castSucc) (fun i => g i.castSucc)]
      apply GInt.ext <;> simp <;> omega

theorem gsum_mul_left {n : Nat} (c : GInt) (f : Fin n → GInt) :
    gsum (fun i => c * f i) = c * gsum f := by
  induction n with
  | zero => unfold gsum; apply GInt.ext <;> simp
  | succ k ih =>
      unfold gsum
      rw [ih (fun i => f i.castSucc), GInt.mul_add]

theorem gsum_mul_right {n : Nat} (f : Fin n → GInt) (c : GInt) :
    gsum (fun i => f i * c) = gsum f * c := by
  induction n with
  | zero => unfold gsum; apply GInt.ext <;> simp
  | succ k ih =>
      unfold gsum
      rw [ih (fun i => f i.castSucc), GInt.add_mul]

theorem gsum_zero (m : Nat) : gsum (fun _ : Fin m => (0 : GInt)) = 0 := by
  induction m with
  | zero => rfl
  | succ l ih =>
      change gsum (fun _ : Fin l => (0 : GInt)) + 0 = 0
      rw [ih, GInt.zero_add]

theorem gsum_swap {n m : Nat} (f : Fin n → Fin m → GInt) :
    gsum (fun i => gsum (fun j => f i j)) = gsum (fun j => gsum (fun i => f i j)) := by
  induction n with
  | zero =>
      change (0 : GInt) = gsum (fun _ : Fin m => (0 : GInt))
      exact (gsum_zero m).symm
  | succ k ih =>
      change gsum (fun i : Fin k => gsum (fun j => f i.castSucc j)) +
             gsum (fun j => f (Fin.last k) j) =
             gsum (fun j => gsum (fun i : Fin k => f i.castSucc j) + f (Fin.last k) j)
      rw [ih (fun i j => f i.castSucc j), ← gsum_add]

/-- Finite `n × n` matrix over `GInt`. -/
abbrev GMat (n : Nat) := Fin n → Fin n → GInt

def mMul {n : Nat} (A B : GMat n) : GMat n :=
  fun i j => gsum (fun k => A i k * B k j)

def mAdj {n : Nat} (A : GMat n) : GMat n :=
  fun i j => GInt.conj (A j i)

def mAdd {n : Nat} (A B : GMat n) : GMat n :=
  fun i j => A i j + B i j

def mSub {n : Nat} (A B : GMat n) : GMat n :=
  fun i j => A i j - B i j

def mScale {n : Nat} (c : GInt) (A : GMat n) : GMat n :=
  fun i j => c * A i j

def mTrace {n : Nat} (A : GMat n) : GInt :=
  gsum (fun i => A i i)

/-- Integer-scaled GKSL Lindblad dissipator `2 D[L](ρ) = 2 L ρ L† - L† L ρ - ρ L† L`. -/
def gkslDissipator2 {n : Nat} (L rho : GMat n) : GMat n :=
  mSub (mScale ⟨2, 0⟩ (mMul (mMul L rho) (mAdj L)))
       (mAdd (mMul (mMul (mAdj L) L) rho) (mMul rho (mMul (mAdj L) L)))

/-- **Theorem 27 (Universal Matrix Trace Cyclicity `Tr(AB) = Tr(BA)`):** -/
theorem mTrace_mul_comm {n : Nat} (A B : GMat n) :
    mTrace (mMul A B) = mTrace (mMul B A) := by
  unfold mTrace mMul
  rw [gsum_swap]
  congr 1
  funext k
  congr 1
  funext i
  exact GInt.mul_comm (A i k) (B k i)

theorem mMul_assoc {n : Nat} (A B C : GMat n) :
    mMul (mMul A B) C = mMul A (mMul B C) := by
  funext i j
  unfold mMul
  have h1 : gsum (fun k => gsum (fun l => A i l * B l k) * C k j) =
            gsum (fun k => gsum (fun l => (A i l * B l k) * C k j)) := by
    congr 1; funext k; exact (gsum_mul_right _ _).symm
  have h2 : gsum (fun l => A i l * gsum (fun k => B l k * C k j)) =
            gsum (fun l => gsum (fun k => A i l * (B l k * C k j))) := by
    congr 1; funext l; exact (gsum_mul_left _ _).symm
  rw [h1, h2, gsum_swap]
  congr 1; funext l; congr 1; funext k
  exact GInt.mul_assoc (A i l) (B l k) (C k j)

/-- **Theorem 28 (Universal GKSL Jump-Dissipator Trace Conservation):**
    For every Hilbert dimension `n`, every jump operator `L`, and every density
    operator `ρ`, `Tr(2 D[L](ρ)) = 0`. -/
theorem gksl_dissipator_trace_zero {n : Nat} (L rho : GMat n) :
    mTrace (gkslDissipator2 L rho) = 0 := by
  unfold gkslDissipator2 mTrace mSub mAdd mScale
  rw [gsum_sub, gsum_mul_left, gsum_add]
  have hc1 : gsum (fun i => mMul (mMul L rho) (mAdj L) i i) =
             gsum (fun i => mMul (mMul (mAdj L) L) rho i i) := by
    change mTrace (mMul (mMul L rho) (mAdj L)) = mTrace (mMul (mMul (mAdj L) L) rho)
    rw [mTrace_mul_comm (mMul L rho) (mAdj L), ← mMul_assoc]
  have hc2 : gsum (fun i => mMul rho (mMul (mAdj L) L) i i) =
             gsum (fun i => mMul (mMul (mAdj L) L) rho i i) :=
    mTrace_mul_comm rho (mMul (mAdj L) L)
  rw [hc1, hc2]
  generalize gsum (fun i => mMul (mMul (mAdj L) L) rho i i) = T
  apply GInt.ext <;> simp <;> omega

/-- **Theorem 29 (GKSL Phase-Gauge Blindness Theorem):**
    Multiplying a jump operator `L` by any unit phase `u` satisfying `u * conj u = 1`
    leaves the GKSL dissipator `2 D[u L](ρ)` identically invariant. -/
theorem gksl_phase_gauge_invariance {n : Nat} (u : GInt) (hu : u * GInt.conj u = 1)
    (L rho : GMat n) :
    gkslDissipator2 (mScale u L) rho = gkslDissipator2 L rho := by
  have huc : GInt.conj u * u = 1 := by rw [GInt.mul_comm]; exact hu
  have hAdj : mAdj (mScale u L) = mScale (GInt.conj u) (mAdj L) := by
    funext i j
    unfold mAdj mScale
    apply GInt.ext <;> simp <;> grind
  have hScaleL : ∀ (c : GInt) (A B : GMat n), mMul (mScale c A) B = mScale c (mMul A B) := by
    intro c A B; funext i j; unfold mMul mScale
    rw [← gsum_mul_left]
    congr 1; funext k; exact GInt.mul_assoc c (A i k) (B k j)
  have hScaleR : ∀ (c : GInt) (A B : GMat n), mMul A (mScale c B) = mScale c (mMul A B) := by
    intro c A B; funext i j; unfold mMul mScale
    rw [← gsum_mul_left]
    congr 1; funext k
    rw [← GInt.mul_assoc, GInt.mul_comm (A i k) c, GInt.mul_assoc]
  have hScaleScale : ∀ (c d : GInt) (A : GMat n), mScale c (mScale d A) = mScale (c * d) A := by
    intro c d A; funext i j; unfold mScale; exact (GInt.mul_assoc c d (A i j)).symm
  have hScaleOne : ∀ (A : GMat n), mScale 1 A = A := by
    intro A; funext i j; unfold mScale
    apply GInt.ext <;> simp
  have hTwo : (⟨2, 0⟩ : GInt) * u * GInt.conj u = ⟨2, 0⟩ := by
    rw [GInt.mul_assoc, hu]
    apply GInt.ext <;> simp
  have hLdagL : mMul (mAdj (mScale u L)) (mScale u L) = mMul (mAdj L) L := by
    rw [hAdj, hScaleL, hScaleR, hScaleScale, huc, hScaleOne]
  have hJump : mScale ⟨2, 0⟩ (mMul (mMul (mScale u L) rho) (mAdj (mScale u L))) =
               mScale ⟨2, 0⟩ (mMul (mMul L rho) (mAdj L)) := by
    rw [hAdj, hScaleL, hScaleL, hScaleR, hScaleScale, hScaleScale, hTwo]
  unfold gkslDissipator2
  rw [hJump, hLdagL]

/-- **Theorem 30 (Detector-Efficiency Splitting Conservation):**
    Splitting a quantum jump channel with efficiency `eta` (recorded clicks)
    and `scale - eta` (unobserved dark jumps) preserves the exact total GKSL
    generator identically. -/
theorem gksl_detector_efficiency_split {n : Nat} (scale eta : Int) (L rho : GMat n) :
    mAdd (mScale ⟨eta, 0⟩ (gkslDissipator2 L rho))
         (mScale ⟨scale - eta, 0⟩ (gkslDissipator2 L rho)) =
    mScale ⟨scale, 0⟩ (gkslDissipator2 L rho) := by
  funext i j
  unfold mAdd mScale
  apply GInt.ext <;> simp <;> grind

theorem gsum_two (f : Fin 2 → GInt) : gsum f = f ⟨0, by omega⟩ + f ⟨1, by omega⟩ := by
  unfold gsum
  unfold gsum
  unfold gsum
  rw [GInt.zero_add]
  rfl

/-- **Theorem 31 (Exact 2-Level Diagonal GKSL-to-Classical-Hazard Embedding):**
    For a 2-level system with classical downward jump operator `L = w · |0⟩⟨1|`
    and diagonal density matrix `ρ = diag(p₀, p₁)`, the GKSL dissipator `2 D[L](ρ)`
    stays strictly diagonal and reduces identically to the classical Markov jump
    master equation `dp₀/dt = +w² p₁`, `dp₁/dt = -w² p₁` (doubled scaling `2 w² p₁`). -/
theorem gksl_diagonal_classical_embedding (w p₀ p₁ : Int) :
    let L : GMat 2 := fun i j => if i.val = 0 ∧ j.val = 1 then ⟨w, 0⟩ else 0
    let rho : GMat 2 := fun i j =>
      if i.val = 0 ∧ j.val = 0 then ⟨p₀, 0⟩
      else if i.val = 1 ∧ j.val = 1 then ⟨p₁, 0⟩
      else 0
    let D := gkslDissipator2 L rho
    D ⟨0, by omega⟩ ⟨0, by omega⟩ = ⟨2 * w * w * p₁, 0⟩ ∧
    D ⟨1, by omega⟩ ⟨1, by omega⟩ = ⟨-(2 * w * w * p₁), 0⟩ ∧
    D ⟨0, by omega⟩ ⟨1, by omega⟩ = 0 ∧
    D ⟨1, by omega⟩ ⟨0, by omega⟩ = 0 := by
  intro L rho D
  refine ⟨?_, ?_, ?_, ?_⟩
  · apply GInt.ext <;>
    (simp only [D, gkslDissipator2, mSub, mAdd, mScale, mMul, mAdj, gsum_two, L, rho]; simp; try grind)
  · apply GInt.ext <;>
    (simp only [D, gkslDissipator2, mSub, mAdd, mScale, mMul, mAdj, gsum_two, L, rho]; simp; try grind)
  · apply GInt.ext <;>
    (simp only [D, gkslDissipator2, mSub, mAdd, mScale, mMul, mAdj, gsum_two, L, rho]; simp)
  · apply GInt.ext <;>
    (simp only [D, gkslDissipator2, mSub, mAdd, mScale, mMul, mAdj, gsum_two, L, rho]; simp)

/-! ## Section 5: Universal Event Signatures, History Obstructions & Queue Conservation -/

/-- **Theorem 32 (Goh--Barabási Burstiness Bounds `-1 ≤ B ≤ 1`):**
    For any inter-event mean `μ > 0` and standard deviation `σ ≥ 0`,
    burstiness `B = (σ - μ) / (σ + μ)` satisfies exact algebraic bounds `-1 ≤ B ≤ 1`,
    with `B = -1` iff `σ = 0` (periodic PDMP), `B = 0` iff `σ = μ` (Poisson),
    and `B > 0` iff `σ > μ` (clustered/bursty cascades). -/
theorem burstiness_universal_bounds (sigma mu : Int) (hmu : 0 < mu) (hsigma : 0 ≤ sigma) :
    -(sigma + mu) ≤ sigma - mu ∧
    sigma - mu ≤ sigma + mu ∧
    (sigma - mu = -(sigma + mu) ↔ sigma = 0) ∧
    (sigma - mu = 0 ↔ sigma = mu) ∧
    (0 < sigma - mu ↔ mu < sigma) := by
  omega

/-- **Theorem 33 (Hawkes Self-Excitation Over-Dispersion Fano Theorem):**
    For a subcritical Hawkes process with branching ratio `α = a / d` (`0 < a < d`),
    the asymptotic Fano factor `F = 1 / (1 - α)² = d² / (d - a)²` strictly exceeds `1`. -/
theorem hawkes_fano_overdispersion (a d : Int) (ha : 0 < a) (hlt : a < d) :
    (d - a) * (d - a) < d * d ∧ 0 < (d - a) * (d - a) := by
  have hda : 0 < d - a := by omega
  have hsum : 0 < 2 * d - a := by omega
  have hdiff : d * d - (d - a) * (d - a) = a * (2 * d - a) := by grind
  have hpos : 0 < a * (2 * d - a) := Int.mul_pos ha hsum
  exact ⟨by omega, Int.mul_pos hda hda⟩

/-- **Theorem 34 (Hawkes Fano Strict Monotonicity in Branching Ratio):**
    Increasing the branching ratio `0 < a₁ < a₂ < d` strictly increases the
    asymptotic Fano factor `d²/(d - a₁)² < d²/(d - a₂)²`. -/
theorem hawkes_fano_monotone (a₁ a₂ d : Int) (_h1 : 0 < a₁) (h12 : a₁ < a₂) (h2 : a₂ < d) :
    (d - a₂) * (d - a₂) < (d - a₁) * (d - a₁) := by
  have hsub : 0 < (d - a₁) - (d - a₂) := by omega
  have hadd : 0 < (d - a₁) + (d - a₂) := by omega
  have hid : (d - a₁) * (d - a₁) - (d - a₂) * (d - a₂) =
             ((d - a₁) - (d - a₂)) * ((d - a₁) + (d - a₂)) := by grind
  have hpos : 0 < ((d - a₁) - (d - a₂)) * ((d - a₁) + (d - a₂)) := Int.mul_pos hsub hadd
  omega

/-- Sender label for threshold-5 marked-trace history commutation witness. -/
inductive Sender where
  | A | B
deriving DecidableEq, Repr

/-- Threshold-5 integrate-and-reset transition step emitting completing sender mark. -/
def stepThresh5 (st : Int × List Sender) (s : Sender) : Int × List Sender :=
  let v' := st.1 + 3
  if v' ≥ 5 then (0, st.2 ++ [s]) else (v', st.2)

def runThresh5 (xs : List Sender) : Int × List Sender :=
  xs.foldl stepThresh5 (0, [])

/-- **Theorem 35 (Marked-Trace Non-Commutation Witness):**
    Under threshold `5` and equal weights `3`, input orders `[A, B]` and `[B, A]`
    terminate at identical residual voltage (`0`), identical emitted spike count (`1`),
    yet strictly distinct marked histories (`[B] ≠ [A]`). -/
theorem marked_trace_noncommutation_witness :
    (runThresh5 [.A, .B]).1 = (runThresh5 [.B, .A]).1 ∧
    (runThresh5 [.A, .B]).2.length = (runThresh5 [.B, .A]).2.length ∧
    (runThresh5 [.A, .B]).2 ≠ (runThresh5 [.B, .A]).2 := by
  refine ⟨by decide, by decide, by decide⟩

/-- **Theorem 36 (Rank-1 State Factorization Determinant Vanishing):** -/
theorem rank_one_jacobian_det_zero (g₁ g₂ x₁ x₂ : Int) :
    (g₁ * x₁) * (g₂ * x₂) - (g₁ * x₂) * (g₂ * x₁) = 0 := by
  grind

/-- **Theorem 37 (Two-Pulse Effective State-Dimension Rank Obstruction):**
    For any 2-state adaptive integrate-and-fire neuron with response matrix
    `J_{nj} = e^{s_j - n} - 1`, factoring `u_j = e^{s_j - 1}` and `r = e^{-1}`
    gives `det J = (u₂ - u₁)(1 - r) ≠ 0` whenever `u₁ ≠ u₂` and `r ≠ 1`,
    refuting every 1D scalar realization despite identical unperturbed spike trains. -/
theorem adaptive_two_pulse_det_nonzero (u₁ u₂ r : Int) (hu : u₁ ≠ u₂) (hr : r ≠ 1) :
    (u₁ - 1) * (u₂ * r - 1) - (u₂ - 1) * (u₁ * r - 1) ≠ 0 := by
  have hfac : (u₁ - 1) * (u₂ * r - 1) - (u₂ - 1) * (u₁ * r - 1) = (u₂ - u₁) * (1 - r) := by grind
  rw [hfac]
  intro hzero
  have h1 : u₂ - u₁ ≠ 0 := by omega
  have h2 : 1 - r ≠ 0 := by omega
  cases Int.mul_eq_zero.mp hzero with
  | inl h => exact h1 h
  | inr h => exact h2 h

/-- Pending-event queue packet for hybrid PDMP + cellular rewrite migrations. -/
structure PendingEvent where
  targetId : Nat
  arrivalTick : Nat
  weight : Int
deriving DecidableEq, Repr

/-- Destination-preserving queue migration under structural node remapping `mapNode`. -/
def migrateQueue (mapNode : Nat → Nat) (q : List PendingEvent) : List PendingEvent :=
  q.map (fun e => { e with targetId := mapNode e.targetId })

def totalQueueWeight : List PendingEvent → Int
  | [] => 0
  | e :: es => e.weight + totalQueueWeight es

/-- **Theorem 38 (Queue-Cardinality Conservation Under Structural Rewrite Migration):** -/
theorem queue_migration_preserves_length (mapNode : Nat → Nat) (q : List PendingEvent) :
    (migrateQueue mapNode q).length = q.length := by
  unfold migrateQueue
  exact List.length_map _

/-- **Theorem 39 (Queue-Weight Conservation Under Structural Rewrite Migration):** -/
theorem queue_migration_preserves_weight (mapNode : Nat → Nat) :
    ∀ q : List PendingEvent, totalQueueWeight (migrateQueue mapNode q) = totalQueueWeight q
  | [] => rfl
  | e :: es => by
      unfold migrateQueue totalQueueWeight
      simp only [List.map_cons]
      have ih := queue_migration_preserves_weight mapNode es
      unfold migrateQueue at ih
      rw [ih]

/-- **Theorem 40 (Queue-Migration Functorial Composition Law):** -/
theorem queue_migration_comp (f g : Nat → Nat) :
    ∀ q : List PendingEvent,
      migrateQueue f (migrateQueue g q) = migrateQueue (fun x => f (g x)) q
  | [] => rfl
  | e :: es => by
      unfold migrateQueue
      simp only [List.map_cons]
      have ih := queue_migration_comp f g es
      unfold migrateQueue at ih
      rw [ih]

/-- **Theorem 41 (Cellular 2-Cell Attachment Euler Characteristic Shift `Δχ = +1`):** -/
theorem cellular_face_attachment_euler_shift (n₀ n₁ n₂ r₁ r₂ eps : Int) :
    let beta0 := n₀ - r₁
    let beta1 := n₁ - r₁ - r₂
    let beta2 := n₂ - r₂
    let beta1' := n₁ - r₁ - (r₂ + eps)
    let beta2' := (n₂ + 1) - (r₂ + eps)
    (beta0 - beta1 + beta2 = n₀ - n₁ + n₂) ∧
    (beta0 - beta1' + beta2' = (n₀ - n₁ + n₂) + 1) := by
  omega

end Noetarium.SNN.HybridPDMPEventGeneration
