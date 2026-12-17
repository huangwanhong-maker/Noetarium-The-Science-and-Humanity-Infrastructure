# Detector response and calibration uncertainty

[`Calibration`](include/astronomy/gravitational_waves/calibration.hpp) multiplies
the frequency-domain waveform projected into **one detector**. Keep measured
strain and the noise spectrum in their original nominal calibration. If
the detector model predicts h(f), its prediction in those coordinates is

$$
  h_{\rm model}(f)=(1+\delta A(f))\,
   \exp\bigl[i\,\delta\phi(f)-2\pi i f\,\delta t\bigr]\,h(f).
$$

The second argument of the constructor is a fractional amplitude error.
Use 0.02 for a 2% increase. A positive clock offset delays the detector
waveform, with the same Fourier convention as a propagation delay. Include
the clock term once. A calibration phase that already incorporates the
relative delay needs no further clock adjustment.

```cpp
#include <astronomy/gravitational_waves/calibration.hpp>

namespace gw = astronomy::gravitational_waves;
std::complex<double> prediction(double hz, std::complex<double> strain) {
  const gw::Calibration response({20, 100, 500}, {.01, 0, -.02},
                                 {.004, .002, -.009}, 2.e-6);
  return response(hz) * strain;
}
```

Supply strictly increasing frequencies in Hz, positive resulting gains and
**unwrapped** phase in radians. The curve is piecewise linear in log frequency
for gain and phase separately. This preserves positive gain between knots and
avoids overshoot near sharp changes. The clock uses the physical frequency.
The model rejects extrapolation. `Calibration{}` gives unity and
`Calibration(delay_seconds)` gives only a delay, both for any finite
nonnegative frequency. For two-sided real strain, use complex conjugates
at negative frequencies and handle DC and Nyquist bins separately.

## Conventions in published data

An instrument response ratio η = R_true/R_nominal maps measured data to true
strain. To predict in measured coordinates, use
`Calibration::from_data_correction(hz, magnitude, phase_radians)`. It takes
**absolute magnitude** with nominal value one. It interpolates η in polar
coordinates before taking its reciprocal. The optional fourth argument is
an additional delay in the waveform convention above. Verify the direction
of each published ratio. [GWTC-4.0 §5.4](https://doi.org/10.3847/2041-8213/ae447b)
and the [Bilby calibration documentation](https://bilby-dev.github.io/bilby/api/bilby.gw.detector.calibration.html)
describe the detector-dependent conventions.

[The test](tests/check_calibration.cpp) uses the Hanford median at three
adjacent frequencies from the [GWTC-1 calibration release](https://dcc.ligo.org/LIGO-P1900040/public),
[GW170817 archive](https://dcc.ligo.org/public/0158/P1900040/001/GWTC1_GW170817_CalEnv.tar.gz),
file `GWTC1_GW170817_H_CalEnv.txt`. The [release notes](https://dcc.ligo.org/public/0158/P1900040/001/README.txt)
give units and columns, and [Cahillane et al. §III.C](https://arxiv.org/abs/1708.03023)
describe how LIGO response samples are divided by the nominal response.
At 100.46165 Hz the published median magnitude 0.99940184 and phase
−0.00066056089 rad give a waveform multiplier of approximately
1.000598300 + 0.000660956 i. The test also compares a 100 Hz prediction
against an independent Python `cmath` evaluation. At 100 Hz the absolute
difference between the complex factors interpolated in log frequency and in
Hz is about 1.33 × 10⁻⁶. This example checks the convention and
interpolation only. The three nodes cannot reproduce a catalogue inference.

## Marginalizing the calibration

The prior is a weighted collection of complete response curves. For a fixed
source, compute the log likelihood ℓᵣ for all bins under one curve r. Then
evaluate log[Σᵣ wᵣ exp(ℓᵣ) / Σᵣ wᵣ] with a running log-sum-exp.
This keeps the errors at different frequencies correlated within each draw.
The nonnegative weights can be unnormalized. Omitting weights gives equal
prior mass to each draw. `weights()` reports normalized probabilities.

```cpp
#include <astronomy/gravitational_waves/calibration.hpp>

double log_likelihood(std::complex<double> data, std::complex<double> model) {
  using namespace astronomy::gravitational_waves;
  const Calibration low({20, 500}, {-.02, -.02}, {0, 0});
  const Calibration high({20, 500}, {.02, .02}, {0, 0});
  const CalibrationEnsemble prior({low, Calibration{}, high}, {1, 2, 1});
  return prior.log_marginal([&](const Calibration& c) {
    // One whitened bin with independent unit variance real and imaginary parts.
    return -.5 * std::norm(data - c(100) * model);
  });
}
```

For detector noise and calibration priors that factor by detector, sum the
separately marginalized detector log likelihoods at fixed source parameters.
For correlated calibrations, compute a joint network log likelihood per
draw and pass all values and their joint weights to
`calibration_log_marginal(log_likelihoods, weights)`. Keep any other shared
unknowns fixed until the joint likelihood is assembled. A common timing
offset is degenerate with the source arrival epoch. Relative offsets affect
triangulation. Marginal uncertainty envelopes at each frequency do not
specify the joint distribution. Prefer draws from the instrument team.
[Payne et al.](https://arxiv.org/abs/2009.10193) discuss weighting with
physical response samples and [Vitale et al.](https://arxiv.org/abs/2009.10192)
describe calibration at the component level.

The checks include a known timing shift, phase wrap crossings, a synthetic
gain injection and a comparison of common and independent detector gains.
For a single-pole transfer function 1/(1 + i f/300 Hz) over 10–10,000 Hz,
doubling the interval count from 64 to 128 reduces the maximum sampled
relative error by a factor of four, to 3.63 × 10⁻⁴. Resolve narrow features
with additional measured knots and check convergence with the curve count.
This model assumes one stationary response per analysis. It omits time-varying
control loops, the physical instrument posterior and uncertainty in the noise
estimate. Independent calibration data remain important even for loud events,
as illustrated by [GW240925 and GW250207](https://doi.org/10.1103/gzrj-mwv3).
