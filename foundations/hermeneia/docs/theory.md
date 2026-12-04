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

## 2. Many-Sorted Contextual Syntax-Tree Semantic Meta-Framework

Given a many-sorted finite-arity syntax signature $S = (I, \mathrm{Op}, \mathrm{arity}, \mathrm{slot})$, a **contextual interpretation** assigns sort-indexed inherited contexts $K_s$ and synthesised semantic domains $V_s$ (requiring no metric), with downward slot maps $p_{\sigma, i} : K_s \to K_{s_i}$ and bottom-up combining operations $m_\sigma : K_s \times \prod_i V_{s_i} \to V_s$:

$$E_s\big(\sigma(t_1, \dots, t_n), k\big) = m_\sigma\big(k, (E_{s_i}(t_i, p_{\sigma, i}(k)))_{i=1}^n\big).$$

Merge-triggered **check hooks** observe $(\mathrm{nodeId}, \Gamma, \mathrm{op}, [\llbracket t_i \rrbracket], \llbracket v \rrbracket)$ at every merge and emit pure `CheckEventRecord`s carrying a `Verdict`, a typed `MergeAction`, and a human-readable report. Any raw external/LLM tree passes through a static **anti-silent-repair sort checker** (`check_tree_sorts` / `Sorted.SortChecker`: accepted trees erase verbatim back to the submitted raw syntax; ill-sorted trees are rejected, never silently repaired). Recommendations from traces are kept strictly separated from authorized context mutations via `AuthorizedTransitionGate` (`schedule` vs `authorize`).

Machine-checked theorems (`formal/lean/Noetarium/Semantics/MetaTree.lean`):
1. **Existence, Uniqueness & Context Naturality (`Sorted.eval_unique`, `evalTree_natural`, `Sorted.eval_transport`):** evaluation is uniquely determined by local recursion; any two-law comparison satisfying both `slotLaw` (context propagation) and `resultLaw` (local merge) commutes with whole-tree evaluation.
2. **Contextual Substitution (`Sorted.eval_substitute`):** replacing $t$ by $t'$ at a typed occurrence preserves the root value whenever $t$ and $t'$ agree at the single inherited context `focus A frame ctx` reaching that occurrence.
3. **Category-Valued Functorial Semantics (`Sorted.CategoryInterpretation.evalFunctor`):** when $K_s, V_s$ are categories and slot/merge operations are functors, every fixed well-sorted term $t : \mathrm{Term}\ S\ s$ induces a Mathlib functor $K_s \⥤ V_s$.
4. **Non-Interference, Inductive Soundness & Obstruction Localisation (`evalTreeWithChecks_fst_eq_evalTree`, `sound_hook_implies_trace_clean`, `failure_localizes_to_event`):** observational check hooks never alter synthesised values, sound hooks guarantee clean traces, and every failure localises to an explicit merge event.
5. **Authorized Action Gate & Unresolved-Reason Preservation (`schedule_idempotent`, `changed_requires_gate`, `replay_stale`, `unresolved_erasure_refutes_update`):** queueing a review recommendation is idempotent and side-effect-free; context mutation requires an authorized reviewer event matching the exact revision with anti-replay incrementing; and erasing the trace reason behind an unresolved (`none`) root answer can make deterministic update descent impossible even for a single fixed continuation.
6. **Reasoning Trajectory Purity & Epistemic Procedural Separation (`Trajectory.evalTreeWithTrajectory_fst_eq_evalTree`, `Trajectory.same_value_distinct_trajectory_possible`):** recording full reasoning trajectories (including which voices/sources were consulted vs blocked and in what order) never alters denotational semantics, and structurally equivalent trees or procedures can yield identical terminal semantic values while producing provably distinct epistemic/procedural trajectories.

## 3. Auditable Interpretation Packages, Institutional Adoption, and Partial Support

An `InterpretationPackage` records all seven components required by the design record (source grounding, candidate reading and retained rivals, relational reconstruction, formal content, explicit assumptions and uncertainty, interpreter provenance with grades `A`/`B`/`C`, and verification obligations) plus explicit Boolean polarity (`true_means`), review status, and an optional institutional `AdoptionRecord` (`authority`, `scope`, `decision_date`, `reasons`) kept strictly separate from submission/proposal, all sealed by an `archeion` SHA-256 digest.

Partial-identification queries over supported branches use the 4-valued `SupportStatus` lattice (`noSupport`, `onlyFalse`, `onlyTrue`, `both`) and `RelationReport` (`admitted`, `possible`, `gaps`), explicitly separating **empty support** (`noSupport`, preventing vacuous universal truth) from **supported rule gaps** (`!gaps.empty()`). Proposals from language models or unverified heuristics always carry grade `C` and are verified against canonical SHA-256 request digests before acceptance.

## 4. Evaluation in Declared Spaces

*Decision 0002, proposed.* A space of evaluation is a structure $\mathcal{V} = (V, \Sigma^{\mathcal{V}})$ for a signature $\Sigma$ of operation and relation symbols ($\le$, $\wedge$, $\vee$, $\top$, $\bot$, $\neg$, $+$, $0$). A theory $T$ is a set of first-order sentences over $\Sigma$, and $\mathcal{V} \models T$ is decided by Tarski's definition: exhaustively when $V$ is listed, on a keyed sample otherwise. In that case the standing records that only a sample was tried.

An operation is *licensed* by a theory. `compare` needs $T_{\text{pre}}$; `envelope` is an interval under $T_{\text{tot}}$ and bounds under $T_{\text{lat}}$; `sum` needs $T_{\text{ocm}}$. Sets of outcomes $A, B \subseteq V$ are compared in the three powerdomain preorders:

- Hoare: $A \sqsubseteq_H B$ iff $\forall a \in A\, \exists b \in B.\ a \le b$;
- Smyth: $A \sqsubseteq_S B$ iff $\forall b \in B\, \exists a \in A.\ a \le b$;
- Egli–Milner: both.

An assessment assigns to each alternative $\alpha$, admissible reading $\iota$, regime $\rho$ and criterion $c$ a value $v_c(\alpha, \iota, \rho) \in V_c$. Its report is invariant under order-isomorphisms of each $V_c$ (Proposition 1). Its overall relation, a conjunction over the criteria of the first tier that decides, then the next, is a preorder (Proposition 2). Fixing an open term restricts the outcomes to a subset, so envelopes never widen and standings never become less clear (Proposition 3). The proofs are in the legislation domain's theory note `domains/legislation/theory/scrutiny.md`, §5, where the assessment is composed with readings and regimes.
