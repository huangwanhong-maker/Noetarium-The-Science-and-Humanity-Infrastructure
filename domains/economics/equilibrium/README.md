# Trade, production and environmental pressure under disruption

How much does damage to one supply route affect purchasing power elsewhere? What happens to direct emissions when production moves? A shipment can get more expensive because more output is lost in transit, or because the importer collects a duty. These can have identical price effects and different income effects.

`economics::equilibrium` models these questions with a static, competitive Armington economy. Households and firms substitute among origins within each sector. Wages, intermediate prices, trade patterns and duty receipts adjust together. Results are **conditional on the specified shocks, elasticities and closure**. Estimating those inputs is a separate task.

Link the C++20 target `economics::equilibrium`. All functions use the namespace of the same name.

| Task | Header | Main functions |
|---|---|---|
| Reconcile purchases, factor income, duties and transfers | [benchmark.hpp](include/economics/equilibrium/benchmark.hpp) | `calibrate`, `from_input_output`, `unchanged` |
| Solve a scenario or find a first-order response | [counterfactual.hpp](include/economics/equilibrium/counterfactual.hpp) | `simulate`, `local_response` |
| Compare all routes for a chosen region or contrast | [exposure.hpp](include/economics/equilibrium/exposure.hpp) | `exposure` |
| Attribute the physical change to four factors | [pressure.hpp](include/economics/equilibrium/pressure.hpp) | `pressure` |

## Worked example · An energy supply disruption

In [this two-region example](examples/routes.hpp), factories in both regions buy energy and manufactures. Energy productivity falls by 7% in region 0. Delivering energy from there to region 1 requires 20% more production per delivered unit. Region 1 reduces the duty on that flow from 4% to 1% and its workforce falls by 2%. These are hypothetical inputs.

To run the following program, place it beside this README or add the `equilibrium` directory to the example's include path.

```cpp
#include "examples/routes.hpp"
#include <economics/equilibrium/exposure.hpp>
#include <economics/equilibrium/pressure.hpp>
#include <iostream>
#include <iomanip>

int main() {
  using namespace economics::equilibrium;
  const auto b = routes_example::economy();
  const auto shock = routes_example::disruption(b);
  const auto x = simulate(b, shock);
  const auto d = local_response(b, shock);
  const auto a = exposure(b, {0, 1});
  const auto use = Rectangular::from_rows({{60, 10}, {50, 20}});
  const auto technique = Rectangular::from_rows({{.8, 1}, {1, 1.1}});
  const auto p = pressure(b, x.output_hat, use, technique);
  std::cout << std::fixed << std::setprecision(6);
  for (std::size_t i = 0; i < b.regions(); ++i)
    std::cout << x.real_consumption_hat[i] << ' '
              << std::log(x.real_consumption_hat[i]) << ' '
              << d.real_consumption[i] << '\n';
  std::cout << a.transport[0](0, 1) << '\n'
            << p.baseline << ' ' << p.scenario << '\n';
}
```

The output is

```text
0.953023 -0.048116 -0.051091
0.983514 -0.016624 -0.025444
-0.111274
140.000000 124.911499
```

The first two rows give the consumption ratio per worker, its logarithm and its first-order approximation. Consumption falls by about 4.70% and 1.65% respectively. The approximation overstates the decline in region 1. With all other shocks held at zero, a **small** 1% rise in the cost of that one energy route would lower consumption there by roughly 0.11%. The actual 20% change and interacting shocks call for the full solution.

Suppose direct emissions are measured in kilotonnes, with initial amounts 60 and 10 in region 0 and 50 and 20 in region 1. Emissions per unit of real output fall by 20% in region 0 energy and rise by 10% in region 1 manufacturing. The model gives a global decline of 15.089 kilotonnes.

| Contribution | Kilotonnes |
|---|---:|
| Scale of constant-price gross production | −4.481 |
| Shares of production by region | −0.122 |
| Sector mix within each region | −1.406 |
| Emissions intensity of production | −9.080 |

This example assigns no cost or productivity effect to changing emissions intensity. Include any such effects in the economic scenario separately.

## Constructing a benchmark

Use one monetary unit and accounting period throughout. `Benchmark` is an aggregate with the following fields in order.

| Field | Indexing | Meaning |
|---|---|---|
| `purchases` | `[s](i,j)` | Purchaser value of all final and intermediate demand for sector s from origin i in destination j. **Include domestic sales** and duties. |
| `tariff` | `[s](i,j)` | Import duty rate on the price before duty. Use 0.10 for 10% and zero on domestic sales. |
| `inputs` | `[i](h,s)` | Input h's share of sector s's production cost in i. Each column sums to less than one. Labour receives the rest. |
| `elasticity` | `[s]` | Positive trade elasticity θ, equal to the elasticity of substitution across origins minus one. |

Matrices are row major. All fields are nonnegative and finite. Sales and purchases of each sector in each region must be positive. An individual bilateral flow may be zero, in which case its route remains absent. Missing observations need separate handling. The export matrices in [partner statistics](../trade/include/economics/trade/partners.hpp) deliberately omit domestic sales. They need domestic transactions and comparable coverage before use here. The distance coefficient from [PPML gravity](../trade/include/economics/trade/gravity.hpp) combines several channels and cannot generally substitute for θ.

Write $F_{ijs}$ for purchaser payments, $t_{ijs}$ for the duty and $M_{ijs}=F_{ijs}/(1+t_{ijs})$ for producer receipts. For each region i and sector s, `calibrate` forms

$$
X_{is}=\sum_j F_{jis},\qquad
R_{is}=\sum_j M_{ijs},\qquad
T_i=\sum_{j,s} t_{jis} M_{jis}.
$$

With input shares $\gamma_{ihs}$ and labour share $\beta_{is}=1-\sum_h\gamma_{ihs}$,

$$
H_i=\sum_s\beta_{is}R_{is},\quad
C_{ih}=X_{ih}-\sum_s\gamma_{ihs}R_{is},\quad
B_i=\sum_h C_{ih},\quad
D_i=B_i-H_i-T_i.
$$

$H$ is labour income, $C$ final demand, $B$ the household budget and $D$ a net transfer. Final spending shares $\alpha_{ih}=C_{ih}/B_i$ are fixed. Negative final demand is rejected except for roundoff up to $10^{-13} X_{ih}$. A positive budget is required. Substitution gives $D_i=\sum_{j,s}(M_{jis}-M_{ijs})$, the trade deficit at duty-exclusive prices. The transfers sum to zero for the complete system.

### Starting from a regional input–output table

`from_input_output(table, final_by_region, elasticity)` accepts a [balanced input–output table](../production/include/economics/production/input_output.hpp) with **zero tariffs**. Use sector order `region * sectors + sector` for producers and users. Rows of `final_by_region` follow the producers. Columns are purchasing regions. Row sums must reproduce the table's final demand, and intermediate input costs plus value added must reproduce output. The default balance tolerance is $10^{-9}$ of each sector's output.

The conversion preserves region-sector receipts, destination purchases and intermediate input totals by sector. It pools the sourcing shares of all buyers of an input at one destination. This assumption can hide differences between households and industrial users. Inspect `final_distance(j,h)` and `intermediate_distance[j](h,s)`. Each reports half the sum of absolute differences between that buyer's origin shares and the pooled shares. Values near one indicate poor agreement. A buyer with zero use has a diagnostic of zero by convention.

## Equilibrium in proportional changes

Start with `auto scenario = unchanged(b)`. Fields ending in `_hat` are positive ratios of new to old levels. The scenario's `tariff` field contains **new duty rates**, including on unchanged routes. An iceberg cost factor represents units shipped per unit delivered. If the factor falls, the caller must ensure the resulting level remains physically meaningful. Baseline iceberg levels are unnecessary for computing changes.

Hicks-neutral productivity $\widehat Z$, wage $\widehat w$ and sector price indices $\widehat P$ imply the producer unit cost and relative price to buyers

$$
\widehat c_{is}=\widehat w_i^{\beta_{is}}\prod_h\widehat P_{ih}^{\gamma_{ihs}}/\widehat Z_{is},
\qquad r_{ijs}=\widehat c_{is}\widehat d_{ijs}\frac{1+t'_{ijs}}{1+t_{ijs}}.
$$

At baseline expenditure shares $\pi_{ijs}=F_{ijs}/X_{js}$, constant elasticity of substitution (CES) implies

$$
\widehat P_{js}=\left(\sum_i\pi_{ijs}r_{ijs}^{-\theta_s}\right)^{-1/\theta_s},
\qquad
\pi'_{ijs}=\pi_{ijs}(r_{ijs}/\widehat P_{js})^{-\theta_s},
\qquad F'_{ijs}=\pi'_{ijs}X'_{js}.
$$

Use the new flows and duties to compute $R'$ and $T'$ as before. Labour is mobile between sectors within a region. Its supply ratio $\widehat L$ also scales the number of consumers. The remaining conditions are

$$
H'_i=H_i\widehat w_i\widehat L_i=\sum_s\beta_{is}R'_{is},
\qquad B'_i=H'_i+T'_i+mD_i,
\qquad X'_{ih}=\alpha_{ih}B'_i+\sum_s\gamma_{ihs}R'_{is}.
$$

The numeraire fixes global labour income $\sum_i H'_i=\sum_i H_i$. The default `transfer_scale` $m=1$ keeps each deficit fixed in these units. Setting $m=0$ removes all imbalances. Changing this assumption can materially alter income effects. All duties are rebated locally. The model excludes migration responses, saving, borrowing decisions, capacity rationing, capital accumulation, markups, firm entry and disruption durations. For adjustment over a specified recovery timeline, see [recovery](../recovery/).

The consumer price index is $\widehat P_i^C=\prod_h \widehat P_{ih}^{\alpha_{ih}}$. The real wage ratio is $\widehat w_i/\widehat P_i^C$. Real consumption per consumer changes by $(B'_i/B_i)/(\widehat L_i\widehat P_i^C)$. They can diverge when duties or transfers matter. Gross real output changes by $(R'_{is}/R_{is})/\widehat c_{is}$ and includes goods lost in transit.

### Numerical solution

With n regions and k sectors, unknowns are the $n+2nk$ log ratios of wages, sector price indices and spending. The solver retains every labour and expenditure equation plus the numeraire. One equation is redundant by Walras' law. Calx performs backtracking Newton steps using column-pivoted QR on the rectangular Jacobian. Logarithmic normalization keeps the CES weights stable. Small changes in the CES denominator use `expm1` and `log1p` to protect the low-elasticity limit.

`Outcome::residual` is the largest absolute discrepancy among log price equations, spending and labour imbalances scaled by their respective baseline amounts, and the relative global labour income discrepancy. The default tolerance is $10^{-11}$. For large changes try `Options{.steps=8}` to solve successive intermediate economies along the shock path. A failed solve, a numerically rank-deficient endpoint or a nonpositive final budget raises an exception. Local rank cannot establish global uniqueness. Extremely weak connections can make responses poorly conditioned. The dense QR cost grows cubically in the unknown count, so aggregate large production systems before using this implementation.

## Sensitivity and exposure

`local_response(b, s)` differentiates the equilibrium at the benchmark. A ratio $r$ follows $r^h$, including the **gross** duty ratio $(1+t')/(1+t)$. The transfer multiplier follows $1+h(m-1)$. Entries give derivatives at $h=0$ of log quantities and prices. The `purchases` entries instead give monetary changes, including zeros on absent routes.

If $F(x,h)=0$ denotes all equilibrium residuals, solve $Jx_h=-F_h$ with $J=F_x$. For any change in a delivered price, the log CES index derivative is the origin-share-weighted mean of log price derivatives. The log share derivative equals $-\theta$ times the deviation from that mean. Differentiating the purchaser flows, duty-exclusive sales and rebates gives the analytical Jacobian.

`exposure(b, weights)` answers the reverse question. Given a weighted sum $W$ of log real consumption per worker, what is its derivative with respect to **each** route and production shock? Use a unit vector for one region or signed weights for a regional contrast. Solve the adjoint system $J^\top\lambda=W_x^\top$ once and evaluate $dW=W_h-\lambda^\top F_h$. The minimum-norm multiplier handles the redundant equation. The returned transport, gross tariff, productivity and labour sensitivities multiply log changes. The transfer sensitivity multiplies $m-1$. Domestic duties are inadmissible and their sensitivities are stored as zero.

Both methods report equation residuals. They describe marginal effects under the model. To assess parameter uncertainty, repeat the full scenario under alternative elasticities, transfer closures and shock paths supported by the application. Rank reversals across such cases are informative. The methods do not estimate sampling errors.

## Accounting for production pressure

For one consistent physical inventory at a time, let $V_{is}=R_{is}$ and $V'_{is}=R_{is}\widehat Q_{is}$ denote gross output in baseline prices. Write $V_i=\sum_s V_{is}$ and $V=\sum_i V_i$. With physical intensity $e_{is}$ per unit of constant-price output, the total is

$$
E=\sum_{i,s} V \cdot (V_i/V) \cdot (V_{is}/V_i) \cdot e_{is}.
$$

`pressure` takes initial direct amounts and intensity ratios. It evaluates the 16 combinations of initial and final factors and applies the Nomos Shapley value. This averages over all 24 possible orders of changing scale, geographical shares, sector shares within each region and intensity. Interactions are allocated without a residual. Initial zero amounts remain zero. New intensities may fall to zero.

These are production accounts at the source. Avoid adding upstream emissions into each producer's inventory, which counts them repeatedly. Use [industrial ecology's extended input–output accounts](../../industrial-ecology/eeio/) to trace footprints to consumers. A tonne of emissions and a cubic metre of water require separate runs. Ecological damage, adaptation spending, route-specific freight emissions and carbon pricing require additional data and modelling.

## A 30-economy trade experiment

The optional [public example](examples/public.cpp) reads the 900 purchases in [Peter Herman's 2006 sample for gegravity](https://peter-herman.github.io/gegravity/index.html). The sample includes domestic transactions. Its reported output and expenditure margins differ from sums of the disclosed cells. This experiment **closes the economy over the sample** by computing both margins directly from the cells. It uses the input data from [Herman's modelling demonstration](https://www.usitc.gov/publications/332/working_papers/herman_2021_gegravity_modeling_in_python.pdf) with our own assumptions.

Treat the sample as one sector with no intermediates, zero tariffs, θ = 4 and unchanged transfers. Raise all international iceberg costs by 10%. The table shows hypothetical new levels relative to baseline under this deliberately simplified model.

| Economy | Nominal wage | Consumer price | Real consumption per worker |
|---|---:|---:|---:|
| Australia | 1.029664 | 1.045548 | 0.980363 |
| Brazil | 1.008593 | 1.016772 | 0.992040 |
| Canada | 1.000844 | 1.054765 | 0.948863 |
| United States | 1.024031 | 1.037891 | 0.984393 |

These are model comparisons for the disclosed trade sample. They do not measure historical changes in national living standards. The [independent SciPy reference](tests/reference.py) eliminates all prices, expenditures and one wage, solves 29 equations, then checks every country's results and central differences. The C++ example also checks that aggregating the adjoint route effects recovers the direct derivative.

## Validation and reproduction

The C++ checks run offline. They include the symmetric one-sector home-share formula, a closed-form tariff rebate, the small-θ limit, 32 randomized shock reversals, input–output balance, derivative tests against the nonlinear solver and the combined gradient of all admissible policy directions. The independent two-region Python calculation uses a scalar wage root, a price fixed point, a linear spending system with rebate feedback and all 24 permutations for the pressure decomposition.

From the repository root, run

```sh
out=build/equilibrium
cmake -S domains/economics -B "$out" -G Ninja
cmake --build "$out" --target check_economics_equilibrium_benchmark \
  check_economics_equilibrium_markets check_economics_equilibrium_response \
  check_economics_equilibrium_exposure check_economics_equilibrium_pressure
ctest --test-dir "$out" -R '^check_economics_equilibrium_' --output-on-failure
```

The optional independent calculation requires NumPy and SciPy. The last commands download the pinned sample into the build directory and check its SHA-256 hash before analysis.

```sh
python3 domains/economics/equilibrium/tests/reference.py
cmake --build "$out" --target example_economics_equilibrium
curl -fsSL 'https://gist.githubusercontent.com/peter-herman/13b056e52105008c53faa482db67ed4a/raw/83898713b8c695fc4c293eaa78eaf44f8e880a85/sample_gravity_data.csv' \
  -o "$out/sample.csv"
python3 domains/economics/equilibrium/tests/reference.py \
  --sample "$out/sample.csv" --binary "$out/example_economics_equilibrium"
```

## Method selection and recent work

* [Dekle, Eaton and Kortum](https://www.nber.org/system/files/working_papers/w13846/w13846.pdf) use baseline trade flows to study rebalancing. [Unbalanced Trade 2.0](https://www.imf.org/-/media/files/publications/wp/2025/english/wpiea2025191-source-pdf.pdf) extends this discussion to richer adjustment mechanisms. Treat permanent changes to external balances as separate scenarios here.
* [Caliendo and Parro](https://www.nber.org/system/files/working_papers/w18508/w18508.pdf) show how sectoral linkages and tariff changes enter quantitative trade models. Our Armington specification distinguishes goods by origin. The Ricardian variety-selection mechanism in their study has different microfoundations. The [Arkolakis, Costinot and Rodríguez-Clare home-share result](https://conference.nber.org/confer/2009/ITIf09/Arkolakis_Costinot_Rodriguez-Clare.pdf) supplies a useful check in the restricted one-sector case.
* For transport adaptation, the [World Bank's study of shared infrastructure](https://ppp.worldbank.org/library/common-transport-infrastructure-quantitative-model-and-estimates-belt-and-road-initiative) also models its financing. The Bank of England working paper [Climate change increases bilateral trade costs](https://www.bankofengland.co.uk/working-paper/2025/climate-change-increases-bilateral-trade-costs) motivates separating route and productivity shocks. Use hazard and engineering evidence to specify those changes.
* [Grossman and Krueger](https://www.nber.org/system/files/working_papers/w3914/w3914.pdf) motivate the distinction between scale, composition and technique. [Shapiro](https://academic.oup.com/qje/article-abstract/136/2/831/6039348) studies how trade policy varies with industry emissions. Our four-factor accounting splits composition by location and sector and treats technique as an external input.
* Two 2026 World Bank research packages go further. [Border Carbon Adjustments Revisited](https://reproducibility.worldbank.org/catalog/651) addresses carbon pricing, embodied emissions and leakage. [Trade and Multinational Production](https://reproducibility.worldbank.org/catalog/728) allows production location choices by multinational firms and distinguishes headquarters and host inputs. Those mechanisms lie outside the fixed set of producers used here.
