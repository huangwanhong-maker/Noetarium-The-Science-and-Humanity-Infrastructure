# ADR-0391: Arrow-Pratt CRRA Risk Premium & Gabaix-Gibrat Zipf City-Size Law (Wave CR, Ops 193–194)

- **Status:** Accepted
- **Date:** 2026-12-26
- **Modules:** `phainein::arrow_pratt_risk_aversion` -> `economics::certainty_equivalent_crra` (Op 193); `klimax::gibrat_kesten_zipf_tail` -> `urban::city_size_zipf_law` (Op 194)
- **Lean Spine:** `formal/lean/Noetarium/ArrowPrattZipf/ArrowPrattAndZipfTailLaws.lean` (#106, 70 pure-Init theorems)

## Decision
Pair exact Arrow-Pratt absolute/relative risk aversion and certainty-equivalent insurance pricing (`pi_AP ≈ 0.5*A(W)*sigma^2`) with Gabaix's reflective-barrier Brownian steady-state Zipf law (`zeta = 1/(1 - s_min)`) for metropolitan rank-size scaling.
