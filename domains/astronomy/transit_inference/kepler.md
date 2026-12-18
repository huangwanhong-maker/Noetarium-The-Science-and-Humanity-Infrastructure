# TrES-2b across two Kepler cadences

Can four transits seen at high cadence predict the appearance of fourteen more a month later at much longer exposure times? In this comparison, the apparent discrepancy falls sharply when the model integrates over each observation. Uncertainty in the period continues to accumulate into the next quarter.

This is a retrospective test on **KIC 11446443**, a known transiting system. Only quarter 0 (Q0) short-cadence data determine the five fitted orbital and size parameters. Quarter 1 (Q1) long-cadence data supply their own normalization, noise estimates and local baselines. The Q1 transits evaluate the extrapolated signal. The adopted ephemeris window and stellar assumptions are informed by previous work. No blind discovery or independent test of published parameters is claimed.

## Reproduction

From the repository root, build the [C++20 module](README.md) and run its offline checks. The standalone build needs Calx and the two sibling transit geometry and light headers.

```sh
src=domains/astronomy/transit_inference
work=build/earth-next/astronomical-survey
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S "$src" -B "$work/gcc" -DCMAKE_CXX_COMPILER=g++ \
  -DCMAKE_BUILD_TYPE=Release -DASTRONOMY_CHECKS=ON
cmake --build "$work/gcc" --target check_astronomy_transit_inference --parallel 2
ctest --test-dir "$work/gcc" --output-on-failure
```

The optional [independent comparison](tests/verify_kepler.py) needs Python, NumPy, SciPy, [batman](https://doi.org/10.1086/683602) and `curl` on the first run. For example, if NumPy and SciPy are available, install batman in the ignored build tree.

```sh
python3 -m pip install --cache-dir "$work/pip" --target "$work/reference" \
  --no-deps batman-package==2.5.3
export PYTHONPATH="$PWD/$work/reference" OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
python3 "$src/tests/verify_kepler.py" --cache "$work/data" \
  --binary "$work/gcc/check_astronomy_transit_inference"
```

For both the offline and observational checks with sanitizers, continue in the same shell.

```sh
export UBSAN_OPTIONS=halt_on_error=1
cmake -S "$src" -B "$work/asan" -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=Debug -DASTRONOMY_CHECKS=ON \
  -DCMAKE_CXX_FLAGS="-O1 -fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build "$work/asan" --target check_astronomy_transit_inference --parallel 2
ctest --test-dir "$work/asan" --output-on-failure
python3 "$src/tests/verify_kepler.py" --cache "$work/data" \
  --binary "$work/asan/check_astronomy_transit_inference"
```

Verified with GCC 14.2, Clang 20.1, Python 3.13, NumPy 2.1, SciPy 1.15 and batman-package 2.5.3. The data remain in the directory given to `--cache`. No observation files are part of the source tree.

### Data provenance

The measurements come from NASA's Kepler mission, funded by the NASA Science Mission Directorate, via the Mikulski Archive for Space Telescopes (MAST) at STScI. See the [Kepler LC and SC archive](https://doi.org/10.17909/T9488N), [mission acknowledgements](https://archive.stsci.edu/publishing/mission-acknowledgements) and [Kepler data processing handbook](https://archive.stsci.edu/files/live/sites/mast/files/home/missions-and-data/kepler/_documents/KSCI-19081-003-KDPH.pdf).

| Source FITS product | SHA-256 of downloaded bytes |
|---|---|
| [Q0 short cadence](https://archive.stsci.edu/missions/kepler/lightcurves/0114/011446443/kplr011446443-2009131110544_slc.fits) | `59b07da04f518c15ac91f71504c4eaab743b996a0f45ab577a48f2c014644f61` |
| [Q1 long cadence](https://archive.stsci.edu/missions/kepler/lightcurves/0114/011446443/kplr011446443-2009166043257_llc.fits) | `10bfca91bdd928deda2e638de7a27cdc940b879452408a96b5be6146944639e9` |

The script checks each digest, verifies each HDU's `CHECKSUM` with the repository [FITS reader](../../../data/formats/fits.py) and checks the target, quarter, time system, reference epoch and exposure midpoint convention. These files have whole-HDU checksums without separate `DATASUM` cards.

## Selection and noise calibration

1. Use `TIME` in BJD TDB minus 2,454,833 days, `PDCSAP_FLUX` and `PDCSAP_FLUX_ERR`. Require `SAP_QUALITY == 0`, all three fields finite and the error positive. Divide flux and uncertainty by the quarter's median accepted flux. This treats the pipeline corrections and the median as fixed.
2. Keep rows within 0.18 days of $125.2336+2.47061n$ days, where $n$ is the nearest integer event index. Each event has its own offset, slope and independent noise process. Missing and partially covered windows remain as observed. The fourth Q0 window ends close to the quarter boundary.
3. Approximate a coadded cadence by a single box from the first integration start to the last integration end, of width `TIMEDEL - (FRAMETIM - INT_TIME)/86400` days. Kepler readouts interrupt the live exposures. This approximation ignores the short internal gaps and small barycentric variation in widths.
4. For each quarter compare the same 52 covariance candidates on rows more than 0.05 days from event centers. Each independent jitter of 0, 20, 50 or 100 ppm is paired with either no additional kernel or an exponential kernel with point SD of 25, 50, 100 or 200 ppm and decay time of 0.005, 0.02 or 0.08 days. Profile a line in each window and use the restricted likelihood including the baseline determinant. Freeze the maximum-scoring covariance for that quarter.

| Quarter | Accepted | In windows | Quiet rows | Box duration | Selected jitter | Kernel SD and time | Restricted log likelihood gain over reported errors |
|---|---:|---:|---:|---:|---:|---|---:|
| Q0 | 13,634 | 1,880 | 1,328 | 58.330 s | 0 ppm | 25 ppm, 0.02 d | 0.361 |
| Q1 | 1,410 | 221 | 158 | 1,764.944 s | 20 ppm | 50 ppm, 0.08 d | 14.640 |

The Q0 gain is small. The grid search alone provides little support for a particular physical interpretation of that covariance. The Q1 selection uses the quiet part of the evaluation windows and these rows also help estimate the slopes. No grid-selection uncertainty is propagated.

## Parameter recovery and transfer

The [C++ driver](tests/kepler.hpp) fixes eccentricity at zero and fits epoch, period, radius ratio $k$, impact parameter $b$ and scaled axis $a/R_\star$ using the Q0 data. The start is $(125.2336,2.47061,0.128,0.84,8)$. The respective search intervals are [125.2236, 125.2436], [2.469, 2.472], [0.10, 0.16], [0.70, 0.96] and [6, 10].

* **A** uses the repository's illustrative `SUNLIKE` coefficients $(u_1,u_2)=(0.40,0.26)$ with zero additional dilution.
* **B** holds the circular-fit limb medians $(0.52,0.06)$ from [Kipping & Bakos (2011), Table 2](https://arxiv.org/pdf/1006.5680) fixed, again with zero extra dilution.
* **C** adds a residual contaminating fraction $1-1/1.04246=0.040731$ using their blend factor as a sensitivity test. A crowding-corrected pipeline product can already account for part of the contamination. This scenario is not a recommendation to apply a further correction.

| Case | Epoch (days) | Period (days) | Radius ratio ± local SD | Impact | Scaled axis | Q0 $\chi^2$ |
|---|---:|---:|---:|---:|---:|---:|
| A | 125.23390307 | 2.47063286 | 0.125979 ± 0.000210 | 0.84143 | 7.8965 | 1,519.13 |
| B | 125.23390316 | 2.47063316 | 0.126551 ± 0.000196 | 0.84569 | 7.8987 | 1,515.30 |
| C | 125.23390304 | 2.47063312 | 0.128955 ± 0.000200 | 0.84234 | 7.9722 | 1,515.46 |

In A the formal period SD is 2.50 seconds. The conjunction uncertainty grows from 2.84 seconds at the reference epoch to 39.07 seconds at cycle 16. The low Q0 score relative to 1,867 nominal residual degrees of freedom cautions against treating the quoted measurement errors and kernel as exact. The code leaves their scale unchanged.

The published circular comparison used 18 short-cadence events, additional information and a different fit. Its period of 2.47061896 days differs from A by 1.20 seconds. Its first-to-last duration of 6,438 seconds compares with 6,485, 6,449 and 6,452 seconds in A, B and C. The similarity is a plausibility check on partly shared data. The B-to-C change in radius ratio exceeds twelve of B's formal SDs while Q0 $\chi^2$ changes by less than one. A precision statement limited to the fixed stellar assumptions can be misleading.

At the fixed A geometry the conditional mean from integrating over a uniform physical limb prior in $(q_1,q_2)$ is $(u_1,u_2)=(0.40508,0.25200)$. Repeating at B gives $(0.52200,0.05694)$. Each is conditional on its fitted geometry. The difference highlights why the integrated likelihood must be reevaluated across orbital parameters when the limb law is uncertain.

### Later observations

With planet parameters frozen, fit a separate linear baseline in each of the 14 Q1 windows. This leaves 193 coordinates after projection. The first two scores below keep the same noise covariance, including its exposure averaging. Only the transit integration changes.

| Case | Midpoint $\chi^2$ | Integrated $\chi^2$ | Predictive $\chi^2$ | Predictive log determinant increment |
|---|---:|---:|---:|---:|
| A | 7,702.95 | 335.07 | 207.15 | 8.581 |
| B | 7,843.47 | 337.03 | 205.96 | 8.577 |
| C | 7,834.21 | 336.47 | 206.00 | 8.577 |

In A, contact-split integration with 4, 12 and 32 points per subinterval gives 335.0324, 335.0698 and 335.0700. Q0 used order 4 for the much shorter exposures. The predictive calculation uses order 16 and integrates a **local linear approximation** to the five-parameter uncertainty from Q0. It includes covariance between all predicted windows. The lower quadratic form comes with the displayed determinant cost. With a common basis and noise model, compare the sum of these terms when scoring predictions. The Q1 covariance choices and numerical linearization preclude interpreting the scores as exact calibrated significance levels.

These data do not establish transit timing variations or tidal decay. That question requires explicit timing alternatives, stable time standards, instrument comparisons and longer coverage. See [the TESS-era TrES-2b timing analysis](https://arxiv.org/abs/2409.12069).

## Independent reference

The Python comparison uses no C++ fit values to initialize its nonlinear estimates. It builds a dense covariance per event. With exponential timescale $\tau$, amplitude $s$, $x_i=d_i/\tau$ and center separation $\Delta$, the covariance of two disjoint box averages is

$$
s^2e^{-\Delta/\tau}
\frac{\sinh(x_i/2)}{x_i/2}
\frac{\sinh(x_j/2)}{x_j/2}.
$$

The diagonal uses $2s^2(x_i+e^{-x_i}-1)/x_i^2$ plus independent variance. Cholesky solves and explicit orthogonal projections check every candidate score to $2\times10^{-7}$ absolute. SciPy bounded least squares uses analytic quadratic occultations from batman with independent whole-exposure Gauss–Legendre rules of order 10 for Q0 and 320 for Q1. A separate 1,200 by 1,200 quadrature in $(\sqrt{q_1},q_2)$ checks the conditional limb integral and covariance. For prediction, NumPy forms the full matrix $I+JCJ^\top$, solves for the score and computes its log determinant.

All three sets of fitted parameters agreed within 0.0003 local SD in the verified runs. The test allows 0.005 SD and checks covariance in marginal-SD units. It also checks integrated and instantaneous scores, timing variance, the linear prediction update and a nonlinear reevaluation at that update. The comparisons test numerical consistency under explicit assumptions. They leave the astrophysical adequacy of those assumptions open.
