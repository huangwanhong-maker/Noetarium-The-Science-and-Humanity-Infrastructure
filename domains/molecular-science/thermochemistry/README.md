# Molecular thermochemistry and gas equilibrium

[Nuclear thermochemistry](nuclear.md) treats discrete levels, periodic hindered rotors and coupled diatomic rotation and vibration. It shows how to replace harmonic contributions without double counting them.

[Equilibrium response](sensitivity.md) covers analytic composition derivatives, frozen and equilibrium heat capacities, sound speed and constant-enthalpy or constant-entropy temperature solves.

Use the C++20 target `molecular_science::thermochemistry` for isolated-molecule
thermal corrections, NASA seven-coefficient ideal gases, reaction properties,
transition-state rates and equilibrium compositions. Temperatures are in K,
pressures in Pa, energies in J/mol, and heat capacities and entropies in
J/(mol K). The default pressure is 1 bar (100,000 Pa).

```cpp
#include <molecular_science/thermochemistry/examples.hpp>
#include <iostream>

int main() {
  namespace tc = molecular_science::thermochemistry;
  const auto steam = tc::ideal_gas(tc::water(), 298.15);
  std::cout << steam.zero_point << " J/mol, " << steam.entropy << " J/(mol K)\n";
  for (double t : {500., 1000., 2500.}) {
    const auto eq = tc::water_gas_shift(t);
    std::cout << t << " K, " << 100 * eq.moles[2] << "% CO conversion\n";
  }
}
```

The second calculation starts with one mole each of CO and water vapour.
It allows precisely CO, H₂O, CO₂ and H₂ in that order. In this restricted
system CO conversion falls from 92.13% at 500 K to 28.67% at 2500 K.
It is pressure independent because CO + H₂O ⇌ CO₂ + H₂ conserves total
moles. Allowing CH₄ changes the prediction, including the pressure response.
These are equilibrium limits. Reaction times, catalysts, condensed water,
solid carbon and dissociation into radicals are outside this example.

## From a molecule to thermodynamic properties

[`ideal_gas.hpp`](include/molecular_science/thermochemistry/ideal_gas.hpp)
implements the rigid-rotor harmonic-oscillator (RRHO) approximation described
by [NIST CCCBDB](https://cccbdb.nist.gov/thermox.asp). Set `Molecule::molar_mass`
in kg/mol. Rotational constants, vibrational frequencies and electronic
excitation energies use spectroscopic wavenumbers in cm⁻¹. Repeat degenerate
vibrational modes. Each electronic level carries a degeneracy and an excitation
relative to the ground state. The default is one nondegenerate ground level.
The symmetry number counts indistinguishable proper rotations of the molecule.

For a calculated geometry, `from_modes` accepts atomic masses in daltons,
the ascending principal moments from [geometry](../geometry/) in Da nm²,
the positive wavenumbers from the vibrational modes and the symmetry number.
The conversion uses the [CODATA 2022 dalton](https://physics.nist.gov/cgi-bin/cuu/Value?ukg%7Csearch_for=atomnuc)
and the rotational constant h/(8π²cI) with c in cm/s. Supply a stationary
minimum after projecting out rigid displacements. A smallest moment no
larger than 10⁻¹⁰ of the largest selects a linear rotor. The adapter checks
the count of internal modes, 3N−5 for linear molecules and 3N−6 for nonlinear
molecules. Set any electronic energy separately, converting kJ/mol to J/mol.

The returned `log_q` stores natural logarithms of four partition functions.
For mass m **per molecule**, θ = hcν̃/k and x = θ/T, their definitions are

| Contribution | Partition function | Thermal enthalpy divided by RT |
|---|---|---|
| Translation | (2πmkT/h²)³ᐟ² kT/p | 5/2, including pV |
| Rotation | 1 for an atom, T/(σθᵦ) for a linear rotor, √(πT³/(θₐθᵦθ꜀))/σ otherwise | 0, 1 or 3/2 |
| Vibration | ∏(1−exp(−xᵢ))⁻¹ | Σ xᵢ/(exp(xᵢ)−1) |
| Electronic excitation | Σ gⱼ exp(−xⱼ) | Boltzmann mean of xⱼ |

With the vibrational ground level as reference, the harmonic zero-point
energy is Z = R Σ θᵢ/2. `thermal_enthalpy` is H(T)−H(0), so H(T) equals
the supplied electronic energy plus Z plus that correction. Entropy is
R ln q + [H(T)−H(0)]/T. The output also gives U = H−RT, G = H−TS and
Cp. The electronic heat capacity is the population variance of reduced
excitation times R. The vibrational formulas use `expm1` and `log1p` for
soft and frozen modes. The partition functions omit the electronic minimum
and Z. Include those energies only once.

The approximation needs temperatures large compared with rotational
temperatures and treats rotations classically. It omits nuclear spin,
anharmonicity, rotation–vibration coupling, hindered internal rotation and
conformer averaging. Very soft harmonic modes can inflate entropy even when
the arithmetic is accurate. [ORCA's thermochemistry discussion](https://orca-manual.mpi-muelheim.mpg.de/contents/structurereactivity/thermochemistry.html)
describes alternatives. Atoms and the quoted molecular examples assume an
ideal gas, even where the stable bulk state would condense.

### Standard states, reactions and rates

`Nasa7::at(T,p)` integrates the [NASA7 representation](https://cantera.org/stable/reference/thermo/species-thermo.html)
of Cp/R over two temperature intervals. The lower fit includes the common
boundary. Evaluation outside the declared interval throws. Entropy shifts by
−R ln(p/p_ref). Formation enthalpy is already in the fit. Use consistently
referenced states when combining species. An RRHO calculation with the default
zero electronic minimum for each molecule cannot supply formation energies.

`reaction(states, coefficients)` sums standard-state properties with signed
stoichiometric numbers, positive for products, and returns log K = −ΔG°/(RT).
The caller supplies a balanced equation. Dimensionless K uses ideal-gas
activities yᵢp/p°. For a transition state, omit the unstable reaction coordinate
from the positive frequency list, verify its identity independently, and
compute ΔG‡ relative to all reactants. Use `Molecule` directly for that mode
list. The minimum-only adapter would reject the reduced mode count.

`log_tst_rate(ΔG‡, T, molecularity, p°, transmission)` gives the natural
logarithm of the numerical rate constant in (m³/mol)^(molecularity−1)/s.
The [Eyring equation](https://goldbook.iupac.org/terms/view/T06470) gives
κ(kT/h) exp(−ΔG‡/RT), multiplied by (RT/p°)^(molecularity−1) for a
concentration rate law. The supplied transmission factor defaults to one.
The calculation does not estimate tunnelling, recrossing or falloff.

## Equilibrium from elemental conservation

[`equilibrium.hpp`](include/molecular_science/thermochemistry/equilibrium.hpp)
minimizes total ideal-gas Gibbs energy at fixed T and pressure p. Give each
species an unsigned atom count per element and a standard state at the same
T and reference pressure p°. Supply a nonnegative feed in moles. Element
order must be the same across the rows. For example, this adds methane
using C, H, O columns.

```cpp
#include <molecular_science/thermochemistry/examples.hpp>
#include <array>

auto with_methane(double t, double pressure) {
  using namespace molecular_science::thermochemistry;
  const std::array gases{GasSpecies{{1,0,1}, gri30::co.at(t)},
                         GasSpecies{{0,2,1}, gri30::h2o.at(t)},
                         GasSpecies{{1,0,2}, gri30::co2.at(t)},
                         GasSpecies{{0,2,0}, gri30::h2.at(t)},
                         GasSpecies{{1,4,0}, gri30::ch4.at(t)}};
  return equilibrate(gases, std::array{1., 1., 0., 0., 0.}, pressure);
}
```

For species amounts nᵢ, fractions yᵢ and formula rows aᵢ the objective is
Σ nᵢ [Gᵢ° + RT ln(yᵢ p/p°)] subject to Σ nᵢ aᵢ = b. The feed fixes b.
Results give moles, fractions, log fractions, total initial and equilibrium
Gibbs energies in J, maximum relative atom imbalance and Newton step count.

1. [Calx simplex](../../../foundations/calx/numerics/optimisation/include/calx/optimisation/linear_programming.hpp)
   finds which absent species could be made without violating the inventory.
   Averaging feasible solutions provides a positive seed on this face.
   An impossible species has fraction zero and log fraction −∞.
2. Pivoted QR removes redundant element balances and projects out arbitrary
   energy offsets per element. At an interior minimum the element potentials
   λ give ln yᵢ = aᵢ·λ − Gᵢ°/(RT) − ln(p/p°) in the original reference.
   The remaining equations enforce normalized fractions and the elemental
   balances. The unknown total amount is also represented logarithmically.
3. Starting from effective energies reproducing the seed, continuation with a
   secant predictor and damped Newton corrections reaches the requested states.
   Each balance uses its own log-sum-exp and analytic derivatives. All original
   inventories are checked again. See [Gordon and McBride](https://ntrs.nasa.gov/citations/19950013764)
   for the free-energy formulation and more general phase models.

The solver is designed for small neutral gas systems. It admits all reactions
consistent with the listed species and atoms. It excludes charge constraints,
nonideal fugacities and multiple phases. A scaled feasible amount below 10⁻¹²
of a species' elemental upper bound can be classified as absent during simplex
initialization. For feasible trace gases the log fraction can remain finite
when the fraction underflows. Very ill-conditioned balances or extreme energy
scales can prevent convergence. Failed solves throw.

## Validation and reproduction

[The checks](tests/check_thermochemistry.cpp) compare absolute entropies at
298.15 K and 1 bar using the NIST WebBook, with molecular constants and heat
capacities from CCCBDB for [CO](https://cccbdb.nist.gov/exp2x.asp?casno=630080&charge=0)
and [water](https://cccbdb.nist.gov/exp2x.asp?casno=7732185&charge=0).

| Gas | RRHO S in J/(mol K) | NIST S | RRHO Cp | CCCBDB Cp |
|---|---:|---:|---:|---:|
| [Ar](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7440371&Mask=1) | 154.8457 | 154.846 | 20.786 | — |
| [CO](https://webbook.nist.gov/cgi/cbook.cgi?ID=C630080&Mask=1) | 197.6482 | 197.660 | 29.126 | 29.14 |
| [H₂O](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=1) | 188.7099 | 188.835 | 33.442 | 33.60 |

[`examples.hpp`](include/molecular_science/thermochemistry/examples.hpp) uses
five fits from [GRI-Mech 3.0 in Cantera 3.2.0](https://github.com/Cantera/cantera/blob/v3.2.0/data/gri30.yaml).
For H₂O at 298.15 K, Cantera gives 188.82804 J/(mol K) at its reference
101325 Pa and 188.93748 at 1 bar. The latter differs from NIST by 0.10248,
larger than the quoted CODATA uncertainty. The tests compare to both sources
separately. Changing the pressure reference to force agreement would make the
implementation inconsistent with Cantera.

Run [`tests/make_fixtures.py`](tests/make_fixtures.py) with Cantera 3.2.0
and NumPy to regenerate [the reference file](tests/fixtures/cantera.txt).
It contains T, p, reaction ΔH, ΔS, ΔCp, ln K, the four-gas CO₂ fraction
and all five mole fractions with methane allowed. The 21 cases span 500–2500 K
and 0.1, 1 and 10 bar. The largest absolute fraction difference against the
independent VCS solver is below 5 × 10⁻¹⁰. These comparisons check the
equilibrium algorithm using the same property data. A closed-form four-species
solution, a dissociation with changing total moles, thermodynamic derivatives,
trace and inaccessible species and direct elemental balances provide separate
checks. The normal C++ tests read local data and require no Python installation.
