// The 1:1 resonance, by two routes. Follow a particle in the circular restricted problem, or
// average its disturbing function over the fast angle with its eccentricity and orientation frozen.
// Units throughout: separation, total GM and angular speed of the primaries equal to one.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/celestial_dynamics/resonance.hpp>
#include <physis/mechanics/restricted_three_body.hpp>

namespace astronomy::celestial_dynamics {

enum class CoorbitalFamily { unresolved, circulation, leading_tadpole, trailing_tadpole, horseshoe, quasi_satellite };

// A geometric screen on σ = λ − λ_planet. Only assign classical, single-centre librations.
// A bound satellite and a quasi-satellite must be distinguished separately with distances.
inline CoorbitalFamily coorbital_family(const AngleSummary& angle, double centre_tolerance = std::numbers::pi / 6) {
  constexpr double pi = std::numbers::pi;
  if (!(centre_tolerance >= 0 && centre_tolerance <= pi / 2)) throw std::invalid_argument("invalid centre tolerance");
  if (angle.motion == AngleMotion::circulating) return CoorbitalFamily::circulation;
  if (angle.motion != AngleMotion::librating) return CoorbitalFamily::unresolved;
  const double d = std::abs(angle.centre);
  const bool conjunction = d <= angle.half_range, opposition = pi - d <= angle.half_range;
  if (conjunction && !opposition && d <= centre_tolerance) return CoorbitalFamily::quasi_satellite;
  if (opposition && !conjunction && pi - d <= centre_tolerance) return CoorbitalFamily::horseshoe;
  if (!conjunction && !opposition && std::abs(d - pi / 3) <= centre_tolerance)
    return angle.centre > 0 ? CoorbitalFamily::leading_tadpole : CoorbitalFamily::trailing_tadpole;
  return CoorbitalFamily::unresolved;
}

struct CoorbitalHistory {
  std::vector<double> sigma;  // first entry at t = 0, then equally spaced by dt
  double max_jacobi_error = 0;
  double min_planet_distance = std::numeric_limits<double>::infinity();  // sampled
  AngleSummary angle;
};

inline CoorbitalHistory follow_coorbital(double mu, const physis::mechanics::RotatingState& start, double dt,
                                         std::size_t count, const physis::dynamics::FlowOptions& options = {}) {
  namespace pm = physis::mechanics;
  if (!(mu > 0 && mu <= 0.5 && dt > 0 && count >= 2 && std::isfinite(dt * count)))
    throw std::invalid_argument("follow_coorbital requires 0 < mu <= 1/2, positive cadence and at least two samples");
  const double initial = pm::jacobi_constant(start, mu);
  if (!std::isfinite(initial)) throw std::invalid_argument("singular or nonfinite initial state");
  CoorbitalHistory result;
  result.sigma.reserve(count);
  std::vector<double> times(count);
  for (std::size_t j = 0; j < count; ++j) times[j] = dt * j;
  // Use inertial velocities relative to the star, expressed on the current rotating axes.
  // On those axes λ_planet = 0. The common rotation cancels in the critical argument.
  const pm::Elements planet{1, 0, 0, 0, 0, 0, pm::OrbitKind::circular_equatorial};
  physis::dynamics::flow_through<6>(pm::RestrictedThreeBody{mu}, 0, start, times,
    [&](std::size_t, double, const pm::RotatingState& x) {
      const pm::Vec3 r{x[0] + mu, x[1], x[2]}, v{x[3] - r[1], x[4] + r[0], x[5]};
      result.sigma.push_back(critical_angle({{pm::elements(r, v, 1 - mu), 1}, {planet, -1}}));
      result.max_jacobi_error = std::max(result.max_jacobi_error, std::abs(pm::jacobi_constant(x, mu) - initial));
      result.min_planet_distance = std::min(result.min_planet_distance, std::hypot(r[0] - 1, r[1], r[2]));
    }, options);
  if (result.sigma.size() != count) throw std::runtime_error("incomplete coorbital trajectory");
  result.angle = analyse_angle(result.sigma);
  return result;
}

struct CoorbitalAverage {
  double disturbing_function;    // R = <1/|r − p| − r·p> without the factor mu
  double hamiltonian;            // K = −(1 − mu)/(2a) − sqrt((1 − mu)a) − mu R
  double dK_dsigma;
  double separation_lower_bound;
  double quadrature_change;      // largest scaled change in R and dR/dσ between the last two grids
  std::size_t points;
};

// Single-planet version of the resonant Hamiltonian of Fenucci et al. (2026), eqs. (1–3).
// At fixed mean anomaly M the planet's longitude is M + ω − σ in axes with Ω = 0.
// Integrate in eccentric anomaly E, with dM/dE = 1 − e cos E. The indirect term matters even at e = 0.
inline CoorbitalAverage average_coorbital(double mu, double a, double e, double inclination, double argp,
                                          double sigma, double tolerance = 1e-11) {
  constexpr double pi = std::numbers::pi;
  if (!(mu > 0 && mu <= 0.5 && a > 0 && std::isfinite(a) && e >= 0 && e < 1 && inclination >= 0 &&
        inclination < pi / 2 && std::isfinite(argp) && std::isfinite(sigma) && tolerance > 0 && tolerance < 1))
    throw std::invalid_argument("invalid mass, elements, angle or tolerance in average_coorbital");
  using namespace physis::geometry::operators;
  using physis::mechanics::Vec3;
  const auto rotation = physis::mechanics::perifocal_to_inertial(0, inclination, argp);
  const double b = a * std::sqrt(1 - e * e);
  const double phase = std::remainder(argp, 2 * pi) - std::remainder(sigma, 2 * pi);
  double previous = 0, previous_slope = 0;
  for (std::size_t n = 32; n <= 65536; n *= 2) {
    double closest = std::numeric_limits<double>::infinity();
    long double total = 0, slope = 0;
    for (std::size_t j = 0; j < n; ++j) {
      const double E = 2 * pi * j / n, c = std::cos(E), s = std::sin(E), jacobian = 1 - e * c;
      const Vec3 r = rotation * Vec3{a * (c - e), b * s, 0};
      const double theta = E - e * s + phase, x = std::cos(theta), y = std::sin(theta);
      const double d = std::hypot(r[0] - x, r[1] - y, r[2]);
      if (!(d > 0)) throw std::domain_error("singular coorbital average");
      closest = std::min(closest, d);
      total += jacobian * (1 / d - r[0] * x - r[1] * y);
      slope += jacobian * (r[0] * y - r[1] * x) * (1 / (d * d * d) - 1);
    }
    const double R = static_cast<double>(total / n), derivative = static_cast<double>(slope / n);
    const double change = std::max(std::abs(R - previous) / (1 + std::abs(R)),
                                   std::abs(derivative - previous_slope) / (1 + std::abs(derivative)));
    // A collision may lie between nodes. |dr/dE| ≤ a, |dp/dE| ≤ 1 + e and the nearest sample is ≤ π/n away.
    const double bound = closest - (a + 1 + e) * pi / n;
    if (n > 32 && bound > 0 && change <= tolerance)
      return {R, -(1 - mu) / (2 * a) - std::sqrt((1 - mu) * a) - mu * R, -mu * derivative, bound, change, n};
    previous = R;
    previous_slope = derivative;
  }
  throw std::domain_error("coorbital average did not resolve the encounter or reach tolerance");
}

}  // namespace astronomy::celestial_dynamics
