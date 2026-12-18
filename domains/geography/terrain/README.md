# Terrain, barriers and water connectivity

*Draft. Header-only C++20, target `geography::terrain`.*

A low area behind a ridge may be dry at a given water level. A depression beyond a single low pass can become connected all at once. This module computes the first level at which a horizontal water surface can reach each site from a specified source. It also measures the sensitivity to elevation uncertainty, missing links and alternative paths.

[Routing and source attribution](routing.md) uses this surface for a different question. Starting with water or a tracer at each cell, how much reaches a channel or a selected outlet?

## Example with a sill

Five sites lie in a row. A boundary at site 0 supplies water. The crossing between sites 2 and 3 has a sill at height 4. Use a common vertical datum. For heights in metres and areas in square metres, volumes are cubic metres.

```cpp
#include <geography/terrain/bottlenecks.hpp>
#include <iostream>

int main() {
  using namespace geography::terrain;
  Surface land({1,5}, {0,2,-1,1,-2}, {{2,3,4}});
  Field area{1,2,3,4,5};
  Connection map(land,{0});
  Curve reachable(map,area), below(land,area);

  for (double stage : {2.,3.,4.}) {
    auto wet = reachable.at(stage);
    std::cout << stage << " " << below.at(stage).area << " "
              << wet.area << " " << wet.volume << '\n';
  }
  auto cuts = bottlenecks(map,4,area);
  std::cout << cuts.loss[2].weight << " " << reachable.stage_for_volume(30) << '\n';
}
```

| Stage | Area below or at stage | Connected area | Volume on connected area |
|---:|---:|---:|---:|
| 2 | 15 | 6 | 11 |
| 3 | 15 | 6 | 17 |
| 4 | 15 | 15 | 65 |

Closing site 2 at stage 4 disconnects 9 more units of area, excluding site 2 itself. The first stage reaching **at least** 30 volume units is 4. Immediately before this threshold the connected volume approaches 23. The jump to 65 is a consequence of prescribing the water level and allowing unlimited supply and time for equilibration. A finite storm supplying 30 units requires a separate storage and routing calculation.

## Cells and crossing levels

[`Surface`](include/geography/terrain/surface.hpp) takes `Layout{rows,columns,dx,dy,neighbourhood}`, row-major elevations, optional gates and an optional binary active mask. Index 0 is at the northwest corner. Spacings are positive horizontal distances. The static stage calculations only use adjacency. Provide actual horizontal area per cell to `Curve` or `fill_volume`. Use zero area for source or boundary sites that should transmit connectivity without counting toward area. Cell counts include all active connected cells, even at zero area or zero depth.

* By default the four sides connect. `Neighbours::sides_and_corners` adds four **independent** diagonal crossings. These permit contact across a masked corner. If a wall is meant to be continuous, close every crossing through it or use side adjacency.
* A masked cell is absent from the graph. It cannot transmit, supply or receive. An unmeasured area is uncertain. Treating it as blocked makes a specific assumption. Elevations must be finite on active cells.
* `Gate{u,v,h}` imposes a crossing elevation of at least $h$ on one undirected link. `Gate{u,v}` closes it completely. To represent an open passage below the endpoint elevations, first update the geometry or build a separate conduit model. An imposed sill cannot cut through a raised endpoint.
* The boundary is closed to outside flow except at named sources. `perimeter()` returns active outer cells when a fully open rim is appropriate. The empty source set gives no connection anywhere.

[`Connection`](include/geography/terrain/connection.hpp) computes a minimax path. With cell heights $z_i$, source set $S$ and crossing levels $w_{ij}=\max(z_i,z_j,h_{ij})$, the activation level is

$$
 L_i=\min_{s\in S,\,p:s\leadsto i}\max\bigl(\{z_s\}\cup\{w_e:e\in p\}\bigr).
$$

A missing sill contributes no additional restriction. Unreachable or inactive sites have infinite activation. The minimum-priority queue is a variant of [Priority-Flood](https://arxiv.org/abs/1511.04463). Each candidate path extends a settled path by taking a maximum. Extending it cannot lower its cost, so its end cell can be settled at the smallest tentative cost. A high gate can be bypassed by a lower detour. Marking a cell final on first discovery would miss that route.

`path(i)` gives one witness from the cell back to a source. Ties are broken by the order of settlement and cell index. Inspecting the witness alone cannot establish that a crossing is indispensable. `fill_volume` sums $a_i(L_i-z_i)$ for areas $a_i$ and requires that all active cells have a path. This is the volume of raising depressions to their spill levels, distinct from the volume at one common stage.

### Stage curves and uncertainty

`Curve(map,area)` stores cumulative counts, areas and volumes at each distinct activation level. Between knots, connected volume increases linearly with slope equal to connected area. At each knot, newly reachable cells contribute their full depth immediately. `Curve(surface,area)` uses $z_i$ directly for the elevation-only comparison. The volume inverse is right at a jump in the sense of returning the smallest stage reaching the target. Zero-area curves cannot reach a positive target.

`bounds(low,high,seeds,min_stage,max_stage)` returns certain and possible masks and lower and upper depths. Keep the layout, masks and sources fixed. Each upper elevation and crossing must be at least its lower counterpart. The upper surface can also close links. A path in the higher terrain at the lower stage exists in every intermediate scenario. A path in any scenario also exists in the lower terrain at the higher stage. These two endpoint evaluations therefore bound all intermediate outcomes. The bounds are attained if both endpoints are feasible. Additional constraints on the joint errors can make them conservative. They give no coverage probability.

### Closing one cell or link

[`bottlenecks`](include/geography/terrain/bottlenecks.hpp) works at one fixed stage. Give it any nonnegative additive weight such as area or a count assigned to each cell. Connect a virtual root to all active sources and apply a [depth-first low-link search](https://doi.org/10.1137/0201010). A child subtree with no back edge to an ancestor of its parent loses all source contact if the parent is removed. A tree link is indispensable when the subtree cannot even return to the parent by a different link. The method sums weights for each affected subtree once. It respects other sources even if the first witness did not use them.

`loss[i]` counts **other** disconnected cells and their total weight if cell $i$ disappears. `bridges` lists only indispensable physical links, each oriented from the connected side toward the part that would lose contact. Losses for two closures can overlap or interact. Rerun on the changed graph for joint scenarios. With $N$ cells and bounded degree, activation costs $O(N\log N)$ time and linear storage. Connected curve construction is linear after activation. A stage query takes $O(\log N)$. The depth-first calculation uses an explicit stack and linear time on an ordinary raster. Looking up sparse barriers adds a logarithmic factor in the gate count per traversal.

## Melbourne tile experiment

Use [Mapzen Terrain Tiles on AWS](https://registry.opendata.aws/terrain-tiles/), Terrarium tile `13/7393/5027`, [source record and attribution](../../../data/registry/aws-terrain-tiles.json). The cached response names SRTM `S38E144` and GMTED `50S120E_20101117_gmted_mea075`. Credit the [original elevation providers](https://github.com/tilezen/joerd/blob/master/docs/attribution.md). The driver checks the PNG digest before use. No image or terrain samples are shipped here.

The tile spans 144.88770 to 144.93164° E and 37.82280 to 37.85751° S in metropolitan Melbourne. Decode $z=256R+G+B/256-32768$ metres. The example integrates the spherical area of each row of Web Mercator pixels from its latitude boundaries with radius 6,371,008.8 m. Total area is 14.89184 km². Select the 165 perimeter cells with nominal elevation at most zero as **hypothetical sources**. All other boundaries are closed. The connected fraction includes existing water and all cells in contact at the stated level.

| Level in tile units (m) | Elevation-only km² | Side contacts km² | Sides and corners km² | Volume with side contacts (million m³) |
|---:|---:|---:|---:|---:|
| 0 | 3.28479 | 2.78912 | 2.78912 | 0.24973 |
| 1 | 4.86636 | 3.95638 | 4.08431 | 3.96222 |
| 2 | 5.61941 | 5.01968 | 5.04422 | 9.41760 |
| 3 | 6.23911 | 5.65116 | 5.65570 | 15.10440 |
| 5 | 7.68037 | 7.03989 | 7.05125 | 28.68757 |

At level 2 the elevation-only count includes 2,639 sites unreachable by side contact. Allowing corners adds 108 reachable sites. Changing every elevation within an illustrative ±1 m interval gives a much wider range of **3.95638 to 5.65116 km²** for side contact. Keep the source identities fixed in this experiment. The interval is a sensitivity choice. It provides no estimate of the true elevation error.

At level 5, the largest additional area disconnected by removing a single cell is 14.934 ha for side contacts and 15.571 ha with corners. Allowing more links can make a larger area depend on a particular crossing. The [comparison script](examples/melbourne.py) reruns the selected closures by binary propagation. A separate check recovers all 131,072 activation values for both neighbourhoods by grayscale morphological reconstruction by erosion. Exhaustive synthetic tests compare the full closure tables with 196,608 individual removals.

## Choosing a model

* [NOAA's inundation mapping method](https://coast.noaa.gov/data/digitalcoast/pdf/slr-inundation-methods.pdf) discusses hydrologic connectivity and the elevation and tidal data needed for a coastal study. This tile has a cropped boundary, mixed source resolution and no surveyed barriers, tide conversion, channel or pipe inventory. A nominal grid spacing of around 15 m can be finer than the original elevation sampling. **This experiment tests algorithms. It cannot predict a Melbourne flood.**
* [Selective depression filling](https://www.mdpi.com/2071-1050/18/17/9139) examines connectivity on irregular cells. The rectangular model here treats observed depressions as real until the stage reaches their crossing levels. Compare against [drainage on a filled surface](../theory/drainage-from-elevation.md) when deciding how depressions should affect a flow path.
* For finite runoff inputs and depression storage, [Fill–Spill–Merge](https://esurf.copernicus.org/articles/9/105/2021/) routes water through a hierarchy. For time-varying rain, drains and treatment, see [stormwater routing](../../hydrology/stormwater.md). To estimate the timing, velocities or backwater of an event, a hydraulic model with an appropriate boundary history is needed.

## Reproduction

```sh
b=build/geography
cmake -S domains/geography -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --target check_geography_connection check_geography_bottlenecks example_geography_terrain
ctest --test-dir "$b" -R '^check_geography_(connection|bottlenecks)$' --output-on-failure
python -B domains/geography/terrain/examples/melbourne.py "$b/terrain/example_geography_terrain" \
  --tile data/cache/aws-terrain-tiles/terrarium/13/7393/5027.png
```

The C++ checks use synthetic inputs and work offline. The optional image comparison requires Pillow, NumPy, SciPy and scikit-image. Omit `--tile` and its path to read the matching PNG in memory from the public archive. A changed digest stops the calculation.
