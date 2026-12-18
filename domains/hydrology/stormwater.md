# Urban stormwater, control storage and a finite pollutant stock

A street can discharge less water over a storm yet still overwhelm a downstream drain for half an hour. Keep volume, rate, duration, storage overflow and exported mass separate. This event model compares changes to a small urban catchment under the same rainfall and records intervals above a declared service threshold. The [World Bank’s urban flood resilience examples](https://www.worldbank.org/en/results/2026/01/26/strengthening-flood-resilience-in-rapidly-growing-cities) describe why a city might consider drainage improvements and wetland or storage measures together.

## Compare two layouts

Link `hydrology::hydrology` in C++20. The [header](include/hydrology/stormwater.hpp) has no data or runtime dependencies beyond the standard library.

```cpp
#include <hydrology/stormwater.hpp>
#include <iostream>
#include <vector>

int main() {
  using namespace hydrology::stormwater;
  // 6,000 m² of pavement and 4,000 m² of soil. The last 500 m² carry no tracer.
  District direct{{{6000, {}, 1, .08, .18, .075},
                   {3500, {6, 120, .25}, 3, .2, .1, .035},
                   {500, {6, 120, .25}, 3, .2}}, {}, .12, .075};
  District retrofit = direct;
  retrofit.surfaces.pop_back();
  retrofit.surfaces[0].routed_fraction = .8;
  retrofit.controls.push_back({500, {25, 100, .25}, 230, 35, 1.8, .008, .22});
  std::vector<Rain> storm{{.5, 5}, {.25, 25}, {.5, 70}, {.5, 30},
                          {.25, 10}, {.5, 4}, {6, 0}};
  for (const auto& site : {direct, retrofit}) {
    auto event = run(site, storm);
    std::cout << event.peak_m3_s << " m³/s  " << event.excess_m3 << " m³  "
              << event.outlet_g << " g\n";
  }
}
```

These synthetic layouts have the same area and initial mobile stock. Both receive 63.25 mm of rain, or 632.5 m³. The last six hours are dry. At a maximum step of 30 seconds the example gives these results.

| Quantity | Direct drainage | With retention cell |
|---|---:|---:|
| Maximum step-mean outflow (L/s) | 156.99 | 135.93 |
| Water arriving above 75 L/s (m³) | 126.58 | 61.22 |
| Emergency spill at the control (m³) | 0 | 130.39 |
| Water exported during the record (m³) | 494.26 | 405.78 |
| Total infiltration (m³) | 132.24 | 220.72 |
| Water remaining at the end (m³) | 6.00 | 6.00 |
| Tracer exported (g) | 1,298.20 | 922.88 |
| Share of exported mass in the first fifth of exported water | 54.01% | 37.80% |

The cell still spills. This spill joins the controlled discharge and bypass flows upstream of the common drainage route. Adding its volume to the downstream capacity excess would double count some water.

## Inputs and resolution

| Object | Fields in declaration order |
|---|---|
| `Soil` | Saturated conductivity in mm/h, wetting-front suction magnitude in mm, volumetric moisture deficit in [0,1]. Zero conductivity seals the surface. |
| `Surface` | Area in m², soil, depression capacity in mm, routing time in hours, initial mobile stock in g/m², washoff coefficient in mm⁻¹, fraction routed to a control, zero-based control index. |
| `Control` | Area in m², soil, total water-equivalent capacity in mm, outlet offset in mm, recession time in hours, maximum release in m³/s, treatment rate in h⁻¹. A zero release limit closes the drain. |
| `District` | Surface array, control array, travel time in hours, downstream threshold in m³/s. Each footprint receives direct rain exactly once. |
| `Rain` | Block duration in hours, intensity in mm/h, optional common gate opening from zero to one. |

`run` starts with empty water stores. It partitions each rain block into equal steps no longer than `max_step_h`, with exact forcing boundaries. To inspect recession, include dry blocks. Reduce the step until the peak, excess volume, duration and load are sufficiently stable for the question. `series` reports step-end times, step-mean rates and end-of-step control water. `overloads` groups consecutive positive exceedances and records their observed interval, peak excess and volume. An interval extending to the end can continue beyond the record.

## Water and mass equations

1. **Classical reference.** `rational_peak_m3_s` takes the maximum moving rainfall intensity at a supplied concentration time. The moving integral has breakpoints when either edge of the window crosses a forcing boundary. The function checks both sets, extending by zeros. For area in m² and intensity in mm/h, $Q=C i A/(3.6\times10^6)$. The coefficient and concentration time are explicit assumptions. Compare the [FHWA urban drainage manual, chapter 4](https://www.fhwa.dot.gov/engineering/hydraulics/pubs/hif24006.pdf).
2. **Infiltration.** For capillary depth $a=\psi\Delta\theta$, cumulative infiltration $F$ and conductivity $K$, the ponded capacity is $K(1+a/F)$. Rain at intensity $i>K$ can start ponding at $F_p=Ka/(i-K)$. Before ponding on an initially dry surface, infiltration follows the rain. Under ponding the increment $d$ solves
   $$
   K\Delta t=d-a\log\left(1+\frac{d}{F+a}\right).
   $$
   `green_ampt` uses a bounded monotone solve, retaining the quadratic leading term for very shallow wetting fronts. With an initial pond, the unconstrained pond depth reaches a minimum at $F_p$. If this minimum would be negative, the first pond empties and the new pond starts when cumulative supply catches up to $F_p$. Dry intervals can drain ponded water. Infiltration persists cumulatively over one event. See the [HEC Green–Ampt formulation](https://www.hec.usace.army.mil/confluence/rasdocs/ras1dtechref/6.5/overview-of-optional-capabilities/modeling-precipitation-and-infiltration/green-ampt).
3. **Runoff and washoff.** Depth remaining after infiltration first fills depression storage. For excess depth $d_e$ a surface releases a fraction $1-\exp(-k_w d_e)$ of its remaining stock. Direct rain has no tracer. Both water and washed mass enter a patch routing store. Each linear routing store solves $\dot S=u-S/\tau$ for a constant input rate over the step. Time zero for the lag denotes immediate transfer. Routing follows each surface before the fraction to a control is separated.
4. **Control.** Each cell receives the sum of routed inflows and its own rainfall. The model infiltrates the available depth, then releases from live volume above the outlet offset, capped by cell capacity. The release law is $g\min(Q_{\max},V_{\rm live}/\tau)$ in consistent units. A capacity-limited release can enter exponential recession within a step. After release, water above the rim spills. All remaining tracer after first-order treatment shares one concentration for infiltration, controlled release, spill and retention. Advancing these exchanges sequentially introduces time discretization error. This is a lumped retention or bioretention approximation with one store. A layered medium, clogging, head-dependent exfiltration, evapotranspiration and drain backwater require more detail. Compare the EPA SWMM reference manuals for [hydrology](https://nepis.epa.gov/Exe/ZyPURL.cgi?Dockey=P100NYRA.TXT) and [water quality and controls](https://nepis.epa.gov/Exe/ZyPURL.cgi?Dockey=P100P2NY.TXT).
5. **Outlet.** The total routed volume includes flow above capacity. Capacity is a diagnostic threshold. Backwater, pipe surcharging, two-dimensional inundation, economic losses and service access need additional models. `mass_share(event,f)` interpolates exported pollutant mass at cumulative outlet volume fraction $f$ and returns an empty optional when no positive water or mass has exited.

The signed volume residual is rainfall minus infiltration, export and final storage. Final storage includes depression storage, the patch and common routing stores and all cells. The signed mass residual starts with the initial stock and subtracts the surface stock left, mass still in water, mass infiltrated, mass removed and mass exported. Infiltrated pollutant leaves this surface model. Its subsurface fate remains unknown.

## Robustness and verification

Use `compare` on `Scenario{baseline, alternative, storm}` pairs. Each pair must have the same total footprint. The reported lower and upper bounds come from **paired differences**, baseline minus alternative, across the supplied cases. Negative values indicate an increase. Vary soil wetness, conductivity, surface loading, rainfall shape and the outlet limit. The range depends on the cases supplied and carries no statistical confidence level. For two different gate schedules under one storm, run the two alternatives separately with identical durations and intensities.

[Tests](tests/check_stormwater.cpp) cover dry intervals, depletion and renewed ponding, spill, partial opening, washout, separate cells, service intervals, budget closure and refinement against an [independent SciPy calculation](tests/stormwater_reference.py). In the sealed control benchmark the continuous ODE gives 27.86449 m³ and 139.29346 g at the outlet. Reducing the step from 30 to 1.875 seconds lowers absolute errors from 0.01174 to 0.00074 m³ and from 0.17371 to 0.01078 g. These checks establish numerical behavior for specified forcing. They provide no field calibration.

Current work on [bioretention design factors](https://www.sciencedirect.com/science/article/pii/S0022169426003458) compares peak, volume and overflow outcomes under different storms. [System-level control benchmarks](https://www.mdpi.com/2073-4441/16/21/3078) extend the prescribed schedules here to networks. Field applications need monitoring of runoff, bypass, subsurface drainage and concentration through the event. Check design storms and maintenance assumptions against local conditions before inferring resilience benefits.
