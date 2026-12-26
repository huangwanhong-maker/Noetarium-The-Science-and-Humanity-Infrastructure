# ADR 0386: Myerson Auction Revenue Equivalence and Ramsey–Cass–Koopmans Saddle-Path Dynamics (Wave CM, Ops 183–184)

- **Date:** 2026-12-26
- **Status:** Accepted and Verified (Phase VII 3,500-Theorem / 376-Module Milestone)
- **Epistemic Grade:** Register R (Pure-Init Lean 4.36.0 + Pure Zero-I/O C++20 + SymPy Exact Parity)

## Decision

Certifies exact Myerson Revenue Equivalence (`E[R] = V_max*(n-1)/(n+1)`) across first-price sealed-bid, second-price Vickrey, and all-pay auctions (`hermeneia::vickrey_revenue_equivalence` -> `economics::auction_revenue_equivalence`), paired with exact Ramsey–Cass–Koopmans optimal growth Modified Golden Rule (`k* < k_GR`), Jacobian determinant negativity, and unique saddle-path eigenvalues `lambda_s < 0 < lambda_u` (`klimax::ramsey_cass_koopmans_saddle` -> `economics::ramsey_saddle_path_capital`).

## Verification Anchor

- **Lean 4.36.0:** `formal/lean/Noetarium/VickreyRamsey/RevenueEquivalenceAndRamseySaddleLaws.lean` (#100, 35 theorems) — zero Mathlib, zero `sorry`/`admit`, zero `axiom`, zero warnings.
- **C++20:** Header-only zero-I/O modules compiled under `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`.
- **SymPy & Workbench:** Exact symbolic parity checks and zero-CDN interactive Rooms `183–184` in `applications/meta-foundations-lab`.
