# Proper difference imaging

A variable star can lie beside a much brighter constant source. If the two exposures have different seeing or throughput, subtracting their raw intensities leaves residuals from the constant neighbor. [`ProperDifference`](include/astronomy/photometry/difference.hpp) cancels a common static scene in Fourier space, computes the differential flux at every integer position and fits overlapping changes together. It follows the proper subtraction model of [Zackay, Ofek and Gal-Yam](https://arxiv.org/abs/1601.02655), often called ZOGY.

This implementation assumes a **complete periodic tile**, known spatially invariant PSFs and accurate registration in a common passband. Pixel masks, unknown sky gradients and a spatially varying PSF require additional treatment. For finite stamps with missing pixels use [forced photometry](README.md) when a source model is available.

## Example

```cpp
#include <astronomy/photometry/photometry.hpp>
#include <array>
#include <iostream>

int main() {
  namespace ap = astronomy::photometry;
  const ap::Shape shape{32, 32};
  const auto a = ap::gaussian(shape, 16, 16, .9, 1.);
  const auto b = ap::gaussian(shape, 16, 16, 1.3, 1.1);
  const ap::Beam ref{a, 1.4, 4.}, sci{b, .9, 9.};
  ap::ProperDifference pair(shape, ref, sci);
  const std::array changes{ap::Pixel{15,16}, ap::Pixel{16,16}};
  auto r = pair.point(shape, ref, {17,16});
  auto s = pair.point(shape, sci, {17,16});
  auto up = pair.point(shape, sci, changes[0]);
  auto down = pair.point(shape, ref, changes[1]);
  for (std::size_t i = 0; i < r.size(); ++i) {
    r[i] = 1100*r[i] + 80*down[i] + 13;
    s[i] = 1100*s[i] + 170*up[i] + 20;
  }
  auto maps = pair.subtract({r}, {s});
  std::cout << "single-source estimate " << maps.flux[shape.index(changes[0])] << '\n';
  auto blend = pair.deblend({r}, {s}, changes);
  for (std::size_t i = 0; i < changes.size(); ++i)
    std::cout << blend.at(i).value << " +/- " << blend.at(i).error << '\n';
}
```

The static 1,100-unit neighbor and constant sky offsets cancel. The joint fit recovers +170 and −80 in common flux units. The single-source estimate at either position includes a contribution from the other change. This example uses exact expected signals and a working noise model.

## 1. Static scene cancellation

`Beam{psf, scale, background_variance}` takes a nonnegative, full-grid PSF centered at `shape.center()`, a positive throughput in image units per source flux and a nominal positive noise variance. The constructor normalizes each PSF to unit sum and moves its origin to Fourier index zero. Include enough wings for the normalization to be meaningful. `point(shape, beam, position)` supplies the normalized and scaled periodic point image for simulation. Pixel coordinates refer to centers, with the column index first.

Let $R,N$ be the reference and science images, $T$ the unknown static sky and $A=F_R\widehat P_R$, $B=F_N\widehat P_N$ the two scaled transfer functions. Hats denote an unnormalized forward DFT. With one flux change $f$ at $q$,

$$
\widehat R=A\widehat T+\widehat\epsilon_R,\qquad
\widehat N=B(\widehat T+f\widehat\delta_q)+\widehat\epsilon_N.
$$

For independent white noise with nominal variances $v_R,v_N$, form

$$
Q=\sqrt{v_N |A|^2+v_R |B|^2},\qquad
\widehat D=\frac{A\widehat N-B\widehat R}{Q},\qquad H=\frac{AB}{Q}.
$$

The common scene cancels frequency by frequency. `Difference::image` is the real inverse DFT of $\widehat D$. It has unit noise covariance on the retained subspace under the nominal model. For an arbitrary set of discarded frequencies, the full pixel-space covariance is an orthogonal projector. `response(position)` is the inverse transform of $H\widehat\delta_q$, the response of this image to one common flux unit.

`SubtractionOptions::remove_constant` defaults to true. Removing the DC mode fits out an unknown constant difference in backgrounds. A known sky permits disabling this projection. The default `relative_floor` removes frequencies with $Q\le10^{-10}Q(0)$ to avoid division by near-zero transfer functions. The two members of a real image's Hermitian pair are handled together. `retained_modes()` counts retained real dimensions including both members of ordinary pairs. At least one retained frequency must carry both responses above a roundoff floor of 64 machine epsilons relative to each transfer's DC amplitude.

For $M$ pixels let $I=M^{-1}\sum_k |H_k|^2$. The single-source estimate is

$$
\widehat f_\mathrm{map}(q)=
\frac{1}{I}\operatorname{DFT}^{-1}(\overline H\,\widehat D)(q).
$$

Here the left side denotes an estimate in **image coordinates**. `flux` gives these estimates, `nominal_error()` gives $1/\sqrt{I}$ and `significance` divides each flux by its propagated error. Positive changes mean brightening. Normalized autocorrelation of the differential response gives `correlation(a,b)` between nominal single-source estimates. Neighboring scores can be strongly correlated even when the difference image has nearly white noise.

## 2. Propagate uncertainty and deblend

A supplied `Pixels::variance` is the **total** pixel variance in that exposure. Omitting it uses the nominal background variance. Supply strictly positive finite entries and finite signals throughout both images. The isolated flux estimator has spatial convolution kernels

$$
k_R=\operatorname{DFT}^{-1}(-\overline H B/(IQ)),\qquad
k_N=\operatorname{DFT}^{-1}(\overline H A/(IQ)).
$$

The contribution from independent pixels is $k_R^2*V_R+k_N^2*V_N$, with elementwise kernel squares and periodic convolution. Model-based variance fields can account for photon noise from bright static objects. Nonuniform noise changes the propagated errors. The filters remain those of the nominal model and need not be optimal in that regime.

Optional `Perturbation{reference,science}` pairs carry two signed images multiplied by the **same** random coefficient of mean zero and unit variance. Use independent coefficients for different pairs. With perturbation images $u_{Rj},u_{Nj}$, add

$$
\sum_j\left(k_R*u_{Rj}+k_N*u_{Nj}\right)^2
$$

to the flux variance. This ordering allows common shifts or calibration errors to cancel. For example, to model a small relative registration error in x, supply an all-zero reference perturbation and a science model derivative times the shift standard deviation. For correlated nuisance amplitudes, first combine their derivative images using a covariance square root. These are conditional linear error calculations. They do not correct a biased scale, estimate motion from the data or propagate arbitrary changes to the filters themselves.

`deblend(reference, science, positions, modes)` makes columns from the shifted unit responses and solves for all differential fluxes with pivoted QR. Let $G$ be the Gram matrix of these columns. For nominal white noise the covariance is $G^{-1}$. For nonuniform variance or shared perturbations, multiply the isolated source estimator weights by $I G^{-1}$ before accumulating their covariance from the original detector pixels and nuisance responses. This accounts for cross terms even when two changes overlap. Duplicate or rank-deficient positions are rejected. Positions selected from the data introduce selection effects outside the formal covariance.

The constructor caches filters for repeated use. The transform cost is typically $O(M\log M)$ on power-of-two grids. A joint fit of $k$ sources needs $O(Mk)$ design storage and $O(Mk^2)$ fitting work. This is intended for local groups.

## 3. Search and selection

[`peaks(shape, maps, search)`](include/astronomy/photometry/recovery.hpp) finds local maxima of absolute significance over eight neighbors, including brightening and fading. Ties go to the smaller row-major label. `Search{minimum_sigma, margin}` defaults to 5 and 1. The excluded margin contributes neighbors but cannot supply candidates. Each candidate carries its signed flux and the two-sided Gaussian Bonferroni bound

$$
\min(1,M_\mathrm{searched}\,\operatorname{erfc}(|z|/\sqrt2)).
$$

The count covers all searched positions. The bound permits dependence across pixels and assumes calibrated marginal Gaussian errors under the complete null. It covers one search. Repeated epochs, multiple templates, data-selected thresholds and modeling errors require additional checks.

For one injected change per independent pair, `evaluate` associates the nearest same-sign candidate within a radius in pixels. `summarize` gives completeness, coverage of nominal 95% forced-flux intervals, mean and RMS forced pulls and the mean matched separation. A forced pull is signed flux error divided by its standard error **at the true position**, recorded for every trial. A selected amplitude pull compares absolute detected and true flux at the matched peak, divided by the peak error. Its mean conditions on selection. `fraction` gives [Wilson intervals](https://www.itl.nist.gov/div898/handbook/prc/section2/prc241.htm) for independent binomial sampling. Blended injections and shared noisy references across trials need an appropriate association and resampling model.

[The offline experiment](tests/check_photometry.cpp) generates three static stars, different seeing and throughput, and independent Gaussian pixel errors with variance increasing near the stars. Each 16×16 pair has at most one random integer-position change. The sign alternates. Search at $4\sigma$ with a two-pixel margin and match within 1.5 pixels.

| Injected absolute S/N | Recovered | 95% Wilson interval | Forced 95% coverage | Forced pull RMS | Mean selected amplitude pull |
|---:|---:|---:|---:|---:|---:|
| 2 | 7/300 | 1.1–4.7% | 289/300 | 1.012 | +2.435 |
| 4 | 176/300 | 53.0–64.1% | 282/300 | 0.982 | +0.716 |
| 6 | 296/300 | 96.6–99.5% | 285/300 | 1.008 | −0.054 |

One of 300 null pairs produced a candidate. Near threshold, recovered amplitudes were biased high even with the true PSF and noise law available. The trials test the specified synthetic model. They cannot establish survey completeness. [An independent dense calculation](tests/reference.py) instead fits an arbitrary latent sky and science offset as nuisance parameters in the original two detector images, then projects out that space via a numerical null basis. It checks the Fourier estimates and propagated covariance without an FFT.

## 4. Applying the method to real images

Periodicity is exact only in the mathematical tile model. On a detector cutout, a bright edge source can contaminate the opposite edge. Use overlapping tiles, exclude boundaries according to measured kernel tails and verify the working margin by injection near edges. A margin alone does not eliminate nonlocal leakage. Resampling also introduces correlated noise. A variance plane alone cannot describe that covariance. For small finite groups with calibrated correlations use [`fit_scene`](README.md#1-resolve-a-close-pair).

Other choices include [Alard–Lupton empirical kernel fitting](https://arxiv.org/abs/astro-ph/9712287), [SFFT's Fourier-space kernel basis](https://arxiv.org/abs/2109.09334) and spatially varying treatments. [Rubin's DMTN-179](https://dmtn-179.lsst.io/DMTN-179.pdf) reviews practical issues in ZOGY matching. More recent work explores [archival templates for early Rubin observations](https://arxiv.org/abs/2507.22156) and [the 2026 Large Array Survey Telescope subtraction pipeline](https://arxiv.org/abs/2604.27921). Test template age, filter mismatch, saturation, detector artifacts, registration, PSF sampling and the complete discovery process on held-out exposures before interpreting candidate counts.
