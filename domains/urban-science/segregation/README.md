# Earnings segregation at home, at work and between them

Is the composition of jobs more uneven across residential areas or across workplaces? In the [Rhode Island example](#rhode-island), the answer changes with the spatial scale. A second question asks what remains knowable when the link between each group's homes and workplaces is missing. The module answers it with both a random-assignment benchmark and attainable bounds.

The C++20 target and namespace are `urban::segregation`. Each observation belongs to one group, one residence and one workplace. The same methods apply to other origins and destinations if a counted unit has both endpoints and only one mutually exclusive group label. The two endpoint sets need not coincide.

| Header | Operations |
|---|---|
| [segregation.hpp](include/urban/segregation/segregation.hpp) | Group exposure and isolation, distinct peers, dissimilarity, information at endpoints and on pairs, conditional information, group-blind routing and geographic crosswalks |
| [proximity.hpp](include/urban/segregation/proximity.hpp) | Neighbourhood composition, directed exposure, local divergence, variation across contexts and a shift in their average composition |
| [assignment.hpp](include/urban/segregation/assignment.hpp) | Finite-population expectation of conditional information and workplace exposure, means and joint covariance for user-supplied route scores |
| [bounds.hpp](include/urban/segregation/bounds.hpp) | Tight bounds on a focal group's mean route score, with feasible allocations and price certificates, or a cut proving incompatibility |
| [change.hpp](include/urban/segregation/change.hpp) | Three-factor change accounting with all eight counterfactuals, observed support and explicitly borrowed routes |

[Housing](../theory/housing.md) and [commuting](../../economics/commuting/) model choices and market responses. Here all results are descriptive or conditional on a stated assignment rule. The [shelter](../theory/shelter.md) and [economic distribution](../../economics/distribution/) modules address household conditions and survey designs. A job's earnings band alone cannot identify household resources, rent burden or housing tenure.

## A two-area calculation

Rows of `Flows::cells` are home–work pairs in row-major order, with groups in columns. For home $i$ and work $j$, the row index is $iD+j$ where $D$ is the number of workplaces. `zeros(H,D,G)` also builds a writable table with `f(i,j,g)` access.

```cpp
#include <urban/segregation/assignment.hpp>
#include <urban/segregation/bounds.hpp>
#include <urban/segregation/change.hpp>
#include <urban/segregation/proximity.hpp>
#include <iostream>

int main() {
  using namespace urban::segregation;
  Flows f{2, 2, Table::from_rows({{6,2}, {2,0}, {0,2}, {2,6}})};
  auto s = sorting(f);
  auto chance = assignment(f);
  std::cout << s.home.dissimilarity(0,1) << " "
            << s.work.dissimilarity(0,1) << " " << chance.excess << "\n";

  auto m = margins(f);
  auto crossing = Table::from_rows({{0,1},{1,0}});
  auto moments = assignment_cost(f, crossing);
  Problem p{m.od, crossing, {8,2}, {}};
  auto broad = std::get<Range>(identify(p));
  std::cout << broad.lower.mean << " " << broad.upper.mean << "\n";
  p.work = {6,4};
  auto answer = identify(p);
  if (!verify(p, answer)) return 1;
  auto limits = std::get<Range>(answer);
  std::cout << limits.lower.mean << " " << moments.observed[0]
            << " " << limits.upper.mean << "\n";

  auto next = f;
  next(0,1,0) += 2;
  auto change = decompose(f, next, 0, 1);
  auto k = proximity(Table::from_rows({{0,1},{1,0}}), 2, Shape::biweight);
  auto context = environment(m.work, k);
  std::cout << change.destinations.work_information << " "
            << context.divergence << "\n";
}
```

Residential dissimilarity is 0.6, workplace dissimilarity is 0.2 and conditional information is 0.0134895 nats below the assignment mean. The focal group could have a crossing share from 0 to 0.4 if only its residential counts and the total flow on every link were known. Adding the workplace counts pins it at 0.2. In the final line, the destination component of change is −0.0186118 nats and the overlapping neighbourhood divergence is 0.00156882 nats.

## Rhode Island

### Population and geography

The [US Census Bureau's LODES files for Rhode Island](https://lehd.ces.census.gov/data/lodes/LODES8/ri/od/) include 2019 and 2023 primary jobs (`JT01`). The [technical document, pp. 4–5](https://lehd.ces.census.gov/data/lodes/LODES8/LODESTechDoc8.4.pdf) defines the geography and fields. Both snapshots report 2020 census blocks. The [data overview](https://lehd.ces.census.gov/doc/help/onthemap/OnTheMapDataOverview.pdf) describes coverage, job definitions, the second-quarter reference period and disclosure protection.

The main files retain jobs with both endpoints in the state. The auxiliary files add jobs in Rhode Island held by residents of other states. Jobs held by Rhode Island residents elsewhere are outside this extract. The joint analyses use main records only. The separate workplace sensitivity check adds auxiliary records. These are partly synthetic job-location statistics. They give no direct observation of daily travel, telework, physical interaction, job changes by a particular person or the frequency of visits.

| Year | Main jobs | Up to 1,250 USD | 1,251–3,333 USD | Over 3,333 USD | Extra jobs with out-of-state residence | Main share of workplace total |
|---|---:|---:|---:|---:|---:|---:|
| 2019 | 371,723 | 63,648 | 127,559 | 180,516 | 65,255 | 85.07% |
| 2023 | 378,824 | 48,680 | 100,572 | 229,572 | 61,792 | 85.98% |

The three earnings columns refer to **main jobs per monthly nominal earnings band** (`SE01`–`SE03`). Shifting nominal wages can move a job between bands even if its real purchasing power is unchanged. The example therefore estimates sorting by these fixed reporting categories.

The [script](examples/rhode_island.py) checks that all block identifiers have 15 digits and that the three counts sum to `S000` on every record. It uses the first eleven digits for tracts and the first five for counties. It aligns the same 247 occupied tract labels in both releases. The five county totals are also reconstructed from raw blocks as an independent check on aggregating the tracts.

### A scale reversal

The numbers below are in nats. Tract and county rows report mutual information between group and location. Radius rows report mean divergence from the population mix in overlapping biweight contexts. The latter reduces to mutual information for an identity kernel. These spatial summaries have different weighting and overlap.

| Definition of place | Home 2019 | Work 2019 | Home 2023 | Work 2023 |
|---|---:|---:|---:|---:|
| Tract | 0.028907 | 0.037528 | 0.017129 | 0.031791 |
| 2 km radius | 0.024664 | 0.025712 | 0.014453 | 0.022633 |
| 5 km radius | 0.015551 | 0.010450 | 0.009414 | 0.009114 |
| 10 km radius | 0.008318 | 0.003249 | 0.005294 | 0.003569 |
| 20 km radius | 0.003885 | 0.000818 | 0.002506 | 0.001015 |
| County | 0.003649 | 0.001130 | 0.002425 | 0.001338 |

Workplaces are more uneven by tract and at 2 km. At the three larger radii and by county, residences are more uneven. The scale choice also changes the direction of the workplace trend. Adding out-of-state residents preserves both workplace trend directions. Tract information then goes from 0.039238 to 0.031861 and county information from 0.001245 to 0.001400.

For the radii, use the [2020 Census Gazetteer](https://www.census.gov/geographies/reference-files/time-series/geo/gazetteer-files.2020.html) tract [internal points](https://www.census.gov/programs-surveys/geography/technical-documentation/records-layout/gaz-record-layouts/gaz20-record-layouts.html). Distances are spherical great-circle distances with a 6,371 km radius, rounded to metres. This approximation locates all jobs in a tract at one point. Roads, water crossings, actual worksites and out-of-state neighbours could matter. Small kernels may include only the focal tract. Comparisons use the same spatial points and population boundary at each radius.

### Sparse links and missing group information

A pair of endpoints contains more information than either endpoint separately. There are 42,091 populated tract pairs in 2019 and 42,560 in 2023. Permuting labels within each home tract while keeping link totals fixed already generates substantial apparent separation on these sparse links.

| Year | Work information under group-blind routing | Conditional information given home | Conditional permutation mean | Observed minus mean |
|---|---:|---:|---:|---:|
| 2019 | 0.001981 | 0.210262 | 0.125280 | 0.084981 |
| 2023 | 0.001111 | 0.199079 | 0.119623 | 0.079456 |

The permutation mean is about 60% of the observed conditional information in each year. This comparison conditions on published margins. The excess can be negative. It does not estimate the amount of disclosure noise or directly recover latent population segregation.

For the lowest earnings group, score a route one if it crosses a county boundary and zero otherwise. The observed shares are 19,152 of 63,648 (30.09%) in 2019 and 15,178 of 48,680 (31.18%) in 2023. Under tract-level random assignment the means are 34.40% and 35.69%, with standard deviations of 0.155 and 0.184 percentage points. These are conditional permutation dispersions. They do not quantify survey error, reporting error or uncertainty about the geographic model.

Now hide the group labels on the individual links, keep all-group link totals and reveal only the listed margins. The possible counts for the same low-earnings crossing statistic are much wider.

| Spatial detail of revealed tables | Known focal margins | 2019 attainable bounds | 2023 attainable bounds |
|---|---|---:|---:|
| County | Home | 0–63,648 | 0–48,680 |
| County | Home and work | 631–51,754 | 778–41,582 |
| Tract | Home | 0–60,106 | 0–48,635 |
| Tract | Home and work | 688–48,312 | 778–39,824 |

The tract constraints tighten the range. Even these finer margins leave the share poorly identified. Each endpoint is witnessed by a complete feasible focal-group allocation and verified against dual inequalities. The permutation calculation adds a strong exchangeability assumption that the bounds avoid.

### Change from 2019 to 2023

The in-state mean probability of a same-band job at the workplace, with replacement, **rose** from 0.407762 to 0.475441. Workplace tract information **fell** by 0.005737 nats. Most of the exposure increase is accounted for by the changing earnings mix. The two measures answer different questions.

| Contribution | Workplace tract information | Same-group probability |
|---|---:|---:|
| Earnings group shares | −0.0027563 | +0.0688294 |
| Residence given group | −0.0002883 | −0.0003149 |
| Workplace given residence and group | −0.0026922 | −0.0008358 |

One home-tract and earnings cell has eight jobs in 2023 and zero in 2019. The table uses the only observed destination distribution for this stratum when needed, affecting at most 0.00282% of the mass at any intermediate calculation. Trimming to shared support instead retains every 2019 job and 99.99789% of 2023 jobs. Its three information contributions are −0.0027578, −0.0002896 and −0.0026915. The two calculations have different target populations. No factor is a causal contribution.

## Definitions and estimators

### Places and overlapping neighbourhoods

Let $x_{ig}$ be the mass of group $g$ in place $i$, with totals $N_i,N_g,N$. Counts must be finite and nonnegative. Every supplied group needs a positive total. Empty places are allowed. `profile` uses [Nomos dissimilarity](../../../foundations/nomos/measurement/include/nomos/measurement/specialisation.hpp) and [Physis mixing](../../../foundations/physis/statistical_mechanics/include/physis/statistical_mechanics/mixing.hpp). Classical references include [Duncan and Duncan](https://inequality.stanford.edu/sites/default/files/media/_media/pdf/Classic_Media/Dudley_1955_Measurement.pdf) and [Reardon and Firebaugh](https://doi.org/10.1111/1467-9531.00110).

$$
D_{gh}=\tfrac12\sum_i |x_{ig}/N_g-x_{ih}/N_h|,\qquad
P_{gh}=\sum_{i:N_i>0}\frac{x_{ig}}{N_g}\frac{x_{ih}}{N_i}.
$$

$D$ compares the location distributions of two groups. $P$ samples a focal unit of group $g$, then draws a unit independently from its place. $N_gP_{gh}=N_hP_{hg}$. The diagonal gives isolation. `same_group` averages that diagonal with weights $N_g/N$. `peers` draws a **different** unit by replacing the last fraction with $(x_{ih}-1_{g=h})/(N_i-1)$. For singletons it reports `alone` separately. Exposure plus that mass sums to one in each row.

For local composition $p_i$ and population mix $p$, mutual information is $\sum_i(N_i/N)\,\mathrm{KL}(p_i\Vert p)$. `information.local` holds these weighted contributions. `information.normalised` divides the sum by group entropy and returns zero for a single group. Interpretation of exposure depends on the reference mix, even at fixed dissimilarity.

For overlapping contexts, `environment` uses the [local environment approach](https://doi.org/10.1111/j.0081-1750.2004.00150.x) with a [divergence measure](https://arxiv.org/abs/1508.01167). Supply a nonnegative square kernel $K$ on the same labels, possibly asymmetric. Each occupied row must see some population. `proximity` accepts directed distances and positive infinity for unreachable pairs. Uniform weights include the boundary $d=r$. Biweight values are $\max(0,1-(d/r)^2)^2$. Coordinates, paths and the radius must have consistent units.

$$
q_{ih}=\frac{\sum_j K_{ij}x_{jh}}{\sum_j K_{ij}N_j},
\quad \bar q=\sum_i (N_i/N)q_i,\quad
P^K_{gh}=\sum_i (x_{ig}/N_g) q_{ih}.
$$

Here `local` holds the **unweighted** divergence of $q_i$ from $p$ at each occupied place. Empty rows are reported as zero. Adding and subtracting $\log\bar q$ gives the identity checked in the tests.

$$
\underbrace{\sum_i (N_i/N)\,\mathrm{KL}(q_i\Vert p)}_{\text{divergence}}
=
\underbrace{\sum_i (N_i/N)\,\mathrm{KL}(q_i\Vert\bar q)}_{\text{variation}}
+\underbrace{\mathrm{KL}(\bar q\Vert p)}_{\text{shift}}.
$$

Overlapping contexts may overrepresent destinations. Average composition, reciprocity and the ordering of scales can therefore differ from a partition analysis. A constant but unrepresentative context has positive shift and zero variation.

### The linked table

Write $O,D,G$ for home, work and group. `sorting` evaluates the chain rules
$I(G;O,D)=I(G;O)+I(G;D\mid O)=I(G;D)+I(G;O\mid D)$.
The vectors `by_home` and `by_work` weight conditional information by each place's population share. A checkerboard of two groups over two homes and two destinations can have zero sorting at both endpoints while its link completely determines group.

If $n_{ij}$ is the total link count, the group-blind reference is $\tilde x_{jg}=\sum_i n_{ij} x_{ig}/N_i$. It preserves origin counts and destination sizes. For reference information $M_R$, `pooling` is $M_R-I(G;O)\le0$ by data processing. `destination_difference` is $I(G;D)-M_R$ and may have either sign. Their sum is the workplace minus residential information difference.

`rezone(f,A,B)` applies row-stochastic crosswalks to both endpoints, mapping $x_{ijg}$ to $\sum_{ij}A_{io}B_{jd}x_{ijg}$ on new endpoints $(o,d)$. `partition` constructs a deterministic crosswalk. Splits assume independence given the old pair, and shared transfer probabilities across groups. Use an explicit outside category to retain unmapped mass. Row sums must be within $10^{-12}$ of one. The operation preserves group totals and contracts joint information. It cannot restore missing historical detail. Recalculate integer randomization measures only with defensible integer units.

### Finite-population benchmark

`assignment` conditions on $(O,G)$ counts and the full $(O,D)$ table. It uniformly permutes group labels over distinct destination slots within each home independently. For total $N_i$, group count $K$ and $n$ slots on a link, its random group count $X$ is hypergeometric with expectation $\mu=Kn/N_i$. By linearity, the exact null expectation of conditional information is

$$
\frac1N\sum_{ijg}\sum_{x=\max(0,n+K-N_i)}^{\min(n,K)}
\frac{\binom Kx\binom{N_i-K}{n-x}}{\binom{N_i}n}
\,x\log(x/\mu).
$$

A deterministic cell contributes zero. The calculation adapts the chance correction of [Vinh, Epps and Bailey](https://www.jmlr.org/papers/v11/vinh10a.html) within strata. It returns **observed minus expectation** in nats. It sums the finite law in floating point by a normalized recurrence in both directions from the mode. Subtracting $x-\mu$ inside the expectation preserves the result and improves numerical behaviour.

Workplace exposure is nonlinear. For destination counts $Y_{jg}$ and fixed capacity $N_j$, it requires $E[Y_{jg}Y_{jh}]$, including the covariance. The code counts ordered pairs within and across homes. Within a home, one slot has group probability $p_g=K_g/N_i$, and two distinct slots have joint probability $p_g(K_h-1_{g=h})/(N_i-1)$. Different homes draw independently. Applying `profile` directly to expected counts generally gives a different exposure.

`assignment_cost(f,c)` accepts a fixed finite signed score per link and returns observed and expected group means and their full conditional covariance. Let $s_i=\sum_j n_{ij}(c_{ij}-\bar c_i)^2$, where $\bar c_i$ is the link-count-weighted row mean. With $C_i=\operatorname{diag}(p_i)-p_i p_i^\mathsf T$ for the home group shares, two **distinct** slots in that row have covariance $-C_i/(N_i-1)$. Expanding the covariance of weighted sums gives

$$
\operatorname{Cov}(\bar c_g,\bar c_h)
=\frac{1}{N_gN_h}\sum_{i:N_i>1}\frac{N_i}{N_i-1}s_i (C_i)_{gh}.
$$

For a group difference use $V_{gg}+V_{hh}-2V_{gh}$. Counts must be integers with total at most $2^{52}$. These formulas quantify a specific random reassignment, with no claim that actual workers choose jobs at random.

### Partial identification

The [method of bounds](https://gking.harvard.edu/files/ei-book.pdf#page=99) asks what is logically possible given the available margins. In `Problem`, let $u$ be the all-group OD table and $r$ the vector of known focal counts by home. Optionally supply the workplace margin $b$. `identify` minimizes and maximizes $\sum c_{ij} y_{ij}$ over focal allocations

$$
0\le y_{ij}\le u_{ij},\qquad \sum_j y_{ij}=r_i,\qquad
\sum_i y_{ij}=b_j\quad\text{when known}.
$$

The reported means divide these totals by focal mass. The complement is unrestricted except for the residual capacities. Extra constraints on individual groups inside that complement would require a different problem.

For home margins alone, sort scores within each row and fill until its target. With both margins use [Morphe network flow](../../../foundations/morphe/combinatorics/include/morphe/combinatorics/flows.hpp). Source capacities are $r$, middle capacities $u$, and sink capacities $b$. If the locally valid margins cannot all be met, `Impossible` gives a source-side cut with capacity less than total demand. Otherwise min-cost flow with sign $\sigma=+1$ or $-1$ gives an integer optimum. Adding a common offset to every middle score keeps each flow's relative cost unchanged since its mass is fixed.

`verify` checks a cut, or both primal allocations and dual prices without another optimization. With $\rho_{ij}=\sigma c_{ij}-a_i-b'_j$, positive flow requires $\rho\le0$, and spare capacity requires $\rho\ge0$. Workplace prices are zero when that margin is absent. These conditions prove optimality because every feasible displacement preserves the priced margins and has nonnegative signed reduced cost. The code obtains prices by shortest residual distances with a zero-cost super-source, including disconnected components.

Counts and scores must be integral. Declare the score unit explicitly if rounding costs. To keep the double-based solver and price checks in an exact integer range, require $\max(1,\max |c|)\max(\sum u,H+D+2)\le2^{46}$. The focal group needs positive mass. Out-of-range or inconsistent margins are input errors.

### Longitudinal comparison

`decompose(a,b,g,h)` assumes the same ordered group, home and work labels at both dates. Dimensions are checked. The caller is responsible for label identity and stable definitions. Factor each joint distribution as $P(G)P(O\mid G)P(D\mid O,G)$. A mask chooses the second period's group shares (bit zero), conditional residential distribution (bit one) and conditional destination distribution (bit two). The remaining factors come from the first period.

For each outcome, average its incremental changes over all six factor orders using [Nomos's Shapley value](../../../foundations/nomos/games/include/nomos/games/claims.hpp). The resulting `composition`, `residence` and `destinations` contributions sum to the observed change. Outcomes include home and workplace information, normalized workplace information, mean workplace isolation, workplace dissimilarity for $(g,h)$ and directed workplace exposure from $g$ to $h$. Changing group shares alone leaves pairwise dissimilarity unchanged. This is a distributional [Shapley decomposition](https://ideas.repec.org/a/kap/jecinq/v11y2013i1p99-126.html). [Elbers](https://doi.org/10.1177/0049124121986204) addresses a different five-term comparison of two-way segregation tables.

Default behaviour rejects a missing home-group conditional when a counterfactual needs it. `common_support` removes whole home-group strata absent at either date, with retained shares overall and by group. A group lost entirely is an error. New links within an observed stratum are fine. `Missing::use_observed_route` instead uses the opposite period's conditional distribution only where needed, recording the `borrowed` mass separately for every mask.

## Related measurements and limits

- [Reardon and O'Sullivan](https://doi.org/10.1111/j.0081-1750.2004.00150.x) distinguish spatial exposure and evenness. [Roberto](https://arxiv.org/abs/1508.01167) develops divergence-based comparisons. They motivate reporting local, aggregate and scale-specific results together.
- Research on [mobility and experienced segregation](https://www.nature.com/articles/s41467-021-24899-8) and [travel behaviour across neighbourhoods (2025)](https://www.nature.com/articles/s41467-025-66585-z) uses movement beyond an assigned workplace. Time at a venue and overlap of visits require additional observations. This implementation measures potential exposure in place-based tables.
- [Jin et al. (2026)](https://doi.org/10.1016/j.apgeog.2026.104050) use spatial autocorrelation of residential migration flows. Here each link joins a residence and a workplace in one snapshot. The longitudinal component compares distributions without assigning individual migration trajectories.

With $H$ home zones, $D$ work zones and $G$ groups, the dense input uses $HDG$ counts. Computing endpoint profiles and the information decomposition takes $O(HDG+(H+D)G^2)$ work. For $L$ locations a dense context kernel needs $O(L^2)$ space and $O(L^2G+LG^2)$ work. A crosswalk touches every pair of positive destination weights per input cell. The assignment baseline needs $O(HDG^2)$ plus the total hypergeometric support summed. `max_terms` defaults to ten million nondegenerate support points. Exceeding it throws `std::length_error`. The both-margin network has $H+D+2$ nodes and one middle edge per positive link. Successive shortest paths can require as many augmentations as the focal count, followed by at most $H+D$ passes through the residual links for prices. Use modest geographies for dense calculations. Invalid counts, shapes, kernels and missing support throw `std::invalid_argument`. Extreme dynamic ranges may require rescaling the continuous tables.

## Reproduction

From the repository root with foundation submodules available, run the C++ checks offline.

```sh
b=build/urban-sorting
cmake -S domains/urban-science -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2 --target check_urban_segregation \
  check_urban_segregation_assignment check_urban_segregation_bounds \
  check_urban_segregation_change example_urban_rhode_island
ctest --test-dir "$b" --output-on-failure -R '^check_urban_segregation'
```

The four [test programs](tests/) compare both information chain rules in 100 random cities, every label assignment in a 360-outcome example, every two-by-two capacity pattern with zero through two jobs per link, additional small integer allocations, and six substitution orders for each outcome on 50 random pairs. They check damaged certificates, disjoint supports, large offsets, empty places and directed kernels.

The optional comparison uses Python 3.10 or newer with NumPy, pandas, SciPy and curl. It was tested with NumPy 2.1.3, pandas 2.2.3 and SciPy 1.15.3. The [script](examples/rhode_island.py) includes SHA-256 hashes for both main files, both auxiliary files and the Gazetteer. It refuses other versions. Omit `--fetch` for local copies.

```sh
python3 domains/urban-science/segregation/examples/rhode_island.py \
  "$b/data" --fetch --exe "$b/example_urban_rhode_island"
```

The [C++ example](examples/rhode_island.cpp) reads aggregate tables and distances on standard input. The Python script verifies **1,002 quantities**. It recomputes information from separate entropies, chance expectations from log binomial coefficients, exposure from covariance matrices, score covariance from explicit pair probabilities, change via six permutations and all 16 bound endpoints by sparse continuous linear programming with HiGHS. It also recomputes county totals independently from the block records. The checks compare implementations on the same public releases. They cannot validate the releases against undisclosed job records.
