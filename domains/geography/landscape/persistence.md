# Which landscape features survive the uncertainty in a map?

*Draft. C++20, target `geography::landscape`.*

A threshold turns an image into a set of occupied sites. Suppose the values at some sites are only known within intervals and others are missing. Can we guarantee that two patches remain separate, or that a particular opening stays enclosed? This page uses [image persistence](https://doi.org/10.1007/s00454-025-00769-8), where *image* means the image of a linear map. The calculation retains connections between the same geographical locations as the threshold changes.

## A bridge of uncertain status

```cpp
#include <geography/landscape/witnesses.hpp>
#include <iostream>

int main() {
  using namespace geography::landscape;
  Frame f{1, 6, 20, 20};
  Envelope x{Range{1,1}, Range{1,1}, Range{0,1}, Range{1,1}, Range{0,0}, Range{1,1}};
  auto bars = image_persistence(f, x);
  std::cout << bars.rank(.7,.3).patches << '\n';

  auto regions = locate(f, x, .7, .3);
  std::vector<double> residents{10,20,15,5,25,25};
  for (auto bounds : regions.masses(residents))
    std::cout << bounds.lower << " to " << bounds.upper << '\n';
}
```

The possible bridge at index 2 joins a two-site patch to a singleton. The permanent gap at index 4 separates them from the last site. Two patches are guaranteed. For the patch anchored at site 0 the connected population ranges from 30 to 50. The last patch always holds 25 residents. The map could have a third patch when the bridge is absent. The two guaranteed patches have different anchors in every realization.

Use `measurement_bounds(field,radius)` to expand observations by an absolute measurement tolerance, or pass different lower and upper limits for each site. Intervals are closed. Use `std::nullopt` for missing observations. Choose how to treat them.

| `Missing` | Interpretation |
|---|---|
| `unconstrained` (default) | A missing site may be in or out, even at a threshold far beyond the observed range. |
| `background` | Keep every missing site outside the class at all thresholds. Interior gaps can leave permanent holes. |
| `target` | Keep every missing site inside the class at all thresholds. These sites can create new components, merge old ones or seal gaps. |

`Frame` uses row-major projected cells in metres and an open rectangular extent. Foreground at threshold $t$ means value $\geq t$. Use `Neighbours::sides` for vertex samples with horizontal and vertical connections, or `sides_and_corners` for closed pixels meeting at a corner. Results can differ even with the same values. Periodic wrapping would require a different treatment of the exterior.

## From uncertainty to a lower bound

At threshold $t$ let $A_t$ contain the sites whose lower limits reach $t$ and $B_t$ the sites whose upper limits do. For any admissible realization $F$ and $h\ge l$,

$$A_h\ \subseteq\ F_h\ \subseteq\ F_l\ \subseteq\ B_l.$$

The inclusion on homology from $A_h$ to $B_l$ factors through the one from $F_h$ to $F_l$. Its rank is a **lower bound** on the number of independent classes carried from $h$ to $l$ by every admissible realization. `rank(h,l)` returns it for components and holes. `rank(t)` uses $h=l=t$. Either endpoint map taken alone can have more features. A hole around an unobserved centre disappears from the guaranteed count when filling that centre is possible.

The guarantee holds simultaneously wherever the supplied intervals hold. Individual confidence intervals for thousands of pixels need not cover an entire image together. A marginal coverage rate cannot be used as the probability that the reported landscape bounds hold. Threshold choice, sensor calibration, grid registration, spatial resolution, connectivity and exterior coverage are separate assumptions.

### Two sweeps for all thresholds

[`persistence.hpp`](include/geography/landscape/persistence.hpp) implements two incremental union and find calculations.

1. **Patches.** Sweep downward. Open a site in $B$ at its upper value, then mark it in $A$ at its lower value. An open component contributes one image generator exactly when it contains a mark. A first mark starts a bar. When two marked components join, retain the earlier mark and end the other bar. A merger with an unmarked component preserves the generator. The surviving labels at $l$ marked by $h$ therefore count exactly the components of $B_l$ meeting $A_h$.
2. **Holes.** By [Alexander duality, Hatcher Corollary 3.45](https://pi.math.cornell.edu/~Hatcher/AT/ATch3.pdf#page=71), the desired rank equals the reduced component rank from the complement of $B_l$ into the complement of $A_h$. Sweep upward, opening sites just above the lower endpoint and marking them just above the upper endpoint. The surrounding exterior is one permanent component with the oldest mark. Its bar is omitted. Reverse the resulting endpoints. The complement of a four-connected vertex construction uses eight neighbors and that of eight-connected closed pixels uses four. See [Bleile et al.](https://arxiv.org/abs/2102.11397) for the relation between cubical image constructions.

All openings in a tie precede marks at that value. The intervals in the returned vectors are $(\mathrm{death},\mathrm{birth}]$. A missing endpoint is unbounded in its direction. Site indices record the events responsible for the endpoints. Equal values are processed in row-major order. A site selected on a plateau need not have a unique physical role. For a fixed mask and exact measurements the image is the full ordinary superlevel persistence module. [Induced matching](https://proceedings.mlr.press/v202/stucki23a.html) can also relate individual barcode features across segmentations. The reported ranks and endpoint sites alone do not assign such pairs.

Both sweeps together cost $O(n\log n)$ time and $O(n)$ storage on $n$ sites. A rank query scans the bars. Finite ordered ranges and thresholds are required. No binning of the observed values is used. For general dimensions, periodic axes and exact distances see [Morphe's cubical guide](https://github.com/huangwanhong-maker/morphe/blob/8253efb4f3cbc98e9a3db56536a381ab55621d12/topology/cubical.md).

### Where the features are

[`locate`](include/geography/landscape/witnesses.hpp) labels the two endpoint masks directly for one threshold pair in linear time and storage. For each possible foreground component meeting certain foreground, it records the entire possible extent, the largest connected certain core by number of cells, and the first row-major site of that core. Ties between cores use their first site. The realized component containing this anchor always includes that core and stays within the reported extent. Separate witnesses have disjoint possible extents within their family. Holes follow the same rule on the complementary masks after dropping all exterior components. Different queries may choose different anchors.

`masses(weights)` sums nonnegative site quantities over the core and the outer extent. Pass `true` as the second argument for holes. Use cell area for square metres, or a complete raster of population counts for residents inside the footprint. A population count has no automatic interpretation as the number of people using a patch or affected by a hazard. For vertex samples, areas refer to the assigned raster footprints of the sites.

When population is itself estimated, use a common [allocation draw](../disaggregation/) for the two sums. Repeat the sums for each draw before summarizing the bounds. A projected joint distribution retains correlations from shared controls. The [integration test](tests/check_region_witnesses.cpp) uses a known total of 100, six areas and 150 draws. Every draw preserves the order of the bounds and the total. The expected lower and upper counts are 30 and 50 for the first patch. These are expectations of two totals. Neither value is a confidence limit.

## Melbourne satellite window

The [optical example](../remote_sensing/) computes NDVI from a 128 × 128 Sentinel-2 window in metres. The quality screen leaves 13,331 values and 3,053 missing sites. The illustrative radius 0.03 is a sensitivity assumption. Neither the index nor this cutoff establishes habitat or forest type. Each entry below gives the number of **patches / holes**.

| Neighbors | Missing sites | Radius | At 0.50 | Carried from 0.55 to 0.45 |
|---:|---|---:|---:|---:|
| 4 | Background | 0 | 252 / 43 | 143 / 24 |
| 4 | Target | 0 | 365 / 112 | 268 / 68 |
| 4 | Free | 0 | 166 / 40 | 82 / 21 |
| 4 | Free | 0.03 | 108 / 27 | 47 / 15 |
| 8 | Background | 0 | 183 / 66 | 117 / 33 |
| 8 | Target | 0 | 201 / 237 | 135 / 162 |
| 8 | Free | 0 | 101 / 63 | 50 / 30 |
| 8 | Free | 0.03 | 63 / 44 | 28 / 19 |

The two fixed assignments do not bound the patch count. With free missing sites and exact observed values, only 166 side-connected components can be guaranteed at 0.50, below both fixed assignments. This minimum is attainable at that threshold. Activate just the missing sites in possible components that meet certain foreground. Every marked component then becomes connected and no new patch is created. With free sites and the 0.03 radius, the largest confirmed patch core over the threshold band covers 110.80 ha under side adjacency. Its possible extent is 273.72 ha. Allowing corner connections changes these to 111.00 and 327.48 ha. The possible extents can include missing cells. No assumptions about paths beyond the image are included.

### Reproduction

```sh
work=build/landscape
cmake -S domains/geography -B "$work" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work" --target check_geography_remote_sensing \
  check_geography_image_persistence check_geography_region_witnesses
ctest --test-dir "$work" -R 'image_persistence|region_witnesses' --output-on-failure
python domains/geography/remote_sensing/tests/validate_scene.py \
  "$work/remote_sensing/check_geography_remote_sensing" --cache "$work" --output "$work/scene.csv"
python domains/geography/landscape/tests/image_reference.py \
  "$work/landscape/check_geography_image_persistence" "$work/scene.csv" \
  --regions "$work/landscape/check_geography_region_witnesses"
```

The [first C++ test](tests/check_image_persistence.cpp) checks 21,600 nested pairs against general cellular boundary reduction over the binary field. The [second](tests/check_region_witnesses.cpp) enumerates every binary completion of 1,000 small uncertainty maps, checking separation and mass bounds. Both run offline. The optional [SciPy comparison](tests/image_reference.py) labels new masks for 1,260 threshold and uncertainty combinations. It compares every cell of the 109 cores and possible extents at the two stated connectivities for the band and radius 0.03.

**Contains modified Copernicus Sentinel data (2020)** from [Earth Search item S2A_55HCU_20200316_0_L2A](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A).
