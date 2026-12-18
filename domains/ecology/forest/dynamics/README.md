# Forest dynamics and carbon budgets

A repeat inventory can show fewer live trees even when surviving trees grew rapidly. Which stems died, what carbon did they contain when they died, and how much still remains as dead wood? These four C++20 interfaces connect that question to measurements, uncertainty and management scenarios.

Link `ecology::forest_dynamics`. The headers use `ecology::forest::dynamics` and the existing [forest allometry schemes](../include/ecology/forest/allometry.hpp). All input values are supplied by the caller. The [Rhode Island application](#rhode-island-application) tests the census estimators on actual revisits. The dynamic stand examples use synthetic rates.

| Header | Entry points | Use |
|---|---|---|
| [census.hpp](include/ecology/forest/census.hpp) | `fit_risks`, `fit_growth`, `fit_panel` | Interval-censored losses, repeated diameter estimates and joint uncertainty across plots |
| [deadwood.hpp](include/ecology/forest/deadwood.hpp) | `rate_from_half_life`, `decompose` | Initial carbon pools, snag fall, biological decay and oxidation of retired products |
| [stand.hpp](include/ecology/forest/stand.hpp) | `stock`, `cutting_fractions`, `advance` | Competition, growth, memory of drought, continuous mortality, thinning, fire and ingrowth |
| [resilience.hpp](include/ecology/forest/resilience.hpp) | `compare_schedules` | Compare interventions under matched forcing paths, including threshold crossings and the lower tail of the paired carbon difference |

## One remeasurement period

This example asks how much carbon remains after 6.5 years of growth and mortality followed by thinning, fire and entry. Each cohort represents a number of stems per hectare. Diameter at breast height (DBH) is in cm, basal area in m²/ha and carbon stocks and cumulative fluxes in kg C/ha. A model year is the unit for all rates.

```cpp
#include <ecology/forest/stand.hpp>
#include <cmath>
#include <iostream>

int main() {
  namespace f = ecology::forest;
  using namespace f::dynamics;
  Model m;
  m.memory_years = 3;
  m.decay = {.03, .08, .07, .13, .02, .34, 2};
  m.allometry.carbon_fraction = .47;
  f::Group g;
  g.aboveground = f::Power{std::log(.11), 2.35};
  g.roots = f::Ratio{std::log(.21), .9};
  g.d_min = 10;
  g.d_max = 80;
  m.allometry.fallback = m.allometry.add(g);

  Traits v{.9, 65, .012, .007, .021, .2, .0002, .0004, .018, .7, 1.4};
  Stand a{{{{}, 500, 16, v}, {{}, 100, 32, v}},
          {500, 750, 350, 1100, 400}, .15};
  Period p{6.5, .8, 3.7, Thinning{13, Order::smallest_first, .4, .2, .15},
           {.22, .3, .2, .4}, {{{}, 55, 5, {}}}};
  auto r = advance(m, a, p);
  std::cout << r.closing.total() << ' ' << r.closing.outside_range
            << ' ' << r.residual() << '\n';
}
```

The trees add **12,613.43** kg C/ha through growth, including growth before death. Natural deaths transfer **7,954.83** to detritus. A transfer into detritus stays within the accounting boundary. In contrast, decomposition releases **2,332.21** over this period. Fuel use releases **1,777.66**, fire releases **5,392.67** and product retirement releases **490.21**. Entry adds **156.26**. Closing carbon is **48,873.75**, including products. The 55 new stems/ha fall below the illustrative equation's support and are counted separately. The residual should be close to zero.

Feed `r.end` to the next `advance`. A production analysis needs locally supported allometry, growth and mortality relationships, an explicit policy on extrapolation and independent validation by place and time. `Stock::fallback` and `outside_range` count stems/ha and may overlap. Divide kg C/ha by 1,000 for Mg C/ha.

## From measurements to vital rates

Use [forest analysis](../analysis/) for tagged-stem reconciliation, measured net change and design-based inventory totals. Form one `RiskInterval` for each stem alive at the **start** of a known gap. Classify the endpoint as survived, died, removed or unknown. An unknown endpoint does not identify a loss time or a survival time. Its exclusion is counted and can bias results if missingness depends on outcome.

For competing constant hazards $h_d,h_r$ and $h=h_d+h_r$, the probabilities over $t$ years are

$$
P(S)=e^{-ht},\qquad P(j)=(1-e^{-ht})h_j/h.
$$

Fit the cause shares using observed losses. If $E$ is the sum of survivor durations, the total hazard solves

$$
\sum_{i\text{ lost}}\frac{h t_i}{\exp(h t_i)-1} = h E.
$$

The left side decreases from the number of losses, so division by $E$ gives an upper bracket. At equal gaps the answer is $-\log(n_S/n)/t$. With no losses the estimate is zero. With no survivor exposure there is no identifiable finite maximum. Observed-information standard errors assume independent, homogeneous intervals and are left undefined at the relevant boundaries. The estimated removal hazard describes historical exposure. Adding it to natural mortality and also applying the historical cuts would count those losses twice. [Lewis et al.](https://besjournals.onlinelibrary.wiley.com/doi/full/10.1111/j.0022-0477.2004.00923.x) discuss how varying intervals and heterogeneous risks affect forest turnover estimates.

For each surviving stem, supply two or more increasing visit times, diameters and measurement standard deviations. The diameter process has constant drift $g$ and independent Gaussian increments with variance $q\Delta t$. Independent visit errors with variances $v_i$ give the observed differences covariance

$$
V_{ii}=q\Delta t_i+v_i+v_{i+1},\qquad V_{i,i+1}=-v_{i+1}.
$$

The shared reading has opposite signs in consecutive differences. `fit_growth` whitens with a tridiagonal LDLᵀ recursion in linear time, keeps negative changes and reports the generalized least-squares drift, conditional SE, increment log likelihood and residual chi-square. The variance inputs are assumptions. Estimate them separately, for example with replicate measurements. Shared tape biases, systematic changes in measurement height, persistent individual slopes or informative death can invalidate this working model. More extensive [diameter tape and increment core models](https://www.srs.fs.usda.gov/pubs/ja/2014/ja_2014_schliep_001.pdf) combine additional observations.

`fit_panel` omits one entire `PanelPlot` at a time, refits both estimators and reports the joint covariance in the order death hazard, removal hazard, drift. For $m$ exchangeable independent plots this uses $(m-1)/m$ times the sum of centered outer products of the deletion estimates. Full and deletion fits must all be identifiable. Supply at least one known risk outcome per included plot. The jackknife costs $O(mn)$ for $n$ observations and fixed numerical precision. It captures within-plot dependence for this working sample. National inventory inference also needs the survey design, nonresponse and expansion weights.

## What happens during a period

1. **Calculate competition.** Opening basal area is $B=\sum N_i\pi(D_i/200)^2$. For cohort $i$, $L_i$ sums basal area strictly larger than $D_i$. Tied sizes never shade one another through $L_i$ but still contribute to $B$. A descending sort gives all $L_i$ in $O(n\log n)$. This is distance-independent competition, consistent with the distinction between total and larger-tree basal area in a [long-term western Canadian study](https://pmc.ncbi.nlm.nih.gov/articles/PMC4386399/).
2. **Update drought memory.** The dimensionless forcing $u$ and legacy $z$ are in $[0,1]$. For fixed forcing, $z(t)=u+(z_0-u)e^{-t/\tau}$. Feed the exact interval mean $\bar z$ into the rate laws. Zero memory time means instantaneous response. The lag is a scenario choice motivated by [observed drought legacies](https://research.fs.usda.gov/treesearch/48848). It does not establish a site-specific recovery time.
3. **Grow and lose stems continuously.** Hold opening competition and mean stress fixed. The potential speed is $s=g_0\exp(-a B-b L-c\bar z)$ in cm/year, and natural mortality is $h=h_0+d B+e L+f\bar z$ per year. These coefficients correspond to the six `growth_*` and `death_*` terms. Without an asymptote $D(t)=D_0+st$. With asymptote $K$, $D(t)=D_0+(K-D_0)_+(1-e^{-st/K})$. Survivors number $N_0 e^{-ht}$. This deterministic projection permits fractional stems. The constant-drift estimate above is a descriptive baseline, and estimating the competition and stress coefficients requires covariate data.
4. **Route carbon at attained sizes.** At time $t$ the death flow $hN_0e^{-ht}$ carries the carbon of a tree of diameter $D(t)$. `standing` sends a fraction of aboveground carbon to snags and the rest to downwood. Roots enter the dead-root pool. For an ending time $T$, each input receives exactly $T-t$ years of subsequent decay. Adaptive Gauss–Kronrod quadrature integrates these impulse responses and growth before death separately. A fixed diameter cap splits the integral at the crossing. The allometry must supply positive aboveground biomass with a positive power and nondecreasing root mass over the projected diameter range. Omitting a root equation omits that pool from live stocks.
5. **Thin, burn, add entrants.** Cut to the requested residual basal area in ascending, descending or proportional order. At the marginal diameter split the cut proportionally across ties. Fractions of cut aboveground carbon enter durable products, short-lived products and immediate fuel use. The balance stays as slash and the roots remain onsite. Fire first consumes the specified fractions of existing snags and downwood, including slash. A live tree with susceptibility $w$ dies with probability $1-(1-\text{severity})^w$, with zero kill at $w=0$. Burn the specified fraction of newly killed aboveground material once, leave its remainder standing and retain dead roots. Add `ingrowth` last as a boundary input. Entry includes carbon already acquired below the measurement threshold or outside the unit.

The continuous solution is conditional on the frozen coefficients. Subdivide periods to test convergence as competition changes, preserving the actual intervention dates. Periods spanning over 100 natural mortality, active diameter relaxation or biological pool time constants are refused to keep endpoint pulses resolvable. A missed quadrature tolerance raises an exception. No spatial spread, fuel-dependent fire probability or atmospheric feedback is inferred. The [US Forest Service Fire and Fuels Extension](https://www.fs.usda.gov/fmsc/ftp/fvs/docs/gtr/FFEguide.pdf) describes the extra processes in a fire-behavior simulator.

## Pool equations and boundary

`Pools` holds standing dead wood, downwood, dead roots, durable products and short-lived products in that order. `Decay` holds the snag decay, snag fall, downwood decay, root decay and two product oxidation rates per year, followed by Q₁₀. Multiply the three biological decay rates by $Q_{10}^{\Delta T/10}$. Keep physical fall and product retirement rates unchanged. A product half-life $H$ gives $\log(2)/H$, as in [IPCC harvested wood product methods](https://www.ipcc-nggip.iges.or.jp/public/2019rf/pdf/4_Volume4/19R_V4_Ch12_HarvestedWoodProducts.pdf).

A standing impulse $S_0$ has exit rate $a=k_s+f$, where $f$ is the fall rate. It contributes $S_0 f(e^{-at}-e^{-bt})/(b-a)$ to downwood with decay rate $b$. At equal rates this becomes $S_0 f t e^{-at}$. The implementation evaluates this divided difference with `expm1` even near coincident rates. Gross fall is tracked separately from the fraction remaining in downwood.

For each period the audited identity is

$$
C_{\rm open}+\text{increment}+\text{ingrowth}
=C_{\rm close}+\text{respiration}+\text{product oxidation}+\text{fuel}+\text{wildfire}.
$$

`total()` includes products, while `onsite()` excludes them. Stocks cover only the declared live biomass, three detrital compartments and two product classes. Growth is modeled biomass accumulation. The budget excludes foliage turnover beyond that embedded in allometry, mineral soil, decomposition into persistent soil pools, landfills, trade, substitution and fossil emissions. Use [soil models](../../soils/) for explicit soil cycling and redirect inputs before combining accounts. A [2026 evaluation of CBM-CFS3](https://esajournals.onlinelibrary.wiley.com/doi/10.1002/eap.70307) illustrates why moisture, mineral soils and local validation matter. This simplified ledger cannot support full greenhouse-gas reporting.

## Paired management scenarios

`compare_schedules` applies two fixed thinning schedules to every supplied `Path`. Each path declares positive weight and common observation dates. Use an empty schedule for no intervention. Otherwise provide one optional cut per period, leaving `Period::thin` empty in the paths. Forcing, including fire severity and entry, is identical within each comparison. Weights are normalized. The output separates mean live carbon, onsite carbon, retained products and releases.

`first_below` and `first_return` are endpoint times starting after the opening measurement. A missing return after breach is right-censored. `breach`, `return_observed` and `below_at_end` are unconditional masses. A stand may return and then fall below again. The lower-tail mean takes the worst specified fraction of **paired terminal changes**, including partial weight at its boundary.

In the [two-path check](tests/check_resilience.cpp), taking 50 kg C/ha into products leaves 25 after two years. Compared with no cut, terminal total carbon changes by −25 without fire and +25 under complete combustion. Illustrative weights of 1 and 3 yield a mean change of +12.5 but a worst-40% mean of −6.25. Probabilities are deliberately artificial. [A 2025 thinning meta-analysis](https://www.sciencedirect.com/science/article/pii/S0378112725002968) distinguishes disturbance types and response metrics, and [2026 European disturbance research](https://www.nature.com/articles/s41561-026-02032-y) motivates tracking biomass loss as well as affected area. Local projections should vary hazard frequency, response, treatment and product fate separately.

## Rhode Island application

The [US Forest Service FIA DataMart](https://research.fs.usda.gov/products/dataandtools/fia-datamart) publishes a plot visit table and a linked tree table. The optional [reader and reference calculation](examples/rhode_island.py) streams the zipped CSVs without extracting them. It supplies paired records to the [C++ estimator](examples/rhode_island.cpp). No archives, tree records or plot coordinates are part of this module.

- Select Rhode Island plot revisits in inventory years 2022–2025. Use `PREV_PLT_CN` to select opening live stems with DBH measurement type `DIAHTCD = 1` and opening diameter at least 5 inches. Link the closing record by `PREV_TRE_CN` on the corresponding revisited plot. Preserve identifiers as strings. Elapsed years come from `PLOT.REMPER`, distinct from differences in inventory year labels. See the [FIA plot and tree table guide](https://research.fs.usda.gov/sites/default/files/2025-08/wo-v9-4_Aug2025_UG_FIADB_database_description_NFI.pdf).
- Use `STATUSCD = 1` for survival. The removal category includes status 3 and dead trees coded `AGENTCD = 80`. This code covers silvicultural or land-clearing activity and may include trees left onsite. Other status 2 losses include uncertain causes. Neither category measures wood volume removed. Treat status 0 and absent links as unresolved. See the [cause code definitions](https://research.fs.usda.gov/sites/default/files/2024-05/wo-v9-2_apr2024_ug_fiadb_database_description_nfi.pdf#page=172).
- For growth, require two surviving DBH readings with `DIACHECK = 0` at both dates. Multiply inches by 2.54. Keep decreases. Assume measurement SD 0.20 cm and process variance 0.05 cm²/year for the weighting exercise. These are illustrative, independent of the FIA protocol.
- Fit 2022–24 and withhold the entire 2025 revisit group. This compares different panels by inventory year. The underlying growth intervals overlap in calendar time. Each linked stem contributes equally to the risk likelihood. No survey expansion, calibration or adjustment for informative nonresponse is attempted.

| Quantity | 2022–24 fit | 2025 observed | 2025 predicted |
|---|---:|---:|---:|
| Plots with known outcomes | 50 | 19 | |
| Known / unresolved | 1,184 / 41 | 372 / 40 | |
| Gap in years among known outcomes | 6.1–7.8 | 6.0–7.5 | |
| Survivors | 972 | 312 | 306.98 |
| Other deaths | 171 | 58 | 52.45 |
| Silvicultural, clearing or removal | 41 | 2 | 12.58 |
| Eligible DBH pairs / decreases | 949 / 9 | 299 / 2 | |
| Mean diameter change per observed gap, cm | 1.718 | 1.873 | 1.675 |

The fitted annual hazards are **0.02375** for other losses and **0.00569** for the management category. Their plot-deletion SEs are **0.00336** and **0.00327**. Conditional diameter drift is **0.2563 cm/year** with plot-deletion SE **0.0158**. Held-out diameter-change RMSE is **1.484 cm**. The management-loss prediction exceeds the observed count by more than a factor of six. This is a material calibration failure despite the smaller relative discrepancy in aggregate survival. Management practices, sampling, composition and the 40 unresolved outcomes warrant review before extrapolation. The example evaluates stem-level fits only. It supplies no statewide totals or validation of the hypothetical disturbance model.

## Reproduction and checks

From the repository root, with the ecology foundations available, run

```sh
b=build/ecology
cmake -S domains/ecology -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2 --target check_ecology_forest_census check_ecology_forest_deadwood check_ecology_forest_stand check_ecology_forest_resilience
ctest --test-dir "$b" -R '^check_ecology_forest_(census|deadwood|stand|resilience)$' --output-on-failure
python3 domains/ecology/forest/dynamics/tests/reference.py
```

The 250 checks require no datasets. They include a full augmented matrix exponential for deadwood and cumulative transfers, coincident-rate and zero-rate limits, exact common-gap risk estimates, size ties, time rescaling, recurrence tests through repeated disturbances and an independent numerical solution of the cohort and carbon equations. The optional [Python cross-check](tests/reference.py) uses NumPy and SciPy to reproduce the synthetic benchmarks with unrestricted likelihood maximization, dense covariance matrices and DOP853 integration.

The optional public-data comparison also needs NumPy and SciPy. Store both downloaded files inside the ignored build directory. The script compares fitted rates, joint deletion SEs and held-out predictions with independently optimized Python estimates.

```sh
b=build/ecology
cmake --build "$b" --target example_ecology_rhode_island
base=https://apps.fs.usda.gov/fia/datamart/CSV
curl -fL "$base/RI_TREE.zip" -o "$b/RI_TREE.zip"
curl -fL "$base/RI_PLOT.zip" -o "$b/RI_PLOT.zip"
python3 domains/ecology/forest/dynamics/examples/rhode_island.py \
  "$b/RI_TREE.zip" "$b/RI_PLOT.zip" "$b/forest/dynamics/example_ecology_rhode_island"
```

DataMart updates can change the sample. The script prints SHA-256 digests. The results above used these snapshots.

| Archive | SHA-256 |
|---|---|
| [RI_TREE.zip](https://apps.fs.usda.gov/fia/datamart/CSV/RI_TREE.zip) | `766c2362768de20e41b605fabe1cf3a29f0d338cd1ef0cc7fb10b8f535cc1a0d` |
| [RI_PLOT.zip](https://apps.fs.usda.gov/fia/datamart/CSV/RI_PLOT.zip) | `00c67a41a24b520c2f89bb4463f13587bef4070e3b55e959145a8ff3ed0ba305` |
