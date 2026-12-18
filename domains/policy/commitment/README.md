# Committing to a response rule under an unknown joint law

Should an agency commission early reports, and what can it promise each region when the same hazard may affect both? `policy::commitment` optimizes **one rule for every possible signal history**. It works with a set of plausible distributions over complete, correlated scenarios. A single distribution governs the whole horizon. Each action can change the available budget, the options still open, and what can be learned next.

The [Southwest example](examples/southwest.py) illustrates a failure of extrapolation. Under the stated uncertainty set and regional service limits, the best deterministic policy with monitoring has worst expected loss **3.64**, compared with **3.97** for a fixed plan. On the following decade of observed climate patterns the same hypothetical policies score **5.29** and **4.20** respectively. The later distribution falls well outside the assumed set. The estimates measure consequences of a stylized decision model. They provide no forecast or operational recommendation.

## When to use this model

| Question | Method |
| --- | --- |
| Which inputs tend to accompany service failures? | [Discovery](../discovery/) fits interpretable regions of a scenario ensemble. |
| Which fixed plans can withstand incomplete preferences or probability restrictions? | [Robustness](../robustness/) compares a submitted shortlist. |
| How should the plan change if the distribution can be distorted independently after every report? | [Pathways](../pathways/) uses nested risk, a deterministic policy and a possible cap on any breach. |
| Which monitoring and response rule works best when one unknown distribution over trajectories persists? | [Commitment](include/policy/commitment/solver.hpp) solves the resulting decision at the outset with separate bounds for multiple outcomes. |

The distinction can change the choice. Four equally weighted scenarios have losses 0, 0, 0 and 100. A report identifies the first or the second pair but there is no further choice. Under one total variation radius of 0.10 on the initial law, the worst expectation is 35. If adverse probabilities can instead be adjusted by 0.10 independently at the report and at the final conditional settlement, the value is $100(0.5+0.1)^2=36$. At a fixed price of 35.5 the nested model buys full protection and the single-law model declines it. The [test](tests/check_information.cpp) solves both choices.

### A report, a commitment and an oracle

Link the C++20 target `policy::commitment`. The report below is 80% accurate for either state. A wrong response costs 6 in one state and 3 in the other. No restriction on the two probabilities is imposed.

```cpp
#include <policy/commitment/solver.hpp>
#include <iostream>

int main() {
  using namespace policy::commitment;
  namespace pa = policy::pathways;
  const pa::Action a{"A", 0, 0, 0, {0., 6.}, {}, {}};
  const pa::Action b{"B", 0, 0, 0, {3., 0.}, {}, {}};
  const pa::Model base{{.5, .5}, {{{a, b}, {}}}, {}};
  const Problem p{base, Laws(2)};
  const auto tested = announce(p, {{"left", "right"}, {{.8, .2}, {.2, .8}}});
  for (auto mode : {Choice::deterministic, Choice::lottery}) {
    for (const auto& design : {suppress_reports(tested), tested, reveal_scenario(tested)}) {
      const auto result = solve(design, mode);
      if (!result.best) return 1;
      std::cout << result.best->audit.loss.adverse.value << " ";
    }
    std::cout << "\n";
  }
}
```

The deterministic row is `3 1.2 0`. Without information the agency chooses B. Responding to each report yields conditional losses 0.6 and 1.2. A perfect initial report eliminates both errors. The lottery row is `2 1 0`. Without reports, choosing A with probability one third equalizes the two losses at 2. With the report, follow it with probability five sixths and otherwise choose B. Both conditional losses then equal 1.

In the lottery model nature knows the **distribution** of policies but cannot condition the law on the private random draw. The draw is made once before the first decision and independently of the scenario. `Choice::deterministic` is the default. Even a deterministic rule can use a random report as a coin. In this example an independent public signal with probabilities one third and two thirds improves the deterministic robust value from 3 to 2, even though it says nothing about the scenario. It adds no value to an agency already able to randomize. Separate this mechanism from the value of learning.

## Inputs, observations and constraints

[Problem definitions](include/policy/commitment/problem.hpp) reuse the [pathways model](../pathways/include/policy/pathways/model.hpp). Each scenario selects an entire trajectory, including all correlated hazards or persistent instrument types. The decision maker remembers all its earlier actions and signals. It can infer current mode and remaining budget, and has no other direct access to the scenario, realized losses or breaches.

* Supply 1–128 ordered stages. Each `Action` has a name, required and resulting mode, integer resource charge, finite signed **loss** increment per scenario and optional breach flags and observation likelihoods. Use common loss units and apply discounts when creating the increments. Resource use is a distinct hard pathwise limit. The action occurs before the report. No action on any possible branch may strand a future decision.
* Conditional on the scenario and actions, likelihoods multiply along the history. A row has one probability per named report and must sum to one within $10^{-10}$. Rows are normalized after validation. Reports after the final action have no effect on this objective. Use latent error types or expanded scenarios to encode persistent correlation. History-dependent instruments can also be encoded by changing mode. The likelihoods themselves are taken as specified.
* `model.prior` defines nominal reporting. `Laws(n)` alone admits **every** distribution on the $n$ scenarios, including those with zero nominal weight. `fixed(model.prior)` recovers a single-law expected-loss calculation. Add `limit`, linear event or moment restrictions, and an optional total variation ball using the [weights API](../robustness/include/policy/robustness/weights.hpp). The nominal distribution can lie outside the set. A contradictory set is an input error. Supply a response for every signal path possible under any listed scenario, even if its nominal probability is zero.
* `model.settlement` and each stage's `risk` must be expectations here. A nontrivial nested distortion is rejected. The nominal and adverse results are calculated under the same chosen rule.

### Whose service is protected?

Each `Guard` specifies a name, upper bound and values indexed by stage, then action within the stage, then scenario. The default `Accumulation::sum` adds signed increments. `Accumulation::any` takes the logical OR of binary indicators across the entire path. `any_breach(model, cap)` builds that guard from the model's optional action flags. Add it explicitly to constrain those flags.

```cpp
#include <policy/commitment/solver.hpp>
#include <iostream>

int main() {
  using namespace policy::commitment;
  namespace pa = policy::pathways;
  const pa::Action west{"protect west", 0, 0, 1, {0., 6.}, {}, {}};
  const pa::Action east{"protect east", 0, 0, 1, {3., 0.}, {}, {}};
  const pa::Model model{{.5, .5}, {{{west, east}, {}}}, {}, 0, 1};
  const Guard w{"west unserved", .6, {{{0., 0.}, {1., 1.}}}, Accumulation::any};
  const Guard e{"east unserved", .6, {{{1., 1.}, {0., 0.}}}, Accumulation::any};
  const Problem p{model, Laws(2), {w, e}};
  const auto r = solve(p);
  if (r.best || !r.relaxation) return 1;
  const auto& mixed = *r.relaxation;
  const auto check = replay(p, mixed.rules);
  std::cout << check.loss.adverse.value << " " << check.guards[0].adverse.value
            << " " << check.guards[1].adverse.value << "\n";
}
```

One unit of budget can protect only one region. Every deterministic plan leaves one group with shortfall probability 1, violating its limit. The relaxed lottery yields `2.4 0.6 0.4` by protecting the west with probability 0.4. **Neither individual component satisfies both group limits.** An ex ante probability condition can be inadequate for an indivisible project. Require deterministic control or enforce eligibility and minimum provision directly in the allowed actions when a lottery would be unacceptable.

For an expected disparity constraint with fixed positive service populations $N_A,N_B$, let $u_A,u_B$ be the numbers of unmet service units per period. Two additive guards with rows $u_A/N_A-u_B/N_B$ and its negative, both capped at $\delta$, bound the absolute difference of expected cumulative burdens for every admissible law. This differs from taking the absolute difference on every path. State the denominators, service unit and justification for the cap. A disparity limit alone can be met by poor service everywhere.

Every guard applies at the initial decision, averaging over later reports and any randomization. A particular signal branch may have higher risk. The same prior restrictions apply to every guard, but each guard can have its own maximizing witness. Bounding each region's failure separately is different from bounding the probability of at least one regional failure. For the latter supply a combined event. Reoptimizing at each posterior may overturn the original commitment.

### Information design and regret

`announce(p,test)` prepends a free observation with no change in mode or budget. `reveal_scenario(p)` prepends a perfect one and keeps all subsequent reports. Both require a spare stage. `suppress_reports(p)` removes reports, retaining every action and its loss, charge and transition. To model a paid survey, include it as an optional action alongside a no-survey action. For the same policy class, a better-informed rule can copy an earlier rule by ignoring the extra information. When all three problems are feasible, the optimal worst expectations satisfy

$$
V_{\rm revealed}\le V_{\rm observed}\le V_{\rm blind}.
$$

Subtract to value the opportunity, including any costs already charged in the model. If the blind problem is infeasible and a report restores feasibility, report this directly. The difference of two optimized worst expectations need not equal the guaranteed saving under one common prior. To check a specific pair under the same law, subtract their `loss.by_scenario` vectors and pass the difference to `policy::robustness::attainable`.

[Regret](include/policy/commitment/regret.hpp) gives a different comparison. A forward dynamic program tracks the least cumulative loss for each scenario, installed mode and remaining budget. With the scenario revealed, later reports have no value for this unconstrained comparator. Let $b_s$ be the least loss across terminal states. The transformed problem subtracts $b_s$ once at the first action. It retains all original guards on the agency. The comparator faces mode transitions and path budgets **without the root service limits**. This lower benchmark can be more demanding than comparing only with rules meeting the same service constraints.

```cpp
#include <policy/commitment/solver.hpp>
#include <policy/commitment/regret.hpp>
#include <iostream>

int main() {
  using namespace policy::commitment;
  namespace pa = policy::pathways;
  const pa::Action a{"A", 0, 0, 0, {9., 2.}, {}, {}};
  const pa::Action b{"B", 0, 0, 0, {10., 0.}, {}, {}};
  const Problem p{pa::Model{{.5, .5}, {{{a, b}, {}}}, {}}, Laws(2)};
  const auto relative = regret(p);
  const auto r = solve(relative.problem);
  if (!r.best) return 1;
  std::cout << r.best->audit.loss.adverse.value << " "
            << replay(p, r.best->rules).loss.adverse.value << "\n";
}
```

The oracle earns losses $(9,0)$. A minimizes worst loss at 9. B minimizes worst regret at 1, with worst absolute loss 10. The two adverse distributions can differ.

## Algorithm and output

### Realization probabilities

[Sequence form](include/policy/commitment/sequences.hpp) creates one decision point per history of signals **and earlier actions**. Current resources and mode are fixed at each history. A sequence consists of a history $h$ followed by an affordable action $a$. Its variable $x_{ha}$ is the product of the policy's own action probabilities along that sequence, excluding the chance of seeing the signals. For the root and every later history respectively impose

$$
x_{ha}\ge0,\qquad
\sum_a x_{\emptyset a}=1,\qquad
\sum_a x_{ha}=x_{\operatorname{parent}(h)}.
$$

The parent sequence's mass is copied into **each** possible report branch. It is not divided by the number of reports. If a possible successor has no valid actions, its equation forces its parent to zero. The same variables apply across scenarios at the same history, enforcing nonanticipation. Conversely, divide each outgoing variable by its positive parent mass to obtain a conditional decision rule. The root denominator is one.

Let $l$ be a terminal sequence, $D_{ls}$ the product of signal likelihoods along it in scenario $s$, and $u_{lks}$ the accumulated path outcome for measure $k$. Use $k=0$ for total loss and $k>0$ for guards. For every scenario, the realization equations imply $\sum_l D_{ls} x_l=1$. The conditional expectation is

$$
f_{ks}(x)=\sum_l D_{ls} u_{lks} x_l.
$$

No state-dependent denominator is required. An event outcome $u$ is one if it occurred at least once. Let $P$ be the allowed probability polytope. The robust program minimizes $z$ subject to the flow equations and

$$
p^\top f_0(x)\le z,\qquad
p^\top f_k(x)\le c_k\ \ (k>0),\qquad
\text{for every }p\in P.
$$

### Adversarial cuts and deterministic decisions

1. Seed each inequality with a feasible probability vector. The [solver](include/policy/commitment/solver.hpp) solves the linear program on this subset of restrictions using [Calx's two-phase simplex](../../../foundations/calx/numerics/optimisation/include/calx/optimisation/linear_programming.hpp).
2. For each measure separately, maximize the conditional expectation over `Laws` with the robustness module. Each violating witness gives another linear inequality. Keep all cuts for later solves. Omitting restrictions gives a lower bound. When no violation remains the relaxed solution is feasible for all priors to numerical tolerance. The finite polytope has finitely many extreme witnesses.
3. For a deterministic solution, branch on a history with multiple positive actions and retain one choice per child. A deterministic rule is represented by at least one branch, including when that history is never reached. Remove disabled sequences and their descendants. Use relaxation bounds to prune subproblems. Each integral solution defines a path-budget-feasible rule.
4. For a lottery, repeatedly pick a positive action at the root and recursively pick one after each possible report. Subtract the smallest selected realization mass along this entire rule. Conservation still holds with a smaller root mass. At least one positive sequence disappears per iteration in exact arithmetic. Repeat to recover a lottery over at most as many rules as sequences. This is one possible decomposition and ties can give different plans.
5. [Replay](include/policy/commitment/audit.hpp) independently follows the resulting rules one scenario at a time. It checks available actions and pathwise charges, calculates all outcomes and recomputes the adverse priors. Replay a rule on changed inputs only when the scenario, action and signal indices still refer to the same objects. A missing decision at a newly possible history is rejected.

`Search::best` is empty when no feasible plan in the chosen class is found. `relaxation` may still contain a feasible lottery in that case. On success `lower_bound` gives the numerical optimization bound in original units. Compare it with `best->audit.loss.adverse.value`. The search reports history and sequence counts, the total number of master LPs, cuts including seeds, and branch nodes including the root. A policy's `rules` are pairs of probability and immutable [pathways rule](../pathways/include/policy/pathways/model.hpp). Follow `rule->action` and `rule->after[signal]`. An impossible signal slot can be null. After a nonterminal action with no test, take slot zero.

Every audit reports nominal and worst expectations with scenario-level outcomes and adverse probability witnesses for loss, service and expenditure. The hard `peak_spend` covers every listed scenario and every positive-mass component. `audit.satisfies(original_guards)` compares reported maxima strictly by default. Its optional absolute margin is shared across guards, so inspect separate residuals when measures have different units.

### Numerical and computational limits

The problem is finite. Factoring out repeated subplans avoids enumerating whole strategy mappings for the relaxation, but histories can still grow exponentially. Deterministic branch-and-bound has exponential worst-case work. Use small and moderate trees and modest numbers of scenarios. The master tableau and the separate weight problems are dense.

* `Limits` defaults to 4,000 histories and 4,000 action sequences, two million terminal scenario–measure entries, eight million entries per master tableau, 10,000 master solves, and five million scenario-history visits per replay. The regret comparator separately permits 100,000 cumulative state records. Exceeding a limit throws `std::length_error`. The tableau cap excludes auxiliary storage and the separate probability optimization. It is not an overall memory limit.
* The solver centers terminal losses at their midrange, centers guards at their caps, and scales each by the largest absolute centered value or one for a constant zero. It uses a simplex pivot tolerance of $10^{-11}$, a normalized separation tolerance of $10^{-9}$ and a primal–dual gap check of $10^{-8}$. The numerical lower bound accounts for small reduced-cost residuals using $0\le x\le1$ and normalized optimal $z\in[-1,1]$. The branch test and lottery decomposition use a $10^{-11}$ flow threshold. A zero probability cap additionally excludes any terminal action with a positive event on a supported trajectory, testing support independently of small signal likelihoods.
* These are floating-point checks. Losses with a huge common base, ill-conditioned probability constraints or rare signals can make a result sensitive to rounding. Use consistent scales, inspect the returned witnesses and check critical limits independently. Unresolved solves, significant residuals and underflow in signal products throw. Malformed inputs throw `std::invalid_argument`. Exact arithmetic certification and large sparse optimization are outside this implementation.

## Historical experiment in the U.S. Southwest

**Question.** Suppose a hypothetical program can translate a spring precipitation summary into a regional preparedness decision before summer temperatures are observed. How much would that option be worth under a common distribution over the two regions? Which commitments survive a change in the empirical climate mix?

[NOAA's Monthly U.S. Climate Divisional Database](https://doi.org/10.7289/V5M32STR), Vose et al. (2014), supplies area-averaged monthly precipitation and maximum temperature for Colorado (A, code 005) and New Mexico (B, code 029), 1951–2025. The example uses the [7 December 2026 release](https://www.ncei.noaa.gov/monitoring-content/data/us/climdiv/monthly/current/) accessed 19 December 2026, with the [state record layout](https://www.ncei.noaa.gov/monitoring-content/data/us/climdiv/monthly/current/state-readme.txt). The observations alone come from NOAA. Reporting costs, designs, thresholds, regional service proxies, ambiguity sets and the loss scale are synthetic. No actual agency practice or treatment effect is inferred.

### Constructing joint scenarios

Use 1951–1980 only to define regional reference means. Flag January–May precipitation strictly below 80% of the corresponding mean total. Flag the June–August average of daily maximum temperature, formed from monthly means with day weights 30, 31 and 31, strictly above the corresponding reference mean plus 2 °F. The precipitation cutoffs are 5.6656 and 2.5749 inches and the temperature cutoffs are 81.5693 and 88.2865 °F. These binary stress proxies are sensitive to the reference period. They are neither official drought categories nor measures of demand.

Keep the four flags paired by year. Index the 16 states by $8D_A+4D_B+2H_A+H_B$, where $D$ is the dry flag and $H$ the hot flag. The design law is the empirical distribution from 1981–2015. Set aside 2016–2025 for chronological replay. No probabilities for the design are estimated from the later decade. All 16 possible patterns are represented, including patterns with no design-year observations. The two frequency vectors in index order are

```text
Design   19 0 3 1 4 0 2 2 0 0 0 0 1 0 1 2
Later     1 2 1 2 0 0 0 2 0 0 0 1 0 0 1 0
```

### Illustrative choices and restrictions

In the first stage choose no report, a dry flag for either A or B, or both dry flags. A single flag costs 0.10 loss units and the pair costs 0.20. Either system consumes one unit of the three-unit path budget. A report reveals the requested flags without error. The fee represents interpreting an available record. The example abstracts from data publication delays and assumes the report is usable before allocation. The no-report comparison removes the paid services. In this example, hiding all outputs but still permitting fees would make the paid actions dominated.

At the second stage choose one option from the affordable rows. A region's constructed pressure equals its dry flag plus its hot flag. Its residual equals pressure minus supplied units, floored at zero. Each residual unit costs 4. Total loss adds this penalty over both regions to the report fee and response price. Each region has a separate upper bound on the probability of a positive residual.

| Code | Units A, B | Response price | Budget charge |
| --- | --- | ---: | ---: |
| 0 | 0, 0 | 0 | 0 |
| 1 | 1, 0 | 1.35 | 1 |
| 2 | 0, 1 | 1.35 | 1 |
| 3 | 2, 0 | 1.80 | 2 |
| 4 | 0, 2 | 1.80 | 2 |
| 5 | 1, 1 | 2.60 | 3 |

The robust law must be within total variation 0.08 of the design frequencies and keep the probability of simultaneous hot summers within 0.035 of $5/35$. Compare with radius zero. The two service limits are each 0.25 in the main comparison and 0.35 for sensitivity. These are study choices with no statistical coverage guarantee.

### Results and failure on later years

The table gives worst expected loss, the two worst probabilities of a regional shortfall, and the mean loss and shortfall frequencies on the later decade. The lottery rows average over their initial draws. Where several decisions optimize the same criterion, replay scores can differ. These were the policies returned on the tested builds.

| Radius | Caps | Plan | Worst loss | Worst A, B | Later loss | Later A, B |
| ---: | ---: | --- | ---: | --- | ---: | --- |
| 0 | 0.25 | Fixed | 3.4000 | 0.086, 0.114 | 4.200 | 0.20, 0.20 |
| 0 | 0.25 | Adaptive deterministic | 2.5314 | 0.229, 0.143 | 5.940 | 0.60, 0.60 |
| 0.08 | 0.25 | Fixed | 3.9743 | 0.166, 0.194 | 4.200 | 0.20, 0.20 |
| 0.08 | 0.25 | Adaptive deterministic | 3.6374 | 0.194, 0.223 | 5.285 | 0.30, 0.60 |
| 0.08 | 0.25 | Adaptive lottery | 3.4586 | 0.250, 0.215 | 5.320 | 0.47, 0.49 |
| 0.08 | 0.35 | Adaptive deterministic | 3.3154 | 0.309, 0.223 | 5.675 | 0.60, 0.60 |
| 0.08 | 0.35 | Adaptive lottery | 3.2554 | 0.350, 0.181 | 5.829 | 0.62, 0.56 |

The fixed plan deploys one unit in each region. Under radius 0.08 and limits 0.25 the deterministic plan buys both reports and chooses response codes `1,4,1,3` in dry-flag order `00,01,10,11`. Its resource charge for monitoring makes response 5 unaffordable. The observed option reduces in-model worst loss by 0.3369. The later decade reverses the ranking.

The empirical total variation distance between periods is **0.70** and the simultaneous hot share rises from **5/35** to **5/10**. Both exceed the modeled ranges. These small historical blocks have sampling variation and potential serial dependence. The example is an exploratory stress test. It neither isolates a causal trend nor establishes that an adaptive rule will generally underperform. Before transferring a decision, vary the support and reference years, allow wider or alternative distribution sets, and use a physical model of local demand and response efficacy.

## Reproduce and verify

From the repository root with the [policy prerequisites](../README.md) initialized, the C++ checks run offline.

```sh
d=build/earth-next/learning
b="$d/gcc"
cmake -S domains/policy -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" -j2 --target check_policy_commitment_solver \
    check_policy_commitment_information check_policy_commitment_enumeration \
    example_policy_southwest
ctest --test-dir "$b" --output-on-failure -R '^check_policy_commitment_'
```

The [decision](tests/check_solver.cpp), [information](tests/check_information.cpp) and [enumeration](tests/check_enumeration.cpp) checks cover 400 assertions. They include off-nominal signals, a rare event with a strict zero limit, conditional monitoring after inconclusive reports, stranded modes, regret, comparison with [Tyche's preposterior analysis](../../../foundations/tyche/decision/include/tyche/decision/value.hpp) and agreement with independent pathways replay. In 42 seeded problems with two uncertain correlated hazards the marginals are both one half. Thus every feasible law has form $(x,0.5-x,0.5-x,x)$ with $1/8\le x\le3/8$. The reference checks both endpoints for all 27 deterministic mappings and, without guards, all pairwise mixtures crossing the equal-loss line. In this two-law case the minimax point lies on the lower boundary of the convex hull in two dimensions, so a point or a segment suffices.

The [NOAA example](examples/southwest.cpp) uses a [Python reference](examples/southwest.py) with NumPy and SciPy/HiGHS. Reference runs used NumPy 2.1.3 and SciPy 1.15.3. To recompute the joint frequencies from the original files, run

```sh
base=https://www.ncei.noaa.gov/monitoring-content/data/us/climdiv/monthly/current
p=climdiv-pcpnst-v1.0.0-20261207
t=climdiv-tmaxst-v1.0.0-20261207
curl -fL "$base/$p" -o "$d/$p"
curl -fL "$base/$t" -o "$d/$t"
OPENBLAS_NUM_THREADS=1 python3 domains/policy/commitment/examples/southwest.py \
    "$b/example_policy_southwest" --files "$d/$p" "$d/$t"
```

The reader checks each file's SHA-256 against the pinned release and rejects duplicate state-years, missing or invalid records. NOAA rotates its current directory. When a file has been replaced, the following **fully offline** command reproduces the optimization and held-out replay from the reported frequency tables. For a sensitivity run on a later NOAA release, pass the matching pair of newer state files with `--accept-revisions` and record the digests printed by the script.

```sh
OPENBLAS_NUM_THREADS=1 python3 domains/policy/commitment/examples/southwest.py \
    "$b/example_policy_southwest" --counts \
    19,0,3,1,4,0,2,2,0,0,0,0,1,0,1,2 \
    1,2,1,2,0,0,0,2,0,0,0,1,0,0,1,0
```

### Independent reference formulation

The reference explicitly lists the six unmonitored actions and all paid-report response mappings. It finds $6+2\cdot 5^2+5^4=681$ eligible rules. The C++ solver instead uses 50 action sequences in the adaptive design. Python gives each complete rule a probability, or a binary indicator for deterministic selection. It solves one extensive linear or mixed-integer program per comparison with SciPy/HiGHS.

For each robust constraint the reference moves nominal mass $p_i$ from source $i$ to target $j$ by a nonnegative matrix $T$ with row sums $p$. The minimum off-diagonal mass for a given target law $q$ equals total variation. Keep $\min(p_i,q_i)$ at every source and transfer the unmatched surplus to deficits. Thus the reference bounds $\sum_{i\ne j}T_{ij}$ by the radius $r$ and the final frequency of the joint event by $[L,U]$.

For event indicator $e_j$ and policy-weighted outcome $v_j$, the corresponding transport dual minimizes

$$
\sum_i p_i a_i+r b+U c-L d
\quad\text{with}\quad
a_i+b\,\mathbf{1}_{i\ne j}+(c-d)e_j\ge v_j,
$$

where $a_i$ is free and $b,c,d\ge0$. Introduce a separate dual for the objective and each guard. The resulting constraints are linear in the complete policy weights. The reference additionally solves the **primal** transport problem for each metric of the C++ rule, checks the selected mappings, budget, probabilities and nominal cost, then replays on the later distribution. All 16 objectives and their numerical lower bounds agreed with HiGHS within $2\times10^{-7}$, and the 48 metric checks within $10^{-8}$. Nonuniqueness means matching the objectives and checking the selected rule is more informative than requiring identical decisions.

## Research context

* [Von Stengel (1996)](https://doi.org/10.1006/game.1996.0050) develops realization plans and efficient computation of behavior strategies under perfect recall. This formulation uses the decision maker's sequences and an adversary restricted to the initial scenario distribution.
* [Imprecise probabilities under partial observability (IJCAI 2024)](https://ijcai.org/proceedings/2024/740) explains how the information and timing available to nature change the model. [Li and Shapiro (2025)](https://link.springer.com/article/10.1007/s10107-025-02297-y) examine rectangularity and duality in robust Markov decisions. The key choice for a study is whether the adverse mechanism persists across histories. [Evaluation of robust POMDP policies (NeurIPS 2025)](https://papers.neurips.cc/paper_files/paper/2025/hash/52c74b3df11d1c1802333d866e844dcf-Abstract-Conference.html) studies broader uncertainty in dynamics. Here the conditional observation process and trajectories are given.
* [Vayanos, Georghiou and Yu (2025)](https://doi.org/10.1287/mnsc.2021.00160) develop robust optimization when decisions control information discovery. In a resource-constrained adaptation study, price the option of a reading alongside the interventions it might displace. [Concurrent input selection and policy optimization in reservoir operations (2026)](https://doi.org/10.1029/2025WR042670) studies how the usefulness of forecasts depends on timing and operational objectives.
* [Distributionally robust water quality management (2026)](https://www.nature.com/articles/s41545-026-00559-6) studies coordinated reservoir decisions with Wasserstein ambiguity. Total variation here charges the same amount for moving a unit of probability between any distinct scenarios. If distances between physical trajectories matter, a transport model using those distances poses a different ambiguity question.
* The [World Bank's Decision Tree Framework](https://ppp.worldbank.org/library/confronting-climate-uncertainty-water-resources-planning-and-project-design-decision-tree-framework) situates a quantitative stress test within vulnerability assessment and project design. A credible application still needs physical models, plausible policy alternatives, agreed distributional limits, institutional authority to act on the report, and monitoring of realized outcomes.
