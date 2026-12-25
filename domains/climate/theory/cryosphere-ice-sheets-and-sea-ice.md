# Cryosphere Ice-Sheet Mechanics, Stefan Sea-Ice Growth, and Eustatic Sea-Level Equivalent

*Companion note to `climate::cryosphere` ([ADR 0291](../../../development/decisions/0291-prices-itrf-cryosphere-and-atmospheric-chemistry-wave8.md)). Machine-checked theorems `Q11`–`Q15` live in [`PricesItrfCryoChemLaws.lean`](../../../formal/lean/Noetarium/CryoChemRefEcon/PricesItrfCryoChemLaws.lean).*

## 1. Nye Perfectly Plastic Parabolic Profile

Approximating grounded ice as a perfectly plastic medium with uniform basal yield stress $\tau_0 \approx 100\ \mathrm{kPa}$, force balance $-\rho_i g H \frac{\mathrm{d}H}{\mathrm{d}x} = \tau_0$ with margin condition $H(L) = 0$ integrates directly to the Nye–Oerlemans parabola:
$$H(x) = \sqrt{\frac{2\tau_0 (L - x)}{\rho_i g}}.$$

## 2. Vialov (1958) Exact Isothermal Glen's-Law ($n = 3$) Steady-State Profile

Under Glen's power-law rheology $\dot{\varepsilon} = A\tau^n$ ($n = 3$), vertically integrated shallow-ice flux $q(x) = \frac{2A}{n+2}(\rho_i g)^n H^{n+2}|H_x|^n$ balancing uniform accumulation $q(x) = a x$ yields the exact analytical Vialov dome profile:
$$H(x) = H_0 \left[1 - \left(\frac{x}{L}\right)^{\frac{n+1}{n}}\right]^{\frac{n}{2n+2}}, \qquad H_0 = 2^{\frac{n}{2n+2}}\left[\frac{(n+2)a}{2A(\rho_i g)^n}\right]^{\frac{1}{2n+2}} L^{1/2}.$$
Every interior point $x \in (0, L)$ satisfies $q(x) \equiv a x$ identically.

## 3. Stefan (1891) Conductive Sea-Ice Freezing and Eustatic Sea-Level Equivalent

Balancing latent heat release $\rho_i L_f \frac{\mathrm{d}h}{\mathrm{d}t}$ against conductive heat loss $k_i \Delta T / h$ gives the exact square-root freezing law $h(t) = \sqrt{h_0^2 + \frac{2k_i\Delta T}{\rho_i L_f} t}$. Melting grounded land-ice volume $V_i$ raises global-mean sea level by $\Delta\mathrm{SLE} = \frac{\rho_i V_i}{\rho_w A_{\mathrm{ocean}}}$ ($\approx 7.3\ \mathrm{m}$ for Greenland's $2.96\times 10^{15}\ \mathrm{m}^3$).
