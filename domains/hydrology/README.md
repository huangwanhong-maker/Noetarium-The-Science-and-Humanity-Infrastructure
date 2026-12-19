# Hydrology

*Catchments, water storage, channels, lakes, stormwater and river oxygen as a height-3 bridge over `geography` and `meteorology` ([ADR 0213](../../development/decisions/0213-natural-domains-and-canonical-reconstruction.md)).* Status: **draft**.

## Scope

- **Catchment water balance:** Strictly mass-conserving HBV-style soil-moisture bucket and fast/slow runoff reservoirs ($\Delta S = P - E - Q$ verified to machine precision).
- **Channel routing:** Single-reach Muskingum routing with supplied travel time and weight. The urban event model also provides linear routing stores.
- **Carpenter's lake phosphorus bifurcation:** $\frac{dP}{dt} = L - s P + r \frac{P^q}{m^q + P^q}$ with a closed-form bistability criterion, numerical fold thresholds ($L_{\mathrm{olig}}, L_{\mathrm{eutr}}$) and hysteresis verification.
- **Hydrological skill & naive baselines:** Nash-Sutcliffe Efficiency (NSE) and Kling-Gupta Efficiency (KGE) scored explicitly against climatological-mean and persistence baselines (*Models of the Dynamics of Nature*, §1.4 & Part 5).
- **Urban stormwater pulse bridge:** Impervious-fraction runoff generator driving coupled urban event-flow and flood-resilience inquiries.
- **[Urban stormwater and pollutant transport](stormwater.md)** combines Green–Ampt infiltration, mixed land cover, detention, gates, overflow, routing, finite-stock washoff and treatment. Compare paired alternatives under common storm scenarios and inspect intervals above a downstream capacity.
- **[Street inundation](inundation/)** couples two-dimensional surface transport and infiltration to shared storage and bidirectional inlets. Compare [six street experiments](inundation/street.md) at two resolutions.
- **[Travel times and outlet response](response.md)** fits nonnegative, unit-volume kernels to observations, includes storage cascades and checks when a reported sensitivity stops applying. The [delivery audit](delivery.md) bounds storage, delay and the smallest compatible outlet tolerance without a fixed response.
- **[Reservoir operations and water security](water_security.md)** computes cyclic active storage and firm yield, simulates supply withdrawals with priority environmental flows and optional hedging, and separates shortage frequency, severity and recovery.
- **[Inflow forecasts and reservoir decisions](inflow/)** fits seasonal transition distributions and sets supply caps before the inflow arrives. Compare mean and upper-tail loss, predictive intervals and service reliability with [15 held-out years of Merced River flows](inflow/merced.md).
- **[River oxygen and treatment](river_oxygen.md)** routes carbonaceous and nitrogenous oxygen demand through tributaries, locates continuous concentration minima and finds a least-cost combination of source reductions across hydraulic scenarios.
- **[Stream metabolism and oxygen monitoring](stream_metabolism.md)** estimates production and respiration from diel oxygen measurements, checks gas exchange uncertainty and measures low-oxygen episodes. A [Connecticut field comparison](stream_metabolism.md#connecticut-field-comparison) tests prediction and interval coverage on 243 later days.

## Build and verify

Run from the repository root with Calx initialized for `hydrology::hydrology` and `hydrology::response`. Initialize Morphe and Physis as well for `hydrology::inundation`. All three targets use C++20.

```sh
cmake -S domains/hydrology -B build/hydrology -DCMAKE_BUILD_TYPE=Release
cmake --build build/hydrology --parallel 2
ctest --test-dir build/hydrology --output-on-failure
```

The eight core programs run offline with 440 checks. Inundation adds two programs and 163 checks. Travel times and delivery add three programs and 120 checks. The `hydrology::inflow` target adds one program with 181 checks and requires only Calx. Optional Python scripts use SciPy and NumPy to reproduce independent numerical references.

```sh
python domains/hydrology/tests/stormwater_reference.py
python domains/hydrology/tests/water_security_reference.py
OPENBLAS_NUM_THREADS=1 python3 domains/hydrology/tests/river_reference.py
OPENBLAS_NUM_THREADS=1 python3 domains/hydrology/tests/metabolism_reference.py
```

The [optional field test](stream_metabolism.md#reproduce-and-verify) checks the C++ estimates against a dense Gaussian calculation on public USGS observations. It reports where simple baselines outperform the model and where uncertainty bands miss the target coverage.

The event and reservoir models use different clocks. Convert runoff to a routed volume over a supply period before treating it as reservoir input. For inundation use the spatial solver above. Treatment chemistry and pressurized pipe hydraulics require additional models.
