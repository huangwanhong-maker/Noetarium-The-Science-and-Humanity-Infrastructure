# Treaties

*Module `legislation::treaties` (`domains/legislation/treaties`).* Pure header-only C++20 formalisation of international treaty interpretation and multilingual authentication, anchored on the United Nations Convention on the Law of the Sea (UNCLOS 1982) Article 121(3) read under the Vienna Convention on the Law of Treaties (VCLT 1969) Articles 31–33.

## 1. What the Module Verifies

- **Sources and Custom (`law::sources`):** verifies treaty bindingness (VCLT Article 34) and customary subsequent-practice identification with persistent objectors.
- **Normative Subsumption (`law::norms` and `apodeixis::interpretation`):** classifies maritime feature profiles (`barren_reef`, `artisanal_islet`, `reclaimed_outpost`, `inhabited_island`) as `clear`, `arguable`, or `untenable`, paired with 4-valued `hermeneia::kernel::SupportStatus`.
- **Rival Auditable Packages (`hermeneia::kernel`):** encodes the 2016 Annex VII Arbitral Tribunal reading, the strict textual disjunctive reading, and the subsequent state-practice reading as SHA-256-sealed 7-component `InterpretationPackage`s keeping institutional `AdoptionRecord` strictly separate from submission.
- **Multilingual Grothendieck Site and Čech Obstructions (`hermeneia::reasoner::QualitativeSheafReasoner`):** verifies unique local-to-global gluing over authentic EN/FR/ZH texts on consensus cases (`inhabited_island`), exact `overlap_mismatch` halting on contested cases (`artisanal_islet`), and non-trivial 4-forum abelian Čech $\check{H}^1$ holonomy cycles.
- **Procedural Record Preservation (`hermeneia::reasoner::RelationalProceduralReasoner`):** certifies noncommutativity between baseline morphological survey and artificial reclamation, coarse-registry update-commutation obstruction, exact 3-class coarsest stable refinement ($H/{\sim}$), and the 3-of-4 joint realisable archive eliminating spurious cross-combinations.
- **Epistemic Procedural Justice (`hermeneia::reasoner::DynamicalAttractorReasoner`):** contrasts deliberation trajectories showing both arrival-order bifurcation and stakeholder voice silencing (`voice_artisanal_fishers`) even when two proceedings reach the same terminal ruling (`rock_no_eez`).
- **Lean 4 Obligation Export (`hermeneia::lean_bridge`):** emits machine-checkable Lean 4 proof obligations tied to the package's SHA-256 fixity digest.

## 2. Checks

Run from the repository root:

```bash
node domains/legislation/tests/run-tests.mjs
```
