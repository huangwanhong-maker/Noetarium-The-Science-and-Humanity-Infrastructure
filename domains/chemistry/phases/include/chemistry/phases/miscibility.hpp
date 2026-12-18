// Binary stability as a convex-envelope problem. Locate convex branches
// by curvature, then solve for their common supporting tangents.
#pragma once

#include <chemistry/phases/activity.hpp>
#include <calx/solvers/roots.hpp>
#include <numbers>
#include <optional>
#include <vector>

namespace chemistry::phases::liquid {

struct BinaryPoint {
  double x;                        // mole fraction of component zero
  double mixing, slope, curvature; // g_mix/(RT), first and second composition derivatives
  std::array<double, 2> log_activity;
};

template <class Model> BinaryPoint binary(const Model& model, double T, double x) {
  static_assert(Model::count == 2);
  detail::require(x >= 0 && x <= 1, "liquid: composition outside [0,1]");
  auto s = evaluate(model, T, {x, 1 - x});
  constexpr double infinity = std::numeric_limits<double>::infinity();
  auto& h = s.derivatives;
  const double curvature =
      x == 0 || x == 1 ? infinity : detail::finite(1 / (x * (1 - x)) + h[0][0] - h[0][1] - h[1][0] + h[1][1]);
  const double a = x == 0 ? -infinity : std::log(x) + s.log_gamma[0];
  const double b = x == 1 ? -infinity : std::log1p(-x) + s.log_gamma[1];
  return {x, s.reduced_mixing, a - b, curvature, {a, b}};
}

struct Tie {
  BinaryPoint lean, rich;
  double slope;
  double mismatch; // maximum absolute difference between log activities
};
struct Split {
  Tie tie;
  double rich_fraction;
  double delta_gibbs; // J/mol, separated minus homogeneous
};
struct Response {
  double lean_per_K, rich_per_K, rich_fraction_per_K;
  double delta_enthalpy;      // J/mol of feed, separated minus homogeneous
  double delta_heat_capacity; // J/(mol K), includes re-equilibration
  double delta_gibbs_per_K;
};

struct Azeotrope {
  double x, pressure;
  bool single_liquid_stable;
};

namespace detail {
template <class F> double solve(const F& f, double a, double b) {
  const auto result = calx::solvers::brent(f, a, b, 2e-15);
  if (!result.converged) throw std::runtime_error("liquid: root did not converge");
  return result.x;
}

// Keep strict sign changes only. Consecutive zeros or a tangency do not
// delimit a finite concave interval. Include analytical endpoint signs.
template <class F> std::vector<double> changes(const F& f, std::size_t intervals) {
  std::vector<double> out;
  double left = 0;
  double previous = f(left);
  for (std::size_t i = 1; i <= intervals; ++i) {
    const double x = i == intervals
                         ? 1
                         : .5 * (1 - std::cos(std::numbers::pi * static_cast<double>(i) / static_cast<double>(intervals)));
    const double y = f(x);
    if (y == 0) continue;
    if (previous != 0 && std::signbit(previous) != std::signbit(y)) {
      // The solver needs finite endpoint residuals, even at an ideal divergence.
      auto bounded = [&](double v) {
        const double q = f(v);
        return q / std::hypot(1., q);
      };
      out.push_back(solve(bounded, left, x));
    }
    left = x;
    previous = y;
  }
  return out;
}
} // namespace detail

template <class Model> class Diagram {
  static_assert(Model::count == 2);
  Model model_;
  double temperature_;
  std::size_t intervals_;
  std::vector<double> spinodals_;
  std::vector<Tie> ties_;
  struct Branch {
    BinaryPoint low, high;
  };

  // Minimize g(x)-s*x restricted to one convex branch. The inverse
  // logit grid resolves steep gradients near the pure-component limits.
  BinaryPoint minimum(const Branch& b, double s) const {
    if (s <= b.low.slope) return b.low;
    if (s >= b.high.slope) return b.high;
    auto logit = [](double x) { return std::log(x) - std::log1p(-x); };
    auto fraction = [](double v) { return v > 0 ? 1 - 1 / (1 + std::exp(v)) : 1 / (1 + std::exp(-v)); };
    const double left = b.low.x == 0 ? -36 : logit(b.low.x);
    const double right = b.high.x == 1 ? 36 : logit(b.high.x);
    auto f = [&](double v) { return point(fraction(v)).slope - s; };
    if (f(left) >= 0) return b.low;
    if (f(right) <= 0) return b.high;
    return point(fraction(detail::solve(f, left, right)));
  }

  void construct() {
    // Multiply g'' by x(1-x) before root finding to remove the ideal poles.
    auto stability = [&](double x) { return x == 0 || x == 1 ? 1. : point(x).curvature * x * (1 - x); };
    spinodals_ = detail::changes(stability, intervals_);
    if (spinodals_.size() % 2) throw std::runtime_error("liquid: unresolved spinodal branches");
    std::vector<Branch> branches;
    for (std::size_t i = 0; i <= spinodals_.size(); i += 2) {
      Branch b{point(i ? spinodals_[i - 1] : 0), point(i == spinodals_.size() ? 1 : spinodals_[i])};
      if (!(b.low.slope < b.high.slope)) throw std::runtime_error("liquid: unresolved convex interval");
      branches.push_back(b);
    }
    for (std::size_t i = 0; i < branches.size(); ++i)
      for (std::size_t j = i + 1; j < branches.size(); ++j) {
        const auto& a = branches[i];
        const auto& b = branches[j];
        const double low = std::max(a.low.slope, b.low.slope), high = std::min(a.high.slope, b.high.slope);
        if (low >= high) continue;
        auto gap = [&](double s) {
          auto u = minimum(a, s), v = minimum(b, s);
          return v.mixing - u.mixing - s * (v.x - u.x);
        };
        // d gap / d slope = x_left - x_right < 0.
        if (gap(low) < 0 || gap(high) > 0) continue;
        const double slope = detail::solve(gap, low, high);
        auto u = minimum(a, slope), v = minimum(b, slope);
        // Equal chemical potentials by themselves include metastable pairs.
        // All branches must lie on or above this line.
        bool support = true;
        for (const auto& branch : branches) {
          auto q = minimum(branch, slope);
          if (q.mixing - u.mixing - slope * (q.x - u.x) < -1e-11) support = false;
        }
        if (!support) continue;
        const double mismatch =
            std::max(std::abs(u.log_activity[0] - v.log_activity[0]), std::abs(u.log_activity[1] - v.log_activity[1]));
        if (!(u.x > 0 && v.x < 1 && u.x < v.x && u.curvature > 0 && v.curvature > 0 && mismatch < 1e-8))
          throw std::runtime_error("liquid: unresolved or singular phase pair");
        if (!ties_.empty() && u.x <= ties_.back().rich.x)
          throw std::runtime_error("liquid: ambiguous overlapping tie lines");
        ties_.push_back({u, v, slope, mismatch});
      }
    // Every resolved strictly concave interval must be removed.
    for (std::size_t i = 0; i < spinodals_.size(); i += 2)
      if (std::none_of(ties_.begin(), ties_.end(),
                       [&](const Tie& t) { return t.lean.x < spinodals_[i] && t.rich.x > spinodals_[i + 1]; }))
        throw std::runtime_error("liquid: unresolved concave interval");
  }

public:
  // Refine intervals to check sensitivity. A subgrid loss of convexity
  // can escape detection. No certification for an arbitrary potential.
  Diagram(const Model& model, double T, std::size_t intervals = 512)
      : model_(model), temperature_(T), intervals_(intervals) {
    detail::require(intervals >= 8 && intervals <= 1000000, "liquid: resolution must lie in [8,1000000]");
    construct();
  }
  BinaryPoint point(double x) const { return binary(model_, temperature_, x); }
  const auto& spinodals() const { return spinodals_; }
  const auto& ties() const { return ties_; }

  std::optional<Split> separate(double x) const {
    const auto feed = point(x);
    for (const auto& t : ties_)
      if (t.lean.x < x && x < t.rich.x) {
        const double f = (x - t.lean.x) / (t.rich.x - t.lean.x);
        const double dg = std::lerp(t.lean.mixing, t.rich.mixing, f) - feed.mixing;
        if (dg > 1e-11) throw std::runtime_error("liquid: inconsistent convex envelope");
        return Split{t, f, detail::finite(R * temperature_ * std::min(0., dg))};
      }
    return std::nullopt;
  }

  // Implicit derivative along an isolated two-liquid branch at fixed
  // pressure and feed. Crossing a phase boundary changes the active set.
  std::optional<Response> temperature_response(double x) const {
    const auto state = separate(x);
    if (!state) return {};
    const auto& tie = state->tie;
    const double l = tie.lean.x, r = tie.rich.x, f = state->rich_fraction;
    const auto a = evaluate(model_, temperature_, {l, 1 - l});
    const auto b = evaluate(model_, temperature_, {r, 1 - r});
    const auto feed = evaluate(model_, temperature_, {x, 1 - x});
    const double factor = -1 / temperature_ / temperature_ / R;
    const double ds = factor * (b.enthalpy - a.enthalpy) / (r - l);
    const auto grad = [](const Properties<2>& p) { return p.partial_enthalpy[0] - p.partial_enthalpy[1]; };
    const double dl = detail::finite((ds - factor * grad(a)) / tie.lean.curvature);
    const double dr = detail::finite((ds - factor * grad(b)) / tie.rich.curvature);
    const double df = detail::finite(-std::lerp(dl, dr, f) / (r - l));
    const double dh = detail::finite(std::lerp(a.enthalpy, b.enthalpy, f) - feed.enthalpy);
    const double cp = std::lerp(a.heat_capacity + dl * grad(a), b.heat_capacity + dr * grad(b), f) +
                      df * (b.enthalpy - a.enthalpy) - feed.heat_capacity;
    return Response{dl, dr, df, dh, detail::finite(cp), detail::finite((state->delta_gibbs - dh) / temperature_)};
  }

  // Isolated interior sign changes of relative volatility minus one.
  // Flag mathematical crossings lying inside two-liquid regions.
  std::vector<Azeotrope> azeotropes(const std::array<double, 2>& saturation) const {
    for (double p : saturation)
      detail::require(p > 0 && std::isfinite(p), "liquid: require positive saturation pressures");
    const double ratio = std::log(saturation[0]) - std::log(saturation[1]);
    auto f = [&](double x) {
      auto s = evaluate(model_, temperature_, {x, 1 - x});
      return s.log_gamma[0] - s.log_gamma[1] + ratio;
    };
    std::vector<Azeotrope> out;
    for (double x : detail::changes(f, intervals_)) {
      const auto v = bubble(evaluate(model_, temperature_, {x, 1 - x}), saturation);
      if (std::abs(x - v.vapor[0]) > 1e-9) throw std::runtime_error("liquid: unresolved azeotrope");
      out.push_back({x, v.pressure, !separate(x)});
    }
    return out;
  }
};
} // namespace chemistry::phases::liquid
