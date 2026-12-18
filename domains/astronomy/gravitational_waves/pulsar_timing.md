# Pulsar timing arrays and nanohertz backgrounds

The existing [detector routines](include/astronomy/gravitational_waves/detectors.hpp) give the [Hellings–Downs correlation](https://doi.org/10.1086/183954) for distinct pulsars. [pulsar_timing.hpp](include/astronomy/gravitational_waves/pulsar_timing.hpp) adds a Gaussian likelihood for small arrays of timing residuals and a separate fit to released marginal spectra. The latter conditions on a spatial model already fit by the collaboration.

## Projected timing likelihood

In `astronomy::gravitational_waves::pta`, supply each `Pulsar` with a unit sky direction in a fixed common frame, its vector of `Arrival{time,residual,sigma}` in seconds, and an optional intrinsic red-noise `PowerLaw`. Times must share a barycentric epoch. The input residuals require a timing solution and instrumental corrections upstream.

```cpp
#include <astronomy/gravitational_waves/pulsar_timing.hpp>
using namespace astronomy::gravitational_waves::pta;

double contrast(std::span<const Pulsar> pulsars) {
  TimingArray array(pulsars,16*year,14);
  PowerLaw signal{2.4e-15,13./3};
  return array.log_likelihood(signal)
       - array.log_likelihood(signal,Correlation::independent);
}
```

For `PowerLaw{A,gamma}`, h_c(f) = A (f yr)^((3−γ)/2). The one-sided residual spectrum is P(f) = h_c²/(12π² f³). Each real sine or cosine coefficient at f = k/T has variance P(f)/T. The function `residual_rms(hz,delta_hz)` returns its standard deviation in seconds for bin width Δf. 1 yr = 31,557,600 s.

`TimingArray` scales each pulsar by its quoted white errors and projects out a constant, linear drift and quadratic spin-down using a pivoted QR decomposition, following the [timing-model projection approach](https://arxiv.org/abs/1202.5932). At least four arrivals with a full-rank spin design are required per pulsar. Cross-pulsar Fourier phases use a shared origin and span. For each common `Process`, add Γ_ab ∑ₖ P(fₖ) cos[2πfₖ(t−t′)]/T to the raw covariance before whitening and projection. The implementation projects the Fourier columns first, which is algebraically equivalent. Independent intrinsic red noise uses only the same-pulsar blocks.

| Correlation | Same pulsar | Distinct pulsars |
| --- | ---: | --- |
| `tensor` | 1 | Hellings–Downs for sky separation ζ, including ½ at ζ = 0 |
| `independent` | 1 | 0 |
| `clock` | 1 | 1 |
| `dipole` | 1 | cos ζ |

Pass multiple processes as a span to `log_likelihood` or `covariance`. The Cholesky log density includes the determinant and is normalized for `projected()`. Compare with the same observations, fixed white errors and fixed spin subspace. The contrast above fixes all hyperparameters. To obtain calibrated evidence one would need, among other steps, prior integration, instrument and timing nuisance models and tests against non-Gaussian noise. The dense factorization costs O(N³) for N projected residuals. [Data compression](https://arxiv.org/abs/1210.0584), [robust detection statistics](https://arxiv.org/abs/2509.06489) and [customized chromatic noise](https://arxiv.org/abs/2606.28554) are further directions.

## Refit a released NANOGrav free spectrum

Use the NANOGrav Collaboration's [corrected 2026 release](https://doi.org/10.5281/zenodo.21844115), CC BY 4.0. Its release notes describe a parallel-tempering bug affecting earlier products. The [conversion utility](tests/extract_nanograv.py) verifies this archive by SHA-256, selects the 30-frequency HD model, validates density integrals, and writes plain text in the ignored cache. From the repository root with NumPy installed, run

```sh
python data/acquisition/fetch.py nanograv-15yr
python domains/astronomy/gravitational_waves/tests/extract_nanograv.py
```

The first row contains the bin count, grid size and bin width in Hz. The following rows contain all frequencies, the shared log₁₀ RMS grid, then the natural log of the density for each frequency. C++ requires no Python at runtime.

```cpp
auto hd = FreeSpectrum::read("data/cache/nanograv-15yr/hd.txt");
std::vector<double> a(601), slope(351);
for (int i=0; i<=600; ++i) a[i]=-16+.005*i;
for (int i=0; i<=350; ++i) slope[i]=.02*i;
auto fit = power_law_grid(hd,a,slope,14);
auto fixed = power_law_grid(hd,a,std::array{13./3},14);
double median_A = std::pow(10.,fixed.quantile_log10_amplitude(.5));
```

Following [Lamb, Taylor and van Haasteren](https://arxiv.org/abs/2303.15442), approximate the likelihood by a product of per-frequency marginal densities, interpolating linearly in log density as a function of log₁₀ RMS. The [original prior](https://arxiv.org/abs/2306.16213) is uniform in log power and hence uniform in log RMS. It contributes only an additive constant to the log likelihood inside support. A different prior would require dividing it out. The factors discard inter-bin correlations and absolute normalizations across competing spatial models. They cannot establish the presence or significance of HD correlations. `FreeSpectrum::log_likelihood` also accepts one predicted log₁₀ RMS per included bin for non-power-law fits such as those motivated by [piecewise reconstruction](https://arxiv.org/abs/2601.09481).

**Check support before fitting.** The grid spans log₁₀(RMS/s) from −9 to −4. Unsupported models return −∞ and count as zero mass. For γ = 13/3, the minimum supported A from `supported_log10_amplitude` is 1.03×10⁻¹⁵ for 14 bins and 5.37×10⁻¹⁵ for 30. Using all 30 would exclude the region favored by the low frequencies. We use the first 14 harmonics, matching the common-process count of the 2023 analysis. The lowest frequency is 1.97682646 nHz and the baseline is 16.02978 yr. The grid above assigns equal prior mass to each cell.

The fit stores discrete posterior masses. Quantile estimates for a varied parameter interpolate between adjacent positive-mass centers, using the cumulative mass below each center plus half its own mass. A single populated cell on a varied axis, a missing tail bracket or interpolation across an empty gap raises `std::domain_error`. Refine the spacing, check the spectral support and extend the parameter range where appropriate. For p = 0 or 1 the method gives the first or last populated center on a resolved axis. An axis supplied with just one value is deliberately fixed. These checks leave the continuous log likelihood and its support unchanged. Verify convergence of reported intervals under grid refinement.

| Approximate fit | Median A at 1/yr (90% equal-tailed interval), ×10⁻¹⁵ | Median γ (90% interval) |
| --- | ---: | ---: |
| 14 bins, fixed γ | 2.31 (1.82–2.93) | 13/3 fixed |
| 5 bins, fixed γ | 2.14 (1.67–2.73) | 13/3 fixed |
| 14 bins, free γ | 6.33 (3.46–10.79) | 3.25 (2.65–3.89) |

As a resolution check, an independent NumPy calculation halved both grid spacings to 0.0025 in log₁₀ A and 0.01 in free γ. The changes to the 5th, 50th and 95th percentiles across the three fits were below 0.0012 in units of 10⁻¹⁵ for A and 0.00027 for γ. This measures grid sensitivity only.

The [original direct 15-year timing analysis](https://arxiv.org/abs/2306.16213) reported 2.4 (1.8–3.1) ×10⁻¹⁵ for fixed γ. This is a scale comparison across different analyses. The free-slope amplitude changes substantially because the reference frequency lies above most of the informative frequencies.

## Validation

[Tests](tests/check_pulsar_timing.cpp) compare projected likelihoods with a SciPy reference. For two orthogonal pulsars, form the raw white, intrinsic, HD and clock covariance using time-domain cosines. Whiten and calculate G with `scipy.linalg.null_space` of the transposed whitened spin design. The SciPy multivariate-normal log density of Gᵀy at covariance GᵀCG is −11.875024272548423. Permuting arrivals, shifting the common epoch and adding arbitrary spin polynomials preserve the result.

Independent Fourier injections into two distinct co-directional pulsars test the HD factor ½ against zero correlation. Across 384 trials per model the average likelihood contrast favors the injected correlation in both directions and mean reduced χ² is 1.007. The optional cache checks independently reproduce the NumPy `interp` plus SciPy `softmax` grid means −14.20453168 in log₁₀ A and 3.25633408 in γ. Missing `hd.txt` skips only these observational comparisons.
