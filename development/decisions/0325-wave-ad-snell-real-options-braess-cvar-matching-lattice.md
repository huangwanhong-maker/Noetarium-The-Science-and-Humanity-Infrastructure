# ADR 0325: Wave AD Meta-Foundations — Snell Real Options, Effective Resistance Braess, Coherent CVaR Duality, and Stable Matching Lattices

- **Status:** Accepted (2026-12-26)
- **Category:** Meta-Foundations (`foundations/klimax`, `foundations/ploke`, `foundations/phainein`, `foundations/hermeneia`)
- **Formal Verification:**
  - `formal/lean/Noetarium/SnellBraessResistance/RealOptionsAndBraessLaws.lean` (`R01`–`R35`, 35 pure-`Init` Lean 4.36.0 theorems)
  - `formal/lean/Noetarium/CvarMatchingLattice/CoherentRiskAndMatchingLaws.lean` (`C01`–`C35`, 35 pure-`Init` Lean 4.36.0 theorems)

## Context

To complete the $128 = 2^7$ algebraic-physics architecture across all four Noetarium pillars, four canonical foundational theories in stochastic optimal stopping, spectral network physics, coherent tail risk, and order-theoretic matching theory must reside as domain-neutral, zero-I/O pure C++20 meta-foundations:

1. **`klimax::snell_real_options` (`foundations/klimax/snell_real_options`):** Exact Dixit–Pindyck continuous-time irreversible real-options free boundary (characteristic root $\beta_1 = 2$, trigger $X^* = \frac{\beta_1}{\beta_1 - 1} I = 2I = 20.0$, exact value matching & smooth pasting residuals $< 10^{-14}$, waiting premium $F(12) = 3.6 > \mathrm{NPV}(12) = 2.0$), paired with discrete-time Cox–Ross–Rubinstein binomial Snell envelope optimal stopping ($p = 5/9$, early-exercise premium `0.5471`, zero supermartingale/dominance violation).
2. **`ploke::effective_resistance_braess` (`foundations/ploke/effective_resistance_braess`):** Spectral Moore–Penrose Laplacian pseudoinverse $L^+$, exact Foster topological invariant $\sum_e w_e R_{\mathrm{eff}}(e) = n - 1 = 3$ both before and after link insertion, exact Rayleigh monotonicity on the asymmetric Wheatstone bridge ($R_{\mathrm{eff}}(s, t): 3/4 \to 7/10$), contrasted directly against selfish Wardrop Braess travel-time degradation ($3/2 \to 2$, $\mathrm{PoA} = 4/3$) and its exact marginal-cost Pigouvian congestion-toll cure ($T_{\mathrm{Pigou}} = 3/2$).
3. **`phainein::coherent_cvar_duality` (`foundations/phainein/coherent_cvar_duality`):** Artzner–Delbaen–Eber–Heath coherent risk axioms exposing exact Value-at-Risk subadditivity failure ($\mathrm{VaR}_{0.95}(L_1 + L_2) = 100 > 0 = \mathrm{VaR}(L_1) + \mathrm{VaR}(L_2)$ for two independent $p = 4\%$ bonds) versus Rockafellar–Uryasev primal-dual coherent Conditional Value-at-Risk ($\mathrm{CVaR}_{0.95}$ drops from $160$ to $103.2$, saving $56.8$ or $35.5\%$, primal-dual error $\le 1.42 \times 10^{-14}$).
4. **`hermeneia::stable_matching_lattice` (`foundations/hermeneia/stable_matching_lattice`):** Gale–Shapley Deferred Acceptance and exhaustive enumeration of the $4 \times 4$ Knuth–Conway distributive lattice (exact $10$ stable matchings, proposer/receiver polarization swing $1.0 \leftrightarrow 4.0$, closed pointwise join/meet and distributivity across all $1{,}000$ triples), plus exhaustive $5! = 120$-assignment verification of the $5 \times 4$ Rural Hospitals Theorem leaving applicant `#4` universally unmatched across all $10$ stable matchings.

## Decision

Implement all four pure header-only C++20 modules with zero I/O, CMake wiring across all four `foundations/` pillars, `-std=c++20 -O2 -Wall -Wextra -Werror` test binaries, and 70 machine-checked pure-`Init` Lean 4.36.0 theorems (`R01`–`R35` and `C01`–`C35`), advancing the formal proof base to **33 standalone Lean libraries / 1,140 theorems** with zero Mathlib dependencies and zero `sorry`s.
