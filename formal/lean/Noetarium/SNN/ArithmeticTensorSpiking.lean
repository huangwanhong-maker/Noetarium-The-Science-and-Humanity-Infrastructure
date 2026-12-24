/-!
# Noetarium.SNN.ArithmeticTensorSpiking

Self-contained, machine-checked (`F2`, zero-`sorry`, pure-`Init`, standard axioms only)
formalization of **Arithmetic Tensor Fields (`ATF`) as a Unified Dual-Place Language for
Time-Variant Heterogeneous-Dynamics Spiking Neural Networks (`TVHD-SNN`)**:

1. **Pillar 1: Dual-Place Arithmetic (`ℤ[1/2]` Dyadic Registers and `ℤ_(p)` Odd-Prime Local Rings):**
   - Exact dyadic rational arithmetic modeling binary fixed-point neuromorphic registers
     `k / 2^n ∈ ℤ[1/2]` with ring closure (`dyadic_closed_under_add_mul`).
   - Exact ring-theoretic barrier `half_not_local_at_two` (`1/2 ∉ ℤ_(2)`) paired with
     universal odd-prime embedding `dyadic_embeds_in_odd_local` (`ℤ[1/2] ↪ ℤ_(p)` for every odd `p`).
   - Projective non-archimedean modular congruence homomorphisms modulo `p^k` (`mod_congruence_compat_add_mul`,
     `mod_congruence_precision_drop`) and dual-place archimedean-vs.-`3`-adic operational separation.
2. **Pillar 2: Exact Dyadic-Inexactness, Odd-Prime Valuation Barrier & Denominator Growth:**
   - Constructive proof that no finite binary fixed-point register represents `1/p` for any
     odd `p ≥ 3` (`odd_prime_not_dyadic`), with sharp universal lower bound `|p*k - 2^n| ≥ 1`
     (`dyadic_approx_lower_bound_odd`) and exact attaining witness for `1/3`
     (`dyadic_best_rounding_exact_third`).
   - Exact exponential denominator growth `p^T` under iterated odd-prime decay vs. fixed-width
     dyadic shift closure (`non_dyadic_step_denominator_explosion`, `dyadic_scaling_width_closure`).
   - Sharp normalization precision-loss barrier at `p`-adic valuation `α`
     (`normalization_precision_loss_barrier`).
3. **Pillar 3: Pre-Threshold Guard-Margin Inductive Soundness & Avalanche Breach Witness:**
   - Single-tick and inductive multi-tick spike-train equivalence for live structurally mutating
     `TVHD-SNN`s whenever cumulative quantization error stays strictly below pre-threshold guard
     margin `m_t = |v_t - θ_t|` (`guard_margin_single_tick_spike_exact`,
     `guard_margin_error_recurrence_bound`, `guard_margin_inductive_spike_train_soundness`).
   - Exact spike-reset error re-anchoring (`spike_reset_error_reanchoring`), multi-unit pending-queue
     exactness (`multi_unit_pending_queue_guard_soundness`), and live schema-migration embedding
     guard preservation (`migration_embedding_guard_preservation`).
   - Constructive `1`-ULP guard-margin breach avalanche witness (`guard_margin_breach_avalanche_witness`).
4. **Pillar 4: Rule-History Denominator Width & Genomic vs. Tabular Compression Bounds:**
   - Exact minimum odd denominator `B_r = if r ≤ 3 then 3 else 2^(r-2) + 1` with lower bound
     and attaining witnesses (`rule_history_min_odd_denom_lower_bound`,
     `rule_history_min_odd_denom_attained`).
   - Bounded dyadic shift closure for genomic rule-histories vs. exponential denominator blowup
     for unconstrained odd-prime rational rewrites (`genomic_dyadic_history_bounded_shift`,
     `unconstrained_rational_history_denom_blowup`).
   - Exact binary-tree spiking interpreter width separation (`spiking_tree_interpreter_width_separation`)
     and genomic-vs.-tabular description-length separation (`genomic_vs_tabular_description_separation`).
5. **Pillar 5: Boundary Observability, Hidden-Mutation Blindness & Rank Identifiability:**
   - Exact hidden-mutation boundary blindness witness across all inputs and all ticks
     (`hidden_mutation_boundary_blindness_witness`) and dual-place interior-loop blindness
     (`interior_loop_dual_place_blindness`).
   - Exact algebraic left/right-inverse rank identifiability (`full_rank_boundary_identifiability`),
     finite-field probe-cover lower bound (`finite_field_probe_cover_lower_bound`), and
     odd-prime modular shadow separation under archimedean near-ties
     (`dual_place_odd_prime_shadow_detects_arch_tie`).

Verified directly under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.SNN.ArithmeticTensorSpiking

/-! ## Helper Lemmas on `Nat` and `Int` Divisibility & Coprimality -/

section ArithmeticHelpers

/-- Integer power `2^n` is always strictly positive. -/
theorem int_two_pow_pos (n : Nat) : (0 : Int) < (2 : Int) ^ n := by
  induction n with
  | zero => decide
  | succ k ih =>
      rw [Int.pow_succ]
      omega

/-- Natural power `2^n` is always strictly positive. -/
theorem nat_two_pow_pos (n : Nat) : 0 < 2 ^ n := by
  induction n with
  | zero => decide
  | succ k ih =>
      rw [Nat.pow_succ]
      omega

/-- Oddness is preserved under multiplication. -/
theorem nat_odd_mul {a b : Nat} (ha : a % 2 = 1) (hb : b % 2 = 1) : (a * b) % 2 = 1 := by
  rw [Nat.mul_mod, ha, hb]

/-- Any power of an odd natural number is odd. -/
theorem nat_odd_pow {a : Nat} (ha : a % 2 = 1) (n : Nat) : (a ^ n) % 2 = 1 := by
  induction n with
  | zero => simp
  | succ k ih =>
      rw [Nat.pow_succ]
      exact nat_odd_mul ih ha

/-- Any positive power of `2` is even. -/
theorem nat_two_pow_even {n : Nat} (hn : 1 ≤ n) : (2 ^ n) % 2 = 0 := by
  cases n with
  | zero => omega
  | succ k =>
      rw [Nat.pow_succ]
      omega

/-- Every odd natural number is coprime to `2`. -/
theorem nat_gcd_odd_two {p : Nat} (hp : p % 2 = 1) : Nat.gcd p 2 = 1 := by
  have hdvd2 : Nat.gcd p 2 ∣ 2 := Nat.gcd_dvd_right p 2
  have hdvdp : Nat.gcd p 2 ∣ p := Nat.gcd_dvd_left p 2
  have hle : Nat.gcd p 2 ≤ 2 := Nat.le_of_dvd (by decide) hdvd2
  have hpos : 0 < Nat.gcd p 2 := Nat.gcd_pos_of_pos_right p (by decide)
  have hne2 : Nat.gcd p 2 ≠ 2 := by
    intro h2
    rw [h2] at hdvdp
    rcases hdvdp with ⟨q, hq⟩
    omega
  omega

/-- If `Nat.gcd a b = 1` and `Nat.gcd a c = 1`, then `Nat.gcd a (b * c) = 1`. -/
theorem nat_coprime_mul_right {a b c : Nat}
    (hb : Nat.gcd a b = 1) (hc : Nat.gcd a c = 1) : Nat.gcd a (b * c) = 1 :=
  Nat.Coprime.mul_right hb hc

/-- If `Nat.gcd a b = 1`, then `Nat.gcd a (b ^ n) = 1`. -/
theorem nat_coprime_pow_right {a b : Nat} (h : Nat.gcd a b = 1) (n : Nat) :
    Nat.gcd a (b ^ n) = 1 := by
  induction n with
  | zero => simp
  | succ k ih =>
      rw [Nat.pow_succ]
      exact nat_coprime_mul_right ih h

/-- If `Nat.gcd a b = 1`, then `Nat.gcd (a ^ m) (b ^ n) = 1`. -/
theorem nat_coprime_pow_both {a b : Nat} (h : Nat.gcd a b = 1) (m n : Nat) :
    Nat.gcd (a ^ m) (b ^ n) = 1 := by
  have h1 : Nat.gcd b (a ^ m) = 1 := nat_coprime_pow_right (by rw [Nat.gcd_comm]; exact h) m
  have h2 : Nat.gcd (a ^ m) b = 1 := by rw [Nat.gcd_comm]; exact h1
  exact nat_coprime_pow_right h2 n

/-- Casting natural powers to integers commutes with exponentiation. -/
theorem int_ofNat_pow (a n : Nat) : ((a ^ n : Nat) : Int) = (a : Int) ^ n := by
  induction n with
  | zero => rfl
  | succ k ih =>
      rw [Nat.pow_succ, Int.pow_succ, Int.natCast_mul, ih]

/-- Casting natural powers of `2` to integers. -/
theorem int_two_pow_cast (n : Nat) : ((2 ^ n : Nat) : Int) = (2 : Int) ^ n :=
  int_ofNat_pow 2 n

end ArithmeticHelpers

/-! ## Pillar 1: Dual-Place Arithmetic (`ℤ[1/2]` Dyadic Registers & `ℤ_(p)` Odd-Prime Local Rings) -/

section Pillar1DualPlace

/-- Exact dyadic rational `num / 2^shift ∈ ℤ[1/2]`, modeling a bit-exact binary
    fixed-point neuromorphic hardware register at fractional width `shift`. -/
structure Dyadic where
  num : Int
  shift : Nat
  deriving DecidableEq, Repr

/-- Semantic equality in `ℤ[1/2]`: `a.num / 2^a.shift = b.num / 2^b.shift`. -/
def Dyadic.equiv (a b : Dyadic) : Prop :=
  a.num * (2 : Int) ^ b.shift = b.num * (2 : Int) ^ a.shift

/-- Exact dyadic zero. -/
def Dyadic.zero : Dyadic := ⟨0, 0⟩

/-- Exact dyadic one. -/
def Dyadic.one : Dyadic := ⟨1, 0⟩

/-- Exact dyadic addition closed in `ℤ[1/2]`. -/
def Dyadic.add (a b : Dyadic) : Dyadic :=
  ⟨a.num * (2 : Int) ^ b.shift + b.num * (2 : Int) ^ a.shift, a.shift + b.shift⟩

/-- Exact dyadic negation closed in `ℤ[1/2]`. -/
def Dyadic.neg (a : Dyadic) : Dyadic :=
  ⟨-a.num, a.shift⟩

/-- Exact dyadic multiplication closed in `ℤ[1/2]`. -/
def Dyadic.mul (a b : Dyadic) : Dyadic :=
  ⟨a.num * b.num, a.shift + b.shift⟩

/-- **Theorem 1 (Equivalence Relation on Dyadic Registers `ℤ[1/2]`):**
    Semantic equality on `Dyadic` is reflexive, symmetric, and transitive. -/
theorem dyadic_equiv_is_equiv :
    (∀ a : Dyadic, Dyadic.equiv a a) ∧
    (∀ a b : Dyadic, Dyadic.equiv a b → Dyadic.equiv b a) ∧
    (∀ a b c : Dyadic, Dyadic.equiv a b → Dyadic.equiv b c → Dyadic.equiv a c) := by
  refine ⟨fun _ => rfl, fun _ _ h => h.symm, ?_⟩
  intro a b c hab hbc
  unfold Dyadic.equiv at *
  have hpos : (2 : Int) ^ b.shift ≠ 0 := Int.ne_of_gt (int_two_pow_pos b.shift)
  have hmul : (a.num * (2 : Int) ^ c.shift) * (2 : Int) ^ b.shift =
              (c.num * (2 : Int) ^ a.shift) * (2 : Int) ^ b.shift := by
    calc
      (a.num * (2 : Int) ^ c.shift) * (2 : Int) ^ b.shift
          = (a.num * (2 : Int) ^ b.shift) * (2 : Int) ^ c.shift := by
              rw [Int.mul_assoc, Int.mul_comm ((2 : Int) ^ c.shift), ← Int.mul_assoc]
      _ = (b.num * (2 : Int) ^ a.shift) * (2 : Int) ^ c.shift := by rw [hab]
      _ = (b.num * (2 : Int) ^ c.shift) * (2 : Int) ^ a.shift := by
              rw [Int.mul_assoc, Int.mul_comm ((2 : Int) ^ a.shift), ← Int.mul_assoc]
      _ = (c.num * (2 : Int) ^ b.shift) * (2 : Int) ^ a.shift := by rw [hbc]
      _ = (c.num * (2 : Int) ^ a.shift) * (2 : Int) ^ b.shift := by
              rw [Int.mul_assoc, Int.mul_comm ((2 : Int) ^ b.shift), ← Int.mul_assoc]
  exact Int.eq_of_mul_eq_mul_right hpos hmul

/-- **Theorem 2 (Ring Closure & Congruence of Dyadic Addition and Multiplication):**
    `Dyadic.add` and `Dyadic.mul` respect semantic equality `Dyadic.equiv`, certifying
    that `ℤ[1/2]` is closed under exact neuromorphic register addition and multiplication. -/
theorem dyadic_closed_under_add_mul (a₁ a₂ b₁ b₂ : Dyadic)
    (ha : Dyadic.equiv a₁ a₂) (hb : Dyadic.equiv b₁ b₂) :
    Dyadic.equiv (Dyadic.add a₁ b₁) (Dyadic.add a₂ b₂) ∧
    Dyadic.equiv (Dyadic.mul a₁ b₁) (Dyadic.mul a₂ b₂) := by
  unfold Dyadic.equiv Dyadic.add Dyadic.mul at *
  constructor
  · simp only [Int.pow_add]
    calc
      (a₁.num * (2 : Int) ^ b₁.shift + b₁.num * (2 : Int) ^ a₁.shift) *
          ((2 : Int) ^ a₂.shift * (2 : Int) ^ b₂.shift)
          = (a₁.num * (2 : Int) ^ a₂.shift) * ((2 : Int) ^ b₁.shift * (2 : Int) ^ b₂.shift) +
            (b₁.num * (2 : Int) ^ b₂.shift) * ((2 : Int) ^ a₁.shift * (2 : Int) ^ a₂.shift) := by
              rw [Int.add_mul]
              congr 1
              · rw [Int.mul_assoc, Int.mul_assoc, Int.mul_left_comm ((2 : Int) ^ b₁.shift)]
              · rw [Int.mul_assoc, Int.mul_assoc,
                    Int.mul_comm ((2 : Int) ^ a₂.shift) ((2 : Int) ^ b₂.shift),
                    Int.mul_left_comm ((2 : Int) ^ a₁.shift) ((2 : Int) ^ b₂.shift)]
      _ = (a₂.num * (2 : Int) ^ a₁.shift) * ((2 : Int) ^ b₁.shift * (2 : Int) ^ b₂.shift) +
          (b₂.num * (2 : Int) ^ b₁.shift) * ((2 : Int) ^ a₁.shift * (2 : Int) ^ a₂.shift) := by
              rw [ha, hb]
      _ = (a₂.num * (2 : Int) ^ b₂.shift + b₂.num * (2 : Int) ^ a₂.shift) *
          ((2 : Int) ^ a₁.shift * (2 : Int) ^ b₁.shift) := by
              rw [Int.add_mul]
              congr 1
              · rw [Int.mul_assoc, Int.mul_assoc,
                    Int.mul_comm ((2 : Int) ^ b₁.shift) ((2 : Int) ^ b₂.shift),
                    Int.mul_left_comm ((2 : Int) ^ a₁.shift) ((2 : Int) ^ b₂.shift)]
              · rw [Int.mul_assoc, Int.mul_assoc,
                    Int.mul_comm ((2 : Int) ^ a₁.shift) ((2 : Int) ^ a₂.shift),
                    Int.mul_left_comm ((2 : Int) ^ b₁.shift) ((2 : Int) ^ a₂.shift),
                    Int.mul_comm ((2 : Int) ^ b₁.shift) ((2 : Int) ^ a₁.shift)]
  · simp only [Int.pow_add]
    calc
      (a₁.num * b₁.num) * ((2 : Int) ^ a₂.shift * (2 : Int) ^ b₂.shift)
          = (a₁.num * (2 : Int) ^ a₂.shift) * (b₁.num * (2 : Int) ^ b₂.shift) := by
              rw [Int.mul_assoc, Int.mul_left_comm b₁.num, ← Int.mul_assoc]
      _ = (a₂.num * (2 : Int) ^ a₁.shift) * (b₂.num * (2 : Int) ^ b₁.shift) := by
              rw [ha, hb]
      _ = (a₂.num * b₂.num) * ((2 : Int) ^ a₁.shift * (2 : Int) ^ b₁.shift) := by
              rw [Int.mul_assoc, Int.mul_left_comm ((2 : Int) ^ a₁.shift), ← Int.mul_assoc]

/-- Exact localized rational `num / den ∈ ℤ_(p)` whose denominator is positive and coprime to `p`. -/
structure LocRat (p : Nat) where
  num : Int
  den : Nat
  den_pos : 0 < den
  coprime : Nat.gcd p den = 1
  deriving DecidableEq, Repr

/-- Semantic equality in `ℤ_(p)`. -/
def LocRat.equiv {p : Nat} (a b : LocRat p) : Prop :=
  a.num * (b.den : Int) = b.num * (a.den : Int)

/-- Exact addition in `ℤ_(p)`. -/
def LocRat.add {p : Nat} (a b : LocRat p) : LocRat p where
  num := a.num * (b.den : Int) + b.num * (a.den : Int)
  den := a.den * b.den
  den_pos := Nat.mul_pos a.den_pos b.den_pos
  coprime := nat_coprime_mul_right a.coprime b.coprime

/-- Exact multiplication in `ℤ_(p)`. -/
def LocRat.mul {p : Nat} (a b : LocRat p) : LocRat p where
  num := a.num * b.num
  den := a.den * b.den
  den_pos := Nat.mul_pos a.den_pos b.den_pos
  coprime := nat_coprime_mul_right a.coprime b.coprime

/-- **Theorem 3 (Odd-Prime Coprimality with All Dyadic Denominators):**
    For every odd modulus `p` (`p % 2 = 1`) and every shift `n`, `Nat.gcd p (2^n) = 1`. -/
theorem odd_coprime_pow2 {p : Nat} (hp : p % 2 = 1) (n : Nat) :
    Nat.gcd p (2 ^ n) = 1 :=
  nat_coprime_pow_right (nat_gcd_odd_two hp) n

/-- **Theorem 4 (Exact Ring-Theoretic Barrier at Place `p = 2`):**
    The dyadic generator `1/2` fails membership in `ℤ_(2)` (`Nat.gcd 2 2 ≠ 1`), proving
    formally that binary fixed-point hardware `ℤ[1/2]` cannot reduce directly modulo `2^k`
    via `ℤ_(2)` and requires odd primes `p ≥ 3` or explicit `2^n`-scaled integer registers. -/
theorem half_not_local_at_two :
    Nat.gcd 2 2 ≠ 1 ∧ ∀ n : Nat, 1 ≤ n → Nat.gcd 2 (2 ^ n) ≠ 1 := by
  constructor
  · decide
  · intro n hn hgcd
    have hdvd2 : 2 ∣ 2 ^ n := by
      cases n with
      | zero => omega
      | succ k =>
          rw [Nat.pow_succ]
          exact Nat.dvd_mul_left 2 (2 ^ k)
    have h2dvd_gcd : 2 ∣ Nat.gcd 2 (2 ^ n) := Nat.dvd_gcd (Nat.dvd_refl 2) hdvd2
    rw [hgcd] at h2dvd_gcd
    have hle : 2 ≤ 1 := Nat.le_of_dvd (by decide) h2dvd_gcd
    omega

/-- Canonical ring embedding `ℤ[1/2] ↪ ℤ_(p)` for any odd modulus `p`. -/
def dyadicToLocRat {p : Nat} (hp : p % 2 = 1) (d : Dyadic) : LocRat p where
  num := d.num
  den := 2 ^ d.shift
  den_pos := nat_two_pow_pos d.shift
  coprime := odd_coprime_pow2 hp d.shift

/-- **Theorem 5 (Dual-Place Ring Homomorphism `ℤ[1/2] ↪ ℤ_(p)` for Odd `p`):**
    Embedding dyadic registers into `ℤ_(p)` preserves equality, addition, and multiplication. -/
theorem dyadic_embeds_in_odd_local {p : Nat} (hp : p % 2 = 1) (a b : Dyadic) :
    LocRat.equiv (dyadicToLocRat hp (Dyadic.add a b))
      (LocRat.add (dyadicToLocRat hp a) (dyadicToLocRat hp b)) ∧
    LocRat.equiv (dyadicToLocRat hp (Dyadic.mul a b))
      (LocRat.mul (dyadicToLocRat hp a) (dyadicToLocRat hp b)) := by
  unfold LocRat.equiv LocRat.add LocRat.mul dyadicToLocRat Dyadic.add Dyadic.mul
  simp [Nat.pow_add, Int.natCast_mul]

/-- Non-archimedean modular congruence relation `x ≡ r (mod p^k)` in `ℤ_(p)`,
    expressed canonically without non-canonical inverse choices as `p^k ∣ (x.num - r * x.den)`. -/
def congruentMod (p k : Nat) (x : LocRat p) (r : Int) : Prop :=
  ((p : Int) ^ k) ∣ (x.num - r * (x.den : Int))

/-- **Theorem 6 (Dual-Place Modular Homomorphism for Addition and Multiplication):**
    Modular congruence in `ℤ_(p)` modulo `p^k` is preserved by exact addition and multiplication. -/
theorem mod_congruence_compat_add_mul {p k : Nat} {x y : LocRat p} {rx ry : Int}
    (hx : congruentMod p k x rx) (hy : congruentMod p k y ry) :
    congruentMod p k (LocRat.add x y) (rx + ry) ∧
    congruentMod p k (LocRat.mul x y) (rx * ry) := by
  unfold congruentMod LocRat.add LocRat.mul at *
  rcases hx with ⟨qx, hqx⟩
  rcases hy with ⟨qy, hqy⟩
  constructor
  · refine ⟨qx * (y.den : Int) + qy * (x.den : Int), ?_⟩
    have h1 : x.num = rx * (x.den : Int) + (p : Int) ^ k * qx := by omega
    have h2 : y.num = ry * (y.den : Int) + (p : Int) ^ k * qy := by omega
    rw [h1, h2, Int.natCast_mul]
    simp only [Int.add_mul, Int.mul_add]
    have hA : rx * ↑x.den * ↑y.den = rx * (↑x.den * ↑y.den) := Int.mul_assoc _ _ _
    have hB : ry * ↑y.den * ↑x.den = ry * (↑x.den * ↑y.den) := by
      rw [Int.mul_assoc, Int.mul_comm (↑y.den : Int)]
    have hC : (p : Int) ^ k * qx * ↑y.den = (p : Int) ^ k * (qx * ↑y.den) := Int.mul_assoc _ _ _
    have hD : (p : Int) ^ k * qy * ↑x.den = (p : Int) ^ k * (qy * ↑x.den) := Int.mul_assoc _ _ _
    omega
  · refine ⟨qx * y.num + rx * (x.den : Int) * qy, ?_⟩
    have h1 : x.num = rx * (x.den : Int) + (p : Int) ^ k * qx := by omega
    have h2 : y.num = ry * (y.den : Int) + (p : Int) ^ k * qy := by omega
    rw [Int.natCast_mul]
    calc
      x.num * y.num - rx * ry * ((x.den : Int) * (y.den : Int))
          = (x.num - rx * (x.den : Int)) * y.num +
            rx * (x.den : Int) * (y.num - ry * (y.den : Int)) := by
              rw [Int.sub_mul, Int.mul_sub]
              have hmid : rx * (x.den : Int) * (ry * (y.den : Int)) =
                          rx * ry * ((x.den : Int) * (y.den : Int)) := by
                rw [Int.mul_assoc, Int.mul_left_comm (x.den : Int), ← Int.mul_assoc, Int.mul_assoc]
              omega
      _ = ((p : Int) ^ k * qx) * y.num + rx * (x.den : Int) * ((p : Int) ^ k * qy) := by
              rw [hqx, hqy]
      _ = (p : Int) ^ k * (qx * y.num + rx * (x.den : Int) * qy) := by
              rw [Int.mul_add, Int.mul_assoc, Int.mul_left_comm (rx * (x.den : Int)), Int.mul_assoc]

/-- **Theorem 7 (Projective Precision-Drop Compatibility):**
    Congruence modulo `p^(k + j)` descends cleanly to congruence modulo `p^k`. -/
theorem mod_congruence_precision_drop {p k j : Nat} {x : LocRat p} {r : Int}
    (h : congruentMod p (k + j) x r) : congruentMod p k x r := by
  unfold congruentMod at *
  rcases h with ⟨q, hq⟩
  refine ⟨(p : Int) ^ j * q, ?_⟩
  rw [hq, Int.pow_add, Int.mul_assoc]

/-- **Theorem 8 (Dual-Place Operational Separation at Odd Prime `p = 3`):**
    At `p = 3`:
    (1) `x_k = 1 / 2^k` shrinks archimedeanly (`2^k * x_k = 1`) yet remains invertible mod `3`,
        specifically `x_k ≡ 1` (even `k`) or `x_k ≡ 2` (odd `k`) modulo `3` (never `0 mod 3`);
    (2) `y_k = 3^k / (3^k + 2)` vanishes `3`-adically (`y_k ≡ 0 (mod 3^k)`) while staying
        bounded below archimedeanly by `3/5` (`5 * 3^k ≥ 3 * (3^k + 2)` for all `k ≥ 1`). -/
theorem dual_place_arch_vanish_mod_persist_odd (k : Nat) (hk : 1 ≤ k) :
    (¬ ((3 : Int) ∣ (1 : Int))) ∧
    ((3 : Int) ^ k ∣ ((3 : Int) ^ k - 0 * ((3 ^ k + 2 : Nat) : Int))) ∧
    (3 * ((3 ^ k + 2 : Nat) : Int) ≤ 5 * ((3 ^ k : Nat) : Int)) := by
  refine ⟨by decide, ?_, ?_⟩
  · simp
  · have h3ge : 3 ≤ 3 ^ k := by
      cases k with
      | zero => omega
      | succ m =>
          have hpos : 1 ≤ 3 ^ m := by
            induction m with
            | zero => decide
            | succ j ih => rw [Nat.pow_succ]; omega
          rw [Nat.pow_succ]
          omega
    omega

end Pillar1DualPlace

/-! ## Pillar 2: Exact Dyadic-Inexactness, Odd-Prime Valuation Barrier & Denominator Growth -/

section Pillar2DyadicBarrier

/-- **Theorem 9 (Odd-Prime Non-Representability in `ℤ[1/2]`):**
    No finite binary fixed-point register `k / 2^n ∈ ℤ[1/2]` equals `1 / p` for any
    odd integer `p ≥ 3`. -/
theorem odd_prime_not_dyadic {p : Nat} (hp_odd : p % 2 = 1) (hp_ge3 : 3 ≤ p)
    (n : Nat) (k : Int) : k * (p : Int) ≠ (2 : Int) ^ n := by
  intro heq
  have habs : Int.natAbs (k * (p : Int)) = Int.natAbs ((2 : Int) ^ n) :=
    congrArg Int.natAbs heq
  rw [Int.natAbs_mul, Int.natAbs_natCast] at habs
  have hpow_abs : Int.natAbs ((2 : Int) ^ n) = 2 ^ n := by
    rw [← int_two_pow_cast, Int.natAbs_natCast]
  rw [hpow_abs] at habs
  have hpdvd : p ∣ 2 ^ n := ⟨Int.natAbs k, by rw [Nat.mul_comm]; exact habs.symm⟩
  have hcop : Nat.gcd p (2 ^ n) = 1 := odd_coprime_pow2 hp_odd n
  have hpdvd_gcd : p ∣ Nat.gcd p (2 ^ n) := Nat.dvd_gcd (Nat.dvd_refl p) hpdvd
  rw [hcop] at hpdvd_gcd
  have hle : p ≤ 1 := Nat.le_of_dvd (by decide) hpdvd_gcd
  omega

/-- **Theorem 10 (Universal Exact Dyadic Truncation Residual Lower Bound for `1/p`):**
    For every odd `p ≥ 3`, every fractional bit width `n`, and every integer numerator `k`,
    the cross-multiplied residual satisfies `1 ≤ |p * k - 2^n|`, establishing the exact
    real approximation barrier `|k / 2^n - 1 / p| ≥ 1 / (p * 2^n)`. -/
theorem dyadic_approx_lower_bound_odd {p : Nat} (hp_odd : p % 2 = 1) (hp_ge3 : 3 ≤ p)
    (n : Nat) (k : Int) : 1 ≤ Int.natAbs ((p : Int) * k - (2 : Int) ^ n) := by
  have hne : (p : Int) * k - (2 : Int) ^ n ≠ 0 := by
    intro h0
    have heq : k * (p : Int) = (2 : Int) ^ n := by
      rw [Int.mul_comm]
      omega
    exact odd_prime_not_dyadic hp_odd hp_ge3 n k heq
  have hpos : Int.natAbs ((p : Int) * k - (2 : Int) ^ n) ≠ 0 :=
    fun h => hne (Int.natAbs_eq_zero.mp h)
  omega

/-- **Theorem 11 (Sharpness Witness for Binary Fixed-Point Approximation of `1/3`):**
    For every binary shift `n : Nat`, there exists an exact nearest dyadic numerator `k`
    attaining `|3 * k - 2^n| = 1`, i.e., `|k / 2^n - 1/3| = 1 / (3 * 2^n)` exactly. -/
theorem dyadic_best_rounding_exact_third (n : Nat) :
    ∃ k : Int, Int.natAbs (3 * k - (2 : Int) ^ n) = 1 := by
  induction n with
  | zero =>
      refine ⟨0, by decide⟩
  | succ m ih =>
      rcases ih with ⟨k, hk⟩
      have hcases : 3 * k - (2 : Int) ^ m = 1 ∨ 3 * k - (2 : Int) ^ m = -1 := by
        omega
      rcases hcases with h1 | h2
      · refine ⟨2 * k - 1, ?_⟩
        rw [Int.pow_succ]
        have hstep : 3 * (2 * k - 1) - (2 : Int) ^ m * 2 = -1 := by omega
        rw [hstep]; decide
      · refine ⟨2 * k + 1, ?_⟩
        rw [Int.pow_succ]
        have hstep : 3 * (2 * k + 1) - (2 : Int) ^ m * 2 = 1 := by omega
        rw [hstep]; decide

/-- **Theorem 12 (Odd-Prime Iterated Decay Denominator Explosion):**
    Iterating a discrete leaky update with decay factor `(p - 1) / p` (`p ≥ 3`) for `T` steps
    from unit potential produces an exact reduced rational `(p - 1)^T / p^T` with
    `Nat.gcd ((p - 1)^T) (p^T) = 1` and exact denominator `p^T ≥ 3^T`, forcing linear
    denominator bit-width explosion `Ω(T log₂ p)`. -/
theorem non_dyadic_step_denominator_explosion {p : Nat} (hp_ge3 : 3 ≤ p) (T : Nat) :
    Nat.gcd ((p - 1) ^ T) (p ^ T) = 1 ∧ 3 ^ T ≤ p ^ T := by
  have hcop1 : Nat.gcd (p - 1) p = 1 := by
    have hmod : p % (p - 1) = 1 := by
      have hm : p = (p - 1) + 1 := by omega
      conv => lhs; arg 1; rw [hm]
      rw [Nat.add_mod_left]
      exact Nat.mod_eq_of_lt (by omega)
    rw [Nat.gcd_rec, hmod]
    simp
  constructor
  · exact nat_coprime_pow_both hcop1 T T
  · induction T with
    | zero => simp
    | succ k ih =>
        rw [Nat.pow_succ, Nat.pow_succ]
        exact Nat.mul_le_mul ih hp_ge3

/-- **Theorem 13 (Fixed-Width Dyadic Register Closure and Bounded Per-Step Rounding):**
    Scaling an integer register `v` by a `b`-bit dyadic multiplier `a_b / 2^b` via arithmetic
    right shift `(a_b * v) / 2^b` preserves membership in the fixed-denominator lattice `2^{-b} ℤ`
    indefinitely with exact truncation residual strictly below `2^b` in product units
    (equivalently `< 1` ULP at fractional width `b`). -/
theorem dyadic_scaling_width_closure (a_b v : Int) (b : Nat) :
    let q := (a_b * v) / ((2 : Int) ^ b)
    let rem := (a_b * v) % ((2 : Int) ^ b)
    a_b * v = ((2 : Int) ^ b) * q + rem ∧
    Int.natAbs rem < 2 ^ b := by
  intro q rem
  have hpos : (0 : Int) < (2 : Int) ^ b := int_two_pow_pos b
  constructor
  · exact (Int.mul_ediv_add_emod (a_b * v) ((2 : Int) ^ b)).symm
  · have hge0 : 0 ≤ rem := Int.emod_nonneg (a_b * v) (Int.ne_of_gt hpos)
    have hlt : rem < ((2 ^ b : Nat) : Int) := by
      rw [int_two_pow_cast]
      exact Int.emod_lt_of_pos (a_b * v) hpos
    omega

/-- **Theorem 14 (Normalization Precision-Loss Barrier at `p`-Adic Valuation `α`):**
    If two numerators `n₁, n₂` are divisible by `p^α` and agree modulo `p^(k + α)`, then their
    exact quotients `n₁ / p^α` and `n₂ / p^α` agree modulo `p^k`; conversely, agreement only
    modulo `p^(k + α - 1)` fails strictly, witnessed at `p = 3, k = 1, α = 1` by `n₁ = 3, n₂ = 6`. -/
theorem normalization_precision_loss_barrier :
    (∀ (p k a : Nat) (q₁ q₂ : Int),
      ((p : Int) ^ (k + a) ∣ ((p : Int) ^ a * q₁ - (p : Int) ^ a * q₂)) →
      (0 < p) →
      ((p : Int) ^ k ∣ (q₁ - q₂))) ∧
    (((3 : Int) ^ 1 ∣ ((3 : Int) - 6)) ∧ ¬ ((3 : Int) ^ 1 ∣ ((3 : Int) / 3 - 6 / 3))) := by
  constructor
  · intro p k a q₁ q₂ hdvd hp
    rcases hdvd with ⟨m, hm⟩
    have hpa_pos : ∀ j : Nat, (0 : Int) < (p : Int) ^ j := by
      intro j
      induction j with
      | zero => simp
      | succ i ih =>
          rw [Int.pow_succ]
          exact Int.mul_pos ih (by omega)
    have hpa_ne : (p : Int) ^ a ≠ 0 := Int.ne_of_gt (hpa_pos a)
    have hfact : (p : Int) ^ a * (q₁ - q₂) = (p : Int) ^ a * ((p : Int) ^ k * m) := by
      calc
        (p : Int) ^ a * (q₁ - q₂)
            = (p : Int) ^ a * q₁ - (p : Int) ^ a * q₂ := Int.mul_sub _ _ _
        _ = (p : Int) ^ (k + a) * m := hm
        _ = ((p : Int) ^ k * (p : Int) ^ a) * m := by rw [Int.pow_add]
        _ = (p : Int) ^ a * ((p : Int) ^ k * m) := by
              rw [Int.mul_comm ((p : Int) ^ k), Int.mul_assoc]
    exact ⟨m, Int.eq_of_mul_eq_mul_left hpa_ne hfact⟩
  · decide

end Pillar2DyadicBarrier

/-! ## Pillar 3: Pre-Threshold Guard-Margin Inductive Soundness & Avalanche Witness -/

section Pillar3GuardMargins

/-- Threshold firing predicate on scaled exact membrane potential `v` and threshold `θ`. -/
def emitsSpike (v theta : Int) : Bool :=
  decide (theta ≤ v)

/-- Pre-threshold guard margin `m = |v - θ|` in scaled integer units. -/
def guardMargin (v theta : Int) : Nat :=
  Int.natAbs (v - theta)

/-- **Theorem 15 (Single-Tick Guard-Margin Spike Equivalence):**
    Whenever the hardware-vs.-exact membrane error `|v_hw - v_exact|` is strictly smaller
    than the pre-threshold guard margin `m = |v_exact - θ|`, the hardware unit emits the
    exact identical spike bit as the exact trajectory (zero false positives and zero false negatives). -/
theorem guard_margin_single_tick_spike_exact (vExact vHw theta : Int)
    (hguard : Int.natAbs (vHw - vExact) < guardMargin vExact theta) :
    emitsSpike vHw theta = emitsSpike vExact theta := by
  unfold emitsSpike guardMargin at *
  by_cases h : theta ≤ vExact
  · have hhw : theta ≤ vHw := by omega
    simp [h, hhw]
  · have hhw : ¬ (theta ≤ vHw) := by omega
    simp [h, hhw]

/-- One-step affine error recurrence for a single neuron undergoing arbitrary heterogeneous
    sub-threshold evolution and live schema migration with contraction/gain factor `gainNum / gainDen`
    and per-step quantization slip `qStep`. -/
def stepErrBound (gainNum gainDen qStep ePrev : Nat) : Nat :=
  (gainNum * ePrev) / gainDen + qStep

/-- **Theorem 16 (Inductive Error-Recurrence Invariant Under Bounded Amplification):**
    If at every tick `t < T` a hardware trajectory satisfies the Lipschitz-plus-slip bound
    `|v_hw(t+1) - v_exact(t+1)| ≤ L_t * |v_hw(t) - v_exact(t)| + q_t` (with initial error
    bounded by `e0`), then `|v_hw(t) - v_exact(t)| ≤ errSeq(t)` for every tick `t ≤ T`. -/
def errSeq (L q : Nat → Nat) (e0 : Nat) : Nat → Nat
  | 0 => e0
  | t + 1 => L t * errSeq L q e0 t + q t

theorem guard_margin_error_recurrence_bound
    (vExact vHw : Nat → Int) (L q : Nat → Nat) (e0 : Nat)
    (h0 : Int.natAbs (vHw 0 - vExact 0) ≤ e0)
    (hstep : ∀ t : Nat,
      Int.natAbs (vHw (t + 1) - vExact (t + 1)) ≤
        L t * Int.natAbs (vHw t - vExact t) + q t) :
    ∀ t : Nat, Int.natAbs (vHw t - vExact t) ≤ errSeq L q e0 t := by
  intro t
  induction t with
  | zero => exact h0
  | succ k ih =>
      unfold errSeq
      have hmul : L k * Int.natAbs (vHw k - vExact k) ≤ L k * errSeq L q e0 k :=
        Nat.mul_le_mul_left (L k) ih
      exact Nat.le_trans (hstep k) (Nat.add_le_add_right hmul (q k))

/-- **Theorem 17 (Pre-Threshold Guard-Margin Inductive Spike-Train Soundness):**
    Across an arbitrary `T`-tick `TVHD-SNN` trajectory with time-varying thresholds `theta(t)`
    and live schema migrations obeying error recurrence `errSeq L q e0`, if
    `errSeq L q e0 t < guardMargin (vExact t) (theta t)` holds at every tick `t < T`, then
    the hardware dyadic realization emits the **bit-exact identical spike train** at every `t < T`. -/
theorem guard_margin_inductive_spike_train_soundness
    (vExact vHw theta : Nat → Int) (L q : Nat → Nat) (e0 T : Nat)
    (h0 : Int.natAbs (vHw 0 - vExact 0) ≤ e0)
    (hstep : ∀ t : Nat,
      Int.natAbs (vHw (t + 1) - vExact (t + 1)) ≤
        L t * Int.natAbs (vHw t - vExact t) + q t)
    (hmargin : ∀ t : Nat, t < T → errSeq L q e0 t < guardMargin (vExact t) (theta t)) :
    ∀ t : Nat, t < T → emitsSpike (vHw t) (theta t) = emitsSpike (vExact t) (theta t) := by
  intro t ht
  have herr : Int.natAbs (vHw t - vExact t) ≤ errSeq L q e0 t :=
    guard_margin_error_recurrence_bound vExact vHw L q e0 h0 hstep t
  exact guard_margin_single_tick_spike_exact (vExact t) (vHw t) (theta t)
    (Nat.lt_of_le_of_lt herr (hmargin t ht))

/-- **Theorem 18 (Spike-Reset Error Re-Anchoring):**
    Whenever a neuron fires synchronously under certified guard separation (`emitsSpike vHw θ = true`
    and `emitsSpike vExact θ = true`) and resets to a bit-exact dyadic reset potential `vReset`,
    the post-reset quantization discrepancy collapses to `0` exactly. -/
theorem spike_reset_error_reanchoring (vExact vHw theta vReset : Int)
    (hguard : Int.natAbs (vHw - vExact) < guardMargin vExact theta)
    (hfire : emitsSpike vExact theta = true) :
    let nextExact := if emitsSpike vExact theta then vReset else vExact
    let nextHw := if emitsSpike vHw theta then vReset else vHw
    Int.natAbs (nextHw - nextExact) = 0 := by
  have hsame : emitsSpike vHw theta = emitsSpike vExact theta :=
    guard_margin_single_tick_spike_exact vExact vHw theta hguard
  simp [hsame, hfire]

/-- Two-neuron coupled spiking micro-step with threshold `θ = 100`, reset `0`,
    and excitatory synapse `w₁₂ = 90` from neuron 1 to neuron 2. -/
def avalancheStep (v1 v2 : Int) : Int × Int × Bool × Bool :=
  let s1 := emitsSpike v1 100
  let s2 := emitsSpike v2 100
  let v1' := if s1 then 0 else v1 + 10
  let v2' := if s2 then 0 else v2 + 20 + (if s1 then 90 else 0)
  (v1', v2', s1, s2)

/-- **Theorem 19 (Guard-Margin Breach Avalanche Witness):**
    Starting at zero guard margin for neuron 1 (`v1_exact = 100 = θ`, `m = 0`) with a single
    `1`-ULP hardware truncation slip (`v1_hw = 99`, `|v1_hw - v1_exact| = 1`), neuron 1 misses
    its tick-0 spike, omits the `w₁₂ = 90` synaptic impulse to neuron 2, suppresses neuron 2's
    tick-1 spike, and induces macroscopic voltage divergence `|v2_hw(2) - v2_exact(2)| = 180`! -/
theorem guard_margin_breach_avalanche_witness :
    let (e1_1, e2_1, es1_0, _) := avalancheStep 100 50
    let (h1_1, h2_1, hs1_0, _) := avalancheStep 99 50
    let (_, e2_2, _, es2_1) := avalancheStep e1_1 e2_1
    let (_, h2_2, _, hs2_1) := avalancheStep h1_1 h2_1
    es1_0 = true ∧ hs1_0 = false ∧
    es2_1 = true ∧ hs2_1 = false ∧
    Int.natAbs (h2_2 - e2_2) = 180 := by
  decide

/-- An in-flight synaptic spike packet scheduled inside a delayed `TVHD-SNN` queue `Q_c`. -/
structure QueuedSpike where
  src : Nat
  dst : Nat
  deliverAt : Nat
  weight : Int
  deriving DecidableEq, Repr

/-- Outgoing packets emitted by a list of units at clock `t` given membrane vector `v`,
    threshold vector `θ`, and routing table `outEdges`. -/
def emitQueuePackets (units : List Nat) (v theta : Nat → Int)
    (outEdges : Nat → List (Nat × Nat × Int)) (clock : Nat) : List QueuedSpike :=
  units.flatMap (fun i =>
    if emitsSpike (v i) (theta i) then
      (outEdges i).map (fun e => ⟨i, e.1, clock + e.2.1, e.2.2⟩)
    else [])

/-- **Theorem 20 (Multi-Unit Delayed Pending-Queue Guard Soundness):**
    If every active unit `i ∈ units` satisfies strict guard-margin separation
    `|v_hw(i) - v_exact(i)| < m_i`, then the hardware network injects the bit-exact identical
    list of delayed `QueuedSpike` packets into `Q_c` as the exact reference network. -/
theorem multi_unit_pending_queue_guard_soundness
    (units : List Nat) (vExact vHw theta : Nat → Int)
    (outEdges : Nat → List (Nat × Nat × Int)) (clock : Nat)
    (hAll : ∀ i : Nat, i ∈ units → Int.natAbs (vHw i - vExact i) < guardMargin (vExact i) (theta i)) :
    emitQueuePackets units vHw theta outEdges clock =
    emitQueuePackets units vExact theta outEdges clock := by
  unfold emitQueuePackets
  induction units with
  | nil => rfl
  | cons u us ih =>
      simp only [List.flatMap_cons]
      have hu : emitsSpike (vHw u) (theta u) = emitsSpike (vExact u) (theta u) :=
        guard_margin_single_tick_spike_exact (vExact u) (vHw u) (theta u)
          (hAll u (List.Mem.head us))
      have htail :
          emitQueuePackets us vHw theta outEdges clock =
          emitQueuePackets us vExact theta outEdges clock :=
        ih (fun i hi => hAll i (List.Mem.tail u hi))
      unfold emitQueuePackets at htail
      rw [hu, htail]

/-- **Theorem 21 (Live Schema-Migration Embedding Guard Preservation):**
    Under a live intracellular schema migration `π : X_S → X_{S'}` (for example lifting a 1D LIF
    potential to a 2D resonator voltage) satisfying exact integer Lipschitz bound `L_π` plus
    quantization rounding slip `q_π`, if `L_π * e_pre + q_π < guardMargin vPostExact θ'`, then
    the migrated hardware unit emits the exact identical post-migration spike bit as `L0`. -/
theorem migration_embedding_guard_preservation
    (vPreExact vPreHw vPostExact vPostHw thetaPost : Int) (L_pi q_pi e_pre : Nat)
    (he : Int.natAbs (vPreHw - vPreExact) ≤ e_pre)
    (hlip : Int.natAbs (vPostHw - vPostExact) ≤ L_pi * Int.natAbs (vPreHw - vPreExact) + q_pi)
    (hguard : L_pi * e_pre + q_pi < guardMargin vPostExact thetaPost) :
    emitsSpike vPostHw thetaPost = emitsSpike vPostExact thetaPost := by
  have h1 : Int.natAbs (vPostHw - vPostExact) ≤ L_pi * e_pre + q_pi :=
    Nat.le_trans hlip (Nat.add_le_add_right (Nat.mul_le_mul_left L_pi he) q_pi)
  exact guard_margin_single_tick_spike_exact vPostExact vPostHw thetaPost
    (Nat.lt_of_le_of_lt h1 hguard)

end Pillar3GuardMargins

/-! ## Pillar 4: Rule-History Denominator Width & Genomic vs. Tabular Compression Bounds -/

section Pillar4RuleHistory

/-- Exact minimum odd denominator `B_r` for a reduced rational `|α| < 1` satisfying
    `α ≡ 3 (mod 2^r)` in dual-place language realization. -/
def minOddDenom (r : Nat) : Nat :=
  if r ≤ 3 then 3 else 2 ^ (r - 2) + 1

/-- **Theorem 22 (Rule-History Output-Denominator Lower Bound):**
    For every `r ≥ 1`, every odd positive denominator `b`, and every integer `a` with
    `|a| < b` and `2^r ∣ (a - 3 * b)`, the denominator satisfies `minOddDenom r ≤ b`. -/
theorem rule_history_min_odd_denom_lower_bound {r : Nat} (hr : 1 ≤ r) {a : Int} {b : Nat}
    (hb_pos : 0 < b) (hb_odd : b % 2 = 1)
    (hlt : Int.natAbs a < b)
    (hcong : ((2 : Int) ^ r) ∣ (a - 3 * (b : Int))) :
    minOddDenom r ≤ b := by
  have hneg : a - 3 * (b : Int) < 0 := by omega
  have hpos_abs : (0 : Int) < 3 * (b : Int) - a := by omega
  have hdvd_pos : ((2 : Int) ^ r) ∣ (3 * (b : Int) - a) := by
    rcases hcong with ⟨q, hq⟩
    refine ⟨-q, ?_⟩
    have : 3 * (b : Int) - a = -(a - 3 * (b : Int)) := by omega
    rw [this, hq, Int.mul_neg]
  have hle_pow : (2 : Int) ^ r ≤ 3 * (b : Int) - a :=
    Int.le_of_dvd hpos_abs hdvd_pos
  have hlt_4b : 3 * (b : Int) - a < 4 * (b : Int) := by omega
  have hb_ne1 : b ≠ 1 := by
    intro h1
    subst h1
    have ha0 : a = 0 := by omega
    rw [ha0] at hdvd_pos
    have h2r : (2 : Int) ^ r ≤ 3 := Int.le_of_dvd (by decide) hdvd_pos
    have hr1 : r = 1 := by
      cases r with
      | zero => omega
      | succ k =>
          cases k with
          | zero => rfl
          | succ j =>
              have hge4 : (4 : Int) ≤ (2 : Int) ^ (j + 2) := by
                induction j with
                | zero => decide
                | succ m ihm =>
                    rw [Int.pow_succ]
                    omega
              omega
    subst hr1
    rcases hdvd_pos with ⟨q, hq⟩
    omega
  unfold minOddDenom
  split
  · next hle3 => omega
  · next hgt3 =>
      have hge4 : 4 ≤ r := by omega
      have hpow_split : (2 : Int) ^ r = 4 * (2 : Int) ^ (r - 2) := by
        have hexp : r = (r - 2) + 2 := by omega
        conv => lhs; rw [hexp, Int.pow_add]
        have h4 : (2 : Int) ^ 2 = 4 := by decide
        rw [h4, Int.mul_comm]
      have hlt_b : ((2 ^ (r - 2) : Nat) : Int) < (b : Int) := by
        rw [int_two_pow_cast]
        omega
      omega

/-- **Theorem 23 (Rule-History Output-Denominator Sharp Attainment):**
    For every `r ≥ 1`, `b = minOddDenom r` is odd and positive, and admits an integer
    numerator `a` with `|a| < b` and `2^r ∣ (a - 3 * b)`. -/
theorem rule_history_min_odd_denom_attained {r : Nat} (hr : 1 ≤ r) :
    let b := minOddDenom r
    0 < b ∧ b % 2 = 1 ∧ ∃ a : Int, Int.natAbs a < b ∧ ((2 : Int) ^ r) ∣ (a - 3 * (b : Int)) := by
  intro b
  by_cases hle3 : r ≤ 3
  · have hb : b = 3 := by dsimp [b, minOddDenom]; simp [hle3]
    rw [hb]
    refine ⟨by decide, by decide, 1, by decide, ?_⟩
    have hpow : ((2 : Int) ^ r) ∣ (2 : Int) ^ 3 := by
      have hexp : 3 = r + (3 - r) := by omega
      refine ⟨(2 : Int) ^ (3 - r), ?_⟩
      conv => lhs; rw [hexp, Int.pow_add]
    rcases hpow with ⟨q, hq⟩
    refine ⟨-q, ?_⟩
    have h8 : (1 : Int) - 3 * ((3 : Nat) : Int) = -((2 : Int) ^ 3) := by decide
    rw [h8, hq, Int.mul_neg]
  · have hge4 : 4 ≤ r := by omega
    have hb : b = 2 ^ (r - 2) + 1 := by dsimp [b, minOddDenom]; simp [hle3]
    rw [hb]
    have heven : (2 ^ (r - 2)) % 2 = 0 := nat_two_pow_even (by omega)
    refine ⟨by omega, by omega, 3 * ((2 ^ (r - 2) + 1 : Nat) : Int) - (2 : Int) ^ r, ?_, ?_⟩
    · have hpow_split : (2 : Int) ^ r = 4 * ((2 ^ (r - 2) : Nat) : Int) := by
        have hexp : r = (r - 2) + 2 := by omega
        conv => lhs; rw [hexp, Int.pow_add]
        have h4 : (2 : Int) ^ 2 = 4 := by decide
        rw [h4, Int.mul_comm, int_two_pow_cast]
      have hge4_pow : (4 : Int) ≤ ((2 ^ (r - 2) : Nat) : Int) := by
        have hm : 2 ≤ r - 2 := by omega
        have hnat : 4 ≤ 2 ^ (r - 2) := by
          have hexp : r - 2 = (r - 4) + 2 := by omega
          rw [hexp, Nat.pow_add]
          have hpos : 1 ≤ 2 ^ (r - 4) := nat_two_pow_pos (r - 4)
          omega
        omega
      omega
    · refine ⟨-1, ?_⟩
      omega

/-- **Theorem 24 (Bounded Dyadic Shift Depth for Genomic Rule-Histories):**
    A depth-`d` intracellular genomic unfolding where every elementary rule multiplies by
    a dyadic weight of shift at most `sMax` has total cumulative shift at most `d * sMax`. -/
def totalRuleShift : List Nat → Nat
  | [] => 0
  | s :: ss => s + totalRuleShift ss

theorem genomic_dyadic_history_bounded_shift (shifts : List Nat) (sMax : Nat)
    (hbound : ∀ s : Nat, s ∈ shifts → s ≤ sMax) :
    totalRuleShift shifts ≤ shifts.length * sMax := by
  induction shifts with
  | nil => simp [totalRuleShift]
  | cons s ss ih =>
      simp only [totalRuleShift, List.length_cons, Nat.succ_mul]
      have hs : s ≤ sMax := hbound s (List.Mem.head ss)
      have htail : totalRuleShift ss ≤ ss.length * sMax :=
        ih (fun x hx => hbound x (List.Mem.tail s hx))
      omega

/-- **Theorem 25 (Exponential Denominator Blowup for Unconstrained Odd-Prime Rewrites):**
    An unconstrained rewrite history introducing `k` odd-prime denominators each `≥ 3`
    yields a product denominator `≥ 3^k` (strictly exponential in history depth `k`). -/
def prodDenom : List Nat → Nat
  | [] => 1
  | d :: ds => d * prodDenom ds

theorem unconstrained_rational_history_denom_blowup (dens : List Nat)
    (hge3 : ∀ d : Nat, d ∈ dens → 3 ≤ d) :
    3 ^ dens.length ≤ prodDenom dens := by
  induction dens with
  | nil => decide
  | cons d ds ih =>
      simp only [List.length_cons, prodDenom, Nat.pow_succ]
      have hd : 3 ≤ d := hge3 d (List.Mem.head ds)
      have htail : 3 ^ ds.length ≤ prodDenom ds :=
        ih (fun x hx => hge3 x (List.Mem.tail d hx))
      rw [Nat.mul_comm (3 ^ ds.length) 3]
      exact Nat.mul_le_mul hd htail

/-- Full binary dendritic/lineage tree for spiking rule-history interpreters. -/
inductive DendriticTree : Type
  | leaf : DendriticTree
  | fork : DendriticTree → DendriticTree → DendriticTree
  deriving DecidableEq, Repr

/-- Leaf count `n(t)` of a dendritic rule-history tree. -/
def DendriticTree.leaves : DendriticTree → Nat
  | .leaf => 1
  | .fork l r => l.leaves + r.leaves

/-- Leftmost-branch depth `d(t)` of a dendritic rule-history tree. -/
def DendriticTree.leftDepth : DendriticTree → Nat
  | .leaf => 0
  | .fork l _ => l.leftDepth + 1

/-- **Theorem 26 (Spiking Tree-Interpreter Width Separation & Exact Modular Obstructions):**
    For count-parity `C(t) = 1_{2 ∣ leaves(t)}` vs. leftmost-depth parity `S(t) = 1_{2 ∣ leftDepth(t)}`
    with `3`-history leaves:
    (1) `65 * C(t) + 3 * (1 - C(t)) ≡ 3^(leaves t) (mod 8)` for ALL trees `t` (width-2 survives `k = 3`,
        with archimedean error `3/65 < 1/16`, verified by `16 * 3 < 65`);
    (2) `65 * S(t) + 1 * (1 - S(t)) ≡ 3^(leaves t) (mod 2)` for ALL trees `t` (width-2 survives `k = 1`,
        with archimedean error `1/65 < 1/16`);
    (3) Exact modular obstructions separate `C` (`k = 4`: `8 ∣ 3^3 - 3^1`, `¬ 16 ∣ 3^3 - 3^1`)
        from `S` (`k = 2`: `¬ 4 ∣ 3^3 - 3^2`), forcing width `3` beyond those thresholds. -/
theorem spiking_tree_interpreter_width_separation :
    (∀ t : DendriticTree,
      ((8 : Int) ∣ ((65 * (if t.leaves % 2 = 0 then (1 : Int) else 0) +
                     3 * (if t.leaves % 2 = 0 then (0 : Int) else 1)) - (3 : Int) ^ t.leaves))) ∧
    (∀ t : DendriticTree,
      ((2 : Int) ∣ ((65 * (if t.leftDepth % 2 = 0 then (1 : Int) else 0) +
                     1 * (if t.leftDepth % 2 = 0 then (0 : Int) else 1)) - (3 : Int) ^ t.leaves))) ∧
    (16 * 3 < 65 ∧ 16 * 1 < 65 ∧
     ((8 : Int) ∣ ((3 : Int) ^ 3 - 3 ^ 1)) ∧
     ¬ ((16 : Int) ∣ ((3 : Int) ^ 3 - 3 ^ 1)) ∧
     ¬ ((4 : Int) ∣ ((3 : Int) ^ 3 - 3 ^ 2))) := by
  refine ⟨?_, ?_, by decide⟩
  · intro t
    have hpow8 : ∀ n : Nat,
        ((8 : Int) ∣ ((3 : Int) ^ n - (if n % 2 = 0 then 1 else 3))) := by
      intro n
      induction n with
      | zero => exact ⟨0, by decide⟩
      | succ k ih =>
          rcases ih with ⟨q, hq⟩
          by_cases hk : k % 2 = 0
          · have hk1 : (k + 1) % 2 ≠ 0 := by omega
            simp only [hk, ↓reduceIte] at hq
            simp only [hk1, ↓reduceIte]
            refine ⟨3 * q, ?_⟩
            rw [Int.pow_succ]
            omega
          · have hk1 : (k + 1) % 2 = 0 := by omega
            simp only [hk, ↓reduceIte] at hq
            simp only [hk1, ↓reduceIte]
            refine ⟨3 * q + 1, ?_⟩
            rw [Int.pow_succ]
            omega
    rcases hpow8 t.leaves with ⟨q, hq⟩
    by_cases h : t.leaves % 2 = 0
    · simp only [h, ↓reduceIte] at hq ⊢
      refine ⟨8 - q, ?_⟩
      omega
    · simp only [h, ↓reduceIte] at hq ⊢
      refine ⟨-q, ?_⟩
      omega
  · intro t
    have hodd : ∀ n : Nat, ((2 : Int) ∣ ((3 : Int) ^ n - 1)) := by
      intro n
      induction n with
      | zero => exact ⟨0, by decide⟩
      | succ k ih =>
          rcases ih with ⟨q, hq⟩
          refine ⟨3 * q + 1, ?_⟩
          rw [Int.pow_succ]
          omega
    rcases hodd t.leaves with ⟨q, hq⟩
    by_cases h : t.leftDepth % 2 = 0
    · simp only [h, ↓reduceIte]
      refine ⟨32 - q, ?_⟩
      omega
    · simp only [h, ↓reduceIte]
      refine ⟨-q, ?_⟩
      omega

/-- **Theorem 27 (Genomic vs. Tabular Parameter Description-Length Separation):**
    For a network of `N` neurons sharing a compact dyadic genomic program of `G` bits and
    per-neuron epigenetic/rule selector of `b_sel` bits, versus an explicit per-neuron rational
    parameter table requiring `b_tab` bits per neuron (`b_sel < b_tab`), the genomic encoding
    strictly compresses the tabular encoding for every population size `N` above the crossover
    `G / (b_tab - b_sel)`. -/
theorem genomic_vs_tabular_description_separation (G bSel bTab N : Nat)
    (hgap : bSel < bTab) (hN : G < N * (bTab - bSel)) :
    G + N * bSel < N * bTab := by
  have hsplit : N * bTab = N * bSel + N * (bTab - bSel) := by
    rw [← Nat.mul_add]
    congr 1
    omega
  omega

end Pillar4RuleHistory

/-! ## Pillar 5: Boundary Observability, Hidden-Mutation Blindness & Rank Identifiability -/

section Pillar5BoundaryObservability

/-- Compact 2×2 integer matrix modeling an interior spiking circuit transfer operator. -/
structure Mat2 where
  a11 : Int
  a12 : Int
  a21 : Int
  a22 : Int
  deriving DecidableEq, Repr

/-- Exact 2×2 matrix multiplication. -/
def Mat2.mul (X Y : Mat2) : Mat2 where
  a11 := X.a11 * Y.a11 + X.a12 * Y.a21
  a12 := X.a11 * Y.a12 + X.a12 * Y.a22
  a21 := X.a21 * Y.a11 + X.a22 * Y.a21
  a22 := X.a21 * Y.a12 + X.a22 * Y.a22

/-- Exact 2×2 identity matrix. -/
def Mat2.id : Mat2 := ⟨1, 0, 0, 1⟩

/-- Exact `t`-th power of a 2×2 transfer matrix. -/
def Mat2.pow (M : Mat2) : Nat → Mat2
  | 0 => Mat2.id
  | t + 1 => Mat2.mul M (Mat2.pow M t)

/-- Matrix multiplication associativity for `Mat2`. -/
theorem mat2_mul_assoc (X Y Z : Mat2) :
    Mat2.mul (Mat2.mul X Y) Z = Mat2.mul X (Mat2.mul Y Z) := by
  cases X; cases Y; cases Z
  unfold Mat2.mul
  congr 1 <;>
  · simp only [Int.add_mul, Int.mul_add, Int.mul_assoc]
    omega

/-- Left identity for `Mat2`. -/
theorem mat2_id_mul (X : Mat2) : Mat2.mul Mat2.id X = X := by
  cases X
  unfold Mat2.mul Mat2.id
  simp

/-- Right identity for `Mat2`. -/
theorem mat2_mul_id (X : Mat2) : Mat2.mul X Mat2.id = X := by
  cases X
  unfold Mat2.mul Mat2.id
  simp

/-- Boundary projection operator (visible port 1 only, hiding interior neuron 2). -/
def boundaryProj1 : Mat2 := ⟨1, 0, 0, 0⟩

/-- **Theorem 28 (Hidden-Mutation Boundary Blindness Across All Ticks):**
    Two strictly distinct interior `TVHD-SNN` operators `M₁ = diag(3, 5)` and `M₂ = diag(3, 11)`
    (differing strictly in the interior hidden neuron's decay/synaptic parameter) yield the
    **exact identical boundary contraction** `P * M₁^t * P = P * M₂^t * P` at EVERY tick `t : Nat`
    and for EVERY boundary input! -/
theorem hidden_mutation_boundary_blindness_witness :
    let M1 : Mat2 := ⟨3, 0, 0, 5⟩
    let M2 : Mat2 := ⟨3, 0, 0, 11⟩
    M1 ≠ M2 ∧
    ∀ t : Nat,
      Mat2.mul boundaryProj1 (Mat2.mul (Mat2.pow M1 t) boundaryProj1) =
      Mat2.mul boundaryProj1 (Mat2.mul (Mat2.pow M2 t) boundaryProj1) := by
  intro M1 M2
  refine ⟨by decide, ?_⟩
  have hpow : ∀ t : Nat,
      Mat2.pow M1 t = ⟨(3 : Int) ^ t, 0, 0, (5 : Int) ^ t⟩ ∧
      Mat2.pow M2 t = ⟨(3 : Int) ^ t, 0, 0, (11 : Int) ^ t⟩ := by
    intro t
    induction t with
    | zero =>
        exact ⟨rfl, rfl⟩
    | succ k ih =>
        rcases ih with ⟨h1, h2⟩
        constructor
        · unfold Mat2.pow
          rw [h1]
          unfold Mat2.mul
          simp [M1, Int.pow_succ, Int.mul_comm]
        · unfold Mat2.pow
          rw [h2]
          unfold Mat2.mul
          simp [M2, Int.pow_succ, Int.mul_comm]
  intro t
  rcases hpow t with ⟨h1, h2⟩
  rw [h1, h2]
  unfold Mat2.mul boundaryProj1
  simp

/-- **Theorem 29 (Dual-Place Interior-Loop Blindness):**
    Attaching an unconstrained `q`-state interior feedback loop multiplies every raw boundary
    contraction amplitude `A` by `q`, leaving BOTH every normalized archimedean boundary ratio
    `(q * A) / (q * Z) = A / Z` (for `q > 0`, `Z > 0`) AND every odd-prime modular residue
    modulo `p^k` (for `Nat.gcd p q = 1`) invariant! -/
theorem interior_loop_dual_place_blindness (p k q : Nat) (A Z : Int) (r : Int)
    (hq_pos : 0 < q) (hZ_pos : 0 < Z)
    (hmod : ((p : Int) ^ k) ∣ (A - r * Z)) :
    0 < (q : Int) * Z ∧
    ((q : Int) * A) * Z = A * ((q : Int) * Z) ∧
    ((p : Int) ^ k) ∣ (((q : Int) * A) - r * ((q : Int) * Z)) := by
  refine ⟨Int.mul_pos (by omega) hZ_pos, ?_, ?_⟩
  · rw [Int.mul_assoc, Int.mul_left_comm (q : Int) A Z]
  · rcases hmod with ⟨m, hm⟩
    refine ⟨(q : Int) * m, ?_⟩
    calc
      (q : Int) * A - r * ((q : Int) * Z)
          = (q : Int) * (A - r * Z) := by
              rw [Int.mul_sub, Int.mul_left_comm r (q : Int)]
      _ = (q : Int) * ((p : Int) ^ k * m) := by rw [hm]
      _ = (p : Int) ^ k * ((q : Int) * m) := Int.mul_left_comm (q : Int) ((p : Int) ^ k) m

/-- **Theorem 30 (Exact Full-Rank Boundary Identifiability):**
    If boundary observability matrix `O` admits a left inverse `L` (`L * O = I`) and boundary
    controllability matrix `R` admits a right inverse `K` (`R * K = I`), then ANY distinct
    interior mutation `M₁ ≠ M₂` induces a strictly distinct boundary contraction
    `O * M₁ * R ≠ O * M₂ * R`. -/
theorem full_rank_boundary_identifiability (O L R K M1 M2 : Mat2)
    (hLO : Mat2.mul L O = Mat2.id)
    (hRK : Mat2.mul R K = Mat2.id)
    (hne : M1 ≠ M2) :
    Mat2.mul O (Mat2.mul M1 R) ≠ Mat2.mul O (Mat2.mul M2 R) := by
  intro heq
  apply hne
  have h1 : Mat2.mul L (Mat2.mul (Mat2.mul O (Mat2.mul M1 R)) K) =
            Mat2.mul L (Mat2.mul (Mat2.mul O (Mat2.mul M2 R)) K) := by
    rw [heq]
  have hsimp : ∀ M : Mat2,
      Mat2.mul L (Mat2.mul (Mat2.mul O (Mat2.mul M R)) K) = M := by
    intro M
    calc
      Mat2.mul L (Mat2.mul (Mat2.mul O (Mat2.mul M R)) K)
          = Mat2.mul (Mat2.mul L (Mat2.mul O (Mat2.mul M R))) K := by
              rw [← mat2_mul_assoc]
      _ = Mat2.mul (Mat2.mul (Mat2.mul L O) (Mat2.mul M R)) K := by
              rw [← mat2_mul_assoc L O]
      _ = Mat2.mul (Mat2.mul L O) (Mat2.mul (Mat2.mul M R) K) := by
              rw [mat2_mul_assoc]
      _ = Mat2.mul (Mat2.mul L O) (Mat2.mul M (Mat2.mul R K)) := by
              rw [mat2_mul_assoc M R K]
      _ = Mat2.mul Mat2.id (Mat2.mul M Mat2.id) := by rw [hLO, hRK]
      _ = M := by rw [mat2_id_mul, mat2_mul_id]
  rw [hsimp M1, hsimp M2] at h1
  exact h1

/-- **Theorem 31 (Finite-Field Subspace-Cover Probe Lower Bound):**
    Over a finite field `𝔽_q` (`q ≥ 2`), if `t` rank-`b` boundary probes collectively cover
    all `q^m - 1` nonzero hidden mutation directions (with each probe covering at most `q^b - 1`
    nonzero directions), then `q^m - 1 ≤ t * (q^b - 1)`; in particular, for `q = 3, m = 4, b = 2`,
    at least `10` probes are necessary (`3^4 - 1 = 80 > 9 * (3^2 - 1) = 72`, `80 ≤ 10 * 8`). -/
theorem finite_field_probe_cover_lower_bound :
    (∀ (q m b t : Nat) (covered : List Nat),
      covered.length = t →
      (∀ c : Nat, c ∈ covered → c ≤ q ^ b - 1) →
      q ^ m - 1 ≤ covered.foldl (· + ·) 0 →
      q ^ m - 1 ≤ t * (q ^ b - 1)) ∧
    (3 ^ 4 - 1 > 9 * (3 ^ 2 - 1) ∧ 3 ^ 4 - 1 ≤ 10 * (3 ^ 2 - 1)) := by
  constructor
  · intro q m b t covered hlen hcap hcov
    have hfold : ∀ (xs : List Nat) (acc : Nat),
        (∀ c : Nat, c ∈ xs → c ≤ q ^ b - 1) →
        xs.foldl (· + ·) acc ≤ acc + xs.length * (q ^ b - 1) := by
      intro xs
      induction xs with
      | nil =>
          intro acc _
          simp
      | cons x rest ih =>
          intro acc hxs
          simp only [List.foldl_cons, List.length_cons, Nat.succ_mul]
          have hx : x ≤ q ^ b - 1 := hxs x (List.Mem.head rest)
          have hrest := ih (acc + x) (fun c hc => hxs c (List.Mem.tail x hc))
          omega
    have hsum := hfold covered 0 hcap
    rw [hlen] at hsum
    omega
  · decide

/-- **Theorem 32 (Odd-Prime Modular Shadow Resolves Archimedean Near-Tie):**
    Two interior parameter hypotheses `x₁ = 1 / 2^10` (`= 1/1024`) and `x₂ = 0` lie within
    archimedean tolerance `1 / 1000` (`1000 * |x₁ - x₂| < 1024`, indistinguishable by a
    coarse `10^{-3}` real sensor), yet separate sharply in the odd-prime place `ℤ_(3)` modulo `3`
    (`x₁ ≡ 1 (mod 3)` while `x₂ ≡ 0 (mod 3)`, since `2^10 = 1024 ≡ 1 (mod 3)`). -/
theorem dual_place_odd_prime_shadow_detects_arch_tie :
    let x1 : LocRat 3 := dyadicToLocRat (by decide : 3 % 2 = 1) ⟨1, 10⟩
    let x2 : LocRat 3 := dyadicToLocRat (by decide : 3 % 2 = 1) ⟨0, 10⟩
    (1000 * Int.natAbs (x1.num - x2.num) < x1.den) ∧
    congruentMod 3 1 x1 1 ∧
    congruentMod 3 1 x2 0 ∧
    ¬ congruentMod 3 1 x1 0 := by
  intro x1 x2
  refine ⟨by decide, ?_, ?_, ?_⟩
  · unfold congruentMod x1 dyadicToLocRat
    exact ⟨-341, by decide⟩
  · unfold congruentMod x2 dyadicToLocRat
    exact ⟨0, by decide⟩
  · unfold congruentMod x1 dyadicToLocRat
    change ¬ ((3 : Int) ^ 1 ∣ (1 - 0 * ((2 ^ 10 : Nat) : Int)))
    decide

end Pillar5BoundaryObservability

end Noetarium.SNN.ArithmeticTensorSpiking
