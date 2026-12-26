# ADR 0313: Wave R 2025–2026 Frontier Meta-Foundations — Non-Hermitian Skin Effect, Graph Schrödinger Bridges, Gromov Hyperbolicity & GW₂, and Non-Orientable Simplicial Contagion

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `foundations/ploke/non_hermitian_skin`, `foundations/klimax/schrodinger_bridges`, `foundations/ploke/gromov_hyperbolicity_gw`, `foundations/hermeneia/nonorientable_simplicial`, `formal/lean/Noetarium/NonHermitianBridge/`, `formal/lean/Noetarium/GromovSimplicial/`

## Context

A live 2025–2026 literature survey across arXiv (`math.AT`, `math-ph`, `econ.TH`, `physics.soc-ph`, `cs.GT`) identified four rapidly advancing mathematical-physics and algebraic-topology formalisms with direct explanatory power in economics and urban science:

1. **Non-Hermitian Hatano–Nelson Skin Effect & PT-Symmetric Exceptional Points** (`ploke::non_hermitian_skin`): Non-reciprocal hopping chains whose open-boundary spectra remain purely real via exact imaginary-gauge similarity transformation $S^{-1} H S$ while all bulk eigenstates collapse exponentially onto a boundary whenever the periodic-boundary Bloch loop carries non-zero topological winding $W(E_b) \ne 0$.
2. **Discrete Graph & Network Schrödinger Bridges** (`klimax::schrodinger_bridges`, Yasuda & Onishi 2025; 2026 graph Schrödinger bridges): Exact Fortet–Sinkhorn dynamic entropic optimal transport minimizing $D_{\mathrm{KL}}(\Pi \| \mathrm{diag}(\mu_0) K^M)$ along reversible graph Markov kernels with mass-conserving Chapman–Kolmogorov intermediate interpolation.
3. **Gromov $\delta$-Hyperbolicity & Coordinate-Free Gromov–Wasserstein-2 Geometry** (`ploke::gromov_hyperbolicity_gw`, 2025–2026 urban transit GW vulnerability and market graph matching): Exact 4-point Gromov $\delta$-hyperbolicity ($\delta = 0$ on trees vs. $\delta > 0$ on cycles/grids) paired with permutation-minimized coordinate-free $\mathrm{GW}_2(X, Y)$ structural distortion.
4. **Non-Orientable Condorcet Surface Topology & Higher-Order Simplicial Explosive Contagion** (`hermeneia::nonorientable_simplicial`, Livson–Pritam–Prokopenko `arXiv:2601.07283`; Iacopini–Petri–Barrat–Latora 2019–2026): First Stiefel–Whitney orientation cocycle $w_1 \in H^1(K; \mathbb{Z}_2)$ separating non-orientable Condorcet preference cycles ($w_1 = 1$, $\chi(\mathbb{RP}^2)=1 \to \chi(S^2)=2$) from orientable rankings ($w_1 = 0$), paired with 2-simplex group-reinforcement SIS contagion exhibiting discontinuous first-order saddle-node hysteresis below the pairwise threshold whenever $\beta_2 > \mu$.

## Decision

Implement all four 2025–2026 frontier meta-foundations as strictly pure, zero-I/O, header-only C++20 libraries (`-std=c++20 -O2 -Wall -Wextra -Werror`), wire them into their foundation `CMakeLists.txt` files, and machine-verify their governing theorems in two standalone pure-`Init` Lean 4.36.0 proof libraries:

- `formal/lean/Noetarium/NonHermitianBridge/SkinAndSchrodingerLaws.lean` (`N01`–`N35`, 35 theorems — proving exact Hatano–Nelson similarity Hermiticity, strict OBC < PBC spectral gap $(t_R+t_L)^2 - 4 t_R t_L = (t_R - t_L)^2 > 0$, PT-symmetric discriminant transitions, and exact Chapman–Kolmogorov bridge mass conservation).
- `formal/lean/Noetarium/GromovSimplicial/HyperbolicityAndExplosiveLaws.lean` (`K01`–`K35`, 35 theorems — proving universal tree $\delta = 0$, $\delta(C_4)=1$, exact $\mathrm{GW}_2^2(C_4, P_4) = 1/2$, Condorcet $w_1 = 1$ double-cover Euler doubling, and the universal simplicial explosive contagion saddle-node identity $\mu - \beta_1^{\mathrm{SN}} = (\sqrt{\beta_2} - \sqrt{\mu})^2 > 0$ + exact cubic SIS equilibrium & tangent derivative vanishing).

## Verification

- All four C++20 unit test suites compile and pass with `-std=c++20 -O2 -Wall -Wextra -Werror`.
- Both Lean 4.36.0 libraries (`70` theorems) verify with `0` Mathlib imports, `0` `sorry`, `0` warnings, and `0` errors (**20 standalone libraries = 700 pure-`Init` theorems total**).
