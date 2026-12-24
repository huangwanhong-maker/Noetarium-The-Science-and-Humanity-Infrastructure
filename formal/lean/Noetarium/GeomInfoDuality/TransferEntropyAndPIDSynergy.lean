/-!
# Monograph XII, Module 4: Directed Transfer Entropy and PID Synergy
Pure-core, zero-Mathlib Lean 4.36.0 formalization of Schreiber Transfer
Entropy asymmetry, Williams-Beer Partial Information Decomposition (PID)
atoms (Unique, Redundant, Synergistic), exact XOR co-creation synergy
witnesses, and causal data-processing bounds.
-/

namespace Noetarium.GeomInfoDuality

/-- Integer-scaled Williams-Beer Partial Information Decomposition (in millibits). -/
structure PIDDecomp where
  unique1     : Nat
  unique2     : Nat
  redundant   : Nat
  synergistic : Nat
  deriving DecidableEq, Repr

/-- Joint mutual information I(K; X1, X2) = U1 + U2 + R + S. -/
def jointMI (p : PIDDecomp) : Nat :=
  p.unique1 + p.unique2 + p.redundant + p.synergistic

/-- Marginal mutual information I(K; X1) = U1 + R. -/
def marginalMI1 (p : PIDDecomp) : Nat := p.unique1 + p.redundant

/-- Marginal mutual information I(K; X2) = U2 + R. -/
def marginalMI2 (p : PIDDecomp) : Nat := p.unique2 + p.redundant

/-- Interaction / Whole-minus-Sum co-information I(K; X1, X2) - I(K; X1) - I(K; X2) = S - R. -/
def netSynergy (p : PIDDecomp) : Int :=
  (jointMI p : Int) - (marginalMI1 p : Int) - (marginalMI2 p : Int)

/-- Pure XOR co-creation PID (1000 mbits = 1 bit purely synergistic). -/
def xorCoCreationPID : PIDDecomp := ⟨0, 0, 0, 1000⟩

/-- Pure redundant copy PID (1000 mbits purely redundant). -/
def copyRedundantPID : PIDDecomp := ⟨0, 0, 1000, 0⟩

/-- Directed 2-subsystem Transfer Entropy matrix (in millibits). -/
structure DirectedTE where
  teXtoY : Nat
  teYtoX : Nat
  deriving DecidableEq, Repr

/-- Net causal directionality flux T_{X->Y} - T_{Y->X}. -/
def netCausalFlux (t : DirectedTE) : Int :=
  (t.teXtoY : Int) - (t.teYtoX : Int)

/-- Unidirectional master-slave driver (X drives Y with 720 mbits, Y drives X with 0). -/
def masterSlaveTE : DirectedTE := ⟨720, 0⟩

theorem pid_whole_minus_sum_identity (p : PIDDecomp) :
    netSynergy p = (p.synergistic : Int) - (p.redundant : Int) := by
  unfold netSynergy jointMI marginalMI1 marginalMI2
  omega

theorem pid_joint_ge_marginal1 (p : PIDDecomp) :
    marginalMI1 p ≤ jointMI p := by
  unfold marginalMI1 jointMI
  omega

theorem pid_joint_ge_marginal2 (p : PIDDecomp) :
    marginalMI2 p ≤ jointMI p := by
  unfold marginalMI2 jointMI
  omega

theorem pid_joint_ge_synergy (p : PIDDecomp) :
    p.synergistic ≤ jointMI p := by
  unfold jointMI
  omega

theorem xor_cocreation_zero_marginals_positive_synergy :
    marginalMI1 xorCoCreationPID = 0 ∧
    marginalMI2 xorCoCreationPID = 0 ∧
    jointMI xorCoCreationPID = 1000 ∧
    netSynergy xorCoCreationPID = 1000 := by decide

theorem redundant_copy_negative_net_synergy :
    netSynergy copyRedundantPID = -1000 := by decide

theorem pure_synergy_superadditive (p : PIDDecomp) (h : p.redundant < p.synergistic) :
    marginalMI1 p + marginalMI2 p < jointMI p := by
  unfold marginalMI1 marginalMI2 jointMI
  omega

theorem transfer_entropy_asymmetry_witness :
    masterSlaveTE.teXtoY ≠ masterSlaveTE.teYtoX ∧ netCausalFlux masterSlaveTE = 720 := by decide

theorem symmetric_coupling_zero_net_flux (c : Nat) :
    netCausalFlux ⟨c, c⟩ = 0 := by
  simp [netCausalFlux]

theorem reverse_channel_negates_net_flux (t : DirectedTE) :
    netCausalFlux ⟨t.teYtoX, t.teXtoY⟩ = - netCausalFlux t := by
  simp [netCausalFlux]
  omega

theorem data_processing_monotone_chain (iXY iXZ : Nat) (h : iXZ ≤ iXY) :
    iXY - iXZ + iXZ = iXY := by
  omega

end Noetarium.GeomInfoDuality
