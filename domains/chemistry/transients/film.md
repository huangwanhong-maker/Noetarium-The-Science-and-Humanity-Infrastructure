# Can a decay model predict a different excitation fluence?

A thin film of methylammonium lead iodide (MAPbI₃) gives a different transient spectrum when the excitation fluence changes by a factor of ten. Can the change be described by varying only the signed amplitudes at each wavelength? In these measurements the four-mode model learned at 84 μJ/cm² transfers poorly to 8.4 μJ/cm². **Refitting the shared parameters at the lower fluence reduces the late-time RMS error from 1.025 to 0.300** in the scaled archive units. The comparison concerns predictions for one film dataset. It cannot identify which microscopic process changed.

## Reproduce the calculation

Follow the [chemistry setup](../#build-and-test) to initialize the foundation libraries. From the repository root use CMake, a C++20 compiler, curl, Python, NumPy and SciPy. The optional replay was tested with Python 3.13, NumPy 2.1 and SciPy 1.15. The [offline checks](tests/check_transients.cpp) need only the C++ build.

```sh
work=build/earth-next/kinetic-spectra
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/chemistry -B "$work/guide" -DCMAKE_BUILD_TYPE=Release -DCHEMISTRY_CHECKS=ON
cmake --build "$work/guide" --target check_chemistry_transients example_chemistry_film --parallel 2
ctest --test-dir "$work/guide" --output-on-failure -R '^check_chemistry_transients$'
python3 domains/chemistry/transients/examples/check_film.py \
  --binary "$work/guide/example_chemistry_film" --cache "$work/data"
```

[Li, Yao, Jiao and Baranov (2026)](https://zenodo.org/records/20353137) provide the data for their [study of coexisting phases in MAPbI₃](https://onlinelibrary.wiley.com/doi/10.1002/sstr.70515) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). This example selects and transforms two of their matrices. The fits and comparisons below are new analyses. The script requests only `Figure03_TA(fluence).zip` (2,541,270 bytes), verifies SHA-256 `9d1b595f3e3ee229ffacb6277d7e5c3ed9dfbd379a3d068ef37d5bfa05ed4c46` even on cache hits and reads the two CSV members in memory. A previously verified copy at `$work/data/fluence.zip` supports an offline run.

## Which readings enter the fit?

* Use `MAPbI3_148K_84uJ.csv` and `MAPbI3_148K_8p4uJ.csv`. Each has 108 delay rows and 512 wavelength columns after extracting the axes. Interpret delay in ps, wavelength in nm and fluence in μJ/cm² following the experiment. Multiply the signed ordinate by 1,000 for readability. We report those scaled units because the CSV axes lack explicit signal units.
* Average wavelength columns separately at each delay in the twelve intervals [690,700), …, [800,810) nm. Use the nominal bin center to set $x=(\lambda-750)/60$ with $\lambda$ in nm. Weight each retained bin and delay equally. Spectral averaging can smear a shifting feature and changes the noise.
* Exclude [720,730) and [780,790) entirely when estimating common parameters. In each other band fit 90 points, excluding nine interpolation points in [1.2,1.6] and [330,630] ps together, and nine late points from 5,030 to 9,030 ps. The last training delay is 4,530 ps. This gives 900 training, 90 gap and 90 late observations per fluence.
* For each excluded band estimate **only** its linear coefficients at the fitted kinetics using 16 delays with zero-based indices `1, 10, 18, 19, 20, 22, 25, 29, 39, 47, 55, 65, 66, 73, 85, 96`. All 16 are outside the temporal test intervals. Evaluate the other 92 points per band. This tests sparse calibration at new wavelengths. Predicting an unmeasured spectrum from scratch would require additional constraints.
* Compare three or four exponential responses with an independent constant background per band. In a third model add a unit-peak Gaussian at each band's time zero with freely signed amplitude. There is no persistent step. Use $\sigma=0.12$ ps and $t_0(x)=0+0x$ initially. Lifetime seeds are (0.4, 40, 3000) or (0.4, 6, 130, 3000) ps. Bounds are (0.015, 100000) ps for lifetimes, (0.015, 0.7) ps for width and (−0.6, 0.6) ps for each time-zero coefficient.
* The transfer experiment freezes all four lifetimes, width and time-zero terms from the 84 μJ/cm² fit without a prompt component. Refit amplitudes and backgrounds to the low-fluence training set. Its nominal errors condition on the transferred values as fixed.

These are exploratory holdouts designed after inspection of the spectra. They compare fits on the same splits. They provide no independent experimental replication.

## What the omitted data show

Errors are square roots of the mean squared residual over the indicated points. Coverage is the fraction of the late readings within $1.96\sqrt{\mathrm{SE}(\hat y)^2+s^2}$ of the prediction, assuming a common residual variance $s^2$ and independent future noise. Training noise includes model discrepancy.

| Fluence (μJ/cm²) | Shared shape | Training | Gaps | Late | Sparse bands | Late coverage |
|---:|---|---:|---:|---:|---:|---:|
| 84 | 3 modes | 1.519 | 1.874 | 1.029 | 2.062 | 98.9% |
| 84 | 4 modes | 0.818 | 1.234 | 1.155 | 1.546 | 90.0% |
| 84 | 4 modes + prompt | 0.695 | 1.128 | 1.211 | 1.233 | 78.9% |
| 8.4 | 3 modes | 0.231 | 0.308 | 0.347 | 0.378 | 84.4% |
| 8.4 | 4 modes | 0.162 | 0.228 | 0.300 | 0.292 | 78.9% |
| 8.4 | 4 modes + prompt | 0.101 | 0.152 | 0.192 | 0.215 | 80.0% |
| 8.4 | Frozen 84, 4 modes | 0.361 | 0.563 | 1.025 | 0.788 | 70.0% |

At high fluence the prompt term improves interpolation and sparse-band prediction but increases the late error. The three-mode model gives the smallest late RMS there. Its large training error also widens its nominal intervals. The model ranking depends on which delays matter. At low fluence the four-mode lifetimes change from (0.294, 7.56, 173, 7434) ps to (0.382, 32.2, 524, 8309) ps when the prompt term is enabled. This sensitivity to the description of the pulse and background cautions against assigning each fitted mode to a chemical species.

## How influential is one delay?

At 84 μJ/cm² the four-mode fit gives lifetimes (0.996, 6.55, 175, 3808) ps, $\sigma=0.208$ ps and $t_0=0.105-0.0804x$ ps. Fixing the fourth lifetime at 1500, 2500, 4000, 6000 and 10000 ps while reoptimizing the remaining parameters gives sums of squares 1229.05, 743.26, 603.38, 692.23 and 872.79. This coarse profile traces a local solution branch. All poles remain exchangeable.

For the fourth lifetime, multiplying the log-scale standard error by the estimate gives **125 ps** under independent noise and **216 ps** with the linearized delay-cluster correction. A full jackknife removing each of the 90 training delays in turn gives **261 ps**. Omitting just 230 ps across all ten bands shifts the fourth lifetime upward by **170 ps**. Distinct delays may themselves be correlated, and uneven sampling gives delays unequal leverage. These are sensitivity diagnostics. The data cannot establish that any of the three errors describes variation between repeated film preparations.

## Independent reference calculation

[The driver](examples/check_film.py) feeds measured points to [the C++ example](examples/film.cpp) and independently builds Gaussian responses via SciPy's log normal CDF, solves amplitudes with an SVD pseudoinverse, and applies bounded trust-region least squares with three-point numerical derivatives. A simultaneous finite-difference Jacobian with every band amplitude gives a direct check of the covariance and delay-group influence formulas in the [method guide](README.md). The driver compares seven fits, 90 nonlinear deletion refits, five profile points, 70 coefficient vectors, 9,072 means and 7,560 mean standard errors. The same splits, parametric model and initialization enter both codes. Agreement tests the implementation under those assumptions.
