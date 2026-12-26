# ADR 0364: Wave BQ — Freund–Schapire Hedge Minimax Learning & Spence–Cho–Kreps Labor Signaling

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 139–140`, Modules `277–280`)

## Context

Repeated adversarial market interaction via Freund–Schapire Hedge / Multiplicative Weights Update guarantees sublinear regret $\mathcal{O}(1/\sqrt{T})$ whose exact sum across both players upper-bounds—and in zero-sum games identically equals—the empirical von Neumann Nash duality gap. In asymmetric labor markets, Michael Spence's signaling continuum admits an infinite band of separating equilibria alongside zero-education pooling; the Cho–Kreps Intuitive Criterion eliminates both pooling and over-signaling to isolate the Riley least-cost credential even when pooling strictly Pareto-dominates separation above $\lambda^* = 1 - \theta_L / \theta_H$.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains:

1. `phainein::matrix_multiplicative_weights` (`foundations/phainein/matrix_multiplicative_weights/include/phainein/matrix_multiplicative_weights.hpp`) — Exact coupled Hedge / MWU solver on asymmetric zero-sum diagonal games $L = \mathrm{diag}(1, r)$ certifying exact minimax value $V^* = r/(1+r)$, saddle-point invariance, Hoeffding regret bounds, and exact Freund–Schapire zero-sum duality gap equality.
2. `economics::hedge_regret_zero_sum_nash` (`domains/economics/hedge_regret_zero_sum_nash/include/economics/hedge_regret_zero_sum_nash.hpp`) — Strategic inspection/trading realization tracking empirical Nash convergence and $\ell_1$ distance to exact equilibrium strategies.
3. `hermeneia::spence_signaling_separating` (`foundations/hermeneia/spence_signaling_separating/include/hermeneia/spence_signaling_separating.hpp`) — Exact Spence single-crossing signaling engine certifying the separating band $[e_{\min}, e_{\max}]$ of width $(\theta_H - \theta_L)^2$, binding low-type IC, Cho–Kreps deviation witnesses breaking all pooling equilibria, and the exact Pareto-inefficiency threshold factorization $w_{\mathrm{pool}} - u_H^{\mathrm{Riley}} = (\theta_H - \theta_L)(\lambda - (1 - \theta_L/\theta_H))$.
4. `economics::spence_labor_credential_signaling` (`domains/economics/spence_labor_credential_signaling/include/economics/spence_labor_credential_signaling.hpp`) — Labor-market credential realization measuring Riley education investment, deadweight signaling waste, and net social welfare.

## Verification

- **Lean 4.36.0 (`#74`):** `formal/lean/Noetarium/HedgeSpence/HedgeMinimaxAndSpenceSignalingLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `139–140` in `applications/meta-foundations-lab`.
