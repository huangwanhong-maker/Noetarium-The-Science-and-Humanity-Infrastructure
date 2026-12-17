# What can two detectors tell us about GW150914?

With a single nonspinning waveform, our [delay scan](tests/event.hpp) finds its strongest common signal at a **Hanford arrival 7.01 ms after Livingston**, with a coherent signal-to-noise ratio (SNR) of **23.90**. The [discovery paper](https://arxiv.org/abs/1602.03837) reports a delay of about 6.9 ms and a network SNR of 24. The two summaries provide a scale check. The filtering, waveform and search here are simpler.

[![Detector time series and network score against the assumed delay](../../../assets/gallery/astronomy-coherent.png)](../../../docs/gallery.md#636-listening-to-two-detectors-together)

## Reproduce the scan

Fetch the two [GWOSC strain records](https://gwosc.org/eventapi/html/GWTC-1-confident/GW150914/v3/) with `python data/acquisition/fetch.py gwosc-gw150914` from the repository root. The [registry](../../../data/registry/gwosc-gw150914.json) lists checksums and credits. Follow the [gallery instructions](../figures/) with `coherent` as the figure name. The plot and the [event test](tests/check_coherent.cpp) share the same calculation.

1. Read 32 seconds from GPS 1126259447 at 4096 samples per second. For each instrument estimate the one-sided noise spectrum from the same record by taking median estimates across four-second segments with 50% overlap. Taper the outer half-second at each end before filtering.
2. Use a [nonspinning IMRPhenomB waveform](include/astronomy/gravitational_waves/coalescence.hpp) with detector-frame chirp mass 30.5 solar masses and mass ratio 0.8. Filter from 20 to 600 Hz. Find each detector's strongest peak between seconds 14 and 17 and refine its time by interpolation.
3. Scan 101 equally spaced delays across the light travel time between sites in both directions. Each delay fixes a circle on the sky. Sample 20 azimuths, five inclination cosines (−1, −0.45, 0, 0.45, 1) and four polarization angles from 0 to 3π/8 in steps of π/8. Try five geocentric times within ±0.7 ms of the mean of the two propagation-corrected peak times.
4. At each delay retain the largest coherent SNR over this grid. The plotted curve is a **profile**. Its width depends on the grid, the fixed template and the local time search. It gives neither a sky probability nor a detection significance. The waveform's time origin also differs from the time of peak merger strain.

## Coherent likelihood

[`coherent.hpp`](include/astronomy/gravitational_waves/coherent.hpp) assumes independent, stationary Gaussian noise and a common, nonprecessing signal with fixed intrinsic parameters. Use seconds relative to a common epoch for observation and arrival times. Angles are radians. The direction $\mathbf n$ is an Earth-fixed unit vector pointing towards the source. A site at $\mathbf r_j$ receives the wave at $t_j=t-\mathbf n\cdot\mathbf r_j/c_{\rm light}$.

For each detector `filter_channel` takes a complex waveform for unit response at 1 Mpc. Apply the [detector calibration](calibration.md) to this waveform $h_j$ while keeping the measured strain $d_j$ and noise power $S_j$ fixed. The Tyche filter returns

$$
 \sigma_j^2=4\Delta f\sum_f \frac{|h_j(f)|^2}{S_j(f)},\qquad
 z_j(t_j)=\frac{4\Delta f}{\sigma_j}\sum_f
 \frac{d_j(f)h_j(f)^*}{S_j(f)}e^{2\pi i f t_j}.
$$

Both sums use positive frequencies in the selected band below Nyquist. Keep the band well below Nyquist for fractional delays. `FilteredChannel::at` uses a 32-sample Blackman-windowed sinc interpolator and refuses to interpolate across a record boundary. Choose an interior time window with enough space for the waveform, the taper and all detector delays.

For $u=\cos\iota$ set $w_j=\sigma_j[(1+u^2)F_{+,j}/2+i u F_{\times,j}]$, with antenna patterns at the supplied polarization. The sum preserves the phases of the individual measurements.

$$
 v=\sum_j w_j^* z_j(t_j),\qquad A^2=\sum_j |w_j|^2,\qquad
 \rho=|v|/A .
$$

For a nonzero response and positive SNR, the best-fit distance in Mpc is $A/\rho$ and the phase multiplying the waveform is $\arg v$. The residual $\sum_j |z_j|^2-\rho^2$ measures disagreement with **this orientation**. The [two-polarization projection](network.md) allows the polarization components to vary independently. At a network antenna null the likelihood equals the noise likelihood.

For distance $r$ in Mpc, `log_marginal_phase` integrates over a uniform wave phase. It returns $\log I_0(\rho A/r)-(A/r)^2/2$ relative to noise. Evaluation uses a scaled Bessel function and, for arguments above 100, a fourth-order asymptotic expansion. See [Thrane and Talbot](https://arxiv.org/abs/1809.02293) for likelihood marginalization and [Singer and Price](https://arxiv.org/abs/1508.03634) for rapid sky localization.

```cpp
#include <astronomy/gravitational_waves/coherent.hpp>
namespace gw = astronomy::gravitational_waves;

gw::Posterior infer(std::span<const gw::FilteredChannel> channels,
                    std::span<const gw::WeightedView> hypotheses,
                    std::span<const gw::DistanceBin> distances) {
    return gw::coherent_posterior(channels, hypotheses, distances);
}
```

Each `WeightedView` supplies a direction, geocentric arrival, inclination cosine, polarization and prior mass. Supply independent distance bins. Include quadrature weights and cell volumes in both sets of masses. Sum the resulting view probabilities over time and orientation to obtain sky masses. An optional `TimedCounterpart{arrival, mean_lag, sigma}` conditions the view prior on a Gaussian delay from the wave to an independently timed transient. The log evidence is a likelihood ratio to noise conditional on that timing information. For uncertain calibration, evaluate the whole network for each joint draw before [averaging likelihoods](calibration.md).

## How the checks separate noise and geometry

**Recorded noise.** The event test adds four synthetic signals at 3.4, 8.8, 20.5 and 26.2 seconds into the same record. Each has distance 120 Mpc. The imposed Hanford and Livingston gains are 0.95 and 1.07 with clock shifts of −0.4 and +0.6 ms. The fit uses those known corrections, the injected view and the original noise spectrum. It checks SNR, distance and phase against the injections and compares with the unmodified record at the same times. These four recoveries test amplitude and timing conventions.

**Simulated sky coverage.** [The coverage test](tests/check_coherent_coverage.cpp) independently synthesizes 16 tones at 48 through 288 Hz in steps of 16 Hz, with Gaussian noise in Hanford, Livingston and Virgo at 8192 samples per second. It draws positions uniformly from 9 × 9 equal-area cells, centred at longitude 4 radians and sine latitude −0.2 with step 0.015 in each coordinate. The geocentric time is −1, 0 or +1 ms. A second clock has mean lag 17 ms and standard deviation 0.45 ms. Distance is known within each ensemble, $u=0.55$ and polarization is 0.43 radians. Wave phase is unknown.

| Nominal SNR at the patch centre | True cell in 90% region, out of 384 | Expected count from enclosed mass | Mean area (square degrees) |
|---:|---:|---:|---:|
| 3 | 341 | 347.0 | 38.58 |
| 8 | 352 | 348.1 | 17.21 |
| 18 | 352 | 353.6 | 4.46 |

The region includes whole cells in descending probability until at least 90% of the mass is enclosed. This explains why the expected count can exceed 345.6. In 384 noise-only trials, 18 exceeded the analytic 5% threshold for a single fixed view. There is no detection cut on the injected trials. The coverage statement applies to this discrete prior, noise model and sky patch. A blind search, uncertain intrinsic parameters, nonstationary noise and all-sky coverage require additional validation.
