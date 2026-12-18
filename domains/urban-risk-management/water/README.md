# Urban water service under joint outages

Which repair gets the most water through the network, and which restores adequate service to the most residents? [The World Bank’s study of water infrastructure resilience](https://documents.worldbank.org/curated/en/960111560794042138/pdf/Water-Infrastructure-Resilience-Examples-of-Dams-Wastewater-Treatment-Plants-and-Water-Supply-and-Sanitation-Systems.pdf) motivates measuring disruptions through the services people receive. These questions can lead to different schedules even in a two-branch network.

Link `urban_risk_management::water` and use C++20. [The service model](include/urban_risk_management/water/service.hpp) evaluates dated closures on [civil engineering’s hydraulic network](../../civil-engineering/theory/water-networks.md). [The scheduling and risk functions](include/urban_risk_management/water/water.hpp) compare repair orders and pass joint events to [risk management’s component importance measures](../../risk-management/criticality/include/risk_management/criticality/criticality.hpp).

## Choosing a repair order

```cpp
#include <urban_risk_management/water/water.hpp>
#include <iostream>

int main() {
  using namespace urban_risk_management::water;
  hydraulic::Network net;
  net.reservoirs = {{"R",40,{}}};
  net.junctions = {{"A",0,.002,{}},{"B",1,.001,{}}};
  net.pipes = {{"a","R","A",100,.2,130},{"b","R","B",200,.2,130}};
  Model model(net, {{"A","west",100},{"B","east",400}}, {0,20,.9});
  std::vector<Repair> tasks{{"a",900},{"b",900}};

  for (auto goal : {Goal::volume, Goal::equivalent_hours}) {
    auto plan = optimal_order(model,3600,tasks,goal);
    auto& burden = plan.service.burden.total;
    std::cout << plan.work.front().link << " first, "
              << burden.deficit_m3 << " m3 unmet, "
              << burden.equivalent_person_h << " equivalent person-hours lost\n";
  }

  auto risk = assess(model,3600,tasks,
                     {{"intact",.6,{}},{"joint closure",.4,{"a","b"}}},1);
  std::cout << risk.expected.total.deficit_m3 << " expected unmet m3\n";
}
```

Both pipes start closed in the repair comparison. A crew takes 900 seconds per repair. Serving the larger flow first leaves 3.6 m³ unmet and costs 225 equivalent person-hours. Serving the larger population first leaves 4.5 m³ unmet and costs 150 equivalent person-hours. The event comparison keeps the declared priority `a` then `b`, so the expected unmet volume is $0.4\times 3.6=1.44$ m³. The network, probabilities, work times and pressures are illustrative.

## From network state to service

Use SI inputs. The [network types and EPANET reader](../../civil-engineering/water/include/civil_engineering/water/network.hpp) store metres of head, metres of pipe diameter and length, and m³/s of base demand. Specify integer seconds from the start of the demand and head patterns. The study horizon is explicit and independent of the network’s nominal duration. `Model` takes its own copy of the network.

- `Service{minimum_pressure_m, required_pressure_m, adequate_fraction}` defines two pressure thresholds and one delivery threshold. The defaults of 0 m, 20 m and 0.9 are modelling parameters. Establish applicable service requirements and pressure conventions locally.
- A `Users{junction, group, people, demand_share, priority}` row assigns disjoint users and a share of the junction’s demand. The last two fields default to one. At each consuming junction the shares must be positive and sum to one within $10^{-12}$. They are normalized for roundoff. Each pair of junction and group appears once. A group can span many junctions. Count a person only once. A facility may have demand and zero assigned residents.
- `model.evaluate(end_s, outages, start_s)` uses the half-open interval $[start,end)$, defaulting to start zero. Each `Outage{link,start_s,end_s}` closes a normally open pipe or pump. Omitting both times closes it for the entire study. Overlapping closures of the same asset form a union. Clip intervals to the observation window without resetting the pattern phase.
- The timeline splits at every start, end and pattern boundary. A junction’s explicit pattern takes precedence over the network default. Reservoir heads use only explicit patterns. These piecewise-constant inputs define independent, quasi-steady hydraulic problems. Periods carry actual start and end times, failed links, junction demand, delivery and pressure, and burdens by group. Their integrals sum to `Trajectory::burden`.

For each interval, trace open paths from prescribed heads. Respect pump and check-valve direction. Disconnect supply-free subgraphs before solving so that an isolated high junction cannot supply a lower neighbour through the numerical pressure law. Check reachability again after automatic link status changes. An isolated junction delivers zero and reports no pressure. A connected junction can still have low or negative pressure. The solver must converge with settled statuses and finite diagnostics. Failed solves stop the calculation.

The [EPANET 2.2 manual](https://19january2021snapshot.epa.gov/sites/static/files/2020-05/documents/epanet_userss_manual_2.2.0.pdf#page=122) describes pressure-driven hydraulic analysis. The civil solver uses a regularized Wagner law. For requested rate $d>0$ the ideal delivered fraction at pressure head $p$ is

$$
 f(p)=\sqrt{\operatorname{clamp}\left(\frac{p-p_{\min}}{p_{\mathrm{req}}-p_{\min}},0,1\right)}.
$$

The implementation uses the solved delivery $q$ and $f=q/d$, with flow bounded by zero and the request. The solver’s steep regularization outside the pressure interval and tolerances near status switches can affect near-threshold classifications. Test sensitivity to pressure settings and the delivery cutoff.

## Reading the burdens

[WNTR’s water service availability](https://usepa.github.io/WNTR/apidoc/wntr.metrics.hydraulic.water_service_availability.html) compares delivered and expected demand. Here `delivered_fraction()` divides integrated delivered volume by integrated requested volume. It is absent if no demand was observed. Pool volumes before forming ratios.

For a period of $s$ seconds, a group of $N$ people at a junction, demand share $a$, priority $w$, and nonzero request $d$, use the following contributions.

| Field | Contribution |
|---|---|
| `required_m3`, `delivered_m3` | $a d s$ and $a q s$ |
| `deficit_m3` | $a(d-q)s$ |
| `weighted_deficit_m3` | $w a(d-q)s$ |
| `active_person_h` | $N s/3600$ |
| `below_person_h` | Active person-hours if $f$ is strictly below the declared threshold |
| `isolated_person_h` | Active person-hours if no source can reach the junction |
| `equivalent_person_h` | $N(1-f)s/3600$ |

At zero requested demand these measures accrue zero. An equivalent hour can represent a two-hour period at half service. Binary threshold hours answer a different question. Priority weights change the scheduling objective only. The hydraulic solver assumes the same delivered fraction for all groups at a junction. It does not ration water by priority.

`trajectory.interruptions("B", .9)` returns contiguous observed intervals where less than 90% of the request was delivered at junction B. A spell already underway when observation starts is left-censored. One continuing through the last observed interval is right-censored, even when a repair is scheduled at the window end. Zero demand leaves service unobserved, so adjacent spells terminate and resume with censoring. Avoid treating their observed durations as complete restoration times.

## Restoration and criticality

`Repair{link,duration_s,after,available_s}` describes a nonpreemptive job on a link that failed at time zero. The last two fields default to no prerequisites and immediate availability. Completion returns the link to normal operation. Pressure or a one-way valve can still restrict service. Three calculations use these jobs.

1. **Declared dispatch policy.** `restore(model,horizon_s,tasks,crews)` dispatches ready jobs in list order, accounting for release times and preceding tasks. Crews are identical. Simultaneous ties use crew index and input priority. The returned `work` covers the whole schedule, `finished_s` gives the last completion and `unfinished` counts completions beyond the study horizon. Only the observed part of each outage contributes to service loss.
2. **Exact single-crew order.** `optimal_order(model,horizon_s,tasks,goal,state_budget)` considers all precedence-feasible orders with every job released at zero and no idle time. Choose `Goal::volume`, `Goal::equivalent_hours`, `Goal::below_hours` or `Goal::weighted_volume`. The default state budget is 4096 subsets and can be raised by the caller. The solver reports an exceeded budget. Large or multi-crew problems can use explicit dispatch alternatives.
3. **Joint-event risk.** `assess(model,horizon_s,components,events,crews,goal)` accepts mutually exclusive events with probabilities summing to one. Each `Event{name,probability,failed}` lists the initially failed subset. A component absent from that subset is intact, including a repair prerequisite. By default zero crews keep failures in place. Positive crew counts schedule the damaged subset with the declared priority. All comparisons use the same horizon.

For the exact order, the set $S$ of completed repairs fixes elapsed time $t(S)=\sum_{i\in S} d_i$ for durations $d_i$. Let $L(S,a,b)$ integrate the chosen loss with only $S$ restored over $[a,b)$, splitting at pattern boundaries and clipping to the horizon. The backward recursion is

$$
 V(S)=\min_{i\ \mathrm{ready}}\{L(S,t(S),t(S)+d_i)+V(S\cup\{i\})\}.
$$

After all jobs finish, the remaining intact service cost is the same for every order, so its optimization term can be set to zero. The reported trajectory includes it. A subset can reuse interval evaluations for equal durations. The search needs $O(2^n)$ values and up to $O(n2^n)$ interval evaluations. The argument relies on hydraulic states independent of earlier states. Tank depletion, endogenous controls, crew travel between jobs, changing job durations and deliberate idling require additional state or another optimization model.

**Risk interpretation.** `Risk::baseline` measures intact service. Existing shortages remain in the gross event and expected losses. Subtract the corresponding baseline metric when reporting an incremental contrast. `scenarios` follows input order. `expected` contains probability-weighted burdens by group and in total. `importance.components[i]` corresponds to `links[i]`. For each event, force one component initially failed or initially intact while preserving all other initial conditions and rescheduling repairs. The increase from forcing failure is `criticality`. The decrease from hardening is `risk`. These are interventions on specified scenarios. They can include crew time freed for other repairs. The implementation reuses identical initial states.

If two parallel mains can each supply a district, a 40% probability of joint failure and a 60% probability of neither failure leave a large expected deficit without repairs. Two mutually exclusive single failures of 40% probability each, with a 20% intact event, have the same marginal failure probabilities and no deficit. Marginal probabilities alone cannot determine system losses.

## Evidence, validation and limits

The [Battle of Postdisaster Response and Restoration](https://ascelibrary.com/doi/10.1061/%28ASCE%29WR.1943-5452.0001239) compares approaches to water system restoration. [Maruchu, Remenyte-Prescott and Tolo (2025)](https://link.springer.com/article/10.1007/s10669-025-10012-7) combine pressure indicators and hydraulic simulations in probabilistic resilience assessment. Here event probabilities and repair assumptions are explicit inputs. Observed pressure series, asset records and local disruption histories can inform those inputs. This module does not infer damage from pressure sensors.

Use a reservoir-fed network with prescribed demand and source-head patterns, Hazen–Williams or Darcy–Weisbach pipes and fixed-speed curve pumps. Storage tanks, operating controls, constant-power pumps and pump speed patterns are rejected. The existing civil solver handles some of these in other modes. Check imported networks against the [reader’s supported features](../../civil-engineering/water/include/civil_engineering/water/network.hpp). The bridge cannot recover features omitted during import. A closed link represents successful isolation. Bursts leaking before isolation, pressure transients, water quality, contamination, finite source volumes and household coping behaviour are outside the model. These results support comparative screening and require calibration and operational review before field use.

[The independent reference](tests/water_reference.py) runs EPA’s [EPANET](https://www.epa.gov/water-research/epanet) 2.2 through WNTR 1.5.0 on a synthetic three-junction network. It computes each of eight damage states and enumerates all six orders for three repairs. The best order restores east, backup and north in that sequence. Over 4,450 seconds, the reference gives 53.6771 m³ unmet and 916.014 equivalent person-hours. [The C++ checks](tests/check_water.cpp) compare all 24 flow readings, supplied pressures, each repair order’s deficit and the optimum. Maximum differences in the reference run were $6.41\times10^{-8}$ m³/s or less for delivery and $2.72\times10^{-4}$ m³ or less for accumulated deficits. EPANET’s near-zero isolated flows explain part of the difference. Analytical cases also test masking of isolated islands, pattern phase, event union, concurrent crews, grouped volume balance, alternative objectives, censoring and correlation.

Build from the repository root with

```sh
cmake -S domains/urban-risk-management -B build/urban-water -DURBAN_RISK_MANAGEMENT_CHECKS=ON
cmake --build build/urban-water --target check_urban_risk_management_water
ctest --test-dir build/urban-water -R check_urban_risk_management_water --output-on-failure
```

The C++ tests use recorded synthetic values. To recompute the independent fixture, run `python3 domains/urban-risk-management/water/tests/water_reference.py` in an environment with WNTR 1.5.0.
