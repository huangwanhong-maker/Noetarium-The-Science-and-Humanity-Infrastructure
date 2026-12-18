# Optical and radar Earth observation

The C++20 target `geography::remote_sensing` covers both optical imagery and [synthetic aperture radar](sar.md). Include `<geography/remote_sensing/remote_sensing.hpp>` or individual headers. The library uses Calx linear algebra, special functions and quadrature.

- Use the [radar guide](sar.md) for multiplicative speckle, change in calibrated power, polarimetry, repeat-pass phase and complex covariance tests. It includes a paired Sentinel-1 example around Búzi, Mozambique.
- The optical workflow below covers spectral indicators, temporal composites, seasonal anomalies and a Sentinel-2 example over Melbourne. The [area estimation](#4-estimate-reference-adjusted-area) step applies to classified maps from either sensor.

A useful resilience question is how much vegetated area might have been lost, where cloud and shadow hide the answer, and where to send an independent survey. These are three different quantities. A clear-pixel area summary bounds the spatial support of a threshold. A temporal monitor can prioritize inspection. Reference labels from a probability sample support estimates for the target population. The [World Bank's *Quality Unknown*](https://documents1.worldbank.org/curated/en/537481566459193718/pdf/Quality-Unknown-The-Invisible-Water-Crisis.pdf#page=25) also discusses the role of remote sensing in water monitoring. Optical reflectance alone cannot establish potability, pollutant concentrations, ecological condition or a causal mechanism.

## Example

```cpp
#include <geography/remote_sensing/remote_sensing.hpp>
#include <array>
#include <cmath>
#include <iostream>

int main() {
  namespace rs = geography::remote_sensing;
  // Three HLS v2 dates on the same footprint, including one cloudy observation.
  std::array stack{
      rs::hls({300, 1000, 2000, 5000, 3000, 1000}, 0),
      rs::hls({3800, 3700, 3900, 4000, 3600, 2000}, 2),
      rs::hls({330, 900, 1900, 5100, 2800, 1100}, 0)};
  if (auto x = rs::composite(stack); x && x->converged) {
    const auto observed = rs::indices(stack[x->medoid_index]);
    const auto typical = rs::indices(rs::Pixel{x->geomedian});
    std::cout << x->clear_count << " clear, observed NDVI " << observed.ndvi
              << ", geometric median NDVI " << typical.ndvi << '\n';
  }

  // A different operation across four disjoint footprints in hectares.
  std::array values{0.25, rs::missing, 0.75, 0.50};
  std::array area{1., 4., 3., 2.};
  const auto s = rs::summarize_area(values, area, 0.50);
  std::cout << s.coverage << " observed, above 0.50 on "
            << s.above_area_lower << " to " << s.above_area_upper << " ha\n";

  // Two mapped classes, plus an independently surveyed unmapped stratum.
  std::array rows{rs::Stratum{100, {9, 1}}, rs::Stratum{20, {2, 3}}};
  const auto a = rs::estimate_area(rows, 0.25, rs::Stratum{4, {1, 3}});
  std::cout << a.adjusted_area[1] << " ha, SE " << a.standard_error[1] << " ha\n";
}
```

The two valid dates are tied for medoid. The earliest input wins and is also one permissible geometric median. The four-cell area has 60% coverage and 3–7 ha above the strict threshold. In the survey example the raw second class occupies 5 ha of 30 mapped hectares. Its reference-adjusted area is 6.25 ha across all 31 ha with standard error about 2.60 ha. These examples illustrate the arithmetic with synthetic inputs. Thresholds and sample sizes require local justification.

## 1. Calibrate and screen a common footprint

`optical.hpp` expects one co-registered six-band footprint per call, ordered **blue, green, red, narrow NIR, SWIR-1, SWIR-2**. It consumes surface reflectance products. Atmospheric correction, projection, terrain correction, bandpass matching, resampling and spatial cloud buffering are upstream operations. Aggregate finer footprints before taking ratios. Use categorical rules for QA and propagate missing subpixels. Combining raw products from different sensors requires an explicit harmonization strategy.

| Function | Packed inputs in order | Conversion and screen |
|---|---|---|
| `landsat89(dn, qa_pixel, qa_radsat, sr_qa_aerosol)` | Landsat 8/9 Collection 2 Level 2, SR_B2 through SR_B7, uint16 | `0.0000275 DN − 0.2`, valid DN 7273–43636. Reject fill, dilation, high cirrus, medium or high cloud, shadow, snow, reserved confidence codes, saturation of any selected band and terrain occlusion. Optional aerosol QA screens fill and high aerosol. |
| `sentinel2(dn, scl, boa_add_offset_dn, quantification)` | Sentinel-2 L2A, B02 B03 B04 B8A B11 B12, uint16 | `(DN + offset[i]) / quantification`, default divisor 10000. Require an explicit six-element offset in DN, often −1000 in native products from baseline 04.00 or zeros for pre-shifted imagery. DN 0 is fill under this contract. Accept only SCL 4, 5, 6. |
| `hls(dn, fmask)` | NASA HLS v2.0 L30 B02–B07 or S30 B02 B03 B04 B8A B11 B12, int16 | `0.0001 DN`, −9999 fill, Fmask 255 fill. Exclude cloud, adjacency, shadow, snow and high aerosol. Bit 0 is reserved. |
| `Pixel{reflectance}` | Six already screened, calibrated doubles | Caller supplies quality control. An empty `Pixel{}` is missing. |

[USGS scale and range](https://www.usgs.gov/faqs/how-do-i-use-a-scale-factor-landsat-level-2-science-products) and [QA definitions](https://www.usgs.gov/landsat-missions/landsat-collection-2-quality-assessment-bands) explain why the Landsat clear bit alone is insufficient. Verify the [Sentinel L2A metadata rule](https://sentiwiki.copernicus.eu/__attachments/1692737/OMPC.CS.DQR.002.12-2025-Sentinel-2-MSI-L2A-DQR-January2026.pdf?inst-v=48f4e5b4-21dc-4a3c-b262-15dde094f6bd#page=10) against the provider's [harmonization and SCL convention](https://developers.google.com/earth-engine/datasets/catalog/COPERNICUS_S2_SR_HARMONIZED). Some catalogs have already removed the offset, for example items with `earthsearch:boa_offset_applied`. Applying it twice biases ratios. For 30 m multisensor analysis, [NASA's HLS product tables](https://hls.gsfc.nasa.gov/data-products/) and the [v2.0 dataset paper](https://www.sciencedirect.com/science/article/pii/S0034425725001270) document reflectances and sensor adjustments.

The default policy targets conservative vegetation, moisture and open water screening. `Pixel::clear()` requires all six bands finite in [0,1] and no exclusion flags. `has(Mask::shadow)` and similar queries retain overlapping reasons. A `water_hint` from QA is allowed through. Stored numbers for flagged pixels are diagnostic only. Excluding negative or high reflectance can bias dark-water and bright-surface work. Review the exclusion map and counts. Unknown SCL codes or invalid calibration parameters throw `std::invalid_argument`.

For `D(a,b) = (a−b)/(a+b)`, `indices(pixel)` returns the following. Ratios are computed after applying offsets. Masked pixels yield all NaNs. A nonpositive denominator or one no larger than the supplied floor (default 10⁻⁶) yields NaN for that index. Values remain unclipped.

| Field | Formula | Interpretation |
|---|---|---|
| `ndvi` | D(NIR, red) | Greenness, sensitive to canopy density and soil |
| `evi` | 2.5 (NIR−red) / (1+NIR+6 red−7.5 blue) | [Enhanced vegetation index](https://www.usgs.gov/landsat-missions/landsat-enhanced-vegetation-index), sensitive to blue-band quality |
| `ndmi` | D(NIR, SWIR-1) | [Vegetation moisture contrast](https://www.usgs.gov/landsat-missions/landsat-normalized-difference-moisture-index) |
| `nbr` | D(NIR, SWIR-2) | [Burn ratio](https://www.usgs.gov/landsat-missions/landsat-normalized-burn-ratio), often compared before and after disturbance |
| `ndwi` | D(green, NIR) | Open water contrast, McFeeters convention |
| `mndwi` | D(green, SWIR-1) | [Xu's modified water index](https://doi.org/10.1080/01431160600589179), useful for urban settings |

`summarize_area(values, area, threshold)` accepts positive areas for disjoint cells, including partially covered footprints. Use equal-area or geodesic areas where appropriate. The mean uses valid area alone. Exceedance bounds assign all missing area first below or equal to the threshold and then above it. This deals only with missingness. Calibration error, misclassification and seasonal bias can remain.

## 2. Composite within a comparable temporal window

`composite.hpp` minimizes the sum of six-dimensional Euclidean distances over clear spectra. The **medoid** minimizes over the observed vectors and retains a source date via the original span index. The **geometric median** minimizes over continuous spectra. Taking each band's median separately can splice different acquisition conditions together. The [Digital Earth Australia composite](https://knowledge.dea.ga.gov.au/data/product/dea-geometric-median-and-median-absolute-deviation-landsat/) illustrates joint spectral summaries.

The [modified Weiszfeld method](https://pubmed.ncbi.nlm.nih.gov/10677477/) starts at the medoid. For a candidate `y`, sum unit vectors toward noncoincident observations to obtain `G`. If `m` vectors coincide with `y`, the minimum subgradient norm for mean distance is `max(0, ‖G‖−m) / n`. Stop at the requested stationarity tolerance. Otherwise move by `(1−m/‖G‖) G / Σᵢ(1/‖xᵢ−y‖)` over noncoincident observations. This permits a solution exactly at a repeated spectrum.

An entirely masked stack yields `std::nullopt`. Check `converged` before using `geomedian` and `median_distance`. The latter is a robust measure of within-window spread, in reflectance units. The medoid remains valid on iteration exhaustion. Runtime is O(n² + n × iterations) per location. Use short windows, comparable observation geometry and phase, and deduplicate simultaneous overlaps. A winter-to-summer composite can erase the very event being investigated.

## 3. Learn seasonality and test later observations

`monitoring.hpp` accepts strictly increasing UTC civil dates and scalar indices. Merge same-day samples first. NaNs represent screened observations, and omitted dates are allowed. Never train on the interval being monitored.

```cpp
#include <geography/remote_sensing/remote_sensing.hpp>
#include <span>
#include <iostream>

namespace rs = geography::remote_sensing;
void inspect(std::span<const rs::Observation> historical,
             std::span<const rs::Observation> recent) {
  auto fit = rs::fit_baseline(historical, 0.02, {.harmonics = 2});
  if (auto peak = rs::annual_cycle(fit))
    std::cout << "Annual peak " << peak->peak_days << " days after origin\n";
  auto result = rs::monitor(fit, recent);
  for (auto event : result.events)
    std::cout << event.count << " persistent anomalies, peak " << event.peak_z << '\n';
}
```

1. Fit a linear trend plus one or two annual harmonic pairs. Time runs in 365.2425-day years from the first clear baseline date. The default minimum is 24 clear dates spanning 730 days with at most 90 days of circular phase left unsampled when pooled across years. Inspect each year's coverage too. Failed coverage, duplicate dates and rank deficiency reject the fit.
2. Supply a positive noise floor `σ` in index units from repeatability or validation data. The 0.02 above is illustrative. Fit the Huber loss with cutoff `1.345 σ` by iteratively reweighted pivoted QR. Reweight each residual by `min(1, cutoff / |r|)` until the maximum weight change is at most 10⁻¹⁰. Nonconvergence throws. Report the number downweighted and take `s = max(σ, 1.4826 MAD(residual))` as predictive noise.
3. For design vector `x`, coefficient covariance `C ≈ s² (XᵀWX)⁻¹` gives conditional mean error `√(xᵀ C x)` and observation SD `√(s² + xᵀ C x)`. These approximations hold the final regression weights fixed. Autocorrelation, heterogeneity, spatial multiplicity, sensor changes and uncertain seasonality can invalidate nominal significance levels. The optional annual component reports amplitude and peak phase with local delta-method errors. The peak belongs to the fundamental alone, relative to the origin, and is suppressed by default when amplitude is at most twice its error.
4. `monitor` uses a frozen fit and dates after the complete training period. Defaults require at least three same-direction innovations of magnitude ≥3 predictive SD spanning ≥14 days. In-band observations, reversals and gaps over 45 days between clear dates reset persistence. A horizon of 730 days from the last clear training date limits extrapolation. A confirmed event records first anomaly, confirmation, final anomalous date, signed peak, count and the preceding held-out in-band date if available. Coverage diagnostics include clear count and longest gap. A gap weakens timing evidence. Absence of an event during cloud cover provides little evidence of stability.

This is a univariate screening model. [Zhu and Woodcock's CCDC](https://www.sciencedirect.com/science/article/abs/pii/S0034425714000248) also addresses multispectral breakpoints, segment refitting and classification. The 2025 [DIST-ALERT study](https://www.nature.com/articles/s41467-025-64014-9) illustrates operational vegetation disturbance monitoring with harmonized repeat observations. Neither system is reproduced here. Calibrate persistence and noise against held-out seasons and field labels. Drought, rotation, harvest, view geometry and residual cloud can all produce similar signals.

## 4. Estimate reference-adjusted area

`validation.hpp` implements design-based estimation with **equal-area cells, one stratum per mapped class and independent simple random sampling without replacement within strata**. Use labels from a reference source independent of training. See [Olofsson et al. on estimating area and assessing accuracy](https://doi.org/10.1016/j.rse.2014.02.015). If unmapped cells belong to the target, supply their population and an independent sample as the optional final stratum. Omitting it restricts the estimand to the mapped population. An alert-driven convenience sample cannot support this calculation.

For stratum `h`, population `Nₕ`, sampled cells `nₕ`, reference proportions `pₕ` and area `Aₕ`, estimate the class area vector by `Σ Aₕ pₕ`. Its covariance estimate sums

```text
Aₕ² (1 − nₕ / Nₕ) [diag(pₕ) − pₕ pₕᵀ] / (nₕ − 1).
```

The finite population correction makes a census contribution zero. Every populated stratum needs at least two labels or a census. `confusion_area` uses mapped rows and reference columns. User accuracy divides the diagonal by row area and producer accuracy by column area. These and overall accuracy apply to mapped support only. Undefined denominators yield NaN. The reported class standard errors are marginal. Use full covariance for a contrast. Rare or unsampled labels can have misleadingly small estimated variance. Spatial clusters, unequal inclusion probabilities, reference-label error and changes in support require a different analysis.

## 5. Reproduce

From the repository root, the ordinary build and tests run offline.

```sh
src=domains/geography/remote_sensing
out=build/earth-next/satellite
cmake -S "$src" -B "$out/gcc" -DCMAKE_BUILD_TYPE=Release -DGEOGRAPHY_CHECKS=ON
cmake --build "$out/gcc" --target check_geography_remote_sensing
ctest --test-dir "$out/gcc" --output-on-failure -R '^check_geography_remote_sensing$'
python3 "$src/tests/reference.py"
```

The optional reference script uses NumPy and SciPy for a geometric-median gradient root, direct Huber minimization, covariance and phase checks, and exhaustive finite-population sampling. The C++ suite also covers the USGS calibration example, masking, degenerate spectra, long gaps, incomplete support, ties and missing labels.

For an optional observed-data comparison, install NumPy and run the following with network access on the first run.

```sh
python3 "$src/tests/validate_scene.py" "$out/gcc/check_geography_remote_sensing" \
  --cache "$out" --output "$out/melbourne.csv"
```

The script uses the repository's [STAC client](../../../data/acquisition/stac.py) and [GeoTIFF range reader](../../../data/formats/tiff.py) for [Earth Search item S2A_55HCU_20200316_0_L2A](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A), acquired 16 March 2020 over Melbourne. It checks baseline 02.14 and zero offset, requests B02/B03/B04/B8A/B11/B12 plus SCL, propagates fill and averages 2×2 visible subpixels rounded to the nearest DN. Each resulting footprint is 20 m on the EPSG:32755 grid. The 2.56 km square spans easting 320600–323160 m and northing 5810200–5812760 m. A separate NumPy calculation checks every C++ mask and index, including NaNs.

The observed run returned 13,331 clear cells of 16,384 with mean clear-cell NDVI 0.439496539. This checks implementation agreement on measured imagery. Local ground truth and evidence of temporal change would require separate observations. The optional CSV contains grid centres in metres, SCL, six calibrated bands including flagged cells, clear status and screened indices. Row order starts at the northwest corner and proceeds eastward. Keep downloaded windows and tables under the ignored build directory.

**Contains modified Copernicus Sentinel data (2020).** See the [Copernicus Data Space attribution guidance](https://forum.dataspace.copernicus.eu/t/use-of-images-in-media/336).
