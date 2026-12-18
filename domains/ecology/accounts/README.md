# Physical ecosystem accounts on matched grids

Changes in survey coverage can be as important as ecological change. [Physical accounts](include/ecology/accounts/physical.hpp) separate the mapped footprint, the measured condition of persistent ecosystem types, changes in carbon stocks and the service actually used by people. Link `ecology::accounts` with C++20.

The [UN System of Environmental-Economic Accounting](https://seea.un.org/en/methodology/ecosystem-accounting) provides the statistical framework. The [SEEA EA manual](https://seea.un.org/sites/default/files/documents/EA/seea_ea_f124_web_9dec24.pdf) covers ecosystem extent, condition and physical supply and use in chapters 4–7. Here we implement selected physical calculations for screening and reconciliation. Official accounts also require an agreed ecosystem typology, spatial asset delineation, source validation, classifications, revisions and institutional reconciliation. Monetary valuation and national-account integration lie outside the module.

## From cells to a balance

```cpp
#include <ecology/accounts/physical.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace ecology::accounts;
  Grid before{4,1,100,{1,1,2,-1}}, after{4,1,100,{1,2,2,1}};
  const auto land = extent(before,after);
  const auto& type = land.by_type.at(1);
  std::cout << type.contraction_ha << " ha converted, "
            << type.newly_mapped_ha << " ha newly mapped\n";

  Indicator cover{"native cover","fraction",{{1,{0,.8}},{2,{0,.6}}},
                  {.4,.7,.3,missing},{.6,.2,.4,.1}};
  auto state = condition(before,after,std::array{cover});
  std::cout << state.composite.at(1).change << " normalized change on retained cells\n";

  const std::array water{100.,60.,20.,50.};
  const std::array users{Delivery{0,"farms",40},Delivery{0,"households",35},
                         Delivery{3,"households",10}};
  auto flow = supply_and_use(after,Service{"water provision","m3","2025"},water,users);
  std::cout << flow.used << " m3 assigned to users\n";
}
```

The opening and closing areas of type 1 are both two hectares. One hectare converted to type 2 and another entered the mapped footprint. On the only retained hectare of type 1, normalized native cover rose from 0.50 to 0.75. User allocations total 85 cubic metres.

### Extent

`Grid` comes from [ecosystem services](../ecosystems/include/ecology/ecosystems/services.hpp). Supply aligned rows and columns, the nominal cell side in metres, and nonnegative class codes with `-1` for unmapped. The caller must verify the projection, alignment and equivalence of classifications. For geographic cells or a partial region, pass effective hectares per cell to `extent`, `condition` and `carbon_balance`. A zero area excludes the cell at both dates.

`transitions_ha[{from,to}]` includes unmapped cells. For each known type, the closing area equals the opening area plus expansion, minus contraction, plus newly mapped area, minus area lost from mapping. Expansion and contraction only count conversions between observed types. A changed map can reflect revised labels or observation error. Distinguishing reclassification from physical change requires auxiliary information.

### Condition

Declare a name, physical unit, reference levels by type, two measurement arrays and a positive weight for each indicator. A finite observation $x$ maps to

$$
I(x)=\operatorname{clip}_{[0,1]}\frac{x-r_{\rm poor}}{r_{\rm good}-r_{\rm poor}}.
$$

Choose a lower good reference where smaller measurements indicate improvement. References remain fixed across dates. The mean of the clipped scores can differ from clipping the raw spatial mean. Use `indicators.at(name).at(type)` for each indicator, including its raw means and observed hectares. `composite.at(type)` uses the weighted arithmetic mean across indicators only on complete cells.

`opening` and `closing` use each date's observed area. `paired_opening` and `paired_closing` require the same type and valid observations at both dates. `change` is their difference in normalized units. Supply NaN for unmeasured indicators. An empty support returns zero hectares and NaN means. The paired change omits conversions and may still be biased when observation depends on condition.

### Stocks

`carbon_balance` applies opening and closing four-pool densities in Mg C per hectare. Unmapped types and classes without coefficients are unknown. The change in **known** stocks equals the sum of these signed terms.

| Component | Interpretation |
|---|---|
| `persistent_change` | Density changes within the same measured type |
| `conversion_change` | Stock differences where the mapped type changed |
| `entering_support` | Closing stocks only measured at the end |
| `-leaving_support` | Opening stocks only measured at the start, subtracted |

In [the twelve-cell example](tests/accounts_reference.py), the recorded stock rises from 399 to 478 Mg C. Persistent types add 12 and conversions add 20. Changing data support contributes the other 47. Inferring net greenhouse gas emissions would require additional carbon transfers and process information.

### Service flow

`supply_and_use` takes one service, one unit and one accounting period per call. Each cell needs an **extensive** physical ceiling, with NaN indicating an unknown value. Supply one `Delivery` per observed cell and user category. The function rejects duplicate cell-user pairs and any cell total beyond its ceiling, allowing floating-point roundoff. It groups realized transfers by ecosystem type and by user. Both totals equal `used`. The unallocated portion of known potential is reported separately. Unknown cells cannot be used as supply.

For example, a modeled [annual yield](../ecosystems/include/ecology/ecosystems/services.hpp) of one millimetre on one hectare equals ten cubic metres. The water actually available to beneficiaries can depend on routing, withdrawals, quality, infrastructure and timing. A potential yield alone supports no claim of service use. This allocation model suits flows divisible among users. Assess shared, non-rival benefits such as flood protection using a service-specific method that avoids counting the same physical flow multiple times.

## Verification and use

`check_ecology_accounts` checks balances, raw and normalized condition, missing and changed coverage, carbon stocks against the existing grid model, water-unit conversion and allocation failures. [The NumPy calculation](tests/accounts_reference.py) independently builds a weighted transition histogram and evaluates the condition and stock examples. For development applications see the [World Bank’s natural capital program](https://www.worldbank.org/ext/en/topic/environment/natural-capital) and [country-level climate and nature analysis](https://www.worldbank.org/en/news/feature/2023/08/14/what-you-need-to-know-about-how-ccdrs-address-nature).
