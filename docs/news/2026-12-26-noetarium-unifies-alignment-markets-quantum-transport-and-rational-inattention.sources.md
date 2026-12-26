# Editorial Source Record

Prepared for *Noetarium Unifies Alignment Markets, Quantum Transport and Rational Inattention*, 26 December 2026, Asia/Tokyo.

## Scope

Frontier algebraic-physics, quantum-information, social-herding and incentive-design modules (`domains/economics/ai_alignment_incentive_markets`, `phainein::blahut_arimoto_capacity`, `phainein::quantum_wasserstein_ot`, `klimax::curie_weiss_mean_field`, `ploke::cluster_algebra_positivity`, `phainein::universal_portfolio_cover`, `hermeneia::kidney_exchange_cycles`, `klimax::hawkes_self_exciting`, `klimax::noether_growth_conservation`) and their domain realizations on [main at a46d98af80](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/a46d98af802e121e1f25602b8a84d8aa17f4059d).

## Calculations and checks

- **AI alignment incentive markets (`Room 77`, `AlignmentAndLeakageLaws.lean`):** Optimal transfers `(0, -3.5, -1, -3.5)`, utilities `(0, 0, 0, 1.5)`, one-sided IC regret `0.0` vs naive sandbagging regret `1.0`, principal surplus `6.5` vs pooling `2.25` (`+4.25` gain), counterfeiting blocked, nested cyclical monotonicity certified.
- **Blahut–Arimoto rational inattention (`Room 121`, `InattentionAndCurieWeissLaws.lean`):** At `p = 0.25`, `C_BA = 0.18872187554086706` bits vs exact `1 - H_2(0.25) = 0.18872187554086717`, convergence error `1.11e-16`, sandwich gap `5.55e-17`.
- **Quantum Wasserstein OT (`Room 118`, `KppAndQuantumOtLaws.lean`):** At Bloch coordinates `r_x = 0.6, s_z = 0.8`, trace distance `T = 0.5`, Uhlmann fidelity `F = 0.74`, Fuchs–van de Graaf bounds `0.139767 <= 0.5 <= 0.509902`, Bures squared distance `0.279535`, commutator Frobenius norm `0.339411`.
- **Curie–Weiss herding (`Room 122`, `InattentionAndCurieWeissLaws.lean`):** At `beta = 1.5, J = 1`, `m* = 0.858560`, self-consistency error `0.0`, free-energy gain `0.076796` below disordered phase.
- **Fomin–Zelevinsky A2 cluster positivity (`Room 109`, `ClusterAndSparsifierLaws.lean`):** From positive seeds `(2, 3)`, exact period-5 pentagon sequence `(2, 3, 2, 1, 1, 2, 3)`, closure & Laurent errors `0.0`, LGV determinant `6.0`.
- **Cover universal portfolio (`Room 115`, `CoverAndTtcLaws.lean`):** On `(u=2, d=0.5)`, buy-and-hold wealth `1.0` vs optimal CRP `1.125` (`b* = 0.5`), 1-cycle universal `1.083333`, 2-cycle universal `1.175`, regret `0.074298 <= 0.804719`.
- **Barter housing TTC (`Room 116`, `CoverAndTtcLaws.lean`):** Mode 0 yields unique core allocation `(1, 2, 0, 3)` in `2` rounds with `0` blocking coalitions, `0` Pareto-dominating alternatives and welfare rank gain `+6`.
- **Hawkes orderbook (`Room 106`, `TasepAndHawkesLaws.lean`):** At `mu = 2, alpha = 3, beta = 5`, branching ratio `n = 0.6`, stationary intensity `5.0`, expected cluster size `2.5`, asymptotic Fano factor `6.25`.
- **Sato–Noether growth (`Room 126`, `MinPlusAndNoetherLaws.lean`):** At `A = 0.08, rho = 0.04, k0 = 10`, growth `g = 0.04`, saving rate `0.5`, `I1 = 0.04`, `I2 = 25.0`, max drift `3.56e-15`, Weitzman NNP `0.083709` (error `0.0`).
- All quantities pass exact SymPy parity in `api/tests/check_foundational_econ_urban.py` (`1,265/1,265`).

## Illustrations

| Plate | Archive copy relative to docs/news | Public original |
| --- | --- | --- |
| Fig 1 | `assets/2026-12-26-quantum-ot-inattention-curieweiss-cluster-frontier.png` | [2026-12-26-quantum-ot-inattention-curieweiss-cluster-frontier.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/a46d98af802e121e1f25602b8a84d8aa17f4059d/docs/news/assets/2026-12-26-quantum-ot-inattention-curieweiss-cluster-frontier.png) |

The public PNG returned HTTP 200 (`image/png`) on 26 December 2026 and matches the archived copy byte for byte. The offline edition at `assets/2026-12-26-noetarium-unifies-alignment-markets-quantum-transport-and-rational-inattention.html` embeds the same image.

## Relevant commit

| Commit | Change |
| --- | --- |
| [a46d98af80](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/commit/a46d98af802e121e1f25602b8a84d8aa17f4059d) | Octal-256 Milestone: 256 pure C++20 algebraic-physics modules, 68 pure-Init Lean 4.36.0 libraries (2,300 theorems), 1,265 SymPy parity checks, 128-room zero-CDN Meta-Foundations Workbench & 13 Gate-7 monographs (ADRs 0294–0358) |
