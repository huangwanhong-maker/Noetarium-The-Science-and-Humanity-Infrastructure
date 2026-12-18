# How much water can a reservoir deliver through drought?

A proposed storage volume answers two questions differently. Can it deliver a fixed amount repeatedly over a specified inflow cycle? How severe are shortages under a particular operating policy? The [C++20 header](include/hydrology/water_security.hpp) provides a cyclic design calculation and a separate finite-record simulation. It represents one pooled reservoir with a single supply and a downstream environmental flow target. The [World Bank water storage report](https://www.worldbank.org/en/topic/water/publication/what-the-future-has-in-store-a-new-paradigm-for-water-storage) considers a broader portfolio including natural storage, built assets and combinations of the two.

## A synthetic year

Use `hydrology::hydrology`. All amounts are in m³. Choose a consistent period such as a month and convert rates to volumes before the calculation.

```cpp
#include <hydrology/water_security.hpp>
#include <iostream>
#include <vector>

int main() {
  using namespace hydrology::water_security;
  std::vector<Period> year;
  for (double q : {24., 34., 68., 95., 60., 28., 11., 6., 8., 14., 14., 26.})
    year.push_back({q * 1000, 20000, 5000, 1000});
  if (auto sizing = required_storage(year, .15))
    std::cout << "Active storage " << sizing->storage_m3 << " m³\n";
  if (auto yield = firm_yield(year, 80000, .15))
    std::cout << "Constant delivery " << *yield << " m³ per month\n";

  Reservoir plant{80000, 52000, 10000, .15, 28000};
  for (auto rule : {Hedge{}, Hedge{60000, .4}}) {
    auto result = simulate(plant, year, rule);
    std::cout << result.supply.worst_duration << " months, worst shortfall "
              << result.supply.max_shortage_m3 << " m³\n";
  }
}
```

Each `Period` specifies inflow, requested delivery, downstream target and potential evaporation. With 15% distribution leakage the cyclic design requires 105,235.29 m³ of active storage. The limiting eight-month interval begins in June and ends in January of the following year. At 80,000 m³ active capacity the cyclic firm delivery is 17,121.43 m³ per month.

The simulation changes assumptions. It starts with 52,000 m³, protects 10,000 m³ from supply withdrawals and limits withdrawals to 28,000 m³ per month. Both policies deliver the full downstream target in this example.

| Supply measure | Full requests | Early rationing below 60,000 m³ accessible water |
|---|---:|---:|
| Fully served months | 9/12 | 7/12 |
| Delivered share of annual demand | 89.48% | 86.73% |
| Largest monthly shortage | 13,200 m³ | 8,898.56 m³ |
| Total shortage | 25,250 m³ | 31,840.33 m³ |
| Longest observed shortage | 3 months | 5 months |
| Ending storage | 10,000 m³ | 17,753.33 m³ |

Early rationing lowers the largest monthly shortfall while increasing total shortage during these twelve months. Both shortage episodes continue to the end of the record. Only a longer sequence could show their full durations or the future value of the extra carryover. The example supplies neither a policy preference nor an estimate for a specific city.

## Cyclic sizing and yield

For delivered demand $d_t$, required downstream release $e_t$, fixed evaporation $v_t$, inflow $i_t$ and leakage fraction $\ell$, use the sequent peak recurrence

$$
D_t=\max(0,D_{t-1}+d_t/(1-\ell)+e_t+v_t-i_t).
$$

If total requirements exceed inflow, `required_storage` returns an empty optional. Otherwise a second cycle starting from the first cycle’s terminal drawdown captures intervals crossing the record boundary. The largest drawdown is the minimum active storage. Subtract the first cycle’s terminal drawdown from that capacity to obtain a periodic initial volume. `start` is zero-based. The `length` consecutive periods wrap modulo record length. Zero length means no storage is needed.

`firm_yield` replaces the demand series with a common delivered volume per period, preserving all other terms. It bisects the feasible target between zero and the mean net water available after leakage. An empty result means that environmental and evaporation requirements alone are infeasible at the given capacity. A zero result means these requirements can be met but no positive constant supply can be sustained.

These design functions assume unlimited withdrawal, no reserve and no storage-dependent loss. The repeating record is a scenario. New inflows, alternative downstream constraints or a changing evaporation demand can alter the result. Compare [USACE yield analysis](https://www.hec.usace.army.mil/confluence/ResSimDocs/rsum/yield-analysis) and the [equivalence of sequent peaks and linear programming](https://www.sciencedirect.com/science/article/pii/0022169486901460).

## Simulating operations

`Reservoir` takes capacity, starting volume, reserve, leakage fraction and gross withdrawal limit per period. The last three default to zero, zero and unlimited. Leakage represents physical water lost between withdrawal and delivery. [Non-revenue water](https://blogs.worldbank.org/en/water/water-utility-creditworthiness--reduce-leaks--secure-future) also involves commercial and metering issues. Pressure and pipe failures belong in the [distribution network model](../civil-engineering/theory/water-networks.md).

The following order is explicit and matters when a reservoir empties or fills.

1. Add inflow, evaporate up to the water available, then serve downstream needs up to the remaining water. These two terms can draw on the reserve.
2. Let $A$ be water accessible above the reserve. A zero trigger supplies the usual full-request policy. With `Hedge{T,f}` and $T>0$, the requested fraction is $f+(1-f)\min(A/T,1)$. Physical limits can reduce delivery below that request.
3. Cap withdrawal by accessible water and the withdrawal limit. The delivered amount equals withdrawal times $1-\ell$. `rationed_m3` measures voluntary curtailment relative to the physically possible unhedged delivery **from the same state**. The total shortage includes both voluntary and physical curtailment.
4. Spill water above capacity. End-of-period storage carries into the next step. A signed residual checks initial storage plus inflow against final storage, evaporation, environmental release, leakage, user delivery and spill.

This ordering permits direct use of the period's inflow before spill. It does not resolve subperiod droughts or flood routing. For changing demands compare alternative histories with the same starting conditions. A useful sensitivity analysis varies onset and length of drought, environmental targets, leakage, deficit tolerance and ending storage requirements together.

## Service and recovery

`simulate` scores supply and downstream releases separately. `assess` also works on external targets and credited deliveries bounded between zero and the target. The metrics follow the distinction between frequency, recovery and severity in [Hashimoto, Stedinger and Loucks](https://doi.org/10.1029/WR018i001p00014).

| Measure | Definition |
|---|---|
| `reliability` | Share of positive-target periods fully served |
| `volume_reliability` | One minus the fraction of requested volume left unmet |
| `resilience` | Among failed periods with an observed, positive-target successor, the share followed by full service |
| `mean_failure_m3` | Mean shortfall conditional on a failed period |
| `worst_duration`, `worst_episode_m3` | Largest observed length and largest cumulative volume among contiguous failures. They can occur in different episodes. |

An optional metric with a zero denominator is empty. A period with zero target breaks the sequence of service observations. Episodes use half-open indices `[begin,end)` and flags for unknown onset or recovery. A final failed period contributes to severity but has no observed next period. A deficit within 64 machine epsilons of its target in relative terms is treated as rounding.

## Verification and extensions

[The tests](tests/check_water_security.cpp) compare every circular interval on rotated records, replay the design from its periodic initial state, check the reserve and leakage ledger and distinguish a true recovery from a censored episode. An [optional SciPy linear program](tests/water_security_reference.py) solves for every start storage and spill with a cyclic boundary constraint. It independently checks the example capacity and five firm yields.

The trigger rule illustrates the reasoning behind [supply hedging](https://doi.org/10.1029/2006WR005481). More specialized approaches study [ecological release scheduling](https://doi.org/10.1002/2016WR020128), [adaptive hedging with multiple climate models](https://www.sciencedirect.com/science/article/pii/S0022169426003252) and [forecast-informed reservoir operation](https://doi.org/10.1029/2025WR041515). Such studies need local constraints, multiple hydrological futures and out-of-sample evaluation.
