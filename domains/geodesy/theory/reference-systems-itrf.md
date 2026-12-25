# ITRF 14-Parameter Helmert Transformations and Exact Algebraic Inversion

*Companion note to `geodesy::reference_systems` ([ADR 0291](../../../development/decisions/0291-prices-itrf-cryosphere-and-atmospheric-chemistry-wave8.md)). Machine-checked theorems `Q06`–`Q10` live in [`PricesItrfCryoChemLaws.lean`](../../../formal/lean/Noetarium/CryoChemRefEcon/PricesItrfCryoChemLaws.lean).*

## 1. IERS 7- and 14-Parameter Terrestrial Reference Frame Model

Between two realizations of the International Terrestrial Reference Frame (ITRF), Cartesian station coordinates transform at epoch $t$ via the linearized IERS Helmert Bursa–Wolf transformation:
$$\mathbf{X}_2(t) = \mathbf{T}(t) + \big[(1 + D(t))\,\mathbf{I} + [\mathbf{R}(t)]_\times\big]\mathbf{X}_1(t), \qquad P(t) = P(t_0) + \dot{P}\,(t - t_0),$$
where $\mathbf{T} = (T_x, T_y, T_z)$ is origin translation (mm), $D$ is scale ($10^{-9}$ ppb), and $\mathbf{R} = (R_x, R_y, R_z)$ is small-angle orientation (milliarcseconds, converted via $1\ \mathrm{mas} = \pi / (180 \times 3.6\times 10^6)\ \mathrm{rad}$), with skew-symmetric matrix $[\mathbf{R}]_\times \mathbf{v} = \mathbf{R} \times \mathbf{v}$.

## 2. Exact Closed-Form $3\times 3$ Inverse

Whereas linearized sign-negation inverse incurs $O(D^2 + \|\mathbf{R}\|^2)$ closure residuals, the operator $\mathbf{M} = s\mathbf{I} + [\mathbf{R}]_\times$ ($s = 1 + D$) admits an exact closed-form inverse whenever $s(s^2 + \|\mathbf{R}\|^2) \neq 0$:
$$\mathbf{M}^{-1} = \frac{s^2\mathbf{I} - s[\mathbf{R}]_\times + \mathbf{R}\mathbf{R}^T}{s(s^2 + \|\mathbf{R}\|^2)},$$
guaranteeing $\mathbf{X}_1 = \mathbf{M}^{-1}(\mathbf{X}_2 - \mathbf{T})$ to within 1–2 IEEE-754 ULPs ($\approx 1\ \mathrm{nm}$ at Earth's radius).

## 3. Published ITRF2020 $\to$ ITRF2014 Realization (Altamimi et al. 2023)

At reference epoch $t_0 = 2015.0$: $T_x = -1.4\ \mathrm{mm}$, $T_y = -0.9\ \mathrm{mm}$, $T_z = +1.4\ \mathrm{mm}$, $D = -0.42\ \mathrm{ppb}$, $\mathbf{R} = \mathbf{0}$, with secular rates $\dot{T}_y = +0.1\ \mathrm{mm/yr}$, $\dot{T}_z = -0.2\ \mathrm{mm/yr}$.
