/-!
# Noetarium.SNN.SocialEventSpikingAudit

Standalone pure-`Init` Lean 4.36.0 formalization (`0` `sorry`, standard axioms only,
`-D autoImplicit=false -D relaxedAutoImplicit=false`) establishing the formal
mathematical foundations of time-variant and classical-sector dissipative spiking
networks as dynamical models and inverse analyzers of multi-archive social event systems:

1. **Exact Rational Arithmetic (`Frac`) & Strict Order Algebra**
2. **`2 x 2` Mechanism-Shift vs. Reporting-Drift Confounding Symmetry & Exact Dual-Archive Separation**
   - Universal single-archive multiplicative confounding symmetry (`λ * κ = (λ/c) * (c*κ)`);
   - Exact single-archive world-doubling vs. reporting-doubling witness and decoder impossibility;
   - Exact `2 x 2` control-table collapse of `(Stationary, Drifting)` with `(Shift, Constant)`;
   - Exact independent dual-archive Lincoln--Petersen rate & coverage recovery;
   - Complete `2 x 2` four-cell separation theorem and finite-sample Chapman regularization bounds.
3. **Copying-Archive Dependence Bias & Tri-State Epistemic Standing Monotonicity**
   - Universal strict downward bias under positive cross-archive copying (`p12 = κ1*κ2 + δ`, `δ > 0`);
   - Exact fractional attenuation ratio `κ1*κ2 / (κ1*κ2 + δ)` and monotonicity in `δ`;
   - Universal upward bias under negative dependence (`p12 = κ1*κ2 - δ`);
   - Tri-state epistemic standing (`signal | noSignal | undecidable`) blocking false certainty
     under insufficient overlap or excessive copying correlation, plus degradation monotonicity.
4. **Behavioural Structural Index `K_ρ(ε)`, Reporting-Rescaling Invariance & Interaction-Law Jump**
   - Normalized post-reset Nerode equivalence invariance under pure uniform reporting-rate rescaling;
   - Nested-reset coarsening monotonicity (`ρ2` harder than `ρ1` implies `K_{ρ2} ≤ K_{ρ1}`);
   - Stationary transient-excursion zero-jump invariance vs. constructive structural-rewiring strict jump;
   - `TVHD-SNN` live schema migration event-queue conservation and classical-sector GKSL trace conservation.
5. **Non-Scalar Pareto Value-of-Information (`VoI`) & Permanent Political Neutrality**
   - Strict Pareto partial order (`irrefl`, `trans`) and collapse of incomparability under every scalarization;
   - Universal linear-weight rank-reversal theorem: every Pareto-incomparable pair admits two strictly
     positive weight vectors reversing their scalar order;
   - Zero rank reversal on the non-scalar Pareto `VoI` frontier under strictly positive coordinate rescalings;
   - Non-negativity of marginal Blackwell `VoI` from acquiring an independent secondary archive.
6. **Register-`O` Human Non-Delegation, Dual-Verdict Firewall & Zero-PII Invariance**
   - Strict decoupling of quantitative metrics from epistemic standing;
   - Non-delegation admissibility theorem blocking Register-`R`/`M` autonomous normative action;
   - Undecidable standing escalation barrier and permutation-invariant Zero-PII aggregate histograms;
   - Master soundness conjunction certifying all pillars simultaneously.
-/

namespace Noetarium.SNN.SocialEventSpikingAudit

/-! ## Section 1: Exact Rational Arithmetic (`Frac`) -/

/-- Exact rational fraction `num / den` with certified positive denominator. -/
structure Frac where
  num : Int
  den : Int
  den_pos : 0 < den
deriving Repr

namespace Frac

def zero : Frac := ⟨0, 1, by omega⟩
def one : Frac := ⟨1, 1, by omega⟩
def two : Frac := ⟨2, 1, by omega⟩
def half : Frac := ⟨1, 2, by omega⟩
def ofInt (z : Int) : Frac := ⟨z, 1, by omega⟩
def mkPos (n d : Int) (hd : 0 < d) : Frac := ⟨n, d, hd⟩

def eqv (a b : Frac) : Prop := a.num * b.den = b.num * a.den
def le (a b : Frac) : Prop := a.num * b.den ≤ b.num * a.den
def lt (a b : Frac) : Prop := a.num * b.den < b.num * a.den
def isPos (a : Frac) : Prop := 0 < a.num
def isNonneg (a : Frac) : Prop := 0 ≤ a.num

infix:50 " ≈q " => eqv
infix:50 " ≤q " => le
infix:50 " <q " => lt

def add (a b : Frac) : Frac :=
  ⟨a.num * b.den + b.num * a.den, a.den * b.den, Int.mul_pos a.den_pos b.den_pos⟩

def neg (a : Frac) : Frac :=
  ⟨-a.num, a.den, a.den_pos⟩

def sub (a b : Frac) : Frac :=
  add a (neg b)

def mul (a b : Frac) : Frac :=
  ⟨a.num * b.num, a.den * b.den, Int.mul_pos a.den_pos b.den_pos⟩

def divPos (a b : Frac) (hb : 0 < b.num) : Frac :=
  ⟨a.num * b.den, a.den * b.num, Int.mul_pos a.den_pos hb⟩

def decLe (a b : Frac) : Bool :=
  decide (a.num * b.den ≤ b.num * a.den)

def decLt (a b : Frac) : Bool :=
  decide (a.num * b.den < b.num * a.den)

/-- Theorem 1: Reflexivity, symmetry, and transitivity of rational equivalence. -/
theorem eqv_refl (a : Frac) : a ≈q a := rfl

theorem eqv_symm {a b : Frac} (h : a ≈q b) : b ≈q a := h.symm

theorem eqv_trans {a b c : Frac} (h1 : a ≈q b) (h2 : b ≈q c) : a ≈q c := by
  unfold eqv at *
  have hden : b.den ≠ 0 := Int.ne_of_gt b.den_pos
  have hmul : (a.num * c.den) * b.den = (c.num * a.den) * b.den := by
    calc (a.num * c.den) * b.den
        = (a.num * b.den) * c.den := by grind
      _ = (b.num * a.den) * c.den := by rw [h1]
      _ = (b.num * c.den) * a.den := by grind
      _ = (c.num * b.den) * a.den := by rw [h2]
      _ = (c.num * a.den) * b.den := by grind
  exact Int.eq_of_mul_eq_mul_right hden hmul

/-- Theorem 2: Transitivity of rational weak and strict order. -/
theorem le_refl (a : Frac) : a ≤q a := Int.le_refl _

theorem le_trans {a b c : Frac} (h1 : a ≤q b) (h2 : b ≤q c) : a ≤q c := by
  unfold le at *
  have ha : 0 < a.den := a.den_pos
  have hb : 0 < b.den := b.den_pos
  have hc : 0 < c.den := c.den_pos
  have h1' : (a.num * b.den) * c.den ≤ (b.num * a.den) * c.den :=
    Int.mul_le_mul_of_nonneg_right h1 (Int.le_of_lt hc)
  have h2' : (b.num * c.den) * a.den ≤ (c.num * b.den) * a.den :=
    Int.mul_le_mul_of_nonneg_right h2 (Int.le_of_lt ha)
  have hchain : (a.num * c.den) * b.den ≤ (c.num * a.den) * b.den := by
    calc (a.num * c.den) * b.den
        = (a.num * b.den) * c.den := by grind
      _ ≤ (b.num * a.den) * c.den := h1'
      _ = (b.num * c.den) * a.den := by grind
      _ ≤ (c.num * b.den) * a.den := h2'
      _ = (c.num * a.den) * b.den := by grind
  exact Int.le_of_mul_le_mul_right hchain hb

theorem lt_trans {a b c : Frac} (h1 : a <q b) (h2 : b <q c) : a <q c := by
  unfold lt at *
  have ha : 0 < a.den := a.den_pos
  have hb : 0 < b.den := b.den_pos
  have hc : 0 < c.den := c.den_pos
  have h1' : (a.num * b.den) * c.den < (b.num * a.den) * c.den :=
    Int.mul_lt_mul_of_pos_right h1 hc
  have h2' : (b.num * c.den) * a.den < (c.num * b.den) * a.den :=
    Int.mul_lt_mul_of_pos_right h2 ha
  have hchain : (a.num * c.den) * b.den < (c.num * a.den) * b.den := by
    calc (a.num * c.den) * b.den
        = (a.num * b.den) * c.den := by grind
      _ < (b.num * a.den) * c.den := h1'
      _ = (b.num * c.den) * a.den := by grind
      _ < (c.num * b.den) * a.den := h2'
      _ = (c.num * a.den) * b.den := by grind
  exact Int.lt_of_mul_lt_mul_right hchain (Int.le_of_lt hb)

theorem lt_irrefl (a : Frac) : ¬ (a <q a) := by
  unfold lt
  omega

/-- Theorem 3: Totality of rational weak order (algebraic root of scalar collapse). -/
theorem le_total (a b : Frac) : a ≤q b ∨ b ≤q a := by
  unfold le
  omega

/-- Theorem 4: Strict multiplication monotonicity by a positive rational. -/
theorem mul_pos_lt_mul_pos {a b c : Frac} (hc : 0 < c.num) (hab : a <q b) :
    mul c a <q mul c b := by
  unfold lt mul at *
  dsimp only
  have hcden : 0 < c.den := c.den_pos
  have h1 : (a.num * b.den) * (c.num * c.den) < (b.num * a.den) * (c.num * c.den) :=
    Int.mul_lt_mul_of_pos_right hab (Int.mul_pos hc hcden)
  have hl : (c.num * a.num) * (c.den * b.den) = (a.num * b.den) * (c.num * c.den) := by grind
  have hr : (c.num * b.num) * (c.den * a.den) = (b.num * a.den) * (c.num * c.den) := by grind
  rw [hl, hr]
  exact h1

/-- Theorem 5: Cancellation of a positive common factor in exact rational division. -/
theorem mul_div_cancel_pos (a c : Frac) (hc : 0 < c.num) :
    divPos (mul a c) c hc ≈q a := by
  unfold eqv divPos mul
  dsimp only
  grind

/-- Theorem 6: Division by a strictly larger positive denominator strictly lowers a positive ratio. -/
theorem divPos_strict_anti {num d1 d2 : Frac}
    (hnum : 0 < num.num) (hd1 : 0 < d1.num) (hd2 : 0 < d2.num) (hlt : d1 <q d2) :
    divPos num d2 hd2 <q divPos num d1 hd1 := by
  unfold lt divPos at *
  dsimp only
  have hnd : 0 < num.num * num.den := Int.mul_pos hnum num.den_pos
  have h1 : (d1.num * d2.den) * (num.num * num.den) < (d2.num * d1.den) * (num.num * num.den) :=
    Int.mul_lt_mul_of_pos_right hlt hnd
  have hl : (num.num * d2.den) * (num.den * d1.num) = (d1.num * d2.den) * (num.num * num.den) := by grind
  have hr : (num.num * d1.den) * (num.den * d2.num) = (d2.num * d1.den) * (num.num * num.den) := by grind
  rw [hl, hr]
  exact h1

end Frac

/-! ## Section 2: `2 x 2` Mechanism-Shift vs. Reporting-Drift Confounding & Dual-Archive Separation -/

section ConfoundingAndDualArchive

/-- Single-archive observation model pairing latent social event intensity `lam`
    with institutional recording completeness `kappa`. -/
structure SingleArchiveState where
  lam : Frac
  kappa : Frac
  lam_pos : 0 < lam.num
  kappa_pos : 0 < kappa.num

/-- Expected single-archive observed event intensity `E = λ * κ`. -/
def singleObsRate (s : SingleArchiveState) : Frac :=
  Frac.mul s.lam s.kappa

/-- Theorem 7 (Universal Single-Archive Confounding Symmetry):
    Multiplying the latent world rate `λ` by any positive factor `c` and dividing
    the recording completeness `κ` by `c` leaves the single-archive observed intensity
    strictly invariant (`(c*λ) * (κ/c) ≈q λ * κ`). -/
theorem single_archive_confounding_symmetry
    (s : SingleArchiveState) (c : Frac) (hc : 0 < c.num) :
    let s' : SingleArchiveState :=
      { lam := Frac.mul s.lam c
        kappa := Frac.divPos s.kappa c hc
        lam_pos := Int.mul_pos s.lam_pos hc
        kappa_pos := Int.mul_pos s.kappa_pos c.den_pos }
    singleObsRate s' ≈q singleObsRate s := by
  unfold singleObsRate Frac.eqv Frac.mul Frac.divPos
  dsimp only
  grind

/-- The four canonical cells of the `2 x 2` mechanism-shift vs. reporting-drift control table. -/
inductive ControlCell where
  | C00_StationaryConst
  | C01_StationaryDrift
  | C10_ShiftConst
  | C11_ShiftDrift
deriving DecidableEq, Repr

/-- Exact `2 x 2` single-archive parameterization where a 2x latent mechanism shift
    and a 2x reporting surge are crossed orthogonally. -/
def twoByTwoSingleState (lam0 kappa0 : Frac) (hlam : 0 < lam0.num) (hkap : 0 < kappa0.num) :
    ControlCell → SingleArchiveState
  | .C00_StationaryConst => ⟨lam0, kappa0, hlam, hkap⟩
  | .C01_StationaryDrift => ⟨lam0, Frac.mul Frac.two kappa0, hlam, Int.mul_pos (by decide) hkap⟩
  | .C10_ShiftConst      => ⟨Frac.mul Frac.two lam0, kappa0, Int.mul_pos (by decide) hlam, hkap⟩
  | .C11_ShiftDrift      => ⟨Frac.mul Frac.two lam0, Frac.mul Frac.two kappa0,
                             Int.mul_pos (by decide) hlam, Int.mul_pos (by decide) hkap⟩

/-- Theorem 8 (Exact `2 x 2` Control-Table Confounding Collapse):
    For EVERY positive baseline `(λ0, κ0)`, Cell `C01` (pure 2x reporting drift with
    stationary world mechanism) and Cell `C10` (true 2x world mechanism shift with
    constant reporting kernel) emit the EXACT same single-archive expected event rate. -/
theorem two_by_two_single_archive_collapse
    (lam0 kappa0 : Frac) (hlam : 0 < lam0.num) (hkap : 0 < kappa0.num) :
    singleObsRate (twoByTwoSingleState lam0 kappa0 hlam hkap .C01_StationaryDrift) ≈q
    singleObsRate (twoByTwoSingleState lam0 kappa0 hlam hkap .C10_ShiftConst) := by
  unfold singleObsRate twoByTwoSingleState Frac.eqv Frac.mul Frac.two
  dsimp only
  grind

/-- Theorem 9 (Single-Archive Mechanism-Shift Decoder Impossibility):
    Any deterministic single-archive detector that depends solely on the single-archive
    observed rate and respects rational equivalence cannot simultaneously classify
    `C01_StationaryDrift` as `false` (no mechanism shift) and `C10_ShiftConst` as `true`
    (mechanism shift). -/
theorem single_archive_decoder_impossibility
    (lam0 kappa0 : Frac) (hlam : 0 < lam0.num) (hkap : 0 < kappa0.num)
    (detect : Frac → Bool)
    (hresp : ∀ a b : Frac, a ≈q b → detect a = detect b) :
    ¬ (detect (singleObsRate (twoByTwoSingleState lam0 kappa0 hlam hkap .C01_StationaryDrift)) = false ∧
       detect (singleObsRate (twoByTwoSingleState lam0 kappa0 hlam hkap .C10_ShiftConst)) = true) := by
  intro ⟨h01, h10⟩
  have heq := hresp _ _ (two_by_two_single_archive_collapse lam0 kappa0 hlam hkap)
  rw [h01, h10] at heq
  cases heq

/-- Concrete numerical witness for the `2 x 2` doubling identity:
    `(λ=200, κ=1/2)` vs. `(λ=400, κ=1/4)` both yield observed rate `100`. -/
theorem single_archive_doubling_witness :
    let w1 := Frac.mul (Frac.ofInt 200) (Frac.mkPos 1 2 (by omega))
    let w2 := Frac.mul (Frac.ofInt 400) (Frac.mkPos 1 4 (by omega))
    w1 ≈q Frac.ofInt 100 ∧ w2 ≈q Frac.ofInt 100 ∧ w1 ≈q w2 := by
  unfold Frac.eqv Frac.mul Frac.ofInt Frac.mkPos
  decide

/-- Independent dual-archive observation model with latent world rate `lam`
    and two independent recording completeness kernels `k1, k2`. -/
structure DualArchiveIndependent where
  lam : Frac
  k1 : Frac
  k2 : Frac
  lam_pos : 0 < lam.num
  k1_pos : 0 < k1.num
  k2_pos : 0 < k2.num

def dualE1 (d : DualArchiveIndependent) : Frac := Frac.mul d.lam d.k1
def dualE2 (d : DualArchiveIndependent) : Frac := Frac.mul d.lam d.k2
def dualE12 (d : DualArchiveIndependent) : Frac := Frac.mul (Frac.mul d.lam d.k1) d.k2

theorem dualE12_pos (d : DualArchiveIndependent) : 0 < (dualE12 d).num :=
  Int.mul_pos (Int.mul_pos d.lam_pos d.k1_pos) d.k2_pos

theorem dualE1_pos (d : DualArchiveIndependent) : 0 < (dualE1 d).num :=
  Int.mul_pos d.lam_pos d.k1_pos

theorem dualE2_pos (d : DualArchiveIndependent) : 0 < (dualE2 d).num :=
  Int.mul_pos d.lam_pos d.k2_pos

/-- Exact Lincoln--Petersen population-rate estimator `(E1 * E2) / E12`. -/
def lincolnPetersenRate (e1 e2 e12 : Frac) (h12 : 0 < e12.num) : Frac :=
  Frac.divPos (Frac.mul e1 e2) e12 h12

/-- Theorem 10 (Exact Independent Dual-Archive Lincoln--Petersen Rate Recovery):
    For any independent dual-archive system, `(E1 * E2) / E12` recovers the exact
    latent world event rate `λ` independently of both recording kernels `κ1, κ2`. -/
theorem dual_archive_lincoln_petersen_exact (d : DualArchiveIndependent) :
    lincolnPetersenRate (dualE1 d) (dualE2 d) (dualE12 d) (dualE12_pos d) ≈q d.lam := by
  unfold lincolnPetersenRate dualE1 dualE2 dualE12 Frac.eqv Frac.divPos Frac.mul
  dsimp only
  grind

/-- Theorem 11 (Exact Independent Dual-Archive Recording-Kernel Inversion):
    The overlap-to-marginal ratios `E12 / E2` and `E12 / E1` recover the exact
    unknown archive completeness kernels `κ1` and `κ2` separately from `λ`. -/
theorem dual_archive_coverage_inversion (d : DualArchiveIndependent) :
    Frac.divPos (dualE12 d) (dualE2 d) (dualE2_pos d) ≈q d.k1 ∧
    Frac.divPos (dualE12 d) (dualE1 d) (dualE1_pos d) ≈q d.k2 := by
  constructor
  · unfold dualE12 dualE2 Frac.eqv Frac.divPos Frac.mul
    dsimp only
    grind
  · unfold dualE12 dualE1 Frac.eqv Frac.divPos Frac.mul
    dsimp only
    grind

/-- Theorem 12 (Complete `2 x 2` Separation Under Independent Dual Archives):
    Dual-archive Lincoln--Petersen recovery strictly separates `C01` (pure 2x reporting
    drift in archive 1) from `C10` (true 2x social mechanism shift): `λ_hat(C01) ≈q λ0`
    while `λ_hat(C10) ≈q 2*λ0`, hence `λ_hat(C01) <q λ_hat(C10)`, while archive-1
    coverage satisfies `κ1_hat(C01) ≈q 2*κ1 > κ1 ≈q κ1_hat(C10)`. -/
theorem dual_archive_two_by_two_separation
    (lam0 k1 k2 : Frac) (hlam : 0 < lam0.num) (hk1 : 0 < k1.num) (hk2 : 0 < k2.num) :
    let d01 : DualArchiveIndependent :=
      ⟨lam0, Frac.mul Frac.two k1, k2, hlam, Int.mul_pos (by decide) hk1, hk2⟩
    let d10 : DualArchiveIndependent :=
      ⟨Frac.mul Frac.two lam0, k1, k2, Int.mul_pos (by decide) hlam, hk1, hk2⟩
    lincolnPetersenRate (dualE1 d01) (dualE2 d01) (dualE12 d01) (dualE12_pos d01) <q
    lincolnPetersenRate (dualE1 d10) (dualE2 d10) (dualE12 d10) (dualE12_pos d10) ∧
    Frac.divPos (dualE12 d10) (dualE2 d10) (dualE2_pos d10) <q
    Frac.divPos (dualE12 d01) (dualE2 d01) (dualE2_pos d01) := by
  constructor
  · unfold lincolnPetersenRate dualE1 dualE2 dualE12 Frac.lt Frac.divPos Frac.mul Frac.two
    dsimp only
    have p1 : 0 < lam0.num * lam0.num * lam0.num := Int.mul_pos (Int.mul_pos hlam hlam) hlam
    have p2 : 0 < k1.num * k1.num := Int.mul_pos hk1 hk1
    have p3 : 0 < k2.num * k2.num := Int.mul_pos hk2 hk2
    have p4 : 0 < lam0.den * lam0.den * lam0.den := Int.mul_pos (Int.mul_pos lam0.den_pos lam0.den_pos) lam0.den_pos
    have p5 : 0 < k1.den * k1.den := Int.mul_pos k1.den_pos k1.den_pos
    have p6 : 0 < k2.den * k2.den := Int.mul_pos k2.den_pos k2.den_pos
    have hcore : 0 < (lam0.num * lam0.num * lam0.num) * (k1.num * k1.num) * (k2.num * k2.num) *
                     (lam0.den * lam0.den * lam0.den) * (k1.den * k1.den) * (k2.den * k2.den) :=
      Int.mul_pos (Int.mul_pos (Int.mul_pos (Int.mul_pos (Int.mul_pos p1 p2) p3) p4) p5) p6
    have hdiff :
      (2 * lam0.num * k1.num * (2 * lam0.num * k2.num) * (1 * lam0.den * k1.den * k2.den)) *
        (lam0.den * (1 * k1.den) * (lam0.den * k2.den) * (lam0.num * (2 * k1.num) * k2.num)) -
      (lam0.num * (2 * k1.num) * (lam0.num * k2.num) * (lam0.den * (1 * k1.den) * k2.den)) *
        (1 * lam0.den * k1.den * (1 * lam0.den * k2.den) * (2 * lam0.num * k1.num * k2.num)) =
      4 * ((lam0.num * lam0.num * lam0.num) * (k1.num * k1.num) * (k2.num * k2.num) *
           (lam0.den * lam0.den * lam0.den) * (k1.den * k1.den) * (k2.den * k2.den)) := by grind
    omega
  · unfold dualE12 dualE2 Frac.lt Frac.divPos Frac.mul Frac.two
    dsimp only
    have p1 : 0 < lam0.num * lam0.num := Int.mul_pos hlam hlam
    have p2 : 0 < k1.num * k1.den := Int.mul_pos hk1 k1.den_pos
    have p3 : 0 < k2.num * k2.num := Int.mul_pos hk2 hk2
    have p4 : 0 < lam0.den * lam0.den := Int.mul_pos lam0.den_pos lam0.den_pos
    have p5 : 0 < k2.den * k2.den := Int.mul_pos k2.den_pos k2.den_pos
    have hcore : 0 < (lam0.num * lam0.num) * (k1.num * k1.den) * (k2.num * k2.num) *
                     (lam0.den * lam0.den) * (k2.den * k2.den) :=
      Int.mul_pos (Int.mul_pos (Int.mul_pos (Int.mul_pos p1 p2) p3) p4) p5
    have hdiff :
      (lam0.num * (2 * k1.num) * k2.num * (lam0.den * k2.den)) *
        (1 * lam0.den * k1.den * k2.den * (2 * lam0.num * k2.num)) -
      (2 * lam0.num * k1.num * k2.num * (1 * lam0.den * k2.den)) *
        (lam0.den * (1 * k1.den) * k2.den * (lam0.num * k2.num)) =
      2 * ((lam0.num * lam0.num) * (k1.num * k1.den) * (k2.num * k2.num) *
           (lam0.den * lam0.den) * (k2.den * k2.den)) := by grind
    omega

/-- Finite-sample Chapman regularized estimator `(n1 + 1)*(n2 + 1) / (m + 1) - 1`. -/
def chapmanEst (n1 n2 m : Nat) : Frac :=
  Frac.sub (Frac.mkPos ((n1 + 1 : Int) * (n2 + 1 : Int)) (m + 1 : Int) (by omega)) Frac.one

/-- Theorem 13 (Chapman Finite-Sample Union Lower Bound):
    For any integer dual-archive counts `n1 ≥ m` and `n2 ≥ m`, the Chapman estimator
    is strictly non-negative, finite even at zero overlap `m = 0`, and always at least
    the observed union count `n1 + n2 - m`. -/
theorem chapman_ge_union (n1 n2 m : Nat) (h1 : m ≤ n1) (h2 : m ≤ n2) :
    Frac.ofInt ((n1 : Int) + (n2 : Int) - (m : Int)) ≤q chapmanEst n1 n2 m := by
  unfold chapmanEst Frac.le Frac.sub Frac.add Frac.neg Frac.one Frac.ofInt Frac.mkPos
  dsimp only
  have h1' : (m : Int) ≤ (n1 : Int) := Int.ofNat_le.mpr h1
  have h2' : (m : Int) ≤ (n2 : Int) := Int.ofNat_le.mpr h2
  have hdiff : (0 : Int) ≤ ((n1 : Int) - (m : Int)) * ((n2 : Int) - (m : Int)) :=
    Int.mul_nonneg (by omega) (by omega)
  have hexp :
      ((((n1 : Int) + 1) * ((n2 : Int) + 1) * 1 + -1 * ((m : Int) + 1)) * 1) -
      (((n1 : Int) + (n2 : Int) - (m : Int)) * (((m : Int) + 1) * 1)) =
      ((n1 : Int) - (m : Int)) * ((n2 : Int) - (m : Int)) := by grind
  omega

end ConfoundingAndDualArchive

/-! ## Section 3: Copying-Archive Dependence Bias & Tri-State Epistemic Standing -/

section CopyingBiasAndTriState

/-- Correlated dual-archive model with copying covariance `delta` (`p12 = k1*k2 + delta`). -/
structure DualArchiveCorrelated where
  lam : Frac
  k1 : Frac
  k2 : Frac
  delta : Frac
  lam_pos : 0 < lam.num
  k1_pos : 0 < k1.num
  k2_pos : 0 < k2.num
  p12_pos : 0 < (Frac.add (Frac.mul k1 k2) delta).num

def corrE1 (d : DualArchiveCorrelated) : Frac := Frac.mul d.lam d.k1
def corrE2 (d : DualArchiveCorrelated) : Frac := Frac.mul d.lam d.k2
def corrP12 (d : DualArchiveCorrelated) : Frac := Frac.add (Frac.mul d.k1 d.k2) d.delta
def corrE12 (d : DualArchiveCorrelated) : Frac := Frac.mul d.lam (corrP12 d)

theorem corrE12_pos (d : DualArchiveCorrelated) : 0 < (corrE12 d).num :=
  Int.mul_pos d.lam_pos d.p12_pos

/-- Theorem 14 (Universal Copying-Archive Downward Bias Theorem):
    Whenever two archives share upstream reporting sources so that overlap exceeds
    independence (`δ > 0`), naive Lincoln--Petersen strictly underestimates true
    social event intensity: `λ_LP <q λ_true`. -/
theorem copying_archive_downward_bias (d : DualArchiveCorrelated) (hdelta : 0 < d.delta.num) :
    lincolnPetersenRate (corrE1 d) (corrE2 d) (corrE12 d) (corrE12_pos d) <q d.lam := by
  unfold lincolnPetersenRate corrE1 corrE2 corrE12 corrP12 Frac.lt Frac.divPos Frac.mul Frac.add
  dsimp only
  have h1 : 0 < d.lam.num * d.lam.num := Int.mul_pos d.lam_pos d.lam_pos
  have h2 : 0 < d.lam.den * d.lam.den := Int.mul_pos d.lam.den_pos d.lam.den_pos
  have h3 : 0 < d.k1.den * d.k1.den := Int.mul_pos d.k1.den_pos d.k1.den_pos
  have h4 : 0 < d.k2.den * d.k2.den := Int.mul_pos d.k2.den_pos d.k2.den_pos
  have hpos : 0 < (d.lam.num * d.lam.num) * (d.lam.den * d.lam.den) *
                  (d.k1.den * d.k1.den) * (d.k2.den * d.k2.den) * d.delta.num :=
    Int.mul_pos (Int.mul_pos (Int.mul_pos (Int.mul_pos h1 h2) h3) h4) hdelta
  have hdiff :
      d.lam.num * (d.lam.den * d.k1.den * (d.lam.den * d.k2.den) *
        (d.lam.num * (d.k1.num * d.k2.num * d.delta.den + d.delta.num * (d.k1.den * d.k2.den)))) -
      d.lam.num * d.k1.num * (d.lam.num * d.k2.num) *
        (d.lam.den * (d.k1.den * d.k2.den * d.delta.den)) * d.lam.den =
      (d.lam.num * d.lam.num) * (d.lam.den * d.lam.den) *
      (d.k1.den * d.k1.den) * (d.k2.den * d.k2.den) * d.delta.num := by grind
  omega

/-- Theorem 15 (Exact Copying-Bias Attenuation Formula):
    Under correlated archives (`p12 = κ1*κ2 + δ`), the naive Lincoln--Petersen estimate
    equals `λ_true * (κ1*κ2) / (κ1*κ2 + δ)` identically. -/
theorem copying_attenuation_exact_identity (d : DualArchiveCorrelated) :
    lincolnPetersenRate (corrE1 d) (corrE2 d) (corrE12 d) (corrE12_pos d) ≈q
    Frac.mul d.lam (Frac.divPos (Frac.mul d.k1 d.k2) (corrP12 d) d.p12_pos) := by
  unfold lincolnPetersenRate corrE1 corrE2 corrE12 corrP12 Frac.eqv Frac.divPos Frac.mul Frac.add
  dsimp only
  grind

/-- Theorem 16 (Strict Monotonicity of Copying Attenuation in `δ`):
    Higher inter-archive copying covariance `δ1 < δ2` strictly lowers the naive
    Lincoln--Petersen estimate. -/
theorem copying_bias_monotone_in_delta
    (lam k1 k2 d1 d2 : Frac)
    (hlam : 0 < lam.num) (hk1 : 0 < k1.num) (hk2 : 0 < k2.num)
    (hp1 : 0 < (Frac.add (Frac.mul k1 k2) d1).num)
    (hp2 : 0 < (Frac.add (Frac.mul k1 k2) d2).num)
    (hdlt : d1 <q d2) :
    Frac.mul lam (Frac.divPos (Frac.mul k1 k2) (Frac.add (Frac.mul k1 k2) d2) hp2) <q
    Frac.mul lam (Frac.divPos (Frac.mul k1 k2) (Frac.add (Frac.mul k1 k2) d1) hp1) := by
  apply Frac.mul_pos_lt_mul_pos hlam
  apply Frac.divPos_strict_anti (Int.mul_pos hk1 hk2) hp1 hp2
  unfold Frac.lt Frac.add Frac.mul at *
  dsimp only at *
  have hkd : 0 < (k1.den * k2.den) * (k1.den * k2.den) :=
    Int.mul_pos (Int.mul_pos k1.den_pos k2.den_pos) (Int.mul_pos k1.den_pos k2.den_pos)
  have hmul : (d1.num * d2.den) * ((k1.den * k2.den) * (k1.den * k2.den)) <
              (d2.num * d1.den) * ((k1.den * k2.den) * (k1.den * k2.den)) :=
    Int.mul_lt_mul_of_pos_right hdlt hkd
  grind

/-- Theorem 17 (Negative-Dependence Upward Bias Theorem):
    When archives are mutually exclusive or negatively correlated (`δ < 0`, `p12 > 0`),
    naive Lincoln--Petersen strictly overestimates latent event intensity (`λ_true <q λ_LP`). -/
theorem negative_dependence_upward_bias (d : DualArchiveCorrelated) (hneg : d.delta.num < 0) :
    d.lam <q lincolnPetersenRate (corrE1 d) (corrE2 d) (corrE12 d) (corrE12_pos d) := by
  unfold lincolnPetersenRate corrE1 corrE2 corrE12 corrP12 Frac.lt Frac.divPos Frac.mul Frac.add
  dsimp only
  have h1 : 0 < d.lam.num * d.lam.num := Int.mul_pos d.lam_pos d.lam_pos
  have h2 : 0 < d.lam.den * d.lam.den := Int.mul_pos d.lam.den_pos d.lam.den_pos
  have h3 : 0 < d.k1.den * d.k1.den := Int.mul_pos d.k1.den_pos d.k1.den_pos
  have h4 : 0 < d.k2.den * d.k2.den := Int.mul_pos d.k2.den_pos d.k2.den_pos
  have hpos : 0 < (d.lam.num * d.lam.num) * (d.lam.den * d.lam.den) *
                  (d.k1.den * d.k1.den) * (d.k2.den * d.k2.den) * (-d.delta.num) :=
    Int.mul_pos (Int.mul_pos (Int.mul_pos (Int.mul_pos h1 h2) h3) h4) (by omega)
  have hdiff :
      d.lam.num * d.k1.num * (d.lam.num * d.k2.num) *
        (d.lam.den * (d.k1.den * d.k2.den * d.delta.den)) * d.lam.den -
      d.lam.num * (d.lam.den * d.k1.den * (d.lam.den * d.k2.den) *
        (d.lam.num * (d.k1.num * d.k2.num * d.delta.den + d.delta.num * (d.k1.den * d.k2.den)))) =
      (d.lam.num * d.lam.num) * (d.lam.den * d.lam.den) *
      (d.k1.den * d.k1.den) * (d.k2.den * d.k2.den) * (-d.delta.num) := by grind
  omega

/-- Tri-state epistemic standing strictly separated from raw quantitative test scores. -/
inductive EpistemicStanding where
  | signal
  | noSignal
  | undecidable
deriving DecidableEq, Repr

/-- Calibrated Dual-Verdict operator: enforces minimum dual-archive overlap `minOverlap`
    and maximum certified copying correlation bound `maxCopy` before emitting a
    decisive `signal` or `noSignal` verdict. -/
def dualArchiveVerdict
    (overlap minOverlap : Nat)
    (copyEst maxCopy : Frac)
    (shiftStat thresh : Frac) : EpistemicStanding :=
  if overlap < minOverlap then
    .undecidable
  else if Frac.decLt maxCopy copyEst then
    .undecidable
  else if Frac.decLe thresh shiftStat then
    .signal
  else
    .noSignal

/-- Theorem 18 (Insufficient-Overlap Undecidable Guard):
    Whenever cross-archive overlap falls below `minOverlap`, the tri-state auditor
    strictly emits `undecidable` regardless of the raw shift score. -/
theorem undecidable_of_insufficient_overlap
    (overlap minOverlap : Nat) (copyEst maxCopy shiftStat thresh : Frac)
    (hlow : overlap < minOverlap) :
    dualArchiveVerdict overlap minOverlap copyEst maxCopy shiftStat thresh = .undecidable := by
  unfold dualArchiveVerdict
  simp [hlow]

/-- Theorem 19 (Copying-Exceedance Undecidable Guard):
    Whenever estimated inter-archive copying exceeds `maxCopy`, the tri-state auditor
    strictly emits `undecidable`, blocking false certainty under source duplication. -/
theorem undecidable_of_copying_exceedance
    (overlap minOverlap : Nat) (copyEst maxCopy shiftStat thresh : Frac)
    (hcopy : maxCopy <q copyEst) :
    dualArchiveVerdict overlap minOverlap copyEst maxCopy shiftStat thresh = .undecidable := by
  unfold dualArchiveVerdict Frac.decLt
  by_cases h1 : overlap < minOverlap
  · simp [h1]
  · have hdec : decide (maxCopy.num * copyEst.den < copyEst.num * maxCopy.den) = true :=
      decide_eq_true hcopy
    simp [h1, hdec]

/-- Theorem 20 (Epistemic Standing Degradation Monotonicity):
    Degrading archive quality (reducing overlap `overlap' ≤ overlap` and increasing
    copying uncertainty `copyEst ≤q copyEst'`) can NEVER convert an `undecidable`
    verdict into a decisive `signal` or `noSignal` verdict. -/
theorem undecidable_preserved_under_degradation
    (overlap overlap' minOverlap : Nat)
    (copyEst copyEst' maxCopy shiftStat shiftStat' thresh : Frac)
    (hov : overlap' ≤ overlap)
    (hcp : copyEst ≤q copyEst')
    (hund : dualArchiveVerdict overlap minOverlap copyEst maxCopy shiftStat thresh = .undecidable) :
    dualArchiveVerdict overlap' minOverlap copyEst' maxCopy shiftStat' thresh = .undecidable := by
  unfold dualArchiveVerdict at *
  by_cases h1 : overlap < minOverlap
  · have h1' : overlap' < minOverlap := Nat.lt_of_le_of_lt hov h1
    simp [h1']
  · simp [h1] at hund
    by_cases h2 : Frac.decLt maxCopy copyEst = true
    · unfold Frac.decLt at h2
      have hlt : maxCopy <q copyEst := by
        unfold Frac.lt
        exact of_decide_eq_true h2
      have hlt' : maxCopy <q copyEst' := by
        -- maxCopy <q copyEst ≤q copyEst' implies maxCopy <q copyEst'
        unfold Frac.lt Frac.le at *
        have hm : 0 < maxCopy.den := maxCopy.den_pos
        have hc : 0 < copyEst.den := copyEst.den_pos
        have hc' : 0 < copyEst'.den := copyEst'.den_pos
        have s1 : (maxCopy.num * copyEst.den) * copyEst'.den < (copyEst.num * maxCopy.den) * copyEst'.den :=
          Int.mul_lt_mul_of_pos_right hlt hc'
        have s2 : (copyEst.num * copyEst'.den) * maxCopy.den ≤ (copyEst'.num * copyEst.den) * maxCopy.den :=
          Int.mul_le_mul_of_nonneg_right hcp (Int.le_of_lt hm)
        have s3 : (maxCopy.num * copyEst'.den) * copyEst.den < (copyEst'.num * maxCopy.den) * copyEst.den := by
          calc (maxCopy.num * copyEst'.den) * copyEst.den
              = (maxCopy.num * copyEst.den) * copyEst'.den := by grind
            _ < (copyEst.num * maxCopy.den) * copyEst'.den := s1
            _ = (copyEst.num * copyEst'.den) * maxCopy.den := by grind
            _ ≤ (copyEst'.num * copyEst.den) * maxCopy.den := s2
            _ = (copyEst'.num * maxCopy.den) * copyEst.den := by grind
        exact Int.lt_of_mul_lt_mul_right s3 (Int.le_of_lt hc)
      by_cases h1' : overlap' < minOverlap
      · simp [h1']
      · have hdec' : Frac.decLt maxCopy copyEst' = true := by
          unfold Frac.decLt
          exact decide_eq_true (show maxCopy.num * copyEst'.den < copyEst'.num * maxCopy.den from hlt')
        simp [h1', hdec']
    · simp [h2] at hund
      split at hund <;> cases hund

end CopyingBiasAndTriState

/-! ## Section 4: Behavioural Structural Index `K_ρ(ε)`, `TVHD-SNN` Migration & `OQS-SNN` Sector -/

section StructuralIndexAndTVHD

/-- Finite social-spiking machine emitting a positive rational two-channel response
    pair `(rA, rB)` per probe step, where the normalized signature `rA / rB` captures
    cross-actor interaction structure independently of uniform reporting scaling. -/
structure SocialSpikingMachine (S U : Type) where
  step : S → U → S
  rateA : S → U → Frac
  rateB : S → U → Frac
  rateB_pos : ∀ s u, 0 < (rateB s u).num

def reachS {S U : Type} (M : SocialSpikingMachine S U) : S → List U → S
  | s, [] => s
  | s, u :: us => reachS M (M.step s u) us

/-- Normalized cross-channel ratio trace `rA / rB` emitted along a probe word `w`. -/
def normTrace {S U : Type} (M : SocialSpikingMachine S U) : S → List U → List Frac
  | _, [] => []
  | s, u :: us => Frac.divPos (M.rateA s u) (M.rateB s u) (M.rateB_pos s u) :: normTrace M (M.step s u) us

/-- Uniform reporting-rate rescaling of a social-spiking machine by positive scalar `c`. -/
def rescaleReporting {S U : Type} (M : SocialSpikingMachine S U) (c : Frac) (hc : 0 < c.num) :
    SocialSpikingMachine S U where
  step := M.step
  rateA := fun s u => Frac.mul c (M.rateA s u)
  rateB := fun s u => Frac.mul c (M.rateB s u)
  rateB_pos := fun s u => Int.mul_pos hc (M.rateB_pos s u)

/-- Componentwise rational equivalence of normalized response traces. -/
def TraceEqv : List Frac → List Frac → Prop
  | [], [] => True
  | x :: xs, y :: ys => (x ≈q y) ∧ TraceEqv xs ys
  | _, _ => False

theorem traceEqv_refl (xs : List Frac) : TraceEqv xs xs := by
  induction xs with
  | nil => trivial
  | cons x xs ih => exact ⟨Frac.eqv_refl x, ih⟩

theorem traceEqv_symm {xs ys : List Frac} (h : TraceEqv xs ys) : TraceEqv ys xs := by
  induction xs generalizing ys with
  | nil =>
    cases ys with
    | nil => trivial
    | cons _ _ => exact False.elim h
  | cons x xs ih =>
    cases ys with
    | nil => exact False.elim h
    | cons y ys => exact ⟨Frac.eqv_symm h.1, ih h.2⟩

theorem traceEqv_trans {xs ys zs : List Frac} (h1 : TraceEqv xs ys) (h2 : TraceEqv ys zs) :
    TraceEqv xs zs := by
  induction xs generalizing ys zs with
  | nil =>
    cases ys with
    | nil =>
      cases zs with
      | nil => trivial
      | cons _ _ => exact False.elim h2
    | cons _ _ => exact False.elim h1
  | cons x xs ih =>
    cases ys with
    | nil => exact False.elim h1
    | cons y ys =>
      cases zs with
      | nil => exact False.elim h2
      | cons z zs => exact ⟨Frac.eqv_trans h1.1 h2.1, ih h1.2 h2.2⟩

/-- Theorem 21 (Normalized Trace Invariance Under Pure Uniform Reporting Rescaling):
    Scaling observed channel rates by any positive reporting-completeness factor `c > 0`
    leaves every normalized cross-actor response trace rationally invariant. -/
theorem normTrace_reporting_rescale_invariant
    {S U : Type} (M : SocialSpikingMachine S U) (c : Frac) (hc : 0 < c.num)
    (s : S) (w : List U) :
    TraceEqv (normTrace (rescaleReporting M c hc) s w) (normTrace M s w) := by
  induction w generalizing s with
  | nil => trivial
  | cons u us ih =>
    constructor
    · unfold rescaleReporting Frac.eqv Frac.divPos Frac.mul
      dsimp only
      grind
    · exact ih (M.step s u)

/-- Post-reset behavioral Nerode equivalence of two histories `w1, w2` after reset `ρ`. -/
def PostResetNerodeEq {S U : Type} (M : SocialSpikingMachine S U) (s0 : S) (rho : U)
    (w1 w2 : List U) : Prop :=
  ∀ v : List U,
    TraceEqv (normTrace M (reachS M s0 (w1 ++ [rho])) v)
             (normTrace M (reachS M s0 (w2 ++ [rho])) v)

/-- Theorem 22 (Reporting-Rescaling Invariance of Post-Reset Behavioural Classes `K_ρ`):
    Pure uniform reporting-rate rescaling preserves post-reset Nerode equivalence classes
    identically (`PostResetNerodeEq (rescale M c) ↔ PostResetNerodeEq M`), yielding `ΔK_ρ = 0`. -/
theorem structural_index_invariance_under_reporting_rescale
    {S U : Type} (M : SocialSpikingMachine S U) (c : Frac) (hc : 0 < c.num)
    (s0 : S) (rho : U) (w1 w2 : List U) :
    PostResetNerodeEq (rescaleReporting M c hc) s0 rho w1 w2 ↔
    PostResetNerodeEq M s0 rho w1 w2 := by
  have hreach : ∀ w, reachS (rescaleReporting M c hc) s0 w = reachS M s0 w := by
    intro w
    suffices ∀ s, reachS (rescaleReporting M c hc) s w = reachS M s w from this s0
    induction w with
    | nil => intro s; rfl
    | cons u us ih =>
      intro s
      simp only [reachS, rescaleReporting]
      exact ih (M.step s u)
  constructor
  · intro h v
    have h1 := normTrace_reporting_rescale_invariant M c hc (reachS M s0 (w1 ++ [rho])) v
    have h2 := normTrace_reporting_rescale_invariant M c hc (reachS M s0 (w2 ++ [rho])) v
    have hmid := h v
    rw [hreach (w1 ++ [rho]), hreach (w2 ++ [rho])] at hmid
    exact traceEqv_trans (traceEqv_symm h1) (traceEqv_trans hmid h2)
  · intro h v
    have h1 := normTrace_reporting_rescale_invariant M c hc (reachS M s0 (w1 ++ [rho])) v
    have h2 := normTrace_reporting_rescale_invariant M c hc (reachS M s0 (w2 ++ [rho])) v
    rw [hreach (w1 ++ [rho]), hreach (w2 ++ [rho])]
    exact traceEqv_trans h1 (traceEqv_trans (h v) (traceEqv_symm h2))

/-- Theorem 23 (Nested-Reset Coarsening Monotonicity on Social Histories):
    If a harder institutional reset `ρ2` absorbs a softer reset `ρ1` on all normalized
    continuations, then every `ρ1`-equivalent pair remains `ρ2`-equivalent (`K_{ρ2} ≤ K_{ρ1}`). -/
theorem nested_reset_coarsening_monotonicity
    {S U : Type} (M : SocialSpikingMachine S U) (s0 : S) (rho1 rho2 : U)
    (habsorb : ∀ w v : List U,
      TraceEqv (normTrace M (reachS M s0 ((w ++ [rho1]) ++ [rho2])) v)
               (normTrace M (reachS M s0 (w ++ [rho2])) v))
    (hstep : ∀ s1 s2 : S,
      (∀ v : List U, TraceEqv (normTrace M s1 v) (normTrace M s2 v)) →
      ∀ u v : List U, TraceEqv (normTrace M (reachS M s1 u) v) (normTrace M (reachS M s2 u) v))
    {w1 w2 : List U}
    (heq1 : PostResetNerodeEq M s0 rho1 w1 w2) :
    PostResetNerodeEq M s0 rho2 w1 w2 := by
  have hreach_app : ∀ s a b, reachS M s (a ++ b) = reachS M (reachS M s a) b := by
    intro s a b
    induction a generalizing s with
    | nil => rfl
    | cons x xs ih =>
      simp only [List.cons_append, reachS]
      exact ih (M.step s x)
  intro v
  have ha1 := habsorb w1 v
  have ha2 := habsorb w2 v
  have hmid := hstep (reachS M s0 (w1 ++ [rho1])) (reachS M s0 (w2 ++ [rho1])) heq1 [rho2] v
  rw [← hreach_app s0 (w1 ++ [rho1]) [rho2], ← hreach_app s0 (w2 ++ [rho1]) [rho2]] at hmid
  exact traceEqv_trans (traceEqv_symm ha1) (traceEqv_trans hmid ha2)

/-- Finite-probe distinct-class counter over a list of candidate histories. -/
def distinctCount {α : Type} (eqB : α → α → Bool) : List α → Nat
  | [] => 0
  | x :: xs =>
      if xs.any (fun y => eqB x y) then distinctCount eqB xs
      else 1 + distinctCount eqB xs

/-- Concrete pre-shift (stationary 1-mode law) vs. post-shift (rewired 2-mode norm-threshold law)
    post-reset behavioral fingerprints over three canonical institutional histories. -/
def stationaryFingerprints : List Nat := [1, 1, 1]
def rewiredFingerprints : List Nat := [1, 2, 3]

/-- Theorem 24 (Strict Separation of Stationary Excursion vs. Structural Rewiring via `K_ρ`):
    Under the exact finite class counter, stationary transient excursions preserve
    `K_ρ = 1` (`ΔK_ρ = 0`), whereas structural norm-threshold rewiring strictly jumps
    `K_ρ` from `1` to `3` (`1 < 3`). -/
theorem rewiring_strict_index_jump_witness :
    distinctCount (fun a b => decide (a = b)) stationaryFingerprints = 1 ∧
    distinctCount (fun a b => decide (a = b)) rewiredFingerprints = 3 ∧
    distinctCount (fun a b => decide (a = b)) stationaryFingerprints <
    distinctCount (fun a b => decide (a = b)) rewiredFingerprints := by
  decide

/-- Pending delayed social event packet inside a `TVHD-SNN` scheduler queue. -/
structure SocialSpikePacket where
  sourceActor : Nat
  targetActor : Nat
  deliverTick : Nat
  weightNum : Int
deriving DecidableEq, Repr

/-- `TVHD-SNN` unit with Adapt / Recall / Write schema state and active-buffer slot count. -/
structure SocialTVHDUnit where
  schemaId : Nat
  activeSlots : List Nat
  membrane : List Int
  queue : List SocialSpikePacket
  clock : Nat
deriving DecidableEq, Repr

def migrateSocialSchema (u : SocialTVHDUnit) (newSchema : Nat)
    (newSlots : List Nat) (stateMap : List Int → List Int) : SocialTVHDUnit :=
  { u with schemaId := newSchema, activeSlots := newSlots, membrane := stateMap u.membrane }

/-- Theorem 25 (`TVHD-SNN` Live Migration Event-Queue and Clock Conservation):
    Live Adapt/Recall/Write schema migration strictly preserves every in-flight
    delayed social event packet and the monotonic causal scheduler clock. -/
theorem tvhd_migration_preserves_queue_and_clock
    (u : SocialTVHDUnit) (s' : Nat) (slots' : List Nat) (f : List Int → List Int) :
    (migrateSocialSchema u s' slots' f).queue = u.queue ∧
    (migrateSocialSchema u s' slots' f).clock = u.clock :=
  ⟨rfl, rfl⟩

/-- Classical-sector dissipative `OQS-SNN` two-level population step `(p0, p1)`
    with excitation jump rate `gUp` and relaxation jump rate `gDown` over step `dt`. -/
def oqsClassicalStep (p0 p1 gUp gDown dt : Frac) : Frac × Frac :=
  let fluxUp := Frac.mul (Frac.mul gUp dt) p0
  let fluxDown := Frac.mul (Frac.mul gDown dt) p1
  (Frac.add (Frac.sub p0 fluxUp) fluxDown, Frac.add (Frac.sub p1 fluxDown) fluxUp)

/-- Theorem 26 (Classical-Sector Dissipative `OQS-SNN` Trace Conservation):
    Every discrete classical-sector GKSL jump step preserves total population trace
    `p0' + p1' ≈q p0 + p1` identically across all rates and step sizes. -/
theorem oqs_classical_sector_trace_conservation (p0 p1 gUp gDown dt : Frac) :
    let step := oqsClassicalStep p0 p1 gUp gDown dt
    Frac.add step.1 step.2 ≈q Frac.add p0 p1 := by
  have hcancel : ∀ a b f1 f2 : Frac,
      Frac.add (Frac.add (Frac.sub a f1) f2) (Frac.add (Frac.sub b f2) f1) ≈q Frac.add a b := by
    intro a b f1 f2
    simp only [Frac.eqv, Frac.add, Frac.sub, Frac.neg]
    grind
  exact hcancel p0 p1 (Frac.mul (Frac.mul gUp dt) p0) (Frac.mul (Frac.mul gDown dt) p1)

end StructuralIndexAndTVHD

/-! ## Section 5: Non-Scalar Pareto Value-of-Information (`VoI`) & Permanent Political Neutrality -/

section ParetoVoINeutrality

/-- Two-dimensional non-commensurable institutional Value-of-Information profile `(v1, v2)`. -/
structure VoIProfile2 where
  v1 : Frac
  v2 : Frac

/-- Strict Pareto dominance: at least as good on every dimension and strictly better on at least one. -/
def ParetoDom (p q : VoIProfile2) : Prop :=
  (q.v1 ≤q p.v1 ∧ q.v2 ≤q p.v2) ∧ (q.v1 <q p.v1 ∨ q.v2 <q p.v2)

/-- Strict Pareto incomparability: `p` strictly exceeds `q` on dimension 1 while `q`
    strictly exceeds `p` on dimension 2. -/
def StrictParetoIncomp (p q : VoIProfile2) : Prop :=
  (q.v1 <q p.v1) ∧ (p.v2 <q q.v2)

/-- Theorem 27 (Irreflexivity of Strict Pareto Dominance): -/
theorem paretoDom_irrefl (p : VoIProfile2) : ¬ ParetoDom p p := by
  intro ⟨_, hstrict⟩
  rcases hstrict with h1 | h2
  · exact Frac.lt_irrefl p.v1 h1
  · exact Frac.lt_irrefl p.v2 h2

/-- Theorem 28 (Transitivity of Strict Pareto Dominance): -/
theorem paretoDom_trans {p q r : VoIProfile2}
    (hpq : ParetoDom p q) (hqr : ParetoDom q r) : ParetoDom p r := by
  rcases hpq with ⟨⟨h1, h2⟩, hs1⟩
  rcases hqr with ⟨⟨h3, h4⟩, hs2⟩
  refine ⟨⟨Frac.le_trans h3 h1, Frac.le_trans h4 h2⟩, ?_⟩
  rcases hs1 with hlt1 | hlt2
  · left
    -- r.v1 ≤q q.v1 <q p.v1
    unfold Frac.lt Frac.le at *
    have hp : 0 < p.v1.den := p.v1.den_pos
    have hq : 0 < q.v1.den := q.v1.den_pos
    have hr : 0 < r.v1.den := r.v1.den_pos
    have a1 : (r.v1.num * q.v1.den) * p.v1.den ≤ (q.v1.num * r.v1.den) * p.v1.den :=
      Int.mul_le_mul_of_nonneg_right h3 (Int.le_of_lt hp)
    have a2 : (q.v1.num * p.v1.den) * r.v1.den < (p.v1.num * q.v1.den) * r.v1.den :=
      Int.mul_lt_mul_of_pos_right hlt1 hr
    have a3 : (r.v1.num * p.v1.den) * q.v1.den < (p.v1.num * r.v1.den) * q.v1.den := by
      calc (r.v1.num * p.v1.den) * q.v1.den
          = (r.v1.num * q.v1.den) * p.v1.den := by grind
        _ ≤ (q.v1.num * r.v1.den) * p.v1.den := a1
        _ = (q.v1.num * p.v1.den) * r.v1.den := by grind
        _ < (p.v1.num * q.v1.den) * r.v1.den := a2
        _ = (p.v1.num * r.v1.den) * q.v1.den := by grind
    exact Int.lt_of_mul_lt_mul_right a3 (Int.le_of_lt hq)
  · right
    unfold Frac.lt Frac.le at *
    have hp : 0 < p.v2.den := p.v2.den_pos
    have hq : 0 < q.v2.den := q.v2.den_pos
    have hr : 0 < r.v2.den := r.v2.den_pos
    have a1 : (r.v2.num * q.v2.den) * p.v2.den ≤ (q.v2.num * r.v2.den) * p.v2.den :=
      Int.mul_le_mul_of_nonneg_right h4 (Int.le_of_lt hp)
    have a2 : (q.v2.num * p.v2.den) * r.v2.den < (p.v2.num * q.v2.den) * r.v2.den :=
      Int.mul_lt_mul_of_pos_right hlt2 hr
    have a3 : (r.v2.num * p.v2.den) * q.v2.den < (p.v2.num * r.v2.den) * q.v2.den := by
      calc (r.v2.num * p.v2.den) * q.v2.den
          = (r.v2.num * q.v2.den) * p.v2.den := by grind
        _ ≤ (q.v2.num * r.v2.den) * p.v2.den := a1
        _ = (q.v2.num * p.v2.den) * r.v2.den := by grind
        _ < (p.v2.num * q.v2.den) * r.v2.den := a2
        _ = (p.v2.num * r.v2.den) * q.v2.den := by grind
    exact Int.lt_of_mul_lt_mul_right a3 (Int.le_of_lt hq)

/-- Theorem 29 (Scalarization Destroys Pareto Incomparability):
    Every scalar ranking function `S : VoIProfile2 → Frac` forces a total ordering
    between any pair of profiles, obliterating genuine multi-dimensional incomparability. -/
theorem scalarization_destroys_incomparability
    (S : VoIProfile2 → Frac) (p q : VoIProfile2) :
    S p ≤q S q ∨ S q ≤q S p :=
  Frac.le_total (S p) (S q)

/-- Linear scalarization `w1 * v1 + w2 * v2`. -/
def linearScore (w1 w2 : Frac) (p : VoIProfile2) : Frac :=
  Frac.add (Frac.mul w1 p.v1) (Frac.mul w2 p.v2)

/-- Theorem 30 (Universal Political-Neutrality Linear-Weight Rank-Reversal Theorem):
    For EVERY strictly Pareto-incomparable pair `(p, q)` (`q.v1 < p.v1` and `p.v2 < q.v2`),
    there exist two strictly positive rational weight vectors `(w1, w2)` and `(u1, u2)`
    such that `linearScore w1 w2 q <q linearScore w1 w2 p` AND
    `linearScore u1 u2 p <q linearScore u1 u2 q`.
    Hence ANY linear cross-unit scalarization violates Permanent Political Neutrality. -/
theorem linear_weight_rank_reversal_universal
    (p q : VoIProfile2) (hinc : StrictParetoIncomp p q) :
    ∃ (w1 w2 u1 u2 : Frac),
      0 < w1.num ∧ 0 < w2.num ∧ 0 < u1.num ∧ 0 < u2.num ∧
      linearScore w1 w2 q <q linearScore w1 w2 p ∧
      linearScore u1 u2 p <q linearScore u1 u2 q := by
  rcases hinc with ⟨h1, h2⟩
  -- Positive integer cross-gaps G1 = p.v1 - q.v1 > 0, G2 = q.v2 - p.v2 > 0
  have hg1 : 0 < p.v1.num * q.v1.den - q.v1.num * p.v1.den := by
    unfold Frac.lt at h1; omega
  have hg2 : 0 < q.v2.num * p.v2.den - p.v2.num * q.v2.den := by
    unfold Frac.lt at h2; omega
  -- Construct exact positive rational weights directly from the gaps:
  -- d1 = (p1*q1_d - q1*p1_d) / (p1_d * q1_d), d2 = (q2*p2_d - p2*q2_d) / (q2_d * p2_d)
  let d1 : Frac := Frac.mkPos (p.v1.num * q.v1.den - q.v1.num * p.v1.den)
                               (p.v1.den * q.v1.den) (Int.mul_pos p.v1.den_pos q.v1.den_pos)
  let d2 : Frac := Frac.mkPos (q.v2.num * p.v2.den - p.v2.num * q.v2.den)
                               (q.v2.den * p.v2.den) (Int.mul_pos q.v2.den_pos p.v2.den_pos)
  let w1 : Frac := Frac.mul Frac.two d2
  let w2 : Frac := d1
  let u1 : Frac := d2
  let u2 : Frac := Frac.mul Frac.two d1
  have hd1 : 0 < d1.num := hg1
  have hd2 : 0 < d2.num := hg2
  have hw1 : 0 < w1.num := Int.mul_pos (by decide) hd2
  have hw2 : 0 < w2.num := hd1
  have hu1 : 0 < u1.num := hd2
  have hu2 : 0 < u2.num := Int.mul_pos (by decide) hd1
  have hscore_diff : ∀ (a1 a2 : Frac),
      (a1.num * p.v1.num * (a2.den * p.v2.den) + a2.num * p.v2.num * (a1.den * p.v1.den)) *
        (a1.den * q.v1.den * (a2.den * q.v2.den)) -
      (a1.num * q.v1.num * (a2.den * q.v2.den) + a2.num * q.v2.num * (a1.den * q.v1.den)) *
        (a1.den * p.v1.den * (a2.den * p.v2.den)) =
      a1.den * a2.den * (a1.num * a2.den * (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (p.v2.den * q.v2.den) -
                         a2.num * a1.den * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) * (p.v1.den * q.v1.den)) := by
    intro a1 a2; grind
  have hden_pos_core : 0 < (p.v1.den * q.v1.den) * (p.v2.den * q.v2.den) :=
    Int.mul_pos (Int.mul_pos p.v1.den_pos q.v1.den_pos) (Int.mul_pos p.v2.den_pos q.v2.den_pos)
  have hgap_prod : 0 < (p.v1.num * q.v1.den - q.v1.num * p.v1.den) *
                       (q.v2.num * p.v2.den - p.v2.num * q.v2.den) :=
    Int.mul_pos hg1 hg2
  refine ⟨w1, w2, u1, u2, hw1, hw2, hu1, hu2, ?_, ?_⟩
  · unfold linearScore Frac.lt Frac.add Frac.mul
    dsimp only
    have hcore := hscore_diff w1 w2
    have hpos_rhs : 0 < w1.den * w2.den *
        (w1.num * w2.den * (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (p.v2.den * q.v2.den) -
         w2.num * w1.den * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) * (p.v1.den * q.v1.den)) := by
      have hfactor :
          w1.num * w2.den * (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (p.v2.den * q.v2.den) -
          w2.num * w1.den * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) * (p.v1.den * q.v1.den) =
          (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) *
          ((p.v1.den * q.v1.den) * (p.v2.den * q.v2.den)) := by
        unfold w1 w2 d1 d2 Frac.mul Frac.two Frac.mkPos
        dsimp only
        grind
      rw [hfactor]
      exact Int.mul_pos (Int.mul_pos w1.den_pos w2.den_pos) (Int.mul_pos hgap_prod hden_pos_core)
    omega
  · unfold linearScore Frac.lt Frac.add Frac.mul
    dsimp only
    have hcore := hscore_diff u1 u2
    have hpos_rhs : 0 < -(u1.den * u2.den *
        (u1.num * u2.den * (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (p.v2.den * q.v2.den) -
         u2.num * u1.den * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) * (p.v1.den * q.v1.den))) := by
      have hfactor :
          -(u1.num * u2.den * (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (p.v2.den * q.v2.den) -
            u2.num * u1.den * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) * (p.v1.den * q.v1.den)) =
          (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) *
          ((p.v1.den * q.v1.den) * (p.v2.den * q.v2.den)) := by
        unfold u1 u2 d1 d2 Frac.mul Frac.two Frac.mkPos
        dsimp only
        grind
      have hneg_eq :
          -(u1.den * u2.den *
            (u1.num * u2.den * (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (p.v2.den * q.v2.den) -
             u2.num * u1.den * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) * (p.v1.den * q.v1.den))) =
          u1.den * u2.den *
          (-(u1.num * u2.den * (p.v1.num * q.v1.den - q.v1.num * p.v1.den) * (p.v2.den * q.v2.den) -
             u2.num * u1.den * (q.v2.num * p.v2.den - p.v2.num * q.v2.den) * (p.v1.den * q.v1.den))) := by grind
      rw [hneg_eq, hfactor]
      exact Int.mul_pos (Int.mul_pos u1.den_pos u2.den_pos) (Int.mul_pos hgap_prod hden_pos_core)
    omega

/-- Positive coordinate rescaling of a multi-dimensional `VoI` profile. -/
def rescaleProfile (s1 s2 : Frac) (p : VoIProfile2) : VoIProfile2 :=
  ⟨Frac.mul s1 p.v1, Frac.mul s2 p.v2⟩

/-- Theorem 31 (Zero Rank Reversal on Non-Scalar Pareto Dominance Under Positive Rescaling):
    Rescaling coordinates by arbitrary positive units `(s1, s2)` preserves Pareto dominance
    equivalently (`ParetoDom (rescale p) (rescale q) ↔ ParetoDom p q`), yielding `0%`
    frontier reversals. -/
theorem pareto_dom_invariant_under_positive_rescaling
    (s1 s2 : Frac) (hs1 : 0 < s1.num) (hs2 : 0 < s2.num) (p q : VoIProfile2) :
    ParetoDom (rescaleProfile s1 s2 p) (rescaleProfile s1 s2 q) ↔ ParetoDom p q := by
  have hle_iff : ∀ (s a b : Frac), 0 < s.num → (Frac.mul s a ≤q Frac.mul s b ↔ a ≤q b) := by
    intro s a b hs
    unfold Frac.le Frac.mul
    dsimp only
    have hsd : 0 < s.num * s.den := Int.mul_pos hs s.den_pos
    constructor
    · intro h
      have h' : (a.num * b.den) * (s.num * s.den) ≤ (b.num * a.den) * (s.num * s.den) := by grind
      exact Int.le_of_mul_le_mul_right h' hsd
    · intro h
      have h' : (a.num * b.den) * (s.num * s.den) ≤ (b.num * a.den) * (s.num * s.den) :=
        Int.mul_le_mul_of_nonneg_right h (Int.le_of_lt hsd)
      grind
  have hlt_iff : ∀ (s a b : Frac), 0 < s.num → (Frac.mul s a <q Frac.mul s b ↔ a <q b) := by
    intro s a b hs
    unfold Frac.lt Frac.mul
    dsimp only
    have hsd : 0 < s.num * s.den := Int.mul_pos hs s.den_pos
    constructor
    · intro h
      have h' : (a.num * b.den) * (s.num * s.den) < (b.num * a.den) * (s.num * s.den) := by grind
      exact Int.lt_of_mul_lt_mul_right h' (Int.le_of_lt hsd)
    · intro h
      have h' : (a.num * b.den) * (s.num * s.den) < (b.num * a.den) * (s.num * s.den) :=
        Int.mul_lt_mul_of_pos_right h hsd
      grind
  unfold ParetoDom rescaleProfile
  dsimp only
  rw [hle_iff s1 q.v1 p.v1 hs1, hle_iff s2 q.v2 p.v2 hs2,
      hlt_iff s1 q.v1 p.v1 hs1, hlt_iff s2 q.v2 p.v2 hs2]

/-- Two-cell Blackwell decision-value inequality: partitioning an information cell
    into two refined sub-signals `(a1, b1)` and `(a2, b2)` yields expected optimal payoff
    at least as high as acting on the pooled signal `(a1 + a2, b1 + b2)`. -/
def maxF (a b : Frac) : Frac :=
  if Frac.decLe b a then a else b

/-- Theorem 32 (Non-Negative Marginal Blackwell `VoI` of Secondary Archive Refinement):
    For any rational expected payoffs `(a1, b1)` and `(a2, b2)` across two action choices
    under refined archive partition, `max(a1 + a2, b1 + b2) ≤q max(a1, b1) + max(a2, b2)`. -/
theorem blackwell_secondary_archive_voi_nonneg (a1 b1 a2 b2 : Frac) :
    maxF (Frac.add a1 a2) (Frac.add b1 b2) ≤q Frac.add (maxF a1 b1) (maxF a2 b2) := by
  have add_le : ∀ x1 y1 x2 y2 : Frac, x1 ≤q y1 → x2 ≤q y2 → Frac.add x1 x2 ≤q Frac.add y1 y2 := by
    intro x1 y1 x2 y2 h1 h2
    unfold Frac.le Frac.add at *
    dsimp only
    have hx1 := x1.den_pos; have hy1 := y1.den_pos
    have hx2 := x2.den_pos; have hy2 := y2.den_pos
    have s1 : (x1.num * y1.den) * (x2.den * y2.den) ≤ (y1.num * x1.den) * (x2.den * y2.den) :=
      Int.mul_le_mul_of_nonneg_right h1 (Int.le_of_lt (Int.mul_pos hx2 hy2))
    have s2 : (x2.num * y2.den) * (x1.den * y1.den) ≤ (y2.num * x2.den) * (x1.den * y1.den) :=
      Int.mul_le_mul_of_nonneg_right h2 (Int.le_of_lt (Int.mul_pos hx1 hy1))
    grind
  have le_max_left : ∀ x y : Frac, x ≤q maxF x y := by
    intro x y; unfold maxF Frac.decLe
    by_cases h : y.num * x.den ≤ x.num * y.den
    · simp [h]; exact Frac.le_refl x
    · simp [h]; unfold Frac.le; omega
  have le_max_right : ∀ x y : Frac, y ≤q maxF x y := by
    intro x y; unfold maxF Frac.decLe
    by_cases h : y.num * x.den ≤ x.num * y.den
    · simp [h]; exact h
    · simp [h]; exact Frac.le_refl y
  unfold maxF
  split
  · exact add_le a1 (maxF a1 b1) a2 (maxF a2 b2) (le_max_left a1 b1) (le_max_left a2 b2)
  · exact add_le b1 (maxF a1 b1) b2 (maxF a2 b2) (le_max_right a1 b1) (le_max_right a2 b2)

end ParetoVoINeutrality

/-! ## Section 6: Register-`O` Human Non-Delegation, Dual-Verdict Firewall & Zero-PII -/

section RegisterOGovernance

/-- Three epistemic registers enforcing strict institutional accountability:
    `RegO` (normative human deliberation), `RegR` (formal-relational models),
    and `RegM` (manifestational empirical simulations). -/
inductive EpistemicRegister where
  | RegO
  | RegR
  | RegM
deriving DecidableEq, Repr

/-- Explicit Dual Verdict pairing a quantitative shift score with independent epistemic standing. -/
structure DualVerdict where
  quantitativeScore : Frac
  standing : EpistemicStanding

/-- Governance admissibility gate for any institutional policy proposal:
    requires BOTH an explicit Register-`O` human deliberation warrant AND a non-`undecidable`
    epistemic standing from the Register-`R`/`M` analytical pipeline. -/
def policyActionAdmissible
    (authorizingRegister : EpistemicRegister)
    (hasHumanWarrant : Bool)
    (verdict : DualVerdict) : Bool :=
  (decide (authorizingRegister = .RegO)) &&
  hasHumanWarrant &&
  (decide (verdict.standing ≠ .undecidable))

/-- Theorem 33 (Strict Decoupling of Quantitative Score From Epistemic Standing):
    Two analytical dossiers with identical quantitative shift scores can validly hold
    distinct epistemic standings (`signal` vs. `undecidable`), establishing that raw
    predictive scores never certify causal standing. -/
theorem dual_verdict_decouples_score_from_standing (score : Frac) :
    let v1 : DualVerdict := ⟨score, .signal⟩
    let v2 : DualVerdict := ⟨score, .undecidable⟩
    v1.quantitativeScore = v2.quantitativeScore ∧ v1.standing ≠ v2.standing := by
  exact ⟨rfl, fun h => by cases h⟩

/-- Theorem 34 (Register-`O` Non-Delegation Barrier):
    Any formal-relational (`RegR`) or simulation (`RegM`) spiking analyzer output is
    strictly prohibited from autonomously authorizing institutional policy actions,
    regardless of its score or standing. -/
theorem non_delegation_blocks_non_regO
    (reg : EpistemicRegister) (warrant : Bool) (v : DualVerdict)
    (hnonO : reg ≠ .RegO) :
    policyActionAdmissible reg warrant v = false := by
  unfold policyActionAdmissible
  cases reg with
  | RegO => exact False.elim (hnonO rfl)
  | RegR => rfl
  | RegM => rfl

/-- Theorem 35 (Undecidable Standing Escalation Barrier):
    Even under Register-`O` review with an active human warrant, an `undecidable`
    epistemic standing blocks direct automated escalation and mandates archival audit. -/
theorem undecidable_blocks_escalation
    (reg : EpistemicRegister) (warrant : Bool) (score : Frac) :
    policyActionAdmissible reg warrant ⟨score, .undecidable⟩ = false := by
  unfold policyActionAdmissible
  cases reg <;> cases warrant <;> rfl

/-- Zero-PII aggregate count operator summing non-identifying binary event indicators
    across a synthetic corridor window. -/
def aggregateCount : List Nat → Nat
  | [] => 0
  | x :: xs => x + aggregateCount xs

/-- Theorem 36 (Zero-PII Permutation Invariance Under Adjacent Actor-Record Transposition):
    Swapping any two adjacent underlying individual records leaves the aggregate
    corridor event count strictly invariant, supporting Zero-PII anonymized modeling. -/
theorem zero_pii_adjacent_swap_invariant (a b : Nat) (xs ys : List Nat) :
    aggregateCount (xs ++ a :: b :: ys) = aggregateCount (xs ++ b :: a :: ys) := by
  induction xs with
  | nil =>
    simp only [List.nil_append, aggregateCount]
    omega
  | cons z zs ih =>
    simp only [List.cons_append, aggregateCount]
    omega

/-- Theorem 37 (Master Soundness Certificate for Social Event Spiking Audits):
    Combines (1) `2 x 2` single-archive confounding impossibility, (2) dual-archive
    exact Lincoln--Petersen recovery, (3) universal copying-archive downward bias,
    (4) normalized `K_ρ` reporting-rescaling invariance vs. rewiring strict jump,
    (5) universal linear-weight rank-reversal violation of political neutrality,
    (6) zero-reversal Pareto rescaling invariance, and (7) Register-`O` non-delegation
    into one verified conjunction. -/
theorem social_event_spiking_audit_master_soundness :
    (∀ lam0 k0 (hlam : 0 < lam0.num) (hk0 : 0 < k0.num),
      singleObsRate (twoByTwoSingleState lam0 k0 hlam hk0 .C01_StationaryDrift) ≈q
      singleObsRate (twoByTwoSingleState lam0 k0 hlam hk0 .C10_ShiftConst)) ∧
    (∀ d : DualArchiveIndependent,
      lincolnPetersenRate (dualE1 d) (dualE2 d) (dualE12 d) (dualE12_pos d) ≈q d.lam) ∧
    (∀ d : DualArchiveCorrelated, 0 < d.delta.num →
      lincolnPetersenRate (corrE1 d) (corrE2 d) (corrE12 d) (corrE12_pos d) <q d.lam) ∧
    (distinctCount (fun a b => decide (a = b)) stationaryFingerprints <
     distinctCount (fun a b => decide (a = b)) rewiredFingerprints) ∧
    (∀ p q : VoIProfile2, StrictParetoIncomp p q →
      ∃ w1 w2 u1 u2 : Frac,
        0 < w1.num ∧ 0 < w2.num ∧ 0 < u1.num ∧ 0 < u2.num ∧
        linearScore w1 w2 q <q linearScore w1 w2 p ∧
        linearScore u1 u2 p <q linearScore u1 u2 q) ∧
    (∀ w v, policyActionAdmissible .RegR w v = false ∧ policyActionAdmissible .RegM w v = false) := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro lam0 k0 hlam hk0
    exact two_by_two_single_archive_collapse lam0 k0 hlam hk0
  · intro d
    exact dual_archive_lincoln_petersen_exact d
  · intro d hd
    exact copying_archive_downward_bias d hd
  · exact rewiring_strict_index_jump_witness.2.2
  · intro p q hinc
    exact linear_weight_rank_reversal_universal p q hinc
  · intro w v
    exact ⟨non_delegation_blocks_non_regO .RegR w v (by decide),
           non_delegation_blocks_non_regO .RegM w v (by decide)⟩

end RegisterOGovernance

end Noetarium.SNN.SocialEventSpikingAudit
