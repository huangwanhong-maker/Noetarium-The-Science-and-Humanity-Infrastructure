---
status: active
date: 2026-11-29
branch: legislation-formal-semantics
---

# Continuation Handoff: Formal Algebraic, Categorical, and Space-Agnostic Semantic Verification Infrastructure (Steps 1–3 Complete; Roadmap for Steps 4–6)

*This document records the exact state of branch `legislation-formal-semantics` after completing and verifying Steps 1, 2, and 3 of the six-step programme defined in [design.md](design.md) and adopted in [ADR 0185](../../decisions/0185-lean-categorical-verification-and-hermeneia.md). It gives any future model or contributor every branch name, file path, verified invariant, build command, and concrete entry point needed to proceed directly into Steps 4, 5, and 6.*

---

## 1. Branch and Environment State

### 1.1 Git Branches
All work for Steps 1–3 lives on branch `legislation-formal-semantics` in three repositories (committed in dependency order: submodules first, then root):
- Root repository: branch `legislation-formal-semantics`
- Submodule `foundations/apodeixis`: branch `legislation-formal-semantics`
- Submodule `foundations/kategoria`: branch `legislation-formal-semantics`

*Caveat (pre-existing working-tree changes).* The root repository's working tree contained pre-existing uncommitted work from another stream (`applications/koinonia/*`, `development/decisions/0177–0184`, etc.), and `.tmp-working-space-legislation-dont-commit/` holds the session's scratch discussion and generated SVG previews. None of those files were staged or modified. Continue staging only targeted paths when committing on `legislation-formal-semantics`.

### 1.2 Lean 4 + Mathlib4 Toolchain and Disk Layout
- **Pinned toolchain:** `leanprover/lean4:v4.36.0` ([formal/lean/lean-toolchain](../../../formal/lean/lean-toolchain)), Mathlib4 `v4.36.0` ([formal/lean/lakefile.toml](../../../formal/lean/lakefile.toml)), Lake `5.0.0`.
- **WSL ext4 staging cache (critical on Windows):** Because Windows `C:` may have limited free space while WSL ext4 has ample space, `elan` (`~/.elan/bin`) and the compiled Mathlib `.olean` cache live strictly inside WSL ext4 (`~/.cache/noetarium-lean/`, overrideable via `NOETARIUM_LEAN_WORKDIR`). **Never run `lake build` directly inside `/mnt/c/.../formal/lean/`.** Always drive builds and checks through `api/python/science/lean.py`, which syncs only lightweight `.lean` and manifest files to WSL ext4 with strict LF line endings.

---

## 2. Completed Deliverables Inventory (Steps 1–3)

### 2.1 Step 1 — Lean 4 + Mathlib4 Integration & Trusted Axiom Auditing
- **Lean 4 library root:**
  - [formal/lean/lean-toolchain](../../../formal/lean/lean-toolchain), [formal/lean/lakefile.toml](../../../formal/lean/lakefile.toml), [formal/lean/lake-manifest.json](../../../formal/lean/lake-manifest.json), [formal/lean/README.md](../../../formal/lean/README.md), [formal/lean/Noetarium.lean](../../../formal/lean/Noetarium.lean)
  - [formal/lean/Noetarium/Kernel/Verdict.lean](../../../formal/lean/Noetarium/Kernel/Verdict.lean) — `Grade`, `Status`, `InterpretationTag`, `UnderInterpretation`
  - [formal/lean/Noetarium/Logic/Sequent.lean](../../../formal/lean/Noetarium/Logic/Sequent.lean) — `EntailsUnder`, `IsClear`, `IsArguable`, `IsUntenable`, monotonicity lemmas
  - [formal/lean/Tests/AuditAll.lean](../../../formal/lean/Tests/AuditAll.lean) — `#print axioms` audit covering all 52 core theorems (standard Lean axioms only, zero `sorryAx`)
- **Pure C++20 Lean codecs (`foundations/apodeixis/lean/`):**
  - [foundations/apodeixis/lean/include/apodeixis/lean/export.hpp](../../../foundations/apodeixis/lean/include/apodeixis/lean/export.hpp) — formula, sequent, and `interpretation::Case` Lean 4 exporters in explicit-hypothesis (0 custom axioms) and tagged-axiom modes
  - [foundations/apodeixis/lean/include/apodeixis/lean/certificate.hpp](../../../foundations/apodeixis/lean/include/apodeixis/lean/certificate.hpp) — pure parser for Lean 4.36 diagnostics (including named categories), Lake 5.x prefixed lines, and multi-line wrapped `#print axioms` output; refuses `sorryAx` (`undecided`) and undeclared custom axioms (`fails`)
  - [foundations/apodeixis/lean/tests/check_lean.cpp](../../../foundations/apodeixis/lean/tests/check_lean.cpp), [foundations/apodeixis/development/decisions/0005-lean-bridge.md](../../../foundations/apodeixis/development/decisions/0005-lean-bridge.md)
- **Python edge runner:**
  - [api/python/science/lean.py](../../../api/python/science/lean.py) — `toolchain_info()`, `sync_workspace()`, `build_library()`, `check_source()`, `parse_certificate()`

### 2.2 Step 2 — Algebraic & Categorical Verification and Diagram Generation
- **Pure C++20 modules (`foundations/kategoria/`):**
  - `factorization/` ([factorization.hpp](../../../foundations/kategoria/factorization/include/kategoria/factorization/factorization.hpp)) — finite maps & `Rel`, kernel-pair recoverability ($q = d \circ e$), judgment sufficiency ($j = \pi \circ q$), contextual naturality, deterministic update commutation ($q \circ T = \overline{T} \circ q$), sound minimal relational lifting ($q \circ T \subseteq \overline{T}_{\min} \circ q$), multi-step trajectory realisability, universal coarsest stable refinement quotient ($H/\sim$) with shortest separating paths, joint realisable archive, $k$-ary operation congruence descent, and filtered relational survival with detailed runs
  - `sheaves/` ([sheaf.hpp](../../../foundations/kategoria/sheaves/include/kategoria/sheaves/sheaf.hpp)) — finite Grothendieck sites, contravariant presheaves, locality & unique gluing verification with typed obstructions, and exact abelian Čech $\check{H}^1$ coboundary vs holonomy cycle checking over $\mathbb{Z}$ and $\mathbb{Z}/m$
  - `procedural/` ([paths.hpp](../../../foundations/kategoria/procedural/include/kategoria/procedural/paths.hpp)) — typed event quivers, free path categories, `FinSet` and `Rel` transition functors, noncommutativity witnesses, and strict 2-categories with interchange law verification
  - `spaces/` ([semantic_space.hpp](../../../foundations/kategoria/spaces/include/kategoria/spaces/semantic_space.hpp)) — metric-free algebraic semantic-space categories (discrete, relational, order-enriched, site/sheaf), opt-in finite metric & $L$-Lipschitz checks, functorial cross-space alignment, and readout-preserving relational comparisons separating preservation from coverage
  - `lean/` ([export.hpp](../../../foundations/kategoria/lean/include/kategoria/lean/export.hpp)) — pure Lean 4 emitter for finite factorisation and update-commutation proofs and counterexample refutations
  - [foundations/kategoria/development/decisions/0006-factorization-sheaves-procedural-and-spaces.md](../../../foundations/kategoria/development/decisions/0006-factorization-sheaves-procedural-and-spaces.md)
- **General infinite-domain Lean 4 + Mathlib4 theorems (`formal/lean/Noetarium/Category/`):**
  - [Factorization.lean](../../../formal/lean/Noetarium/Category/Factorization.lean) — surjective factorisation, general target-category epimorphism assembly (`assemble_epi`, `factor_unique_epi`, `natural_factor_iff`), coalgebraic coarsest stable refinement (`stable_summary`, `atDepth_iff`, `all_depths_iff`), universal-algebra operation/equation descent (`operation_descent_iff`, `algTerm_preserved`, `equation_transferred`), filtered relational survival (`survives_iff`), universal joint archive (`joint_universal`), and the three-state counterexample (`no_deterministic_update`, `path_0_0_1_spurious`)
  - [Sheaf.lean](../../../formal/lean/Noetarium/Category/Sheaf.lean) — cover compatibility, uniqueness of gluing under separation, coboundary vanishing on cycles, and the four-patch ring non-trivial $\check{H}^1$ theorem
  - [Procedural.lean](../../../formal/lean/Noetarium/Category/Procedural.lean) — deterministic & relational path composition functoriality, deduct-vs-cap noncommutativity, natural comparability vs incommensurability
  - [AlgebraicSpaces.lean](../../../formal/lean/Noetarium/Category/AlgebraicSpaces.lean) — metric-free `SemanticSpaceCategory`, `OrderEnrichedSpace`, `RelationalSpace`, readout-preserving comparison relations (`preservesReadout_comp`, `image_covered`), support envelopes (`envelope_mono`, `singleton_transfer`), 4-valued `SupportStatus.join_lub`, `OpenDynamicalInterpreter`, and Mathlib `LipschitzWith` enclosure/threshold certificates
  - [Diagram.lean](../../../formal/lean/Noetarium/Category/Diagram.lean) — proof-carrying `CommutativeSquare`, `ProofStatus obligation` (`established | refuted | pending`), `CollisionWitness.refutes_factor`, and JSON emitter directly compatible with `visualization/js/categories/proofs.js`
- **Standalone SVG/HTML diagram generation (`visualization/js/categories/`):**
  - [proofs.js](../../../visualization/js/categories/proofs.js) (`svgFactorizationSquare`, `svgRivalFunctors`, `svgSheafGluing`, `svgProceduralPaths` + HTML card wrappers), wired into [draw.js](../../../visualization/js/categories/draw.js), [index.js](../../../visualization/js/categories/index.js), [categories.css](../../../visualization/js/categories/categories.css), and verified in [categories-checks.mjs](../../../visualization/tests/categories-checks.mjs).

### 2.3 Step 3 — Space-Agnostic Semantic Reasoning & Contextual Syntax-Tree Meta-Framework
- **New pure C++20 foundation (`foundations/hermeneia/`):**
  - [CLAUDE.md](../../../foundations/hermeneia/CLAUDE.md), [README.md](../../../foundations/hermeneia/README.md), [CMakeLists.txt](../../../foundations/hermeneia/CMakeLists.txt), [docs/theory.md](../../../foundations/hermeneia/docs/theory.md), [0001-founding-hermeneia.md](../../../foundations/hermeneia/development/decisions/0001-founding-hermeneia.md)
  - `kernel/` ([package.hpp](../../../foundations/hermeneia/kernel/include/hermeneia/kernel/package.hpp)) — 7-component SHA-256-sealed `InterpretationPackage` (with separate `AdoptionRecord`, `ReviewStatus`, `true_means` polarity), epistemic grading (`A`/`B`/`C`, clamping neural/LLM proposals strictly to `C`), 4-valued `SupportStatus` + `RelationReport` (distinguishing empty support from rule gaps), and structured `FeedbackReport`
  - `spaces/` ([space.hpp](../../../foundations/hermeneia/spaces/include/hermeneia/spaces/space.hpp)) — metric-free categorical admission gate (`admit_space`), capability gating (`check_capabilities`), cross-space alignment, and opt-in Lipschitz enclosure certification
  - `meta/` ([tree.hpp](../../../foundations/hermeneia/meta/include/hermeneia/meta/tree.hpp)) — many-sorted static sort checker (`check_tree_sorts`, anti-silent-repair), contextual syntax-tree meta-framework ($\Gamma_\downarrow$ inherited context propagation, $\llbracket v \rrbracket_\uparrow$ bottom-up semantic merge, `focus_context` + `substitute_at`, merge-triggered `CheckHook`s emitting typed `CheckAction`s and `EventReport`s, grade-`C`-clamped `ExternalProposalOracle`, first-class SHA-256-sealed `ReasoningTrajectory` recording with `compare_trajectories` for epistemic procedural justice analysis, and pure `AuthorizedTransitionGate`)
  - `reasoner/` ([framework.hpp](../../../foundations/hermeneia/reasoner/include/hermeneia/reasoner/framework.hpp)) — pluggable `SemanticReasoner`, `ReasonerRegistry`, `DeductiveInterpretationAdapter`, opt-in `LipschitzEnclosureAdapter`, `ContextualTreeAdapter`, and `compare_rival_interpreters`
  - `lean_bridge/` ([bridge.hpp](../../../foundations/hermeneia/lean_bridge/include/hermeneia/lean_bridge/bridge.hpp)) — `export_package_obligation` and `audit_lean_result`
  - Wired into root [CMakeLists.txt](../../../CMakeLists.txt) and [development/tools/check-dependencies.mjs](../../../development/tools/check-dependencies.mjs).
- **Lean 4 counterparts (`formal/lean/Noetarium/Semantics/`):**
  - [MetaTree.lean](../../../formal/lean/Noetarium/Semantics/MetaTree.lean) — hooked syntax trees (`evalTree_natural`, `evalTreeWithChecks_fst_eq_evalTree`, `sound_hook_implies_trace_clean`, `failure_localizes_to_event`), many-sorted dependent-arity signatures (`Sorted.eval_unique`, two-law `Sorted.eval_transport`, typed-occurrence `Sorted.eval_substitute`, `Sorted.SortChecker`, machine-checked Mathlib functor `Sorted.CategoryInterpretation.evalFunctor`), `AuthorizedGate` (`schedule_idempotent`, `changed_requires_gate`, `replay_stale`, `unresolved_erasure_refutes_update`), and `Trajectory` (`evalTreeWithTrajectory_fst_eq_evalTree`, `same_value_distinct_trajectory_possible` proving epistemic procedural separation beyond terminal outcomes)
  - [Framework.lean](../../../formal/lean/Noetarium/Semantics/Framework.lean) — `InterpretationPackage` (with separate `AdoptionRecord`, `ReviewStatus`, `trueMeans`), `RelationReport` (`relationReport_possible_iff`, `relationReport_gap_iff`), `CategoricalSemanticReasoner`, and `NonMetricDemo` over a non-metric `NormLattice` poset proving directional alignment and backward incommensurability
- **Planned bridge domain for Steps 5–6:**
  - [domains/legislation/module.json](../../../domains/legislation/module.json) (`kind: "bridge"`, `status: "planned"`, `depends: ["law", "policy"]`), [domains/legislation/README.md](../../../domains/legislation/README.md)
- **API & cross-stack composition:**
  - [api/cpp/science/semantics.hpp](../../../api/cpp/science/semantics.hpp), [api/cpp/engines/semantics/main.cpp](../../../api/cpp/engines/semantics/main.cpp), [api/python/science/semantics.py](../../../api/python/science/semantics.py) (including deterministic SHA-256 request-bound external provider checking and Lean proof-diagram JSON export), [api/tests/check_lean.py](../../../api/tests/check_lean.py)

---

## 3. Verification Commands and Verified Baseline (2026-11-29)

All suites below pass 100% on branch `legislation-formal-semantics`:

| Suite | Command | Verified Result |
|---|---|---|
| `foundations/apodeixis` | `node development/tools/run-cpp.mjs foundations/apodeixis foundations/apodeixis` | **246 / 246** passed (18 new in `lean`) |
| `foundations/kategoria` | `node development/tools/run-cpp.mjs foundations/kategoria foundations/kategoria` | **328 / 328** passed (60 new across `factorization`, `sheaves`, `procedural`, `spaces`, `lean`) |
| `foundations/hermeneia` | `node development/tools/run-cpp.mjs foundations/hermeneia foundations/hermeneia` | **45 / 45** passed (`kernel`, `spaces`, `meta` with `ReasoningTrajectory`, `reasoner`, `lean_bridge`) |
| Lean 4 + C++ + SVG cross-stack | `python api/tests/check_lean.py` | **23 / 23** passed (`lake build Noetarium`, 52/52 `AuditAll.lean` theorems, proof-carrying Lean diagram → SVG, C++ `stable_refinement` + `joint_archive`, C++→Lean 4 round-trips, `sorry`/undeclared-axiom refusal, request-bound provider checker, 5 standalone SVGs) |
| Dependency DAG & imports | `node development/tools/check-dependencies.mjs` | **0 violations** (765 files, 1569 imports; `legislation` at height 1) |
| `domains/law` regressions | `node domains/law/tests/run-tests.mjs` | **210 / 210** passed |
| Visualisation suite | `node visualization/tests/run-tests.mjs` | **938 / 938** passed (5 new proof-diagram checks) |

Run all commands from the repository root (`c:\Users\Micro\Desktop\The Science`):

```powershell
# 1. C++20 foundation suites (WSL GCC + CMake + CTest)
node development/tools/run-cpp.mjs foundations/apodeixis foundations/apodeixis
node development/tools/run-cpp.mjs foundations/kategoria foundations/kategoria
node development/tools/run-cpp.mjs foundations/hermeneia foundations/hermeneia

# 2. Cross-stack Lean 4 + Mathlib4 + C++ semantics engine + SVG verification
python api/tests/check_lean.py

# 3. Repository invariants, law domain regressions, and visualisation checks
node development/tools/check-dependencies.mjs
node domains/law/tests/run-tests.mjs
node visualization/tests/run-tests.mjs
```

---

## 4. Continuation Roadmap (Steps 4, 5, and 6)

### 4.1 Step 4 — Concrete Multi-Space Semantic Reasoners (With Epistemic Procedural Justice Trajectory Analysis)
Build at least two rich, end-to-end concrete semantic reasoners plugging into `hermeneia::reasoner::ReasonerRegistry` and `hermeneia::meta::MetaEvaluator`, **both automatically emitting `ReasoningTrajectory` records** so future studies can formally inspect and compare procedural/epistemic justice across alternative syntax trees, evaluation orders, and institutional contexts:
1. **Non-Metric Multi-Modal Qualitative Reasoner (`QualitativeSheafReasoner`):**
   - Space: product/fibred non-metric category combining a Grothendieck site of jurisdictions/texts (`kategoria::sheaves`) with a Heyting/poset authority lattice (`kategoria::spaces`) and ASPIC+ defeasible argumentation (`apodeixis::argumentation` + `tekmerion::construal`).
   - Tree evaluation & epistemic justice: statutory or treaty provisions parsed into `hermeneia::meta::SyntaxNode` trees, with downward context $\Gamma_\downarrow$ carrying jurisdiction, authentic language, power/authority scope, and canon ranking; merge hooks firing `kategoria::sheaves` overlap/gluing checks and `apodeixis::interpretation` open-point standing updates, while `ReasoningTrajectory` + `compare_trajectories` expose when structurally equivalent trees or procedures produce identical terminal outcomes yet silence different voices, alter consultation order, or drop rival readings.
2. **Coupled Dynamical / Neural-Proposal Hybrid Reasoner (`HybridAttractorReasoner`):**
   - Space: `OpenDynamicalInterpreter` (`kinesis` attractors/basins) optionally enriched with `metric_lipschitz` for embedding/scoring models via `science.models` (`Stub` for deterministic tests, real providers at the edge).
   - Strict epistemic guard: every neural/LLM proposal enters via `ExternalProposalOracle` clamped to `Grade::C`; numerical bounds are converted into certified interval/threshold verdicts via `certify_lipschitz_enclosure` and cross-checked against Lean 4 (`lipschitz_threshold_certificate`).

### 4.2 Step 5 — International Law Case Study (Juridical Reasoning & Legislative Drafting)
Activate `domains/legislation` (and extend `domains/law` where pure doctrinal machinery belongs):
1. **Juridical Reasoning — UNCLOS Article 121(3) under VCLT Articles 31–33:**
   - Model the six authentic UNCLOS languages (starting with English, French, and Chinese authentic texts of Art. 121(3): *"human habitation or economic life of their own"*) as a finite Grothendieck site over `kategoria::sheaves` with VCLT Art. 33 reconciliation constraints.
   - Encode competing doctrinal/tribunal interpretations (e.g., the 2016 South China Sea Arbitral Tribunal's conjunctive/historical reading vs rival state/scholarly readings) as `hermeneia::InterpretationPackage`s with every interpretive premise explicitly tagged (never hidden in syntax).
   - Run cross-interpreter alignment (`compare_rival_interpreters`), update commutation under new factual/historical evidence (natural fresh water, historical artisanal use, artificial reclamation), and sheaf gluing/obstruction checks—independently certified by Lean 4 and rendered via `visualization/js/categories/proofs.js`.
2. **Legislative & Treaty Drafting — Versioned Amendment Impact Analysis:**
   - Implement a `drafting` module in `domains/legislation` modelling statutes/treaties as typed syntax trees + categorical schemas with versioned amendments (commits).
   - For any proposed amendment or interpretive declaration, automatically compute: (a) which previously `clear` obligations become `arguable` or `untenable`, (b) which interpretive axioms are disturbed (`#print axioms` diff), (c) whether procedural order noncommutativity or update-commutation counterexamples are introduced, and (d) whether multilingual/inter-jurisdictional $\check{H}^1$ obstructions open or close.

### 4.3 Step 6 — Humanist Evolutionary Legislation
Connect `domains/legislation` to `heuresis::evolution` (MAP-Elites archives) and `thesmos` (sealed chronicles, constitutions, compacts):
- Represent candidate legislative revisions and reconciliatory interpretive protocols as typed AST/schema mutations evaluated over plural, non-collapsed humanist criteria (e.g., rights protection, distributive fairness, administrative clarity, ecological sustainability, inter-jurisdictional coherence — never collapsed into a single scalar proxy).
- Gate **every** evolved candidate through `hermeneia` + `kategoria` + Lean 4 kernel verification (zero undeclared axioms, explicit trade-off and counterexample reports) and seal deliberations in `archeion`/`thesmos` so human legislators deliberate over verified alternatives and their formal consequences.
