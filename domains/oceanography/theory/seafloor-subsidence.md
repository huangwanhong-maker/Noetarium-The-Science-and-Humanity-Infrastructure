# Oceanic Lithospheric Thermal Subsidence and Cooling-Plate Bathymetry

*Companion note to `oceanography::seafloor` ([ADR 0290](../../../development/decisions/0290-geodesy-rotation-seafloor-histology-and-aspic-logic-wave7.md)). Machine-checked theorems `G07`–`G10` live in [`RotationSeafloorKroghAndLogicLaws.lean`](../../../formal/lean/Noetarium/GeodesyHistologyLogic/RotationSeafloorKroghAndLogicLaws.lean).*

## 1. Half-Space Cooling Law ($\sqrt{t}$ Depth and $t^{-1/2}$ Heat Flow)

New oceanic lithosphere forms at mid-ocean ridges at uniform asthenospheric temperature $T_m$ and cools conductively from above ($T_s = 0\,^\circ\mathrm{C}$) according to the 1D similarity solution $T(z,t) = T_s + (T_m - T_s)\,\mathrm{erf}(z / 2\sqrt{\kappa t})$. Balancing the thermal contraction column against isostatic seawater loading ($\rho_m > \rho_w$) gives the exact square-root-of-age subsidence law (Parsons & Sclater 1977):
$$d_{\mathrm{HS}}(t) = d_r + C_{\mathrm{sub}}\sqrt{t}, \qquad C_{\mathrm{sub}} = \frac{2\alpha\rho_m(T_m - T_s)}{\rho_m - \rho_w}\sqrt{\frac{\kappa}{\pi}}.$$
With Parsons–Sclater parameters ($\rho_m = 3330$, $\rho_w = 1030\ \mathrm{kg/m^3}$, $\alpha = 3.28\times 10^{-5}\ \mathrm{K}^{-1}$, $T_m = 1350\,^\circ\mathrm{C}$, $\kappa = 0.80\times 10^{-6}\ \mathrm{m^2/s}$), $C_{\mathrm{sub}} \approx 357.8\ \mathrm{m\,Myr}^{-1/2}$, matching global oceanic ridge flanks from $0$ to $\approx 70\ \mathrm{Myr}$.

The surface conductive heat flux follows directly from Fourier's law at $z = 0$:
$$q(t) = k\left.\frac{\partial T}{\partial z}\right|_{z=0} = \frac{k(T_m - T_s)}{\sqrt{\pi\kappa t}} \propto t^{-1/2}.$$

## 2. Cooling-Plate Model and Abyssal Flattening

Beyond $\approx 70\text{--}80\ \mathrm{Myr}$, observed abyssal seafloor subsides more slowly than $\sqrt{t}$ due to basal mantle heat supply. Fixing an isothermal base $T(L, t) = T_m$ at finite plate thickness $L$ gives the exact Fourier-series solution:
$$d_{\mathrm{plate}}(t) = d_r + (d_\infty - d_r)\left[1 - \frac{8}{\pi^2}\sum_{k=0}^{\infty}\frac{\exp\!\left(-(2k+1)^2 t/\tau_0\right)}{(2k+1)^2}\right],$$
where the asymptotic abyssal depth and fundamental thermal time constant are
$$d_\infty = d_r + \frac{\alpha\rho_m(T_m - T_s)L}{2(\rho_m - \rho_w)}, \qquad \tau_0 = \frac{L^2}{\pi^2\kappa}.$$
For Parsons–Sclater ($L = 125\ \mathrm{km}$), $\tau_0 \approx 62.8\ \mathrm{Myr}$ and $d_\infty \approx 6494\ \mathrm{m}$; for Stein & Stein (1992) GDH1 ($L = 95\ \mathrm{km}$), flattening occurs earlier around $5.65\ \mathrm{km}$. For every $t \ge 0$, $d_r \le d_{\mathrm{plate}}(t) < d_\infty$ strictly, and $d_{\mathrm{plate}}$ converges to $d_{\mathrm{HS}}$ in the short-time limit $t \ll \tau_0$.

## 3. Epistemic Grades

- **Grade A (exact):** 1D conductive heat-equation half-space similarity solution, Fourier-series plate solution, strict depth monotonicity, and $d_{\mathrm{plate}}(t) \le d_\infty$ bound.
- **Grade B (canonical marine geophysics parameterizations):** Parsons & Sclater (1977) and Stein & Stein (1992, GDH1) effective constant conductivity, diffusivity, and plate thickness (neglecting hydrothermal cooling near ridge axes and sediment loading).
