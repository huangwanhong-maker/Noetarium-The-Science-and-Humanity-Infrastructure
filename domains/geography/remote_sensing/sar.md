# Synthetic aperture radar

A dark patch in a radar image can indicate calm open water, shadow or a smooth land surface. This module measures change in calibrated radar returns, tracks missing support and quantifies the evidence under explicit speckle models. It also supports phase-sensitive measurements when the original complex samples are available.

Use `geography::remote_sensing` from C++20 and the namespace `geography::remote_sensing::sar`. The [umbrella header](include/geography/remote_sensing/remote_sensing.hpp) exports both paths.

| Available data | Operations |
|---|---|
| Positive, calibrated linear intensity | [`sar_intensity.hpp`](include/geography/remote_sensing/sar_intensity.hpp) for speckle filtering, change intervals, darkening tests and multiple comparisons |
| Complex samples with two co-registered channels | [`sar_covariance.hpp`](include/geography/remote_sensing/sar_covariance.hpp) for dual-polarization metrics, covariance change or repeat-pass interferometry |

[Sentinel-1 SLC products](https://documentation.dataspace.copernicus.eu/Data/Sentinel1.html) preserve complex samples. Detected ground-range imagery has lost phase. Two intensity bands cannot recover a complex cross term. This distinction matters even if the data use the same polarization labels and the same pixel spacing.

## A first comparison

```cpp
#include <geography/remote_sensing/sar_intensity.hpp>
#include <array>
#include <iostream>

int main() {
  namespace sar = geography::remote_sensing::sar;
  sar::IntensityTest test(4.4, 7.); // Equivalent looks in each observation.
  auto change = test.compare(.12, .012);
  std::cout << change.delta_db << " dB, 95% interval "
            << change.lower_db << " to " << change.upper_db << '\n';

  std::array before{.1, .2, sar::missing, .1, .05, .13, .2, .1};
  std::array after{.01, .014, .1, sar::missing, .012, .012, .3, .4};
  // Two rows of four pixels, disjoint 2 by 2 blocks.
  const auto cells = sar::screen_darkening(before, after, 4, 2, test, {-14, -17, 6});
  for (const auto& cell : cells) {
    std::cout << cell.paired << " paired pixels";
    if (cell.evidence) std::cout << ", adjusted p " << cell.adjusted;
    std::cout << '\n';
  }
}
```

The observed decrease is 10 dB. Under the model, the 95% interval for the signed change is about −15.86 to −4.92 dB. The first block has those same means. Evidence that its return dropped is strong, but evidence that its second mean crossed below −17 dB is weaker. The joint p-value is 0.134 and the Holm-adjusted p-value is 0.267. The second block has two paired observations out of four and remains unclassified. The thresholds and look counts in this example illustrate the arithmetic.

## 1. Radiometry, support and speckle

Operate on linear power. `decibels(x)` computes $10\log_{10}x$ and `linear_power(dB)` inverts this transformation. Average power before converting to dB. Keep noise removal, radiometric calibration, geocoding, terrain flattening and image registration upstream. Match acquisition mode, track, look direction, incidence range, polarization and reference area. Match tides and seasonal phase or model them explicitly.

The [Digital Earth Africa Sentinel-1 RTC product](https://docs.digitalearthafrica.org/en/latest/data_specs/Sentinel-1_specs.html) supplies terrain-corrected linear $\gamma^0$ intensity per polarization. `africa_rtc(power, mask)` accepts mask 1 and positive finite values, including bright returns above one. Mask 0 denotes no data and mask 2 flags radar shadow or its vicinity. Both, along with invalid powers, map to NaN. Unknown codes raise an exception. Other providers need their own scale and quality rules. Avoid applying an extra incidence cosine to terrain-corrected data. [Small's terrain-flattening method](https://doi.org/10.1109/TGRS.2011.2120616) accounts for local illuminated area.

For fully developed speckle and a homogeneous mean $\mu$, model the observed intensity as

$$
Y=\mu N,\qquad N\sim\operatorname{Gamma}(L,\text{scale}=1/L).
$$

Here $L$ is the equivalent number of looks (ENL). Independent squared magnitudes of zero-mean circular complex Gaussian samples give the integer-look model. Correlated samples and resampling often motivate an effective noninteger shape. Its accuracy requires validation. `statistics` skips NaNs and returns the total, valid count, arithmetic mean, sample variance and moment estimate $\bar Y^2/s_Y^2$. A missing mean or variance and an undefined ENL, including zero variance, yield NaN. Other nonpositive or nonfinite input is invalid. Estimate ENL on independent, homogeneous support processed like the target. Texture inflates variance and can depress the estimate. A count of pixels cannot by itself establish ENL.

`kuan(power, columns, radius, looks, min_valid = 2)` applies a local linear minimum mean square error filter [following Kuan et al.](https://pubmed.ncbi.nlm.nih.gov/21869255/). Let $Y=XN$ with variable underlying power $X$ independent of $N$. Then $\operatorname{Var}Y=(1+1/L)\operatorname{Var}X+(\mathbb E X)^2/L$. The estimator is

$$
\widehat X=\bar Y+K(Y-\bar Y),\qquad
K=\max\left(0,\frac{L-\bar Y^2/s_Y^2}{L+1}\right).
$$

Zero variance gives gain zero. Each result carries its local statistics, gain and value. The row-major square window includes the center and clips at image edges. Missing centers and insufficient support remain missing. Work scales with pixels times window area. Inspect small windows first. Filtering can erase narrow channels and mix land and water. Inference below assumes the unfiltered observation law. Do not reuse raw ENL on a filtered field.

## 2. Change in mean power

With independent observations $Y_1,Y_2$ on matched support, the pivot

$$
\frac{Y_2/Y_1}{\mu_2/\mu_1}\sim F(2L_2,2L_1)
$$

gives exact model-based inference for known shapes. See the [Sentinel-1 ratio tutorial](https://developers.google.com/earth-engine/tutorials/community/detecting-changes-in-sentinel-1-imagery-pt-2). `IntensityTest(before_looks, after_looks, confidence = .95)` caches equal-tail F quantiles found by bisection in log space with the Calx incomplete beta function. Shapes from 1 to 10,000 are supported. `compare(before, after)` gives the signed decibel difference and its interval by subtracting the upper and lower F quantiles in dB. The lower and upper tails at a true ratio of one test decrease and increase, respectively. The two-sided p-value doubles the smaller tail, capped at one. Very small tails can underflow to zero.

`darkening(before, after, {before_min_db, after_max_db, min_drop_db})` asks for three conditions on the **true means**. Write $B$ and $D$ for the linear thresholds, $B>D$, and $d>0$ for the required drop in dB.

| Required condition | One-sided p-value at its null boundary |
|---|---|
| Bright baseline $\mu_1>B$ | Upper regularized gamma $Q(L_1,L_1Y_1/B)$ |
| Dark second date $\mu_2<D$ | Lower regularized gamma $P(L_2,L_2Y_2/D)$ |
| Loss $\mu_2/\mu_1<10^{-d/10}$ | Lower F tail at $(Y_2/Y_1)10^{d/10}$ |

Take the **maximum** of these p-values. If any condition fails, the joint null is true and rejection requires rejection of at least one true null. This intersection-union argument allows dependence among the three statistics. A small value is evidence of the specified transition under the observation model. It does not give a probability that a flood occurred.

`screen_darkening(before, after, columns, side, test, thresholds, method)` processes aligned row-major grids of the same size. Dimensions must divide into disjoint square blocks. Each block records both dates' statistics and the number of paired pixels. Only blocks complete on both dates get `change`, `evidence` and an adjusted p-value. Supply ENL for an entire block, accounting for correlation and multilooking upstream. A heterogeneous block may violate the gamma model even if its mean is easy to compute.

`adjust(p, method)` corrects a predeclared family and preserves order. Missing tests contribute to the planned family size as unrejectable tests and retain NaN output. Compare adjusted p-values with the desired level.

| `Correction` | Control with valid marginal p-values |
|---|---|
| `holm` (default) | [Step-down family-wise error](https://support.sas.com/documentation/cdl/en/statug/65328/HTML/default/statug_multtest_details11.htm) under arbitrary dependence |
| `benjamini_hochberg` | False discovery rate under independence or appropriate positive dependence |
| `benjamini_yekutieli` | False discovery rate under arbitrary dependence, with a harmonic penalty |

The [SciPy documentation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.false_discovery_control.html) describes both FDR procedures. Choosing thresholds after seeing the map, omitting low-contrast blocks from the family, or trying many dates and reporting the most favorable result can invalidate these controls. Dependence **between** neighboring tests is distinct from temporal dependence **within** a pair. A spatial correction cannot repair invalid single-pair probabilities.

## 3. Complex samples

```cpp
#include <geography/remote_sensing/sar_covariance.hpp>
#include <array>
#include <iostream>

int main() {
  namespace sar = geography::remote_sensing::sar;
  std::array<sar::Pair,4> dual{{
    {{1,2}, {2,-.5}}, {{0,.5}, {-1,-1}},
    {{-.4,1}, {0,1.8}}, {{0,-.7}, .4}
  }};
  auto first = sar::multilook(dual);
  auto pol = sar::polarimetry(first);
  std::cout << pol.entropy_bits << " bits, DpRVI " << pol.dprvi << '\n';
  sar::Covariance second{.5, 3., {-.2,-.1}};
  auto result = sar::compare_covariance(first, second, 4.);
  std::cout << "equal-covariance p " << result.p_equal << '\n';

  // A separate covariance from two co-registered passes in one polarization.
  auto pair = sar::interferogram({1., 1., {0., .9}}, 16.);
  std::cout << "coherence " << pair.coherence << ", phase " << pair.phase << " rad\n";
}
```

These synthetic dual-polarization data give entropy about 0.6944 bits and DpRVI 0.4903. The equal-covariance p-value is about 0.382. The separate repeat-pass pair has phase $\pi/2$.

Given paired complex samples $z_i=(u_i,v_i)^\top$, `multilook` computes $C=\sum_i z_i z_i^*/n$ with a known zero mean. Each input must already be screened and finite. `Covariance{first, second, cross}` stores $C_{11}, C_{22}, C_{12}$, so the cross term uses $u_i\overline{v_i}$. Both channels must share support. The constructor is a plain aggregate. Subsequent routines check physical admissibility before interpreting the matrix.

### Dual polarization

Pair two complex polarizations such as VV and VH in one acquisition. `polarimetry` returns the span $S=\mathrm{tr}(C)>0$, ordered eigenvalues $\lambda_1\ge\lambda_2$, degree of polarization $m=(\lambda_1-\lambda_2)/S$, and entropy $-\sum_i p_i\log_2 p_i$ with $p_i=\lambda_i/S$. [Mandal et al.'s dual-polarimetric radar vegetation index](https://www.sciencedirect.com/science/article/abs/pii/S0034425720303242) gives $\mathrm{DpRVI}=1-mp_1$. It is sensitive to the scattering mixture. A single rank-one sample yields zero regardless of the target. Use enough independent looks for the covariance estimate and validate any link to vegetation locally.

### Repeat-pass phase

Pair a fixed polarization across passes. After precise registration and removal of deterministic phase ramps, `interferogram(C, looks)` gives

$$
\rho=|C_{12}|/\sqrt{C_{11}C_{22}},\qquad \phi=\arg C_{12}.
$$

Both diagonal powers must be positive and $L>1$. With zero population coherence and independent circular Gaussian looks, $\rho^2\sim\mathrm{Beta}(1,L-1)$. Conditioning on the first sample vector and using rotational invariance reduces the squared correlation to one exponential power divided by the sum of $L$ such powers. Thus `p_uncorrelated` is $(1-\rho^2)^{L-1}$. Noninteger effective looks are a model approximation. Magnitude is biased upward at small sample sizes.

The large-sample phase error estimate `phase_sd` is $\sqrt{(1-\rho^2)/(2L\rho^2)}$ radians. Zero coherence yields missing phase and error. At low coherence the phase wraps and the Gaussian approximation deteriorates. See [ESA's treatment of phase statistics](https://eo4society.esa.int/wp-content/uploads/2021/04/2021_PolInSAR_IHajnsek_theory.pdf#page=33).

Under the convention $z\propto\exp(-4\pi\mathrm i R/\lambda)$, `range_change(residual_phase, wavelength)` computes $\lambda\Delta\phi/(4\pi)$, positive away from the radar. A full fringe at wavelength 0.056 m is 0.028 m. This conversion requires an independently unwrapped, referenced phase residual corrected for terrain, orbital and atmospheric terms. The wrapped output alone leaves an integer ambiguity. A single line of sight cannot determine vertical motion without additional constraints. See the [Alaska Satellite Facility deformation workflow](https://asf.alaska.edu/wp-content/uploads/2020/11/deformationRecipe_V1.8.pdf).

## 4. Equal-look complex covariance test

`compare_covariance(A, B, looks)` compares two independent positive-definite $2\times2$ complex covariance estimates, typically from the same two polarizations measured at different dates. It assumes equal known $L\ge2$ and a complex Wishart law on homogeneous support. Both dates must use the same calibration and channel basis. The [complex Wishart likelihood ratio](https://www2.imm.dtu.dk/pubdb/pubs/1219-full.html) is invariant under any common nonsingular channel transformation. Set

$$
R=\frac{\det A\,\det B}{\det((A+B)/2)^2},\qquad
-2\log\Lambda=-2L\log R.
$$

The returned `deviance` is nonnegative. For this particular size and equal looks, `p_equal` uses a finite-sample null integral. The following derivation also gives a way to reproduce the calculation.

1. Under the null, normalize $A$ by congruence with $(A+B)^{-1/2}$ to obtain $J$. Its [complex matrix beta distribution](https://link.springer.com/chapter/10.1007/978-3-030-95864-0_5) has parameters $(L,L)$ and $R=16\det J\det(I-J)$.
2. Multiplying its density by $R^s$ increases both parameters by $s$. For the complex matrix beta constant $B_2(a,b)=\Gamma_2(a)\Gamma_2(b)/\Gamma_2(a+b)$, with $\Gamma_2(a)=\pi\Gamma(a)\Gamma(a-1)$, this gives $\mathbb E R^s=16^s B_2(L+s,L+s)/B_2(L,L)$.
3. The gamma duplication identity factors these moments into those of independent $X\sim\mathrm{Beta}(L-1,1/2)$ and $Y\sim\mathrm{Beta}(L-1,3/2)$. The moments determine a distribution on $[0,1]$, so $R$ and $XY$ have the same law.
4. Evaluate $\Pr(XY\le r)$ by conditioning on $X$. Below $r$ the event is certain. Above $r$ it has probability $I_{r/X}(L-1,3/2)$. The substitution $X=\exp(-s^2)$ removes the endpoint singularity for adaptive Gauss–Kronrod integration. Near $r=1$ compute the complement to protect precision.

The test detects covariance changes, including changes invisible in marginal powers. It cannot identify a unique physical cause. Singular or numerically unresolved covariances are rejected. Regularization changes the sampling law and would need separate calibration. Estimated ENL, dependence between passes and mixtures of scattering mechanisms can alter nominal size.

## 5. Reproduce and interpret a flood-period example

From the repository root run the C++ checks offline. NumPy and SciPy are optional for the independent checks. Use SciPy 1.11 or later for `false_discovery_control`.

```sh
src=domains/geography/remote_sensing
out=build/earth-next/sar
cmake -S "$src" -B "$out/gcc" -DGEOGRAPHY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_geography_sar
ctest --test-dir "$out/gcc" --output-on-failure -R '^check_geography_sar$'
python3 "$src/tests/reference_sar.py"
python3 "$src/tests/validate_radar.py" "$out/gcc/check_geography_sar" \
  --cache "$out" --output "$out/buzi.csv"
```

[The numerical reference](tests/reference_sar.py) computes covariance eigenvalues and probability tails with NumPy and SciPy. It independently integrates the two Jacobi eigenvalues with density proportional to $(x-y)^2[x(1-x)y(1-y)]^{L-2}$ on the unit square. For the example above the probability is 0.3819085. A separate 200,000-pair circular Gaussian simulation gave 0.383095.

[The optional observed comparison](tests/validate_radar.py) needs network access on the first run. It checks the STAC metadata and reads four windows via the repository's GeoTIFF range reader. Digital Earth Africa tile S20E034 covers Búzi, Mozambique. Both Sentinel-1 VV images are ascending IW on relative orbit 174. The first is [Sentinel-1A on 13 March 2019](https://explorer.digitalearth.africa/stac/collections/s1_rtc/items/a91fa147-4410-5eb0-a886-5017ef9a4b34), the second [Sentinel-1B on 19 March](https://explorer.digitalearth.africa/stac/collections/s1_rtc/items/f12e4caa-6d29-5e87-ade1-bd4d95db2aec). [ESA documented flooding in the surrounding region](https://www.esa.int/media/floods-imaged-by-copernicus-sentinel-1) after Cyclone Idai.

The window spans 34.4096° to 34.5120° E and 19.8192° to 19.9216° S in EPSG:4326. All 16,384 disjoint 4×4 blocks were complete. The CSV gives centers, counts, before and after mean powers in dB, joint p-values and BY adjustments in row-major order from the northwest corner. The paired median change was +0.155 dB across blocks. Applying the example thresholds to the same observations with three **assumed** effective look counts gives the following sensitivity.

| Assumed ENL per block on each date | Blocks passing BY at 0.05 |
|---:|---:|
| 8 | 0 |
| 16 | 252 |
| 32 | 1,190 |

Larger assumed ENL narrows the model distribution. A fixed threshold crossing then appears stronger. Each row is a separate family. Combining their detections would need another multiplicity analysis. The independent comparison checks all block means and probabilities against SciPy. It cannot validate the assumed looks, thresholds, cross-platform comparability or flood labels.

Wind can brighten water. Flooded vegetation and buildings can produce strong double bounce. Shadow, surface smoothing, changes in soil moisture or crop management can mimic a transition. Check a longer same-geometry baseline, independent reference labels, terrain visibility and local water history. For area estimation, use geodesic or equal-area support and a [probability sample](README.md#4-estimate-reference-adjusted-area), including unobserved areas if they are in scope. A threshold count alone cannot establish inundated area, water depth or damage.

Recent alternatives include [deep learning on ten years of Sentinel-1 data](https://www.nature.com/articles/s41467-025-60973-1) and [multi-event calibration under limited reference coverage](https://iopscience.iop.org/article/10.1088/2515-7620/ae88de). Compare candidate methods on held-out events, separate open water from inundated vegetation and urban flooding, and report uncertainty by land cover and degree of reference coverage.

**Contains modified Copernicus Sentinel data (2019), processed by Digital Earth Africa.** The example aggregates and compares the calibrated [Sentinel-1 RTC product](https://docs.digitalearthafrica.org/en/latest/data_specs/Sentinel-1_specs.html). Keep downloaded data and derived tables in the ignored build tree.
