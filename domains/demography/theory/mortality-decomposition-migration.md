# Mortality Laws, Decomposition, and Model Migration Schedules

## 1. Parametric Mortality and Bilinear Forecasting (`demography::mortality`)

Adult human mortality rises exponentially with age above a small age-independent background hazard (Gompertz 1825; Makeham 1860):

$$\mu(x) = \alpha + \beta e^{\gamma x}, \qquad H(x) = \alpha x + \frac{\beta}{\gamma}\left(e^{\gamma x} - 1\right), \qquad S(x) = e^{-H(x)}.$$

For pure Gompertz mortality ($\alpha = 0$, $\gamma > \beta > 0$), the probability density of ages at death $f(x) = \mu(x) S(x)$ satisfies $f'(x) = [\mu'(x) - \mu(x)^2] S(x) = 0$ uniquely when $\mu(x_{\text{mode}}) = \gamma$, yielding the exact analytical modal age at death $x_{\text{mode}} = \gamma^{-1} \ln(\gamma/\beta)$ and exact mortality rate doubling time $T_d = \ln(2)/\gamma$.

To forecast mortality across time, the Lee–Carter (1992) bilinear model decomposes age-by-period log death rates $\ln m_{x,t} = a_x + b_x k_t + \varepsilon_{x,t}$ under the canonical identifiability constraints $\sum_x b_x = 1$ and $\sum_t k_t = 0$. Exact rank-1 singular value decomposition of the row-centered matrix $M_{x,t} = \ln m_{x,t} - a_x$ enforces $\sum_t k_t = 0$ algebraically (because $M\mathbf{1} = 0$ implies the leading right singular vector is orthogonal to $\mathbf{1}$; formally verified in Lean theorem `W12_lee_carter_zero_sum_mean`).

## 2. Kitagawa Decomposition and Keyfitz Life-Table Entropy (`demography::decomposition`)

For two populations with age weights $w_i^{(1)}, w_i^{(2)}$ ($\sum_i w_i = 1$) and age-specific rates $r_i^{(1)}, r_i^{(2)}$, the difference in crude rates $R^{(2)} - R^{(1)} = \sum_i (w_i^{(2)} r_i^{(2)} - w_i^{(1)} r_i^{(1)})$ splits identically (Kitagawa 1955) into a rate component and a composition component:

$$R^{(2)} - R^{(1)} = \sum_i \frac{w_i^{(1)} + w_i^{(2)}}{2}\left(r_i^{(2)} - r_i^{(1)}\right) + \sum_i \frac{r_i^{(1)} + r_i^{(2)}}{2}\left(w_i^{(2)} - w_i^{(1)}\right).$$

This identity is formally verified over arbitrary finite partitions in Lean theorems `W01`–`W06`, alongside a constructive Simpson's-paradox witness (`W07`) demonstrating how an older population with strictly lower age-specific mortality at every age can exhibit a strictly higher crude death rate.

For any survival schedule $S(x)$ with life expectancy $e_0 = \int_0^\infty S(x)\,dx$, Keyfitz's (1977) life-table entropy $H$ equals the ratio of Vaupel–Canudas-Romo (2003) lifespan disparity $e^\dagger$ to $e_0$ via exact integration by parts:

$$e^\dagger = \int_0^\infty f(x) e(x)\,dx = -\int_0^\infty S(x)\ln S(x)\,dx, \qquad H = \frac{e^\dagger}{e_0}.$$

Exponential constant-hazard survival gives $H = 1$ identically, linear uniform survival gives $H = 1/2$, and rectangularized low-mortality survival drives $H \to 0$. Under a uniform proportional reduction $\delta$ in all age-specific hazards, life expectancy rises to first order by $\Delta e_0 / e_0 \approx H \delta$.

## 3. Rogers–Castro Migration Schedules and Open-Population Balance (`demography::migration`)

Empirical age-specific migration profiles exhibit a declining childhood curve, a sharp asymmetric young-adult labor peak, an optional retirement hump, and an age-independent baseline (Rogers & Castro 1981):

$$m(x) = a_1 e^{-\alpha_1 x} + a_2 \exp\!\left[-\alpha_2(x - \mu_2) - e^{-\lambda_2(x - \mu_2)}\right] + a_3 \exp\!\left[-\alpha_3(x - \mu_3) - e^{-\lambda_3(x - \mu_3)}\right] + c.$$

The isolated double-exponential labor component peaks analytically at $x_{\text{peak}} = \mu_2 - \lambda_2^{-1}\ln(\alpha_2/\lambda_2)$. Open-population renewal obeys the exact demographic balancing identity $P_{t+1} - P_t = (B_t - D_t) + (I_t - E_t)$ (Lean theorems `W08`–`W09`).

## References

- Gompertz, B. (1825), On the nature of the function expressive of the law of human mortality, *Phil. Trans. R. Soc. Lond.* 115, 513–583.
- Makeham, W. M. (1860), On the law of mortality and the construction of annuity tables, *J. Inst. Actuaries* 8, 301–310.
- Kitagawa, E. M. (1955), Components of a difference between two rates, *JASA* 50, 1168–1194.
- Keyfitz, N. (1977), *Applied Mathematical Demography*, Wiley.
- Rogers, A. and Castro, L. J. (1981), *Model Migration Schedules*, IIASA Research Report RR-81-30.
- Lee, R. D. and Carter, L. R. (1992), Modeling and forecasting U.S. mortality, *JASA* 87, 659–671.
- Vaupel, J. W. and Canudas-Romo, V. (2003), Decomposing change in life expectancy, *Demography* 40, 201–216.
