# 0001. Founding hermeneia: Space-Agnostic Semantic Spaces and Contextual Semantic Reasoning

- **Status:** Accepted, provisionally (2026-11-29).
- **Date:** 2026-11-29
- **Decided by:** Antigravity, under the infrastructure's [ADR 0185](../../../../development/decisions/0185-lean-categorical-verification-and-hermeneia.md).

## 1. Context

`apodeixis` provides formal logic, proof checking, and derivation under interpretation ($\Gamma \vdash_\iota \varphi$); `kategoria` provides computational category theory, factorisation, sheaves, procedural paths, and semantic space contracts. Neither depends on the other. An independent semantic reasoning layer needs both—certifying that a semantic space category is well-formed (without requiring any metric), evaluating syntax trees under inherited context with merge-triggered check events and actions, packaging interpretations with explicit assumptions and `archeion` digests, and exporting obligations to Lean 4.

## 2. Decision

Found `foundations/hermeneia` on `{calx, morphe, kategoria, apodeixis, archeion}` with five header-only C++20 modules in dependency order: `kernel`, `spaces`, `meta`, `reasoner`, and `lean_bridge`. Its general theorems are machine-checked in `formal/lean/Noetarium/Semantics/{MetaTree,Framework}.lean`.

## 3. Consequences

Heterogeneous reasoning models (non-metric relational/order/sheaf engines, deductive engines, dynamical attractors, and LLM proposal adapters) share one algebraically sound, provenance-audited interface ready for Step 4 concrete reasoners, Step 5 international law case studies, and Step 6 evolutionary legislation.
