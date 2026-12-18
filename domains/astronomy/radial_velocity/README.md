# Eccentric orbits from radial velocities

`astronomy::radial_velocity` fits receding velocity measurements from several instruments, optionally with auxiliary indicators of stellar activity. It supports finite integrations, multiple fixed or jointly refined orbits, Gaussian noise shared across channels, prediction and discrete Bayesian model averaging. The [HD 3651 comparison](#hd-3651-and-the-keck-upgrade) tests an orbit against later observations from a different instrument configuration.

Related modules handle [spectra](../spectroscopy/), [multiband harmonic searches](../variability/), [a joint astrometric, photometric and velocity binary fit](../astrometry/joint_orbit.md) and [transit inference](../transit_inference/). This module starts with measured velocities. It does no wavelength or barycentric correction.

## First fit

Times, periods and uniform exposure durations are in **days** on one consistent clock. Angles are radians and positive velocities denote recession in m/s. `Datum{time, value, sigma, channel, exposure}` uses the exposure midpoint. Channel numbers start at zero. Each has an independent offset. Set the model epoch near the observations if absolute times are large.

```cpp
#include <astronomy/radial_velocity/refine.hpp>
#include <astronomy/radial_velocity/diagnostics.hpp>
#include <array>
#include <iomanip>
#include <iostream>

int main() {
  using namespace astronomy::radial_velocity;
  std::vector<Datum> observations;
  Orbit planet{{9.4, .46, .8}, 6., -.3};
  for (Index i = 0; i < 60; ++i) {
    double t = 1.42*i + .27*std::sin(2.8*i);
    double y = velocity(planet, t, .04) + (i%2 ? -5. : 2.) + .15*std::cos(9.1*i);
    observations.push_back({t, y, .25, i%2, .04});
  }
  Model model;
  model.channels = {{true, .1}, {true, .1}};
  Series s(observations, model);
  auto grid = scan(s, Grid{.06, .18, 160, {0., .3, .55}, 12});
  auto seed = grid.peaks.at(0).shape;
  auto result = refine(s, std::array{Start{seed, .06, .18, .85}});
  if (!result.converged) return 1;
  auto p = result.fit.orbits.at(0);
  auto cov = local_covariance(s, result.fit.orbits).value();
  auto prediction = s.predict(std::array{p.shape}, std::array{Datum{90., 0., .25, 1, .04}});
  std::cout << std::fixed << std::setprecision(5)
            << p.shape.period << ' ' << p.shape.eccentricity << ' ' << p.amplitude << '\n'
            << std::sqrt(cov(4, 4)) << ' ' << prediction.mean[0] << '\n';
}
```

This deterministic illustration gives a period of 9.39714 days, eccentricity 0.44993 and semi-amplitude 5.95057 m/s. The local period standard error from the specified noise model is 0.00411 days. The expected value on channel 1 at day 90 is −8.14079 m/s. The placeholder zero for the new velocity affects the returned predictive score only. Interpret that score only with a measured target value. Inspect multiple peaks on real data.

## Physical model and estimation

[`orbit.hpp`](include/astronomy/radial_velocity/orbit.hpp) defines `Shape{period, eccentricity, mean}` and `Orbit{shape, amplitude, omega}`. The mean anomaly $M_0$ is at `Model::epoch`. `basis`, `velocity` and `partials` take **elapsed** days from that epoch. For the sign and periastron convention in this module,

$$
M=M_0+2\pi(t-t_0)/P,\qquad E-e\sin E=M,\qquad
v=K[\cos(\nu+\omega)+e\cos\omega].
$$

Here $E$ and $\nu$ are eccentric and true anomaly. Check the periastron and line-of-sight conventions before importing elements for the other body. A circular orbit identifies only $M_0+\omega$. `physis::mechanics::eccentric_anomaly` supplies the elliptic solve. Eccentricities from 0 through 0.9999 are supported.

At a fixed shape the two velocity columns are $X=\cos\nu+e$ and $Y=\sin\nu$, with coefficients $A=K\cos\omega$, $B=-K\sin\omega$. For $\beta=\sqrt{1-e^2}$, their **uniform exposure averages** are

$$
\overline X=\beta^2(\sin E_+-\sin E_-)/\Delta M,\qquad
\overline Y=\beta(\cos E_--\cos E_+)/\Delta M.
$$

This follows from $dM=(1-e\cos E)dE$. The implementation cancels full revolutions and uses sum and difference identities with a sinc factor for short intervals. It handles exposures straddling periastron and an integer number of orbits. Exposures with nonuniform throughput require a different weight function. The averaged velocity is an idealized Doppler observable.

`mass(orbit, stellar_gm, sin_i)` takes stellar $GM$ in m³/s² and defaults to an edge-on orbit. For period in seconds and mass ratio $q$, it solves

$$
\frac{P K^3(1-e^2)^{3/2}}{2\pi GM_\star}=\frac{q^3\sin^3 i}{(1+q)^2}.
$$

The result includes the mass function in $GM$ units, $q$, companion $GM$, relative semimajor axis and projected stellar semimajor axis in metres. The edge-on case supplies a minimum mass. A sum of Keplerian velocities neglects mutual interactions, relativistic terms and secular precession. Interpret each two-body mass accordingly.

### Activity and instrument noise

[`activity.hpp`](include/astronomy/radial_velocity/activity.hpp) uses `Channel{velocity, jitter, level, rate}`. Set `velocity=false` for an activity indicator. An indicator has its own offset and receives no orbital signal or acceleration. Use the indicator's native units consistently for its measurement uncertainty, jitter and activity coefficients. Independent variance is $\sigma_i^2+j_i^2$.

The correlated component of channel $i$ is $a_iG(t)+b_iG'(t)$, where `level` is $a_i$ and `rate` is $b_i$ in channel units times days. The latent process has unit variance and kernel `Kernel{rotation, lifetime, smoothness}`,

$$
k(u)=\exp\left[-u^2/(2L^2)-2\sin^2(\pi u/P_r)/w^2\right].
$$

For signed lag $u=t_i-t_j$ the cross-covariance is
$a_i a_j k+(b_i a_j-a_i b_j)k'-b_i b_j k''$.
Exchanging both channels and times preserves the covariance. Reversing the lag alone can change it. This is the differentiated latent-process construction of [Rajpaul et al.](https://arxiv.org/abs/1506.07304). It uses exposure **midpoints** for activity. Long exposures relative to stellar variability need an integrated noise model. The dense Cholesky factor takes cubic time and quadratic memory in the number of observations. Setting all activity coefficients to zero uses diagonal whitening.

### Search and uncertainty

[`Series`](include/astronomy/radial_velocity/profile.hpp) takes a copy of the observations and fixed noise model. Every configured channel must be represented. Provide positive measurement uncertainties and more rows than linear coefficients. The design has one intercept per channel, an optional shared linear trend across velocity channels in m/s/day and two columns per orbit. The columns and values are whitened by the same operator $W$ with $WCW^T=I$. Column scaling and pivoted QR provide coefficients, conditional covariance and Gaussian log likelihood including the log determinant.

| Call | Interpretation |
| --- | --- |
| `series.fit(shapes)` | Profile every linear coefficient at the supplied shapes. `dof` counts residual dimensions conditional on these shapes. `fitted` contains the deterministic mean. |
| [`scan(series, grid, known)`](include/astronomy/radial_velocity/search.hpp) | Profile one more signal on a uniform **frequency** grid in cycles/day. Each step searches the supplied eccentricities and evenly spaced mean anomalies, with one phase for a circle. Known shapes are fixed and their coefficients are refit. |
| [`refine(series, starts)`](include/astronomy/radial_velocity/refine.hpp) | Locally optimize several shapes together, eliminating linear parameters at every evaluation. Use `max_eccentricity=0` for a circular fit. Otherwise initialize strictly below the bound. Check convergence and compare aliases. |
| [`partials(orbit, elapsed, exposure)`](include/astronomy/radial_velocity/diagnostics.hpp) | Analytic derivatives including moving exposure endpoints. Near zero exposure the derivative uses the midpoint limit when $\Delta M<10^{-5}(1-e)^{3/2}$. |
| `local_covariance(series, orbits)` | Invert the whitened local mean information. Parameter order is offsets, optional trend, then $K,\omega,P,e,M_0$ per free eccentric orbit. A circle contributes $K$, longitude at epoch and $P$, treating $e=0$ as fixed. |

The scan projects away the null fit and sums squared projections onto two orthonormalized candidate columns. Its statistic is $\chi^2_{\rm null}-\chi^2_{\rm full}$. A singular candidate is skipped, a frequency with no usable shape has an empty entry. Local maxima include valid endpoints. Optional fixed-seed Gaussian trials generate residual coordinates under the **known covariance and fixed null shapes**. `false_alarm` uses the grid maximum and the finite-trial correction $(1+\text{exceedances})/(1+\text{trials})$. It applies to that same grid search. Local refinement, tuning the noise model, selecting the null shape or searching other data sets would require repeating those selections in the trials.

Refinement uses Nelder–Mead steps in frequency times the observing span and two coordinates mapping to $e\cos M_0,e\sin M_0$ inside the allowed disk. Convergence is local. Sharply peaked high-eccentricity signals can be missed by a coarse frequency or phase grid. Sparse sampling can leave multiple distinct periods and a nearly circular orbit can give unstable periastron derivatives. Covariances assume the specified noise levels with no residual rescaling. They exclude uncertainty in covariance hyperparameters, alternate peaks and model choice. Exact singularities can give an empty optional result or a model error.

### Prediction and model averaging

`series.predict(shapes, targets)` conditions on the training data, including correlations with future activity. It propagates linear coefficient uncertainty under a flat prior. With future design $X_*$, training design $X$ and cross covariance $C_{*t}$, put $D=X_*-C_{*t}C^{-1}X$. The predictive covariance for **new noisy measurements** is

$$
C_{**}-C_{*t} C^{-1} C_{t*}+D\,\mathrm{Cov}(\hat\theta)\,D^T.
$$

Use the joint log density for a correlated block. [`leave_one_out`](include/astronomy/radial_velocity/diagnostics.hpp) computes individual deletion predictions without refitting. Write $Q$ for an orthonormal basis of $WX$ and $H=W^T(I-QQ^T)W$. Deleting measurement $i$ gives variance $1/H_{ii}$ and prediction $y_i-(Hy)_i/H_{ii}$. A lone channel intercept can become unidentifiable on deletion. The corresponding entry is then absent. These diagnostics hold the nonlinear parameters fixed. If the withheld value helped select a shape or covariance model, use independent splits and rerun that selection for a full predictive evaluation.

`series.marginal(shapes, prior, targets)` integrates the linear coefficients under **proper independent Normal priors** in design order. Given mean $m$ and diagonal standard deviations $S$, solve for standardized coefficients with the augmented matrix $\begin{bmatrix}WXS\\I\end{bmatrix}$ stacked vertically and right hand side $\begin{bmatrix}W(y-Xm)\\0\end{bmatrix}$. The squared residual and QR log determinant give the marginal Gaussian density. Proper priors can resolve a singular coefficient design. Equal independent zero-centred Normal priors on $A$ and $B$ imply a uniform periastron and Rayleigh amplitude. Changing those scales can strongly influence the evidence.

[`average`](include/astronomy/radial_velocity/mixture.hpp) compares a **finite** set of `Hypothesis{shapes, prior, log_weight}` with the same `Series`. It normalizes prior masses, combines log evidences, includes between-model variation in predictive covariance and scores the actual mixture density. Include the empty shape list if the null is a candidate. Supply appropriate mass per hypothesis or quadrature cell. A collection of peaks chosen on the same data cannot by itself represent the prior over periods or determine the probability of a planetary origin.

## HD 3651 and the Keck upgrade

Can an eccentric orbit fitted to older measurements predict later measurements after a spectrograph upgrade? The [worked calculation](examples/hd3651.cpp) uses the [NASA Exoplanet Archive](https://exoplanetarchive.ipac.caltech.edu/overview/HD%203651) literature time series. Its [driver](tests/observations.py) reads the following fixed table versions.

| Source | Rows | SHA-256 |
| --- | ---: | --- |
| [Keck I HIRES, Fischer et al.](https://exoplanetarchive.ipac.caltech.edu/data/ExoData/0003/0003093/data/UID_0003093_RVC_003.tbl) | 26 | `c1001afe68b150fdc38127c54d807850d65b5c1a85db7a2a18f64eef3d1bf9c5` |
| [Lick Hamilton, Fischer et al.](https://exoplanetarchive.ipac.caltech.edu/data/ExoData/0003/0003093/data/UID_0003093_RVC_004.tbl) | 112 | `397ae5c32c3d1a52ba111b248a7f73b98d724bdf90e0507c4c1010baad02e14e` |
| [Keck I HIRES after the upgrade, Howard and Fulton](https://exoplanetarchive.ipac.caltech.edu/data/ExoData/0003/0003093/data/UID_0003093_RVC_008.tbl) | 54 | `faff215af9fba43fc3dc3dde0600ee00d6bbe53b8797de05d756d087e262f53d` |

1. Use all 138 [Fischer et al. (2003)](https://doi.org/10.1086/375027) measurements through JD 2452631.640. Give each instrument a free offset and add a common fixed jitter in quadrature to the tabulated measurement uncertainties. Run separate analyses at 3 and 5 m/s, the endpoints of the authors' estimated stellar jitter range. The tables have no simultaneous auxiliary time series. Use independent errors for this example.
2. Search frequencies from 0.005 through 0.05 cycles/day in 2,048 equal intervals. For the eccentric search use $e=0,0.35,0.65$ with 12 phases per positive eccentricity. Compare a separate circular search. Refine the five strongest grid peaks of each search and select the smallest training $\chi^2$. The eccentric refinement has an upper limit of 0.9. Use epoch 2450000 and no acceleration.
3. Use the first five later measurements of [Howard and Fulton (2016)](https://arxiv.org/abs/1606.03134) to calibrate only a new velocity offset. It is the weighted mean of the observed minus frozen orbital velocities, using the same noise assumption. Hold all parameters fixed for the remaining **49** measurements, HJD 2453692.70977 through 2456640.84654. Compare an offsets-only baseline with the same calibration rule. No observations from the reprocessed pre-upgrade series enter the fit.

| Jitter m/s | Model | Period days | $e$ | $K$ m/s | Training $\chi^2$ | Test RMSE m/s | Test scatter m/s |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3 | Offsets | — | — | — | 699.76 | 16.28 | 8.46 |
| 3 | Circular | 62.18164 | 0 | 10.37 | 365.57 | 10.39 | 4.84 |
| 3 | Eccentric | 62.22649 | 0.63218 | 16.74 | 216.95 | 4.42 | 3.67 |
| 5 | Offsets | — | — | — | 398.16 | 16.32 | 8.46 |
| 5 | Circular | 62.19767 | 0 | 10.58 | 207.01 | 10.07 | 4.81 |
| 5 | Eccentric | 62.22398 | 0.63005 | 16.95 | 123.58 | 4.40 | 3.75 |

Test RMSE uses the frozen calibration offset. The five calibration visits have uneven orbital phase coverage. A poor orbital model can transfer phase-dependent residuals into its offset. Test scatter removes the mean error on the **test sample itself**, using divisor 49. It is a descriptive check of waveform errors. Only the RMSE represents the frozen forecast. Both criteria favor the eccentric model on this split.

The original article gives 62.23 ± 0.03 days, $e=0.63\pm0.04$ and $K=15.9\pm1.7$ m/s in its abstract. These estimates use the same early observations. The comparison is a consistency check. The later visits supply the temporal test. Our local period standard errors are 0.01812 and 0.02271 days for the two assumed jitter levels. They are conditional on the selected orbit and fixed independent noise. At 3 m/s the training residual sum of squares exceeds the nominal residual dimension of 131, so the uncertainty assumptions deserve scrutiny.

The early tables label times JD and the later table HJD. The example uses the supplied numbers as a common day coordinate and treats each velocity as instantaneous because the tables omit exposure lengths. The time-reference approximation limits phase precision. High-precision analyses need consistent, corrected epochs, calibrated uncertainties, activity diagnostics and checks for additional companions. This is a retrospective test on one known system.

### Reproduction

From the repository root with the foundation submodules initialized, build this folder alone or use the parent domain with `ASTRONOMY_CHECKS=ON`. The unit checks run without network access or local measurements.

```sh
src=domains/astronomy/radial_velocity
work="$PWD/build/earth-next/sky-observations"
mkdir -p "$work/tmp" "$work/cache" "$work/pycache"
export TMPDIR="$work/tmp" XDG_CACHE_HOME="$work/cache" PYTHONPYCACHEPREFIX="$work/pycache"
cmake -S "$src" -B "$work/solo" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/solo" -j2
ctest --test-dir "$work/solo" --output-on-failure -R '^check_astronomy_rv_'
cmake --build "$work/solo" --target example_astronomy_hd3651
python "$src/tests/reference.py"
python "$src/tests/observations.py" "$work/solo/example_astronomy_hd3651" "$work/download" --download
```

The scripts use NumPy, SciPy and mpmath. Omit `--download` to require cached files. Digests and table structure are checked before use. The observation files remain under the ignored build directory.

* [`reference.py`](tests/reference.py) regenerates synthetic references with a bracketed Kepler solve and adaptive quadrature. It differentiates the latent covariance numerically at high precision, solves an augmented kriging system and integrates the proper priors in data space via SciPy's multivariate Normal density. The C++ checks compare these values, analytic orbit derivatives against five-point differences, conditional deletion diagnostics against explicit refits, and a search for a second companion against full nested fits. These synthetic checks exercise the activity model separately from the archival example.
* [`observations.py`](tests/observations.py) verifies the continuous solutions with a separate Newton anomaly solve and SciPy least squares on all orbit and intercept parameters simultaneously. That calculation uses the published period to define a local verification interval from 61.7 to 62.7 days. It starts at eight distinct periastron phases for the eccentric fit. It checks the C++ solutions, local period uncertainties and test errors within $10^{-5}$ in their displayed units. This comparison verifies the recovered local solution and its predictions. It cannot rule out unexplored aliases.

## Further reading

* [Zechmeister and Kürster (2009)](https://arxiv.org/abs/0901.2573) describe floating-mean and Keplerian periodograms. [Wright and Howard (2009)](https://arxiv.org/abs/0904.3725) separate linear and nonlinear orbit parameters. See also their [erratum](https://doi.org/10.1088/0067-0049/205/2/22) and [work on eccentricity bias](https://academic.oup.com/mnras/article/489/1/738/5529403).
* For sparse data with many compatible orbits, [The Joker](https://arxiv.org/abs/1610.07602) samples a continuous prior over orbital elements. The finite prior in this library is useful when the prior weights and orbital shapes are specified in advance.
* [Delisle et al. (2022)](https://arxiv.org/abs/2201.02440) discuss scalable covariance methods for joint time series. A [2025 study of 55 Cancri](https://doi.org/10.3847/1538-3881/ae04ea) compares approaches to activity mitigation. [Recent work on multidimensional Gaussian process model selection](https://doi.org/10.1093/mnras/stag1054) addresses the choice of shared latent structure. Here the kernel, response coefficients and jitter are explicit inputs.
* [Nixon et al. (2026)](https://doi.org/10.3847/1538-3881/aeb013) investigate predictive influence in radial-velocity inference with correlated data. Conditional linear deletion in this library gives a fast diagnostic. Searching for planets or estimating covariance parameters from all visits before deletion can make that diagnostic optimistic.
