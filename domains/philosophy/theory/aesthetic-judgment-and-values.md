# Value-Based Argumentation & Reflective Aesthetic Judgment

*Theory note for [`domains/philosophy`](../README.md) (`philosophy::values`, `philosophy::aesthetics`). Verified numerically by three C++20 suites and formally proved in [`formal/lean/Noetarium/Philosophy/AestheticJudgment.lean`](../../../formal/lean/Noetarium/Philosophy/AestheticJudgment.lean) (`A01`–`A32`).*

## 1. Bench-Capon (2003) Value-Based Argumentation Frameworks (`philosophy::values`)

Standing directly on `apodeixis::argumentation::Framework`, a Value-Based Argumentation Framework (VAF) associates every argument $a \in A$ with a promoted value $\mathrm{val}(a) \in V$. For an audience carrying a strict preference order $\succ$ on $V$, an attack $(a, b)$ succeeds as a defeat iff $\mathrm{val}(b) \not\succ \mathrm{val}(a)$.

- **Objective vs. Subjective Acceptance:** Exhaustive evaluation over all $|V|!$ total audiences partitions arguments into *objectively acceptable* (accepted by every audience), *subjectively acceptable* (accepted by at least one audience), and *universally indefensible* (Lean theorems `A01`–`A08`).
- **Partial Audience Orders & Agreement:** Supports incomplete value orderings (honoring genuine value incommensurability) and computes exact cross-audience agreement rates over grounded extensions.

## 2. Plural Aesthetic Judgment, Hodge Decomposition & Quotient Towers (`philosophy::aesthetics`)

Aesthetic judgment is irreducibly non-scalar: collapsing plural artistic or scientific registers (clarity, rigor, originality, elegance, epistemic honesty) into a single weighted sum systematically destroys incomparability and cyclic tension.

- **Non-Scalar Pareto Frontiers (`A09`–`A14`):** Computes exact Pareto-undominated frontiers, dominance DAG edges, and incomparability rates across plural register vectors.
- **Exact Discrete Helmholtz–Hodge Decomposition on $K_n$ (`A15`–`A22`):** Any skew-symmetric pairwise comparative judgment matrix $Y_{ij} = -Y_{ji}$ decomposes uniquely and orthogonally into an exact transitive gradient flow $Y_{\text{grad}} = \delta_0 \phi$ (where $\phi_i = \frac{1}{n}\sum_k Y_{ik}$) and a divergence-free Condorcet cyclic curl component $Y_{\text{curl}} = Y - Y_{\text{grad}}$, satisfying exact orthogonality $\langle Y_{\text{grad}}, Y_{\text{curl}}\rangle = 0$ and exact Pythagorean energy conservation $\|Y\|^2 = \|Y_{\text{grad}}\|^2 + \|Y_{\text{curl}}\|^2$.
- **Cross-Judge Alignment & Debt of Generativity:** Two judges $Y^{(A)}, Y^{(B)}$ are compared separately along their transitive gradient cosines, their cyclic curl cosines, their Kendall $\tau$ rank correlation, and the provenance-weighted *Debt of Generativity* share distinguishing human-endorsed (Grade A) from unverified synthetic evaluations.
- **Three-Step Aesthetic Quotient Tower (`A23`–`A32`):** Quantifies information loss across successive coarsenings $q_1 \preceq q_2 \preceq q_3$ via strictly monotonic conditional residue entropies $H_1 \le H_2 \le H_3$ and blindness rates.
