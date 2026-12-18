# Protecting several features under one budget

[Landscape](include/ecology/conservation/planning.hpp) compares feasible sets of sites under competing environmental scenarios. A feature might represent hectares of a habitat, the expected number of occupied patches for a species, or a physical quantity such as stored carbon. Each feature needs its own target. The weights determine how strongly its remaining fractional shortfall matters. Link `ecology::conservation` with C++20.

## A choice between specialized and resilient sites

```cpp
#include <ecology/conservation/planning.hpp>
#include <iostream>

int main() {
  using namespace ecology::conservation;
  const Landscape land({{10,1},{8,1}}, {
    {2,{{10,0},{2,0}}},
    {2,{{6,0},{6,0}}},
    {2,{{0,8},{0,8}}}
  }, {.8,.2});
  for (auto c : {Criterion::mean, Criterion::worst}) {
    const auto plan = land.optimize(4,c);
    std::cout << plan.mean << ' ' << plan.worst << ' ' << plan.complete << '\n';
  }
}
```

The plan maximizing the weighted mean selects sites 0 and 2. It scores 0.92 on average and 0.60 in the worse scenario. Protecting sites 1 and 2 scores 0.80 in either scenario. Neither objective determines the ethically appropriate trade-off.

### What a site contributes

- `Goal{target,weight}` uses positive values. Targets and amounts for a feature use the same units. Site contributions are nonnegative, additive and supplied as `amount[scenario][feature]`. Order features and scenarios consistently.
- `Site{cost,amount,status}` takes an integer cost. Use a common indivisible unit of area, effort or currency. `Status::required` sites consume their declared costs first. An existing reserve can enter with zero additional cost. `Status::excluded` prevents selection. Missing data need a separate scenario or exclusion.
- Scenario weights are positive and normalized. Omitting them gives equal weights. Under a worst-case objective even a low-weight scenario can determine the optimum. Weights may encode a policy choice without representing probabilities.
- `evaluate(site_indices)` accounts for an external portfolio. `represented` and `shortfall` retain physical units in every scenario. `targets_met` requires full achievement for every feature in every scenario.

For selected sites $X$, contributions $a_{isf}$, targets $T_f$ and normalized weights $w_f$, the score in scenario $s$ is

$$
U_s(X)=\sum_f w_f\min\!\left(1,\frac{\sum_{i\in X}a_{isf}}{T_f}\right).
$$

Its complement is the weighted fractional shortfall, related to the [minimum-shortfall objective](https://prioritizr.net/reference/add_min_shortfall_objective.html). The mean objective maximizes $\sum_s \pi_s U_s$ and the robust objective maximizes $\min_s U_s$. The latter may still leave a particular feature underprotected. Always examine the shortfall matrix.

### Search and certificates

`greedy` ranks sites by current improvement per unit cost and checks the best affordable singleton with required sites included. Ties in the worst improvement use the weighted mean improvement. Zero-cost positive gains come first. Capping a target gives diminishing returns as other sites enter. The minimum across scenarios can instead have strong complementarities. Greedy selection has no general guarantee here.

`optimize` seeds its search from that feasible plan. In each scenario, the gain from adding one site cannot increase as further sites are selected. Fractionally packing current gains by descending gain per cost therefore bounds the best achievable score for that scenario. The weighted mean or minimum of these upper bounds remains valid for a common plan. The search branches on including or excluding each site. Equal objective values favor the cheaper plan.

The default limit is one million search nodes. Inspect `complete`, `nodes` and `upper_bound`. With an incomplete search the reported selection remains feasible and the bound limits the possible objective improvement. A complete search resolves the finite instance to arithmetic precision. Complexity is exponential in the worst case. For large regional problems consider a sparse mixed-integer solver. The [SciPy reference](tests/planning_reference.py) demonstrates a formulation using capped fractional variables and a lower bound on the scenario scores.

### Ecological interpretation

The [integration checks](tests/check_conservation.cpp) combine carbon pools from [ecosystems](../ecosystems/include/ecology/ecosystems/services.hpp) and [detection-corrected site use](../occupancy/). The sum of site occupancy probabilities estimates the expected number of occupied sites. This does not measure the probability of persisting somewhere in the network. Evaluate spatial cohesion separately with [habitat connectivity](../connectivity/include/ecology/connectivity/patches.hpp). Pairwise corridors, shared costs and displacement effects violate the additive selection model.

Protection of existing stocks and predicted gains from restoring degraded sites require different inputs. The latter depend on a counterfactual, recovery time and management effectiveness. See [systematic planning for nature recovery](https://academic.oup.com/bioscience/article/75/6/472/8118104), [scenario-based conservation under uncertainty](https://www.sciencedirect.com/science/article/pii/S0301479725043713) and the [2026 preprint on robust prioritization](https://ecoevorxiv.org/repository/view/13602/). The proposed sites, scenario coverage, governance constraints, land rights and benefits to affected communities require local assessment.

## Verification

`check_ecology_conservation` compares 200 small objective instances with direct subset enumeration. It also checks interrupted search bounds, budget arithmetic, lock-in, exclusions, site complements and all 22 objectives of the independent MILP benchmark. In the eight-site synthetic example at budget 8, the worst-case objective raises the lowest score from 29.3% to 54.7%. The weighted mean falls from 62.3% to 59.6%. At budget 16 both plans meet every target.
