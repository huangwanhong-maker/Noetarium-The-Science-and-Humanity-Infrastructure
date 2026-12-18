# Moving hazards and design-life risk

A return level describes a distribution in one year. A design-life calculation asks how often a threshold will be crossed during a sequence of years. The distinction matters even in a stationary climate. With independent annual maxima, a 1% annual exceedance probability gives a 26.03% probability of at least one exceedance in 30 years.

## Fit a frequency curve

[hazards.hpp](include/climate_risk/hazards.hpp) uses the generalized extreme value distribution for block maxima. $F(x)=\exp[-(1+\xi(x-\mu)/\sigma)^{-1/\xi}]$ on its support, with the Gumbel limit at $\xi=0$. Positive $\xi$ gives a heavy upper tail. SciPy's `genextreme` uses the opposite sign. `level(T)` solves $1-F(x)=1/T$. Inputs must share the same duration, units and datum. A peak rainfall rate, daily rainfall total and annual maximum flood depth require different data and exposure models.

```cpp
#include <climate_risk/hazards.hpp>
#include <iostream>
#include <vector>

int main() {
  using namespace climate_risk::hazards;
  const Trend trend{{60., 12., .10}, 0., 4., .04};
  std::vector<AnnualMax> future;
  for (int year = 0; year < 30; ++year) future.push_back(trend(.03 * year));
  const auto original = trend(0).level(100.);
  std::cout << risk(future, original).any_exceedance << '\n';
  std::cout << design_level(future, .10) << '\n';
}
```

The example assumes a local change per degree of warming. No universal relationship between warming and local floods is implied.

1. Check the observation period, station history, completeness and homogeneity. A missing year has an unknown maximum. Use the [daily extremes module](../climate/extremes/) to calculate comparable block summaries.
2. `l_moments` estimates a stationary GEV from the first three sample L-moments. It uses unbiased probability-weighted moments and numerically inverts L-skewness. Constant and degenerate samples are rejected.
3. `fit` takes one `Peak{covariate, maximum}` per block. By default location varies linearly and scale stays fixed. `Options` can also vary log scale, suppress the location trend or hold the shape fixed. Covariates are centered at their sample mean. The model evaluates $\mu_0+b(x-\bar x)$ and $\sigma_0\exp[c(x-\bar x)]$. Shape is constant over the series. The free-shape search tries several starting values with finite support, under explicit default bounds of −0.45 and 0.6. Inspect `shape_boundary` and compare multiple specifications. Convergence to a local optimum does not prove identification.
4. Compare the likelihood or AIC on identical samples, hold out blocks and examine the implied tails. `bootstrap_level` simulates independent maxima from the fitted model, refits the same specification and returns every future return-level estimate and the number of boundary fits. Nonconvergence raises an error. This estimates conditional sampling uncertainty. Include separate climate scenarios, alternative shapes, dependence and observation error for a wider uncertainty assessment.

For fixed threshold $h$, the expected count is $\sum_t (1-F_t(h))$ by linearity. Independence conditional on the chosen scenario gives $P(\mathrm{any})=1-\prod_t F_t(h)$. The code sums negative log CDFs and uses `expm1` to retain precision for rare events. `design_level` inverts the latter probability monotonically, following the [design-life approach](https://doi.org/10.1002/wrcr.20425). For persistent extremes the count still has this expectation, while the probability of any exceedance needs a dependence model. See [a recent assessment of changing rainfall shape](https://doi.org/10.1029/2023WR036426) and [extreme rainfall estimation methods](https://doi.org/10.1002/met.70233).

## Compound hazards

[compound.hpp](include/climate_risk/compound.hpp) offers two different estimands.

- For synchronized **blocks**, the logistic extreme-value copula has $C(u,v)=\exp\{-[(-\ln u)^{1/\alpha}+(-\ln v)^{1/\alpha}]^\alpha\}$. Pass marginal **exceedance** probabilities to `Logistic{alpha}.joint(p,q)`. The result includes the probabilities of both, either, only the first, only the second and neither. At $\alpha=1$ the margins are independent. At zero the ranks coincide. The upper tail dependence coefficient is $2-2^\alpha$. `from_ranks` uses $\alpha=1-\tau$ with Kendall's rank correlation. It rejects tied samples and negative association. Use another model for asymmetric dependence, zero-inflated margins or asymptotic independence with finite-threshold association. Compare [the logistic family in evd](https://cran.r-project.org/web/packages/evd/evd.pdf).
- For individual **events**, de-cluster each record and provide strictly increasing peak times in the same units and epoch. `coincide(a,b,earliest,latest)` admits $t_b-t_a$ in a closed interval. Dynamic programming first maximizes the number of pairs, then minimizes total absolute lag. Each peak can appear once. Complexity and traceback memory are both $O(nm)$. Splitting a long record into noninteracting windows requires preserving all candidate pairs at boundaries.

Two peaks in the same year may be months apart. Neither calculation alone shows compound inundation at a site. Link dates to hydraulic boundary conditions and test the selected lag window. See [deltaic and estuarine lag structures](https://www.nature.com/articles/s44304-026-00313-5) and [nonstationary compound flood risk](https://doi.org/10.1029/2026WR044173).

## Verification

The [SciPy reference](tests/hazards_reference.py) generates a structured numerical example and checks a five-parameter likelihood and the specialized Gumbel estimator. [The C++ checks](tests/check_hazards.cpp) also cover finite endpoints, near-zero shape, estimator recovery, rare levels and changes over the design life. [Compound checks](tests/check_compound.cpp) include analytic dependence limits and 961 comparisons against exhaustive, unrestricted event matching.
