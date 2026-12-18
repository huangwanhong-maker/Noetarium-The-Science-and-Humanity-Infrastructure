// Bracketed phase boundaries and invariants. All final tangents must
// support every branch, including any competitor omitted from the solve.
#pragma once
#include <chemistry/alloys/equilibrium.hpp>

namespace chemistry::alloys {
namespace detail {
inline void check_range(Range r) {
  if (!(std::isfinite(r.low) && std::isfinite(r.high) && r.low < r.high))
    throw std::invalid_argument("alloys: invalid search bracket");
}
inline Real solve(Range r, auto f) {
  check_range(r);
  auto a = finite(f(r.low)), b = finite(f(r.high));
  if (a == 0 && b == 0) throw std::domain_error("alloys: ambiguous transition");
  if (a == 0) return r.low;
  if (b == 0) return r.high;
  if (std::signbit(a) == std::signbit(b)) throw std::domain_error("alloys: transition not bracketed");
  for (int j = 0; j < 160; ++j) {
    auto x = std::midpoint(r.low, r.high);
    if (x == r.low || x == r.high) return std::abs(a) < std::abs(b) ? r.low : r.high;
    auto c = finite(f(x));
    if (c == 0) return x;
    if (std::signbit(c) == std::signbit(a)) {
      r.low = x;
      a = c;
    } else {
      r.high = x;
      b = c;
    }
  }
  throw std::runtime_error("alloys: search bracket did not resolve");
}

inline Contact unique(const Support& s) {
  if (s.contacts.size() != 1 || s.contacts.front().trace_limit)
    throw std::domain_error("alloys: selected phase has multiple minima or unresolved trace composition");
  return s.contacts.front();
}
inline Real relative(const Contact& c, const Support& s) { return finite(c.intercept(s.slope) - s.intercept); }
} // namespace detail

struct Boundary {
  Real temperature;
  Contact parent;
  Support tangent; // includes all incipient phases
  std::optional<Real> dT_dx;
};

// Boundary where a homogeneous solution at x gains or loses global
// stability to another phase. Covers liquidus and solution solidus.
inline Boundary boundary(const Model& phases, Index parent, Real x, Range temperatures) {
  if (!(x > 0 && x < 1) || parent >= phases.size() || !std::holds_alternative<Solution>(phases[parent]) ||
      phases.size() < 2)
    throw std::invalid_argument("alloys: require an interior solution and another phase");
  auto gap = [&](Real t) {
    Section s(phases, t);
    auto p = s.point(parent, x);
    auto mu = p.state.derivatives->slope;
    auto w = std::numeric_limits<Real>::infinity();
    for (Index i = 0; i < phases.size(); ++i)
      if (i != parent) w = std::min(w, s.support(mu, i).intercept);
    return w - p.intercept(mu);
  };
  auto t = detail::solve(temperatures, gap);
  Section s(phases, t);
  auto a = s.point(parent, x);
  const auto& d = *a.state.derivatives;
  auto support = s.support(d.slope);
  if (d.curvature <= 0 || detail::relative(a, support) > support.tolerance || std::abs(gap(t)) > support.tolerance)
    throw std::domain_error("alloys: unstable parent or unresolved transition");
  std::optional<Real> slope;
  bool competitor = false;
  for (auto& b : support.contacts)
    if (b.phase != parent) {
      competitor = true;
      auto delta = x - b.x;
      auto ds = a.state.energy.entropy - b.state.energy.entropy - delta * d.entropy_slope;
      if (support.contacts.size() == 2 && !b.trace_limit && std::abs(ds) > support.tolerance / t)
        slope = detail::finite(-delta * d.curvature / ds);
    }
  if (!competitor) throw std::domain_error("alloys: competing phase not on support");
  return {t, a, std::move(support), slope};
}

struct Tie {
  Real slope, intercept;
  Contact left, right;
};
namespace detail {
// Used also off coexistence with the third phase. Verify global
// stability only after solving the outer invariant equation.
inline Tie pair(const Section& s, Index left, Index right, Range slopes) {
  if (left == right) throw std::invalid_argument("alloys: two distinct phases required");
  auto gap = [&](Real mu) { return s.support(mu, left).intercept - s.support(mu, right).intercept; };
  auto mu = solve(slopes, gap);
  auto a = s.support(mu, left), b = s.support(mu, right);
  auto u = unique(a), v = unique(b);
  if (!(u.x + composition_tolerance < v.x) || std::abs(a.intercept - b.intercept) > a.tolerance)
    throw std::domain_error("alloys: unresolved or reversed coexistence pair");
  return {mu, a.intercept, u, v};
}
} // namespace detail

inline Tie coexistence(const Section& s, Index left, Index right, Range slopes) {
  auto pair = detail::pair(s, left, right, slopes);
  auto tangent = s.support(pair.slope);
  if (detail::relative(pair.left, tangent) > tangent.tolerance ||
      detail::relative(pair.right, tangent) > tangent.tolerance)
    throw std::domain_error("alloys: a third phase undercuts the tie");
  return pair;
}

struct Invariant {
  Real temperature;
  Tie outer;
  Contact middle;
  Real right_fraction;
  Real transition_heat; // h_middle minus lever-weighted h_outer
  Support tangent;
};

// Three distinct phases with x_left < x_middle < x_right. The middle
// phase is the liquid for a eutectic. Use a transverse isolated event.
inline Invariant invariant(const Model& phases, Index left, Index middle, Index right, Range temperatures, Range slopes) {
  if (left == middle || middle == right || left == right)
    throw std::invalid_argument("alloys: require three distinct phases");
  auto gap = [&](Real t) {
    Section s(phases, t);
    auto pair = detail::pair(s, left, right, slopes);
    return s.support(pair.slope, middle).intercept - pair.intercept;
  };
  auto t = detail::solve(temperatures, gap);
  Section s(phases, t);
  auto pair = coexistence(s, left, right, slopes);
  auto z = detail::unique(s.support(pair.slope, middle));
  auto line = s.support(pair.slope);
  if (!(pair.left.x < z.x && z.x < pair.right.x) || detail::relative(z, line) > line.tolerance ||
      line.contacts.size() != 3)
    throw std::domain_error("alloys: unresolved or higher-order invariant");
  auto f = (z.x - pair.left.x) / (pair.right.x - pair.left.x);
  auto h = detail::finite(z.state.energy.enthalpy -
                          std::lerp(pair.left.state.energy.enthalpy, pair.right.state.energy.enthalpy, f));
  if (std::abs(h) <= line.tolerance) throw std::domain_error("alloys: vanishing invariant transition heat");
  return {t, pair, z, f, h, std::move(line)};
}

struct HeatBalance {
  Equilibrium state;
  Mixture selected;
  Real residual;
};

// Solve for an equilibrium temperature at a prescribed molar enthalpy.
// Assumes a common reference and nondecreasing equilibrium enthalpy.
// A latent interval is resolved by mixing coexisting extremes.
inline HeatBalance from_enthalpy(const Model& phases, Real x, Real h, Range temperatures) {
  detail::check_range(temperatures);
  if (!std::isfinite(h)) throw std::invalid_argument("alloys: nonfinite enthalpy");
  auto at = [&](Real t) { return equilibrium(Section(phases, t), x); };
  auto first = enthalpy_range(at(temperatures.low)), last = enthalpy_range(at(temperatures.high));
  if (h < first.low || h > last.high) throw std::domain_error("alloys: target enthalpy outside bracket");
  auto low = temperatures.low, high = temperatures.high;
  for (int j = 0; j < 160; ++j) {
    auto t = j == 0 ? low : (j == 1 ? high : std::midpoint(low, high));
    auto e = at(t);
    auto range = enthalpy_range(e);
    auto nearest = std::clamp(h, range.low, range.high);
    if (std::abs(nearest - h) <= 4 * e.tolerance) {
      auto mix = at_enthalpy(e, nearest);
      auto error = detail::finite(mix.average.enthalpy - h);
      return {std::move(e), std::move(mix), error};
    }
    if (j < 2) continue;
    if (!(low < t && t < high)) break;
    if (range.high < h)
      low = t;
    else
      high = t;
  }
  throw std::runtime_error("alloys: enthalpy balance failed to converge");
}
} // namespace chemistry::alloys
