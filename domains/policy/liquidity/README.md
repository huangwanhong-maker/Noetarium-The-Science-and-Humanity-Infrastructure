# Can the reserve pay the bills before assistance arrives?

An annual total can hide an early cash shortage. In the
[southeast Florida example](rainfall.md), three wet days in May 2020
produce **46.5 units** of modeled obligations. With a reserve of 36.6,
an undrawn line of 53.6 and 20 in later receipts, the program still needs
**9.9 units** of emergency borrowing. Both other sources arrive too late.
Only the rainfall is observed.

Use the C++20 target `policy::liquidity` to replay dated obligations or
size reserves and a contingent credit line before the season. Choose a
single contract and a common set of cost terms for each optimization.
Coverage can be exhausted by an earlier event and restored for a price.
The optimization considers **whole seasons**, preserving the ordering of
storms, declarations, deadlines and settlements within each scenario.

| Question | Tool |
|---|---|
| What do different layers pay in one event? | [Risk management financing](../../risk-management/financing/) |
| What is the best monitoring and response rule? | [Pathways](../pathways/) or [commitment](../commitment/) |
| Was cash available on each due date, and when did cover run out? | [`ledger.hpp`](include/policy/liquidity/ledger.hpp) |
| How much reserve and credit minimize adverse tail cost? | [`design.hpp`](include/policy/liquidity/design.hpp) |

## Replay an event sequence

```cpp
#include <policy/liquidity/ledger.hpp>
#include <iostream>

int main() {
  using namespace policy::liquidity;
  Year year{10, 3, {{1,15.}, {3,11.}, {8,30.}}, {{1,1.}, {2,2.}, {3,2.}}};
  Cover contract{0.,2.,10.,4.,.25,2.,5};
  Costs costs{.1,.05,.04,.20,.001,.002};
  Schedule season(year, contract);
  auto a = replay(season, {10.,12.}, costs);
  for (auto row : a.entries)
    std::cout << row.day << ' ' << row.cash << ' '
              << row.draw << ' ' << row.emergency_draw << '\n';
  std::cout << season.payout() << ' ' << season.curtailed() << ' '
            << a.financing << ' ' << a.cost << '\n';
}
```

The reserve begins at 10. The line of 12 opens on day 3, including that
day. Both draw sources remain outstanding through day 10.

| Day | Need | Receipt less restoration price | End cash | New line draw | New emergency draw |
|---:|---:|---:|---:|---:|---:|
| 0 | 0 | 0 | 10 | 0 | 0 |
| 1 | 15 | 0 | 0 | 0 | 5 |
| 3 | 11 | 0 | 0 | 11 | 0 |
| 6 | 0 | 4 | 4 | 0 | 0 |
| 7 | 0 | 9 | 13 | 0 | 0 |
| 8 | 30 | 0 | 0 | 1 | 16 |

Events indicate 5, 10 and 10 of gross payouts. The first consumes 5
of the initial 10 and restores 4, leaving 9 available. The second uses
all 9 and the third receives zero. The total payout is 14 and the amount
curtailed is 11. Booking uses capacity immediately even when earlier cash
is still in transit. The restoration price of 1 is paid when the first
claim settles. Outstanding borrowing totals 156 unit-days, including 77
emergency unit-days. Financing charges are 5.83. The overall cost is 52.43.

### Inputs and conventions

* `Year{horizon, unlocked, needs, occurrences, extra_delay}` uses integer
  dates starting at 0. `horizon` includes the settlement tail and must
  cover every receipt and obligation. Use `std::nullopt` if the line
  never opens. Its activation rule must be based on information then
  observable. Needs are nonnegative. Each occurrence carries a finite
  index and must be submitted in booking order, including ties.
* `Cover{trigger, exhaustion, limit, restoration, restore_rate, premium, lag}`
  pays zero below its trigger, climbs linearly and reaches its per-event
  limit at exhaustion. Initial capacity is the same limit. Each paid
  amount is automatically restored up to the unused restoration allowance.
  The annual gross ceiling is therefore `limit + restoration`. The charge
  per unit restored is `restore_rate`. Fixed premium is paid separately
  before the season. Both transfer and restoration charge clear after
  `lag + extra_delay` days. `Cover{}` gives no cover.
* `Schedule::bookings()` distinguishes indicated and actual payouts.
  `curtailed()` sums the difference. The contractual index may itself
  diverge from the actual obligations. This basis risk is distinct from
  both curtailment and delay. An excess payout remains available as cash.
  No indemnity cap on actual loss is assumed.
* `Capacity{reserve, line}` is committed before any event. All same-date
  receipts and bills clear together. Draw only as needed, first from the
  enabled line, then through extraordinary borrowing. This fallback is a
  modeled funding source. Its draw measures what the planned sources could
  not meet on time. If it is unavailable, positive draws identify funding
  gaps. Rerun with a hard cap to assess feasibility.
* `Costs{holding, commitment, draw, extra_draw, daily, extra_daily}` gives
  nonnegative charges per unit. The first two apply to the chosen reserve
  and line even in a quiet year. The next two charge all principal drawn
  and an additional amount for emergency borrowing. The last two likewise
  charge unit-days of outstanding debt. Daily charges are simple, with
  each clearing balance held until the next date. A draw on the closing
  date incurs the draw charge and zero unit-days.
* All amounts share one currency and price basis. The setup budget for
  holding cost, commitment fee and premium is separate from response cash.
  Reserve balances can be recovered and debt principal is repaid externally
  at the horizon. There is no interim refinancing, replenishment from the
  regular budget, interest on positive balances, general-equilibrium cost,
  exchange-rate change or multiyear interaction. Charging principal again
  in the objective would count the same spending twice.

### Why the same replay gives a convex cost

Write $D_t$ for cumulative needs plus restoration charges less receipts,
with the opening reserve excluded. Define $U_t$ as its largest positive
value before line access up to $t$, and $V_t$ as the corresponding maximum
on or after access. An empty maximum is zero. With reserve $R$ and
nonrevolving line $C$, total and emergency principal outstanding are

$$
B_t=\max(0,U_t-R,V_t-R),\qquad
E_t=\max(0,U_t-R,V_t-R-C).
$$

At each date, cash is $R+B_t-D_t$, and the line balance is $B_t-E_t$.
Before activation, all borrowing is emergency borrowing. After activation,
new peaks first increase the line balance. Once that balance reaches $C$,
further peaks require emergency borrowing. Because neither balance can be
repaid early, later transfers can cover new bills but cannot undo earlier
borrowing. These identities also show that drawing early cannot improve
the score with the stated nonnegative charges and continuous access after
unlocking. Each prefix already has the smallest feasible total and
emergency balances.

For costs $h,b,d,e,f,g$ in constructor order, premium $P$ and maturity $T$,
the total cost on a path is

$$
L(R,C)=D_T+P+hR+bC+dB_T+eE_T+
  \sum_t (f B_t+g E_t)\,\Delta t.
$$

Every maximum is of affine functions of $R,C$. With nonnegative
multipliers their sum is convex and piecewise linear. `support` returns
a global affine lower bound touching this cost at a chosen capacity by
selecting one active term in each maximum. `replay` separately simulates
each day's actual cash movements.

## Size a reserve and line

```cpp
#include <policy/liquidity/design.hpp>
#include <iostream>

int main() {
  using namespace policy::liquidity;
  std::vector<Schedule> seasons;
  for (double need : {0.,12.,25.,45.})
    seasons.emplace_back(Year{12,2,{{1,.4*need},{4,.6*need}},{}});
  Ambiguity a{{.4,.3,.2,.1},
              {{0,1,1,1},{1,0,1,1},{1,1,0,1},{1,1,1,0}}, .075, .5};
  Costs costs{.15,.08,.10,.30};
  auto plan = design(seasons,costs,Limits{25.,20.},a);
  if (!plan) return 1;
  std::cout << plan->capacity.reserve << ' ' << plan->capacity.line << ' '
            << plan->lower << ' ' << plan->upper << '\n';
}
```

Both upper limits bind. The optimal reserve is 25 and the line is 20.
The verified worst upper-half cost is 34.8. There can be multiple
optimal capacities and several maximizing laws.

`Limits{max_reserve, max_line, setup, emergency}` sets two finite capacity
limits. The last two default to infinity. The setup cap bounds
$P+hR+bC$. The emergency cap $H$ requires $R\ge U_T-H$ and
$R+C\ge V_T-H$ in **every** listed destination even when a probability
restriction excludes that path. A cap of zero rules out any extraordinary
borrowing. The feasible region is a polygon, potentially a line or point.
`design` returns an empty optional for an empty feasible region. Invalid
inputs and unresolved numerical solves throw exceptions.

## Distributional uncertainty over seasons

The row probabilities $p_i$ in `Ambiguity` sum to one. A nonnegative
cost $c_{ij}$ moves a unit of source mass $i$ to destination history $j$.
Each row must have a zero-cost destination. Additional columns can include
a delayed settlement regime, an observed season from another period, or
a separately justified stress scenario. The cost matrix need not be
symmetric. With a metric on a shared support this is a finite Wasserstein
ball. With zero diagonal and unit off-diagonal cost it is a total
variation ball. Neither construction supplies a statistical confidence
level without a calibration argument.

Let $\rho$ be `radius` and $\alpha$ be `fraction`, the upper-tail mass.
For $\alpha=1$ the criterion is worst expected cost. For $\alpha=0.05$
it averages the highest 5%, splitting probability atoms as needed.
The adversary selects mass $m_{ij}$ for this tail. It obeys

$$
m_{ij}\ge0,\quad \sum_j m_{ij}\le p_i,\quad
\sum_{ij}m_{ij}=\alpha,\quad \sum_{ij}c_{ij}m_{ij}\le\rho.
$$

Every such allocation can be completed to a full law by sending the
remaining row mass to its zero-cost destination. Conversely any feasible
law and any selected tail imply such an allocation by taking the required
fraction of each destination's incoming flows. The exact objective is
therefore the maximum of $\sum_{ij}m_{ij}L_j/\alpha$. This uses the
[expected shortfall convention for discrete losses](https://sites.math.washington.edu/~rtr/papers/rtr187-CVaR2.pdf)
and finite transport duality, related to [Mohajerin Esfahani and Kuhn's
Wasserstein optimization](https://optimization-online.org/wp-content/uploads/2015/05/4899.pdf).

### Verify the optimization

Each generated LP column assigns some tail mass to one source, one
destination and one affine lower bound on the destination cost. The
restricted master maximizes the minimum of the resulting affine total
over all capacity vertices. Dual weights on those vertices form a feasible
capacity. This representation uses the vertices to describe one
continuous capacity choice. No randomized purchase is needed.

* `transport` is a full source-by-destination matrix. Its row sums are
  $p_i$. `tail` has the same shape and total $\alpha$. Each tail entry
  lies between zero and the corresponding full mass. `losses` gives
  $L_j$ at the returned capacity. The weighted tail score
  $\sum m_{ij}L_j/\alpha$ is a feasible adverse value there.
* Nonnegative column masses, trimmed for feasibility and completed at
  zero transport cost, produce a weighted affine `minorant`. Minimizing
  this plane over the feasible vertices yields `lower` for **all**
  capacities.
* For the candidate capacity, any threshold $\eta$ and nonnegative
  transport price $\lambda$ give a valid upper bound by LP duality,

$$
\eta+\frac{\lambda\rho+\sum_i p_i
  \max(0,\max_j\{L_j-\eta-\lambda c_{ij}\})}{\alpha}.
$$

The algorithm recomputes this expression for every destination to report
`upper`. It adds supports from the maximizing destinations and repeats
until the gap closes. `threshold` and `price` report the raw dual variables.
At differentiable points, sensitivity to radius is $\lambda/\alpha$.
Alternative support choices at ties can return different witnesses.

The [Lean proofs](../../../formal/lean/Noetarium/Mathematics/#disaster-liquidity-and-upper-tails) check the exact transport reduction and both bounds for supplied certificates. They include the nonuniform cost example from the C++ tests.

These are floating-point bounds. The default tolerance is
$2\times10^{-8}$ times a cost scale from the range of net outlays,
borrowing costs with zero reserve and line, and maximum setup fees.
At most 128 rounds are attempted by default. Capacity clipping allows
input rounding at the scale of machine precision. Keep meaningful finite
caps and well-scaled costs. Check nearly tied packages and very small
tail probabilities at higher precision. The dense master is intended
for moderate scenario tables. Each separation pass scans the table and
the dated records. The [offline checks](tests/check_liquidity.cpp) include
cash identities, a comparison with exhaustive searches over kink locations
and separate total variation calculations. The [public example](rainfall.md)
verifies the results with two independent linear programs.

## Research and use

[Clarke et al. (2017)](https://doi.org/10.1057/s41288-017-0064-1)
compare the costs of financing disaster obligations across instruments.
Here, exposure to multiple events, a finite annual limit and the timing
of payments can change those comparisons even with the same annual need.
The [CCRIF 2023–24 report, p. 26](https://www.ccrif.org/sites/default/files/publications/annualreports/CCRIFSPC-Annual-Report2023-2024-December2024-compressed.pdf#page=26)
describes an endorsement restoring coverage after exhaustion. This model
uses automatic proportional restoration on each booking. Actual event
definitions and reinstatement terms require contract-specific modeling.

[Recent research on parametric protection under binding budgets](https://doi.org/10.1111/jori.70070)
examines tradeoffs among coverage forms and basis risk. The
[World Bank's 2026 Jamaica case](https://www.worldbank.org/en/news/feature/2026/03/09/when-the-storm-hits-cash-is-not-a-constraint-jamaica-s-approach-to-disaster-financing)
describes rapid access to prearranged funding. The [2026 Independent
Evaluation Group assessment](https://ieg.worldbankgroup.org/evaluations/managing-disaster-related-fiscal-risks-shock-prone-world)
also highlights institutional conditions for effective contingent lending.
For an applied study, document actual access conditions, settlement rules,
missed triggers, funding restrictions, debt capacity and what happens to
services if a fallback draw is impossible. Compare against the option of
reducing the obligations through prevention. This model addresses timing
and fiscal cost only. It does not estimate avoided damage or recommend a
product.
