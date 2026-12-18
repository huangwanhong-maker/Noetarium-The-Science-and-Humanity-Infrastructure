# Climate reconstruction and observing network design

A historical ensemble can connect measured variables to an unobserved field. Before installing a sensor, its expected reduction of uncertainty is available without knowing the future reading. Afterward, compare that expectation with observations excluded from the fit. [The Pacific example](pacific.md) asks whether four hypothetical stations should minimize average error or protect against losing one station.

Link `climate::reconstruction`. The C++20 checks require no data files.

```cpp
#include <climate/reconstruction/network.hpp>
#include <climate/reconstruction/skill.hpp>
#include <iostream>

int main() {
  using namespace climate::reconstruction;
  Rectangular history(36, 3);
  for (size_t t = 0; t < history.rows; ++t) {
    const double year = t/12;
    history(t, 0) = year;
    history(t, 1) = 2*year;
    history(t, 2) = (year == 1 ? 2 : 0);
  }
  const std::vector<Signal> targets{{{0, 1}}}, sensors{{{1}}, {{2}}};
  auto t = seasonal(history, 0, history.rows, 0, targets, sensors);
  auto r = Matrix::identity(2);
  Design design({NetworkCase(t, r, {1})}, {1, 1});
  auto optimum = design.solve(1).best;
  std::vector<std::optional<double>> values{4, std::nullopt};
  auto block = reports(t, r, values, optimum.sensors);
  tyche::assimilation::EnsembleTransform fit(t.targets.cols, {&block, 1});
  auto result = moments(fit.apply(t.targets)).front();
  std::cout << optimum.sensors.front() << ' ' << result.mean << ' '
            << result.variance << '\n';
}
```

The first sensor is selected. Its measurement of 4 moves the predicted next month from 1 to 1.8 and lowers variance from 1 to 0.2. This uses a deliberately tiny ensemble with a perfect linear link.

## Time support and missingness

[Archive operations](include/climate/reconstruction/archive.hpp) use consecutive monthly rows and one column per variable or location. Preserve empty calendar rows and represent missing fields with NaN. A `Signal` is a sparse linear combination of `Term{column, lag, coefficient}`. Positive offsets refer to later months. The same representation handles a three-month proxy average, a difference between heights or a spatial footprint.

* `seasonal` selects anchors at the chosen phase modulo 12 **relative to the first input row**. The fitting interval is half open. Every needed month must lie inside it. Failure at any term drops that trajectory jointly across all targets and sensor candidates. Inspect `omitted` and `anchors`. Complete-case selection can bias the result and the chosen candidate pool can change the training set.
* `sample` evaluates one anchor and returns a separate optional value per signal. Pass the first unavailable month as the end of the issue window. A retrospective reconstruction can use later reports. Real-time predictions must respect the actual release time of each report.
* `reports` masks undeployed or unavailable sensors. [Tyche's ensemble transform](https://github.com/huangwanhong-maker/tyche/blob/36c75a67d15f079d5609e647d2984e1b0bc9399d/assimilation/ensemble.md) then updates trajectories using the active covariance submatrix. `moments` returns the member mean and sample variance for each target.

This is static regression on a calendar-matched ensemble. Drift and serial dependence matter. Diagnostics on the fitting years alone can hide a change of climate regime. Recent [offline reconstructions](https://www.nature.com/articles/s41612-025-00961-w) also use hybrid gains and analogue selection. [Archive-specific experiments](https://agupubs.onlinelibrary.wiley.com/doi/10.1029/2025JD045958) address the dependence on which proxies are available.

## Place sensors before observing

[Network design](include/climate/reconstruction/network.hpp) uses the target sample covariance $P$, the sensor sample covariance $V$ and cross covariance $C$. The same positive prior inflation multiplies all three. The measured sensor covariance is $S=V+R$ with symmetric positive definite error covariance $R$. For the available part $J$ of a proposed deployment the expected weighted squared loss under the assumed joint Gaussian is

$$
L(J)=\sum_i w_i\left(P_{ii}-C_{iJ}S_{JJ}^{-1}C_{iJ}^{\mathsf T}\right).
$$

This weighted A-optimal criterion applies to arbitrary linear targets, even if the full field covariance is singular. The weights are nonnegative and **not normalized**. Choose them for area, relevance, units and horizon before comparing scenarios. The calculation standardizes readings and solves by Cholesky factorization. Correlated errors can make another sensor more valuable when one is already present. Compare [Bayesian sensor selection with correlated noise](https://www.sciencedirect.com/science/article/pii/S0021999123006940) and [determinant-based design](https://www.sciencedirect.com/science/article/pii/S0263224120304115).

* Each `NetworkCase` can have a different ensemble, target, noise covariance or exogenous outage mask. Candidate indices always refer to the same physical sites. A failed sensor still incurs its purchase cost. `Objective::mean` normalizes nonnegative case weights. `Objective::worst` takes the largest absolute case loss, so case units and weight scales must agree.
* `evaluate` scores a chosen set. `solve(budget, max_evaluations)` starts with greedy loss reduction per integer cost unit, then traverses all affordable subsets in lexicographic order up to the cap. The default cap is 100,000 evaluations **in addition** to the greedy pass. Spend less on exact ties, then prefer the lexicographically first set. The empty network is feasible.
* Check `exhaustive`. If stopped early, `lower` is the loss of using **all individually affordable** sensors for free, clipped to the incumbent to absorb roundoff. Gaussian conditioning cannot increase a target variance. This gives a lower bound for both objectives even if such a network costs too much. It can be very loose. Exhaustive comparisons and bounds use floating point. Rescale and inspect near ties. For $p$ targets and $m$ active sites a case evaluation takes $O(m^3+pm^2)$ work. Subset count grows exponentially.

## Test a decision against withheld observations

`gain` returns $K=C_{:J}S_{JJ}^{-1}$ in the original reading units, with zero columns inserted for absent sites. Given noiseless sensor anomalies $d$, prior target means $\mu$ and held-out truth $z$, `replay_error` separates

$$
E[(\hat z_i-z_i)^2]=(\mu_i+K_i d-z_i)^2+\|K_i B\|_2^2 .
$$

The second term integrates zero-mean measurement error with covariance $BB^\top$. It requires the conditional first two noise moments at the supplied truth. The factor can be rectangular, represent common biases modeled as random effects or differ from the assumed noise model. For unavailable sites use finite placeholders, e.g. zero innovations. This identity holds for the fixed linear update without assuming a normal noise distribution. Compare it with the design loss to assess the prior and its transfer to later years.

[Verification](include/climate/reconstruction/skill.hpp) pairs forecast and baseline on the same observations. It reports weighted signed error (estimate minus observation), RMSE, root mean variance, coverage of a symmetric normal band and Gaussian [continuous ranked probability score](https://sites.stat.washington.edu/raftery/Research/PDF/Gneiting2007jasa.pdf). Lower scores are better. For a point prediction the CRPS is absolute error. Skill equals one minus the ratio of mean losses. A zero baseline loss gives no skill value. Weighted coverage of nominal 95% bands is descriptive. Shared trajectories, overlapping windows and common sensor errors induce dependence across scores.

## Verification

Build `check_climate_reconstruction` and `check_climate_network`. [Archive tests](tests/check_reconstruction.cpp) perturb future records, check partial observations and compare Gaussian scores against direct integration of the squared CDF error. [Design tests](tests/check_design.cpp) compare 192 sensor subsets with independent member-space transforms. They include a greedy failure, a case where a worst-case improvement needs two simultaneous purchases, and an integer budget near the representation limit.
