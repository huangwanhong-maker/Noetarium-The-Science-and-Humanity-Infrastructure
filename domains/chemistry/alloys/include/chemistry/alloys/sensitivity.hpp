// Local directional derivatives with a fixed set of equilibrium phases.
// The direction has the same phase indexing as the nominal Model. Its
// terms are derivatives of coefficients per unit change in a parameter.
// Fixed-phase compositions are held constant.
#pragma once
#include <chemistry/alloys/transitions.hpp>

namespace chemistry::alloys {
namespace detail {
inline State change(const Contact& c, Real t, const Model& direction) {
  const auto& phase = direction.at(c.phase);
  if (auto* s = std::get_if<Solution>(&phase)) {
    if (!c.state.derivatives && c.x > 0 && c.x < 1)
      throw std::invalid_argument("alloys: expected a fixed-phase direction");
    return solution(*s, t, c.x, 0);
  }
  if (c.state.derivatives) throw std::invalid_argument("alloys: expected a solution direction");
  return evaluate(phase, t, c.x);
}

inline bool regular(const Contact& c, Real t) {
  return !c.trace_limit && (!c.state.derivatives ||
                            c.state.derivatives->curvature > std::sqrt(std::numeric_limits<Real>::epsilon()) * R * t);
}
} // namespace detail

struct Sensitivity {
  Real gibbs, enthalpy, entropy;
  std::optional<Real> slope;
  std::vector<Real> compositions, fractions;
};

inline std::optional<Sensitivity> sensitivity(const Equilibrium& state, const Model& direction) {
  if (!response(state)) return {};
  const auto& phases = state.extremes.front().portions;
  const auto& a = phases.front();
  auto u = detail::change(a.contact, state.temperature, direction);
  if (phases.size() == 1) {
    std::optional<Real> mu;
    if (u.derivatives) mu = u.derivatives->slope;
    return Sensitivity{u.energy.gibbs, u.energy.enthalpy, u.energy.entropy, mu, {0}, {0}};
  }
  const auto& b = phases.back();
  auto v = detail::change(b.contact, state.temperature, direction);
  auto dx = b.contact.x - a.contact.x;
  auto mu = detail::finite((v.energy.gibbs - u.energy.gibbs) / dx);
  auto composition = [&](const Portion& p, const State& q) {
    if (!q.derivatives) return 0.L;
    return detail::finite((mu - q.derivatives->slope) / p.contact.state.derivatives->curvature);
  };
  auto da = composition(a, u), db = composition(b, v);
  auto df = detail::finite(-(a.fraction * da + b.fraction * db) / dx);
  auto enthalpy = [](const Portion& p, const State& q, Real shift, Real weight) {
    const auto& d = p.contact.state.derivatives;
    return p.fraction * (q.energy.enthalpy + (d ? d->enthalpy_slope * shift : 0)) +
           weight * p.contact.state.energy.enthalpy;
  };
  auto dh = detail::finite(enthalpy(a, u, da, -df) + enthalpy(b, v, db, df));
  auto dg = detail::finite(a.fraction * u.energy.gibbs + b.fraction * v.energy.gibbs);
  return Sensitivity{dg, dh, detail::finite((dh - dg) / state.temperature), mu, {da, db}, {-df, df}};
}

// Shift of a liquidus/solidus temperature at fixed parent composition.
inline std::optional<Real> temperature_shift(const Boundary& b, const Model& direction) {
  if (!b.dT_dx || b.tangent.contacts.size() != 2 || !b.parent.state.derivatives ||
      !detail::regular(b.parent, b.temperature))
    return {};
  const auto& a = b.parent;
  for (const auto& c : b.tangent.contacts)
    if (c.phase != a.phase) {
      if (!detail::regular(c, b.temperature)) return {};
      auto u = detail::change(a, b.temperature, direction);
      auto v = detail::change(c, b.temperature, direction);
      auto dx = a.x - c.x;
      auto ds = a.state.energy.entropy - c.state.energy.entropy - dx * a.state.derivatives->entropy_slope;
      return detail::finite((u.energy.gibbs - v.energy.gibbs - dx * u.derivatives->slope) / ds);
    }
  return {};
}

// Shift of an isolated three-phase invariant. Removing the variation
// of its tangent slope leaves only an entropy of transition.
inline std::optional<Real> temperature_shift(const Invariant& e, const Model& direction) {
  if (e.tangent.contacts.size() != 3 || std::abs(e.transition_heat) <= e.tangent.tolerance) return {};
  for (auto& c : e.tangent.contacts)
    if (!detail::regular(c, e.temperature)) return {};
  auto dg = [&](const Contact& c) { return detail::change(c, e.temperature, direction).energy.gibbs; };
  auto gap = dg(e.middle) - std::lerp(dg(e.outer.left), dg(e.outer.right), e.right_fraction);
  return detail::finite(e.temperature * gap / e.transition_heat);
}
} // namespace chemistry::alloys
