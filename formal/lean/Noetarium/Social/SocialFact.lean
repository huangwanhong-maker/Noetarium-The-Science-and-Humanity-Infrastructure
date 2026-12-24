import Noetarium.Kernel.Verdict

/-!
# Noetarium.Social.SocialFact

Dependently typed social-fact, bitemporal archival, defeasible-revision,
Three-Register (`O / R / M`), and Situated-Judge governance formalisation
(ADR 0219):
1. `EpistemicRegister` (`O | R | M`), `BitemporalWindow`, `StandingProfile`,
   and `NormStratum` (`stratumI_constitutional | stratumII_contingent`).
2. `SocialFact H R J` indexed over history `H`, relation complex `R`, and
   standing `J`, linked directly to `Noetarium.Kernel.UnderInterpretation`,
   `InterpretationTag`, `Grade`, and `Status`.
3. `DefeasibleRevision` append-only non-erasing revision ledger with
   non-monotonic active-reading updates, historical layer recoverability, and
   exact Anti-Hindsight cutoff invariance (`asOfCutoff`).
4. `ThreeRegisterFirewall` forbidding total kernel closure over Register `O`
   (anti-reification soundness).
5. `SituatedJudgeGate` clamping `Grade.C` and AI-engine proposals strictly to
   `advisoryOnly` (Situated-Judge non-delegation theorem).
-/

universe u v w

namespace Noetarium.Social

open Noetarium.Kernel

/-! ## 1. Core Epistemic, Temporal, Standing, and Normative Types -/

/-- Three epistemic registers enforced across archival and governance pipelines
    (aligned identically with `LegalInterpretationFibers` and P22 Section 2):
    - `O`: Ontological Encountered Reality (open lived social/physical reality; never totally closed by a kernel)
    - `R`: Relational-Formal Structure (models, grammars, equations, formal derivations)
    - `M`: Manifestational Record (archival traces, inscriptions, evidentiary logs) -/
inductive EpistemicRegister : Type where
  | O : EpistemicRegister
  | R : EpistemicRegister
  | M : EpistemicRegister
  deriving DecidableEq, Repr

/-- Bitemporal validity and archival inscription window separating world-valid
    time `[validFrom, validTo]` from transaction/recording time `recordedAt`. -/
structure BitemporalWindow where
  validFrom : Nat
  validTo : Option Nat
  recordedAt : Nat
  deriving DecidableEq, Repr

/-- Well-formedness predicate ensuring any finite `validTo` does not precede `validFrom`. -/
def BitemporalWindow.WellFormed (w : BitemporalWindow) : Prop :=
  match w.validTo with
  | none => True
  | some tEnd => w.validFrom ≤ tEnd

/-- Institutional/epistemic role of an actor issuing a record or proposal. -/
inductive StandingRole : Type where
  | humanSituatedJudge : StandingRole
  | institutionalRegistry : StandingRole
  | affectedCommunity : StandingRole
  | aiProposalEngine : StandingRole
  deriving DecidableEq, Repr

/-- Standing profile identifying an actor, jurisdiction, role, and binding authority flag. -/
structure StandingProfile where
  actorId : String
  jurisdiction : String
  role : StandingRole
  hasBindingAuthority : Bool
  deriving DecidableEq, Repr

/-- Two-stratum normative hierarchy separating durable constitutional guarantees
    (`stratumI_constitutional`) from sunset-bound contingent rules (`stratumII_contingent`). -/
inductive NormStratum : Type where
  | stratumI_constitutional : NormStratum
  | stratumII_contingent : NormStratum
  deriving DecidableEq, Repr

/-- Whether a normative stratum is eligible for legislative sunset expiration. -/
def NormStratum.subjectToSunset : NormStratum → Bool
  | .stratumI_constitutional => false
  | .stratumII_contingent => true

/-- **Constitutional Continuity Lemma:** Stratum I norms are structurally
    exempt from contingent legislative sunset expiration. -/
theorem stratumI_immune_to_sunset :
    NormStratum.stratumI_constitutional.subjectToSunset = false ∧
    NormStratum.stratumII_contingent.subjectToSunset = true := by
  decide

/-! ## 2. Dependently Indexed `SocialFact` Linked to `Noetarium.Kernel.Verdict` -/

/-- A dependently typed social fact indexed over concrete history `H`,
    relation complex `R`, and standing witness `J`, retaining explicit
    epistemic register, normative stratum, bitemporal window, provenance tag,
    verdict status, and kernel `UnderInterpretation` witness. -/
structure SocialFact {History : Type u} {RelationComplex : Type v} {Standing : Type w}
    (H : History) (R : RelationComplex) (J : Standing) where
  factId : String
  register : EpistemicRegister
  stratum : NormStratum
  window : BitemporalWindow
  provenance : InterpretationTag
  verdictStatus : Status
  contextPremise : Prop
  claim : Prop
  witness : UnderInterpretation contextPremise claim

/-- **Conditional Soundness of `SocialFact`:** discharging the explicit
    interpretive premise `contextPremise` yields the formal `claim` via
    `Noetarium.Kernel.underInterpretation_sound`. -/
theorem SocialFact.sound {History : Type u} {RelationComplex : Type v} {Standing : Type w}
    {H : History} {R : RelationComplex} {J : Standing}
    (sf : SocialFact H R J) (hCtx : sf.contextPremise) : sf.claim :=
  underInterpretation_sound sf.witness hCtx

/-! ## 3. Three-Register Anti-Reification Firewall (`O / R / M`) -/

/-- Record capturing whether a kernel claim in a given register asserts total
    formal closure (`kernelClosed = true`). -/
structure KernelClosureClaim where
  claimId : String
  register : EpistemicRegister
  grade : Grade
  kernelClosed : Bool
  deriving DecidableEq, Repr

/-- **Three-Register Firewall:** prohibits any Register `O` (open social
    reality) claim from asserting total kernel closure. -/
def ThreeRegisterFirewall (claims : List KernelClosureClaim) : Prop :=
  ∀ c : KernelClosureClaim, c ∈ claims →
    c.register = EpistemicRegister.O → c.kernelClosed = false

/-- Violation witness asserting total kernel closure over a Register `O` claim. -/
def ViolatesRegisterOFirewall (claims : List KernelClosureClaim) : Prop :=
  ∃ c : KernelClosureClaim, c ∈ claims ∧
    c.register = EpistemicRegister.O ∧ c.kernelClosed = true

/-- **Three-Register Anti-Reification Soundness Theorem:** a claim archive
    satisfies `ThreeRegisterFirewall` if and only if no entry asserts total
    kernel closure over Register `O`. -/
theorem threeRegisterFirewall_iff_no_reification (claims : List KernelClosureClaim) :
    ThreeRegisterFirewall claims ↔ ¬ ViolatesRegisterOFirewall claims := by
  constructor
  · intro hFw ⟨c, hMem, hReg, hClosed⟩
    have hFalse : c.kernelClosed = false := hFw c hMem hReg
    rw [hClosed] at hFalse
    exact Bool.noConfusion hFalse
  · intro hNoViol c hMem hReg
    cases hCl : c.kernelClosed with
    | false => rfl
    | true => exact False.elim (hNoViol ⟨c, hMem, hReg, hCl⟩)

/-- **Firewall Preservation Under Guarded Insertion:** adding a new claim
    preserves `ThreeRegisterFirewall` whenever Register `O` claims remain unclosed. -/
theorem threeRegisterFirewall_cons {claims : List KernelClosureClaim}
    {c : KernelClosureClaim}
    (hFw : ThreeRegisterFirewall claims)
    (hNew : c.register = EpistemicRegister.O → c.kernelClosed = false) :
    ThreeRegisterFirewall (c :: claims) := by
  intro x hx hReg
  cases hx with
  | head => exact hNew hReg
  | tail _ hTail => exact hFw x hTail hReg

/-- Predicate characterizing whether a cross-register bridge map `bridge` preserves
    `ThreeRegisterFirewall` on every firewall-compliant archive when appending bridged claims. -/
def FirewallPreservingBridge (bridge : KernelClosureClaim → KernelClosureClaim) : Prop :=
  ∀ (claims : List KernelClosureClaim) (c : KernelClosureClaim),
    ThreeRegisterFirewall claims → c ∈ claims →
    ThreeRegisterFirewall (bridge c :: claims)

/-- **Phase VI Strengthening (`threeRegister_non_collapse_bridge`):**
    Ties Registers `O` (Ontological Encountered Reality), `R` (Relational-Formal Structure),
    and `M` (Manifestational Record) explicitly (fixing Report J, P22-23):
    (1) *Distinctness & non-vacuous coexistence:* `O`, `R`, `M` are pairwise distinct, and
        there exists a `ThreeRegisterFirewall`-compliant multi-register archive containing
        simultaneously a kernel-closed formal claim in Register `R`, a manifestational record
        in Register `M`, and an open claim in Register `O`;
    (2) *Formal/archival non-collapse into `O`:* ANY cross-register map `promote` that maps
        a kernel-closed claim from Register `R` (formal derivation) or Register `M` (archival
        record) into Register `O` while retaining `kernelClosed = true` NECESSARILY VIOLATES
        `ThreeRegisterFirewall`;
    (3) *Mandatory closure stripping across the `R/M → O` boundary:* any
        `FirewallPreservingBridge` that projects a Register-`R` or Register-`M` claim into
        Register `O` MUST set `kernelClosed = false`. -/
theorem threeRegister_non_collapse_bridge :
    (EpistemicRegister.O ≠ EpistemicRegister.R ∧
     EpistemicRegister.O ≠ EpistemicRegister.M ∧
     EpistemicRegister.R ≠ EpistemicRegister.M) ∧
    (∃ (cR cM cO : KernelClosureClaim),
      cR.register = EpistemicRegister.R ∧ cR.kernelClosed = true ∧
      cM.register = EpistemicRegister.M ∧ cM.kernelClosed = true ∧
      cO.register = EpistemicRegister.O ∧ cO.kernelClosed = false ∧
      ThreeRegisterFirewall [cR, cM, cO]) ∧
    (∀ (claims : List KernelClosureClaim) (c : KernelClosureClaim)
        (promote : KernelClosureClaim → KernelClosureClaim),
      (c.register = EpistemicRegister.R ∨ c.register = EpistemicRegister.M) →
      c.kernelClosed = true →
      (promote c).register = EpistemicRegister.O →
      (promote c).kernelClosed = c.kernelClosed →
      ¬ ThreeRegisterFirewall (promote c :: claims)) ∧
    (∀ (bridge : KernelClosureClaim → KernelClosureClaim),
      FirewallPreservingBridge bridge →
      ∀ (c : KernelClosureClaim),
        (c.register = EpistemicRegister.R ∨ c.register = EpistemicRegister.M) →
        (bridge c).register = EpistemicRegister.O →
        (bridge c).kernelClosed = false) := by
  refine ⟨⟨by decide, by decide, by decide⟩, ?_, ?_, ?_⟩
  · refine ⟨⟨"formal_thm", .R, .A, true⟩, ⟨"archival_log", .M, .B, true⟩,
      ⟨"lived_reality", .O, .C, false⟩, rfl, rfl, rfl, rfl, rfl, rfl, ?_⟩
    intro x hx hRegO
    cases hx with
    | head => cases hRegO
    | tail _ h1 =>
      cases h1 with
      | head => cases hRegO
      | tail _ h2 =>
        cases h2 with
        | head => rfl
        | tail _ hNil => cases hNil
  · intro claims c promote _ hClosed hToO hKeep hFw
    have hFalse : (promote c).kernelClosed = false := hFw (promote c) (List.Mem.head claims) hToO
    rw [hKeep, hClosed] at hFalse
    exact Bool.noConfusion hFalse
  · intro bridge hPres c hRM hToO
    have hFwBase : ThreeRegisterFirewall [c] := by
      intro x hx hRegO
      cases hx with
      | head =>
        rcases hRM with hR | hM
        · rw [hR] at hRegO; cases hRegO
        · rw [hM] at hRegO; cases hRegO
      | tail _ hNil => cases hNil
    have hFwExt := hPres [c] c hFwBase (List.Mem.head [])
    exact hFwExt (bridge c) (List.Mem.head [c]) hToO

/-! ## 4. Defeasible Non-Monotonic Revision & Anti-Hindsight Cutoff Invariance -/

/-- One immutable revision layer stored in an append-only archival ledger. -/
structure RevisionLayer (Payload : Type u) where
  layerId : Nat
  recordedAt : Nat
  register : EpistemicRegister
  stratum : NormStratum
  supersedes : Option Nat
  payload : Payload
  deriving DecidableEq, Repr

/-- Append-only defeasible revision ledger storing ordered historical layers. -/
structure DefeasibleRevision (Payload : Type u) where
  layers : List (RevisionLayer Payload)
  deriving DecidableEq, Repr

/-- Append a new revision layer without mutating or deleting any prior layer. -/
def DefeasibleRevision.append {Payload : Type u}
    (rev : DefeasibleRevision Payload) (layer : RevisionLayer Payload) :
    DefeasibleRevision Payload :=
  { layers := rev.layers ++ [layer] }

/-- Append a finite batch of revision layers chronologically. -/
def DefeasibleRevision.appendBatch {Payload : Type u}
    (rev : DefeasibleRevision Payload) (extra : List (RevisionLayer Payload)) :
    DefeasibleRevision Payload :=
  { layers := rev.layers ++ extra }

/-- Filter layers recorded on or before transaction timestamp `cutoff`. -/
def filterBefore {Payload : Type u} (cutoff : Nat) :
    List (RevisionLayer Payload) → List (RevisionLayer Payload)
  | [] => []
  | x :: xs =>
      if x.recordedAt ≤ cutoff then x :: filterBefore cutoff xs
      else filterBefore cutoff xs

/-- Archival view of a `DefeasibleRevision` visible as of transaction time `cutoff`. -/
def DefeasibleRevision.asOfCutoff {Payload : Type u}
    (rev : DefeasibleRevision Payload) (cutoff : Nat) : List (RevisionLayer Payload) :=
  filterBefore cutoff rev.layers

/-- Active (most recently recorded) payload in a revision list, if non-empty. -/
def latestPayload {Payload : Type u} : List (RevisionLayer Payload) → Option Payload
  | [] => none
  | [x] => some x.payload
  | _ :: y :: rest => latestPayload (y :: rest)

private theorem mem_append_left_list {α : Type u} {x : α} (xs ys : List α) (hx : x ∈ xs) :
    x ∈ xs ++ ys := by
  induction xs with
  | nil => cases hx
  | cons a rest ih =>
    cases hx with
    | head => exact List.Mem.head _
    | tail _ hTail => exact List.Mem.tail a (ih hTail)

private theorem filterBefore_append {Payload : Type u} (cutoff : Nat)
    (xs ys : List (RevisionLayer Payload)) :
    filterBefore cutoff (xs ++ ys) = filterBefore cutoff xs ++ filterBefore cutoff ys := by
  induction xs with
  | nil => rfl
  | cons x rest ih =>
    simp only [List.cons_append, filterBefore]
    by_cases h : x.recordedAt ≤ cutoff
    · rw [ite_eq_left h, ite_eq_left h, ih]
      rfl
    · rw [ite_eq_right h, ite_eq_right h, ih]

private theorem filterBefore_all_future {Payload : Type u} (cutoff : Nat)
    (extra : List (RevisionLayer Payload))
    (hFuture : ∀ e : RevisionLayer Payload, e ∈ extra → cutoff < e.recordedAt) :
    filterBefore cutoff extra = [] := by
  induction extra with
  | nil => rfl
  | cons e rest ih =>
    unfold filterBefore
    have hGt : cutoff < e.recordedAt := hFuture e (List.Mem.head rest)
    have hNotLe : ¬ (e.recordedAt ≤ cutoff) := by omega
    rw [ite_eq_right hNotLe]
    exact ih (fun x hx => hFuture x (List.Mem.tail e hx))

/-- **Non-Monotonic Revision Non-Erasure Theorem (Historical Layer Recoverability):**
    appending a superseding revision layer NEVER erases any prior historical
    layer from the archival ledger. -/
theorem revision_non_erasure {Payload : Type u}
    (rev : DefeasibleRevision Payload) (newLayer : RevisionLayer Payload)
    (old : RevisionLayer Payload) (hIn : old ∈ rev.layers) :
    old ∈ (rev.append newLayer).layers :=
  mem_append_left_list rev.layers [newLayer] hIn

/-- **Anti-Hindsight Cutoff Invariance (Single Revision):** appending a later
    revision recorded strictly after `cutoff` leaves the historical snapshot
    `asOfCutoff` at `cutoff` identically unchanged. -/
theorem anti_hindsight_cutoff_invariance {Payload : Type u}
    (rev : DefeasibleRevision Payload) (cutoff : Nat)
    (newLayer : RevisionLayer Payload) (hFuture : cutoff < newLayer.recordedAt) :
    (rev.append newLayer).asOfCutoff cutoff = rev.asOfCutoff cutoff := by
  unfold DefeasibleRevision.asOfCutoff DefeasibleRevision.append
  rw [filterBefore_append]
  have hEmpty : filterBefore cutoff [newLayer] = [] := by
    apply filterBefore_all_future cutoff [newLayer]
    intro e he
    cases he with
    | head => exact hFuture
    | tail _ hNil => cases hNil
  rw [hEmpty]
  exact List.append_nil _

/-- **Anti-Hindsight Cutoff Invariance (Arbitrary Future Batch):** appending any
    batch of future revisions (`cutoff < recordedAt`) leaves `asOfCutoff cutoff`
    identically unchanged. -/
theorem anti_hindsight_batch_invariance {Payload : Type u}
    (rev : DefeasibleRevision Payload) (cutoff : Nat)
    (future : List (RevisionLayer Payload))
    (hFuture : ∀ e : RevisionLayer Payload, e ∈ future → cutoff < e.recordedAt) :
    (rev.appendBatch future).asOfCutoff cutoff = rev.asOfCutoff cutoff := by
  unfold DefeasibleRevision.asOfCutoff DefeasibleRevision.appendBatch
  rw [filterBefore_append, filterBefore_all_future cutoff future hFuture]
  exact List.append_nil _

/-- **Non-Monotonic Defeasibility with Non-Erasure Witness:** a later revision
    flips the active reading (`true → false`) while preserving the original
    layer in full history and leaving the pre-revision cutoff snapshot unchanged. -/
theorem defeasible_revision_nonmonotonic_witness :
    let l0 : RevisionLayer Bool :=
      { layerId := 0, recordedAt := 10, register := .R,
        stratum := .stratumII_contingent, supersedes := none, payload := true }
    let l1 : RevisionLayer Bool :=
      { layerId := 1, recordedAt := 20, register := .R,
        stratum := .stratumII_contingent, supersedes := some 0, payload := false }
    let r0 : DefeasibleRevision Bool := { layers := [l0] }
    let r1 : DefeasibleRevision Bool := r0.append l1
    latestPayload r0.layers = some true ∧
    latestPayload r1.layers = some false ∧
    l0 ∈ r1.layers ∧
    r1.asOfCutoff 15 = r0.asOfCutoff 15 := by
  refine ⟨rfl, rfl, List.Mem.head _, ?_⟩
  exact anti_hindsight_cutoff_invariance _ 15 _ (by decide)

/-! ## 5. Situated-Judge Non-Delegation Gate -/

/-- Disposition authority emitted by `SituatedJudgeGate`. -/
inductive DispositionAuthority : Type where
  | advisoryOnly : DispositionAuthority
  | bindingVerdict : DispositionAuthority
  deriving DecidableEq, Repr

/-- Adjudication proposal bundling provenance metadata, standing, and status. -/
structure AdjudicationProposal where
  proposalId : String
  provenance : InterpretationTag
  standing : StandingProfile
  proposedStatus : Status
  deriving DecidableEq, Repr

/-- **Situated-Judge Gate:** clamps any `Grade.C` provenance OR any actor
    lacking authorized `humanSituatedJudge` standing strictly to `advisoryOnly`. -/
def SituatedJudgeGate (p : AdjudicationProposal) : DispositionAuthority :=
  if p.provenance.grade = Grade.C then
    DispositionAuthority.advisoryOnly
  else if p.standing.role = StandingRole.humanSituatedJudge ∧
          p.standing.hasBindingAuthority = true then
    DispositionAuthority.bindingVerdict
  else
    DispositionAuthority.advisoryOnly

/-- Predicate stating that a proposal clears `SituatedJudgeGate` as binding. -/
def IsBindingVerdict (p : AdjudicationProposal) : Prop :=
  SituatedJudgeGate p = DispositionAuthority.bindingVerdict

/-- **Situated-Judge Non-Delegation Theorem (Grade-C Clamp):** no `Grade.C`
    proposal (model or unverified proposal) EVER satisfies `IsBindingVerdict`,
    regardless of its standing metadata. -/
theorem gradeC_never_binding (p : AdjudicationProposal)
    (hC : p.provenance.grade = Grade.C) :
    ¬ IsBindingVerdict p := by
  unfold IsBindingVerdict SituatedJudgeGate
  rw [ite_eq_left hC]
  intro hEq
  exact DispositionAuthority.noConfusion hEq

/-- **AI Non-Delegation Theorem:** no proposal issued by an `aiProposalEngine`
    standing profile EVER satisfies `IsBindingVerdict`, regardless of grade. -/
theorem ai_engine_never_binding (p : AdjudicationProposal)
    (hAI : p.standing.role = StandingRole.aiProposalEngine) :
    ¬ IsBindingVerdict p := by
  unfold IsBindingVerdict SituatedJudgeGate
  by_cases hC : p.provenance.grade = Grade.C
  · rw [ite_eq_left hC]
    intro hEq
    exact DispositionAuthority.noConfusion hEq
  · rw [ite_eq_right hC]
    have hNotJudge :
        ¬ (p.standing.role = StandingRole.humanSituatedJudge ∧
           p.standing.hasBindingAuthority = true) := by
      intro hPair
      rw [hAI] at hPair
      exact StandingRole.noConfusion hPair.1
    rw [ite_eq_right hNotJudge]
    intro hEq
    exact DispositionAuthority.noConfusion hEq

/-- **Binding Authority Characterization:** any proposal achieving
    `IsBindingVerdict` MUST carry non-`C` provenance AND authorized
    `humanSituatedJudge` standing. -/
theorem binding_verdict_requires_human_judge (p : AdjudicationProposal)
    (hBind : IsBindingVerdict p) :
    p.provenance.grade ≠ Grade.C ∧
    p.standing.role = StandingRole.humanSituatedJudge ∧
    p.standing.hasBindingAuthority = true := by
  unfold IsBindingVerdict SituatedJudgeGate at hBind
  by_cases hC : p.provenance.grade = Grade.C
  · rw [ite_eq_left hC] at hBind
    exact False.elim (DispositionAuthority.noConfusion hBind)
  · rw [ite_eq_right hC] at hBind
    by_cases hJ :
        p.standing.role = StandingRole.humanSituatedJudge ∧
        p.standing.hasBindingAuthority = true
    · exact ⟨hC, hJ.1, hJ.2⟩
    · rw [ite_eq_right hJ] at hBind
      exact False.elim (DispositionAuthority.noConfusion hBind)

end Noetarium.Social
