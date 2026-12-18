# Stellar spectra and radial velocities

`astronomy::spectroscopy` measures a velocity shared by wavelength-calibrated spectral windows. Each window has its own template, sampling, mask, errors and smooth multiplicative continuum. A separate line measurement returns an equivalent width, a centroid and their propagated uncertainties. The input is extracted flux. The library assumes the wavelength solution and the reference frame are already known.

## Fit a spectrum

Use **nm** for wavelengths and **m/s** for velocities and logarithmic pixel widths. All wavelengths must use the same air or vacuum convention. Positive velocity means recession relative to the template.

```cpp
#include <astronomy/spectroscopy/velocity.hpp>
#include <array>
#include <iostream>

int main() {
  namespace sp = astronomy::spectroscopy;
  std::vector<double> wave, flux;
  for (int i = -600; i <= 600; ++i) {
    const double t = i / 16.;
    wave.push_back(500 + i*.0002);
    flux.push_back(1 - .6*std::exp(-.5*t*t));
  }
  // An intrinsic template observed at R = 100,000.
  sp::Order order{{wave, flux, 100000}, {}, 1};
  for (int i = -20; i <= 20; ++i) {
    const double lambda = 500 + .002*i;
    const double value = (1 + .004*i) * order.spectrum(lambda, 1250, 1000);
    order.pixels.push_back({lambda, value, .01, 1000});
  }
  std::array orders{std::move(order)};
  const auto fit = sp::fit_velocity(orders, {-8000,8000,500});
  std::cout << fit.velocity << '\n';
  for (auto interval : fit.intervals) std::cout << interval.low << ' ' << interval.high << '\n';
}
```

- `SpectralTemplate(wavelength_nm, flux, resolving_power)` requires finite flux and strictly increasing positive wavelengths. A zero resolving power (default) keeps the input resolution. A positive R applies **additional** Gaussian broadening with FWHM c/R on the log-wavelength axis. For Gaussian input and target resolutions use 1/R² = 1/Rtarget² − 1/Rinput² when the difference is positive. For a matched empirical template omit this extra blur.
- `Pixel{wavelength_nm, flux, sigma, width, masked}` gives the centre, observed flux, independent standard error, and full width c Δln λ of a symmetric top-hat pixel. Width defaults to zero for a point sample, useful on already extracted and rebinned spectra. Set `masked = true` to exclude a bad or telluric pixel at every trial. Remaining wavelengths must increase. Use a separate window on each side of a template gap.
- `Order{template, pixels, degree}` supports multiplicative Chebyshev polynomials of degree 0–6. Each window fits its own coefficients. `fit.orders[j]` gives these coefficients, the model at active pixels in input order and the contribution to χ². The continuum coordinate runs from −1 to +1 between the first and last active log wavelengths.
- `Search{low, high, step, delta_chi2, tolerance}` specifies inclusive velocity bounds, maximum initial spacing, likelihood threshold and velocity refinement tolerance. The defaults for the last two are 1 and 0.0001 m/s respectively. Inspect `fit.grid` and repeat at smaller spacing to check for unresolved aliases. With one identifiable velocity and regular Gaussian errors, Δχ² = 1 or 3.84146 gives approximately 68% or 95% profile coverage. `fit.intervals` keeps disconnected components and flags bounds clipped by the search. A featureless profile or rank-deficient continuum raises an exception.

## Forward model

With x = c ln(λ/λref), the longitudinal special-relativistic Doppler shift translates the template by c atanh(v/c). This defines a spectroscopic velocity convention. Applying a physical observatory correction requires a barycentric redshift model such as [Wright and Eastman](https://arxiv.org/abs/1409.4774). A measured shift also contains instrumental drift, stellar activity, convective and gravitational shifts. A stellar orbit requires epoch and zero-point information in addition to the velocity measurements.

The Gaussian convolution evaluates the input cubic spline out to seven standard deviations using a symmetric, normalized grid with spacing no larger than σ/8 or half the minimum knot spacing. It discards both edge margins and interpolates the resulting samples. Sampling must resolve the intrinsic lines and the broadened spectrum. The radius is capped at 100,000 quadrature steps per side to reject pathological sampling.

Pixel averaging splits each shifted interval at the spline knots. Two-point Gaussian quadrature integrates each cubic exactly up to roundoff. Combining these local averages by their widths avoids cancellation between large cumulative integrals. Constant templates retain their exact flux so numerical noise cannot mimic a velocity signal. Keep enough padding for broadening, every velocity in the search and the pixel edges. Missing support raises an exception so the likelihood always compares the same data.

Following the least-squares template idea in [SERVAL](https://arxiv.org/abs/1710.10114), the model for a pixel is its shifted template average times the local continuum. At each velocity Calx column-pivoted QR profiles out the linear continuum parameters. This avoids forming normal equations. The residual sums of squares for the windows add. Calx Brent minimization refines resolved extrema, then bracketed roots locate the profile threshold crossings. `fit.dof` counts active pixels less the total continuum coefficient count and one velocity. A multimodal likelihood or a boundary solution can invalidate nominal one-parameter coverage.

For isolated features, `measure_line` accepts sorted, nonoverlapping `NormalizedBin{left_nm, right_nm, flux, sigma}` entries. It integrates the piecewise constant continuum deficit 1 − flux over supplied bins. Absorption gives positive equivalent width. The centroid is its signed first moment divided by that width, with independent flux errors propagated to first order. Zero net area is rejected. Near cancellation or uncertain continuum makes the centroid and its linearized error unreliable.

## What the checks establish

[check_spectroscopy.cpp](tests/check_spectroscopy.cpp) constructs an eight-line intrinsic template. Independent injections use the relativistic wavelength ratio, Gaussian variance addition and differences of normal CDFs over detector pixels. A GCC run gave maximum flux discrepancy 3.91 × 10⁻⁸ across both resolutions. The test also fits a periodic line pattern with three distinct likelihood components, checks an optimum close to a search edge and exercises invalid sampling and unidentifiable spectra.

Each row below used 512 independent velocity and Gaussian noise draws with nonuniform pixels, a fixed three-pixel mask, varying known errors and a quadratic continuum. The input velocity is uniform between −4.5 and +4.5 km/s. The search spans ±10 km/s with a maximum initial interval of 1 km/s.

| Resolving power | Nominal continuum S/N | In nominal 95% profile set | Standardized error RMS |
|---:|---:|---:|---:|
| 42,000 | 50 | 469/512 | 1.044 |
| 42,000 | 200 | 484/512 | 1.004 |
| 115,000 | 50 | 492/512 | 0.969 |
| 115,000 | 200 | 498/512 | 0.985 |

The first row was low. Running the check executable with `--extended` enlarges that experiment to 8,192 trials, including its original 512. It covered 7,767/8,192 (94.8%), with standardized RMS 0.998. Standardization uses the full estimated interval width divided by 3.91993 as the local standard deviation. These are controlled conditional tests with a fixed template and prescribed independent noise.

## HD 189733 in public HARPS spectra

Based on data obtained from the ESO Science Archive Facility with DOI [10.18727/archive/33](https://doi.org/10.18727/archive/33). Observations were collected at the European Southern Observatory under ESO programme 072.C-0488(E). The adapted numerical data in [harps.txt](tests/fixtures/harps.txt) are © ESO, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See the [ESO data policy](https://archive.eso.org/cms/eso-data-access-policy.html) and [description of HARPS products](https://support.eso.org/en-US/kb/articles/harps-how-to-get-the-pipeline-generated-files-ccf-s1d-e2ds-bis-int-guide).

The [generator](tests/fixtures/make_harps.py) verifies six archive products by SHA-256 and derives two barycentric windows, 500–503 nm and 510–513 nm, in 0.001 nm steps with upper endpoints excluded. Each end has twelve extra template pixels. The fixture gives the three pipeline velocities, two independently fitted SciPy velocities, then window fluxes rounded to the nearest ADU with columns for September, August and July 2006. Regeneration uses Python, NumPy, SciPy and Astropy. The C++ checks run offline.

| UTC date | Spectrum, ESO ID | Associated DRS 3.5 archive, ESO ID |
|---|---|---|
| 2006-09-08 | ADP.2014-09-16T11:03:33.383 | ADP.2014-09-16T11:06:48.363 |
| 2006-08-04 | ADP.2014-09-16T11:03:32.817 | ADP.2014-09-16T11:05:49.427 |
| 2006-07-30 | ADP.2014-09-16T11:04:09.487 | ADP.2014-09-16T11:06:25.280 |

The September spectrum is the template. Each comparison uses 6,000 active pixels with separate quadratic continua. Both implementations normalize each observed window by the median of its 3,024 padded samples, averaging the two middle values. The recorded ERR arrays are empty of finite values. The test gives equal weight to each normalized pixel and compares **point estimates only**. A SciPy spline and NumPy SVD fit on the same samples agreed within 0.002 m/s. The independent pipeline reference uses the full HARPS K5-mask CCF header `ESO DRS CCF RVC`.

| Observation relative to September | Two-window fit (m/s) | HARPS CCF difference (m/s) |
|---|---:|---:|
| August | −165.51 | −158.57 |
| July | +78.29 | +75.10 |

These are observations around planet transits, when the line shapes can vary. [Langeveld et al.](https://academic.oup.com/mnras/article/502/3/4392/6102527) describe the observing runs. A noisy reference, rebinned and correlated pixels, different wavelength weighting, and line-shape variability limit the comparison. No absolute velocity, planet detection or real-data coverage follows from these two differences.

## Further methods and limits

The library conditions on a fixed spectrum and known noise. [Silva et al.](https://arxiv.org/abs/2205.00067) consider template uncertainties in semi-Bayesian RV extraction. [StellarSpectraObservationFitting](https://doi.org/10.3847/1538-3881/aea69e) learns time-variable stellar and telluric structure with a wavelength-dependent line-spread function. [AESTRA II](https://arxiv.org/abs/2606.13574) tests generative separation of stellar variability and Doppler shifts on solar data. Those capabilities, stellar atmosphere synthesis, abundance inference, extraction from two-dimensional detector images, wavelength calibration and activity-aware orbital fits remain outside this fixed-template model.
