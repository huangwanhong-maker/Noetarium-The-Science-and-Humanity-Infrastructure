# geography

*Status: draft. Field, height 2.* Geography in all its branches, as the work requires ([ADR 0010](../../development/decisions/0010-domain-organised-fields-and-applications.md)).

## 1. Scope

| Branch | Scope | Status |
|---|---|---|
| Cartography and GIS | Map design; map projections; spatial data models (vector and raster); polygons on rasters and areas on the sphere; joins of data to places; zonal statistics (fields summarised over regions on the sphere); coordinate reference systems in practice; spatial analysis and spatial statistics | draft for [exact planar overlay and conservative remapping](overlay/) in C++ and projections, rasters, joins and spherical zonal statistics in JavaScript |
| Landscape analysis | Mapped patch structure, the effect of a single-cell change, coverage bounds and tests across thresholds | [draft in C++](landscape/) |
| Geographic grids | Conservative mean and total transfer on an ellipsoid, subcell reconstruction, sensitivity to shared errors and fractional coverage | [draft in C++](remap/) |
| Change of support | Bayesian count disaggregation, exact control totals, joint uncertainty across target areas and a Melbourne census holdout | [draft in C++](disaggregation/) |
| Spatial analysis | Conditional spatial scans for counts or binary marks, strata, Euclidean distances and travel-time catchments | [draft in C++](scan/) |
| Terrain connectivity | Water levels, barrier crossings, area, volume and exact effects of closing individual links and cells | [draft in C++](terrain/) |
| Physical geography | Geomorphology and terrain; rivers, drainage basins and the hydrological cycle on land; soils; biogeography | draft for terrain and drainage (JavaScript: `hydrology.js`: slope, depressions filled by Priority-Flood, D8 flow on the sphere, upstream area, watersheds and paths); the rest planned |
| Remote sensing | Reflectance and radar backscatter, quality masks, spectral and polarimetric indices, composites, seasonal and radar change detection, interferometric coherence and area estimation from reference labels | draft for [optical imagery](remote_sensing/) and [synthetic aperture radar](remote_sensing/sar.md) |
| Change map assessment | Sampling strata distinct from mapped classes, paired transitions, area and accuracy uncertainty, alternate interpretations and random audits | [draft in C++](map_audit/) |
| Radar deformation | Referenced InSAR time series, correlated errors, ambiguity checks, line-of-sight fusion and GNSS agreement | [draft in C++](deformation/) |
| Inland water altimetry | Lake level calibration by repeat track, area–elevation storage change, correlated uncertainty and bounds between overpasses | [draft in C++](altimetry/) |
| Satellite time series | Bayesian analysis of multiple trend and seasonal changes, uncertain dates across observation gaps, posterior smoothing and held-out prediction | [draft in C++](trajectories/) |
| Burn scars | Seasonal spectral loss, uncertain first detections with cloud gaps, sustained recovery and agreement with severity maps | [draft in C++](burn_scar/) |
| Human geography | Population, settlement, land use, and human–environment interaction | draft for population (GHS-POP on a grid, `data/products/population_grid.py`, summed over regions by `zonal.js`; exposure to hazards in the Earth Atlas); the rest planned |
| Other branches | Added as the work requires, for example historical geography | planned |

## 2. Dependencies

- **Domains:** geodesy, for reference systems and the figure of the Earth.
- **Foundations** include Physis for projections, geodesics and radiation, Morphe for planar subdivisions and complexes, Calx and Klimax for numerical methods and lattice connectivity, and Tyche for Bayesian estimation.

## 3. Code

Use [`geography::overlay`](overlay/) to intersect a polygon with different raster grids. Counts, intensities and categorical land change have different aggregation rules. For satellite products use [`geography::remote_sensing`](remote_sensing/) to calibrate bands, screen pixels, track changes and distinguish mapped area from sampled evidence. For sites, catchments and networks use [`geography::scan`](scan/) to compare local event counts with their denominators while accounting for the full window search. Use [`geography::landscape`](landscape/) for class-specific effective mesh size, bottlenecks, single-cell gains and losses, missing data and conditional block permutations. These C++20 libraries use explicit spatial support. The caller must supply compatible projections and align imagery before combining bands.

Use [`geography::terrain`](terrain/) to measure the part of a low-lying region connected to specified water sources, with elevation and crossing uncertainty. The Melbourne example compares two adjacency rules on a terrain tile. [Contributing area and downstream transport](terrain/routing.md) compare five drainage choices around Freetown.

Use [image persistence](landscape/persistence.md) to locate separate patches and enclosed gaps that survive uncertainty in site values and coverage. The worked satellite example reports core and possible areas across a threshold band.

Use [`geography::disaggregation`](disaggregation/) to estimate counts under new boundaries and retain joint uncertainty when aggregating predicted areas. The [Melbourne validation](disaggregation/melbourne.md) tests predictions on 61 withheld source areas and reconstructions on 1,967 finer areas.

Use [`geography::deformation`](deformation/) to infer motion from a network of unwrapped interferograms and test which components of motion the viewing geometry resolves. The examples use Envisat observations over Etna and paired Sentinel-1 and GNSS velocities in Iceland.

Use [`geography::altimetry`](altimetry/) to match lake observations to gauges, infer storage changes and bound the time below a level between measurements. The [SWOT case](altimetry/swot.md) checks 97 US lakes against later gauges and compares Calamus Reservoir storage changes with Reclamation records.

Use [`geography::trajectories`](trajectories/) to analyze an irregular history at a site or cell. The Wallaby Creek example compares 25 years of satellite vegetation indices with a documented disturbance and evaluates forecasts on five held-out years.

Use [`geography::burn_scar`](burn_scar/) to test persistent departures from historical reflectance indices when observations are masked. The [two-fire study](burn_scar/fires.md) calibrates in New Mexico, checks a held-out California site against Landsat-based severity maps, and tracks five summers of recovery.

Use [`geography::map_audit`](map_audit/) for a probability sample with two-date reference labels. The [USGS case](map_audit/nlcd.md) reconciles mapped and sampled land-cover change and tests how alternate interpretations affect the sign of net upland forest change.

With Calx, Klimax, Morphe, Physis and Tyche initialized, run from the repository root.

```sh
cmake -S domains/geography -B build/geography -DCMAKE_BUILD_TYPE=Release
cmake --build build/geography --parallel 2
ctest --test-dir build/geography -V
```

`js/index.js` exports `projections.js`, `raster.js`, `join.js`, `zonal.js` and `hydrology.js`. The checks (projections against Šavrič et al. 2018, rasters, joins of the World Bank's economies to Natural Earth's countries, the land fraction, water in shaded relief; zonal statistics against closed forms on the sphere and GHS-POP against Japan's census; drainage of synthetic surfaces and of five great basins on ETOPO 2022) are run by:

```
node domains/geography/tests/run-tests.mjs
```

## 4. Notes

- [Equal-area maps and data per place](theory/equal-area-maps.md)
- [Zonal statistics on the sphere](theory/zonal-statistics.md)
- [Drainage from elevation](theory/drainage-from-elevation.md)

## 5. Candidate Bridges

- `coasts`, joining geography and oceanography;
- [hydrology](../hydrology/) now joins geography and meteorology. Its water balance and routing models can use drainage areas computed by `hydrology.js`.

## 6. Used By

[Navigation](../navigation/), [climate](../climate/), [hydrology](../hydrology/), [ecology](../ecology/) and the Earth Atlas.
