# Satellite columns, profile retrievals and their uncertainty

An equal amount of NO₂ near the ground and higher in the atmosphere can produce very different signals. Over a 100 km square around Athens on 20 June 2023, the same unit pulse in two pressure bands gave mean responses of **0.620 and 1.446** through the observed TROPOMI averaging kernels. These are controlled sensitivity tests. The orbit measures a column and does not determine a unique surface concentration.

Use the C++20 target `air_quality::retrieval` and namespace `air_quality::retrieval`. The headers depend on Calx linear algebra. File formats, coordinate transformations and polygon clipping stay outside the numerical routines.

| Question | Entry points |
| --- | --- |
| How much gas belongs in each satellite layer? | [`Grid`, `partial_columns`, `Overlap`](include/air_quality/retrieval/pressure.hpp) |
| What column would a satellite report for this profile? | [`Column`, `Troposphere`, `replace_amf`, `Errors`](include/air_quality/retrieval/columns.hpp) |
| Which observations contribute, and does averaging change the comparison? | [`screen`, `aggregate`](include/air_quality/retrieval/footprints.hpp) |
| How do irregular swath footprints sample a changing model atmosphere? | [`collocate`, `combine`, `ModelColumn`](include/air_quality/retrieval/collocation.hpp) |
| How much profile information did the channels supply? | [`linear`, `estimate`, `Resolution`](include/air_quality/retrieval/optimal.hpp) |

## Reproduce the Athens comparison

Run from the repository root. CTest is fully offline. Only the last two commands need Python. The independent solver reference uses NumPy and SciPy. The orbit reader uses NumPy, h5py, pyproj and Shapely 2 with `curl` for the optional download. The versions exercised here were 2.1.3, 1.15.3, 3.12.1, 3.7.2 and 2.1.2 for NumPy, SciPy, h5py, pyproj and Shapely, respectively.

```sh
work=build/earth-next/atmospheric-retrieval
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" XDG_CACHE_HOME="$PWD/$work/cache"
export PYTHONPYCACHEPREFIX="$XDG_CACHE_HOME/python" PROJ_USER_WRITABLE_DIRECTORY="$XDG_CACHE_HOME/proj"
cmake -S domains/air-quality -B "$work/gcc" -DCMAKE_BUILD_TYPE=Release -DAIR_QUALITY_CHECKS=ON
cmake --build "$work/gcc" --parallel 2
ctest --test-dir "$work/gcc" -R check_air_quality_retrieval --output-on-failure
cmake --build "$work/gcc" --target example_air_quality_tropomi
python3 domains/air-quality/retrieval/tests/reference.py "$work/gcc/check_air_quality_retrieval_optimal"
python3 domains/air-quality/retrieval/examples/tropomi.py "$work/member.nc" "$work/gcc/example_air_quality_tropomi" --fetch
```

[KNMI TEMIS](https://temis.pmc.knmi.cloud/airpollution/no2_cams.php) distributes European NO₂ with a regional CAMS profile in addition to the operational TM5-MP product. The [daily archive](https://temis.pmc.knmi.cloud/airpollution/no2col/no2_euro_tropomi_cams.php?Region=1&Year=2023&Month=06&Day=20) and [product description](https://temis.pmc.knmi.cloud/airpollution/docs/S5P-KNMI-PRF-CAMS_EU_NO2_v2.4_july2023.pdf) describe this release. The [reader](examples/tropomi.py) fetches only bytes 182730752–262546022 inclusive of `tropomi_no2_cams_20230620.tar`, checks SHA-256 before writing and reuses an existing verified file. Allow 160 MB for download and copy. With a local copy omit `--fetch`. If the server no longer supports ranges, extract this exact 79,815,271-byte member of the daily tar as `member.nc`.

```text
S5P_OFFL_L2__NO2____20230620T103947_20230620T122117_29454_03_020500_20230622T025637_eu.nc
eef141d91593e9f8bd50d66b8954b9e0ae2ff63bff2341f3028be15cf1249ef6
```

**Data credit.** ESA operates Sentinel-5 Precursor for the European Commission. ESA and the Netherlands Space Office developed TROPOMI jointly. ESA, the Netherlands, Germany and Belgium supported the ground segment. This work contains modified Copernicus Sentinel-5P TROPOMI data (2023), processed by KNMI. The regional product uses the Copernicus Atmosphere Monitoring Service. For publication follow the current acknowledgements on the KNMI page and cite [Douros et al. (2023)](https://gmd.copernicus.org/articles/16/509/2023/index.html).

### What the orbit shows

The reader projects the four corners of each nearby footprint to ETRS89 / LAEA Europe (EPSG 3035), joins them with straight segments and clips them to a 100 × 100 km square centred at 23.72° E, 37.98° N. This is an equal-area polygon approximation. The square includes land and sea. It represents neither a municipality nor a population-weighted average. The [C++ example](examples/tropomi.cpp) independently selects soundings and processes each on its own 34 layers.

- 547 footprints intersected the square. Of these, 502 passed the strict unpacked `qa_value > 0.75` threshold and data checks. One negative column passed and was retained. The selected scan starts spanned 11:33:19–11:33:40 UTC, rounded down to seconds.
- The geometric union was 10,000 km² before screening and 9,081.504 km² afterwards. Summed selected intersection area was 9,081.719 km² because some pixels overlapped. Weighted results use sampled areas including repeats. The retained fraction was 0.90815 and the inverse sum of squared normalized weights was 458.78.
- The calculation uses raw `qa_value` integers scaled by 0.01, with 255 missing. It checks the fill values of all required science fields and positive pressure and air mass factors (AMFs). NO₂ columns are converted from mol m⁻² to µmol m⁻².

| Quantity | Weighted result |
| --- | ---: |
| Operational tropospheric NO₂ | 37.16403 µmol m⁻² |
| Reconstructed from the fitted slant column | 37.16693 µmol m⁻² |
| With the archived CAMS AMF substituted | 44.71719 µmol m⁻² |
| Corresponding archived CAMS-adjusted retrieval | 44.71378 µmol m⁻² |
| Response per unit partial column in 0.9–1.0 times surface pressure | 0.61959 |
| Response per unit partial column in 0.4–0.5 times surface pressure | 1.44571 |
| Standard deviation using independent operational precision fields | 0.63732 µmol m⁻² |
| Same calculation with an additional hypothetical common 1 µmol m⁻² standard deviation | 1.18582 µmol m⁻² |

Two checks answer different questions. First, NumPy independently integrates the pressure kernel by cumulative interpolation and recalculates both column transformations. The maximum absolute difference over 502 × 4 C++ results was $2.85\times10^{-14}$ or less. The script also checks the summary against NumPy. Second, the two transformed columns are compared with the actual separately stored archive outputs. The file reports three significant digits of granular bit rounding for the original column. Stored fields need not close either identity exactly.

| Absolute archive residual in µmol m⁻² | Median | 95th percentile | Maximum |
| --- | ---: | ---: | ---: |
| Slant reconstruction | 0.21009 | 0.55726 | 0.86887 |
| Replacement AMF | 0.06633 | 0.27388 | 1.64226 |

The script's archive limits of 0.75 at the 95th percentile and 2.0 at the maximum apply to this fixed example only. They are regression checks. They give no bound on geophysical error. Both archive versions use the same spectra. The file contains a kernel-applied CAMS column and adjusted AMF but omits the original CAMS layer profile. The example therefore tests the AMF substitution and uses artificial unit pulses for the vertical response. The data cannot by themselves establish which profile is more accurate. A single daytime pass with cloud filtering cannot estimate an annual mean.

## Build the observation operator

### Vertical coordinates and mass

Pressure interfaces in Pa run strictly from surface to top. A grid with $n$ layers has $n+1$ interfaces. `Grid::hybrid` evaluates $p_i=a_i+b_i p_s$ where $a$ is in Pa. For a hydrostatic atmosphere, dry-air mole fraction $x_i$ in mol/mol, specific humidity $q_i$ in kg water per kg moist air, acceleration $g$ and dry-air molar mass $M_d$, `partial_columns` returns mol m⁻².

$$
c_i = x_i (1-q_i)\frac{p_i-p_{i+1}}{g M_d}.
$$

The defaults are $9.80665$ m s⁻² and $0.0289644$ kg mol⁻¹. Supply local values when appropriate. Convert ppb to mole fraction by multiplying by $10^{-9}$. Moist mole fractions, mass mixing ratios, number densities and logarithmic profile coordinates need their own conversions.

`Overlap` intersects descending pressure intervals in a linear sweep. Its matrix element $R_{ji}$ is the overlap pressure depth divided by **source** layer thickness. This assumes a uniform amount per Pa in that source layer. It conserves the total within common pressure support. For target coverage $f_j$, `apply` forms $c'_j=(Rc)_j+(1-f_j)b_j$. Supply the background $b_j$ as a **full target layer** amount when any target pressure lies outside the source. The result separates `added` and `omitted` so that $\sum c'=\sum c-\mathrm{omitted}+\sum\mathrm{added}$. Inspect both over mountains and wherever model tops differ. Supplying zero background makes a strong physical assumption.

`pullback` returns $R^\mathsf{T}a$ for target row $a$ with fixed background. `Column::on_source` includes the background response in its intercept. Reusing these operators requires unchanged pressures and layer definitions. Model changes to terrain pressure or humidity need separate sensitivity terms. [Keppens et al. (2019)](https://amt.copernicus.org/articles/12/4379/2019/) discuss how representation, vertical resolution and sampling mismatches enter comparisons.

### Two kernel conventions

1. For a product linearized around state $c_a$ with prior observable $v_a$, use `Column::affine`. Its prediction is $v_a+a^\mathsf{T}(c-c_a)$. Supply the derivative of the observable in the **same coordinates** as the state. For a mixing ratio kernel, include pressure weights exactly once as the product defines them.
2. For the differential optical absorption spectroscopy (DOAS) column convention of [Eskes and Boersma (2003)](https://acp.copernicus.org/articles/3/1285/2003/acp-3-1285-2003.html), use partial columns and the corresponding absolute sensitivity. `Troposphere` takes the regular TROPOMI total-column row $a^{\rm total}$, total AMF $M$, tropospheric AMF $M_t$ and highest tropospheric index $k$. The tropospheric row is $a_i=a^{\rm total}_i M/M_t$ for $i\leq k$ and zero above. The index is zero-based and inclusive from the surface. The resulting `observation()` has zero intercept.

The [Sentinel-5P manual](https://sentiwiki.copernicus.eu/__attachments/1673595/S5P-KNMI-L2-0021-MA%20-%20Sentinel-5P%20TROPOMI%20Level-2%20Product%20User%20Manual%20Nitrogen%20Dioxide%202024%20-%204.4.0.pdf) and [HARP variable definitions](https://stcorp.github.io/harp/doc/html/ingestions/S5P_L2_NO2.html) distinguish pressure bounds, kernels, quality flags and different column products. Check the processor version, particularly for lower-troposphere products. A precomputed tropospheric kernel already contains the AMF correction.

With fitted slant $S$, across-track stripe $d$, stratospheric column $V_s$ and stratospheric AMF $M_s$, `separate` returns $V=(S-d-M_sV_s)/M_t$. Preserve negative noisy estimates during averaging. A replacement AMF $M'$ gives `replace_amf` the same residual slant and a new vertical column $V'=V M_t/M'$. This assumes unchanged optics, geometry and stratospheric partitioning.

To assess a candidate nonnegative profile, `compare` gives its tropospheric sum $C$, the simulated measurement $Y=a^\mathsf{T}c$, and $M'=M_t Y/C$. A new AMF requires $C,Y>0$. The adjusted vertical amount is $V'=VC/Y$. The analytic derivative in a tropospheric layer is $(V-V'a_i)/Y$ and vanishes above the tropopause. Scaling all partial columns equally leaves $V'$ unchanged. Use the returned gradient for first-order profile uncertainty. Compare $Y$ with $V$ or $C$ with $V'$. Applying both adjustments in one comparison double counts the same sensitivity.

```cpp
#include <air_quality/retrieval/columns.hpp>
#include <iostream>
int main() {
  using namespace air_quality::retrieval;
  Grid source({100000., 60000., 0.});
  Grid target({100000., 80000., 50000., 0.});
  Overlap map(source, target);
  const Values partial{8., 6.};
  const auto matched = map.apply(partial);
  Troposphere sensor(Values{.25, .5, 1.}, 2., 1., 1);
  const auto r = sensor.compare(8., matched.partial);
  const auto source_row = sensor.observation().on_source(map);
  std::cout << r.model << ' ' << source_row(partial) << ' '
            << r.adjusted.vertical << '\n'; // 9 7 10.2857
}
```

## Space, time and error correlation

`screen` uses a half-open time window in integer seconds on one timeline. It counts positive intersections, applies an inclusive minimum fraction of each footprint, requires strictly greater quality than `above` and finally checks `complete`. The normalized weights are proportional to intersection area. `retained_fraction()` is absent if sampled area was zero and returns zero if all sampled area was rejected. `effective_count()` requires a selection. It measures weight concentration and does not account for error correlation. Repeated passes add sampled area even over the same ground. Use a geometric union separately for unique area.

`collocate` takes disjoint model-cell intersections with the **entire** footprint, including the portion outside a reporting boundary. The radiance already integrates that portion. The caller supplies these areas in common units, for example from an equal-area overlay. Their sum must agree with the footprint within a relative tolerance of $10^{-10}$. This check cannot detect geometric gaps compensated by overlaps. The response is uniform across each footprint. A measured point spread function would require weighted integrals.

Each `Piece` references the same cell at two model times strictly bracketing the acquisition. Both endpoints must be within `max_age` seconds. Repeat a single index for an exact acquisition time. First remap each snapshot onto the satellite pressure grid. Then interpolate those amounts in time, area average and apply the column row. This order accommodates evolving model levels. Linear interpolation assumes smooth changes over each bracket. Transport fronts and short emission pulses can violate that assumption.

```cpp
#include <air_quality/retrieval/collocation.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace air_quality::retrieval;
  Grid grid({100000., 0.});
  std::array snapshots{Snapshot{7, 0, grid}, Snapshot{7, 60, grid}, Snapshot{9, 15, grid}};
  std::vector<Values> x{{2.}, {6.}, {5.}};
  std::array pieces{Piece{0, 1, 3.}, Piece{2, 2, 1.}};
  Footprint f{15, 4., 1., .9};
  auto match = collocate(f, grid, Column{{1.}}, Field{snapshots, x}, pieces, 45);
  std::vector<Errors> errors(3, Errors{{1.}});
  auto mean = combine(std::array{match, match}, Values{.5, .5});
  std::cout << mean(x) << ' ' << mean.variance(errors) << '\n'; // 3.5 0.414062
}
```

The example repeats a matchup. Because the same three model snapshots are reused, averaging does not reduce model uncertainty. `combine` accepts normalized or signed weights and merges the derivatives for each shared snapshot before propagating variance. All matchups must share an indexing scheme in which a source state occurs exactly once. Each `Field` holds non-owning spans.

`Errors` represents independent standard deviations $\sigma_i$ and signed one-standard-deviation patterns $b_j$ from independent latent modes. For weight or sensitivity vector $w$ the variance is $\sum_i w_i^2\sigma_i^2+\sum_j(w^\mathsf{T}b_j)^2$. `ModelColumn::variance` treats each snapshot's `Errors` as independent of other snapshots. Add `response(mode)` squared once for each mode shared across snapshots. A fixed bias needs its own sensitivity analysis. Model and measurement errors may also be correlated if the model supplied the retrieval prior.

`aggregate` accepts operator–profile pairs on a **common state grid** and normalizes nonnegative weights. It reports the paired prediction, prediction from the two means and their weighted population covariance by layer. The difference is $\sum_j\mathrm{Cov}_w(a_j,c_j)$ even with varying affine intercepts. On incompatible grids, predict per footprint first or pull back to common coordinates. [von Clarmann and Glatthor (2019)](https://amt.copernicus.org/articles/12/5155/2019/) show why a mean kernel alone can lose this term.

## Retrieve a profile with Gaussian optimal estimation

For prior $x_a$, measurements $y$, model $F$, prior covariance $S_a$ and independent measurement error covariance $S_e$, minimize

$$
J(x) = \| L_e^{-1}(y-F(x))\|^2 +
       \| L_a^{-1}(x-x_a)\|^2,\qquad S_i=L_i L_i^\mathsf{T}.
$$

Covariances can contain correlations within each vector and must be finite, symmetric and positive definite. The state and observations may have different dimensions. Both routines use dense algebra suitable for small soundings. The user supplies the forward model, channel calibration, spectroscopy and covariance model. The example below uses idealized dimensionless transmissions with two absorbing layers.

```cpp
#include <air_quality/retrieval/optimal.hpp>
#include <iostream>
int main() {
  using namespace air_quality::retrieval;
  Matrix sa(2), se(3);
  sa.a = {.36, .12, .12, .25};
  se.a = {.0004, .00009, .00003, .00009, .0009, .00006, .00003, .00006, .000225};
  Sounding obs{{.25, .65}, {.382, .517, .45}, sa, se};
  auto result = estimate(obs, [](View x) {
    auto jac = Rectangular::from_rows({{1.1, .3}, {.25, 1.3}, {.8, .4}});
    auto y = calx::linalg::multiply(jac, x);
    for (std::size_t i = 0; i < y.size(); ++i) {
      y[i] = std::exp(-y[i]);
      for (std::size_t j = 0; j < x.size(); ++j) jac(i,j) *= -y[i];
    }
    return Forward{y, jac};
  });
  if (!result.resolution) return 1;
  std::cout << result.state[0] << ' ' << result.state[1] << ' '
            << result.resolution->degrees << '\n'; // 0.796421 0.366635 1.98233
}
```

For $F(x)=b+Kx$, `linear(obs,K,b)` solves a single augmented least-squares system. For nonlinear models `estimate` starts at the prior and updates the standardized coordinate $u=L_a^{-1}(x-x_a)$. With $K$ the local Jacobian (measurement rows, state columns), the Gauss–Newton step solves

$$
\min_{\delta}\left\|
\begin{bmatrix}L_e^{-1}K L_a\\I\end{bmatrix}\delta -
\begin{bmatrix}L_e^{-1}(y-F(x))\\-u\end{bmatrix}
\right\|^2.
$$

Both paths use pivoted Householder QR without forming normal equations. The nonlinear solver halves the step until it gives Armijo sufficient decrease. A `std::domain_error` from a trial model triggers backtracking. The prior itself must be valid. Invalid dimensions or nonfinite outputs raise errors. Convergence uses the full step norm $\|\delta\|\leq \mathrm{tolerance}(1+\|u\|)$ before any damping. Defaults are 50 updates, 24 halvings per trial and tolerance $10^{-9}$. If `stop` is `iterations` or `line_search`, inspect the returned iterate and cost history. Resolution diagnostics are absent. A stationary point can be a poor physical fit. Check residuals and test sensitivity to the prior and parameterization. For guaranteed positive states consider a log-state prior with a consistent transformed Jacobian.

At convergence, `gain` $G$ maps measurement perturbations into a linearized state update. The averaging kernel $A=GK$ gives `degrees` as its trace. `noise` is $GS_eG^\mathsf{T}$ and `smoothing` is $(I-A)S_a(I-A)^\mathsf{T}$. Their sum `posterior` is the error covariance under the assumed Gaussian model. Use the sum once. `information_nats` equals $\tfrac12\log(\det S_a/\det S_{\rm post})$, evaluated from QR diagonals. These are exact linear Gaussian quantities. For nonlinear retrievals they use the final local linearization, ignoring higher derivatives, model discrepancy and possible multiple solutions. [Rodgers (2000)](https://doi.org/10.1142/3171) develops the inverse theory. [The atmospheric uncertainty review](https://amt.copernicus.org/articles/13/4393/2020/) distinguishes these modeled components from calibration error, representation error and bias.

### Independent checks and limits

[The SciPy reference](tests/reference.py) fits the linear and exponential models by trust-region least squares in physical coordinates with complex-step differentiation. It independently computes gain by conditioning in measurement space and posterior covariance by precision addition. The two C++ outputs agreed within $7\times10^{-14}$ in the tested builds across states, predictions, costs, gain, kernels, covariance components and information. The linear fixture deliberately has a large measurement cost of 71.62 even though its two degrees of freedom for signal are nearly resolved. A small posterior covariance cannot certify that the observation model fits.

The offline suites exercise [pressure conservation, convergence and AMF derivatives](tests/check_columns.cpp), [moving model layers, selection, shared errors and covariance](tests/check_footprints.cpp) and [inverse problems, failed steps and invalid inputs](tests/check_optimal.cpp). Analytic fixtures include an unresolved layer difference under a single summed channel, a cumulative quadratic in pressure with known interpolation error and a quadratic time series with a known bracketing error.

## Where current research changes the comparison

- [Douros et al. (2023)](https://gmd.copernicus.org/articles/16/509/2023/index.html) evaluate regional CAMS profiles with Sentinel-5P. When comparing a regional model, record which model entered the prior and preserve the original retrieval for sensitivity studies.
- [NitroNet (2024)](https://amt.copernicus.org/articles/17/6485/2024/) predicts profiles from columns and ancillary inputs using training profiles from WRF-Chem. Such profiles could be evaluated through the operator above. Their vertical detail also reflects assumptions in the training model. Independent profile observations and out-of-region tests remain important.
- [The CLIMCAPS information study (2025)](https://amt.copernicus.org/articles/18/1823/2025/amt-18-1823-2025.html) uses averaging kernels to diagnose consistency across instruments. [A comparison of sixteen ozone records (2025)](https://amt.copernicus.org/articles/18/6893/2025/) also accounts for sampling, prior and vertical smoothing. Check all three before combining instruments or inferring trends.
- [A 2026 geostationary water-vapour retrieval](https://amt.copernicus.org/articles/19/135/2026/index.html) uses near-infrared band ratios under daytime clear skies. Adapting the solver to that problem would require its band-specific radiative transfer and uncertainty model. The NO₂ response cannot be transferred across gases.
- [A 2026 TROPOMI assessment over Europe](https://amt.copernicus.org/articles/19/2437/2026/index.html) uses Pandora and MAX-DOAS observations to assess errors including stratospheric partitioning. In `separate` a stratospheric bias is multiplied by $-M_s/M_t$. Spatial averaging cannot be assumed to remove it. For ground-level analysis use independent measurements and a validated vertical model. See the [surface monitoring guide](../monitoring.md).
