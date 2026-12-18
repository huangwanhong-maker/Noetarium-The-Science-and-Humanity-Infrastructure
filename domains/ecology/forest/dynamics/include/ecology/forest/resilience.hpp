// Compare two schedules under matched climate, entry and disturbance paths.
// Forcing weights are supplied by the caller. Time is observed only at the
// specified period endpoints. No independence across successive years is assumed.
#pragma once
#include "stand.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace ecology::forest::dynamics {

using Schedule = std::vector<std::optional<Thinning>>; // empty means no cuts
struct Path {
  double weight;
  std::vector<Period> periods; // thinning comes exclusively from schedules
};
struct Outcome {
  Stock final;
  double released = 0, burned = 0, manufactured = 0;
  std::optional<double> first_below, first_return; // time since opening, endpoint observations
};
struct Comparison {
  double probability;
  Outcome reference, candidate;
  double change() const { return candidate.final.total() - reference.final.total(); }
};
struct Vulnerability {
  double breach = 0, return_observed = 0, below_at_end = 0; // unconditional probability masses
  double mean_final_live = 0, mean_final_onsite = 0, mean_final_products = 0, mean_released = 0;
};
struct RiskComparison {
  Vulnerability reference, candidate;
  std::vector<Comparison> paths;
  double mean_change = 0, lower_tail_change = 0; // kg C/ha, includes products
};

namespace detail {
inline Outcome simulate(const Model& model, Stand state, const Path& path, const Schedule& schedule, double floor) {
  if (!schedule.empty() && schedule.size() != path.periods.size())
    throw std::invalid_argument("schedule must be empty or match period count");
  Outcome out;
  double years = 0;
  for (std::size_t j = 0; j < path.periods.size(); ++j) {
    auto step = path.periods[j];
    if (step.thin) throw std::invalid_argument("put all thinning in policy schedules");
    if (!schedule.empty()) step.thin = schedule[j];
    auto r = advance(model, state, step);
    years = finite(years + step.years);
    out.final = r.closing;
    out.released = finite(out.released + r.flux.released());
    out.burned = finite(out.burned + r.flux.wildfire);
    out.manufactured = finite(out.manufactured + r.flux.manufactured);
    if (r.closing.live() < floor) {
      if (!out.first_below) out.first_below = years;
    } else if (out.first_below && !out.first_return)
      out.first_return = years;
    state = std::move(r.end);
  }
  return out;
}
inline void add(Vulnerability& summary, const Outcome& outcome, double p, double floor) {
  if (outcome.first_below) summary.breach += p;
  if (outcome.first_return) summary.return_observed += p;
  if (outcome.final.live() < floor) summary.below_at_end += p;
  summary.mean_final_live += p * outcome.final.live();
  summary.mean_final_onsite += p * outcome.final.onsite();
  summary.mean_final_products += p * outcome.final.pools.products();
  summary.mean_released += p * outcome.released;
}
} // namespace detail

inline RiskComparison compare_schedules(const Model& model, const Stand& stand, std::span<const Path> paths,
                                        const Schedule& reference, const Schedule& candidate, double live_floor,
                                        double tail_mass) {
  detail::nonnegative(live_floor);
  detail::positive(tail_mass);
  detail::fraction(tail_mass);
  if (paths.empty() || paths.front().periods.empty()) throw std::invalid_argument("empty forcing ensemble");
  double total = 0;
  const auto& first = paths.front().periods;
  for (const auto& path : paths) {
    detail::positive(path.weight);
    total = detail::finite(total + path.weight);
    if (path.periods.size() != first.size()) throw std::invalid_argument("paths must share observation dates");
    for (std::size_t i = 0; i < first.size(); ++i)
      if (path.periods[i].years != first[i].years) throw std::invalid_argument("paths must share observation dates");
  }
  RiskComparison out;
  std::vector<std::pair<double, double>> gains;
  for (const auto& path : paths) {
    double p = path.weight / total;
    out.paths.push_back({p, detail::simulate(model, stand, path, reference, live_floor),
                         detail::simulate(model, stand, path, candidate, live_floor)});
    const auto& x = out.paths.back();
    detail::add(out.reference, x.reference, p, live_floor);
    detail::add(out.candidate, x.candidate, p, live_floor);
    out.mean_change += p * x.change();
    gains.emplace_back(x.change(), p);
  }
  // Exact lower-tail conditional mean for a weighted discrete law. Include
  // only the necessary mass at the boundary atom.
  std::sort(gains.begin(), gains.end());
  double remaining = tail_mass;
  for (const auto& [x, p] : gains) {
    const double used = std::min(remaining, p);
    out.lower_tail_change += (used / tail_mass) * x;
    remaining -= used;
    if (remaining <= 0) break;
  }
  return out;
}
} // namespace ecology::forest::dynamics
