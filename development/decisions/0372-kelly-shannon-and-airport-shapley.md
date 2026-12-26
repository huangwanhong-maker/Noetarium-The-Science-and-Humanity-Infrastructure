# ADR 0372: Wave BY — Kelly-Shannon Value of Side Information & Littlechild-Owen Airport Runway Shapley Core

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — 320-Module / 160-Room / 2,900-Theorem Expansion (`Ops 155–156`, Modules `309–312`)

## Context

Kelly (1956) and Cover-Thomas proved that in fair-odds horse-race markets, the optimal log-wealth compounding gain unlocked by side information $Y$ equals the Shannon mutual information $I(X; Y)$ bit-for-bit without loss: $\Delta g^* = g^*(X \mid Y) - g^*(X) = I(X; Y)$. In cooperative infrastructure finance, the Littlechild-Owen (1973) airport runway cost-sharing game admits an exact $O(n)$ nested incremental Shapley formula that coincides identically with the $n!$-permutation marginal average, satisfies exact budget balance, and lies strictly inside the Core for all $2^n - 1$ non-empty coalitions.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules:

1. `phainein::kelly_shannon_side_info` — Exact binary-symmetric side-information Kelly optimizer certifying exact 1-for-1 equality between Bayes-posterior optimal log-growth gain and Shannon mutual information $H_2(Y) - H_2(q)$.
2. `economics::value_of_side_information_kelly` — Quantitative investment information-value realization reporting compounding gain in bits/round and 10-round wealth compounding multipliers.
3. `hermeneia::shapley_airport_cost_game` — Exact 4-class Littlechild-Owen nested Shapley engine cross-checked against all $4! = 24$ marginal-contribution permutations and all $15$ non-empty coalition Core inequalities.
4. `urban::airport_runway_cost_sharing` — Metropolitan airport tier-charging realization certifying zero blocking coalitions and exact budget efficiency.

## Verification

- **Lean 4.36.0 (`#83`):** `formal/lean/Noetarium/KellyAirport/KellySideInfoAndAirportShapleyLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O, exact SymPy parity & Rooms `155–156`.
