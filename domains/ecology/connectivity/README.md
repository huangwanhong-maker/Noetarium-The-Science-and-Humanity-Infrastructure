# Habitat connectivity and movement with a deadline

A route can have low resistance and seldom be reached in time. Start with the question that defines connectivity for your study.

| Question | C++20 entry point | Quantity |
| --- | --- | --- |
| How much habitat is accessible from another patch? | [Patch metrics](include/ecology/connectivity/patches.hpp) | Integral and probability indices, equivalent connected area, contribution of each patch |
| How do alternative paths affect a connection? | [Circuits](include/ecology/connectivity/circuits.hpp) | Shortest costs, effective resistance and cumulative current |
| Which routes reach a destination before a deadline? | [First arrival](include/ecology/connectivity/passage.hpp) | Arrival mass, distribution of steps, visits, traversals, cost and reward moments |
| Do successful routes suggest selection against high costs? | [Trace likelihood](include/ecology/connectivity/traces.hpp) | Conditional likelihood, information and profile support on a bounded parameter interval |
| Which improvements would help across alternative models? | [Corridor comparison](include/ecology/connectivity/corridors.hpp) | Contact probability, feasible portfolios, minimum gain and worst regret |

The [Augusta study](augusta.md) combines mapped cover with hypothetical movement models and treatments. Link `ecology::connectivity`. The checks and the library work without downloads.

## A walk with two possible first arrivals

```cpp
#include <ecology/connectivity/corridors.hpp>
#include <ecology/connectivity/traces.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace ecology::connectivity;
  Passage p{{1,0}, {1}, {{0,0,.6,1}, {0,1,.4,2}}, 2};
  auto r = passage(p,0).value();
  std::cout << std::exp(r.log_mass) << ' ' << r.steps << '\n';
  const Trace fast{0,{1}}, slow{0,{0,1}};
  auto fit = fit_passage(p,std::array{fast,fast,fast,slow},4.,.5);
  std::cout << fit.beta << ' ' << fit.information << '\n';
  auto menu = compare_corridors({{p,.3},{p,1.}}, {{{0},.5,1},{{1},.5,1}},1);
  std::cout << menu.plans[menu.robust].mask << '\n';
}
```

The two routes have proposal mass 0.4 and 0.24. At zero penalty, 64% arrive and their average duration is 1.375 steps. Observing three direct trips and one with a loop gives an estimated penalty of $\log(1.8)$. A reduction on entry to site 1 helps every successful route, so the chosen mask is 2.

## What the model conditions on

Use `movement` to build a walk on a `ResistanceGrid`. Four or eight neighbors are available. Select a uniformly random passable neighbor or weight neighbors by inverse edge resistance. Each edge costs length times the mean of its endpoint resistances. Length includes `cell` and a diagonal factor of $\sqrt2$ where applicable. As in `circuits` a diagonal can cross the corner between two blocked cells. Use four neighbors or explicit `Move` records if that is inappropriate. Infinite resistance is a barrier. Removing a cell while building the proposal redistributes choices among the remaining neighbors.

Use `Passage` directly for a directed network. Give a normalized distribution of starting sites, unique absorbing targets, labelled arcs and a maximum number $T$ of steps. Parallel arcs, loops, zero step costs and incomplete outgoing rows are allowed. Missing probability leaves the study. A trajectory that starts at a target succeeds at time zero. Reaching any target stops the path, even if outgoing arcs are present.

For a path $w$ with first arrival by $T$ let $P(w)$ be its proposal probability, including the origin, and $C(w)$ its summed cost. Set

$$
Z(\beta)=\sum_w P(w)e^{-\beta C(w)},\qquad
Q_\beta(w)=P(w)e^{-\beta C(w)}/Z(\beta).
$$

The penalty $\beta$ has units of inverse cost. If $e^{-\beta c}$ is an independent survival probability on each step, $Z$ is the probability of timely arrival. With an abstract resistance calibration $Z$ is a **weighted path sum**. Compare its relative changes under declared settings. Neither interpretation supplies movement rates in a real population without a proposal, a time scale and a calibrated cost model.

The [randomized shortest path literature](https://www.sciencedirect.com/science/article/pii/S0378437113008479) relates path cost, likelihood and distance. [Field applications](https://pubmed.ncbi.nlm.nih.gov/25950737/) combine step selection and randomized routing. [Kivimäki, Van Moorter and Saerens](https://doi.org/10.1088/2632-072X/ad4841) study network perturbations. Here the **finite step limit** enters every normalizer. At zero penalty the conditional law keeps the timely successes only. Increasing the penalty concentrates it on least-cost successful walks within that limit.

### Numerical method

Let $h_t(i)$ be the total arrival weight from site $i$ in at most $t$ steps. Set $h_t=1$ at targets and $h_0=0$ elsewhere. At a nonterminal site,

$$
h_t(i)=\sum_{e:i\to j}p_e e^{-\beta c_e}h_{t-1}(j).
$$

The code accumulates the recursion in log space. `log_arrival` uses two layers. `passage` retains them all, weights starting sites by $h_T$, and multiplies each transition by $e^{-\beta c_e}h_{t-1}(j)/h_t(i)$ where $h_t(i)>0$. This sequential conditional law follows by cancellation of the intermediate $h$ factors. A walk with no possible success returns negative infinity from `log_arrival` and an empty optional from `passage`. A positive but extremely small mass can have a finite logarithm even when exponentiation gives zero.

`visits` includes the first and final sites, counting repeat visits in full. `traversals` counts each arc in input order. `first_hit`, `origins` and `destinations` are probability distributions **among successes**. To find the probability that a route touches any member of a set at least once, call `contact`. It suppresses the set without redirecting its incoming mass and returns $1-Z_{\rm avoiding}/Z$. This can differ substantially from the sum of the visit counts.

For an optional additive reward $R$ specified per arc, the recurrence merges centered moments of paths arriving at the same site and time. It gives

$$
-(\log Z)'=E_Q C,\qquad (\log Z)''=\operatorname{Var}_Q C,
\qquad (E_Q R)'=-\operatorname{Cov}_Q(R,C).
$$

If an intervention changes step costs so that the path cost becomes $C-\alpha R$, the first two derivatives of $\log Z$ with respect to $\alpha$ at zero are $\beta E_Q R$ and $\beta^2\operatorname{Var}_Q R$. This calculation holds the proposal fixed. Changing its probabilities requires a separate comparison.

### Traces and decisions

`fit_passage` uses complete independent first-hitting paths observed conditional on success. Each trace gives an origin and a sequence of **arc indices**. The conditional log likelihood for $n$ traces is $\sum\log P(w)-\beta\sum C(w)-n\log Z$. Its score is $n(E_Q C-\bar C)$, a nonincreasing function. The routine brackets the maximum and the requested log likelihood drop over $[0,\mathrm{cap}]$. Equal attainable path costs yield zero information and the entire interval. A maximum on the upper boundary can reflect separation. Check a wider interval. Support defined by a chosen drop has no automatic coverage guarantee. For fixed release sites fit with those sites fixed in `start`. Variable detection, incomplete tracks or censoring beyond the declared deadline require a different observation law.

`compare_corridors` enumerates affordable subsets of at most 20 nonoverlapping actions. One bit per action in input order encodes a plan. Each action discounts every entry into its sites, including repeated entries. It has no effect on the starting position itself. Each scenario must have the same site numbering and positive baseline mass. For feasible plan $a$ in scenario $s$, $g_{as}=\log Z_{as}-\log Z_{0s}$. `robust` indexes a plan maximizing $\min_s g_{as}$. `minimax` minimizes $\max_s(\max_b g_{bs}-g_{as})$. Exact ties favor lower spending and then the smaller mask. Check near ties explicitly and report absolute baseline mass as well as improvement ratios.

For $N$ sites, $E$ arcs and deadline $T$, a single calculation costs $O(T(N+E))$. The full conditional table allows at most 16 million site-time entries. The rolling calculation uses $O(N+E)$ space. Both limit the deadline to one million. Enumeration repeats the rolling solve for each feasible plan and scenario. Extremely large costs can lose resolution in log ratios. The routine checks flow conservation, finite moments and probability inputs. Test different resolutions, origins, neighborhood rules and time limits before interpreting the output.
