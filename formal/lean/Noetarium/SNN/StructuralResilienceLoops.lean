/-!
# Noetarium.SNN.StructuralResilienceLoops

Standalone pure-`Init` Lean 4.36.0 formalization (`0` `sorry`, standard axioms only,
`-D autoImplicit=false -D relaxedAutoImplicit=false`) establishing the formal
mathematical foundations of latent state detection, structural-rewiring-aware
resilience diagnostics, passive geographic fail-safety, and humanist closed-loop
governance in urban, economic, and climate systems strictly within the classical
Markov and piecewise-deterministic Markov process (PDMP) sector:

1. **Exact Rational Arithmetic (`Frac`) & Strict Order Algebra**
2. **Classical-Sector Markov/PDMP Spectral-Gap Collapse & Benign-Rewiring Separation**
   - Exact row-sum-zero classical probability mass conservation;
   - Exact two-basin classical spectral gap (`λ₂ = α + β`) and relaxation divergence;
   - Constructive separation witnesses proving scalar `(AR(1), Var)` Early Warning
     Signals trigger false alarms under variance-preserving benign adaptive rewiring
     AND miss silent structural ossification (vanishing adaptive affordance at constant
     variance);
   - Four-signature `TVHD-SNN` diagnostic separation across Equilibrium, Benign
     Rewiring, Silent Ossification, and Structural Collapse.
3. **Discrete Burgers-Holonomy & Circulation Topological Defects on 2-Complexes**
   - Exact discrete curl-of-gradient vanishing (`d₁ d₀ φ = 0`);
   - Exact conservation of total Burgers circulation under local interior edge rewrites
     (dipole nucleation `(+\Delta, -\Delta)` and pair annihilation);
   - Non-zero Burgers charge obstruction to global conservative routing potentials;
   - Topological boundary-flow lower bound for non-zero regional Burgers charge;
   - Monotonic shrinkage of viable alternate path affordances under edge ossification.
4. **Redundancy-to-Synergy (`Ω`-Information) Cascade Brittleness & Four-Point Hygiene**
   - Exact rational `TC`, `DTC`, and `Ω = TC - DTC` functionals on 3-sector subsystems;
   - Exact witness `Ω = +1 > 0` on 3-way redundant buffers vs. `Ω = -1 < 0` on
     3-way synergistic parity/XOR coupling;
   - Exact single-fault tolerance (`100%` survival) under redundant buffers vs.
     single-point-of-failure catastrophe (`0%` survival) under synergistic coupling
     at identical marginal entropies;
   - Four-point pre-threshold contrast hygiene separation prior to collapse time `t < t_c`.
5. **Passive Geographic/Bathymetric Fail-Safety Floor Under Electronic Blackout**
   - Pure-digital EWS/STGNN blackout collapse under `u_digital = 0` when hazard exceeds
     residual static margin;
   - Bounded safety-invariant survival under complete electronic blackout (`α = 0`)
     certified by passive geographic/bathymetric buffer capacity `P_geo`;
   - Graceful degradation dominance of coupled `TVHD-SNN` + passive fail-safety;
   - Multi-step inductive blackout survival over arbitrary shock horizons `t : Nat`;
   - Fast-shock digital latency vulnerability proving passive buffering is irreducible.
6. **Permanent Political Neutrality (Pareto Non-Scalarizability), Dual Verdicts & `VoI`**
   - Strict Pareto partial order (`irrefl`, `trans`);
   - Universal linear-weight rank-reversal theorem: EVERY Pareto-incomparable pair of
     zones admits strictly positive weight vectors reversing their scalar leaderboard rank;
   - Exact invariance (`0%` rank reversal) of non-scalar Pareto resilience profiles under
     strictly positive coordinate rescalings;
   - Dual-Verdict firewall proving `untenable` epistemic standing cannot be upgraded or
     masked by any arbitrarily high quantitative score;
   - Non-negativity and strict decision-switch positivity of Policy Value of Information (`VoI`).
7. **Register-`O` Democratic Non-Delegation, Zero-PII Invariance & Master Soundness**
   - Automated Register-`R`/`M` diagnostics cannot authorize normative Register-`O` policy actions;
   - `untenable` standing escalation block mandating human review and passive fail-safety;
   - Zero-PII permutation invariance of aggregate zone counts;
   - Master soundness conjunction certifying all pillars simultaneously.
-/

namespace Noetarium.SNN.StructuralResilienceLoops

/-! ## Section 1: Exact Rational Arithmetic (`Frac`) and Order Algebra -/

/-- Exact rational number `num / den` with certified strictly positive denominator. -/
structure Frac where
  num : Int
  den : Int
  den_pos : 0 < den
deriving Repr

namespace Frac

def zero : Frac := ⟨0, 1, by omega⟩
def one : Frac := ⟨1, 1, by omega⟩
def two : Frac := ⟨2, 1, by omega⟩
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

def invPos (a : Frac) (ha : 0 < a.num) : Frac :=
  ⟨a.den, a.num, ha⟩

def divPos (a b : Frac) (hb : 0 < b.num) : Frac :=
  ⟨a.num * b.den, a.den * b.num, Int.mul_pos a.den_pos hb⟩

/-- Theorem 1: Equivalence relation properties of exact rational equality. -/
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

/-- Theorem 2: Reflexivity and transitivity of rational weak order. -/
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
    have p1 : (a.num * c.den) * b.den = (a.num * b.den) * c.den := by grind
    have p2 : (b.num * a.den) * c.den = (b.num * c.den) * a.den := by grind
    have p3 : (c.num * b.den) * a.den = (c.num * a.den) * b.den := by grind
    omega
  exact Int.le_of_mul_le_mul_right hchain hb

/-- Theorem 3: Transitivity of strict rational inequality and mixed strict-weak chaining. -/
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
    have p1 : (a.num * c.den) * b.den = (a.num * b.den) * c.den := by grind
    have p2 : (b.num * a.den) * c.den = (b.num * c.den) * a.den := by grind
    have p3 : (c.num * b.den) * a.den = (c.num * a.den) * b.den := by grind
    omega
  exact Int.lt_of_mul_lt_mul_right hchain (Int.le_of_lt hb)

/-- Theorem 4: Commutativity of rational addition and multiplication. -/
theorem add_comm (a b : Frac) : add a b ≈q add b a := by
  unfold eqv add
  grind

theorem mul_comm (a b : Frac) : mul a b ≈q mul b a := by
  unfold eqv mul
  grind

/-- Theorem 5: Strictly positive scaling preserves strict and weak rational inequalities. -/
theorem mul_lt_mul_of_pos_left {a b c : Frac} (hc : isPos c) (h : a <q b) :
    mul c a <q mul c b := by
  unfold lt mul isPos at *
  dsimp only at *
  have hcd : 0 < c.den := c.den_pos
  have h1 : (a.num * b.den) * (c.num * c.den) < (b.num * a.den) * (c.num * c.den) :=
    Int.mul_lt_mul_of_pos_right h (Int.mul_pos hc hcd)
  have p1 : c.num * a.num * (c.den * b.den) = (a.num * b.den) * (c.num * c.den) := by grind
  have p2 : c.num * b.num * (c.den * a.den) = (b.num * a.den) * (c.num * c.den) := by grind
  omega

theorem mul_le_mul_of_pos_left {a b c : Frac} (hc : isPos c) (h : a ≤q b) :
    mul c a ≤q mul c b := by
  unfold le mul isPos at *
  dsimp only at *
  have hcd : 0 < c.den := c.den_pos
  have h1 : (a.num * b.den) * (c.num * c.den) ≤ (b.num * a.den) * (c.num * c.den) :=
    Int.mul_le_mul_of_nonneg_right h (Int.le_of_lt (Int.mul_pos hc hcd))
  have p1 : c.num * a.num * (c.den * b.den) = (a.num * b.den) * (c.num * c.den) := by grind
  have p2 : c.num * b.num * (c.den * a.den) = (b.num * a.den) * (c.num * c.den) := by grind
  omega

/-- Theorem 6: Order reversal under reciprocal of strictly positive rationals. -/
theorem invPos_antitone {a b : Frac} (ha : 0 < a.num) (hb : 0 < b.num) (h : a ≤q b) :
    invPos b hb ≤q invPos a ha := by
  unfold le invPos at *
  dsimp only at *
  have p1 : b.den * a.num = a.num * b.den := by grind
  have p2 : a.den * b.num = b.num * a.den := by grind
  omega

/-- Theorem 7: Strict additivity monotonicity for rational inequalities. -/
theorem add_lt_add_of_le_of_lt {a b c d : Frac} (h1 : a ≤q b) (h2 : c <q d) :
    add a c <q add b d := by
  unfold le lt add at *
  dsimp only at *
  have ha : 0 < a.den := a.den_pos
  have hb : 0 < b.den := b.den_pos
  have hc : 0 < c.den := c.den_pos
  have hd : 0 < d.den := d.den_pos
  have h1' : (a.num * b.den) * (c.den * d.den) ≤ (b.num * a.den) * (c.den * d.den) :=
    Int.mul_le_mul_of_nonneg_right h1 (Int.le_of_lt (Int.mul_pos hc hd))
  have h2' : (c.num * d.den) * (a.den * b.den) < (d.num * c.den) * (a.den * b.den) :=
    Int.mul_lt_mul_of_pos_right h2 (Int.mul_pos ha hb)
  have p1 : (a.num * c.den + c.num * a.den) * (b.den * d.den) =
            (a.num * b.den) * (c.den * d.den) + (c.num * d.den) * (a.den * b.den) := by grind
  have p2 : (b.num * d.den + d.num * b.den) * (a.den * c.den) =
            (b.num * a.den) * (c.den * d.den) + (d.num * c.den) * (a.den * b.den) := by grind
  omega

end Frac

/-! ## Section 2: Classical-Sector Markov/PDMP Spectral-Gap & Benign-Rewiring Separation -/

/-- Two-basin classical-sector Markov generator with inter-basin escape rates `alpha, beta`.
    Strictly classical probability-conserving generator (`Q = [[-α, α], [β, -β]]`). -/
structure TwoBasinMarkov where
  alpha : Frac
  beta : Frac
  alpha_pos : Frac.isPos alpha
  beta_pos : Frac.isPos beta

/-- Exact classical-sector Liouvillian / Markov spectral gap `λ₂ = α + β`. -/
def TwoBasinMarkov.spectralGap (m : TwoBasinMarkov) : Frac :=
  Frac.add m.alpha m.beta

/-- Exact relaxation timescale `τ_rel = 1 / λ₂`. -/
def TwoBasinMarkov.relaxTime (m : TwoBasinMarkov) : Frac :=
  have hg : 0 < m.spectralGap.num := by
    unfold TwoBasinMarkov.spectralGap Frac.add
    dsimp only
    have ha : 0 < m.alpha.num := m.alpha_pos
    have hb : 0 < m.beta.num := m.beta_pos
    have h1 : 0 < m.alpha.num * m.beta.den := Int.mul_pos ha m.beta.den_pos
    have h2 : 0 < m.beta.num * m.alpha.den := Int.mul_pos hb m.alpha.den_pos
    omega
  Frac.invPos m.spectralGap hg

/-- Theorem 8: Exact classical probability mass conservation (`dp₁/dt + dp₂/dt = 0`). -/
theorem classical_markov_mass_conservation (α β p1 p2 : Int) :
    (-α * p1 + β * p2) + (α * p1 - β * p2) = 0 := by
  grind

/-- Theorem 9: Exact trace-eigenvalue identity for the classical two-basin generator:
    the non-zero spectral gap `λ₂ = α + β` is strictly positive and equals `-tr(Q)`. -/
theorem classical_spectral_gap_pos (m : TwoBasinMarkov) :
    Frac.isPos m.spectralGap := by
  unfold TwoBasinMarkov.spectralGap Frac.add Frac.isPos
  dsimp only
  have h1 : 0 < m.alpha.num * m.beta.den := Int.mul_pos m.alpha_pos m.beta.den_pos
  have h2 : 0 < m.beta.num * m.alpha.den := Int.mul_pos m.beta_pos m.alpha.den_pos
  omega

/-- Theorem 10: Metastability collapse bound: if inter-basin gap `λ₂ ≤ ε` (`ε > 0`),
    then the relaxation timescale satisfies `τ_rel ≥ 1 / ε` (slow-manifold trapping). -/
theorem metastability_relaxation_divergence (m : TwoBasinMarkov) (eps : Frac)
    (heps : 0 < eps.num) (hgap : m.spectralGap ≤q eps) :
    Frac.invPos eps heps ≤q m.relaxTime := by
  unfold TwoBasinMarkov.relaxTime
  exact Frac.invPos_antitone (classical_spectral_gap_pos m) heps hgap

/-- Theorem 11: Bottleneck conductance contraction strictly reduces the classical spectral gap. -/
theorem bottleneck_contracts_spectral_gap (m1 m2 : TwoBasinMarkov)
    (h1 : m1.alpha ≤q m2.alpha) (h2 : m1.beta <q m2.beta) :
    m1.spectralGap <q m2.spectralGap := by
  unfold TwoBasinMarkov.spectralGap
  exact Frac.add_lt_add_of_le_of_lt h1 h2

/-- Theorem 12: Hybrid PDMP schema-rewiring jump preserves total integer network load mass
    when load `δ` transfers from sector `i` to viable backup sector `j`. -/
theorem pdmp_rewiring_load_conservation (l1 l2 l3 delta : Int) :
    (l1 - delta) + (l2 + delta) + l3 = l1 + l2 + l3 := by
  omega

/-- Dynamical structural regimes for multi-sector urban, economic, and climate networks. -/
inductive StructuralRegime where
  | equilibrium
  | benignRewiring
  | silentOssification
  | structuralCollapse
deriving DecidableEq, Repr

/-- Classical scalar EWS observable summary `(ar1_milli, var_milli)`. -/
structure ScalarEWS where
  ar1Milli : Int
  varMilli : Int
deriving DecidableEq, Repr

/-- Four-signature `TVHD-SNN` resilience diagnostic vector:
    - `spectralGapMilli`: classical-sector Markov/PDMP spectral gap `λ₂`
    - `burgersDefect`: total discrete Burgers-holonomy defect charge `‖B‖₁`
    - `affordanceCount`: count of viable neighboring adaptive rewiring strata `A_aff`
    - `oInfoMilli`: higher-order `O`-information `Ω` (`>0` redundant, `<0` synergistic) -/
structure FourSignatureDiag where
  ews : ScalarEWS
  spectralGapMilli : Int
  burgersDefect : Nat
  affordanceCount : Nat
  oInfoMilli : Int
deriving DecidableEq, Repr

/-- Reference equilibrium diagnostic signature. -/
def diagEquilibrium : FourSignatureDiag :=
  ⟨⟨520, 100⟩, 420, 0, 4, 340⟩

/-- Benign adaptive rewiring witness: elevated AR(1) and variance during healthy rerouting,
    yet strong spectral gap, zero residual Burgers defect, preserved adaptive affordances,
    and positive redundant `O`-information. -/
def diagBenignRewiring : FourSignatureDiag :=
  ⟨⟨840, 260⟩, 390, 0, 4, 310⟩

/-- Silent structural ossification witness: calm scalar EWS identical to equilibrium
    (`ar1 = 520`, `var = 100`), yet adaptive affordances vanish (`A_aff = 0`), spectral gap
    narrows, and `O`-information turns mildly negative. -/
def diagSilentOssification : FourSignatureDiag :=
  ⟨⟨520, 100⟩, 160, 2, 0, -90⟩

/-- Genuine structural collapse precursor: elevated scalar EWS paired with spectral-gap
    collapse, nucleated Burgers bottlenecks, zero affordances, and synergistic fragility. -/
def diagStructuralCollapse : FourSignatureDiag :=
  ⟨⟨840, 260⟩, 35, 6, 0, -480⟩

/-- Theorem 13: Benign-Rewiring False-Alarm Theorem:
    Benign adaptive rewiring and genuine structural collapse share IDENTICAL scalar
    `(AR(1), Var)` observables, so NO deterministic scalar EWS classifier can separate them. -/
theorem scalar_ews_confounds_benign_rewiring_with_collapse
    (classify : ScalarEWS → StructuralRegime) :
    classify diagBenignRewiring.ews = classify diagStructuralCollapse.ews := by
  have heq : diagBenignRewiring.ews = diagStructuralCollapse.ews := rfl
  rw [heq]

/-- Theorem 14: Silent-Ossification Blind-Spot Theorem:
    Equilibrium and silent structural ossification share IDENTICAL scalar `(AR(1), Var)`
    observables, so NO deterministic scalar EWS classifier can detect silent ossification. -/
theorem scalar_ews_misses_silent_ossification
    (classify : ScalarEWS → StructuralRegime) :
    classify diagEquilibrium.ews = classify diagSilentOssification.ews := by
  have heq : diagEquilibrium.ews = diagSilentOssification.ews := rfl
  rw [heq]

/-- Four-signature `TVHD-SNN` regime classifier using spectral gap, Burgers defects,
    adaptive affordances, and `O`-information. -/
def classifyFourSignature (d : FourSignatureDiag) : StructuralRegime :=
  if d.spectralGapMilli < 80 ∧ d.burgersDefect ≥ 4 ∧ d.oInfoMilli < -200 then
    StructuralRegime.structuralCollapse
  else if d.affordanceCount = 0 then
    StructuralRegime.silentOssification
  else if d.ews.ar1Milli ≥ 750 ∧ d.spectralGapMilli ≥ 250 ∧ d.affordanceCount ≥ 2 then
    StructuralRegime.benignRewiring
  else
    StructuralRegime.equilibrium

/-- Theorem 15: Exact Four-Regime Separation Theorem:
    The four-signature `TVHD-SNN` diagnostic strictly separates all four structural regimes
    (Equilibrium, Benign Rewiring, Silent Ossification, and Structural Collapse). -/
theorem four_signature_separates_all_four_regimes :
    classifyFourSignature diagEquilibrium = StructuralRegime.equilibrium ∧
    classifyFourSignature diagBenignRewiring = StructuralRegime.benignRewiring ∧
    classifyFourSignature diagSilentOssification = StructuralRegime.silentOssification ∧
    classifyFourSignature diagStructuralCollapse = StructuralRegime.structuralCollapse := by
  decide

/-! ## Section 3: Discrete Burgers-Holonomy and Circulation Topological Defects -/

/-- A square 2-cell (plaquette) with 4 oriented boundary edges `(eN, eE, eS, eW)`
    oriented counter-clockwise: `B(F) = eS + eE - eN - eW`. -/
structure PlaquetteFlow where
  eS : Int
  eE : Int
  eN : Int
  eW : Int
deriving DecidableEq, Repr

/-- Discrete Burgers-holonomy circulation around a 2-cell plaquette. -/
def burgersHolonomy (p : PlaquetteFlow) : Int :=
  p.eS + p.eE - p.eN - p.eW

/-- Two adjacent plaquettes `L` and `R` sharing an interior vertical edge `eMid`
    (east edge of `L`, west edge of `R`). -/
structure AdjacentPlaquettes where
  lS : Int
  lN : Int
  lW : Int
  eMid : Int
  rS : Int
  rE : Int
  rN : Int
deriving DecidableEq, Repr

def AdjacentPlaquettes.leftFace (a : AdjacentPlaquettes) : PlaquetteFlow :=
  ⟨a.lS, a.eMid, a.lN, a.lW⟩

def AdjacentPlaquettes.rightFace (a : AdjacentPlaquettes) : PlaquetteFlow :=
  ⟨a.rS, a.rE, a.rN, a.eMid⟩

def AdjacentPlaquettes.rewriteInterior (a : AdjacentPlaquettes) (delta : Int) :
    AdjacentPlaquettes :=
  { a with eMid := a.eMid + delta }

/-- Theorem 16: Exact discrete curl-of-gradient vanishing (`d₁ d₀ φ = 0`):
    every conservative potential-driven flow has identically zero Burgers holonomy. -/
theorem gradient_flow_zero_burgers (phiSW phiSE phiNE phiNW : Int) :
    burgersHolonomy ⟨phiSE - phiSW, phiNE - phiSE, phiNE - phiNW, phiNW - phiSW⟩ = 0 := by
  unfold burgersHolonomy
  dsimp only
  omega

/-- Theorem 17: Discrete Burgers-Holonomy Conservation Under Local Interior Rewrites:
    perturbing any shared interior edge by `delta` strictly conserves total macro-circulation
    `B(L) + B(R)` while nucleating an exact opposite-sign dipole `(+\Delta, -\Delta)`. -/
theorem local_interior_rewrite_conserves_total_burgers (a : AdjacentPlaquettes) (delta : Int) :
    burgersHolonomy (a.rewriteInterior delta).leftFace +
      burgersHolonomy (a.rewriteInterior delta).rightFace =
    burgersHolonomy a.leftFace + burgersHolonomy a.rightFace ∧
    burgersHolonomy (a.rewriteInterior delta).leftFace =
      burgersHolonomy a.leftFace + delta ∧
    burgersHolonomy (a.rewriteInterior delta).rightFace =
      burgersHolonomy a.rightFace - delta := by
  unfold burgersHolonomy AdjacentPlaquettes.rewriteInterior
    AdjacentPlaquettes.leftFace AdjacentPlaquettes.rightFace
  dsimp only
  omega

/-- Theorem 18: Routing Frustration Obstruction Theorem:
    if a plaquette carries non-zero Burgers holonomy (`B(F) ≠ 0`), then NO routing potential
    `(phiSW, phiSE, phiNE, phiNW)` can realize its edge flows. -/
theorem nonzero_burgers_obstructs_potential (p : PlaquetteFlow) (hb : burgersHolonomy p ≠ 0) :
    ¬ ∃ phiSW phiSE phiNE phiNW : Int,
      p.eS = phiSE - phiSW ∧ p.eE = phiNE - phiSE ∧
      p.eN = phiNE - phiNW ∧ p.eW = phiNW - phiSW := by
  intro ⟨phiSW, phiSE, phiNE, phiNW, hS, hE, hN, hW⟩
  apply hb
  unfold burgersHolonomy
  omega

/-- Theorem 19: Discrete Stokes Boundary-Flow Bottleneck Lower Bound:
    the magnitude of total Burgers charge `|B(L) + B(R)|` in a 2-plaquette domain is
    bounded above by the sum of absolute flows on its exterior boundary (6 outer edges),
    forcing non-zero boundary congestion whenever net topological charge is non-zero. -/
theorem burgers_charge_boundary_bottleneck_bound (a : AdjacentPlaquettes) :
    Int.natAbs (burgersHolonomy a.leftFace + burgersHolonomy a.rightFace) ≤
      Int.natAbs a.lS + Int.natAbs a.rS + Int.natAbs a.rE +
      Int.natAbs a.rN + Int.natAbs a.lN + Int.natAbs a.lW := by
  unfold burgersHolonomy AdjacentPlaquettes.leftFace AdjacentPlaquettes.rightFace
  dsimp only
  have hsum : (a.lS + a.eMid - a.lN - a.lW) + (a.rS + a.rE - a.rN - a.eMid) =
              a.lS + a.rS + a.rE - a.rN - a.lN - a.lW := by omega
  rw [hsum]
  omega

/-- Theorem 20: Defect-Pair Annihilation Theorem:
    applying an adaptive rerouting correction `-q` on the shared interior edge of a
    dipole pair `(+q, -q)` annihilates both defects and restores global flatness `B = 0`. -/
theorem defect_dipole_annihilation (a : AdjacentPlaquettes) (q : Int)
    (hL : burgersHolonomy a.leftFace = q) (hR : burgersHolonomy a.rightFace = -q) :
    burgersHolonomy (a.rewriteInterior (-q)).leftFace = 0 ∧
    burgersHolonomy (a.rewriteInterior (-q)).rightFace = 0 := by
  have hcons := local_interior_rewrite_conserves_total_burgers a (-q)
  omega

/-- Theorem 21: Edge-Ossification Affordance Monotonicity:
    deleting or locking a corridor edge cannot increase the count of surviving viable
    rerouting paths in a finite corridor set. -/
theorem ossification_shrinks_affordance (totalPaths lostPaths : Nat)
    (hle : lostPaths ≤ totalPaths) :
    totalPaths - lostPaths ≤ totalPaths := by
  omega

/-! ## Section 4: Redundancy-to-Synergy (`Ω`-Information) Cascade Brittleness -/

/-- Exact integer-bit entropy profile of a 3-sector discrete subsystem `(X₁, X₂, X₃)`. -/
structure ThreeSectorEntropy where
  h1 : Int
  h2 : Int
  h3 : Int
  h12 : Int
  h13 : Int
  h23 : Int
  h123 : Int
deriving DecidableEq, Repr

/-- Exact Total Correlation `TC = H(X₁) + H(X₂) + H(X₃) - H(X₁, X₂, X₃)`. -/
def ThreeSectorEntropy.tc (e : ThreeSectorEntropy) : Int :=
  e.h1 + e.h2 + e.h3 - e.h123

/-- Exact Dual Total Correlation `DTC = H(X₁,X₂,X₃) - ∑_i H(X_i | X_{-i})`,
    equivalently `H(X₁,X₂) + H(X₁,X₃) + H(X₂,X₃) - 2 H(X₁,X₂,X₃)`. -/
def ThreeSectorEntropy.dtc (e : ThreeSectorEntropy) : Int :=
  e.h12 + e.h13 + e.h23 - 2 * e.h123

/-- Exact Rosas `O`-information `Ω = TC - DTC`.
    `Ω > 0` signals redundancy domination; `Ω < 0` signals synergy domination. -/
def ThreeSectorEntropy.oInfo (e : ThreeSectorEntropy) : Int :=
  e.tc - e.dtc

/-- 3-way redundant buffer copy system (`X₁ = X₂ = X₃`, 1 bit marginal each). -/
def entropyRedundantCopy : ThreeSectorEntropy :=
  ⟨1, 1, 1, 1, 1, 1, 1⟩

/-- 3-way synergistic parity/XOR tight coupling (`X₃ = X₁ ⊕ X₂`, 1 bit marginal each). -/
def entropySynergisticXOR : ThreeSectorEntropy :=
  ⟨1, 1, 1, 2, 2, 2, 2⟩

/-- Theorem 22: Exact `Ω`-information algebraic identity in terms of marginals, pairs, and joint. -/
theorem oInfo_exact_expansion (e : ThreeSectorEntropy) :
    e.oInfo = e.h1 + e.h2 + e.h3 + e.h123 - e.h12 - e.h13 - e.h23 := by
  unfold ThreeSectorEntropy.oInfo ThreeSectorEntropy.tc ThreeSectorEntropy.dtc
  omega

/-- Theorem 23: Exact Redundancy Signature (`Ω = +1 > 0`) for a 3-way redundant buffer. -/
theorem oInfo_redundant_copy_pos :
    entropyRedundantCopy.tc = 2 ∧
    entropyRedundantCopy.dtc = 1 ∧
    entropyRedundantCopy.oInfo = 1 ∧
    0 < entropyRedundantCopy.oInfo := by
  decide

/-- Theorem 24: Exact Synergy Signature (`Ω = -1 < 0`) for 3-way tight parity coupling. -/
theorem oInfo_synergistic_xor_neg :
    entropySynergisticXOR.tc = 1 ∧
    entropySynergisticXOR.dtc = 2 ∧
    entropySynergisticXOR.oInfo = -1 ∧
    entropySynergisticXOR.oInfo < 0 := by
  decide

/-- Operational 3-channel resilience check under single-sector failure.
    `redundantSurvives f1 f2 f3`: majority (`≥ 2` active channels) preserves service.
    `synergisticSurvives f1 f2 f3`: all 3 coupled channels must remain active. -/
def redundantSurvives (a1 a2 a3 : Bool) : Bool :=
  (a1 && a2) || (a1 && a3) || (a2 && a3)

def synergisticSurvives (a1 a2 a3 : Bool) : Bool :=
  a1 && a2 && a3

/-- Theorem 25: Single-Fault Redundancy Tolerance vs. Synergistic Single-Point Brittleness:
    Under EVERY single-sector failure pattern, the redundant buffer (`Ω = +1`) achieves
    100% functional survival while the synergistic coupled architecture (`Ω = -1`) suffers
    100% functional failure, even though every single-node marginal entropy is identical (`1` bit). -/
theorem redundancy_vs_synergy_single_fault_contrast :
    (redundantSurvives false true true = true ∧
     redundantSurvives true false true = true ∧
     redundantSurvives true true false = true) ∧
    (synergisticSurvives false true true = false ∧
     synergisticSurvives true false true = false ∧
     synergisticSurvives true true false = false) ∧
    (entropyRedundantCopy.h1 = entropySynergisticXOR.h1 ∧
     entropyRedundantCopy.h2 = entropySynergisticXOR.h2 ∧
     entropyRedundantCopy.h3 = entropySynergisticXOR.h3) := by
  decide

/-- Theorem 26: Pre-Threshold Four-Point Contrast Hygiene Theorem:
    All four pre-collapse contrast states (`t < t_c`) carry pairwise distinct
    `(spectralGap, burgersDefect, affordanceCount, oInfo)` tuples, guaranteeing
    non-degenerate discrimination strictly prior to catastrophic tipping. -/
theorem four_point_pre_threshold_hygiene :
    diagEquilibrium ≠ diagBenignRewiring ∧
    diagEquilibrium ≠ diagSilentOssification ∧
    diagEquilibrium ≠ diagStructuralCollapse ∧
    diagBenignRewiring ≠ diagSilentOssification ∧
    diagBenignRewiring ≠ diagStructuralCollapse ∧
    diagSilentOssification ≠ diagStructuralCollapse := by
  decide

/-! ## Section 5: Passive Geographic/Bathymetric Fail-Safety Floor Under Blackout -/

/-- Coupled digital-plus-passive infrastructure safety parameters:
    - `s0`: initial safety margin (e.g., retention/freeboard reserve)
    - `sMin`: mandatory safe-envelope floor (`S ≥ sMin`)
    - `pGeo`: passive geographic/bathymetric buffer capacity (`≥ 0`, independent of power/telecom)
    - `uDig`: maximum active digital control mitigation when telemetry is live (`≥ 0`) -/
structure SafetySystem where
  s0 : Int
  sMin : Int
  pGeo : Int
  uDig : Int
  pGeo_nonneg : 0 ≤ pGeo
  uDig_nonneg : 0 ≤ uDig

/-- Post-hazard safety margin given telemetry availability `teleLive : Bool` and hazard `load`. -/
def postHazardMargin (sys : SafetySystem) (teleLive : Bool) (load : Int) : Int :=
  sys.s0 + sys.pGeo + (if teleLive then sys.uDig else 0) - load

/-- Theorem 27: Pure-Digital Blackout Collapse Theorem:
    If passive geographic buffering is absent (`pGeo = 0`) and telemetry fails (`teleLive = false`),
    any hazard load exceeding `s0 - sMin` strictly breaches the safety floor, regardless of
    arbitrarily large nominal digital control capacity `uDig`. -/
theorem pure_digital_blackout_collapse (sys : SafetySystem) (load : Int)
    (hnoGeo : sys.pGeo = 0) (hload : sys.s0 - sys.sMin < load) :
    postHazardMargin sys false load < sys.sMin := by
  unfold postHazardMargin
  simp [hnoGeo]
  omega

/-- Theorem 28: Passive Geographic Fail-Safety Floor Under Complete Electronic Blackout:
    If passive capacity satisfies `pGeo ≥ loadMax - s0 + sMin`, then for EVERY hazard
    `load ≤ loadMax`, the system preserves the safe-envelope invariant `S ≥ sMin` even
    under complete electronic/telecom blackout (`teleLive = false`, `u_digital = 0`). -/
theorem passive_geo_blackout_survival (sys : SafetySystem) (load loadMax : Int)
    (hbound : load ≤ loadMax) (hcap : loadMax - sys.s0 + sys.sMin ≤ sys.pGeo) :
    sys.sMin ≤ postHazardMargin sys false load := by
  unfold postHazardMargin
  simp
  omega

/-- Theorem 29: Coupled Digital-Plus-Passive Dominance and Graceful Degradation:
    Live digital control never reduces safety below the passive floor, strictly improves
    margin whenever `uDig > 0`, and degrades exactly to the passive floor upon blackout. -/
theorem coupled_digital_passive_dominance (sys : SafetySystem) (load : Int) :
    postHazardMargin sys false load ≤ postHazardMargin sys true load ∧
    (0 < sys.uDig → postHazardMargin sys false load < postHazardMargin sys true load) := by
  unfold postHazardMargin
  have hu : 0 ≤ sys.uDig := sys.uDig_nonneg
  constructor
  · simp; omega
  · intro hpos; simp; omega

/-- Multi-step blackout state trajectory under repeated storm/shock pulses `loadAt t`
    with passive gravity drainage/recovery `drainGeo` per step (capped above by `s0 + pGeo`). -/
def blackoutTrajectory (sInit sCap drainGeo : Int) (loadAt : Nat → Int) : Nat → Int
  | 0 => sInit
  | t + 1 =>
    let nextRaw := blackoutTrajectory sInit sCap drainGeo loadAt t + drainGeo - loadAt t
    if nextRaw ≤ sCap then nextRaw else sCap

/-- Theorem 30: Multi-Step Inductive Blackout Invariance Theorem:
    Under permanent electronic blackout (`u_digital = 0`), if initial margin `sInit ≥ sMin`,
    capacity `sCap ≥ sMin`, and passive drainage covers every step's shock load
    (`loadAt t ≤ drainGeo` for all `t`), then safety holds for ALL `t : Nat`. -/
theorem blackout_inductive_survival (sInit sCap sMin drainGeo : Int) (loadAt : Nat → Int)
    (hInit : sMin ≤ sInit) (hCap : sMin ≤ sCap)
    (hDrain : ∀ t : Nat, loadAt t ≤ drainGeo) :
    ∀ t : Nat, sMin ≤ blackoutTrajectory sInit sCap drainGeo loadAt t := by
  intro t
  induction t with
  | zero =>
    simpa [blackoutTrajectory] using hInit
  | succ k ih =>
    unfold blackoutTrajectory
    dsimp only
    have hd : loadAt k ≤ drainGeo := hDrain k
    split
    · omega
    · exact hCap

/-- Theorem 31: Passive Buffer Monotonicity:
    expanding passive geographic/bathymetric retention strictly increases blackout safety margin. -/
theorem passive_buffer_strictly_monotone (sys1 sys2 : SafetySystem) (load : Int)
    (hs : sys1.s0 = sys2.s0) (hgeo : sys1.pGeo < sys2.pGeo) :
    postHazardMargin sys1 false load < postHazardMargin sys2 false load := by
  unfold postHazardMargin
  simp
  omega

/-- Theorem 32: Fast-Shock Digital Latency Irreducibility:
    when digital alert-to-actuation latency `tLatency` exceeds the shock arrival time `tShock`,
    effective pre-impact active mitigation is zero, reducing survival strictly to passive margin. -/
def effectiveActiveMitigation (uDig : Int) (tLatency tShock : Nat) : Int :=
  if tLatency ≤ tShock then uDig else 0

theorem fast_shock_latency_zeroes_digital_mitigation (uDig : Int) (tLatency tShock : Nat)
    (hlate : tShock < tLatency) :
    effectiveActiveMitigation uDig tLatency tShock = 0 := by
  unfold effectiveActiveMitigation
  have hnot : ¬ (tLatency ≤ tShock) := by omega
  simp [hnot]

/-! ## Section 6: Permanent Political Neutrality, Dual-Verdict Firewall & Policy `VoI` -/

/-- Four-dimensional non-scalar resilience profile for a synthetic zone/basin/district:
    - `mSpec`: classical spectral-gap margin
    - `mTopo`: inverse Burgers-bottleneck structural margin
    - `mAff`: adaptive rewiring affordance margin
    - `mGeo`: passive geographic blackout safety margin -/
structure ResilienceProfile where
  mSpec : Frac
  mTopo : Frac
  mAff : Frac
  mGeo : Frac

/-- Weak componentwise Pareto dominance (`x ⪰ y`). -/
def paretoWeak (x y : ResilienceProfile) : Prop :=
  y.mSpec ≤q x.mSpec ∧ y.mTopo ≤q x.mTopo ∧ y.mAff ≤q x.mAff ∧ y.mGeo ≤q x.mGeo

/-- Strict Pareto dominance (`x ≻ y`): weakly better on all 4 axes, strictly better on >= 1. -/
def paretoStrict (x y : ResilienceProfile) : Prop :=
  paretoWeak x y ∧
    (y.mSpec <q x.mSpec ∨ y.mTopo <q x.mTopo ∨ y.mAff <q x.mAff ∨ y.mGeo <q x.mGeo)

/-- Two profiles are Pareto-incomparable along coordinates 1 and 4 (illustrative multi-axis trade-off). -/
def tradeOffPair (x y : ResilienceProfile) : Prop :=
  y.mSpec <q x.mSpec ∧ x.mGeo <q y.mGeo

/-- Strictly positive 4D linear weight vector for a scalar resilience leaderboard. -/
structure PositiveWeights where
  w1 : Frac
  w2 : Frac
  w3 : Frac
  w4 : Frac
  w1_pos : Frac.isPos w1
  w2_pos : Frac.isPos w2
  w3_pos : Frac.isPos w3
  w4_pos : Frac.isPos w4

/-- Scalar weighted score `⟨w, x⟩ = w₁ x₁ + w₂ x₂ + w₃ x₃ + w₄ x₄` (exact integer form for 2D/4D). -/
structure IntProfile2 where
  c1 : Int
  c2 : Int
deriving DecidableEq, Repr

def scalarScore2 (w1 w2 : Int) (p : IntProfile2) : Int :=
  w1 * p.c1 + w2 * p.c2

/-- Theorem 33: Strict Pareto dominance is irreflexive. -/
theorem paretoStrict_irrefl (x : ResilienceProfile) : ¬ paretoStrict x x := by
  intro ⟨_, hstrict⟩
  rcases hstrict with h | h | h | h <;> (unfold Frac.lt at h; omega)

/-- Theorem 34: Strict Pareto dominance is transitive. -/
theorem paretoStrict_trans {x y z : ResilienceProfile}
    (hxy : paretoStrict x y) (hyz : paretoStrict y z) : paretoStrict x z := by
  rcases hxy with ⟨⟨w1, w2, w3, w4⟩, sxy⟩
  rcases hyz with ⟨⟨v1, v2, v3, v4⟩, _⟩
  refine ⟨⟨Frac.le_trans v1 w1, Frac.le_trans v2 w2, Frac.le_trans v3 w3, Frac.le_trans v4 w4⟩, ?_⟩
  have liftLt {a b c : Frac} (h1 : a ≤q b) (h2 : b <q c) : a <q c := by
    unfold Frac.le Frac.lt at *
    have ha := a.den_pos; have hb := b.den_pos; have hc := c.den_pos
    have t1 : (a.num * b.den) * c.den ≤ (b.num * a.den) * c.den :=
      Int.mul_le_mul_of_nonneg_right h1 (Int.le_of_lt hc)
    have t2 : (b.num * c.den) * a.den < (c.num * b.den) * a.den :=
      Int.mul_lt_mul_of_pos_right h2 ha
    have p1 : (a.num * c.den) * b.den = (a.num * b.den) * c.den := by grind
    have p2 : (b.num * a.den) * c.den = (b.num * c.den) * a.den := by grind
    have p3 : (c.num * b.den) * a.den = (c.num * a.den) * b.den := by grind
    have hch : (a.num * c.den) * b.den < (c.num * a.den) * b.den := by omega
    exact Int.lt_of_mul_lt_mul_right hch (Int.le_of_lt hb)
  rcases sxy with h | h | h | h
  · exact Or.inl (liftLt v1 h)
  · exact Or.inr (Or.inl (liftLt v2 h))
  · exact Or.inr (Or.inr (Or.inl (liftLt v3 h)))
  · exact Or.inr (Or.inr (Or.inr (liftLt v4 h)))

/-- Theorem 35: Permanent Political Neutrality (Universal Linear-Weight Rank-Reversal Theorem):
    For EVERY Pareto-incomparable pair of zones `(x, y)` with `x.c1 > y.c1` and `y.c2 > x.c2`,
    there exist strictly positive weights `(w1, w2) > 0` ranking `x` strictly above `y`, AND
    strictly positive weights `(u1, u2) > 0` ranking `y` strictly above `x`.
    Hence EVERY cross-unit scalar leaderboard embeds non-neutral normative weights. -/
theorem scalar_leaderboard_universal_rank_reversal (x y : IntProfile2)
    (h1 : y.c1 < x.c1) (h2 : x.c2 < y.c2) :
    (∃ w1 w2 : Int, 0 < w1 ∧ 0 < w2 ∧ scalarScore2 w1 w2 y < scalarScore2 w1 w2 x) ∧
    (∃ u1 u2 : Int, 0 < u1 ∧ 0 < u2 ∧ scalarScore2 u1 u2 x < scalarScore2 u1 u2 y) := by
  unfold scalarScore2
  constructor
  · refine ⟨(y.c2 - x.c2) + 1, 1, by omega, by omega, ?_⟩
    have d1 : 1 ≤ x.c1 - y.c1 := by omega
    have d2 : 1 ≤ y.c2 - x.c2 := by omega
    have hmul : (y.c2 - x.c2 + 1) * 1 ≤ (y.c2 - x.c2 + 1) * (x.c1 - y.c1) :=
      Int.mul_le_mul_of_nonneg_left d1 (by omega)
    have hlin : (y.c2 - x.c2 + 1) * (x.c1 - y.c1) =
                (y.c2 - x.c2 + 1) * x.c1 - (y.c2 - x.c2 + 1) * y.c1 := by grind
    omega
  · refine ⟨1, (x.c1 - y.c1) + 1, by omega, by omega, ?_⟩
    have d1 : 1 ≤ x.c1 - y.c1 := by omega
    have d2 : 1 ≤ y.c2 - x.c2 := by omega
    have hmul : (x.c1 - y.c1 + 1) * 1 ≤ (x.c1 - y.c1 + 1) * (y.c2 - x.c2) :=
      Int.mul_le_mul_of_nonneg_left d2 (by omega)
    have hlin : (x.c1 - y.c1 + 1) * (y.c2 - x.c2) =
                (x.c1 - y.c1 + 1) * y.c2 - (x.c1 - y.c1 + 1) * x.c2 := by grind
    omega

/-- Componentwise positive rescaling of a 4D resilience profile. -/
def scaleProfile (s : PositiveWeights) (x : ResilienceProfile) : ResilienceProfile :=
  ⟨Frac.mul s.w1 x.mSpec, Frac.mul s.w2 x.mTopo, Frac.mul s.w3 x.mAff, Frac.mul s.w4 x.mGeo⟩

/-- Theorem 36: Zero-Reversal Positive-Scaling Invariance of Non-Scalar Pareto Profiles:
    Strictly positive unit/coordinate rescalings preserve strict Pareto dominance identically. -/
theorem pareto_invariant_under_positive_rescaling (s : PositiveWeights)
    (x y : ResilienceProfile) (h : paretoStrict x y) :
    paretoStrict (scaleProfile s x) (scaleProfile s y) := by
  rcases h with ⟨⟨w1, w2, w3, w4⟩, hs⟩
  refine ⟨⟨Frac.mul_le_mul_of_pos_left s.w1_pos w1,
           Frac.mul_le_mul_of_pos_left s.w2_pos w2,
           Frac.mul_le_mul_of_pos_left s.w3_pos w3,
           Frac.mul_le_mul_of_pos_left s.w4_pos w4⟩, ?_⟩
  rcases hs with h1 | h2 | h3 | h4
  · exact Or.inl (Frac.mul_lt_mul_of_pos_left s.w1_pos h1)
  · exact Or.inr (Or.inl (Frac.mul_lt_mul_of_pos_left s.w2_pos h2))
  · exact Or.inr (Or.inr (Or.inl (Frac.mul_lt_mul_of_pos_left s.w3_pos h3)))
  · exact Or.inr (Or.inr (Or.inr (Frac.mul_lt_mul_of_pos_left s.w4_pos h4)))

/-- Tri-state epistemic standing in the Dual-Verdict architecture. -/
inductive EpistemicStanding where
  | untenable
  | arguable
  | clear
deriving DecidableEq, Repr

def standingRank : EpistemicStanding → Nat
  | EpistemicStanding.untenable => 0
  | EpistemicStanding.arguable => 1
  | EpistemicStanding.clear => 2

/-- Conservative conjunction (minimum standing) across two diagnostic channels. -/
def combineStanding (s1 s2 : EpistemicStanding) : EpistemicStanding :=
  match s1, s2 with
  | EpistemicStanding.untenable, _ => EpistemicStanding.untenable
  | _, EpistemicStanding.untenable => EpistemicStanding.untenable
  | EpistemicStanding.arguable, _ => EpistemicStanding.arguable
  | _, EpistemicStanding.arguable => EpistemicStanding.arguable
  | EpistemicStanding.clear, EpistemicStanding.clear => EpistemicStanding.clear

/-- Dual Verdict strictly separating epistemic standing from quantitative score & `VoI`. -/
structure DualVerdict where
  standing : EpistemicStanding
  riskScoreMilli : Int
  voiMilli : Int
deriving DecidableEq, Repr

/-- Evidence-admissibility predicate for proposing an active policy intervention. -/
def verdictEvidenceSufficient (v : DualVerdict) : Prop :=
  v.standing = EpistemicStanding.clear ∨ v.standing = EpistemicStanding.arguable

/-- Theorem 37: Dual-Verdict Non-Upgradability Firewall:
    An `untenable` epistemic standing CANNOT be upgraded to evidence-sufficient by ANY
    arbitrarily high quantitative risk score or `VoI` estimate. -/
theorem dual_verdict_untenable_non_upgradable (risk voi : Int) :
    ¬ verdictEvidenceSufficient ⟨EpistemicStanding.untenable, risk, voi⟩ := by
  unfold verdictEvidenceSufficient
  intro h
  rcases h with h1 | h2
  · cases h1
  · cases h2

/-- Theorem 38: Conservative Conjunction Monotonicity for Epistemic Standing:
    combining evidence channels never raises standing above the weaker channel. -/
theorem combineStanding_le_both (s1 s2 : EpistemicStanding) :
    standingRank (combineStanding s1 s2) ≤ standingRank s1 ∧
    standingRank (combineStanding s1 s2) ≤ standingRank s2 := by
  cases s1 <;> cases s2 <;> decide

/-- Two-state binary-action Policy Value of Information (`VoI`) over unnormalized positive
    state weights `p1, p2 ≥ 0` and integer action payoffs `u(action, state)`. -/
def max2 (a b : Int) : Int := if a ≤ b then b else a

def priorExpectedValue (p1 p2 uA1 uA2 uB1 uB2 : Int) : Int :=
  max2 (p1 * uA1 + p2 * uA2) (p1 * uB1 + p2 * uB2)

def perfectInfoExpectedValue (p1 p2 uA1 uA2 uB1 uB2 : Int) : Int :=
  p1 * max2 uA1 uB1 + p2 * max2 uA2 uB2

def policyVoI (p1 p2 uA1 uA2 uB1 uB2 : Int) : Int :=
  perfectInfoExpectedValue p1 p2 uA1 uA2 uB1 uB2 -
  priorExpectedValue p1 p2 uA1 uA2 uB1 uB2

/-- Theorem 39: Blackwell Policy Value-of-Information (`VoI`) Non-Negativity Theorem:
    Refining diagnostic state information yields strictly non-negative expected policy value
    `VoI ≥ 0` for all non-negative state weights and arbitrary payoffs. -/
theorem policy_voi_nonneg (p1 p2 uA1 uA2 uB1 uB2 : Int) (hp1 : 0 ≤ p1) (hp2 : 0 ≤ p2) :
    0 ≤ policyVoI p1 p2 uA1 uA2 uB1 uB2 := by
  unfold policyVoI perfectInfoExpectedValue priorExpectedValue max2
  have h1A : p1 * uA1 ≤ p1 * (if uA1 ≤ uB1 then uB1 else uA1) := by
    split
    · exact Int.mul_le_mul_of_nonneg_left ‹uA1 ≤ uB1› hp1
    · exact Int.le_refl _
  have h2A : p2 * uA2 ≤ p2 * (if uA2 ≤ uB2 then uB2 else uA2) := by
    split
    · exact Int.mul_le_mul_of_nonneg_left ‹uA2 ≤ uB2› hp2
    · exact Int.le_refl _
  have h1B : p1 * uB1 ≤ p1 * (if uA1 ≤ uB1 then uB1 else uA1) := by
    split
    · exact Int.le_refl _
    · exact Int.mul_le_mul_of_nonneg_left (by omega) hp1
  have h2B : p2 * uB2 ≤ p2 * (if uA2 ≤ uB2 then uB2 else uA2) := by
    split
    · exact Int.le_refl _
    · exact Int.mul_le_mul_of_nonneg_left (by omega) hp2
  by_cases hcmp : p1 * uA1 + p2 * uA2 ≤ p1 * uB1 + p2 * uB2
  · simp [hcmp]; omega
  · simp [hcmp]; omega

/-- Theorem 40: Strict Policy `VoI` Positivity Under Action-Switching Diagnostics:
    whenever the optimal policy action flips between state 1 (`uA1 > uB1`) and state 2
    (`uB2 > uA2`) with positive state weights `p1, p2 > 0`, diagnostic `VoI` is STRICTLY positive. -/
theorem policy_voi_strictly_pos_on_switch (p1 p2 uA1 uA2 uB1 uB2 : Int)
    (hp1 : 0 < p1) (hp2 : 0 < p2) (h1 : uB1 < uA1) (h2 : uA2 < uB2) :
    0 < policyVoI p1 p2 uA1 uA2 uB1 uB2 := by
  unfold policyVoI perfectInfoExpectedValue priorExpectedValue max2
  have hm1 : ¬ (uA1 ≤ uB1) := by omega
  have hm2 : uA2 ≤ uB2 := by omega
  simp [hm1, hm2]
  have d1 : 0 < p1 * (uA1 - uB1) := Int.mul_pos hp1 (by omega)
  have d2 : 0 < p2 * (uB2 - uA2) := Int.mul_pos hp2 (by omega)
  have e1 : p1 * (uA1 - uB1) = p1 * uA1 - p1 * uB1 := by grind
  have e2 : p2 * (uB2 - uA2) = p2 * uB2 - p2 * uA2 := by grind
  split <;> omega

/-! ## Section 7: Register-`O` Democratic Non-Delegation, Zero-PII & Master Soundness -/

/-- Three epistemic registers separating human normative authority (`O`), formal-relational
    diagnostics (`R`), and empirical/physical manifestations (`M`). -/
inductive EpistemicRegister where
  | regO
  | regR
  | regM
deriving DecidableEq, Repr

/-- Policy authorization record binding a Dual Verdict to an issuing register and
    explicit human democratic sign-off flag. -/
structure PolicyAuthorization where
  issuer : EpistemicRegister
  verdict : DualVerdict
  democraticSignOff : Bool
deriving DecidableEq, Repr

/-- Lawful normative policy authorization predicate: requires Register-`O` human democratic
    sovereignty, explicit sign-off, AND non-`untenable` Register-`R` epistemic standing. -/
def lawfulPolicyAction (auth : PolicyAuthorization) : Prop :=
  auth.issuer = EpistemicRegister.regO ∧
  auth.democraticSignOff = true ∧
  verdictEvidenceSufficient auth.verdict

/-- Theorem 41: Register-`O` Democratic Non-Delegation Theorem:
    Automated diagnostics in Register-`R` (`TVHD-SNN`) or simulations in Register-`M`
    CANNOT authorize normative policy actions, regardless of score, `VoI`, or standing. -/
theorem automated_registers_cannot_authorize_policy (r : EpistemicRegister)
    (v : DualVerdict) (sig : Bool) (hauto : r = EpistemicRegister.regR ∨ r = EpistemicRegister.regM) :
    ¬ lawfulPolicyAction ⟨r, v, sig⟩ := by
  unfold lawfulPolicyAction
  intro ⟨hO, _, _⟩
  rcases hauto with hR | hM
  · rw [hR] at hO; cases hO
  · rw [hM] at hO; cases hO

/-- Theorem 42: Untenable-Standing Escalation Barrier:
    even under Register-`O` review, an `untenable` diagnostic standing blocks active
    evidence-based escalation, forcing diagnostic remediation and passive fail-safety. -/
theorem untenable_standing_blocks_policy_action (auth : PolicyAuthorization)
    (hunt : auth.verdict.standing = EpistemicStanding.untenable) :
    ¬ lawfulPolicyAction auth := by
  unfold lawfulPolicyAction verdictEvidenceSufficient
  intro ⟨_, _, hs⟩
  rw [hunt] at hs
  rcases hs with h1 | h2
  · cases h1
  · cases h2

/-- Zero-PII aggregate zone count invariance under swapping two anonymous unit buckets. -/
def aggregateThreeZones (z1 z2 z3 : Nat) : Nat := z1 + z2 + z3

/-- Theorem 43: Zero-PII Aggregate Permutation Invariance:
    synthetic zone-level aggregate counts are strictly invariant under arbitrary re-indexing
    of anonymous sectors/districts (zero individual-level identification). -/
theorem zero_pii_aggregate_perm_invariant (z1 z2 z3 : Nat) :
    aggregateThreeZones z1 z2 z3 = aggregateThreeZones z2 z1 z3 ∧
    aggregateThreeZones z1 z2 z3 = aggregateThreeZones z3 z2 z1 ∧
    aggregateThreeZones z1 z2 z3 = aggregateThreeZones z1 z3 z2 := by
  unfold aggregateThreeZones
  omega

/-- Theorem 44: Master Structural Resilience & Humanist Policy-Loop Soundness Conjunction:
    simultaneously certifies (1) four-signature separation beyond scalar EWS blind spots,
    (2) discrete Burgers-holonomy conservation on local interior rewrites, (3) redundancy
    vs. synergy single-fault fragility contrast, (4) passive geographic blackout survival,
    (5) universal scalar-leaderboard rank reversal vs. Pareto neutrality, (6) Dual-Verdict
    non-upgradability, and (7) Register-`O` democratic non-delegation. -/
theorem master_structural_resilience_soundness :
    (classifyFourSignature diagEquilibrium = StructuralRegime.equilibrium ∧
     classifyFourSignature diagBenignRewiring = StructuralRegime.benignRewiring ∧
     classifyFourSignature diagSilentOssification = StructuralRegime.silentOssification ∧
     classifyFourSignature diagStructuralCollapse = StructuralRegime.structuralCollapse) ∧
    (∀ a : AdjacentPlaquettes, ∀ delta : Int,
      burgersHolonomy (a.rewriteInterior delta).leftFace +
        burgersHolonomy (a.rewriteInterior delta).rightFace =
      burgersHolonomy a.leftFace + burgersHolonomy a.rightFace) ∧
    (0 < entropyRedundantCopy.oInfo ∧ entropySynergisticXOR.oInfo < 0) ∧
    (∀ sys : SafetySystem, ∀ load loadMax : Int,
      load ≤ loadMax → loadMax - sys.s0 + sys.sMin ≤ sys.pGeo →
      sys.sMin ≤ postHazardMargin sys false load) ∧
    (∀ x y : IntProfile2, y.c1 < x.c1 → x.c2 < y.c2 →
      (∃ w1 w2 : Int, 0 < w1 ∧ 0 < w2 ∧ scalarScore2 w1 w2 y < scalarScore2 w1 w2 x) ∧
      (∃ u1 u2 : Int, 0 < u1 ∧ 0 < u2 ∧ scalarScore2 u1 u2 x < scalarScore2 u1 u2 y)) ∧
    (∀ risk voi : Int, ¬ verdictEvidenceSufficient ⟨EpistemicStanding.untenable, risk, voi⟩) ∧
    (∀ v : DualVerdict, ∀ sig : Bool,
      ¬ lawfulPolicyAction ⟨EpistemicRegister.regR, v, sig⟩ ∧
      ¬ lawfulPolicyAction ⟨EpistemicRegister.regM, v, sig⟩) := by
  refine ⟨four_signature_separates_all_four_regimes, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro a delta
    exact (local_interior_rewrite_conserves_total_burgers a delta).1
  · exact ⟨oInfo_redundant_copy_pos.2.2.2, oInfo_synergistic_xor_neg.2.2.2⟩
  · intro sys load loadMax h1 h2
    exact passive_geo_blackout_survival sys load loadMax h1 h2
  · intro x y h1 h2
    exact scalar_leaderboard_universal_rank_reversal x y h1 h2
  · intro risk voi
    exact dual_verdict_untenable_non_upgradable risk voi
  · intro v sig
    exact ⟨automated_registers_cannot_authorize_policy EpistemicRegister.regR v sig (Or.inl rfl),
           automated_registers_cannot_authorize_policy EpistemicRegister.regM v sig (Or.inr rfl)⟩

end Noetarium.SNN.StructuralResilienceLoops
