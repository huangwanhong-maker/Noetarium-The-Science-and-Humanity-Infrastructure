# Large-scale structure from galaxy surveys

For spatial indexing, actual sky masks, nonlinear clustering, intrinsic alignments and multiple projected tracers, see [Survey observables and their validation](survey.md).

Link the C++20 target `astronomy::large_scale_structure`. The two waves below share the
[cosmology domain's](../cosmology/include/astronomy/cosmology/) distances, matter power spectra
and covariance factorization. Its existing code predicts isotropic matter correlations,
fits compressed acoustic distances, evolves structure and lenses the microwave background.
These additions connect those inputs to galaxy clustering and weak gravitational shear.

Use **comoving Mpc**, wave numbers in **Mpc⁻¹**, power in **Mpc³**, bispectra in **Mpc⁶**
and angles in **radians**. Convert any factors of the reduced Hubble constant h before use.

## Galaxy clustering

| Task | Entry points | Method and scope |
|---|---|---|
| Locate tracers | [`from_sky`, `fkp_weight`](include/astronomy/large_scale_structure/pairs.hpp) | Right ascension, declination and redshift in a flat fiducial cosmology. Multiply the survey completeness weight by 1/(1 + nP₀) if using FKP weighting. |
| Count pairs | `landy_szalay`, `PairShell::project` | Weighted autocorrelation with a matched random catalogue, midpoint line of sight and optional angular cut. Each shell returns the monopole, quadrupole, hexadecapole and their angular window. |
| Predict two-point statistics | [`redshift_power`, `power_multipoles`, `CorrelationTransform`](include/astronomy/large_scale_structure/redshift_space.hpp) | Linear bias, coherent infall, Gaussian pairwise displacement, geometric dilation and a finite-band spherical Bessel transform. |
| Predict three-point statistics | [`tree_bispectrum`, `bispectrum_monopole`](include/astronomy/large_scale_structure/bispectrum.hpp) | Connected tree-level galaxy bispectrum in a specified direction or averaged over triangle orientations. Includes linear, quadratic and tidal bias, redshift distortions and geometric dilation. |
| Score residuals | [`MockErrors`](include/astronomy/large_scale_structure/mocks.hpp) | Estimate the covariance from independent simulated data vectors. Compare a model with the observed vector under a finite-mock likelihood or the Hartlap-corrected Gaussian approximation. |

### Comparing a survey and a model

The example accepts positions from `from_sky` and a linear matter spectrum at the effective
survey redshift. The bias, growth rate, pair dispersion, bins and integration limits illustrate
the conventions. They require calibration for a specific survey.

```cpp
#include <array>
#include <vector>
#include <astronomy/cosmology/structure.hpp>
#include <astronomy/large_scale_structure/pairs.hpp>

namespace ls = astronomy::large_scale_structure;
namespace ac = astronomy::cosmology;

std::vector<double> residuals(const std::vector<ls::Tracer>& galaxies,
                              const std::vector<ls::Tracer>& randoms,
                              const ac::MatterPower& matter,
                              const ac::Distances& trial, const ac::Distances& fiducial) {
  const ls::RedshiftSpace model{1.8, 0.75, 3.0, ls::dilation(trial, fiducial, 0.6)};
  const ls::CorrelationTransform xi(matter, model, 1e-5, 2.0, 512);
  const std::array edges{140., 145., 150., 155., 160.};
  const auto shells = ls::landy_szalay(galaxies, randoms, edges, 40, 0.0008);
  std::vector<double> result;
  for (const auto& shell : shells) {
    const auto p = shell.project().value();  // require random-pair support
    const auto expected = p.predict(xi(p.separation));
    for (int i = 0; i < 3; ++i) result.push_back(p.measured[i] - expected[i]);
  }
  return result;
}
```

The random catalogue must sample the **same selection function** as the galaxies.
Follow the [DESI catalogue construction](https://arxiv.org/abs/2405.16593) and
[paired estimator conventions](https://arxiv.org/abs/2411.12020) when preparing survey inputs.
Each [Landy–Szalay](https://doi.org/10.1086/172900) cell estimates
ξ = (DD − 2 DR + RR)/RR. Auto pairs have i < j, cross pairs run over the Cartesian
product, and the normalizing sums include all products of weights before cuts.
Separations use half-open intervals. Zero separation is excluded. The last angular bin
includes |μ| = 1. A midpoint at the observer has undefined direction and raises an error.

Following [Pinon et al., equations 2.2 and 3.2–3.4](https://arxiv.org/abs/2406.04804),
the angular cut affects all three counts. Only cells with RR > 0 enter the projection.
`coverage` reports their fraction of [0, 1]. An unsupported cell or shell returns
`std::nullopt`. Each cell's estimate is integrated against the exact Legendre primitive.
The window uses RR-weighted Legendre values **at the sampled directions** inside each cell.
It assumes constant radial multipoles across that shell. Check shell and angular resolution,
the size of the random catalogue and the stability of support across mocks. A single
window cannot model all wide-angle effects, radial evolution or the integral constraint
from estimating the mean density in a finite volume. Direct counting costs O((N + R)²)
for N galaxies and R randoms and is intended for small catalogues and reference checks.

The [Kaiser and dispersion models](https://academic.oup.com/mnras/article/455/4/4046/1262674)
assume a locally common line of sight. The pair dispersion is the rms **relative** radial
displacement. The power damping is exp[−(k μ σ)²/2] in the true frame. The geometric
ratios from `dilation` are trial over fiducial D_M and D_H. The power and bispectrum
carry inverse volume factors to the first and second powers respectively, as in
[Byun & Krause, equations 1–8](https://arxiv.org/abs/2205.04579). The sound horizon
belongs in the supplied spectrum. The two-point prediction retains ℓ = 0, 2, 4.
The transform evaluates i^ℓ ∫ k² Pℓ(k) jℓ(ks) dk/(2π²) on the **specified** band.
Increase the panel count and angular order, then vary the band to check convergence.
A hard upper cutoff can introduce oscillations. `cosmology::MatterPower` continues
outside its samples as a power law, so check the true wave numbers after dilation.

The bispectrum uses the Einstein–de Sitter second-order density and velocity kernels.
For a pair making an angle θ, the extra bias terms in Z₂ are b₂/2 + bₛ(cos²θ − 1/3).
The third wavevector closes the triangle, with the z axis along the line of sight.
Both two- and three-point predictions omit shot noise. The bispectrum omits virial
damping, loops and primordial non-Gaussianity. Supply linear matter power and assess
the range of validity against mocks before fitting. [Guandalin et al. (2026)](https://arxiv.org/abs/2610.01836)
extend this family with a joint power and bispectrum analysis, a one-loop power model
and survey convolution in tripolar harmonics. Those are useful next steps here.

For N independent Gaussian mocks and p components, let Q = rᵀS⁻¹r for sample covariance S
and residual r. With N > p and positive definite S, `deviance(r)` returns N log(1 + Q/(N−1))
relative to a perfect fit at fixed S. The alternative `hartlap_chi_squared(r)` returns
Q(N−p−2)/(N−1) and requires N > p+2. Use one treatment at a time.
[Sellentin & Heavens, equations 12–15](https://arxiv.org/abs/1511.05969) give the assumptions.
Mock components must have matching units, ordering, selection and binning.

## Cosmic shear tomography

[`tomography.hpp`](include/astronomy/large_scale_structure/tomography.hpp) predicts the symmetric
matrix of dimensionless shear E-mode angular spectra between source populations. It uses
a flat background, unperturbed light paths (Born approximation) and first-order Limber
projection with the spin-2 prefactor. A source population is a plane or a piecewise-constant
true-redshift density. For a histogram, supply **dN/dz heights** on the indicated edges.
The constructor normalizes the integral, allowing nonuniform redshift widths.

```cpp
#include <astronomy/large_scale_structure/tomography.hpp>

namespace ls = astronomy::large_scale_structure;
namespace ac = astronomy::cosmology;

double cross_power(const ac::Contents& c, const ls::MatterHistory& history) {
  const ls::ShearTomography sky(c, {
      ls::SourceBin({0.2, 0.5, 0.9}, {1.0, 2.0}),
      ls::SourceBin(1.2)
  });
  const auto spectra = sky.spectrum(500, history, history.first(), history.last());
  return spectra(0, 1);
}
```

Build `MatterHistory(redshifts, spectra)` from increasing nonnegative redshifts and the
matching `cosmology::MatterPower` objects, e.g. `cosmology::linear_power(...).matter`.
It interpolates log P in log(1+z) and rejects requests outside the sampled redshifts
and common wave-number band. Alternatively pass a callable `power(k, z)` in Mpc³.
Use the same cosmology in geometry and growth, and cover all foreground redshifts.
Nonlinear power or baryonic corrections must be included in that input if required.

For normalized nᵢ, the efficiency and radial weight are

- gᵢ(z) = ∫ from z to ∞ nᵢ(zₛ) [1 − χ(z)/χ(zₛ)] dzₛ
- Wᵢ(χ) = 3 Ωₘ (H₀/c)² (1+z) χ gᵢ(z) / 2, in Mpc⁻¹.

With ν = ℓ + 1/2, the projected spectrum is

Cℓⁱʲ = (ℓ−1)ℓ(ℓ+1)(ℓ+2) ν⁻⁴ ∫ dχ Wᵢ Wⱼ P(ν/χ,z) / χ².

The quadrature splits at every source edge, caches the kernels across multipoles,
and reintegrates the end panels for optional wave-number limits. A finite band returns
only its contribution. Large k can matter even at moderate ℓ because χ approaches zero
near the observer. Vary the limits, redshift sampling and `max_step` to quantify truncation
and quadrature errors. See [Kilbinger et al.](https://arxiv.org/abs/1702.05301) and
[Kitching et al.](https://arxiv.org/abs/1611.04954) for projection conventions and errors.
The code accepts ℓ ≥ 2. Low multipoles and rapidly varying kernels can require
beyond-Limber calculations.

This wave predicts the gravitational shear signal. Survey analyses also need shape noise,
masks, photometric redshift and shear calibration, intrinsic alignments and source selection.
[DES Year 6 (2026)](https://arxiv.org/abs/2601.14559) combines shear, galaxy clustering
and galaxy–galaxy lensing. [KiDS-Legacy (2026)](https://arxiv.org/abs/2606.12389) also
illustrates higher-order shear, reduced shear and source clustering corrections.
These remain extensions, as do independent catalogue and survey-pipeline comparisons.

## Validation

The checks need no data downloads. Build the registered astronomy checks, then run
`ctest --test-dir <build> -R 'check_astronomy_(large_scale_structure|tomography)' --output-on-failure`.

- [Clustering tests](tests/check_large_scale_structure.cpp) compare hand-counted weighted
  pairs, incomplete angular support, analytic Kaiser coefficients, Gaussian Hankel transforms,
  equilateral and collinear bispectra, and a mock ensemble with a known precision matrix.
- [Tomography tests](tests/check_tomography.cpp) use plane-source auto and cross integrals,
  exact wave-number truncations, the continuous source efficiency in a matter-only universe,
  radial refinement and a separable power law. The low-ℓ check verifies the implemented
  prefactor. It does not establish physical accuracy of Limber projection at low ℓ.
