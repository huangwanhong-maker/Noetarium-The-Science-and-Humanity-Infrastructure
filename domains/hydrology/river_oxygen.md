# Can a river meet an oxygen target between monitoring stations?

A discharge can leave dissolved oxygen above a target both at a confluence and at the next station, while the intervening reach falls below it. [`river_oxygen.hpp`](include/hydrology/river_oxygen.hpp) follows a parcel along steady reaches, finds the lowest concentration and reports the length below a user-specified floor. [`river_treatment.hpp`](include/hydrology/river_treatment.hpp) finds a common set of source reductions across several hydraulic or temperature scenarios. For the time history at a fixed station, see [stream metabolism and oxygen monitoring](stream_metabolism.md).

These are screening calculations. The example limits, flows, costs and kinetic rates are hypothetical. Actual management decisions require local ecological endpoints, hydraulic and chemical measurements, independent validation and uncertainty analysis.

## A single reach

Link the C++20 target `hydrology::hydrology`. The units are days and mg of oxygen per litre. The two demand pools represent oxygen still to be consumed through carbon oxidation and nitrogen oxidation.

```cpp
#include <hydrology/river_oxygen.hpp>
#include <iostream>

int main() {
  using namespace hydrology::oxygen;
  const Water inlet{8, 12, 4};
  const Rates k{9, .5, .38, .2, -.13};
  const auto s = sag(inlet, k, 7, 5);
  std::cout << s.end.oxygen << ' ' << s.minimum_mg_l << ' ' << s.critical_days << '\n';
  if (s.below)
    std::cout << s.below->begin_days << ' ' << s.below->end_days << '\n';
}
```

Oxygen falls from 8 to **3.8412 mg/L** by day 2.2500, then recovers to 6.6301 mg/L at the outlet. The concentration is below 5 mg/L from day 0.8891 to day 4.5122 of travel. With uniform velocity this corresponds to 51.8% of reach length. The 7-day parcel balance includes 13.7143 mg/L supplied through the air–water interface, 0.91 mg/L lost to background sinks and 14.1742 mg/L consumed from the two demand pools. This steady spatial pattern gives the exposure of an advected parcel. A fixed monitor could remain in the affected zone as long as the steady conditions persist.

## Chemistry and mass balance

The [Streeter and Phelps study](https://udspace.udel.edu/items/03d5883b-d6e7-4cf6-8a35-e14f9190302f) related deoxygenation to atmospheric exchange. The [EPA stream modeling guidance](https://www.epa.gov/sites/default/files/2019-12/documents/technical-guidance-tmdl-book2.pdf) also describes nitrification, sediment demand and primary production. This implementation adds an independent nitrogenous demand and a signed, constant background source $B$ to the classical sag equation. For constant rates in a reach,

$$
\dot L_i=-r_i L_i,\qquad
\dot O=k(O_* - O)+B-\sum_{i\in\{C,N\}} r_i L_i.
$$

| Input | Meaning |
|---|---|
| `Water{oxygen, carbon, nitrogen}` | Dissolved oxygen, ultimate carbonaceous demand and ultimate nitrogenous demand. All three are in mg O₂/L. |
| `Rates{saturation_mg_l, exchange, carbon, nitrogen, background}` | $O_*$, $k$, $r_C$, $r_N$ and $B$. Rate constants use natural exponentials in day⁻¹. Background has units mg O₂/L/day. |
| `Flow{m3_s, water}` | Positive discharge with a well-mixed composition |
| `Reach{upstream, local, rates, travel_days, length_km}` | Indices of earlier reaches, local inflows, kinetic parameters and positive travel time and distance |
| `Scenario{reaches, floor_mg_l}` | Reaches in upstream-to-downstream order and a common concentration target |

An ultimate oxygen demand differs from a five-day assay or elemental nitrogen concentration. Under a single first-order assay with known rate $r$, the fraction consumed by day five is $1-e^{-5r}$. Any conversion requires compatible definitions of carbon and nitrogen demand and independent calibration. [Stormwater](stormwater.md) exports a generic tracer. Converting its mass to oxygen demand requires a measured relationship and matching flow and time units. Short-lived pulses require a time-varying transport model. [Reservoir releases](water_security.md) can inform low-flow scenarios when a representative discharge, release quality and travel times are available.

For $H(r,t)=(1-e^{-rt})/r$ with $H(0,t)=t$, the exact solution is

$$
O(t)=O_0 e^{-kt}+O_* (1-e^{-kt})+B H(k,t)
-\sum_i r_i L_i(0)e^{-\min(k,r_i)t} H(|r_i-k|,t).
$$

This expression handles equal rates without division by their difference. To locate the minimum, write $v=\dot O$. Then

$$
\frac{d}{dt}(e^{kt} v)= e^{kt} \sum_i r_i^2 L_i(t)\ge 0.
$$

There is at most one downward-to-upward turn. The solver checks both ends, bisects a sign change in the derivative and searches each monotone piece for threshold crossings. A scaled derivative preserves its sign far into the exponential tail. A tangency alone gives zero length below the floor. `Sag::below` clips the interval to the reach. `gas_gain` integrates $k(O_* - O)$ and may be negative in supersaturated water.

[`oxygen.hpp`](include/hydrology/oxygen.hpp) supplies `saturation_mg_l(celsius, pressure_kpa)` for fresh water at 0–40 °C and local absolute pressure between 0.5 and 1.1 atmospheres. It uses the vapor pressure and nonideal corrections in [USGS OWQ 2011.03, equations 6–11](https://water.usgs.gov/water-resources/memos/documents/WQ.2011.03.pdf). `exchange_per_day(k600, celsius, exponent)` uses the [freshwater oxygen Schmidt polynomial](https://pmc.ncbi.nlm.nih.gov/articles/PMC6220971/) for 0–30 °C and $k=K_{600}(600/Sc)^{\mathrm{exponent}}$, with default exponent 0.5. A transfer velocity in m/day must first be divided by depth in metres. Adjust the demand rates separately when varying temperature.

At each junction `route` takes a discharge-weighted mean of all inputs. A reach can feed at most one later reach. An unreferenced outlet leaves the network. Explicit flow splits, tidal cycles, dispersion, lateral storage and withdrawals require other transport equations. `Network::budget` compares local inputs and terminal exports with the reaction and gas fluxes. Each product of discharge in m³/s and concentration in mg/L is multiplied by 86.4 to obtain kg/day. The signed residuals are

$$
R_i=F_{i,\rm in}-F_{i,\rm out}-U_i,\qquad
R_O=F_{O,\rm in}-F_{O,\rm out}+F_{\rm gas}+F_B-U_C-U_N.
$$

**Check `oxygen_limited` before interpretation.** Negative concentrations indicate that assumed aerobic kinetics consumed more oxygen than was available. The extended linear equations retain this diagnostic through the network. Predictions in that regime need oxygen-limited rates, additional redox pathways or a more detailed model. When supplying a biological background flux, avoid counting the same respiration in both that term and the demand pools.

## Choosing source reductions in two regimes

The [synthetic example](examples/tributaries.hpp) joins western and eastern tributaries into a 56 km main reach. A change in flow shifts the low-flow stress between tributaries and the warm case reduces saturation from 9 to 8.2 mg/L. The criterion is 6 mg/L in all three reaches. Each control acts on one local inflow, with a common setting across cases.

```cpp
#include "examples/tributaries.hpp"
#include <iostream>

int main() {
  const std::array regimes{cases::season(false), cases::season(true)};
  auto plan = hydrology::oxygen::least_cost(regimes, cases::options);
  if (!plan) return 1;
  std::cout << plan->cost << ' ' << plan->worst_shortfall_mg_l << '\n';
  for (const auto& result : plan->outcomes) {
    const auto& main = result.segments.back();
    std::cout << main.profile.minimum_mg_l << ' ' << main.critical_km << '\n';
  }
}
```

For this example make the `domains/hydrology` directory visible to the compiler. Each `Control{reach, inlet, carbon_fraction, nitrogen_fraction, cost}` describes the reductions and cost at full intensity. Unique zero-based source indices must denote the same intervention in every case. If the fraction selected is $x$, treatment reduces both specified demands proportionally to $x$, leaving water discharge and incoming oxygen unchanged.

| Cases enforced | West intensity | East intensity | Main intensity | Cost |
|---|---:|---:|---:|---:|
| Cool only | 0.66531 | 0 | 0.99611 | 22.26738 |
| Warm only | 0.44897 | 0.66320 | 1 | 25.26453 |
| Both | 0.66531 | 0.66320 | 0.71154 | 25.76915 |

Without treatment the affected lengths total 68.63 km in the cool case and 67.57 km in the warm case. Neither single-regime plan meets the other regime’s target. The common plan binds on the cool western tributary and warm eastern tributary. The main reach also hits the target 14.44 km downstream in the warm case. A single choice of interventions suffices across both cases at a cost 0.505 above the larger single-case optimum.

### Why the optimization can check every location

With fixed hydraulics and kinetics, oxygen at any location is affine in control intensity. The solver propagates the oxygen gains $G_j$ from removing each source’s demand. For case $s$, reach $r$ and travel time $t$ the problem is

$$
\min_{0\le x\le1}\sum_j c_jx_j,\qquad
O_{sr}(t,0)+\sum_j G_{srj}(t)x_j \ge O_{\min,s}
\quad\text{for every }s,r,0\le t\le T_{sr}.
$$

Fixed checkpoints lead to [linear programming for source allocation](https://archive.nptel.ac.in/content/storage2/courses/105108127/pdf/Module_4/M4L4_LN.pdf). Here the critical locations themselves move with treatment. Starting at zero treatment, `least_cost` locates the largest shortfall, adds that constraint to [Calx’s simplex solver](../../foundations/calx/numerics/optimisation/include/calx/optimisation/linear_programming.hpp), reoptimizes and repeats the continuous search. Each finite relaxation gives a lower bound on cost. A solution feasible everywhere is optimal for the linear model in exact arithmetic. Multiple supplied cases implement robustness to a finite set of conditions, as in [scenario-based waste loading studies](https://pmc.ncbi.nlm.nih.gov/articles/PMC8153652/).

All gains are nonnegative, so full treatment gives a feasibility test. If even this misses a target by more than the numerical tolerance, the result is `std::nullopt`. A solver failure or cut limit throws, never returning an unfinished allocation. The defaults allow 200 cuts and $10^{-8}$ mg/L residual shortfall. Inspect `worst_shortfall_mg_l`, `cuts`, `outcomes` and the cost, then replay with `treated` on other scenarios. A tiny shortfall near a tangent can generate a small positive affected length. Numerical tolerance is separate from a physical margin. Keep costs and units reasonably scaled for the dense linear program. Nonlinear treatment economies, equity constraints, flow changes and condition-dependent removal require a different decision model.

## Verification

The [oxygen checks](tests/check_river_oxygen.cpp) compare the continuous profile with the equal-rate solution, a partitioned reach and random direct calculations. The [treatment checks](tests/check_river_treatment.cpp) include a case whose endpoints both pass while the interior violates the criterion. [`river_reference.py`](tests/river_reference.py) integrates the coupled ODEs with DOP853 and solves a separate HiGHS program with 12,001 checkpoints per reach per regime. Its joint cost is 25.76914905, within $2\times10^{-8}$ cost units of the continuously checked result.

```sh
OPENBLAS_NUM_THREADS=1 python3 domains/hydrology/tests/river_reference.py
```

The reference validates numerical behavior for the chosen steady conditions. For changing flows, [observations of abrupt deoxygenation during floods](https://www.nature.com/articles/s41467-025-62236-5) motivate testing event-specific transport, repeated measurements and time-dependent exchange before applying these assumptions.
