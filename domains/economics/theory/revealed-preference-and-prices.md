# Revealed Preference, Consumer Duality, Slutsky Symmetry, and Walrasian Equilibrium

*Companion note to `economics::prices` ([ADR 0291](../../../development/decisions/0291-prices-itrf-cryosphere-and-atmospheric-chemistry-wave8.md)). Machine-checked theorems `Q01`–`Q05` live in [`PricesItrfCryoChemLaws.lean`](../../../formal/lean/Noetarium/CryoChemRefEcon/PricesItrfCryoChemLaws.lean).*

## 1. Afriat's Theorem: WARP, GARP, and the Critical Cost Efficiency Index

Given finite price–bundle observations $\{(p^t, x^t)\}_{t=1}^T$ with $p^t \in \mathbb{R}_{>0}^K$ and $x^t \in \mathbb{R}_{\ge 0}^K$, bundle $x^i$ is directly revealed preferred to $x^j$ at cost efficiency $e \in (0, 1]$ ($x^i R^D(e) x^j$) iff $e(p^i \cdot x^i) \ge p^i \cdot x^j$, and strictly so ($x^i P^D(e) x^j$) iff $e(p^i \cdot x^i) > p^i \cdot x^j$. Let $R(e)$ be the transitive closure of $R^D(e)$ (computed exactly via Floyd–Warshall).
- **GARP($e$)** holds iff there is no pair $(i, j)$ with $x^i R(e) x^j$ and $x^j P^D(e) x^i$.
- By **Afriat's Theorem (1967)**, a finite dataset is rationalizable by a continuous, strictly increasing, concave utility function iff it satisfies GARP($1$).
- The **Afriat Critical Cost Efficiency Index (CCEI)** $e^* = \sup\{e \in (0, 1] : \mathrm{GARP}(e)\}$ quantifies departure from exact rationality.

## 2. Consumer Duality and the Exact Slutsky Matrix

For Cobb–Douglas utility $u(x) = \prod_{i=1}^n x_i^{\alpha_i}$ ($\alpha_i > 0$, $\sum_i \alpha_i = 1$), Marshallian demand $x_i(p, w) = \alpha_i w / p_i$, indirect utility $v(p, w) = w \prod_i (\alpha_i / p_i)^{\alpha_i}$, expenditure $e(p, u) = u \prod_i (p_i / \alpha_i)^{\alpha_i}$, and Hicksian demand $h_i(p, u) = \alpha_i e(p, u) / p_i$ satisfy exact duality $e(p, v(p, w)) \equiv w$ and the exact **Slutsky equation**:
$$S_{ij} = \frac{\partial h_i}{\partial p_j} = \frac{\partial x_i}{\partial p_j} + x_j \frac{\partial x_i}{\partial w} = \frac{\alpha_i w}{p_i p_j}(\alpha_j - \delta_{ij}),$$
which is identically symmetric ($S_{ij} = S_{ji}$), homogeneous of degree zero ($S p = 0$), and negative semidefinite ($v^T S v \le 0$).

## 3. Edgeworth Box General Equilibrium and Walras' Law

Summing budget-exhausting demands across agents $k = 1, \dots, m$ in a 2-good pure-exchange economy yields excess demands $z_1(p), z_2(p)$ obeying **Walras' Law** identically at every positive price vector:
$$p_1 z_1(p) + p_2 z_2(p) \equiv 0.$$
For Cobb–Douglas preferences, exact market clearing ($z_1 = z_2 = 0$) occurs at the unique equilibrium relative price
$$\frac{p_1^*}{p_2^*} = \frac{\sum_k \alpha_k e_{k,2}}{\sum_k (1 - \alpha_k) e_{k,1}}.$$
