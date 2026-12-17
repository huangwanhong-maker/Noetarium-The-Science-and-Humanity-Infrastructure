# Photometric follow-up of orbit predictions

[`TransitFollowup`](include/astronomy/astrometry/followup.hpp) asks whether
independent photometry contains a dip at any of several predicted epochs.
Freeze the orbits using earlier scans and radial velocities, then specify the
photometry schedule, exposure lengths, measurement errors and observing groups.
The schedule can include gaps and overlapping transit windows.
[Kane et al.](https://arxiv.org/abs/0910.0010) discuss predicting such windows
from radial velocities.

```cpp
#include <astronomy/astrometry/followup.hpp>
namespace aa = astronomy::astrometry;

aa::FollowupDetection follow(std::span<const aa::Photometry> visits,
                             std::span<const aa::Companion> orbits,
                             astronomy::transits::Star star) {
  aa::TransitFollowup bank(visits, orbits, {.star = star, .integration_step = 30});
  bank.calibrate(19999, 20261218);
  return bank.search(visits);
}
```

The constructor ignores flux. Subsequent calls require identical row order,
epochs, exposures, group identifiers and uncertainties. Times are in seconds
relative to the orbital epoch. Supply normalized flux and its standard error
in common units. Groups are contiguous integers starting at zero.
Use `fit(visits, j)` to evaluate a prespecified trial without calibration.
`search` returns the largest signed significance, its original trial index,
and local and global one-sided probabilities. Trials with no measurable
variation after baseline removal remain indexed but are marked unobservable.
An empty effective bank or a singular baseline is an error.

## Depth, nuisance baselines and exposure averaging

For each trial j, [the companion model](include/astronomy/astrometry/joint_orbit.hpp)
computes the flux Fᵢⱼ using its radius ratio kⱼ, projected separation and
quadratic limb law. Each exposure is integrated with equal midpoint steps
no longer than `integration_step` seconds. Zero exposure selects the instantaneous
model. Choose a step that resolves ingress, and verify convergence by reducing it.
[Kipping (2010)](https://arxiv.org/abs/1004.3741) describes the distortion
caused by finite integration.

    fluxᵢ = b_g + c_g (tᵢ − t_g) + dⱼ (Fᵢⱼ − 1) / kⱼ² + noiseᵢ

Group g gets a fitted intercept b_g at its midrange epoch t_g and an optional
slope c_g. The default fits both. Set `linear_trends = false` for offsets alone.
The depth dⱼ is a signed amplitude in normalized flux units. At the correct
shape and normalization its expectation is kⱼ². A limb-darkened or grazing
transit can have a different maximum light loss. Use a physical orbit fit
for radius inference when changing radius also changes the shape.

The fit accounts for baseline uncertainty by solving for depth and baselines
together, following the simultaneous fitting principle of
[Foreman-Mackey et al.](https://arxiv.org/abs/1502.04715). Divide the response
and design by the individual errors. The calx Householder QR factorization
rotates the nuisance columns into the first coordinates. Discard those
coordinates from the response and transit template to obtain y and xⱼ.
For uⱼ = xⱼ / ‖xⱼ‖, the score zⱼ = uⱼ·y has unit standard deviation, the depth
error is 1/‖xⱼ‖ and the estimate is zⱼ/‖xⱼ‖. The signed fit reduces χ² by zⱼ².
The fit also returns the group baselines and residual χ². Its degrees of
freedom refer to a fixed ephemeris.

## Multiple testing

The null assumes independent Gaussian errors with known standard deviations
and group baselines in the fitted space. Under this model the residual
coordinates are independent standard normals. Each null injection draws
**one shared vector** of those coordinates and computes the maximum of all
scores. Thus the null correlation of two scores is uᵢ·uⱼ, including perfect
correlation for duplicated trials. This is a parametric version of the
[maximum-statistic approach](https://www3.stat.sinica.edu.tw/statistica/oldpdf/A12n16.pdf).
For B null draws, the global probability is (1 + number of maxima at least
as large as observed) / (B + 1), following the [Monte Carlo rank
principle](https://pubmed.ncbi.nlm.nih.gov/21044043/). Resolution is 1/(B + 1).
The local Gaussian tail applies to a single fixed trial. A discovery claim
based on the winning trial must account for the search.

`simultaneous_radius(alpha)` returns the order statistic at rank
ceil((1 − alpha)(B + 1)) of the maximum absolute score. Multiply this factor
by each depth error for simultaneous half-widths. They cover the population
projection coefficients of the entire fixed bank, including the selected
shape. A wrong shape's coefficient can differ from the physical depth.
Additional targets, data-driven orbit refinement, trend selection or epoch
searches require their own calibration.

## Independent injection checks

[The test](tests/check_followup.cpp) first checks a heteroscedastic
in-transit measurement against a weighted out-of-transit mean. It also
checks the analytic two-trial probability
P(max z ≥ 0) = 3/4 − arcsin(ρ)/(2π), duplication of a trial, an unobservable
orbit, and the effect of neglecting 30-minute integrations.

The recovery experiment uses earlier noiseless observations with assigned
errors. Eighty synthetic along-scan measurements constrain the orbital
inclination, reflex semimajor axis and parallax. A sinusoidal fit to 32
radial velocities fixes the phase and gives a nominal timing error of
900 s. Seven predicted times span ±3 such errors. Period (2.2 days),
circularity, stellar mass and radius (0.55 and 0.5 solar units), and a
template radius ratio of 0.038 are assumed known. The mass ratio is 0.001
and the impact parameter is 0.4.

Two six-hour visits centre on orbits 17 and 49 after the epoch. Each
visit has a different intercept, slope and sky count rate. The illustrative
source rate is 20,000 × 10^(−0.4(m − 10)) electrons/s. The sky adds 200 or
280 electrons/s and the read noise is 15 electrons per exposure. The
Gaussian variance in normalized flux is the sum of expected source and
sky electrons plus read variance, divided by squared expected source
electrons. The cadence equals the exposure duration.

Each condition uses 8,191 calibration draws, 1,600 independent null
light curves and 1,600 independent signals. The hidden epoch is uniform
over the seven trials. Injections use exact circle overlap on a uniform
star integrated at one-second resolution. The fit uses the companion
model with a 20-second integration step. The table reports counts out
of 1,600 from the seeded GCC run. Standard library random distributions
can vary between platforms.

| Magnitude | Cadence (s) | Local false alarms | Global false alarms | Fixed coverage | Selected coverage | Detections | Exact epoch recoveries |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 10 | 180 | 324 | 90 | 1537 | 1586 | 1600 | 1600 |
| 13 | 180 | 319 | 87 | 1533 | 1579 | 1536 | 1304 |
| 15 | 180 | 336 | 86 | 1516 | 1562 | 336 | 147 |
| 10 | 1800 | 253 | 82 | 1526 | 1581 | 1600 | 1598 |
| 13 | 1800 | 242 | 68 | 1513 | 1579 | 1473 | 1006 |
| 15 | 1800 | 241 | 83 | 1526 | 1564 | 345 | 124 |

At a nominal 5% threshold, applying the local probability to the winner
produced 15–21% false alarms. The calibrated global rate was 4.25–5.63%.
The binomial standard error at 5% is about 0.54 percentage points per row,
with additional uncertainty from finite calibration. Fixed coverage counts
95% Gaussian intervals containing the injected depth at the true trial,
regardless of detection. Selected coverage checks the simultaneous interval
at the winning trial against its expected projection of the noise-free
signal. Recovery requires a global detection and the exact injected epoch.

These results apply only to this synthetic design. They omit off-grid
ephemerides, uncertain shapes, correlated stellar variability, instrumental
systematics, astrophysical impostors and selection on the original scans.
[A TESS injection study](https://arxiv.org/abs/2603.10247) illustrates the
additional role of stellar noise in measured survey sensitivity.
