# Stellar and galactic dynamics

The C++20 target `astronomy::stellar_dynamics` connects three descriptions of stars. A test star moves in a prescribed field, a steady population of tracers reveals the field through velocity moments, and a finite cluster generates its own gravity. The two smooth models use specific energies and actions. Give masses as `GM` and choose one consistent length and time system throughout. For example, kpc and km/s imply a time unit of kpc/(km/s). Navigation's [Galactocentric frame](../../navigation/frames/include/navigation/frames/galactocentric.hpp) uses m and m/s.

## A star in a galaxy

`potentials.hpp` composes spherical point, Plummer, isochrone, Hernquist and untruncated NFW components. The radial field gives Φ, its outward derivative g and 4πGρ. Thus GM(<r) = r²g and Φ vanishes at infinity. For NFW use 4πGρₛrₛ³ as the first parameter. The NFW mass at a concentration c is this scale times [ln(1+c) − c/(1+c)]. At r = 0 the implementation rejects point masses and cusps. A `Galaxy` can also contain Miyamoto–Nagai discs. It advances test stars in Cartesian coordinates with calx's fixed-step Störmer–Verlet scheme. Choose the step to resolve the shortest orbital or disc-crossing timescale and verify by halving it.

```cpp
#include <astronomy/stellar_dynamics/actions.hpp>
#include <astronomy/stellar_dynamics/jeans.hpp>

using namespace astronomy::stellar_dynamics;
void example() {
  SphericalPotential halo{hernquist(0.1, 0.2), nfw(3, 2)};
  Galaxy galaxy{halo, {{1.2, 1, 0.2}}};
  Vec3 x{1, 0.5, 0.2}, v{0, 0.76, 0.04};
  auto circular_speed = galaxy.circular_speed(1);
  galaxy.step(x, v, 0.005);

  // For comparison, interpret the same state in the spherical halo alone.
  auto orbit = spherical_actions(halo, x, v);
  SphericalJeans model(halo, plummer_tracer(1), {0, 0.4, 1});
  auto p = model.projected(0.5);
  auto log_likelihood = p.line_of_sight.gaussian_log_likelihood(0.2, 0.03);
  auto pm_kurtosis = p.pm_radial.observed(0.02).kurtosis();
}
```

`actions.hpp` uses the conserved energy E and angular momentum L of a bound nonradial orbit. It brackets the roots of vᵣ² = 2(E − Φ) − L²/r² in log radius, then integrates vᵣ dr/π, dr/vᵣ and L dr/(r²vᵣ) between the turning points. These give the radial action, half-period and angle swept in half a radial cycle. The returned angular actions are L − |Lz| and signed Lz. Both frequencies are positive. Near a circular orbit, for radial speed and centrifugal imbalance below 10⁻⁷ in local circular units, the harmonic approximation uses κ² = 4πGρ + g/r at the guiding radius. For very eccentric or weakly bound orbits check the conditioning of E before interpreting frequencies.

The field and orbit equations follow Bovy's [spherical models](https://galaxiesbook.org/chapters/I-01.-Gravitation_4-Examples-of-spherical-potentials.html), [flattened potentials](https://galaxiesbook.org/chapters/II-01.-Gravitation-in-Galactic-Disks_2-Simple-gravitational-potentials-for-flattened-mass-distributions.html) and [spherical actions](https://galaxiesbook.org/chapters/I-03.-Orbits-in-Spherical-Mass-Distributions_4-Actions-and-angles-in-spherical-potentials.html). General axisymmetric actions require additional approximations or orbit fitting, exemplified by [Binney's 2026 torus generator](https://doi.org/10.1093/mnras/stag852). Those methods remain outside this implementation.

## From a mass profile to observable velocities

`jeans.hpp` assumes a steady, nonrotating, spherical population. Specify a separate tracer number or light density through `plummer_tracer(a, total)` or `Tracer{scale, density_callable}`. The tracer contributes gravity only if included in the potential. Both anisotropies use β(r) = β₀ + (β∞ − β₀)r²/(r² + a²). Equal endpoints give constant anisotropy and `{0, 1, a}` gives Osipkov–Merritt anisotropy. The fourth-order profile defaults to the second-order one. An independent profile can be passed as the fourth constructor argument.

Let ν be the tracer density, P₂ = ν⟨vᵣ²⟩ and P₄ = ν⟨vᵣ⁴⟩. With vanishing weighted pressures at infinity the integrating factors satisfy d ln wᵢ / d ln r = 2βᵢ. The solutions are

- P₂(r) = ∫ᵣ^∞ ν(s)g(s) w₂(s)/w₂(r) ds
- P₄(r) = 3∫ᵣ^∞ P₂(s)g(s) w₄(s)/w₄(r) ds

When the profiles match, changing integration order reduces the second integral to the first with an extra factor 3[Φ(s) − Φ(r)]. Projection then costs O(n²) per radius at quadrature order n, rising to O(n³) for distinct profiles at fixed panel count. The implementation maps the infinite tail to a finite interval and adds panels near small radii. Integration along physical depth removes the usual projected-radius endpoint singularity. The default order is 48. Compare with a higher order for new profiles, especially if tracer, anisotropy and mass scales differ substantially. Central projections require a regular finite central tracer density, regular potential and isotropic centre.

`intrinsic(r)` gives radial and one-component tangential moments and their mixed second powers. `projected(R)` gives surface density and second and fourth moments along the line of sight and in the radial and tangential directions on the sky. Convert proper motions to physical velocities and subtract systemic motion first. `observed(error)` adds independent zero-mean Gaussian measurement noise analytically. The single-residual Gaussian likelihood uses only the second moment. Kurtosis is the full fourth standardized moment, equal to three for a Gaussian.

The second-moment projections follow [Cappellari (2015)](https://arxiv.org/abs/1504.05533). Independent fourth-order anisotropy follows [Richardson and Fairbairn (2013)](https://academic.oup.com/mnras/article/432/4/3361/1007826). The two Jeans equations and projection into all three velocity channels connect to [Bañares-Hernández, Read and Júlio, GravSphere2, 2026 revision](https://arxiv.org/abs/2509.24103). This module implements forward moments. Distribution positivity, non-Gaussian velocity likelihoods, membership, correlated errors, selection effects and posterior sampling require further modeling. Positive moments alone do not establish a physically realizable distribution function. Flow-based phase-space reconstruction such as [JFlow](https://arxiv.org/abs/2505.00763) is a separate research direction.

## Numerical validation

`tests/check_stellar_dynamics.cpp` differentiates the potentials and forces independently, checks Poisson's equation, and tests energy error, angular momentum and reversal in a disc plus spheroid. It compares actions and frequencies with Kepler and Hénon isochrone formulae. For a self-gravitating unit Plummer sphere the projected isotropic moments are 3π/(64√A) and 2/(35A), where A = 1 + R². The anisotropic case with anisotropy radius one has intrinsic radial moments 1/(4√A) and 3/(20A) at r = R. Direct integration of powers of A + z² gives the six independent projection checks. A power-law tracer in a point field probes separate second- and fourth-order anisotropies and a central cusp. These checks are analytic and synthetic, with no observational calibration.

## A finite cluster of interacting stars

`clusters.hpp` supplies initial conditions for physis's [direct N-body integrators](../../../foundations/physis/gravitation/include/physis/gravitation/n_body.hpp). The equal-mass Plummer sample uses the caller's random stream and takes O(N) work. Link `calx::random` for this example. The default sample has no radial cutoff. In the isotropic [Plummer distribution](https://academic.oup.com/mnras/article/475/2/2269/4791573), the density in velocity space varies as (−E)⁷ᐟ² at fixed radius. Including the speed volume element gives v²/vₑₛ꜀² distributed as Beta(3/2, 9/2).

```cpp
#include <astronomy/stellar_dynamics/clusters.hpp>
#include <calx/random/stream.hpp>

void cluster_example() {
  using namespace astronomy::stellar_dynamics;
  calx::random::Stream stream(24, 0, 1, 0);
  auto stars = virialised(plummer_cluster(32, 1, 1, stream));
  auto later = physis::gravitation::hermite(stars, 0.125, 0.002);
  auto snapshot = cluster_summary(later.system);
  auto half_mass_radius = snapshot.radius_enclosing(0.5);
}
```

- `cluster_summary` uses mass-weighted positions and velocities, discrete radii enclosing a requested fraction of total mass, and direct pair sums with no softening. Kinetic and potential energies are G times the corresponding physical energies. Each specific energy excludes self-gravity. A positive instantaneous energy alone does not establish permanent escape. `virialised` moves to the centre of mass and imposes a chosen Q = T/|U|, 0.5 by default. This rescaling changes the independent draws. Both operations cost O(N²).
- `half_mass_relaxation_time` uses 0.138 N √(rₕ³/GM) / ln Λ. Supply the Coulomb logarithm explicitly. The [Spitzer–Hart estimate and mass-spectrum corrections](https://academic.oup.com/mnras/article/442/2/1265/981746) motivate treating this as an equal-mass scale.
- `jacobi_radius` uses rⱼ³ = GM(<rⱼ)/(4Ω² − κ²) for a [circular midplane orbit](https://www.aanda.org/articles/aa/pdf/2024/06/aa48662-23.pdf) in the specified galaxy, assuming rⱼ is small compared with the orbital radius. A nonzero Plummer scale includes the satellite's [extended mass profile](https://galaxiesbook.org/chapters/IV-03.-Hierarchical-Galaxy-Formation_4-Dynamical-processes.html). Zero denotes insufficient central density for a positive solution. This diagnostic does not apply a tidal force to the Hermite integration.
- `encounter_cross_section` uses physis's impact parameter for passage within d. Use the sum of stellar radii for contact. `maxwellian_encounter_rate` returns n⟨σ(v)v⟩ per target star, given the **one-dimensional relative** velocity dispersion. For two independent populations combine their dispersions in quadrature. In a single population of identical stars halve the sum of per-target rates to count pairs once. These are local isolated-pair estimates. [FROST-CLUSTERS](https://academic.oup.com/mnras/article/531/3/3770/7689219) illustrates how evolving clusters can depart from such estimates.

`tests/check_clusters.cpp` measures the full radial CDF, speed moments, isotropy and projected velocity moments in 65,536 seeded samples. A separate 32-star run checks mass centring, virial normalization and Hermite evolution. Other checks use an unequal-mass pair, the Hill limit, the gradient of the host rotation curve and numerical integration over relative velocities. The present scope leaves regularized binaries, physical collision outcomes, stellar mass loss and long-term escape for future work. A [2026 comparison of direct and Monte Carlo evolution](https://doi.org/10.1051/0004-6361/202555307) illustrates the scale and physics needed for runaway mergers.
