# ADR 0339: Wave AR Meta-Foundations — Bimatrix LCP Lemke-Howson Index, Pontryagin Symplectic Turnpike, Persistence Bottleneck Stability & Day-Milgrom Core Auctions

- **Status:** Accepted (`2026-12-26`)
- **Scope:** `ploke::tropical_lcp_lemke`, `klimax::symplectic_pontryagin_control`, `phainein::bottleneck_wasserstein_stability`, `hermeneia::vickrey_combinatorial_core`
- **Formal Proofs:** `formal/lean/Noetarium/LcpPontryagin/LcpAndPontryaginLaws.lean` (`L01`–`L35`), `formal/lean/Noetarium/BottleneckCore/BottleneckAndCoreLaws.lean` (`C01`–`C35`)

## Decision
Add four domain-neutral foundations for bimatrix LCP odd-index parity, Pontryagin symplectic saddle-path turnpikes, Cohen-Steiner–Edelsbrunner–Harer persistence bottleneck stability, and Day–Milgrom core-selecting combinatorial auctions (`+70` Lean theorems -> `1,650`).
