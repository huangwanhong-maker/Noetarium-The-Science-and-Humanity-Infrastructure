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

The second-moment projections follow [Cappellari (2015)](https://arxiv.org/abs/1504.05533). Independent fourth-order anisotropy follows [Richardson and Fairbairn (2013)](https://academic.oup.com/mnras/article/432/4/3361/1007826). The two Jeans equations and projection into all three velocity channels connect to [Bañares-Hernández, Read and Júlio, GravSphere2, 2026 revision](https://arxiv.org/abs/2509.24103). This module implements forward moments. [Eddington and Osipkov–Merritt inversion](distribution.md) recovers a distribution for isotropic and selected radially anisotropic models and computes all three projected velocity profiles. Membership, correlated errors, selection effects and posterior sampling require further modeling. Positive moments alone do not establish a physically realizable distribution function. Flow-based phase-space reconstruction such as [JFlow](https://arxiv.org/abs/2505.00763) is a separate research direction.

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

`tests/check_clusters.cpp` measures the full radial CDF, speed moments, isotropy and projected velocity moments in 65,536 seeded samples. A separate 32-star run checks mass centring, virial normalization and Hermite evolution. Other checks use an unequal-mass pair, the Hill limit, the gradient of the host rotation curve and numerical integration over relative velocities. Physical collision outcomes, stellar mass loss and long-term escape remain outside the model. A [2026 comparison of direct and Monte Carlo evolution](https://doi.org/10.1051/0004-6361/202555307) illustrates the scale and physics needed for runaway mergers.

## Birth masses and close encounters

`MassSpectrum` in [populations.hpp](include/astronomy/stellar_dynamics/populations.hpp) normalizes a piecewise power law dN/dm ∝ m⁻ᵅ by number and keeps its density continuous at each break. It provides the density, CDF, inverse CDF and moments, including the logarithmic limiting cases. The default `MassSpectrum::kroupa()` uses stellar masses from 0.08 to 100 M☉ with slopes 1.3 below 0.5 M☉ and 2.3 above, following [Kroupa (2001)](https://adsabs.harvard.edu/pdf/2001MNRAS.322..231K#page=4). Set the upper cutoff explicitly for a particular population. The resulting high-mass tail strongly affects the second moment.

```cpp
#include <astronomy/stellar_dynamics/populations.hpp>
#include <astronomy/stellar_dynamics/encounters.hpp>
#include <calx/random/stream.hpp>

void encounter_example() {
  using namespace astronomy::stellar_dynamics;
  calx::random::Stream stream(123, 6, 5, 0);
  auto stars = virialised(plummer_population(8, MassSpectrum::kroupa(8), 0.1, 1, stream));
  auto end = regularized_encounter<8>(stars, 5, 7, 0.1);
  auto snapshot = cluster_summary(end.stars);
}
```

`plummer_population` converts the sampled masses with the supplied GM per mass unit (0.1 above). The actual sum sets the velocity scale. Neither position nor the shape of the velocity distribution depends on individual mass. This initializes an unsegregated model. A few massive objects can dominate its fluctuations.

[encounters.hpp](include/astronomy/stellar_dynamics/encounters.hpp) uses [Kustaanheimo–Stiefel regularization of a binary](https://www.cambridge.org/core/journals/international-astronomical-union-colloquium/article/direct-integration-methods-of-the-nbody-problem/2B4A174D24302BB47518409CADA352D3). One caller-selected pair stays in KS coordinates while its centre of mass and all other stars use Cartesian positions and velocities. Every other star feels both components. The difference in their external accelerations perturbs the relative orbit, and the mass-weighted sum accelerates the centre of mass. DOP853 advances all variables in the same transformed time ds = dt/r. A dense-output event ends the integration at the requested signed physical duration. The output includes step counts, the KS constraint defect and the difference between the pair's Cartesian and evolved specific orbital energies.

Choose scaled units with typical distances, velocities, masses and times near unity because the same tolerance controls absolute and relative error. The pair is fixed and the system size is a compile-time parameter. This is a local O(N²) force calculation for small systems. A simultaneous close approach elsewhere is unregularized. There is no automatic pair switching, chain treatment, contact law or orbit-averaged relaxation. Large-cluster applications use approaches such as [PeTar](https://academic.oup.com/mnras/article/497/1/536/5867779) and [CMC](https://doi.org/10.3847/1538-4365/ac2edf).

[Encounter checks](tests/check_encounters.cpp) close a Kepler orbit with rₚ/a = 10⁻⁹ to within 10⁻¹⁰ in scaled position and velocity. They compare a perturbed binary against direct Cartesian DOP853 as tolerance decreases and compare eight unequal masses against direct Hermite integration. They also check time reversal, conserved quantities and energy drift in short runs at N = 16, 32 and 64. For each N, 32 equal-mass Plummer draws give an increasing mean half-mass relaxation **estimate** with ln Λ = ln(0.4 N). Measuring relaxation directly would require much longer integrations.

Run `check_astronomy_encounters --extended` to follow the redistribution of energy over one Plummer time unit √(a³/GM). For each N, the test pools individual stars from 32 seeded, virialized clusters. Both the Plummer scale and the total GM equal one. At N = 16, 32 and 64, the median absolute change in stellar specific energy is respectively 0.02214, 0.01946 and 0.01575. The largest relative drift of total energy across all 96 Hermite integrations is 1.08 × 10⁻⁷ or less. Individual energies include the instantaneous potential of the other stars. The short-time changes include fluctuations of the mean field and depend on the sampled clusters.

## Action distributions and their velocity moments

`ExponentialPopulation` is the exponential case of the [spherical family of Pascale et al. (2019)](https://arxiv.org/abs/1904.08447) in a prescribed spherical field. Its density per six-dimensional phase volume is

f(J) = η² exp[−(Jᵣ + ηL)/J₀] / [2(2πJ₀)³], with L = Jθ + |Jφ|.

The angle volume is (2π)³. The factor of two accounts for both signs of Jφ. This gives unit total tracer number. Independent exponential draws have means J₀ for Jᵣ and J₀/η for Jθ and |Jφ|. The random sign produces zero net rotation. For a complete sample of exact independent actions in the given field, maximum likelihood yields J₀ = mean(Jᵣ) and η = 2 mean(Jᵣ)/mean(L). A spatially selected survey or a sample with measurement errors needs a different likelihood. The field is held fixed and the tracer does not contribute to its gravity.

```cpp
#include <astronomy/stellar_dynamics/populations.hpp>

auto local_prediction(std::span<const astronomy::stellar_dynamics::Actions> sample) {
  using namespace astronomy::stellar_dynamics;
  auto model = ExponentialPopulation::fit(sample);
  SphericalPotential field{isochrone(1, 0.5)};
  return model.at(field, 1, 40);
}
```

Convert `spherical_actions` results with `population_actions`, or use `model.draw(stream)` to simulate actions directly. The latter leaves orbital phases unspecified. `at` integrates the density, radial variance and one-component tangential variance over the local bound velocity sphere. Increase the Gauss–Legendre order for narrow velocity distributions and check convergence. The [gallery data generator](figure_populations.cpp) samples radii 0.03 to 30 in a unit-GM isochrone of scale 0.5, with J₀ = 0.6 and η = 0.5, 1 and 2. The reported β = 1 − σₜ²/σᵣ² measures radial bias. Even η = 1 need not imply isotropy in this field.

[Population checks](tests/check_populations.cpp) verify analytic mass moments, continuity, inverse sampling and the mean of 100,000 masses. They test recovery of both action parameters from 50,000 draws, normalization in action space, isotropy and density against independent one-dimensional quadrature in a Kepler field, and consistency with the spherical Jeans pressure gradient in an isochrone.
