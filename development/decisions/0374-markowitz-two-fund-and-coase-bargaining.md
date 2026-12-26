# ADR 0374: Wave CA & Phase IV Capstone — Markowitz Two-Fund Separation, Coase Property-Rights Bargaining & 320-Module / 2,900-Theorem Synthesis

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — **320-Module / 160-Room / 86-Library / 2,900-Theorem Seal** (`Ops 159–160`, Modules `317–320`)

## Context

Markowitz (1952) and Merton (1972) established that the entire risky mean-variance efficient frontier is an exact hyperbola spanned linearly by two portfolios (Global Minimum Variance and Max-Sharpe Tangency), while combining the tangency fund with a risk-free asset yields the dominating Capital Market Line. Coase (1960) proved that with zero transaction costs ($\kappa = 0$), decentralized bilateral bargaining reaches the exact first-best / Pigouvian-tax output $q^* = (a-c-d)/b$ regardless of whether legal rights sit with the polluter or victim, whereas positive transaction friction $\kappa > 0$ breaks invariance by an exact wedge $q_P - q_V = 2\kappa / b$ and creates strictly positive deadweight loss.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules sealing the **320-module (160 meta + 160 domain)** Phase IV milestone:

1. `phainein::markowitz_efficient_frontier` — Exact analytical 2-asset Merton hyperbola solver computing $(A, B, C, \Delta)$, GMV portfolio dominating both individual assets, Max-Sharpe Tangency KKT solution, and Two-Fund Separation weights.
2. `economics::markowitz_two_fund_separation` — Portfolio construction realization reporting Capital Market Line risk reductions and zero-residual KKT & hyperbola audits.
3. `hermeneia::coase_theorem_bargaining` — Exact bilateral Coasean bargaining solver contrasting Laissez-Faire, First-Best, Pigouvian Tax ($\tau^* = d$), Polluter-Rights ($q_P$), Victim-Rights ($q_V$), 50/50 Nash transfers, and transaction-cost wedge $2\kappa / b$.
4. `urban::coase_externality_property_rights` — Urban land-use & industrial-externality property-rights realization sweeping transaction friction $\kappa \in [0, d]$.

## Verification

- **Lean 4.36.0 (`#85` & Capstone `#86`):**
  - `formal/lean/Noetarium/MarkowitzCoase/MarkowitzFrontierAndCoaseBargainingLaws.lean` (35 pure-`Init` theorems)
  - `formal/lean/Noetarium/PhaseIV320Capstone/ThreeTwentyModuleSynthesisLaws.lean` (20 pure-`Init` capstone theorems — sealing **EXACT `2,900` theorems across `86` pure-`Init` Lean libraries**, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O across all transitive headers, **1,585/1,585 SymPy exact parity checks**, **160/160 live Workbench endpoints** & headless Chrome Visual QA.
