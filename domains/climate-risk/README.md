# Climate risk and adaptation

*Draft. Bridge over [climate](../climate/) and [risk management](../risk-management/) under [decision 0129](../../development/decisions/0129-risk-management-urban-risk-and-disaster-risk.md).*

Compare changing hazards, the people and assets exposed to them, and decisions that can change as observations arrive. The [environment and resilience survey](../../docs/environment-and-resilience.md) places these calculations alongside catchment, biodiversity, air pollution and service models.

| Question | C++20 target | What it computes |
|---|---|---|
| How often will a threshold be exceeded? | [`climate_risk::hazards`](hazards.md) | Annual maxima, covariate-dependent frequency curves, conditional bootstrap and design-life risk |
| Do high water and intense rain occur together? | [`climate_risk::compound`](hazards.md#compound-hazards) | A joint distribution for paired maxima and one-to-one event matching at specified time lags |
| Who or what is exposed? | [`climate_risk::exposure`](pathways.md#losses-and-service) | Group damage and interruption, annual aggregate and largest occurrence, layered cover and empirical tail means |
| Can an index direct support to regions facing large losses? | [`climate_risk::index_support`](index_support.md) | Trigger design, annual budgets, missed support, interval bounds and a [Burkina Faso maize example](harvest.md) |
| When should a project change course? | [`climate_risk::pathways`](pathways.md#decisions-and-lead-times) | Persistent triggers, lead times, project cash flows, service constraints, dominance and worst-case regret |

## Run the checks

From the repository root, with the Calx, Morphe, Physis, Tyche, Kinesis and Klimax submodules initialized, run

```sh
cmake -S domains/climate-risk -B build/climate-risk -DCMAKE_BUILD_TYPE=Release
cmake --build build/climate-risk --parallel 2
ctest --test-dir build/climate-risk -V
```

Use `python data/acquisition/fetch.py freetown-flood-risk` for the optional comparison against simulated losses in the [World Bank/JBA Freetown catalogue](../../data/registry/freetown-flood-risk.json). The C++ checks run without Python or downloads. `SCIENCE_CACHE` can name another cache directory.

The models keep concentration, physical hazard, loss, expenditure and service measures distinct. The project comparisons are conditional stress tests. The domain currently leaves policy-driven asset stranding, hazard-model calibration to a specific place, engineering safety standards and official project ratings to separate assessments.
