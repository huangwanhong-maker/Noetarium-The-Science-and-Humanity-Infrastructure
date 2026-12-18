# Detecting change and scoring warnings

A rejection of a model for fluctuations, a change in a recovery coefficient and an actionable prediction are distinct claims. This module supplies a test for the first, conditional inference about the second and a timing audit for the third. [The experiments](experiments.md) use simulated autoregressions and archived measurements from a Rijke tube.

## First calculation

Link the C++20 target `klimax::warnings`. The headers have no file or network dependencies.

```cpp
#include <klimax/warnings/evidence.hpp>
#include <klimax/warnings/episodes.hpp>
#include <iostream>

int main() {
  using namespace klimax::warnings;
  // Intercept followed by the lagged value. Test all constant slopes
  // in [-0.5,0.5], allowing unknown innovation SD at least 0.1.
  std::vector<Prior> experts{
    {{0,0}, {1,1}, 2,1,1},
    {{0,0}, {1,1}, 2,1,.90L}};
  Monitor model(.1L,.05L,experts,{-.5L,.5L},.01L);
  Gate policy({model.evidence().threshold(),0,1,2});
  Times issues;
  Real previous=0;
  size_t time=0;
  for (Real y : Row{.1,-.2,.1,.4,1,2,4,8,16,32,64,128,256,512}) {
    auto r=model.observe(Row{1,previous},y);
    ++time;
    if (policy.push(r.log_e)) issues.push_back(time);
    previous=y;
  }
  const auto result=audit(issues,Times{15},0,20,{2,10});
  std::cout << issues.size() << ' ' << result.hits.size() << '\n';
}
```

The event at tick 15 is stipulated for this illustration. Each predictor must be available before observing its response. The header never adds an intercept automatically.

## A conditional null and repeated inspection

[Online regression](include/klimax/warnings/online.hpp) uses a design row $(u_t,x_t)$ with any fixed number of nuisance predictors $u_t$ followed by one coefficient of interest. The null model is

$$
 Y_t\mid\mathcal F_{t-1}\sim N(u_t^\top a+x_t b,\sigma^2),\qquad
 b\in B,\quad \sigma\ge \sigma_{\min}>0 .
$$

The coefficients and variance are unknown constants. The design may depend on past responses. For an AR(1) model use $x_t=Y_{t-1}$. A fixed sampling interval, adequate model for the mean and innovations, and the interpretation of the measured state are all substantive assumptions. A changing distribution of measurement errors alone can invalidate this model.

1. `Regression` appends a row to a triangular summary by Givens rotations. After eliminating the nuisance columns the profiled residual sum of squares is $D+(r b-z)^2$. Clip $z/r$ to the interval $B$, then fit $\sigma^2=\max(\sigma_{\min}^2,\mathrm{RSS}/t)$. An empty prefix has likelihood one. With an unresolved exact zero pivot use the perfect-fit density at the variance floor as an upper bound on the likelihood and retain the entire slope line.
2. `Predictor` forms normalized one-step Student densities. `Prior` specifies coefficient centers, positive diagonal precision factors, gamma shape and rate for the noise precision, and a retention fraction $0<\rho\le1$. For the prediction at $t$ the earlier rows have weights $\rho^{t-1-i}$. The ridge keeps its original weight. With total data weight $m$, the posterior shape is $a_0+m/2$ and the rate is $b_0$ plus half the penalized residual sum of squares. A row $v$ gets a Student law with twice that shape in degrees of freedom and squared scale $(1+v^\top H^{-1}v)$ times rate divided by shape, for penalized precision $H$. With discounting this is a forecasting rule.
3. [`Monitor`](include/klimax/warnings/evidence.hpp) combines those forecasts with probabilities based only on past observations. All predictors start equally weighted. After each prediction, posterior weights are mixed with a specified fraction of uniform weights for the **next** prediction. Zero share is a mixture of complete-record likelihoods. Unit share averages one-step forecasts.

Let $Q_t$ be the product of the resulting one-step densities. At every prefix let $M_t(B)$ be the supremum of the null likelihood, or a conservative upper bound. The running evidence is

$$
 E_t(B)=Q_t/M_t(B).
$$

For every true parameter $\theta$ in the null, $E_t\le Q_t/P_{\theta,t}$. The latter is a nonnegative martingale starting at one because each conditional density integrates to one. Thus the probability of **ever** reaching $1/\alpha$ under this null is at most $\alpha$. This is the predictive likelihood argument of [universal inference](https://pmc.ncbi.nlm.nih.gov/articles/PMC7382245/), related to [anytime-valid testing](https://ir.cwi.nl/pub/35995/35995.pdf). The profiled ratio itself need not be a martingale. `Evidence::record` can replace the internal forecasts with another prespecified conditional density. A fitted in-sample score, an unnormalized loss or a model tuned on the complete run generally breaks the argument.

| Output | Meaning |
|---|---|
| `log_e`, `peak` | Current and maximum log evidence against the band, including initial 0 in the peak |
| `anytime_p()` | Reciprocal of the maximum evidence, clipped to one. Use the log peak for extreme values |
| `unrestricted_log_e` | Evidence against **every** constant slope under the same Gaussian assumptions |
| `current` | Interval of slopes for which the prefix profile log likelihood is at least $\log Q_t+\log\alpha$ |
| `sequence` | Intersection of current intervals to date. Under a true constant regression its probability of excluding the true slope at any time is at most $\alpha$ |
| `slope` | Unconstrained least-squares estimate when the triangular design has no zero pivot |

An empty intersection can arise from conflicting estimates at different times. The band and unrestricted tests answer nested questions. A rejection of both is evidence against the wider model and does not isolate a coefficient. The level concerns a single monitored record under the model. Multiple monitored sites, multiple candidate windows chosen from the record and repeated resets call for an explicit joint rule or error budget.

Triangular summaries require $O(p^2)$ storage for $p$ predictors. Appending one row costs $O(p^2)$ work. Each predictor rebuilds its regularized triangular system in $O(p^3)$ work per observation. Use modest, well-scaled designs. Exact-zero pivot checks are not a numerical rank diagnostic. Very collinear predictors, tiny noise floors and long records may require higher precision or an independent refit.

## From a changing score to an alert

[Episode evaluation](include/klimax/warnings/episodes.hpp) treats one call to `Gate::push` as one potential issue time. An alert requires a specified number of consecutive values strictly above `on`. The rule latches until the score falls to or below `off`. It skips the next `refractory` complete ticks after an alert. A reset can occur during this interval. Missing scores break persistence and cannot release the latch. Explicitly insert missing ticks to preserve chronology.

For a different calibration strategy, predefine the statistic, sensors, horizon and processing for an entire run. Compute the maximum on each of $n$ control runs. Under exchangeability of these maxima and the next null maximum, the chance of strictly exceeding the $k$th largest control value is at most $k/(n+1)$, where $k=\lfloor\alpha(n+1)\rfloor$. This follows by ordering all $n+1$ scores, breaking ties randomly and using a strict comparison. `calibrate` returns no finite threshold when $k=0$. This is a whole-record version of [split conformal calibration](https://arxiv.org/abs/2107.07511). Exchangeability of runs can permit dependence within a run. A threshold from short controls does not cover indefinite monitoring.

`audit` takes strictly increasing, unique issue and event times within the inclusive observation limits. For a common positive lead window $[L,H]$, a hit requires $L\le t_{\rm event}-t_{\rm issue}\le H$. Assign the earliest compatible issue to the earliest compatible event. This maximizes the number of distinct matches. To see why, an issue that is too early cannot serve a later event, and an event already too close cannot use a later issue. When the first pair is feasible, swapping assignments in any crossing pair retains feasibility because both window endpoints move together. If one endpoint was unused, replace the other assignment without loss.

* A redundant issue could have served an event already credited. It counts against precision.
* An unmatched issue with full follow-up is a false alert. Shorter follow-up leaves it censored if it lacks an eligible observed event. Report censoring alongside precision.
* Sensitivity includes every observed event. `partial_events` records left truncation where the full warning window precedes the start in part. Preserve event-free runs. Pool counts before computing aggregate fractions when the denominator is the total number of events or alerts.

The assignment maximizes counts for this specific common window. An operational objective involving staff costs, variable urgency or uncertain event times needs a different loss. See [recent decision-focused work](https://www.nature.com/articles/s44432-026-00027-z) and the [review of detection and warning methods](https://esd.copernicus.org/articles/15/1117/2024/).

## Checks

Run `check_klimax_warnings`, `check_klimax_evidence` and `check_klimax_episodes`. [Regression tests](tests/check_warnings.cpp) invert profile contours on both variance branches. [Evidence tests](tests/check_evidence.cpp) check mixture predictions and pointwise domination on 24,000 prefixes. [Episode tests](tests/check_episodes.cpp) enumerate all 4,096 pairs of six-tick histories under 14 different lead windows and compare with unrestricted search over one-to-one matches.
