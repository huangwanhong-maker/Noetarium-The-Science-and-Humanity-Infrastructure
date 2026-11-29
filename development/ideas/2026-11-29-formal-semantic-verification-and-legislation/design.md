---
status: promoted
date: 2026-11-29
branch: legislation-formal-semantics
---

# Formal Algebraic, Categorical, and Space-Agnostic Semantic Verification Infrastructure for Jurisprudence and Evolutionary Legislation

*Status: promoted (2026-11-29; [ADR 0185](../../decisions/0185-lean-categorical-verification-and-hermeneia.md)). This document sets out the full six-step architectural design, the mathematical foundations, the interfaces across Noetarium's C++20 foundations, Lean 4 / Mathlib library, Python/C++ API, and visualisation layer, and the continuation contract for subsequent work on concrete semantic reasoners (Step 4), international law case studies (Step 5), and humanist evolutionary legislation (Step 6).*

---

## 1. Motivation, Prior Art, and Theoretical Core

Formal verification of legislation in Lean 4—exemplified by Alan Yahya and the Lexifina team's executable audits of national tax statutes and Tax Court rulings (Sep–Nov 2026)—has already established both the power of machine-checked statutory models and a clear conceptual boundary: Yahya explicitly distinguished three questions (*does the conclusion follow from the encoded rule? does the encoding faithfully express the statute? does the rule apply to disputed facts?*) and returned to statutory history to investigate where readings diverged. Earlier legal-informatics work such as Tara Athan et al. (*Legal Interpretations in LegalRuleML*, 2014) likewise represented competing interpretations of a statutory provision together with their contexts and provenance.

Building respectfully on those foundations, our distinct research contribution is an algebraically grounded, space-agnostic **meta-framework** integrating category theory and universal algebra directly into Lean 4 + Mathlib alongside an independent semantic reasoning foundation (`foundations/hermeneia`) designed to address four deeper structural problems:

1. **Historical, generative, relational emergence mediates both the interpretation *process* and the interpretation *result*.** Legislation compresses a high-dimensional historical relational spacetime $H$ (shaped by values, culture, tradition, power, institutional memory, and political structure) into syntax $L = \mathcal{E}(H, A, \Pi)$. Interpretation is not merely choosing a static flag in a flat encoding: an interpreter—human judge, institutional panel, statistical model, dynamical system, or language model—couples its internal dynamics to text, evidence, and institutional context, reconstructing *selected relational characteristics* $R$ sufficient for judgment $A$ while feeding back into subsequent history.
2. **Epistemic procedural justice of reasoning trajectories.** Even for the *same* underlying formal structure—and even when two procedures arrive at the *same* terminal disposition—**different syntax trees, context propagations, evaluation orders, evidentiary gates, or reasoning procedures can produce different epistemic procedural justice** (which voices or evidence channels were consulted vs blocked/silenced, in what order they were heard, which rival readings remained open for review, and which burdens shifted). Treating terminal disposition equivalence as sufficient erases procedural injustice; accordingly, every evaluation in our meta-framework records a first-class, SHA-256-sealed `ReasoningTrajectory` with explicit voice/source footprints and formal trajectory-comparison diagnostics (`compare_trajectories`, `same_value_distinct_trajectory_possible`).
3. **Syntax is not the law; every interpretive commitment must stay explicit and kernel-audited.** A theorem prover verifies inferences *relative to a formalised model* ($\Gamma_I \vdash P$). By exporting interpretive premises explicitly (either as theorem hypotheses or audited `#print axioms` dependencies), clamping external/LLM proposals to grade `C`, and separating institutional `AdoptionRecord`s from raw submissions, undeclared readings cannot be silently certified as logical necessities.
4. **Category theory makes both the interpretive gap and cross-space heterogeneity objects of formal proof.** Moving from flat programs to categorical structures lets us formally verify:
   - *Feature recoverability* ($q = d \circ e$), *judgment sufficiency* ($j = \pi \circ q$), and *general target-category epimorphism assembly* (`assemble_epi`);
   - *Update commutation* ($q \circ T = \overline{T} \circ q$), *universal coarsest stable refinement* ($H/{\sim}$), *universal-algebra $k$-ary operation descent*, *relational soundness* ($q \circ T \subseteq \overline{T} \circ q$), *filtered relational survival*, and *joint realisable archives*;
   - *Procedural noncommutativity* ($I(g \circ f) \neq I(f \circ g)$) and 2-categorical comparisons between histories or rival interpreters;
   - *Local-to-global sheaf gluing and obstructions* (including Čech $\check{H}^1$ obstructions) across overlapping contexts, courts, or multilingual authentic treaty texts;
   - *Heterogeneous, space-agnostic semantic reasoning* that does **not** force semantic spaces to be metric or smooth, admitting discrete, relational, order-theoretic, Heyting/domain-theoretic, sheaf-theoretic, credal, and opt-in metric/dynamical spaces alike under one algebraic contract.

---

## 2. Six-Step Programme and Scope of Current Delivery

| Step | Milestone | Scope | Delivery Status Target |
|---|---|---|---|
| **Step 1** | **Lean 4 + Mathlib Integration** | Real Lean 4 + Mathlib workspace (`formal/lean/`), pure C++ export/certificate codecs in `apodeixis::lean`, WSL-native build cache runner (`api/python/science/lean.py`) with `#print axioms` audit and `archeion` provenance | **Implemented & verified in this phase** |
| **Step 2** | **Algebraic & Categorical Verification + Diagrams** | Pure C++20 computational verifiers in `kategoria` (`factorization`, `sheaves`, `procedural`, `spaces`, `lean`), general infinite-domain Lean 4 + Mathlib theorems (`Noetarium.Category.*`), and SVG/HTML diagram renderers in `visualization/js/categories/` | **Implemented & verified in this phase** |
| **Step 3** | **Space-Agnostic Semantic Reasoning & Contextual Tree Meta-Framework** | New pure C++20 foundation `foundations/hermeneia` (`kernel`, `spaces`, `meta`, `reasoner`, `lean_bridge`) + Lean 4 counterparts `Noetarium.Semantics.{MetaTree,Framework}`: category-parametric reasoning over well-formed semantic space categories (explicitly admitting non-metric spaces), syntax-tree contextual evaluation with merge-triggered check events/actions and grade-`C` LLM proposal hooks, auditable `InterpretationPackage`, bidirectional counterexample feedback, and Lean bridge | **Implemented & verified in this phase** |
| **Step 4** | **Concrete Multi-Space Semantic Reasoners** | Full domain-ready concrete semantic reasoners built on `hermeneia` (e.g., a non-metric Relational/Order/Sheaf reasoner paired with a dynamical/attractor or LLM-coupled adapter using `kinesis` and `science.models`) | *Designed here; next phase* |
| **Step 5** | **International Law Case Study** | Juridical reasoning on UNCLOS Article 121(3) under VCLT Articles 31–33 (multilingual authentic texts + divergent tribunal/state functors + gluing obstructions) and legislative drafting/amendment impact checks in `domains/law` and `domains/legislation` | *Designed here; next phase* |
| **Step 6** | **Humanist Evolutionary Legislation** | Evolutionary search (`heuresis`) over statutory/treaty revisions and interpretive reconciliations in `domains/legislation` (bridging `domains/law` and `domains/policy`), with MAP-Elites preservation of plural humanist criteria, sealed chronicles (`thesmos`/`archeion`), and Lean + categorical verification gating every candidate | *Planned domain registered; later phase* |

---

## 3. Architectural Placement and Dependency Order

The design strictly preserves Noetarium's three-tier architecture ([docs/architecture.md](../../../docs/architecture.md)) and every existing foundation's dependency invariants:

```
Works / Studies     applications/law-studio · category-studio · future legislation studio
                              │
Edges / API         api/cpp/science/{categories,semantics}.hpp
                    api/python/science/{lean,semantics}.py
                    visualization/js/categories/{draw,index}.js
                    formal/lean/  (Lean 4 + Mathlib library; built in WSL ext4 cache)
                              │
Domains             domains/law  (existing: jurisprudence, adjudication, evidence)
                    domains/policy (existing: institutions, trade-offs, interventions)
                    domains/legislation (PLANNED height-1 bridge over law + policy)
                              │
Foundations         foundations/hermeneia   (NEW: space-agnostic semantic reasoning &
                                             contextual syntax-tree meta-framework)
                      ├──► foundations/kategoria   (EXTENDED: factorization, sheaves,
                      │                             procedural, spaces, lean)
                      ├──► foundations/apodeixis   (EXTENDED: lean export & certificate)
                      ├──► foundations/archeion    (SHA-256 fixity & PROV provenance)
                      └──► foundations/morphe, calx
```

*Rationale for repository-structure alignment (`foundations/` vs `domains/`).* Noetarium separates domain-independent formal/mathematical machinery (`foundations/`) from substantive sciences, fields, and bridges (`domains/`). Formal deduction and proof checking live in `foundations/apodeixis`; abstract categorical verification lives in `foundations/kategoria`; semantic spaces and the contextual syntax-tree semantic reasoning meta-framework belong together in a new domain-independent foundation `foundations/hermeneia` (with clean internal modules `kernel`, `spaces`, `meta`, `reasoner`, `lean_bridge` so `spaces` and `meta`/`reasoner` could even graduate into sibling foundations later if reuse warrants it, honouring *modular, extensible, revisable*). Legislation itself is substantive and sits at the intersection of legal doctrine (`domains/law`) and institutional design/policy trade-offs (`domains/policy`); accordingly, `domains/legislation` is registered as a `planned` height-1 bridge domain (`kind: "bridge"`, `depends: ["law", "policy"]`) ready for Steps 5–6.

*Rationale for introducing `foundations/hermeneia`.* In Noetarium's existing DAG, `kategoria` and `apodeixis` are peers sitting directly on `morphe` and `calx`; neither depends on the other. An independent semantic reasoning framework must simultaneously require: (a) `kategoria` to certify that a semantic space category is algebraically well-formed and to check factorization, naturality, procedural order, and gluing; (b) `apodeixis` to evaluate formal logical consequences under explicit interpretive assumptions and check Lean certificates; and (c) `archeion` to seal source groundings, interpretation packages, and verification trails by content digest. Placing this framework in `foundations/hermeneia` leaves `kategoria`, `apodeixis`, `tekmerion`, `kinesis`, and `archeion` completely free of upward or cyclic dependencies, and keeps `hermeneia`'s own dependency footprint minimal (no `physis`, `tyche`, or `kinesis` required in its core—confirming structurally that no metric or numerical geometry is assumed).

*Rationale for `formal/lean/` and WSL ext4 caching.* Lean 4 and Mathlib are Apache 2.0 licensed (compatible with Noetarium's MIT licence, adopted explicitly in [ADR 0185](../../decisions/0185-lean-categorical-verification-and-hermeneia.md)). Placing Lean source files (`*.lean`, `lakefile.toml`, `lean-toolchain`, `lake-manifest.json`) in `formal/lean/` keeps the authoritative formal specification versioned inside the repository while keeping `foundations/` purely C++20 header-only libraries (zero I/O, zero subprocesses). Because Mathlib's prebuilt `.olean` cache occupies several gigabytes and Windows hosts may have constrained `C:` space alongside abundant WSL ext4 space, `api/python/science/lean.py` syncs only the lightweight `.lean`/manifest files into a WSL ext4 workspace (`~/.cache/noetarium-lean/`) for `lake build` and `lake env lean` execution.

---

## 4. Detailed Design of Step 1: Lean 4 Integration and Trusted Axiom Auditing

### 4.1 Lean 4 Workspace (`formal/lean/`)
- **Toolchain:** Pinned in `formal/lean/lean-toolchain` (`leanprover/lean4:v4.36.0`) with Mathlib4 pinned at `v4.36.0` in `formal/lean/lakefile.toml`.
- **Strict proof hygiene:** `autoImplicit = false` and `relaxedAutoImplicit = false` enabled workspace-wide; zero `sorry` permitted in any library module.
- **Trusted Kernel & Audit Layer (`Noetarium/Kernel/Verdict.lean`):**
  - Defines `AxiomKind` (standard Lean foundations: `propext`, `Classical.choice`, `Quot.sound` vs. declared interpretive assumptions vs. forbidden `sorryAx`).
  - Defines `InterpretationTag` (package ID, interpreter ID, source digest, grade, scope) attached to interpretive propositions so formal claims record *which* interpretation supplies *which* premise ($\Gamma_I \vdash P$).
  - Provides `#print axioms` integration and audit utilities consumed by `apodeixis::lean::Certificate` and `science.lean`.
- **Logic Bridge (`Noetarium/Logic/Sequent.lean`):**
  - Formalises interpretation-indexed derivability ($\Gamma \vdash_\iota \varphi$), monotonic premise extension, and the three standings (`Clear`, `Arguable`, `Untenable`) over a family of admissible interpretations $\mathcal{I}$, proving that `Clear` implies `Arguable` when $\mathcal{I}$ is non-empty and that strengthening premises preserves `Clear`.

### 4.2 Pure C++20 Codecs (`foundations/apodeixis/lean/`)
- `export.hpp`: Pure functions converting `apodeixis::syntax::Formula`, `Sequent`, and `apodeixis::interpretation::Case` into syntactically valid, self-contained Lean 4 source files. Supports two explicit modes:
  1. **Hypothesis mode (default, recommended):** every interpretive commitment enters as an explicit hypothesis parameter of the theorem (`(h_interp : ...)`), keeping the global environment axiom-free.
  2. **Tagged-axiom mode (audit trail):** interpretive readings enter as named Lean `axiom` declarations prefixed with `Noetarium.Interp.<id>`, followed by `#print axioms <thm>`, so Lean's kernel itself prints the exact subset of interpretations a conclusion depends on.
- `certificate.hpp`: Pure parser for Lean 4 compiler diagnostics and `#print axioms` output. Classifies axioms into `standard_axioms` (`propext`, `Classical.choice`, `Quot.sound`, `Lean.ofReduceBool`, `Lean.trustCompiler`), `declared_interpretive_axioms` (matching an expected allowlist), `undeclared_axioms`, and `sorry_detected`. Converts into `apodeixis::kernel::Verdict`:
  - `holds` iff exit code 0, zero errors, `sorry_detected == false`, and `undeclared_axioms.empty()`;
  - `undecided` if `sorry_detected == true`;
  - `fails` if compilation fails or an undeclared/untrusted axiom is introduced.

### 4.3 Edge Runner (`api/python/science/lean.py`)
- Discovers `lake` and `lean` natively (Linux/macOS) or via WSL (`~/.elan/bin`).
- Synchronises `formal/lean/` sources to the build directory (`NOETARIUM_LEAN_WORKDIR` or `~/.cache/noetarium-lean/`), never polluting `C:` or git with `.lake/`.
- Exposes:
  - `ensure_built()` — builds `Noetarium` with `lake build`;
  - `check_source(code, *, theorem_names=..., declared_axioms=...)` — runs `lake env lean` on a generated obligation module, parses diagnostics and `#print axioms`, computes SHA-256 hashes of source + toolchain + manifest, and returns a structured certificate dict matching `apodeixis::lean::Certificate`;
  - `verify_library()` — compiles the entire `Noetarium` library and audits every exported theorem for zero `sorryAx` and zero unexpected axioms.

---

## 5. Detailed Design of Step 2: Algebraic & Categorical Verification and Diagram Generation

Every construction in Step 2 is implemented **twice**—with exact mathematical alignment between them:
- **In `foundations/kategoria` (C++20):** decidable, finite, executable verification and counterexample search returning exact `kategoria::kernel::Verdict` witnesses and structured JSON views.
- **In `formal/lean/Noetarium/Category/` (Lean 4 + Mathlib):** general, universe-polymorphic, infinite-domain machine-checked theorems over `Mathlib.CategoryTheory`, plus verified concrete counterexamples.

### 5.1 Factorization, Quotients, Coarsest Stable Refinement, Universal-Algebra Descent, and Filtered Survival (`kategoria::factorization` & `Noetarium.Category.Factorization`)
Given spaces $H$ (historical configurations), $S$ (available expressions/evidence), $R$ (reconstructed characteristics), and $A$ (judgment outputs) with maps $e : H \to S$, $q : H \to R$, $j : H \to A$:

1. **Feature Recoverability (Theorem 2.1):** For surjective $e : H \to S$, there exists a unique $d : S \to R$ with $q = d \circ e$ iff the kernel pair $H \times_S H$ satisfies $e(h_1) = e(h_2) \implies q(h_1) = q(h_2)$.
   - *C++ verifier:* `verify_recoverability(e, q)` checks the kernel pair, constructs $d$ when valid, independently re-checks $q = d \circ e$, and returns the exact counterexample pair $(h_1, h_2)$ when recoverability fails.
2. **Judgment Sufficiency (Theorem 2.2):** For surjective $q : H \to R$, there exists a unique $\pi : R \to A$ with $j = \pi \circ q$ iff $q(h_1) = q(h_2) \implies j(h_1) = j(h_2)$. Together with Theorem 2.1, $j = \pi \circ d \circ e$.
3. **General Target-Category Epimorphism Assembly & Contextual Naturality (Theorem 2.3):** For functors $X, O, D : \mathcal{C} \to \mathcal{E}$ into **any** target category $\mathcal{E}$ (posets, sheaves, $\mathbf{Rel}$, manifolds, $\mathbf{Type}$) and natural transformations $q : X \Rightarrow O$ (componentwise epimorphisms) and $j : X \Rightarrow D$, any componentwise factor $d_c$ with $d_c \circ q_c = j_c$ assembles uniquely into a natural transformation (`assemble_epi` with zero axioms; `factor_unique_epi`), specialising over $\mathbf{Type}$ to the exact equivalence `natural_factor_iff`.
4. **Update Commutation, Coarsest Stable Refinement Quotient, and Finite Decision Horizon (Theorem 2.4):**
   - Given update $T : H \to H$ and surjective $q : H \to R$, a unique $\overline{T} : R \to R$ satisfies $q \circ T = \overline{T} \circ q$ iff $q(h_1) = q(h_2) \implies q(T(h_1)) = q(T(h_2))$, extending inductively over finite event sequences.
   - When an observation fails update commutation, **coalgebraic behavioural equivalence** `FutureEq` (agreement across all finite continuations $p : c \to d$) yields the universal **coarsest stable refinement quotient** $H / {\sim}$ (`stable_summary` in Lean 4; `coarsest_stable_refinement` in C++): every stable readout-preserving summary maps uniquely and surjectively onto $H / {\sim}$, finite depth-$n$ refinement (`atDepth_iff`, `all_depths_iff`) stabilises in at most $N - k$ rounds, and C++ returns an exact shortest separating event path for any separated pair.
5. **Relational Soundness, Filtered Survival Runs, and Joint Realisable Archives (Theorem 2.5):**
   - When deterministic $\overline{T}$ fails to exist (exemplified by $H=\{a,b,c\}, R=\{0,1\}, q(a)=q(b)=0, q(c)=1, T(a)=a, T(b)=T(c)=c$), the minimal induced relation $\overline{T}_{\min}$ satisfies relational soundness $q \circ T \subseteq \overline{T} \circ q$, yet step-wise soundness does not prevent spurious trajectories such as $0 \to 0 \to 1$.
   - Generalised to stage-by-stage evidentiary filters (`FilteredSchedule`, `DetailedRun`, `survives_iff` in Lean 4; `verify_filtered_survival` in C++): endpoint survival is equivalent to the existence of a complete concrete run witnessing every predecessor, transition, and intermediate filter.
   - For comparing two readouts $a : S \to A, b : S \to B$ without manufacturing spurious cross-combinations of projections, `JointArchive` / `build_joint_archive` builds the exact common-witness archive $\{(a(x), b(x)) : x \in S\}$ (`joint_universal`).
6. **Universal-Algebra Operation & Equation Descent:** An $I$-ary semantic operation `op : (I → S) → S` descends uniquely along a surjective readout $r : S \to K$ iff equal component readouts preserve the output readout (`operation_descent_iff` in Lean 4; `verify_operation_descent` in C++), in which case every finite algebraic term commutes with $r$ (`algTerm_preserved`) and every equational law transfers to $K$ (`equation_transferred`).

### 5.2 Grothendieck Sites, Sheaves, Gluing, and Čech $\check{H}^1$ Obstructions (`kategoria::sheaves` & `Noetarium.Category.Sheaf`)
- **Finite Site $(\mathcal{C}, J)$:** A finite category $\mathcal{C}$ with a collection of covering families $\{u_i : U_i \to U\}_{i \in I}$ (validated for target consistency, identity covers, and pullback/refinement stability where pullbacks exist).
- **Presheaf & Local Sections:** A contravariant functor $P : \mathcal{C}^{\mathrm{op}} \to \mathbf{FinSet}$ (or $\mathbf{Type}$ in Lean).
- **Locality (Separation) & Gluing (Descent):**
  - Checks whether any two global sections $s, t \in P(U)$ restricting identically along every $u_i$ must be equal.
  - Checks whether every **compatible local family** $\{s_i \in P(U_i)\}$ (agreeing on every overlap $W \to U_i, W \to U_j$ commuting over $U$, i.e. $P(p_1)(s_i) = P(p_2)(s_j)$) admits a unique global section $s \in P(U)$ with $P(u_i)(s) = s_i$.
  - On failure, returns a structured `GluingObstruction` naming the base object $U$, the cover, the local family, and whether failure is an *overlap incompatibility* (naming the overlap $W$ and mismatching values), a *gluing obstruction* (compatible locally, zero global sections), or a *locality failure* (multiple distinct global gluings).
- **Abelian Čech $\check{H}^0$ and $\check{H}^1$ Obstructions:**
  - Given a cover nerve $\mathcal{U} = \{U_0, \dots, U_{k-1}\}$ with non-empty pairwise/triple overlaps and integer (or $\mathbb{Z}/m$) transition differences $c_{ij}$ on overlaps:
    - Verifies the 1-cocycle condition $c_{ij} + c_{jk} - c_{ik} = 0$ on every triple overlap;
    - Decides whether $c \in \ker \delta^1$ lies in $\operatorname{im} \delta^0$ (i.e. $c_{ij} = g_j - g_i$ for some 0-cochain $g$) by exact integer linear algebra (Smith Normal Form / spanning-tree holonomy on the nerve graph + cycle consistency);
    - Returns the exact trivialising 0-cochain $g$ when $[c] = 0 \in \check{H}^1$, or a certified non-zero holonomy cycle witnessing $[c] \neq 0 \in \check{H}^1$!

### 5.3 Typed Procedural Path Categories and 2-Categorical Comparisons (`kategoria::procedural` & `Noetarium.Category.Procedural`)
- **Procedural Path Category $\mathcal{P}$:** Generated freely by a typed event quiver $(V, E, \mathrm{src}, \mathrm{tgt})$ where objects are procedural configurations and morphisms are composable finite event paths (preserving distinct histories with identical endpoints).
- **Transition Semantics Functors:** Both deterministic ($I : \mathcal{P} \to \mathbf{FinSet}$) and relational ($I : \mathcal{P} \to \mathbf{Rel}$), evaluating composite histories strictly by composition $I(e_n \circ \dots \circ e_1) = I(e_n) \circ \dots \circ I(e_1)$.
- **Commutativity & Noncommutativity Verifier:** Decides $I(p_1) = I(p_2)$ on parallel paths $p_1, p_2 : X \to Y$, returning the witness state $x \in I(X)$ where $I(p_1)(x) \neq I(p_2)(x)$ (verified on the canonical order-sensitive example $D(x)=\max(0, x-20), C(x)=\min(x, 90)$ where $C(D(100))=80 \neq 70=D(C(100))$).
- **2-Cells and Interchange Verification:** Represents strict 2-cells $\alpha : p \Rightarrow q$ (reasoned procedural revisions or natural transformations between semantic functors), checks vertical and horizontal composition, and verifies the 2-categorical interchange law $(\beta' \bullet \beta) \ast (\alpha' \bullet \alpha) = (\beta' \ast \alpha') \bullet (\beta \ast \alpha)$.

### 5.4 Algebraic Semantic-Space Contracts (`kategoria::spaces` & `Noetarium.Category.AlgebraicSpaces`)
- Defines a **Semantic Space Category** declaratively without assuming any metric:
  - **Base contract (mandatory):** underlying category $\mathcal{S}$ validated by `finite::validate` (C++) or Mathlib `CategoryTheory.Category S` (Lean 4).
  - **Opt-in algebraic capabilities (verified only when declared):**
    1. `order_enriched`: hom-sets carry a verified preorder/poset and composition is monotone (non-metric, e.g. Heyting lattices, authority preorders, refinement domains);
    2. `relational`: dagger/converse $(\cdot)^\dagger$ and intersection $\cap$ satisfying involution and modularity/allegory axioms (non-metric);
    3. `site_sheaf`: Grothendieck coverage supporting local-to-global descent (non-metric);
    4. `metric_lipschitz`: optional carrier metric $d : X \times X \to \mathbb{R}_{\ge 0}$ satisfying metric axioms (non-negativity, indiscernibles, symmetry, triangle inequality) and $L$-Lipschitz morphism certification;
    5. `open_dynamical`: state space $Z$, input $U$, observation $O$, transition relation $\Delta \subseteq Z \times U \times Z$, readout $\Omega \subseteq Z \times O$, and semantic adapter $A : O \to \mathcal{P}(S)$.
- **Alignment & Readout-Preserving Relational Comparisons:**
  - *Functorial alignment:* Given two semantic space categories $\mathcal{S}_1, \mathcal{S}_2$ and a functor $F : \mathcal{S}_1 \to \mathcal{S}_2$ with declared preserved properties (faithfulness, order monotonicity, Lipschitz bound), returns a `Verdict` certifying what is preserved and where alignment breaks.
  - *Readout-preserving relational comparison (`PreservesReadout`, `image_covered` in Lean 4; `verify_readout_preserving_relation` in C++):* Compares two heterogeneous semantic spaces $S_i, S_h$ via a relation $R \subseteq S_i \times S_h$ over a shared distinction $K$, explicitly separating preservation ($r_i(x) = r_h(y)$ on related pairs) from candidate coverage ($\forall x \in A,\, \exists y,\, (x, y) \in R$) so vacuous empty relations are never misread as complete alignments.
  - *Support envelopes & 4-valued partial identification (`PossibleOutcome`, `CommonOutcome`, `envelope_mono`, `singleton_transfer`, `SupportStatus` in Lean 4; `SupportStatus` & `RelationReport` in `hermeneia::kernel`):* Sound abstract-interpretation envelopes explicitly distinguishing empty support (`noSupport`, ruling out vacuous universal truth) from supported rule gaps (`gaps`).
- **Lean Export (`kategoria::lean`) & Proof-Carrying Lean Diagrams (`Noetarium.Category.Diagram`):** Pure C++20 emitter generates kernel-checkable Lean 4 proofs/refutations for finite factorisation and update squares; conversely, `Noetarium.Category.Diagram` defines proof-carrying `ProofStatus obligation` (`established (proof : obligation) | refuted (proof : ¬ obligation) | pending`) and `CollisionWitness` emitting JSON directly into `visualization/js/categories/proofs.js` so exported diagrams cannot misrepresent their verification status.

### 5.5 Diagram Generation (`visualization/js/categories/`)
Extends [visualization/js/categories/draw.js](../../../visualization/js/categories/draw.js) and [index.js](../../../visualization/js/categories/index.js) with four new pure SVG/HTML renderers driven by structured JSON views:
1. `svgFactorizationSquare` / `htmlFactorizationSquare` — renders factorization triangles ($H \xrightarrow{e} S \xrightarrow{d} R$, $q = d \circ e$) and commutative update squares ($H \xrightarrow{T} H, H \xrightarrow{q} R, R \xrightarrow{\overline{T}} R$), annotating holding commutation or highlighting counterexample pairs $(h_1, h_2)$ and spurious trajectories.
2. `svgRivalFunctors` / `htmlRivalFunctors` — renders two rival interpreter functors $I_1, I_2 : \mathcal{C} \to \mathcal{S}$ with natural transformation components where naturality holds and highlighted non-commuting naturality squares where attractors diverge.
3. `svgSheafGluing` / `htmlSheafGluing` — renders covers, overlaps, local sections, global glued sections, or highlighted gluing / Čech $\check{H}^1$ obstruction cycles.
4. `svgProceduralPaths` / `htmlProceduralPaths` — renders parallel procedural histories $p_1, p_2$ with their semantic transitions, commuting or noncommuting divergence witnesses, and 2-cell comparisons.

---

## 6. Detailed Design of Step 3: Space-Agnostic Semantic Reasoning Framework (`foundations/hermeneia` & `Noetarium.Semantics`)

### 6.1 Core Principle: Category-Parametric Reasoning Without Metric Lock-In
A semantic space is admitted for reasoning if and only if its category $\mathcal{S}$ passes categorical well-formedness (`kategoria::spaces::verify_space_category` in C++; `[SemanticSpaceCategory S]` in Lean 4). **No metric, norm, inner product, or smoothness is ever required.**

| Semantic Space Family | Metric? | Algebraic Capabilities | Typical Legal / Interpretive Use |
|---|---|---|---|
| **Discrete / Symbolic ($\mathbf{FinSet}$)** | No | Base category, limits | Exact classifications, deterministic rules |
| **Relational ($\mathbf{Rel}$)** | No | Base + relational/allegory | Ambiguity, underdetermined historical reconstructions |
| **Order / Heyting / Scott Domain ($\mathbf{Pos}$, $\mathbf{Heyt}$)** | No ($T_0$, non-Hausdorff) | Base + order-enriched | Partial authority, open texture refinement, comparative justification |
| **Grothendieck Site / Sheaf** | No | Base + site/sheaf | Overlapping jurisdictions, multilingual treaties (VCLT Art. 33), circuit splits |
| **Credal / Belief Space** | Optional | Base + order/convex | Imprecise probability, panels of disagreeing interpreters |
| **Metric / Normed / Smooth Manifold** | Yes (opt-in) | Base + metric/Lipschitz | LLM embeddings ($\mathbb{R}^n$), numerical diagnostics with Lipschitz enclosure certificates |
| **Open Dynamical / Hybrid System** | Optional | Base + open dynamical | Coupled human/LLM/institutional attractors, bifurcations, discrete procedural closure |

### 6.2 Modules of `foundations/hermeneia` (Pure C++20) and Contextual Syntax-Tree Meta-Framework

A key architectural insight—drawn from formal-language denotational and attribute-grammar semantics—is that semantic reasoning over composite expressions (statutory provisions, treaty clauses, procedural histories, or structured arguments) operates structurally over a **syntax tree** whose nodes carry two coupled semantic coordinates in an arbitrary admitted semantic category $\mathcal{S}$:

1. **Inherited downward context ($\Gamma_\downarrow$):** propagated from parent to each child via `propagate(op, parent_ctx, child_index)` (carrying jurisdictional scope, authentic language, precedent frame, or active interpretive canon);
2. **Synthesised upward semantics ($\llbracket v \rrbracket_\uparrow$):** computed bottom-up at leaves via `eval_leaf(sym, ctx)` and combined across child subtrees at every merge node via `merge(op, ctx, children_vals)` (an algebra over the syntax signature in $\mathcal{S}$—no metric assumed!).

Whenever child subtrees merge at an internal node $v$, a registered pipeline of **`CheckHook`s** fires a typed **`CheckEvent`** inspecting `(node, ctx, child_vals, merged_val)`. Each check hook decides typed **`Action`s**—`accept`, `annotate`, `request_external_proposal`, `escalate_to_lean`, `emit_obstruction`, or `halt_and_reject`—and appends structured **`EventReport`s** sealed into an `archeion` SHA-256 trace digest. Any external or neural/LLM model can plug in at merge nodes via the pure `ExternalProposalOracle` hook, whose output is **unconditionally clamped to `Grade::C`** (even if the oracle claims `Grade::A`) and audited by subsequent check hooks (e.g., triggering `escalate_to_lean` or `emit_obstruction`).

In `formal/lean/Noetarium/Semantics/MetaTree.lean`, the framework is machine-checked across both single-sorted hooked trees and **many-sorted finite-arity signatures** `Sorted.Signature I` (zero `sorry`, standard Lean axioms only):
- `evalTree_node`, `Sorted.eval_unique`: compositional recursion and pointwise uniqueness;
- `evalTree_natural` and two-law `Sorted.eval_transport` (`slotLaw` + `resultLaw`): explicitly separates context-propagation compatibility from local merge compatibility;
- `Sorted.eval_substitute`: replacing $t$ by $t'$ at a typed occurrence (`Occurrence`, `fill`, `focus`) preserves the root value whenever $t$ and $t'$ agree at the single inherited context `focus A frame ctx` reaching that hole;
- `Sorted.CategoryInterpretation.evalFunctor` (`evalMap_id`, `evalMap_comp`): when sort contexts $K_s$ and semantic values $V_s$ are categories and slot/merge operations are functors, every fixed well-sorted term $t$ induces a Mathlib functor $K_s \⥤ V_s$;
- `Sorted.SortChecker` (`check_erase`, `checked_source`): anti-silent-repair contract guaranteeing every accepted raw human/LLM tree erases verbatim back to the submitted syntax;
- `evalTreeWithChecks_fst_eq_evalTree`, `sound_hook_implies_trace_clean`, `failure_localizes_to_event`: observational purity, inductive soundness, and exact node-level failure localisation;
- `AuthorizedGate` (`schedule_idempotent`, `changed_requires_gate`, `replay_stale`, `unresolved_erasure_refutes_update`): formally separates idempotent trace-triggered review queueing from role/revision-gated context transitions, and proves that erasing the trace reason behind an unresolved (`none`) root verdict can destroy deterministic update descent!

The five pure C++20 modules of `foundations/hermeneia` are:
1. **`hermeneia::kernel`** (`kernel/include/hermeneia/kernel/package.hpp`):
   - `Grade` (`A`/`B`/`C`), `Assumption`, `Provenance`, `ReviewStatus`, optional institutional `AdoptionRecord` (strictly distinct from submission/proposal), explicit `true_means` polarity, 7-component `InterpretationPackage` (refusing neural/LLM packages claiming `Grade::A`/`B` or adoption records lacking authority/scope), `package_digest` (SHA-256 via `archeion::fixity`), 4-valued `SupportStatus` + `RelationReport` (distinguishing empty support from supported rule gaps), `lift_verdict`, and `FeedbackReport`.
2. **`hermeneia::spaces`** (`spaces/include/hermeneia/spaces/space.hpp`):
   - `SpaceKind`, opt-in `Capabilities`, `AdmittedSpace`, `admit_space(...)` (delegating categorical well-formedness to `kategoria::spaces`), `check_capabilities(...)`, `check_alignment(...)`, and `certify_lipschitz_enclosure(...)` (refused cleanly on non-metric spaces).
3. **`hermeneia::meta`** (`meta/include/hermeneia/meta/tree.hpp`):
   - `SyntaxNode`, many-sorted `SortSignature` + anti-silent-repair `check_tree_sorts`, `OccurrencePath` + `focus_context` + `substitute_at`, `MergeActionKind`, `CheckEventRecord`, `MergeCheckHook`, `ExternalProposalOracle` (enforcing `Grade::C` clamping), `EvaluationTrace` (with `archeion` SHA-256 digest), `MetaEvaluator`, and pure `AuthorizedTransitionGate` (`schedule_review`, `authorize_transition`).
4. **`hermeneia::reasoner`** (`reasoner/include/hermeneia/reasoner/framework.hpp`):
   - Pluggable `SemanticReasoner` abstract interface, `ReasonerRegistry` (enforcing space admission and capability gating), built-in reference adapters (`DeductiveInterpretationAdapter`, opt-in `LipschitzEnclosureAdapter`, and `ContextualTreeAdapter`), plus `compare_rival_interpreters(...)` certifying directional alignment vs incommensurability.
5. **`hermeneia::lean_bridge`** (`lean_bridge/include/hermeneia/lean_bridge/bridge.hpp`):
   - `export_package_obligation(...)` emitting Lean 4 modules importing `Noetarium` in explicit-hypothesis or tagged-axiom mode, and `audit_lean_result(...)` converting Lean kernel diagnostics and `#print axioms` output into audited `Verdict`s and `FeedbackReport`s.

### 6.3 API Composition & Deterministic Request-Bound External Provider Checking (`api/cpp/science/semantics.hpp`, `api/python/science/{lean,semantics}.py`)
- Exposes `factorization`, `update_square`, `stable_refinement`, `joint_archive`, `cech_h1`, `procedural_order`, `export_package`, and `audit_lean` via the compiled C++ engine (`api/cpp/engines/semantics/main.cpp`), orchestrating C++ computation → real Lean 4 verification → proof-carrying Lean `Diagram` export → `visualization/js/categories/proofs.js` SVG rendering.
- Provides deterministic SHA-256 request-bound verification of external/LLM provider submissions (`make_provider_request`, `check_provider_submission`), verifying exact request digest binding, duplicate-free witness sets on both sides, and 4-valued `SupportStatus`, returning one of four explicit dispositions: `accepted` (clamped at grade `C`), `rejected`, `needs_review`, or `missing`.

---

## 7. Implementation Status (Steps 4 and 5 Complete) and Roadmap for Step 6

Steps 1–5 are now implemented and verified across C++20, Lean 4 + Mathlib4, offline local neural/LLM edge reasoners, and standalone SVG proof diagrams ([ADR 0185](../../decisions/0185-lean-categorical-verification-and-hermeneia.md), [ADR 0187](../../decisions/0187-multi-space-reasoners-and-legislation-activation.md)):

- **Step 4 — Concrete Multi-Space Semantic Reasoners (Complete):**
  1. **Three non-metric pure C++20 adapters (`foundations/hermeneia/reasoner/include/hermeneia/reasoner/adapters.hpp`):**
     - `QualitativeSheafReasoner` (`site_sheaf`, metric-free): FinSet presheaf gluing, `overlap_mismatch` obstruction halting, exact abelian Čech $\check{H}^1$ holonomy cycles with Lean escalation, and ordered patch consultation `ReasoningTrajectory` traces;
     - `RelationalProceduralReasoner` (`relational`, metric-free): procedural path noncommutativity, update commutation vs minimal `Rel` lifting, spurious trajectory detection, automatic coarsest stable refinement ($H/{\sim}$), and joint realisable archives;
     - `DynamicalAttractorReasoner` (`open_dynamical`, metric-free): exact relational reachability over `OpenSystemSpec` $(\Delta, \Omega, A)$, absorbing basins, arrival-order bifurcation, and channel-filtering voice-silencing audits.
  2. **Real offline neural-network and local small-LLM edge reasoners (`api/python/science/neural_reasoner.py`):**
     - `LocalEmbeddingLipschitzReasoner` running real cached transformer encoders (`all-MiniLM-L6-v2` and `thenlper/gte-small`, `local_files_only=True`) on the unit sphere $\mathbb{S}^{383}$ with provable Cauchy–Schwarz Lipschitz constant $L = \|w_+ - w_-\|_2 \le 2$, cross-model readout comparison, `Grade::C` clamping, and machine-checked Lean 4 real-number threshold certificates (`lipschitz_threshold_certificate` / `lipschitz_enclosure_certificate`);
     - `LocalSmallLLMReasoner` running a real locally cached small LLM (`t5-small`) under a `science.models`-compatible provider interface, enforcing `Grade::C` clamping, anti-silent-repair (catching omitted statutory disjuncts and routing to `needs_review`), and SHA-256 request-bound verification (`check_provider_submission`).
- **Step 5 — International Law Case Study: UNCLOS Art. 121(3) and VCLT Arts. 31–33 (Complete):**
  - Activated `domains/legislation` (`status: draft`, height-1 bridge over `domains/law` and `domains/policy`) with pure C++20 modules `legislation::treaties` (juridical reasoning across 4 maritime feature profiles, rival 7-component packages, EN/FR/ZH Grothendieck site, 4-forum Čech $\check{H}^1$ obstruction, survey-vs-reclamation noncommutativity & $H/{\sim}$ refinement, joint realisable archive, epistemic voice-silencing trajectories, and Lean obligation export) and `legislation::drafting` (multi-dimensional amendment impact analysis across three UNCLOS drafting protocols `P1`, `P2`, `P3` bridging `law` and `policy::change`).
  - Verified 12 domain-specific theorems in `formal/lean/CaseStudies/UNCLOS121.lean` (separate `CaseStudies` Lean library keeping `Noetarium/` domain-independent; zero `sorry`, standard axioms only), exposed through `api/cpp/engines/legislation/main.cpp` and `api/python/science/legislation.py` with standalone SVG proof diagrams.
- **Step 6 — Humanist Evolutionary Legislation (Deferred Future Task):**
  - Connect `domains/legislation/drafting` with `heuresis::evolution` (MAP-Elites archives indexed by plural, non-collapsed humanist evaluative criteria), `thesmos` (sealed chronicles, constitutions, compacts), and `hermeneia` + Lean 4 verification gating every evolved legislative proposal so humans deliberate over explicit trade-offs, disturbed axioms, stakeholder voice trajectories, and verified counterexamples.

---

## 8. Verification Strategy

Every layer is verified independently and end-to-end:
1. **Lean 4 (`lake build` + `#print axioms` audit):** Every theorem in `formal/lean/Noetarium/` compiles under `autoImplicit = false`, zero `sorry`, standard Lean axioms only (`propext`, `Classical.choice`, `Quot.sound`).
2. **C++20 Foundations (`run-cpp.mjs`):**
   - `foundations/apodeixis` (existing 228 checks + new `lean` module checks);
   - `foundations/kategoria` (existing 268 checks + new `factorization`, `sheaves`, `procedural`, `spaces`, `lean` module checks);
   - `foundations/hermeneia` (comprehensive checks across `kernel`, `spaces`, `reasoner`, `lean_bridge` covering both non-metric and metric spaces).
3. **Visualisation (`visualization/tests/run-tests.mjs`):** Existing checks + new checks for factorization squares, rival functors, sheaf gluing/obstructions, and procedural path diagrams.
4. **Cross-Stack Integration (`api/tests/`):** C++ JSON engine → Lean 4 real kernel verification in WSL → `#print axioms` certificate parsing → SVG diagram generation.
5. **Infrastructure Invariants:** `node development/tools/check-dependencies.mjs` passes with zero violations.
