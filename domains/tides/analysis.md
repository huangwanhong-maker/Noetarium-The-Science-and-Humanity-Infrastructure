# Tidal analysis from irregular samples

Use the [Charleston comparison](charleston.md) for a gauge, tide predictions, six-minute peaks and an explicit study of the independence assumption. The following calculation is synthetic.

```cpp
#include <tides/harmonics.hpp>
#include <tides/surges.hpp>
#include <iostream>

int main() {
  using namespace tides;
  Model model{0, {{28.984104}, {30}}};
  std::vector<Reading> samples;
  for (int i = 0; i < 1200; ++i) {
    if (i % 11 == 0) continue;
    Window w{double(i), 1}; // one-hour mean centered on this hour
    const double y = predict(model, Vector{.4,.3,.4,-.06,.08}, w);
    samples.push_back({w, y + .03*std::cos(.27*i) + (i == 675 ? 2 : 0)});
  }
  auto fit_result = fit(model, samples, {.bandwidth=24, .clip=.12});
  const auto m2 = harmonic(fit_result, 0).value();
  const auto next = mean(fit_result, {1200, 1});
  std::cout << m2.amplitude << " " << m2.lag << " " << next.value << " "
            << next.standard_error << "\n";

  const std::array high{Atom{0},Atom{1}};
  const std::array skew{Atom{0},Atom{1}};
  auto bounds = exposure(high, skew, 1);
  std::cout << bounds.lower.probability << " " << bounds.independent
            << " " << bounds.upper.probability << "\n";
}
```

The last line gives 0, 0.25 and 0.5. Only a pair of ones exceeds 1 strictly. Matching like with like attains the upper bound. Matching zeros with ones attains the lower bound.

## Choosing the model

[Harmonic analysis](include/tides/harmonics.hpp) estimates a constant, optional background terms and two real coefficients per tidal line by pivoted Householder QR. The [NOAA harmonic constituent table](https://tidesandcurrents.noaa.gov/harcon.html?id=8665530) lists speeds in degrees per hour. Rates are positive. The time coordinate is hours, and each record has one nonnegative duration, one measurement and a positive weight. Sort the records by increasing time, remove unusable rows, and resolve time zone offsets, daylight saving, clock drift and datum steps before fitting.

Write $\omega$ in radians per hour after conversion. A line uses the complex carrier

$$
z(t,d) = f(t)\left[
 e^{i\omega(t-t_0)}\operatorname{sinc}(\omega d/2)
 +\sum_j r_j e^{i\omega_j(t-t_0)}\operatorname{sinc}(\omega_j d/2)
\right].
$$

Here $\operatorname{sinc}(u)=\sin(u)/u$ with value one at zero. This is the exact centered rectangular average for constant $f$ over a window of length $d$. A time stamp recording the end of the window must first be shifted by half its duration. The cosine and sine columns are the real and imaginary parts of $z$. Additional background columns precede all lines and must be supplied as window means. The first column is always one.

* **Fixed frequency.** Use `Line{speed}` for a stationary line. With zero background terms, the coefficient order is intercept, cosine and sine for each line. An unmodulated line with coefficients $a,b$ has amplitude $\sqrt{a^2+b^2}$ and lag $\operatorname{atan2}(b,a)$ in radians relative to the supplied epoch. Matching a published Greenwich lag also requires its astronomical argument and phase convention.
* **Known minor constituents.** `Line{speed, {{other_speed, {real, imag}}}}` constrains a secondary contribution. A ratio $\rho e^{i\theta}$ gives an amplitude ratio $\rho$ and adds $\theta$ to the secondary carrier angle. Speeds are absolute. A change of epoch also changes these relative phases. Constraining a frequency can help resolve a short record, at the cost of assumptions that the data alone may not check.
* **Externally computed nodal modulation.** `Window::modulation` supplies the complex multiplier for every line at a given observation. Leave it empty for unit multipliers. Include it at prediction times too. Avoid counting the same correction twice. This API does not generate astronomical arguments or constituent tables. [UTide](https://www.po.gso.uri.edu/~codiga/utide/utide.htm) treats astronomical arguments and satellite corrections in detail.
* **Changing conditions.** Add measured background terms such as a centered trend or step. Modulation can incorporate a known gain and phase response to a covariate. For a forecast those inputs must be available at issue time. [Nonstationary tidal models for mixed river and tidal forcing](https://www.tandfonline.com/doi/full/10.1080/1755876X.2026.2682048) consider a larger class of changing responses.

`separation` reports $|\Delta\omega|T/(2\pi)$ using elapsed span $T$, plus the modulus of the weighted inner product between normalized sampled complex carriers. A conventional one-cycle separation can coexist with exact sampling aliases. Complex coherence can also miss a reflected alias or a linear dependence with the background. The full real design is scaled by weighted column norms and checked for rank. The relative QR threshold defaults to $10^{-11}$. Small physical sensitivity can persist even after scaling. Inspect the uncertainty, shorten the list or impose justified constraints. The [2026 global in situ comparison](https://os.copernicus.org/articles/22/1681/2026/) gives context for how constituent behavior varies by site.

## Robust fitting and uncertainty

For residual $e_i=y_i-x_i^\top\beta$ and caller weight $w_i$, the fitted equations set $\sum_i g_i=0$ with $g_i=w_ix_i\psi(e_i)$. Ordinary fitting uses $\psi(e)=e$. The optional Huber cutoff $c$ clips that score to $[-c,c]$. Specify $c$ in response units. It is common across observations even when their weights differ. Iteratively reweighted least squares starts at the ordinary solution and stops when the largest change in fitted values is at most `tolerance` times $c$. A depleted inlier design or exhausted iteration budget raises an exception. Use this approach to test sensitivity to high residuals. It cannot establish which readings are spurious.

The returned coefficient covariance is $A^{-1}BA^{-1}$, with

$$
 A=\sum_{|e_i|<c}w_ix_ix_i^\top,\qquad
 B=\sum_{ij} K_h(t_i-t_j)g_i g_j^\top .
$$

The cutoff is infinite for least squares. At a finite cutoff the derivative convention excludes exact ties. At bandwidth zero, $K$ keeps only the diagonal. For positive bandwidth in hours it is $\max(0,1-|\Delta t|/h)$. Each pair receives its overlap length in the moving intervals $[t_i,t_i+h)$ divided by $h$. Integrating the outer product of the running sum over successive endpoints evaluates this [Bartlett covariance estimate](https://www.nber.org/papers/t0055) in $O(np^2)$ time for $n$ observations and $p$ columns. Elapsed time preserves gaps. The estimator assumes a suitable weak dependence structure and enough independent information over the span. It has no small-sample correction, fitted scale adjustment or model-selection penalty. Check multiple bandwidths and independent deployment blocks.

Use `mean` for a fitted expectation, or `contrast` for a linear combination such as the difference between two predictions. The reported errors omit future measurement noise and model discrepancy. `harmonic` propagates the coefficient covariance through the amplitude and lag gradients. A zero amplitude returns no result and a near-zero amplitude makes linearized phase errors unreliable.

For current components fitted to the same basis, combine east and north coefficients as $a=a_E+ia_N$ and $b=b_E+ib_N$. `ellipse(a,b)` uses rotary coefficients $(a-ib)/2$ and $(a+ib)/2$. Their magnitudes add to the semimajor axis and subtract to the signed semiminor axis. Counterclockwise rotation is positive. Angles are in radians counterclockwise from east, with lag subtracted from the carrier phase. For a circle the two angles are not separately identifiable. The two coefficient vectors alone cannot give joint current uncertainty.

## Peaks, surges and missed cycles

The [cycle scanner](include/tides/surges.hpp) takes ordered `Level{hour, predicted, observed}` records on the same datum. Use `std::nullopt` when an observation is missing. Supply predictions at every intended sampling time, including the gaps. `cycles(levels, max_gap)` locates strict local low waters on the predicted grid, breaking plateaus at their first sample. Each pair of consecutive lows brackets a cycle, including both endpoints. The prefix and suffix outside such cycles have an explicit sample count.

Omit cycles with `gap` or `missing` from paired analysis. These include both cycles adjacent to a missing low. A gap in the prediction grid could hide whole cycles, so the number of detected brackets does not bound the number of missing highs. The algorithm uses the first maximum in a tie. A measured peak at either boundary is flagged even if it ties an interior value. Review or exclude it before assigning a surge to one cycle. Unsmoothed double highs or lows can change the cycle definition.

With $Y$ measured and $T$ predicted, the reported skew surge is $\max Y-\max T$ in a single bracket. Compare this with $Y(t_T)-T(t_T)$ at the predicted high and $\max(Y-T)$ over simultaneous observations. These quantities satisfy

$$
Y(t_T)-T(t_T)\ \le\ \max Y-\max T\ \le\ \max(Y-T).
$$

The lag is measured peak time minus predicted peak time. The [skew surge approach](https://doi.org/10.1002/2016GL069522) avoids imposing identical times on the two peaks. A skew surge can also contain datum error, tidal model error, sampling effects or river contributions.

## From peak observations to risk

`exposure(high, skew, threshold)` normalizes the two positive weighted samples separately. It computes the strict exceedance probability $P(H+S>u)$ and expected positive excess $E[(H+S-u)_+]$ under independence. Only the probability also has sharp upper and lower bounds under arbitrary dependence with these fixed empirical marginals. Use common integer units when equality at the threshold matters.

Here is why the two greedy pairings are sharp. Consider the smallest remaining high and largest remaining surge, with arbitrarily divisible mass.

* **Maximization.** If they clear the threshold, transfer as much mass as possible to this pair. Whenever two old pairs conflict, the larger high can take the smaller surge. If the smaller high succeeded with it, the larger high succeeds too. At worst a single success is exchanged for another. If the initial pair fails, the smallest high is certain to fail, so assigning it the smallest surge preserves the largest one for the rest.
* **Minimization.** Maximize the complementary event including equality. If the initial pair fails to clear, couple them by the same exchange argument. Otherwise the largest surge must succeed with any high, so assign it the largest high.

Each step exhausts a row or column. After sorting, time and witness storage are linear in the total number of atoms. The returned joint plans give original index pairs and normalized joint masses for verification. The [general sum-distribution problem](https://arxiv.org/abs/2405.08806) distinguishes sharp pointwise bounds from attainability. Here both individual finite extrema have witnesses. The witness can change with the threshold. Different thresholds need not have a common most adverse coupling.

A cycle probability times the number of cycles gives an expected count under the stated joint model. It is not the probability of at least one event. Clustered storms, seasonal dependence, recurrent flooding over adjacent tides, future sea levels and access to protection all require additional assumptions. [Seasonal extreme-level estimation](https://arxiv.org/abs/2207.09870) is one extension. Empirical bounds alone cannot extrapolate a surge beyond the historical support.

The [harmonic tests](tests/check_harmonics.cpp) integrate modulated carriers directly and exercise aliases and rotary conventions. The [uncertainty checks](tests/check_uncertainty.cpp) evaluate all time pairs, including shifted epochs and gaps. The [surge checks](tests/check_surges.cpp) enumerate couplings of replicated small samples and audit the witness marginals.
