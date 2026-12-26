# ADR 0323: Wave AB — Bethe–Kikuchi Loop Series, Active-Matter Fluctuation Theorems, 1-Hodge Simplicial Scattering & Myerson GCM Ironing

- **Status:** Accepted & Verified (`-std=c++20 -O2 -Wall -Wextra -Werror`, Pure-`Init` Lean 4.36.0)
- **Date:** 2026-12-26
- **Context:** Extends Noetarium's algebraic-physics foundation to **60 pure domain-neutral meta-foundations** across `ploke`, `klimax`, `phainein`, and `hermeneia`, adding four exact statistical-physics, simplicial signal-processing, and mechanism-design formalisms.

## Decision

Implement four strictly pure header-only C++20 meta-foundations paired with Lean 4.36.0 proof libraries #30 (`K01`–`K35`) and #31 (`Y01`–`Y35`), bringing total verified theorems to **1,070**:

1. **`ploke::bethe_kikuchi_variational`**: Exact Bethe–Peierls variational free energy and belief propagation exactness on trees paired with exact Chertkov–Chernyak loop-series free-energy corrections $Z_{\mathrm{exact}} = Z_{\mathrm{Bethe}}(1 + \prod_e \tanh J_e)$ on ferromagnetic and frustrated cycles.
2. **`klimax::active_matter_fluctuation`**: Exact discrete-time Jarzynski equality, Crooks detailed fluctuation relation, Kawai–Parrondo–Van den Broeck path-KL dissipation, and Harada–Sasa active Ornstein–Uhlenbeck dissipation equality $J_{\mathrm{HS}} = \gamma T_a / (\tau(\gamma + k\tau))$.
3. **`phainein::hodge_signal_scattering`**: Exact simplicial 1-Hodge chain complex ($B_1 B_2 = 0$), orthogonal 3-way gradient/curl/harmonic decomposition with exact Parseval conservation, and harmonic-preserving spectral heat filtering.
4. **`hermeneia::myerson_ironing_duality`**: Exact Revenue Equivalence (First-Price, Second-Price, All-Pay), universal Bulow–Klemperer dominance ($n+1$ bidders without reserve strictly beating $n$-bidder Myerson optimal auctions for all $n \ge 1$), and Greatest-Convex-Minorant (Upper Concave Hull) ironing of non-regular bimodal distributions.
