# Where does a storm send the water?

A low street can receive water from rainfall, adjacent terrain and an overloaded drain. The [district model](include/hydrology/inundation/storm.hpp) computes when each cell crosses a depth threshold, how long it stays above, and how much water and dissolved tracer leave through each boundary, inlet and storage outlet.

Use `hydrology::inundation` with C++20. It joins [terrain links](../../geography/terrain/) to [two-dimensional shallow water](../../../foundations/physis/continuum/shallow_water_2d.md), [Green–Ampt infiltration](../stormwater.md) and [bidirectional storage](include/hydrology/inundation/exchange.hpp). The [street comparison](street.md) uses three laboratory rain maps and six experimental runs.

## Rain and surcharge

In this illustration the western two cells share a store. An underground supply enters it after the rain. Starting the store near the street level can reverse flow through the grates.

```cpp
#include <hydrology/inundation/storm.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace hydrology::inundation;
  geography::terrain::Surface land({2, 4, 2., 2.},
      {0., .01, .02, .01, 0., .01, .02, .01}, {{1, 2, .035}, {5, 6}});
  std::vector<Ground> ground(8, Ground{.02});
  ground[3].soil = {12., 100., .2};
  District district(land, ground, {{-.25, .4, 0., 30., .001}},
      {{0, 0, .005, .01}, {4, 0, .005, .01}});
  auto start = district.dry();
  start.storage[0] = {.09, 0.};
  std::array weather{
      Interval{60., {{90., 0., .5}}},
      Interval{15., {}, {{.012, .1}}},
      Interval{60.}};
  auto result = district.simulate(start, weather, {.25, .002, 10000, {0, 3}});
  for (auto& t : result.series)
    std::cout << t.end_s << " s, first inlet returned "
              << t.drainage.at_inlet[0].out.water << " m3\n";
  auto& cell = result.exposure[0];
  std::cout << cell.above_s << " s over 2 mm. Peak " << cell.max_depth_m << " m\n";
  return cell.first_s && std::abs(result.residual.water) < 1e-11
      && std::abs(result.residual.tracer) < 1e-11 ? 0 : 1;
}
```

### Inputs and outputs

| Quantity | Contract |
|---|---|
| Surface | Projected metres, row-major, positive $x$ east and $y$ south. Use side neighbours. Inactive cells are solid. Omitted gate crests close the link, a finite gate passes water above the highest of the crest and the two beds. |
| `Ground` | One Manning coefficient in s/m$^{1/3}$ and one `stormwater::Soil` per cell. Conductivity is mm/h and suction is mm. Zero conductivity seals the cell. |
| `Conditions` | `cells` store depth, unit discharges and kg/m². Soil memory `cumulative_mm` is per cell. `storage` holds m³ and kg per node. Use `dry()` to initialize or pass a previous `final` to continue. Exposure statistics restart with the new clock. |
| `Interval` | Positive duration in seconds. Street inputs may be empty, one spatially uniform rain, or one per cell. Point supplies in m³/s require the complete grid. Rain is in mm/h. Each cell's rain and point supply use the same tracer concentration in kg/m³. Underground inputs are empty or one supply per store. |
| `Options` | Maximum time step, depth threshold, maximum step count and active cell indices for reporting. The time step also obeys a two-stage wave speed bound. Reduce it until source splitting and threshold times converge. |
| `series` | One record per input interval. Flows are **integrated** m³ and kg, with gauge states and node inventories at the end. Divide the volumes by interval duration for mean rates. Subdivide the input blocks for finer reporting. |
| `exposure` | One entry per cell. Ignore masked cells. `first_s` is absent if the threshold is never exceeded. A cell starting above it has first time zero. Duration uses straight segments between complete steps and strict exceedance. Peak is sampled at step endpoints. `depth_seconds` integrates all depths by trapezoids in m·s. |

In each substep the solver moves surface water, applies local supplies and infiltration, solves inlet exchange, then releases storage. Vertical supply adds no horizontal momentum. Infiltration and inlet capture remove local water, momentum and tracer proportionately. The wetting front retains its cumulative infiltration between blocks without soil recovery. This is a first-order split. A storm over an initially dry grid can take the entire first cap before surface water moves. Set the cap for the rainfall and inlet clocks as well as the surface flow.

The boundary ledger counts `in` as water arriving from outside. At each inlet, `in` goes into its store and `out` returns to the street. Both directions can be positive within one record. Internal exchanges cancel from `residual`, which evaluates separately in m³ and kg as

$$
S_0 + P+Q_{\rm point}+Q_{\rm underground}+B_{\rm in}
- I-B_{\rm out}-Q_{\rm outlet}-S_{\rm end}.
$$

Here $S$ includes the street and the stores. Infiltration $I$ leaves the tracked system. The passive label has no decay, deposition or treatment.

## Solving inlet exchange

Each `Store` has a fixed invert, constant area $A_s$ and volume $V$. Its head is $H=z_{\rm invert}+V/A_s$. A store accepts several inlets. Connect each surface cell to at most one inlet. Crests and invert elevations use the same datum as the surface. Each `Inlet` takes an effective aperture $C_d A_o$ in m², an optional discharge cap and an optional weir factor $W$ in m$^{3/2}$/s. Set `check_valve` to block backflow.

For an inlet with rim $z$, define the positive street and store heads above the lip as $u$ and $v$. With per-step transfer $x>0$ into the store, street cell area $A$ and initial depth $h$,

$$
u=[b+h-x/A-z]_+,\quad v=[H-z]_+,\quad
x=\Delta t\,\mathrm{sign}(u-v)\min
\left(C_d A_o\sqrt{2g|u-v|},\ W\max(u,v)^{3/2},\ Q_{\max}\right).
$$

All heads in this relation are **after** the exchange, before outlet release. The orifice branch is a quadratic after squaring. A reverse jet can fall freely until it fills the space below the rim. The forward weir branch uses bisection. Each resulting $x_i(H)$ is nonincreasing, including at clipping and valve transitions. Bracket the store volume from zero to the initial volume plus all potential captures into an empty store. Solve $V=V_0+\sum_i x_i(H(V))$ by bisection. The lower bracket avoids overdrawing the store. Collect all captures before distributing mixed water to the returning jets.

After exchange, a permanent pool of depth `dead_m` lies below the outlet. The live volume $L$ follows $\dot L=-\min(Q_{\max},L/\tau)$. The exact step first releases at capacity and then exponentially. A zero residence time drains the available live water up to the cap. The default outlet capacity is zero. The outlet discharges to the exterior.

### Model choice

- Use the [lumped event model](../stormwater.md) to compare detention controls, washoff, bypass and treatment without street velocities. Use the terrain [static flood stage](../../geography/terrain/) to ask about connection at equilibrium.
- This implementation represents drain storage with common heads. A long reach, pipe friction, dynamic manhole losses, pressurization and wave travel require additional equations. [Rubinato et al.](https://www.sciencedirect.com/science/article/pii/S0022169417304286) calibrate sewer–surface exchange under steady and unsteady conditions. [Kitsikoudis et al.](https://eprints.whiterose.ac.uk/id/eprint/176672/) compare quasi-steady and dynamic manhole models.
- Spatial resolution near drains affects the tributary area and hydraulic gradient. Compare [node-concentrated meshes](https://www.sciencedirect.com/science/article/abs/pii/S0022169426018056) and [culvert formulations](https://www.sciencedirect.com/science/article/pii/S0022169425020682). A raised street crossing can obstruct overland flow even when an underground path exists.
- **Interpretation limits** include uncertainty in rain, soil state, kerb elevations, roughness, blockage and outlet levels. Exposure is simulated water depth and duration. Assess people, buildings, access, vulnerability and validation separately before using it in a resilience study.

## Verification

Run from the repository root with Calx, Morphe and Physis initialized.

```sh
b=build/hydrology
cmake -S domains/hydrology -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2 --target check_hydrology_inlets \
  check_hydrology_inundation reference_hydrology_inlets
ctest --test-dir "$b" -R '^check_hydrology_(inlets|inundation)$' --output-on-failure
python domains/hydrology/inundation/tests/reference.py "$b/inundation/reference_hydrology_inlets"
```

[Inlet tests](tests/check_inlets.cpp) check the implicit equations directly, the stiff equalization limit, permutation of shared inlets, mixed tracer, dead storage, capacity transitions and check valves. [Event tests](tests/check_inundation.cpp) cover an exact triangular hydrograph, soil memory, barriers, masks, surcharge and restarting a compound storm.

The optional [NumPy and SciPy calculation](tests/reference.py) solves for each final **street depth** against a trial storage level with Brent's method. The [batch comparison](tests/reference.cpp) uses 192 experiments of five inlets each. In 93 cases, at least one inlet captures while another returns water. Across 3,264 final depths, masses, volumes and signed transfers, maximum absolute discrepancy was below $1.8\times10^{-15}$ in the test builds.
