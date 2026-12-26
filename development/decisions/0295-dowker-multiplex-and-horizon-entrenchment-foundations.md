# ADR 0295: Weighted Dowker Complexes, Multiplex Supra-Laplacians, Horizon-Stratified Entrenchment, and Non-Markovian Mori-Zwanzig Memory Foundations

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `foundations/ploke/dowker_multiplex/`, `foundations/klimax/horizon_entrenchment/`

## Context

Higher-order relational records in economics, urban infrastructure, and institutional archives frequently suffer from reconstruction obstructions when compressed to pairwise projections, exhibit sharp structural phase transitions across interdependent infrastructure layers, and accumulate non-Markovian path dependencies across nested timescales.

## Decision

Add two pure header-only C++20 foundational modules:
1. **`ploke::dowker_multiplex`**: Dual weighted Dowker 2-complexes verifying exact Dowker homology duality ($\beta_k(D_{\mathrm{row}}) = \beta_k(D_{\mathrm{col}})$), Boolean-cube alternating parity trade reconstruction obstructions with lossless 2D witness-triangle recovery, and $(MN)\times(MN)$ multiplex supra-Laplacian spectral analysis capturing the Radicchi–Arenas decoupled-to-fused structural phase transition $\lambda_2(D_x)$.
2. **`klimax::horizon_entrenchment`**: Wimsatt generative entrenchment downstream-cone cost accounting on multi-horizon dependency DAGs, fast-vs-slow shock persistence ratios, and discrete Volterra–Mori–Zwanzig non-Markovian memory kernel integration contrasted against memoryless Markovian projections.

## Verification

- `check_ploke_dowker_multiplex` and `check_klimax_horizon_entrenchment` compile cleanly with `-std=c++20 -Wall -Wextra -Werror` and pass 100%.
- Formalized in `formal/lean/Noetarium/DowkerMultiplexMetabolism/DowkerEntrenchmentLaws.lean` (35 pure-`Init` Lean 4.36.0 theorems, zero warnings).
