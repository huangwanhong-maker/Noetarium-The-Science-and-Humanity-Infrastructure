# Multi-resolution sky localization and follow-up

A probability density on the sky tells us where a source may be. A distance model in each direction changes which sources an instrument can reach. The [GW170817 replay](gw170817.md) compares three historical localizations and a separate public alert example. It tests the observation plans on every map, including revisions that move probability away from the original fields.

Use C++20 and `astronomy::localization`. From the repository root, run

```sh
cmake -S domains/astronomy -B build/sky -DASTRONOMY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/sky --parallel 2 --target check_astronomy_localization_coverage \
  check_astronomy_localization_posterior check_astronomy_localization_followup
ctest --test-dir build/sky -R '^check_astronomy_localization_' --output-on-failure
```

## A small example

Two visits to the first face of a synthetic sky each have a recovery probability of 0.8 inside the same distance horizon. Both visits share the source location and distance.

```cpp
#include <astronomy/localization/followup.hpp>
#include <astronomy/localization/volume.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace astronomy::localization;
  std::vector<Tile> rows;
  for (auto c : Coverage::sky().cells()) {
    double mass = c.uniq() == 4 ? .45 : .05;
    rows.push_back({c, mass / c.area(), Distance{40, 8}});
  }
  Posterior sky(rows);
  auto region = sky.credible(.5);
  auto volume = credible_volume(sky, .9);
  Coverage field(std::array{Cell(4)});
  std::array visits{Visit{field, 50, .8, 0}, Visit{field, 50, .8, 1}};
  Campaign plan(sky, visits);
  std::cout << region.area(.5) << " " << volume.volume << "\n"
            << sky.mass(field) << " " << plan.optimize(2, 1).detection.lower
            << " " << plan.optimize(2, 2).detection.lower << "\n";
}
```

The field contains 45% of the sky probability. The two detection objectives multiply the probability of being in the field and in reach by 0.96 and 0.64 respectively.

## Sky coverage and ranking

[Cell and Coverage](include/astronomy/localization/coverage.hpp) use the [HEALPix hierarchy](https://healpix.sourceforge.io/html/intro_Geometric_Algebraic_Propert.htm) with NESTED indexing. For order $k$ from 0 through 29, `NSIDE` is $2^k$. Cell $i$ has [unique identifier](https://healpix.sourceforge.io/html/idl_nest2uniq.htm) $4^{k+1}+i$ and solid angle $\pi/(3\cdot4^k)$ steradians. Supply `Cell::nested(k,i)` or `Cell(uniq)`. RING numbers require prior conversion.

The descendants of one cell occupy one half-open interval at order 29. `Coverage` canonicalizes the union of such intervals, including repeated and overlapping input cells. Operators `|`, `&` and `-` implement union, intersection and difference. `cells()` covers the intervals with maximal aligned blocks by extracting the largest base-four block allowed by both alignment and remaining length. The integer representation is exact at the chosen cell boundaries. It does not compute an analytic intersection with a circular field, horizon or chip gap.

[Posterior](include/astronomy/localization/posterior.hpp) instead requires a nonoverlapping partition of the entire sphere, including zero-probability areas. Provide density **per steradian**. Divide mass per pixel by the cell area before construction. The total must be within the supplied tolerance of one, by default $10^{-6}$. `initial_mass()` records this total before normalization. The [IGWN public alerts guide](https://emfollow.docs.ligo.org/userguide/tutorial/multiorder_skymaps.html) describes both FITS conventions.

* `locate` accepts a NESTED cell contained in one tile. Alternatively use `astronomy::large_scale_structure::SkyPosition` in radians through order 24. This delegates to the existing [survey selection grid](../large_scale_structure/include/astronomy/large_scale_structure/selection.hpp). Use a single sky reference frame throughout.
* `credible(p)` orders **density** from high to low until cumulative cell mass reaches $p$. `Contour::area(p)` takes just enough area at the threshold density, with no preferred part of that plateau. `region(density)` includes the whole plateau. Pass `false` to exclude it. `rank(tile.density)` reports both area and mass on either side of the tie. Density ties are exact floating-point equalities.
* `mass(mask)` integrates over intersections even when only some descendants contribute. `compare` sweeps two partitions simultaneously, measuring shared mass $\int\min(f,g)$, affinity $\int\sqrt{fg}$ and Jensen–Shannon divergence in nats. These statistics compare **angular** distributions. They do not treat successive inference products as independent evidence.

## Distances and coordinate volumes

For the [LVK distance ansatz](https://lscsoft.docs.ligo.org/ligo.skymap/distance/index.html) the [conditional density](include/astronomy/localization/distance.hpp) on $r\ge0$ is

$$
p(r\mid\Omega)=N\frac{r^2}{\sqrt{2\pi}\sigma}
\exp\left[-\frac{(r-\mu)^2}{2\sigma^2}\right].
$$

`Distance(mu,sigma)` computes its own normalization and moments. The supplied location parameter can be negative. It differs from the conditional mean. For a far negative location the factor $\exp[-(\mu/\sigma)^2/2]$ is removed analytically and distance is scaled by $\sigma/(1+|\mu/\sigma|)$. For positive locations work in units of $\sigma$ around the center. Sixteen-point Gauss–Legendre panels integrate a nonnegative kernel with the varying exponential cut off at $e^{-55}$. Direct interval integration avoids subtracting nearby CDFs. The implementation rejects nonfinite parameters and $|\mu/\sigma|>10^{12}$. Do not use it to resolve extreme tail probabilities at the truncation scale.

When no fit exists, leave the distance optional empty. `radial(mask)` returns the probability with a fit, the uncovered distance mass and the mean and standard deviation conditional on the modeled part. Check the represented mass before interpreting moments. `shell(mask,a,b)` bounds joint probability by assigning none or all of the missing distance mass to the requested nonempty shell. Distance laws are continuous on positive radii. The whole support includes all sky mass in the mask.

[Credible volume](include/astronomy/localization/volume.hpp) orders the joint density with respect to $r^2\,dr\,d\Omega$. Dividing out the radial Jacobian leaves one Gaussian profile along each direction. Intersect its superlevel interval with the nonnegative axis. Bisect the log density threshold until integrated mass reaches the requested fraction of the **represented** probability. Returned sectors give angular cell, inner and outer radii, and original enclosed probability. A sector contributes $\Delta\Omega(r_+^3-r_-^3)/3$. A positive lower radius can yield a hollow region. For luminosity distance in Mpc the result is a coordinate volume in Mpc³. Comoving volume needs an explicit cosmology and a different Jacobian.

## Overlap and repeated observations

[Campaign](include/astronomy/localization/followup.hpp) accepts up to 64 candidate visits. Each visit has a coverage mask, positive distance horizon, recovery efficiency in $[0,1]$ and integer slot. An infinite horizon ignores distance. The search selects at most one visit per slot and can exclude specific pairs. Each bit in a selection mask represents the corresponding input visit.

Sweep the mask boundaries through the posterior. Within each angular part, split the common distance axis at the ordered horizons. Accumulate the resulting probability by the pattern of visits that could see the source. For each pattern, a Poisson-binomial recursion gives the probability of at least $k$ recoveries under independent trials **conditional on** the shared position and distance. Unknown distances give lower and upper bounds by placing them beyond all finite horizons or inside all horizons.

`evaluate` scores a mask regardless of scheduling constraints. `optimize` enumerates admissible selections up to a visit budget, maximizing the lower probability. It breaks exact ties by fewer visits and then lower integer mask. `optimistic` gives the best upper endpoint across all selections. The winning mask for that endpoint may differ. Exceeding the search cap, by default one million plans, throws without claiming optimality.

This finite comparison assumes fixed candidate fields and known sensitivities. Weather dependence across visits, an uncertain common light curve, detector duty cycles, continuous slew times and source classes would change the model. For larger schedules and more physical constraints see [M⁴OPT](https://m4opt.readthedocs.io/en/latest/), the [UVEX study](https://arxiv.org/abs/2502.17560) and the [2026 LUMOS preprint](https://arxiv.org/abs/2601.08912).
