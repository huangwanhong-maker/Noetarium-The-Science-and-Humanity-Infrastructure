#pragma once

#include <physis/spacetime/models.hpp>

namespace astronomy::stars {

// IAU 2015 Resolution B3. Convert nominal GM to kg with the same G as the structure equations.
inline constexpr double nominal_solar_mass_parameter = 1.3271244e20;  // m³/s²
inline constexpr double solar_mass = nominal_solar_mass_parameter / physis::spacetime::gravitational_constant;
inline constexpr double solar_radius = 6.957e8;  // m
inline constexpr double solar_luminosity = 3.828e26;  // W

}  // namespace astronomy::stars
