# Atmospheric aerosol chemistry

Why can two air parcels with the same mass of organic material produce different numbers of cloud condensation nuclei? Size, volatility, transfer time and mixing matter. The `chemistry::aerosol` C++20 target connects three calculations.

| Question | Header | Result |
| --- | --- | --- |
| What mass condenses after a temperature or concentration change? | [partition.hpp](include/chemistry/aerosol/partition.hpp) | Bulk absorbing mass, gas and condensed inventories, local sensitivities |
| Will the particles reach that state in time? | [uptake.hpp](include/chemistry/aerosol/uptake.hpp), [sections.hpp](include/chemistry/aerosol/sections.hpp) | Transient growth, evaporation, size competition and organic curvature |
| Which dry particles take up enough water to activate? | [kohler.hpp](include/chemistry/aerosol/kohler.hpp), [activation.hpp](include/chemistry/aerosol/activation.hpp) | Humidity growth, critical points, activated number and dry volume, inverse constraints |

See the [gas and particle guide](partition.md) for derivations and worked transient cases. The [activation guide](activation.md) explains the exact κ-Köhler calculation, size distributions and mixture fitting. The [ACE-SPACE experiment](ace.md) tests cloud condensation nucleus (CCN) number against separate instruments aboard an Antarctic expedition.

## A size-resolved calculation

This hypothetical parcel contains three particle groups and two organic vapours. The data specify each global inventory once. The seed and initial condensed masses belong to individual groups. Starting with 2 and 4 µg/m³ in total leaves 1.69 and 3.75 µg/m³ in the shared gas.

```cpp
#include <chemistry/aerosol/sections.hpp>
#include <iostream>

int main() {
  using namespace chemistry::aerosol;
  SectionalParcel parcel{
      {{{2, .45, 75000}, 1280, .10, {.21, 5e-6, .35}},
       {{4, 40, 50000}, 1200, .08, {.18, 6e-6, .90}}},
      {{4000, {.02, 1400, .05}, {.01, 0}},
       {600, {.80, 1500, .30}, {.20, .20}},
       {30, {.70, 1000, .01}, {.10, .05}}},
      .035};
  for (double tension : {.035, 0.}) {
    parcel.organic_tension_N_m = tension;
    auto result = evolve(parcel, 3600, 298.15);
    auto modes = result.parcel.dry_modes();
    auto ccn = activated(modes, .012);
    std::cout << modes[0].median_nm << ' ' << ccn.number_cm3 << '\n';
  }
}
```

With organic curvature at 0.035 N/m, the smallest group grows to 41.66 nm and the activated number is 630 cm⁻³. A flat organic interface gives 47.61 nm and 4,630 cm⁻³. Water curvature is present in both activation calculations. The example deliberately places the 1.2% test supersaturation between the small group's two activation thresholds. Every group is monodisperse, so all 4,000 small particles per cm³ move across the threshold together. Use a resolved size distribution for atmospheric interpretation.

### Units

| Quantity | Input |
| --- | --- |
| Particle number, particle diameter | cm⁻³, nm |
| Mass of vapour, condensed material or seed per volume of air | µg/m³ |
| Material density, molar mass, effective vaporization enthalpy | kg/m³, kg/mol, J/mol |
| Temperature, time, gas diffusivity, surface tension | K, s, m²/s, N/m |
| Relative humidity, supersaturation, mass accommodation | Fractions. For example 90% RH is `.90` and 0.2% supersaturation is `.002` |
| Hygroscopicity κ and volume fraction | Dimensionless |

`Vapour` stores total inventory, effective saturation concentration at the reference temperature and enthalpy. `Condensable` adds dry density, κ and a `GasTransport` triple of molar mass, diffusivity and accommodation. `Constituent` contains condensed mass, density and κ. All concentrations in one simulation must refer to the same volume basis. Temperature changes affect the constitutive relations. There is no implicit expansion or dilution of that volume.

## Scope and research directions

Each kinetic calculation uses a prescribed temperature and a single well-mixed absorbing organic phase per particle. Water is diagnosed from the dry particle after organic transfer. Prescribe the supersaturation separately. To predict cloud droplet number during ascent one would also need aerosol competition for water, cooling, latent heating and transient water uptake. Neither CCN activation nor aerosol surface tension alone determines a cloud radiative effect.

- The [Pankow absorption model](https://www.sciencedirect.com/science/article/pii/1352231094900930) and [Donahue et al. volatility basis set](https://doi.org/10.1021/es052297c) motivate the effective saturation concentrations. A [2025 diagonal basis set](https://pubs.rsc.org/en/content/articlehtml/2025/ea/d5ea00062a) explores how to represent the range of organic vapours that contribute to growth. The present inputs are explicit bins supplied by the caller.
- The [MOSAIC aerosol model](https://doi.org/10.1029/2007JD008782) illustrates the larger problem of dynamic aerosol composition across sizes. [Research on effective accommodation](https://gmd.copernicus.org/articles/19/11405/2026/) treats phase state and internal diffusion. [Recent growth measurements and modelling](https://acp.copernicus.org/articles/26/12037/2026/) examine how composition, volatility and diffusivity can compensate as temperature changes. Here the per-compound accommodation and diffusivity are prescribed for each call. The code omits internal gradients, chemical aging, nucleation, coagulation and deposition.
- [Petters and Kreidenweis](https://acp.copernicus.org/articles/7/1961/2007/) connect κ to water uptake and activation. [Recent mixing-state measurements](https://acp.copernicus.org/articles/26/17805/2026/) demonstrate that a sharp activation cutoff can bias retrieved hygroscopicity. [Descriptor-based learning for organic aerosol](https://acp.copernicus.org/articles/26/17039/2026/) offers another way to estimate composition-dependent κ when chemical descriptors are measured. The ACE comparison here fits number observations alone.

Use [solution chemistry](../solutions/) for separate aqueous speciation and [phase equilibria](../phases/) for bulk activity or equation-of-state models. Transform their species and concentration conventions before any coupling. Gas-phase production or transport from [air quality](../../air-quality/) must be supplied explicitly.

## Checks

From the repository root with the [chemistry prerequisites](../) available, run the following.

```sh
cmake -S domains/chemistry -B build/chemistry -DCMAKE_BUILD_TYPE=Release
cmake --build build/chemistry --parallel 2 --target \
  check_chemistry_aerosol check_chemistry_activation check_chemistry_partition \
  check_chemistry_uptake check_chemistry_sections
ctest --test-dir build/chemistry --output-on-failure \
  -R '^check_chemistry_(aerosol|activation|partition|uptake|sections)$'
```

Tests run offline. Optional independent references use NumPy, SciPy and mpmath. Run `python3 domains/chemistry/aerosol/tests/references.py` to reproduce the high-precision activation, nonlinear vector equilibrium and Radau time integration results in the tests. The [field comparison](ace.md) has its own opt-in data download and independent numerical check.
