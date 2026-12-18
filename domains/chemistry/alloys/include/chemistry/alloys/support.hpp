// Minimize g(x)-mu*x for all binary solution branches and line compounds.
// For this restricted polynomial family, extrema of the curvature
// polynomial give a composition mesh adapted to every spinodal.
#pragma once
#include <chemistry/alloys/gibbs.hpp>

namespace chemistry::alloys {
using Index = std::size_t;

namespace detail {
using Coefficients = std::vector<Real>;
inline Real value(const Coefficients& a, Real y) {
  Real p = 0;
  for (auto it = a.rbegin(); it != a.rend(); ++it)
    p = finite(p * y + *it);
  return p;
}
inline Real scale(const Coefficients& a) {
  Real q = 0;
  for (auto x : a)
    q = finite(q + std::abs(x));
  return q;
}

// Distinct roots in (-1,1), including a repeated stationary root at
// criticality. Consecutive derivative roots delimit monotone pieces.
inline Coefficients roots(Coefficients a) {
  while (!a.empty() && a.back() == 0)
    a.pop_back();
  if (a.size() < 2) return {};
  Coefficients d(a.size() - 1);
  for (Index j = 1; j < a.size(); ++j)
    d[j - 1] = finite(j * a[j]);
  auto cuts = roots(d);
  cuts.push_back(1);
  auto guard = 128 * std::numeric_limits<Real>::epsilon() * scale(a);
  auto near_zero = [&](Real x) {
    auto v = value(a, x);
    return std::abs(v) <= guard ? 0.L : v;
  };
  Coefficients result;
  Real left = -1, fl = near_zero(left);
  for (auto right : cuts) {
    auto fr = near_zero(right);
    if (fr == 0 && right != 1) result.push_back(right);
    if (fl != 0 && fr != 0 && std::signbit(fl) != std::signbit(fr)) {
      auto lo = left, hi = right;
      for (int i = 0; i < 192; ++i) {
        auto mid = std::midpoint(lo, hi);
        if (mid == lo || mid == hi) break;
        auto fm = value(a, mid);
        if (fm == 0) {
          lo = hi = mid;
          break;
        }
        if (std::signbit(fl) == std::signbit(fm))
          lo = mid;
        else
          hi = mid;
      }
      result.push_back(std::midpoint(lo, hi));
    }
    left = right;
    fl = fr;
  }
  return result;
}

struct Curve {
  Real rt, delta;
  Coefficients g, spinodals;
  std::vector<std::pair<Real, Real>> convex;
  Curve(const Solution& s, Real t) {
    validate(s);
    rt = finite(R * t);
    delta = finite(thermal(s.b, t).gibbs - thermal(s.a, t).gibbs);
    // q*g'' = RT + q * sum_j L_j [j(j-1)y^(j-2) - (j+1)(j+2)y^j]
    // for y=1-2x, q=(1-y^2)/4.
    Coefficients polynomial(s.interaction.size() + 2);
    polynomial[0] = rt;
    for (Index j = 0; j < s.interaction.size(); ++j) {
      Real a = thermal(s.interaction[j], t).gibbs;
      g.push_back(a);
      if (j >= 2) {
        auto c = a * j * (j - 1) / 4;
        polynomial[j - 2] += c;
        polynomial[j] -= c;
      }
      auto c = a * (j + 1) * (j + 2) / 4;
      polynomial[j] -= c;
      polynomial[j + 2] += c;
    }
    auto guard = 256 * std::numeric_limits<Real>::epsilon() * scale(polynomial);
    if (!(rt > guard)) throw std::domain_error("alloys: interaction scale obscures endpoint curvature");
    auto critical = roots(polynomial);
    for (auto it = critical.rbegin(); it != critical.rend(); ++it)
      spinodals.push_back((1 - *it) / 2);
    Real left = 0;
    for (Index j = 0; j <= spinodals.size(); ++j) {
      auto right = j < spinodals.size() ? spinodals[j] : 1.L;
      auto curvature = value(polynomial, 1 - 2 * std::midpoint(left, right));
      if (!(right > left) || std::abs(curvature) <= guard)
        throw std::domain_error("alloys: curvature branches too close to resolve");
      if (curvature > 0) {
        if (!convex.empty() && convex.back().second == left)
          convex.back().second = right;
        else
          convex.emplace_back(left, right);
      }
      left = right;
    }
  }
  static Real sigmoid(Real u) {
    auto q = std::exp(-std::abs(u));
    return u <= 0 ? q / (1 + q) : 1 / (1 + q);
  }
  static Real logit(Real x) { return std::log(x) - std::log1p(-x); }
  Real slope(Real u) const {
    auto x = sigmoid(u);
    Polynomial poly;
    for (auto it = g.rbegin(); it != g.rend(); ++it)
      poly.append(1 - 2 * x, *it);
    return finite(delta + rt * u + poly.slope(x));
  }
  // Bracket in log odds to resolve dilute branches. Beyond the cutoff
  // report a pure limit and flag it rather than inventing a derivative.
  std::optional<Real> stationary(Real a, Real b, Real mu) const {
    auto cutoff = -std::log(8 * std::numeric_limits<Real>::epsilon());
    auto u = a == 0 ? -cutoff : logit(a), v = b == 1 ? cutoff : logit(b);
    if (!(u < v)) throw std::domain_error("alloys: unresolved dilute branch");
    if (mu < slope(u)) return a == 0 ? std::optional<Real>(0) : std::nullopt;
    if (mu > slope(v)) return b == 1 ? std::optional<Real>(1) : std::nullopt;
    for (int i = 0; i < 128; ++i) {
      auto mid = std::midpoint(u, v);
      if (mid == u || mid == v) break;
      auto y = slope(mid);
      if (y == mu) return sigmoid(mid);
      if (y < mu)
        u = mid;
      else
        v = mid;
    }
    return sigmoid(std::midpoint(u, v));
  }
};
} // namespace detail

inline std::vector<Real> spinodals(const Solution& s, Real t) { return detail::Curve(s, t).spinodals; }

struct Contact {
  Index phase;
  Real x;
  State state;
  bool trace_limit = false;
  Real intercept(Real slope) const { return detail::finite(state.energy.gibbs - slope * x); }
};

struct Support {
  Real slope, intercept, tolerance; // mu_B-mu_A, mu_A, numerical Gibbs tolerance
  std::vector<Contact> contacts;
};

class Section {
  Model phases_;
  std::vector<std::optional<detail::Curve>> curves_;
  Real t_, minimum_ = 1, maximum_ = 0, scale_;

public:
  Section(Model phases, Real t) : phases_(std::move(phases)), t_(t), scale_(0) {
    detail::temperature(t);
    if (phases_.empty() || phases_.size() > 64) throw std::invalid_argument("alloys: require 1 to 64 phases");
    auto measure = [&](Term c) {
      auto v = thermal(c, t);
      return detail::finite(std::abs(v.enthalpy) + std::abs(t * v.entropy));
    };
    for (const auto& phase : phases_) {
      if (auto* s = std::get_if<Solution>(&phase)) {
        curves_.emplace_back(std::in_place, *s, t);
        auto q = measure(s->a) + measure(s->b) + R * t;
        for (auto c : s->interaction)
          q += measure(c);
        scale_ = std::max(scale_, detail::finite(q));
        minimum_ = 0;
        maximum_ = 1;
      } else {
        const auto& line = std::get<Compound>(phase);
        detail::composition(line.x);
        curves_.emplace_back();
        scale_ = std::max(scale_, measure(line.value));
        minimum_ = std::min(minimum_, line.x);
        maximum_ = std::max(maximum_, line.x);
      }
    }
  }
  Real temperature() const { return t_; }
  Real minimum() const { return minimum_; }
  Real maximum() const { return maximum_; }
  Real scale() const { return scale_; }
  const Model& phases() const { return phases_; }
  Real tolerance(Real mu) const {
    return std::max(1e-9L, 512 * std::numeric_limits<Real>::epsilon() * std::max(scale_, std::abs(mu)));
  }
  Contact point(Index i, Real x) const { return {i, x, evaluate(phases_.at(i), t_, x)}; }
  // Include all local minima within one phase, including separate
  // branches of a solution with a miscibility gap.
  std::vector<Contact> candidates(Index i, Real mu) const {
    if (!std::isfinite(mu)) throw std::invalid_argument("alloys: expected finite tangent slope");
    const auto& curve = curves_.at(i);
    if (!curve) return {point(i, std::get<Compound>(phases_[i]).x)};
    std::vector<Contact> contacts;
    for (auto [a, b] : curve->convex)
      if (auto x = curve->stationary(a, b, mu)) {
        auto p = point(i, *x);
        p.trace_limit = *x == 0 || *x == 1;
        contacts.push_back(p);
      }
    if (contacts.empty()) throw std::domain_error("alloys: no resolved stationary branch");
    return contacts;
  }

  Support support(Real mu, std::optional<Index> only = {}) const {
    if (only && *only >= phases_.size()) throw std::out_of_range("alloys: unknown phase");
    Support out{mu, std::numeric_limits<Real>::infinity(), tolerance(mu), {}};
    for (Index i = 0; i < phases_.size(); ++i)
      if (!only || i == *only) {
        for (auto& point : candidates(i, mu)) {
          auto w = point.intercept(mu);
          out.intercept = std::min(out.intercept, w);
          out.contacts.push_back(point);
        }
      }
    std::erase_if(out.contacts, [&](const auto& p) { return p.intercept(mu) - out.intercept > out.tolerance; });
    std::sort(out.contacts.begin(), out.contacts.end(),
              [](const auto& a, const auto& b) { return a.x != b.x ? a.x < b.x : a.phase < b.phase; });
    return out;
  }
};
} // namespace chemistry::alloys
