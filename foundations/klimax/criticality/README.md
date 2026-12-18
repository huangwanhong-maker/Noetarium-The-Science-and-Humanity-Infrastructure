# Finite-size criticality

A rounded peak in the susceptibility of a finite box may move as the box grows. Compare several sizes at fixed shape and boundary conditions, record the drift and ask how much independent information supports the intersection. These calculations require equilibrium samples at known inverse temperatures, or a joint density of states. For recovery rates from an observed time series see [Kinesis transitions](../../kinesis/transitions/).

For repeated noisy measurements, the [relaxation guide](relaxation.md) shows how a shared external signal can bias a recovery estimate even when its statistical error looks small.

For coupled sites, [spatial fluctuations](../fluctuations/) gives linear recovery rates and oscillation frequencies by Laplacian mode, then predicts what noisy sensors will record.

For spatial data, [site percolation](percolation.md) follows connected regions through a threshold sweep and estimates winding probabilities, slopes and Monte Carlo uncertainty on periodic lattices.

For a system whose activity can cease permanently, [finite absorbing rings](activity.md) compare extinctions, late snapshots among survivors and the interior of long-lived paths. Inspect the effect of size on moment ratios and lifetimes.

For a recorded sequence of bursts, [event catalogues and likelihood tests](bursts.md) examine how time resolution, missing data and detection thresholds change a comparison of size distributions.

For repeated records, [time reversal](reversal.md) distinguishes a directional current in a hidden system from the part visible to a sensor. Compare several lags with a joint test over whole records.

Link `klimax::criticality`. The headers are pure C++20.

The [cross-field survey](../../../docs/criticality-and-observation.md) links these examples to environmental monitoring, resilience, molecular dynamics and open quantum systems.

## A calculation with no sampling error

```cpp
#include <klimax/criticality/ising.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace klimax::criticality;
  auto small = ising_torus(2, 2);
  for (int l = 3; l <= 7; ++l) {
    auto large = ising_torus(l, l);
    auto c = crossing(small, large, {.35, .51, double(l)/(l-1)});
    std::cout << std::fixed << std::setprecision(6) << l-1 << " -> " << l
              << "   " << c.small.beta << "   " << c.small.binder.value()
              << "   " << c.inverse_nu.value() << '\n';
    small = std::move(large);
  }
}
```

The columns are the side lengths, the crossing inverse temperature, the Binder cumulant at the crossing and the effective inverse correlation-length exponent.

| Sides | Crossing | Cumulant | Effective 1/ν |
|---|---:|---:|---:|
| 2 → 3 | 0.491616 | 0.639790 | 0.827639 |
| 3 → 4 | 0.460985 | 0.629241 | 0.863122 |
| 4 → 5 | 0.451973 | 0.624293 | 0.896428 |
| 5 → 6 | 0.447776 | 0.621199 | 0.920390 |
| 6 → 7 | 0.445429 | 0.619035 | 0.937245 |

The [infinite square lattice](https://doi.org/10.1103/PhysRev.65.117) has $\beta_c=\log(1+\sqrt{2})/2\simeq0.440687$ at unit coupling. All five finite crossings lie above it. The exact counts remove sampling error, leaving the size dependence exposed. The changing side ratio also matters. Use a common ratio for a quantitative fit to the drift.

[`ising_torus(w,h)`](include/klimax/criticality/ising.hpp) sums the joint degeneracies at each energy and signed magnetization of an isotropic zero-field ferromagnet. The periodic Hamiltonian counts the right and lower bond at every site, including parallel bonds for a side of length two. Each side must be at least two and there may be at most 63 spins. This ensures the full count $2^{wh}$ fits in an unsigned 64-bit integer. The [microcanonical transfer](https://arxiv.org/abs/cond-mat/9909390) keeps the first row, the moving frontier, the number of disagreeing bonds $D$ and the number of up spins $A$. Closing the last seam gives $E=2D-2wh$, $M=2A-wh$. Rotating the first row leaves the spectrum invariant, so only one representative per cyclic orbit is needed. Memory grows as $O(2^{\min(w,h)}(wh)^2)$. The time cost also includes the sum over first rows.

## Using observations instead

Construct a [`Histogram`](include/klimax/criticality/equilibrium.hpp) with the site count $N$, reference inverse temperature $\beta_0\ge 0$ and a list of `Bin{energy, order, count}`. Energy and the signed scalar order parameter are **totals**. Use a count of one for each observation or pool identical pairs. Rounding energies before pooling changes the result. Equilibrate before sampling and preserve the observation order in the block partition.

[Single-histogram reweighting](https://doi.org/10.1103/PhysRevLett.61.2635) uses $w_i=\exp[-(\beta-\beta_0) E_i]$ at fixed Hamiltonian. `reweight(h,beta)` subtracts an extremal energy before exponentiating. The denominator is $\sum_i n_i w_i$ for counts $n_i$. Its log relative to the original count estimates the log partition ratio. For raw degeneracies set $\beta_0=0$. A common energy offset cancels in normalized expectations but still changes the log ratio.

* `energy_density`, `order_density` and `absolute_density` return the mean energy, signed order and absolute order per site.
* `heat_capacity` returns $\beta^2\operatorname{Var}(E)/N$ in units with $k_B=1$. The signed and absolute susceptibilities use $\beta\operatorname{Var}(M)/N$ and $\beta\operatorname{Var}(|M|)/N$. A symmetric mixture of ordered sectors has large signed variance even if its magnitude barely changes. Only the signed expression is the linear response to a field conjugate to $M$.
* `binder` is $U=1-\langle M^4\rangle/(3\langle M^2\rangle^2)$. Its analytic β derivative uses $\partial_\beta\langle f\rangle=-\operatorname{Cov}(f,E)$. Both fields are empty at zero second moment. A negative cumulant is allowed. This is the scalar, uncentered convention.
* `effective_fraction` divides $(\sum n_iw_i)^2/\sum n_iw_i^2$ by the original count. `largest_weight` is the normalized weight of one original draw. These diagnostics detect concentration among sampled configurations. Neither accounts for serial correlation or unsampled states. A tiny fraction is quite ordinary with a complete density of states and can be disastrous for a sampled histogram. See [Newman and Palmer](https://arxiv.org/abs/cond-mat/9804306).

## Crossing and uncertainty

Plot $U$ for both sizes and isolate a single transverse crossing. Supply `Bracket{low,high,size_ratio,minimum_fraction}` with **linear** size ratio $s>1$. The last argument is optional and applies to both histograms at the root. `crossing` bisects a bracketed sign change and also accepts an isolated root at one endpoint. Invalid inputs, vanishing moments, missing sign changes, zero slope difference and rejected overlap raise exceptions. Bisection cannot establish uniqueness. Check the returned gap and slope difference before interpreting an ill-conditioned root.

The local exponent estimates use $\log(y_\text{large}/y_\text{small})/\log s$ for the Binder slopes and signed susceptibilities, and the reversed ratio for absolute order density. They are respectively `inverse_nu`, `gamma_over_nu` and `beta_over_nu`. The last β is the **order exponent**. Ratios of opposite sign or with a zero argument produce empty estimates. These interpretations assume ordinary continuous finite-size scaling with the same geometry, boundary and observable. Test [shape dependence](https://arxiv.org/abs/cond-mat/0701515) and [subleading corrections](https://arxiv.org/abs/cond-mat/0505194) before claiming a universality class.

`block_crossing(small_blocks,large_blocks,bracket)` pools all observations for the point estimate and repeats the entire root solve after each paired deletion. Supply the same number $B\ge 2$ of blocks for each size with equal sample counts **within** each size, one common reference temperature per size and matching paired runs if the two simulations are coupled. Make blocks long compared with measured correlation times and check stability when doubling their length. The jackknife variance is $(B-1)\sum_b(\theta_{-b}-\bar\theta)^2/B$. The returned bias estimates $(B-1)(\bar\theta-\theta)$, with no automatic correction. Inspect the deletion roots directly. If any deletion loses the crossing the call fails, and if any slope ratio is undefined its uncertainty is empty.

## Independent checks

From the infrastructure root run

```sh
cmake -S foundations/klimax -B build/klimax -DCMAKE_BUILD_TYPE=Release
cmake --build build/klimax --target check_klimax_criticality
ctest --test-dir build/klimax -R '^check_klimax_criticality$' -V
python foundations/klimax/criticality/tests/reference.py build/klimax/check_klimax_criticality
```

The [C++ checks](tests/check_criticality.cpp) enumerate all spin assignments on six rectangles through 4 × 4 and check fluctuation identities, limiting distributions, compression and block deletions. The optional [NumPy and SciPy comparison](tests/reference.py) forms a dense row transfer matrix directly at each temperature and external bias and compares its trace power with the joint histogram on seven rectangles through 7 × 9. It also differentiates the fully enumerated Binder cumulant by complex step and solves for two crossings independently. No downloads are needed.

## Beyond this calculation

[Improved clock models](https://arxiv.org/abs/2507.19265) tune couplings to reduce leading and subleading corrections. [Tensor renormalization of partition-function ratios](https://arxiv.org/abs/2512.03395) measures dimensionless observables on larger lattices. An independent benchmark should vary the retained bond dimension at fixed size before fitting the size dependence. Both strategies address systematic errors that reducing the sampling variance alone leaves in place.
