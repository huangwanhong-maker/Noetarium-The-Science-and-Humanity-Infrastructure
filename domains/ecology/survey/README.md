# How many species will a survey record?

Two landscapes have two species and two plots each. In one, both species live on the same plot. In the other, each lives on a different plot. Sampling one random plot yields one species **on average** in both cases. In the first landscape the outcome is zero or two. In the second it is always one. Incidence frequencies alone cannot distinguish them.

This module keeps the plot identities. It calculates the distribution of survey results under repeated detection attempts, shared visit failures and stratified sampling without replacement. Use it to compare plans on a **specified finite set of plots**. The [Dutch meadow example](dune.md) examines all 1,048,576 subsets of 20 field plots and compares the cost of protecting rare records.

Link `ecology::survey` in C++20. The headers use only the standard library.

| Question | Interface |
|---|---|
| How much variation comes from the plot sample and how much from incomplete observations? | [`assess`](include/ecology/survey/accumulation.hpp) |
| Will a particular set of species all be recorded? | [`recovery`](include/ecology/survey/risk.hpp) |
| How should a fixed budget be divided among strata and visits? | [`allocate`](include/ecology/survey/design.hpp) |

## What constitutes a record?

```cpp
#include <ecology/survey/accumulation.hpp>
#include <iostream>

int main() {
  using namespace ecology::survey;
  Stratum together{Plot{{1,1}}, Plot{{0,0}}};
  Stratum apart{Plot{{1,0}}, Plot{{0,1}}};
  for (const auto& group : {together,apart}) {
    auto survey = assess({group}, species(2), {{1,1}});
    std::cout << survey.mean << ' ' << survey.site_variance << ' '
              << survey.observation_variance << '\n';
  }
}
```

The two rows are `1 1 0` and `1 0 0`. A plot with no records must remain in the sampling frame if it could have been selected.

* A `Frame` holds one or more strata. A `Stratum` is a list of plots. Each `Plot{detection,availability}` has one conditional probability per taxon and one probability of a usable visit. A structural absence has probability zero. A usable visit has probability one by default.
* A `Plan` contains one `Effort{plots,visits}` per stratum. Take the indicated number of distinct plots uniformly without replacement and attempt the indicated number of visits on each. Different strata are sampled independently. Zero plots and a positive number of visits mean that stratum is skipped.
* A `Feature{taxa,weight}` receives its positive weight once when **any** of its zero-based taxon columns is recorded. `species(n)` gives unit weights to individual taxa. Features may overlap. A branch of a known rooted tree can be represented by its descendant taxa and positive branch length. The resulting weighted score measures the total length of branches represented on paths to the root. The tree and lengths must be supplied externally.

Within each usable visit detections of taxa are conditionally independent. Different visit attempts are independent given their plots. All taxa on an unusable visit are missed together. Availability can vary across plots. For a field day lost across several plots, use distinct scenarios for that shared interruption. Independent per-plot failures would understate dependence.

A probability attached to a plot is the probability of recording that taxon in **one usable visit to that fixed plot**. It should not combine uncertain occupancy and conditional detection into a single probability and then be reused on successive visits. A latent absence persists across visits. For fitting that distinction, see [dynamic occupancy](../occupancy/). The code assumes no false positives, closure during revisits, fixed taxon identities and known observation probabilities for each scenario.

## Exact moments for a finite frame

For feature $A$ and plot $i$, let $p_{it}$ denote the detection probability for taxon $t$ conditional on a usable visit, $u_i$ visit availability and $r$ the number of attempts. The chance of at least one record of this feature on that plot is

$$
a_i(A)=1-\left[1-u_i\left(1-\prod_{t\in A}(1-p_{it})\right)\right]^r.
$$

The code uses `log1p` and `expm1` for small probabilities on repeated attempts. Let $H(i,j)$ be the chance of recording the feature in a uniform sample of $j$ plots from the first $i$. A proportion $j/i$ of these samples include the last plot. Hence, writing $x\oplus y=x+y-xy$,

$$
H(i,j)=(1-j/i)H(i-1,j)+(j/i)\bigl[H(i-1,j-1)\oplus a_i(A)\bigr].
$$

Start with $H(i,0)=0$. Within a stratum the code updates the sample sizes in descending order, avoiding large binomial coefficients. Combine independent strata by the same union operation. For one stratum with perfect detection on $K$ occupied plots among $N$, this gives the familiar $1-\binom{N-K}{j}/\binom{N}{j}$. The expectation in this special case is the sample-based rarefaction curve studied by [Colwell, Mao and Chang (2004)](https://doi.org/10.1890/03-0557).

### Separating plot selection from observation

Let $P_A$ and $P_B$ be the two recording probabilities and $U$ the chance of recording any taxon in $A\cup B$. The covariance of their indicators is $P_A\oplus P_B-U$.

Repeat the calculation for two independent observation campaigns on **the same sample of plots**. The per-plot union probability in these campaigns is $a_i(A)\oplus a_i(B)$, even where features share taxa. Call the resulting union probability $U^*$. By conditional independence of the two campaigns and the law of total covariance,

$$
\operatorname{Cov}_{\rm plots}=P_A\oplus P_B-U^*,
\qquad
\operatorname{Cov}_{\rm observation}=U^*-U.
$$

The first term describes how conditional means vary when different plots are chosen. The second averages the conditional covariance over plot samples. Multiply each pair by the two feature weights and sum over all ordered pairs, including the diagonal, to obtain the two score variances. The returned `covariance` matrix is the unweighted total covariance of feature indicators. Its off-diagonal entries may be negative.

```cpp
#include <ecology/survey/accumulation.hpp>
#include <iostream>

int main() {
  using namespace ecology::survey;
  Stratum plots{Plot{{0}},Plot{{1},.5}};
  auto s = assess({plots}, species(1), {{1}});
  std::cout << s.mean << ' ' << s.site_variance << ' '
            << s.observation_variance << ' ' << s.variance() << '\n';
}
```

Here a record requires both drawing the second plot and having a usable visit. Its probability is 0.25. The variance of 0.1875 comprises 0.0625 from plot selection and 0.125 from the observation process. A census eliminates the first source of uncertainty. This conditional interpretation is related to the distinction between conditional and unconditional spread in [vegan's species accumulation manual](https://vegandevs.github.io/vegan/reference/specaccum.html).

For $F$ single-taxon features and quotas $k_h$ in strata with $N_h$ plots, pairwise moment calculation takes $O(F^2\sum_h N_h(1+k_h))$ time and $O(F^2+\max_h k_h)$ working storage apart from inputs. Large overlapping features also require evaluating their unions. Extremely small covariance differences can be sensitive to floating-point cancellation. The implementation accumulates in long double and treats small negative roundoff in total component variances as zero.

## Complete recovery of a priority list

```cpp
#include <ecology/survey/risk.hpp>
#include <iostream>

int main() {
  using namespace ecology::survey;
  Stratum sites{Plot{{1,0}},Plot{{0,1}}};
  for (auto k : {1u,2u}) {
    auto result = recovery({sites}, species(2), {{k}});
    std::cout << result.all() << ' ' << result.detected_count[1] << '\n';
  }
}
```

With one plot the chance of recording both species is zero. Multiplying the two marginal probabilities would give 0.25. With both plots recovery is certain.

For a list of up to eight features, `recovery` computes the law over all possible missing subsets. Bit $j$ in a `missing_mask` index denotes that feature $j$ was missed. Entry zero, also available as `all()`, is the probability of missing none. `detected_count` gives probabilities for each number of features recorded, regardless of weight.

For each taxon, a detection marks every feature containing that taxon. Updating the probabilities of subsets as taxa are processed gives the conditional law for a usable visit. Add the common probability of a lost attempt to the empty set. To combine independent recordings, sum the products of probabilities for all pairs of subsets whose union is the requested subset. Binary exponentiation applies this operation across visits. The sampling recurrence then mixes the excluded and included cases, using subset union when the plot is included. Finally combine strata. All operations on these probabilities are nonnegative, so structural zeros and very small joint probabilities are preserved without subtracting nearly equal marginal terms.

For $L$ priorities a single union operation takes at most $4^L$ products. The limit of eight keeps the full calculation suitable for short priority lists. Use `assess` for larger lists when marginal probabilities or total moments are sufficient.

## Choosing visits under a budget

```cpp
#include <ecology/survey/design.hpp>
#include <iostream>

int main() {
  using namespace ecology::survey;
  Stratum good{Plot{{1,0}}}, poor{Plot{{.1,0}}}, second{Plot{{0,.6}}};
  std::vector<Frame> scenarios{{good,second},{poor,second}};
  Menu menu(2, {{{0},0},{{1},1},{{1,2},2}});
  auto free = allocate(scenarios, species(2), menu, 2);
  auto floor = allocate(scenarios, species(2), menu, 2, {.10,.50});
  for (auto& result : {free,floor}) {
    if (result.optimum) std::cout << result.optimum->worst << ' '
                                  << result.optimum->cost << '\n';
  }
}
```

The first stratum's detection probability varies by scenario. With two cost units, using both attempts in the second stratum protects an expected score of 0.84 but ignores the first species. A minimum chance of 10% for the first and 50% for the second requires one visit to each, with a worst expected score of 0.70.

Each `Option{effort,cost}` declares an effort and an integer cost **for that whole stratum**. Include a zero-plot option when a stratum can be skipped. Scenarios must use the same taxon columns and stratum sizes. All minimum probabilities, if supplied, must hold for each feature in every scenario. This constraint is marginal. Check joint success with `recovery`.

The search caches feature probabilities for each stratum and option, then enumerates menus with prefix budget pruning. It maximizes the smallest scenario mean. Ties favor the larger mean across equally weighted scenarios, then the lower cost, then menu order. The budget counts only declared costs. There is no automatic travel routing. The caller may encode field setup, travel and processing in the options. Search grows as the product of menu sizes. The default limit is one million attempted prefix extensions. Exhausting this limit throws `std::length_error`. With a complete search, an empty optimum means no plan was feasible. `within_budget` and `feasible` distinguish cost from detection constraints.

## Scope and further research

* [Tyche's incidence tools](../../../foundations/tyche/classes/include/tyche/classes/incidence.hpp) and [ecology's abundance comparisons](../biodiversity/include/ecology/biodiversity/biodiversity.hpp) estimate richness or standardize coverage when the species pool is incompletely sampled. This survey design assumes a finite frame and adds no species beyond the given columns.
* [Multi-species detection survey optimization (2025)](https://doi.org/10.1016/j.ecolmodel.2025.111169) studies the tradeoff between site establishment and survey effort. The finite menu here supports heterogeneous plots, externally specified costs, shared losses and scenario constraints. A larger portfolio question with named site selection and representation targets is covered by [conservation](../conservation/).
* [A 2026 study of beetle monitoring](https://doi.org/10.1016/j.ecolind.2026.115220) examines how detection and effort affect diversity indicators. [Stolf, Rigon and Dunson (2026 preprint)](https://arxiv.org/abs/2608.11180) study community sharing and discovery of unseen species under imperfect detection using Bayesian feature allocation. Their target includes uncertainty beyond this finite inventory.
* For uncertain occurrence or calibration, evaluate alternative frames separately. If justified scenario probabilities are available, a mixture variance combines the weighted mean of conditional variances with the variance of scenario means. The worst-case design criterion assigns no such probabilities.

The [tests](tests/) include direct enumeration of independent taxon outcomes, shared outages and plot choices for overlapping groups, plus constrained allocations and invalid designs. Run them with the [field example commands](dune.md).
