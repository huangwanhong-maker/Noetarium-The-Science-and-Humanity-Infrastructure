# Atmospheric Photochemistry: Chapman Ozone, Leighton PSS, and Methane–OH Lifetimes

*Companion note to `meteorology::chemistry` ([ADR 0291](../../../development/decisions/0291-prices-itrf-cryosphere-and-atmospheric-chemistry-wave8.md)). Machine-checked theorems `Q16`–`Q20` live in [`PricesItrfCryoChemLaws.lean`](../../../formal/lean/Noetarium/CryoChemRefEcon/PricesItrfCryoChemLaws.lean).*

## 1. Chapman (1930) Stratospheric Ozone Cycle

Balancing odd-oxygen ($\mathrm{O}_x = \mathrm{O} + \mathrm{O}_3$) production $2 J_2 [\mathrm{O}_2]$ against loss $2 k_3 [\mathrm{O}][\mathrm{O}_3]$ alongside fast partitioning $[\mathrm{O}]/[\mathrm{O}_3] = J_3 / (k_2 [\mathrm{O}_2] M)$ gives the exact analytical Chapman steady state:
$$[\mathrm{O}_3]^* = [\mathrm{O}_2]\sqrt{\frac{J_2 k_2 M}{J_3 k_3}}, \qquad [\mathrm{O}]^* = \frac{J_3}{k_2 [\mathrm{O}_2] M}\,[\mathrm{O}_3]^*.$$

## 2. Leighton (1961) Tropospheric $\mathrm{NO}_x\text{--}\mathrm{O}_3$ Photostationary State

Fast cycling between $\mathrm{NO}_2 + h\nu \xrightarrow{J} \mathrm{NO} + \mathrm{O}_3$ and $\mathrm{NO} + \mathrm{O}_3 \xrightarrow{k_1} \mathrm{NO}_2 + \mathrm{O}_2$ strictly conserves total odd nitrogen $\mathrm{NO}_x = [\mathrm{NO}] + [\mathrm{NO}_2]$ and total oxidant $\mathrm{O}_x = [\mathrm{O}_3] + [\mathrm{NO}_2]$. Setting $\Phi = \frac{J[\mathrm{NO}_2]}{k_1[\mathrm{NO}][\mathrm{O}_3]} = 1$ yields the exact positive quadratic root for $[\mathrm{O}_3]_{\mathrm{eq}} \in (0, \mathrm{O}_x)$:
$$[\mathrm{O}_3]_{\mathrm{eq}}^2 + \left(\mathrm{NO}_x - \mathrm{O}_x + \frac{J}{k_1}\right)[\mathrm{O}_3]_{\mathrm{eq}} - \frac{J}{k_1}\mathrm{O}_x = 0.$$

## 3. Arrhenius Kinetics and Tropospheric $\mathrm{CH}_4\text{--}\mathrm{OH}$ Lifetime

With JPL-19 Arrhenius parameters $A = 2.45\times 10^{-12}\ \mathrm{cm^3\,molec^{-1}\,s^{-1}}$ and $E_a / R = 1775\ \mathrm{K}$, $k(T) = A\exp(-1775/T)$ gives the tropospheric methane chemical lifetime $\tau_{\mathrm{CH}_4} = (k(T)[\mathrm{OH}])^{-1}$ ($\approx 8.8\ \mathrm{yr}$ at $272\ \mathrm{K}$ for $[\mathrm{OH}] = 10^6\ \mathrm{molec\,cm^{-3}}$) and first-order steady-state burden $B^* = E\tau$.
