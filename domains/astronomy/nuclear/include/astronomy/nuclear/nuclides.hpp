// The nuclides from the neutron to silicon that nucleosynthesis and the burning of stars need: charge, mass number,
// atomic mass excess (AME2020: Wang et al. 2021, Chinese Phys. C 45, 030003) and the spin of the ground state (NUBASE2020:
// Kondev et al. 2021, Chinese Phys. C 45, 030001). data/nuclides.inc is made by tools/make_nuclear_data.py.
//
// The mass of a nucleus is that of its atom less its electrons, whose binding (14.4381 Z^{2.39} + 1.55468 × 10⁻⁶ Z^{5.35} eV,
// Lunney, Pearson and Thibault 2003, eq. A4) matters to nothing here and is left out.
//
// Checks: tests/check_nuclear.cpp.

#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include <physis/chemistry/fusion.hpp>

namespace astronomy::nuclear {

struct Nuclide {
  std::string_view name;
  int Z = 0, A = 0;
  double excess = 0;  // keV, of the atom
  double spin = 0;
  // kg
  double atomic_mass() const { return A * physis::thermodynamics::codata2018::atomic_mass_constant + excess * 1e-3 * physis::chemistry::mega_electron_volt / (physis::units::si::speed_of_light * physis::units::si::speed_of_light); }
  double nuclear_mass() const { return atomic_mass() - Z * physis::thermodynamics::codata2018::electron_mass; }
  double states() const { return 2 * spin + 1; }
};

inline constexpr std::array nuclide_table{
#include <astronomy/nuclear/data/nuclides.inc>
};
inline std::span<const Nuclide> nuclides() { return nuclide_table; }

inline const Nuclide& nuclide(std::string_view name) {
  for (const Nuclide& n : nuclide_table) if (n.name == name) return n;
  throw std::invalid_argument("nuclear: no nuclide " + std::string(name));
}

}  // namespace astronomy::nuclear
