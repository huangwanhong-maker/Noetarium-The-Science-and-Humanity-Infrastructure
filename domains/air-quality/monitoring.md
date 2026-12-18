# What can a monitoring network resolve?

For a single pollutant and averaging interval, estimate concentrations at places of interest, the mean concentration where people live, uncertainty in that mean, and how much another station would reduce that uncertainty. See the [C++20 header](include/air_quality/monitoring.hpp). Link `air_quality::monitoring`.

## Observation design

- Match timestamps, averaging periods, instruments, units and sampling heights. Establish completeness rules before averaging. [EPA collocation guidance](https://www.epa.gov/air-sensor-toolbox/air-sensor-collocation) describes comparison with reference instruments. Independent error variances cannot correct drift or a network-wide bias.
- Give `Site` projected coordinates in a local metric system and the same ordered covariates for every station and prediction point. Examples are land cover or road density. The intercept is implicit. With no other predictors the model performs ordinary kriging. Avoid predictors derived from held-out measurements.
- A `Reading` includes the site, measured value, independent noise **variance**, and spatial validation block. Avoid repeated exact observations. The design must retain full column rank in every training fold. Scale covariates to comparable magnitudes.
- `Covariance{variance, major, minor, radians}` uses a residual process variance, two positive e-folding distances in coordinate units, and the direction of the first axis counterclockwise from $x$. Rotate a displacement onto these axes, divide by the corresponding lengths and call its Euclidean length $d$. The covariance is $\sigma^2\exp(-d)$. Choose or estimate parameters outside the model. Keep validation observations out of tuning.

## Estimation and uncertainty

For design $F$, station covariance including measurement noise $K$, station-to-point covariances $k_q$, and covariates $f_q$, the regression estimate is generalized least squares. Tyche whitens the design and data. Calx solves the whitened regression by QR. Define $u_q=f_q-F^TK^{-1}k_q$. The latent mean and prediction-error covariance are

$$
m_q=k_q^TK^{-1}y+u_q^T\hat\beta,\qquad
V_{qr}=C(q,r)-k_q^TK^{-1}k_r+u_q^T(F^TK^{-1}F)^{-1}u_r .
$$

The final term allows for estimating the drift. `population` normalizes nonnegative population counts to weights $w$. It computes $w^Tm$, the full variance $w^TVw$, and the expected number of people in cells whose latent value strictly exceeds a supplied threshold. The last calculation uses marginal Gaussian probabilities. It may be fractional. A deterministic value exactly at the threshold does not count. Keeping covariance terms matters even for a fine grid.

`gain` estimates the reduction in variance of the population mean if one independent station were added at $q$ with noise variance $v$. This equals $(w^TV_{\cdot q})^2/(V_{qq}+v)$ when the denominator is positive and zero for an already known exact reading. Gains for different candidates do not add. Reassess after updating the network. This criterion alone does not ensure coverage of hotspots or poorly represented communities.

```cpp
#include <air_quality/monitoring.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace air_quality::monitoring;
  const std::array stations{
    Reading{{0, 0, {.5}}, 12, .2, 0}, Reading{{1, 0, {.8}}, 16, .3, 1},
    Reading{{0, 1, {.15}}, 10, .1, 0}, Reading{{1, 1, {.6}}, 14, .4, 1},
    Reading{{.6, .3, {.9}}, 14, .2, 2}, Reading{{2, 0, {.7}}, 17, .5, 2}};
  const std::array cells{Cell{{.2, .4, {.1}}, 100}, Cell{{.8, .9, {.3}}, 200},
                          Cell{{1.5, .7, {.45}}, 300}};
  const Covariance c{4, 1.2, .6, .3};
  const Surface field(stations, c);
  const auto result = field.population(cells, 13);
  std::cout << result.average.mean << ' ' << result.average.variance << '\n';
  std::cout << result.expected_above << ' ' << field.gain(cells, {.5, .5, {.9}}, .15) << '\n';
  const auto test = validate_blocks(stations, c);
  std::cout << test.kriging_rmse << ' ' << test.idw_rmse << '\n';
}
```

This small synthetic example yields a mean of 11.8082 and a variance of 1.8666. About 174 of 600 residents are expected to live above the illustrative threshold of 13. In these arbitrary folds, inverse-square weighting has a smaller RMSE (2.60) than the fitted surface (3.10). Six stations cannot establish which approach transfers to a city. For a spatial test, assign geographically contiguous blocks before analysis, with collocated observations in the same fold. `validate_blocks` omits entire blocks, refits the drift, compares RMSE with inverse-square distance weighting, and reports mean prediction minus reading and standardized RMSE. It includes the held-out instrument variance when standardizing.

## Checks and limits

[The independent Python reference](tests/monitoring_reference.py) solves the augmented kriging equations directly with NumPy and SciPy. [C++ checks](tests/check_monitoring.cpp) compare the results, refit after adding a station with different hypothetical values, and cover rank deficiency, noise and exact samples. Run `ctest --test-dir build/air-quality -R monitoring -V` after building the domain.

The dense method suits local networks. With fixed predictor count, fitting $n$ monitors costs $O(n^3)$ and the full covariance sum for $m$ cells costs $O(mn^2+m^2 n)$. Predictions are point values at representative locations. A Gaussian field may predict negative values and does not represent neighbourhood variation below that scale. Check spatial extrapolation, temporal drift, station selection, covariance sensitivity, model calibration and population uncertainty separately.

For context see [WHO's population-weighted PM₂.₅ indicator](https://www.who.int/data/gho/data/themes/air-pollution/modelled-exposure-of-pm-air-pollution-exposure/1000), [fine-scale population weighting in Melbourne](https://www.mdpi.com/2220-9964/15/3/134) and [the World Bank's multi-city product](https://blogs.worldbank.org/en/opendata/tracking-air-pollution-across-more-than-32-000-cities-with-new-g). The example reproduces none of those datasets. Personal exposure, indoor infiltration, mobility, dose, health effects and regulatory attainment require additional evidence.
