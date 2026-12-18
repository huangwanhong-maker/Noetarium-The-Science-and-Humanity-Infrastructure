// Global fixed-composition equilibrium and heat balance for a binary system.
#pragma once

#include <chemistry/alloys/support.hpp>

namespace chemistry::alloys {
struct Portion {
  Contact contact;
  Real fraction;
};
struct Mixture {
  std::vector<Portion> portions;
  Properties average; // heat_capacity is at frozen fractions and compositions
  Real gap;           // mixture Gibbs energy minus supporting line at the feed
};
struct Equilibrium {
  Real temperature, x;
  std::optional<Real> slope; // absent at an extremal composition
  Real lower_bound, tolerance;
  std::vector<Contact> contacts;
  std::vector<Mixture> extremes; // feasible single phases and lever-rule pairs
};

namespace detail {
inline constexpr Real composition_tolerance = 512 * std::numeric_limits<Real>::epsilon();

inline Mixture mixture(const Equilibrium& e, std::vector<Portion> portions) {
  Real sum = 0, x = 0;
  Properties p{};
  for (const auto& term : portions) {
    auto q = term.fraction;
    if (!(q >= 0 && q <= 1)) throw std::domain_error("alloys: invalid phase fraction");
    sum += q;
    x += q * term.contact.x;
    auto state = term.contact.state.energy;
    p.gibbs += q * state.gibbs;
    p.enthalpy += q * state.enthalpy;
    p.entropy += q * state.entropy;
    p.heat_capacity += q * state.heat_capacity;
  }
  if (std::abs(sum - 1) > composition_tolerance || std::abs(x - e.x) > composition_tolerance)
    throw std::domain_error("alloys: failed mass balance");
  auto gap = finite(p.gibbs - e.lower_bound);
  if (std::abs(gap) > 4 * e.tolerance) throw std::domain_error("alloys: unclosed Gibbs dual gap");
  finite(p.enthalpy);
  finite(p.entropy);
  finite(p.heat_capacity);
  return {std::move(portions), p, gap};
}

inline Equilibrium balance(const Section& s, Real x, Support line, bool endpoint = false) {
  auto g = finite(line.intercept + line.slope * x);
  Equilibrium out{s.temperature(), x, {}, g, line.tolerance, std::move(line.contacts), {}};
  if (!endpoint) out.slope = line.slope;
  for (auto& p : out.contacts) {
    // A smooth singleton may differ from x by one rounding step.
    if (p.x != x && std::abs(p.x - x) <= composition_tolerance && !p.trace_limit &&
        std::holds_alternative<Solution>(s.phases()[p.phase]))
      p = s.point(p.phase, x);
    if (p.x == x) out.extremes.push_back(mixture(out, {{p, 1}}));
  }
  for (const auto& a : out.contacts)
    if (a.x < x)
      for (const auto& b : out.contacts)
        if (b.x > x) {
          auto q = (x - a.x) / (b.x - a.x);
          out.extremes.push_back(mixture(out, {{a, 1 - q}, {b, q}}));
        }
  if (out.extremes.empty()) throw std::domain_error("alloys: support does not span the feed");
  return out;
}

inline Equilibrium endpoint(const Section& s, Real x) {
  Support line{0, std::numeric_limits<Real>::infinity(), s.tolerance(0), {}};
  for (Index i = 0; i < s.phases().size(); ++i) {
    auto fixed = std::get_if<Compound>(&s.phases()[i]);
    if (fixed && fixed->x != x) continue;
    auto p = s.point(i, x);
    line.intercept = std::min(line.intercept, p.state.energy.gibbs);
    line.contacts.push_back(p);
  }
  std::erase_if(line.contacts, [&](auto p) { return p.state.energy.gibbs - line.intercept > line.tolerance; });
  return balance(s, x, std::move(line), true);
}
inline Real winner(const Support& a) {
  return std::min_element(a.contacts.begin(), a.contacts.end(),
                          [&](const auto& x, const auto& y) { return x.intercept(a.slope) < y.intercept(a.slope); })
      ->x;
}
} // namespace detail

inline Equilibrium equilibrium(const Section& section, Real x) {
  detail::composition(x);
  if (x < section.minimum() || x > section.maximum()) throw std::domain_error("alloys: feed outside composition hull");
  if (x == section.minimum() || x == section.maximum()) return detail::endpoint(section, x);
  if (std::min(x, 1 - x) <= detail::composition_tolerance) throw std::domain_error("alloys: feed too close to pure limit");
  // Test the tangent of each homogeneous solution first. At a critical
  // point, solving g'=mu for x can lose many digits even if mu is exact.
  // Use the prescribed x if the candidate is on the unique supporting
  // branch (including the zero-curvature critical point).
  for (Index i = 0; i < section.phases().size(); ++i) {
    if (!std::holds_alternative<Solution>(section.phases()[i])) continue;
    auto p = section.point(i, x);
    const auto& d = *p.state.derivatives;
    if (d.curvature < 0) continue;
    auto line = section.support(d.slope);
    if (line.contacts.size() == 1 && line.contacts.front().phase == i && !line.contacts.front().trace_limit &&
        std::abs(p.intercept(d.slope) - line.intercept) <= line.tolerance) {
      line.contacts.front() = p;
      return detail::balance(section, x, std::move(line));
    }
  }
  // Minimizers of g-mu*x advance monotonically in x as mu increases.
  auto bound = std::max(1.L, section.scale());
  for (Index i = 0;; ++i) {
    if (detail::winner(section.support(-bound)) <= x && detail::winner(section.support(bound)) >= x) break;
    if (i >= 96) throw std::domain_error("alloys: failed to bracket the equilibrium slope");
    bound = detail::finite(bound * 2);
  }
  auto lo = -bound, hi = bound;
  for (Index i = 0; i < 192; ++i) {
    auto mu = std::midpoint(lo, hi);
    if (mu == lo || mu == hi) break;
    auto s = section.support(mu);
    auto w = detail::winner(s);
    if (w == x) return detail::balance(section, x, std::move(s));
    if (w < x)
      lo = mu;
    else
      hi = mu;
  }
  auto line = section.support(std::midpoint(lo, hi));
  return detail::balance(section, x, std::move(line));
}

// The set of equilibrium enthalpies is an interval, possibly a singleton.
struct Range {
  Real low, high;
};
inline Range enthalpy_range(const Equilibrium& state) {
  if (state.extremes.empty()) throw std::invalid_argument("alloys: empty equilibrium");
  for (const auto& m : state.extremes)
    if (!std::isfinite(m.average.enthalpy)) throw std::invalid_argument("alloys: nonfinite equilibrium enthalpy");
  auto [lo, hi] = std::minmax_element(state.extremes.begin(), state.extremes.end(), [](const auto& a, const auto& b) {
    return a.average.enthalpy < b.average.enthalpy;
  });
  return {lo->average.enthalpy, hi->average.enthalpy};
}

// Select an equilibrium at the given enthalpy on an invariant
// plateau. For more than three contacts the choice need not be unique.
inline Mixture at_enthalpy(const Equilibrium& e, Real h) {
  if (!std::isfinite(h)) throw std::invalid_argument("alloys: nonfinite enthalpy");
  auto [lo, hi] = enthalpy_range(e);
  if (h < lo || h > hi) throw std::domain_error("alloys: enthalpy outside the equilibrium interval");
  auto target = [&](Real v) -> const Mixture& {
    return *std::find_if(e.extremes.begin(), e.extremes.end(), [&](const auto& m) { return m.average.enthalpy == v; });
  };
  if (lo == hi || h == lo || h == hi) return target(h);
  auto q = (h - lo) / (hi - lo);
  std::vector<Portion> portions;
  auto append = [&](Real v, Real weight) {
    for (auto p : target(v).portions) {
      p.fraction *= weight;
      auto same = [&](const auto& z) { return z.contact.phase == p.contact.phase && z.contact.x == p.contact.x; };
      auto it = std::find_if(portions.begin(), portions.end(), same);
      if (it == portions.end())
        portions.push_back(p);
      else
        it->fraction += p.fraction;
    }
  };
  append(lo, 1 - q);
  append(hi, q);
  auto mix = detail::mixture(e, std::move(portions));
  if (std::abs(mix.average.enthalpy - h) >
      std::max(e.tolerance, detail::composition_tolerance * std::max(std::abs(lo), std::abs(hi))))
    throw std::domain_error("alloys: failed enthalpy balance");
  return mix;
}

struct Response {
  Real heat_capacity;
  std::optional<Real> slope_rate;        // d(mu_B-mu_A)/dT, if determined by a tie
  std::vector<Real> dx_dT, dfraction_dT; // aligned with the unique mixture
};

// One-sided limits or latent heat may replace a derivative when a
// phase appears or vanishes. Decline these singular cases.
inline std::optional<Response> response(const Equilibrium& state) {
  if (state.extremes.size() != 1 || state.contacts.size() != state.extremes[0].portions.size()) return {};
  const auto& mix = state.extremes.front();
  if (mix.portions.empty() || mix.portions.size() > 2) return {};
  for (auto& p : mix.portions) {
    if (p.contact.trace_limit) return {};
    auto d = p.contact.state.derivatives;
    if (d && d->curvature <= std::sqrt(std::numeric_limits<Real>::epsilon()) * R * state.temperature) return {};
  }
  auto cp = mix.average.heat_capacity;
  if (mix.portions.size() == 1) return Response{cp, {}, {0}, {0}};
  const auto& a = mix.portions[0];
  const auto& b = mix.portions[1];
  auto gap = b.contact.x - a.contact.x;
  if (gap <= std::sqrt(std::numeric_limits<Real>::epsilon())) return {};
  auto rate = detail::finite((a.contact.state.energy.entropy - b.contact.state.energy.entropy) / gap);
  auto dx = [&](const Portion& p) {
    auto d = p.contact.state.derivatives;
    if (!d) return 0.L;
    auto x = detail::finite((rate + d->entropy_slope) / d->curvature);
    cp = detail::finite(cp + state.temperature * p.fraction * d->curvature * x * x);
    return x;
  };
  auto da = dx(a), db = dx(b);
  auto dq = detail::finite(-(a.fraction * da + b.fraction * db) / gap);
  return Response{cp, rate, {da, db}, {-dq, dq}};
}
} // namespace chemistry::alloys
