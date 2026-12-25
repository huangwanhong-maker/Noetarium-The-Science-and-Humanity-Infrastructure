# Propositional Semantics, Minimal Inconsistent Subsets, and ASPIC+ Attack Induction

*Companion note to `philosophy::logic` ([ADR 0290](../../../development/decisions/0290-geodesy-rotation-seafloor-histology-and-aspic-logic-wave7.md)). Machine-checked theorems `G15`–`G20` live in [`RotationSeafloorKroghAndLogicLaws.lean`](../../../formal/lean/Noetarium/GeodesyHistologyLogic/RotationSeafloorKroghAndLogicLaws.lean).*

## 1. Exact Finite-Signature Classical Propositional Semantics

A propositional formula $\varphi$ over finite atom signature $\Sigma$ ($|\Sigma| \le 20$) is evaluated exactly across all $2^{|\Sigma|}$ Boolean valuations $v : \Sigma \to \{\bot, \top\}$:
- **Satisfiability / Consistency:** $\Gamma$ is consistent iff $\exists v$ with $v(\gamma) = \top$ for all $\gamma \in \Gamma$.
- **Tautology:** $\models \varphi$ iff $\{\neg\varphi\}$ is unsatisfiable.
- **Semantic Entailment (Deduction Theorem):** $\Gamma \models \varphi \iff \Gamma \cup \{\neg\varphi\}$ is unsatisfiable.
- **Minimal Inconsistent Subsets (MUS):** $M \subseteq \Gamma$ is an MUS iff $M$ is unsatisfiable and every proper subset $M' \subsetneq M$ is satisfiable. Every unsatisfiable finite premise set admits at least one MUS, and every MUS pinpoints an irreducible logical conflict.

## 2. ASPIC+ Structured Argumentation onto `apodeixis::argumentation::Framework`

Following Modgil & Prakken (2014), each structured argument $A_i$ carries fallible ordinary premises $\mathrm{Prem}_o(A_i)$, an optional defeasible top rule name $r(A_i)$ (empty if the top inference is strict), a propositional conclusion $\mathrm{Conc}(A_i)$, and an optional undercut target rule name. Three canonical attack relations are induced automatically onto an abstract Dung framework (`apodeixis::argumentation::Framework`):

1. **Rebuttal:** $A_i$ rebuts $A_j$ iff $r(A_j) \neq \emptyset$ (defeasible top rule) and $\{\mathrm{Conc}(A_i), \mathrm{Conc}(A_j)\}$ is unsatisfiable. Strict-conclusion arguments cannot be rebutted directly; contrary defeasible arguments rebut symmetrically.
2. **Undercutting:** $A_i$ undercuts $A_j$ iff $A_i$ explicitly negates the applicability of $A_j$'s defeasible top rule $r(A_j)$. Unlike rebuttal, undercutting is asymmetric and defeats $A_j$ without requiring $\neg\mathrm{Conc}(A_j)$.
3. **Undermining:** $A_i$ undermines $A_j$ iff $\mathrm{Conc}(A_i)$ is mutually inconsistent with at least one ordinary premise $\pi \in \mathrm{Prem}_o(A_j)$.

Grounded acceptability is then computed directly by `apodeixis::argumentation::grounded`, cleanly uniting logical content (`philosophy::logic`) with abstract argumentation semantics (`apodeixis::argumentation`).

## 3. Epistemic Grades

- **Grade A (exact):** Soundness and completeness of exhaustive Boolean valuation over finite propositional signatures, MUS minimality, Modus Ponens / Contraposition / De Morgan tautologies, and exact ASPIC+ attack classification.
