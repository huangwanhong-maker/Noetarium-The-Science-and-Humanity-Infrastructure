// Pooling must use the population selected under both assignments.
// Its mass and mix are generally unknown, even with known target weights.
#pragma once

#include "selection.hpp"

namespace economics::principal {

struct Endpoint {
  double value;              // reported effect or contribution
  double fraction;           // target population fraction selected either way
  std::vector<double> local; // corresponding within-stratum fractions
};
struct Bounds {
  Endpoint lower, upper;
};

namespace detail {
struct Piece {
  Real width, slope;
};
using Curve = std::vector<Piece>;
struct Step {
  Real width, slope;
  std::size_t group;
};

struct Plan {
  Real base, constant;
  std::vector<Step> pieces;
};

// A group's sharp lower numerator is convex piecewise linear in its
// common mass. The upper is concave. Each marginal piece from a group
// can be taken only after the preceding pieces in that group.
template <class Build> Plan plan(const Study& study, bool maximum, Build build) {
  const auto& cells = study.cells();
  if (!(study.maximum_mass() > 0)) throw std::domain_error("principal: no positive common population");
  Real base = 0, constant = 0;
  std::vector<Step> pieces;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    const auto& g = cells[i];
    const auto terms = build(g, maximum);
    Real taken = 0;
    for (const auto& p : terms) {
      const auto w = std::min(p.width, std::max(0.L, g.high - taken));
      const auto fixed = std::min(w, std::max(0.L, g.low - taken));
      constant += g.weight * fixed * p.slope;
      if (w > fixed) pieces.push_back({g.weight * (w - fixed), p.slope, i});
      taken += w;
    }
    if (taken + tolerance < g.high) throw std::runtime_error("principal: insufficient mass for effect curve");
    base += g.weight * g.low;
  }
  // Stable order preserves the required within-group prefixes at ties.
  std::stable_sort(pieces.begin(), pieces.end(),
                   [&](const Step& a, const Step& b) { return maximum ? a.slope > b.slope : a.slope < b.slope; });
  return {base, constant, std::move(pieces)};
}

inline Endpoint witness(const Study& study, const Plan& plan, Real best, Real best_mass) {
  const auto& cells = study.cells();
  const auto& pieces = plan.pieces;
  std::vector<Real> local;
  for (const auto& g : cells)
    local.push_back(g.low);
  auto remaining = best_mass - plan.base;
  for (const auto& p : pieces) {
    if (remaining <= 0) break;
    const auto size = std::min(p.width, remaining);
    local[p.group] += size / cells[p.group].weight;
    remaining -= size;
  }
  Endpoint out{finite(best), finite(best_mass), {}};
  for (auto v : local)
    out.local.push_back(finite(v));
  return out;
}

template <class Build> Endpoint endpoint(const Study& study, bool maximum, Build build, bool conditional = true) {
  if (!conditional && !study.maximum_mass()) return {0, 0, std::vector<double>(study.cells().size())};
  const auto schedule = plan(study, maximum, build);
  const auto& [base, constant, pieces] = schedule;
  const auto lower = study.minimum_mass(), upper = study.maximum_mass();
  // For fixed total mass take globally cheapest (or most valuable)
  // marginal pieces first. The resulting linear-fractional objective is
  // monotone or flat between kinks, so visit only endpoints and kinks.
  Real best = 0, best_mass = 0;
  bool found = false;
  const auto consider = [&](Real numerator, Real denominator) {
    if (conditional && !(denominator > 0)) return;
    const auto ratio = conditional ? numerator / denominator : numerator;
    if (!found || (maximum ? ratio > best : ratio < best)) {
      found = true;
      best = ratio;
      best_mass = denominator;
    }
  };
  Real t = base, a = constant;
  if (t >= lower) consider(a, t);
  for (const auto& p : pieces) {
    if (t >= upper) break;
    const auto size = std::min(upper - t, p.width);
    if (t < lower && lower <= t + size) consider(a + (lower - t) * p.slope, lower);
    t += size;
    a += size * p.slope;
    if (t >= lower) consider(a, t);
  }
  if (!found && t + tolerance >= lower) consider(a, t);
  if (!found) throw std::runtime_error("principal: unable to resolve a positive common mass");
  return witness(study, schedule, best, best_mass);
}
template <class Build> Bounds optimize(const Study& study, Build build) {
  return {endpoint(study, false, build), endpoint(study, true, build)};
}
} // namespace detail
} // namespace economics::principal
