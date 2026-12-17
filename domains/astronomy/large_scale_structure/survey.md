# Galaxy survey selection and joint lensing

This extension of [W10 and W11](README.md) adds two workflows. The first draws
random catalogues inside a sky footprint and counts pairs at finite separation.
The second predicts the joint angular spectra of galaxy positions and shapes.
The footprint affects the catalogue estimator. The angular theory gives sky
spectra before instrument and survey window effects.

## Pair counts on a masked sky

[`selection.hpp`](include/astronomy/large_scale_structure/selection.hpp) accepts sparse
[HEALPix NESTED](https://healpix.sourceforge.io/html/intro_Geometric_Algebraic_Propert.htm)
pixels with per-pixel selection probabilities. Omitted pixels have probability zero.
Each pixel covers 4π/(12 NSIDE²) steradians. `SurveyMask::solid_angle()` includes
fractional completeness. Draw a pixel with probability proportional to its completeness,
then sample uniformly within the projected square and invert the equal-area projection.
This samples the interior at continuous angles, including near the poles and across
the right-ascension seam.

```cpp
#include <array>
#include <astronomy/large_scale_structure/selection.hpp>

namespace ls = astronomy::large_scale_structure;
auto estimate(const ls::SurveyMask& mask, std::span<const ls::Tracer> sample,
              const astronomy::cosmology::Distances& distances) {
  calx::random::Stream stream(371, 1, 1, 1);
  const std::array z{0.4, 0.6, 0.7, 1.1};
  const std::array density{1., 0., 2.};
  const auto randoms = ls::random_catalogue(mask, distances, z, density, 100000, stream);
  const std::array edges{2., 12., 20.};
  return ls::landy_szalay(sample, randoms, edges, 4, 0., ls::PairSearch::cells);
}
```

Here dN/dz is piecewise constant in redshift. Weighting each interval by its width
prevents a narrow bin from receiving the same mass as a broad bin of equal height.
Use separate masks and radial distributions for disjoint regions of different depth.
The angular and radial selection are separable within a region. Calibrate them on the
actual observing strategy. A map at finite resolution cannot recover missing angular
structure below one cell.

[`PairSearch::cells`](include/astronomy/large_scale_structure/pairs.hpp) indexes only
occupied Cartesian cells, with cell width equal to the outer separation of the last
shell. Every retained pair lies in one cell or a pair of neighbouring cells. The
three sums DD, DR and RR share the original separation, angular cut, weights and
window logic. Auto pairs visit one half of the neighbour offsets and the upper triangle
of the current cell. Passing a final pointer to a `std::uint64_t` returns the actual
number of separation evaluations. Expected work is linear in object count plus the
number of neighbouring candidate pairs under ordinary hashing assumptions. It can
remain quadratic for dense clusters or a cutoff comparable to the footprint. See
[Sinha & Garrison](https://arxiv.org/abs/1911.03545) for parallel and vectorized
extensions. This implementation uses one CPU thread.

### Footprint and volume checks

[The catalogue tests](tests/check_survey.cpp) use the positive `GALDEPTH_R` support of
the [DESI DR1 LRG northern imaging map](https://data.desi.lbl.gov/public/dr1/survey/catalogs/dr1/LSS/iron/LSScats/v1.5/hpmaps/LRG_mapprops_healpix_nested_nside256_N.fits)
at NSIDE 256. See the [DESI data model](https://desidatamodel.readthedocs.io/en/stable/DESI_ROOT/survey/catalogs/RELEASE/LSS/SPECPROD/LSScats/VERSION/hpmaps/mapprops_healpix_nested_nside256.html)
and [catalogue construction](https://arxiv.org/abs/2405.16593).
The fixture stores the 40,443 positive-depth pixels as half-open index ranges.
They cover 2,121.47 square degrees. This binary footprint tests actual observing
geometry. A science analysis would still need the spectroscopic selection,
target-specific vetoes, fibre assignment and redshift-success corrections.

- A separate healpy calculation checks sky coordinates against 128 NESTED indices.
  Uniform full-sky draws and fractional two-pixel weights test sampling.
- With 50,000 synthetic galaxies and 100,000 randoms through this mask, the 20 Mpc
  cutoff requires about 0.00237% of the 11.25 billion possible separation evaluations.
  This is a count of operations for this geometry, not a throughput benchmark.
- In 200 and 400 Mpc cubes at fixed density, the exact probability that two points
  lie within r ≤ L is 4πx³/3 − 3πx⁴/2 + 8x⁵/5 − x⁶/6 for x = r/L. This follows
  by integrating the product of three triangular difference densities over a ball.
  Both tests agree to 0.5% at r = 15 Mpc. This checks finite volume boundaries and
  pair normalization. It cannot establish convergence of nonlinear simulations.

## Joint angular spectra

[`joint_lensing.hpp`](include/astronomy/large_scale_structure/joint_lensing.hpp) computes
the three sets of two-point statistics usually called **3×2pt**. Galaxy counts,
galaxy–shape correlations and shape–shape correlations share one geometry, radial
quadrature and matter spectrum. `nonlinear_history` accepts linear spectra at increasing
redshifts, such as `cosmology::linear_power` output, and applies the existing cosmology
module's [Takahashi Halofit](https://arxiv.org/abs/1208.2701), HMcode 2016 or HMcode
2020. Supply total matter and the clustering components for massive-neutrino HMcode
calculations. The result interpolates log P in log(1+z) and supports both joint
projection and a snapshot for W10. For example, pass
`[&](double k) { return power(k, 0.5); }` to `power_multipoles` for z = 0.5.
The test checks the Kaiser monopole against analytically rescaled CCL spectra.
W10's redshift-space dispersion approximation still needs independent
calibration on nonlinear scales.

```cpp
#include <astronomy/large_scale_structure/joint_lensing.hpp>

namespace ls = astronomy::large_scale_structure;
auto predict(const astronomy::cosmology::Contents& c, const ls::MatterHistory& power) {
  using Type = ls::ProjectedField::Type;
  const ls::SourceBin lens({.2, .5, .8}, {1, 1});
  const ls::SourceBin source({.3, .8, 1.7}, {1, 2});
  const ls::Alignment alignment{1.2, .8, .62};
  const ls::JointLensing sky(c, {{lens, Type::counts, 1.6, .65},
                                 {source, Type::shape, 1, .4, alignment}});
  return sky.spectrum(300, power);
}
```

For redshift density n(z) normalized separately in each bin, let p = n(z)/(dχ/dz)
and W be [W11's gravitational shear weight](README.md#cosmic-shear-tomography).
Let ν = ℓ + 1/2, K = ℓ(ℓ+1)/ν² and S = √[(ℓ−1)ℓ(ℓ+1)(ℓ+2)]/ν².
For each field the code forms a kernel with units Mpc⁻¹.

| Field | Kernel | Parameters |
|---|---|---|
| Galaxy count g | b p + (5s − 2) K W | Deterministic bias b, logarithmic magnitude-count slope s |
| Measured shape E | (1+m) S [W + F p] | Multiplicative calibration m, alignment response F |

The symmetric angular spectra are ∫dχ Kᵢ Kⱼ P(ν/χ,z)/χ², where Kᵢ denotes one
complete field kernel from the table. Cross terms include density–intrinsic alignment,
gravitational–intrinsic and intrinsic–intrinsic contributions. An unaligned shape field
can use a source plane. Density and alignment terms require finite-width distributions.
The count kernel includes [magnification bias](https://arxiv.org/abs/2111.09867).

The nonlinear alignment convention follows [Joachimi et al.](https://arxiv.org/abs/1008.3491)
with F = −A C₁ρcrit Ωₘ [(1+z)/(1+zₚ)]^η / D(z). Linear growth D from Physis is
normalized to one today, with cold matter and baryons clustering and other components
smooth. The default C₁ρcrit = 0.0134 matches a common
[KiDS convention](https://arxiv.org/abs/2503.19441). The external CCL check instead
uses CCL's C₁ = 5×10⁻¹⁴ and corresponding critical density. Fit the normalization
consistently with the selected convention. This is a phenomenological model. More
general tidal torque and redshift-dependent models can shift cosmology estimates,
as illustrated by [Campos et al.](https://arxiv.org/abs/2211.02800).

The predictions assume flat geometry, Born light propagation and first-order
Limber projection. They use nonlinear **matter** power with linear galaxy bias.
The code omits redshift-space contributions to number counts, nonlinear or stochastic
galaxy bias, photo-z calibration, baryonic feedback, masks in angular harmonic space,
reduced shear, source clustering and low-ℓ beyond-Limber corrections.
[DES Year 6](https://arxiv.org/abs/2601.14559) and [KiDS-Legacy](https://arxiv.org/abs/2606.12389)
illustrate more complete observational analyses.

### Independent spectra, resolution and mock coverage

[The joint checks](tests/check_joint_lensing.cpp) and [gallery emitter](figure_lensing.cpp)
use a flat ΛCDM example with Ωₘ = .30, Ωᵦ = .05, h = .70, σ₈ = .80, nₛ = .96
and massless neutrinos. Both distributions are proportional to
[(z − z₁)(z₂ − z)]² within their limits. Lenses occupy z = .2 to .8 with
b = 1.6 and s = .65. Sources occupy z = .3 to 1.7 with A = 1.2, η = .8 and
zₚ = .62. The [Core Cosmology Library](https://arxiv.org/abs/1812.05995) supplies
the linear z = 0 input spectrum. It separately predicts the nonlinear and projected
reference spectra. The C++ model evolves the supplied input using Physis growth
and Halofit, then projects on 96 redshift bins per population.

- Across 24 nonlinear reference points up to 8 Mpc⁻¹ the maximum relative difference
  is 0.015% or less. Across five spectra and six multipoles, ℓ = 60 to 1200, the
  largest difference is below 0.033%. The check varies the redshift histogram
  and power history resolutions independently. Agreement at one cosmology is
  evidence about the implementation under shared physical assumptions.
- The gallery emitter gives Cℓ in order `ell,gg,gG,gE,GG,EE`, where G denotes
  lensing shear alone. Comparing E with G isolates alignment in this model.
- `gaussian_band_covariance` uses the Gaussian fourth moment and lower-triangle
  pair order. For m independent modes, Cov(ij,kl) = (Cᵢₖ Cⱼₗ + Cᵢₗ Cⱼₖ)/m.
  Include any shot and shape noise in the supplied total C. This omits mode mixing,
  connected non-Gaussian terms and super-sample covariance.
- `fit_band_amplitude` estimates a **single multiplicative scale** A for the whole
  zero-mean Gaussian covariance A C of p fields. With empirical second moment B
  using divisor m, m tr(C⁻¹B)/A follows χ² with mp degrees of freedom. Inverting
  those quantiles gives an exact interval under this model. Separately generated
  Wishart skies at ℓ = 300 each combine 256 independent modes of galaxy and
  shape fields. All 512 fits finish before the test opens their label file.
  The nominal 95% intervals covered 488 of 512 amplitudes (95.31%). This is
  reproducible label separation in synthetic data. It does not test cosmological
  parameter coverage under survey systematics or constitute a blinded data release.

### Reproduction

The tests read local text fixtures. To rebuild them, download the [DESI map](https://data.desi.lbl.gov/public/dr1/survey/catalogs/dr1/LSS/iron/LSScats/v1.5/hpmaps/LRG_mapprops_healpix_nested_nside256_N.fits)
and run [`tests/make_survey_fixtures.py`](tests/make_survey_fixtures.py) with its path
as the sole argument. The script checks the [published checksum](https://data.desi.lbl.gov/public/dr1/survey/catalogs/dr1/LSS/iron/LSScats/v1.5/hpmaps/dr1_survey_catalogs_dr1_LSS_iron_LSScats_v1.5_hpmaps.sha256sum).
Reference generation used pyccl 3.3.6, healpy 1.20.1, Astropy 7.0.0, NumPy 2.1.3
and SciPy 1.15.3. These Python packages are unnecessary for compiling or running
the C++ checks.
