# ADR 0362: Wave BO — 2-Wasserstein Fréchet Barycenters & Rubinstein Alternating-Offers Bargaining

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 135–136`, Modules `269–272`)

## Context

Combining multimodal urban travel-time distributions via naive Euclidean mixtures produces spurious bimodal variance blurring, whereas the Agueh–Carlier 2-Wasserstein Fréchet barycenter preserves unimodal shape along a constant-speed displacement geodesic—and the variance inflation gap equals the exact Fréchet transport objective $\lambda(1-\lambda)W_2^2(\mu_1, \mu_2)$. In non-cooperative bargaining theory, Rubinstein's infinite-horizon alternating-offers game selects a unique immediate-agreement subgame-perfect equilibrium whose continuous-time impatience limit converges to the Binmore–Rubinstein–Wolinsky asymmetric Nash solution.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains:

1. `phainein::sinkhorn_barycenter_wasserstein` (`foundations/phainein/sinkhorn_barycenter_wasserstein/include/phainein/sinkhorn_barycenter_wasserstein.hpp`) — Exact Gaussian / Bures–Wasserstein Fréchet barycenter engine certifying the variance-inflation identity $\mathrm{Var}_{\mathrm{mix}} - (\sigma_\lambda^*)^2 = \lambda(1-\lambda)W_2^2(\mu_1,\mu_2)$, constant-speed geodesic interpolation, and Agueh–Carlier Bures fixed-point residual.
2. `urban::wasserstein_multimodal_barycenter` (`domains/urban-science/wasserstein_multimodal_barycenter/include/urban/wasserstein_multimodal_barycenter.hpp`) — Multimodal rail-plus-bus travel-time fusion instrument quantifying spurious mixture blurring against sharp optimal-transport dispersion.
3. `hermeneia::rubinstein_alternating_bargaining` (`foundations/hermeneia/rubinstein_alternating_bargaining/include/hermeneia/rubinstein_alternating_bargaining.hpp`) — Exact Rubinstein SPE engine certifying Shaked–Sutton indifference equations, zero-delay Pareto efficiency, symmetric first-mover premium, Binmore–Rubinstein–Wolinsky continuous-time asymmetric Nash limit, and 40-round finite backward-induction convergence.
4. `economics::rubinstein_subgame_bargaining` (`domains/economics/rubinstein_subgame_bargaining/include/economics/rubinstein_subgame_bargaining.hpp`) — Firm–worker wage-surplus bargaining realization exposing equilibrium share splits, patience advantage ratios, and continuous-time Nash benchmarks.

## Verification

- **Lean 4.36.0 (`#72`):** `formal/lean/Noetarium/BarycenterRubinstein/WassersteinBarycenterAndRubinsteinLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `135–136` in `applications/meta-foundations-lab`.
