# Disaggregating counts across changing boundaries

A municipality can know the total number of residents in each census zone and still have substantial uncertainty about how many live inside a flood footprint. A map of expected counts gives only part of the answer. When one neighborhood receives more people from a fixed total, other neighborhoods in the same zone must receive fewer. When the total itself is unknown, the areas may move together.

The C++20 header library [`geography::disaggregation`](include/geography/disaggregation/disaggregation.hpp) fits class intensities to aggregated counts. It predicts on a second partition, preserves known totals in **every integer realization**, and quantifies uncertainty for areas, sums and contrasts. The [Melbourne holdout](melbourne.md) illustrates why dispersion learned at one scale may be misleading at another.

| Inputs and question | API |
|---|---|
| Are the original areas and proposed target cells compatible? | [`from_overlay`](include/geography/disaggregation/raster.hpp) builds exposure totals from exact intersections. [`Plan`](include/geography/disaggregation/plan.hpp) accepts general source–target intersections. |
| How much does each class contribute? | [`Calibration`](include/geography/disaggregation/inference.hpp) fits positive class rates from independent, non-overlapping source totals, plus optional observations on finer partitions. |
| What changes when one more source total arrives? | [`condition`](include/geography/disaggregation/counts.hpp) reweights an ensemble and returns a predictive log probability. |
| What belongs to each new target or combination of targets? | `predict` and `project` evaluate the mean and decompose predictive uncertainty. |
| What might the complete count map look like? | `draw` returns integer source, target and intersection counts. `intervals` gives marginal predictive bands. |

## A different target grid

Two source cells of width 3 overlap three target cells of width 2. An ancillary survey gives the number of dwellings in each target. Suppose each dwelling has the same expected occupancy and the source counts are fixed.

```cpp
#include <geography/disaggregation/disaggregation.hpp>
#include <array>
#include <iostream>

int main() {
  namespace gd = geography::disaggregation;
  using geography::overlay::Grid;
  Grid source(2, 1, {0,0}, {3,0}, {0,1}, "local-m");
  Grid target(3, 1, {0,0}, {2,0}, {0,1}, "local-m");
  geography::overlay::Plan geometry(source, target);
  const std::array<std::optional<gd::Count>, 2> controls{12, 6};
  const std::array dwellings{gd::Vector{2}, gd::Vector{4}, gd::Vector{6}};
  const auto grid = gd::from_overlay(geometry, controls, dwellings);
  const gd::Ensemble model(gd::Parameters{{2.5}, .8});
  auto map = grid.plan.predict(model);
  for (double mean : map.mean) std::cout << mean << " ";
  const std::array regions{gd::Vector{1,1,0}, gd::Vector{0,0,1}, gd::Vector{1,1,1}};
  auto totals = grid.plan.project(model, regions);
  std::cout << "\nvariance of total " << totals.covariance(2,2) << '\n';
  calx::random::Stream rng(123, 0, 0, 1);
  auto sample = grid.plan.draw(model, rng);
  for (auto count : sample.target) std::cout << count << " ";
  std::cout << '\n';
}
```

The middle pixel is split equally by area between donors. Its four dwellings contribute two to each. The expected counts are 6, 7.5 and 4.5, and their sum has zero variance. Rounding the means separately would lose the sum constraint.

### Preparing the ledger

A `Source{exposure,control}` stores nonnegative additive amounts and an optional integer benchmark. Omit `control` when the total must be predicted. A measured zero fixes that source at zero. A `Part{source,target,exposure}` belongs to one cell of each partition. Use zero-based indices and the same exposure column order throughout.

1. Choose extensive predictors such as hectares by land class, floor space or dwelling counts by building type. Split both geography and predictors before summing them. A suitability **density** needs multiplication by intersection area. An average price or raw percentage cannot be summed directly.
2. Build `Plan(sources, number_of_targets, parts)`. It pools repeated source–target fragments, checks that every index is represented, and verifies each exposure column against its source ledger within relative tolerance $10^{-10}$. Include an explicit exterior target to close the ledger when the reporting region covers only part of the study area.
3. An all-zero exposure implies a structural zero. Missing ancillary data require separate treatment. A positive control on zero support is rejected. Count inputs are nonnegative integers through $2^{53}-1$ so the floating-point calculations can represent each count. Use moderate counts and reasonable exposure units for likelihood and covariance calculations.

For aligned or overlapping affine grids, `from_overlay` accepts one vector of **totals per full target pixel** and assumes constant density of those predictors within that cell. [Exact planar overlay](../overlay/) computes intersections before conversion to numerical weights. It rejects incomplete donor coverage, omits targets wholly outside the source grid and reports the original cell indices and covered fractions of retained cells. `Raster::observations` contains the derived source exposure rows that have supplied benchmarks. Use an appropriate common equal-area coordinate system. Exact intersections cannot establish the true distribution inside a pixel.

## Learning rates from coarser observations

`Observation{exposure,total}` pairs an exposure vector with a count. A `Record` has one source observation and optionally its complete finer partition. Coarse and fine observations must use compatible counts, boundaries and dates. In the example below two observed child counts partition the first source. Their likelihood is conditional on the aggregate so its information enters only once.

```cpp
#include <geography/disaggregation/disaggregation.hpp>
#include <iostream>

int main() {
  using namespace geography::disaggregation;
  const std::vector<Record> records{
    {{{4,8}, 26}, {{{4,1}, 13}, {{0,7}, 13}}},
    {{{3,2}, 12}}, {{{1,9}, 20}}, {{{10,2}, 32}}, {{{2,6}, 15}}
  };
  const Prior prior{{{2.5,.5}, {1.8,.5}}, {.8,.7}};
  const Calibration model(records, prior);
  tyche::bayes::McmcOptions options;
  options.warmup = 1500;
  options.draws = 5000;
  auto chains = model.sample(options);
  for (auto x : chains.rhat) std::cout << "split R-hat " << x << '\n';
  const auto ensemble = model.states(chains);
  Plan split({{{2,6}, 15}}, 2, {{0,0,{2,1}}, {0,1,{0,5}}});
  auto map = split.predict(ensemble);
  auto bands = split.intervals(ensemble, 2000, 800);
  std::cout << "first target " << map.mean[0] << " with 90% band "
            << bands.low[0] << " to " << bands.high[0] << '\n';
}
```

The last source enters estimation through its total of 15. The prediction splits that total while preserving it. For any source whose fine counts are already known, keep those finer observations as controls when constructing a new target grid. Fitting rates with pilot observations alone does not impose their fine margins on a subsequent simulation.

### Likelihood

Let $x_{st}$ be the exposure vector on the intersection of source $s$ and target $t$, and $\beta_j>0$ the class rates. For one parameter state define

$$
\mu_{st}=x_{st}^{\mathsf T}\beta,\qquad
\mu_s=\sum_t\mu_{st},\qquad p_{st}=\mu_{st}/\mu_s.
$$

A zero $\mu_s$ yields a deterministic zero. Otherwise, conditional on the shared parameters, each source has an independent negative-binomial count $Y_s$. Its gamma–Poisson representation uses a gamma shape of $\kappa\mu_s$ and rate $\kappa$. Thus $E Y_s=\mu_s$ and $\operatorname{Var}Y_s=\mu_s(1+1/\kappa)$. For observed $Y_s=n$ the count allocation is

$$
(N_{st})_t\mid n \sim \mathrm{DirichletMultinomial}\big(n,(\eta\mu_{st})_t\big).
$$

By default $\eta=\kappa$. Independent gamma intensities with a common rate add to a gamma total, and their proportions have a Dirichlet law independent of that total. This gives the same joint distribution whether fitting the fine counts directly or fitting one coarse count and its conditional split. Subdividing a target and subsequently summing its pieces preserves the distribution. See [Zhou and Carin on negative-binomial processes](https://arxiv.org/abs/1209.3442).

An optional `Prior::within` allows $\eta$ to differ from $\kappa$. This separates **between-source overdispersion** from **uncertainty about shares inside a given source**. It preserves the target aggregation identity within each source. It makes the particular source partition part of the model. Moving source boundaries can alter the joint distribution. With no informative pilot splits, a separate $\eta$ retains its prior. Coarse totals alone provide no evidence about that parameter.

### Estimation and identifiability

- Each `LogNormal{median,log_sd}` uses the positive median in physical units and the standard deviation of the natural logarithm. Choose priors before examining the evaluation geography. Revisit priors when changing exposure units.
- `Calibration::support()` reports the scaled design ranks at source level and at the finest observed level, class indices absent from training and the number of splits with at least two supported children and two observations. A deficient rank means some combinations of rates cannot be distinguished from these data. Even full rank cannot establish extrapolation validity. Check the covariate range, fine-scale error and sensitivity to priors.
- `sample(options)` uses a Calx Nelder–Mead mode and a finite-difference Cholesky factor of local log-posterior curvature to scale [Tyche adaptive Metropolis](../../../foundations/tyche/bayes/). The acceptance step uses the full density. The transform is fixed during sampling. `sample(options,false)` runs in unscaled log coordinates and can help when local curvature is unreliable. Supply dispersed starting points in `options.init` as log rates, log source precision and, if separate, log allocation precision.
- Inspect acceptance rates, split R-hat, effective sample sizes, Monte Carlo errors and traces before summarizing the posterior. Multiple remote modes can escape these diagnostics. `states(chains,stride)` forms an ensemble, retaining every `stride`-th state for downstream computation. Thinning saves prediction work at a cost in precision.
- To condition on new data, refit or call `condition(ensemble,fresh_records)`. Importance reweighting uses a stable log sum and reports the joint log predictive mass of those **new independent** observations. Check `posterior.weight_ess()` for weight collapse and refit if needed. This diagnostic measures weight concentration only. Do not count an aggregate twice by passing a split record after already fitting its parent.

A `Plan` treats supplied controls as fixed at allocation time. It does **not** update model parameters automatically. Include those same controls exactly once when fitting or updating the model if the goal is a full conditional posterior. For a transfer study one can deliberately freeze the rates estimated elsewhere. Document that choice.

### Uncertainty under aggregation

Write $A=\eta\mu_s$. A known source count has $m=n$ and $V=0$. An unknown count has $m=\mu_s$ and $V=\mu_s(1+1/\kappa)$. For either case the row mean is $mp$ and the row covariance is

$$
B\,[\operatorname{diag}(p)-pp^\mathsf T] + Vpp^\mathsf T,\qquad
B = \frac{V + m^2 + Am}{1+A}.
$$

The first term accounts for competing shares, the second for variation in the source total. For a known count the row sum has variance zero. An unknown source with $\eta=\kappa$ gives independent target counts at fixed parameters. Correlation returns when uncertain shared rates are integrated out.

`Map::process` and `Joint::process` average these within-state variances or covariances. The `parameters` fields give the covariance of the conditional means over the ensemble. Add both with `variance(t)` or `covariance(i,j)`. Use `project` to compute joint uncertainty for selected sums, differences or known-denominator rates, without allocating the full target covariance. For a random denominator use paired draws and define how to handle zeros. Dividing marginal means generally gives a different estimand.

`draw` samples one parameter state shared across the map, a missing source count when needed, then a Dirichlet share vector and a sequential multinomial allocation. Small gamma shapes are handled in the log domain. `intervals` extracts central order statistics, discarding $\lfloor(1-c)(B-1)/2\rfloor$ samples at either end of $B$ realizations for coverage $c$. These are marginal prediction intervals. Their endpoints need not conserve totals. A simultaneous map requires a separate calibration.

Exposure weights are treated as known. Neither survey sampling error, changes in boundaries, location error nor a noisy released control is automatically corrected. The model allows shared parameter uncertainty and dependence implied by the margins. It has no explicit neighborhood or distance kernel. Use independent validation by region and scale before interpreting the intervals.

## Methods in context

| Approach | Use and limitation |
|---|---|
| Areal interpolation and ancillary classes | [Flowerdew, Green and Kehris](https://ideas.repec.org/a/bla/presci/v70y1991i3p303-315.html) connect statistical allocation with GIS. [Tyche spatial](../../../foundations/tyche/spatial/) already supplies area weighting, dasymetric weights, nonnegative class regression and smooth total-preserving surfaces. The present model adds predictive distributions over integer allocations. |
| Continuous fields and support integration | For interpolating a continuous measurement, [air-quality monitoring](../../air-quality/monitoring.md) implements universal kriging. Recent work on [coherent disaggregation](https://doi.org/10.1002/env.70078) links spatially misaligned observations to a continuous-domain Bayesian model. |
| Spatial dependence | A [hierarchical Poisson disaggregation model](https://doi.org/10.1016/j.apgeog.2024.103333) studies land cover and autocorrelation at multiple levels. Consider spatial random effects if contiguous residuals persist on held-out areas. |
| Other outcomes and rich features | [Congdon's 2026 study](https://doi.org/10.1007/s10109-026-00495-6) extends cross-scale inference to multiple indicators. The October 2026 [Puffin preprint](https://arxiv.org/abs/2610.11914) studies probabilistic learning from aggregate likelihoods followed by conditioning on known totals. The additive class model here permits a direct audit of individual exposures. |

## Build and verify

From the repository root with the foundations initialized, run

```sh
out=build/earth-next/areal
mkdir -p "$out/tmp"
export TMPDIR="$PWD/$out/tmp"
cmake -S domains/geography/disaggregation -B "$out/gcc" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_geography_disaggregation
ctest --test-dir "$out/gcc" --output-on-failure -R '^check_geography_disaggregation$'
```

The [offline suite](tests/check_disaggregation.cpp) enumerates exact probabilities, regroups small partitions, compares fractional grid intersections with conservative overlay, checks every simulated margin and compares predictive covariance with 45,000 random realizations. A separate posterior reference uses 240 by 240 Gauss–Hermite integration of SciPy negative-binomial probabilities under log-normal priors. The [Melbourne study](melbourne.md) adds a public geographic holdout and independent importance sampling.
