# Joint redshift and emission-line fitting

[`astronomy::emission_lines`](include/astronomy/emission_lines/emission_lines.hpp) searches a calibrated one-dimensional spectrum for a set of emission lines. It fits the redshift, intrinsic velocity dispersion, nonnegative integrated fluxes and a signed continuum. It retains competing identifications, can account for noise correlations and reports when gaps or blending prevent a measurement.

| Question | Entry point |
|---|---|
| How does an unresolved line illuminate a detector? | [`line_response`](include/astronomy/emission_lines/instrument.hpp) integrates through a wavelength-dependent instrumental profile. |
| Is the proposed system observable and how strong are the lines? | [`Model::evaluate` and `diagnose`](include/astronomy/emission_lines/profile.hpp) return coverage, fluxes, residuals and a joint local covariance. |
| Could one bright peak have another identification? | [`scan` and `search`](include/astronomy/emission_lines/search.hpp) retain the grid profile and refine separated maxima. |
| How uncertain are the width and the flux of a faint line? | `profile_intervals` varies the other fit parameters. `flux_limits` holds kinematics fixed and handles zero flux. |
| How often would an empty spectrum pass this blind search? | `calibrate_scan` reruns the entire discrete search on simulated null spectra. |
| Do real spectra agree with an independent fit? | [Two SDSS observations and a SciPy cross-check](#two-sdss-observations) |

The C++20 headers use Physis constants, Calx linear algebra, optimization and random streams, and Tyche nonnegative least squares. For velocities from stellar absorption templates, see the neighboring [spectroscopy module](../spectroscopy/).

## Fit a blended system

The example injects Hα and both [N II] lines in noise. At this resolution, their wings overlap. One detector bin is masked before the fit. The template weights give the relative **integrated** fluxes of a doublet.

```cpp
#include <astronomy/emission_lines/emission_lines.hpp>
#include <iomanip>
#include <iostream>

int main() {
  namespace el = astronomy::emission_lines;
  const auto lines = el::optical_nebular();
  const el::Catalogue red{lines[2], lines[3]};
  el::Arm arm;
  for (int i = 0; i < 250; ++i)
    arm.bins.push_back({670 + .1*i, 670 + .1*(i+1), 0, 1.5, 160000});
  arm.bins[101].masked = true;
  auto h = el::line_response(arm, red[0], .036, 85000);
  auto n = el::line_response(arm, red[1], .036, 85000);
  calx::random::Stream noise(1941, 1, 0, 0);
  for (std::size_t i = 0; i < arm.bins.size(); ++i)
    arm.bins[i].density = 7 + .01*i + 45*h.density[i] + 18*n.density[i] + 1.5*noise.normal();

  const el::Model model({arm}, red);
  el::Search settings{.030, .041};
  const auto result = el::search(model, settings);
  if (result.modes.empty()) return 1;
  const auto& mode = result.modes.front();
  const auto z = mode.profile.z, sigma = mode.profile.dispersion_mps;
  const auto fit = model.diagnose(z, sigma);
  const auto contour = el::profile_intervals(model, settings, mode);
  const auto nitrogen = model.flux_limits(z, sigma, 1);
  std::cout << std::setprecision(8) << "z " << z << "  width " << sigma/1000 << " km/s\n";
  std::cout << "H alpha " << fit.profile.flux[0] << "  [N II] total " << nitrogen.estimate << '\n';
  if (contour.z_low.kind == el::LimitKind::crossing && contour.z_high.kind == el::LimitKind::crossing)
    std::cout << "local z contour " << contour.z_low.value << " to " << contour.z_high.value << '\n';
}
```

This realization yields `z = 0.035990306`, a dispersion of 78.75 km/s, Hα flux 45.20 and total [N II] flux 18.42. The local Δχ² = 1 redshift contour spans 0.03597955 to 0.03600104. The stronger [N II] component receives three quarters of the doublet flux.

## Observation contract

- Supply strictly ordered non-overlapping positive **vacuum nm** bin edges in each `Arm`. Gaps and unequal widths are allowed. Each density is the mean per **linear nm**, with its positive marginal standard error. Use the same calibration and wavelength frame in every arm. An integrated flux has density units times nm.
- A mask removes the observation from every trial. Density and error may be NaN there. Retain geometry, instrumental resolution and finite nuisance templates at masked pixels so that the forward model can still predict the missing samples. Avoid defining the mask from the peaks under test.
- Each arm has its own signed continuum. Degrees 0 through 3 use exact bin averages of Legendre polynomials in linear wavelength, scaled to the full arm span. Append signed, detector-sampled `templates` such as measured sky modes. Fixed templates stay in the observed frame. Broad stellar features moving with trial redshift need a more complete template model.
- Arms are statistically independent given the parameters. They can be separate exposures of the same band with a common flux scale, or disjoint windows of one exposure. In a single arm, `correlations[d-1][i]` gives the correlation of bins `i` and `i+d`. Each lag vector has `n-d` elements. The default omits correlations. For example `arm.correlations = {el::Vector(arm.bins.size()-1, .18)}` sets only the adjacent lag. The active correlation submatrix must be positive definite. Removing bins preserves their physical lag when forming this submatrix.
- A `Family` contains transitions sharing a total flux. Positive weights are normalized. `optical_nebular()` uses approximate [SDSS vacuum wavelengths](https://classic.sdss.org/dr7/algorithms/linestable.php), rounded to the precision of the accompanying `SPZLINE` reference values. The index order is Hβ, [O III] pair, Hα, [N II] pair, [S II] 6716 and [S II] 6730. Both pairs use the [SDSS pipeline's approximate 3 to 1 convention](https://www.sdss4.org/dr17/algorithms/redshifts/). The sulfur lines have separate amplitudes.
- For an uncertain ratio `r = second / first`, `bounded_doublet(first_nm, second_nm, lo, hi)` constructs two families at the endpoints of a positive interval. A nonnegative combination gives every allowed ratio. For coefficients `x,y` recover the first line as `x/(1+lo) + y/(1+hi)` and the second as `x+y` minus the first. Supply physically defensible bounds for your source. A poorly resolved doublet may constrain only the total.

### From a velocity field to a detector sample

Use $q=c\log(1+z)$ and $u=c\log(\lambda/\mathrm{nm})$ in m/s. For a gas dispersion $s$ in that coordinate, a rest transition $j$ is centered at $u_j=c\log(\lambda_j/\mathrm{nm})+q$. This convention makes shifts additive and handles cosmological redshifts without interpreting $cz$ as a physical velocity.

Each `Lobe{weight,offset_mps,sigma_scale}` represents a Gaussian component of the instrumental line-spread function. Its center is $\mu=u_j+\mathrm{offset}$ and dispersion $w=\sqrt{s^2+(k\sigma_{\rm inst}(u_j))^2}$ with `k = sigma_scale`. The default is a single centered Gaussian. The code interpolates `Bin::instrument_mps` linearly between geometric bin centers in $u$, with constant extrapolation. Use the **pre-pixel** Gaussian width. The approximation treats resolution as locally constant across each intrinsic feature.

For one unit of integrated flux in that component, the predicted mean density is

$$
T_i = \frac{\Phi(b_i)-\Phi(a_i)}{\lambda_i^+ - \lambda_i^-}, \qquad
(a_i,b_i) = \frac{(u_i^--\mu,\ u_i^+-\mu)}{w}.
$$

The CDF difference uses a reflected upper tail for positive limits. Bins wholly outside 12 standard deviations are skipped. Weighting and summing over lobes and transitions preserves total flux on a complete detector. Truncation at gaps and masked pixels reduces the detected mass. `Profile::captured` sums that mass over the available arms per family, so independent repeated coverage can exceed one. The model rejects a trial if any family falls below `minimum_response`, default 0.1, or if the projected design loses rank. This protects against extrapolating an entire line system from tiny wings.

### Fitting and diagnostics

For flux vector $f\ge0$, signed continuum $a$ and data $y$, the objective is $\|L^{-1}(y-Xa-Tf)\|^2$. The covariance $LL^\mathsf{T}$ uses the measured errors and optional correlations. The implementation factors the active banded correlation matrix, whitens the data and design, then uses pivoted Householder QR to project out the continuum exactly. A second scaled QR compresses the remaining problem before Tyche's Lawson–Hanson active-set NNLS. All trials use the same observed rows and signed nuisance columns.

- `evaluate(z,s)` returns the χ² reduction from adding the line system. Inspect `valid()` and `support` before consuming the fluxes. `diagnose(z,s)` reconstructs the spectra and computes χ² directly. `residuals` are observed minus fitted densities divided by marginal errors. `innovations` remove the correlations too. Both follow active-bin order.
- `scan` includes both redshift endpoints, zero dispersion and the maximum dispersion. The mesh is uniform in $q$ and $s$, with steps at most the requested sizes. `search` tries the highest discrete redshift peaks first, reoptimizing width with bounded Brent searches around the winning width cell. It refines each redshift between neighboring grid points and retains up to `candidates` distinct modes. `alias_gap()` gives the improvement difference between the first two. A single bright line can yield a nearly zero gap.
- Local refinement is heuristic for multimodal profiles. Check `grid.ridge`, rejected-cell counts and the effects of halving both steps. Choose steps comfortably below the narrowest observed feature and use enough candidates. A large gap among the retained candidates cannot exclude missing rest lines, untested redshifts or a different physical model.
- `Fit::covariance` contains the inverse local information matrix after projecting out nuisance columns. The coordinates are $q$, $s^2$ and positive fluxes in `active` order. Differentiating the pixel integrals retains the wavelength derivative of instrumental width. At interpolation knots the slope is one-sided. The result conditions on calibrated errors and the selected mode and active set. A deficient Jacobian yields no covariance. `flux(j)` and `log10_ratio(j,k)` include correlations with the other parameters and return no estimate for inactive fluxes.
- `profile_intervals` traces a requested Δχ² contour, default 1, with the other kinematic coordinate and linear coefficients reoptimized. The local redshift window extends half `separation_mps` from the mode on each side. Check each `LimitKind` for a crossing, search boundary, local window edge or lost support. Fine disconnected gaps can fall between tracing steps. At zero dispersion the lower endpoint is a boundary and `dispersion_error()` is empty.
- `flux_limits(z,s,j,delta)` returns a **conditional** interval at fixed kinematics. It refits the other nonnegative amplitudes and the signed continuum, including when the optimum flux is zero. `zero_penalty` is the χ² cost of removing that family. Small samples, physical boundaries and model selection can invalidate textbook confidence levels for both types of contour.

### Testing a blind search

The null hypothesis leaves the line redshift and width unidentified, and all amplitudes sit at a boundary. Standard one-parameter likelihood-ratio thresholds can be misleading. [Protassov et al.](https://arxiv.org/abs/astro-ph/0201547) explain the statistical issue in astrophysical model selection. [Vitells and Gross](https://arxiv.org/abs/1105.4355) discuss the extra trials in a multidimensional search.

`auto test = el::calibrate_scan(model, settings, 999, 42);` draws 999 Gaussian noise spectra at the supplied covariance. The signed continuum cancels under projection. Every draw is searched over the **same discrete grid**, preserving dependence among trials. The probability is $(1+\#\{\text{null maxima}\ge\text{observed maximum}\})/(1+B)$. This calibrates `scan(...).maximum` only. Refined peak statistics, data-dependent cuts, multiple catalogs and searches over different targets need their own joint calibration. Validate the noise model with sky or blank spectra. Unmodeled stellar absorption, sky residuals and correlated calibration errors can dominate this null.

## Two SDSS observations

The [optional validation script](tests/validate_sdss.py) reads public [Sloan Digital Sky Survey DR17 optical spectra](https://www.sdss4.org/dr17/spectro/spectro_basics/) from plate 266 on MJD 51602, reduction 26. The observations are [fiber 0015](https://dr17.sdss.org/sas/dr17/sdss/spectro/redux/26/spectra/lite/0266/spec-0266-51602-0015.fits) and [fiber 0001](https://dr17.sdss.org/sas/dr17/sdss/spectro/redux/26/spectra/lite/0266/spec-0266-51602-0001.fits). These examples were selected for visible emission and a reliable pipeline redshift. They test identification and numerical fitting on two spectra, with no claim about survey completeness.

Run in the repository root. The checks need no network or downloaded data. The optional last command needs Python with NumPy and SciPy, and curl to populate the cache. It verifies SHA-256 digests before reading the files with the [repository FITS reader](../../../data/formats/fits.py).

```sh
out=build/earth-next/spectra-analysis
mkdir -p "$out/tmp"
export TMPDIR="$PWD/$out/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/astronomy/emission_lines -B "$out/gcc" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_astronomy_emission_lines
ctest --test-dir "$out/gcc" --output-on-failure
python3 domains/astronomy/emission_lines/tests/validate_sdss.py \
  --binary "$out/gcc/check_astronomy_emission_lines" --cache "$out"
```

Only `COADD` samples go into the fit. The test reconstructs 2,160 consecutive logarithmic pixels with centers from 470.00 to 772.68 nm and edges half a pixel from each center. The input flux density and its standard error are multiplied by ten to convert from per Å to per nm. It masks nonzero `AND_MASK` or unusable measurements, uses `IVAR` for independent errors, and adopts `WDISP` as a local Gaussian width in [SDSS pixels](https://classic.sdss.org/dr7/dm/flatFiles/spPlate.php). Consult the [mask definitions](https://www.sdss4.org/dr17/algorithms/bitmasks/) before reusing this selection. Resampling correlations and calibration errors are unknown here.

Each of 18 fixed 120-pixel windows has its own quadratic continuum. All six flux families share $0\le z\le0.13$ and $0\le s\le300$ km/s. The catalog redshift, class, line positions and fluxes are withheld from the search.

| Fiber | Used bins | Fitted z | SDSS `Z` | Offset in q | Dispersion | χ² | Gap to second mode |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0015 | 2,125 | 0.064774741 | 0.064776674 | −0.544 km/s | 71.771 km/s | 2356.87 | 1051.88 |
| 0001 | 2,154 | 0.021281918 | 0.021275453 | +1.898 km/s | 137.035 km/s | 4734.72 | 767.88 |

A separate SciPy solution works directly in log-pixel coordinates, integrates with `ndtr`, projects out monomials and solves NNLS at all 5,502 cells per object. It independently chooses the grid winner and uses a two-dimensional Nelder–Mead fit. In these runs, both shifts and dispersions agreed with C++ to within 0.01 m/s. The script also checks the competing peak scores, every flux, the full local covariance using finite differences, and all reported Δχ² = 1 endpoints. This precision tests two implementations of the same model. The observational errors are much larger.

For fiber 0015 the Hβ and [O III] families alone give `z = 0.064772710`. The remaining red lines give `0.064774942`. The joint local contour runs from 0.06476782 to 0.06478167. The fitted width moves from 71.77 to 74.49 km/s if we first subtract a pixel's top-hat variance of 1/12 pixel² from `WDISP²`. This is a sensitivity test for pixel sampling, with neither convention established here as a precise gas-dispersion calibration.

The [pipeline measurements](https://www.sdss4.org/dr17/spectro/catalogs/) expose a larger issue. For fiber 0015 the local Hβ flux is 41.82 while `SPZLINE` reports 54.44, in units of $10^{-17}$ erg cm⁻² s⁻¹. For fiber 0001 the corresponding values are 16.98 and 4.89. Its χ² is large even after fitting 54 continuum terms and eight line parameters. The local continuum omits stellar absorption, additional lines and a separate Balmer width. Treat weak-line measurements and physical interpretations of the ratios with particular caution.

The spectra were obtained by the Sloan Digital Sky Survey and distributed through its Science Archive Server. Credit [Abdurro’uf et al., DR17](https://www.sdss.org/science/publications/data-release-publications/) and follow the [SDSS citation and survey acknowledgment guidance](https://www.sdss4.org/collaboration/citing-sdss/) for research use.

## Method choices and current research

| Approach | Reason to use it | Scope here |
|---|---|---|
| Matched filters, redshift grids and template classification | A single isolated feature has a closed-form nonnegative matched-filter score. The [SDSS pipeline](https://www.sdss4.org/dr17/algorithms/redshifts/) compares broader classes of spectra and reports ambiguous identifications. | The grid compares a specified emission system to a fitted continuum. One secure-looking feature can admit several redshifts. |
| Pixel-space stellar and nebular modeling | [Cappellari 2017](https://academic.oup.com/mnras/article/466/1/798/2566728) addresses numerical errors at low dispersion. The [MaNGA analysis pipeline](https://doi.org/10.3847/1538-3881/ab44a2) fits gas in the presence of a stellar spectrum. | Analytic bin integration handles narrow lines. The polynomial continuum remains a limitation for absorption-filled Balmer features. |
| Instrumental resolution and constraints | [Law et al.](https://arxiv.org/abs/2011.04675) study how resolution errors bias low dispersions. [Cappellari 2023](https://arxiv.org/abs/2208.14974) develops constrained fitting and joint spectrophotometry. | The Gaussian mixture handles modest line-spread asymmetry. The ratio cone and nonnegative solver implement linear flux restrictions. Instrument calibration uncertainty must be studied separately. |
| Survey-scale classification and physical inference | The November 2026 [Redrock](https://arxiv.org/abs/2611.23636) and [FastSpecFit](https://arxiv.org/abs/2611.22914) preprints describe per-spectrum resolution matrices and joint spectroscopic and photometric modeling for DESI. | Use native-resolution survey tools when full resolution matrices, multiple kinematic components, galaxy populations or broad-line sources matter. This module provides a smaller independently testable emission model. |

The [offline checks](tests/check_emission_lines.cpp) cover independent wavelength quadrature, profile derivatives, dense generalized least squares across gaps, blended and censored fluxes, unresolved widths, coverage boundaries and a true redshift ambiguity. They compare simulated grid maxima with analytic one-sided matched filters and check the scatter of fitted shift, width and flux in 96 injection trials.
