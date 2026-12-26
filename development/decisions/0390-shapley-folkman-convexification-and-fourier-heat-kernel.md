# ADR-0390: Shapley-Folkman Convexification & 2D Fourier Green Heat Kernel (Wave CQ, Ops 191–192)

- **Status:** Accepted
- **Date:** 2026-12-26
- **Modules:** `hermeneia::shapley_folkman_convexification` -> `economics::nonconvex_market_convexification` (Op 191); `klimax::fourier_green_heat_kernel` -> `urban::urban_heat_green_diffusion` (Op 192)
- **Lean Spine:** `formal/lean/Noetarium/ShapleyFolkmanGreen/ShapleyFolkmanAndGreenKernelLaws.lean` (#105, 70 pure-Init theorems)

## Decision
Formalize Starr's Shapley-Folkman `O(sqrt(d)/N)` non-convexity vanishing bound for large-market Walrasian clearing alongside exact 2D periodic Fourier Green heat-kernel spectral decay and Parseval energy conservation for urban heat island diffusion.
