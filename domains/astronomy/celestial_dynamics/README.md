# Resonance and orbital frequencies

`astronomy::celestial_dynamics` is a C++20 header-only target. It asks whether a critical angle winds around the circle, whether two bodies sharing a mean motion show a recognisable 1:1 configuration, and which frequencies dominate the motion over a specified interval. All angles are in radians.

## Existing methods and additions

| Question | Existing infrastructure | Added here |
|---|---|---|
| Which planets exchange eccentricity and inclination? | [Laplace–Lagrange theory](../../../foundations/physis/gravitation/include/physis/gravitation/secular.hpp) for small eccentricities and inclinations, away from mean-motion resonance | [Critical arguments](include/astronomy/celestial_dynamics/resonance.hpp) from orbital elements, including multi-body combinations and nodal terms |
| What happens near a libration point? | [Restricted three-body dynamics](../../../foundations/physis/mechanics/include/physis/mechanics/restricted_three_body.hpp), including symmetric periodic orbits, continuation, stability indices and manifold seeds | [Direct co-orbital histories and a separate averaged Hamiltonian](include/astronomy/celestial_dynamics/coorbital.hpp) for the 1:1 resonance |
| Which oscillations persist? | [Newtonian systems, Wisdom–Holman, Hermite and MEGNO](../../../foundations/physis/gravitation/include/physis/gravitation/n_body.hpp) | [Numerical frequency analysis](include/astronomy/celestial_dynamics/frequency_map.hpp) of a complex orbital series, with joint amplitude estimates and a two-window drift measure |

This module diagnoses co-orbital and quasi-periodic motion. The [navigation note](../../navigation/theory/astrodynamics.md) covers station-keeping, transfer optimisation and orbit determination.

## A worked example

For the circular restricted problem take the distance between primaries, their combined gravitational parameter and their angular speed as one. The period of the primaries is $2π$. The smaller mass fraction is $μ$. States are barycentric, in rotating axes, with the star at $(-μ,0,0)$ and the planet at $(1-μ,0,0)$.

```cpp
#include <astronomy/celestial_dynamics/coorbital.hpp>
#include <astronomy/celestial_dynamics/frequency_map.hpp>
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

int main() {
  namespace cd = astronomy::celestial_dynamics;
  constexpr double mu = 1e-4, a = 1.000001, dt = 0.25;
  constexpr double theta = std::numbers::pi / 3;
  const double c = std::cos(theta), s = std::sin(theta);
  const double u = std::sqrt((1 - mu) / a) - a;
  const auto history = cd::follow_coorbital(mu, {a*c - mu, a*s, 0, -u*s, u*c, 0}, dt, 8192);
  if (cd::coorbital_family(history.angle) != cd::CoorbitalFamily::leading_tadpole) return 1;

  // This small libration stays away from the angle discontinuity.
  std::vector<std::complex<double>> displacement;
  for (double x : history.sigma) displacement.emplace_back(x - theta);
  const auto fit = cd::frequency_analysis(displacement, dt);
  if (fit.lines.empty()) return 2;
  const double slow = std::abs(fit.lines.front().omega);
  return std::abs(slow - 0.026) < 0.0001 ? 0 : 3;
}
```

For a separate frequency map, run a grid of initial conditions through the desired propagator and call `frequency_drift` on each complex time series, for example $e^{iλ}$ for mean longitude or $e\,e^{iϖ}$ for the eccentricity vector. This avoids discontinuities from wrapping angles. Keep the cadence, duration, taper and choice of observable fixed across the grid.

## Interpretation and scope

### Critical arguments

`critical_angle({{outer,3,-1},{inner,-2}})` evaluates $3λ_o-2λ_i-ϖ_o$. Each term holds a `physis::mechanics::Elements` and integer coefficients of mean longitude $λ=M+ω+Ω$, periapsis longitude $ϖ=ω+Ω$ and node $Ω$. The result is wrapped to $[-π,π]$. Use prograde elliptic orbits referred to common axes at a common epoch. A circular orbit retains its mean longitude, while a harmonic explicitly requiring its periapsis is rejected. The sum of coefficients must vanish and the total nodal coefficient must be even. These symmetry rules do not guarantee a dynamically important harmonic. See [MacDonald et al. on multi-planet resonances](https://arxiv.org/abs/2307.06171).

`analyse_angle` unwraps successive principal differences. Its geometric criteria are explicit screening choices for finite records.

* An observed step of at least $π/2$ flags possible undersampling. A whole turn between samples can escape this test. Repeat with finer sampling.
* A span at most `stationary_tolerance` (default $10^{-10}$) is stationary. Libration requires a span below $2π$ and at least three alternating traversals between the two outer quarters of that span. Circulation requires at least two net turns and only one such traversal.
* All other records stay unresolved. The centre and half-range are the midpoint and half-span of the unwrapped extrema. Outliers can move both. Compare subintervals, especially for intermittent trapping or noisy elements. [Jensen and Millholland](https://arxiv.org/abs/2208.05423) study the amplitude bias caused by measurement noise.

### Co-orbital motion

`follow_coorbital` integrates with physis's DOP853 flow and samples $σ=λ-λ_p$ at times $0,Δt,\ldots,(N-1)Δt$. It shifts to the star and adds the rotating frame velocity $\hat z\times r$ before computing osculating elements. The maximum Jacobi error and minimum planet distance refer to sampled instants. The caller can pass `physis::dynamics::FlowOptions` to change integration tolerances.

`coorbital_family` compares the centre of a librating interval to the classical centres with a default tolerance of $π/6$. A leading or trailing tadpole stays clear of conjunction and opposition around $+π/3$ or $-π/3$. A horseshoe crosses opposition alone, a quasi-satellite crosses conjunction alone. A near-zero libration also calls for a separate check of separation and planetocentric binding. The centre can shift with eccentricity and inclination, and compound and changing regimes can elude this screen. [Pan and Gallardo (2025)](https://arxiv.org/abs/2410.20015) map displaced equilibria and identify resonance-influenced circulators. [Cortese et al. (2025)](https://link.springer.com/article/10.1007/s11071-025-11171-7) model transitions statistically.

`average_coorbital(mu, a, e, inclination, argp, sigma)` evaluates a level of the single-planet, frozen-element Hamiltonian adapted from [Fenucci et al. (2026 preprint), equations 1–3](https://arxiv.org/pdf/2605.27683). The planet is on a unit circle. With $p$ its position and $r$ the particle's heliocentric position,

$$
R=\frac{1}{2π}\int_0^{2π}\left(\frac{1}{|r-p|}-r\cdot p\right)dM,
\qquad K=-\frac{1-μ}{2a}-\sqrt{(1-μ)a}-μR.
$$

The code returns $R$, $K$, $∂K/∂σ$ and quadrature diagnostics. Inspect contours in $(σ,a)$ at fixed $e,i,ω$ for the short-term resonant structure. The approximation omits other planets, changes in the slow elements and close-encounter dynamics. The average uses periodic trapezoidal grids in eccentric anomaly $E$, with $dM=(1-e\cos E)dE$, doubling from 32 to at most 65,536 nodes. Both $R$ and its angular derivative must change by at most `tolerance` times one plus their respective magnitudes. This is a convergence diagnostic. A separate geometric test requires positive minimum sampled distance minus $(a+1+e)π/N$, using a bound on relative speed per unit $E$. Singular or unresolved integrals throw `std::domain_error`.

### Numerical frequency analysis

`frequency_analysis(samples, dt, max_lines, taper, tolerance)` follows [Laskar's frequency map analysis](https://arxiv.org/abs/math/0305364). Use at least eight equally spaced complex samples. The default squared Hann weight can be replaced by `Taper::exponential`, proportional to $\exp[-1/(1-x^2)]$ on $-1<x<1$. [Tong and Li (2026 preprint)](https://arxiv.org/abs/2608.02182) discuss convergence under explicit regularity and nonresonance hypotheses. No asymptotic rate is assumed here.

A zero-padded calx FFT locates the strongest sampled peak. A bracketed root of the continuous periodogram derivative refines the frequency. Weighted Gram–Schmidt projection and triangular solution fit the complex amplitudes jointly, with phase at the first sample. The fit stops at the line limit, the relative weighted RMS tolerance, or an unresolved peak. Flat spectra, failed brackets and proposed peaks closer than $2π/[(N-1)Δt]$ to a retained peak set `unresolved`. A blended pair can still produce a single apparent peak. A zero signal has no identifiable frequency and raises `std::domain_error`.

`frequency_drift` compares the strongest peaks in disjoint equal halves and drops the middle sample when the length is odd. The signed difference is wrapped to the Nyquist interval. For a real series the two conjugate peaks can exchange rank. Use a complex observable to track direction, and check that the same physical mode dominates both halves. Finite frequency drift can also reflect beating or integration error. [Stalport et al. (2022)](https://www.aanda.org/articles/aa/pdf/2022/08/aa42809-21.pdf) illustrate the related mean-motion diagnostic in exoplanet systems.

## Hierarchical triples

[The second wave](include/astronomy/celestial_dynamics/hierarchical.hpp) follows a close binary and a distant companion over secular times. [Physis](../../../foundations/physis/mechanics/include/physis/mechanics/perturbations.hpp) already implements the fixed-plane quadrupole limit. The [symbolic benchmark](../symbolic/README.md) studies tides with a prescribed reduced model. Here the two planes torque each other, the outer eccentricity can evolve at octupole order, and both circular and inclined orbits use the same vector equations.

```cpp
#include <astronomy/celestial_dynamics/hierarchical.hpp>

int main() {
  namespace cd = astronomy::celestial_dynamics;
  // GM0, GM1, GM2, inner and outer semimajor axes, multipole order, light speed
  const cd::HierarchicalTriple model(0.7, 0.3, 0.25, 1, 16, cd::TripleOrder::octupole, 300);
  // Each orbit specifies eccentricity, inclination, node and argument of periapsis.
  const auto x = cd::triple_state({0.2, 1.25, 0.1, 0.4}, {0.37, 0.25, 0.9, 0.1});
  const auto first = model.inspect(x);
  const auto final = model.inspect(model.evolve(x, 10 / first.secular_rate));
  return final.constraint_error < 1e-9 ? 0 : 1;
}
```

Use one consistent system of units for lengths, times, gravitational parameters and the speed of light. The default model is Newtonian quadrupole. Passing a finite positive light speed adds the inner Schwarzschild precession. The example uses dimensionless units. The two Jacobi displacements run from body 0 to body 1 and from the inner barycentre to body 2. `GM1 = 0` selects a massless inner test body. Interchanging bodies 0 and 1 requires reversing their relative position, velocity and eccentricity vector.

### Equations and diagnostics

The 12 components of `TripleState` are $(j_1,e_1,j_2,e_2)$, two pairs of three-vectors. Each eccentricity vector points towards periapsis and $j_k=\sqrt{1-|e_k|^2}\,\hat n_k$ points along the orbital angular momentum. The Hamiltonian follows [Liu, Muñoz and Lai (2015), equations 4–16](https://arxiv.org/pdf/1409.6717). Divide the averaged interaction energy by the inner circular angular momentum $L_1$ to get $h$ in inverse time. The massless limit is taken after this cancellation. Calx differentiates $h$ with respect to all twelve components. Each orbit then obeys

$$
\dot j_k=\frac{L_1}{L_k}(\nabla_{j_k}h\times j_k+\nabla_{e_k}h\times e_k),\qquad
\dot e_k=\frac{L_1}{L_k}(\nabla_{e_k}h\times j_k+\nabla_{j_k}h\times e_k).
$$

The octupole uses the outer eccentricity vector directly, so its torque remains defined at zero eccentricity. Equal inner masses cancel the octupole. The optional extra term $-3n_1 G(m_0+m_1)/(a_1 c^2 |j_1|)$ in $h$ gives the prograde periapsis advance of the isolated inner binary.

`inspect` returns the eccentricities, mutual inclination, energy $h$, normalised total angular momentum $j_2+(L_1/L_2)j_1$ and maximum absolute violation of $|j_k|^2+|e_k|^2=1$ and $j_k\cdot e_k=0$. It also reports four scale diagnostics. Here $e_k$ denotes the eccentricity magnitude, $n_k$ the mean motion, $M=m_0+m_1$ and $α=a_1/a_2$.

| Field | Meaning |
|---|---|
| `secular_rate` | $κ=n_1 (m_2/M)α^3/(1-e_2^2)^{3/2}$. The time $1/κ$ gives the scale of the evolution. Actual cycle periods depend on initial conditions. |
| `octupole_strength` | $[(m_0-m_1)/M]αe_2/(1-e_2^2)$, also reported in quadrupole mode for comparison |
| `single_averaging_parameter` | $κ/n_2$, a measure of the change possible during the outer motion |
| `radial_ratio` | $a_1(1+e_1)/[a_2(1-e_2)]$, the inner apoapsis relative to the outer periapsis |

`evolve` checks initial consistency and radial nesting at both endpoints. For histories and event searches use the same field with `physis::dynamics::flow_through<12>` or `flow_until<12>` and inspect intermediate states as in the tests. The solver does no projection back onto the constraints.

Both the separation ratio and the single-averaging parameter should be small. Check extreme eccentricity, rapid precession and trajectories approaching orbit crossing with single averaging or direct integration. Nesting and conserved quantities alone cannot establish physical accuracy. The model leaves out dissipation, tides, spins, relativistic couplings between the two orbits and fluctuations on the orbital timescales. [Grishin et al.](https://arxiv.org/abs/1808.02030) examine the breakdown of double averaging. [A 2026 preprint on short-range forces](https://arxiv.org/abs/2606.19456) studies extreme eccentricity outside this approximation, and [a separate 2026 derivation](https://arxiv.org/abs/2610.14505) treats relativistic cross terms and quadrupole-squared effects.

### Independent checks

[The hierarchical checks](tests/check_hierarchical.cpp) include an average of the instantaneous Legendre terms on a $128\times128$ grid in the two mean anomalies. They independently check both multipoles, the test-particle limit, equal-mass cancellation, finite outer recoil and angular momentum and energy conservation.

For an initially nearly circular inner binary at quadrupole order without relativity, put $u=\cos I_0$, $η=L_1/(L_2\sqrt{1-e_2^2})$ and $y=e_{1,\max}^2$. Conservation of total angular momentum gives $\sqrt{1-y}\cos I=u+ηy/2$. Substitution into the quadrupole energy at $ω_1=π/2$ yields

$$
η^2 y^2 + (3+4ηu+η^2/4)y - (3-ηu-5u^2)=0.
$$

The test compares the growing branch to the first maximum located by event integration. A separate full Newtonian three-body run uses $Gm=(0.5,0.5,1)$, $a=(1,16)$ and initial inner eccentricity 0.12. At one secular time the eccentricity-vector difference is about 0.00234. This finite difference includes short-period structure that the secular calculation removes. It is specific to this initial state.

## Resonance and frequency checks

From the repository root, with the astronomy checks enabled, build and run `check_astronomy_celestial_dynamics`. The [test program](tests/check_celestial_dynamics.cpp) needs no catalogue or network.

* The circular coplanar average at $a=1$ reduces to $R=(2-2\cos σ)^{-1/2}-\cos σ$. At $σ=π/3$ its value is $1/2$, slope zero and curvature $9/4$.
* An independent 40-decimal quadrature in true anomaly $ν$ gives $R=1.19250901831757765315$ at $a=1.002,e=0.14,i=10°,$ $ω=285°,$ $σ=0.55$. Use $r=a(1-e^2)/(1+e\cos ν)$, $θ=M+ω-σ$, $r\cdot p=r[\cos(ω+ν)\cos θ+\cos i\sin(ω+ν)\sin θ]$ and $dM/dν=(1-e^2)^{3/2}/(1+e\cos ν)^2$. The tests also exercise an exact collision between quadrature nodes.
* The direct propagations produce both tadpoles, a horseshoe and a quasi-satellite candidate. The small tadpole's dominant frequency is tested against the [linearised slow mode](https://academic.oup.com/mnras/article/434/2/1376/1069286), $ω_s^2=(1-\sqrt{1-27μ(1-μ)})/2$.
* Synthetic series check the signs, amplitudes and drift of off-grid frequencies, a change through Nyquist, wrapped angles and unresolved cases. No observed asteroid classification or long-term stability forecast is validated by these synthetic tests.
