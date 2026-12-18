# Can timing alone explain an outlet record?

A [fixed travel-time response](response.md) may be too restrictive when a storm changes intensity. The [delivery audit](include/hydrology/delivery.hpp) allows a different delay for every parcel. It asks whether **any** assignment from measured or simulated inflows to the observed outlet can conserve water, respect delay and storage bounds, and match all observation intervals. The answer is a pair of complete schedules or a conflicting interval.

## A three-bin example

The street sends 3 m³ at the start. All water must leave within two bins of its arrival. Recorded outlet volumes add to 2.25 m³. If each reading may differ from the true value by the same amount, the smallest compatible error is 0.25 m³ per bin.

```cpp
#include <hydrology/delivery.hpp>
#include <iostream>

int main() {
  using namespace hydrology::response::delivery;
  std::vector<double> source{3., 0., 0.};
  Record outlet{Reading{1.}, Reading{.5}, Reading{.75}};
  auto trial = minimum_tolerance(source, outlet, {0, 2});
  auto& fit = std::get<Tolerance>(trial);
  std::cout << fit.upper << " m3 tolerance, "
            << fit.solution.earliest.peak_storage << " m3 storage\n";
  return std::abs(fit.upper - .25) > 1.e-12;
}
```

Use `assess(source, outlet, limits, radius)` when an error bound is already available. Supply and readings refer to equal-duration **bin volumes**. If a measurement is a mean discharge, multiply by bin duration first.

- `Reading{measured,scale}` allows absolute error `radius * scale`. A zero scale fixes a reading exactly. Use `std::nullopt` for an unobserved interval. Physical releases must be nonnegative, including when a noisy observation is negative.
- `Limits{minimum,maximum,storage}` sets an inclusive range of integer lag bins and an upper bound on the end-of-bin inventory. A zero lag allows immediate release. Defaults allow any nonnegative delay and storage. Start empty. All sources and sinks must be represented.
- `Envelope` gives the earliest and latest attainable **cumulative** releases over the record. Each `Schedule` contains interval amounts, storage and a list of `Parcel{source,arrival,volume}` entries. Matched amounts can split. Any remaining supply is released after the record at the earliest allowed time. No further inflow is assumed. The two schedules are simultaneous bounds at every prefix. They do not separately minimize or maximize each individual reading.
- `Conflict` gives a half-open bin range and a positive volume gap. `too_early` means the requested deliveries exceed the available supply. `too_late` means the allowed deliveries cannot meet a deadline or a storage bound. An empty range means the delay and capacity already disagree at that boundary. `negative_upper` flags a reading whose entire allowed range is negative.
- `minimum_tolerance` brackets the smallest common multiplier using monotonicity. The upper value is feasible. Unless zero already works, `below` gives the conflict at the lower trial. Incompatible exact readings or a capacity below unavoidable storage can still return `Conflict`. Calculations use extended-precision accumulators where available. Treat a conflict near machine precision with appropriate rounding allowances.

## Why the schedules are sharp

Let $A_t$ and $D_t$ be cumulative input and delivery after $t$ bins, both zero at the start. Set $A_t=0$ for negative indices. Denote the minimum and maximum delays by $l,u$ and the storage limit by $B$. Every possible schedule satisfies

$$
\max(A_{t-u},A_t-B)\le D_t \le A_{t-l}.
$$

The upper bound counts only water old enough to leave. The lower bound counts expired deadlines and water in excess of storage. Conversely, match the first unit of outflow to the first unit of supply and proceed in volume order. At every rank, the upper bound ensures the source is old enough. The lower bound ensures it has not missed its deadline. These inequalities therefore suffice even when the original physical mechanism mixes water in a different order.

For a gauge interval $[a_t,b_t]$ propagate the reachable prefix range $[L,U]$ to $[L+a_t,U+b_t]$ and intersect with the cumulative constraints. This gives all reachable cumulative amounts by induction. Each endpoint remembers where its active cumulative bound originated. If the intersection is empty, the intervening gauges and the two bounds give a witness. For a feasible record a backward pass intersects each previous range with $[L_{\rm next}-b_t,U_{\rm next}-a_t]$. The resulting lower endpoints form one complete schedule and the upper endpoints another. Matching the upper endpoints minimizes both peak storage and the maximum parcel delay. The scan and the ordered matching use linear time and space per trial.

See [Le Boudec and Thiran](https://leboudec.github.io/netcal/) for cumulative arrivals, departures and delays, and the [USACE reservoir manual](https://www.publications.usace.army.mil/Portals/76/Users/182/86/2486/EM_1110-2-1420.pdf#page=139) for storage analysis. This test checks aggregate volumes. Inferring the physical age of a particular water sample needs additional evidence, as in [age-ranked storage with tracers](https://agupubs.onlinelibrary.wiley.com/doi/10.1029/2024WR038957).

## A check against the measured street outlet

Reuse the 10 cm [WASHTREET replay](inundation/street.md) with 120 intervals of 5 s. Source is total simulated surface export. Observations are the measured connected outlet of the corresponding laboratory run. A scale of 5 s converts the common multiplier in L/s into a tolerance in L. Each row below allows changing delays, sets no minimum lag and permits 1,000 L of storage, above all supplied totals. These are **hypothetical** limits. Measurements may differ for reasons beyond delivery timing.

| Nominal rain | Minimum tolerance for 60 s maximum lag | 120 s maximum | 240 s maximum | 600 s maximum |
|---:|---:|---:|---:|---:|
| 30 mm/h | 0.1084 | 0.0536 | 0.0391 | 0.0119 |
| 50 mm/h | 0.1262 | 0.0591 | 0.0434 | 0.0090 |
| 80 mm/h | 0.0917 | 0.0570 | 0.0419 | 0.0220 |

The 600 s ceiling permits every parcel to arrive after the observation period. At 50 mm/h, a tolerance of 0.00905 L/s then requires at least 47.88 L peak inventory at the limiting solution, with 23.19–33.26 L still present when the record ends. With a ceiling of 30 L on inventory the required tolerance rises to 0.08871 L/s. At 80 mm/h the earliest reading already exceeds available supply. At 30 and 50 mm/h negative instrument readings bind the least tolerance in the longest-lag comparison.

These discrepancies quantify what assumptions are jointly compatible. They cannot assign error to the instrument, establish the physical storage of the facility, or recover a unique travel-time law. The 5 cm replay gives tolerances of 0.0536, 0.0589 and 0.0571 L/s for the 120 s limit, close to the coarser estimates.

### Checks

Follow the [street reproduction](inundation/street.md#reproduction) first with `--save` at both spacings.

```sh
b=build/hydrology
cmake -S domains/hydrology -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2 --target check_hydrology_delivery example_hydrology_delivery
ctest --test-dir "$b" -R '^check_hydrology_delivery$' --output-on-failure
python domains/hydrology/examples/delivery.py "$b/street" "$b/example_hydrology_delivery"
python domains/hydrology/examples/delivery.py "$b/street" "$b/example_hydrology_delivery" --spacing .05
```

[Offline tests](tests/check_delivery.cpp) enumerate all parcel assignments in 31,104 small instances, including out-of-order releases. The [C++ comparison](examples/delivery.cpp) and [independent SciPy/HiGHS program](examples/delivery.py) check 36 storm, grid and limit combinations. The reference linear program introduces each possible source–destination flow separately, minimizes tolerance, then minimizes and maximizes summed inventory at that tolerance. The largest absolute difference across tolerances, endpoint inventories and peak storage was below $4\times10^{-14}$ in these builds.
