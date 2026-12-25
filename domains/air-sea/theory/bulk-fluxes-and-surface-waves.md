# Air–Sea Interface: Bulk Turbulent Fluxes, $\mathrm{CO}_2$ Exchange & Surface Gravity Waves

*Theory note for [`domains/air-sea`](../README.md) (height-3 bridge over `meteorology` and `oceanography`, directly consumed by `climate::coupled`). Verified numerically by two C++20 suites and algebraically in [`formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean`](../../../formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean) (`B28`–`B32`).*

## 1. COARE 3.5 Monin–Obukhov Turbulent Bulk Fluxes (`air_sea::fluxes`)

The air–sea momentum ($\tau$), sensible heat ($Q_H$), and latent heat ($Q_E$) fluxes obey Monin–Obukhov surface-layer similarity with convective gustiness (Fairall et al. 2003; Edson et al. 2013):

$$\tau = \rho_a u_*^2 \frac{U}{U_{\text{eff}}}, \qquad Q_H = -\rho_a c_p u_* \theta_*, \qquad Q_E = -\rho_a L_v u_* q_*, \qquad E_{\text{mm/day}} = \frac{86400\, Q_E}{L_v}.$$

The aerodynamic roughness length combines smooth viscous sublayer scaling with wind-dependent Charnock wave roughness $z_0 = \alpha_c(U_{10}) u_*^2 / g + 0.11\nu/u_*$, driving super-quadratic gale stress growth ($\tau(2U) > 4\tau(U)$, Lean theorem `B30`). Unstable stratification ($\zeta = z/L < 0$, warm ocean beneath cool air) uses the Fairall–Kansas–convective blend for $\psi_m, \psi_h$; stable stratification ($\zeta > 0$) uses Beljaars–Holtslag (1991).

## 2. Air–Sea $\mathrm{CO}_2$ Solubility & Transfer Velocity (`air_sea::fluxes`)

- **Weiss (1974) Seawater Solubility $K_0(T, S)$:** Volumetric solubility ($\mathrm{mol\,L^{-1}\,atm^{-1}}$) matches Weiss (1974) Table 1 at $20^\circ\mathrm{C}, 35\ \mathrm{psu}$ ($0.03321\ \mathrm{mol\,L^{-1}\,atm^{-1}}$) to $0.016\%$ and gravimetric $K_0 / \rho_{\text{sw}} = 0.03241\ \mathrm{mol\,kg^{-1}\,atm^{-1}}$ to $0.004\%$. Cold polar water dissolves $> 70\%$ more $\mathrm{CO}_2$ than warm tropical water.
- **Wanninkhof (2014) Gas Transfer Velocity & Thermodynamic Flux Sign:**
  $$k_w = 0.251\, U_{10}^2 \sqrt{\frac{660}{\mathrm{Sc}(T)}}, \qquad F_{\mathrm{CO}_2} = k_w K_0 (p\mathrm{CO}_2^{\text{sea}} - p\mathrm{CO}_2^{\text{air}}).$$
  Ocean uptake $U_{\mathrm{CO}_2} = -F_{\mathrm{CO}_2} > 0$ holds if and only if seawater is undersaturated relative to the atmosphere (Lean theorems `B28`–`B29`), and is returned both in oceanographic $\mathrm{mol\,m^{-2}\,yr^{-1}}$ and biospheric $\mu\mathrm{mol\,m^{-2}\,s^{-1}}$ units.

## 3. Finite-Depth Surface Gravity Waves & JONSWAP Spectra (`air_sea::waves`)

- **Exact Linear Dispersion Relation:** Newton–Raphson inversion of $\omega^2 = g k \tanh(k h)$ converges to relative residual $< 10^{-15}$ from deep ocean ($kh \gg 1$: $\lambda = gT^2/(2\pi)$, $c_g = \frac{1}{2} c_p$) to shallow shoaling shelves ($kh \ll 1$: $c_p \to c_g \to \sqrt{gh}$). Group velocity strictly obeys $\frac{1}{2} c_p \le c_g \le c_p$ (Lean theorem `B31`), with shoaling coefficient $K_s = \sqrt{c_{g,\text{deep}}/c_g}$.
- **JONSWAP (Hasselmann et al. 1973) & Pierson–Moskowitz (1964) Wind-Wave Spectra:** Fetch-limited dimensionless peak frequency $\tilde{f}_p = \max(\tilde{f}_{\text{PM}}, 3.5 \tilde{X}^{-0.33})$ with exact fully-developed limit $\tilde{f}_{\text{PM}} = (0.74 \times 0.8)^{1/4}/(2\pi) = 0.13961$ ensures exact analytical recovery of $H_s = 4\sqrt{m_0} = 0.21 U_{10}^2 / g$ in the Pierson–Moskowitz limit ($\gamma = 1.0$). Integrating the third spectral moment yields deep-water surface Stokes drift $u_s(0) = \frac{16\pi^3}{g}\int f^3 S(f)\,df$ and the McWilliams (1997) turbulent Langmuir number $\mathrm{La}_t = \sqrt{u_{*w}/u_s(0)} \approx 0.30$.
