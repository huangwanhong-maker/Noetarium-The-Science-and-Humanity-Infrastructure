# Normal Gravity, Bouguer Anomalies & Airy–Pratt Crustal Isostasy

*Theory note for [`domains/geophysics`](../README.md) (`geophysics::gravity`). Verified numerically by nine C++20 checks and algebraically in [`formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean`](../../../formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean) (`D13`–`D18`).*

## 1. WGS84 Somigliana Normal Gravity & Slab Reductions

Reference gravity on the WGS84 ellipsoid obeys Somigliana's exact formula $g_0(\phi) = g_e (1 + k\sin^2\phi)/\sqrt{1 - e^2\sin^2\phi}$, matching equatorial ($9.7803253359\ \mathrm{m/s^2}$) and polar ($9.8321849378\ \mathrm{m/s^2}$, `D17`) reference accelerations. Free-Air reduction adds $+0.3086\,h\ \mathrm{mGal}$, while Bouguer slab reduction subtracts the infinite plate attraction $2\pi G \rho h$ (`D18`, $0.1119\ \mathrm{mGal/m}$ at $\rho = 2670\ \mathrm{kg/m^3}$).

## 2. Airy–Heiskanen & Pratt–Hayford Hydrostatic Compensation

- **Airy Mountain Root (`D13`, `D15`):** Equal lithostatic pressure at the base of a compensated mountain of height $h$ requires crustal root $r = h \rho_c / (\rho_m - \rho_c)$. Because $\rho_m - \rho_c \approx 500 < 2800 = \rho_c\ \mathrm{kg/m^3}$, crustal roots amplify surface topography by a factor of $5.6$ ($28\ \mathrm{km}$ root beneath a $5\ \mathrm{km}$ plateau).
- **Airy Oceanic Anti-Root (`D14`):** An ocean basin of depth $d_w$ floats on thinned oceanic crust with mantle anti-root $a = d_w (\rho_c - \rho_w) / (\rho_m - \rho_c)$ ($14.16\ \mathrm{km}$ anti-root for a $4\ \mathrm{km}$ abyssal basin).
- **Pratt Variable-Density Isostasy (`D16`):** Uniform compensation depth $D$ demands reduced block density $\rho_b = \rho_0 D / (D + h) < \rho_0$ beneath elevated plateaus.
