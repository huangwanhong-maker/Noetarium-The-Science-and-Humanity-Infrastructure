# What can two Arctic research flights tell us about moisture convergence?

On 15 and 16 March 2022, the HALO aircraft sampled an atmospheric river over the Arctic. Across the retained soundings, the median magnitude of transport between 950 and 300 hPa fell from **348.1 to 148.3 kg m⁻¹ s⁻¹**. The spatial coverage also changed. These are summaries of two samples at different places and times.

Estimating how fast water accumulates is harder. On 16 March, omitting a single sounding changes the sign of the fitted horizontal convergence. A second estimate from flux across the survey boundary also changes sign when that boundary is redrawn. These sensitivities matter when deciding whether measurements are dense enough to characterize a moisture budget.

## Reproduce the analysis

From the repository root, use CMake and a C++20 compiler with the climate [foundation submodules](../CMakeLists.txt) initialized. The test suite runs offline. The last command uses curl, Python, [NumPy](https://numpy.org/), [SciPy](https://scipy.org/), [h5py](https://www.h5py.org/) and [pyproj](https://pyproj4.github.io/pyproj/stable/api/geod.html). Tested versions were Python 3.13, NumPy 2.1, SciPy 1.15, h5py 3.12 and pyproj 3.7. Use NumPy 2 or newer for `trapezoid`.

```sh
work=build/earth-next/weather-next
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/climate -B "$work/guide" -DCMAKE_BUILD_TYPE=Release -DCLIMATE_CHECKS=ON
cmake --build "$work/guide" --target check_climate_moisture example_climate_arctic --parallel 2
ctest --test-dir "$work/guide" --output-on-failure -R '^check_climate_moisture$'
python3 domains/climate/moisture/examples/check_arctic.py \
  --binary "$work/guide/example_climate_arctic" --cache "$work/data"
```

**Source and attribution.** George, Geet, Anna E. Luebke, Marcus Klingebiel, Mario Mech and André Ehrlich (2024), [Dropsonde measurements from HALO and POLAR 5 during HALO-(AC)³ in 2022 (Level-3)](https://doi.pangaea.de/10.1594/PANGAEA.968900), PANGAEA, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). This example subsets and filters the archive, transforms the vectors and derives new summaries. The adapter retrieves `merged_HALO_P5_beta_v2.nc` (41,375,983 bytes) from PANGAEA into the indicated cache. It checks SHA-256 `ac31a71a836564585d80889ec828be4ae310d657d62f94ac3164f075ef461e6c` before every use. A cached copy allows offline replay.

[Dorff et al. (2025)](https://acp.copernicus.org/articles/25/8329/2025/) investigated the dissipation of this atmospheric river using selected sectors, supplementary remote sensing, surface processes and model data. Here we use all eligible HALO profiles for each day and a fixed pressure slab. We ask what the dropsondes alone support. Sector estimates from that paper and the flight-wide estimates here have different spatial and vertical support.

## Which measurements are used?

1. Select platform `HALO` by UTC launch date. There are 25 launches on the 15th and 23 on the 16th. The archive order differs from time order. The script uses the two separate time origins in the file, launch time in seconds and pressure-level observation time in nanoseconds relative to the stated epoch.
2. Start with pressure `p`, specific humidity `q`, winds `u` and `v`, `lat`, `lon` and `interpolated_time`. Keep finite levels only when all five method flags for pressure, temperature, relative humidity and the two winds indicate interpolation or averaging (1 or 2). A finite stored value alone can have a zero method flag. The gridded Level-3 values may already include interpolation.
3. Require support over 95,000 to 30,000 Pa and reject any intersecting sample interval wider than 1,000 Pa. The common lower boundary avoids extrapolation to a variable surface. This omits the lowest part of the atmosphere, which can carry substantial moisture. Rows 149 and 160 on the 15th and 311 on the 16th fail coverage in the zero-based archive. All budget levels then use the same 23 and 22 soundings respectively.
4. For the local regressions choose 74° N, 2° W and 74° N, 14° E respectively, at 13:30 UTC. Compute 131 pressure fits per day at 5 hPa spacing. Follow the actual positions and clocks at each level, as explained in the [method guide](README.md). All profiles have equal weight at each pressure.
5. For the boundary estimate transport each measured wind to its launch point and integrate on the original pressure sampling. The spherical convex hull of these launch locations is computed by a planar convex hull after gnomonic projection. Treat the vertices as one survey with illustrative limits of 1,600 km per arc and eight hours between the earliest and latest launches. Such long arcs warrant a sensitivity check. They are permitted to expose the effect of sparse coverage.

## What changed?

The median is across individual profiles. The fitted quantities below it are evaluated at the selected center and time. Column water is in mm and vector transport in kg m⁻¹ s⁻¹. Multiply integrated rates in the API by 3,600 for mm/h. Positive convergence supplies moisture to the slab.

| Quantity | 15 March | 16 March |
|---|---:|---:|
| Median slab water | 12.98 | 7.30 |
| Maximum observed transport magnitude | 443.34 | 223.84 |
| Center water | 10.88 | 7.46 |
| Center eastward transport | 97.53 | 93.11 |
| Center northward transport | 275.75 | 114.28 |
| Direct flux convergence (mm/h) | −0.636 | +0.194 |
| Horizontal moisture advection (mm/h) | −0.780 | +0.192 |
| Mass convergence contribution (mm/h) | +0.065 | +0.015 |
| Regression product discrepancy (mm/h) | +0.079 | −0.013 |
| Local storage tendency (mm/h) | −0.637 | +0.380 |
| Storage minus convergence (mm/h) | −0.001 | +0.186 |
| Jackknife standard error of convergence (mm/h) | 0.526 | 0.271 |
| Jackknife standard error of storage minus convergence (mm/h) | 0.797 | 0.215 |

The storage residual on 15 March is small compared with the change under profile deletion. This agreement cannot establish budget closure. Pressure-boundary exchange, phase changes, unresolved gradients and atmospheric evolution all affect the residual. Additional observations would be required to estimate precipitation or surface evaporation.

## Does the fit predict withheld observations?

In the first check omit one complete profile per fit. In the second, sort the retained launches by time and assign rank $i$ starting at zero to group $\lfloor4i/n\rfloor$. Withhold each group in turn. The reference for this second check predicts the mean of the training profiles at each pressure. All three predictors use the same pressure grid and coordinate frame. RMS values weight each held-out sounding equally. Vector RMS uses both components jointly.

| Validation | Water RMS 15 March (mm) | Vector RMS 15 March | Water RMS 16 March (mm) | Vector RMS 16 March |
|---|---:|---:|---:|---:|
| Single profile, moving survey | 4.58 | 139.20 | 1.72 | 42.81 |
| Single profile, steady field | 4.56 | 140.58 | 1.70 | 40.66 |
| Time block, moving survey | 4.79 | 142.43 | 4.04 | 181.64 |
| Time block, training mean | 4.28 | 129.85 | 2.06 | 44.62 |

The affine model loses to the mean on both blocked comparisons. Withholding an entire sequence removes geographic coverage as well as time coverage. The second day's maximum observation leverage reaches 0.932, despite a modest maximum slope variance inflation factor of 1.85. The flight extends 696 km from the center. Extrapolation and spatial heterogeneity can dominate even with well-separated fitted slopes. These tests are retrospective. The training set may include later measurements.

## Dependence on the survey design

Each variant changes one part of the analysis. Finer quadrature alone cannot restore missing spatial information.

| Convergence (mm/h) | 15 March | 16 March |
|---|---:|---:|
| Full moving survey | −0.636 | +0.194 |
| Omit time dependence | −0.413 | +0.052 |
| Assign all levels the launch location and time | −0.620 | +0.194 |
| Coarsen pressure spacing to 50 hPa | −0.654 | +0.186 |
| Tighten maximum observed gap to 4 hPa (22 and 18 profiles) | −0.745 | +0.179 |
| Range omitting one whole profile | −0.779 to −0.270 | −0.044 to +0.292 |
| Inward boundary flux divided by area | −0.150 | +0.086 |
| Range redrawing the hull after each omission | −1.031 to +0.230 | −0.017 to +0.263 |

Omitting archive row 314 on the 16th gives −0.044 mm/h in the moving fit. The boundary estimate averages over a different region and includes no time correction. On the 15th, nine vertices enclose 277,264 km² with a 622 km longest leg and 6.41 h between extreme launch times on the hull. On the 16th, eight enclose 391,077 km² with a 987 km longest leg and 4.00 h span. Redrawing a polygon can change the target area. Its range measures sensitivity to survey geometry. A tighter observational design would sample long boundary arcs, revisit the same region and repeat the time-block assessment.

## Independent checks

[The C++ example](examples/arctic.cpp) receives filtered readings and vertex indices from [the Python driver](examples/check_arctic.py). The reference uses PROJ great-circle distances, azimuths and polygon integrals on the same sphere, Simpson integration of the pressure moments, an uncentered NumPy SVD for every pressure regression and explicit refits to verify the omitted-profile predictions. It checks all 48 coverage reports, 45 columns, 47 polygons, 262 principal pressure fits, 10 integrated analyses, 45 block predictions, 45 deletion refits and both joint covariance matrices. Both implementations depend on the same QC, coordinate conventions and pressure limits.
