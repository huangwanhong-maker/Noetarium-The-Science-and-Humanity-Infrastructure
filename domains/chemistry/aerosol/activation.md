# Water uptake and cloud activation

## Critical points without a dilute approximation

Use the [Petters–Kreidenweis κ-Köhler relation](https://acp.copernicus.org/articles/7/1961/2007/). Let $d$ denote dry diameter, $D$ wet diameter, $v=(D/d)^3-1$ the ratio of water volume to dry volume, and $S$ saturation ratio. With surface tension $\sigma$, water molar mass $W_w$ and liquid density $\rho_w$,

$$
A=\frac{4\sigma W_w}{RT\rho_w},\qquad
\log S=-\log(1+\kappa/v)+\frac{A/d}{(1+v)^{1/3}}.
$$

Use the same length unit for $A,d,D$. The functions return diameters in nm. `Water{}` uses 298.15 K, 997 kg/m³ and 0.072 N/m. To vary temperature, supply all three properties. `water_surface_tension(T)` implements the [IAPWS ordinary-water coexistence curve](https://iapws.org/public/documents/CH-L9/Surf-H2O-2014.pdf) from 273.16 to 647.096 K. The zero-tension critical endpoint is excluded from the droplet calculation. For supercooled water or surfactant solutions a separately justified tension and density are needed.

For $0<\kappa\le6$, the maximum occurs where

$$
\frac{A}{d} = \frac{3\kappa(1+v)^{4/3}}{v(v+\kappa)}.
$$

The logarithmic derivative of the right side has the sign of $-2v^2+(\kappa-6)v-3\kappa$, so there is one stationary point. The library restricts forward κ to $[0,6]$ to use this simple uniqueness argument. This range covers the usual atmospheric values discussed by Petters and Kreidenweis. The special case κ = 0 is a perfectly wettable insoluble sphere. Its threshold is the Kelvin limit at the dry surface.

`critical_point` solves for $\log v$ and returns wet diameter and fractional supersaturation $s=S-1$. `critical_dry_nm` inverts the maximum directly at fixed $s>0$ by solving

$$
\log(1+s)+\log(1+\kappa/v)=\frac{3\kappa(1+v)}{v(v+\kappa)}.
$$

The critical dry diameter divided by $A$ depends only on $s,\kappa$, which permits reuse across temperatures. `activation_kappa` solves the remaining scalar inverse and returns an empty optional for incompatible measurements. `dilute_supersaturation` approximates $\log S_c$ by $\sqrt{4(A/d)^3/(27\kappa)}$ before conversion to $s$. It is useful for checking the large-growth limit. It overestimates the activation threshold appreciably at 20 nm and κ = 0.01.

At relative humidity from zero to one, `wet_diameter_nm` selects the lower stable branch. `growth_kappa` inverts a positive humidity measurement using the measured wet diameter. This diagnostic can return values above the forward-model range. Neither path resolves deliquescence, hysteresis, changing surface composition or kinetic delay.

```cpp
#include <chemistry/aerosol/activation.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace chemistry::aerosol;
  auto peak = critical_point(100, .3);
  auto wet = wet_diameter_nm(100, .90, .3);
  std::cout << wet << ' ' << peak.wet_nm << ' '
            << 100 * peak.supersaturation << '\n';

  Spectrum dry({30, 60, 120, 240}, std::array{12., 0., 30.});
  if (auto k = compatible_kappa(dry, .002, 30, 30))
    std::cout << k->lower << ' ' << k->upper << '\n';
}
```

At 90% RH the 100 nm particle grows to 149.87 nm. It reaches its critical point at 656.74 nm and 0.21365% supersaturation. The separate histogram has 30 particles per cm³ above 120 nm and an empty 60–120 nm bin. An observation of exactly 30 activated particles per cm³ at 0.2% allows every critical dry diameter inside the gap. The inverse returns an interval by locating both crossings of the count bounds under the monotone response. Incompatible count intervals return an empty optional. The result is a feasibility interval conditional on the supplied spectrum and model.

## Mixing and number distributions

- `dry_mixture` sums dry component volumes $V_i=m_i/\rho_i$ and uses $\kappa=\sum_i\kappa_iV_i/\sum_iV_i$ for an internally mixed particle. With a specified number concentration it returns the diameter of equal-volume spheres. For dispersed particles this is the cube root of the mean cubed diameter.
- `activated` sums independent lognormal modes. Each has a number concentration, dry number median, geometric standard deviation and κ. A standard deviation of one places all particles exactly at the median, including the activation threshold. Distinct modes can have different compositions.
- `Spectrum` takes dry diameter edges and integrated counts. `Spectrum::from_dndlog10` converts densities per base-10 logarithmic diameter interval. Within a bin counts vary uniformly in log diameter. Thresholds beyond the instrument range give all or none of the measured particles, without extrapolating the tails.

For lognormal modes let $\mu=\log d_{\rm median}$ and $\omega=\log\sigma_g$. The unnormalized moment $r$ above critical dry diameter $d_c$ is

$$
\frac{N}{2}\exp(r\mu+r^2\omega^2/2)
\operatorname{erfc}\left(\frac{\log d_c-\mu-r\omega^2}{\sqrt2\,\omega}\right).
$$

Orders zero and three give activated number and, after multiplication by $\pi/6$ and conversion of units, dry volume fraction. A count fit alone need not reproduce the dry mass carried by activated particles.

## Retrieving apparent hygroscopicity

`fit_mixing` compares a single shared κ and an external mixture of two κ values from a strictly increasing grid. The latter assumes the same number share $q$ of the upper class in every bin and observation. At fixed endmembers, let $a_l$ be the predicted count from the lower class, $\Delta_l$ the upper prediction minus $a_l$, $y_l$ the measurement and $w_l>0$ its weight. The minimum of the weighted squared errors occurs at

$$
q = \operatorname{clip}_{[0,1]}
\frac{\sum_l w_l\Delta_l (y_l-a_l)}{\sum_l w_l \Delta_l^2}.
$$

Enumerate pairs and retain single-class solutions on exact ties. A zero denominator gives no information about the fraction. The grid search is global on the supplied grid and costs $O(nK^2)$ for $n$ records and $K$ candidates once predictions are tabulated. A returned pair summarizes one minimizing model. Other pairs can give indistinguishable number predictions. Variations in composition, size-dependent mixing and instrument offsets all complicate chemical interpretation. See the [Southern Ocean temporal test](ace.md).
