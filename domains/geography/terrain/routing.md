# Split drainage, first arrival and source attribution

*Draft. C++20 target `geography::terrain`.*

A ridge cell can contribute to more than one catchment. The answer depends on the elevation model, geometry, outlet choice and treatment of level terrain. [Conditioning](README.md) first supplies the lowest pass level for each cell. Here we route an amount on that surface and compare several choices of downstream neighbours.

## A small divide

A unit of horizontal distance is one metre. Cell 1 is three metres above the left outlet and one metre above cell 2. The two slopes are 1.5 and 0.5. With linear slope weights, three quarters of the input at the divide goes left.

```cpp
#include <geography/terrain/transport.hpp>
#include <iostream>

int main() {
  using namespace geography::terrain;
  Connection map(Surface({1,4,2,1}, {0,3,2,0}), {0,3});
  Routing flow(map, {Method::multiple,1});
  Field amount{0,8,0,0};
  Mask outlets{1,0,0,1};
  Field label{2,0,0,6};

  auto split = transport(flow,amount);
  auto ends = first_hit(flow,outlets,label);
  auto g = sensitivity(flow,amount,label,outlets);
  auto x = ends[1].conditional.value();
  std::cout << split.exported[0] << " " << split.exported[3] << "\n";
  std::cout << x.distance << " " << x.distance_variance << " " << x.target << "\n";
  std::cout << g.objective << " " << g.exponent << "\n";
}
```

Six units exit at the left and two at the right. A random unit travels 2.5 m on average with distance variance 0.75 m². Its expected outlet label is 3. The total labelled amount is 24. Increasing the slope exponent favours the nearer outlet. At $p=1$ the derivative of the total is $-6\log 3$, approximately −6.592.

With `Field decay(4,std::log(2.)/2)` and the same outlets as stopping cells, `transport(flow,amount,outlets,decay)` intercepts 3 units on the left and 0.5 on the right. The arrival probability is 3.5/8 and the mean distance **conditional on arrival** is $16/7$ m. Using the original fractions for this mean would overstate the weight of the longer route.

## Making a directed drainage graph

[`Routing`](include/geography/terrain/routing.hpp) takes a `Connection` and a `Rule`. Supply metric `dx,dy` for a small projected rectangular grid. Include all selected outlets as sources of the connection calculation. They are terminal vertices in the drainage calculation, even at high elevation. Each active component needs at least one. A link must be passable at the current conditioned elevation $L_i$. The local slope to a lower neighbour $j$ is $s_{ij}=(L_i-L_j)/d_{ij}$ for centre spacing $d_{ij}$.

| `Method` | Split where a strictly lower link is available | Limitation |
|---|---|---|
| `steepest` | One neighbour with maximum positive slope. With corners this is D8. | Discrete directions, abrupt changes at divides. Ties follow E, NE, N, NW, W, SW, S, SE. |
| `angular` | [Tarboton's D∞](https://doi.org/10.1029/96WR03137) on the eight triangular facets. Distribute between the two rays enclosing the steepest direction. | Requires corner links. At a mask or barrier the available individual rays still compete, and a facet needs both links from its origin. |
| `multiple` | [Freeman's rule](https://doi.org/10.1016/0098-3004(91)90048-I) sends $s_{ij}^p/\sum_k s_{ik}^p$ to each lower neighbour, $p>0$. | Spreads flow even beyond a narrow valley axis. Explicitly test alternative powers and channel thresholds. |

On a facet place a cardinal neighbour a distance $a$ from the centre and its adjacent diagonal another distance $b$ perpendicular to that ray. With elevations $L_0,L_1,L_2$ the descent vector in these coordinates is $((L_0-L_1)/a,(L_1-L_2)/b)$. For an interior angle $\theta$ between zero and $\alpha=\arctan(b/a)$ compare the vector norm against all other candidates. If it wins, the diagonal fraction is $\theta/\alpha$. The two boundary rays alone cover the constrained maximum when the vector points outside the sector. `Arc::slope` is the drop divided by the length of its own link.

**Flats.** Seed every outlet and every cell with a passable downhill exit at rank zero. A breadth-first search over equal-height, open links assigns the minimum number of steps to an exit. Only links decreasing that rank by one can carry flow on a flat. `Plateau::single` takes a shortest physical link among them with the same fixed tie order. `Plateau::split` divides equally among all of them. Neither assumes a measured direction on a level patch. This convention uses distance toward an outlet in grid steps. [Gradients away from higher terrain](https://arxiv.org/abs/1511.04433) are another choice. Large flat water bodies may need a separate storage model.

The pair $(L_i,\mathrm{rank}_i)$ strictly decreases along every active edge. Sorting by it gives an upstream-first order. A gate controls whether a crossing is available. The assigned link slope is geometric and does not model discharge over a weir. Conditioning all pits to spill also omits the volume and time needed to fill them.

## Forward and reverse calculations

[`transport.hpp`](include/geography/terrain/transport.hpp) works with nonnegative inputs $b_i$ and, optionally, a binary stopping mask and nonnegative loss coefficients $k_i$ per unit horizontal distance. Set the fields to zero at masked cells. For an active sender define $P_{ij}=f_{ij}\exp(-k_i d_{ij})$ using its routing fractions $f$. Rows of outlets and stopping cells are zero. The arriving amount satisfies $x=b+P^\top x$.

* `through` is $x$. Taking area as input and setting decay to zero gives total contributing area, including the cell itself. For a uniform effective runoff depth multiply area by depth to obtain volume. This model imposes no time profile.
* `intercepted` at stopping sites, `exported` at the remaining outlets and `lost` along outward links sum to total input up to rounding. A stream drawn by thresholding `through` does not automatically stop flow. Pass a separate stopping mask for first interception.
* `first_hit` gives the probability of reaching any selected target and, when resolved, the joint conditional moments of distance and a target attribute. At a target, probability is one, distance is zero and the attribute is known. Otherwise mix downstream distributions with weights $P_{ij}q_j$ for downstream hit probabilities $q_j$, adding the link distance to each successful branch. Use conditional means and the law of total covariance. A route exiting at an unmarked outlet contributes zero probability. Extreme attenuation can underflow to zero.
* Use channel sites as targets and their elevation as attribute to form a path-based height difference. For one deterministic route the result is related to [height above nearest drainage](https://doi.org/10.1016/j.jhydrol.2011.03.051). With splitting we report the expected difference **conditional on reaching a channel** and its probability. Different branches may reach different channel cells. Thresholding total upstream area separately at every cell need not produce an unbroken downstream line under divergent flow.

### Sensitivity of a downstream total

For an additive reward $W=r^\top x$, `sensitivity` computes the reverse field $u=r+Pu$. A unit supplied to $i$ changes the total by $u_i$. Set rewards to 1 on requested observation cells and 0 elsewhere. Leave them open to count all visits, or stop at them to count first interceptions.

For $v_{ij}=e^{-k_i d_{ij}}u_j$ and $\bar v_i=\sum_j f_{ij}v_{ij}$, the derivative with respect to $k_i$ is $-x_i\sum_j d_{ij}f_{ij}v_{ij}$. Under multiple-flow splitting on strict slopes set $t_{ij}=x_i f_{ij}(v_{ij}-\bar v_i)$. The exponent derivative is $\sum_{ij} t_{ij}\log s_{ij}$. The derivative with respect to conditioned elevation includes $p t_{ij}/(L_i-L_j)$ at the sender and its negative at the receiver. Both derivatives hold the graph and flat choices fixed. A log of slope assumes consistent vertical and horizontal units. A common scale factor cancels.

`level` is returned only for `Method::multiple`. Raising a cell through a neighbouring height can change the graph discontinuously. Changing a raw terrain sample can also change spill levels throughout a basin. Recondition and reroute in those cases. For $N$ cells, routing construction uses $O(N\log N)$ time and $O(N)$ storage. Once sorted, each forward or reverse calculation is linear at bounded degree.

## Freetown comparison

The [C++ driver](examples/freetown.cpp) uses [Mapzen Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) at `13/3794/3902`, covering 8.45064 to 8.49410° N and 13.22754 to 13.27148° W around Freetown, Sierra Leone. The [tile service record](../../../data/registry/aws-terrain-tiles.json) documents the encoding and [source credits](https://github.com/tilezen/joerd/blob/master/docs/attribution.md). The response names SRTM `N08W014` and GMTED `10S030W_20101117_gmted_mea075`. The sampling grid can be finer than the underlying terrain data.

Use the full perimeter and every cell with $z\le 0$ as outlets. The perimeter permits outflow but supplies no inflow from outside the tile. Set local input to spherical cell area at positive elevations and zero elsewhere. The positive cells cover 22.80289 km². Use a local spacing of 18.87959 m for slopes and horizontal lengths. Of 65,536 cells, 967 are raised and 4,294 require a positive flat rank. The same heights and eight-neighbour geometry feed all five rules.

Mark every cell with at least 25 ha of total contributing area as a candidate channel, including qualifying outlets. Calculate the fraction of input that reaches those cells and the average distance and conditioned elevation drop of the arriving part. Independently calculate the fraction exported at nonpositive cells. The low-cell and channel fractions can overlap.

| Rule | Candidate sites | Intersection / union with D8 | Low-cell fraction | Channel fraction | Mean distance (m) | Mean drop (m) |
|---|---:|---:|---:|---:|---:|---:|
| D8 | 921 | 1.000 | 0.6881 | 0.7171 | 398.98 | 53.32 |
| D∞ | 859 | 0.874 | 0.6877 | 0.7135 | 412.60 | 56.40 |
| Multiple, $p=1.1$ | 956 | 0.572 | 0.6831 | 0.6512 | 472.99 | 59.91 |
| Multiple, $p=4$ | 888 | 0.689 | 0.6858 | 0.6698 | 426.26 | 58.57 |
| Multiple, $p=1.1$, split flats | 1,107 | 0.444 | 0.6828 | 0.6408 | 488.08 | 61.51 |

The first four rows use one exit from each flat cell. A small change in the fraction exported at low elevations coexists with a large change in the candidate map. The 25 ha threshold is a design choice. No field channel map enters the comparison and no method is treated as truth. In particular, [a 2025 evaluation](https://esurf.copernicus.org/articles/13/239/2025/) reports directional bias in D∞. Also consider [adaptive slope powers](https://geography.wisc.edu/solim/axing/publication/030_IJGIS-Qin07_Published.pdf) and [alternative downstream distance statistics](https://hydrology.usu.edu/taudem/taudem5/help53/DInfinityDistanceDown.html). A site study would need representative drainage observations, upstream extent, surveyed barriers and storm-dependent flow and loss estimates.

## Independent checks

```sh
b=build/geography
cmake -S domains/geography -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --target check_geography_routing check_geography_transport example_geography_drainage
ctest --test-dir "$b" -R '^check_geography_(routing|transport)$' --output-on-failure
OPENBLAS_NUM_THREADS=1 python -B domains/geography/terrain/tests/transport.py "$b/terrain/check_geography_transport"
OPENBLAS_NUM_THREADS=1 python -B domains/geography/terrain/examples/freetown.py "$b/terrain/example_geography_drainage" \
  --tile data/cache/aws-terrain-tiles/terrarium/13/3794/3902.png
```

The C++ checks use 1,920 analytic plane headings, 3,072 small routing graphs, known branch probabilities and finite-difference derivatives. A [NumPy calculation](tests/transport.py) solves the full mass balance, uses complex perturbations for 76 partial derivatives, and enumerates every successful path in a small basin. The [Freetown comparison](examples/freetown.py) independently computes flat ranks by raster propagation, uses sparse triangular systems for accumulation and conditional moments, and verifies 2,293,760 output values with NumPy, SciPy, Pillow and scikit-image. Omit `--tile` and its path for in-memory download with digest verification.
