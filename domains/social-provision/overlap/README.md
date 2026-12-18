# What do reported rates reveal about overlapping needs?

A water table says that 40% of residents lack access. A sanitation table gives 50% for the same people. Anywhere from zero to 40% may lack both. The reach of a package depends on the unreported overlap.

`social_provision::overlap` is a C++20 header library for small binary tables. It accepts separate rates, joint reports, ranges and threshold counts. Each bound on a population average comes with a distribution attaining it. The [World Bank workbook study](mpm.md) shows what remains uncertain even when a published multidimensional headcount is known.

## Start with two reported rates

```cpp
#include <social_provision/overlap/information.hpp>
#include <iostream>

int main() {
  using namespace social_provision::overlap;
  Laws people(2);
  people.observe(people.event(1), .40);
  people.observe(people.event(2), .50);
  auto both = people.event(3);
  auto range = bounds(people, both);
  auto among = conditional(people, people.event(2), people.event(1));
  auto ask = diameter(people, both, {{people.event(1, 2), .02}});
  std::cout << range.lower.value << " " << range.upper.value << "\n";
  std::cout << among.lower.value << " " << among.upper.value << "\n";
  std::cout << ask.width << "\n";
  return !people.accepts(range.upper.mass);
}
```

The first pair is 0 and 0.4. Among people lacking water, the fraction also lacking sanitation ranges from 0 to 1. Asking for the population share without water **but with sanitation**, within an absolute error of 0.02, leaves at most 0.04 of uncertainty about the joint share.

## Common population and sharp bounds

In [laws.hpp](include/social_provision/overlap/laws.hpp), bit `j` of a pattern represents deprivation `j`. Pattern zero has none. `event(present, absent)` requires every bit of the first mask and excludes every bit of the second. Other bits are unrestricted. A `Values` score has one number in $[-1,1]$ per pattern. Express percentages as fractions. Reports must use a common population, reference period and unit of observation. For rates within subgroups, first form joint masses or encode a conditional contrast.

For $d$ indicators, let $p$ contain the $2^d$ unknown pattern shares. The identified set is

$$
P=\{p\ge0:\ 1^\top p=1,\quad \ell_i\le s_i^\top p\le u_i\}.
$$

Each call to `observe` adds one such row. Use a point only if its value is treated as known. An unreported quantity needs no row. Use intervals for rounding or simultaneous measurement bounds. For example, $P(A\mid B)\ge c$ gives $P(A\cap B)-cP(B)\ge0$. Add a positive lower bound on $P(B)$ if the condition requires the subgroup to exist.

`bounds` minimizes and maximizes a score over $P$. Any feasible mass vector defines a population distribution with those reports. Mixing two endpoint distributions attains the intermediate averages. This gives sharp bounds under exactly these restrictions. Other constraints on admissible households, age eligibility, shared survey error or regional composition can change them. The returned populations are mathematical witnesses. They contain no identified individuals.

`conditional` bounds the mean of a score $g$ on a binary event $b$ over laws with positive event probability. Substitute $z=p/(b^\top p)$. The denominator becomes $b^\top z=1$, and each report becomes $\ell_i 1^\top z\le s_i^\top z\le u_i1^\top z$. Optimize $(g\odot b)^\top z$, then recover $p=z/(1^\top z)$. This also works when the minimum unconditional event mass is zero but a positive value is feasible. If all feasible laws give zero event mass, the conditional program is infeasible.

## Counting and decomposition

In [deprivation.hpp](include/social_provision/overlap/deprivation.hpp), `CountingRule` uses **positive integer points** to compare the deprivation score to an inclusive cutoff without rounding. Divide by the total points only after identification. With normalized score $c$ and threshold indicator $h$,

* `headcount()` scores $h$. Its mean is $H$.
* `adjusted()` scores $hc$. Its mean $M_0$ combines incidence with intensity. `conditional(s, rule.adjusted(), rule.headcount())` gives the range of intensity among those counted.
* `adjusted(mask)` keeps the original threshold test and uses just the selected indicators in the censored score. Disjoint contributions add for the same law. Adding their separate upper bounds can exaggerate what is attainable.
* `release(mask)` counts threshold exits when all selected deficits are cleared and everything else stays fixed. `allocation(mask)` averages incremental exits over all service orders using subset weights $k!(d-k-1)!/d!$ for a package of size $d$. The calculation counts pivotal orders in integers and divides once per indicator and pattern. These Shapley contributions sum to the package effect on each pattern, including substitutions and complementarities.

This follows the [Alkire–Foster counting framework](https://multidimensionalpoverty.org/chapter-5/). Thresholds, indicators, population weights and service scenarios are choices. A mechanical change in a score need not imply a causal improvement in welfare. The [joint-distribution discussion](https://multidimensionalpoverty.org/chapter-2/) explains why one indicator per data source generally leaves important overlaps unknown. `independent` constructs one product distribution for comparison. Check its compatibility with additional reports.

## Which new statistics would help?

In [information.hpp](include/social_provision/overlap/information.hpp), a future report of score $a_j$ has absolute error at most $e_j$. Consider two distributions $p,q$ compatible with the existing reports. They could give the same future reading exactly when $|a_j^\top(p-q)|\le 2e_j$ for each question. `diameter` maximizes the difference in target means between two such distributions. The reported midpoint readings are attainable from both of them. They exhibit the worst remaining width after publication.

`design` compares every affordable subset including no new information. A smaller width is better. Equal widths within numerical tolerance favor lower cost and then first encounter. A zero improvement means that some future reading can leave the original ambiguity intact. An actual reading may be informative. The criterion assumes bounded error in each released statistic and has no prior over potential datasets. It does not incorporate disclosure thresholds, correlations between release errors or random sample size. Those restrictions require changing the feasible set.

## Choosing an action without inventing the missing table

In [regret.hpp](include/social_provision/overlap/regret.hpp), give each alternative a benefit in $[0,1]$ on every pattern. `regret` evaluates a fixed action or probability mixture $x$ by

$$
R(x)=\max_j\max_{p\in P}p^\top\left(g_j-\sum_i x_i g_i\right).
$$

Taking the best and worst ends of separate benefit intervals would allow the two choices to face different people. Here the same $p$ applies to both. A reported worst-case distribution and rival witness the regret. Benefits should already reflect any common objective and resource constraints. A lottery selects **one alternative independently of the unknown table**. Entries must lie in $[0,1]$ and sum to one within $10^{-9}$. The calculation normalizes accepted entries by their sum before comparing scores. A divisible implementation requires a separate physical argument for linearity.

`minimax` starts with an unrestricted probability simplex and a nonnegative regret variable. Each new worst-case witness adds a linear lower bound on regret for every mixture. The finite master problem supplies a lower bound on the optimum. Re-evaluating the proposed mixture over all compatible distributions supplies an upper bound. The routine requires the gap to close and throws if its iteration budget expires.

## Verification and scope

[Lean proofs](../../../formal/lean/Noetarium/Mathematics/OverlapCertificates.lean) establish the four-cell construction, shared-reading criterion, six-indicator cutoff and adversarial lower bound for exact arithmetic. The dense Calx simplex implementation solves the finite programs. Each solve checks nonnegative masses, row residuals, dual signs, reduced costs and primal–dual agreement with absolute tolerance $2\times10^{-8}$. These are floating-point consistency checks. Rare conditioning events and incompatible rounded reports warrant particular care. Invalid input raises `invalid_argument`, infeasibility raises `domain_error`, and failed numerical audits raise `runtime_error`. The implementation limits dense tables to ten indicators and 128 reports, menus to 64 actions or survey items and exhaustive design to 65,536 affordable subsets. Time and storage grow exponentially in the number of binary indicators.

The tests include analytic Fréchet bounds, conditional populations, exact order enumeration, sharp ambiguity witnesses and adversarial decision games. The [empirical check](mpm.md) also solves the randomized choice from the adversary's perspective. For larger models see the [moment restrictions and optimal transport approach](https://economics.yale.edu/sites/default/files/2025-03/FanPassShi_Partial_Identification_via_OT.pdf) and the 2026 [preprint on entropy-regularized partial identification](https://arxiv.org/abs/2609.40156). Smoothing can change endpoints. Any scalable approximation should report its objective error separately from the uncertainty left by the observations.
