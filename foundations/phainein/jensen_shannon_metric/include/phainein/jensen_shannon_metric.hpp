#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace phainein::jensen_shannon_metric {

struct JsMetricParams {
  double regime_shift_lam{0.80};
};

struct JsMetricResult {
  double regime_shift_lam{0.0};
  double js_nats{0.0};
  double js_bits{0.0};
  double js_distance_nats{0.0};
  double js_distance_bits{0.0};
  double tv_distance{0.0};
  double pinsker_lower_nats{0.0};
  double lin_upper_nats{0.0};
  double symmetry_err{0.0};
  double entropy_identity_err{0.0};
  double triangle_slack{0.0};
  bool sandwich_holds{false};
  std::array<double, 9> lam_sweep{};
  std::array<double, 9> djs_sweep{};
  std::array<double, 9> tv_sweep{};
  bool certified{false};
};

inline double shannon_H_nats(const std::array<double, 4>& p) noexcept {
  double h = 0.0;
  for (double x : p) {
    if (x > 1e-15) h -= x * std::log(x);
  }
  return h;
}

inline double kl_nats(const std::array<double, 4>& p, const std::array<double, 4>& q) noexcept {
  double s = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    if (p[i] > 1e-15) s += p[i] * std::log(p[i] / q[i]);
  }
  return s;
}

inline double js_div_nats(const std::array<double, 4>& p, const std::array<double, 4>& q) noexcept {
  std::array<double, 4> m{};
  for (std::size_t i = 0; i < 4; ++i) m[i] = 0.5 * (p[i] + q[i]);
  return 0.5 * kl_nats(p, m) + 0.5 * kl_nats(q, m);
}

inline double tv_dist(const std::array<double, 4>& p, const std::array<double, 4>& q) noexcept {
  double s = 0.0;
  for (std::size_t i = 0; i < 4; ++i) s += std::abs(p[i] - q[i]);
  return 0.5 * s;
}

inline JsMetricResult analyze_js_metric(const JsMetricParams& params) noexcept {
  constexpr double kLn2 = 0.69314718055994530941723212145818;
  JsMetricResult res{};
  const double lam = std::clamp(params.regime_shift_lam, 0.0, 1.0);
  res.regime_shift_lam = lam;

  const std::array<double, 4> P = {0.50, 0.25, 0.15, 0.10};
  const std::array<double, 4> Q1 = {0.10, 0.15, 0.25, 0.50};
  const std::array<double, 4> R = {0.25, 0.25, 0.25, 0.25};

  std::array<double, 4> Q{};
  std::array<double, 4> M{};
  for (std::size_t i = 0; i < 4; ++i) {
    Q[i] = (1.0 - lam) * P[i] + lam * Q1[i];
    M[i] = 0.5 * (P[i] + Q[i]);
  }

  const double js_pq = js_div_nats(P, Q);
  const double js_qp = js_div_nats(Q, P);
  const double js_ent = shannon_H_nats(M) - 0.5 * (shannon_H_nats(P) + shannon_H_nats(Q));

  res.js_nats = js_pq;
  res.js_bits = js_pq / kLn2;
  res.js_distance_nats = std::sqrt(std::max(0.0, js_pq));
  res.js_distance_bits = std::sqrt(std::max(0.0, res.js_bits));
  res.tv_distance = tv_dist(P, Q);
  res.pinsker_lower_nats = 0.5 * res.tv_distance * res.tv_distance;
  res.lin_upper_nats = res.tv_distance * kLn2;
  res.symmetry_err = std::abs(js_pq - js_qp);
  res.entropy_identity_err = std::abs(js_pq - js_ent);

  const double d_pr = std::sqrt(std::max(0.0, js_div_nats(P, R)));
  const double d_rq = std::sqrt(std::max(0.0, js_div_nats(R, Q)));
  res.triangle_slack = (d_pr + d_rq) - res.js_distance_nats;
  res.sandwich_holds = (res.js_nats + 1e-13 >= res.pinsker_lower_nats) &&
                       (res.js_nats <= res.lin_upper_nats + 1e-13) &&
                       (res.js_bits <= 1.0 + 1e-13);

  for (std::size_t i = 0; i < 9; ++i) {
    const double li = static_cast<double>(i) / 8.0;
    std::array<double, 4> Qi{};
    for (std::size_t j = 0; j < 4; ++j) Qi[j] = (1.0 - li) * P[j] + li * Q1[j];
    res.lam_sweep[i] = li;
    res.djs_sweep[i] = std::sqrt(std::max(0.0, js_div_nats(P, Qi) / kLn2));
    res.tv_sweep[i] = tv_dist(P, Qi);
  }

  res.certified = (res.symmetry_err < 1e-13 && res.entropy_identity_err < 1e-13 &&
                   res.triangle_slack >= -1e-13 && res.sandwich_holds);
  return res;
}

}  // namespace phainein::jensen_shannon_metric
