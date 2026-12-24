// How fast the universe expands, from quasars seen several times over: the light of one image comes later than another's by days to months, and that delay
// measures the distance
//
//   D_Δt = (1 + z_l) D_l D_s/D_ls,   Δt = D_Δt/c · Δφ,                                                           (1)
//
// φ being physis's bracket (lensing.hpp, 2) in rad² (Refsdal 1964, MNRAS 128, 307). It goes as 1/H₀, and hardly on anything else.
//
// The six lenses are those of H0LiCOW (Wong et al. 2020, MNRAS 498, 1420, Tables 1 and 2), as a median with its 16th and 84th percentiles. Each posterior
// is taken here as a lognormal of two widths; the paper uses the full chains and, for three lenses, D_l too. What this leaves unsaid is the paper's own
// assumption on the lenses' mass profiles: a sheet of mass that no image betrays changes H₀ by as much (Birrer et al. 2020, A&A 643, A165, find 74.5
// +5.6 −6.1 when stars' motions alone must tell).
//
// Checks: tests/check_lensing.cpp.

#pragma once

#include <cmath>
#include <string_view>
#include <vector>

#include <physis/gravitation/universe.hpp>

namespace astronomy::lensing {

inline constexpr double light_speed = 299792458.0;

struct DelayLens { std::string_view name; double lens = 0, source = 0; double distance = 0, above = 0, below = 0; };  // redshifts; D_Δt and its errors, Mpc
inline const std::vector<DelayLens>& h0licow() {
  static const std::vector<DelayLens> all{{"B1608+656", 0.6304, 1.394, 5156, 296, 236}, {"RXJ1131-1231", 0.295, 0.654, 2096, 98, 83}, {"HE 0435-1223", 0.4546, 1.693, 2707, 183, 168},
                                         {"SDSS 1206+4332", 0.745, 1.789, 5769, 589, 471}, {"WFI2033-4723", 0.6575, 1.662, 4784, 399, 248}, {"PG 1115+080", 0.311, 1.722, 1470, 137, 127}};
  return all;
}
inline double delay_distance(const physis::gravitation::Universe& u, double lens, double source) {  // (1), m
  return (1 + lens) * u.angular_diameter_distance(lens) * u.angular_diameter_distance(source) / u.angular_diameter_distance(lens, source);
}
inline double delay(const physis::gravitation::Universe& u, double lens, double source, double potential) { return delay_distance(u, lens, source) / light_speed * potential; }  // s, of a difference of φ in rad²
inline double log_likelihood(const DelayLens& l, double distance_mpc) {
  const double x = std::log(distance_mpc / l.distance), w = x > 0 ? std::log1p(l.above / l.distance) : -std::log1p(-l.below / l.distance);
  return -0.5 * x * x / (w * w);
}

}  // namespace astronomy::lensing
