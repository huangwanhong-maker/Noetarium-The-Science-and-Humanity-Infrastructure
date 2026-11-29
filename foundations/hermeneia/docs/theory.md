# Theory of hermeneia: Space-Agnostic Semantic Spaces and Contextual Syntax-Tree Reasoning

*Status: draft (2026-11-29). Every general theorem stated here is machine-checked in Lean 4 + Mathlib under `formal/lean/Noetarium/`.*

## 1. Semantic Space Categories Without Metric Lock-In

A **semantic space** is a finite or infinite category $\mathcal{S}$ validated by `kategoria::spaces::verify_space_category` (C++) or inhabiting `Noetarium.Category.SemanticSpaceCategory S` (Lean 4). No metric, inner product, or smooth manifold structure is assumed.

Capabilities layer monotonically:
- **Base category:** objects (semantic states/domains), morphisms (semantic transitions), identities, associative composition. Supports functorial interpretation, natural transformation comparison, and contextual syntax-tree evaluation.
- **Order-enriched (`OrderEnrichedSpace`):** hom-preorders/posets respected by composition (non-metric $T_0$ topologies such as refinement lattices and authority preorders).
- **Relational (`RelationalSpace` / $\mathbf{Rel}$):** multi-valued reconstruction and relational soundness $q \circ T \subseteq \overline{T} \circ q$.
- **Site / Sheaf (`SiteSpace`):** Grothendieck covering families supporting local-to-global gluing and abelian Čech $\check{H}^1$ obstruction certificates (`Noetarium.Category.coboundary_cycle_holonomy_zero`).
- **Metric / Lipschitz (opt-in):** carrier metric $d$ and $L$-Lipschitz maps supporting numerical-to-formal enclosure certificates (`Noetarium.Category.lipschitz_enclosure_certificate`):
  $$d(z, \hat{z}) \le \varepsilon \;\land\; f(\hat{z}) \in [a, b] \implies f(z) \in [a - L\varepsilon,\; b + L\varepsilon].$$

## 2. Contextual Syntax-Tree Semantic Meta-Framework

Given a multi-sorted syntax signature $(\mathrm{Op}, \mathrm{Atom})$, a **bidirectional contextual algebra** $(\mathrm{pushCtx}, \mathrm{evalAtom}, \mathrm{merge})$ carries an inherited context $\Gamma_\downarrow \in \mathrm{Ctx}$ top-down to sub-syntax trees and synthesises semantic values $\llbracket v \rrbracket_\uparrow \in \mathrm{Sem}$ bottom-up as subtrees merge:

$$\llbracket \mathrm{node}(\mathrm{op}, [t_0, \dots, t_{k-1}]) \rrbracket_{\Gamma} = \mathrm{merge}\big(\Gamma, \mathrm{op}, [\llbracket t_i \rrbracket_{\mathrm{pushCtx}(\Gamma, \mathrm{op}, i)}]_{i=0}^{k-1}\big).$$

Merge-triggered **check hooks** observe $(\mathrm{nodeId}, \Gamma, \mathrm{op}, [\llbracket t_i \rrbracket], \llbracket v \rrbracket)$ at every merge and emit pure `CheckEventRecord`s carrying a `Verdict`, a typed `MergeAction` (`accept`, `annotate_report`, `request_revision`, `request_external_proposal`, `escalate_to_lean`, `halt_obstruction`), and a human-readable report.

Machine-checked invariants (`formal/lean/Noetarium/Semantics/MetaTree.lean`):
1. **Context Naturality (`evalTree_natural`):** every context-and-semantics homomorphism $(f_{\mathrm{Ctx}}, f_{\mathrm{Sem}})$ commutes with evaluating arbitrary syntax trees.
2. **Non-Interference (`evalTreeWithChecks_fst_eq_evalTree`):** check hooks never corrupt the pure synthesised semantic value.
3. **Inductive Merge Soundness (`sound_hook_implies_trace_clean`):** locally sound merge hooks guarantee global trace cleanliness across the entire tree.
4. **Obstruction Localisation (`failure_localizes_to_event`):** any global verification failure localises to an explicit merge node, check name, action, and report.

## 3. Auditable Interpretation Packages and Epistemic Standing

An `InterpretationPackage` records all seven components required by the design record (source grounding, candidate reading and retained rivals, relational reconstruction, formal content, explicit assumptions and uncertainty, interpreter provenance with grades `A`/`B`/`C`, and verification obligations) sealed by an `archeion` SHA-256 digest. Proposals from language models or unverified heuristics always carry grade `C` and are never silently promoted to established truth.
