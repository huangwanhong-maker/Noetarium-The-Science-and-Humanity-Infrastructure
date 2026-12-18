# Crowded-field photometry

The C++20 target `astronomy::photometry` measures fluxes at known positions, fits overlapping sources with joint errors and searches for changes between epochs. It uses Calx linear algebra and Fourier transforms. Include [`<astronomy/photometry/photometry.hpp>`](include/astronomy/photometry/photometry.hpp) or the individual headers.

| Data and question | Method |
|---|---|
| Which calibrated pixels correspond to a source? | Existing [detector reduction and source finding](../astrometry/imaging.md) |
| A finite stamp with masked pixels and known neighbor profiles | [Generalized least squares](include/astronomy/photometry/forced.hpp) with a joint sky model |
| Repeated stamps with varying pixel response | [Empirical shape modes](include/astronomy/photometry/empirical.hpp) learned from calibration images |
| Did a source appear, fade or brighten on a crowded field? | [Proper subtraction and simultaneous differential fluxes](difference.md) |
| Which real changes would pass a search threshold? | [Blind recovery and null tests](difference.md#3-search-and-selection) |

All arrays are row-major, with x varying fastest and integer pixel centers. `Shape{width,height}` gives the grid and `shape.index({x,y})` its zero-based label. `Image` owns samples. `Pixels`, `Beam` and `Perturbation` hold spans into the caller's storage. Keep those arrays alive while using the views. The subtraction constructor copies the information it needs into its own filters.

## 1. Resolve a close pair

A fixed catalogue lets us fit all neighbors at once. The first example masks a central pixel, keeps the flux that would have fallen there in the model and measures the flux of the pair.

```cpp
#include <astronomy/photometry/photometry.hpp>
#include <array>
#include <iostream>

int main() {
  namespace ap = astronomy::photometry;
  ap::Shape shape{11, 9};
  std::array profiles{
    ap::gaussian(shape, 4.4, 4.1, 1., 1.2),
    ap::gaussian(shape, 5.3, 3.9, 1.1, 1.)
  };
  ap::Image data(shape.size()), variance(shape.size(), 4.);
  for (std::size_t i = 0; i < data.size(); ++i)
    data[i] = 150*profiles[0][i] + 80*profiles[1][i] + 13;
  variance[shape.index({5,4})] = 0;
  auto result = ap::fit_scene(shape, {data, variance}, profiles, ap::Sky::constant);
  auto sum = result.parameters.contrast(std::array{1., 1., 0.});
  std::cout << result.parameters.at(0).value << " + "
            << result.parameters.at(1).value << " = " << sum.value
            << ", standard error " << sum.error << '\n';
}
```

The noiseless example returns 150 and 80. The reported uncertainty uses the supplied variance. Neighbor amplitudes can be strongly anticorrelated, so the total can be better determined than either component. Include bright neighbors whose centers lie outside the stamp when their wings overlap it.

`gaussian(shape, x, y, sigma_x, sigma_y)` integrates a separable Gaussian over each square pixel. The profile integrates to one on the infinite plane. Cropping and masking reduce the fraction observed. The fit accepts arbitrary fixed columns, including asymmetric, empirical and source-dependent point spread functions (PSFs). Their normalization determines the meaning of the amplitudes. Signed columns can describe nuisance responses. Negative flux estimates are allowed.

### The observation model

`fit_scene(shape, pixels, profiles, sky, correlation, rank_tolerance)` fits $y=A\beta+\epsilon$ with known covariance $C$. Supply a signal and variance for every pixel in consistent units. Variance zero excludes a pixel and permits a NaN signal. All other variances must be positive and finite. When starting from [`astrometry::Exposure`](../astrometry/include/astronomy/astrometry/imaging.hpp), use the same grid, `at(x,y).signal` and a variance from `noise_squared(expected_signal)` for each valid pixel. Convert invalid pixels to zero weight. Variances based on the observed signal can correlate weights with noise.

- `Sky::none` adds no column. `Sky::constant` adds one. The default `Sky::plane` adds an intercept, x slope and y slope about $((w-1)/2,(h-1)/2)$. The returned order is profile amplitudes followed by these sky terms.
- With no correlation matrix, $C$ is diagonal. An optional pointer to a dense `Matrix` gives the full row-major pixel correlation matrix, indexed **before masking**. On retained indices require a symmetric positive-definite matrix with unit diagonal. $C_{ij}=\sqrt{v_i}\,\rho_{ij}\sqrt{v_j}$. Use this option on small stamps, for example after interpolation.
- Divide rows by their standard deviations, then solve with the lower Cholesky factor of the retained correlation matrix. Normalize the whitened columns and use column-pivoted Householder QR. Reject unsupported columns, insufficient data and rank loss with a default relative pivot tolerance of $10^{-10}$.
- Parameters minimize $(y-A\beta)^\top C^{-1}(y-A\beta)$. The full parameter covariance $(A^\top C^{-1}A)^{-1}$ comes from triangular factors. `parameters.at(k)` returns a value and standard error. `parameters.contrast(w)` estimates $w^\top\beta$ with error $\sqrt{w^\top\mathrm{Cov}(\beta)w}$, including nuisance correlations.
- `residual` contains observed minus model values in original image units with NaNs at masked positions. `chi_squared` uses whitened residuals and `dof` is the valid pixel count minus the parameter count. Known error scales are retained. When `dof` is zero, a reduced chi squared is undefined.

Errors are conditional on positions, profiles, calibration and noise model. A biased centroid, moving star or missing neighbor can imprint apparent variability. Inspect the residual image and test recovery at the relevant separations, brightness ratios and pixel phases. [Linearized field deblending](https://arxiv.org/abs/2106.08411) and its [Kepler background-star application](https://arxiv.org/abs/2310.17733) give examples with field-wide profile learning. [Joint multiband crowdsource](https://arxiv.org/abs/2604.24875) extends crowded fits across filters. These routines assume the source list and positions have already been supplied.

### One reference used many times

`differences(reference, measurements)` takes independent absolute `Estimate{value,error}` entries in common flux units. For $d_i=f_i-r$, $\mathrm{Cov}(d_i,d_j)=\delta_{ij}\sigma_i^2+\sigma_r^2$. A contrast between science epochs cancels the reference contribution. Reuse of science pixels inside the reference or exposure-dependent reference weights changes this formula. In particular, different subtraction kernels can induce different reference weights.

## 2. Learn a finite pixel response

`learn_profiles(shape, training, scales, modes, max_pixels = 1024)` takes at least two aligned, background-corrected stamps of a common object or PSF. Set a per-pixel scale, usually an independently estimated noise standard deviation shared across training images. Zero scale removes a pixel for the entire training set. Every retained pixel must be finite, and every retained stamp sum positive.

1. Divide each stamp by its retained sum to obtain $p_i$, and compute the mean $\bar p$.
2. For diagonal $D$ of retained scales, diagonalize the sample covariance of $D^{-1}(p_i-\bar p)$, accumulated with an online centered update.
3. Keep leading eigenvectors $v_k$ and return the mean followed by detector-space profiles $D v_k$. The shape directions have zero sum up to roundoff, which is removed along the mean. Their signs are conventional and repeated eigenvalues admit rotated bases.

Fit the resulting `profiles` with `fit_scene` on the same support. The first coefficient measures modeled **in-stamp** flux. Later coefficients absorb calibrated shape variation. `variances` gives retained eigenvalues and `explained_fraction` reports their share of the scaled training variance, undefined at zero total variance. Dense scatter storage is quadratic in active pixels and eigensolution is cubic. The pixel budget can be changed explicitly.

This use of principal components is related to [PSF variation models](https://arxiv.org/abs/astro-ph/0412234). Misalignment, flux normalization noise, contaminants and genuine variability can all enter the basis. Choose complexity on separate calibration and validation data. Preserve the final science sample for assessment. The formal fit covariance omits uncertainty in the learned basis.

## 3. Reproduce

The C++ checks are offline. The independent reference uses NumPy and SciPy. The Kepler comparison needs NumPy and network access for its first download.

```sh
src=domains/astronomy/photometry
out=build/earth-next/photometry
cmake -S "$src" -B "$out/gcc" -DASTRONOMY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_astronomy_photometry
ctest --test-dir "$out/gcc" -V -R '^check_astronomy_photometry$'
python3 "$src/tests/reference.py"
python3 "$src/tests/validate_kepler.py" "$out/gcc/check_astronomy_photometry" \
  --cache "$out" --output "$out/kepler8.csv"
```

[The dense reference](tests/reference.py) separately checks a masked, correlated blend with two distinct Gaussian profiles and a tilted sky. Its second experiment uses a detector-space null projection to check the [Fourier calculation](difference.md). The [C++ suite](tests/check_photometry.cpp) also covers aliasing of identical sources, shared calibration errors, null images and artificial changes.

## 4. Kepler-8, quarter 4

[The observed-data adapter](tests/validate_kepler.py) reads the NASA Kepler DR25 [target pixels](https://archive.stsci.edu/missions/kepler/target_pixel_files/0069/006922244/kplr006922244-2010078095331_lpd-targ.fits.gz) and [archived light curve](https://archive.stsci.edu/missions/kepler/lightcurves/0069/006922244/kplr006922244-2010078095331_llc.fits) of KIC 6922244 from MAST with the [repository FITS reader](../../../data/formats/fits.py). It verifies file digests, FITS checksums, timestamps and matching cadence identifiers. See the [Kepler Archive Manual](https://archive.stsci.edu/files/live/sites/mast/files/home/missions-and-data/kepler/_documents/archive_manual.pdf) for flux and mask definitions.

- Of 4,397 cadences, 3,799 had zero quality flags in both products, finite time, aperture and downloaded pixel fluxes and positive finite pixel errors. Twenty-four pixels in the 5×5 stamp were downloaded. The fit uses `FLUX` in electrons per second with diagonal variance `FLUX_ERR²`.
- Fix $T_0=2455003.433596$ BJD TDB and $P=3.52249905$ d from the [Kepler-8 b ephemeris](https://exoplanetarchive.ipac.caltech.edu/overview/Kepler-8%20b). Use cadences numbered divisible by four and farther than 0.1 d from a transit center for training. Their 901 stamps and median pixel errors define the mean and five modes. The remaining 2,898 stamps are held out.
- A separate NumPy SVD reproduces the C++ fitted fluxes, formal errors and chi squares on all held-out stamps. The median reduced chi squared was **1.214** with 18 degrees of freedom. Shape mismatch and detector or background correlations may contribute.
- Measure one local dip $1-\mathrm{median}(F_\mathrm{center})/\mathrm{median}(F_\mathrm{side})$ per event. Require at least two held-out samples within 0.025 d of center and ten in the combined side windows 0.12–0.30 d away. Across 24 events the median central dip was **0.9084%** from fitted templates and **0.9052%** from the archived `SAP_FLUX`. The corresponding sample standard deviations were 0.0150 and 0.0161 percentage points.

The two estimates share photons. The comparison tests numerical implementation and consistency with a second extraction on one target. Nearby training cadences, basis choice and the known ephemeris make this a demonstration. Estimating a transit depth with physical uncertainties would require a transit model, background and dilution checks, finite integration and time-correlated noise. Keep the two downloaded products and optional held-out CSV in the ignored build directory.

Data credit goes to NASA's Kepler mission and the Mikulski Archive for Space Telescopes at STScI. NASA's Science Mission Directorate funded Kepler.
