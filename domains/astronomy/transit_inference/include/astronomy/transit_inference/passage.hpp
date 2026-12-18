// A detached eccentric orbit crossing a quadratic, limb-darkened disc.
// Times in days. The ephemeris is for f + omega = pi/2, which need
// not coincide with minimum projected separation or contact midpoint.
#pragma once

#include <astronomy/transits/light.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/solvers/roots.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <vector>

namespace astronomy::transit_inference {

using Vector = std::vector<double>;
using transits::QuadraticLimb;

struct Planet {
  double period = 1, epoch = 0, ratio = .1, impact = 0, axis = 10;
  double eccentricity = 0, omega = 0; // argument of periastron of the planet, radians
  double q1 = .25, q2 = .4;           // Kipping (2013)
  double dilution = 0;                // fraction of the total out-of-transit light from other sources

  QuadraticLimb limb() const {
    if (!(q1 >= 0 && q1 <= 1 && q2 >= 0 && q2 <= 1))
      throw std::invalid_argument("transit inference: q1 and q2 must be in [0,1]");
    const double s = std::sqrt(q1);
    return {2 * s * q2, s * (1 - 2 * q2)};
  }
};

struct Contacts {
  double first, minimum, fourth, closest;
  std::optional<double> second, third;
  double duration() const { return fourth - first; }
  double full_duration() const { return second ? *third - *second : 0; }
};

namespace detail {
constexpr double pi = std::numbers::pi;
constexpr double turn = 2 * pi;
template <typename F> inline double root(F&& f, double lo, double hi) {
  auto r = calx::solvers::brent(f, lo, hi, 2e-14);
  if (!r.converged) throw std::runtime_error("transit inference: orbital root failed to converge");
  return r.x;
}
inline void check(const Planet& p) {
  for (double v : {p.period, p.epoch, p.ratio, p.impact, p.axis, p.eccentricity, p.omega, p.dilution})
    if (!std::isfinite(v)) throw std::invalid_argument("transit inference: non-finite parameter");
  if (!(p.period > 0 && p.ratio > 0 && p.ratio < 1 && p.impact >= 0 && p.impact < 1 + p.ratio && p.eccentricity >= 0 &&
        p.eccentricity < 1 && p.axis * (1 - p.eccentricity) > 1 + p.ratio && p.dilution >= 0 && p.dilution < 1))
    throw std::invalid_argument("transit inference: need a detached transiting orbit and valid dilution");
  p.limb();
}
} // namespace detail

class Passage {
  Planet p_;
  QuadraticLimb limb_;
  double cos_inc_, sin_w_, cos_w_, mean_origin_;
  Contacts contacts_{};
  calx::quadrature::Rule rule_;

  // theta = f + omega - pi/2. Between the nodes f remains within
  // [-pi,2pi] when omega is wrapped to [-pi,pi].
  double mean_angle(double theta) const {
    const double f = theta + detail::pi / 2 - p_.omega, e = p_.eccentricity;
    const double E = 2 * std::atan2(std::sqrt(1 - e) * std::sin(.5 * f), std::sqrt(1 + e) * std::cos(.5 * f));
    return E - e * std::sin(E);
  }

  double at_angle(double theta) const {
    const double e = p_.eccentricity;
    const double radius = p_.axis * (1 - e * e) / (1 + e * std::sin(p_.omega - theta));
    return radius * std::hypot(std::sin(theta), cos_inc_ * std::cos(theta));
  }

  Contacts crossings() const {
    const double i2 = cos_inc_ * cos_inc_, j2 = 1 - i2, e = p_.eccentricity, half = detail::pi / 2;
    // Derivative of squared separation after removing positive factors.
    // Dividing by cos(theta) gives j2*sin(theta)+e*sin(w)*tan(theta)
    // + e*i2*cos(w). Its increasing central interval brackets the minimum.
    auto gradient = [&](double x) {
      return j2 * std::sin(x) * std::cos(x) + e * (i2 * cos_w_ * std::cos(x) + sin_w_ * std::sin(x));
    };
    const double limit = e * sin_w_ < 0 ? std::acos(std::cbrt(std::min(1., -e * sin_w_ / j2))) : half;
    const double center = e == 0 || i2 == 0 ? 0 : detail::root(gradient, -limit, limit);
    auto time = [&](double theta) { return p_.period * ((mean_angle(theta) - mean_origin_) / detail::turn); };
    auto contacts = [&](double r) {
      auto offset = [&](double theta) { return at_angle(theta) - r; };
      return std::array{time(detail::root(offset, -half, center)), time(detail::root(offset, center, half))};
    };
    auto outer = contacts(1 + p_.ratio);
    Contacts out{outer[0], time(center), outer[1], at_angle(center), {}, {}};
    if (out.closest < 1 - p_.ratio) {
      auto inner = contacts(1 - p_.ratio);
      out.second = inner[0];
      out.third = inner[1];
    }
    if (!(out.first < out.minimum && out.minimum < out.fourth && out.duration() < p_.period))
      throw std::domain_error("transit inference: contacts unresolved");
    return out;
  }

  double projected(double relative) const {
    if (p_.eccentricity == 0) return transits::separation({p_.period, 0, p_.ratio, p_.impact, p_.axis}, relative);
    const double M = std::remainder(mean_origin_ + detail::turn * (relative / p_.period), detail::turn);
    const double e = p_.eccentricity;
    const double E = detail::root([&](double v) { return v - e * std::sin(v) - M; }, -detail::pi, detail::pi);
    const double x = std::cos(E) - e, y = std::sqrt(1 - e * e) * std::sin(E);
    const double forward = sin_w_ * x + cos_w_ * y;
    if (forward <= 0) return std::numeric_limits<double>::infinity();
    return p_.axis * std::hypot(cos_w_ * x - sin_w_ * y, cos_inc_ * forward);
  }

  double lost(double relative) const { return transits::light_lost(projected(relative), p_.ratio, limb_); }

  double phase(double t) const {
    if (!std::isfinite(t - p_.epoch)) throw std::invalid_argument("transit inference: invalid time");
    return std::remainder(t - p_.epoch, p_.period);
  }

public:
  explicit Passage(Planet planet, std::size_t order = 8) : p_(planet) {
    detail::check(p_);
    if (!order || order > 128) throw std::invalid_argument("transit inference: quadrature order outside 1..128");
    p_.omega = std::remainder(p_.omega, detail::turn);
    sin_w_ = std::sin(p_.omega);
    cos_w_ = std::cos(p_.omega);
    const double e = p_.eccentricity;
    cos_inc_ = p_.impact * (1 + e * sin_w_) / (p_.axis * (1 - e * e));
    mean_origin_ = mean_angle(0);
    contacts_ = crossings();
    limb_ = p_.limb();
    rule_ = calx::quadrature::gauss_legendre(order);
  }
  double inclination() const { return std::acos(cos_inc_); }
  const Contacts& contacts() const { return contacts_; }
  double separation(double t) const { return projected(phase(t)); }

  // Split the exposure at each contact and at closest approach. This
  // handles even an entire transit falling between two quadrature nodes.
  double flux(double t, double width = 0) const {
    const double center = phase(t);
    if (!(width >= 0 && width <= p_.period)) throw std::invalid_argument("transit inference: width outside [0,period]");
    const double left = center - width / 2, right = center + width / 2;
    if (left == right) return 1 - (1 - p_.dilution) * lost(center);
    const auto& c = contacts_;
    const std::array points{c.first, c.second.value_or(c.minimum), c.minimum, c.third.value_or(c.minimum), c.fourth};
    double sum = 0;
    for (double cycle : {-p_.period, 0., p_.period}) {
      if (right - cycle <= c.first || left - cycle >= c.fourth) continue;
      for (std::size_t j = 1; j < points.size(); ++j) {
        const double a = std::max(left - cycle, points[j - 1]), b = std::min(right - cycle, points[j]);
        if (b > a) sum += rule_.on(a, b, [&](double x) { return lost(x); });
      }
    }
    return 1 - (1 - p_.dilution) * sum / (right - left);
  }
};

} // namespace astronomy::transit_inference
