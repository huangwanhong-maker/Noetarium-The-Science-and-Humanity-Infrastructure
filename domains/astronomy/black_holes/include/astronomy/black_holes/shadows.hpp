// The shadows of black holes on the sky: how large the dark region a Kerr hole casts appears from the Earth,
// given its mass and distance, and the two that have been imaged.
//
// A hole of mass M at distance D subtends the angular gravitational radius θ_g = GM/(c²D). The shadow's mean
// diameter, 2(A/π)^{1/2} of its area A (physis/gravitation/kerr.hpp), is 2√27 θ_g = 10.392 θ_g when the hole
// does not spin and falls to 4(1 + √2) θ_g = 9.657 θ_g for an extreme hole seen from its axis: whatever the spin
// and inclination, the mass and distance fix the shadow's size within 7%.
//
// What is imaged is not the shadow but light: a ring of emission about it, from hot gas near the hole, whose
// diameter the Event Horizon Telescope measures. The ring's relation to the shadow depends on where the gas
// emits, which the collaboration calibrates on simulated images; this module does not reproduce that
// calibration. It holds what each image's paper states:
//
// - M87*: a ring of diameter 42 ± 3 μas (EHT 2019, ApJ 875, L1), and from it an angular gravitational radius
//   θ_g = 3.8 ± 0.4 μas and a mass M = (6.5 ± 0.2 stat ± 0.7 sys) × 10⁹ M_☉ at a distance of 16.8 (+0.8, −0.7) Mpc
//   (EHT 2019, ApJ 875, L6).
// - Sgr A*: a ring of diameter 51.8 ± 2.3 μas, 68% credible (EHT 2022, ApJL 930, L12), which that paper finds
//   consistent with a black hole of mass ~4 × 10⁶ M_☉; the distance R₀ = 8178 ± 13 (stat) ± 22 (sys) pc
//   (GRAVITY Collaboration 2019, A&A 625, L10).
//
// Units: the astronomical unit is 149 597 870 700 m (IAU 2012 Resolution B2), the parsec 648 000/π au (IAU 2015
// Resolution B2); the Sun's mass enters only as GM_☉ = 1.3271244 × 10²⁰ m³ s⁻² (IAU 2015 Resolution B3), so
// that θ_g = (M/M_☉) GM_☉ / (c² D) needs no G.

#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string_view>

#include <physis/gravitation/kerr.hpp>

namespace astronomy::black_holes {

inline constexpr double astronomical_unit = 149597870700.0;                                // m
inline constexpr double parsec = astronomical_unit * 648000.0 / std::numbers::pi;           // m
inline constexpr double microarcsecond = std::numbers::pi / (180.0 * 3600.0 * 1e6);        // rad
inline constexpr double solar_mass_parameter = 1.3271244e20;                              // GM_☉, m³ s⁻²
inline constexpr double speed_of_light = 299792458.0;                                     // m s⁻¹

// θ_g = G M / (c² D), rad, for a mass in solar masses and a distance in parsecs.
inline double angular_gravitational_radius(double mass_solar, double distance_pc) {
  if (!(mass_solar > 0) || !(distance_pc > 0)) throw std::invalid_argument("astronomy::black_holes::angular_gravitational_radius: a mass and a distance > 0");
  return mass_solar * solar_mass_parameter / (speed_of_light * speed_of_light * distance_pc * parsec);
}

// The shadow's mean diameter, rad, for a spin χ = a/M in [0, 1) and an inclination 0 < θ_o < π.
inline double shadow_diameter(double mass_solar, double distance_pc, double spin, double inclination) {
  const physis::gravitation::Shadow sh = physis::gravitation::shadow(physis::spacetime::Kerr{1, spin}, inclination);
  return 2 * sh.mean_radius * angular_gravitational_radius(mass_solar, distance_pc);
}

// The least and greatest mean diameters of the shadow over every spin and inclination, rad: 4(1 + √2) θ_g and
// 2√27 θ_g (physis/gravitation/kerr.hpp).
struct Range {
  double least = 0, greatest = 0;
};
inline Range shadow_diameter_range(double mass_solar, double distance_pc) {
  const double t = angular_gravitational_radius(mass_solar, distance_pc);
  return {4 * (1 + std::sqrt(2.0)) * t, 2 * std::sqrt(27.0) * t};
}

// What an image's papers state.
struct Image {
  std::string_view name;
  double mass_solar = 0;     // M / M_☉
  double distance_pc = 0;    // pc
  double ring = 0, ring_sigma = 0;  // the ring's diameter and its 68% half-width, μas
};

inline constexpr Image m87{"M87*", 6.5e9, 16.8e6, 42, 3};
inline constexpr Image sgr_a{"Sgr A*", 4e6, 8178, 51.8, 2.3};

// The mass, in solar masses, whose shadow (of mean diameter d·θ_g, d between 9.657 and 10.392) would match a
// ring of the given angular diameter (rad) at a distance (pc) if the ring were the shadow.
inline double mass_if_ring_were_shadow(double ring, double distance_pc, double diameter_in_theta_g) {
  return ring / diameter_in_theta_g * speed_of_light * speed_of_light * distance_pc * parsec / solar_mass_parameter;
}

}  // namespace astronomy::black_holes
