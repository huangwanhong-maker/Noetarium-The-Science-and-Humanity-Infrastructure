# Finding a stellar period across passbands

An RR Lyrae star can be brightening in one filter while the next filter is still waiting for its turn. Combining those measurements requires a common clock, separate photometric baselines and a decision about how much of the pulse shape to share. This C++20 library fits irregular, non-simultaneous multiband data. It also handles finite exposures, instrumental trends, visit calibration offsets and exponentially correlated noise.

Use `astronomy::variability` and include [periodogram.hpp](include/astronomy/variability/periodogram.hpp). For a single unweighted sinusoid and analytic white-noise false-alarm approximation see [Tyche’s time series](../../../foundations/tyche/time_series/README.md). For brief periodic dips with duration and event vetting use [transit searches](../theory/transits.md). The [frequency map](../celestial_dynamics/README.md) serves evenly spaced complex dynamical trajectories.

## A complete search

```cpp
#include <astronomy/variability/periodogram.hpp>
#include <iostream>

int main() {
  using namespace astronomy::variability;
  std::vector<Observation> data;
  for (std::size_t i=0; i<60; ++i) {
    const auto band = i%2;
    const double t = .47*i + .17*std::sin(.56*i);
    const double y = 14 + .4*band + (.12+.04*band)*std::cos(2*std::numbers::pi*t/.71)
                   + .009*std::sin(i*1.73);
    data.push_back({t,y,.015,band});
  }

  Model model;
  model.deviation_sigma = .05;
  Series series(data,model);
  auto search = series.grid(1.,2.,6.);
  search.trials = 99;
  search.seed = 31;
  auto result = series.scan(search);
  const auto& best = result.peaks.front();
  auto fit = series.fit(best.frequency);
  std::cout << "Period " << 1./best.frequency << " days, grid false-alarm estimate "
            << result.false_alarm.value() << '\n';
  for (const auto& band : fit.bands)
    std::cout << "Magnitude at phase zero " << band.waveform(0.) << '\n';
}
```

Expect a period near 0.71 days. This intentionally short null run has probability resolution $1/100$. A result on the first attainable probability level only establishes that no simulated maximum equalled or exceeded the observed grid maximum. It does not estimate an arbitrarily small tail.

## Inputs and measurement assumptions

`Observation{time,value,error,band,duration,visit}` requires one valid measurement with finite positive standard error. `band` defaults to zero, `duration` to zero and `visit` to −1. Choose consecutive passband indices from zero. Exclude flagged, missing or censored values before fitting and record the selection. Censoring at a limiting magnitude can bias both amplitude and phase.

- **Timing.** Supply exposure midpoints and widths in days, and search frequencies in cycles per day. The implementation subtracts the midpoint of the time range to help retain phase precision. A single consistent time scale and any required barycentric corrections are the caller’s responsibility. Reconcile satellite clock offsets and reference epochs before joining surveys.
- **Photometry.** Errors, jitter and calibration terms are additive in the units of `value`. Common waveforms and shrinkage compare amplitudes across filters. Use comparable units, or transform measurements and errors together. An exposure averages incident flux. The exact rectangular exposure model applies to a signal linear in the observed units. When intra-exposure changes matter, fit fluxes before converting to magnitudes. For the SDSS check below, the magnitudes are treated as point measurements.
- **Trends.** Each band has a fitted offset. `Model::slopes` adds a linear trend per band. `regressors` contains additional columns in original observation order, such as measured background or a calibration trend. These coefficients are common to all rows. Multiply a regressor by a band indicator for a band-specific effect. A column duplicating existing intercepts or slopes is rejected.
- **Covariance.** `Noise{red_sigma,decay_days,visit_sigma,jitter}` declares standard deviations and a positive correlation time. A nonempty jitter vector needs one value per band. A numbered visit denotes a shared random zero point. Its members must form one contiguous run after stable sorting by midpoint when `visit_sigma` is positive. Rows with visit −1 have no such error. Equal times are permitted. Input order is restored for predictions and residuals.

## What the model fits

For row $i$ in band $b$, let $u_i=t_i-t_0$, where $t_0$ is `Series::epoch()`. The nonperiodic design $X$ includes the offsets, slopes and supplied regressors. For frequency $f$ and $H$ harmonics the mean is

$$
 X_i\alpha+\sum_{k=1}^H
 \operatorname{sinc}(\pi k f d_i)
 \left[c_{bk}\cos(2\pi k f u_i)+s_{bk}\sin(2\pi k f u_i)\right].
$$

Here $d_i$ is exposure width and $\operatorname{sinc} x=\sin(x)/x$ with value one at zero. The factor follows by integrating a sinusoid over its exposure. An exposure spanning an entire oscillation erases that harmonic. Coefficients in `Band` describe the instantaneous curve. `band.waveform(phase)` includes the offset and omits slope, external regressors and averaging. Fold a point using `phase=(time-fit.epoch)*fit.frequency` in cycles. For observed measurement predictions use `fit.fitted`.

The [multiband periodograms of VanderPlas and Ivezić](https://arxiv.org/abs/1502.01344) motivate sharing information among filters. This implementation uses a symmetric penalty on departures from the mean waveform. Write $\beta_b$ for the vector of $2H$ harmonic coefficients in band $b$, and $\bar\beta$ for its unweighted average over bands.

| `deviation_sigma` | Model |
|---|---|
| Zero | One common waveform, with separate band offsets |
| Positive finite $\tau$ | Minimize generalized residual chi-square plus $\sum_b\|\beta_b-\bar\beta\|^2/\tau^2$ |
| Positive infinity, the default | Independent waveforms with the same fundamental frequency |

This penalty can stabilize estimates in a sparse filter but it cannot create independent phase information there. The scale is in measurement units. Gaussian interpretation gives a prior on orthogonal coefficient contrasts with a free common waveform. The score uses a penalized optimum. It is not a marginal likelihood for choosing a penalty or harmonic count. Increasing harmonic complexity can absorb both signal and noise.

### Correlated errors without a dense covariance

[Innovations](include/astronomy/variability/innovations.hpp) implements

$$
 C_{ij}=(\sigma_i^2+j_{b_i}^2)\delta_{ij}
 +r^2\exp(-|t_i-t_j|/\ell)
 +v^2\,\mathbf{1}\{g_i=g_j\geq0\}.
$$

The exponential process and visit drift are shared additively by all passbands. Propagate the first latent coordinate with $\phi=e^{-\Delta t/\ell}$ and process variance $r^2(1-\phi^2)$. Retain the second coordinate within a visit and reset it to independent variance $v^2$ on entry to the next numbered visit. The filter updates both coordinates after observing their sum plus independent noise. The standardized innovations give a whitening operator $W$, with $WCW^T=I$. Summing log innovation variances gives `log_determinant()`. This transformation is linear and costs $O(n)$ after sorting. It models correlations at the measurement midpoints. It does not integrate the stochastic process over the exposures.

Apply $W$ to both the data and every design column. A pivoted QR decomposition removes the same nuisance subspace from the response and the harmonic design. This is equivalent to fitting them jointly, including any leakage of a slow oscillation into a time trend. For finite shrinkage, add zero-response rows encoding the contrast penalty. A second pivoted QR fit computes the improvement over the null.

$$
 P(f)=1-\frac{\chi^2_{\mathrm{data}}(f)+\mathrm{penalty}(f)}{\chi^2_{\mathrm{null}}}.
$$

`Series::power` returns an empty optional at a rank gap. `fit` rejects an unidentifiable waveform. The rank check also considers the absolute scale of the residual design relative to the whitened band indicators, guarding against exact sampling aliases and exposure zeros. An ill-conditioned frequency near a rank gap can still have huge inferred amplitudes. Inspect the fitted coefficients along with the score.

## Aliases, significance and prediction

**Search resolution.** `series.grid(low,high,s)` proposes spacing no larger than $1/(sHT)$ for baseline $T$. `Search{low,high,intervals,candidates,trials,seed}` allows explicit control. Both endpoints are sampled, so `intervals` plus one frequencies appear. No universal Nyquist frequency is assumed for irregular observations. Choose a physically justified range and allow for exposure suppression. [VanderPlas’s periodogram review](https://arxiv.org/abs/1703.09824) discusses windows, alias families and sampling.

Each valid local maximum competes on the sampled grid. The strongest candidates are refined between sampled neighbours by golden-section search and then ranked again. Endpoints and maxima next to a missing sample remain unbracketed. Check `skipped`, whether the preferred peak is bracketed, and stability as spacing decreases. Refinement assumes one peak within its small bracket. Check half and double periods for eclipsing or strongly nonsinusoidal sources. `series.window(delta_f, optional_band)` reports the squared modulus of the weighted mean of $\exp(2\pi i\,\Delta f\,u)$ at the actual midpoints, using independent inverse variances. It diagnoses cadence aliases without applying the red or visit covariance.

**Null calibration.** With a fixed design and known covariance, the residual coordinates after orthogonal removal of the null model are independent standard Gaussian variables under the null. Set `trials` above zero to draw such vectors using separate [Calx Philox streams](../../../foundations/calx/numerics/random/include/calx/random/stream.hpp). Each simulated vector is used across the entire grid. Penalty rows stay zero. Reusing a vector retains correlations across trial frequencies, including exact aliases. The false-alarm estimate is $(1+e)/(1+B)$, where $e$ out of $B$ simulated **grid maxima** meet or exceed the observed `grid_maximum`. The refined peak is excluded from this comparison on both sides. A calibration over the grid alone does not cover subsequent choices of frequency range, penalties, regressors, noise parameters, higher harmonics or a search across many stars. Repeat the whole selection in the null experiment when those choices are data-driven. See [Delisle et al. on periodogram significance under correlated noise](https://arxiv.org/abs/2001.10319).

**Frequency precision.** For an unpenalized fit the library differentiates both the exposure factor and sinusoidal phase. After projecting the whitened derivative off the complete linear design, the inverse residual norm gives `frequency_error` in cycles per day. This is a local Fisher estimate at fixed covariance. It is absent for penalized fits or a numerically unidentifiable derivative. It cannot describe disconnected aliases, noise-model uncertainty or intrinsic period evolution.

**Withhold groups of observations.** `series.holdout(f,labels)` predicts every labelled group from the remaining rows at a *fixed* frequency, model and covariance. Unlike visit IDs, prediction labels may group nonconsecutive epochs. The method checks that each training subset can identify all unpenalized coefficients. The group predictions use the full Gaussian conditional covariance, including correlation with training rows and uncertainty of the fitted coefficients.

To see the calculation, write $D$ for the complete design and $\Lambda$ for the contrast penalty matrix in the quadratic form. Define

$$
 P=C^{-1}-C^{-1}D(D^TC^{-1}D+\Lambda)^{-1}D^TC^{-1}.
$$

For group $G$, the conditional prediction error is $P_{GG}^{-1}(Py)_G$ and the predictive covariance is $P_{GG}^{-1}$. The implementation obtains these by applying the whitening and QR transformations to group indicator columns. It avoids forming a dense precision matrix. `standard_error` contains marginal standard deviations. `chi2` and `log_score` sum the joint quadratic errors and Gaussian log predictive densities of the withheld groups. Higher log scores favour better predictions on the same observations in the same units. Overlapping training sets make the group scores dependent. For an unbiased test of the frequency-finding procedure, repeat the frequency search on each training split and reserve independent validation data.

**Cost.** With $p$ harmonic columns and $q$ nuisance columns, a typical trial costs $O(npq+(n+p)p^2)$ plus $O(B(n+p)p)$ for $B$ null draws. Draws use $O(B(n+p))$ memory. Group prediction transforms one indicator per datum, so it is most useful on a shortlist of frequencies. For survey-scale work benchmark optimized frequency searches, structured noise operators and explicit candidate selection before extrapolating from a single light curve.

## SDSS Stripe 82 RR Lyrae example

[Branimir Sesar and collaborators (2010), ApJ 708, 717](https://doi.org/10.1088/0004-637X/708/1/717) publish multiepoch SDSS photometry and fitted periods for RR Lyrae stars in Stripe 82. [The optional data script](tests/fixtures/stripe82.py) checks SHA-256 digests of the [astroML mirrors](https://github.com/astroML/astroML-data/tree/main/datasets/S82_RRLyr) of Tables 1 and 2. It reads one archive member, drops the missing-magnitude sentinel and rows without positive uncertainty, and writes a headerless tab-separated file with observation time, magnitude, magnitude error and filter index. The order of filters is $u,g,r,i,z$. See also the [gatspy guide to the Sesar light curves](https://www.astroml.org/gatspy/datasets/rrlyrae.html).

From the repository root, build and run the offline checks.

```sh
cmake -S domains/astronomy -B build/sky -DCMAKE_BUILD_TYPE=Release -DASTRONOMY_CHECKS=ON
cmake --build build/sky --target check_astronomy_variability
ctest --test-dir build/sky -R '^check_astronomy_variability$' -V
```

For the optional observational case, use an ignored directory. The script contacts the data host only when `--download` is given and the requested archive is absent.

```sh
python3 domains/astronomy/variability/tests/fixtures/stripe82.py --output build/sky/s82 --download
ASTRONOMY_STRIPE82="$PWD/build/sky/s82/stripe82-1019544.tsv" \
  ctest --test-dir build/sky -R '^check_astronomy_variability$' -V
```

The star 1019544 has 269 valid measurements on 54 distinct integer MJD dates over 2,947.95 days. The filter counts are 53, 54, 54, 54 and 54. The comparison uses catalogued per-point errors, with no extra covariance assumed.

1. Search 1–3.5 cycles per day with one common harmonic and four samples per nominal peak width. The 29,481 grid points suggest periods of 0.622440, 0.383644 and 0.623511 days. The last two differ in frequency from the first by about one cycle per day and one cycle per year respectively.
2. Refine the leading and daily alias candidates separately with six harmonics, `deviation_sigma=.075` mag and 48 grid intervals spanning $\pm1/T$ around each. The leading candidate gives **0.62244675 days**, compared with **0.62244683 days** from Table 2. This agreement is a reproduction check on the same measurements. It does not establish independent timing accuracy.
3. Group measurements by integer MJD. At the two fixed refined frequencies the summed predictive log scores are approximately 644 and −6,183. The leading candidate is easier to predict across nights. Its grouped quadratic error is still about 649 for 269 measurements. A high periodogram power alone cannot establish a calibrated error model. Frequency selection used all dates, so this comparison is conditional on the selected candidates.

The [C++ check](tests/check_variability.cpp) implements all three steps. A more detailed search of a weaker candidate can change rankings. A template or evolving waveform can also be needed for stars with changing pulse shapes.

## Independent numerical checks and research directions

[The synthetic reference generator](tests/fixtures/reference.py) uses Astropy, NumPy and SciPy. For independent, single-harmonic passbands it fits Astropy’s `LombScargle` separately and averages powers weighted by each band’s null chi-square. This reproduces the joint improvement ratio. When comparing to other [multiband periodograms](https://docs.astropy.org/en/latest/timeseries/lombscarglemb.html), check how each implementation combines passbands and normalizes its penalty.

A second comparison builds a dense covariance, whitens by Cholesky and solves the complete augmented design by SVD. It also refits all 30 training sets independently before predicting the two observations in each synthetic visit. The offline checks compare fit coefficients, penalty, precision and scores to those stored scalar results. They include exact daily aliases, missing ranks, finite exposure factors, large time offsets, sparse passbands, correlated errors, held-out uncertainty and a statistical check of the simulated null. No Python dependency is needed to run the C++ checks.

| Research question | Appropriate next comparison |
|---|---|
| Does an evolving pulse produce several apparent periods? | Compare harmonic fits over separate seasons, physically motivated templates and quasi-periodic covariance models. The [correlated-noise methods of Delisle et al.](https://arxiv.org/abs/2004.10678) illustrate more general covariance structures. |
| How well are true periods recovered? | Inject waveforms at the actual timestamps and test recovery across amplitude, colour and crowding, keeping aliases separate. The [2026 GAGE preprint](https://arxiv.org/abs/2610.23326) connects multiband variability analysis to survey-scale classification. |
| Which stars enter the sample? | Reconstruct the survey’s observation, quality and catalogue cuts. The [2026 Gaia long-period-variable catalogue preprint](https://arxiv.org/abs/2612.06074) describes colour, signal and epoch selection. A grid false-alarm estimate for one object cannot measure catalogue completeness. |

The model assumes a stationary waveform and specified Gaussian covariance. It neither estimates covariance hyperparameters nor classifies the star. The optional example tests an identified variable under a particular cadence and offers no survey-wide completeness estimate.
