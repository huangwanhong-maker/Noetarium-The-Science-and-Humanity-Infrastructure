# Which crossing would help under several movement models?

The busiest crossing can be a poor first choice for improvement. In this example the northernmost block receives the most visits under every model. The plan that minimizes the largest shortfall from a scenario's best result selects the **second and third** blocks. The plan that maximizes the smallest proportional gain selects the **first and second**.

This example uses land cover near Augusta, Georgia. The movement rules, terminal regions, costs, deadlines and possible treatments are scenarios. The observations contain no animal tracks, measured crossing probabilities or outcomes of restoration.

## Reproduce the study

From the repository root with the pinned foundations, use CMake, a C++20 compiler, curl and Python with NumPy, SciPy, xarray and rdata (tested with 1.1.0).

```sh
b=build/augusta
mkdir -p "$b/tmp"
export TMPDIR="$PWD/$b/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/ecology -B "$b/cpp" -DCMAKE_BUILD_TYPE=Release -DECOLOGY_CHECKS=ON
cmake --build "$b/cpp" --parallel 2 --target example_ecology_augusta \
  check_ecology_connectivity check_ecology_passage check_ecology_traces check_ecology_corridors
ctest --test-dir "$b/cpp" -R '^check_ecology_(connectivity|passage|traces|corridors)$' --output-on-failure
python3 domains/ecology/connectivity/examples/augusta.py "$b/cpp/example_ecology_augusta" \
  "$b/cache" --fetch
```

Remove `--fetch` to require a cached input. The [reader](examples/augusta.py) verifies the file digest before decoding. It treats the embedded R grid definition as text. The [C++ example](examples/augusta.cpp) receives four fractions per cell on standard input.

## Grid and proposal

[Homer et al., NLCD 2011 via landscapemetrics](https://r-spatialecology.github.io/landscapemetrics/reference/augusta_nlcd.html) provide the map. Use [this package revision](https://github.com/cran/landscapemetrics/blob/a16b8535945c3d55f663be6c4102ca4a96f19a67/data/augusta_nlcd.rda). Start with 440 rows and 678 columns at 30 m in a projected equal-area grid. Trim nine columns at each side, then calculate fractions over 20 by 20 pixels. The result has 22 rows and 33 columns of nominal side 600 m. Row zero is north. Use the [2011 classes](https://www.mrlc.gov/data/statistics/national-land-cover-database-2011-nlcd2011-statistics) as follows.

| Fraction | Codes | Use |
| --- | --- | --- |
| Upland forest $f$ | 41, 42, 43 | Source and target eligibility and lower cost |
| Developed $d$ | 22, 23, 24 | Extra cost, excluding developed open space |
| Water $w$ | 11 | Extra cost |
| Woody wetland $h$ | 90 | Lower cost only under scenarios 2 and 3 |

All other classes retain the base cost. The mean $f$ on the cropped grid is 0.64145. Select boundary cells with $f>0.5$. There are 17 on the western edge and eight on the eastern edge. Weight the origin cells by $f$ and stop at the first eligible cell on the opposite edge. A target is a set of cells, so reaching any member counts once.

Use $r=1-0.82(f+Ih)+2.5d+1.5w$ with $I$ set by the scenario. A step costs the average endpoint resistance times its distance in grid cells. The conductance proposal uses the reciprocal of this cost normalized at each site. No move leaves the map.

| Scenario | Direction | Neighbors | Proposal | $I$ | Penalty | Maximum steps |
| --- | --- | ---: | --- | ---: | ---: | ---: |
| 0 | East | 8 | Uniform | 0 | 0.14 | 72 |
| 1 | East | 8 | Uniform | 0 | 0.44 | 72 |
| 2 | East | 4 | Conductance | 1 | 0.14 | 72 |
| 3 | West | 8 | Conductance | 1 | 0.28 | 48 |

Split the central column into 11 consecutive pairs of cells, numbered 1 through 11 from north to south. An improvement reduces every incoming step cost to its pair by 65%. It leaves proposal probabilities fixed. The budget allows two equal-cost improvements. Include no action, single actions and all pairs for 67 choices.

## What changes the decision?

For each scenario, compare the [arrival weight](README.md#what-the-model-conditions-on) with and without treatment. Use only the first three scenarios for selection. The last scenario changes direction and deadline together, so it checks transfer to a different model without isolating either change.

| Scenario | Baseline arrival weight | Mean steps on success | Best pair | Gain of best pair | Gain of pair 2, 3 |
| --- | ---: | ---: | --- | ---: | ---: |
| 0 | 1.6276 × 10⁻⁸ | 64.75 | 2, 3 | 4.92% | 4.92% |
| 1 | 3.4618 × 10⁻¹³ | 57.72 | 1, 2 | 18.33% | 18.19% |
| 2 | 4.0466 × 10⁻¹⁰ | 67.50 | 1, 2 | 3.23% | 2.74% |
| 3 | 7.0913 × 10⁻¹² | 45.85 | 1, 2 | 5.86% | 5.72% |

Pair 1, 2 guarantees at least 3.23% gain among the three design scenarios. Pair 2, 3 has the smallest worst regret, 0.004848 in log weight. In scenario 1 its linearized log gain is 0.1480 and its exact log gain is 0.1671. Improvement depends on entry cost as well as visits, and the distribution of successful paths changes as the costs change.

Large relative gains can accompany extremely small absolute weights. Even at zero penalty the short deadlines favor rare, unusually direct paths. The arbitrary boundary, averaging across 400 pixels per cell and diagonal movement can all change connectivity. Choosing an intervention on this basis would require local evidence about movements and the physical effects and costs of candidate projects.

## Independent checks

The Python calculation uses sparse forward multiplication of unnormalized probabilities with zero outgoing rows at every target. The C++ calculation uses backward log weights and a conditional walk. The replay checks 3,652 values, including every plan's gain, both selected masks, first-hit distributions, cell visits, contact probabilities and joint moments. A forward raw-moment recursion checks the C++ centered updates. The offline tests also enumerate individual paths on a directed network and compare a fitted penalty with binomial likelihoods.
