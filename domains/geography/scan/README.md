# Spatial scans with explicit denominators

A cluster of marked trees may reflect a concentration of trees. Even a high local proportion may occur somewhere by chance when thousands of overlapping neighbourhoods are examined. [Spatial scan statistics](https://doi.org/10.1080/03610929708831995) compare a window with its complement, then repeat the complete search on randomized records.

The C++20 target `geography::scan` supports binary marks and Poisson events in disjoint strata. It accepts [circular, travel-time or supplied neighbourhoods](include/geography/scan/windows.hpp). See [scan.hpp](include/geography/scan/scan.hpp) for estimation and calibration.

## A small example

```cpp
#include <geography/scan/scan.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace geography::scan;
  Windows areas(4);
  for (Window region : std::array{Window{0}, Window{1}, Window{0,1}, Window{2,3}, Window{2}})
    areas.add(region);
  const std::array trees{Binary{{3,2,1,2}, {3,0,0,0}}};
  const auto result = bernoulli(areas, trees, {Direction::high, 25000, 71});
  const auto& best = result.strongest();
  std::cout << best.observed << " vs " << best.expected << "  p = " << *best.adjusted_p << '\n';
}
```

Three of eight trees have a mark. The most concentrated area contains all three where 1.125 are expected. There are 56 equally likely assignments to individual trees. Two produce a maximum at least this extreme. The randomization estimate approaches $2/56$ as the simulation count increases. Under the alternative count model use `poisson(areas, std::array{Events{{2,1,4,3}, {2,1,0,0}}})` for exposure and observed events respectively. The first two locations together receive all three events, on 30% of exposure.

## Define the search before observing marks

1. Choose units, spatial support, disjoint strata, denominators and a null model. Sites may have no units in a stratum. Missing measurements are not zeroes. Check coverage before and alongside the scan.
2. `Windows::discs(points, radii)` measures Euclidean distances in one projected coordinate system, using each point as a centre. `Windows::service_areas(graph, budgets)` uses [Morphe's Dijkstra search](../../../foundations/morphe/combinatorics/include/morphe/combinatorics/shortest_paths.hpp) along directed arcs with nonnegative costs. Reverse arcs for inbound reach. Each radius or budget includes every boundary tie. Generated full-coverage sets are omitted and duplicate memberships collapse.
3. `Windows(n).add` accepts a proper subset of unique zero-based site indices. Use custom windows for watersheds or a predeclared geography. Membership identifies a region regardless of ordering. Preselecting windows on the basis of large observed counts will invalidate the reported significance unless that selection is also repeated under the null.
4. Use `Direction::high` for excess, `low` for deficit or `either` to include both in the maximization. Scores alone are returned by default. With simulations, record the seed and number of draws. The returned windows are ordered lexicographically. Ties for the highest computed score retain the first. A window lacking contrast in every stratum is counted in `excluded`, and an entirely untestable search is rejected.

## Likelihood and randomization

Within a stratum write $N$ for total units or exposure, $n$ for its part inside the window, $C$ for total marks or events, and $c$ for their observed count inside. The expected count is $Cn/N$ when $N>0$.

- **Binary.** Under a common probability, conditioning on $C$ makes every assignment of $C$ marks to $N$ individual units equally likely. Compare a two-by-two table of inside versus outside and marked versus unmarked to its fitted independence table. The simulation draws without replacement, respecting each site's capacity. It never builds a list of all individual units.
- **Poisson.** Under a common event rate, condition on $C$ and assign events by a multinomial with probabilities proportional to nonnegative exposure. Compare the inside and outside counts to their expected counts. This model allows multiple events per unit. A site with no exposure cannot have events.

Both log likelihood ratios equal the sum of $x\log(x/m)-x+m$ over the corresponding observed and expected counts. For $x=0$ the term is $m$. Near equality a series retains the small positive difference. Each stratum fits **its own** inside and outside rates, constrained to the requested direction. A contrary stratum fits the null and contributes zero. The two-sided score is the larger of the sums for excess and deficit. Total observed and expected counts include deterministic strata. This alternative does not assume a common effect across groups.

Each draw fixes the total within each stratum and recomputes the maximum over the same windows and requested directions. For score $s$, `adjusted_p` is $(1+\#\{M_b\ge s\})/(B+1)$, counting numerical near ties conservatively. The [additional one](https://pubmed.ncbi.nlm.nih.gov/21044043/) prevents a reported probability of zero. This calibrates the search under the specified **global null**. It does not give independent local tests, confidence bounds on a cluster's edge or an adjustment for selecting outcomes or alternative grids after inspection. Correlated labels, preferential sampling, repeat events or uncertain exposure can all require a different reference distribution.

Binary randomization takes time linear in the number of individual units per draw, plus scoring cost proportional to total candidate membership times the number of strata. Poisson allocation scales with the site count. Integer count totals are limited to $2^{53}-1$. Use aggregated sites and a limited set of distances when the full search is too large. All sites used as centres require quadratic distance calculations for discs. The method does not enumerate arbitrary [connected shapes](https://doi.org/10.1007/s10708-023-10834-5) or fit a [spatial regression scan](https://arxiv.org/abs/2502.06347).

## Melbourne inventory and grid sensitivity

The [City of Melbourne Urban Forest inventory](https://data.melbourne.vic.gov.au/explore/dataset/trees-with-species-and-dimensions-urban-forest/) covers trees managed by the city. Use the original written `useful_life_expectency` labels, retaining the source spelling. In the 12 November 2026 retrieval, **17,410 of 82,064** records lack this label. The corresponding numeric field codes these rows as 50, a value also assigned to long-life trees. Of the 64,654 with labels, 663 are in the shortest class (under ten years). These records contain inventory assessments. Actual lifetimes remain unknown.

The [comparison script](tests/validate_trees.py) groups trees on a square grid in the published MGA zone 55 coordinates. It compares the shortest class among labelled trees and separately examines missingness among all trees. It conditions on the number of marks separately for streets and parks. Candidate radii are 0, 250, 500 and 1,000 m around occupied cell centres. The table is for the shortest-class outcome.

| Grid and origin in metres | Testable windows | Cells selected | Shortest / labelled | Expected | Log likelihood ratio |
|---|---:|---:|---:|---:|---:|
| 250, aligned to multiples of 250 | 2,023 | 13 | 161 / 5,571 | 75.77 | 47.57 |
| 250, shifted by 125 on both axes | 2,045 | 4 | 39 / 428 | 4.54 | 52.09 |
| 500, aligned to multiples of 500 | 496 | 1 | 30 / 312 | 3.63 | 43.30 |

Each search separately reached the Monte Carlo resolution of 0.001 with 999 draws. The strongest region **moves** with the grid. In the original region 2,861 of 8,432 trees lack a written assessment. In the separate missingness scan on that grid, the strongest region contains 8,434 missing labels among 20,898 trees. These patterns illustrate the [modifiable areal unit problem](https://doi.org/10.1002/9781118526729.ch3) and a need to audit coverage. The null omits species, age, maintenance cohorts and shared site conditions. The results are exploratory and give no basis for individual tree treatment.

### Reproduce

From the repository root, build the geography checks as in [the domain guide](../README.md). The optional Python comparisons require NumPy and SciPy.

```sh
ctest --test-dir build/geography -R scan -V
python domains/geography/scan/tests/reference.py
python data/acquisition/fetch.py melbourne-urban-forest
binary=build/geography/scan/check_geography_scan
python domains/geography/scan/tests/validate_trees.py "$binary" --output build/geography/trees.csv
python domains/geography/scan/tests/validate_trees.py "$binary" --shift
python domains/geography/scan/tests/validate_trees.py "$binary" --spacing 500
```

[Small references](tests/reference.py) compare SciPy contingency-table and binomial likelihoods and enumerate all assignments. The [C++ checks](tests/check_scan.cpp) include boundary ties, disconnected streets, directed reach, zero exposure, deterministic strata, rate scaling, label reversal, simulated margins and the multiple-window penalty. The optional city comparison independently constructs neighbourhoods with a SciPy k-d tree and fits all tables with NumPy. Derived counts from the [registered inventory](../../../data/registry/melbourne-urban-forest.json), Urban Forest, City of Melbourne, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). A later inventory may change the results.
