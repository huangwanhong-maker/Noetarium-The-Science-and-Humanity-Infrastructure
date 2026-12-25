# Moist Thermodynamics & the Ekman Planetary Boundary Layer

*Theory note for [`domains/meteorology`](../README.md) (`meteorology::moist`, `meteorology::boundary_layer`). Verified numerically by two C++20 check suites and algebraically in [`formal/lean/Noetarium/Planetary/ClimateAndAtmosphereLaws.lean`](../../../formal/lean/Noetarium/Planetary/ClimateAndAtmosphereLaws.lean) (`P01`–`P06`).*

## 1. Moist Atmospheric Thermodynamics & CAPE (`meteorology::moist`)

- **Bolton (1980) Moisture Relations:** Saturation vapor pressure $e_s(T) = 611.2 \exp\!\left(\frac{17.67(T-273.15)}{T-29.65}\right)\ \mathrm{Pa}$ admits an exact analytic dewpoint inverse $T_d(e)$, exact virtual temperature $T_v = T(1 + r/\varepsilon)/(1 + r) > T$ (Lean theorem `P01_moist_air_buoyancy`), Lifting Condensation Level $(T_{\text{LCL}}, p_{\text{LCL}})$, and equivalent potential temperature $\theta_e$ accurate to $\sim 0.02\ \mathrm{K}$.
- **Dry vs. Pseudoadiabatic Moist Lapse Rates:** Dry ascent cools at $\Gamma_d = g/c_{pd} = 9.761\ \mathrm{K\,km^{-1}}$. Above the LCL, latent heat release reduces the lapse rate to
  $$\Gamma_m(T, p) = \Gamma_d \frac{1 + L_v r_s / (R_d T)}{1 + L_v^2 r_s \varepsilon / (c_{pd} R_d T^2)} < \Gamma_d$$
  strictly everywhere in the troposphere because $L_v \varepsilon > c_{pd} T$ (Lean theorem `P02`).
- **Convective Available Potential Energy (CAPE) & CIN:** Integrating virtual temperature buoyancy along an exact RK4 pseudoadiabatic parcel ascent yields $\mathrm{CAPE} = \int_{p_{\text{EL}}}^{p_{\text{LFC}}} R_d(T_{v,p} - T_{v,e})\,d\ln p \ge 0$ (identically $0$ on stable inversions, `P03`) and negative barrier $\mathrm{CIN} \le 0$ below the Level of Free Convection.

## 2. The Ekman Spiral & Turbulent Stability (`meteorology::boundary_layer`)

Balancing Coriolis acceleration and vertical eddy viscosity $K_m$ in the planetary boundary layer with geostrophic wind $(U_g, 0)$ yields the exact Ekman (1905) spiral ($\delta_E = \sqrt{2 K_m / |f|}$, $D_E = \pi \delta_E$):

$$u(z) = U_g\left(1 - e^{-z/\delta_E}\cos\frac{z}{\delta_E}\right), \qquad v(z) = \mathrm{sgn}(f)\, U_g e^{-z/\delta_E}\sin\frac{z}{\delta_E}.$$

- Near the surface ($z \to 0^+$), $v'(0)/u'(0) = \mathrm{sgn}(f)$ gives exact $\pm 45^\circ$ cross-isobaric turning (`P04`), reversing across the equator (`P05`).
- Vertically integrated cross-isobaric mass transport $M_y = \mathrm{sgn}(f)\,\rho U_g \delta_E / 2$ lies strictly $90^\circ$ to the geostrophic wind, driving Ekman pumping $w_E = \mathrm{sgn}(f)\,\frac{\delta_E}{2}\zeta_g$ (upward in cyclones, downward in anticyclones).
- Dynamic shear turbulence is governed by the bulk Richardson number $Ri_b$ relative to the Miles–Howard critical threshold $Ri_c = 1/4$ (`P06`).
