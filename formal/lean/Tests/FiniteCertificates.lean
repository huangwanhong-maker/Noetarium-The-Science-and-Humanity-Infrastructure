import Lean.Elab.Command
import Lean.Util.CollectAxioms
import Noetarium.Mathematics.FiniteCertificates
import Noetarium.Mathematics.WordCertificates
import Noetarium.Mathematics.ExchangeCertificates
import Noetarium.Mathematics.ReadoutCertificates
import Noetarium.Mathematics.ReversalCertificates
import Noetarium.Mathematics.AreaCertificates
import Noetarium.Mathematics.RiskCertificates
import Noetarium.Mathematics.ThermalCertificates
import Noetarium.Mathematics.OverlapCertificates

open Lean Elab Command

/- Print the public theorem dependencies and reject additional axioms,
including placeholders, anywhere in the audited modules. -/
run_cmd do
  let env ← getEnv
  let modules := #[`Noetarium.Mathematics.FiniteCertificates,
                   `Noetarium.Mathematics.WordCertificates,
                   `Noetarium.Mathematics.ExchangeCertificates,
                   `Noetarium.Mathematics.ReadoutCertificates,
                   `Noetarium.Mathematics.ReversalCertificates,
                   `Noetarium.Mathematics.AreaCertificates,
                   `Noetarium.Mathematics.RiskCertificates,
                   `Noetarium.Mathematics.ThermalCertificates,
                   `Noetarium.Mathematics.OverlapCertificates]
  let allowed := #[``propext, ``Classical.choice, ``Quot.sound]
  let mut reports := #[]
  for mod in modules do
    let some idx := env.getModuleIdx? mod | throwError "module {mod} was not imported"
    let mut count := 0
    for (name, info) in env.constants do
      if env.getModuleIdxFor? name != some idx then continue
      if let .axiomInfo _ := info then throwError "unexpected axiom {name}"
      unless info.isTheorem || info.isDefinition do continue
      let axioms ← collectAxioms name
      for dep in axioms do
        unless allowed.contains dep do throwError "{name} depends on {dep}"
      if info.isTheorem && !name.isInternal then
        reports := reports.push s!"{name} depends on {axioms}"
        count := count + 1
    if count == 0 then throwError "no theorems in {mod}"
  for msg in reports.qsort (· < ·) do logInfo msg
  logInfo m!"Audited {reports.size} theorem declarations including generated lemmas."

open Noetarium.Mathematics.FiniteCertificates
set_option autoImplicit false

private def matrix (i j : Nat) : Nat := 3*i+j+1
example : (assignmentOrders 3 [0,1,2]).length = 6 := by decide +kernel
example : assignmentPartition matrix 0 [0,1,2] = 450 := by decide +kernel
example : assignmentPartition matrix 0 [2,1,0] = 450 := by decide +kernel
example : assignmentWeight matrix 0 [2,1,0] = 105 := by decide +kernel

private def weights (i j : Nat) : Rat := (matrix i j : Rat)
private def transition (i : Nat) (s : List Nat) (j : Nat) : Rat :=
  weights i j * assignmentPartition weights (i+1) (s.erase j) / assignmentPartition weights i s

example : assignmentPath transition 0 [0,1,2] [2,1,0] = 7/30 := by decide +kernel
example : assignmentPath transition 0 [2,1,0] [0,1,2] = 1/10 := by decide +kernel
example : assignmentWeight weights 0 [0,1,2] * assignmentPath transition 0 [0,1,2] [2,1,0] =
    assignmentWeight weights 0 [2,1,0] * assignmentPath transition 0 [2,1,0] [0,1,2] := by decide +kernel
example : ((assignmentOrders 3 [0,1,2]).map (assignmentPath transition 0 [0,1,2])).sum = 1 := by decide +kernel

example : let c : Rat := 3/5
          let s : Rat := 4/5
          let v : Rat := 2
          let ξ : Rat := -1
          let u := c*v+s*ξ
          let η := c*ξ-s*v
          u = 2/5 ∧ η = -11/5 ∧ c*(-u)+s*η = -2 ∧ c*η-s*(-u) = -1 ∧
            u*u-v*v = -96/25 ∧ ξ*ξ-η*η = -96/25 := by decide +kernel
example : let E := fun i : Nat => (1+3*i : Rat)
          let J := fun i : Nat => (2+3*i : Rat)
          let heat : Rat := -96/25
          let wp := fun i => J i-E i
          let ws := fun i => E (i+1)-J i-heat
          switchingSum wp 2 + switchingSum ws 2 = 342/25 := by decide +kernel

-- Equal weights on four signs integrate the required moments exactly.
example (p m n x y u v : Rat) :
    let t : List (Rat × Rat × Rat) :=
      [(1/4,1,1), (1/4,1,-1), (1/4,-1,1), (1/4,-1,-1)]
    readout_sum t (fun r s => m+x*r+y*s) = m ∧
    readout_sum t (fun r s => (p - (x*u + y*v)) +
      (m+x*r+y*s)*(n+u*r+v*s)) = p + m*n := by
  apply readout_total_moments <;> simp only [readout_sum] <;> grind

-- A unit-variance prior and two unit-noise observations of z and 2z.
example : ReadoutTrace ([(1,1,1), (2,1,-1)] : List (Rat × Rat × Rat))
    1 0 (1/6) (-1/6) (11/6) (1/6) := by
  have last := ReadoutTrace.step (a := (1/2 : Rat)) (m := 1/2)
    (h := 2) (r := 1) (y := -1) 1 (1/3) (by grind) (by grind) (.done _ _)
  have both := ReadoutTrace.step (a := (1 : Rat)) (m := 0)
    (h := 1) (r := 1) (y := 1) 1 (1/2) (by grind) (by grind)
    (t := [(2,1,-1)]) (x := 1/6) (n := -1/6) (e := 4/3) (g := 1/3) (by grind)
  grind

-- Reversing acquisition changes the intermediate variance to 1/5.
example : ReadoutTrace ([(2,1,-1), (1,1,1)] : List (Rat × Rat × Rat))
    1 0 (1/6) (-1/6) (11/6) (1/6) := by
  have last := ReadoutTrace.step (a := (1/5 : Rat)) (m := -2/5)
    (h := 1) (r := 1) (y := 1) 1 (5/6) (by grind) (by grind) (.done _ _)
  have var : (1/5 : Rat) - 1/5*1*(5/6)*1*(1/5) = 1/6 := by grind
  have mean : (-2/5 : Rat) + 1/5*1*(5/6)*(1-1*(-2/5)) = -1/6 := by grind
  rw [var, mean] at last
  have energy : (1/5 : Rat)*(-1-2*0)*(-1-2*0) + 49/30 = 11/6 := by grind
  have norm : (1/5 : Rat)*(5/6) = 1/6 := by grind
  have both := ReadoutTrace.step (a := (1 : Rat)) (m := 0)
    (h := 2) (r := 1) (y := -1) 1 (1/5) (by grind) (by grind)
    (t := [(1,1,1)]) (x := 1/6) (n := -1/6) (e := 49/30) (g := 5/6) (by grind)
  grind

namespace ReversalExamples
open Noetarium.Mathematics.FiniteCertificates.Reversal

-- Integer counts on paths 01 and 10 with equal binary symbol error rates.
private def paths := reports [false, true] 2
private def traffic : List Bool → Nat
  | [false, true] => 5
  | [true, false] => 1
  | _ => 0
private def noisy (x y : Bool) := if x == y then 3 else 1
private def recorded := record paths (sensor noisy) traffic

example : distance paths traffic (traffic ∘ rewind id) = 8 ∧
    total traffic paths = 6 := by decide +kernel

example : distance paths recorded (recorded ∘ rewind id) = 64 ∧
    total recorded paths = 96 := by decide +kernel

example : distance paths recorded (recorded ∘ rewind id) ≤
    distance paths traffic (traffic ∘ rewind id) * 4 ^ 2 := by
  apply observed_words paths [false, true] noisy id id ?_ (by intros; rfl) 4 2 ?_ ?_ traffic
  · exact List.Perm.cons _ (List.Perm.swap _ _ _)
  · intro b
    cases b <;> rfl
  · intro xs hx
    simp [paths, reports] at hx
    rcases hx with rfl|rfl|rfl|rfl <;> rfl

example : squares (orientations [2,-1,5] 3) = 312 := by decide +kernel

example : rewind Bool.not [false,false,true] = [false,true,true] := by decide +kernel

end ReversalExamples

namespace CoverageExamples
open Bilateral
private def bins := [false, true]
private def a (i : Bool) : Rat := if i then 1 else 2
private def w (i j : Bool) : Rat := if i && !j then 0 else 1
private def x (i : Bool) : Rat := if i then 8 else 2
private def avg (j : Bool) : Rat := if j then 5 else 2

example : total bins (Area.push bins w x) = 12 ∧
    total bins (fun i => (x i - 4)^2 * a i) = 24 ∧
    total bins (fun j => (avg j - 4)^2 * total bins (fun i => w i j)) = 6 ∧
    total bins (fun j => total bins (fun i => (x i - avg j)^2 * w i j)) = 18 := by
  decide +kernel

example : total bins (fun j => (avg j - 4)^2 * total bins (fun i => w i j)) ≤
    total bins (fun i => (x i - 4)^2 * a i) := by
  apply Area.reduced_variation bins a x bins w avg 4
  · intro i _ j _
    cases i <;> cases j <;> decide +kernel
  · intro i _
    cases i <;> decide +kernel
  · intro j _
    cases j <;> decide +kernel
end CoverageExamples

-- The nonuniform transport case in policy/liquidity/tests/check_liquidity.cpp.
namespace TailExamples
open Risk
private def origins := [false, true]
private def days := [0,1,2]
private def p (i : Bool) : Rat := if i then 3/10 else 7/10
private def c (i : Bool) (j : Nat) : Rat :=
  if i then (if j = 0 then 1 else if j = 1 then 0 else 2)
  else (if j = 0 then 0 else if j = 1 then 1 else 4)
private def loss (j : Nat) : Rat := if j = 0 then 0 else if j = 1 then 10 else 30
private def slack (i : Bool) : Rat := if i then 10 else 0
private def m (i : Bool) (j : Nat) : Rat :=
  if i then (if j = 0 then 0 else if j = 1 then 1/10 else 1/5) else 0
private def free (i : Bool) (j : Nat) : Rat := if j = i.toNat then 1 else 0
private def valid (t : Bool → Nat → Rat) := Tail origins days p c (3/10) (2/5) t

example : valid m := by
  refine ⟨?_, ?_, by decide +kernel, by decide +kernel⟩
  · intro i _ j hj
    simp [days] at hj
    rcases hj with rfl|rfl|rfl <;> cases i <;> decide +kernel
  · intro i _
    cases i <;> decide +kernel

example : incoming origins (complete days p m free) 0 = 7/10 ∧
          incoming origins (complete days p m free) 1 = 1/10 ∧
          incoming origins (complete days p m free) 2 = 1/5 ∧
          score origins days m (fun _ => loss) / (3/10) = 70/3 := by decide +kernel

example (t : Bool → Nat → Rat) (h : valid t) :
    score origins days t (fun _ => loss) ≤ 70/3 * (3/10) := by
  refine Rat.le_trans (Tail.dual h loss 0 10 slack (by decide +kernel) ?_ ?_) ?_
  · intro i _
    cases i <;> decide +kernel
  · intro i _ j hj
    simp [days] at hj
    rcases hj with rfl|rfl|rfl <;> cases i <;> decide +kernel
  · decide +kernel
end TailExamples

-- Heat at and just below the gate, and the upper endpoint of the gap example.
example : Thermal.published (Thermal.heat 100 3000 [3100,3100,3100,3103,3100,3100,3100]) = 100 := by
  decide +kernel
example : Thermal.published (Thermal.heat 100 3000 [3100,3100,3100,3104,3100,3100,3100]) = 101 := by
  decide +kernel
example : Thermal.published (Thermal.heat 100 3000 [3100,3100,3100,3099,3100,3100,3100]) = 86 := by
  decide +kernel

-- The same water and sanitation marginals admit opposite extreme overlaps.
example : Overlap.cells (2/5) (1/2) 0 := by unfold Overlap.cells; decide +kernel
example : Overlap.cells (2/5) (1/2) (2/5) := by unfold Overlap.cells; decide +kernel
