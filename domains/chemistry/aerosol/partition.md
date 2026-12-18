# From vapour inventories to dry particle growth

## Equilibrium and its sensitivity

[Absorptive partitioning](https://www.sciencedirect.com/science/article/pii/1352231094900930) treats the organic material already in a particle as a solvent for semivolatile vapours. Following the [volatility basis set](https://doi.org/10.1021/es052297c), give each bin $i$ a total mass concentration $T_i$, an effective saturation concentration $C_i^*$ and a constant effective vaporization enthalpy $H_i$. All mass concentrations use µg/m³ of air. The reference temperature $T_r$ defaults to 298.15 K. Integrating Clausius–Clapeyron for pressure and converting back to ideal gas mass gives

$$
C_i^*(T) = C_i^*(T_r)\frac{T_r}{T}
  \exp\left[\frac{H_i}{R}\left(\frac1{T_r}-\frac1T\right)\right].
$$

The effective concentrations subsume the solvent and activity convention. Treating them as independent of the evolving composition is a modelling assumption. Supply zero for a nonvolatile bin. Let $B$ be a nonvolatile **absorbing** seed. Refractory material that offers a surface without acting as solvent cannot simply be added to $B$.

Given condensed bin masses $P_i$ and total absorbing mass $M$, the flat-interface equilibrium satisfies

$$
M=B+\sum_iP_i,\qquad P_i=T_i\frac{M}{M+C_i^*}.
$$

An all-gas root can mask a positive solution when $B=0$. Combine zero-volatility bins with $B$ to give $B_0$ and solve the strictly decreasing equation

$$
\frac{B_0}{M}+\sum_{C_i^*>0}\frac{T_i}{M+C_i^*}=1.
$$

For $B_0>0$ the solution lies between $B_0$ and the sum of the inventories plus seed. With no core, define $E=\sum T_i/C_i^*-1$ over positive volatilities. If $E\leq0$, all volatile material is gaseous. For $E>0$, $\min_i(C_i^*)E$ over occupied bins gives a lower bound. This equilibrium selection says nothing about the nucleation barrier. The code uses a bracketed scalar solve, replacing the near-threshold sum minus one by $E-\sum_i (T_i/(M+C_i^*))(M/C_i^*)$ to retain small excesses.

Implicit differentiation of the undivided mass equation gives, for positive mass,

$$
L=\frac{B}{M}+\sum_i\frac{T_i M}{(M+C_i^*)^2},\qquad
\frac{\partial M}{\partial T_i}=\frac{M}{L(M+C_i^*)},\qquad
\frac{\partial M}{\partial T}=-\frac1L\sum_i\frac{P_i C_i^*}{M+C_i^*}
  \left(\frac{H_i}{RT^2}-\frac1T\right).
$$

These sensitivities hold seed and reference properties fixed. `partition` returns an empty `sensitivity` at the all-gas onset and for an absent nonvolatile bin in an otherwise all-gas solution. Below onset with only volatile bins the local slopes are zero.

## Cooling, dilution and evaporation

```cpp
#include <chemistry/aerosol/uptake.hpp>
#include <iostream>

int main() {
  using namespace chemistry::aerosol;
  Parcel p{950, {1.2, 1320, .15},
           {{{2, .1, 90000}, 1300, .08, {.28, 4.2e-6, .05}},
            {{6, 2, 78000}, 1250, .17, {.24, 5e-6, .38}},
            {{12, 20, 64000}, 1200, .12, {.21, 5.8e-6, .8}},
            {{4, 300, 51000}, 1150, .04, {.18, 6e-6, .25}}},
           {0, 2, .4, .2}};
  UptakeControls control{1e-9, 1e-6};
  auto cold = evolve(p, 1800, 287, control);
  auto mixed = cold.parcel.diluted(.3);
  auto warm = evolve(mixed, 2400, 304, control);
  std::cout << p.equilibrium(287).mass_ug_m3 << ' '
            << mixed.equilibrium(304).mass_ug_m3 << '\n';
  std::cout << cold.parcel.dry().diameter_nm << ' '
            << warm.parcel.dry().diameter_nm << '\n';
}
```

These illustrative compounds have different volatilities and accommodation coefficients. At 287 K the equilibrium absorbing mass is 17.8621 µg/m³. After 30 minutes the first bin contains only 1.06193 µg/m³ of condensed material compared with 1.99717 at equilibrium. Dilution retains 30% of both material and particle number. Each surviving particle initially retains its size. At 304 K the new equilibrium absorbing mass is 1.63740 µg/m³. Over 40 minutes the representative diameter decreases from 300.91 to 197.37 nm. The [reference script](tests/references.py) solves coupled gas excess equations with SciPy and integrates the transient with Radau.

## Transfer law and numerical updates

For a spherical mode with diameter $d$ in metres, number $N$ per m³, gas diffusivity $D_i$ and molar mass $W_i$, use the [Fuchs–Sutugin correction to the condensation sink](https://amt.copernicus.org/articles/14/6955/2021/amt-14-6955-2021-supplement.pdf). The thermal speed is $\bar c_i=\sqrt{8RT/(\pi W_i)}$ and $K_i=6D_i/(\bar c_i d)$.

$$
k_i=2\pi d N D_i\frac{1+K_i}{1+(0.377+4/(3\alpha_i))K_i+4K_i^2/(3\alpha_i)}.
$$

`condensation_sink_s` returns this rate in s⁻¹. Zero accommodation $\alpha_i$ blocks exchange. Each substep recomputes rates from the current dry diameter. In the one-mode system a single gas inventory $G_i=T_i-P_i$ drives

$$
\dot P_i=k_i\left(G_i-C_i^*\frac{P_i}{M}\right).
$$

Backward Euler with rates frozen over $h$ gives another absorbing-mass equation. Set $w_i=h k_i/(1+h k_i)$ and use effective bins with totals $(1-w_i)P_i+w_i T_i$ and volatilities $w_i C_i^*$. The new mass appears implicitly in every partition fraction. Each result lies between zero and $T_i$. A positive seed is required. `Parcel::equilibrium` assumes unrestricted phase exchange even if an accommodation coefficient was set to zero.

### Competition across sizes

In `SectionalParcel`, each section $b$ moves in size with fixed particle number and a nonvolatile absorbing seed. Components share $G_i=T_i-\sum_bP_{bi}$. Organic curvature raises the effective saturation concentration to

$$
C_{bi}^*=C_i^*\exp\left(\frac{4\sigma_{\rm org} W_i}{RT\rho_i d_b}\right).
$$

This is a constant-tension approximation using pure component densities. See the [review of aerosol mass transfer](https://www.mdpi.com/2073-4433/11/2/156) for the consequences of composition and curvature. Choosing zero organic tension recovers flat-interface transfer. Unlike the one-mode solver, this update freezes both $M_b$ and $d_b$ within a substep. Gas and all particle abundances are solved simultaneously. Let $\tau_{bi}=h k_{bi}$, $z_{bi}=\tau_{bi}C_{bi}^*/M_b$, $a_{bi}=1/(1+z_{bi})$ and $b_{bi}=\tau_{bi}a_{bi}$. Eliminating particle unknowns gives

$$
G_i'=\frac{G_i+\sum_b (1-a_{bi})P_{bi}}{1+\sum_b b_{bi}},\qquad
P_{bi}'=a_{bi}P_{bi}+b_{bi}G_i'.
$$

The nonnegative coefficients preserve both phases. Substituting the first equation into the second recovers $G_i'+\sum_bP_{bi}'=T_i$. The work per substep scales with sections times compounds. The code corrects roundoff in the largest reservoir of each compound after each accepted step. `gas_ug_m3()` reconstructs output gas by subtraction, so a gas trace far below machine precision relative to its total can round away. Both inventories and volumes are concentrations in the full air parcel.

Both solvers compare one step against two half steps. The largest normalized difference must be at most one. Each scale combines absolute tolerance in µg/m³ with relative tolerance times the larger of the old and the two-half-step abundance. The one-mode solver uses the more demanding of the gas and particle scales. The sectional solver controls every particle mass and gas explicitly. A Richardson correction uses twice the fine solution minus the coarse solution when the entire corrected vector stays within physical bounds. Set `extrapolate=false` to keep the two half steps. Limits on attempts and step size signal failure. Local error controls do not bound global error. Check convergence of the observable of interest, especially near activation thresholds.
