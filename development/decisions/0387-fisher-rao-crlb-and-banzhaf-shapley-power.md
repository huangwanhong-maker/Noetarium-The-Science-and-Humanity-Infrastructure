# ADR 0387: Fisher–Rao Poincare Geodesic Metric, Cramer–Rao Lower Bound, and Shapley–Banzhaf Council Power (Wave CN, Ops 185–186)

- **Date:** 2026-12-26
- **Status:** Accepted and Verified (Phase VII 3,500-Theorem / 376-Module Milestone)
- **Epistemic Grade:** Register R (Pure-Init Lean 4.36.0 + Pure Zero-I/O C++20 + SymPy Exact Parity)

## Decision

Implements exact Gaussian Fisher information, Cramer–Rao efficiency dominance over sample medians (`2/pi`), and exact hyperbolic Poincare half-plane Fisher–Rao geodesic distance (`phainein::fisher_rao_cramer_rao_bound` -> `economics::fisher_efficiency_macro_est`), paired with exact 4-district Shapley–Shubik (`24` permutations) and Banzhaf (`16` coalitions) voting power indices with dummy-voter detection (`hermeneia::banzhaf_shapley_power_index` -> `urban::metropolitan_council_power`).

## Verification Anchor

- **Lean 4.36.0:** `formal/lean/Noetarium/FisherBanzhaf/FisherRaoCrlbAndVotingPowerLaws.lean` (#101, 35 theorems) — zero Mathlib, zero `sorry`/`admit`, zero `axiom`, zero warnings.
- **C++20:** Header-only zero-I/O modules compiled under `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`.
- **SymPy & Workbench:** Exact symbolic parity checks and zero-CDN interactive Rooms `185–186` in `applications/meta-foundations-lab`.
