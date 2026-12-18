# Spatial competition for public services

The number of places within reach, the largest feasible assignment and the number of people likely to use the service answer different questions. In the [Toronto illustration](#toronto-child-care-scenarios), 12,957 toddler places fall within reach of at least one modeled origin. At most 11,684 can be matched to the same scenario's demand. A choice model with an outside alternative assigns 10,451. The shortfall changes substantially when demand is spread across smaller areas.

The C++20 target `urban::services` accepts sparse travel costs and finite provider capacities. Use it for comparable services in a common period. Use [journeys](../journeys/) for timetables and indivisible bookings, [open space](../theory/openspace.md) for accessible land and [urban risk management](../../urban-risk-management/) for network outages and emergency response coverage.

| Question | Entry point | Result |
|---|---|---|
| How many places are reachable and how much competition do they face? | `analyze` | Gravity and floating catchment measures alongside feasible flows |
| What is the largest feasible allocation? | `bottleneck` | A maximum flow, a shortage certificate and a breakdown by cause |
| Where might demand go under a declared choice model? | `choose` | Pair flows, take-up by origin, unmet or outside demand and capacity shadow values |
| Who gains from a marginal change in supply? | `marginal` | Local response of every flow, service probability, provider load, price and total travel |
| How uneven are service rates between and within groups? | `analyze` | Group profiles, Gini and Theil decomposition weighted by demand |
| Which small expansion portfolios perform well across scenarios? | `plan` | Scenario optima, expected scores and worst regret over every affordable subset |

## Example

Two origins share two providers. Costs are minutes, with attraction halving each minute in this small example. The first site's capacity binds. The second has half a place to spare. Adding a place at the first site draws some existing demand away from the second.

```cpp
#include <urban/services/services.hpp>
#include <array>
#include <cmath>
#include <iostream>

int main() {
  using namespace urban::services;
  const Market town{
    {{10, 8, 1}, {20, 10, 2}},                 // Demand, group, outside weight
    {{9, 4}, {11, 2}},                          // Capacity, attraction
    {{0,0,0}, {0,1,1}, {1,0,1}, {1,1,0}},      // Origin, provider, cost
    std::log(2.)
  };
  const auto a = analyze(town);
  std::cout << a.limit.maximum << " " << a.choice.served << " "
            << a.access.groups.at(8).rate() << " " << a.access.group_floor << "\n";
  const auto dx = marginal(town, std::array{1., 0.});
  std::cout << dx.served << " " << dx.load[1] << "\n";

  auto higher = town;
  higher.origins[1].demand = 30;
  const std::array cases{Scenario{town, 3}, Scenario{higher, 1}};
  const std::array additions{Project{0, 2, 1}, Project{1, 2, 1}};
  const auto plans = plan(cases, additions, 1, Criterion::squared_shortfall);
  std::cout << plans.feasible.size() << " "
            << plans.feasible[plans.minimax_regret].regret << "\n";
}
```

The maximum is 20, the modeled assignment is 19.5, and group rates are 0.75 and 0.60. The two providers take 9 and 10.5 units. The solver assigns continuous expected amounts. A probability describes the share of a modeled origin that obtains service. The outside alternative can include other providers, a different mode of provision, postponed use or unmet need. Its meaning depends on the study.

`Market::links` accepts the `nomos::measurement::Reachable` pairs returned by [`urban::access::pairs_within`](../access/include/urban/access/catchment.hpp). Those costs are seconds. Match `beta` to the reciprocal cost unit. Alternatively provide any audited origin–provider paths with one cost per eligible pair. Exclude unavailable links. A missing pair cannot carry flow. A zero-capacity provider may retain links for a future opening. Demand and both choice weights must be positive, and costs, capacities and decay must be nonnegative. All inputs must be finite. Keep the provider indexing consistent across scenarios.

## Three readings of access

### Potential supply

Let $d_i$ denote demand, $c_j$ capacity and $w_{ij}=\exp(-\beta t_{ij})$ on eligible links, zero elsewhere. The [nomos accessibility measures](../../../foundations/nomos/measurement/include/nomos/measurement/accessibility.hpp) give gravity $\sum_j c_j w_{ij}$ and the two-step floating catchment score

$$
A_i=\sum_{j:\ q_j>0}w_{ij}c_j/q_j,\qquad q_j=\sum_k d_k w_{kj}.
$$

Gravity weights all available supply by proximity. The second score shares it across origins with $\sum_i d_i A_i$ equal to reachable supply. It can exceed one in well-supplied areas. A closed site contributes nothing and a provider with no reachable demand has an undefined catchment ratio. Arithmetic underflow can make the ratio unresolvable at extreme distance penalties. `analyze` rejects that case. `choose` can still evaluate the choice model in log coordinates.

The [enhanced floating catchment method of Luo and Qi](https://www.niu.edu/landform/papers/jhap741_e2sfca.pdf) and the [spatial interaction family in Soukhov et al. (2025)](https://doi.org/10.1371/journal.pone.0335951) explain how competition and the direction of the constraints change access measures. Here the same sparse support is used throughout, with exponential decay for potential supply and choice.

### Structural limit and geographic mismatch

Connect a source to each origin with capacity $d_i$, each eligible origin to its providers with infinite capacity and each provider to a sink with capacity $c_j$. A [morphe maximum flow](../../../foundations/morphe/combinatorics/include/morphe/combinatorics/flows.hpp) gives the largest assignment $M$. With total demand $D$, the minimum cut certifies

$$
D-M=\max_{U\subseteq\text{origins}}\left(\sum_{i\in U}d_i-\sum_{j\in N(U)}c_j\right).
$$

A finite cut must keep every neighbour of the selected origins on the same side. Taking exactly those neighbours minimizes that side's provider cost. `constrained_origins` and `neighbours` give one maximizing set and its neighbours, including eligible closed sites. Neither the particular maximum flow nor the cut need be unique.

Write $I$ for demand with no positive-capacity neighbour and $R$ for total supply reached by some origin. The structural deficit splits into three disjoint accounting terms.

* `isolated` equals $I$.
* `aggregate_shortage` is $\max(0,D-I-R)$ after pooling reachable supply.
* `spatial_mismatch` is the remaining shortfall $D-M-I-\max(0,D-I-R)$ caused by the pattern of links.

The difference between the maximum and modeled take-up is a fourth, model-dependent term. It cannot by itself identify refusals, affordability barriers or unmet needs.

### Choice with hard capacities

Provider $j$ has fixed attraction $a_j$ and origin $i$ has outside weight $o_i$. Write $u_{ij}=\log(a_j/o_i)-\beta t_{ij}$ and normalize outside utility to zero. Among flows with origin sums $d_i$ including outside counts $x_{i0}$ and provider totals at most $c_j$, maximize

$$
\sum_{ij} x_{ij}u_{ij}
-\sum_i\left[x_{i0}\log(x_{i0}/d_i)+\sum_j x_{ij}\log(x_{ij}/d_i)\right].
$$

Use $0\log 0=0$. Strict concavity gives a unique flow. The solution obeys $x_{ij}/x_{i0}=\exp(u_{ij}-\lambda_j)$ on open eligible links. Here $\lambda_j\ge0$ is the shadow value of capacity, zero at slack providers. Prices are in utility units, with no monetary interpretation implied. A closed site has an empty price. An extra unit of capacity and an increase in attraction have different effects. Splitting a provider into identical sites without dividing attraction can artificially increase choice.

This specification combines a [constrained logit perspective](https://doi.org/10.1068/a43374) and [entropy-regularized transport](https://arxiv.org/abs/1412.5154). The outside option allows supply to remain idle and demand to remain unassigned. The model assumes a common cost coefficient, fixed attractiveness and logit substitution across alternatives. It omits explicit queue order, priority rules and correlated preferences.

## Numerical solution and sensitivities

The [solver](include/urban/services/choice.hpp) eliminates provider multipliers. For origin log normalizers $\theta_i$ set $B_j=\sum_i d_i\exp(u_{ij}-\theta_i)$. At fixed $\theta$ each open provider accepts $\min(c_j,B_j)$ in proportion to its incoming terms. Thus $\lambda_j=\max(0,\log(B_j/c_j))$ for $B_j>0$. The reduced convex dual is

$$
\sum_i d_i(\theta_i+e^{-\theta_i}-1)+\sum_j h_{c_j}(B_j), \qquad
h_c(B)=
\begin{cases}
B & B\le c,\\
c(1+\log(B/c)) & B>c.
\end{cases}
$$

Omit closed providers. The gradient is demand minus the current row totals $r_i$, including outside. For binding providers let $F$ be their flow matrix and $C$ their diagonal capacity matrix. The reduced Newton matrix is $\operatorname{diag}(r)-FC^{-1}F^\top$. The implementation uses the sparse augmented system with diagonal blocks $\operatorname{diag}(r),C$ and off-diagonal blocks $-F,-F^\top$. Positive outside mass ensures positive definiteness. [Preconditioned conjugate gradients](../../../foundations/calx/numerics/linalg/include/calx/linalg/conjugate_gradient.hpp) avoid a dense matrix coupling every pair of origins sharing a provider. The solver uses a diagonal descent fallback and a damped line search. Storage and work per matrix product scale linearly with origins, providers and eligible pairs.

For a primal certificate, shrink any excess row and put its remaining balance outside. This preserves the capacity constraints. The default tolerance $10^{-9}$ bounds the largest relative row error before correction and the absolute duality gap divided by the larger of total demand and absolute dual objective. Numerical failure or the default 160-iteration limit raises an exception. Inspect the gap and row residual before ranking close plans.

At a stable binding set, `marginal` solves the same block system with right-hand side $(0,\dot c)$ for $(\dot\theta,-\dot\lambda)$ on binding providers. Then $\dot x_{ij}=-x_{ij}(\dot\theta_i+\dot\lambda_j)$. Changes in total surplus obey the envelope formula $\sum_j\lambda_j\dot c_j$. These derivatives describe infinitesimal changes at fixed attractions. Near a capacity switch, with unresolved outside probability, or when opening a site, use a fresh `choose` call. The derivative routine rejects such requests.

## Equity and expansion planning

Let $z_i$ be the probability of service at origin $i$. `Access::groups` reports demand, assigned units, isolated demand and total travel by group label. The Gini coefficient and Theil T describe inequality in $z_i$ across origins weighted by $d_i$. Between-group Theil replaces each origin's rate by its group mean. The remainder is the within-group term, equivalent to weighting group Theils by shares of assigned service. A wholly excluded group contributes zero to that within term. Inequality is undefined if nobody is served. These statistics measure disparities across modeled origins, with no information about differences among people assigned to the same origin.

`Project{provider, places, cost}` increases capacity at an indexed site. To evaluate an opening, include the site at zero capacity in each scenario with its eligible links and proposed attraction. Each project can be selected once. Separate projects at the same site stack. Costs and budget use the same integer units. Sites, links, demand and travel costs may change by scenario as long as the provider indices keep their identities.

The planner selects projects before the scenario is known. Within each scenario the entire flow table adapts. The three criteria maximize the following scores.

| Criterion | Score | Interpretation |
|---|---|---|
| `served_share` | $\sum_i d_i z_i/D$ | Average take-up |
| `minimum_group_share` | $\min_g \sum_{i\in g}d_i z_i/\sum_{i\in g}d_i$ | Service rate of the least-served group |
| `squared_shortfall` | $1-\sum_i d_i(1-z_i)^2/D$ | Larger penalties for concentrated shortfalls |

For score $S_s(P)$ of portfolio $P$ in scenario $s$, `best_expected` uses normalized positive scenario weights. `minimax_regret` minimizes $\max_s[\max_Q S_s(Q)-S_s(P)]$ over the supplied scenarios. See [minimax regret in facility location](https://www.sciencedirect.com/science/article/pii/S0966834998000369) and a [2026 study of facility location with a lower-level transport response](https://www.sciencedirect.com/science/article/pii/S0143622826001372). Here each operating response follows the specified capacity-constrained choice model.

`Frontier::feasible` retains **all** affordable portfolios including doing nothing. Exact score ties prefer lower cost, then lexicographic project indices. Check near ties at a tighter tolerance. Runtime is exponential in project count in the worst case. The caller can set a portfolio limit, default 10,000. Exceeding it throws before any partial ranking is returned. In the example above, three portfolios are feasible. A marginal extra place at provider zero increases total service by 0.5 and reduces the second provider's load by 0.5.

## Toronto child care scenarios

**Contains information licensed under the [Open Government Licence – Toronto](https://open.toronto.ca/open-data-licence/).** The [city's public access analysis](https://open.toronto.ca/exploring-equity-in-child-care-a-data-driven-analysis-of-access-and-demand/) motivates the comparison of population and provider locations. The following scenarios test the methods and are independent of City plans or recommendations.

### Evidence and assumptions

* The [2021 neighbourhood profiles](https://open.toronto.ca/dataset/neighbourhood-profiles/) list 123,415 children aged 0–4 across the 158 areas in the extracted census sample table. Match by neighbourhood number to [current neighbourhood boundaries](https://open.toronto.ca/dataset/neighbourhoods/). The [city describes the change from 140 to 158 neighbourhoods](https://www.toronto.ca/city-government/data-research-maps/neighbourhoods-communities/neighbourhood-profiles/about-toronto-neighbourhoods/). Use the boundary file's area classifications NA (neither category), EN (Emerging Neighbourhood) and NIA (Neighbourhood Improvement Area).
* Of 1,108 [licensed centres](https://open.toronto.ca/dataset/licensed-child-care-centres/) on 18 December 2026, 715 report positive `TGSPACE`, totaling 13,728 toddler places. The [field dictionary](https://www.toronto.ca/ext/open_data/catalog/data_set_files/licensed_childcare_metadata.pdf) describes ages 18–30 months. Reported spaces do not reveal operating vacancies or actual attendance. Treating all reported places as simultaneously available is a scenario assumption.
* Approximate that one-year cohort by one fifth of the 0–4 count and vary the fraction seeking service. Demand at 60% equals 14,809.8. This uses a uniform age profile, keeps a 2021 population against a 2026 supply snapshot and omits population changes, cross-boundary demand, operating restrictions, home-based care and waiting lists. These are material limitations on any estimate of real access.
* The script reads the longitude–latitude GeoJSON exports with explicit CRS84 metadata and projects to [Toronto's metric EPSG 2952](https://www.toronto.ca/city-government/data-research-maps/maps/purchase-maps-data/). Use each projected polygon centroid, falling back to an interior representative point if needed. The subdivision alternative intersects each polygon with four quadrants of its bounding box and distributes demand in proportion to area. Both approaches simplify residential locations. Straight-line metres omit network detours and barriers.
* Set outside weight to 1, provider attraction to places divided by 10 and decay to 0.001 per metre. The central case admits links up to 1,500 m. These illustrative parameters have no behavioral calibration.

### Results for the downloaded snapshot

| Scenario | Origins | Demand | Maximum assigned | Modeled assigned | Modeled rate | Gini |
|---|---:|---:|---:|---:|---:|---:|
| Central, 60% seeking service | 158 | 14,809.8 | 11,684.0 | 10,451.1 | 70.57% | 0.1871 |
| Radius increased to 3,000 m | 158 | 14,809.8 | 13,728.0 | 12,327.1 | 83.24% | 0.0868 |
| Participation reduced to 40% | 158 | 9,873.2 | 8,756.4 | 7,676.1 | 77.75% | 0.1269 |
| Demand spread over subareas | 628 | 14,809.8 | 12,957.4 | 11,140.5 | 75.22% | 0.1414 |

In the central case the unavoidable deficit of 3,125.8 comprises 62.4 units of isolation, 1,790.4 of aggregate shortage and **1,273.0 of spatial mismatch**. Modeled outside demand exceeds that structural deficit by another 1,232.9. Floating catchment access exceeds one in 66 neighbourhoods, illustrating why this metric alone cannot represent service probability.

Group rates are 73.23% for NA, 72.36% for EN and 63.08% for NIA. Of total Theil T 0.07696, only 0.00199 lies between the three groups. Area-level averages obscure much of the spatial variation. In the lower-demand case even the 12,957 reachable places exceed demand, but geography still leaves 1,075.2 units of mismatch in addition to 41.6 isolated.

### An illustrative siting decision

Place hypothetical 30-space sites at the representative points of the eight neighbourhoods with the largest 0–4 counts, breaking ties by area code. Give each attraction 3 and unit cost, allow up to two and use the squared shortfall criterion. Assign weights 4, 1, 1, 1 to the four scenarios in table order. These weights reflect a modeling preference and have no probabilistic calibration.

All 37 portfolios are evaluated. Both the highest weighted score and the lowest worst regret select codes 1 and 120 (West Humber-Clairville and Clairlea-Birchmount). The weighted score rises from 0.88120 to 0.88651, with maximum regret 0.00161. This score is distinct from the service rate. The broader catchment favors codes 1 and 2, while finer origins favor 2 and 120. A decision based only on the central case would miss this sensitivity. The example omits site feasibility, workforce, land cost and policy constraints.

## Verification and reproduction

The [offline suite](tests/check_services.cpp) checks analytic equilibrium, capacity prices and derivatives against independent perturbations. It enumerates all 512 three-by-three eligibility patterns against every subset shortage, tests group exclusion, network costs and budgets, and distinguishes the best expected and minimax decisions on a constructed example.

From the repository root, run the C++ checks offline. The optional [Toronto adapter](tests/toronto.py) needs Python 3.10 or newer with NumPy, SciPy, Shapely, pyproj and openpyxl. It downloads the three public resources only on cache misses, using `curl` if available and Python's `urllib` otherwise. It prints SHA-256 digests and can write aggregate coordinates and model outputs. Keep downloaded and generated files in the ignored build tree.

```sh
out=build/earth-next/urban-access
mkdir -p "$out/tmp"
export TMPDIR="$PWD/$out/tmp" XDG_CACHE_HOME="$PWD/$out/cache" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/urban-science -B "$out/gcc" -DURBAN_SCIENCE_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_urban_services
ctest --test-dir "$out/gcc" -R '^check_urban_services$' --output-on-failure
OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 python3 domains/urban-science/services/tests/toronto.py \
  "$out/gcc/check_urban_services" --cache "$out" --output "$out/toronto.csv"
```

The Python reference eliminates origins and optimizes only nonnegative **provider** prices with SciPy L-BFGS-B, followed by direct sparse solves of the binding price equations. It verifies all baseline pair flows, provider loads, origin rates, access scores, group rates and inequality measures. HiGHS solves an independent linear program for each assignment ceiling. Python also enumerates all 37 subsets and checks the 148 scenario scores against recomputed equilibria to $10^{-9}$ absolute tolerance. This verifies numerical consistency under the supplied assumptions. Behavioral validation would require independent take-up, preference and availability data.

The source exports can change in place. The files used above have the following SHA-256 values.

| Cached file | SHA-256 |
|---|---|
| `ages.xlsx` | `9a3c372907e9de09407d847398703146a9cfc0f5b2217446fd61ab8ab35345eb` |
| `shape.geojson` | `70384bdca99f994793fff4e63a6c2302c6539716c4f2362edb08300195022d0e` |
| `care.geojson` | `525b2bafdec929e5a14a94d178699b6ebcab8ea530edde5d909eb22f73072065` |
