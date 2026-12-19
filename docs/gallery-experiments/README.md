# Reproduce the numerical gallery

## Time sampling, dependence and delayed responses

Plates 137–139 use [choices.py](choices.py). From the repository root with the foundation submodules initialized, use CMake, C++20, Node, curl and Python with NumPy, SciPy and Matplotlib.

```sh
work=build/time-sampling
fields=build/field-methods
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export MPLCONFIGDIR="$PWD/$work/cache"
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/climate" --target example_climate_ghent
cmake --build "$fields/astronomy" --target example_astronomy_ngc5548
cmake --build "$fields/klimax" --target example_klimax_pacific
python3 docs/gallery-experiments/choices.py "$fields" --fetch \
  --ghent "$work/ghent" --echoes "$work/ngc5548" --pacific "$work/pacific" \
  --output "$work/plates"
```

Omit `--fetch` to require existing caches. Each study can be selected separately. The [Ghent study](../../domains/climate/humid_heat/ghent.md) credits Hellebosch et al. under CC BY 4.0 and details the daytime selection and humidity permutations. The [AGN Watch replay](../../domains/astronomy/reverberation/ngc5548.md) compares before and after restoring withheld line measurements. The [Pacific study](../../foundations/klimax/passages/pacific.md) describes the historical NOAA PSL series checksum and the observation schedules. Independent numerical checks are in the linked guides.

## Decisions with incomplete observations

Plates 127–136 use [subsets.py](subsets.py). Use pinned foundations, C++20, Node, curl and Python 3.10 or newer with NumPy 2, SciPy, Matplotlib, Pillow, pandas, SymPy, openpyxl, h5py, pyproj and rdata. From the repository root run

```sh
work=build/subsets
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export XDG_CACHE_HOME="$PWD/$work/cache" MPLCONFIGDIR="$PWD/$work/cache/mpl"
fields=build/field-methods
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/economics" --target example_economics_job_corps
cmake --build "$fields/morphe" --target example_morphe_matroid
cmake --build "$fields/chemistry" --target example_chemistry_film
cmake --build "$fields/social_provision" --target example_social_provision_mpm
cmake --build "$fields/civil_engineering" --target example_civil_engineering_berlin
cmake --build "$fields/oceanography" --target example_oceanography_palau
cmake --build "$fields/climate" --target example_climate_arctic
cmake --build "$fields/ecology" --target example_ecology_dune
cmake --build "$fields/physis" --target example_physis_cartan
cmake --build "$fields/social_provision" --target example_social_provision_mobility
python3 docs/gallery-experiments/subsets.py "$fields" --fetch \
  --jobs "$work/jobs" --hierarchy "$work/roads" --film "$work/film" \
  --access "$work/access" --berlin "$work/berlin" --reef "$work/reef" \
  --arctic "$work/flights" --dunes "$work/plots" --frames --mobility "$work/access"
```

Each option can run separately. The nine observation readers check file digests. Remove `--fetch` to require local copies. The `--frames` example runs without downloads. Use `--output DIR` to compare another rendering without overwriting the figures. For derivations, original data credits and independent checks, follow the study links.

| Plate | Source and transformation |
| --- | --- |
| 127 | [National Job Corps Study extract](../../domains/economics/principal/#job-corps-example). Show empirical bounds for rows 0, 1, 2 and 5 through 8. No loss means no one would work only under control. The last case requires at least 80% to work under both assignments. |
| 128 | [R datasets, eurodist](https://github.com/huangwanhong-maker/morphe/blob/34842e5a6aa9d77667e6a2a9e4e976e5419143e3/algebra/matroid_geometry.md#historical-road-distance-example). Read literals only. Check both optimal radii and distance vectors against all 105 labelled binary trees. Preserve the unusually long Cologne–Geneva entry. |
| 129 | [Li et al., 2026](../../domains/chemistry/transients/film.md), CC BY 4.0. Compare two low-fluence predictions after 5 ns. Select the illustrated band by mean absolute measured signal in that window. Use all ten fitted bands for the overall RMS. |
| 130 | [World Bank MPM](../../domains/social-provision/overlap/mpm.md), September 2026. Withhold the final column, bound each rate and compare with independence. Order by reported value only for display. |
| 131 | [Caradot, Matzinger and Sonnenberg, 2023](../../domains/civil-engineering/overflow/berlin.md), CC BY 4.0. Convert flows, replay a fixed inlet and compare event totals. The cautious rule is trained with ±20% assay uncertainty. |
| 132 | [Lippert et al., 2026](../../domains/oceanography/reef_heat/palau.md), CC BY 4.0. Withhold seven satellite days at 22 pixels and compare interval widths by true threshold status. Use fixed southern and western weights in the separate exposure comparison. |
| 133 | [George et al., 2024](../../domains/climate/moisture/arctic.md), PANGAEA 968900, CC BY 4.0. Project launch locations and withhold single soundings or time blocks from the space–time fit. Dashed lines connect launches in order. |
| 134 | [Jongman, ter Braak and van Tongeren, 1987 via vegan](../../domains/ecology/survey/dune.md). Compare recorded richness with a hypothetical cover-dependent observation model. The protected curve begins at the first feasible budget on the tested grid. |
| 135 | [Physis transport and Gravity Probe B](https://github.com/huangwanhong-maker/physis/blob/1c4597b6f8c2b7e113f38372ef050f485e7e9d0d/geometry/cartan.md). Compare maximum absolute component changes under refinement. Use published geodetic drift magnitudes from Everitt et al. (2011) with the quoted measurement uncertainty. |
| 136 | [EHCVM summaries in the World Bank historical workbook](../../domains/social-provision/overlap/mobility.md). Compare 2018 with 2021 under two retention assumptions. Check the minimum change for a closed population against the maximum shared mass using a second linear program. |

## When assumptions change the result

Plates 119–126 use [assumptions.py](assumptions.py), C++20, Node, curl and Python with NumPy 2, SciPy, pandas, Matplotlib, Pillow and Astropy. Start at the root with pinned foundations. The two simulated examples can run offline with just the plotting stack.

```sh
work=build/assumptions
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export XDG_CACHE_HOME="$PWD/$work/cache" MPLCONFIGDIR="$PWD/$work/cache/mpl"
fields=build/field-methods
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/klimax" --target example_klimax_triggering
cmake --build "$fields/urban" --target example_urban_utrecht
cmake --build "$fields/morphe" --target example_morphe_sheaf
cmake --build "$fields/climate_risk" --target example_climate_risk_harvest
cmake --build "$fields/air_quality" --target example_air_quality_baltimore
cmake --build "$fields/geography" --target example_geography_burns
cmake --build "$fields/physis" --target example_physis_divisibility
cmake --build "$fields/astronomy" --target example_astronomy_crab
python3 docs/gallery-experiments/assumptions.py "$fields" --fetch \
  --quake "$work/ridgecrest" --rail "$work/utrecht" --sheaf --harvest "$work/bf.range" \
  --particles "$work/baltimore" --burns "$work/modis" --quantum --crab "$work/crab"
```

Remove `--fetch` to require existing caches. The six observation adapters verify hashes. Any subset of the eight figure options works. Use `--output DIR` for a separate rendering. The linked studies specify data providers, selection criteria, fitting restrictions and independent checks.

| Plate | Calculation |
| --- | --- |
| 119 | [CaltechDATA AWR v2](../../foundations/klimax/triggering/). Compare profile support for selected kernels with terminal confidence sets from a mixture of six kernels. Require each displayed union to be connected. The background and the initial history are assumptions. |
| 120 | [Rijden de Treinen monthly archive](../../domains/urban-science/reliability/utrecht.md) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Select Utrecht services and simulate queues. Fix the January minimax regret choice and compare with no holds in February. |
| 121 | [Filtered sensor sheaf](https://github.com/huangwanhong-maker/morphe/blob/4e4ede1e930aed37e062dfcd9f7540fee079d47e/topology/persistent_sheaf.md). Evaluate the exact reduced quadratic forms on a grid. Colors saturate at 12. Zero energy describes extendible boundary readings, independent of ambiguity at hidden sites. |
| 122 | [Burkina Faso maize from CY-Bench](../../domains/climate-risk/harvest.md). Use the 8% training budget. Subtract the unmet need after targeted delivery from unmet need after an equal distribution of each year's delivered amount. |
| 123 | [EPA Baltimore particulate matter example via ESAT](../../domains/air-quality/receptor/). Hold the fitted profiles constant while changing the reliability or availability of sulfate. The displayed ranges allow a weighted residual increase and have no nominal coverage. |
| 124 | [MODIS reflectance and MTBS severity](../../domains/geography/burn_scar/fires.md). Display the 2020 window north-first in native grid order. Count every negative cell once in the first comparison. Split by map coverage in the other two. |
| 125 | [Simulated qubit postprocessing](https://github.com/huangwanhong-maker/physis/blob/fb42249f9c2a6a71a4ce5766ffa0f91ea2a2a381/quantum/divisibility.md). Compare ten channel pairs. Zeros are rounded. Fit the selected pair and test an independently measured witness. |
| 126 | [Joint Crab, Nigro et al.](../../domains/astronomy/high_energy/crab.md). Compare conditional ON-count log scores for the two unshifted fits. Estimate the multiplier against frozen predictions with and without training shifts. |

## Checking transfer to a new setting

Plates 111–118 use [transfer.py](transfer.py). Start at the repository root with the pinned foundations, a C++20 compiler, Node, curl and Python. The full rendering uses NumPy 2, SciPy, Matplotlib, pandas, h5py, Astropy, astropy-healpix 1.1.3, QuTiP 5.4.0 and rdata 1.1.0.

```sh
work=build/transfer
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export XDG_CACHE_HOME="$PWD/$work/cache" MPLCONFIGDIR="$PWD/$work/cache/mpl"
fields=build/field-methods
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/chemistry" --target example_chemistry_thermonet
cmake --build "$fields/geography" --target example_geography_swot
cmake --build "$fields/ecology" --target example_ecology_arizona example_ecology_forest_points
cmake --build "$fields/tides" --target example_tides_charleston
cmake --build "$fields/astronomy" --target example_astronomy_gw170817
cmake --build "$fields/economics" --target example_economics_targeting
cmake --build "$fields/physis" --target example_physis_thermal
python3 docs/gallery-experiments/transfer.py "$fields" --fetch \
  --vanillin "$work/chem" --lakes "$work/swot" --rings "$work/arizona" \
  --tides "$work/charleston" --counterpart "$work/sky" --training "$work/jobs" \
  --thermal --trees "$work/bei.rda"
```

Each option selects a separate calculation. Drop `--fetch` to work from cache and use `--output DIR` to change the destination. The numerical examples verify checksums of downloaded records. A changed upstream revision needs a separate review. The studies below identify data providers and limits on interpretation.

| Plate | Calculation |
|---|---|
| 111 | [Almeida et al., NIST ThermoML](../../domains/chemistry/thermonet/). Compare five equilibrium fits and propagated errors with withheld fusion measurements. Constant heat capacity differences are used for the first three fits. |
| 112 | [SWOT, USGS and Bureau of Reclamation](../../domains/geography/altimetry/swot.md). Rank differences in held-out stage RMSE. At Calamus compare the unadjusted linear-area volume changes with the gauge-based storage series. |
| 113 | [AZ618](../../domains/ecology/tree_rings/arizona.md). Scale each tree by its own baseline and check both run lengths on complete annual trajectories for the 2002 cohort. |
| 114 | [Charleston](../../domains/tides/charleston.md). Use six-minute samples nested around the hourly grid within the same predicted cycles and count strict exceedances. |
| 115 | [GW170817](../../domains/astronomy/localization/gw170817.md). Optimize for one or more recoveries on each map. Look up the density by NESTED leaf on an equatorial grid for display. Use exact cell masses in the numerical calculation. |
| 116 | [NSW earnings](../../domains/economics/targeting/). Plot a normal approximation, simultaneous bound and partial identification region separately. They rely on different assumptions. |
| 117 | [Gerry and Segal example](https://github.com/huangwanhong-maker/physis/blob/92e2f69e5166886eb9eef11f94169f866762e2dd/quantum/thermal.md). Compare the first two heat cumulants per unit time with independent QuTiP solutions and numerical derivatives. |
| 118 | [Barro Colorado Island](../../domains/ecology/distributions/forest.md). Display a full plot fit, clipping the color scale at 300 stems per hectare. Hold out each cell once under three designs. Use only the corresponding training data for each refit. |

## Testing predictions and decisions

Plates 103–110 use [prospects.py](prospects.py). Start with the pinned foundation modules, C++20, Node, Python 3.11 or newer, NumPy, SciPy, Matplotlib, h5py, curl and Poppler's `pdftotext`. Run from the repository root.

```sh
work=build/prospects
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export XDG_CACHE_HOME="$PWD/$work/cache" MPLCONFIGDIR="$PWD/$work/cache/mpl"
fields=build/field-methods
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/chemistry" --target example_chemistry_alloys
cmake --build "$fields/economics" --target example_economics_cutoffs
cmake --build "$fields/climate" --target example_climate_pacific
cmake --build "$fields/urban" --target example_urban_dublin
cmake --build "$fields/geography" --target example_geography_deformation
cmake --build "$fields/klimax" --target example_klimax_pressure
cmake --build "$fields/astronomy" --target example_astronomy_hd3651
cmake --build "$fields/physis" --target example_physis_tomography
python3 docs/gallery-experiments/prospects.py "$fields" --fetch \
  --alloy "$work/snbi.pdf" --pulse "$work/pulses" --pressure "$work/pressure" \
  --education "$work/aid" --bikes "$work/dublin" --pacific "$work/sst.nc" \
  --radar "$work/etna" --orbit "$work/hd3651"
```

Each figure can be selected independently with the corresponding path. Omit `--fetch` to require cached files and use `--output DIR` for an alternate destination. The scripts read only verified files or checked extracts. Providers may update public archives. Consult each study for the exact version.

| Plate | Calculation |
|---|---|
| 103 | [Heating data](../../domains/chemistry/alloys/). Compare nominal, reduced-solubility and ideal liquidus curves at 121 compositions. The second panel uses the energy difference between equilibrium mixtures at the invariant. |
| 104 | [Quantum controls](https://github.com/huangwanhong-maker/physis/blob/0e5d4a9b5a201ada4319c8d06bc5c472eb204f86/quantum/tomography.md). Sum multinomial deviance across four counts for each withheld control. Check the totals against both fitted models. |
| 105 | [Acoustic pressure](../../foundations/klimax/warnings/experiments.md). Use the first change alert and a fixed onset rule on ramps 6 and 13. The shaded interval is the allowed lead time calculated after observing onset. |
| 106 | [Subsidy eligibility](../../domains/economics/cutoffs/evaluation.md). Bin for display only. Fit unbinned scores and test a candidate effect of 0.35 using a common curvature bound for both responses. |
| 107 | [Dublin morning service](../../domains/urban-science/bikeshare/dublin.md). Verify station-level transitions and enumerate feasible stocks with up to eight bicycles moved. |
| 108 | [Pacific sensor placement](../../domains/climate/reconstruction/pacific.md). Compute the mean across deployment scenarios separately from the maximum across calendar months and failed instruments. Both include the expected contribution of observation noise. |
| 109 | [Radar histories](../../domains/geography/deformation/). Identify the bridge by projecting onto the loop space. Check all ranges and the common closure score after two alternative shifts. Positive additions to the oriented pair decrease the plotted range at this date. |
| 110 | [HD 3651](../../domains/astronomy/radial_velocity/). Compare against simultaneous nonlinear fits, then use the fitted parameters and five-visit offsets from C++ for each model. Plot only the 49 later test observations. |

## Coverage, delays and changing spatial scales

Plates 95–102 use [support.py](support.py), the checked public readers and the C++ examples. Select any observation flags independently. The complete run uses the pinned foundation modules, C++20, Node, Python 3.11 or newer, NumPy, SciPy, Matplotlib, h5py, pyproj, Shapely 2, pandas, PyShp, curl and bsdtar with RAR5 support. From the repository root run

```sh
work=build/coverage
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export XDG_CACHE_HOME="$PWD/$work/cache" MPLCONFIGDIR="$PWD/$work/cache/mpl"
fields=build/field-methods
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/geography" --target example_geography_ocean example_geography_swaths example_geography_nlcd
cmake --build "$fields/hydrology" --target example_hydrology_street example_hydrology_response
cmake --build "$fields/urban" --target example_urban_rhode_island
cmake --build "$fields/policy" --target example_policy_rainfall
cmake --build "$fields/ecology" --target example_ecology_harvard
cmake --build "$fields/astronomy" --target example_astronomy_pleiades
python3 domains/hydrology/inundation/examples/street.py "$work/street" \
  "$fields/hydrology/inundation/example_hydrology_street" --fetch --save
python3 docs/gallery-experiments/support.py "$fields" --fetch \
  --ocean "$work/summer.nc" --swaths "$work" --street "$work/street" \
  --urban "$work/ri" --risk "$work/florida" --forest "$work/nlcd" \
  --carbon "$work/harvard" --gaia "$work/cluster"
```

The first Python command creates the five-second records for `--street`. Run it once per surface model version. The second uses the same fields, independently compares numerical results or calls the checked adapters, and writes the gallery images. Pass `--output DIR` to use a separate output directory. Omit `--fetch` for a cached replay. The input guides give source versions, checksums and attribution. Some providers replace files over time.

| Plate | Experiment |
|---|---|
| 95 | [NOAA OISST](../../domains/geography/remap/). Divide remapped temperature integrals and warm areas by the observed area per cell. Check every cell against direct aggregation and numerical quadrature. |
| 96 | [Two Sentinel-5P orbits](../../domains/geography/remap/swaths.md). Match each combination of source identifiers in the spherical overlay to a planar gnomonic arrangement. Shade the resulting polygons by visit membership and the difference on shared ground. Colors saturate at ±55 µmol/m². |
| 97 | [Street response](../../domains/hydrology/response.md). Take measured and simulated discharges from the 10 cm grid replay and route with a single set of nonnegative weights. |
| 98 | [Commuting](../../domains/urban-science/segregation/). Use only the in-state primary job files for this comparison. Neighborhood mixes weight tracts by distance and population. |
| 99 | [Funding](../../domains/policy/liquidity/rainfall.md). Use mode 2 for all packages. The held-out mean of the highest quarter uses the three largest costs and 75% of the fourth. |
| 100 | [Forest labels](../../domains/geography/map_audit/nlcd.md). Preserve the paired sampling design and the simulated audit selection. The sensitivity endpoints allow each pixel's primary or alternate interpretation. |
| 101 | [Tower flux](../../domains/ecology/flux/harvard.md). Tally directly accepted hours, fills with weather matches and model-only hours. Compare corrected predictions on withheld blocks using three turbulence thresholds. |
| 102 | [Moving groups](../../domains/astronomy/moving_groups/). Project the sky-only common velocity along each line of sight before using measured radial velocities. Use the same fit for the high-precision subset. |

## Uncertainty and external comparisons

Plates 89–94 use the checked C++ examples through [one renderer](evidence.py). Start with the [field runner](../../development/tools/check-field-methods.mjs) and the pinned submodules. The default run needs Python with NumPy and Matplotlib. All temporary files stay in the ignored build directory.

```sh
work=build/evidence
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export XDG_CACHE_HOME="$PWD/$work/cache" MPLCONFIGDIR="$PWD/$work/cache/mpl"
fields=build/field-methods
node development/tools/check-field-methods.mjs --suite=fields --offline
cmake --build "$fields/klimax" --target example_klimax_zeros
python3 docs/gallery-experiments/evidence.py "$fields"
```

* Plate 89 uses the [Lee–Yang calculations](../../foundations/klimax/zeros/) on square tori of side 2–7 and periodic chains of 4–63 sites. Compare systems at the stated couplings. A ring has no finite-temperature critical point here.
* Plate 90 uses the same [sampling experiment](../../foundations/klimax/zeros/#quantify-sampling-uncertainty) as the offline test, with the generator in `--sample` mode. The ellipses have unit Mahalanobis radius about zero error using the two average covariance estimates. They illustrate scale, without asserting nominal interval coverage.

### Public inputs for plates 91–94

Pass any subset of the four paths. SciPy and curl are needed for the full run. Use `--fetch` for a first download and omit it afterwards. The readers check SHA-256 digests. The alchemtest wheel is read as a ZIP without installation. To write figures outside the gallery use `--output DIR`.

```sh
cmake --build "$fields/physis" --target example_physis_noise
cmake --build "$fields/molecular_science" --target example_molecular_science_solvation
cmake --build "$fields/chemistry" --target example_chemistry_isotopes
cmake --build "$fields/astronomy" --target example_astronomy_stochastic_lvk
python3 docs/gallery-experiments/evidence.py "$fields" --fetch \
  --diamond "$work/diamond" --solvation "$work/alchemtest.whl" \
  --nitrate "$work/nitrate" --lvk "$work/lvk"
```

| Plate | Source, calculation and check |
|---|---|
| 91 | [Diamond spin experiment](https://github.com/huangwanhong-maker/physis/blob/7854d30e9370f161f6d7984673bcae75cacfe82a/quantum/noise.md). Plot 48-pulse data and predictions trained on the five shorter sequences. Verify the mean absolute errors on both withheld traces. |
| 92 | [Benzene trajectories](../../domains/molecular-science/reweighting/#benzene-hydration-example). Plot the MBAR free energy along each leg. Reverse the sum for comparison with thermodynamic integration and the quoted experimental value. Sampling errors use a Bartlett width of 50 saved frames. The independent solver comparison in the guide needs PyMBAR. |
| 93 | [Aerosol nitrate pairs](../../domains/chemistry/isotopes/). Compare instrument pairs with reported uncertainties in both axes. The reader checks slopes, intercepts and reduced chi-square against a standardized singular value decomposition. |
| 94 | [Gravitational-wave background](../../domains/astronomy/stochastic_gw/). Use the LVK log-uniform amplitude limits for all 27 slopes. The comparison uses a common O4a mask on all spectra in addition to native masks, with 8.1% calibration uncertainty in a single gain. |

## Observation and geometry

Plates 81–88 use the [C++ experiments](perspectives.cpp), [renderer](perspectives.py) and field examples. Run from the repository root with the foundation submodules initialized, a C++20 toolchain, NumPy and Matplotlib. The default run reproduces plates 81 and 82 offline. Pass `--output` to render to a different directory.

```sh
work=build/perspectives
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
export XDG_CACHE_HOME="$PWD/$work/cache" MPLCONFIGDIR="$PWD/$work/cache/mpl"
cmake -S docs/gallery-experiments -B "$work/gallery" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/gallery" --target plot_perspectives
python docs/gallery-experiments/perspectives.py "$work/gallery"
```

* [81](../gallery.md#6724-the-slow-difference-between-sites) compares a spatial contrast and mean in [two coupled sites](../../foundations/klimax/fluctuations/indicators.md). The right panel is a design expectation for a six-exposure schedule. Unknown baselines remove one direction per sensor.
* [82](../gallery.md#6725-a-change-of-diagonals-on-a-torus) compares [bending estimators](https://github.com/huangwanhong-maker/physis/blob/a4fc315b532ab17918f1a92e4015caa58d93a669/geometry/bending.md) on the same torus. The left panel shows adjacent rows at 32 samples around the tube.

### Public inputs for plates 83–88

Select any subset of the observation options. The full comparison uses Node.js, `curl`, SciPy, Pillow, scikit-image, h5py, pyproj, Shapely 2 and batman-package 2.5.3. The examples verify source digests. The Kepler and harvest readers download missing source files into the specified caches. The climate example needs the 7 December 2026 NOAA state files used in the [policy comparison](../../domains/policy/commitment/). If the rotating archive has replaced them, omit `--southwest` and use the guide's frequency-table replay for the underlying model.

```sh
fields=build/field-methods
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/geography" --target example_geography_terrain example_geography_drainage
cmake --build "$fields/policy" --target example_policy_southwest
cmake --build "$fields/air_quality" --target example_air_quality_tropomi
tiles=https://s3.amazonaws.com/elevation-tiles-prod/terrarium/13
curl -fL "$tiles/7393/5027.png" -o "$work/melbourne.png"
curl -fL "$tiles/3794/3902.png" -o "$work/freetown.png"
base=https://www.ncei.noaa.gov/monitoring-content/data/us/climdiv/monthly/current
curl -fL "$base/climdiv-pcpnst-v1.0.0-20261207" -o "$work/precipitation"
curl -fL "$base/climdiv-tmaxst-v1.0.0-20261207" -o "$work/temperature"
python domains/air-quality/retrieval/examples/tropomi.py "$work/member.nc" \
  "$fields/air_quality/example_air_quality_tropomi" --fetch
python docs/gallery-experiments/perspectives.py "$work/gallery" --fields "$fields" \
  --melbourne "$work/melbourne.png" --freetown "$work/freetown.png" \
  --southwest "$work/precipitation" "$work/temperature" --athens "$work/member.nc" \
  --kepler "$work/kepler" --forest "$work/forest"
```

| Plate | Calculation and interpretation |
|---|---|
| [83](../gallery.md#6832-can-water-reach-the-low-terrain) | [Melbourne](../../domains/geography/terrain/#melbourne-tile-experiment) uses four-neighbour connectivity at the stored tile levels. The area curve weights cells by latitude. |
| [84](../gallery.md#6833-five-ways-to-divide-a-catchment) | [Freetown](../../domains/geography/terrain/routing.md#freetown-comparison) compares contributing area on the same conditioned surface under D8 and slope-weighted splitting. Both maps use local distances. |
| [85](../gallery.md#6834-what-happens-after-a-climate-pattern-changes) | [Colorado and New Mexico](../../domains/policy/commitment/) use fixed deterministic plans chosen before the later observations, with total variation radius 0.08 and separate service limits of 0.25. |
| [86](../gallery.md#6835-a-satellite-column-with-two-profile-assumptions) | [NO₂ over Athens](../../domains/air-quality/retrieval/#what-the-orbit-shows) uses the same footprint intersections and color limits for both estimates. The recalculation uses the supplied CAMS air mass factors. |
| [87](../gallery.md#6316-how-a-transit-changes-over-a-long-exposure) | [TrES-2b](../../domains/astronomy/transit_inference/kepler.md) uses the first stellar assumption in the guide. Both residual series use their own fitted baselines with the orbit held fixed. |
| [88](../gallery.md#6836-predicting-tree-biomass-at-an-unseen-site) | [Harvest observations](../../domains/ecology/forest/allometry/harvest.md) compare errors across all 58 sites. The horizontal axis on the left uses an inverse hyperbolic sine transform to retain the largest error. |

## Boundaries and measurements

Plates 73–80 show how detector losses, spatial uncertainty and model choices affect reported measurements. The [C++ generator](boundaries.cpp) and [Python renderer](boundaries.py) use temporary tables in a build directory. The default run generates [two counter signals](../gallery.md#6723-what-a-missed-count-changes) and a [molecular collision](../gallery.md#648-the-speed-correction-in-a-molecular-collision) without downloading observations.

Run from the repository root with the foundation submodules initialized. Use a single-configuration CMake build, Python with NumPy and Matplotlib and, for the six optional examples, Node.js, curl, SciPy and openpyxl. Set `--output DIR` to select a figure directory. The public examples may be selected independently.

```sh
work=build/boundaries
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S docs/gallery-experiments -B "$work/gallery" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/gallery" --target plot_boundaries
python docs/gallery-experiments/boundaries.py "$work/gallery"
```

* **73** uses [two observed contacts](https://github.com/huangwanhong-maker/physis/blob/b6b1f6439318cba6a3af72a96685acc31e2bd998/quantum/currents.md) of one two-state system. At efficiency $p$, duration $T$ and total switching rate $w=4.3$, the generator verifies the normalized net noise against $1-p+p(1-e^{-wT})/(wT)$. The left panel uses the nonsingular covariance at positive lag and its right limit at zero.
* **74** uses the [two-channel scattering example](../../domains/molecular-science/quantum_dynamics/wavepackets.md) with 2,048 grid points, a time step of 2 atomic units and an absorbing layer at each end. The picture samples every other grid point and every 25th time step. Red and blue mix by density, with overall strength proportional to the square root of total density. The scattering experiment continues for 8,400 steps. At 111 energies the generator checks incident contamination and probability balance.

### Public inputs for plates 75–80

The following commands fetch the source files into the ignored build tree and run the independent checks. The renderer reads prepared inputs only. The validation programs check archive digests where the source provides a fixed file. The satellite program reads small raster windows and checks the spectral indices against NumPy. Follow the [credits](../gallery.md#69-credits) and individual data guides when reusing the figures.

```sh
fields=build/field-methods
node development/tools/check-field-methods.mjs --offline
cmake --build "$fields/economics" --target example_economics_commuting
cmake --build "$fields/chemistry" --target example_chemistry_ace
cmake --build "$fields/hydrology" --target example_hydrology_connecticut
python domains/geography/remote_sensing/tests/validate_scene.py \
  "$fields/geography/remote_sensing/check_geography_remote_sensing" \
  --cache "$work" --output "$work/scene.csv"
python domains/geography/disaggregation/tests/validate_melbourne.py \
  --binary "$fields/geography/disaggregation/check_geography_disaggregation" --cache "$work"
python domains/economics/commuting/examples/new_york.py "$work/table1.xlsx" \
  --fetch --exe "$fields/economics/example_economics_commuting"
python domains/chemistry/aerosol/tests/ace.py "$work/ace" \
  "$fields/chemistry/example_chemistry_ace" --download
python domains/hydrology/tests/stream_observations.py "$work/streams" \
  "$fields/hydrology/example_hydrology_connecticut" --download
python domains/astronomy/emission_lines/tests/validate_sdss.py \
  --binary "$fields/astronomy/emission_lines/check_astronomy_emission_lines" --cache "$work"
python docs/gallery-experiments/boundaries.py "$work/gallery" --fields "$fields" \
  --scene "$work/scene.csv" --abs "$work" --nyc "$work/table1.xlsx" \
  --ace "$work/ace" --usgs "$work/streams" --sdss "$work"
```

| Plate | Source and interpretation |
|---|---|
| [75](../gallery.md#6828-where-a-connected-patch-is-guaranteed) | The [Melbourne Sentinel-2 window](../../domains/geography/landscape/persistence.md) uses side adjacency. Dark teal marks the largest certain core and orange its possible extension. Outside that extent, pale teal indicates other certain sites and gray identifies missing sites. |
| [76](../gallery.md#6829-the-uncertainty-of-a-small-area-estimate) | The [Melbourne West holdout](../../domains/geography/disaggregation/melbourne.md) uses equal weight per small area and empirical cumulative distributions. Both mean predictions conserve the regional counts. |
| [77](../gallery.md#6830-commuting-location-and-housing-supply) | The [five-borough model](../../domains/economics/commuting/) excludes workers who live or work outside New York City. Housing supply is shifted at fixed rent. Rent and employment then adjust together. |
| [78](../gallery.md#649-cloud-condensation-nuclei-over-the-southern-ocean) | The [Southern Ocean measurements](../../domains/chemistry/aerosol/ace.md) are paired at five-minute resolution. Only the 2,008 later observations appear in the plot. Both fitted models use the same earlier records. |
| [79](../gallery.md#6831-when-an-oxygen-interval-misses-the-observation) | The [Connecticut comparison](../../domains/hydrology/stream_metabolism.md) holds out dates from August onward. The left panel selects the French River 2015 day with median daily RMSE among 51 test days. The right panel uses pointwise intervals at 99 nominal levels, with C++ rates and the independent covariance calculation. |
| [80](../gallery.md#6315-one-redshift-for-several-emission-lines) | The [SDSS fit](../../domains/astronomy/emission_lines/) uses plate 0266, MJD 51602, fiber 0015. The figures show two windows. All six line families enter the joint fit, with a local quadratic continuum in each of 18 sections. The catalog shift is opened after fitting. |

## Finite records and observation

Plates 65–72 cover [survival, theta functions and a detector](../gallery.md#6720-snapshots-and-surviving-paths), [molecular motion](../gallery.md#647-the-last-exit-and-the-first-arrival), [weather, vegetation and policy](../gallery.md#6824-which-size-distribution-predicts-later-storms). [The generator](readouts.cpp) writes tables inside a temporary build subdirectory created by [the renderer](readouts.py). Use `--output DIR` to change where the images are written. These commands assume a single-configuration build from the infrastructure root with the foundation submodules initialized, NumPy, SciPy and Matplotlib.

```sh
work=build/readouts
fields=build/field-methods
cmake -S docs/gallery-experiments -B "$work/gallery" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/gallery" --target plot_readouts plot_baltimore
node development/tools/check-field-methods.mjs --suite=fields --suite=environment --offline
python docs/gallery-experiments/readouts.py "$work/gallery" --fields "$fields"
```

The first three examples need no external observations.

* **65** uses twelve sites with activation parameter 2 and a full initial ring. The left panel updates the conditional distribution in steps of 0.1 and accumulates log survival. The right panel compares the two [long-time laws](../../foundations/klimax/criticality/activity.md).
* **66** evaluates the [genus-two theta function](https://github.com/huangwanhong-maker/physis/blob/99642e725436b726beb5508ac420c346e9cf6f31/geometry/jacobian.md) on a real 113 × 113 grid. The common imaginary diagonal is 0.72. The two half-characteristic vectors are both $(1/2,1/2)$. The generator checks the analytic truncation bound at each point. Roundoff near zeros is a separate source of error.
* **67** uses the [stationary ring comparison](../../foundations/klimax/criticality/reversal.md) at three camera settings. The reference computes a second set of word probabilities using backward matrix products.

### Optional observed and simulated records

Each of the last five arguments below enables one more figure. The commands before rendering obtain the inputs and run separate numerical checks. The weather and MODIS services can revise earlier values. Consult the linked guides for the reference hashes and observation choices.

```sh
python data/acquisition/fetch.py open-meteo-hourly --profile melbourne
rain=data/cache/open-meteo-hourly/melbourne/hourly.json
python foundations/klimax/criticality/tests/rain_reference.py \
  "$fields/klimax/check_klimax_bursts" --source "$rain"
python domains/molecular-science/kinetics/tests/alanine.py \
  "$fields/molecular_science/check_molecular_science_reactive" --cache "$work" --download
python domains/geography/trajectories/tests/validate_wallaby.py \
  "$fields/geography/trajectories/check_geography_trajectories" --cache "$work/site"
curl -fL https://psmsl.org/data/obtaining/rlr.annual.data/148.rlrdata -o "$work/148.rlrdata"
python domains/policy/pathways/tests/baltimore.py "$work/148.rlrdata" "$work/gallery/plot_baltimore"
curl -fL https://raw.githubusercontent.com/synth-inference/synthdid/master/data/california_prop99.csv \
  -o "$work/california.csv"
python docs/gallery-experiments/readouts.py "$work/gallery" --fields "$fields" \
  --rain "$rain" --alanine "$work" --wallaby "$work/site" \
  --baltimore "$work/148.rlrdata" --california "$work/california.csv"
```

* **68** compares two [conditional event-size distributions](../../foundations/klimax/criticality/bursts.md) in Melbourne. The figure uses a 0.1 mm threshold and one-hour bins. Events spanning New Year within the test period keep their onset year.
* **69** uses the [six-state kinetic model](../../domains/molecular-science/kinetics/) on two 250 ns simulations. Error bars use ten blocks, so transition counts that cross those block boundaries enter the main curves but are excluded from the jackknife.
* **70** evaluates the [Wallaby Creek series](../../domains/geography/trajectories/) twice, with at most six breaks and with none. The smoother removes seasonal terms on training dates. Forecasts include seasonality. If the MODIS cache is missing the site reader requests it.
* **71** compares one fixed monitored rule in both sample selections of the [Baltimore exercise](../../domains/policy/pathways/). The reader checks that the same actions are being compared. Fractional breaches use the nominal law or its nested stress set. These are probabilities within the specified historical scenarios.
* **72** traces the [synthetic difference-in-differences](../../domains/economics/synthetic/) donor envelope on 61 tolerances. The plotted comparison includes the weighted pre-policy adjustment. Its range holds date weights fixed and allows all convex donor weights meeting the stated constraint in every pre-policy year.

## Criticality, measurement and memory

[Plates 57–64](transitions.py) appear in sections [67.15–19](../gallery.md#6715-where-finite-lattices-agree), [68.22–23](../gallery.md#6822-an-unstable-sequence-of-stable-seasons) and [63.14](../gallery.md#6314-transit-depth-from-fitted-pixels). The synthetic calculations have no data downloads. From the root with Calx, Morphe, Physis, Tyche, Kinesis, Syntaxis and Peira initialized, install NumPy, Matplotlib and SciPy, then run

```sh
work=build/transitions
cmake -S docs/gallery-experiments -B "$work/gallery" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/gallery" --target plot_transitions
cmake -S foundations/klimax -B "$work/klimax" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/klimax" --target check_klimax_relaxation
python docs/gallery-experiments/transitions.py "$work/gallery" \
  --relaxation "$work/klimax/check_klimax_relaxation"
```

[The generator](transitions.cpp) writes eight CSV tables to its working directory. The renderer runs it in a temporary folder inside the specified build directory. Choose `--output DIR` to put the figures somewhere else.

* **57 and 58.** [Ising densities](../../foundations/klimax/criticality/) give magnetization moments, their Binder ratio and intersections between adjacent sizes. The [percolation example](../../foundations/klimax/criticality/percolation.md) uses the same random streams as the SciPy check. Each trial contributes the entire occupation curve. The normal approximation shown in the figure is for the root of the average curve.
* **59.** The [branching experiment](../../foundations/klimax/criticality/tests/relaxation_reference.py) supplies independent innovations in 32 trials with one periodic drive. The C++ fit uses the 12 successive lag regressions after either global or time-specific centering. Running the Python reference separately also verifies the fit and jackknife uncertainty.
* **60.** A qubit with zero internal Hamiltonian couples through $Z$ to Gaussian noise with correlation $c\exp(-r|t|)$, $c=0.28$ and $r=0.6$. Its initial state has $X=+1$. A pulse $X$ at time 2 reverses the sign of the coupling in the toggling frame. The solver advances the entire hierarchy with step 0.0025 and samples every 0.02. Compare a second run that discards all auxiliary operators at the pulse and a control with no pulse.

  Set $u=\min(t,2)$, $v=t-u$ and $f(s)=s/r-(1-e^{-rs})/r^2$. Integrating the covariance over the two time intervals with the appropriate signs gives the exact spin contrast

  $$
  \langle X(t)\rangle=\exp\left[-4c\left(f(u)+f(v)-
  \frac{(1-e^{-ru})(1-e^{-rv})}{r^2}\right)\right].
  $$

  Resetting the environment deletes the cross term. With no pulse use $f(t)$ alone. The generator checks all three solutions at depth 16. The figure shows the maximum error for the echo alone.
* **61.** The [finite detector experiment](https://github.com/huangwanhong-maker/physis/blob/4c386528500caccc9a6d2a35b87f55c695fa91a8/quantum/records.md) enumerates 243 records. The tilt is calibrated to a target mean. Every record is replayed under both instruments, then its log probability under the tilted instrument is corrected and compared with its original value.
* **62.** The [seasonal example](../../domains/ecology/foodweb/#3-dynamics-and-perturbations) varies the duration of both seasons together. The second panel starts from $(0,1)$ and plots the Euclidean norm. The averaged generator is a rotation plus uniform decay, giving $e^{-t}$. The ordered cycle at unit duration has multiplier $(7+\sqrt{48})e^{-2}$.

### Two observational additions

**63** uses a quality-screened Melbourne Sentinel-2 window and **64** uses NASA Kepler-8 pixels. Follow the [landscape guide](../../domains/geography/landscape/#melbourne-sentinel-2-example) to prepare `build/landscape/scene.csv` and the associated executable. The [Kepler comparison](../../domains/astronomy/photometry/#4-kepler-8-quarter-4) downloads its two FITS files on first use and verifies the held-out estimates against NumPy. Either optional argument can be omitted independently.

```sh
cmake -S domains/astronomy -B "$work/astronomy" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/astronomy" --target check_astronomy_photometry
python domains/astronomy/photometry/tests/validate_kepler.py \
  "$work/astronomy/photometry/check_astronomy_photometry" --cache "$work" --output "$work/kepler8.csv"
python docs/gallery-experiments/transitions.py "$work/gallery" \
  --landscape build/landscape/landscape/check_geography_landscape build/landscape/scene.csv \
  --kepler "$work/kepler8.csv"
```

## Observational comparisons

[Plates 52–56](measurements.py) combine public measurements or schedules with modeled quantities in sections [63.13](../gallery.md#6313-an-rr-lyrae-star-and-its-daily-alias), [64.6](../gallery.md#646-the-liquid-compositions-after-separation) and [68.19–21](../gallery.md#6819-a-radar-change-over-búzi). The inputs are independent. Run any subset of the five renderer invocations. Initialize the foundations listed for section 68 including those for decisions, and install NumPy, SciPy and Matplotlib. Use the repository root as the working directory.

```sh
work=build/observational-comparisons
mkdir -p "$work"
cmake -S docs/gallery-experiments -B "$work/gallery" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/gallery" --target plot_measurements plot_trade
```

### Star and liquid

[The first C++ calculation](measurements.cpp) searches 29,481 frequencies, then refits the leading peak and daily alias with six harmonics in each filter. Points and curves in a filter have the same offset, the empirical mean of its measurements. The [Stripe 82 preparation](../../domains/astronomy/variability/tests/fixtures/stripe82.py) verifies the source archives before extracting star 1019544.

```sh
python domains/astronomy/variability/tests/fixtures/stripe82.py --output "$work" --download
python docs/gallery-experiments/measurements.py "$work/gallery" --star "$work/stripe82-1019544.tsv"
```

The [phase comparison](../../domains/chemistry/phases/liquids.md) reads a NIST ThermoML record. The renderer fits two models with fixed nonrandomness parameters, checks their supporting tangents and plots the predictions at the experimental temperatures. The initial download populates the local cache.

```sh
cmake -S domains/chemistry -B "$work/chemistry" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/chemistry" --target check_chemistry_miscibility
python domains/chemistry/phases/tests/thermoml.py "$work/chemistry/check_chemistry_miscibility" \
  --download --cache "$work/chemistry"
python docs/gallery-experiments/measurements.py "$work/gallery" --liquid "$work/chemistry"
```

### Radar, trains and trade

The [Búzi radar comparison](../../domains/geography/remote_sensing/sar.md) fetches image windows from Digital Earth Africa on its first run. Each panel applies the Benjamini–Yekutieli adjustment separately at 0.05. The results depend on the assumed effective number of looks per 4 × 4 block.

```sh
cmake -S domains/geography -B "$work/geography" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/geography" --target check_geography_sar
python docs/gallery-experiments/measurements.py "$work/gallery" --radar "$work/geography"
```

For rail use the [Victoria GTFS Schedule](https://opendata.transport.vic.gov.au/dataset/gtfs-schedule) metropolitan train archive described in the [routing comparison](../../domains/urban-science/journeys/README.md#melbourne-metropolitan-rail). This figure uses `2.zip` with SHA-256 `8073a432b5454a76370e47f1b5cab73ffc17cf62005888bd4f8ad1df5ed10a27`. A current timetable may no longer include the date shown. The generator expects 225 stations and 1,858 linked runs. It computes local map coordinates from latitude and longitude differences relative to Box Hill. Distances are illustrative and do not enter the routing calculation.

```sh
python domains/urban-science/journeys/tests/fixtures/melbourne.py \
  --feed data/cache/transit-feeds/melbourne/2.zip --date 2026-12-02 \
  --output "$work/melbourne.tsv" --stations "$work/stations.tsv"
python docs/gallery-experiments/measurements.py "$work/gallery" --rail "$work"
```

The [trade example](../../domains/economics/equilibrium/README.md#a-30-economy-trade-experiment) uses Peter Herman's 2006 purchases. The [reference script](../../domains/economics/equilibrium/tests/reference.py) checks the file and compares all modeled values with an independent solution before writing the plotting table. The local prediction exponentiates the linearized log change. All changes are relative to the sample baseline.

```sh
curl -fsSL 'https://gist.githubusercontent.com/peter-herman/13b056e52105008c53faa482db67ed4a/raw/83898713b8c695fc4c293eaa78eaf44f8e880a85/sample_gravity_data.csv' \
  -o "$work/purchases.csv"
python docs/gallery-experiments/measurements.py "$work/gallery" --trade "$work/purchases.csv"
```

Use `--output DIR` to change where images are saved. Prepared files, CSV tables and downloaded data remain in the ignored build directory.

## Section 68 · Environment, nature and resilience

For [plates 34–42](../gallery.md#68-environment-nature-and-resilience) initialize Calx, Morphe, Physis, Syntaxis, Tyche, Kinesis and Peira and install NumPy and Matplotlib. The acquisition step uses the [historical weather](../../data/registry/open-meteo-hourly.json) and [Freetown flood](../../data/registry/freetown-flood-risk.json) registries. Review the terms and storage requirements there. Skip the download if these records are already cached.

```sh
python data/acquisition/fetch.py open-meteo-hourly freetown-flood-risk
cmake -S docs/gallery-experiments -B build/gallery-experiments -DCMAKE_BUILD_TYPE=Release
cmake --build build/gallery-experiments --parallel 2 --target plot_weather plot_water_security plot_nature plot_environment
python docs/gallery-experiments/weather.py build/gallery-experiments
python docs/gallery-experiments/water_security.py build/gallery-experiments
python docs/gallery-experiments/nature.py build/gallery-experiments
python docs/gallery-experiments/environment.py build/gallery-experiments
```

The scripts keep numerical tables under the supplied build directory. Pass `--output DIR` to write figures separately. Weather and environment also accept `--cache DIR` to locate registered data. A revised weather archive or different font and plotting versions may change the rendered figures.

| Plates | Inputs and comparison |
|---|---|
| [34–35](weather.cpp) | [Open-Meteo hourly data](https://open-meteo.com/) near Melbourne, from Copernicus ERA5, aggregated on UTC days. Synthetic temperature adjustment, SPI and FAO-56 demand use a separate 40-year reference. |
| [36–37](water_security.cpp) | Synthetic urban storm including recession, tracer and bypass, then two monthly policies with the same inflows. |
| [38–39](nature.cpp) | Synthetic repeated visits to 320 sites and a separate eight-site conservation decision under three futures. |
| [40–42](environment.cpp) | Nine synthetic stations and 384 population cells, the [World Bank and JBA Freetown simulated loss table](https://datacatalog.worldbank.org/search/dataset/0066934/freetown-sierra-leone-flood-risk-assessment) by area, and a separate synthetic 30-year pathways experiment. |

The Melbourne and Freetown inputs are shared under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See [credits](../gallery.md#69-credits) and the [environmental methods survey](../environment-and-resilience.md) for assumptions and numerical checks.

### GIS, satellite and forest observations

[Plates 43–46](../gallery.md#6810-which-observations-survive-the-satellite-mask) also use SciPy and the geography check executables. The [renderer](observations.py) runs the independent [satellite comparison](../../domains/geography/remote_sensing/tests/validate_scene.py) and [inventory scans](../../domains/geography/scan/tests/validate_trees.py). [The two synthetic experiments](observations.cpp) enumerate plot pairs and move a district boundary across a flood raster.

```sh
python data/acquisition/fetch.py melbourne-urban-forest
cmake -S domains/geography -B build/geography -DCMAKE_BUILD_TYPE=Release
cmake --build build/geography --parallel 2 --target check_geography_scan check_geography_remote_sensing
cmake -S docs/gallery-experiments -B build/gallery-experiments -DCMAKE_BUILD_TYPE=Release
cmake --build build/gallery-experiments --target plot_observations
python docs/gallery-experiments/observations.py build/gallery-experiments --geography build/geography
```

The first run reads a small scene window from [Earth Search](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A). Pass `--imagery-cache DIR` to reuse the NumPy window from a prior validation. The [City of Melbourne tree inventory](../../data/registry/melbourne-urban-forest.json) may change on later retrievals. The renderer reads this through `--cache` and stores derived tables inside the gallery build. All four images are written to `--output`, by default `assets/gallery`.

### Urban heat and decisions

For [plates 47–51](../gallery.md#6814-two-warm-days-in-melbourne) also initialize Nomos, Apodeixis, Heuresis and Tekmerion. Keep the preceding foundations and Python dependencies. The [renderer](decisions.py) runs the [sensor comparison](../../domains/urban-science/thermal/tests/validate_melbourne.py) with the [City of Melbourne measurements](https://data.melbourne.vic.gov.au/explore/dataset/microclimate-sensors-data/). It downloads the observation window on first use and stores it under the build directory. Pass `--air-cache DIR` to reuse another copy.

```sh
cmake -S domains/urban-science -B build/urban-science -DCMAKE_BUILD_TYPE=Release
cmake --build build/urban-science --target check_urban_thermal
cmake -S docs/gallery-experiments -B build/gallery-experiments -DCMAKE_BUILD_TYPE=Release
cmake --build build/gallery-experiments --target plot_decisions
python docs/gallery-experiments/decisions.py build/gallery-experiments
```

[The decision program](decisions.cpp) writes synthetic examples to `decisions-data` in the build. Plate 48 compares two orders of the same pipe repairs. Plate 49 varies monthly requests and June–December inflows for the [reservoir](../../domains/hydrology/water_security.md) and scores the trained rule on an interleaved grid. A failure means annual delivery below 95% of requested volume. Plate 50 imposes a 30% worst-case limit on service failure with the [four-state constraints](../../domains/policy/robustness/). Plate 51 uses the [eight-household survey](../../domains/economics/distribution/examples/survey.hpp), with person weights, price indices and an equivalence scale. The synthetic examples are separate calculations.

## Section 63 · Astronomy and spaceflight

The [six additions to the astronomy gallery](../gallery.md#637-mixed-modes-in-a-red-giant) use plates 28–33. From the repository root, with the Calx, Morphe, Physis, Syntaxis and Tyche submodules initialized and NumPy and Matplotlib installed, run the following.

```sh
cmake -S docs/gallery-experiments -B build/gallery-experiments -DCMAKE_BUILD_TYPE=Release
cmake --build build/gallery-experiments --target plot_starlight plot_reconstruction plot_skies
python docs/gallery-experiments/starlight.py build/gallery-experiments
python docs/gallery-experiments/reconstruction.py build/gallery-experiments
python data/acquisition/fetch.py desi-dr2-bao
python docs/gallery-experiments/skies.py build/gallery-experiments
```

| Plates | Generator | What to vary |
|---|---|---|
| 28–29 | [Stellar modes and orbits](starlight.cpp) | Change the envelope rotation while holding the core rate fixed. Move the day of the forecast to see when the two sky positions separate. |
| 30 | [Acoustic reconstruction](reconstruction.cpp) | Both 64³ fields use the same initial phases. Vary the 14 Mpc smoothing scale or the shell width. Correlations are averaged over populated bands, giving each equal weight. |
| 31–33 | [Pulses, electron columns and expansion](skies.cpp) | Change the pulse mask, the extragalactic DM selection interval or the covariance length. Plate 33 uses the cached [DESI DR2 table](../../data/registry/desi-dr2-bao.json). |

Each script runs its executable and keeps the CSVs in a subdirectory of the build directory. Pass `--output DIR` to render elsewhere. The sky script accepts `--cache DIR` pointing to a directory containing `desi-dr2-bao`. The noise seed is fixed. The exact normal draws and PNG bytes can depend on the C++ standard library and the Python rendering environment. The [earlier astronomy gallery](../../domains/astronomy/figures/) has its own reproduction steps.

## Section 67 · Shape, response and motion

The [first fourteen figures](../gallery.md#67-shape-response-and-motion) use synthetic
inputs, published water parameters and thermal coefficients already in the library. Initialize calx,
morphe, physis, syntaxis and tyche. No data download is needed.

```sh
cmake -S docs/gallery-experiments -B build/gallery-experiments -DCMAKE_BUILD_TYPE=Release
cmake --build build/gallery-experiments --target plot_forms plot_patterns plot_resonance
python docs/gallery-experiments/forms.py build/gallery-experiments
python docs/gallery-experiments/patterns.py build/gallery-experiments
python docs/gallery-experiments/resonance.py build/gallery-experiments
```

[The generator](forms.cpp) writes tables in `forms-data` under the build
directory. [The renderer](forms.py) uses NumPy and Matplotlib and accepts
`--output DIR`. Use the executable directory for a multi-configuration build.

| Plate | Calculation and check |
|---|---|
| 14 | Intersect $x^2+y^2=1$ and $y=x^2+p$ for rational shifts spaced by 1/40. Verify quotient dimension four and count isolated real roots at the two illustrated shifts. |
| 15 | Recompute five gas species at 240 kPa every 5 K. Check elemental balance and the nonnegative equilibrium heat increment. |
| 16 | Rotate the shared edge through 90° and reassign adjacent cells. Check that the oriented areas sum to four on both sides of the move. |
| 17 | Evolve an open XX chain with symmetric sweeps, bond cap four and discarded weight target $10^{-14}$. Check one-particle probability and central-cut entropy at each output time. |
| 18 | Compute intrinsic areas and geodesic tangents in the unit disk. Check Gauss–Bonnet for equilateral triangles with vertex radii from 0.005 to 0.99. |
| 19 | Start from a normal root with mean zero and variance 0.25. Condition on three tips with measurement variance 0.015, diffusion rate 0.4 and attraction either zero or one. Check the marginal branch variances. |
| 20 | Place 377 sites on a unit spherical cap with opening 1.15 radians. Recover both divergence angles from the positions. |
| 21 | Cut a 44 by 24 torus mesh along axial and meridian periods. Check the signed chart area and each triangle orientation. |
| 22 | Solve a monovalent electrolyte in 256 intervals at 141 separations. Check charge neutrality and the force direction. |
| 23 | Invert a Plummer profile and integrate over unobserved velocities. Check normalization of all three projections. |
| 24 | Compute two-mode covariances from vacuum. Check each mean photon number against the single-mode occupation law. |
| 25 | Complete the square lattice presentation. Verify its confluence certificate and count canonical words in both groups. |
| 26 | Compute Franck–Condon factors for 1,225 states up to 48 total vibrational quanta. Check the largest factor and integrated probability before and after Gaussian broadening with $\sigma=260$ cm⁻¹. |
| 27 | Evaluate the periodic potential on two unit-area tori on 181 by 181 grids. Check mean zero by quadrature, locate critical points and verify their values and Hessian signatures. |

[The second generator](patterns.cpp) writes `patterns-data` under the build
directory. [Its renderer](patterns.py) supports the same output option. [The third generator](resonance.cpp) and [renderer](resonance.py) use `resonance-data`. The [water model](../../domains/molecular-science/spectra/vibronic.md) documents the angle convention for the published mode mixing. The [torus calculation](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/geometry/flat_torus.md) uses a compensating background for a single source.

## Section 66 · Tensors, photons and fields

The [four experiments](../gallery.md#66-tensors-photons-and-fields) use only synthetic examples. With the submodules present, run the following commands from the repository root. No observation files are required. Python needs Matplotlib and NumPy.

```sh
cmake -S docs/gallery-experiments -B build/gallery-experiments -DCMAKE_BUILD_TYPE=Release
cmake --build build/gallery-experiments --target plot_fields
python docs/gallery-experiments/fields.py build/gallery-experiments
```

[The C++ program](fields.cpp) writes CSV files to `fields-data` beneath the chosen build directory. [The renderer](fields.py) writes four figures in `assets/gallery`. The program checks the analytic two-level correlation, dipole stability and the recovered E and B bands before rendering. The tensor experiment compares a cost lower bound to a sum upper bound. It uses rational enclosures until the final conversion for plotting.

## Section 65 · From molecules to the microwave sky

[The figures](../gallery.md#65-from-molecules-to-the-microwave-sky) use C++20 experiments and a Python renderer. Run from the repository root. The renderer requires NumPy and Matplotlib. The reference environment used GCC 14.2 and Python 3.13. The C++ standard library controls the normal random draws in the exchange experiment. Other compilers, fonts and numerical libraries can change the rendered bytes.

```sh
git submodule update --init foundations/calx foundations/morphe foundations/physis foundations/syntaxis foundations/tyche
python data/acquisition/fetch.py lamda-co eht-m87 desi-dr2-bao pantheon-plus gw170817-low-spin
python domains/astronomy/interferometry/tests/prepare.py
python domains/astronomy/gravitational_waves/tests/extract_gw170817.py
cmake -S docs/gallery-experiments -B build/gallery-experiments -DCMAKE_BUILD_TYPE=Release
cmake --build build/gallery-experiments --parallel 3
python docs/gallery-experiments/render.py build/gallery-experiments --csv build/gallery-data
```

`--output DIR` writes the PNGs elsewhere. Omitting `--csv` leaves no tables behind. The renderer fails on missing inputs. With a multi-configuration CMake generator, pass the directory containing the built executables. The five cache manifests include source links and checksums. The M87 and GW170817 preparation steps select a single band and a single physical quantity respectively.

| Figure | Calculation | Source and interpretation |
|---|---|---|
| 1 | [energy.cpp](energy.cpp) | H₂ at fixed distances, RHF and UHF compared with singlet full CI in STO-3G. Switch the initial orbital rotation when the spin curvature changes sign. |
| 2 | [energy.cpp](energy.cpp) | Model diffusion coefficients of 10⁻⁹ m²/s, 1 mol/m³ oxidized solute, 0.6 mm cell, 1,200 finite volumes and a 2.5 ms step. Impedance adds 1 mol/m³ reduced solute, 0.001 Ω m² and 0.25 F/m². |
| 3 | [gas.cpp](gas.cpp) | [LAMDA CO](../../data/registry/lamda-co.json), 75% para-H₂ and 25% ortho-H₂. The plotted temperature is a source-frame disk average above background. |
| 4 | [radio.cpp](radio.cpp) | [EHT 2017 M87 release](../../data/registry/eht-m87.json), high band on 11 April. Raw measured amplitudes and unweighted circular mean phase. No synthesis from the EHT phases. |
| 5 | [radio.cpp](radio.cpp) | A separate, noiseless three-point synthetic sky on a 61 by 61 grid. The first panel has unit peak, the second is in Jy per dirty beam and the last in Jy per restoring beam. |
| 6 | [distances.cpp](distances.cpp) | [DESI DR2](../../data/registry/desi-dr2-bao.json), [Pantheon+](../../data/registry/pantheon-plus.json) and [GW170817](../../data/registry/gw170817-low-spin.json). The left panel subtracts the minimum on each grid with step 0.001. The right panel uses a log-uniform prior on 20–160 km/s/Mpc and the historical host flow. |
| 7 | [hydrogen.cpp](hydrogen.cpp) | [Neutral primordial hydrogen](../../domains/astronomy/cosmology/hydrogen21.md) from z = 300 to 30. No model of later luminous sources. |
| 8 | [exchange.cpp](exchange.cpp) | Five temperatures, 1,000 burn-in and 10,000 retained sweeps. Sample every fifth sweep and delete 200 sampled sweeps together in each jackknife block. Temperature estimates share the same draws. |
| 9 | [water.cpp](../../domains/molecular-science/spectra/water.cpp) | Unconstrained classical water, 0.1 fs time step, coordinates and velocities saved every fifth step. Normalize each spectrum over its full band before showing the bend and stretch windows. |

See the [method comparison](../chemistry-and-astronomy.md) for numerical checks and the scope of the models.
