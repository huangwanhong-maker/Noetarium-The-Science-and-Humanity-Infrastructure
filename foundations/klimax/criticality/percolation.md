# Connectivity, winding and finite-size transitions

Increasing the number of occupied cells can turn many isolated patches into a single connected structure. Two measurements distinguish where this happens in an image from where it tends to happen in a random ensemble.

* On a measured field, lower its threshold and record the connected components of each superlevel set. A bridge appears at a particular observed value. This result depends on the view, missing coverage and definition of adjacency.
* In a model with independent site occupation, compare the probabilities of different winding sectors on periodic lattices. The probability where two sectors balance typically varies with lattice size.

Link `klimax::criticality` and include [percolation.hpp](include/klimax/criticality/percolation.hpp). The example also links `calx::random` for a reproducible simulation.

```cpp
#include <klimax/criticality/percolation.hpp>
#include <calx/random/stream.hpp>
#include <iostream>

int main() {
  using namespace klimax::criticality::percolation;
  std::vector<std::optional<double>> values{
      1., 1., std::nullopt,
     -1., 0., 1.
  };
  for (auto level : sweep({2,3}, values)) {
    auto c = level.clusters;
    std::cout << level.threshold << ' ' << c.components << ' '
              << c.largest << ' ' << c.horizontal << '\n';
  }

  calx::random::Stream stream(12345678,0,0,24);
  Grid box{24,24,Boundary::torus};
  auto data = simulate(box,4096,stream);
  auto result = solve(box,data);
  std::cout << result.probability << ' ' << result.standard_error << '\n';
}
```

In the first line of the map output, two components occupy three sites. The value 0 closes the gap and all four occupied sites connect. The absent site never enters. The simulation prints approximately `0.593418 0.00046211`.

## Reading a map

`Grid{rows, columns, boundary, neighbours}` uses row-major order. With `Boundary::open` a horizontal crossing connects the left and right edges. A vertical crossing connects the top and bottom. With `Boundary::torus` a crossing requires a closed walk with nonzero displacement in the lifted plane. The periodic case requires at least three rows and columns to avoid self-edges and parallel edges. The grid size is bounded by $2^{31}-1$. `Neighbours::sides` uses four neighbors. `Neighbours::sides_and_corners` uses eight.

`Lattice::add(i)` inserts one unoccupied cell, connects occupied neighbors and returns the new `Clusters`. A label identifies a component **at the current step** and can change after a merge. `sweep` sorts the field once and reports one row per distinct finite value. All ties enter in the same row. If a mask denotes missing measurements, separately examine the effect of including those sites. Treating them as empty can block a crossing.

| Report | Definition |
|---|---|
| `components`, `largest` | Number of connected components and mass of a largest component, both zero on the empty map |
| `links`, `cycle_rank()` | Graph edges and number of independent graph cycles $E-V+C$. A tightly packed square has a graph cycle even in a simply connected patch. |
| `perimeter` | Number of exposed **sides**, including edges facing absent cells and the exterior of an open grid. Multiply by cell width on a metric square grid. |
| `sum_squares` | $\sum_i s_i^2$ over component masses. Dividing by the square of occupied area in cells gives the probability that two uniformly drawn occupied sites with replacement are connected. |
| `crossing_sites`, `crossing_squares` | Mass and sum of squared masses of **all** spanning or winding components. Count a component once even when it crosses both axes. |
| `finite_mean_mass()` | $\sum s_i^2/\sum s_i$ restricted to noncrossing components. Empty if no sites qualify. This is the mean cluster mass seen by a uniformly drawn noncrossing site. |

Union by size and path compression maintain a forest with integer displacements. For an edge $u\to v$ of step $d$, let $a,b$ be the site positions relative to their component roots. Then $a+d-b$ is the required separation of the two roots. If they already agree, this vector spans whole multiples of the lattice periods. Reduce the pair of winding numbers to a primitive vector up to sign. A second distinct primitive vector in the same component gives rank two. A diagonal loop can wind horizontally **and** vertically at rank one. Crossing a coordinate seam once along a path with distinct endpoints is insufficient.

The site insertions take amortized $O(N\alpha(N))$ work including links on the fixed stencil. Sorting a field adds $O(N\log N)$. Storage is linear in lattice size. Labels distinguish cells, while distances and areas need a spatial reference system supplied by the caller.

## Occupation probability

[Newman and Ziff](https://arxiv.org/abs/cond-mat/0101295) use one uniform permutation to sample a nested sequence of occupied subsets. At each count $k$ every subset of that size is equally likely. For independent site probability $p$, `convolve` evaluates the following expression and its derivative given the $N+1$ fixed-count observations or averages $q_k$.

$$
Q(p)=\sum_{k=0}^N b_{N,k}(p)q_k,\quad
Q'(p)=N\sum_{k=0}^{N-1} b_{N-1,k}(p)(q_{k+1}-q_k),\quad
b_{N,k}(p)={N\choose k}p^k(1-p)^{N-k}.
$$

Weights start at the mode and recur towards both tails. Explicit endpoint weights avoid division by zero. `simulate` retains only the first count $a$ with any winding and the first count $b$ with rank two for each permutation. If $K$ has the binomial law, the three sectors correspond to $K<a$, $a\le K<b$ and $K\ge b$. The sectors are ordered by inclusion, so a single permutation contributes the full score

$$
Y(p)=\Pr(K\ge b)-\Pr(K<a).
$$

`estimate` averages these scores to obtain the [critical polynomial](https://arxiv.org/abs/2010.02887) $R_2-R_0$ and reports its slope. `solve` bisects its zero. The estimated standard error of the root is the standard error of the scores across independent permutations divided by the local slope. This first-order approximation preserves dependence between winding events and between occupancy counts. It can understate uncertainty with few repetitions. Use independent streams across ensembles and retain the pairing of permutations for comparisons made with common draws. Extreme tails can underflow. A numerically zero slope prevents reporting a root uncertainty.

## Reproduction and limits

```sh
cmake -S foundations/klimax -B build/klimax -DCMAKE_BUILD_TYPE=Release
cmake --build build/klimax --target check_klimax_percolation
ctest --test-dir build/klimax -R percolation --output-on-failure
python foundations/klimax/criticality/tests/percolation_reference.py build/klimax/check_klimax_percolation
```

[The C++ checks](tests/check_percolation.cpp) compare every 3 × 4 configuration against a separate flood fill for both boundary conditions and both neighborhoods. They test the [matching-lattice relation](https://arxiv.org/abs/1603.07289) by adding sites on one grid and removing them on the other. [The independent Python check](tests/percolation_reference.py) uses SciPy's binomial tails, a direct derivative and Brent's method on the same simulated events. Each row uses 4,096 permutations of a square torus with side adjacency.

| Side | Estimated root | Monte Carlo SE | Rank-one probability at root | Slope |
|---:|---:|---:|---:|---:|
| 3 | 0.5861354 | 0.0011138 | 0.339460 | 4.00 |
| 6 | 0.5928809 | 0.0009361 | 0.357438 | 6.78 |
| 12 | 0.5931133 | 0.0006880 | 0.381886 | 11.21 |
| 24 | 0.5934178 | 0.0004621 | 0.382927 | 18.92 |
| 48 | 0.5928334 | 0.0002995 | 0.380709 | 31.85 |

[Jacobsen's transfer calculation](https://arxiv.org/abs/1507.03027) gives approximately 0.59274605 for the infinite square lattice. The smallest box differs well beyond its Monte Carlo error. An [October 2026 preprint on uniform tilings](https://arxiv.org/abs/2610.31190) explores this winding criterion on many geometries. This implementation covers rectangular grids with the stated stencils. Spatial correlation, anisotropy, heterogeneity, uncertain classification and edge effects all matter in a landscape. The independent occupation law is a reference experiment. No threshold from this model alone establishes an ecological tipping point.
