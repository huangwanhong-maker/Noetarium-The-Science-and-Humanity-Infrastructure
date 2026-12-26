#pragma once

#include <phainein/jensen_shannon_metric.hpp>

namespace economics::distributional_js_regime_distance {

struct RegimeDistanceParams {
  double regime_shift_lam{0.80};
};

struct RegimeDistanceReport {
  phainein::jensen_shannon_metric::JsMetricResult js;
  double metric_distance_bits{0.0};
  double tv_divergence{0.0};
  bool regime_metric_certified{false};
};

inline RegimeDistanceReport analyze_regime_distance(const RegimeDistanceParams& p) noexcept {
  RegimeDistanceReport rep{};
  phainein::jensen_shannon_metric::JsMetricParams jp{};
  jp.regime_shift_lam = p.regime_shift_lam;

  rep.js = phainein::jensen_shannon_metric::analyze_js_metric(jp);
  rep.metric_distance_bits = rep.js.js_distance_bits;
  rep.tv_divergence = rep.js.tv_distance;
  rep.regime_metric_certified = rep.js.certified;
  return rep;
}

}  // namespace economics::distributional_js_regime_distance
