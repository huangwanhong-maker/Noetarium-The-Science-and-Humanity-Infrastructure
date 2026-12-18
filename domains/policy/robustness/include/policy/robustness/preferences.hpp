// Robust ordinal comparisons with piecewise-linear monotone value functions.
#pragma once
#include <policy/robustness/weights.hpp>

namespace policy::robustness {

// Knots go from least to most desirable in the criterion's own units.
// Each segment contributes one non-negative unknown utility increment.
class Scales {
public:
  explicit Scales(Alternatives anchors) : knots(std::move(anchors)) {
    detail::require(!knots.empty(), "policy: need at least one criterion");
    offsets.push_back(0);
    for (const auto& axis : knots) {
      detail::check(axis, axis.size());
      detail::require(axis.size() > 1, "policy: criterion needs two endpoints");
      const bool increasing = axis.back() > axis.front();
      for (std::size_t k = 1; k < axis.size(); ++k) {
        detail::require(increasing ? axis[k] > axis[k - 1] : axis[k] < axis[k - 1],
                        "policy: anchors must be strictly monotone");
        detail::require(std::isfinite(axis[k] - axis[k - 1]), "policy: criterion range overflow");
      }
      offsets.push_back(offsets.back() + axis.size() - 1);
    }
  }
  std::size_t dimensions() const { return offsets.back(); }
  std::size_t criteria() const { return knots.size(); }

  Values encode(std::span<const double> raw) const {
    detail::check(raw, criteria());
    Values values;
    values.reserve(dimensions());
    for (std::size_t i = 0; i < criteria(); ++i) {
      const auto& a = knots[i];
      const double v = raw[i];
      detail::require(v >= std::min(a.back(), a.front()) && v <= std::max(a.back(), a.front()),
                      "policy: value outside declared anchors");
      for (std::size_t k = 1; k < a.size(); ++k) {
        const auto l = a[k - 1], r = a[k];
        if (r > l ? v <= l : v >= l)
          values.push_back(0);
        else if (r > l ? v >= r : v <= r)
          values.push_back(1);
        else
          values.push_back((v - l) / (r - l));
      }
    }
    return values;
  }
  Alternatives encode(const Alternatives& raw) const {
    Alternatives result;
    for (const auto& row : raw)
      result.push_back(encode(row));
    return result;
  }
  // Total weight of moving a criterion from its worst to its best level.
  Bound swing(std::size_t criterion, double minimum, double maximum) const {
    detail::require(criterion < criteria() && minimum >= 0 && minimum <= maximum && maximum <= 1,
                    "policy: invalid swing bounds");
    Values row(dimensions());
    std::fill(row.begin() + offsets[criterion], row.begin() + offsets[criterion + 1], 1.);
    return {std::move(row), minimum, maximum};
  }
  Bound prefer(std::span<const double> first, std::span<const double> second, double margin = 0) const {
    detail::require(margin >= 0 && margin <= 1, "policy: invalid preference margin");
    return {detail::difference(encode(first), encode(second)), margin, infinity};
  }

private:
  Alternatives knots;
  std::vector<std::size_t> offsets;
};

struct Appraisal {
  Range value;
  double max_regret;
  std::size_t competitor;
  Values regret_weights;
  std::optional<Values> best_weights; // simultaneous comparisons with every option
  bool necessarily_best;
};
struct Ranking {
  std::vector<Appraisal> options;
  std::vector<std::vector<Range>> margins; // [i][j] bounds on U(i) - U(j)
  std::vector<std::size_t> minimax_regret;
};

// A common vector of weights applies to all alternatives. Each alternative
// has an already oriented, additive value vector, typically from Scales.
inline Ranking compare(const Weights& weights, const Alternatives& utilities, double tolerance = 1e-9) {
  detail::require(!utilities.empty() && tolerance >= 0 && std::isfinite(tolerance), "policy: invalid comparison");
  for (const auto& u : utilities)
    detail::check(u, weights.dimension);
  const detail::Program lp(weights);
  Ranking ranking;
  double best = infinity;
  for (std::size_t i = 0; i < utilities.size(); ++i) {
    auto value = detail::range(lp, utilities[i]);
    Appraisal result{value, 0, i, value.lower.weights, std::nullopt, true};
    auto joint = lp;
    auto& margins = ranking.margins.emplace_back();
    for (std::size_t j = 0; j < utilities.size(); ++j) {
      auto diff = detail::difference(utilities[i], utilities[j]);
      auto gap = detail::range(lp, diff);
      if (-gap.lower.value > result.max_regret) {
        result.max_regret = -gap.lower.value;
        result.competitor = j;
        result.regret_weights = gap.lower.weights;
      }
      margins.push_back(std::move(gap));
      if (j != i) {
        for (auto& v : diff)
          v = -v;
        diff.resize(lp.columns);
        joint.at_most(std::move(diff), tolerance);
      }
    }
    result.necessarily_best = result.max_regret <= tolerance;
    if (auto solution = joint.solve(utilities[i], true)) {
      solution->resize(weights.dimension);
      result.best_weights = std::move(*solution);
    }
    best = std::min(best, result.max_regret);
    ranking.options.push_back(std::move(result));
  }
  for (std::size_t i = 0; i < utilities.size(); ++i)
    if (ranking.options[i].max_regret <= best + tolerance) ranking.minimax_regret.push_back(i);
  return ranking;
}
} // namespace policy::robustness
