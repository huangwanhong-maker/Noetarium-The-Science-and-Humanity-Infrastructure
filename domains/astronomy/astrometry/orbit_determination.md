# Preliminary orbits from a sequence of sky directions

Three accurate positions on the sky can admit two very different distances.
[Orbit determination](include/astronomy/astrometry/orbit_determination.hpp)
keeps the competing Kepler solutions, fits the full arc to each and forecasts
where to look next. The caller supplies the observations of one object,
including the observing site's position for every reception time.

## A fourth night can resolve the ambiguity

These synthetic directions include photon travel time. The observer moves
on a circular orbit of radius 1 au. The generating body follows an inclined
circle of radius 1.55 au. The estimator sees only the observation table and
the dynamical model.

```cpp
#include <astronomy/astrometry/orbit_determination.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace astronomy::astrometry;
  const KeplerModel sun{.000295912208285591, 173.14463267424}; // au, days
  constexpr double t = 15.695759034103222;
  const std::array<OrbitObservation, 3> arc{{
    {-t, {.9968017063026194, .07991469396917265, 0.},
         {-1.277720589198901, -.5809880082252895}, 1e-6, 1.4e-6, .3},
    {0., {.9393727128473789, .3428978074554513, 0.},
         {-1.147679510645657, -.4135268650430733}, 1e-6, 1.4e-6, .3},
    { t, {.8138784566625339, .5810351605373051, 0.},
         {-1.010958927519079, -.2690456078970426}, 1e-6, 1.4e-6, .3}
  }};
  const auto search = determine_orbits(sun, arc);
  for (const auto& fit : search.solutions) {
    const auto next = forecast_orbit(fit, 67., {.0682027107582846, .9976714841295313, 0.});
    std::cout << fit.residuals[1].range << " au    "
              << next.sky.ra << ' ' << next.sky.dec << " rad\n";
  }
  return search.solutions.empty();
}
```

| Range from the observer on day 0 | Right ascension on day 67 | Declination on day 67 |
|---:|---:|---:|
| 0.444422 au | 5.69482 rad | 0.131368 rad |
| 1.11927 au | 5.74613 rad | 0.0529789 rad |

Both orbits reproduce all three directions. At day 67 the predictions differ
by over four degrees. The second row agrees with the generating orbit. With
only six measurements for six state coordinates, the residuals cannot tell
which solution is correct. The order of solutions in a numerical tie may vary.

## Observation and state conventions

- Use one inertial frame and a consistent length and time system for the
  state, observer, gravitational parameter and speed of light. The
  attracting centre is stationary at the origin. Use a continuous dynamical
  time scale, with times measured relative to a nearby epoch.
- Supply three or more observations in nondecreasing reception time. Each
  `OrbitObservation` has time, site, `Direction{ra, dec}`, east and north
  standard errors, and an optional correlation strictly between −1 and 1.
  All angles are in radians. If an input error is in right ascension,
  multiply by $\cos\delta$ for the east error. A plate solution can supply
  the directions. The uncertainty model assumes independent exposures.
- `KeplerModel{gm}` predicts geometric directions at reception.
  `KeplerModel{gm, light_speed}` solves the converged Newtonian reception
  light cone. Match this choice to the observations. Supply directions
  already corrected for stellar aberration, refraction and other effects
  outside the model. The [NAIF aberration guide](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/req/abcorr.html)
  distinguishes the reception convention from stellar aberration.
- An `OrbitState` contains epoch, position and velocity. `correct_orbit`
  retains the seed epoch. `determine_orbits` expresses every fitted state
  at the reception time of row $\lfloor N/2\rfloor$ using zero-based indices.
  State and derivative components are ordered $x,y,z,v_x,v_y,v_z$.

## Which roots are searched?

The [Physis initializer](../../../foundations/physis/mechanics/include/physis/mechanics/orbit_determination.hpp)
uses Gauss's eighth-degree polynomial in the middle **central** distance.
Positive real roots start range estimates. A short-way Lambert transfer
joins the two outer positions. The two outer ranges are varied until the
transfer reproduces the middle bearing, following [Gooding](https://doi.org/10.1007/BF00049379).
The initializer retains distinct solutions with positive observer ranges.
Observer geometry matters even for one station, as discussed by
[Milani et al.](https://arxiv.org/abs/0707.4260).

The default search takes up to five rows evenly spaced by sample index and
uses all their triples, at most ten. To use specific zero-based triples, pass
a span of `std::array<std::size_t,3>` as the fourth argument to
`determine_orbits`. Each triple must have increasing indices. Every
correction uses **all observations**. For finite light speed the geometric
seed's central observation is provisionally assigned the emission epoch
$t_2-\rho_2/c$. The correction then solves each light cone separately.

Inspect the search report even if `best()` exists.

| Field | Meaning |
|---|---|
| `triplets`, `degenerate` | Number tried and number skipped for repeated times, all sites at the centre, or absolute scalar triple product of unit directions below $10^{-12}$ |
| `largest_volume` | Largest absolute scalar triple product among the tested triples |
| `no_seed` | Nondegenerate triples yielding no initializer solution, including numerical failures |
| `seeds` | Number of returned physical-range starts, before differential correction |
| `rank_deficient`, `failed` | Starts rejected for missing rank, and other failures including stalled correction |
| `merged` | Duplicate fitted states at the common epoch, retaining the lower $\chi^2$ |
| `solutions` | Remaining converged states in order of increasing $\chi^2$ |

The merge tolerances are $10^{-8}$ times the central distance for position
and $10^{-8}\max(|v|,\sqrt{\mu/|r|})$ for velocity. Close branches can
merge. Poorly separated times, coplanar bearings and large changes during
an arc can prevent initialization. Lambert winding numbers and the long
transfer are outside this search. A missing solution says little about
existence. The seed count carries no probabilistic weight. `best()` throws
for an empty search and may return a poor fit if all candidates have large
residuals. If a preliminary state is available, use
`correct_orbit(model, obs, seed)` to bypass the triple stage.

## Residuals, derivatives and local uncertainty

For site $q_i$ at reception $t_i$, let
$d=r(t_i-\tau)-q_i$, $\rho=|d|$, $n=d/\rho$ and $\tau=\rho/c$.
Newton iteration solves for the delay. The [Kepler transition](../../../foundations/physis/mechanics/include/physis/mechanics/kepler_transition.hpp)
propagates the state and its derivative by universal variables. With
$A=\partial r/\partial X$ at **fixed** emission time and emission velocity
$v$, implicit differentiation gives

$$
D_X\rho = \frac{n^T A}{1+n^Tv/c},\qquad
D_X n = \frac{A-(n+v/c)D_X\rho}{\rho}.
$$

`project_orbit` returns both derivatives. `orbit_residual` works in the
observed east, north and sight frame. In this frame let the predicted unit
vector have coordinates $(x,y,z)$ and $h=\sqrt{x^2+y^2}$. The computed
minus observed residual is

$$
\ell=\frac{\operatorname{atan2}(h,z)}{h}(x,y).
$$

Its norm is the great-circle separation even across a right ascension wrap.
The implementation uses the continuous limit at zero separation and rejects
the ambiguous antipode. It differentiates both the direction and the radial
factor. Each residual pair and its Jacobian are whitened by the Cholesky
factor of the supplied tangent covariance.

The fit uses Gauss–Newton steps with backtracking, scaling the position
and velocity column blocks separately to unit Frobenius norm. Pivoted
Householder QR rejects numerical rank below six. The default relative
pivot threshold is $10^{-11}$. The stopping criterion is the norm of
the whitened residual projected into the Jacobian's column space, with
default tolerance $10^{-6}$ and a roundoff floor $2\sqrt{\epsilon\chi^2}$.
Within a loss tie of $\sqrt{\epsilon}(1+\chi^2)$ a full step is accepted
if it more than halves that projected norm. This handles cancellation
between almost coincident directions. `UnobservableOrbit` identifies rank
failure. Stalls or exhaustion of the iteration budget throw a runtime error.

`scaled_condition` estimates $\|J_s\|_F\|J_s^+\|_F$ for the scaled
Jacobian. It has a lower bound of six and depends on the epoch. The
triangular factor supplies a covariance square root in the original
units, conditional on the adopted noise model and orbit branch.
`fit.covariance()` returns its product with its transpose, without
rescaling by reduced $\chi^2$. `forecast_orbit` transports the factor
directly. The prediction uncertainties describe the latent direction
and range. A noisy follow-up needs its own observation covariance added
in a common tangent frame.

## Numerical evidence and limits

The [C++ checks](tests/check_orbit_determination.cpp) use trigonometry for
two circular orbits, bisection for emission times and a hyperbolic-anomaly
example. They also exercise the antipode, the pole, correlated errors,
SI versus astronomical units, and failed corrections. For thirteen
synthetic observations over 88 days, the finite-light-time fit has
$\chi^2=19.818974$ with 20 degrees of freedom. Omitting light time gives
31.903749. The [independent reference](tests/orbit_reference.py) integrates
the Cartesian equations with SciPy DOP853, solves the light cone with
Brent's method and uses finite-difference least squares and an SVD. Run
`python3 tests/orbit_reference.py` from this directory to regenerate
the numerical references. The compiled checks need no Python environment.

For 200 seeded Gaussian perturbations of the same arc, the mean fitted
$\chi^2$ is 20.24. The linearized 95% prediction ellipse on day 67 contains
the true direction in 188 cases. These trials initialize the local fit on
the known branch. They test covariance propagation for this geometry.
They do not measure a survey's rate of discovering the right orbit.
For a separate 0.2-day arc the nominal range uncertainty exceeds 2 au
even with a full-rank fit. Such a linearization is a warning about weak
distance information.

This model omits perturbations, non-gravitational forces, a moving
attracting centre, gravitational delays, clock and catalogue biases,
outlier handling and association between tracklets. It excludes radial
states. Use held-out observations and examine each competing solution.
A local covariance cannot describe a curved or multimodal range distribution.

## Other methods

| Question | Approaches to consider |
|---|---|
| How can a short arc constrain distance? | [Zhang, Sang and Li (2025)](https://doi.org/10.1007/s42064-024-0251-3) analyze ill-conditioned Gooding initialization and exploit more than three bearings. [Mancini et al. (2025)](https://doi.org/10.1007/s40295-025-00529-z) recover conic geometry by polynomial continuation from five bearings in general position. |
| What if a local fit misses viable ranges? | [Systematic ranging](../../navigation/satellites/short_arc.md) in navigation profiles range and range rate explicitly. [ESA's Meerkat study (2026)](https://arxiv.org/abs/2601.13323) describes a survey application with additional priors, sampling and follow-up analysis. |
| How should a pipeline recover after a bad seed? | [TRACER (2026)](https://www.mdpi.com/2226-4310/13/6/518) studies candidate evaluation and recovery on separated observing arcs. A full operational pipeline also needs quality control and a dynamical model matched to its observing span. |
