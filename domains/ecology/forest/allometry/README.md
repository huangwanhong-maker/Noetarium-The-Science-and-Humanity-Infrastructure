# From measured trees to aboveground carbon

A tree-height instrument can bias every record at a site. An uncertain biomass equation can shift every estimate in both censuses. Those errors may accumulate in a stock estimate and partly cancel in a change estimate. This module fits equations to harvested trees, checks them on separate sites and carries shared uncertainty through to linear combinations of stocks.

The [observed case](harvest.md) uses 4,004 destructive harvests from 58 tropical sites. A small test split and a full round of site holdouts disagree about which equation predicts individual trees best. Both favor including wood density and height for the median site-total error.

Link `ecology::forest_allometry` and include `<ecology/forest/allometry/allometry.hpp>` with C++20. Use the [existing forest schemes](../include/ecology/forest/allometry.hpp) to look up fixed equations by taxon. See [plot analysis](../analysis/) for sampling uncertainty and [stand dynamics](../dynamics/) for mortality, disturbance and transfers between carbon pools.

| Header | Main operations |
|---|---|
| [model.hpp](include/ecology/forest/allometry/model.hpp) | `Model::fit` for site effects and fixed exponents, `Model::from_power` for a declared diameter law, `Model::linear` for conditional log predictors |
| [stock.hpp](include/ecology/forest/allometry/stock.hpp) | `predict` for one stem, `stock` for joint means and covariances, `mixture` for sensitivity to the equation |
| [transfer.hpp](include/ecology/forest/allometry/transfer.hpp) | `evaluate` on new sites, `validate` for geographic folds, `SiteBands` for split conformal intervals on site totals |

## A repeated inventory

The synthetic 0.25 ha plot below starts with two trees. Only one returns and a third enters. Tag 3 shares the same uncertainty in wood density across visits. Each census has its own height instrument. Each diameter has an independent error. All numerical assumptions are illustrative.

```cpp
#include <ecology/forest/allometry/allometry.hpp>
#include <array>
#include <cmath>
#include <iostream>

int main() {
  namespace a = ecology::forest::allometry;
  a::Matrix c(2);
  c(0,0) = .025;
  c(0,1) = c(1,0) = -.002;
  c(1,1) = .00025;
  a::Model fit(a::Equation::volume, {-2.5, .96}, c, .08, .03);
  const std::array visits{
    a::Stem{9, 3, 2019, {36, 22, .65}, {{7,0,0,.07}, {10,0,.04}, {20,.02}}},
    a::Stem{9, 4, 2019, {13, 10, .43}, {{8,0,0,.05}, {10,0,.04}, {21,.02}}},
    a::Stem{9, 3, 2024, {39, 24, .65}, {{7,0,0,.07}, {11,0,.04}, {22,.02}}},
    a::Stem{9, 6, 2024, {11,  9, .52}, {{9,0,0,.05}, {11,0,.04}, {23,.02}}}
  };
  const double w = 1. / (1000 * .25);   // kg on the plot to Mg per ha
  const std::array reports{a::Vector{ w, w, 0, 0},
                           a::Vector{ 0, 0, w, w},
                           a::Vector{-w,-w, w, w}};
  for (double persistence : {0., .9, 1.}) {
    const auto result = a::stock(fit, visits, reports, {.47, .02, persistence});
    std::cout << persistence << "  " << result.mean[0] << "  " << result.mean[1]
              << "  " << result.mean[2] << "  "
              << std::sqrt(result.covariance(2,2).total()) << '\n';
  }
}
```

Each line gives annual residual correlation, opening and closing stock, net change, and its predictive standard deviation. Carbon quantities use Mg C per hectare. The change covers the full five years. The estimate rises from 2.149 to 2.681 Mg C/ha under all three assumptions. The SD of the 0.532 Mg C/ha change falls from 1.008 at zero persistence to 0.687 at 0.9 and 0.283 at one. Treating the opening and closing reports as independent would lose this information.

`Stem{site, tag, year, Tree{D,H,ρ}, errors}` uses stable numeric site and stem identifiers. Years may be fractional. Only one visit per site, tag and date is allowed. Deaths, removals and recruits enter through the rows present at each visit. A missed tree and a confirmed death have different biological meanings. Resolve that distinction before building the contrasts.

Each `Loading{key, log_dbh, log_height, log_gravity}` multiplies an independent standard normal factor. Keys are global within a call. Use the same key wherever the error is shared. Negative loadings allow opposite effects. For example, a common species estimate can affect many wood densities and an uncertain height regression can affect many trees. Enter one vector per key per visit. The reported positive dimensions are centers on the log scale, hence conditional medians on the original scale.

`StockOptions{fraction, fraction_sd, annual_correlation}` defaults to dry mass and independent tree residuals between visits. One carbon fraction applies to all stems. Its mean must be positive and at most one. Its variance must be between zero and `fraction*(1-fraction)`. For the same tag at the same site, residual correlation is the supplied annual value in [0,1] raised to the absolute time gap. Estimate it from repeat data or use sensitivity runs. Destructive single-tree harvests cannot identify it.

## Fit and test on separate sites

Each `Harvest` gives site, measured tree and oven-dry aboveground mass in **kg**. Enter diameter at breast height `D` in cm, total height `H` in m, and wood specific gravity `ρ` (numerically the dry mass in g per cm³ of fresh volume when referenced to water at 1 g/cm³). Required fields must be positive and finite. Unused height and density fields may be omitted.

| `Equation` | Columns of the design matrix, in order |
|---|---|
| `diameter` | 1, ln D |
| `diameter_wood` | 1, ln D, ln ρ |
| `volume` | 1, ln(ρD²H) |
| `separate` | 1, ln D, ln H, ln ρ |

`volume` uses a composite predictor proportional to a density-weighted cylinder. It does not measure physical woody volume. The [Chave et al. equation 4](https://ecology.ghislainv.fr/publications/Chave2014-GCB.pdf) point estimate is `Model(Equation::volume, {std::log(.0673), .976})` with all variances omitted. Avoid adding another lognormal correction to a published equation already adjusted on the mass scale. `Model::from_power` also preserves the supplied multiplicative adjustment. It accepts a single `Power`, leaving taxonomic matching and source limits to the caller.

This synthetic example holds out pairs of nearby sites. The test sites play no role in their own fits.

```cpp
#include <ecology/forest/allometry/allometry.hpp>
#include <cmath>
#include <iostream>
#include <map>
#include <vector>

int main() {
  namespace a = ecology::forest::allometry;
  std::vector<a::Harvest> sample;
  std::map<a::Id,a::Id> block;
  for (a::Id site = 0; site < 12; ++site) {
    block[site] = site / 2;
    for (int j = 0; j < 8; ++j) {
      const double d = 8 + 4*j, h = 6 + 2*j, rho = .4 + .04*(site%5);
      const double log_mass = -2.5 + .95*std::log(rho*d*d*h)
                            + .15*std::sin(site) + .1*std::cos(j);
      sample.push_back({site, {d,h,rho}, std::exp(log_mass)});
    }
  }
  const auto cv = a::validate(a::Equation::volume, sample, block);
  std::cout << cv.tree_rmse << "  " << cv.median_absolute_site_fraction << '\n';
  auto fitted = a::Model::fit(a::Equation::volume, sample);
  const auto new_tree = a::predict(fitted, {101,1,2026,{25,15,.5}});
  std::cout << new_tree.mean << "  " << std::sqrt(new_tree.variance.total()) << '\n';
}
```

Here blocked tree RMSE is 46.28 kg and the median absolute error in a site total is 12.15%. The fresh tree has an estimated 259.92 kg of dry mass with predictive SD 35.59 kg.

With no fold map, `validate` leaves out each site once. `evaluate(fit, test)` instead uses an already fitted model and rejects reused training sites. Each site row retains observed and predicted totals, sum of squared tree errors, full uncertainty components, and the sum of individual variances for comparison. `relative_total_error` is the signed pooled prediction error divided by pooled observed mass. `median_absolute_site_fraction` gives each site one vote. For fit-derived models, `outside_range` checks each required raw dimension against training minima and maxima. Passing this test says little about uncommon combinations, tree forms or climates. Supplied models have no inferred range.

### Assumptions behind the predictions

The model for natural log mass is $y_{ig}=x_{ig}^\top b+u_g+\epsilon_{ig}$ with independent Gaussian site intercepts of variance $\tau^2$ and independent Gaussian harvest residuals of variance $\sigma^2$. The [Tyche mixed-model solver](../../../../foundations/tyche/mixed/) estimates both by restricted maximum likelihood, following the [standard mixed-model formulation](https://doi.org/10.18637/jss.v067.i01). The code checks design rank, within-site residual variation and the availability of contrasts at both levels. Multiple replicated sites and substantial variation in tree size are important even when the algebra is identifiable.

At fitted variance components, a flat prior on fixed coefficients gives $b\sim N(\hat b,C)$, $C=\sigma^2(X^\top H^{-1}X)^{-1}$ with $H=I+(\tau^2/\sigma^2)ZZ^\top$ for site indicators $Z$. The implementation whitens the site means and obtains the covariance by pivoted QR. A user-supplied `Model` accepts mean log coefficients, a positive definite covariance (empty for fixed coefficients), then tree and site log variances. Use consistent units and coefficient order.

For a **new tree** at training site $g$, set $a_g=n_g\tau^2/(\sigma^2+n_g\tau^2)$. The conditional site offset has mean $a_g(\bar y_g-\bar x_g^\top b)$ and variance $(1-a_g)\tau^2$. Accordingly `linear` returns design $x-a_g\bar x_g$ and offset $a_g\bar y_g$. This keeps the covariance between fixed and site effects. A fresh site has $a_g=0$. Training trees themselves are ineligible for this new-tree calculation.

### Exact moments under the stated model

When predictors and coefficients both vary, their product is generally non-Gaussian. For a centered Gaussian error $e$ on a log design with covariance $V$, independent of $b$, write $C=LL^\top$, $Q=I-L^\top VL$ and $d=L^\top(x+V\hat b)$. Integrating $e$ first and completing the square in $b$ gives

$$
K(x,V)=\log E\exp((x+e)^\top b)
=x^\top\hat b+\tfrac12\hat b^\top V\hat b
-\tfrac12\log|Q|+\tfrac12 d^\top Q^{-1}d .
$$

The single-tree mean is $m=\bar f\exp(K+\text{offset}+(\sigma^2+V_{\rm site})/2)$ for mean fraction $\bar f$. For a pair, the joint exponent uses the **sum** of the adjusted designs and the covariance of the **sum** of their errors. Common factors contribute cross terms. The code checks $Q$ by Cholesky for each required moment. A mean can exist while the second moment diverges. Such cases raise a domain error.

`Components` splits the covariance of predictions by successively conditioning on coefficients, measurement factors, site, tree residual and carbon fraction. For example, the first step uses the joint transform with $V_i+V_j$, as if measurement errors were independently redrawn after conditioning on the coefficients. The next replaces it by $\operatorname{Var}(e_i+e_j)$. Shared site and residual errors add their log covariances. At each step the increase in the joint moment is the current moment times `expm1` of the log increment. The final fraction contribution multiplies the preceding joint moment by $\operatorname{Var}(f)/\bar f^2$ for a random fraction independent of all other inputs. Interactions are assigned in this order. Components of cross-covariance can be negative. `total()` gives the full result.

`stock` forms $Wm$ and $W\operatorname{Cov}(B)W^\top$ without storing a dense tree-by-tree covariance. For bounded error keys and $k$ reports on $n$ visits it takes $O(n^2k^2)$ time and $O(n+k^2)$ memory. Keep the set of simultaneous reports modest. Separate calls lose cross-call covariance.

`mixture` accepts a span of `Candidate{positive_weight, model}` with the same stems, reports and options as `stock`. Relative weights are normalized. One possible model governs the **whole** inventory in each realization. `within` averages each candidate's predictive covariance and `between` is the weighted covariance of candidate means. `covariance(i,j)` adds them. This is also a way to test sensitivity to equation choice using declared scenario weights. Weights are external, with no posterior or accuracy claim implied. Keep model selection and weight tuning away from evaluation sites.

### Calibrating intervals by site

For an independent set of $G$ sites, `SiteBands(fit, calibration, coverage)` sorts the absolute site-total residuals divided by predictive SD. It uses the score of rank $\lceil (G+1)\,\text{coverage}\rceil$, counting from one. `interval(site, trees)` returns predicted total plus or minus that score times its SD, truncated below at zero. A rank above $G$ yields $[0,\infty)$. Training and calibration identifiers are refused for new predictions.

This is ordinary [split conformal prediction](https://arxiv.org/abs/2107.07511) on **one total per site**. A finite-sample marginal guarantee requires exchangeability of calibration and future sites, including their sampling protocols and group sizes, with the fitted model frozen. Nearby sites, geographic shifts, changing size distributions and selected harvest trees make that condition questionable. The intervals refer to a new site's dry mass sum under the calibration protocol. There is no guarantee conditional on a location, for every site simultaneously, or for a carbon change.

## Boundaries and further reading

* [Chave et al. (2004)](https://doi.org/10.1098/rstb.2003.1425) separate tree measurement, equation, sampling and landscape errors. This code conditions on the observed set of trees, dates and weights. It excludes missed trees, boundary uncertainty and sample design. Combining survey and prediction variance requires checking dependence, especially when an auxiliary map uses the same plots.
* The [FAO allometry manual](https://www.fao.org/4/i3058e/i3058e.pdf) discusses equation construction and alternatives. [BIOMASS](https://doi.org/10.1111/2041-210X.12753) provides a simulation-based inventory workflow. Here calibration predictors are treated as exact, fitted variance components as fixed, and log residuals as homoscedastic. Additional prediction-time uncertainty can double count variation already present in a harvest residual. Neither instrument calibration nor errors in the training predictors are inferred.
* [Forest carbon accounting under repeated measurement](https://doi.org/10.1088/1748-9326/abb96f) motivates sharing equation, tissue and carbon uncertainties across censuses. A stock change alone cannot identify disturbance cause or the fate of removed carbon.
* [Picard et al. (2025)](https://doi.org/10.5194/bg-22-1413-2025) show how plot size and composition can change model rankings. The [harvest comparison](harvest.md) illustrates aggregation sensitivity on observed groups, whose tree selection differs from a plot census.
* Recent work compares [terrestrial laser scanning with field inventories in western Africa](https://doi.org/10.1186/s13595-026-01329-7) and explores [symbolic regression with scanned trees](https://doi.org/10.1002/2688-8319.70310). Scan-derived volume brings its own stem detection, occlusion and reconstruction errors. [GEDI footprint biomass density](https://doi.org/10.1029/2022EA002516) has another spatial support. These methods need separate validation before their estimates can serve as reference values.

The [offline checks](tests/check_allometry.cpp) include a balanced analytic REML fit, conditional predictions, scalar product-normal moments, correlated Monte Carlo draws, uncertainty in contrasts, model mixtures and failure cases. The [reproduction guide](harvest.md) includes build commands and independent validation.
