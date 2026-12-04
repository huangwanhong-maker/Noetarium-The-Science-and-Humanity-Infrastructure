# Legislation

*Status: draft (2026-11-29; [ADR 0185](../../development/decisions/0185-lean-categorical-verification-and-hermeneia.md)).* The domain of international treaty interpretation, lawmaking, statutory revision, and humanist evolutionary legislation. It stands as a height-1 bridge over `law` (facts, sources, norms, authority, precedent, doctrine) and `policy` (evidence-based theories of change and impact appraisal), on the foundations `hermeneia`, `kategoria`, `apodeixis`, `archeion`, `tekmerion`, `thesmos`, `heuresis`, `morphe`, and `calx`.

## 1. Purpose

Legislation is not merely the static application of enacted texts; it is the historical, contested, versioned transformation of norms that compresses a relational world into syntax while projecting desired futures. Keeping `domains/law` at height 0 (pure jurisprudence and judicial reasoning without policy dependencies) and placing `domains/legislation` as a bridge over `law` and `policy` mirrors `domains/diplomacy` (ADR 0132) and preserves Noetarium's acyclic domain order.

## 2. Modules

| Module | Holds | Status |
|---|---|---|
| [`treaties`](treaties/README.md) | Multilingual treaty authentication and reconciliation (VCLT Articles 31–33), rival 7-component interpretation packages, sheaf gluing and Čech $\check{H}^1$ obstructions, procedural survey/reclamation noncommutativity and coarsest stable refinement, joint realisable archives, epistemic procedural trajectories, and Lean 4 obligation export, anchored on UNCLOS Article 121(3) | draft |
| [`drafting`](drafting/README.md) | Versioned treaty protocols and legislative amendments (`P1`, `P2`, `P3`); multi-dimensional impact analysis unifying normative standing shifts, disturbed interpretation packages, legacy registry sufficiency, multilingual gluing, stakeholder voice trajectories, and `policy::change` causal appraisal | draft |
| [`scrutiny`](scrutiny/README.md) | A law and its variants read under strategies of emergence (readings declared, argued or conventional; conduct as the regimes several populations settle to, or pure equilibria), measured into declared spaces (amounts, shares, subsets, partitions, ladders, Pareto's order) and compared only as those spaces license: standings, pivots, history, the frontier and covering relation, loopholes by counterfactual closing, a sealed digest ([ADR 0211](../../development/decisions/0211-scrutiny-of-laws.md), proposed; [theory](theory/scrutiny.md)) | draft |
| `evolution` | Humanist evolutionary legislation: MAP-Elites search (`heuresis`) over candidate amendments under explicit plural evaluative criteria, gated by `hermeneia` + `kategoria` + Lean 4 verification and sealed in `archeion`/`thesmos` for human deliberation (Step 6, deferred) | planned |

## 3. Verification and Cross-Stack Integration

- Pure C++20 checks: `node domains/legislation/tests/run-tests.mjs` (138 checks: `treaties` 17, `drafting` 13, `humanitarian` 76 ([ADR 0196](../../development/decisions/0196-humanitarian-suffering-epistemic-bias-and-meta-legislation.md)), `scrutiny` 32).
- Machine-checked Lean 4 case study: [`formal/lean/CaseStudies/UNCLOS121.lean`](../../formal/lean/CaseStudies/UNCLOS121.lean) (12 theorems audited with `#print axioms`, zero `sorry`, standard Lean axioms only).
- Cross-stack API & offline neural/LLM integration: `api/python/science/legislation.py` and `api/tests/check_legislation_study.py` (uniting C++ `domains/legislation`, Lean 4, offline local neural/LLM Grade C reasoners, and standalone SVG proof diagrams).

## 4. Dependencies

- Domains: `law`, `policy`.
- Foundations: `calx`, `morphe`, `apodeixis`, `kategoria`, `archeion`, `tekmerion`, `thesmos`, `heuresis`, `hermeneia`, `nomos` (several populations, for `scrutiny`).
