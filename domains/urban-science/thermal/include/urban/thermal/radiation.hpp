#pragma once

#include "observations.hpp"

#include <physis/radiation/black_body.hpp>
#include <urban/section/section.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>

namespace urban::thermal {

// Directional irradiances or diffuse surface exitances, W/m².
struct Flux {
  double shortwave = 0, longwave = 0;
};

struct OpticalProperties {
  double shortwave_absorptance = .70;
  double longwave_emissivity = .97;
};

struct Radiant {
  Reading temperature;
  Flux incident;
  double absorbed;
};

inline double longwave_exitance(double effective_c) {
  detail::check_celsius(effective_c);
  const double t = effective_c + kelvin_offset;
  const double f = physis::radiation::stefan_boltzmann * t * t * t * t;
  if (!(f > 0 && std::isfinite(f))) throw std::invalid_argument("invalid effective radiating temperature");
  return f;
}

namespace detail {
inline void valid_flux(Flux f) {
  if (!(std::isfinite(f.shortwave) && f.shortwave >= 0 && std::isfinite(f.longwave) && f.longwave >= 0))
    throw std::invalid_argument("invalid shortwave or longwave flux");
}
inline void add_flux(Flux& out, Flux f, double weight) {
  valid_flux(f);
  out.shortwave += weight * f.shortwave;
  out.longwave += weight * f.longwave;
}
inline Radiant radiant(Field receiver, Flux incident, OpticalProperties p) {
  if (!(p.shortwave_absorptance >= 0 && p.shortwave_absorptance <= 1 && p.longwave_emissivity > 0 &&
        p.longwave_emissivity <= 1))
    throw std::invalid_argument("invalid receiver optical properties");
  const double absorbed = p.shortwave_absorptance * incident.shortwave + p.longwave_emissivity * incident.longwave;
  const double t = std::sqrt(std::sqrt(absorbed / (p.longwave_emissivity * physis::radiation::stefan_boltzmann)));
  if (!(t > 0 && std::isfinite(t))) throw std::invalid_argument("invalid radiant energy balance");
  return {{receiver, t - kelvin_offset}, incident, absorbed};
}
} // namespace detail

// Irradiance from above, below, north, east, south and west. Solar incidence
// is already included in the directional readings. Do not add a separate beam.
inline Radiant standing(const std::array<Flux, 6>& flux, OpticalProperties p = {}) {
  Flux total;
  for (std::size_t i = 0; i < flux.size(); ++i)
    detail::add_flux(total, flux[i], i < 2 ? .06 : .22);
  return detail::radiant(Field::radiant_standing, total, p);
}

struct Receiver {
  double offset = 0; // Signed metres from the centreline, positive to the left.
  double height = 1.1;
};

struct Environment {
  double direct_normal;               // Beam-normal solar irradiance above the canyon.
  Flux sky;                           // Diffuse horizontal solar and downward longwave irradiance above the canyon.
  Flux ground, left_wall, right_wall; // Diffuse exitance, including reflection.
};

struct Awning {
  double min_offset, max_offset, height; // Horizontal strip parallel to the street.
  double solar_transmittance;            // Direct and diffuse shortwave, 0 to 1.
  Flux underside;                        // Additional diffuse exitance, excluding transmitted light.
};

struct Views {
  double sky = 0, ground = 0, left_wall = 0, right_wall = 0, awning = 0; // Fractions of 4π.
};

struct StreetReading {
  Radiant sphere;
  Views views;
  bool wall_shadow, awning_intercepts;
  double beam_transmission;
};

// A spherical receiver in a street section extruded infinitely along its axis.
// Diffuse radiance is uniform on each surface. The horizontal awning is opaque
// in the thermal infrared. Transmitted solar light is included separately.
inline StreetReading street_radiation(const urban::section::Station& station, Receiver receiver,
                                      architecture::environment::Sun sun, const Environment& env,
                                      std::optional<Awning> awning = std::nullopt, OpticalProperties p = {}) {
  constexpr double pi = std::numbers::pi;
  const auto [x, z] = receiver;
  const auto [east, north] = station.left;
  if (!(std::isfinite(x) && std::isfinite(z) && z > 0 && std::abs(std::hypot(east, north) - 1) < 1e-8 &&
        sun.altitude >= -pi / 2 && sun.altitude <= pi / 2 && std::isfinite(sun.azimuth) && env.direct_normal >= 0 &&
        std::isfinite(env.direct_normal)))
    throw std::invalid_argument("invalid canyon position, orientation or illumination");

  // In the vertical cross-section, the angle from zenith to the top edge is
  // alpha. The angle from nadir to the wall base is beta. An angular sector
  // d(theta) sweeps fraction d(theta)/(2 pi) of the spherical field of view.
  struct Angles {
    double alpha, beta, wall;
  };
  auto angles = [&](const urban::section::Face& face, double offset) -> Angles {
    if (face.distance == urban::section::inf && face.height == 0) return {pi / 2, pi / 2, 0};
    const double d = face.distance - offset;
    if (!(std::isfinite(d) && d > 0 && face.distance > 0 && std::isfinite(face.height) && face.height >= z))
      throw std::invalid_argument("receiver must be within and no higher than the canyon walls");
    const double alpha = std::atan2(d, face.height - z);
    const double beta = std::atan2(d, z);
    return {alpha, beta, std::max(0., (pi - alpha - beta) / (2 * pi))};
  };
  const auto left = angles(station.face[0], x), right = angles(station.face[1], -x);
  Views view{(left.alpha + right.alpha) / (2 * pi), (left.beta + right.beta) / (2 * pi), left.wall, right.wall};

  // Signed angle of the projected solar ray, measured from zenith to the left.
  const bool up = sun.altitude > 0;
  const double side = east * std::sin(sun.azimuth) + north * std::cos(sun.azimuth);
  const double theta = std::atan2(side * std::cos(sun.altitude), std::sin(sun.altitude));
  const bool blocked = up && (theta > left.alpha || theta < -right.alpha);
  double beam = up && !blocked ? 1 : 0;
  bool intercept = false;
  Flux incident;
  if (awning) {
    const auto& a = *awning;
    if (!(std::isfinite(a.min_offset) && std::isfinite(a.max_offset) && a.min_offset < a.max_offset &&
          a.min_offset >= -station.face[1].distance && a.max_offset <= station.face[0].distance &&
          std::isfinite(a.height) && a.height > z && a.solar_transmittance >= 0 && a.solar_transmittance <= 1))
      throw std::invalid_argument("invalid overhead shade");
    // A low awning can occult an upper wall as well as the sky. Its position
    // inside the canyon makes it the first intersection over its entire arc.
    const double lo = std::atan2(a.min_offset - x, a.height - z);
    const double hi = std::atan2(a.max_offset - x, a.height - z);
    auto cover = [&](double low, double high, double& visible, Flux source) {
      const double hidden = std::min(visible, std::max(0., std::min(hi, high) - std::max(lo, low)) / (2 * pi));
      visible -= hidden;
      view.awning += hidden;
      incident.shortwave += a.solar_transmittance * hidden * source.shortwave;
    };
    cover(-right.alpha, left.alpha, view.sky, env.sky);
    cover(-pi / 2, -right.alpha, view.right_wall, env.right_wall);
    cover(left.alpha, pi / 2, view.left_wall, env.left_wall);
    intercept = up && !blocked && theta >= lo && theta <= hi;
    if (intercept) beam *= a.solar_transmittance;
    detail::add_flux(incident, a.underside, view.awning);
  }
  detail::add_flux(incident, env.sky, view.sky);
  detail::add_flux(incident, env.ground, view.ground);
  detail::add_flux(incident, env.left_wall, view.left_wall);
  detail::add_flux(incident, env.right_wall, view.right_wall);
  // Projected area πr² over total sphere area 4πr².
  incident.shortwave += beam * env.direct_normal / 4;
  return {detail::radiant(Field::radiant_sphere, incident, p), view, blocked, intercept, beam};
}
} // namespace urban::thermal
