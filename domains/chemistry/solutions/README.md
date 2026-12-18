# Aqueous equilibrium

[Coupled speciation and mineral equilibria](speciation.md) solve a shared multicomponent inventory with ionic complexes, multiple pure solids, mixing, precipitation energies and local sensitivities. Use this model for coupled calcium, carbonate and sulfate balances.

[Buffer response and titrations](titration.md) extend this model to finite additions of acid or base, endpoint inversion and a fixed neutral carbon dioxide reservoir.

[Interfacial electrostatics](interface.md) couples the bulk liquid to protonation, compact and diffuse layers, excess adsorption and differential capacitance.

[Overlapping double layers](confinement.md) add unequal planar walls, disjoining pressure, coupled capacitances and a uniform Donnan approximation.

[Charged transport](transport.md) adds spatially resolved currents, blocking and reservoir boundaries, voltage steps and steady reversal potentials.

[Channel impedance](impedance.md) linearizes ion transport about a stationary solution and resolves the complex response of the field, currents and concentrations.

[`aqueous.hpp`](include/chemistry/solutions/aqueous.hpp) models independent acid families in a closed aqueous solution. Use molalities relative to 1 mol/kg. List each family's total, fully protonated charge and successive thermodynamic pKa values. The population vector follows that same protonation order. Spectators are explicit. Supply the sodium concentration separately for a sodium salt.

```cpp
#include <chemistry/solutions/aqueous.hpp>
namespace aq = chemistry::solutions;
auto buffer() {
    aq::Mixture mixture{{{0.1, 0, {4.76}}}, {{0.05, +1}}};
    return aq::speciate(mixture, aq::Model::davies);
}
```

At fixed ionic strength the code solves electroneutrality in [pH](https://goldbook.iupac.org/terms/view/P04524), defined here through hydrogen ion activity. Adjacent concentrations have log₁₀ ratio pH − pKa + log₁₀(γᵢ/γᵢ₊₁). Normalizing these ratios conserves each family. Water contributes both H⁺ and OH⁻. Use `pkw` to specify the water constant. Its default is 14.

The ideal convention sets every activity coefficient to one. The Davies option solves an outer equation for $I=\sum m_i z_i^2/2$ using $\log_{10}\gamma_i=-0.509 z_i^2(\sqrt{I}/(1+\sqrt I)-0.3 I)$. It is a dilute aqueous approximation at about 25 °C. Inputs above I = 0.5 mol/kg in the self-consistent solution are refused. Smaller strengths can also need specific interactions or complexation. See the [PHREEQC manual](https://water.usgs.gov/water-resources/software/PHREEQC/documentation/phreeqc3-html/phreeqc3.htm) for more general models.

`precipitate` is a separate ideal single-salt balance given analytical totals and log₁₀ of the [solubility product](https://goldbook.iupac.org/terms/view/S05742). It handles common ions and an initially undersaturated solution. Coupled solids, gas exchange, redox, ion pairing and specific activity models are outside this calculation. The [tests](tests/check_solutions.cpp) cover acid, salt, polyprotic and ampholytic mixtures and precipitation stoichiometry.
