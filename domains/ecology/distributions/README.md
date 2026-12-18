# Where is a species concentrated?

Use `ecology::distributions` to combine quadrat counts, presence surveys and sightings, with a common log intensity and explicit survey effort. The [Barro Colorado Island example](forest.md) fits tree density in a 50 ha plot, tests transfer to withheld strips and measures clustering after adjusting for terrain. Use [occupancy](../occupancy/) for latent presence and imperfect detection across seasons.

## A small identification problem

One complete survey finds 20 trees on four hectares of low ground. A separate survey reports 3 and 12 sightings on low and high ground, with twice the effective area on high ground. The latter supplies a rate ratio of two. Only the complete survey supplies a scale.

```cpp
#include <ecology/distributions/intensity.hpp>
#include <iostream>
int main() {
  using namespace ecology::distributions;
  std::vector<Cell> data{
    {{1, 0}, 4., 20, Survey::count,       0, 1},
    {{1, 0}, 1.,  3, Survey::conditional, 7, 2},
    {{1, 1}, 2., 12, Survey::conditional, 7, 3}
  };
  auto f = fit(data, {0., 0.});
  auto high = expected_count(f, Vector{1., 1.}, 1.);
  std::cout << high << "\n";  // 10 trees per hectare
  return std::abs(high - 10.) > 1e-8;
}
```

## Specify what was observable

Each `Cell` gives columns `x`, positive `exposure`, observed `y`, a `survey` type, a `campaign` and a `block`. Exposure is cell area times known effort and detection. Exclude structurally inaccessible cells. Include sampled zeroes and all background quadrature cells in the observable window. Supply a column of ones if estimating an intercept. Build the design on the training fold, including any centering, imputation or basis selection that uses data.

For $\mu_i=e_i\exp(x_i^T\beta)$, the three observation laws in [intensity.hpp](include/ecology/distributions/intensity.hpp) share the same coefficients.

| Survey | Likelihood contribution | Information |
|---|---|---|
| `count` | Poisson with mean $\mu_i$ | Counts with an absolute exposure |
| `presence` | Bernoulli with probability $1-\exp(-\mu_i)$ | At least one encounter on a known exposure |
| `conditional` | Multinomial within campaign, $p_i=\mu_i/\sum_j\mu_j$ | Relative allocation of a fixed, positive number of sightings |

A common effort multiplier cancels within a conditional campaign. So does an intercept. Remove unidentifiable columns for conditional data alone. `expected_count` refuses an absolute prediction for such a fit. With mixed data, `absolute` records the presence of an absolute observation model. Check whether that model actually supports the contrasts of interest. A penalty can determine a direction that has no data support. Treat `requires_penalty` as a warning about numerical rank at the solution. Neither flag resolves unknown detection or preferential sampling.

Assume different sources are independent conditional on the predictors. Never count a survey twice by deriving a presence record and a count from the same observations. A sighting intensity for repeated mobile observations generally describes encounters. A census interpretation requires an appropriate sampling design.

## Fit and check

- `likelihood` gives the ordinary log likelihood with constants, its score, negative Hessian, expected responses and scores by block. Conditional derivatives center predictors on their campaign means under $p_i$. Stable logarithmic normalization and a series for rare presence events keep derivatives usable at small means.
- `fit` uses diagonally scaled Cholesky solves and a backtracking Newton step with optional ridge precisions in `Options::penalty`. The objective subtracts $\sum_j\lambda_j\beta_j^2/2$. Reported `log_likelihood` excludes this subtraction. Invalid designs, singular steps, overflow and nonconvergence raise exceptions. Separate or nearly separated data need care even when the iteration converges.
- `inverse` inverts penalized observed information $H$. For at least two blocks `sandwich` returns the uncorrected $H^{-1}(\sum_b u_bu_b^T)H^{-1}$ using block data scores. `contrast` reports a log intensity ratio and standard errors from both when available. For ridge fits the inverse measures local curvature. The block calculation assumes many independent groups, omits small-sample corrections and leaves shrinkage bias unaddressed. Conditional scores account for the fitted scale. Group related campaigns or overlapping records appropriately.
- `assess` evaluates withheld counts. It reports the log gain $\sum_i y_i\log(p_i/(e_i/\sum_j e_j))$ against constant intensity over the test window. The statistic conditions on the observed total, so use the predicted total and Poisson deviance alongside it when available.
- [spatial.hpp](include/ecology/distributions/spatial.hpp) supplies `holdout` for a half-open rectangle and excludes training centers strictly closer than a chosen gap. Choose a projected coordinate system in consistent linear units. `clustering` accumulates unordered pairs in increasing radius bins and returns translation-corrected inhomogeneous $K$ and $\sqrt{K/\pi}-r$. Each pair up to $r$ contributes $2/(\lambda_i\lambda_j (W-|\Delta x|)(H-|\Delta y|))$ on a rectangle of width $W$ and height $H$. Use intensity per squared coordinate unit. For $n$ independent locations with intensity $n f$, `Reference::fixed_total` multiplies by $n/(n-1)$. Keep radii well below the short edge and check rare high weights. A fitted surface changes the reference distribution. Refit in every simulation if constructing a null envelope.

## Methods and extensions

[Fithian and Hastie](https://pubmed.ncbi.nlm.nih.gov/25493106/) connect presence-only likelihoods to maximum entropy. [Pooling survey and collection data](https://pubmed.ncbi.nlm.nih.gov/27840673/) provides a way to investigate sampling bias with multiple species. [Observer links and kernel backgrounds](https://doi.org/10.1002/ecog.08202) address effort when observer histories exist. Here effort enters as a supplied offset. Sensitivity to alternative offsets should travel with a prediction.

[intSDM](https://pubmed.ncbi.nlm.nih.gov/40083726/) provides a broader workflow for integrated spatial modeling. A latent spatial field would need a covariance model and joint uncertainty propagation. Compare that extension against the simple fixed bases in the example using [validation matched to transfer distance and time](https://www.sciencedirect.com/science/article/pii/S1574954125005308). See the [inhomogeneous K documentation](https://rdrr.io/cran/spatstat.core/man/Kinhom.html) for intensity estimation and edge corrections. Check a new survey region independently before using these fits in [conservation planning](../conservation/).
