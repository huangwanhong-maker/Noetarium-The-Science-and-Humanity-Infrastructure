# Bright standard sirens

[`sirens.hpp`](include/astronomy/gravitational_waves/sirens.hpp) combines
gravitational-wave (GW) distance information with a measured host redshift
to infer H₀. The likelihood conditions on a fixed number of detections,
accounts for selection, and allows a shared amplitude calibration.
Velocities are km/s, luminosity distances are Mpc, and H₀ is in km/s/Mpc.

## Where this fits

The [first GW170817 inference](https://arxiv.org/abs/1710.05835) and
[updated source analysis](https://doi.org/10.1103/PhysRevX.9.011001) are
examples with a known host. The [GWTC-4.0 analysis](https://arxiv.org/abs/2509.04348)
discusses combined GW and electromagnetic selection. The 2026
[GWTC-5.0](https://arxiv.org/abs/2605.27227) and
[GWTC-6.0](https://arxiv.org/abs/2612.23218) analyses add statistical galaxy
associations and source-mass information. This implementation covers identified
hosts with independent Gaussian measurements of cosmological cz. It excludes
galaxy-catalog incompleteness, mass-population inference and searches for
modified GW propagation. Its distance-only reduction requires all other
source parameters to have been marginalized consistently.

## Reproduce a historical GW170817 measurement

Run from the repository root.

```sh
python3 data/acquisition/fetch.py gw170817-low-spin
python3 domains/astronomy/gravitational_waves/tests/extract_gw170817.py
```

The [manifest](../../../data/registry/gw170817-low-spin.json) specifies
[LIGO-P1800061-v11](https://dcc.ligo.org/LIGO-P1800061/public/), the
low-spin PhenomPNRT posterior at the counterpart sky position.
[The extractor](tests/extract_gw170817.py) verifies the decompressed hash,
reads the named distance column and preserves all 3,952 draws in the cache.
Link `astronomy::gravitational_waves`.

```cpp
#include <array>
#include <fstream>
#include <iostream>
#include <vector>
#include <astronomy/gravitational_waves/sirens.hpp>

int main() {
  namespace gw = astronomy::gravitational_waves;
  std::ifstream in("data/cache/gw170817-low-spin/distances.txt");
  std::vector<double> distances, grid;
  for (double d; in >> d;) distances.push_back(d);
  for (int i = 0; i <= 1400; ++i) grid.push_back(20 + .1*i);
  const std::array events{gw::SirenEvent::volume_prior({3017,166}, distances)};
  const auto sample = gw::SirenPopulation::euclidean(30000., 150.);
  const auto p = gw::hubble_posterior(sample, events, grid);
  std::cout << p.mode() << " " << p.quantile(.5) << "\n";
}
```

The historical Hubble-flow estimate was 3017 ± 166 km/s, from a recession
velocity of 3327 ± 72 and a peculiar velocity of 310 ± 150 km/s.
`HostVelocity::corrected` implements the low-redshift subtraction and
propagates an optional correlation coefficient. This example uses the
rounded historical values. More recent [DESI observations of the host group](https://doi.org/10.3847/1538-4357/ae4b37)
show why the peculiar-velocity model matters. The example does not include
afterglow constraints, a revised host velocity or extra calibration uncertainty.

The prior is uniform in log H₀ on [20, 160]. The mode is **70.2**. The grid
cells forming the 68.3% highest-density region have centers from 62.75 to
88.55. The [published result](https://doi.org/10.1103/PhysRevX.9.011001)
quotes a mode of 70 and bounds 62 and 89. The posterior is asymmetric.
Its median is **77.85** and its equal-tailed 68% interval is 67.49–98.57.
The number of effective importance draws near the mode is about 1,794.

## Likelihood and selection

Write g for a positive multiplier on the nominal waveform amplitude,
consistent with [the detector calibration convention](calibration.md).
The GW analysis infers a nominal distance r = D_L/g. At fixed expansion
shape put u(z) = H₀ D_L(z) in km/s. The likelihood depends on H₀ g, so
absolute gain uncertainty does not average away across a catalog.

`SirenPopulation::flrw` takes a [physis universe](../../../foundations/physis/gravitation/include/physis/gravitation/universe.hpp),
an upper redshift, a probability of GW detection as a function of r, an
optional merger-rate history R(z), and optional independent host
identification probability Q(z). The latter two default to one.
The reference Hubble rate cancels. Normalizing the observer-frame redshift
density once gives

```text
p(z) ∝ R(z) (dVc/dz) / (1+z)
β(H₀,g) = ∫ p(z) Q(z) Pdet(u(z)/(H₀g)) dz
```

For each event supply `DistanceDraw{mpc, log_prior, weight}`. The original
parameter-estimation prior π(r) is a **density per Mpc** up to a common
constant. The optional weights are posterior masses. At each draw invert
u(z) = H₀ g r. Following the [selection likelihood of Mandel, Farr and
Gair](https://arxiv.org/abs/1809.02063), an event contributes

```text
I(H₀,g) ∝ Σ draws weight × Gaussian(v_host | cz, σ)
             × p(z) Q(z) × H₀ g / [u′(z) π(r)]
catalog likelihood = Σ gains P(g) × β(H₀,g)^(−N) × Π events I(H₀,g)
```

The H₀ g / u′ factor is the redshift-to-distance Jacobian.
`SirenEvent::reweight` gives log I up to constants and the Kish effective
sample size. The latter ignores chain autocorrelation. The posterior's
`minimum_effective_draws` takes the smallest value across events and all
positive-weight gains at each H₀. Small values or missing prior support
require better event samples. For deterministic quadrature this quantity
only describes weight concentration.

* If a GW trigger is determined by the data entering the likelihood, its
  detection rule is already satisfied. Pdet then enters the denominator
  only. Q represents a distinct stochastic host-identification step and
  enters both integrals. The model assumes redshift measurements are
  unbiased conditional on identification.
* In the Euclidean option the horizon is instead a deterministic cutoff on
  **true nominal distance**, imposed in both integrals. The population is
  uniform in volume out to a fixed flow velocity V. For H₀ g R < V the
  selected fraction is (H₀ g R/V)³. When the GW prior is proportional to
  r² and all samples are inside the horizon, both volume factors and the
  Jacobian cancel against the interim prior and selected fraction. This is
  why the illustrative 150 Mpc horizon drops out of the historical check.
* `SharedGain{amplitude, weight}` represents a common scalar calibration
  draw for the entire catalog. The likelihood averages after multiplying
  event terms. Use a prior appropriate to the catalog conditioning and
  avoid double counting calibration already in the GW posteriors. Detector-
  and frequency-dependent errors belong in the underlying strain analysis.
* `SirenEvent::from_log_likelihood(host, mpc, evaluate)` integrates a GW
  log likelihood on increasing distance nodes, including the widths of
  nonuniform intervals. A callable may wrap
  [`Coherent::log_marginal_phase`](include/astronomy/gravitational_waves/coherent.hpp).
  Marginalize nuisance views with appropriate prior weights before using
  that curve for a host. A fit at a single orientation is conditional.
* `SirenEvent::log_distance` represents a synthetic Gaussian error in log
  distance using a log-flat interim prior and Gauss–Legendre quadrature
  over ±8 standard deviations. Use the same observable and noise model
  to compute Pdet.

## Checks and boundaries

The FLRW integral uses composite Simpson quadrature in redshift and a cubic
inverse distance spline. The Jacobian uses the analytical curvature factor.
The implementation stays on the branch of increasing transverse distance.
Refine the redshift, event and H₀ grids, especially for rapid selection
transitions or narrow host uncertainties. The prior defaults to 1/H₀ on
the supplied grid. `HubblePrior::uniform` selects a constant density.
The returned density is piecewise linear, normalized with the trapezoidal
rule. Check for posterior mass at the limits before quoting intervals.
The catalog assumes one observing population, fixed detected count,
conditional independence given the gain, and an expansion shape independent
of H₀. A rate likelihood or multiple observing runs require additional terms.

[The C++ checks](tests/check_sirens.cpp) exercise prior cancellation,
calibration, the Einstein–de Sitter inverse, host selection, grid refinement,
and the historical posterior when the cached extraction is available.
[Independent Python reference generation](tests/fixtures/siren_reference.py)
uses Astropy 7 and SciPy 1.15 to integrate **directly over redshift** for
two synthetic events in a curved cosmology with a varying merger rate,
host selection, noisy GW threshold and two possible shared gains. The
largest fractional discrepancy in posterior densities is 1.2 × 10⁻¹⁰.
Run the script with the cache's `distances.txt` path to also calculate
the direct Euclidean convolution for GW170817.

The prior-predictive test draws 256 catalogs of six detected events each.
H₀ is uniform from 50 to 90 and one gain per catalog equals 0.97 or 1.06
with probabilities 0.6 and 0.4. Sources follow a constant comoving
source-time rate up to z = 0.07 in Einstein–de Sitter geometry. Their
log-distance errors have σ = 0.16. Selection requires the same noisy
distance estimate used by the likelihood to fall below 130 Mpc. Host
velocity errors have σ = 550 km/s. The nominal 68% and 95% intervals
covered 70.31% and 95.70% of the injections. These checks assess the
stated measurement and selection model. Real survey completeness needs
its own injection and counterpart studies.
