# ADR 0360: Wave BM — Rényi Divergence Tail-Risk Aggregation & Gale–Shapley School Choice vs Boston Mechanism

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 131–132`, Modules `261–264`)

## Context

Tail-sensitive risk aggregation requires one-parameter divergence families interpolating monotonically from Bhattacharyya/Hellinger ($\alpha = 1/2$) through Kullback–Leibler ($\alpha = 1$) and $\chi^2$ ($\alpha = 2$) to worst-case max-divergence ($\alpha \to \infty$) while respecting the Data Processing Inequality. Simultaneously, urban school-choice mechanisms exhibit a sharp institutional separation between immediate-acceptance (Boston) assignment, which permits justified envy and strategic gaming, and Gale–Shapley Deferred Acceptance (DA), which certifies stability, strategyproofness, and Knuth–Conway lattice polarization.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains:

1. `phainein::renyi_divergence_sandwiched` (`foundations/phainein/renyi_divergence_sandwiched/include/phainein/renyi_divergence_sandwiched.hpp`) — Exact Rényi $\alpha$-divergence engine certifying order monotonicity ($D_{1/2} \le D_1 \le D_2 \le D_\infty$), Bhattacharyya–Hellinger bridge, $\ln(1 + \chi^2)$ exact identity, skew symmetry $(1-\alpha)D_\alpha(P\|Q) = \alpha D_{1-\alpha}(Q\|P)$, coarse-graining Data Processing Inequality contraction, and tensor-product additivity.
2. `economics::renyi_tail_risk_aggregation` (`domains/economics/renyi_tail_risk_aggregation/include/economics/renyi_tail_risk_aggregation.hpp`) — Stressed-regime portfolio tail-risk realization quantifying tail amplification ratio $D_\alpha / D_{\mathrm{KL}}$ and coarse-reporting information loss.
3. `hermeneia::gale_shapley_deferred_choice` (`foundations/hermeneia/gale_shapley_deferred_choice/include/hermeneia/gale_shapley_deferred_choice.hpp`) — Exact 4-student, 3-school comparative matching engine running Boston, Student-Proposing DA, and School-Proposing DA across Abdulkadiroğlu–Sönmez instability/manipulation and Knuth–Conway lattice-polarization modes, with exhaustive unilateral manipulation verification over all 24 misreports.
4. `urban::school_choice_boston_vs_da` (`domains/urban-science/school_choice_boston_vs_da/include/urban/school_choice_boston_vs_da.hpp`) — Urban school-district realization comparing justified-envy blocking counts and strategic gamability between Boston and Deferred Acceptance.

## Verification

- **Lean 4.36.0 (`#70`):** `formal/lean/Noetarium/RenyiSchoolChoice/RenyiAndDeferredAcceptanceLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `131–132` in `applications/meta-foundations-lab`.
