# Repeated surveys and changing occupancy

When visits become less frequent, sightings can decline even if the species continues to use the same sites. [Dynamic occupancy](include/ecology/occupancy/dynamic.hpp) separates detection on each visit from changes in site use between seasons. It follows the model of [MacKenzie et al. (2003)](https://pubs.usgs.gov/publication/5224260) and reuses the [Peira survey layout](../../../foundations/peira/detection/include/peira/detection/common.hpp). Link `ecology::occupancy` with C++20.

## A missing season

Consider two sites, two visits in the first season, no visits in the middle season and one in the final season. The first site has two misses followed by a later sighting. The second site never receives a visit. For this tiny panel we supply transition and detection logits directly.

```cpp
#include <ecology/occupancy/dynamic.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace ecology::occupancy;
  SiteVisits first(2,2), gap(2,0), last(2,1);
  first.y = {0,0, -1,-1};
  last.y = {1,-1};
  Survey model({first, gap, last});
  const auto state = model.smooth(std::array{-.3, -.6, -1.5, .1});
  std::cout << state[1].filtered[0] << " -> " << state[1].smoothed[0] << '\n';
  std::cout << state[2].gains[0] << " chance of colonization in the last interval\n";
}
```

A visit records `1` for detection, `0` for a completed visit without detection or `-1` for an unmade visit. Each season has the same site order. Use zero visit columns for a wholly unsurveyed season when the transition process must still advance. An unobserved site contributes zero log likelihood but remains in the population summaries. An unvisited season has `naive` equal to NaN.

## Model and interpretation

Let $Z_{it}$ be presence at site $i$ in season $t$. Its initial probability is $\psi_i$. Between seasons, an empty site becomes occupied with probability $\gamma_{it}$ and an occupied site becomes empty with probability $\epsilon_{it}$. Given occupancy, visit $v$ detects the species with probability $p_{itv}$. Empty sites have no false positives. The unconditional probability obeys

$$
q_{i,t+1}=(1-q_{it})\gamma_{it}+q_{it}(1-\epsilon_{it}).
$$

The raw count of sites with at least one detection estimates a different quantity. For $k$ independent visits at constant $p$ the probability of a sighting is $q[1-(1-p)^k]$. In the [synthetic example](../../../docs/gallery-experiments/nature.cpp), one visit finds the species at 19.4% of sites in season seven. The smoothed estimate is 59.3% and the realized occupancy is 59.4%.

| Quantity | Information used |
|---|---|
| `unconditional` and its mean `predicted` | The fitted probabilities and site covariates |
| `filtered` and `filtered_mean` | Observations up to and including the season |
| `smoothed` and `smoothed_mean` | All survey seasons, including later sightings |
| `gains` and `losses` | Joint posterior transition probabilities from the preceding season. The change in smoothed occupancy equals gains minus losses |
| `lower` and `upper` | Central 95% quantiles of the realized occupied fraction over all sites at fixed coefficients |

Filtering with coefficients estimated on the entire series still uses future observations indirectly through those estimates. For a prospective forecast, fit on historical observations only and supply the intended future covariates.

`occupied_count` convolves independent Bernoulli probabilities to obtain the conditional count distribution. It takes quadratic time in the site count. Pass `false` as the second argument of `smooth` to skip the count intervals. They exclude coefficient uncertainty and cross-site dependence. For repeated-sampling uncertainty in a trend, resample independent sites or suitable clusters with all their visits intact and refit. A site selection design needs separate treatment before extrapolating to unsampled places.

## Estimation and designs

For data with enough replication, `auto fit = model.fit()` fits four intercepts. Use `model.smooth(fit.theta)` after checking convergence and identification. Alternatively pass `Survey(observations, design)`. A `Design` holds four matrices with caller-supplied intercepts. Each row predicts a logit from a distinct block of coefficients in `theta`. The row order is as follows.

| Component | Row, with sites $i=0,\ldots,S-1$ |
|---|---|
| `initial` | $i$ |
| `colonization` and `extinction` | $tS+i$ for a transition from season $t$ to $t+1$ |
| `detection` | $\sum_{h<t} S V_h + i V_t + v$ where $V_t$ counts visit slots, including missing visits |

Provide finite designs even for missed visits. Model climate anomalies on the transition intervals and changing observer effort in the detection rows. A change associated with a treatment still needs a causal design before being attributed to that treatment. For design comparisons see the [unmarked multi-season model](https://rbchan.github.io/unmarked/reference/colext.html).

The two-state forward recursion evaluates likelihoods in log space. For two log weights the log sum has gradient equal to the weighted mean score. Its Hessian adds the weighted covariance of the two scores to their mean Hessian. The code propagates both derivatives exactly up to rounding. The optimizer uses BFGS on the mean negative log likelihood per visited site, followed by local Newton refinement. Backward conditioning gives the smoothed state and transition probabilities without enumerating paths.

`likelihood(theta)` returns the **total** log likelihood, gradient and Hessian. `fit` returns the logit coefficients, AIC, total log likelihood, maximum absolute mean score, convergence flag and inverse observed information when positive definite. A local optimum may depend on the initial conditions. Compare starts through `FitOptions.start`. A small score or invertible Hessian alone cannot establish identification, especially near a probability boundary. A fit requires both visit outcomes and at least two surveyed seasons. Use [Peira’s single-season model](../../../foundations/peira/detection/include/peira/detection/occupancy.hpp) for one season.

This model assumes site closure within a season, independent sites given covariates, conditionally independent visits, reliable species identification and ignorable missing visits. The [2026 USGS review](https://pubs.usgs.gov/publication/70283286) addresses incomplete sampling in dynamic occupancy models. Prefer a separate observation model for false positives, spatial dependence or preferential revisits.

## Verification

`check_ecology_occupancy` checks the single-season reduction, all latent paths in a short history, transition balance, derivative finite differences, long-series stability, missing visits and fitted uncertainty. The optional [NumPy and SciPy calculation](tests/dynamic_reference.py) regenerates a synthetic panel of 200 sites over five seasons, enumerates all 32 occupancy trajectories per site, and fits six coefficients by complex-step differentiation. The maximum log likelihood is −867.54691. Both implementations recover the same five mean smoothed occupancies and observed-information covariance entries within the tolerances in [the tests](tests/check_occupancy.cpp).
