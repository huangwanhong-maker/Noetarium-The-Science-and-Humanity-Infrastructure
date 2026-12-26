# ADR 0321: Wave Z — Risk-Sensitive HJBI Duality, O(2) Cellular Sheaf Diffusion, Submodular Lovász Curvature & Bethe–Hessian Spectral Phase Transitions

- **Status:** Accepted & Verified (`-std=c++20 -O2 -Wall -Wextra -Werror`, Pure-`Init` Lean 4.36.0)
- **Date:** 2026-12-26
- **Context:** Extends Noetarium's algebraic and physics meta-foundations (`klimax`, `ploke`, `hermeneia`, `phainein`) with four frontier mathematical formalisms spanning stochastic differential games, topological deep-learning sheaf dynamics, combinatorial submodular optimization, and sparse random-graph spectral phase transitions.

## Decision

Implement four strictly pure header-only C++20 meta-foundation modules with zero I/O, paired with Lean 4.36.0 pure-`Init` proof libraries #27–#28 (`H01`–`H35` and `S01`–`S35`) plus the 20-theorem Millennium Bridge Capstone library #29 (`U01`–`U20`), reaching **1,000 pure-`Init` machine-checked theorems**:

1. **`klimax::hjbi_stochastic_duality`** (`foundations/klimax/hjbi_stochastic_duality/`): Exact stationary Hamilton–Jacobi–Bellman–Isaacs (HJBI) Game-Riccati solver, Whittle–Glover–Doyle neurotic breakdown threshold ($\gamma_{\mathrm{crit}} = d\sqrt{r}/b$), and exact Hopf–Cole / Kappen–Fleming path-integral linearization verified against nonlinear KL-Bellman recursion and Donsker–Varadhan variational free-energy duality (`< 1e-14`).
2. **`ploke::sheaf_diffusion_dynamics`** (`foundations/ploke/sheaf_diffusion_dynamics/`): Exact 2D-stalk cellular sheaf Laplacian $L_{\mathcal{F}} = \delta^\top \delta$ and spectral heat evolution separating trivial constant-sheaf oversmoothing ($\mathrm{Var} \to 0$) from balanced $O(2)$ rotational diversity preservation ($\dim H^0 = 2, E_{\mathcal{F}} \to 0, \mathrm{Var} > 0$) and frustrated cycle holonomy stalemate ($\dim H^0 = 0$, exact $\lambda_{\min}(C_3) = 2(1 - \cos(\phi/3))$).
3. **`hermeneia::submodular_lovasz_curvature`** (`foundations/hermeneia/submodular_lovasz_curvature/`): Exhaustive submodularity certification, Conforti–Cornuéjols total curvature $c \in [0,1]$ sharpening Nemhauser–Wolsey $(1 - 1/e)$ to $(1 - e^{-c})/c$, exact Lovász / Choquet piecewise-linear convex extension, and multilinear envelope dominance $\hat{f}(x) \le F(x)$.
4. **`phainein::graphon_bethe_hessian`** (`foundations/phainein/graphon_bethe_hessian/`): Exact Bethe–Hessian spectral operator $H(r) = (r^2 - 1)I - r A + D$, Ihara–Bass / Kesten–Stigum detectability transition ($\mu^2 > 4(d-1)$ producing exact negative outlier eigenvalues), and non-backtracking degree-heterogeneous hub robustness.

## Verification
- All 4 meta-foundation checks compile and pass under `-std=c++20 -O2 -Wall -Wextra -Werror`.
- Lean 4.36.0 libraries #27 (`H01`–`H35`), #28 (`S01`–`S35`), and #29 (`U01`–`U20`) pass with `0` Mathlib, `0` `sorry`, `0` warnings.
