# When should a plan change?

A water authority can expand service today, wait for a survey, or hold capacity unchanged. An informative survey only helps if a response is still feasible when it arrives. The `policy::pathways` C++20 target finds a deterministic rule for every reachable history of observations, subject to an expenditure limit on **every path** and an optional bound on the probability of **any service breach over the horizon**. It also scores a rule supplied by the caller.

Start with [scenario discovery](../discovery/) to diagnose where an existing plan fails. Use [robust appraisal](../robustness/) to compare fixed options and stress their weights. Use pathways when later actions depend on what was learned, including whether another survey is worth buying. Link `policy::pathways` and include headers as needed.

## Two possible futures

Suppose a facility with allowance 10 can expand to 30 at cost 7 using four units of a limited resource. Load is either 0 then 5, or 8 then 25. A first-period survey distinguishes these futures perfectly, at cost 1 and one resource unit. Each unit of unmet load incurs one unit of loss.

```cpp
#include <policy/pathways/audit.hpp>
#include <policy/pathways/capacity.hpp>
#include <iostream>

int main() {
  using namespace policy::pathways;
  Infrastructure project{
      {.6, .4},
      {{10, 0, 0}, {30, 4, 7}},
      {{{0, 8}, 1, 0, 1, false, Monitor{4, 1, 1, 1, 1}, {}},
       {{5, 25}, 1, 0, 1, false, {}, {}}},
      5, {}};
  const auto model = capacity_model(project);
  const auto info = information(model);
  const auto choice = solve(model).best(.2);
  if (!choice) return 1;
  const auto report = audit(model, choice->rule);
  std::cout << report.score.mean << ' ' << report.score.peak_spend << ' '
            << info.value << ' ' << info.perfect_value << '\n';
}
```

The output is `3.8 5 2.2 3.2`. With no survey and no service constraint the cheapest option is to wait, losing 0.4 × 15 = 6 in expectation. The adaptive plan buys the survey and expands only after a high reading, losing 1 + 0.4 × 7 = 3.8 and meeting all demand. It uses 2.6 resource units on average and needs five on the high branch. Advance knowledge would reduce expected loss to 2.8. With only four units available, meeting a 20% breach limit requires committing to expansion without buying the survey. With three it is infeasible.

[`capacity_model`](include/policy/pathways/capacity.hpp) constructs the stages. Levels have strictly increasing allowances and specify the resource charge and cost of **entering** that level. The initial level is sunk. Each period permits holding or advancing one level, optionally with a binary monitor. An upgrade takes effect immediately unless `delayed` is true, in which case the previous allowance applies until next period. The period's loss equals

$$
d_t [ C_{\mathrm{upgrade}} + C_{\mathrm{monitor}} +
       k_t \max(0, x_{st}-a_t) ].
$$

Here $d_t$ is a supplied discount multiplier, $x_{st}$ the pressure for scenario $s$, $a_t$ the effective allowance and $k_t$ the loss per unit of excess. A breach occurs when $x_{st}-a_t$ strictly exceeds `failure_margin`. A high reading has probability `sensitivity` above `threshold`, otherwise `1 - specificity`. A monitor is available only if another decision follows. Use consistent physical and loss units. The resource budget is separate and undiscounted.

## What the decision maker knows

[`Model`](include/policy/pathways/model.hpp) represents a finite partially observable decision problem. The latent index selects a whole trajectory once. Correlated pressures across time can be encoded in that trajectory. The installed mode is observable and changes deterministically with the action. Only actions with the current `from` mode and affordable `spend` are feasible. Specify each action's signed `loss` increments by scenario, including costs exactly once, and optional `breach` flags. The planner accumulates losses by addition and failures by logical OR, so repeated failures count once.

At each stage choose **before** seeing the signal. Its likelihood $L_{sy}$ is a [Tyche decision test](../../../foundations/tyche/decision/include/tyche/decision/value.hpp) with scenarios in rows and named signals in columns. Instruments are conditionally independent across dates given the trajectory and chosen actions. For a prior $p$, `readings` returns only possible signals with their original indices, predictive masses and nominal posteriors

$$
m_y = \sum_s p_s L_{sy}, \qquad p_s^{(y)} = p_s L_{sy} / m_y.
$$

An empty test is one certain signal at index zero. The rule can condition on earlier signals and actions, including the resulting mode and available resources. It cannot directly observe the scenario, incurred loss or breach indicator. To make damage visible, include it in the signal. For persistent instrument errors, include a latent instrument type in each scenario. Fully general controlled hidden transitions require an expanded model.

A `Rule` is an immutable decision tree. Use `choose(stage_action_index, {low_rule, high_rule})` for a binary test, `choose(index, {next})` for no test and `choose(index)` on the last stage. Leave an impossible branch null in its indexed slot. A general action can have a final signal that changes risk evaluation even if no further decision is available.

## Risk and service limits

[`conditional(p, x, Risk{radius, fraction, mix})`](include/policy/pathways/risk.hpp) evaluates a finite law of losses. Write $r$ for total variation radius, $f$ for upper-tail mass and $\lambda$ for mix. With nonnegative probability vectors $q$ and $w$, the local objective is

$$
\max_{q,w}\ [(1-\lambda) q^\top x + \lambda w^\top x],
\qquad \tfrac12 \|q-p\|_1 \le r,\quad
q_i=0\ \text{if }p_i=0,\quad f w_i \le q_i .
$$

The default is nominal expectation. The second term uses expected shortfall over the worst $f$ mass, splitting a boundary atom if needed. Moving mass from low losses to a highest supported loss raises every nonempty upper level set to its attainable maximum simultaneously. The resulting `adverse` law therefore maximizes both terms. Sorting and a fractional tail fill give `tail` and effective `weights` in $O(n\log n)$ time. Zero probability excludes a possibility even under stress. Include credible rare scenarios explicitly.

1. At the end, `settlement` applies the local objective to **total** loss over the final posterior.
2. At a stage, apply that stage's risk to continuation scores over the predictive signal probabilities. Continue backward to obtain `score.risk`.
3. Repeat independently on the indicator of any breach with the same radii and `mix = 0`. This gives `worst_failure`, a worst probability. The adverse branches for loss and failure may differ.

The local choices of law can vary independently by history (rectangular ambiguity). Bayesian updating supplies the **reference** distributions. The distorted laws need not be consistent with a single alternative prior and the original signal model. The bounds are modeling inputs, without an automatic statistical coverage guarantee.

[`solve`](include/policy/pathways/planner.hpp) builds a frontier of attainable pairs of risk and worst failure at every history. It combines one continuation per possible signal, rejects actions that strand any branch, then discards pairs dominated in both criteria. Each local objective is monotone in every continuation score, so a dominated continuation cannot improve an ancestor. The search is exhaustive up to this pruning for deterministic policies. Random mixtures are outside its policy class. Mean loss, nominal failure, mean spend and peak spend are diagnostics. Ties on both optimization criteria keep the first rule.

`search.best(cap)` selects the lowest risk within the **root** service bound or returns `std::nullopt`. The default cap is one. Relative tolerance defaults to 32 double epsilons to absorb roundoff at binding caps. Zero is strict, and `best(cap, 0)` uses a strict comparison throughout. A conditional probability at a particular history may exceed the root bound. Replanning would require deciding how to allocate the remaining conditional risk.

Use small, well specified problems. Work can grow exponentially with the number of signals, actions and stages. The solver reports nodes, combinations and largest frontier. `Limits` defaults to 200,000 nodes, 1,000,000 combinations and 10,000 entries per frontier. Exceeding them throws `std::length_error`. Supply 1–128 stages and normalized, finite probability rows (sum tolerance $10^{-10}$). Malformed inputs throw `std::invalid_argument`. Extreme scales can cause numerical overflow or underflow, so rescale inputs and verify near-binding service bounds with `audit`.

## Audit the policy before using it

[`audit(model, rule)`](include/policy/pathways/audit.hpp) replays the decisions without optimizing. Each visit records the observation prefix, posterior, action, installed mode, remaining budget and nominal probability of reaching that decision. Each leaf records the complete history and scenario. Weight the leaf losses by `probability` to recover mean loss and by `risk_weight` to recover nested risk. Weight the failure indicators by `probability` and `failure_weight` to recover nominal and worst breach probabilities. The latter two adverse measures are products of local weights. Tail preferences enter only the loss weights. Replaying with changed likelihoods rejects a rule missing a newly reachable decision.

Two additional comparisons expose different meanings of risk.

- `pooled(audit, risk)` applies one distortion to the complete nominal leaf distribution. Suppose four equally likely scenarios end in losses 0, 0, 0 and 100. The mean is 25 and pooled expected shortfall over the worst half is 50. A signal that distinguishes the first pair from the second gives conditional shortfalls of 0 and 100. Taking the worst half at both stages yields 100.
- `stress_prior(audit, laws)` integrates out sensor noise for each scenario under the fixed rule. It calls [`policy::robustness::attainable`](../robustness/include/policy/robustness/weights.hpp) to bound mean loss and failure when a single prior varies within user restrictions. Every scenario must appear in the audit. In the same example a total variation radius of 0.1 on the prior gives worst mean 35. Applying 0.1 separately at the signal and at settlement gives $100 \times 0.6^2 = 36$.

`information(model)` compares nominal expected loss with no service cap, preserving the path budget and costs in all designs. `blind(model)` suppresses the signals. The adaptive design can act on any purchased reports. The perfect-information benchmark chooses a feasible blind plan separately for each initially revealed scenario. The savings relative to blind planning are `value` and `perfect_value`. The former includes monitoring charges embedded in action losses. Under these assumptions the adaptive design can ignore the signal and the oracle can reproduce any profitable response, so $0 \le V_{\mathrm{adaptive}} \le V_{\mathrm{perfect}}$. A change in when information arrives can itself change nested risk, as the four-scenario calculation shows. For this reason `information` rejects distorted objectives.

## Historical stress test using Baltimore sea level

The [example](examples/baltimore.cpp) uses measured variation in relative mean sea level to illustrate a hypothetical capacity decision. The service thresholds, instrument and economic assumptions are invented. The measurements describe annual means, with no storm extremes. They cannot estimate flood probabilities here. The exercise provides neither a local forecast nor an engineering recommendation.

Data come from the Permanent Service for Mean Sea Level (PSMSL), 2026, *Tide Gauge Data*, [Baltimore station 148](https://psmsl.org/data/obtaining/stations/148.php), annual [Revised Local Reference](https://psmsl.org/data/obtaining/rlr.php) series in millimetres, retrieved 18 December 2026 UTC. The [reader](tests/baltimore.py) divides 1906–2025 into six disjoint 20-year windows, requiring all years, flag `000` and no [missing value](https://psmsl.org/about_us/news/2010/data_changes.php). It omits 1986–2005 because 1990 is missing. Within each window subtract the first five-year mean from each of the next three five-year means. The five complete trajectories receive equal illustrative weights. This makes no assumption of independent windows or stationarity into the future.

| Input | Illustrative setting |
|---|---|
| Allowance | 20, then 55, then 105 mm of change from the baseline mean |
| One immediate expansion | Six resource units and 15 loss units |
| Service | 0.45 loss units per mm of excess, breach if excess exceeds 25 mm |
| Optional report | Thresholds 30 and 50 mm in periods one and two. Sensitivity and specificity 0.85. Each costs one resource unit and 0.4 loss units |
| Budget and time | 13 resource units on every path, no discounting |
| Nested alternative | `Risk{.025, .25, .25}` at each stage and settlement |

The adaptive rule expands and monitors in the first period. A high result triggers a second expansion next period. A low result keeps the first expansion. The committed rule expands in both first and second periods without monitoring. Each holds the resulting capacity in the third period.

| Risk model | Service cap | Rule | Mean loss | Objective | Nominal breach | Worst breach | Mean spend |
|---|---:|---|---:|---:|---:|---:|---:|
| Nominal | 1 or 0.065 | Adaptive | 25.6078 | 25.6078 | 0.0600 | 0.0600 | 10.42 |
| Nested | 1 | Adaptive | 25.6078 | 28.2639 | 0.0600 | 0.074863 | 10.42 |
| Nested | 0.065 | Committed | 30 | 30 | 0 | 0 | 12 |
| Either | 0 | Committed | 30 | 30 | 0 | 0 | 12 |

The 6.5% limit lies between nominal and worst breach probabilities for the adaptive rule. Under stress the best feasible rule commits to both expansions even though its loss exceeds the unconstrained nested objective. Without the cap, blind, adaptive and perfect-information mean losses are 26.052, 25.6078 and 18.168. The survey opportunity saves 0.4442 against a perfect-information upper bound on savings of 7.884.

**The decision is sensitive to record selection.** The published 2012 annual mean has a separate [coverage flag](https://psmsl.org/data/obtaining/psmsl.hel) of `Y`, meaning one month or at least 30 days were missing. The main run keeps that annual mean. A second run omits the whole 2006–2025 window and assigns equal weights to the four remaining trajectories. The adaptive rule now has nominal breach probability 0.0375 and worst probability 0.0525. Both models select it under the 6.5% cap. This exclusion also removes the most recent period. The difference reflects a change in the stress ensemble and cannot isolate the effect of the missing days.

## Reproduce and test

From the repository root with the [policy prerequisites](../README.md#4-dependencies) initialized, run the offline checks. Their 274 assertions cover Bayesian updates, direct enumeration of the 27 mappings from three signals to three actions on 12 randomized problems at five service limits, agreement with Tyche's single-test information values, comparison with independent linear programs for 14 probability laws, the two risk comparisons above, pathwise budgets, lead times, validation and numerical limits.

```sh
b=build/earth-next/decision-demo
cmake -S domains/policy -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2 --target check_policy_pathways_risk \
  check_policy_pathways_planner check_policy_pathways_audit check_policy_pathways_capacity
ctest --test-dir "$b" -R '^check_policy_pathways_' --output-on-failure
```

For the optional data comparison, install NumPy and SciPy with HiGHS. The reference enumerates all 117 feasible policies without frontier pruning. It solves linear programs for each distinct nontrivial local risk calculation. It compares the optimal loss, breach probabilities, expenditure and each chosen action against C++ at all three caps under both objectives for both selections of years. The archive can change. SHA-256 at retrieval was `db1d3bd7d7801167caaa52cc541ec36711e19077f15a6eaac266722533d77f61`.

```sh
cmake --build "$b" --target example_policy_baltimore
curl -fL https://psmsl.org/data/obtaining/rlr.annual.data/148.rlrdata -o "$b/148.rlrdata"
OPENBLAS_NUM_THREADS=1 python3 domains/policy/pathways/tests/baltimore.py \
  "$b/148.rlrdata" "$b/example_policy_baltimore"
```

A second analytical check adapts the [tiger example of Kaelbling, Littman and Cassandra](https://people.smp.uq.edu.au/YoniNazarathy/Control4406_2014/resources/KaelblingLittmanCassandra1998.pdf#page=21). The [test](tests/check_planner.cpp) keeps the dangerous door fixed, permits two independent readings each 85% accurate at unit cost and then one decision to open a door or abstain. Priors are equal. Opening earns 10 if safe and loses 100 otherwise. Two agreeing readings call for opening the other door. Conflicting readings call for abstention. Expected loss is $2-10(0.85)^2+100(0.15)^2=-2.975$ with breach probability 0.0225. At a cap of 0.012 one can open on just one specified agreement, skipping the second reading whenever that agreement is already impossible. Expected spend falls to 1.5, loss is −0.9875 and breach probability 0.01125. The conditional breach probability upon opening is about 3.02%. Applying the root cap separately at every history would eliminate this optimum.

## Related methods and extensions

- [Haasnoot et al. (2013)](https://www.sciencedirect.com/science/article/pii/S095937801200146X) combine adaptive policy and pathways planning. [Dawson et al. (2025)](https://www.sciencedirect.com/science/article/pii/S2212096325000737) use local observations, projections and asset performance to evaluate coastal infrastructure. Their work motivates making lead times, triggers and performance criteria explicit. A real appraisal needs asset response, exposure, costs and plausible scenarios from the application.
- [Santana, Thiébaux and Williams (2016)](https://cdn.aaai.org/ojs/10423/10423-13-13951-1-2-20201228.pdf) use heuristic search for chance-constrained partially observable planning. This module retains a complete deterministic trade-off frontier on small instances. For other observation and control models see [Tyche's decision methods](../../../foundations/tyche/decision/). Nomos supplies [appraisal methods](../../../foundations/nomos/appraisal/) for assigning dated losses.
- [Shapiro (2009)](https://bpb-us-e1.wpmucdn.com/sites.gatech.edu/dist/4/1470/files/2021/03/ORL09.pdf) discusses time consistency and [Shapiro (2012)](https://www.sciencedirect.com/science/article/pii/S0377221711009921) relates nested and minimax formulations. [Li and Shapiro (2025)](https://link.springer.com/article/10.1007/s10107-025-02297-y) explain when rectangular uncertainty allows dynamic and static formulations to agree. Here the root chance constraint remains a commitment across branches.
- For large networks, [Costa et al. (2026 preprint)](https://arxiv.org/abs/2601.18586) couple transport impacts and reinforcement learning for flood adaptation. A small, exhaustively solved problem can serve as an independent benchmark when testing approximate policies.
