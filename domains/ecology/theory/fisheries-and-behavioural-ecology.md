# Fisheries Surplus Production, Nonlinear Recruitment & Behavioural Optimality

*Theory note for [`domains/ecology`](../README.md) (`ecology::fisheries`, `ecology::behaviour`). Verified numerically by thirteen C++20 checks and algebraically in [`formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean`](../../../formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean) (`D19`–`D24`).*

## 1. Surplus Production & Stock–Recruitment Dynamics (`fisheries`)

- **Schaefer (1954) Surplus Production:** Under logistic growth $\dot{B} = r B(1 - B/K) - q E B$, sustainable yield satisfies $4 B(K - B) = K^2 - (K - 2B)^2 \le K^2$ (`D19`), proving unique global Maximum Sustainable Yield $\mathrm{MSY} = rK/4$ at $B_{\text{MSY}} = K/2$ and effort $E_{\text{MSY}} = r/(2q)$, with complete collapse for $E \ge r/q$ (`D20`).
- **Beverton–Holt vs. Ricker Recruitment:** Beverton–Holt recruitment $R(S) = \alpha S/(1 + \beta S)$ rises strictly monotonically toward asymptote $\alpha/\beta$ (`D21`), whereas Ricker's overcompensatory map $S_{t+1} = S_t e^{r(1 - S_t/K)}$ undergoes period-doubling bifurcations ($r = 2.0, 2.526$) into deterministic chaos ($\lambda > 0$ for $r > 2.692$).

## 2. Optimal Patch Foraging & Evolutionary Games (`behaviour`)

- **Charnov (1976) Marginal Value Theorem:** Maximizing long-term intake rate $g(t)/(\tau + t)$ on concave patch depletion $g(t) = G_{\max}(1 - e^{-\alpha t})$ enforces the exact tangent condition $g'(t^*) = g(t^*)/(\tau + t^*)$, equivalently $e^{\alpha t^*} = 1 + \alpha(\tau + t^*)$. Longer inter-patch travel time $\tau$ strictly increases optimal patch residence time $t^*$.
- **Maynard Smith & Price (1973) Hawk–Dove ESS:** Replicator fitness difference satisfies $2(W_H(p) - W_D(p)) = V - C p$ (`D23`), yielding a globally attracting mixed evolutionarily stable strategy $p^* = V/C$ whenever $0 < V < C$ (`D22`) and pure-Hawk fixation when $V \ge C$ (`D24`).
