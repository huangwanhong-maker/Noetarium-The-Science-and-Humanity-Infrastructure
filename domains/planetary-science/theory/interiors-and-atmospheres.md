# Planetary Interiors and Comparative Planetary Atmospheres

## 1. Differentiated Planetary Interiors and Tidal Dissipation (`planetary_science::interiors`)

A differentiated terrestrial body of outer radius $R$, core radius $R_c = f R$, mantle density $\rho_m$, and core density $\rho_c > \rho_m$ has exact bulk density $\bar{\rho} = \rho_m + (\rho_c - \rho_m) f^3$ and exact dimensionless Moment-of-Inertia factor:

$$\mathrm{MoIF} = \frac{I}{M R^2} = \frac{2}{5}\,\frac{\rho_m + (\rho_c - \rho_m) f^5}{\rho_m + (\rho_c - \rho_m) f^3}.$$

A uniform sphere ($\rho_c = \rho_m$) attains $\mathrm{MoIF} = 2/5 = 0.400$ identically (Lean `W13`), while any denser interior core ($\rho_c > \rho_m$, $0 < R_c < R$) strictly depresses $\mathrm{MoIF} < 2/5$ (Lean `W14`), explaining why differentiated Earth ($0.331$) and Mars ($0.364$) sit well below the homogeneous Moon ($0.393$). Eliminating $\rho_c - \rho_m = (\bar{\rho} - \rho_m)/f^3$ yields an exact closed-form geophysical inversion recovering core radius fraction and core density directly from observed $(\bar{\rho}, \mathrm{MoIF}, \rho_m)$:

$$f = \sqrt{\frac{\frac{5}{2}\bar{\rho}\,\mathrm{MoIF} - \rho_m}{\bar{\rho} - \rho_m}}, \qquad \rho_c = \rho_m + \frac{\bar{\rho} - \rho_m}{f^3}.$$

Hydrostatic pressure integrates radially via $dP/dr = -\rho(r) g(r)$, reproducing the exact homogeneous limit $P_c = 3 G M^2 / (8\pi R^4)$ and the higher central pressure of differentiated iron cores (Lean `W17`). Elastic tidal deformation of a homogeneous sphere obeys Kelvin's Love number $k_2 = \frac{3/2}{1 + 19\mu/(2\rho g R)}$, bounded strictly inside $(0, 3/2)$ for positive rigidity $\mu > 0$ (Lean `W18`–`W19`). Synchronous satellites on eccentric orbits dissipate tidal power $\dot{E}_{\text{tide}} = \frac{21}{2}(k_2/Q) G M_p^2 R^5 n e^2 / a^6$ (Peale, Cassen & Reynolds 1979; Lean `W20`–`W21`), reproducing Io's volcanic global heat flux ($> 2\ \mathrm{W/m^2}$).

## 2. Radiative Equilibrium, Eddington Greenhouse, and Jeans Escape (`planetary_science::atmospheres`)

A fast-rotating planet at orbital semi-major axis $a$ with Bond albedo $A$ receiving stellar flux $S = S_0 (L/L_\odot) (a/\mathrm{AU})^{-2}$ establishes radiative equilibrium temperature $T_{\text{eq}} = [S(1-A)/(4\sigma)]^{1/4}$. Under the Eddington two-stream gray atmosphere approximation with infrared optical depth $\tau_{\text{IR}}$, the optically thin upper-atmosphere skin temperature is $T_{\text{skin}} = T_{\text{eq}}/2^{1/4}$ and the surface temperature satisfies:

$$T_{\text{sfc}} = T_{\text{eq}}\left(1 + \frac{3}{4}\tau_{\text{IR}}\right)^{1/4},$$

strictly warming the surface for every $\tau_{\text{IR}} > 0$ (Lean `W22`–`W23`) and capturing comparative climates across Mars, Earth, Venus, and Titan. Vertical hydrostatic balance yields isothermal scale height $H = R_{\text{gas}} T / (M g)$ and dry adiabatic lapse rate $\Gamma_d = g / c_p$. Thermal atmospheric loss at the exobase obeys the Jeans escape parameter $\lambda_J = G M m / (k_B T_{\text{exo}} R_{\text{exo}})$ and Maxwell–Boltzmann tail flux $\Phi_J = \frac{n_{\text{exo}} v_{\text{th}}}{2\sqrt{\pi}}(1 + \lambda_J)e^{-\lambda_J}$, scaling linearly with molecular mass (Lean `W24`) to explain why Earth retains $\mathrm{N}_2/\mathrm{O}_2$ while shedding $\mathrm{H}_2$ and why cold Titan retains a dense $\mathrm{N}_2$ atmosphere.

## References

- Peale, S. J., Cassen, P. and Reynolds, R. T. (1979), Melting of Io by tidal dissipation, *Science* 203, 892–894.
- Pierrehumbert, R. T. (2010), *Principles of Planetary Climate*, Cambridge University Press.
- Catling, D. C. and Kasting, J. F. (2017), *Atmospheric Evolution on Inhabited and Lifeless Worlds*, Cambridge University Press.
- Schubert, G., Turcotte, D. L. and Olson, P. (2001), *Mantle Convection in the Earth and Planets*, Cambridge University Press.
