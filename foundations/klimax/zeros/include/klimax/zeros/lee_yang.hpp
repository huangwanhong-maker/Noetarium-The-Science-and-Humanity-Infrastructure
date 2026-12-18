// Imaginary field roots of a spin-inversion symmetric histogram and
// finite-size crossings of theta_2/theta_1. The axis restriction alone
// cannot establish that an arbitrary histogram has all zeros on it.
#pragma once

#include "contour.hpp"

#include <cstdint>
#include <map>
#include <optional>
#include <utility>

namespace klimax::zeros {

struct AngularRoot {
  long double theta, radius;
  long double residual;
  long double derivative; // partial theta of the characteristic function
  long double slope;      // d theta / d beta
};
struct FieldZeros {
  std::vector<AngularRoot> roots;
  std::size_t evaluations;
  long double effective_fraction;
};

namespace detail {
inline void check_symmetry(const Histogram& h) {
  // Called after Transform validation. Group duplicate bins exactly.
  std::map<std::pair<double, double>, std::uint64_t> counts;
  for (auto b : h.bins) {
    auto& n = counts[{b.energy, b.order}];
    if (b.count > std::numeric_limits<std::uint64_t>::max() - n)
      throw std::overflow_error("zeros: joint bin count overflow");
    n += b.count;
  }
  for (const auto& [key, count] : counts) {
    auto other = counts.find({key.first, -key.second});
    if (other == counts.end() || other->second != count)
      throw std::invalid_argument("zeros: axis search requires spin inversion at each energy");
  }
}

class AngularSearch {
  struct Term {
    long double mass, centered_energy;
  };
  std::map<long double, Term> support_;
  struct Point {
    long double angle, value, derivative, beta_derivative;
  };
  long double m2_, radius_;
  std::size_t requested_;
  Options opt_;
  FieldZeros result_;

  Point at(long double theta) {
    if (result_.evaluations >= opt_.max_evaluations)
      throw std::runtime_error("zeros: exhausted angular evaluation budget");
    ++result_.evaluations;
    Sum f, d, db;
    for (const auto& [m, t] : support_) {
      auto c = std::cos(m * theta);
      f.add(t.mass * c);
      d.add(-m * t.mass * std::sin(m * theta));
      db.add(-t.centered_energy * c);
    }
    return {theta, f.total(), d.total(), db.total()};
  }

  // Enter only on an interval with a certified derivative sign. A
  // safeguarded update keeps reliable opposite endpoint signs. When
  // cancellation prevents a sign decision, use the slope lower bound.
  AngularRoot refine(Point a, Point b, long double lower) {
    auto p = at(std::midpoint(a.angle, b.angle));
    for (std::size_t j = 0; j < 128; ++j) {
      auto bound = (std::abs(p.value) + opt_.floor) / lower;
      if (bound <= opt_.location) {
        // Polish once for accurate ratios when the requested radius is loose.
        auto theta = p.angle - p.value / p.derivative;
        if (theta > a.angle && theta < b.angle) {
          auto q = at(theta);
          if (std::abs(q.value) < std::abs(p.value)) p = q;
        }
        return {p.angle, (std::abs(p.value) + opt_.floor) / lower, std::abs(p.value), p.derivative,
                finite(-p.beta_derivative / p.derivative)};
      }
      if (std::abs(p.value) <= opt_.floor) break;
      if (std::signbit(a.value) == std::signbit(p.value))
        a = p;
      else
        b = p;
      auto theta = p.angle - p.value / p.derivative;
      if (!(theta > std::lerp(a.angle, b.angle, .1L) && theta < std::lerp(a.angle, b.angle, .9L)))
        theta = std::midpoint(a.angle, b.angle);
      if (!(theta > a.angle && theta < b.angle)) break;
      p = at(theta);
      auto span = std::max(p.angle - a.angle, b.angle - p.angle);
      lower = std::max(lower, std::abs(p.derivative) - span * m2_ - opt_.floor * radius_);
    }
    throw std::runtime_error("zeros: insufficient precision for requested angular radius");
  }

  void visit(Point a, Point b, std::size_t depth) {
    if (result_.roots.size() == requested_) return;
    auto p = at(std::midpoint(a.angle, b.angle));
    auto r = std::max(p.angle - a.angle, b.angle - p.angle);
    // |d^2 f/d theta^2| <= <M^2> on the real theta axis.
    if (std::abs(p.value) > std::abs(p.derivative) * r + .5L * (m2_ * r) * r + opt_.floor) return;
    auto lower = std::abs(p.derivative) - m2_ * r - opt_.floor * radius_;
    if (lower > 0 && std::abs(a.value) > opt_.floor && std::abs(b.value) > opt_.floor) {
      if (std::signbit(a.value) != std::signbit(b.value)) result_.roots.push_back(refine(a, b, lower));
      return;
    }
    if (depth >= opt_.max_depth) throw std::domain_error("zeros: unresolved or multiple angular zero");
    for (std::size_t j = 0; std::abs(p.value) <= opt_.floor && j < opt_.max_depth; ++j) {
      auto cut = std::midpoint(a.angle, p.angle);
      if (cut == a.angle || cut == p.angle) break;
      p = at(cut);
    }
    if (!(p.angle > a.angle && p.angle < b.angle && std::abs(p.value) > opt_.floor))
      throw std::domain_error("zeros: unable to split near a possible angular zero");
    visit(a, p, depth + 1);
    visit(p, b, depth + 1);
  }

public:
  AngularSearch(const Transform::State& s, std::size_t k, Options opt)
      : m2_(s.second_moment), radius_(s.radius), requested_(k), opt_(opt), result_{{}, 0, s.effective_fraction} {
    validate(opt);
    if (!k) throw std::invalid_argument("zeros: request at least one root");
    if (s.effective_fraction < opt.minimum_fraction) throw std::domain_error("zeros: insufficient histogram overlap");
    Sum mean;
    for (auto a : s.weights)
      mean.add(a.energy * a.probability);
    auto e = mean.total();
    for (auto a : s.weights) {
      auto& t = support_[std::abs(a.x)];
      t.mass += a.probability;
      t.centered_energy += a.probability * (a.energy - e);
    }
  }
  FieldZeros run(long double upper) {
    if (!(upper > 0)) throw std::invalid_argument("zeros: require a positive search bound");
    phase_guard(upper, radius_);
    auto start = at(0);
    visit(start, at(upper), 0);
    if (result_.roots.size() != requested_) throw std::domain_error("zeros: too few roots below upper bound");
    return std::move(result_);
  }
};
} // namespace detail

inline FieldZeros positive_axis(const Histogram& h, long double beta, std::size_t k, long double upper, Options opt = {}) {
  Transform f(h, {Axis::field, beta});
  detail::check_symmetry(h);
  return detail::AngularSearch(f.tilt(0), k, opt).run(upper);
}

struct Ratio {
  long double beta, value, slope, radius;
  FieldZeros field;
};
inline Ratio ratio(const Histogram& h, long double beta, long double upper, Options opt = {}) {
  auto field = positive_axis(h, beta, 2, upper, opt);
  const auto& a = field.roots[0];
  const auto& b = field.roots[1];
  auto value = detail::finite(b.theta / a.theta);
  auto slope = detail::finite((b.slope - value * a.slope) / a.theta);
  if (a.theta <= a.radius) throw std::domain_error("zeros: first field zero is unresolved from zero");
  auto radius = detail::finite((b.radius + value * a.radius) / (a.theta - a.radius));
  return {beta, value, slope, radius, std::move(field)};
}

struct RatioCrossing {
  Ratio small, large;
  long double slope_difference;
  long double local_beta_error; // linearized sensitivity to both angular tolerances
  long double field_exponent;
  std::optional<long double> inverse_nu;
};

// Preinspect both curves and supply a bracket containing a single
// transverse sign change. The supplied size ratio is linear.
inline RatioCrossing ratio_crossing(const Histogram& small, const Histogram& large, criticality::Bracket b,
                                    long double upper, Options opt = {}) {
  detail::validate(opt);
  if (!(small.sites < large.sites && b.low >= 0 && b.low < b.high && std::isfinite(b.high) && b.size_ratio > 1 &&
        std::isfinite(b.size_ratio) && b.minimum_fraction >= 0 && b.minimum_fraction <= 1))
    throw std::invalid_argument("zeros: invalid bracket, sizes or overlap threshold");
  opt.minimum_fraction = std::max(opt.minimum_fraction, static_cast<long double>(b.minimum_fraction));
  auto solve = [&](long double beta) {
    auto a = ratio(small, beta, upper, opt);
    auto c = ratio(large, beta, upper, opt);
    return std::pair{std::move(a), std::move(c)};
  };
  auto gap = [](const auto& pair) { return pair.second.value - pair.first.value; };
  auto left = solve(b.low), right = solve(b.high);
  if (std::abs(gap(left)) <= left.first.radius + left.second.radius ||
      std::abs(gap(right)) <= right.first.radius + right.second.radius ||
      std::signbit(gap(left)) == std::signbit(gap(right)))
    throw std::domain_error("zeros: require an isolated ratio sign change");
  for (std::size_t j = 0; gap(left) != 0 && gap(right) != 0; ++j) {
    auto mid = std::midpoint(left.first.beta, right.first.beta);
    if (mid == left.first.beta || mid == right.first.beta) break;
    if (j >= 128) throw std::runtime_error("zeros: ratio crossing did not converge");
    auto next = solve(mid);
    if (std::signbit(gap(left)) == std::signbit(gap(next)))
      left = std::move(next);
    else
      right = std::move(next);
  }
  auto& [a, c] = std::abs(gap(left)) < std::abs(gap(right)) ? left : right;
  auto log_size = std::log(static_cast<long double>(b.size_ratio));
  auto field = detail::finite((std::log(a.field.roots[0].theta) - std::log(c.field.roots[0].theta)) / log_size);
  auto d = detail::finite(c.slope - a.slope);
  if (d == 0) throw std::domain_error("zeros: parallel ratio slopes");
  std::optional<long double> inverse;
  if (a.slope != 0 && c.slope != 0 && std::signbit(a.slope) == std::signbit(c.slope))
    inverse = detail::finite((std::log(std::abs(c.slope)) - std::log(std::abs(a.slope))) / log_size);
  auto error = detail::finite((a.radius + c.radius) / std::abs(d));
  if (std::abs(a.value - c.value) > a.radius + c.radius || error >= b.high - b.low)
    throw std::domain_error("zeros: ratio crossing poorly resolved");
  return {std::move(a), std::move(c), d, error, field, inverse};
}
} // namespace klimax::zeros
