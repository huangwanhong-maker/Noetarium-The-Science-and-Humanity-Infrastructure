# Conservative transfer between geographic grids

A coastal cell is partly sea. Its sea-surface temperature, the wet area it contributes to an ocean mean and the total precipitation over its wet part have different denominators. This C++20 library keeps the intersection area, observed area and integral separately. It works on latitude and longitude edges on a sphere or reference ellipsoid, including globally shifted grids.

For overlapping satellite observations or convex sky regions with great-circle edges, use the [spherical mosaic and common-support comparison](swaths.md) in this target.

## First transfer

Link `geography::remap`. Longitudes increase eastwards, unwrapped across the date line. Latitudes increase northwards. Both use degrees. Input is row major with the western cell first in each row, starting in the south. Supply cell edges. If the product supplies centres, first decide whether a midpoint construction represents the actual support.

```cpp
#include <geography/remap/reconstruction.hpp>
#include <geography/remap/uncertainty.hpp>
#include <iostream>

int main() {
  using namespace geography::remap;
  Grid source({170,180,190}, {-5,5});
  Grid target({-190,-170}, {-5,5});
  Plan p(source, target);                      // WGS 84
  Field temp{28,31}, wet{1,.5};
  auto ocean = means(p, temp, wet);
  auto cell = ocean.cells.at(0);
  if (auto value = cell.mean())
    std::cout << *value << " C over " << cell.coverage()*100 << "%\n";
  auto g = sensitivity(p, temp, Field{1}, wet);
  std::cout << covariance(g.value, g.value, Field{.09,.36}) << " C^2\n";
  return std::abs(*cell.mean()-29) > 1e-12;
}
```

The inputs contribute in a 2 to 1 ratio, giving 29 °C over 75% of the target. Independent source errors with standard deviations 0.3 and 0.6 °C give a variance of 0.08 °C². Remapping the two **totals** 28 and 31 with `totals` would give a sum of 59. Choose `means` for average fluxes, temperatures and depths. Choose `totals` for amounts such as runoff volume or population counts. Transferred counts can be fractional.

## What is conserved?

Write $A_i$ for source area, $B_j$ for target area, $A_{ji}$ for their intersection, $c_i$ for the observed fraction and $x_i$ for the supplied mean. Assume the coverage fraction applies uniformly throughout each cell. The [transfer](include/geography/remap/overlap.hpp) gives

$$
C_j=\sum_i A_{ji} c_i,\qquad I_j=\sum_i A_{ji}c_i x_i.
$$

| Member | Interpretation |
|---|---|
| `area`, `overlap` | Full $B_j$ and geometric contact $\sum_i A_{ji}$ in m² |
| `covered`, `coverage()` | Observed $C_j$ and $C_j/B_j$ |
| `integral` | $I_j$ in field units times m². For `totals` it is $\sum_i A_{ji} x_i/A_i$ over nonmissing cells, in the supplied extensive units |
| `mean()` | $I_j/C_j$ where $C_j>0$, empty otherwise |
| `per_area()` | $I_j/B_j$, which assigns zero contribution to unobserved portions. This is useful for area budgets and can badly misrepresent a conditional temperature |
| `input`, `transferred`, `outside` | Source integral, sum over targets and signed remainder, including any floating point residual |
| `observed_area`, `transferred_area` | Source and transferred support in m² |

On full coverage of the source by disjoint targets, summing $A_{ji}$ over $j$ gives $A_i$. This is the conservation identity. An average of equally weighted destination means has no such identity. Geographic masks alone do not reveal whether two coastlines agree at subpixel scale. Use finer geometry if the assumption of uniform coverage is unsuitable. Zero fractions exclude cells entirely, even in `totals`. Only zero-coverage entries may have nonfinite field values.

The [Lean proofs](../../../formal/lean/Noetarium/Mathematics/#spatial-support-and-aggregation) cover these budgets, first moments, the transpose and the loss of spatial variation when averaging over larger cells. They take the overlaps as inputs.

### Geometry and reconstruction

[Grid and plan](include/geography/remap/grid.hpp) separate longitude and latitude intersections. Memory for the plan scales with axis lengths and their one-dimensional contacts. Each application traverses the products of intersecting axis lists. A longitude axis spans at most one turn. Use an exact 360° span for periodic slopes. Multiple pieces of the same pair across a seam are combined, including their first moments.

With geodetic latitude $\phi$, longitude $\lambda$ in radians, semi-major axis $a$ and eccentricity $e$, define

$$
v(\phi)=\int_0^{\sin\phi}\frac{1-e^2}{(1-e^2 t^2)^2}\,dt,\qquad dA=a^2\,d\lambda\,dv.
$$

This follows by multiplying the meridional and prime vertical radii of curvature by $\cos\phi$. The implementation differences the analytic primitive with sine-difference and inverse hyperbolic tangent identities to preserve small caps. The spherical limit gives $v=\sin\phi$. Pass `Ellipsoid::earth_sphere()` or another [reference figure](../../geodesy/figure/) to match the source product. Cell sides run along meridians and parallels. Arbitrary projected polygons, geodesic quadrilaterals and overlapping instrument footprints need different geometry.

[Linear reconstruction](include/geography/remap/reconstruction.hpp) integrates a plane centred at the area centroid of each cell in $(\lambda,v)$. Its nonconstant part has zero mean in the source cell. One-sided secants apply at boundaries or beside holes. Two available neighbours give a spacing-weighted centred slope. No distinct pair in a cyclic two-column row gives zero longitudinal slope. By default a single factor shortens the gradient until all corners lie inside the range of observed values in the 3 by 3 neighbourhood. This guards positivity and prevents new local extrema. It can flatten a peak. `Limiter::none` reproduces affine fields on complete regional grids with enough neighbours, but can overshoot. Neither option resolves a discontinuity inside a native cell.

### Uncertainty and regional contrasts

For a scalar contrast $\sum_j w_j I_j/C_j$, the [adjoint](include/geography/remap/uncertainty.hpp) returns the estimate and partial derivatives

$$
g_i=\sum_j w_j A_{ji} c_i/C_j,\qquad
h_i=\sum_j w_j A_{ji}(x_i-I_j/C_j)/C_j.
$$

Only nonzero weights participate. A nonzero weight on an empty observed mean is an error. Signed weights can compare regions. `Quantity::per_area` and `integral` use the corresponding fixed denominator, while `total` differentiates extensive amounts. Zero-coverage entries remain excluded. The coverage partials condition on fixed external weights. If weights themselves depend on coverage, include their derivatives separately.

`covariance(g, k, variances, modes)` evaluates $g^\mathsf{T}(D+LL^\mathsf{T})k$. Supply a vector of diagonal variances and one vector per column of $L$. For a shared calibration offset, enter the same standard deviation in every component of one column. Common errors cancel in suitable differences. For joint coverage and value errors concatenate the two derivative vectors and provide covariance components in the same order. Propagation for fixed support and uncertain values is exact for first-order linear transfers. Perturbing support uses a local linear approximation. The routine does not differentiate the slope limiter, move coastlines or estimate error covariance from the field.

## A public ocean analysis

[NOAA OISST v2.1](https://www.ncei.noaa.gov/products/optimum-interpolation-sst) combines satellite and in situ data into an analysed field. [Product metadata](https://www.ncei.noaa.gov/access/metadata/landing-page/bin/iso?id=gov.noaa.ncdc%3AC01606) describe its 0.25° resolution. Use the [final file for 4 July 2024](https://www.ncei.noaa.gov/data/sea-surface-temperature-optimum-interpolation/v2.1/access/avhrr/202407/oisst-avhrr-v02r01.20240704.nc). We treat each reported value as a constant cell mean for the first-order comparison, with WGS 84 areas, nominal 0.01 °C packing and the product's fill mask. This convention includes any ice-derived estimates in valid cells. The mask describes product support.

| Quantity | Result |
|---|---:|
| Valid cells out of 1,036,800 | 691,150 |
| Modelled support | 364,131,752 km² |
| Equal weight per valid pixel | 14.143222 °C |
| Area-weighted mean on native and both remapped fields | 18.694686 °C |
| Area with native value at least 28 °C | 81,744,301 km² |
| Area with 5° observed mean at least 28 °C, either scheme | 81,367,810 km² |
| Empty 5° target cells out of 2,592 | 557 |

High-latitude pixels cover less area. The target grid begins at 179.9° W, cutting through source pixels. To preserve the area of warm native cells, transfer the 0 or 1 indicator as an intensity and sum its integrals. Thresholding the coarse temperature instead changes the estimate by −376,490 km². The cutoff here is illustrative. A mean temperature does not measure ocean heat content, and one day cannot establish a trend.

For a box spanning 170° E to 170° W and 5° S to 5° N, the observed mean is 29.683844 °C. Using the product's `err` band as standard deviations gives **0.00222 °C** if all pixel errors are independent and **0.12514 °C** for one perfectly shared error factor. These are sensitivity scenarios. The calculation does not establish either dependence model or estimate a confidence interval.

### Reproduce

From the repository root with the foundation dependencies present, the offline checks need CMake and a C++20 compiler. The optional [NOAA driver](examples/ocean.py) needs curl, NumPy and h5py. It verifies the download digest and axes before passing packed integers to [the C++ example](examples/ocean.cpp). Omit `--fetch` after the first run.

```sh
b=build/earth-next/remap
cmake -S domains/geography/remap -B "$b/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b/build" --target check_geography_remap check_geography_reconstruction check_geography_remap_uncertainty check_geography_arcs check_geography_mosaic example_geography_ocean
ctest --test-dir "$b/build" --output-on-failure
python3 domains/geography/remap/examples/ocean.py "$b/build/example_geography_ocean" --fetch
```

Independent checks include curvature quadrature, longitude strip enumeration on 80 randomized grids, affine reproduction in equal-area coordinates, smooth refinement, extrema, finite differences and dense covariance. On the public field the script checks four maps in all 2,592 cells by eight-point latitude quadrature, direct block sums and a correction for the shifted longitude edges.

## Related methods

- [Jones (1999)](https://journals.ametsoc.org/doi/10.1175/1520-0493%281999%29127%3C2204%3AFASOCR%3E2.0.CO%3B2) develops overlap and gradient methods on spherical grids. The [2026 centroid analysis](https://gmd.copernicus.org/articles/19/5423/2026/index.html) explains longitude-reference issues. Here offsets use local unwrapped coordinates in each source cell.
- [Conservation and normalization (2024)](https://gmd.copernicus.org/articles/17/415/2024/gmd-17-415-2024.html) considers inconsistencies between geometry used in weighting and the supplied model grid. Compare the areas in your files with the remapper before interpreting a residual.
- [Vertex-based limiting](https://www.mathematik.tu-dortmund.de/papers/Kuzmin2009.pdf) reviews bounds for polynomial reconstruction. The rectangular corner test here is a simple scalar limiter.
- [Chen et al. (2026)](https://onlinelibrary.wiley.com/doi/10.1002/met.70208) study precipitation diagnostics under remapping. A budget, a tail quantile and a threshold exceedance are different checks.
