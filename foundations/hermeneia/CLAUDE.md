# CLAUDE.md

This file guides Claude Code and other agents in the `hermeneia` foundation (`foundations/hermeneia`).

`hermeneia` (*ἑρμηνεία*, interpretation) is the foundation of **semantic spaces, contextual syntax-tree semantic reasoning, and auditable interpretation packages** of [Noetarium, the Science and Humanity Infrastructure](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure), founded by [ADR 0185](../../development/decisions/0185-lean-categorical-verification-and-hermeneia.md). It is designed to stand on its own with only `calx`, `morphe`, `kategoria`, `apodeixis`, and `archeion`.

## 1. Purpose and Scope

`hermeneia` provides a space-agnostic, algebraically sound semantic reasoning framework that **never restricts semantic spaces to metric or smooth spaces**:

- **Auditable interpretation packages (`kernel`):** 7-component records (source grounding, candidate reading and retained rivals, relational reconstruction, explicit assumptions and uncertainty, interpreter provenance with grades `A`/`B`/`C`, verification obligations), SHA-256 fixity digests via `archeion`, and structured bidirectional counterexample feedback.
- **Semantic space admission (`spaces`):** admits any space whose category and declared algebraic capabilities pass `kategoria::spaces::verify_space_category` — supporting non-metric spaces (discrete, relational, order/Heyting lattice, Grothendieck site/sheaf) as first-class citizens alongside opt-in metric/Lipschitz and open-dynamical interpreter spaces.
- **Contextual syntax-tree semantic meta-framework (`meta`):** typed multi-branching syntax trees carrying inherited top-down context ($\Gamma_\downarrow$) and synthesised bottom-up semantic values ($\llbracket v \rrbracket_\uparrow$) in any admitted semantic category, with pluggable merge operators (including pure external/LLM proposal adapters strictly graded `C`), merge-triggered check events, deterministic action/report decisions, and obstruction localisation.
- **Category-parametric reasoner registry (`reasoner`):** capability-gated registration of heterogeneous reasoning adapters (deductive, factorisation/update, sheaf coherence, order refinement, opt-in Lipschitz enclosures) and cross-interpreter naturality/incommensurability comparison.
- **Evaluation in declared spaces (`evaluation`):** spaces declared by signatures, theories as first-order laws checked by Tarski's definition, operations licensed by theories (compare, envelope, sets compared by Hoare, Smyth or Egli–Milner, sum), assessments of alternatives under criteria each in its own space, never summed (decision 0002).
- **Lean 4 bridge (`lean_bridge`):** pure Lean 4 obligation emission targeting `formal/lean/Noetarium/` and `#print axioms` certificate ingestion via `apodeixis::lean`.

## 2. Invariants

1. **Dependencies.** `hermeneia` depends ONLY on `calx`, `morphe`, `kategoria`, `apodeixis`, and `archeion` — never on `physis`, `tyche`, `kinesis`, or any domain, edge, or work.
2. **No metric assumption.** Every base categorical, contextual-tree, deductive, relational, order, and sheaf reasoning path must operate cleanly with zero metric structure; metric/Lipschitz capabilities are strictly opt-in.
3. **No particular objects.** Nothing in `hermeneia` names a specific statute, treaty, or society; examples in checks are mathematical or abstract.
4. **Pure core.** Zero I/O, zero network calls, zero hidden global state. External models (LLMs, dynamical simulators, humans) enter solely as pure proposal callbacks or data, tagged strictly grade `C`.
5. **Categorical admission first.** No semantic space is operated on unless `kategoria` certifies its category and declared algebraic axioms are well-formed.
6. **Explicit assumptions and evidence.** Every conclusion carries its `Verdict`, its explicit assumptions, and its `archeion` SHA-256 digest.

## 3. Repository Layout

```
hermeneia/
├── CMakeLists.txt
├── kernel/ · spaces/ · meta/ · reasoner/ · lean_bridge/ · evaluation/
├── docs/theory.md
└── development/decisions/
```
