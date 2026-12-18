# Overlapping footprints on a sphere

Comparing the means from two satellite visits can mix a change in the field with a change in the area observed. Use the same part of the study region on both visits. A pixel that crosses a boundary contributes only the area inside. If several pixels observe a point, first average their values locally, then count that area once.

Use [`arcs.hpp`](include/geography/remap/arcs.hpp) and [`mosaic.hpp`](include/geography/remap/mosaic.hpp) with the C++20 target `geography::remap`. All returned areas are **steradians**. Multiply by the square of the sphere radius for physical area or by $(180/\pi)^2$ for square degrees of sky. Coordinates must already refer to the same frame and epoch.

## A comparison with a known answer

```cpp
#include <geography/remap/mosaic.hpp>
#include <iostream>

int main() {
  using namespace geography::swath;
  auto sector = [](double a, double b) {
    return Polygon({{a,0}, {b,0}, {0,90}});
  };
  std::vector<Polygon> pixels{sector(0,30), sector(30,60), sector(60,90),
                              sector(20,50), sector(50,80)};
  Mosaic m(sector(0,90), pixels);
  Field values{7,1,4,2,3}, first{1,1,1,0,0}, second{0,0,0,1,1};
  auto x = combine(m, values, first);
  auto y = combine(m, values, second);
  auto z = compare(m, values, first, second);
  if (!z.change) return 1;
  std::cout << *y.mean - *x.mean << " on separate regions, "
            << *z.change << " over " << z.first.area << " sr in common\n";
  return std::abs(*z.change + .5) > 1e-12;
}
```

The first visit sees the full octant, with mean 4. The second sees only 20°–80°, with mean 2.5. On that common region, the first visit contributes 10°, 30° and 20° of longitude to a mean of 3. The difference shrinks from −1.5 to −0.5.

## Geometry

`Polygon` takes an ordered list of longitude and latitude pairs in degrees, in either orientation. Leave out the repeated closing vertex. The boundary must be strictly convex, with shorter great-circle sides. Each vertex must have positive dot product with the normalized sum of vertex directions. Degenerate edges, collinear vertices and footprints too large for this convention are rejected. Split more complicated domains into suitable convex pieces first. For latitude parallels and a reference ellipsoid use the [rectilinear grid methods](README.md).

- `solid_angle()` uses a triangle fan with the [van Oosterom–Strackee determinant formula](https://doi.org/10.1109/TBME.1983.325207). Vertices are unit directions. Taking two edge differences before forming the determinant preserves small angles. `contains` includes the boundary.
- `intersection(p,q)` clips one polygon by the inward hemispheres of the other. The unit ray through the crossing of a chord with a plane gives the corresponding arc crossing. For nearly coincident boundaries the side test treats distances within $\max(2\times10^{-16},32\epsilon)$ of zero as boundary in long double arithmetic. This is a floating point algorithm. Tiny slivers near tolerance may be lost or merged.
- `Mosaic(region, pixels, max_faces)` splits the window in turn by each pixel, retaining the membership of every inside and outside part. Separating edges and disjoint spherical caps skip many tests. For each distinct set of contributing indices, `zones()` gives the sum of areas, including the empty set when there is a gap. `residual()` is the partition total minus the window area. A discrepancy larger than $10^{-9}$ of the window throws. A small residual alone cannot establish accuracy.
- Construction visits existing pieces for each relevant pixel and may be expensive where many boundaries cross. `faces()` gives the final number of convex pieces before grouping. The default cap of 100,000 faces raises an exception before accepting a more complex partition. For wider surveys use a spatial index and tile the sky or surface with nonoverlapping windows. Combine integrals and areas before dividing. Keep source IDs consistent across tiles.

[Angular masks in galaxy surveys](https://academic.oup.com/mnras/article/349/1/115/3101535) use related disjoint regions and allow more general circular boundaries. [Geometric algorithms for regridding (2026)](https://gmd.copernicus.org/articles/19/6545/2026/) discusses mixed arc types, spatial indexing and numerical predicates. Instrument response functions with soft edges or changing sensitivity across the pixel require an additional measurement model.

## Averaging and uncertainty

`combine` uses equal weights by default. A zero local weight removes a footprint. A nonzero weight must be finite and positive and requires a finite measurement. The optional minimum number of active observations applies separately to both visits for `compare`.

For zone $Z$ with set $S_Z$ of active footprints and area $a_Z$, define

$$
m_Z = \frac{\sum_{i\in S_Z} w_i x_i}{\sum_{i\in S_Z} w_i},\qquad
M=\frac{\sum_{Z\in U} a_Z m_Z}{\sum_{Z\in U} a_Z}.
$$

Here $U$ contains the zones satisfying the depth requirement. The weights express reliability **within** each zone. `Summary.area` counts each accepted location once and `sampled` counts repeats. `multiplicity[k]` measures all locations covered by exactly $k$ active pixels before depth or common-area restrictions. The optional mean is empty when support is empty.

`compare` returns the two summaries restricted to common support. `change` is second minus first. `rms` is the area-weighted root mean square of **local** differences. Area-weighted averaging of locally normalized weights produces one coefficient per original observation. For a comparison, `coefficients` subtracts those two sets. Feed it to [`remap::covariance`](include/geography/remap/uncertainty.hpp) with the appropriate variances and shared factors. Pixel errors shared by several pieces are then counted consistently. The local RMS also reflects real spatial variation, sampling time, retrieval and geometry differences. It is distinct from error in the estimated mean.

## Sentinel-5P passes over the Athens region

The [driver](examples/swaths.py) reads the operational tropospheric NO₂ column and its precision from [KNMI's European files](https://temis.pmc.knmi.cloud/airpollution/no2_cams.php). Select raw `qa_value` between 76 and 100 inclusive, finite nonfill columns, and positive finite nonfill precision. Retain negative columns. Both input fields are converted to µmol m⁻². Use the supplied corners with great-circle sides on a 6,371.0088 km sphere. The study quadrilateral joins 23.22° and 24.22° E at 37.48° and 38.48° N. It includes land and sea. The southern and northern edges curve away from the parallels.

| Measure | 20 June 2023 | 21 June 2023 |
|---|---:|---:|
| Orbit | 29454 | 29468 |
| Accepted area (km²) | 8,717.871 | 9,576.262 |
| Mean on each day's observed region | 37.45587 | 39.51531 |
| Mean on the common 8,587.762 km² | 37.54202 | 39.73531 |

The region spans 9,745.737 km². The union covers 9,706.371 km². Summing sampled areas with repeats gives 18,294.550 km². Restricting both visits to their intersection gives a mean difference of **2.19329 µmol m⁻²** and a local RMS difference of **20.54778 µmol m⁻²**. Local inverse-variance weighting changes the mean difference by less than 0.000002 µmol m⁻² because same-visit overlap is small here.

Treating all reported precisions as independent gives 0.95491 µmol m⁻² standard deviation for that difference. This sensitivity calculation omits spatially correlated retrieval errors, clouds, changing atmospheric profiles and representativeness. It cannot establish a trend, an emissions change or a surface exposure. See [satellite superobservation uncertainties (2025)](https://gmd.copernicus.org/articles/18/483/2025/) and the [profile retrieval example](../../air-quality/retrieval/), which uses a different window, projection and set of required observations.

### Reproduce

```sh
b=build/earth-next/remap
cmake -S domains/geography/remap -B "$b/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b/build" --target check_geography_arcs check_geography_mosaic example_geography_swaths
ctest --test-dir "$b/build" --output-on-failure -R '^check_geography_(arcs|mosaic)$'
python3 domains/geography/remap/examples/swaths.py "$b/build/example_geography_swaths" --fetch
```

The final command requires NumPy, h5py, pyproj and Shapely 2. The optional `--fetch` uses curl with HTTP range requests for two members of the daily archives, about 162 MB combined. SHA-256 checks are in the script. The first file shares the cache of the retrieval example. Both remain under the ignored build directory.

The [C++ program](examples/swaths.cpp) took 5,135 candidate pixels after a generous bounding filter and returned 3,030 distinct source sets. An independent check projects all sides gnomonically, constructs a planar arrangement with Shapely, identifies the pixels at an interior point of each face and computes geodesic areas on the sphere with PROJ. The maximum area difference per source set was below 0.001 m² in this run. That is numerical agreement under shared geometric assumptions. Geolocation accuracy is a separate issue. Offline checks include 5,000 analytic rectangle pairs, 100 independently enumerated swaths, the poles, a date-line crossing, repeated measurements, empty support and invalid geometries.

**Data credit.** Contains modified Copernicus Sentinel-5P TROPOMI data (2023), processed by KNMI. ESA operates Sentinel-5 Precursor on behalf of the European Commission. ESA and the Netherlands Space Office developed TROPOMI jointly. ESA, the Netherlands, Germany and Belgium supported the ground segment. The European product uses the Copernicus Atmosphere Monitoring Service. See [Douros et al. (2023)](https://gmd.copernicus.org/articles/16/509/2023/index.html) and the provider's acknowledgements before publication.
