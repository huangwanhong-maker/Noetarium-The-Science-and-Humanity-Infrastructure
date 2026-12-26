# Editorial Source Record

Prepared for *Noetarium Maps Non-Ergodic Wealth, Interbank Cascades and Bilateral Trade Limits*, 26 December 2026, Asia/Tokyo.

## Scope

Algebraic economics and mechanism-design modules (`klimax::ergodicity_time_average`, `ploke::eisenberg_noe_lattice`, `phainein::divisia_gauge_curvature`, `hermeneia::algorithmic_contract_design`, `hermeneia::cournot_bertrand_duality`, `hermeneia::myerson_satterthwaite_trade`, `hermeneia::budget_constrained_clincher`, `klimax::rough_volatility_volterra`, `hermeneia::bezout_nash_algebraic`) and their `domains/economics` realizations on [main at a46d98af80](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/a46d98af802e121e1f25602b8a84d8aa17f4059d).

## Calculations and checks

- **Ergodicity & Kelly (`Rooms 101`, `ErgodicityAndContractLaws.lean`):** At `r_up = 0.50, r_dn = 0.40`, `g_ens(1) = ln(21/20) > 0`, `g_time(1) = (1/2) ln(9/10) < 0`, exact Kelly `f* = 1/4`, `g_time(f*) = (1/2) ln(81/80) > 0`.
- **Eisenberg–Noe lattice (`Room 103`, `ClearingAndGaugeLaws.lean`):** On the 4-bank 50%-interbank cycle at `e0 = 1`, Knaster–Tarski top/bottom iteration yields unique `p* = (86/15, 118/15, 134/15, 142/15)`, 4 defaulting banks, total shortfall `8.0`, contagion multiplier `2.0`, greatest-least gap `< 1e-12`.
- **Divisia gauge (`Room 104`, `ClearingAndGaugeLaws.lean`):** At `dw = 0.25, dx = 0.80, phi = 0.50`, `oint A = int_S F = 1/5`, Stokes error `0.0`, Cobb–Douglas holonomy `0.0`, numeraire gauge-invariance error `0.0`.
- **Singh–Vives duality (`Room 123`, `CournotAndSisLaws.lean`):** At `M = 12, gamma = 0.5`, `pi_C = 576/25`, `pi_B = 64/3`, gap `128/75 > 0`; at `gamma = -0.5`, `pi_C = 64 < pi_B = 1728/25`, gap `-128/25 < 0`.
- **Myerson–Satterthwaite (`Room 128`, `CheegerAndMyersonSattLaws.lean`):** On `Uniform[0,1]^2`, `W_FB = 1/6`, `BB(0) = -1/6`, `BB(1/4) = 0`, `W_SB = 9/64`, efficiency ratio `27/32`, information deadweight loss `5/192`.
- All quantities pass exact SymPy parity in `api/tests/check_foundational_econ_urban.py` (`1,265/1,265`).

## Illustrations

| Plate | Archive copy relative to docs/news | Public original |
| --- | --- | --- |
| Fig 1 | `assets/2026-12-26-ergodicity-eisenberg-divisia-myerson-satterthwaite.png` | [2026-12-26-ergodicity-eisenberg-divisia-myerson-satterthwaite.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/a46d98af802e121e1f25602b8a84d8aa17f4059d/docs/news/assets/2026-12-26-ergodicity-eisenberg-divisia-myerson-satterthwaite.png) |

The public PNG returned HTTP 200 (`image/png`) on 26 December 2026 and matches the archived copy byte for byte. The offline edition at `assets/2026-12-26-noetarium-maps-non-ergodic-wealth-interbank-cascades-and-bilateral-trade-limits.html` embeds the same image.

## Relevant commit

| Commit | Change |
| --- | --- |
| [a46d98af80](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/commit/a46d98af802e121e1f25602b8a84d8aa17f4059d) | Octal-256 Milestone: 256 pure C++20 algebraic-physics modules, 68 pure-Init Lean 4.36.0 libraries (2,300 theorems), 1,265 SymPy parity checks, 128-room zero-CDN Meta-Foundations Workbench & 13 Gate-7 monographs (ADRs 0294–0358) |
