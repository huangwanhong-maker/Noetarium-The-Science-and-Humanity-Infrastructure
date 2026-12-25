# Coupled Carbon–Climate Dynamics, ENSO Recharge–Discharge & Milankovitch Orbital Forcing

*Theory note for [`domains/climate`](../README.md) (`climate::coupled`, `climate::variability`, `climate::orbital_forcing`). Verified numerically by three C++20 check suites and algebraically in [`formal/lean/Noetarium/Planetary/ClimateAndAtmosphereLaws.lean`](../../../formal/lean/Noetarium/Planetary/ClimateAndAtmosphereLaws.lean) (`P07`–`P16`).*

## 1. Coupled 3-Box Ocean–Atmosphere Carbon & Energy (`climate::coupled`)

Standing directly on [`air_sea::fluxes`](../../air-sea/theory/bulk-fluxes-and-surface-waves.md), `climate::coupled` tracks atmospheric carbon $C_a$, upper-ocean mixed-layer DIC $C_s$, and deep-ocean DIC $C_d$ alongside a Geoffroy-style two-layer ocean–atmosphere temperature anomaly $(\Delta T_s, \Delta T_d)$.

- **Exact Carbon Conservation:** Internal air–sea transfer $F_{\text{as}}$ (computed live via `air_sea::fluxes::air_sea_co2_flux`) and deep ventilation $F_{\text{sd}}$ cancel identically in $d(C_a + C_s + C_d)/dt = E(t)$ (Lean theorem `P07`, numerical residual $< 10^{-10}\ \mathrm{PgC}$ over 200 years).
- **Revelle Buffering & Positive Thermal Feedback:** Seawater surface $p\mathrm{CO}_2$ obeys $p\mathrm{CO}_2^{\text{sea}} = p\mathrm{CO}_{2,0}(1 + R_{\text{Rev}}\,\Delta C_s/C_{s,0})\exp(0.0423\,\Delta T_s)$. Revelle factor $R_{\text{Rev}} \approx 10 > 1$ amplifies surface $p\mathrm{CO}_2$ resistance to uptake (`P09`), while Takahashi thermal solubility reduction strictly reduces ocean uptake under warming (`P10`), creating a positive climate–carbon feedback ($+20\text{--}30\ \mathrm{ppm}$ additional atmospheric $\mathrm{CO}_2$ after a $1000\ \mathrm{PgC}$ pulse).

## 2. Jin (1997) ENSO Recharge–Discharge Oscillator (`climate::variability`)

Equatorial eastern Pacific SST anomaly $T_E$ and basin-mean thermocline depth / warm-water volume anomaly $h_W$ evolve via:

$$\frac{dT_E}{dt} = R(\mu_B)\,T_E + \gamma h_W - e_n T_E^3, \qquad \frac{dh_W}{dt} = -r h_W - \alpha b_0 T_E, \qquad R(\mu_B) = b \mu_B - \varepsilon_T.$$

- **Hopf Bifurcation:** Linear stability crosses neutrality precisely at critical Bjerknes coupling $\mu_c = (r + \varepsilon_T)/b$ (`P11`–`P12`). Above $\mu_c$, cubic saturation establishes a self-sustained 3.5–4.5 yr El Niño / La Niña limit cycle whenever $4\gamma\alpha b_0 > (R + r)^2$ (`P13`).
- **Wyrtki Quadrature Predictability:** At El Niño peak ($T_E > 0, h_W \approx 0$), $\dot{h}_W = -\alpha b_0 T_E < 0$ discharges equatorial heat content (`P14`), producing a $\sim 9\text{--}12$ month thermocline lead ahead of eastern Pacific SST.

## 3. Exact Berger (1978) Insolation & 800-kyr Milankovitch Cycles (`climate::orbital_forcing`)

Using Berger's (1978) convention where $\varpi$ is Earth's heliocentric longitude of perihelion ($\varpi_0 = 102.937^\circ$ at J2000, placing perihelion in boreal winter $\lambda_p = \varpi + 180^\circ = 282.937^\circ$ and aphelion in boreal summer):

$$Q(\phi, \lambda) = \frac{S_0}{\pi}\left(\frac{1 - e\cos(\lambda - \varpi)}{1 - e^2}\right)^2 (H_0 \sin\phi\sin\delta + \cos\phi\cos\delta\sin H_0).$$

- **Global Annual Mean Invariant:** Integrating over latitude and orbital time via Kepler's second law recovers $\bar{Q}_{\text{global}} = S_0 / (4\sqrt{1 - e^2})$ (`P15`, verified numerically to $6.6 \times 10^{-6}$).
- **Quaternary 65°N Summer Solstice Reconstruction:** Leading Berger (1978) / Berger–Loutre (1991) obliquity (41 kyr) and climatic precession (23/19 kyr) harmonics calibrated to J2000 reproduce present-day $Q_{65^\circ\text{N}} \approx 478\ \mathrm{W/m^2}$, the Last Glacial Maximum trough ($\sim 471\ \mathrm{W/m^2}$ at 21 ka), the Mid-Holocene Thermal Maximum ($\sim 526\ \mathrm{W/m^2}$ at 10.5 ka), and the Eemian interglacial peak ($\sim 543\ \mathrm{W/m^2}$ at 127 ka), driven by the exact $4e$ perihelion–aphelion flux contrast (`P16`).
