# From detector counts to a sky position

[`imaging.hpp`](include/astronomy/astrometry/imaging.hpp) and [`association.hpp`](include/astronomy/astrometry/association.hpp) accept a raw detector array, independent master calibrations and a candidate field. File decoding, overscan estimation and the construction of master frames happen upstream. Pixel centres are integers, x varies fastest and row numbers increase with y.

## Reduction

For gain $g$ in electrons per ADU, exposure $t$ in seconds, bias $b$ in ADU, dark rate $d$ in electrons per second and normalized flat $f$, each corrected pixel is $s=[g(a-b)-td]/f$. A valid pixel contributes the following working variance when its expected corrected signal is $m$.

$$
V(m)=\frac{r^2+td+g^2 V_b+t^2 V_d}{f^2}
       +\frac{\max(m,0)}{f}+\frac{m^2V_f}{f^2}.
$$

The read-noise RMS $r$ is positive. A masked or saturated pixel, missing datum or invalid flat has zero statistical weight. A negative measured value is retained. The flat term follows first-order propagation. The variance assumes independent calibrations and ignores interpixel covariance, as can arise after resampling. See [CCD reduction](https://docs.astropy.org/projects/ccdproc/en/stable/reduction_toolbox.html) and [flat corrections](https://www.astropy.org/ccd-reduction-and-photometry-guide/notebooks/05-01-about-flat-corrections.html).

## Measurement

A locally sky-subtracted Gaussian filter finds candidate peaks. Its noise is computed using the per-pixel variances. For each peak, integrate a circular Gaussian of specified width over the pixels and fit a flux, two coordinates and a sloping background. Reweight using the predicted intensity. The returned covariance is the inverse weighted information at the fitted solution. Flux is integrated over the entire model, including the missing pixels. The fit and a reduced χ² cut reject sharp hits and poor shape matches. There is no automatic deblending, variable PSF, saturated-source reconstruction or edge correction. A wrong PSF or crowded field can bias the formal errors. Compare the empirical approach of [Anderson and King](https://doi.org/10.1086/316632).

## Association

The user supplies a candidate sky field and approximate tangent point. As in [Groth's pattern matching](https://ntrs.nasa.gov/citations/19860052962), triangle side ratios remove shift, scale and rotation. All six vertex orderings allow reflection and nearly equal sides. The final assignment maximizes the number of inliers and then minimizes total squared separation. Dummy columns absorb unmatched stars. Refit the affine plate with errors from both catalogues until its assignment stabilizes. An effective scale over the whole matched set converts the mean of the two centroid variances to angular variance. The approximation is isotropic. Strong shear, distortion and correlated catalogue errors need a different fit.

The algorithm assumes modest departures from similarity and enough bright stars in common among the first `seed_count` entries of each list. A symmetric field with indistinguishable solutions is rejected. Its ambiguity threshold compares the two best distinct assignments at maximum cardinality within 1% of the allowed match radius in RMS. This is a diagnostic, with no global false-match probability. For survey mosaics, partition the sky before constructing the candidate lists.

```cpp
#include <astronomy/astrometry/association.hpp>
namespace aa = astronomy::astrometry;

aa::Identification reduce(const aa::Exposure& image, aa::Direction centre,
                          std::span<const aa::Reference> catalogue) {
  const auto detections = aa::find_sources(image, {1.13, 6, 3, 5});
  return aa::identify(centre, detections, catalogue, {5e-6, 0.03, 5, 16});
}
```

The [blind recovery check](tests/check_imaging.cpp) uses subpixel injections integrated by independent midpoint sums, Poisson counts, read noise and a variable flat. It withholds a source, adds empty catalogue entries and checks the field across the right ascension wrap. At 350, 700, 1,500 and 5,000 electrons the run recovered 100 of 100 isolated sources per bin. The coordinate intervals contained the injected x coordinate in 95, 96, 96 and 98 trials respectively. Thirty blank exposures gave zero detections at this setting. These are finite trials with a known optical width. They leave true crowded-field completeness open.
