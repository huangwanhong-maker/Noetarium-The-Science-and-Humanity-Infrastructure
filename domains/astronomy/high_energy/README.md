# Gamma-ray spectra with control observations

Use `astronomy::high_energy` for independent source and control counts, a measured energy response and one source spectrum shared across observations. The [Crab Nebula study](crab.md) fits ten spectra from five instruments, compares with published parameters and tests each instrument after fitting the others. The C++ library needs Calx. The data adapter additionally uses Astropy, NumPy and SciPy.

## A fixed source template

A source region has 12 events. A control region with five times the effective background exposure has 20. At nominal amplitude the source contributes two expected events. The fitted multiplier is four.

```cpp
#include <astronomy/high_energy/counts.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace astronomy::high_energy;
  std::array data{Counts{12, 20, .2}};
  auto p = amplitude(data, Vector{2.}, 1.);
  std::cout << p.lower << " " << p.estimate << " " << p.upper << "\n";
  return std::abs(p.estimate - 4.) > 1e-10;
}
```

The two endpoints increase deviance by one from its minimum. They measure likelihood support for an amplitude with fixed shape. They carry no automatic coverage guarantee.

## Count model

In [`counts.hpp`](include/astronomy/high_energy/counts.hpp), `Counts{on,off,alpha}` represents $N\sim\mathrm{Pois}(s+\alpha b)$ and $M\sim\mathrm{Pois}(b)$, independent given expected signal $s$ and control mean $b$. The caller provides $\alpha>0$. Exposure, aperture scale, efficiencies and any asymmetry in background acceptance belong in that ratio. A contaminated or unrepresentative control requires a different observation model.

* `profile` solves $\alpha(1+\alpha)b^2+[(1+\alpha)s-\alpha(n+m)]b-ms=0$. It chooses the nonnegative maximum, using the conjugate root when necessary. The returned deviance is twice the log likelihood gap to two saturated Poisson means. The slope and curvature are for **half** this deviance, with control mean profiled out. The second derivative uses the Schur complement in the interior and the right branch at the zero-control kink.
* `signed_excess` takes the signed square root of null deviance for one bin. `amplitude` minimizes total deviance over a nonnegative multiple of a supplied source template and brackets both crossings by convexity. At the boundary the support set can begin at zero. Scanning locations, periods or templates requires a separate trials calculation.
* `predictive` computes the conditional **log** probability of the ON count given the OFF count. An independent gamma prior on $b$ with shape $k$ and rate $r$ gives posterior shape $m+k$ and rate $1+r$. Convolve the source Poisson law with a negative binomial of shape $m+k$ and success probability $(1+r)/(1+r+\alpha)$. The log recurrence takes linear time in the observed ON count. It is useful for sparse channel comparisons. The prior influences low-background predictions.

See [Gammapy fit statistics](https://docs.gammapy.org/2.0/user-guide/stats/fit_statistics.html), [XSPEC parameter estimation](https://heasarc.gsfc.nasa.gov/docs/software/xspec/manual/node393.html) and [background modeling for atmospheric Cherenkov telescopes](https://www.aanda.org/articles/aa/pdf/2007/18/aa6674-06.pdf). Sparse OFF counts can bias a profile fit. Compare grouping, control definitions and plausible background models before interpreting fine structure.

## Forward response

[`response.hpp`](include/astronomy/high_energy/response.hpp) uses the log parabola

$$
f(E)=A(E/E_0)^{-\Gamma-\beta\log_{10}(E/E_0)}.
$$

`Spectrum` stores natural log amplitude, index $\Gamma$, base-ten curvature $\beta$ and positive pivot $E_0$. Use `at_pivot` to change the reference without changing the spectrum. A power law has $\beta=0$. `integrate` computes photon flux or, with `energy_flux=true`, the first energy moment. Use one energy unit throughout.

Each `Observation` has reconstructed-channel counts, nonoverlapping true-energy bins and an instrument index. A `Bin` holds lower and upper true energies, exposure (area times live time) and migration probabilities into the selected channels. Row sums may be below one when events migrate elsewhere or are lost. Retain those losses. The reader permits a sum up to $1+5\times10^{-7}$ for rounded single-precision response files. See [OGIP calibration memo 92-002](https://heasarc.gsfc.nasa.gov/docs/heasarc/caldb/docs/memos/cal_gen_92_002/cal_gen_92_002.html).

`fold` predicts $s_j=\sum_i X_i R_{ij}\int_{E_i^-}^{E_i^+} f(e^\delta E)e^\delta\,dE$. The optional shift $\delta$ translates log energy and includes the Jacobian. Exposure $X_i$ and probabilities $R_{ij}$ stay attached to the nominal bin. This tests a particular calibration model. It does not regenerate event selection, effective area or energy dispersion after an instrument recalibration.

Integration uses 16-point Gauss–Legendre panels in log energy. The largest endpoint slope of the quadratic log integrand bounds its variation and sets the panel count. Each `Moment` returns the integral and its first and second derivatives in the order log amplitude, index, curvature, shift. Refine true-energy bins when the response varies within them. That error is separate from numerical integration.

## Joint fit

[`inference.hpp`](include/astronomy/high_energy/inference.hpp) shares a single spectrum across all supplied runs. `fit(sample, initial, options)` uses scaled, damped Newton steps with backtracking on the profiled likelihood. `Options::curved=false` fits a power law. A nonempty `log_scale_sd` specifies independent zero-centered Gaussian constraints on log shifts indexed by `Observation::instrument`. All runs of an instrument share a calibration. A fully common shift is confounded with a change of spectral parameters. The constraint carries physical information in that case.

The parameter order is log normalization, index, optional curvature, then shifts. `evaluate` supplies deviance, penalty $\sum(\delta/\sigma)^2$, and derivatives of half their sum. `fit` requires convergence and positive definite **undamped** observed information. `flux` propagates the corresponding covariance to the integrated source flux. Its error includes uncertainty in the spectrum induced by the fitted calibration. The flux is defined on a fixed physical band. Results are local and assume a time-independent spectrum. Repeat from different starting values, compare pivots and examine residuals and held-out calibrations. Use simulations for sparse boundaries or detection thresholds.

## Beyond this model

The [joint Crab analysis](https://arxiv.org/abs/1903.06621) illustrates why instrument responses and calibration assumptions matter. [Recent event reconstruction research](https://arxiv.org/abs/2608.31148) works upstream of the response tables used here. Any replacement should be checked against response migration, rejected events and performance on independent instruments. [Empirical-Bayes unfolding](https://arxiv.org/abs/2606.24971) considers the inverse problem with additional regularization. Both links describe 2026 preprints. The present code constrains a smooth parametric family directly through predicted counts. Recovering arbitrary emitted bins would need stability checks against the nearly invisible directions of the response and alternative regularizers.
