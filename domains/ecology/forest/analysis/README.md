# Repeated forest inventories and airborne lidar

How much live biomass changed in a region, how certain is the estimate and how much did a canopy map help? These questions involve three different units. An identified **stem** contributes stock on a permanent plot. A laser **pulse** can produce multiple echoes. A **plot** is a sampling unit. Even thousands of stems and echoes on one plot still provide one observation for the regional sampling variance.

Link `ecology::forest_analysis` (C++20). The headers below are in `<ecology/forest/>`, in namespace `ecology::forest`.

| Header | Entry point | Quantity |
| --- | --- | --- |
| [remeasurement.hpp](include/ecology/forest/remeasurement.hpp) | `remeasure` | Paired live stem stocks and components, by fixed plot |
| [lidar.hpp](include/ecology/forest/lidar.hpp) | `lidar_metrics`, `lidar_exposure` | First returns, vertical echo profile, gridded cover and exposure bounds |
| [calibration.hpp](include/ecology/forest/calibration.hpp) | `lidar_predictors`, `BiomassModel`, `leave_block_out` | Positive biomass density in Mg dry matter per ha and transfer diagnostics |
| [estimation.hpp](include/ecology/forest/estimation.hpp) | `stratified_inventory`, `small_area_inventory`, `allocate_plots` | Design estimates, area-level predictions and allocation for the next survey |

## Worked example from echoes to a regional estimate

[The synthetic fixture](examples/biomass.hpp) has 16 calibration plots in four field blocks and a separate region of four plots. Each 0.25 ha tile has four single returns per 10 m cell. Flat canopies make the height percentile reproducible. These values exercise the calculations without implying a transferable equation.

The following translation unit can be compiled in this directory with the interface target. For a real application, reserve the evaluation region before fitting or choosing predictors. Freeze the full prediction map before drawing a probability sample to estimate regional stock.

```cpp
#include "examples/biomass.hpp"
#include <ecology/forest/estimation.hpp>
#include <array>
#include <iostream>
#include <vector>

int main() {
  using namespace ecology::forest;
  auto training = forest_example::calibration();
  auto target = forest_example::external();
  CoverageRule support{100, 1.0};
  BiomassModel model(training, support);
  auto cv = leave_block_out(training, support);
  std::cout << model.smear() << ' ' << cv.pooled.rmse << '\n';

  std::vector<double> map;
  double mean = 0;
  for (const auto& row : target) {
    map.push_back(model.predict(row.canopy).mean);
    mean += map.back() / target.size();
  }
  std::array frame{InventoryStratum{1, 1, target.size(), DensityPair::single(mean)}};
  std::vector<InventoryPlot> field;
  for (int i : {0, 2}) { // one possible simple random draw of two plots
    field.push_back({target[i].id, 1, DensityPair::single(target[i].aboveground_Mg_ha),
                     DensityPair::single(map[i])});
  }
  auto v = stratified_inventory(frame, field, .25).overall;
  std::cout << v.direct.closing.total << ' ' << v.assisted->closing.total
            << ' ' << v.assisted->closing.se_total << '\n';

  // A separate check uses all four known synthetic labels after estimation.
  auto external = model.validate(target);
  std::cout << external.pooled.rmse << ' ' << external.pooled.outside_range << '\n';
}
```

* The fitted smearing factor is **1.01579**. Holding out one calibration block at a time yields 19.51 Mg/ha root mean square error (RMSE). The four external labels give an RMSE of 12.38 Mg/ha. Two plots extend beyond the training ranges.
* The four predicted densities average 56.474 Mg/ha. The sampled errors (field minus map) are −0.813 and +24.551 Mg/ha. Adding their average yields **68.343 Mg** on the one-hectare region, with estimated sampling standard error **8.968 Mg**. Direct expansion of the same field observations gives 103 Mg. The known full stock is 62.25 Mg. A different sample changes both estimates.
* `DensityPair::single(v)` repeats one measurement for the single-date interface. Use only the level in that case. With pairs of actual observations, `change` is the closing stock minus the opening stock over the common interval.

## Stem accounting

Supply two complete collections of `TaggedTree` on the same physical plot with the same diameter limit. Measure diameter at breast height (DBH) in cm. Reconcile changed tags, taxa, plot boundaries and measurement protocols first. Only include live, eligible stems. Use an empty collection for a confirmed empty plot. Missing visits require separate handling.

[Existing forest allometry](../include/ecology/forest/allometry.hpp) assigns the same declared scheme at both visits. Basal area in m² is π(DBH/200)². The output counts fallback matches, records outside equation ranges and records lacking a root model across the two visits. The scheme contributes zero root mass where it has no root model. In that case the resulting carbon stock leaves out the unmodelled roots. An absent aboveground model stops the calculation. Respect the source equation's taxonomic, geographic and growth-form domain. The [urban inventory](../include/ecology/forest/inventory.hpp) also accepts an increment from age. Remeasurement measures survivor increments directly, including negative observations flagged for review.

For each measured stock, the exact endpoint identity is

```text
closing − opening
 = survivor growth + ingrowth + planted + other entries
   − deaths − removals − below-limit exits − other exits.
```

An entry is valued at closing size and an exit at opening size. Label one-sided tags with a field-confirmed `Event`. Unlabelled disappearances go to `other_exits`. Death fraction bounds count confirmed deaths alone, then deaths plus unresolved exits, over opening stems. These are interval classification bounds. They assume stable IDs and complete censuses. With no opening stems those fractions are undefined. Annualized net stock change divides by area and years. Deadwood, harvested products, growth before death, and stems both entering and leaving between visits need other observations. See [USDA FIA on midpoint change components](https://research.fs.usda.gov/download/treesearch/37249.pdf#page=4) and [Lewis et al. on census intervals](https://besjournals.onlinelibrary.wiley.com/doi/full/10.1111/j.0022-0477.2004.00923.x).

[One test plot](tests/check_remeasurement.cpp) uses deliberately simple equations, aboveground mass D² kg, roots 25% of that and carbon 40% of the combined dry mass. Six stems become five, with two matches. The aboveground stock falls from 1,794 to 706 kg while the two survivors add 57 kg. The live carbon change on 0.25 ha over four years is −544 kg C per ha per year. For a regional survey use the plot's `opening.aboveground_kg` and `closing.aboveground_kg` divided by `1000 * area_ha` as the field density pair in Mg/ha.

## Lidar observables and spatial gaps

Supply quality-controlled discrete echoes, each with a unique pulse key shared by all echoes of that pulse, a one-based return order, expected count and a terrain elevation in the same vertical datum. Reconcile flight lines, remove buildings and other nonvegetation confounders and select complete pulses upstream. Retain ground echoes in the denominator. There is no LAS reader or ground classifier here.

* The first echo locates a pulse on the existing [forest grid](../include/ecology/forest/canopy.hpp), lower edge inclusive and upper edge exclusive. Subtract local terrain at **each** echo. Below-terrain records are counted. Heights must strictly exceed the threshold to contribute canopy returns.
* `first_cover` pools first echoes above threshold over all observed pulses. `all_cover` counts canopy echoes over all echoes. Multiple returns make these different proxies. Neither guarantees a direct area measurement. Compare [Hopkinson and Chasmer's cover models](https://www.sciencedirect.com/science/article/pii/S0034425708003106). Acquisition geometry, sensor, season and canopy penetration matter.
* Quantiles interpolate sorted canopy heights linearly at (n−1)p. Mean and population SD, Shannon entropy in nats over caller-defined vertical layers, and its exponential describe the **observed echo distribution**. Each internal boundary belongs to the higher layer. Keep the scale, cutoff and boundaries fixed for comparisons. [Atkins et al. discuss the dependence of structural metrics on scale](https://besjournals.onlinelibrary.wiley.com/doi/10.1111/2041-210X.14040).
* The raster stores the first-return ratio and highest canopy echo in each observed cell. An observed open cell has zero canopy height. Unobserved cells remain NaN. `lidar_exposure` calls `canopy_exposure` on observed support, reports excluded weight, and fills gaps with the two extreme covers to bound the full mean and the share strictly below each threshold. No sampling or sensor uncertainty is included. In [the 2 × 2 example](tests/check_lidar.cpp) first cover is 0.60, all-return cover 0.50 and the population-weighted observed mean 0.375. Twenty percent of population weight lacks pulses, giving full mean bounds [0.30, 0.50].

## From canopy structure to biomass

The [USDA lidar guide](https://www.fs.usda.gov/pnw/pubs/pnw_gtr642.pdf#page=123) reviews plot-level canopy predictors. [A Brazilian Atlantic Forest application](https://research.fs.usda.gov/download/treesearch/56519.pdf#page=4) illustrates the use of high canopy quantiles. Here the two-predictor model is a transparent example. Its coefficients must be estimated for the local setting.

Tyche's [pivoted QR regression](../../../../foundations/tyche/regression/include/tyche/regression/linear.hpp) fits log biomass density to an intercept, log canopy height p95 in m and log first cover. Both predictors and the training response must be positive. For open land use a separate treatment of structural zeros. Retain zero field outcomes in the regional probability sample. Require equal plot dimensions, cell size and height cutoff, plus the declared minimum pulse count and observed cell fraction. Independently verify registration, collection dates and forest type.

The exponential of the fitted log value estimates a geometric centre. To target an arithmetic mean the method multiplies by the training mean of exp(log residual), [Duan's smearing estimate](https://www.tandfonline.com/doi/abs/10.1080/01621459.1983.10478017). A common factor assumes that this residual moment is stable across predictors and target sites. Examine that assumption on the original scale, especially across low- and high-biomass plots. `predict` returns both values, regression leverage and a flag for a marginal range violation. A point inside the marginal ranges can still be far from the joint training distribution.

`validate` rejects calibration IDs and blocks. `leave_block_out` refits the entire model and retransformation per omitted block. Both report plot-weighted pooled and within-block errors, with bias defined as prediction minus field. Block labels alone cannot ensure separation in space or time. Assign them for the intended transfer distance and control any tuning outside the test blocks. [Ploton et al. illustrate spatial transfer failures](https://www.nature.com/articles/s41467-020-18321-y). [Wadoux et al. explain why block validation cannot replace probability-based map assessment](https://www.sciencedirect.com/science/article/pii/S0304380021002489).

## Probability survey and small areas

1. Define a finite population of equal-area nonoverlapping plot units and a fixed partition into strata, each wholly inside one reporting region. Independently draw simple random samples without replacement in each stratum. Keep the same units and common dates for change. Plot IDs must be unique across the frame. Require two sampled plots per stratum, except a singleton census. An administrative street-tree register alone does not imply this design. Clusters, moving panels, nonresponse and systematic designs require a different treatment.
2. For the direct estimator use field density y. For a fixed external map, supply each stratum's full map mean and the map prediction x on each sampled plot. The corrected stratum mean is the map mean plus the sampled mean of y−x. Residuals determine sampling uncertainty even when the map itself is biased. If constructing the map from this survey, the fixed-map result need no longer apply. See [this review of forest remote sensing](https://academic.oup.com/forestry/article/97/1/11/7159227) and [research on model overfit](https://academic.oup.com/forestry/article/98/4/507/7862683).
3. For N units and n sampled plots in a stratum, the variance contribution for a total is a² N(N−n)s²/n, with a in ha and s² the usual sample variance of field densities or residuals. Sum across independent strata and divide by squared total area for a mean. For paired change compute s² on the within-plot differences. The returned covariance also permits checking the variance identity. Direct and assisted results include standard errors by stratum, region and overall. They condition on measured plots, allometry and the fixed map. They exclude measurement, model parameter and classification uncertainty.
4. For a second, model-based view of regional densities, `small_area_inventory` feeds independent direct region estimates into [Peira's Fay–Herriot model](../../../../foundations/peira/small_areas/include/peira/small_areas/fay_herriot.hpp). Supply region-level auxiliary vectors by ID or use an intercept. The result preserves region IDs, shrinkage, residuals, convergence and approximate mean squared errors. Check full rank, convergence, boundary fits and residuals before use. Plug-in sampling variances are treated as known positive values. Sparse regions make that assumption especially fragile. Zero variances, unsampled areas and cross-region dependence need other methods. See the [forest small-area review](https://www.frontiersin.org/journals/forests-and-global-change/articles/10.3389/ffgc.2022.813569/full) and [recent multivariate extensions](https://academic.oup.com/forestry/article/98/4/605/7919161).
5. For a future equal-cost survey, `allocate_plots` takes pilot SDs of the **intended** outcome or residual. Start at the stratum minima, two unless a singleton census. Each next plot goes to the largest available NS/√(n(n+1)), with deterministic input-order ties. These decreasing priorities rank the marginal variance reductions exactly, subject to integer bounds. [Wright gives the constrained allocation method](https://www.census.gov/library/working-papers/2014/adrm/rrs2014-07.html). The budget counts plots. An inaccurate pilot changes efficiency, as do unequal costs.

[The independent numerical reference](tests/reference.py) enumerates all 60 possible samples of two of four and three of five plots. The corrected closing total has sampling variance **1.542** against **102.25** for direct expansion. Yet the corrected change has variance **2.1875** against **1.75**. Evaluate any map against the intended estimand. A useful stock map can degrade change estimates.

## Reproduction

From the repository root with a C++20 compiler, CMake and Ninja installed, run the following. The Python check uses NumPy and is optional. All inputs are small synthetic fixtures.

```sh
cmake -S domains/ecology -B build/forest -G Ninja -DECOLOGY_CHECKS=ON
cmake --build build/forest --target check_ecology_forest_remeasurement check_ecology_forest_lidar check_ecology_forest_estimation check_ecology_forest_calibration
ctest --test-dir build/forest -R '^check_ecology_forest_' --output-on-failure
python3 domains/ecology/forest/analysis/tests/reference.py
```
