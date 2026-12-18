# Landscape connectivity with incomplete observations

How much of a mapped class lies in connected patches? Which individual cells join otherwise separate areas? Does the conclusion survive a change in threshold, neighborhood or missing coverage?

Use `geography::landscape` with C++20. The frame is a projected rectangle divided into equal cells, in **metres**. Supply horizontal width followed by vertical height. Reproject first when working with geographic coordinates. All site indices are row-major. A patch stays inside the open frame. Inferences about connections through the unobserved exterior require a larger frame.

[Image persistence](persistence.md) extends this analysis to uncertain values and variable thresholds. It locates distinct patch and hole anchors and bounds the mass connected to each anchor.

## An example with a missing cell

```cpp
#include <geography/landscape/thresholds.hpp>
#include <iostream>

int main() {
  using namespace geography::landscape;
  Frame area{3,4,5,10};
  Field measurements{.8, .9, {}, .1,
                     .6, .3, .7, .4,
                     .1, .5, .1, .2};
  auto map = classify(measurements, .5);
  auto a = analyse(area, map);
  std::cout << a.patches.size() << ' ' << a.mesh_m2 << '\n';
  std::cout << a.change[5]->through_pairs / 2 << '\n';

  const std::array thresholds{.4,.5,.6};
  for (auto b : bounds(area, measurements, thresholds))
    std::cout << b.threshold << ' ' << b.observed.largest
              << ' ' << b.completed.largest << '\n';
  auto result = randomization(area, measurements, thresholds, {}, 999, 1729);
  std::cout << result.global_p << '\n';
}
```

At threshold 0.5 the three patches have masses 3, 1 and 1. A change from background to target at index 5 would join all three and connect seven previously separate unordered pairs. Including the new site itself raises the sum of squared patch sizes by 25. This is a hypothetical cell change. It makes no assumption about the feasibility, cost or ecological effect of an intervention.

## Metrics and single-cell effects

[patches.hpp](include/geography/landscape/patches.hpp) uses `Cell::target`, `Cell::background` and `Cell::unknown`. `classify` includes values equal to the threshold. Encode missing values with `std::nullopt`. `analyse` counts only known target sites and leaves no label or proposed change at an unknown site. A label indexes the patch vector ordered by first occupied cell. `Neighbours::sides_and_corners` connects diagonals. Only geometrical sides contribute to edge length, even with that setting. Edge length is split by the material on the other side of the boundary. Different treatments of the frame and background are common in [edge-density calculations](https://fragstats.org/index.php/fragstats-metrics/patch-based-metrics/area-and-edge-metrics/l4-edge-density).

Let $N$ be the number of cells including unknowns, $a$ their common area and $s_i$ the target patch masses. Define $S=\sum_i s_i^2$ and $H=\sum_i s_i$. Using [Jaeger's effective mesh size](https://www.concordia.ca/content/dam/artsci/geography-planning-environment/docs/jaeger/publications/31Jaeger_2000_Landscape_Ecology.pdf) for a single class within the entire frame gives the following.

| Quantity | Definition | Interpretation |
|---|---|---|
| `pair_probability` | $S/N^2$ | Probability that two independent uniformly drawn cells with replacement belong to the same target patch |
| `mesh_m2` | $aS/N$ | Expected area of the target patch containing a uniformly drawn location, assigning zero outside the class |
| `conditional_probability` | $S/H^2$ for $H>0$ | Connection probability conditional on both locations being in the class |

The first two quantities combine extent with configuration. Comparing the third at different thresholds can reveal a different trend as its denominator changes. The splitting index is $N^2/S$ when $S>0$. Unknown cells are inactive under this convention. Report their count.

Each known cell has two nonnegative effects for a single deletion or addition.

* `all_pairs` is the absolute change in $S$. Multiply by $a/N$ to obtain the absolute change in effective mesh size.
* `through_pairs` removes all pairs involving the changed cell. Divide by two for unordered pairs of distinct remaining cells. A large patch can lose a cell without disconnecting any other pair.

For deletion, let $s$ be the original mass and $t_j$ the masses after removing the cell. The two effects are $s^2-\sum_j t_j^2$ and $(s-1)^2-\sum_j t_j^2$. A [depth-first search with low links](https://doi.org/10.1137/0201010) finds the separated child subtrees for each vertex. The remainder forms one component if nonempty. For addition, apply the reverse formula to the **distinct** neighboring components. Repeated contacts count once. The whole map takes $O(N)$ time and storage with a fixed neighborhood. Effects generally do not add across a portfolio of changes. Recalculate after changing the map.

## Coverage and threshold search

[thresholds.hpp](include/geography/landscape/thresholds.hpp) runs two [incremental lattice calculations](../../../foundations/klimax/criticality/percolation.md) over the ordered observations. `bounds` admits all missing sites into the completed lattice up front. The reported values at each requested cutoff compare this completion with one where missing cells remain inactive. They are **sharp bounds** on target mass, largest patch, the existence of each crossing, $S$, and mesh size, conditional on correct classifications of measured cells. Each of those quantities is monotone in the occupied set. Patch count, perimeter, conditional connection probability and effects of a particular cell need separate treatment. The completions need not bound them.

### Randomization

`randomization` asks whether observed $S/N^2$ is unusually **high** at any of a prespecified list of thresholds. At each iteration it reassigns blocks of measurements while keeping values together inside each block. All thresholds use the same assignment.

1. Tile the frame exactly with `Blocks{rows, columns, strata}`. A stratum is an optional user-supplied group ID per block, in row-major order. Only blocks with the same stratum and identical relative observation masks can be exchanged. Singletons stay fixed. Fully missing blocks are inert. Inspect `movable_blocks` and `movable_sites`.
2. Draw uniform permutations inside each group with independent Philox streams. The default `Blocks{}` exchanges individual observed cells. Use larger blocks to retain some local structure. The null hypothesis is exchangeability of whole blocks within these groups, conditional on the masks. An environmental gradient or spatial dependence crossing block boundaries can invalidate it.
3. Include the original curve in the pooled mean and sample standard deviation at each level. Standardize each of the $B+1$ curves identically and take its maximum over levels that vary. Tied values count in the upper tail. The global probability is the fraction of maxima at least as large as the observed maximum. Its minimum is $1/(B+1)$. For a simultaneous comparison at one level, compare its observed standardized value to the same distribution of maxima. `pointwise_p` uses just that level. A constant level has both probabilities set to one.

This is a maximum-deviation Monte Carlo test, related to [global envelope methods](https://arxiv.org/abs/1307.0239). It adjusts for the listed thresholds within one analysis. It does not adjust for a later choice among block sizes, frames, neighborhoods or indices. Select those in advance or repeat the full selection rule under the null. Interpret permissive and restrictive block assumptions together. `global_p == 1` can result from a design with no movable cells. It is then uninformative. A single sort is shared across permutations. Storage is $O(N+BK)$ for $K$ thresholds and $B$ permutations.

## Melbourne Sentinel-2 example

Reproduce the [optical window](../remote_sensing/) at 20 m resolution. Run from the repository root with NumPy and SciPy. The first run accesses Earth Search. The window and derived measurements remain in ignored build directories.

```sh
work=build/landscape
cmake -S domains/geography -B "$work" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work" --target check_geography_remote_sensing check_geography_landscape
ctest --test-dir "$work" -R 'landscape|remote_sensing' --output-on-failure
python domains/geography/remote_sensing/tests/validate_scene.py \
  "$work/remote_sensing/check_geography_remote_sensing" --cache "$work" --output "$work/scene.csv"
python domains/geography/landscape/tests/melbourne.py \
  "$work/landscape/check_geography_landscape" "$work/scene.csv"
```

The 128 × 128 frame covers 655.36 ha. The quality screen leaves 13,331 observed and 3,053 unknown cells. An illustrative NDVI cutoff of 0.50 selects 5,903 sites. It does not establish tree cover, habitat or connectivity for a particular species.

| Neighborhood | Observed patches | Effective mesh (ha) | Largest patch (cells), unknowns inactive to active | Most pairs separated by one removal, unordered |
|---|---:|---:|---:|---:|
| Four | 252 | 24.461 | 3,019–5,979 | 107,954 |
| Eight | 183 | 25.245 | 3,029–7,060 | 75,702 |

The one-sided search uses 14 cutoffs, 0.15 to 0.80 by 0.05, 199 randomizations and seed 3312. Block side is in cells. The last row has only one possible arrangement of observed blocks under the mask constraint.

| Block side | Movable blocks | Movable cells | Four-neighbor global tail | Eight-neighbor global tail |
|---:|---:|---:|---:|---:|
| 1 | 13,331 | 13,331 | 0.005 | 0.005 |
| 4 | 671 | 10,130 | 0.005 | 0.005 |
| 8 | 50 | 3,196 | 0.010 | 0.055 |
| 16 | 0 | 0 | Inert | Inert |

[The independent check](tests/melbourne.py) uses SciPy labels and convolution at every threshold under both neighborhoods. It also rebuilds 260 modified maps, including high-impact cells. [The C++ checks](tests/check_landscape.cpp) compare the effects of all 98,304 toggles across 3 × 4 maps and both neighborhoods with fresh union-find calculations.

A [2026 review of fragmentation analysis](https://link.springer.com/article/10.1007/s10980-026-02354-7) surveys spatial metrics, platforms and remote sensing. [Recent work on forest resilience](https://www.nature.com/articles/s41559-025-02776-7) highlights differences between biomes. To test such relationships, repeat classifications against reference labels and compare independent observations of disturbance and recovery. To model movement across a permeable matrix, use the [ecology network and resistance models](../../ecology/) with explicit dispersal assumptions.

**Contains modified Copernicus Sentinel data (2020)** from the [Earth Search Sentinel-2 L2A item](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A).
