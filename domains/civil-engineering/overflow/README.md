# Capturing combined sewer overflows

Should a tank take the first water that arrives, or hold some space for a more polluted pulse? The answer depends on the inlet, available storage, the time left to pump and the information reaching the gate. Equal captured volumes can carry very different pollutant loads.

The [Berlin experiment](berlin.md) puts this question to 22 monitored overflows. A rule using delayed chemical oxygen demand readings improved training performance. On ten subsequent events it captured **13.23 kg less** oxygen demand than simple passive storage. The example examines the uncertainty of that comparison and a case where a wider inlet becomes essential.

Link `civil_engineering::overflow`. These C++20 headers depend only on the standard library.

| Question | Entry points |
|---|---|
| Where does the water go, and when does the pollutant leave? | [`passive`, `replay`](include/civil_engineering/overflow/balance.hpp) |
| What can a gate do with information available at the time? | [`control`, `train`](include/civil_engineering/overflow/control.hpp) |
| What is the maximum possible capture with perfect knowledge? | [`ideal_capture`, `optimize`](include/civil_engineering/overflow/scheduling.hpp) |
| Can storage alone reach a target? | [`size_storage`](include/civil_engineering/overflow/sizing.hpp) |
| How sensitive is a comparison to uncertain concentrations? | [`compare`](include/civil_engineering/overflow/uncertainty.hpp) |

## A delayed pulse

```cpp
#include <civil_engineering/overflow/control.hpp>
#include <civil_engineering/overflow/scheduling.hpp>
#include <iostream>

int main() {
  using namespace civil_engineering::overflow;
  Facility tank{2,1};
  Event pulse{{1,1,40,0,40}, {1,1,40,0,40}, {1,1,1000,0,1000}};
  Rule reserve{100,.5,2,1};
  for (auto run : {passive(tank,pulse), control(tank,pulse,reserve),
                   ideal_capture(tank,pulse)}) {
    std::cout << run.admitted.m3 << ' ' << run.admitted.kg << ' '
              << run.bypassed.kg << ' ' << run.stored.kg << '\n';
  }
}
```

All three methods admit 2 m³. The passive tank fills before the last pulse and captures 0.08 kg. The gate admits the first block. The first sensor reading then leads it to keep half the tank free. The reservation expires at two seconds. The gate captures 1.04 kg, the most that perfect foresight could obtain. With the pump off, **all captured mass is still in the tank**.

### Physical boundary and units

We start with water that would otherwise spill. A side inlet directs a controllable part of this stream into one mixed tank, with a pump transferring water to a separate downstream system. Unadmitted water bypasses the tank without mixing. The pump may accept direct flow even at zero storage. If the real tank spills previously mixed water over a weir, or if changes at the inlet affect upstream flows, a different hydraulic model is needed.

* `Facility{capacity_m3, inlet_m3_s, initial}` sets tank capacity, maximum admission rate and optional initial `Amount{m3, kg}`. Initial mass must be zero when the tank is empty.
* `Block{seconds, flow_m3_s, concentration_mg_l, pump_m3_s, reading_mg_l}` holds the duration, incoming rate, concentration for mass accounting, maximum transfer rate and optional sensor reading. A zero pump rate describes an outage. The sensor can be absent or biased. An accounting concentration is still required.
* `Event` is a sequence of constant blocks. Durations can vary. Use a dry block to represent continued pumping after the flow stops. Split a block at changes in forcing or operating conditions.
* `replay` takes **volumes** admitted uniformly over each block. It rejects infeasible schedules. The passive case admits the largest feasible volume every time. The reported peak bypass rate is the maximum block mean.
* `Run` includes `steps`, totals and final storage. Both water and pollutant residuals are initial storage plus inflow minus bypass, transfer and terminal storage. Transfer includes any initial contents pumped out. Admission counts new material only.

A kg of chemical oxygen demand (COD) denotes oxygen equivalent. Capturing this load does not establish a reduction in river oxygen depletion. That requires the fate of retained water, treatment, later discharges and a receiving-water model. The [hydrology domain](../../hydrology/README.md) has separate methods for [rainfall runoff and washoff](../../hydrology/stormwater.md), street inundation and river oxygen. This module takes an overflow record or scenario as input. It neither computes sewer surcharging nor chooses flood-safe operations.

## Continuous storage and mixing

For a block of duration $\Delta t$, let $V=Q\Delta t$ be incoming volume, $A=\min(Q,I)\Delta t$ the inlet limit and $D=P\Delta t$ available transfer. If current storage is $S$ and capacity is $B$, admit a volume $x$ satisfying

$$
0\le x\le \min(A,B-S+D), \qquad S'=\max(0,S+x-D).
$$

The pump transfers $\min(D,S+x)$ and bypass is $V-x$. These limits are exact for uniform admission. The level is monotone within the block until it reaches zero. When empty, the pump can transfer at most the contemporaneous admission rate. Pump capacity unused in one block cannot be saved for later.

The code uses the completely mixed balance in the [EPA storage and sedimentation design manual, equation A-5](https://nepis.epa.gov/Exe/ZyPURL.cgi?Dockey=P1008CHX.TXT) with zero decay. Convert concentration from mg/L to kg/m³ by dividing by 1,000. For $C$ in kg/m³, mass $M$ in kg and time $u$ scaled from zero to one, the balance while wet is

$$
\frac{dM}{du}=x C-D\frac{M}{S+(x-D)u}.
$$

For positive starting and ending storage the exact update is

$$
f=\frac{\log(S'/S)}{x-D}, \qquad
M'=M e^{-Df}+ C S'(1-e^{-xf}).
$$

If $x=D$, then $f=1/S$. The implementation uses `log1p` near equal flows and `expm1` for small mass fractions. An initially empty tank retains $CS'$ and a completely drained tank retains zero mass. Unpumped water and its mass remain available to subsequent blocks. There is no settling, reaction, resuspension or selective withdrawal.

```cpp
#include <civil_engineering/overflow/balance.hpp>
#include <iostream>

int main() {
  using namespace civil_engineering::overflow;
  Facility tank{20,4,{10,20}};
  auto event = replay(tank, {{5,4,1000,2}}, {20});
  tank.initial = event.stored;
  auto dry = passive(tank, {{10,0,0,2}});
  std::cout << event.stored.kg << ' ' << event.transferred.kg
            << ' ' << dry.transferred.kg << '\n';
}
```

Storage doubles to 20 m³. The 10 kg of initial mass above the incoming concentration falls to 5 kg of excess. The tank holds 25 kg and the pump has transferred 15 kg. The dry interval transfers the remaining 25 kg.

## Gate with delayed information

`Rule{threshold_mg_l, reserve_fraction, until_seconds, lag_blocks}` compares a completed reading with a concentration threshold. Index the current block by $i$ and use the reading at $i-\text{lag}$. The lag is at least one block. A missing reading, an insufficient history or a reading at or above the threshold leaves the full capacity available. Before the time limit, a lower reading sets the desired storage ceiling $H$ to $(1-r)B$, where $r$ is the reserve fraction. At other times $H=B$.

$$
x_i=\min(A_i,D_i+\max(0,H-S_i)).
$$

A full reservation still allows direct pumping. Existing stored water above $H$ stays in the tank until pumped. The rule checks elapsed time at the start of the block. Its decision uses the current constant inflow and pump rate, the tank level and past sensor signals. It uses no future rainfall or concentrations. This assumes a gate can implement the chosen constant rate over that block. With variable subinterval flows, latency or actuator limits, refine and verify the operating model.

### Fit, constrain and stress a rule

```cpp
#include <civil_engineering/overflow/control.hpp>
#include <iostream>

int main() {
  using namespace civil_engineering::overflow;
  Facility tank{2,1};
  Event early{{1,1,50,0,50}, {1,1,100,0,100}};
  Event late{{1,1,50,0,50}, {1,1,50,0,50}, {1,1,1000,0,1000}};
  std::vector<Case> cases{{tank,early}, {tank,late}};
  std::vector<Rule> rules{{}, {100,.5,2}};
  for (auto fit : {train(cases,rules), train(cases,rules,.95),
                   train(cases,rules,0,.8)}) {
    std::cout << fit.index << ' ' << fit.mean_captured_kg << ' '
              << fit.minimum_mean_advantage_kg << '\n';
  }
}
```

The reserve rule improves mean load capture by 0.425 kg. In the early case it captures only half the volume of passive operation. Requiring 95% of passive volume **in every training case** selects passive operation. So does allowing adversarial measurement errors up to 80% with no volume constraint.

`train(cases,rules,minimum_volume_ratio,relative_radius)` enumerates the supplied rules. Positive case weights are normalized. A case with zero passive admissions imposes no volume constraint. For policy and passive volumes $x_i$ and $b_i$ define $d_i=(x_i-b_i)C_i$. With the accounting concentrations independently allowed anywhere in $[C_i(1-\rho), C_i(1+\rho)]$, the exact minimum advantage in that case is

$$
\sum_i \bigl(d_i-\rho\lvert d_i\rvert\bigr).
$$

Training maximizes the weighted mean of these minima. At radius zero this maximizes captured mass. Ties favor larger mean volume, then input order. Include `Rule{}` among the candidates for a passive fallback. The robustness statement conditions on the signal history. For uncertain **sensor readings** that could change the actions, supply separate cases with modified signals and evaluate those decisions explicitly. These are guarantees on the supplied cases alone.

## A bound from perfect foresight

`optimize(facility,event,reward,terminal_m3)` maximizes $\sum_i v_i x_i$ with a value $v_i$ per admitted m³ and an optional final storage ceiling. Values can be negative. `ideal_capture` uses concentration to maximize gross mass. An optional ceiling below the tank capacity represents a commitment to keep space available. A deadline impossible even with zero admissions raises `std::domain_error`.

For fixed $x_i$ the earliest possible pumping minimizes storage at every boundary. Equivalently, allocate volume to transfer slots at or after its arrival or to remaining storage at the end. Water that waits must occupy storage across every intervening boundary. The resulting network with one node per block has transfer arcs of capacity $D_i$ and storage arcs of capacity $B$. An admission is bounded by $A_i$. Initial water is mandatory.

A double-ended priority queue solves this problem.

1. Reserve the earliest transfer slots for any initial water. Put the current nonnegative-value admission opportunities in the queue.
2. Use remaining pump capacity on the highest values waiting. These volumes are now part of the admission plan.
3. If the queue exceeds available storage, discard the lowest values until it fits. At the last boundary enforce the terminal limit. Keep any opportunities still waiting at the end.

**Why the bound is sharp.** For any value cutoff, the opportunities at or above that cutoff receive transfer and storage priority over everything below it. Their total accepted volume therefore equals that from accepting as much of this subset as possible, with permission to discard excess retrospectively. No other allocation can serve more of the subset. Any unused early transfer slot could have been filled with waiting volume, freeing later storage or transfer capacity. When the waiting volume exceeds storage, the excess must be rejected from some arrival up to that boundary. Repeating the argument at each boundary establishes maximal volume for each cutoff. Integrating those volumes over nonnegative cutoffs gives the total value. Negative-value arrivals can be skipped without tightening any constraint. This argument also covers terminal limits, since the remaining volume must fit the last boundary.

Discarding from the queue changes the **earlier admission plan**. It never removes a particular parcel from the physical tank. The code replays the final schedule with complete mixing. A real-time controller cannot use these retrospective choices. The algorithm takes $O(n\log n)$ time and $O(n)$ memory over $n$ blocks. Each transfer or rejection removes a whole queue entry or finishes the current budget with a partial entry.

```cpp
#include <civil_engineering/overflow/sizing.hpp>
#include <iostream>

int main() {
  using namespace civil_engineering::overflow;
  Event pulse{{1,5,100,1}, {1,1,300,0}, {1,3,1000,1}};
  Facility tank{4,10};
  std::cout << passive(tank,pulse).admitted.kg << ' '
            << ideal_capture(tank,pulse).admitted.kg << ' '
            << ideal_capture(tank,pulse,0).admitted.kg << '\n';
  Event sizing{{1,2,100,0}, {1,1,1000,0}};
  auto estimate = size_storage(sizing,2,.5,.0001);
  if (estimate.ideal)
    std::cout << estimate.ideal->upper_m3 << ' '
              << estimate.passive->upper_m3 << '\n';
}
```

The first comparison gives 1.5 kg for passive, 3.5 kg for ideal capture and 1.1 kg if the ideal schedule must leave an empty tank. The last case can use only the two available pump slots. For the sizing example, capturing half the 1.2 kg total takes 0.6 m³ with perfect foresight. Passive operation first admits 2 m³ at 100 mg/L, then needs another 0.4 m³.

## Is more storage sufficient?

`size_storage(event,inlet_m3_s,target_fraction,tolerance_m3,initial)` first checks the absolute ceiling imposed by the inlet,

$$
\eta_{\max}=\frac{\sum_i C_i A_i}{\sum_i C_i V_i}.
$$

If the target exceeds it, both capacity brackets are absent. Zero total incoming load makes the fraction undefined. For a feasible target, bisection returns separate brackets for perfect foresight and passive operation. The lower endpoint is infeasible and the upper endpoint feasible, subject to floating-point precision. Equal endpoints mean the initial volume alone sets the capacity floor.

For perfect foresight, larger storage expands the feasible set. For passive admission, write free space as $F=B-S$. The update is $F'=\min(B,\max(0,F+D-A))$. Starting with fixed initial water, increasing $B$ never decreases free space or admissions in any block. Both searches are therefore monotone. A sufficient upper bracket is initial water plus all inlet-eligible volume.

The foresight result is a lower bound on the physical capacity needed by any gate. The passive result gives a sufficient capacity under the stated inflow and pump assumptions. Both credit terminal storage and hold initial water fixed. They do not size a treatment plant, certify a discharge limit or prescribe a buildable facility. For independently reset design events, take the maximum capacity requirement across events. For successive events, carry the state between them and include all intervening transfer opportunities.

## Uncertain accounting concentrations

```cpp
#include <civil_engineering/overflow/uncertainty.hpp>
#include <iostream>

int main() {
  using namespace civil_engineering::overflow;
  auto result = compare({{10,0,5,{100,200}}, {20,15,10,{100,200}}});
  std::cout << result.advantage_kg.lower << ' '
            << result.advantage_kg.upper << '\n';
  if (result.advantage_share)
    std::cout << result.advantage_share->lower << ' '
              << result.advantage_share->upper << '\n';
}
```

Each `Assay` holds incoming, baseline-admitted and alternative-admitted volumes in m³ plus an interval in mg/L. The two histories must see the same inflow and the same unknown concentration in each block. The histories are fixed. The library checks volumes against the inflow. Use `replay` to check their hydraulic feasibility.

The difference in admitted load ranges from −0.5 to +0.5 kg. As a fraction of the incoming load, the difference ranges from −10 to +12.5 percentage points. Dividing unrelated interval endpoints would lose the pairing.

For the mass difference, select each concentration endpoint by the sign of $x_i-b_i$. For the ratio, start with all lower concentrations. Each possible increment of incoming mass changes the numerator at slope $(x_i-b_i)/V_i$. Order these slopes from lowest to highest for the minimum and reverse them for the maximum. At a fixed denominator the ordered allocation is optimal by exchange. Between successive full increments the ratio is monotone or constant. The extrema therefore occur at the ordered corners, obtainable in $O(n\log n)$ time. The ratio conditions on positive load and is absent when no positive load is possible. Bounds are exact for independently varying intervals. Common calibration offsets, dependence across minutes and uncertain flow require other error models.

## Research context

* The [EPA SWMM water quality reference manual](https://nepis.epa.gov/Exe/ZyPURL.cgi?Dockey=P100P2NY.TXT) covers pollutant buildup, washoff, conveyance and treatment. Its runoff and network processes are upstream or downstream inputs to this calculation. The [review of first-flush uncertainty](https://doi.org/10.1007/s13201-019-1127-1) gives reasons to test how early mass arrives instead of assuming a universal capture fraction.
* [Model predictive and rule-based control in Montréal](https://pubmed.ncbi.nlm.nih.gov/35749924/) jointly consider distributed green infrastructure and sewer operation. [Control-oriented network quality models](https://pubmed.ncbi.nlm.nih.gov/34134065/) describe how pollution objectives can enter predictive control. Comparing a feasible rule to a foresight bound here asks how much improvement might still be possible with this facility.
* [Huang et al. (2025)](https://www.nature.com/articles/s41545-025-00512-z) study multi-agent learning across drainage, treatment and receiving waters. [Kerger et al. (2026)](https://doi.org/10.2166/wst.2026.351) review the conditions for water-quality information to improve on volume control. For a fair comparison hold actuators and capacities constant, and distinguish the information available to each method.
* [Pei et al. (2026)](https://doi.org/10.1016/j.watres.2026.126500) explore control under communication failures. Here a missing reading restores passive admission. For a proposed installation, examine delayed readings, correlated outages, physical actuator failures and how emergency bypass changes risk elsewhere.

See [the reproducible Berlin study](berlin.md) for the build commands, source data, independent numerical checks and limitations.
