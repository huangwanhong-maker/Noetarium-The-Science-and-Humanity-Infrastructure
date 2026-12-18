# Do rainfall bursts follow a power law?

A burst has a start, a duration and a total. All three depend on how the instrument samples the signal and how we decide that activity has ceased. For precipitation in Melbourne, changing the bin width from one to six hours roughly halves the number of complete runs in the training decade. It changes the fitted power exponent from 1.300 to 0.972 on the same size interval.

## A short series

Link `klimax::criticality` and, for this random stream, `calx::random`. Each integer is an amount in a fixed quantum, such as a count or a tenth of a millimetre.

```cpp
#include <klimax/criticality/tails.hpp>
#include <calx/random/stream.hpp>
#include <iostream>

int main() {
  using namespace klimax::criticality::bursts;
  Series x{3, 0, 1, 1, 0, 2, 1, 0, 1, 0, 2, 2, 0, 1, 0,
           1, 1, 0, 1, 0, 2, std::nullopt, 1, 0, 2, 3, 0};
  auto catalogue = extract(x);
  auto sizes = catalogue.sizes();
  Window interval{1, 5};
  auto fit = compare(sizes, interval);
  calx::random::Stream random(566, 0, 0, 0);
  auto null = calibrate(sizes, interval, 199, random);
  std::cout << catalogue.events.size() << ' ' << fit.sample.included << ' '
            << fit.power.exponent << ' ' << null.goodness_p << '\n';
}
```

[Event extraction](include/klimax/criticality/bursts.hpp) uses `Binning{width,offset,minimum}`. Drop the first `offset` samples and the final incomplete block. Sum disjoint blocks of `width`. One missing input makes the whole block unknown. Adjacent blocks at or above `minimum` form one event. Its mass includes all the activity in those blocks, with no subtraction of the threshold. An event is complete only if a known subthreshold block bounds it on **both** sides. Inspect `events` for the original sample index, individual block masses and censoring flags. `sizes()` and `durations()` return just complete runs, with durations in blocks. Mass addition is checked for unsigned 64-bit overflow.

This censoring rule makes a strong assumption when used for inference. Long events and events correlated with instrument failure can be harder to observe completely. Retain the incomplete catalogue for sensitivity analysis. Use explicit missing values for holes in a regular record, since silently skipping missing samples joins events.

## Competing distributions

[Conditional likelihood](include/klimax/criticality/tails.hpp) compares three models over the **same prespecified set** $L\le s\le U$ of 3 to 1,000,000 consecutive positive integers.

$$
\log p(s)=-\alpha\log(s/L)-\lambda(s-L)
-\log\sum_{j=L}^U (j/L)^{-\alpha} e^{-\lambda(j-L)}.
$$

`power` fixes $\lambda=0$, `exponential` fixes $\alpha=0$ and `tapered` fits both. The power exponent is dimensionless and the rate is per integer unit of mass. `Window` bounds each parameter between zero and a user-supplied maximum, default 8. A normalizable finite power law can have exponent below one. Inspect `at_upper_bound` and widen plausible bounds when needed. A concentration at the lowest size can drive a fit to the imposed limit. Narrow intervals far from zero make the two statistics nearly collinear.

The score is the model mean minus the sample mean of the corresponding statistic. Its negative derivative is the covariance matrix. The solver profiles over $\alpha$ for each candidate rate. With a free interior exponent the remaining curvature is
$\operatorname{Var}(s)-\operatorname{Cov}(s,\log s)^2/\operatorname{Var}(\log s)$.
At an active bound use the unprojected variance. A bracket safeguards the Newton step. Check `sample.below`, `included` and `above`, then score validation events with `mean_log_mass`. This estimates a **conditional** log score. No model here predicts arrival times or probability outside the interval.

`calibrate` samples from the fitted power distribution at fixed retained count and refits the pure and tapered models each time. It reports upper-tail fractions with one added to both numerator and denominator for the maximum discrete CDF gap and twice the log likelihood gain. An optimum on the rate boundary can produce many exact ties. Changes in log likelihood within 32 machine epsilons times its scale count as ties. The caller supplies a stream with `uniform()`. Report the replicate count and boundary hits. The null assumes independent identically distributed events with fixed extraction settings and window. Dependence, selection of the range or scanning many thresholds will change the reference distribution.

## Shape and duration

`collapse(events, phases, shortest, longest, minimum_events)` groups complete events by exact duration. First average the activity within each group. Integrate the resulting piecewise constant profile over equal bins in fractional time. Normalize to phase mean one. This weights larger events more heavily within a duration than an average of individually normalized shapes would. The implementation uses overlap lengths on a common integer grid.

Each retained duration receives equal weight in the mean shape and in the regression of log arithmetic mean size against log duration. `shape_rms` averages squared discrepancies over durations and phases before taking the square root. `log_size_rms` gives the residual scale in log size. Check group counts before interpreting either number. Similar mean shapes can arise even when the tail laws disagree.

## An hourly record from Melbourne

From the infrastructure root run the synthetic checks and, optionally, the data comparison with NumPy and SciPy.

```sh
cmake -S foundations/klimax -B build/rain -DKLIMAX_CHECKS=ON
cmake --build build/rain --target check_klimax_bursts
ctest --test-dir build/rain -R '^check_klimax_bursts$' --output-on-failure
python data/acquisition/fetch.py open-meteo-hourly --profile melbourne
python foundations/klimax/criticality/tests/rain_reference.py build/rain/check_klimax_bursts
```

Weather data by [Open-Meteo](https://open-meteo.com/en/docs/historical-weather-api) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), from Copernicus ERA5 and related analyses. The [registered request](../../../data/registry/open-meteo-hourly.json) uses the provider's best matching models, which can change. These are gridded estimates at the requested Melbourne location. They do not resolve individual local showers as a high-frequency rain gauge would.

The [comparison](tests/rain_reference.py) assigns the hour ending at midnight to the preceding day. Training covers 2009–2018 UTC. The two periods are binned separately so no event crosses into the 2019–2025 validation data. SHA-256 for the combined hourly totals in tenths of a millimetre as little-endian signed 64-bit integers was `b5e02cc2466a65c775cd11245464ad4533a2072b90bde1522b381b651bbce82b`. A new retrieval may differ.

The fit includes totals of 0.2 through 10.0 mm. Duration profiles use all complete training events in groups of at least ten at durations of two through eight blocks, with 16 phase intervals. The last column is the held-out mean log probability of the tapered model minus that of the power model, in nats per retained event.

| Width, offset (h) | Minimum per block (mm) | Complete | Below / retained / above | Test retained | Pure α | Size slope | Shape RMS | Test difference |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1, 0 | 0.1 | 2,995 | 585 / 2,265 / 145 | 1,981 | 1.300 | 1.591 | 0.149 | −0.00203 |
| 1, 0 | 0.2 | 2,503 | 0 / 2,368 / 135 | 2,045 | 1.380 | 1.468 | 0.141 | 0 |
| 3, 0 | 0.1 | 1,954 | 233 / 1,561 / 160 | 1,305 | 1.104 | 1.560 | 0.203 | −0.00208 |
| 3, 1 | 0.1 | 1,936 | 227 / 1,548 / 161 | 1,279 | 1.101 | 1.603 | 0.173 | −0.00242 |
| 6, 0 | 0.1 | 1,437 | 137 / 1,128 / 172 | 889 | 0.972 | 1.434 | 0.247 | −0.00205 |

In the first row the fitted taper has $\alpha=1.1364$ and $\lambda=0.01044$ per tenth of a millimetre. Twice the training log likelihood gain is 22.23. Among 199 independent-event power simulations none matched either that gain or the pure fit's CDF gap of 0.03268. The resulting 0.005 for each diagnostic is the simulation floor. Storms cluster, weather changes with the seasons and the model mix can vary. Treat those fractions as checks against a simplified null. The out-of-sample score difference even changes sign between years. From 2019 through 2025, grouped by event onset, it is respectively +0.0012, −0.0020, +0.0067, −0.0067, −0.0136, −0.0038 and +0.0047. These observations alone establish neither scale invariance nor self-organization.

The [C++ tests](tests/check_bursts.cpp) include exact integer histograms for each family, overflow, truncation, a missing block, boundary optima, analytical collapse and repeatable simulation. The independent calculation finds runs by differencing a padded mask, resamples cumulative mass by interpolation and minimizes the joint cross entropy with constrained SLSQP. It checks 1,295 values here. The independent tally excludes the stochastic bootstrap fractions.

## Further reading

* [Peters and colleagues](https://arxiv.org/abs/1010.4201) compare size distributions across rain-monitoring sites. Preserving the detection protocol matters in such comparisons. [Thresholding experiments](https://arxiv.org/abs/1610.08324) show how splitting activity below a detection limit can generate apparent correlations.
* [Truncated power-law fitting](https://arxiv.org/abs/1212.5828) and [geoscience comparisons](https://arxiv.org/abs/1810.07868) motivate retaining the fitted range and checking alternatives. Here the normalization is a finite discrete sum and the window is supplied in advance.
* A [2026 preprint on cubic saturation](https://arxiv.org/abs/2611.02396) derives a mechanistic cutoff for a particular absorbing process. A generic exponential taper can miss the shape of that crossover. To examine finite-system survival directly, see the [ring experiment](activity.md).
