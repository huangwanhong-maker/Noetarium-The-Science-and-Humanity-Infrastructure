# Relaxation under partial observation

What happens if the system is unchanged but a sensor sees fewer events? The observed one-step regression can fall even though the underlying recovery rate is constant. A second problem arises when many experiments follow the same external stimulus. A pooled regression may pick up the persistence of the stimulus. The two effects can even cancel.

Use [`relaxation.hpp`](include/klimax/criticality/relaxation.hpp) from `klimax::criticality` to estimate the shape across multiple positive lags and test different assumptions about the mean. [Kinesis transitions](../../kinesis/transitions/) covers additional recovery indicators and alternatives such as oscillations, coloured forcing and noise-induced switching. [Equilibrium finite-size scaling](README.md) addresses a different question about how a physical observable varies with system size.

## A known decay

Suppose the observed lag slopes are $0.25(0.8)^k$ for $k\ge 1$ and the step lasts two hours. Using the first slope alone would treat 0.20 as the multiplier.

```cpp
#include <klimax/criticality/relaxation.hpp>
#include <cmath>
#include <iostream>

int main() {
  using namespace klimax::criticality::relaxation;
  std::vector<Lag> slopes;
  for (std::size_t k = 1; k <= 8; ++k)
    slopes.push_back({k, .25 * std::pow(.8, k)});
  auto result = fit(slopes, {.step_duration = 2});
  std::cout << result.multiplier << " per step, "
            << result.amplitude << " at lag one, "
            << result.time_constant.value() << " hours\n";
}
```

This gives 0.8 per step, amplitude 0.2 at lag one and an e-folding time of 8.963 hours. The multiplier is dimensionless. Compare times in common physical units if recording intervals differ.

## Model and estimation

For a latent count $A_t$ with conditional mean $m A_t + h_t$ one step later, suppose $h_t$ is fixed across independent realizations. With independent binomial detection probability $p$, observed count $X_t$ has positive-lag covariance $p^2m^k\operatorname{Var}(A_t)$ across trials, while its variance includes the additional term $p(1-p)\mathbb E[A_t]$. For a stationary series the population slope is therefore

$$
r_k=\frac{p^2\operatorname{Var}(A_t)}
{p^2\operatorname{Var}(A_t)+p(1-p)\mathbb E[A_t]}\,m^k.
$$

The prefactor is unknown. Estimate the decay using [multistep regression](https://doi.org/10.1038/s41467-018-04725-4). The same argument applies to independent additive measurement noise with its appropriate variance. A consistent time grid, lag-independent observation gain and a single propagating mode matter. Correlated detector error, changing detection probability, hidden modes or a correlated stochastic input can change the decay shape. A multiplier near one is evidence of persistence under the model. It does not date a transition or establish a particular cause.

Pass equally long `Trial` vectors to `regress(trials,max_lag,centering)`. For each potential start, require all values from that start through the maximum lag to be present. Supply NaN for a missing bin, and zero only for an observed zero. This uses a common predictor set across lags. It can discard many points and can still be biased by state-dependent missingness. Pairs never cross a trial boundary.

| Centering | Intercept removed | Assumption or limitation |
|---|---|---|
| `pooled` | One global mean per column of the lagged design | A common stationary process. Between-trial offsets induce extra persistence. |
| `trial` | A separate mean per trial per column | Can remove fixed trial offsets. Short records have a demeaning bias. |
| `time` | A separate mean per time origin per column across replicates | Synchronized, independent replicates under the same deterministic drive. Removing time effects can erase a real common signal. |

Each regression divides the sum of within-group cross-products by the sum of within-group predictor squares. The calculation pools information in proportion to that predictor scatter. A group with fewer than two complete observations contributes nothing. `origins` and `groups` report the remaining support. The time option follows the idea of [removing reproducible nonstationary input](https://doi.org/10.1103/PhysRevE.102.040301). Here every lag uses the same starts, so even the sum over time-dependent variance terms gives a common factor in the population model. [MR. Estimator](https://doi.org/10.1371/journal.pone.0249447) discusses related trial estimators.

Call `fit(result.lags,options)` for a curve $r_k=c+a\,m^{k-k_0}$, where $k_0$ is the first supplied lag. Use at least three strictly increasing positive integer lags. The default is $c=0$. With `fit_offset=true` supply four or more points and set `upper` strictly below one. A near-unit exponential and a constant can be hard to separate even then. The fitted amplitude at the first lag must be positive. Individual measured slopes can have either sign.

The code minimizes weighted squared errors in the measured slopes. It projects out $a$ and optionally $c$ at each multiplier. It includes both bounds, uses a grid denser near the upper bound, then refines sampled local minima with Brent's method. Vary `grid` and the lag range, inspect residuals, compare `weighted_rms` with `constant_rms` and check `location`. A finite grid cannot guarantee the global optimum. At a bound the fit can reflect an excluded timescale or an increasing sequence. `time_constant` is empty for $m=0$ or $m=1$. Interior values give $-\Delta t/\log m$. A free column of weights expresses relative importance, without assuming that lag errors are independent.

`jackknife(trials,max_lag,centering,options)` requires at least three independent, equally weighted experimental units. Every deletion recalculates the centering, the full lag sequence and its fit. The standard error is $\sqrt{(n-1)\sum_i(x_{-i}-\bar x)^2/n}$. Inspect all deletion results. An endpoint estimate in the full fit or any deletion suppresses the two error summaries. A deletion with no identifiable fit raises an exception. Splitting one continuous recording into arbitrary pieces generally fails the independence assumption.

## Independent count experiment

From the infrastructure root build with CMake and run the optional NumPy and SciPy check.

```sh
cmake -S foundations/klimax -B build/klimax -DCMAKE_BUILD_TYPE=Release
cmake --build build/klimax --target check_klimax_relaxation
ctest --test-dir build/klimax -R '^check_klimax_relaxation$' -V
python foundations/klimax/criticality/tests/relaxation_reference.py build/klimax/check_klimax_relaxation
```

The [deterministic checks](tests/check_relaxation.cpp) construct orthogonal innovations and measurement errors with a known covariance at every lag. They cover irregular choices of lag, gaps, shared forcing and censored error estimates. The [simulation](tests/relaxation_reference.py) runs 32 independent 512-step trials of a Poisson branching process with $m=0.91$, immigration $8+6\cos(t/23)$ and 12% independent detection, after 120 initial steps. It compares all 12 lag slopes with dense least squares and each multiplier and trial jackknife with a joint nonlinear SciPy fit.

| Mean removed | One-step slope | Fitted multiplier | Trial jackknife SE |
|---|---:|---:|---:|
| Pooled | 0.75668 | 0.97479 | 0.00079 |
| By trial | 0.75534 | 0.97461 | 0.00080 |
| By time | 0.38888 | 0.90152 | 0.00607 |

The first two fits have smaller residuals and smaller estimated errors but miss the known dynamics. The common drive changes which process the regression measures. For a field study, vary the monitoring protocol, test for [interference between noisy modes](https://arxiv.org/abs/2311.18597) and look for [independent perturbations](https://arxiv.org/abs/2510.21539) with a measurable recovery curve. These checks address different threats to interpretation.
