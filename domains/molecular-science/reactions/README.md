# Closed ideal-gas reaction networks

`molecular_science::reactions` connects molecular graphs and standard-state
thermochemistry to reversible mass action at **constant temperature and
volume**. The user supplies the reactions and forward kinetics. The module
checks balance, constructs reverse rates and follows concentrations and
pressure in time.

Link `molecular_science::reactions` and include
[`mechanism.hpp`](include/molecular_science/reactions/mechanism.hpp).

## A two-state example

This teaching model uses two butane graphs, a synthetic twofold statistical
weight for B and a synthetic first-order rate of 2 s⁻¹. The initial
concentrations are 1 and 0 mol/m³. The analytical B concentration is
`2(1 − exp(−3t))/3` mol/m³.

```cpp
#include <array>
#include <cmath>
#include <iostream>
#include <molecular_science/reactions/mechanism.hpp>

int main() {
  using namespace molecular_science::reactions;
  namespace th = molecular_science::thermochemistry;
  constexpr double rt = th::gas_constant * 500;
  const th::GasState a{500, th::bar, 0, 0, 40, 0, -rt};
  const th::GasState b{500, th::bar, 0, th::gas_constant * std::log(2.),
                       40, -rt * std::log(2.), -rt};
  const Mechanism model(
      {from_smiles("A", "CCCC", a), from_smiles("B", "CC(C)C", b)},
      {{"isomers", {{"A", 1}}, {{"B", 1}}, {2}}});
  const auto state = model.integrate(std::array{1., 0.}, .4);
  std::cout << state.concentrations[1] << " mol/m^3\n";
}
```

Replace the two example states with [ideal-gas or NASA7 states](../thermochemistry/README.md)
computed at the same temperature and reference pressure. Use a common energy
zero convention across species. A change in temperature requires building a
new mechanism. A `Species` can also hold a [graph](../graphs/include/molecular_science/graphs/molecule.hpp)
directly.

## Reactions and balance

* Each named reaction gives two lists of species and positive integer
  coefficients, then `Arrhenius{A, b, Ea}`. Combine repeated species into one
  coefficient per side. A species on both sides enters both rate laws.
* Each atom contributes its element and optional isotope. Attached hydrogens
  include the implicit count assigned by the graph reader. Individually
  retained hydrogen atoms count separately. A labelled isotope and an
  unspecified isotope of the same element have distinct inventories.
  See the [OpenSMILES specification](https://opensmiles.org/opensmiles.html).
* The constructor uses [physis chemistry](../../../foundations/physis/chemistry/include/physis/chemistry/kinetics.hpp)
  to check the composition matrix and formal charge against the stoichiometric
  matrix in exact integers. `network()` exposes a `physis::chemistry::Network`
  with consecutive forward and reverse columns for each input reaction.
  Its rationals encode the evaluated floating-point rates exactly.
* Concentrations always follow the input species order. `inventory(c)` gives
  nuclear counts in mol/m³ keyed by `{atomic_number, mass_number}` and signed
  charge in mol of elementary charges per m³. Zero mass number denotes an
  unspecified isotope. `inventory(c).mass_density(masses)` combines these with
  user-supplied neutral atomic masses in kg/mol. Electronic mass corrections
  for net ionization and binding energy are omitted.

## Units and detailed balance

Use K, Pa, J/mol, mol/m³ and s. With reactant orders α and product orders β,
let ν = β − α and Δν = Σν. The [modified Arrhenius law and elementary
mass action](https://www.cantera.org/stable/reference/kinetics/reaction-rates.html)
give

```text
kf = A T^b exp(−Ea / (RT))
ln K° = −Σ ν_i G°_i / (RT)
ln Kc = ln K° + Δν ln(p° / (RT))
kr = exp(ln kf − ln Kc)
v  = kf Π c_i^α_i − kr Π c_i^β_i
dc_i/dt = Σ_r ν_ir v_r
p = RT Σ c_i
```

`constants()` returns both rates and the two natural logarithms. K° is
dimensionless. Kc is numerical in (mol/m³)^Δν. The conversion follows from
the ideal-gas activities `a_i = c_i RT / p°`. The actual pressure evolves while
p° stays fixed. At detailed balance each net flux vanishes independently.
Shared chemical potentials also enforce the cycle condition on the rate
ratios. `fluxes(c)` reports both directions in mol/(m³ s) and `derivative(c)`
returns the source terms.

For forward order m, A has units (m³/mol)^(m−1) s⁻¹ K^(−b).
To convert a coefficient from m³ and kmol, multiply A by 1000^(1−m) and
divide an activation energy in J/kmol by 1000. Use separate molecularities
for each direction when comparing external rates.

## Integration and limits

`integrate(c, seconds, relative, absolute)` uses [calx Radau IIA](../../../foundations/calx/numerics/integrators/include/calx/integrators/radau.hpp)
with an analytical polynomial Jacobian that remains defined at zero
concentration. The default tolerances are 1e−9 relative and 1e−12 mol/m³
absolute. `max_drift` records the maximum absolute change of any nuclear
or charge inventory across all accepted step endpoints within the call.
The result also includes final pressure and accepted and rejected step counts.

The implicit integrator permits signed Newton iterates. Negative or
nonfinite accepted concentrations raise an exception. No clipping or
renormalization is applied. Rate constants must remain positive and
representable as doubles. Tighten the absolute tolerance for trace species
and check convergence. The dense solver targets small, well-mixed systems.
This model excludes thermal feedback, nonideal activities, phase changes,
pressure-dependent falloff, transport and stochastic trajectories. Balance
checks alone cannot establish feasibility, atom mapping or elementary
mechanisms. The examples use illustrative kinetics with no claim to measured
rates.

## Validation

[The C++ checks](tests/check_reactions.cpp) cover the first-order analytical
transient, a quadratic association equilibrium, unchanged colliders,
a three-step thermodynamic cycle, graph hydrogen and isotope accounting,
formal charge, rejection cases and comparison with physis mass action.

[Reference generation](tests/make_fixtures.py) uses Cantera 3.2.0. It reads
the [NASA gas database](https://github.com/Cantera/cantera/blob/v3.2.0/data/nasa_gas.yaml)
from [McBride, Gordon and Reno, NASA TM-4513](https://ntrs.nasa.gov/citations/19940013151).
The C++ checks evaluate the NASA7 coefficients independently at 1 bar,
including the shift from the file's 101325 Pa. For a synthetic coupling
of ethene + water ⇌ ethanol and ethanol ⇌ dimethyl ether, the reference
uses [Cantera's kinetic constants](https://cantera.org/stable/python/kinetics.html)
and [ideal-gas control-volume reactor](https://cantera.org/stable/reference/reactors/ideal-gas-reactor.html)
with energy evolution disabled. The test spans 425, 550, 700, 1000 and
1250 K with eight snapshots per temperature from 0 through 10⁴ s.
Run `python3 tests/make_fixtures.py` here to regenerate the two numeric files.
The checked-in files allow the C++ test to run offline.

| Maximum discrepancy over the reference cases | Observed with GCC |
|---|---:|
| Forward and reverse rates, relative | 2.91e−14 |
| Concentration | 6.97e−11 mol/m³ |
| Pressure | 3.18e−7 Pa |
| Mass density change | 1.11e−15 kg/m³ |
| Final absolute net flux divided by forward flux | 1.63e−16 |

The comparison uses relative tolerance 1e−10 and absolute tolerance 1e−14
mol/m³ for Radau. It tests numerical agreement for the specified model and
shared thermochemical data. Experimental uncertainty is outside its scope.
