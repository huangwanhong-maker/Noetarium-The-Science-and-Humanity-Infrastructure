# Commuting, wages and housing

A disruption can make a workplace harder to reach from several neighbourhoods. Workers might take a different mode, change jobs or move house. Employers then face a different supply of labour and households bid for housing elsewhere. This module solves those choices and prices together and measures how much a change in one place matters for another.

The C++20 target `economics::commuting` takes a table of workers by residence and workplace for each group. It calculates **changes relative to a benchmark**. Observed flows determine the initial shares. The analyst supplies behavioural elasticities and scenarios. The information in one table cannot identify those elasticities, a causal effect of transport investment or the mechanism behind a missing flow.

| Header | Main operations |
|---|---|
| [city.hpp](include/economics/commuting/city.hpp) | Check a benchmark, calculate head counts, effective labour and housing expenditure, construct an unchanged scenario |
| [modes.hpp](include/economics/commuting/modes.hpp) | Combine mode changes, account for closures and allocate the new commuters to modes |
| [equilibrium.hpp](include/economics/commuting/equilibrium.hpp) | Solve wages and rents, measure redistribution and welfare, differentiate all outcomes in a chosen direction |
| [incidence.hpp](include/economics/commuting/incidence.hpp) | Find gradients of a local or group outcome with respect to all inputs and quantify uncertainty from benchmark counts |
| [attribution.hpp](include/economics/commuting/attribution.hpp) | Rebase a second experiment or split a finite change among simultaneous interventions |

## New York City example

The [US Census Bureau's 2016–2020 ACS commuting Table 1](https://www2.census.gov/programs-surveys/demo/tables/metro-micro/2020/commuting-flows-2020/) gives the estimated number of workers aged 16 or older by county of residence and county of work. The [workbook](https://www2.census.gov/programs-surveys/demo/tables/metro-micro/2020/commuting-flows-2020/table1.xlsx) includes a margin of error for each estimate. The [example](examples/new_york.py) checks the workbook hash and selects all 25 within-city pairs of Bronx, Kings, New York, Queens and Richmond counties. New York County is Manhattan.

The selected pairs account for **3,643,545** estimated workers. The full file has 3,924,213 workers resident in the five counties and 4,643,412 workers with workplaces there. Closing the model at the city boundary retains 92.85% of those residents and 78.47% of those workers by workplace. The omitted flows could matter particularly for Manhattan. The entries are [work locations during the reference period](https://www2.census.gov/programs-surveys/acs/tech_docs/subject_definitions/2020_ACSSubjectDefinitions.pdf#page=97), with [home workers assigned to their residence](https://www2.census.gov/ces/wp/2017/CES-WP-17-34.pdf#page=8). Counting them as daily trips would overstate travel. These survey years include 2020.

### An illustrative disruption

Reduce the utility multiplier of every observed inter-borough journey into Manhattan to 0.96. Keep within-borough pairs unchanged. Then consider an additional 5% increase in Manhattan housing supply **at fixed rent**. The realised quantity also responds to the new rent. A 4% utility wedge has no automatic interpretation in minutes, dollars, service frequency or probability of an outage.

All five baseline wages and the single group's efficiency equal one. The housing share is 0.30, inverse labour demand slope 0.25, housing supply elasticity 0.50 and job choice scale 5. The home choice scale is zero for fixed residences and 1.5 for mobile workers. These parameters and both changes are hypothetical. Only the initial flows and survey margins come from the ACS.

| Scenario | Manhattan employment | Manhattan wage | Manhattan rent | Worker utility index |
|---|---:|---:|---:|---:|
| Disruption, fixed residences | −3.666% | +0.938% | +0.521% | −1.157% |
| Disruption, mobile workers | −3.412% | +0.872% | +1.828% | −1.151% |
| Disruption, mobile workers and extra housing | −3.301% | +0.843% | −0.892% | −0.927% |

Each column reports a percentage change relative to the same benchmark. The utility index uses $100(\exp(U)-1)$ for the log change $U$ defined below. In this model, an incentive to live closer to Manhattan jobs raises rent pressure when households can move. Housing expansion changes the sign of the rent response. Project costs, the returns to firms and landlords, taxation and effects on nonworkers are outside this welfare measure.

For the second row the log employment change is −0.0347155. Treating cell estimation errors as independent gives a first-order standard deviation of 0.00008286. Allowing unknown correlations gives a range from zero to 0.00026545. These figures hold the boundary, elasticities and shock fixed. The difference between fixed and mobile residences, about 0.00264 in log employment, exceeds even this upper standard deviation by almost a factor of ten. The two scenarios illustrate specification sensitivity, with no probability attached to either.

In the last row a simultaneous path attributes −0.011553 log utility units to the disruption and +0.002243 to housing. Their sum is −0.009309 before rounding. The housing contribution also includes induced job and rent changes. Changing the path can redistribute these contributions.

### Reproduce the calculation

From the repository root with the foundation submodules initialized, run

```sh
cmake -S domains/economics -B build/economics -DCMAKE_BUILD_TYPE=Release
cmake --build build/economics --parallel 2 --target \
  check_economics_commuting_choice check_economics_commuting_markets \
  check_economics_commuting_incidence check_economics_commuting_attribution \
  example_economics_commuting
ctest --test-dir build/economics --output-on-failure -R '^check_economics_commuting_'
python3 domains/economics/commuting/examples/new_york.py build/economics/table1.xlsx \
  --fetch --exe build/economics/example_economics_commuting
```

The C++ checks run offline. The last command needs NumPy, SciPy, openpyxl and, for `--fetch`, curl. It stores the workbook only at the path supplied, checks SHA-256 `1dbf52bede8af185ec487e193903e19332c9633cbb3da689afcc382fef7317ee` and refuses a different release. Omit `--fetch` with a local copy. The [C++ example](examples/new_york.cpp) reads counts followed by 90% margins on standard input. The script compares 288 numbers including all directed flows, utility changes, three uncertainty summaries and policy contributions. Its independent calculation solves the equations in levels with [SciPy's hybrid method](https://docs.scipy.org/doc/scipy/reference/generated/scipy.optimize.root.html). It perturbs each count and resolves the markets, then integrates finite differences on a separate eight-node quadrature rule.

## A two-neighbourhood experiment

Rows are home locations and columns are workplaces. They can represent different geographies and need no shared labels. The two worker groups below differ in labour efficiency, housing budget and mobility. The second group's place of residence is fixed. A closed link affects only that group.

```cpp
#include <economics/commuting/incidence.hpp>
#include <iostream>

int main() {
  using namespace economics::commuting;
  const City city{
    {1., 1.3},              // wages per unit of labour
    {.2, .3},               // inverse labour demand slopes
    {.4, .8},               // housing supply elasticities
    {{Table::from_rows({{60., 20.}, {10., 40.}}), 1., .28, 4., 1.5},
     {Table::from_rows({{30., 15.}, {20., 10.}}), .7, .40, 3., 0.}}
  };
  auto policy = unchanged(city);
  policy.commute_hat[1](0,1) = 0.;
  policy.stock_hat[0] = 1.08;
  const Equilibrium run(city, policy, {1.e-11, 60, 3});
  const auto& y = run.outcome();
  std::cout << "Rent ratios  " << y.rent_hat[0] << "  " << y.rent_hat[1] << '\n';
  for (const auto& g : y.groups)
    std::cout << "Log welfare change  " << g.welfare.log_change << '\n';

  auto d = zero_direction(city);
  d.stock[0] = 1.;
  const auto response = run.response(d);
  std::cout << "Log rent response at home 1  " << response.rent[1] << '\n';
  Target gap(city);
  gap.welfare = {1., -1.};
  const auto impact = gradient(run, gap);
  std::cout << "Difference in group gains  " << value(run, gap)
            << "\nDerivative in log stock 0  " << impact.shock.stock[0] << '\n';
}
```

All indices start at zero. `Group` takes `{workers, efficiency, housing_share, job_scale, home_scale}`. The unit of a worker can be a person or a survey-weighted count. Use the same pay period and currency throughout. A group contributes its efficiency times its head count in effective units of labour. For each workplace one wage per effective unit applies to all groups. A 1.08 supply multiplier raises floor area offered at a given rent by 8%.

The equilibrium owns its inputs and results. Use `baseline()` for the initial `Accounts`, `outcome().accounts` for the final levels, `city()` and `scenario()` for the inputs. In `Accounts`, `population` is by group, `residents` and `rent_bill` by home, `jobs` and `labour` by workplace. In `Outcome`, `wage_hat`, `rent_hat` and `housing_hat` are ratios. `groups[g].flow` gives head counts in the new equilibrium. A home with zero initial members of a given group stays absent for that group. The associated zero access and utility entries are placeholders and must be excluded from local comparisons.

## Economic model

The city trades a numeraire good at a fixed price. Each worker chooses a residence and a workplace and spends a fixed share of wage income on housing. Rents and returns to fixed business factors accrue outside the worker budget. A workplace demand shift changes the marginal product of labour. A commuting wedge enters utility directly. The model does not remove money from the housing budget for a fare or add toll revenue to the city's income.

Let $C^0_{gij}$ be benchmark workers of group $g$ living in $i$ and working in $j$. Write $N_g$ for their citywide total, $r^0_{gi}$ for the initial home share and $p^0_{gij}$ for the workplace probability conditional on home. A hat means a ratio to the benchmark. Let $x_j=\log\widehat w_j$ and $y_i=\log\widehat R_i$ denote changes in log wages and log rents.

### Workplace and home choice

Suppress the group index. For commuting multiplier $\widehat c_{ij}$, define the job value change $t_{ij}=x_j+\log\widehat c_{ij}$. The change in local access $I_i$ and the new workplace probabilities are

$$
I_i=\frac{1}{\theta}\log\sum_j p^0_{ij}\exp(\theta t_{ij}),
\qquad
p_{ij}=p^0_{ij}\exp\bigl(\theta(t_{ij}-I_i)\bigr).
$$

A closure sets the term for that job to zero without renormalizing the benchmark first. Otherwise removing an option would have no welfare cost when surviving options have equal changes. For housing share $\alpha$ and amenity multiplier $\widehat a_i$, the home value is $H_i=I_i+\log\widehat a_i-\alpha y_i$. For mobile households the expected change and residence probabilities are

$$
U=\frac{1}{\eta}\log\sum_i r^0_i\exp(\eta H_i),
\qquad
r_i=r^0_i\exp\bigl(\eta(H_i-U)\bigr).
$$

The new pair counts are $C_{gij}=N_g r_{gi}p_{gij}$. With $\eta=0$, residences remain fixed and $U=\sum_i r_i^0 H_i$. With $\eta=\theta$, home and workplace form one joint logit. The restriction $0\leq\eta\leq\theta$ with $\theta>0$ follows the usual scale ordering in [nested discrete choice](https://eml.berkeley.edu/books/train1201.pdf#page=102). Here both parameters are **inverse** dispersion scales. For two supported jobs at a given home the change in log odds is $\theta$ times their difference in log benefit.

The formulation absorbs unknown, fixed location preferences into observed shares. A zero count is structural. An absent alternative cannot appear merely because its utility multiplier rises. A sampled zero, missing observation or privacy suppression needs separate treatment before calibration. Every group, home and workplace requires positive benchmark mass in aggregate. A group need not occur at all homes. After closures each initially occupied group–home combination must retain a reachable workplace, and each workplace must retain at least one incoming pair. A forced evacuation or complete elimination of an employment centre requires a different model.

### Wage and rent determination

With efficiency $s_g$, effective labour at job $j$ is $L_j=\sum_{gi}s_g C_{gij}$. For productivity multiplier $\widehat A_j$ and inverse demand slope $0\leq\kappa_j<1$,

$$
\widehat w_j=\widehat A_j (L_j/L_j^0)^{-\kappa_j}.
$$

This follows from a workplace production function proportional to $A_j L_j^{1-\kappa_j}$ with a fixed output price. Setting $\kappa_j=0$ fixes the wage response to the productivity change. The benchmark wage per effective worker is $w_j^0$. Expenditure on housing at home $i$ is $E_i=\sum_{gj}\alpha_g s_g w_j^0\widehat w_j C_{gij}$. Supply at rent $R_i$ changes by $\widehat B_i\widehat R_i^{\varepsilon_i}$, where $\widehat B_i$ is the supply shifter. Market clearing is

$$
\widehat R_i^{1+\varepsilon_i}\widehat B_i=E_i/E_i^0.
$$

When $\varepsilon_i=0$, the quantity changes only with the shifter. Benchmark rent levels cancel because initial expenditure calibrates housing supply at the initial price. Comparing housing quantities between different homes requires levels and common units beyond these ratios.

The solver sets the log residuals of these equations to zero with a Calx Newton iteration, analytic Jacobian, pivoted QR and backtracking. It checks the rank at the final solution. `Options{tolerance, maximum_iterations, stages}` controls the largest absolute log residual, iterations per stage and continuation. Intermediate positive multipliers follow a straight line in logs. On a closure the unnormalized job weight goes to zero linearly in the path fraction. Intermediate stages aid numerical convergence and carry no calendar interpretation. Failure to clear, deficient rank, underflow on active choices, nonfinite data and infeasible support cause exceptions. A converged root and full rank establish a numerical solution and local regularity. They give no global uniqueness certificate.

### Worker welfare and sorting

For each group, `welfare.log_change` is $U$. Its exact decomposition with final shares is

$$
U=\sum_{ij}r_i p_{ij}(x_j+\log\widehat c_{ij})
 +\sum_i r_i(\log\widehat a_i-\alpha y_i)
 -\sum_i r_i D(p_i\Vert p_i^0)/\theta -D(r\Vert r^0)/\eta.
$$

Here $D$ is Kullback–Leibler divergence. At zero mobility the final term vanishes. This identity follows by taking the logs of the two share equations and averaging on their positive support. `job_penalty` and `home_penalty` account for taste dispersion when choices change. They do not represent cash payments or observed moving costs. `identity_error()` checks reconstruction. With no closures, `fixed_pairs` reports the first two sums at benchmark shares using the **same final prices**. Jensen's inequality gives $U\geq\text{fixed pairs}$. A closure of a used pair makes that comparison infeasible and the field is empty. Solving again with fixed homes changes prices and answers a different question.

## Modes and service withdrawal

For observed counts $C^0_{ijd}$ by travel mode $d$, `mode_choice` sums the counts over modes and forms a pair multiplier from the conditional benchmark shares $\mu^0_d$. Given utility multipliers $\widehat u_d$ and mode scale $\nu\geq\theta$, it uses

$$
\widehat c=\left(\sum_d \mu_d^0\widehat u_d^\nu\right)^{1/\nu},
\qquad
\mu_d=\mu_d^0(\widehat u_d/\widehat c)^\nu.
$$

One way to parameterize a cost change is $\widehat u_d=\exp(-\gamma\Delta\mathrm{cost}_d)$ with $\gamma$ estimated in the reciprocal cost unit. Apply the same utility units in all nests. If all previously used modes disappear the pair is closed. `allocate` distributes the equilibrium pair counts using the revised conditional shares. Within-pair substitution is already included in the pair multiplier and in `fixed_pairs`. Mode costs are exogenous, so capacity rationing or congestion needs an additional network model.

```cpp
#include <economics/commuting/incidence.hpp>
#include <iostream>

int main() {
  using namespace economics::commuting;
  const std::vector<Mode> modes{
    {Table::from_rows({{25., 30.}, {12., 45.}}), Table::from_rows({{1., 0.}, {1., 1.}})},
    {Table::from_rows({{15., 20.}, {30., 10.}}), Table::from_rows({{1., .97}, {1., 1.}})}
  };
  const auto travel = mode_choice(modes, 6., 4.);
  const City city{{1., 1.1}, {.25, .3}, {.5, .5}, {{travel.workers, 1., .3, 4., 1.}}};
  auto policy = unchanged(city);
  policy.commute_hat[0] = travel.commute_hat;
  const Equilibrium run(city, policy);
  const auto usage = travel.allocate(run.outcome().groups[0].flow);
  Target target(city);
  target.welfare[0] = 1.;
  const auto g = mode_gradient(run, target, 0, modes, 6.);
  std::cout << "Workers using the surviving mode on 0 to 1  " << usage[1](0,1)
            << "\nLog welfare derivative in that mode's log multiplier  "
            << g.utility[1](0,1) << '\n';
}
```

`mode_gradient` verifies that the disaggregated counts and utility changes reproduce the group's solved inputs. A mode-specific log count changes both the total pair count and the conditional mode shares. Its two loadings, on the log pair count and log pair multiplier respectively, are $\mu_d^0$ and $(\mu_d-\mu_d^0)/\nu$. A log utility change for a surviving mode has loading $\mu_d$. A closed mode can still affect calibration through its benchmark count.

## Local effects, uncertainty and finite changes

### What moves if one input changes?

Use `run.response(direction)` for simultaneous rates in log multipliers. Entries of `Direction` are derivatives, so zero means no change. A unit entry in `stock` asks for the local response to a log supply increase. A closed or unsupported route cannot receive a log change. `Response` reports log wage, rent and housing derivatives, derivatives of expected log utility and level derivatives for the accounts and pair counts.

At fixed initial counts the job value derivative is the current conditional-share average of the changes in $t_{ij}$. The group utility derivative is the current home-share average of the changes in $H_i$. Thus

$$
d\log C_{ij}=\theta(dt_{ij}-dI_i)+\eta(dH_i-dU).
$$

The price derivatives solve the linearized market equations. `Response::residual` measures their largest absolute imbalance. Inspect the finite scenario as well when relative changes are substantial.

For one policy objective affected by many inputs, define a `Target` with fixed weights on changes in log wages, rents, resident counts, workplace head counts and group expected log utilities. `value` evaluates it. `gradient` computes all local input effects with a transposed solve. If the market residual is $F(z,p)$, with log prices $z$ and inputs $p$, and the target is $V(z,p)$, solve

$$
F_z^\top \lambda=-V_z^\top,
\qquad
\frac{dV}{dp}=V_p+\lambda^\top F_p.
$$

`Gradient::residual` checks the adjoint equation. `shock`, `wage`, `efficiency` and `counts` give derivatives with respect to logs of the indicated multipliers or levels. The derivatives in `inverse_demand`, `supply`, `housing_share`, `job_scale` and `home_scale` are per **unit** of the parameter. At a boundary, consider only feasible directions. The derivative of the home log sum with respect to its scale approaches half the benchmark variance of $H$ at zero mobility. The code uses this limit explicitly.

A benchmark count change recalibrates the group total, home and job shares, effective labour and housing expenditure, as well as the base of any resident or job ratio in the target. It keeps the target weights fixed. If weights themselves are estimated, include their derivative separately. With $m$ homes, $n$ workplaces and $G$ groups, storage is of order $Gmn+(m+n)^2$. A dense Jacobian build costs order $(m+n)Gmn$ followed by a cubic QR factorization. This suits neighbourhood and regional exercises of moderate size.

### Unknown cross-cell correlations

`count_uncertainty(run, target, standard_errors)` expects one table of marginal standard errors in workers per group. For the ACS example, divide the reported margins by 1.645 following the [Census multiyear accuracy guidance](https://www2.census.gov/programs-surveys/acs/tech_docs/accuracy/MultiyearACSAccuracyofData2020.pdf#page=14). For each active cell $l$ write

$$
b_l=\frac{dV}{d\log C^0_l}\frac{\mathrm{SE}(C^0_l)}{C^0_l}.
$$

`effects` holds these signed changes. Under independent errors the first-order standard deviation is $\|b\|_2$. With only marginal errors specified and all positive semidefinite correlation matrices admissible, the sharp lower and upper standard deviations are

$$
\max(0,2\|b\|_\infty-\|b\|_1),\qquad \|b\|_1.
$$

To see why, write the correlation matrix as a Gram matrix of unit vectors. The standard deviation is the length of their weighted sum. Aligning the signed vectors attains the upper bound. The longest segment can be offset by all the others to the extent given by the polygon inequality. See [Cocci and Plagborg-Møller](https://arxiv.org/abs/2109.08109) for inference under missing correlation information.

These are local sensitivity calculations. Known survey constraints or replicate weights can substantially narrow the range. Count errors alone omit specification, behavioural, scenario and boundary uncertainty. A cell with zero workers and positive standard error is incompatible with fixed structural support and is rejected. Reconsider the choice set and data-generating process before applying a log derivative to sparse flows.

### Which parts of a package contributed?

`attribute` applies the [integrated gradients path method](https://proceedings.mlr.press/v70/sundararajan17a.html) in log multiplier space. For positive multiplier vectors $a,b$, let $\Delta=\log b-\log a$. Along $p(h)=\exp(\log a+h\Delta)$ the contribution of component $l$ is

$$
\Delta_l\int_0^1\frac{dV(p(h))}{d\log p_l}\,dh.
$$

All shocks vary together. Wages, rents and choices are solved again at each quadrature point. The individual contributions include interactions under that convention. Alternative paths can give different allocations even when the final equilibrium is the same. The sum must recover the difference of the two endpoint outcomes for a smooth solution branch.

```cpp
#include <economics/commuting/attribution.hpp>
#include <iostream>

int main() {
  using namespace economics::commuting;
  const City city{{1., 1.2}, {.25, .2}, {.6, .8},
                  {{Table::from_rows({{50., 25.}, {20., 45.}}), 1., .3, 4., 1.5}}};
  auto start = unchanged(city), finish = start;
  finish.commute_hat[0](1,0) = .95;
  finish.stock_hat[0] = 1.08;
  Target workers(city);
  workers.welfare[0] = 1.;
  const auto path = attribute(city, start, finish, workers);
  if (!path.converged) return 1;
  std::cout << "Transport  " << path.contributions.commute[0](1,0)
            << "\nHousing  " << path.contributions.stock[0]
            << "\nTotal  " << path.change << '\n';
}
```

A four-node Gauss–Legendre rule doubles its panels until both the sum of absolute changes in component contributions and the absolute endpoint discrepancy are within tolerance. `PathOptions` sets this tolerance, the refinement budget and market solver options. Budget exhaustion returns the last estimate with `converged=false`. The two checks are numerical diagnostics. They cannot prove smoothness or rule out multiple equilibria. A route can remain closed at both endpoints. Compare a change of support separately because a log path cannot reach zero.

`rebase(run)` takes solved worker flows and wage levels as the next benchmark while retaining preference and supply parameters. Apply subsequent multipliers relative to that new state. With unchanged support, compatible multiplicative changes compound and group utility changes add in logs. Reversing the multipliers recovers the initial state on the same solution branch. A pair closed before rebasing becomes a structural zero.

## Validation and extensions

- [Choice tests](tests/check_choice.cpp) compare all three nests against one flat logit at equal scales, check loss of access after a service withdrawal, split an alternative into equivalent parts and test near-zero scales.
- [Market tests](tests/check_markets.cpp) use a single-market closed form, a rectangular two-group example with a closure and a group absent at one home, and randomized clearing and welfare identities. The [reference program](tests/reference.py) solves a bounded nonlinear least-squares problem in levels with numerical derivatives. It reproduces every price, pair count and group utility for the rectangular example.
- [Incidence tests](tests/check_incidence.cpp) compare adjoints against full recalibration by central differences, check forward–adjoint duality, exercise the fixed-residence limit and test sharp error bounds in a two-cell case. [Attribution tests](tests/check_attribution.cpp) cover path reversal, subdivision, finite interaction effects, a failed tolerance budget and sequential experiments.

The model connects several research traditions. [Roback's wage and rent analysis](https://doi.org/10.1086/261120) explains why amenity effects can be capitalized in local prices. [Monte, Redding and Rossi-Hansberg](https://doi.org/10.1257/aer.20151507) connect commuting openness to employment responses with a broader system of migration and trade. This implementation fixes each group's citywide population and uses one traded price. For changes that involve other cities, traded inputs and migration, revisit that closure. The neighbouring [trade module](../equilibrium/README.md) separately models intermediate production and goods markets.

[Redding's 2025 review](https://doi.org/10.1016/bs.hesreg.2025.06.007) surveys richer urban models, including externalities, transport and land use. [Dingel and Tintelnot](https://doi.org/10.3982/ECTA19350) show why granular observations make deterministic inversion risky. A detailed table with many sampled zeros may require a probabilistic flow model. [A 2026 appraisal of London's Elizabeth Line](https://doi.org/10.1016/j.jpubeco.2026.105683) links estimated parameters and spatial equilibrium to transport appraisal. [Severen's 2026 review](https://doi.org/10.1016/j.regsciurbeco.2026.104272) discusses the evidence needed to connect infrastructure to accessibility, behaviour and welfare.

For an actual intervention, measure the change in service and generalized costs independently, estimate or bound behavioural responses, compare alternative market boundaries and validate on a held-out change. Add public costs, ownership and transfers before interpreting worker gains as social benefits.
