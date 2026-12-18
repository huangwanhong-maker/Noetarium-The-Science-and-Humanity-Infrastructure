// How far can an average effect move under another convex donor mix
// with the same fitted pre path, or a path within a declared band?
#pragma once

#include "sdid.hpp"
#include <calx/optimisation/linear_programming.hpp>

namespace economics::synthetic {
struct DonorEnvelope {
  double estimate, lower, upper;
  Series lower_weights, upper_weights;
  double certificate_error; // maximum scaled primal, dual or objective residual
};

namespace detail {
inline double check_lp(const calx::optimisation::LinearProgram& lp, calx::optimisation::LpResult& r) {
  if (r.status != calx::optimisation::LpStatus::optimal) throw std::runtime_error("could not bound donor contrasts");
  // A degenerate pivot can leave a mathematically zero share just below
  // zero. Make witnesses reusable by contrast() and certify again after
  // returning them to the simplex.
  double worst = 0;
  for (double& w : r.x) {
    worst = std::max(worst, number(-w));
    w = std::max(0., w);
  }
  normalize(r.x);
  for (std::size_t i = 0; i < lp.c.size(); ++i) {
    long double cost = lp.c[i];
    for (std::size_t j = 0; j < lp.b_eq.size(); ++j)
      cost -= static_cast<long double>(lp.a_eq(j, i)) * r.duals_eq[j];
    for (std::size_t j = 0; j < lp.b_ub.size(); ++j)
      cost -= static_cast<long double>(lp.a_ub(j, i)) * r.duals_ub[j];
    worst = std::max({worst, number(-r.x[i]), number(-cost)});
  }
  auto residual = [&](const auto& a, const auto& b, std::size_t j) {
    long double d = -b[j];
    for (std::size_t i = 0; i < lp.c.size(); ++i)
      d += static_cast<long double>(a(j, i)) * r.x[i];
    return number(d);
  };
  for (std::size_t j = 0; j < lp.b_eq.size(); ++j)
    worst = std::max(worst, std::abs(residual(lp.a_eq, lp.b_eq, j)));
  for (std::size_t j = 0; j < lp.b_ub.size(); ++j)
    worst = std::max({worst, number(r.duals_ub[j]), residual(lp.a_ub, lp.b_ub, j)});
  const double dual = dot(lp.b_eq, r.duals_eq) + dot(lp.b_ub, r.duals_ub);
  worst = std::max(worst, std::abs(number(dot(lp.c, r.x) - dual)));
  if (worst > 1e-7) throw std::runtime_error("uncertified donor contrast bound");
  return worst;
}
} // namespace detail

// An empty time vector uses raw levels. With time weights lambda, each
// donor series is first shifted by its lambda-weighted pre outcome.
// This holds time weights fixed while varying only the unit weights.
inline DonorEnvelope donor_envelope(const Panel& p, std::span<const double> donors, double band,
                                    std::span<const double> times = {}) {
  detail::validate(p);
  detail::weights(donors, p.controls.size());
  if (!times.empty()) detail::weights(times, p.pre);
  detail::require(band >= 0 && std::isfinite(band), "nonnegative finite donor tolerance required");
  const auto n = donors.size();
  const bool exact = band == 0;
  detail::require(p.pre < Series{}.max_size() / n / 2, "donor constraints too large");
  auto baseline = [&](const Series& row) { return times.empty() ? 0. : detail::dot(times, std::span(row).first(p.pre)); };
  // Per-donor treatment contrasts form the objective. Pre constraints
  // use differences from the original synthetic path for numerical scale.
  const auto treated = detail::mean_rows(p.treated);
  const double observed = detail::number(detail::mean(std::span(treated).subspan(p.pre)) - baseline(treated));
  Series shifts(n), effects(n);
  double scale = 0;
  for (std::size_t i = 0; i < n; ++i) {
    shifts[i] = baseline(p.controls[i]);
    effects[i] = detail::number(static_cast<long double>(observed) + shifts[i] -
                                detail::mean(std::span(p.controls[i]).subspan(p.pre)));
    scale = std::max(scale, std::abs(effects[i]));
  }
  calx::optimisation::LinearProgram lp;
  lp.c = effects;
  if (scale > 0)
    for (auto& x : lp.c)
      x /= scale;
  lp.b_eq.assign(exact ? p.pre + 1 : 1, 0.);
  lp.b_eq[0] = 1;
  lp.a_eq = calx::linalg::Rectangular(lp.b_eq.size(), n);
  for (std::size_t i = 0; i < n; ++i)
    lp.a_eq(0, i) = 1;
  if (!exact) {
    lp.b_ub.resize(2 * p.pre);
    lp.a_ub = calx::linalg::Rectangular(2 * p.pre, n);
  }
  Series row(n);
  for (std::size_t t = 0; t < p.pre; ++t) {
    const long double origin = static_cast<long double>(p.controls[0][t]) - shifts[0];
    for (std::size_t i = 0; i < n; ++i)
      row[i] = detail::number((static_cast<long double>(p.controls[i][t]) - shifts[i]) - origin);
    const double center = detail::dot(row, donors);
    double divisor = band;
    for (auto& x : row) {
      x = detail::number(x - center);
      divisor = std::max(divisor, std::abs(x));
    }
    if (divisor == 0) divisor = 1;
    for (std::size_t i = 0; i < n; ++i)
      if (exact)
        lp.a_eq(t + 1, i) = row[i] / divisor;
      else {
        lp.a_ub(2 * t, i) = row[i] / divisor;
        lp.a_ub(2 * t + 1, i) = -row[i] / divisor;
      }
    if (!exact) lp.b_ub[2 * t] = lp.b_ub[2 * t + 1] = band / divisor;
  }
  auto lo = calx::optimisation::simplex(lp, {1e-10});
  const double lo_error = detail::check_lp(lp, lo);
  for (auto& v : lp.c)
    v = -v;
  auto hi = calx::optimisation::simplex(lp, {1e-10});
  const double hi_error = detail::check_lp(lp, hi);
  return {detail::dot(effects, donors), detail::dot(effects, lo.x), detail::dot(effects, hi.x), lo.x, hi.x,
          std::max(lo_error, hi_error)};
}
} // namespace economics::synthetic
