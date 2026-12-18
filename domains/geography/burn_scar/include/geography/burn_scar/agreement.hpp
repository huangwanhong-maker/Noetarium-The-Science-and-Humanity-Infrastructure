// Area-weighted agreement with an external binary map, preserving the
// full interval of scores at masked or seasonally ambiguous locations.
#pragma once
#include <geography/burn_scar/episode.hpp>

namespace geography::burn_scar {
struct Footprint {
  Range score;
  bool positive;
  double area = 1;
};
struct Agreement {
  double positive_area, negative_area;
  Range sensitivity, specificity, auc;
};
namespace detail {
inline void validate(const Footprint& x) {
  check(x.score);
  require(x.area > 0 && std::isfinite(x.area), "invalid support area");
}
// Weighted Mann-Whitney interpretation. Half credit on ties.
inline double auc(std::span<const Footprint> cells, bool favorable, long double positive, long double negative) {
  std::vector<std::pair<double, double>> background;
  for (auto& x : cells)
    if (!x.positive) background.emplace_back(favorable ? x.score.low : x.score.high, x.area);
  std::sort(background.begin(), background.end());
  std::vector<long double> prefix(background.size() + 1);
  for (std::size_t i = 0; i < background.size(); ++i)
    prefix[i + 1] = prefix[i] + background[i].second;
  long double answer = 0;
  for (auto& x : cells)
    if (x.positive) {
      double v = favorable ? x.score.high : x.score.low;
      auto lo = std::lower_bound(background.begin(), background.end(), v, [](auto x, double y) { return x.first < y; });
      auto hi = std::upper_bound(background.begin(), background.end(), v, [](double y, auto x) { return y < x.first; });
      auto weight = std::midpoint(prefix[lo - background.begin()], prefix[hi - background.begin()]);
      answer += (x.area / positive) * (weight / negative);
    }
  return double(answer);
}
} // namespace detail

// Exact extrema over the Cartesian product of supplied score bounds.
// Agreement with a reference product cannot establish field accuracy.
inline Agreement agreement(std::span<const Footprint> cells, double threshold) {
  detail::require(std::isfinite(threshold), "invalid cut");
  long double p = 0, n = 0, pmin = 0, pmax = 0, nmin = 0, nmax = 0;
  for (auto& x : cells) {
    detail::validate(x);
    if (x.positive) {
      p += x.area;
      if (x.score.low >= threshold) pmin += x.area;
      if (x.score.high >= threshold) pmax += x.area;
    } else {
      n += x.area;
      if (x.score.high < threshold) nmin += x.area;
      if (x.score.low < threshold) nmax += x.area;
    }
  }
  detail::require(p > 0 && n > 0 && p <= std::numeric_limits<double>::max() && n <= std::numeric_limits<double>::max(),
                  "both reference classes need positive finite area");
  return {double(p),
          double(n),
          {double(pmin / p), double(pmax / p)},
          {double(nmin / n), double(nmax / n)},
          {detail::auc(cells, false, p, n), detail::auc(cells, true, p, n)}};
}

struct Selection {
  double threshold;
  double balanced_accuracy;
};
// Optimize a fixed alarm policy: flag only on lower-bound evidence.
// Equal class weights, area weighting within class. Larger threshold
// breaks equal-performance ties. Use a separate site for evaluation.
inline Selection select(std::span<const Footprint> calibration, std::span<const double> candidates) {
  detail::require(!candidates.empty(), "no candidate thresholds");
  Selection best{0, -1};
  for (double t : candidates) {
    auto a = agreement(calibration, t);
    auto accuracy = std::midpoint(a.sensitivity.low, a.specificity.high);
    if (accuracy > best.balanced_accuracy || (accuracy == best.balanced_accuracy && t > best.threshold))
      best = {t, accuracy};
  }
  return best;
}
} // namespace geography::burn_scar
