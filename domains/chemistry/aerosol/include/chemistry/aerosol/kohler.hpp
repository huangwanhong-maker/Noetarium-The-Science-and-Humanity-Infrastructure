// Curvature and water activity of a spherical, fully wettable particle.
// Diameter in nm. Both RH and supersaturation are fractions, e.g. 0.002 for 0.2% SS.
#pragma once

#include <calx/solvers/roots.hpp>
#include <chemistry/aerosol/base.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>

namespace chemistry::aerosol {

inline constexpr double water_molar_mass_kg_mol = 0.01801528;
inline constexpr double max_kappa = 6;

namespace detail {
inline void check_kappa(double kappa) {
  if (!(kappa >= 0 && kappa <= max_kappa)) throw std::invalid_argument("kappa outside [0,6]");
}
inline double solve(auto f, double lo, double hi) {
  auto root = calx::solvers::brent(f, lo, hi);
  if (!root.converged) throw std::runtime_error("aerosol root did not converge");
  return root.x;
}
inline double softplus(double x) { return std::max(x, 0.) + std::log1p(std::exp(-std::abs(x))); }
} // namespace detail

struct Water {
  double temperature_K = 298.15;
  double density_kg_m3 = 997;
  double surface_tension_N_m = .072;
};

// IAPWS R1-76(2014), coexistence with pure vapor.
inline double water_surface_tension(double temperature_K) {
  if (!(temperature_K >= 273.16 && temperature_K <= 647.096))
    throw std::invalid_argument("temperature outside IAPWS surface tension correlation");
  double t = 1 - temperature_K / 647.096;
  return .2358 * std::pow(t, 1.256) * (1 - .625 * t);
}

inline double kelvin_length_nm(Water w = {}) {
  detail::positive(w.temperature_K, "temperature must be positive");
  detail::positive(w.density_kg_m3, "density must be positive");
  detail::positive(w.surface_tension_N_m, "surface tension must be positive");
  return detail::nonzero(4e9 * w.surface_tension_N_m * water_molar_mass_kg_mol / (R * w.temperature_K * w.density_kg_m3));
}

struct Constituent {
  double mass_ug_m3;
  double density_kg_m3;
  double kappa;
};
struct DryMixture {
  double kappa;
  double volume_fraction;
  double diameter_nm; // equal-volume dry spheres
};

inline DryMixture dry_mixture(std::span<const Constituent> solids, double number_cm3) {
  detail::positive(number_cm3, "particle number must be positive");
  double v = 0, weighted = 0;
  for (const auto& s : solids) {
    detail::nonnegative(s.mass_ug_m3, "negative component mass");
    detail::positive(s.density_kg_m3, "nonpositive component density");
    detail::check_kappa(s.kappa);
    double vi = s.mass_ug_m3 / s.density_kg_m3;
    v += vi;
    weighted += s.kappa * vi;
  }
  detail::positive(v, "total dry volume must be positive and finite");
  return {std::min(max_kappa, detail::checked(weighted / v)), detail::nonzero(1e-9 * v),
          detail::nonzero(1e4 * std::cbrt((6 / std::numbers::pi) * v / number_cm3))};
}

namespace detail {
// u=log(v), v=water volume / dry volume. At a stationary point,
// a = A/Ddry = 3 kappa (1+v)^(4/3) / (v(v+kappa)).
inline double stationary_log_a(double u, double log_k) {
  return std::log(3.) + (4. / 3) * softplus(u) - u - softplus(u - log_k);
}
inline double log_ratio(double u, double log_k, double a) { return a * std::exp(-softplus(u) / 3) - softplus(log_k - u); }
inline double critical_u(double a, double log_k) {
  const double log_a = std::log(a);
  return solve([&](double u) { return stationary_log_a(u, log_k) - log_a; }, -700, 700);
}
inline double curvature(double dry_nm, double kappa, Water w) {
  check_kappa(kappa);
  positive(dry_nm, "dry diameter must be positive");
  return nonzero(kelvin_length_nm(w) / dry_nm);
}
} // namespace detail

inline double log_saturation(double dry_nm, double wet_nm, double kappa, Water w = {}) {
  const double a = detail::curvature(dry_nm, kappa, w);
  detail::positive(wet_nm, "wet diameter must be positive");
  if (wet_nm < dry_nm || (wet_nm == dry_nm && kappa > 0))
    throw std::invalid_argument("positive water volume required for soluble particles");
  if (kappa == 0) return kelvin_length_nm(w) / wet_nm;
  double v = std::expm1(3 * std::log1p((wet_nm - dry_nm) / dry_nm));
  return detail::log_ratio(std::log(detail::nonzero(v)), std::log(kappa), a);
}

struct ActivationPoint {
  double wet_nm;
  double supersaturation;
};

inline ActivationPoint critical_point(double dry_nm, double kappa, Water w = {}) {
  const double a = detail::curvature(dry_nm, kappa, w);
  if (kappa == 0) return {dry_nm, detail::nonzero(std::expm1(a))};
  double log_k = std::log(kappa);
  double u = detail::critical_u(a, log_k);
  return {detail::checked(dry_nm * std::exp(detail::softplus(u) / 3)),
          detail::nonzero(std::expm1(detail::log_ratio(u, log_k, a)))};
}

// Large wet-to-dry size approximation, useful as a diagnostic.
inline double dilute_supersaturation(double dry_nm, double kappa, Water w = {}) {
  double a = detail::curvature(dry_nm, kappa, w);
  detail::positive(kappa, "dilute approximation requires positive kappa");
  return detail::nonzero(std::expm1(std::sqrt((4. / 27) * a * a * a / kappa)));
}

// Invert directly for Ddry/A. Eliminate a via stationarity, then solve
// 3 kappa (1+v)/(v(v+kappa)) = log(1+s) + log(1+kappa/v).
inline double critical_dry_ratio(double supersaturation, double kappa) {
  detail::positive(supersaturation, "supersaturation must be positive");
  detail::check_kappa(kappa);
  const double log_s = std::log1p(supersaturation);
  if (kappa == 0) return detail::nonzero(1 / log_s);
  double log_k = std::log(kappa);
  double u = detail::solve(
      [&](double t) {
        double lhs = std::log(3.) + detail::softplus(t) - t - detail::softplus(t - log_k);
        return lhs - std::log(log_s + detail::softplus(log_k - t));
      },
      -700, 700);
  return detail::nonzero(std::exp(-detail::stationary_log_a(u, log_k)));
}

inline double critical_dry_nm(double supersaturation, double kappa, Water w = {}) {
  return detail::nonzero(kelvin_length_nm(w) * critical_dry_ratio(supersaturation, kappa));
}

// Stable lower branch for subsaturated air. At RH=1 curvature still limits growth.
inline double wet_diameter_nm(double dry_nm, double rh, double kappa, Water w = {}) {
  double a = detail::curvature(dry_nm, kappa, w);
  if (!(rh >= 0 && rh <= 1)) throw std::invalid_argument("relative humidity outside [0,1]");
  if (kappa == 0 || rh == 0) return dry_nm;
  const double log_k = std::log(kappa), log_rh = std::log(rh);
  double u =
      detail::solve([&](double t) { return detail::log_ratio(t, log_k, a) - log_rh; }, -700, detail::critical_u(a, log_k));
  return detail::checked(dry_nm * std::exp(detail::softplus(u) / 3));
}

// Return the apparent hygroscopicity implied by a growth measurement.
// Can exceed the forward model range, exposing a measurement/model discrepancy.
inline double growth_kappa(double dry_nm, double wet_nm, double rh, Water w = {}) {
  detail::positive(dry_nm, "dry diameter must be positive");
  detail::positive(wet_nm, "wet diameter must be positive");
  if (!(rh > 0 && rh <= 1 && wet_nm >= dry_nm)) throw std::invalid_argument("invalid growth measurement");
  double kelvin = kelvin_length_nm(w) / wet_nm;
  if (dry_nm == wet_nm) return 0;
  double v = std::expm1(3 * std::log1p((wet_nm - dry_nm) / dry_nm));
  return detail::checked(v * std::expm1(kelvin - std::log(rh)));
}

inline std::optional<double> activation_kappa(double dry_nm, double supersaturation, Water w = {}) {
  detail::positive(dry_nm, "dry diameter must be positive");
  double target = dry_nm / kelvin_length_nm(w);
  auto f = [&](double k) { return critical_dry_ratio(supersaturation, k) - target; };
  constexpr double guard = 64 * std::numeric_limits<double>::epsilon();
  double hi = f(0), lo = f(max_kappa);
  if (hi < -guard * target || lo > guard * target) return std::nullopt;
  if (hi <= 0) return 0;
  if (lo >= 0) return max_kappa;
  return detail::solve(f, 0, max_kappa);
}

} // namespace chemistry::aerosol
