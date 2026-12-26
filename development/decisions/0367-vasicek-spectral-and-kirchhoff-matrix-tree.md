# ADR 0367: Wave BT — Vasicek / Ornstein–Uhlenbeck Spectral Yield Curves & Kirchhoff Matrix-Tree Grid Redundancy

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — 320-Module / 160-Room / 2,900-Theorem Expansion (`Ops 145–146`, Modules `289–292`)

## Context

Mean-reverting interest rates follow the Ornstein–Uhlenbeck process whose Fokker–Planck generator carries exact Hermite eigenvalues $\lambda_n = n\theta$ and yields Vasicek's closed-form affine term structure with strict convexity bias $\sigma^2/(2\theta^2)$ lowering infinite-maturity yields below $\bar{r}$. In urban network reliability, Kirchhoff's Matrix-Tree Theorem equates the reduced Laplacian determinant $\det L_{\mathrm{red}}$ with the exact weighted spanning-tree polynomial $\tau(G) = 4(1+w)(1+c)$, governing Foster edge-inclusion probabilities and Rayleigh redundancy monotonicity.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules:

1. `klimax::ornstein_uhlenbeck_spectral` — Exact OU transition mean/variance, Hermite spectral gap $\theta$, Vasicek affine bond pricing $P(0,T) = A(T)e^{-B(T)r_0}$, convexity adjustment, and analytical Riccati ODE certification.
2. `economics::vasicek_yield_curve_spectral` — Fixed-income term-structure realization reporting term spreads, convexity basis points, and bond duration $B(T)$.
3. `ploke::laplacian_kirchhoff_spanning` — Explicit $3\times 3$ reduced Laplacian determinant matching all 16 weighted spanning trees of $K_4$, Foster sum $\sum p_e = 3$, and chord effective resistance $R_{\mathrm{eff}}(0,2) = 1/(1+w)$.
4. `urban::spanning_tree_grid_redundancy` — Urban utility-grid redundancy instrument measuring tree multiplicity over a 4-node ring and diagonal link criticality.

## Verification

- **Lean 4.36.0 (`#78`):** `formal/lean/Noetarium/VasicekKirchhoff/VasicekAndKirchhoffTreeLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O, exact SymPy parity & Rooms `145–146`.
