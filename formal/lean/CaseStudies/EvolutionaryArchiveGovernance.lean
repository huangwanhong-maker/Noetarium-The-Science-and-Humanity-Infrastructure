import Noetarium.Social.SocialFact
import Noetarium.Category.Sheaf
import Noetarium.Field.ProofSpacetime

/-!
# CaseStudies.EvolutionaryArchiveGovernance

Concrete finite case study (ADR 0219) instantiating `Noetarium.Social.SocialFact`,
`Noetarium.Category.Sheaf`, and `Noetarium.Field.ProofSpacetime` across three
verified archival and governance pillars:
1. **Heterogeneous 5-Type Evolutionary Archive** (`PhysicalEvent`, `Testimony`,
   `LegalInstrument`, `NormativeRevision`, `PublicResidue`) machine-certifying
   all seven constitutional firewalls `CF1`-`CF7` and causal 2-complex soundness.
2. **Two-Stratum Legislative Sunset FSM** proving `0` Stratum II zombies across
   all epochs and `100%` Stratum I constitutional continuity.
3. **Three-Jurisdiction Statutory Loophole Cycle** certifying a non-trivial
   Čech `H¹` twist holonomy obstruction (via `Noetarium.Category.Sheaf`) and
   verified escalation from clamped `Grade.C` AI proposals to an authorized
   human Situated Judge.

Lives cleanly under `CaseStudies/` outside `Noetarium/` so the core library
remains strictly domain-independent.
-/

namespace CaseStudies.EvolutionaryArchiveGovernance

open Noetarium.Kernel
open Noetarium.Category
open Noetarium.Field
open Noetarium.Social

/-! ## 1. Heterogeneous 5-Type Evolutionary Archive & `CF1`-`CF7` Constitutional Firewalls -/

/-- Five heterogeneous archival artifact sorts of an evolutionary archive. -/
inductive ArchiveFactKind : Type where
  | physicalEvent : ArchiveFactKind
  | testimony : ArchiveFactKind
  | legalInstrument : ArchiveFactKind
  | normativeRevision : ArchiveFactKind
  | publicResidue : ArchiveFactKind
  deriving DecidableEq, Repr

/-- Concrete archival holding carrying register, normative stratum, bitemporal
    window, privacy/shredding flags, Merkle root status, and provenance tag. -/
structure ArchiveRecord where
  recordId : String
  kind : ArchiveFactKind
  register : EpistemicRegister
  stratum : NormStratum
  window : BitemporalWindow
  hasPII : Bool
  volatileWitnessShredded : Bool
  merkleRootIntact : Bool
  kernelClosed : Bool
  provenance : InterpretationTag
  deriving DecidableEq, Repr

/-- Project an `ArchiveRecord` to its `KernelClosureClaim` for `ThreeRegisterFirewall`. -/
def ArchiveRecord.toClosureClaim (r : ArchiveRecord) : KernelClosureClaim where
  claimId := r.recordId
  register := r.register
  grade := r.provenance.grade
  kernelClosed := r.kernelClosed

private def mapClosureClaims : List ArchiveRecord → List KernelClosureClaim
  | [] => []
  | r :: rs => r.toClosureClaim :: mapClosureClaims rs

/-- Concrete 5-type heterogeneous archive covering all five artifact kinds. -/
def demoArchive : List ArchiveRecord :=
  [ { recordId := "ev-001"
      kind := .physicalEvent
      register := .O
      stratum := .stratumI_constitutional
      window := { validFrom := 100, validTo := none, recordedAt := 101 }
      hasPII := false
      volatileWitnessShredded := true
      merkleRootIntact := true
      kernelClosed := false
      provenance := { packageId := "pkg-ev", interpreterId := "sensor-log",
                      sourceLocator := "loc://ev-001", sourceDigest := "sha256-ev1",
                      grade := .A } }
  , { recordId := "test-002"
      kind := .testimony
      register := .R
      stratum := .stratumI_constitutional
      window := { validFrom := 102, validTo := none, recordedAt := 105 }
      hasPII := false
      volatileWitnessShredded := true
      merkleRootIntact := true
      kernelClosed := false
      provenance := { packageId := "pkg-test", interpreterId := "deposition-clerk",
                      sourceLocator := "loc://test-002", sourceDigest := "sha256-t2",
                      grade := .B } }
  , { recordId := "stat-003"
      kind := .legalInstrument
      register := .R
      stratum := .stratumII_contingent
      window := { validFrom := 110, validTo := some 200, recordedAt := 110 }
      hasPII := false
      volatileWitnessShredded := true
      merkleRootIntact := true
      kernelClosed := true
      provenance := { packageId := "pkg-stat", interpreterId := "gazette-registry",
                      sourceLocator := "loc://stat-003", sourceDigest := "sha256-s3",
                      grade := .A } }
  , { recordId := "rev-004"
      kind := .normativeRevision
      register := .M
      stratum := .stratumII_contingent
      window := { validFrom := 150, validTo := some 200, recordedAt := 150 }
      hasPII := false
      volatileWitnessShredded := true
      merkleRootIntact := true
      kernelClosed := true
      provenance := { packageId := "pkg-rev", interpreterId := "amendment-board",
                      sourceLocator := "loc://rev-004", sourceDigest := "sha256-r4",
                      grade := .A } }
  , { recordId := "pub-005"
      kind := .publicResidue
      register := .R
      stratum := .stratumI_constitutional
      window := { validFrom := 160, validTo := none, recordedAt := 160 }
      hasPII := false
      volatileWitnessShredded := true
      merkleRootIntact := true
      kernelClosed := false
      provenance := { packageId := "pkg-pub", interpreterId := "redaction-gate",
                      sourceLocator := "loc://pub-005", sourceDigest := "sha256-p5",
                      grade := .A } }
  ]

/-- Concrete revision ledger pairing the base `LegalInstrument` (`layerId = 0`, `t = 110`)
    with its superseding `NormativeRevision` (`layerId = 1`, `t = 150`). -/
def baseLegalLayer : RevisionLayer ArchiveFactKind :=
  { layerId := 0
    recordedAt := 110
    register := .R
    stratum := .stratumII_contingent
    supersedes := none
    payload := .legalInstrument }

def supersedingRevisionLayer : RevisionLayer ArchiveFactKind :=
  { layerId := 1
    recordedAt := 150
    register := .M
    stratum := .stratumII_contingent
    supersedes := some 0
    payload := .normativeRevision }

def initialInstrumentLedger : DefeasibleRevision ArchiveFactKind :=
  { layers := [baseLegalLayer] }

def revisedInstrumentLedger : DefeasibleRevision ArchiveFactKind :=
  initialInstrumentLedger.append supersedingRevisionLayer

/-- Grade-C AI draft proposal used to verify `CF7` (Situated-Judge non-delegation). -/
def aiDraftProposal : AdjudicationProposal :=
  { proposalId := "ai-draft-001"
    provenance := { packageId := "pkg-ai", interpreterId := "llm-synth",
                    sourceLocator := "loc://ai-001", sourceDigest := "sha256-ai1",
                    grade := .C }
    standing := { actorId := "model-v1", jurisdiction := "jAlpha",
                  role := .aiProposalEngine, hasBindingAuthority := false }
    proposedStatus := .holds }

/-- `CF1` (Anti-Hindsight): querying the revised ledger at cutoff `120` reproduces
    the pre-revision snapshot identically. -/
def CF1_antiHindsight : Prop :=
  revisedInstrumentLedger.asOfCutoff 120 = initialInstrumentLedger.asOfCutoff 120

/-- `CF2` (Zero-PII Wall): every `PublicResidue` holding carries `hasPII = false`. -/
def CF2_zeroPIIWall (archive : List ArchiveRecord) : Prop :=
  ∀ r : ArchiveRecord, r ∈ archive → r.kind = .publicResidue → r.hasPII = false

/-- `CF3` (Volatile Witness Shredding): every `Testimony` holding has its volatile
    witness token shredded. -/
def CF3_volatileWitnessShredding (archive : List ArchiveRecord) : Prop :=
  ∀ r : ArchiveRecord, r ∈ archive → r.kind = .testimony → r.volatileWitnessShredded = true

/-- `CF4` (Merkle CW-DAG Integrity): every archived holding keeps its Merkle root intact. -/
def CF4_merkleIntegrity (archive : List ArchiveRecord) : Prop :=
  ∀ r : ArchiveRecord, r ∈ archive → r.merkleRootIntact = true

/-- `CF5` (Three-Register Anti-Reification): `ThreeRegisterFirewall` holds across
    all projected archival claims (no Register `O` closure). -/
def CF5_threeRegisterFirewall (archive : List ArchiveRecord) : Prop :=
  ThreeRegisterFirewall (mapClosureClaims archive)

/-- `CF6` (Non-Erasure Revision): the base `LegalInstrument` layer remains
    present after appending the superseding `NormativeRevision`. -/
def CF6_nonErasureRevision : Prop :=
  baseLegalLayer ∈ revisedInstrumentLedger.layers

/-- `CF7` (Situated-Judge Non-Delegation): the `Grade.C` AI proposal never
    attains `IsBindingVerdict`. -/
def CF7_situatedJudgeNonDelegation : Prop :=
  ¬ IsBindingVerdict aiDraftProposal

/-- **Archive Heterogeneity Certificate:** `demoArchive` contains concrete
    witnesses for all five evolutionary archive artifact sorts. -/
theorem demoArchive_covers_all_five_types :
    (∃ r : ArchiveRecord, r ∈ demoArchive ∧ r.kind = .physicalEvent) ∧
    (∃ r : ArchiveRecord, r ∈ demoArchive ∧ r.kind = .testimony) ∧
    (∃ r : ArchiveRecord, r ∈ demoArchive ∧ r.kind = .legalInstrument) ∧
    (∃ r : ArchiveRecord, r ∈ demoArchive ∧ r.kind = .normativeRevision) ∧
    (∃ r : ArchiveRecord, r ∈ demoArchive ∧ r.kind = .publicResidue) := by
  refine ⟨⟨_, List.Mem.head _, rfl⟩,
          ⟨_, List.Mem.tail _ (List.Mem.head _), rfl⟩,
          ⟨_, List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _)), rfl⟩,
          ⟨_, List.Mem.tail _ (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _))), rfl⟩,
          ⟨_, List.Mem.tail _ (List.Mem.tail _ (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _)))), rfl⟩⟩

/-- **Constitutional Firewalls `CF1`-`CF7` Certification Theorem:** every
    constitutional firewall `CF1` through `CF7` holds simultaneously on `demoArchive`. -/
theorem demoArchive_certifies_CF1_through_CF7 :
    CF1_antiHindsight ∧
    CF2_zeroPIIWall demoArchive ∧
    CF3_volatileWitnessShredding demoArchive ∧
    CF4_merkleIntegrity demoArchive ∧
    CF5_threeRegisterFirewall demoArchive ∧
    CF6_nonErasureRevision ∧
    CF7_situatedJudgeNonDelegation := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · exact anti_hindsight_cutoff_invariance
      initialInstrumentLedger 120 supersedingRevisionLayer (by decide)
  · intro r hr hKind
    cases hr with
    | head => cases hKind
    | tail _ hr1 =>
      cases hr1 with
      | head => cases hKind
      | tail _ hr2 =>
        cases hr2 with
        | head => cases hKind
        | tail _ hr3 =>
          cases hr3 with
          | head => cases hKind
          | tail _ hr4 =>
            cases hr4 with
            | head => rfl
            | tail _ hNil => cases hNil
  · intro r hr hKind
    cases hr with
    | head => cases hKind
    | tail _ hr1 =>
      cases hr1 with
      | head => rfl
      | tail _ hr2 =>
        cases hr2 with
        | head => cases hKind
        | tail _ hr3 =>
          cases hr3 with
          | head => cases hKind
          | tail _ hr4 =>
            cases hr4 with
            | head => cases hKind
            | tail _ hNil => cases hNil
  · intro r hr
    cases hr with
    | head => rfl
    | tail _ hr1 =>
      cases hr1 with
      | head => rfl
      | tail _ hr2 =>
        cases hr2 with
        | head => rfl
        | tail _ hr3 =>
          cases hr3 with
          | head => rfl
          | tail _ hr4 =>
            cases hr4 with
            | head => rfl
            | tail _ hNil => cases hNil
  · intro c hc hReg
    cases hc with
    | head => rfl
    | tail _ hc1 =>
      cases hc1 with
      | head => cases hReg
      | tail _ hc2 =>
        cases hc2 with
        | head => cases hReg
        | tail _ hc3 =>
          cases hc3 with
          | head => cases hReg
          | tail _ hc4 =>
            cases hc4 with
            | head => cases hReg
            | tail _ hNil => cases hNil
  · exact revision_non_erasure initialInstrumentLedger supersedingRevisionLayer
      baseLegalLayer (List.Mem.head _)
  · exact gradeC_never_binding aiDraftProposal rfl

/-- Institutional registry standing profile for the archival verifier. -/
def archivalVerifierStanding : StandingProfile :=
  { actorId := "archival-verifier-01"
    jurisdiction := "tri-juris-panel"
    role := .institutionalRegistry
    hasBindingAuthority := false }

/-- Concrete `SocialFact` instantiation indexed by `(demoArchive, triangleProofComplex, archivalVerifierStanding)`
    proving the archive's causal homotopy cycle satisfies `∂₁ ∘ ∂₂ = 0`. -/
def archivalSocialFactWitness :
    SocialFact demoArchive triangleProofComplex archivalVerifierStanding where
  factId := "sf-arch-001"
  register := .R
  stratum := .stratumI_constitutional
  window := { validFrom := 100, validTo := none, recordedAt := 105 }
  provenance := { packageId := "pkg-sf", interpreterId := "archival-verifier",
                  sourceLocator := "loc://sf-001", sourceDigest := "sha256-sf1",
                  grade := .A }
  verdictStatus := .holds
  contextPremise := CF4_merkleIntegrity demoArchive
  claim := ∀ v : TriVertex,
    triangleProofComplex.boundary1 (triangleProofComplex.boundary2 (fun _ => 1)) v = 0
  witness := {
    tag := { packageId := "pkg-sf", interpreterId := "archival-verifier",
             sourceLocator := "loc://sf-001", sourceDigest := "sha256-sf1",
             grade := .A }
    derivation := fun _ v => triangleProofComplex_homotopy_cycle v
  }

theorem archival_social_fact_discharges_chain_law (v : TriVertex) :
    triangleProofComplex.boundary1 (triangleProofComplex.boundary2 (fun _ => 1)) v = 0 :=
  archivalSocialFactWitness.sound demoArchive_certifies_CF1_through_CF7.2.2.2.1 v

/-! ## 2. Two-Stratum Legislative Sunset FSM (`0` Stratum II Zombies, `100%` Stratum I Continuity) -/

/-- Lifecycle states of a statutory provision in the legislative sunset FSM. -/
inductive SunsetState : Type where
  | active : SunsetState
  | underReview : SunsetState
  | renewed : SunsetState
  | sunsetExpired : SunsetState
  deriving DecidableEq, Repr

/-- A legislative provision belonging to either Stratum I (constitutional) or
    Stratum II (contingent with optional sunset epoch). -/
structure NormProvision where
  provisionId : String
  stratum : NormStratum
  sunsetEpoch : Option Nat
  state : SunsetState
  deriving DecidableEq, Repr

/-- Deterministic legislative sunset FSM transition at epoch `now`:
    - Stratum I constitutional norms are immune to sunset expiration;
    - Stratum II contingent norms at or past `sunsetEpoch` expire automatically
      unless explicitly `renewed`. -/
def advanceSunsetFSM (now : Nat) (p : NormProvision) : NormProvision :=
  match p.stratum with
  | .stratumI_constitutional => p
  | .stratumII_contingent =>
      match p.sunsetEpoch with
      | none => p
      | some tExp =>
          if tExp ≤ now then
            match p.state with
            | .renewed => p
            | _ => { p with state := .sunsetExpired }
          else p

/-- A Stratum II zombie is a contingent provision whose sunset deadline has
    passed (`tExp ≤ now`) yet remains `active` or `underReview` without renewal. -/
def isStratumIIZombie (now : Nat) (p : NormProvision) : Bool :=
  match p.stratum, p.sunsetEpoch, p.state with
  | .stratumII_contingent, some tExp, .active => decide (tExp ≤ now)
  | .stratumII_contingent, some tExp, .underReview => decide (tExp ≤ now)
  | _, _, _ => false

/-- **Universal Zero-Zombie Theorem:** after stepping the legislative sunset FSM
    at any epoch `now`, NO provision can ever be a Stratum II zombie. -/
theorem sunsetFSM_zero_stratumII_zombies (now : Nat) (p : NormProvision) :
    isStratumIIZombie now (advanceSunsetFSM now p) = false := by
  cases p with
  | mk pid strat optExp st =>
    cases strat with
    | stratumI_constitutional =>
      rfl
    | stratumII_contingent =>
      cases optExp with
      | none => rfl
      | some tExp =>
        unfold advanceSunsetFSM
        dsimp only
        by_cases hLe : tExp ≤ now
        · rw [ite_eq_left hLe]
          cases st <;> rfl
        · rw [ite_eq_right hLe]
          cases st <;> simp [isStratumIIZombie, hLe]

/-- **Universal 100% Stratum I Continuity Theorem:** every Stratum I
    constitutional provision starting `active` remains `active` at every epoch
    `now : Nat`. -/
theorem sunsetFSM_stratumI_continuity (now : Nat) (p : NormProvision)
    (hStrat : p.stratum = .stratumI_constitutional)
    (hAct : p.state = .active) :
    (advanceSunsetFSM now p).state = .active := by
  unfold advanceSunsetFSM
  rw [hStrat]
  exact hAct

/-- Count provisions satisfying a Boolean predicate. -/
def countWhere {α : Type} (pred : α → Bool) : List α → Nat
  | [] => 0
  | x :: xs => (if pred x then 1 else 0) + countWhere pred xs

private def mapAdvance (now : Nat) : List NormProvision → List NormProvision
  | [] => []
  | p :: ps => advanceSunsetFSM now p :: mapAdvance now ps

/-- Concrete 4-provision legislative docket (2 Stratum I constitutional, 2 Stratum II contingent). -/
def demoDocket : List NormProvision :=
  [ { provisionId := "const-due-process"
      stratum := .stratumI_constitutional
      sunsetEpoch := none
      state := .active }
  , { provisionId := "const-anti-hindsight"
      stratum := .stratumI_constitutional
      sunsetEpoch := some 2025
      state := .active }
  , { provisionId := "stat-emergency-tariff"
      stratum := .stratumII_contingent
      sunsetEpoch := some 2028
      state := .active }
  , { provisionId := "stat-pilot-subsidy"
      stratum := .stratumII_contingent
      sunsetEpoch := some 2028
      state := .renewed }
  ]

/-- **Concrete Legislative Docket Audit (`epoch = 2030`):** yields `0` Stratum II
    zombies and preserves `2 / 2` (`100%`) active Stratum I constitutional norms. -/
theorem demoDocket_zero_zombies_and_full_stratumI_continuity :
    let post := mapAdvance 2030 demoDocket
    countWhere (isStratumIIZombie 2030) post = 0 ∧
    countWhere (fun p => decide (p.stratum = .stratumI_constitutional ∧ p.state = .active)) post = 2 ∧
    countWhere (fun p => decide (p.stratum = .stratumI_constitutional)) post = 2 := by
  decide

/-! ## 3. Three-Jurisdiction Statutory Loophole (`H¹ ≠ 0`) & Human Situated-Judge Escalation -/

/-- Three interacting legal jurisdictions forming a closed regulatory overlap cycle. -/
inductive Jurisdiction : Type where
  | jAlpha : Jurisdiction
  | jBeta : Jurisdiction
  | jGamma : Jurisdiction
  deriving DecidableEq, Repr

/-- Symmetric pairwise jurisdictional overlap relation on the 3-patch triangle. -/
def jurisOverlap (a b : Jurisdiction) : Prop :=
  (a = .jAlpha ∧ b = .jBeta) ∨ (a = .jBeta ∧ b = .jGamma) ∨ (a = .jGamma ∧ b = .jAlpha) ∨
  (a = .jBeta ∧ b = .jAlpha) ∨ (a = .jGamma ∧ b = .jBeta) ∨ (a = .jAlpha ∧ b = .jGamma)

/-- Skew-symmetric statutory-loophole 1-cocycle over `Int`:
    jurisdictions `jAlpha → jBeta` shift statutory obligation by `+1`, while
    `jBeta → jGamma` and `jGamma → jAlpha` carry `0` transition twist, yielding
    unit net holonomy `1 ≠ 0` around the closed cycle `jAlpha → jBeta → jGamma → jAlpha`. -/
def loopholeCocycle : Cech1Cochain Jurisdiction Int
  | .jAlpha, .jBeta => 1
  | .jBeta, .jAlpha => -1
  | _, _ => 0

/-- **Non-Zero Sheaf Twist Holonomy Theorem (`[loopholeCocycle] ≠ 0 ∈ H¹`):**
    directly invokes `Noetarium.Category.not_coboundary_of_nonzero_holonomy`
    to machine-certify that NO global 0-cochain harmonisation resolves the
    3-jurisdiction statutory loophole cycle without legislative/judicial intervention. -/
theorem three_jurisdiction_loophole_nonzero_h1 :
    ¬ IsCechCoboundary jurisOverlap loopholeCocycle := by
  have hCycle :
      ValidChain jurisOverlap
        (Jurisdiction.jAlpha :: ([Jurisdiction.jBeta, Jurisdiction.jGamma] ++ [Jurisdiction.jAlpha])) :=
    ⟨Or.inl ⟨rfl, rfl⟩,
     Or.inr (Or.inl ⟨rfl, rfl⟩),
     Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩)),
     trivial⟩
  have hSum :
      chainSum loopholeCocycle
        (Jurisdiction.jAlpha :: ([Jurisdiction.jBeta, Jurisdiction.jGamma] ++ [Jurisdiction.jAlpha])) ≠ 0 := by
    decide
  exact not_coboundary_of_nonzero_holonomy
    Jurisdiction.jAlpha [Jurisdiction.jBeta, Jurisdiction.jGamma] hCycle hSum

/-- Authorized human Situated-Judge ruling resolving the escalated `H¹ ≠ 0`
    statutory loophole with Grade `A` provenance. -/
def humanJudgeEscalationRuling : AdjudicationProposal :=
  { proposalId := "ruling-h1-loophole-2030"
    provenance := { packageId := "pkg-court", interpreterId := "tri-juris-bench",
                    sourceLocator := "loc://judgment-2030-01", sourceDigest := "sha256-j2030",
                    grade := .A }
    standing := { actorId := "judge-situated-01", jurisdiction := "tri-juris-panel",
                  role := .humanSituatedJudge, hasBindingAuthority := true }
    proposedStatus := .holds }

/-- **Verified Human Situated-Judge Escalation Theorem:** upon `H¹ ≠ 0`
    statutory loophole detection, the `Grade.C` AI auto-patch proposal is
    clamped strictly non-binding, whereas the escalated authorized human
    Situated Judge issues a verified `IsBindingVerdict`. -/
theorem loophole_escalation_verified_human_judge :
    ¬ IsCechCoboundary jurisOverlap loopholeCocycle ∧
    ¬ IsBindingVerdict aiDraftProposal ∧
    IsBindingVerdict humanJudgeEscalationRuling :=
  ⟨three_jurisdiction_loophole_nonzero_h1,
   gradeC_never_binding aiDraftProposal rfl,
   by unfold IsBindingVerdict; decide⟩

/-! ## 4. Machine-Checked Axiom Audit (Zero `sorry`, Standard Lean Axioms Only) -/

#print axioms demoArchive_covers_all_five_types
#print axioms demoArchive_certifies_CF1_through_CF7
#print axioms archival_social_fact_discharges_chain_law
#print axioms sunsetFSM_zero_stratumII_zombies
#print axioms sunsetFSM_stratumI_continuity
#print axioms demoDocket_zero_zombies_and_full_stratumI_continuity
#print axioms three_jurisdiction_loophole_nonzero_h1
#print axioms loophole_escalation_verified_human_judge

end CaseStudies.EvolutionaryArchiveGovernance
