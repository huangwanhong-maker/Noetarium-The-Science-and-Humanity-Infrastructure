# Climate bias adjustment

[adjustment.hpp](include/climate/adjustment/adjustment.hpp) implements empirical quantile mapping (QM), additive quantile delta mapping (QDM) of temperature and a two-part precipitation adjustment. Link `climate::adjustment`. Supply three series representing the same variable, spatial support, season, units and observation interval.

| Input | Role |
|---|---|
| `observations` | Reference-period observations or a declared gridded estimate |
| `historical` | Same reference period in a model |
| `projected` | The model under a target climate or during a held-out period |

Lengths may differ. A rank method matches distributions, so these inputs do not need day-by-day synchronization. Remove invalid values before fitting. NaNs are excluded independently from the three distributions, and target NaNs retain their positions. Infinities and negative rainfall are rejected.

## Temperature

```cpp
#include <climate/adjustment/adjustment.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace climate::adjustment;
  const std::array observations{1.,2.,3.,5.,7.};
  const std::array historical{4.,6.,8.,10.,12.};
  const std::array projected{15.,13.,11.,9.,7.};
  auto qm = temperature_qm(observations, historical, projected);
  auto delta = temperature_qdm(observations, historical, projected);
  std::cout << qm.front() << " and " << delta.front() << '\n';
}
```

The projected maximum is 3 °C above the model's historical maximum. Ordinary QM gives the largest observed value, 7 °C. Additive QDM gives 10 °C. For a projected value $x$, let $F_h$ and $F_p$ denote historical and projected model ranks, and $Q_o$ and $Q_h$ the observed and historical quantile functions.

$$
x_{\mathrm{QM}}=Q_o(F_h(x)),\qquad
x_{\mathrm{QDM}}=Q_o(p)+x-Q_h(p),\qquad p=F_p(x).
$$

Quantiles interpolate order statistics at positions $i/(n-1)$ with zero-based $i$ (type 7). The inverse linearly interpolates between adjacent distinct values, assigns ties their midrank and clamps at the endpoints. A singleton's matching rank is 0.5. The reference, historical and projected empirical quantiles can be estimated on different grid sizes. The returned values preserve the raw additive transfer. Ranks can cross after adjustment. Re-estimating a quantile of the adjusted series is then a different operation.

## Rain frequency and conditional intensity

[The original QDM paper](https://doi.org/10.1175/JCLI-D-14-00754.1) emphasizes relative precipitation changes. The implementation here handles occurrence explicitly. Choose a wet-day cutoff $w$ in mm, default 1. For each period let $f$ be its fraction of finite days reaching $w$ and $Q^+$ the quantile conditional on reaching that cutoff.

1. Compute $f^*=\mathrm{clip}(f_o+f_p-f_h,0,1)$. For $n$ valid projected days select the largest $k=\mathrm{round}(nf^*)$ amounts. A half day rounds upward. This transfers an absolute change in occurrence.
2. For the selected days in ascending order, use rank $p=i/(k-1)$ or $0.5$ for a single day. Assign $\max(w,Q_o^+(p)Q_p^+(p)/Q_h^+(p))$. All other finite days become dry, with zero rainfall. The positive denominator avoids ratios at zero.
3. Inspect `valid`, `projected_wet`, `adjusted_wet`, `target_frequency`, `frequency_clipped`, `boundary_tie`, `floor_hits` and `rank_crossings`. A nonzero target without a wet sample in every period has no fitted conditional intensity and raises an error.

Call `precipitation_qdm(observations, historical, projected, wet_mm, tie_key)` and read `.values`. The optional key orders equal amounts from small to large. With equal or omitted keys, the original order breaks ties, favouring later tied days at the wet boundary. This can create artificial runs when many dry days are promoted. Use an independently justified auxiliary predictor or assess sensitivity to different tie keys. This design preserves a relative change at each selected conditional rank before flooring. It does not constrain annual rainfall totals.

## Seasonal application and validation

`by_month({obs, mo}, {hist, mh}, {projected, mp}, temperature_qdm)` fits twelve independent groups using unsigned month labels 1 through 12. For rain, supply a callback such as `[](auto& o, auto& h, auto& f) { return precipitation_qdm(o,h,f).values; }`. Each group with valid target values requires both training groups. A seasonal application may have fewer tail samples than a pooled fit.

The [C++ tests](tests/check_adjustment.cpp) compare unequal sample sizes and ties with [SciPy ranks and NumPy quantiles](tests/reference.py), and exercise constant offsets, endpoint saturation, dry-day selection, frequency clipping, floor effects, missingness and crossings. Run `check_climate_adjustment`. The Python calculation is optional.

For a study of changing rainfall, evaluate the adjustment on withheld years. Compare the [running maxima, dry runs and compound indices](../extremes/) as well as the marginal distributions. Separate univariate adjustments can alter dependence between variables, storm footprints and joint heat and drought events. [Lehner et al.](https://ascmo.copernicus.org/articles/9/29/2023/) discuss wet-day biases and changes in the projected signal. Recent alternatives include [differentiable precipitation adjustment](https://gmd.copernicus.org/articles/19/11225/2026/). A fair comparison needs the same held-out grid, sampling interval and extreme-event diagnostics.
