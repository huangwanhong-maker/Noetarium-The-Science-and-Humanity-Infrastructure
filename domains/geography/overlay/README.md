# Exact planar overlays for exposure and land change

A flood map, a population grid and a district rarely share cell boundaries. The quantities of interest live on the intersection of all three. A flood affecting the eastern half of a population cell can miss a district occupying its western half entirely. Multiplying the two half-cell fractions would still assign a quarter of the cell's residents to the flood.

The C++20 target `geography::overlay` provides [polygon geometry](include/geography/overlay/geometry.hpp), [affine grids and zonal statistics](include/geography/overlay/grid.hpp) and [reusable sparse overlays](include/geography/overlay/overlay.hpp). It works in a **common planar coordinate frame**. All areas use squared coordinate units. Use an appropriate equal-area projection in metres for comparisons of land area and divide by 10,000 for hectares. Inspect distortions, datums, coordinate order and edge curvature before overlay. Projecting only the vertices of a coarse geographic polygon can replace a curved boundary with a materially different chord.

The [JavaScript zonal methods](../theory/zonal-statistics.md) use spherical areas for latitude–longitude raster intersections and centre-based assignment for vector zones. Choose that route for its geographic grid model. This library handles straight planar segments, exact subcell areas and general affine grids. Neither grid constructor reprojects data. A frame name is a caller-supplied guard against accidental mixing. All participating frames, including an empty name, must match exactly. Two identical labels cannot establish correct georeferencing.

## A district and two flood pixels

```cpp
#include <geography/overlay/overlay.hpp>
#include <iostream>

int main() {
  using namespace geography::overlay;
  Grid people(1, 1, {0,100}, {200,0}, {0,-100}, "local-m");
  Grid water(2, 1, {0,100}, {100,0}, {0,-100}, "local-m");
  Region west({Polygon({{0,0},{100,0},{100,100},{0,100}})}, "local-m");
  const double population[]{220}, depth_m[]{0,.5};
  const Plan district(people,water,west);
  const auto local = district.exposure({population},{depth_m},.5);
  const auto full = Plan(people,water).exposure({population},{depth_m},.5);
  std::cout << local.known_population.str() << " in district, "
            << local.exposed_population.str() << " exposed there, "
            << full.exposed_population.str() << " exposed across the cell\n";
}
```

The example estimates 110 residents in the district and zero exposed there. Over the entire population cell, 110 are exposed at **at least** 0.5 metres under a uniform-density assumption. The threshold is illustrative. Counts can be fractional. Keep fractions through aggregation and round only for presentation.

## Choose a statistic by what the input measures

| Question | Call | Interpretation |
|---|---|---|
| How much land do two boundaries share? | `intersection_area(a,b)` | Exact area for two polygons or two regions |
| Which pixels does the zone cover? | `grid.coverage(zone)` | Positive-area cells in row-major order with area and fraction of the entire cell |
| What is the area-weighted mean depth inside the zone? | `zonal(grid,zone,layer)` | Mean, population variance and range over valid support |
| What does each target cell see? | `plan.intensive(layer)` | The same statistics over each selected target footprint |
| How many people or tonnes move to each target? | `plan.counts(layer[,suitability])` | First-order conservative remapping of nonnegative **cell totals** |
| Who is exposed, unassessed or missing? | `plan.exposure(population,hazard,threshold)` | Joint overlap, with separate population and hazard coverage diagnostics |
| What area moved from forest to grassland? | `plan.transitions(before,after)` | Joint area by class pair on both dates, including coverage changes |

`Layer{values,valid}` borrows contiguous doubles and an optional `std::uint8_t` mask. Use row-major order, with columns varying fastest. Omit the mask to declare every measurement valid. A zero flag excludes a measurement and permits a NaN placeholder. A one requires a finite value. The code rejects other flags, size mismatches, negative counts or suitability, and nonfinite thresholds. An observed zero participates in every calculation. Keep the arrays alive during the call. The plan retains geometry alone.

**Area support.** `selected_area` measures the requested zone or target cell portion. `covered_area` counts the part within the source footprint. `valid_area` removes masked source cells. A mean over a tiny valid patch can be just as large as a mean supported by a whole cell. Report the areas with the result. When valid area vanishes all four statistics are absent. The weighted variance is the area mean of squared deviations, with no sample correction. Minima and maxima include arbitrarily small positive intersections. [GDAL’s zonal statistics](https://gdal.org/en/stable/programs/gdal_raster_zonal_stats.html) and [exactextract’s coverage fractions](https://isciences.gitlab.io/exactextractr/reference/coverage_fraction.html) give useful comparisons for raster workflows. Check whether a tool uses centres, every touched cell or fractional support.

## Geometry and numerical contract

`Grid(columns, rows, origin, column_step, row_step, frame)` uses the [GDAL pixel-corner convention](https://gdal.org/en/stable/tutorials/geotransforms_tut.html). The transform sends a pixel coordinate $(u,v)$ to $o+u b+v c$. Pixel zero has centre $(1/2,1/2)$. North-up images normally have a negative vertical row step. Rotation, shear and reversed axes are supported. A zero determinant is invalid. `project` and `pixel` perform this affine map and its inverse. `cell(i)` returns a counterclockwise world-coordinate ring.

Supply a simple shell and optional simple holes in either orientation. Rings may be open or closed once. `Polygon` rejects repeated consecutive points, backtracking edges, self-contact, crossings and degenerate rings. Holes must be strictly inside the shell, mutually disjoint and unnested. `locate` distinguishes the boundary, interior and exterior. `Region` groups polygons that may share boundaries but cannot overlap in area. Put an island within a hole in a separate component. Resolve duplicated boundaries and actual overlaps according to the source data's semantics before aggregating.

Internally an oriented fan of triangles gives the winding number of a ring away from its edges. Opposite traversals cancel on the internal diagonals. Consequently signed triangle contributions still integrate correctly when a concave cut has disconnected pieces. Holes carry the opposite sign and convex rings can be used whole. Pairwise convex intersections use [Sutherland and Hodgman’s half-plane clipping](https://doi.org/10.1145/360767.360802). The output is an area, with no polygon reconstruction or geometry repair.

`Exact` is [Morphe’s arbitrary-precision rational](../../../foundations/morphe/arithmetic/include/morphe/arithmetic/rational.hpp). Predicates, constructed vertices, areas and totals use rational operations. This follows the distinction between predicates and constructions in [CGAL’s discussion of robustness](https://doc.cgal.org/5.2.4/Manual/devman_robustness.html). `Point{0.1,0}` preserves the actual binary64 input. Use `Point{Exact(1,10),0}` for an exact decimal tenth. Prefer survey integer units or consistent rational coordinates where available. Tiny misregistrations remain visible as slivers. Exact computation cannot repair sampling error, missing buildings or a shifted raster.

Statistics convert the final exact moments to double. An overflow or a nonzero statistic that underflows to zero raises `std::overflow_error`. Counts and areas provide `.str()` for exact fractions and `.to_double()` for numerical output. Avoid fast-math compiler assumptions that discard nonfinite values or flush subnormals.

## How one plan supports several layers

Write $S_i$ and $T_j$ for source and target cells, and $Z$ for a reporting region. With no region, selection leaves both grids unrestricted. `Plan::entries()` stores only positive coefficients, sorted by source then target.

$$
 a_{ij}=|S_i\cap T_j\cap Z|,\qquad
 A_i=|S_i|,\quad z_i=|S_i\cap Z|,\quad c_i=\sum_j a_{ij}.
$$

`source_support(i)` and `target_support(j)` give each grid’s selected area, including portions beyond the opposite raster. Each source cell is transformed to target pixel coordinates to bound candidate rows and columns. Aligned axes use interval products. Other orientations use convex clipping. A partial mask on both cells requires clipping their common fragment against the actual region. Boundary-only contacts contribute zero.

For an intensive field $f_i$ the mean in target $j$ is $\sum_i a_{ij} f_i / \sum_i a_{ij}$ over valid donors. This preserves constant fields on partially covered cells. Compare the destination-area and fractional-area conventions in [ESMF’s conservative normalization options](https://earthsystemmodeling.org/esmpy_doc/release/ESMF_8_9_0/html/NormType.html). To integrate a valid mean, multiply it by the valid area. A density supplied per square kilometre must first be multiplied by the source cell area in square kilometres to become a transferable count.

For a count $P_i$, the default contribution is $P_i a_{ij}/A_i$. An optional suitability $w_j$ per unit area can concentrate the already covered count on plausible recipients.

$$
 P_{ij} = P_i\frac{c_i}{A_i}
              \frac{a_{ij}w_j}{\sum_k a_{ik} w_k}.
$$

The weights apply **within** the selected common footprint. They cannot pull people in from outside the district or compensate for a cropped target. When the denominator vanishes the covered mass goes to `unsupported`. The exact ledger is

$$
 \mathrm{valid\_input} = \mathrm{outside\_zone} + \mathrm{outside\_target}
                      + \mathrm{unsupported} + \mathrm{mapped}.
$$

The mapped term equals the sum of `cells[j].count`. `outside_target` counts residents inside the reporting zone but beyond the target. Masked donors have unknown counts and contribute no known mass. A zero suitability is an explicit exclusion. Resolve missing suitability before use. [WorldPop’s top-down disaggregation tutorial](https://www.worldpop.org/wp-content/uploads/2025/09/top-down-tutorial-v2.html) explains how auxiliary imagery and learned relationships can supply spatial weights. Here the caller supplies them. Their normalization depends on the selected footprint, so independently reweighting adjacent districts can produce a different distribution from reweighting their union.

## Reading exposure and uncertainty

With uniform density within each source cell, `known_population` sums $P_i z_i/A_i$ for valid sources. Without a reporting region this statistic covers the population raster. `unknown_population_area` includes masked population pixels and parts of an explicit zone outside that raster. Unknown people have no inferred count. The area cannot generally be converted into a population bound.

`assessed_population` counts known residents where hazard data are valid. `exposed_population` restricts this count to $h_j\geq h_0$. `population_weighted_mean` is the hazard mean among assessed residents, absent when their count is zero. For the uniform model with unknown hazard labels, exposure among known residents lies between the exposed count and that count plus `unknown_hazard_population`. Areas outside the hazard raster remain unassessed.

For a second sensitivity check, allow arbitrary placement of a known cell total over positive-area subsets of that entire cell. `placement_lower` includes a total only when the whole cell lies inside the zone and is confirmed exposed. `placement_upper` includes the entire total whenever any positive-area part in the zone is exposed or lacks a hazard measurement. The bounds can be wide and the upper bound can exceed the uniform estimate of residents inside the district. These are deterministic extremes conditional on reported totals. They carry no confidence level. `exposure` always uses uniform density. To report a dasymetric scenario separately, sum `counts(..., suitability).cells[j].count` over valid exceeding targets, retaining the loss ledger and unobserved hazard counts.

[World Bank researchers’ global flood exposure analysis](https://www.nature.com/articles/s41467-022-30727-4) illustrates the distinction between a hazard threshold and population at risk. [A Swedish comparison](https://www.nature.com/articles/s41598-024-71330-5) found materially different flood exposure estimates across gridded population products. [LandScan Mosaic (2025)](https://www.nature.com/articles/s41598-025-28125-z) adds explicit uncertainty to gridded estimates. Reuse the same plan over alternative population layers and hazard scenarios, matching population year, residential or ambient definition, return period, protections and vertical datum. Report how the estimates vary. A count of exposed residents alone cannot estimate losses, adaptive capacity or causal effects.

## Land change across misaligned maps

`transitions` takes integer class codes, starting at zero. The two dates can have different resolution, orientation, registration and coverage. Inputs must use a common legend. `Transitions::unmapped` ($-1$) means an unknown label inside the grid. `Transitions::exterior` ($-2$) is assigned only on output where that date’s grid has no footprint. The `area` map uses pairs of opening and closing codes. Absent pairs have zero area.

All entries sum to `requested_area`, which is the reporting zone if supplied and otherwise the **union** of both date footprints. A zone extending beyond both maps can have a $(-2,-2)$ entry. `common_footprint` measures the selected overlap of the two rasters. `paired_valid_area` requires both labels to be observed. Only observed pairs support a statement about class conversion. Differences in legends, georegistration, observation seasons and map errors can still produce apparent changes. [The SEEA Ecosystem Accounting manual, chapter 4](https://seea.un.org/sites/default/files/documents/EA/seea_ea_f124_web_9dec24.pdf#page=122) describes ecosystem extent accounts and the [EPA’s NLCD accuracy assessment](https://assessments.epa.gov/risk/document/%26deid%3D360590) illustrates the need to validate mapped change.

[Physical ecosystem accounts](../../ecology/accounts/README.md) already classify gains, losses, persistence and coverage changes on matched grids. For genuinely aligned maps, pass the original aligned cells and effective hectares directly to `ecology::accounts::extent`. For unequal supports, preserve the overlay table for auditing. The following optional adapter passes one weighted observation per class pair to the extent calculation. It collapses exterior into unmapped only for this accounting convention. Link both `geography::overlay` and `ecology::accounts` for this example.

```cpp
#include <geography/overlay/overlay.hpp>
#include <ecology/accounts/physical.hpp>
#include <iostream>

int main() {
  using namespace geography::overlay;
  Grid first(2,1,{0,0},{200,0},{0,100},"local-m");
  Grid second(2,1,{100,0},{200,0},{0,100},"local-m");
  const int before[]{1,-1}, after[]{0,2};
  const auto t = Plan(first,second).transitions(before,after);
  ecology::accounts::Grid a{t.area.size(),1,100,{}}, b = a;
  std::vector<double> hectares;
  for (const auto& [codes, area] : t.area) {
    a.cover.push_back(std::max(-1,codes.first));
    b.cover.push_back(std::max(-1,codes.second));
    hectares.push_back((area / 10000).to_double());
  }
  const auto land = ecology::accounts::extent(a,b,hectares);
  std::cout << land.total_ha << " ha, " << land.common_ha
            << " paired ha, " << land.converted_ha << " converted ha\n";
}
```

Here the union covers five hectares. Three lie in both raster footprints and only one has paired labels. That hectare changed from class 1 to class 0. The adapter discards location and is suitable only for area totals. Avoid using the synthetic layout for distances, neighbourhoods, indicator values or habitat modelling.

## Cost and validation

Rings undergo quadratic segment validation. Bounding boxes prune many clipping operations. Grid pairs use storage proportional to the positive intersections and, for an explicit region, both cell counts. Plan construction scans the source cells and local target candidates. The number and bit length of rational terms can dominate runtime on complex coastlines or heterogeneous suitability maps. Use this implementation for regional analyses, reproducible reference calculations and checks on approximations. For large unweighted sums, tile on disjoint cell boundaries, keep enough neighbouring support for each donor, reconcile exterior areas once and combine numerators and denominators before computing means. Weight normalization and placement bounds require complete donor footprints.

From the repository root, run

```sh
cmake -S domains/geography/overlay -B build/overlay -DGEOGRAPHY_CHECKS=ON
cmake --build build/overlay --target check_geography_overlay
ctest --test-dir build/overlay --output-on-failure
```

[The checks](tests/check_overlay.cpp) include concave cuts, holes, multipart regions, exact slivers, transposition on reversed grids, refinement, conservation under variable suitability, missing observations, exposure bounds and invalid input. [The independent Python reference](tests/overlay_reference.py) uses Shapely and GEOS to clip 12 source and 12 target polygons against a two-part zone with a hole. It separately dissolves classes before intersecting the two maps. Run `python3 domains/geography/overlay/tests/overlay_reference.py` with Shapely 2 installed to regenerate the printed values. The C++ tests use the recorded values and have no Python dependency.

For the synthetic fixture, the zone covers 38 square units. About 10.199 lack population data. Of 246.629 known residents, 181.990 have observed hazard and 97.041 meet the illustrative threshold. These numbers check the geometry and aggregation on a constructed example. Assessing predictive accuracy requires independent observations from the study area.
