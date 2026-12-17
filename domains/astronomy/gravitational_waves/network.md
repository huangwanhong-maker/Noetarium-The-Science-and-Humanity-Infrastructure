# Gravitational-wave detector networks

For the two-site GW150914 example and three-site coverage experiment, see [coherent inference](coherent.md). The [calibration](calibration.md) and [tidal waveform](tides.md) guides describe the detector and source models.

[`network.hpp`](include/astronomy/gravitational_waves/network.hpp) extends the
[existing detector geometry](include/astronomy/gravitational_waves/detectors.hpp) in
`astronomy::gravitational_waves`. It answers two questions. Which directions agree with
the measured arrival times? Given a direction, can two tensor polarizations account
for the complex detector strains?

The existing [GW150914 check](tests/check_gravitational_waves.cpp) measures individual
matched-filter peaks with tyche and compares a time difference with the published delay.
This module adds network statistics. Its [checks](tests/check_network.cpp) use analytic
cases and synthetic injections and need no cached strain data.

## Timing triangulation

Give one Gaussian arrival estimate per detector, in seconds relative to a nearby common
epoch. The `time` field of `tyche::time_series::FilterPeak` uses seconds relative to
the input series. Correct for different segment starts before combining detectors.
`timing_precision(ρ, σ_f)` estimates 1/(2πρσ_f) seconds at high signal-to-noise ratio ρ.
The effective bandwidth σ_f is the standard deviation of frequency weighted by the
template power divided by the noise power spectral density.
[Fairhurst (2009)](https://arxiv.org/abs/0908.2356) discusses calibration and waveform
errors omitted by this estimate.

For a source direction n in the rotating Earth frame and site positions rᵢ in metres,
the model is tᵢ = t₀ − n·rᵢ/c. Supply the full positive definite covariance C of
**arrival times** in seconds squared, or use `independent_errors` with standard deviations.
Ordering must match the detector list. For C = LLᵀ, the code whitens the observed
times after subtracting the geometric delays and profiles the common epoch against
L⁻¹1. With fixed covariance and a uniform epoch prior this gives the same relative
sky likelihood as marginalizing t₀. The covariance can include a shared timing error.
A fit to all pairwise time differences would require their induced correlations.

```cpp
#include <array>
#include <vector>
#include <astronomy/gravitational_waves/network.hpp>

namespace gw = astronomy::gravitational_waves;

gw::TimingMap localize(const std::vector<double>& times, double greenwich_sidereal) {
  const std::vector sites{gw::hanford(), gw::livingston(), gw::virgo()};
  const auto covariance = gw::independent_errors(std::array{0.0006, 0.00055, 0.0008});
  const std::array events{gw::TimingEvent(sites, times, covariance, greenwich_sidereal)};
  return gw::timing_map(events, 720, 360);
}
```

Angles are in radians. The grid is uniform in right ascension and sine of declination,
so each cell has equal solid angle. With an isotropic sky prior the cell mass is
proportional to exp(−χ²/2) evaluated at the cell centre. `pixels.front()` is the
best sampled direction. `credible_area(0.9)` returns the area in **steradians**
of the highest-probability whole pixels reaching 90% mass. Multiply by (180/π)²
for square degrees. Increase both grid counts until the area and peaks stabilize.
Very narrow arcs or modes near a pole may need a much finer grid.

Two sites generally admit a ring and three sites a reflection ambiguity.
[Fairhurst (2010)](https://arxiv.org/abs/1010.6192) develops network triangulation.
For independent repeated observations **known to share one direction**, pass one event
per epoch. Each event uses its own Greenwich sidereal angle, fitted arrival time and
covariance. The scores add before sky normalization. This tests the role of Earth
rotation in timing. [Li & Hannuksela (2026)](https://arxiv.org/abs/2604.16561)
study repeated lensed signals with BAYESTAR. Identifying related events, lensing
magnifications and image phases are outside this calculation.

## Coherent and null streams

For each Fourier coefficient, the detector data d obey

dᵢ(f) = exp(−2πif Δtᵢ) [Fᵢ₊ h₊(f) + Fᵢ× h×(f)] + noise.

The signs use the existing `lateness` function and the Fourier convention
exp(−2πift). `NetworkResponse` removes the travel phase, whitens both the data and
the two antenna columns with the Cholesky factor, and uses calx's column-pivoted
Householder QR. In a network of N detectors with numerical rank r, the first r
orthogonal coordinates carry the coherent signal. The other N−r form null streams.
This follows [Wen & Schutz (2005)](https://arxiv.org/abs/gr-qc/0508042) and the
[coherent projection approach of X-Pipeline](https://arxiv.org/abs/0908.3665).

```cpp
#include <array>
#include <complex>
#include <astronomy/gravitational_waves/network.hpp>

namespace gw = astronomy::gravitational_waves;

gw::NetworkProjection assess(const std::array<std::complex<double>, 3>& strain,
                             const std::array<double, 3>& rms, double hz,
                             double ra, double dec, double sidereal) {
  const std::array sites{gw::hanford(), gw::livingston(), gw::virgo()};
  const auto n = gw::towards(ra, dec, sidereal);
  const gw::NetworkResponse response(sites, n, 0., gw::independent_errors(rms));
  return response.project(hz, strain);
}
```

Use calibrated complex Fourier coefficients with a common time origin and normalization.
The input covariance is for **one quadrature after time alignment**. Real and imaginary
noise must have equal real covariance and be independent. Per-quadrature rms values
therefore depend on the transform normalization and segment window. Rebuild the response
when the noise or source direction changes. A general complex noise cross-spectrum
requires a different whitening model.

`coherent_energy` and `null_energy` sum to the squared whitened norm. At rank two,
`polarisations` gives the recovered complex plus and cross components. Below rank two
the pair is unidentifiable, so this optional result is empty. The rank tolerance is
relative to the leading QR pivot. Near degeneracies, inspect its effect before using
amplitudes. With two independent detector responses in two sites there is no null
stream. Calibration errors, nonstationary noise and an incorrect direction can all
leave signal in the null space.

The timing map uses only arrival estimates. The projection is a separate diagnostic.
Combining their scores as independent data can count the same strain twice.
[Grover et al.](https://arxiv.org/abs/1310.7454) compare timing with full Bayesian
localization. [Fairhurst (2017)](https://arxiv.org/abs/1712.04724) includes polarization
and source-distribution information. [Ouzriat et al.](https://arxiv.org/abs/2510.21930)
show why calibration tests across network configurations matter. Extending this code
to a full waveform likelihood would require consistent phase, distance, orientation,
noise and selection models and calibration against realistic injections.

## Verification

Build the network check registered by the astronomy CMake project.
[The test](tests/check_network.cpp) covers a correlated two-clock solution, invariance to
common clock uncertainty, the three-site mirror degeneracy, localization of two synthetic
observations with different rotations, and the uniform prior at co-located sites.
An independent analytic tensor network checks correlated quadrature weights and energy
conservation. Injected Hanford, Livingston and Virgo data check both recovered
polarizations, polarization-basis invariance, travel-phase signs and sensitivity
of the null stream to a single-detector glitch.
