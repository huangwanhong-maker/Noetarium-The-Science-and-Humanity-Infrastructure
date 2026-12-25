# Earth Rotation, Chandler Wobble, LOD Coupling, and Lunisolar Precession

*Companion note to `geodesy::rotation` ([ADR 0290](../../../development/decisions/0290-geodesy-rotation-seafloor-histology-and-aspic-logic-wave7.md)). Machine-checked theorems `G01`–`G06` live in [`RotationSeafloorKroghAndLogicLaws.lean`](../../../formal/lean/Noetarium/GeodesyHistologyLogic/RotationSeafloorKroghAndLogicLaws.lean).*

## 1. Rigid-Body Euler Free Precession and Elastic Chandler Lengthening

For an axially symmetric oblate rigid body with polar moment of inertia $C$ and equatorial moment $A < C$, torque-free Euler dynamics yield free nutation of the spin pole at angular frequency $\sigma_E = \frac{C - A}{A}\Omega$, giving period in sidereal days:
$$T_{\mathrm{Euler}} = \frac{A}{C - A} = \frac{1 - H}{H}, \qquad H = \frac{C - A}{C}.$$
With Earth's IERS dynamical ellipticity $H \approx 1/305.45$, $T_{\mathrm{Euler}} \approx 304.45\ \mathrm{sidereal\ days}$.

Real mantle elasticity and the pole tide yield under centrifugal loading, reducing the restoring torque by $(1 - k_2/k_s)$ where $k_2 \approx 0.301$ is the tidal Love number and $k_s \approx 0.942$ is the secular fluid Love number:
$$T_{\mathrm{Chandler}} = \frac{T_{\mathrm{Euler}}}{1 - k_2 / k_s} > T_{\mathrm{Euler}} \qquad (0 < k_2 < k_s).$$
This lengthens the observed Chandler wobble to $\approx 447\ \mathrm{sidereal\ days}$ (real Earth $\approx 433\text{--}435$ solar days once fluid-core decoupling is added).

## 2. Exact Axial Angular-Momentum Conservation and Length of Day (LOD)

Total axial angular momentum of the coupled solid Earth plus fluid envelope (atmosphere and oceans) is conserved identically in the absence of external torques:
$$L = (C_0 + \Delta C)\,\Omega_1 + \Delta H_{\mathrm{fluid}} = C_0\,\Omega_0.$$
Solving exactly for $\Omega_1$ gives the exact fractional length-of-day change:
$$\frac{\Delta\mathrm{LOD}}{\mathrm{LOD}_0} = \frac{\Omega_0}{\Omega_1} - 1 = \frac{\Delta C / C_0 + \Delta H_{\mathrm{fluid}} / (C_0\Omega_0)}{1 - \Delta H_{\mathrm{fluid}} / (C_0\Omega_0)},$$
which reduces for small perturbations to the linearized atmospheric angular-momentum identity $\Delta\mathrm{LOD}/\mathrm{LOD}_0 \approx \Delta C/C_0 + \Delta H_{\mathrm{fluid}}/(C_0\Omega_0)$. Both an increase in polar inertia ($\Delta C > 0$, e.g., polar ice-sheet melt raising equatorial sea level) and stronger prograde westerly winds ($\Delta H_{\mathrm{fluid}} > 0$) strictly slow the solid Earth ($\Omega_1 < \Omega_0$, $\Delta\mathrm{LOD} > 0$).

## 3. Lunisolar Axial Precession

Averaging the gravitational torque exerted by an external body of standard gravitational parameter $GM$ on an oblate Earth with obliquity $\varepsilon$, semi-major axis $a$, and eccentricity $e$ produces the retrograde precession rate in longitude:
$$\dot{\psi}_{\mathrm{body}} = \frac{3}{2}\,\frac{GM}{\Omega\,a^3 (1 - e^2)^{3/2}}\,H\cos\varepsilon,$$
modulated by $(1 - \frac{3}{2}\sin^2 i)$ for the Moon's $i \approx 5.145^\circ$ orbital inclination to the ecliptic. Summing solar ($\approx 15.9''/\mathrm{yr}$) and lunar ($\approx 34.4''/\mathrm{yr}$) torques yields $\dot{\psi} \approx 50.3''/\mathrm{yr}$, corresponding to the canonical $25{,}770$-year axial precession cycle.

## 4. Epistemic Grades

- **Grade A (exact):** Euler free-nutation formula, Chandler period lengthening monotonicity, exact $L = C\Omega + H_{\mathrm{fluid}}$ conservation, and first-order gravitational torque precession rate.
- **Grade B (geophysical parameters):** IERS reference constants ($C$, $H$, $k_2$, $k_s$, $\Omega_0$) and omission of fluid outer-core decoupling in the single-shell elastic Chandler formula.
