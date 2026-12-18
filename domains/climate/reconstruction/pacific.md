# Four hypothetical sensors in the tropical Pacific

Which four stations best reconstruct equatorial temperature and predict it three months later? Does the answer change if a single station may fail? This experiment uses the historical [NOAA Extended Reconstructed Sea Surface Temperature version 5](https://www.ncei.noaa.gov/access/metadata/landing-page/bin/iso?id=gov.noaa.ncdc%3AC00927), distributed by NOAA PSL. Sensor locations, correlated errors, costs and failures are hypothetical.

The [pantropical observing system review](https://www.frontiersin.org/journals/marine-science/articles/10.3389/fmars.2025.1539183/full) and [work on missing Western Pacific moorings](https://www.frontiersin.org/journals/climate/articles/10.3389/fclim.2026.1861050/full) motivate looking at outages. The thermal surface field here cannot assess the contribution of real moorings, including their subsurface and air–sea measurements.

## Reproduce

From the repository root with its submodules, use a C++20 compiler, CMake, Python, NumPy, h5py and SciPy. Ordinary tests run without downloads. The optional [driver](examples/pacific.py) reads the [monthly global file](https://downloads.psl.noaa.gov/Datasets/noaa.ersst.v5/sst.mnmean.nc), about 166 MB in December 2026. Omit `--fetch` to require the cached file.

```sh
out="$PWD/build/earth-next/ersst"
mkdir -p "$out/tmp" "$out/cache"
export TMPDIR="$out/tmp" XDG_CACHE_HOME="$out/cache" PYTHONPYCACHEPREFIX="$out/cache"
export OPENBLAS_NUM_THREADS=1
cmake -S domains/climate -B "$out/build" -DCMAKE_BUILD_TYPE=Release -DCLIMATE_CHECKS=ON
cmake --build "$out/build" -j2 --target check_climate_network check_climate_reconstruction example_climate_pacific
ctest --test-dir "$out/build" -R '^check_climate_(network|reconstruction)$' --output-on-failure
python domains/climate/reconstruction/examples/pacific.py \
  "$out/build/example_climate_pacific" "$out/sst.nc" --fetch
```

The archive grows monthly. The driver checks coordinates and dates then hashes the January 1981 to March 2025 extract in chronological order. Each month contains 12 stations followed by 16 targets, in the order below. SHA-256 of the 531 by 28 little-endian float32 matrix is `97668fb340b84deac53d3a26ac3e13a3410a17b82ef6af2f47afdeb6981d5abd`. Revisions to those inputs stop the run. The original full-file digest was `1ec6ff9f7ec0d3ca07c2993724de9d3d9a68791ae280637816ae1c8423ca5574`.

## Design without test years

1. Consider six longitudes from 160° to 260° east in 20° steps. Candidate IDs 0–5 run west to east at 6° north. IDs 6–11 do the same at 6° south. Each costs one unit. The budget is four.
2. Withhold the equator from observation. At the 16 equatorial grid points from 156° to 276° east in 8° steps, give equal weight to the current temperature and temperature three months later. Fit a separate ensemble per calendar month using only values in 1981–2010. October to December have 29 complete trajectories each, other months have 30.
3. Use additive measurement noise in °C. Error covariance is $0.09(0.65I+0.15A+0.20B)$, where $A_{ij}$ indicates the same latitude and $B_{ij}$ the same longitude. The marginal standard deviation is 0.30 °C. The joint covariance is used in both design and reconstruction.
4. [The C++ calculation](examples/pacific.cpp) enumerates all 794 subsets of zero through four sites. For each it computes mean posterior variance over the 12 months and the largest loss across 144 combinations of month and single candidate outage. Failures of undeployed candidates leave the network unchanged. Each case averages 32 target variances.

| Design | IDs | Mean variance, all working (°C²) | Worst month and outage (°C²) |
|---|---|---:|---:|
| Regular rectangle | 1, 4, 7, 10 | 0.44846 | 0.65568 |
| Minimum average | 2, 3, 7, 11 | 0.37744 | 0.61100 |
| Minimum worst case | 2, 3, 10, 11 | 0.38125 | 0.52670 |

Greedy selection for the mean reaches the same set as exhaustive search here. [A separate test](tests/check_design.cpp) gives a counterexample to a general guarantee. The last two designs move one southern site between 180° and 240° east.

## Later observations

For the 156 issue months from January 2012 to December 2024, use the frozen designs and ensembles. Each month's observations are generated from the 12 historical readings by adding a lower Cholesky factor times independent standard normals from NumPy PCG64, seed 198112. Draw all 12 before selecting sites. Reuse each realization across plans. The baseline is the unconditioned monthly target ensemble.

| Network and update | Current RMSE | Three-month RMSE | Current CRPS | Three-month CRPS |
|---|---:|---:|---:|---:|
| Baseline | 0.995 | 0.995 | 0.544 | 0.544 |
| Regular | 0.568 | 0.771 | 0.309 | 0.418 |
| Minimum average | 0.495 | 0.756 | 0.271 | 0.415 |
| Minimum worst case | 0.513 | 0.760 | 0.285 | 0.421 |
| Minimum average with localization | 0.568 | 0.776 | 0.319 | 0.429 |

Both scores are in °C, lower is better. Each entry uses 2,496 comparisons. The localized run gives each target longitude its own update using a Gaspari–Cohn length of 2,000 km, tapering to zero at 4,000 km. Both horizons use the same transform there. It raises marginal coverage of nominal 95% bands at three months from 92.7% to 95.5%, while increasing the CRPS. No radius was trained in this experiment.

## What if one site is lost?

Omit each of the four instruments in turn. The columns labeled “expected” integrate over measurement noise at the historical truth using [the gain identity](README.md#test-a-decision-against-withheld-observations). For each month and absent site, pool both horizons, all points and 13 years before taking the maximum. The no-noise term uses the same gain, which was designed to tolerate measurement error.

| Network | No-noise MSE | Noise contribution | Expected mean MSE | Expected maximum across cases | Maximum in the seeded replay |
|---|---:|---:|---:|---:|---:|
| Regular | 0.3840 | 0.1003 | 0.4842 | 0.6814 | 0.7105 |
| Minimum average | 0.3567 | 0.0842 | 0.4409 | 0.6894 | 0.8347 |
| Minimum worst case | 0.3674 | 0.0764 | 0.4438 | 0.6567 | 0.7023 |

All entries are in °C². Rounded columns can differ in the last digit. With all sites online, mean expected losses are 0.4568, 0.4040 and 0.4219 respectively. Protecting against a single outage improves the largest expected case loss in the replay, but comes at an average cost. Maxima of noisy losses can be particularly unstable. The fourth numerical column is a maximum of expectations, distinct from an expectation of a maximum.

## Checks and limits

The independent NumPy calculation uses dense covariance solves in observation space to rescore all 794 networks. It checks means and variances from the ensemble-space update, including every omitted sensor, both leads and the localized run. The maximum absolute difference across 209,664 values was below $6\times10^{-14}$ on the reference run. It separately verifies the Gaussian scores and computes the contribution of measurement noise directly as the diagonal of $KRK^\top$.

Historical temperatures are themselves spatially reconstructed. Neighboring points and times can share information from the analysis. This tests a fixed design on held-out fields under specified synthetic noise. It cannot establish skill against independent raw instruments or demonstrate a real-time operational forecast. The monthly ensemble can miss changes in the mean, remote links or variance. Overlapping targets and repeated outages reuse the same years. A decision for a real network would also need maintenance, deployment, telemetry and drift evidence, explicit observational operators and comparison with other forecast systems.
