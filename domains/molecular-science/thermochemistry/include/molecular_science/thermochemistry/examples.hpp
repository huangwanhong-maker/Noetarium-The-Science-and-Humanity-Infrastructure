// Spectroscopic example and a small gas-reaction system. Data provenance,
// reference pressures and reproduction script in README.md.
#pragma once

#include <array>
#include <molecular_science/thermochemistry/equilibrium.hpp>

namespace molecular_science::thermochemistry {

// NIST CCCBDB, water. Harmonic frequencies and experimental rotational
// constants. Zero electronic energy here means an isolated molecule's minimum.
inline Molecule water() {
  return {.01801528, {27.877, 14.512, 9.285}, 2, {3832, 1649, 3943}};
}

// GRI-Mech 3.0 as distributed in Cantera 3.2.0 gri30.yaml. The entropy
// reference in that data is 1 atm. Nasa7::at defaults to 1 bar.
namespace gri30 {
inline constexpr Nasa7 co{200, 1000, 3500, 101325,
  {3.57953347, -0.00061035368, 1.01681433e-06, 9.07005884e-10, -9.04424499e-13, -14344.086, 3.50840928},
  {2.71518561, 0.00206252743, -9.98825771e-07, 2.30053008e-10, -2.03647716e-14, -14151.8724, 7.81868772}};
inline constexpr Nasa7 h2o{200, 1000, 3500, 101325,
  {4.19864056, -0.0020364341, 6.52040211e-06, -5.48797062e-09, 1.77197817e-12, -30293.7267, -0.849032208},
  {3.03399249, 0.00217691804, -1.64072518e-07, -9.7041987e-11, 1.68200992e-14, -30004.2971, 4.9667701}};
inline constexpr Nasa7 co2{200, 1000, 3500, 101325,
  {2.35677352, 0.00898459677, -7.12356269e-06, 2.45919022e-09, -1.43699548e-13, -48371.9697, 9.90105222},
  {3.85746029, 0.00441437026, -2.21481404e-06, 5.23490188e-10, -4.72084164e-14, -48759.166, 2.27163806}};
inline constexpr Nasa7 h2{200, 1000, 3500, 101325,
  {2.34433112, 0.00798052075, -1.9478151e-05, 2.01572094e-08, -7.37611761e-12, -917.935173, 0.683010238},
  {3.3372792, -4.94024731e-05, 4.99456778e-07, -1.79566394e-10, 2.00255376e-14, -950.158922, -3.20502331}};
inline constexpr Nasa7 ch4{200, 1000, 3500, 101325,
  {5.14987613, -0.0136709788, 4.91800599e-05, -4.84743026e-08, 1.66693956e-11, -10246.6476, -4.64130376},
  {0.074851495, 0.0133909467, -5.73285809e-06, 1.22292535e-09, -1.0181523e-13, -9468.34459, 18.437318}};
}  // namespace gri30

// CO + H₂O ⇌ CO₂ + H₂. Inventory columns are carbon, hydrogen, oxygen.
inline Equilibrium water_gas_shift(double temperature, double pressure = bar) {
  const std::array species{GasSpecies{{1, 0, 1}, gri30::co.at(temperature)},
                           GasSpecies{{0, 2, 1}, gri30::h2o.at(temperature)},
                           GasSpecies{{1, 0, 2}, gri30::co2.at(temperature)},
                           GasSpecies{{0, 2, 0}, gri30::h2.at(temperature)}};
  return equilibrate(species, std::array{1., 1., 0., 0.}, pressure);
}

}  // namespace molecular_science::thermochemistry
