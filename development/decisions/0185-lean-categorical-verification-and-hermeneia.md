# 0185. Lean 4 Verification Bridge, Algebraic and Categorical Verification Extensions, and hermeneia (Space-Agnostic Semantic Reasoning)

- **Status:** Accepted, provisionally
- **Date:** 2026-11-29
- **Decided by:** Antigravity, at the user's goal setting on branch `legislation-formal-semantics` following the design discussion recorded in `.tmp-working-space-legislation-dont-commit/discussion.md` and formalised in [the design record](../ideas/2026-11-29-formal-semantic-verification-and-legislation/design.md).

## 1. Context

Recent formalisations of legislation in Lean 4 show the value of machine-checked executable statutory models for detecting drafting defects and quantitative discontinuities, while exposing a deeper limitation: verifying inferences inside a flat formal model leaves interpretive choices hidden inside the translation layer. Legislation compresses a high-dimensional historical relational spacetime into syntax, and interpretation reconstructs selected characteristics sufficient for judgment through the coupled dynamics of an interpreter (human, institutional, dynamical, or neural).

Noetarium already provides decidable logic and interpretation-indexed derivability (`apodeixis`, ADR 0112), finite computational category theory (`kategoria`, ADR 0100), evidence and construal (`tekmerion`, ADR 0112/0126), archives and provenance (`archeion`, ADR 0113), dynamical systems (`kinesis`, ADR 0103), and the law domain (`domains/law`, ADR 0113/0121/0127/0133). Three foundational capabilities were missing to support algebraically sound, interpretation-aware formal verification and future international-law and evolutionary-legislation work:

1. **A real proof-assistant kernel (Lean 4 + Mathlib)** behind owned Noetarium interfaces, resolving Open Decision 2 of `apodeixis` without compromising the purity (zero I/O) of the C++ foundations.
2. **Categorical and algebraic verification of the interpretive gap**—factorisation for recoverability and judgment sufficiency, contextual naturality, update commutation, relational soundness and trajectory realisability, Grothendieck sites/sheaves with explicit gluing and Čech $\check{H}^1$ obstructions, typed procedural path categories with noncommutativity and 2-cells, algebraic semantic-space contracts, and diagram generation for these structures.
3. **An independent, space-agnostic semantic reasoning framework** that verifies categorical well-formedness of semantic spaces without restricting them to metric or smooth spaces (admitting discrete, relational, poset/Heyting, sheaf, credal, and opt-in metric/dynamical spaces alike), packages interpretations with explicit assumptions and provenance, and returns structured counterexample feedback.

## 2. Decision

1. **Adopt Lean 4 + Mathlib as a pluggable verification backend (`formal/lean/`).**
   - Lean 4 and Mathlib4 (Apache 2.0, compatible with Noetarium's MIT licence) are adopted explicitly under Architecture §1.5 (*Own the interfaces, borrow the implementations*).
   - The Noetarium Lean 4 library lives in `formal/lean/` (`Noetarium.*`), pinned via `lean-toolchain` and `lakefile.toml`, with `autoImplicit = false` and zero `sorry`.
   - `api/python/science/lean.py` runs `lake`/`lean` in a WSL ext4 staging cache (`~/.cache/noetarium-lean/`) so Mathlib's `.olean` cache never consumes Windows `C:` space or pollutes git.
   - `foundations/apodeixis` gains a pure C++20 module `lean` (`export.hpp`, `certificate.hpp`) emitting Lean 4 proof obligations with explicit interpretive hypotheses or tagged axioms and parsing compiler diagnostics and `#print axioms` reports into `Verdict`s (refusing `sorryAx` and undeclared axioms).

2. **Extend `foundations/kategoria` and mirror general theorems in `formal/lean/Noetarium/Category/`.**
   - `kategoria` gains five pure C++20 modules: `factorization` (finite maps, `Rel`, kernel-pair recoverability, judgment sufficiency, contextual naturality, update commutation, relational soundness, trajectory realisability), `sheaves` (finite Grothendieck sites, locality/gluing verification, obstruction witnesses, exact abelian Čech $\check{H}^0/\check{H}^1$ obstruction checks), `procedural` (typed path categories, deterministic and relational transition functors, noncommutativity witnesses, strict 2-cells and interchange checks), `spaces` (algebraic semantic-space categories explicitly allowing non-metric spaces, opt-in metric/Lipschitz verification, cross-space alignment verification), and `lean` (pure Lean 4 emitter).
   - `formal/lean/Noetarium/Category/` proves the corresponding general, infinite-domain theorems over Mathlib (`Factorization`, `Sheaf`, `Procedural`, `AlgebraicSpaces`) with verified counterexamples and the numerical-to-formal Lipschitz enclosure certificate theorem.
   - `visualization/js/categories/` gains SVG/HTML diagram generators for factorization/update squares, rival functors with naturality breakage, sheaf gluing/obstructions, and procedural path comparisons.

3. **Found `foundations/hermeneia` (provisional name) and `formal/lean/Noetarium/Semantics/{MetaTree,Framework}.lean`.**
   - `hermeneia` (*ἑρμηνεία*, interpretation) is an independent pure C++20 foundation depending only on `calx`, `morphe`, `kategoria`, `apodeixis`, and `archeion`—preserving every existing foundation's dependency invariants and requiring no metric or dynamical library in its core.
   - Its five modules (`kernel`, `spaces`, `meta`, `reasoner`, `lean_bridge`) provide provenance- and fixity-sealed `InterpretationPackage`s, categorical admission of both non-metric (discrete, relational, order/Heyting lattice, site/sheaf, open dynamical) and opt-in metric/Lipschitz semantic spaces, a **contextual syntax-tree semantic reasoning meta-framework** (`meta` + `Noetarium.Semantics.MetaTree`: downward context propagation $\Gamma_\downarrow$, upward semantic merge $\llbracket v \rrbracket_\uparrow$, merge-triggered check events/actions/reports, and grade-`C`-clamped external/LLM proposal hooks), a capability-checked `ReasonerRegistry`, cross-interpreter alignment/incommensurability checks, structured bidirectional counterexample feedback, and Lean 4 bridge verification.
   - `api/cpp/science/semantics.hpp`, `api/cpp/engines/semantics/main.cpp`, and `api/python/science/semantics.py` compose `kategoria`, `apodeixis::lean`, `hermeneia`, `science.lean`, and `visualization/js/categories/proofs.js` at the API edge.
4. **Register `domains/legislation` as a `planned` height-1 bridge domain over `domains/law` and `domains/policy`.**
   - Aligns strictly with Noetarium's `foundations/` vs `domains/` separation: domain-independent semantic spaces and reasoning live in `foundations/hermeneia`, while substantive legislative drafting, international treaty analysis (Step 5), and humanist evolutionary legislation (Step 6) belong in `domains/legislation` bridging legal doctrine (`law`) and institutional/policy trade-offs (`policy`).

## 3. Alternatives Considered

- **Re-implementing a Lean-like dependent-type prover in C++.** Rejected: a fresh prover lacks Mathlib's category theory, topology, sheaves, and analysis, whereas bridging real Lean 4 + Mathlib behind pure C++ codecs delivers both fast finite C++ counterexample search and industrial-strength infinite-domain kernel verification.
- **Placing the semantic reasoning framework inside `tekmerion` or `apodeixis`.** Rejected: `apodeixis` does not depend on `kategoria` (and vice versa), and `tekmerion` is specialised to evidential reasoning and carries heavy statistical/dynamical dependencies (`tyche`, `peira`, `nomos`, `physis`, `kinesis`, `heuresis`). A dedicated foundation `hermeneia` sitting strictly on `{calx, morphe, kategoria, apodeixis, archeion}` keeps semantic reasoning general, lightweight, and explicitly free of metric or probabilistic lock-in.
- **Requiring semantic spaces to be metric spaces or smooth manifolds ($\mathbb{R}^n$).** Rejected: order-theoretic, Heyting/domain-theoretic, relational, and Grothendieck-site spaces are inherently non-metric (often non-Hausdorff $T_0$) and central to legal and normative interpretation; metric/Lipschitz and dynamical/manifold structures enter as opt-in algebraic capability layers.

## 4. Consequences

- Noetarium gains an end-to-end verified formal stack across C++20, Lean 4 + Mathlib, Python API, and SVG diagram generation, developed on branch `legislation-formal-semantics` with full design and handoff documentation.
- All existing foundation invariants and `check-dependencies.mjs` rules remain unbroken (`hermeneia` registered in `CMakeLists.txt` and `FOUNDATION_DEPENDS`).
- Concrete multi-space reasoners (Step 4), the UNCLOS Art. 121(3) / VCLT Arts. 31–33 international-law and treaty-drafting case study (Step 5), and humanist evolutionary legislation (Step 6) can now be built directly on stable, tested interfaces.
- **Provisional:** the foundation name `hermeneia` (and its future extraction into a standalone submodule repository), the pinned Lean 4 / Mathlib tag `v4.36.0`, and the exact JSON schemas of the new diagram views.
