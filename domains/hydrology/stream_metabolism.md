# How much can a daily oxygen curve tell us?

A river’s dissolved oxygen (DO) concentration responds to daylight, respiration and exchange with the atmosphere. A small prediction error can hide large uncertainty about which process dominates. This guide fits a single-station oxygen balance, examines competing rate estimates and tests predictions on later dates. **The Connecticut test shows strong limits on uncertainty calibration**, even for models that improve on a simple baseline.

Use [river oxygen and treatment](river_oxygen.md) to trace loads in space or [`stream_metabolism.hpp`](include/hydrology/stream_metabolism.hpp) to model a time series. Both use [the same freshwater equilibrium and gas transfer](include/hydrology/oxygen.hpp). Link `hydrology::hydrology` in C++20.

## An irregular record with one missing measurement

```cpp
#include <hydrology/metabolism_fit.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace hydrology::metabolism;
  const Window day{
    8.5,
    {{.07,  .48,   0, 18, 8.31}, {.10, .47,  40, 18, 8.18},
     {.125, .45, 370, 19, 8.25}, {.15, .45, 850, 22, 9.02},
     {.17,  .41, 690, 23, 9.46}, {.12, .50, 160, 22, 9.01},
     {.15,  .50,   0, 20,   {}}, {.115,.52,   0, 19, 8.48}}};
  const Noise noise{.08, .35, .1};
  const std::array grid{0., 1., 2., 3., 4., 5., 7., 10., 15.};
  const auto result = profile(std::array{day}, grid, noise);
  const auto rates = result.best().fits[0].rates;
  std::cout << rates.k600 << ' ' << rates.production << ' ' << rates.respiration << '\n';
  const auto record = filter(day, {2.5, 2.8, 3}, noise);
  const auto& gap = record.states[6];
  std::cout << gap.filtered.mean << ' ' << gap.smoothed.mean << '\n';
}
```

For this synthetic record the best grid entry is $K_{600}=1$ day⁻¹, with production 1.3337 and respiration 1.5698 g O₂/m²/day. The entry at 2 day⁻¹ is just 0.02694 negative log likelihood units worse but gives 1.5155 and 1.8978. `result.support(.03)` returns both grid indices. For a separate illustrative parameter set, the missing reading has filtered mean 8.3711 and smoothed mean 8.5133 mg/L. The latter uses the next observation.

## Observations, latent state and units

| Type | Inputs |
|---|---|
| `Window` | Initial mean DO in mg/L and one or more intervals |
| `Interval` | Duration in days, depth in metres, nonnegative light, water temperature in °C, optional **end** reading in mg/L, optional local pressure in kPa (default 101.325) |
| `Metabolism` | Production $P$ and respiration magnitude $R$ in g O₂/m²/day, followed by $K_{600}$ in day⁻¹ |
| `Noise` | Positive measurement SD in mg/L, nonnegative process SD in mg/L per square root day, optional initial SD in mg/L |

The opening state is Gaussian with the supplied mean and initial variance. For a measured opening value set its uncertainty explicitly and avoid reusing it as an interval-end observation. Each interval supplies representative environmental conditions held constant through the step. Temperatures are restricted to the shared Schmidt polynomial’s range of 0 to 30 °C. Light can use any consistent proportional scale. Normalize light to its **time-weighted** mean within each window so $f_i=L_i \sum_j \Delta_j / \sum_j L_j\Delta_j$. In darkness throughout the window set $f_i=0$.

Within an interval of length $\Delta$ days, model the latent concentration $X$ as

$$
dX = [k(S-X) + (P f_i-R)/z_i]\,dt + \sigma_p\,dW,\qquad
Y_i=X_i+\epsilon_i,\quad \epsilon_i\sim N(0,\sigma_m^2).
$$

Here $z_i$ is depth, $S$ is freshwater saturation and $k=K_{600}\sqrt{600/Sc(T_i)}$. Dividing areal flux by depth gives g/m³/day, numerically equal to mg/L/day. Respiration is **positive consumption**. To compare with an archive reporting signed ecosystem respiration use $ER=-R$ and net production $P-R$. Rates are window means expressed per day. A short daytime record alone cannot establish a representative daily production rate.

The [single-station method](https://pubs.usgs.gov/sir/2009/5078/section3.html) assumes comparable metabolism in water entering and leaving the reach. This is a local concentration balance with prescribed depth. It assumes no gradients requiring explicit advection, no additional groundwater flux and no oxygen dependence of respiration. Changing depth rescales fluxes without modeling a changing water mass. Gaussian errors can yield negative model concentrations. Inspect those cases, the physical assumptions and the data quality before interpretation.

### Filtering, smoothing and forecasting

With $a=e^{-k\Delta}$ and $H(k,\Delta)=(1-a)/k$, the exact conditional mean is $aX_0+(1-a)S+H(k,\Delta)(Pf_i-R)/z_i$. The process adds variance $\sigma_p^2 H(2k,\Delta)$. At zero exchange $H(0,\Delta)=\Delta$. No arbitrary numerical step is required.

- `filter` predicts the state, computes each standardized innovation and performs a scalar Kalman update when an observation is available. `std::nullopt` advances the state without a measurement. A Rauch–Tung–Striebel backward pass produces smoothed means and variances. `measurement_variance` includes sensor noise, whereas the three state variances describe latent DO.
- `forecast` ignores **all** endpoint readings, retaining only the opening distribution and exogenous forcing. It is a conditional prediction with the whole window’s light, temperature and depth supplied. Even the causal measurement filter uses full-window light normalization. Real-time prediction needs a forecast of that forcing.
- The negative log likelihood sums $(\log(2\pi V_i)+u_i^2)/2$ over observed endpoints, with predictive measurement variance $V_i$ and standardized innovation $u_i$. This assumes independent white process and sensor errors and a known noise model.

### Constrained likelihood and identifiability

[`profile`](include/hydrology/metabolism_fit.hpp) searches a strictly increasing grid of nonnegative $K_{600}$ values. With one entry the exchange rate is fixed. `Pooling::shared` fits a common production and respiration pair across conditionally independent windows. `Pooling::per_window` fits separate pairs and adds their likelihoods at each shared exchange value. Use the latter to reconstruct days that have measurements. Predicting new days with varying rates requires an additional transfer model.

For fixed exchange, the Kalman gain depends on the forcing and noise, independently of $P$ and $R$. The predicted mean therefore stays affine in these two rates. Divide each measurement equation by $\sqrt{V_i}$ and accumulate a two-column QR factorization of the resulting regression. The nonnegative minimum is the best of the feasible unconstrained solution, the two boundary rays and their common origin. This avoids differencing noisy readings and includes the log variance term when comparing exchange candidates. A grid of $G$ entries and $N$ total intervals needs $O(GN)$ work. The code stores the forcing and the fits, without a dense $N$-by-$N$ covariance.

`Fit::separation` is the sine of the angle between the two regression columns after whitening. Values near zero indicate confounding. Fewer than two observations or rank deficiency in a fitted group, including separation at most $10^{-12}$, raise `std::domain_error`. Completely dark or constant light windows cannot separately identify production and respiration in isolation. An interior fit returns the inverse information matrix for the two rates **conditional** on fixed exchange and noise. Boundary fits omit it. The support threshold is a caller-selected likelihood difference. Inspect multiple grid spacings and the range of feasible exchange, especially if an optimum is at an endpoint. The calculation supplies no universal confidence level for these grid sets.

## Monitoring low oxygen

[`exposure`](include/hydrology/oxygen_monitor.hpp) takes a strictly ordered series of `Reading{time_days, mg_l}`, a concentration floor and the maximum permitted interpolation gap in days. It reports the assessed duration, unknown duration, duration below the floor, and cumulative deficit

$$
\int \max\{0,L-O(t)\}\,dt \quad \text{in mg O₂ day/L}.
$$

It integrates the linear interpolant between adjacent available readings, splitting exactly at crossings. Samples at the floor separate episodes. A missing endpoint or excessive gap prevents interpolation and breaks an episode. Each episode carries its minimum and flags for unobserved onset or recovery. The [unit example](tests/check_oxygen_monitor.cpp) has values 8, 4, 5 and 7 at days 2, 4, 5 and 9. With floor 6 and maximum gap 4, exposure runs from day 3 to day 7 and the integrated deficit is 3.5 mg day/L. A two-day gap limit leaves the last four days unknown.

`calibrate` uses separately reserved, complete windows with the same interval schedule. For each window take the largest absolute forecast error over all endpoints, standardized by the corresponding predictive measurement SD. For $n$ calibration windows and target coverage $p$, choose the $\lceil(n+1)p\rceil$-th smallest of these $n$ scores. `band` forecasts another window, scaling the predictive SD by that multiplier on each side of the mean. An unattainable rank returns an empty optional. Inputs at different sampling times are rejected.

The target is simultaneous containment of all measured endpoints in one new window. This adapts [functional conformal prediction](https://www.sciencedirect.com/science/article/pii/S0047259X21001573) to a finite grid. The standard rank argument requires exchangeability of the calibration and future windows conditional on model fitting. Nearby days can be dependent and seasonal shifts can violate this requirement. See [Barber et al. on coverage under drift](https://arxiv.org/abs/2202.13415). These bands leave lower endpoints unclipped and provide no guarantee between readings. When a measured trajectory lies entirely inside a band, linear interpolation on the same grid preserves the order. Thus exposure from the upper curve bounds measured duration and deficit from below, and the lower curve bounds them from above. Episode counts need not preserve this order.

## Connecticut field comparison

The [USGS release by Izbicki and Morrison](https://www.usgs.gov/data/stream-metabolism-estimated-dissolved-oxygen-data-connecticut-streams-2015-18) ([DOI 10.5066/P9HW6IP1](https://doi.org/10.5066/P9HW6IP1)) provides stream inputs and fitted results. The [reader](tests/stream_observations.py) uses only the input files from three archives, French, Norwalk and Pequabuck, retrieved 18 December 2026 UTC. The supplied modeled oxygen, fitted rates, and archived saturation column are excluded. Saturation is recomputed from water temperature and an assumed constant pressure. This comparison measures the skill of the simplified model on these records. The USGS daily metabolism estimates use a different model and are not treated as ground truth.

1. Group by the archive’s solar day starting around 04:00. Require 96 records spaced exactly 15 minutes apart and complete `DO.obs`, `temp.water`, `depth` and `light`. This excludes 14 partial, one irregular and 37 incomplete windows. Selection of complete days can affect representativeness, especially during high flows.
2. Fit each site and year separately using only days with primary dates before August 1. Test on later dates. There are 219 fitting days and 243 test days, with **23,085 held-out endpoint values**. Give each window its first DO value as the opening mean. No other oxygen values from that test day enter prediction.
3. Use endpoint averages for temperature, depth and photosynthetically active radiation over each of 95 intervals. Normalize light over the resulting 23.75 hours. This is retrospective prediction **conditional on measured forcing**, without a weather or depth forecast.
4. Fit a common production and respiration pair for each site-year on the $K_{600}$ grid 0, 0.5, …, 30 day⁻¹. Set pressure to 101.325 kPa, opening and sensor SD to 0.05 mg/L and process SD to 0.7 mg/L per square root day. These are illustrative sensitivity assumptions.
5. Compare against holding the opening DO, the mean of training observations at the same solar-day index, and equilibrium at the interval-average temperature. Point coverage counts endpoints within 1.64485 predictive measurement SDs of the mean.

| Site and year | Fit / test days | Model RMSE | Opening | Time mean | Saturation | Bias | Point coverage at 90% |
|---|---:|---:|---:|---:|---:|---:|---:|
| French 2015 | 50 / 51 | 0.429 | 0.942 | 0.690 | 1.281 | +0.240 | 38.1% |
| French 2016 | 28 / 52 | 0.636 | 1.090 | 0.644 | 1.296 | −0.225 | 50.7% |
| French 2017 | 32 / 49 | 0.359 | 0.629 | 0.435 | 0.987 | +0.109 | 47.7% |
| Norwalk 2016 | 51 / 34 | 0.551 | 1.271 | 0.585 | 1.274 | −0.150 | 61.0% |
| Pequabuck 2016 | 58 / 57 | 0.541 | 0.961 | 0.436 | 1.022 | −0.083 | 50.0% |

All errors are in mg/L. Bias is prediction minus observation. At Pequabuck the time-of-day mean outperforms the fitted model. Even where the model improves on all baselines, its nominal 90% intervals miss many measurements. The predictive variance accounts for the specified initial, sensor and process noise. It omits uncertain forcing, changes in biological rates, errors in the transport assumptions and uncertainty in the estimated parameters.

**Sensitivity to the error model.** Halving the assumed process SD moves the selected $K_{600}$ at French in 2017 from 9.5 to 4.5 day⁻¹. Production falls from 1.383 to 0.629 and respiration from 5.092 to 2.401 g O₂/m²/day. Held-out RMSE changes from 0.359 to 0.440 mg/L. These differences make it risky to infer biological rates from a visual fit to DO alone.

### An exploratory second split for whole-day coverage

To investigate undercoverage, retain the same test dates and refit at process SD 0.7 on the earliest 60% of the original fitting days (rounded down). Reserve the remaining pre-August days for calibration. Target 90% simultaneous coverage across all 95 endpoints of each future window. These chronological records do not establish exchangeability. This additional diagnostic uses the earlier comparison’s test dates, so an independent future assessment would require another record.

The concentration band width is averaged over endpoints. For a separate duration calculation use **7 mg/L as an illustrative cutoff**. Interpolating between the 95 predicted endpoints spans 23.5 hours. “Duration width” is the mean difference in time below the cutoff computed on the lower and upper bands. A 23.5-hour width would allow every duration.

| Site and year | Fit / calibration | Day coverage | Width (mg/L) | Observed hours below 7 | Duration MAE (h) | Duration width (h) |
|---|---:|---:|---:|---:|---:|---:|
| French 2015 | 30 / 20 | 21.6% | 1.24 | 7.87 | 7.40 | 10.79 |
| French 2016 | 16 / 12 | 73.1% | 2.57 | 6.39 | 2.73 | 21.55 |
| French 2017 | 19 / 13 | 59.2% | 1.19 | 0.56 | 0.56 | 2.85 |
| Norwalk 2016 | 30 / 21 | 55.9% | 1.67 | 2.03 | 2.51 | 11.60 |
| Pequabuck 2016 | 34 / 24 | 96.5% | 3.61 | 0.09 | 0.09 | 22.24 |

Point and day coverage have different targets and use different fitting windows. The result illustrates two failure modes. French in 2015 has poor transfer to later dates. At Pequabuck, high coverage comes with a band so wide that it offers little precision for duration. None of these comparisons establishes a biological harm threshold or provides a validated operational warning system. Choose site and species-specific criteria and match sampling to the expected duration of events.

## Reproduce and verify

With Calx initialized, run from the repository root. The offline tests exercise known solutions, observation gaps, pooling and identifiability, constrained extrema, exact rank counts, duration and censoring. [`metabolism_reference.py`](tests/metabolism_reference.py) uses SciPy matrix exponentials and joint Gaussian conditioning to check filtering, smoothing, likelihood, conditional covariance and constrained rates independently.

```sh
b=build/earth-next/river-demo
cmake -S domains/hydrology -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2
ctest --test-dir "$b" --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/hydrology/tests/metabolism_reference.py
```

The optional [C++ field example](examples/connecticut.cpp) takes prepared daily records on standard input. The Python script uses NumPy and SciPy to form dense covariance matrices, whiten with a Cholesky decomposition and solve for the rates with nonnegative least squares. It compares all 610 full-training grid fits across the two process noise assumptions, held-out errors and the separate calibration and duration summaries. The download flag uses `curl` for missing files and verifies SHA-256 before saving each archive in the specified directory. Omit it to use existing archives. No data enter the offline build or tests.

```sh
cmake --build "$b" --target example_hydrology_connecticut
OPENBLAS_NUM_THREADS=1 python3 domains/hydrology/tests/stream_observations.py \
  "$b/records" "$b/example_hydrology_connecticut" --download
```

## Which method to use next

- [Odum’s oxygen curve method](https://aslopubs.onlinelibrary.wiley.com/doi/10.4319/lo.1956.1.2.0102) and [whole-stream observation strategies](https://www.journals.uchicago.edu/doi/full/10.1899/12-058.1) motivate diurnal balances. When upstream conditions differ systematically, add an upstream station, measure travel times and account for lateral sources before attributing concentration changes to local metabolism.
- [Appling et al.](https://doi.org/10.1002/2017JG004140) pool information across days with a discharge relationship for exchange. [Their large river application](https://www.nature.com/articles/sdata2018292) discusses when DO variation is strong enough to identify rates. [USGS streamMetabolizer](https://doi-usgs.github.io/streamMetabolizer/reference/streamMetabolizer.html) includes Bayesian, maximum likelihood and other model families. The shared-rate and independent-window cases here are simpler endpoints of pooling. Where independent tracer measurements are available, compare a fixed exchange grid entry with a profiled estimate.
- A [2025 NEON comparison](https://www.nature.com/articles/s41597-025-04710-9) evaluates multiple choices for preparing DO, discharge and depth. A [2025 global synthesis](https://www.sciencedirect.com/science/article/pii/S0022169425016087) examines how controls change with river size. These studies motivate comparing forcing choices, adding spatial replication and testing across hydrologic regimes before generalizing a single record.
