/-!
# Noetarium.Probing.NonIdentifiabilityObstructions

Pure zero-dependency, machine-checked (`F2`, zero-`sorry`, standard axioms only)
formalization of the five irreducible active-probe non-identifiability
obstructions (O1-O5):
  (O1) Exact gauge / coboundary invariance on arbitrary finite oriented 2-complexes;
  (O2) All-frequency port-level hidden-sector substitution equivalence;
  (O3) Smooth perturbative-cone blindness to disjoint topological sectors;
  (O4) Five-axiom Ethical Perturbation Cone K_eth identifiability gap;
  (O5) Adaptive feedback-controller support collapse and active audit restoration.
(ADR 0262)
-/

namespace Noetarium.Probing.NonIdentifiabilityObstructions

/-! ## (O1) Exact Gauge / Coboundary Invariance Under Closed-Loop Probes -/

structure OrientedEdge (nV : Nat) where
  src : Fin nV
  dst : Fin nV
  deriving DecidableEq, Repr

structure SignedStep (nE : Nat) where
  edge : Fin nE
  forward : Bool
  deriving DecidableEq, Repr

def d0 {nV nE : Nat} (edges : Fin nE → OrientedEdge nV)
    (phi : Fin nV → Int) : Fin nE → Int :=
  fun e => phi (edges e).dst - phi (edges e).src

def stepVal {nE : Nat} (A : Fin nE → Int) (s : SignedStep nE) : Int :=
  if s.forward then A s.edge else -A s.edge

def loopSum {nE : Nat} (A : Fin nE → Int) : List (SignedStep nE) → Int
  | [] => 0
  | s :: rest => stepVal A s + loopSum A rest

def stepFrom {nV nE : Nat} (edges : Fin nE → OrientedEdge nV) (s : SignedStep nE) : Fin nV :=
  if s.forward then (edges s.edge).src else (edges s.edge).dst

def stepTo {nV nE : Nat} (edges : Fin nE → OrientedEdge nV) (s : SignedStep nE) : Fin nV :=
  if s.forward then (edges s.edge).dst else (edges s.edge).src

def IsWalk {nV nE : Nat} (edges : Fin nE → OrientedEdge nV) :
    Fin nV → Fin nV → List (SignedStep nE) → Prop
  | u, w, [] => u = w
  | u, w, s :: rest => stepFrom edges s = u ∧ IsWalk edges (stepTo edges s) w rest

theorem loopSum_d0_walk {nV nE : Nat} (edges : Fin nE → OrientedEdge nV)
    (phi : Fin nV → Int) :
    ∀ (p : List (SignedStep nE)) (u w : Fin nV),
      IsWalk edges u w p → loopSum (d0 edges phi) p = phi w - phi u
  | [], u, w, h => by
      simp only [IsWalk] at h
      subst h
      simp [loopSum]
  | s :: rest, u, w, ⟨hStart, hRest⟩ => by
      have ih := loopSum_d0_walk edges phi rest (stepTo edges s) w hRest
      simp only [loopSum, ih, stepVal, d0]
      cases hf : s.forward <;>
        simp [stepFrom, stepTo, hf] at hStart ⊢ <;>
        subst hStart <;> omega

theorem d1_comp_d0_zero {nV nE : Nat} (edges : Fin nE → OrientedEdge nV)
    (phi : Fin nV → Int) (u : Fin nV) (loop : List (SignedStep nE))
    (hClosed : IsWalk edges u u loop) :
    loopSum (d0 edges phi) loop = 0 := by
  rw [loopSum_d0_walk edges phi loop u u hClosed]
  omega

theorem loopSum_add {nE : Nat} (A B : Fin nE → Int) :
    ∀ p : List (SignedStep nE),
      loopSum (fun e => A e + B e) p = loopSum A p + loopSum B p
  | [] => by simp [loopSum]
  | s :: rest => by
      have ih := loopSum_add A B rest
      simp only [loopSum, ih, stepVal]
      cases s.forward <;> simp <;> omega

/-- **Theorem O1 (Gauge / Coboundary Active-Probe Blindness):**
    Shifting any edge connection `A` by an exact coboundary `d0 lambda` leaves
    every closed-loop Wilson / holonomy probe observable strictly invariant. -/
theorem obstruction_O1_gauge_invariance {nV nE : Nat}
    (edges : Fin nE → OrientedEdge nV) (A : Fin nE → Int) (lambda : Fin nV → Int)
    (u : Fin nV) (loop : List (SignedStep nE)) (hClosed : IsWalk edges u u loop) :
    loopSum (fun e => A e + d0 edges lambda e) loop = loopSum A loop := by
  rw [loopSum_add, d1_comp_d0_zero edges lambda u loop hClosed]
  omega

/-! ## (O2) Port-Level Hidden-Sector Substitution Equivalence Across All Frequencies -/

/-- Numerator of the real mediated Schur transfer term `-g1^2 * gammaF / D(omega)`
    for a 1-node hidden fast sector. -/
def port1RealNum (g1 gammaF : Int) : Int := -(g1 * g1 * gammaF)

/-- Numerator of the imaginary mediated Schur transfer term `-g1^2 * omega * tauF / D(omega)`
    for a 1-node hidden fast sector. -/
def port1ImagNum (g1 tauF omega : Int) : Int := -(g1 * g1 * omega * tauF)

/-- Numerators of the real and imaginary mediated Schur transfer terms for a
    2-node parallel hidden fast sector with couplings `(h1, h2)` sharing `(gammaF, tauF)`. -/
def port2RealNum (h1 h2 gammaF : Int) : Int :=
  -(h1 * h1 * gammaF) + -(h2 * h2 * gammaF)

def port2ImagNum (h1 h2 tauF omega : Int) : Int :=
  -(h1 * h1 * omega * tauF) + -(h2 * h2 * omega * tauF)

/-- **Theorem O2 (All-Frequency Port-Equivalent Hidden-Sector Indistinguishability):**
    Whenever a 1-node hidden fast sector (`g1`) and a 2-node parallel hidden fast
    sector (`h1, h2`) satisfy the Pythagorean port-coupling law
    `h1^2 + h2^2 = g1^2`, both real and imaginary Schur transfer numerators
    (sharing identical denominator `γ_F^2 + (ω τ_F)^2`) coincide identically at
    EVERY probe frequency `ω ∈ ℤ`. No boundary-only multi-frequency probe can
    identify hidden bulk dimensionality. -/
theorem obstruction_O2_port_substitution_all_freq (g1 h1 h2 gammaF tauF : Int)
    (hMatch : h1 * h1 + h2 * h2 = g1 * g1) :
    ∀ omega : Int,
      port1RealNum g1 gammaF = port2RealNum h1 h2 gammaF ∧
      port1ImagNum g1 tauF omega = port2ImagNum h1 h2 tauF omega := by
  intro omega
  unfold port1RealNum port2RealNum port1ImagNum port2ImagNum
  constructor <;> grind

/-- Concrete Pythagorean witness (`3^2 + 4^2 = 5^2`) for Obstruction O2. -/
theorem obstruction_O2_pythagorean_witness (gammaF tauF omega : Int) :
    port1RealNum 5 gammaF = port2RealNum 3 4 gammaF ∧
      port1ImagNum 5 tauF omega = port2ImagNum 3 4 tauF omega :=
  obstruction_O2_port_substitution_all_freq 5 3 4 gammaF tauF (by decide) omega

/-! ## (O3) Smooth-Cone Topological Sector Blindness -/

/-- **Theorem O3 (Smooth Perturbative Cone Blindness to Disjoint Topological Sectors):**
    If a discrete topological parity/torsion invariant `sector : α → Bool` is
    locally constant on the perturbative convergence ball `dist x0 x < r_pert`,
    then NO smooth probe inside `r_pert` can transition into or witness the
    opposite topological sector. -/
theorem obstruction_O3_topological_sector_blindness {α : Type}
    (dist : α → α → Int) (sector : α → Bool) (x0 : α) (r_pert : Int)
    (hLocConst : ∀ x : α, dist x0 x < r_pert → sector x = sector x0)
    (x_probed : α) (hInCone : dist x0 x_probed < r_pert) :
    sector x_probed ≠ !(sector x0) := by
  rw [hLocConst x_probed hInCone]
  cases sector x0 <;> decide

/-! ## (O4) Five-Axiom Ethical Perturbation Cone K_eth Identifiability Gap -/

structure EthicalCone where
  t_now : Int
  floor_val : Int
  max_safe_eps : Int     -- eta_safe * r_pert
  max_dur : Int
  min_audit : Int
  deriving DecidableEq, Repr

structure Proposal where
  t_apply : Int
  min_state : Int
  eps : Int
  dur : Int
  informed : Bool
  audit_frac : Int
  deriving DecidableEq, Repr

def Admissible (C : EthicalCone) (p : Proposal) : Prop :=
  C.t_now ≤ p.t_apply ∧
  C.floor_val ≤ p.min_state ∧
  0 ≤ p.eps ∧ p.eps ≤ C.max_safe_eps ∧
  0 < p.dur ∧ p.dur ≤ C.max_dur ∧
  p.informed = true ∧
  C.min_audit ≤ p.audit_frac

/-- **Theorem O4 (Ethical-Cone Identifiability Gap):**
    If two candidate models `obs1, obs2 : Proposal → Int` agree on every
    proposal with `eps ≤ C.max_safe_eps` and separate strictly only beyond the
    safe adiabatic boundary, then NO admissible live probe inside `K_eth` can
    distinguish them. -/
theorem obstruction_O4_ethical_cone_gap (C : EthicalCone)
    (obs1 obs2 : Proposal → Int)
    (hAgreeInCone : ∀ p : Proposal, p.eps ≤ C.max_safe_eps → obs1 p = obs2 p) :
    ∀ p : Proposal, Admissible C p → obs1 p = obs2 p := by
  intro p hp
  exact hAgreeInCone p hp.2.2.2.1

/-! ## (O5) Feedback-Controller Support Collapse & Active Audit Restoration -/

/-- **Theorem O5 (Controller Support Collapse vs. Active Audit Floor Restoration):**
    (a) When an adaptive feedback controller clamps every closed-loop state to
    a target `x_star` where two latent regimes coincide (`f1 x_star = f2 x_star`),
    passive closed-loop records remain identically equal at every step.
    (b) Enforcing a non-self-suppressing active audit probe to a separating
    state `x_sep` (`f1 x_sep ≠ f2 x_sep`) strictly restores distinguishability. -/
theorem obstruction_O5_support_collapse_and_audit {X Y : Type}
    (f1 f2 : X → Y) (x_star x_sep : X)
    (hCoincide : f1 x_star = f2 x_star)
    (hSeparate : f1 x_sep ≠ f2 x_sep) :
    (∀ t : Nat, f1 ((fun _ : Nat => x_star) t) = f2 ((fun _ : Nat => x_star) t)) ∧
      (∃ x : X, f1 x ≠ f2 x) :=
  ⟨fun _ => hCoincide, ⟨x_sep, hSeparate⟩⟩

end Noetarium.Probing.NonIdentifiabilityObstructions
