# Editorial Source Record

Prepared for *Noetarium Analyses Topological Transit Modes, TASEP Corridors and Spectral Districts*, 26 December 2026, Asia/Tokyo.

## Scope

Urban-physics, spatial-topology and transport-calculus modules (`klimax::tasep_matrix_product`, `ploke::berry_phase_ssh_band`, `ploke::hodge_magnetic_helmholtz`, `ploke::fiedler_cheeger_partition`, `klimax::spectral_sis_epidemic_control`, `ploke::tropical_bellman_minplus`, `klimax::fisher_kpp_traveling_wave`, `ploke::zigzag_persistence_modules`, `ploke::spectral_graph_sparsifier`, `klimax::contact_thermodynamics`, `hermeneia::facility_location_no_money`) and their `domains/urban-science` realizations on [main at a46d98af80](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/a46d98af802e121e1f25602b8a84d8aa17f4059d).

## Calculations and checks

- **TASEP corridor (`Room 105`, `TasepAndHawkesLaws.lean`):** At `alpha = 0.3, beta = 0.6, L = 10`, phase = `LD`, `rho = 0.3`, `J = 0.21`, maximal-current plateau `J_max = 1/4`, finite-size MC current `(L+2)/(4L+2) = 2/7 = 0.285714`, particle-hole current & density errors `0.0`, shock jump `0.4`.
- **SSH topological transit (`Room 113`, `BerrySshAndRoughHestonLaws.lean`):** At `v = 1, w = 2`, winding number `nu = 1`, Zak phase `pi`, bulk gap `2|w-v| = 2.0`, edge decay ratio `v/w = 0.5`, penetration length `1/ln(2) = 1.442695`, edge-bulk residual `0.0`.
- **Helmholtz–Hodge urban wind (`Room 120`, `ClincherAndHelmholtzLaws.lean`):** On the discrete toroidal grid at `grad=1, curl=1, harm=(1.5, 0.5)`, `E_grad = 12`, `E_curl = 12`, `E_harm = 10`, `E_total = 34`, Parseval error `0.0`, `d1 d0` cochain error `0.0`, max orthogonality error `0.0`.
- **Fiedler–Cheeger districts (`Room 127`, `CheegerAndMyersonSattLaws.lean`):** On the 2-clique bridge graph at `w = 1`, `h(G) = 1/7 = 0.142857`, `lambda_2 = 0.204666`, Cheeger lower bound `0.102333`, upper bound `0.639791`, Fiedler residual `2.3e-16`, exact bisection recovered.
- **Urban transit SIS (`Room 124`, `CournotAndSisLaws.lean`):** On 9-spoke star vs ring at `tau = 0.5`, `tau_c(star) = 1/3`, `tau_c(ring) = 1/2`, fragility ratio `1.5`, star hub endemic `5/11 = 0.454545`, ring endemic `0.0`.
- **Min-plus transit calculus (`Room 125`, `MinPlusAndNoetherLaws.lean`):** At `b = 6, r = 2, R = 3, T = 3`, PBOO delay `5.0` vs naive `7.166667` (saving `2.166667`), max backlog `12`, inf-conv error `0.0`.
- **Fisher–KPP sprawl (`Room 117`, `KppAndQuantumOtLaws.lean`):** At `r = 2, D = 2`, `c_min = 4.0`, Ablowitz–Zeppetella wave speed `4.082483`, ODE residual `2.22e-16`.
- **Facility siting (`Room 108`, `ContactAndFacilityLaws.lean`):** On `[0, 2, 4, 10]`, 1-facility median cost `12` (`0` manipulation gain), 2-facility optimal `4` vs endpoints `6` (`1.5x` ratio, deterministic worst-case bound `2.0`).
- All quantities pass exact SymPy parity in `api/tests/check_foundational_econ_urban.py` (`1,265/1,265`).

## Illustrations

| Plate | Archive copy relative to docs/news | Public original |
| --- | --- | --- |
| Fig 1 | `assets/2026-12-26-tasep-ssh-helmholtz-cheeger-urban-physics.png` | [2026-12-26-tasep-ssh-helmholtz-cheeger-urban-physics.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/a46d98af802e121e1f25602b8a84d8aa17f4059d/docs/news/assets/2026-12-26-tasep-ssh-helmholtz-cheeger-urban-physics.png) |

The public PNG returned HTTP 200 (`image/png`) on 26 December 2026 and matches the archived copy byte for byte. The offline edition at `assets/2026-12-26-noetarium-analyzes-topological-transit-modes-tasep-corridors-and-spectral-districts.html` embeds the same image.

## Relevant commit

| Commit | Change |
| --- | --- |
| [a46d98af80](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/commit/a46d98af802e121e1f25602b8a84d8aa17f4059d) | Octal-256 Milestone: 256 pure C++20 algebraic-physics modules, 68 pure-Init Lean 4.36.0 libraries (2,300 theorems), 1,265 SymPy parity checks, 128-room zero-CDN Meta-Foundations Workbench & 13 Gate-7 monographs (ADRs 0294–0358) |
