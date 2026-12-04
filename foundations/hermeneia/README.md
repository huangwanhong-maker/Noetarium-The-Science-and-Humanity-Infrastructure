# hermeneia: Space-Agnostic Semantic Spaces and Contextual Semantic Reasoning

*Status: draft (2026-11-29; [ADR 0185](../../development/decisions/0185-lean-categorical-verification-and-hermeneia.md)).* `hermeneia` (*ἑρμηνεία*, interpretation) is Noetarium's foundation for semantic spaces, contextual syntax-tree semantic reasoning, and auditable interpretation packages. It is header-only C++20, strictly pure, and MIT-licensed.

## 1. Concepts

1. **No metric lock-in.** A semantic space is admitted if and only if its category $\mathcal{S}$ and declared algebraic capabilities pass categorical well-formedness in `kategoria::spaces`. Non-metric spaces—discrete sets, relational spaces ($\mathbf{Rel}$), posets/Heyting lattices ($T_0$ non-Hausdorff spaces), and Grothendieck sites/sheaves—are first-class citizens alongside opt-in metric/Lipschitz and open-dynamical spaces.
2. **Contextual syntax-tree meta-framework (`meta`).** Inspired by formal language semantics (attribute grammars, initial-algebra semantics, and bidirectional context propagation), every node of a syntax tree holds an inherited top-down context $\Gamma_\downarrow$ and synthesises a bottom-up semantic value $\llbracket v \rrbracket_\uparrow$ in an admitted semantic space. When sub-syntax trees merge at a node, registered check events fire against the node's context and child values to decide typed actions (`accept`, `annotate_report`, `request_revision`, `request_external_proposal`, `escalate_to_lean`, `halt_obstruction`) and emit structured reports. External models (including LLMs) plug in cleanly as pure proposal adapters graded `C` and are always checked by the node's algebraic hooks.
3. **Auditable interpretation packages (`kernel`).** Interpretations enter formal reasoning as explicit 7-component packages sealed by `archeion` SHA-256 digests, preserving rival readings, explicit assumptions, uncertainty, and interpreter provenance, and receiving structured counterexample feedback when formal obligations fail.
4. **Extensible reasoning methods (`reasoner`) and Lean 4 auditing (`lean_bridge`).** Diverse reasoning methods register against declared categorical capabilities; rival interpreters are compared via functoriality and natural transformations (`kategoria::functors`), and obligations export cleanly to Lean 4 (`Noetarium.*`) with `#print axioms` verification.

5. **Evaluation in declared spaces (`evaluation`).** A result of evaluation lives in a space declared by its signature, and every operation on results names the theory it needs: no sum without an ordered commutative monoid, no comparison without a preorder, no mean of partitions because none is defined. Theories are checked by Tarski's definition, never assumed.

## 2. Modules

| Module | Holds | Status |
|---|---|---|
| [kernel](kernel/README.md) | 7-component `InterpretationPackage` (with separate `AdoptionRecord`, `ReviewStatus`, `true_means` polarity), grades `A`/`B`/`C`, assumptions, `archeion` SHA-256 digest, 4-valued `SupportStatus` & `RelationReport` (distinguishing empty support from rule gaps), bidirectional `FeedbackReport` | draft: 11 checks |
| [spaces](spaces/README.md) | `SemanticSpace`, `admit_space` (categorical gate via `kategoria::spaces`), non-metric & opt-in metric/open-system carriers, Lipschitz enclosure certificate | draft: 8 checks |
| [meta](meta/README.md) | Many-sorted static sort checker (`check_tree_sorts`, anti-silent-repair), typed syntax trees (`SyntaxNode`), inherited context propagation, contextual substitution (`focus_context`, `substitute_at`), pluggable merge operators, external/LLM proposal adapters (grade `C`), merge-triggered check hooks, first-class SHA-256-sealed `ReasoningTrajectory` recording & `compare_trajectories` (for epistemic procedural justice analysis), and pure `AuthorizedTransitionGate` (`schedule_review`, `authorize_transition`) | draft: 16 checks |
| [reasoner](reasoner/README.md) | Capability-gated `ReasonerRegistry`, built-in deductive, opt-in Lipschitz, `QualitativeSheafReasoner` (presheaf gluing + abelian Čech $\check{H}^1$), `RelationalProceduralReasoner` (noncommutativity, update commutation, coarsest stable refinement $H/{\sim}$, joint realisable archive), `DynamicalAttractorReasoner` (metric-free open dynamical basins & arrival-order bifurcation), and cross-interpreter alignment/incommensurability comparison | draft: 21 checks |
| [lean_bridge](lean_bridge/README.md) | Pure Lean 4 obligation emitter targeting `Noetarium.*` and `apodeixis::lean::Certificate` auditor with feedback generation | draft: 5 checks |
| [evaluation](evaluation/README.md) | Spaces of evaluation declared by their signatures (finite, real at a declared scale, subsets, partitions, products, lexicographic, opposite); theories as first-order laws checked by Tarski's definition (verified, by construction, sampled, refuted with the least counterexample, undeclared); operations licensed by theories (compare, envelope, sets compared by best, worst, both or every, sum); assessments of alternatives × readings × regimes × criteria with standings, pivots, history, relations by tiers, the frontier and the covers ([decision 0002](development/decisions/0002-evaluation-in-declared-spaces.md), proposed) | draft: 38 checks |

## 3. Checks

`node development/tools/run-cpp.mjs foundations/hermeneia foundations/hermeneia` builds and runs all 99 checks across the six modules.

## 4. Dependencies

`calx`, `morphe`, `kategoria`, `apodeixis`, `archeion`. No domain, edge, or metric/dynamical foundation required.
