// Demographic rate and life-expectancy decomposition:
//   1. Kitagawa (1955, JASA 50:1168-1194) exact two-factor decomposition of crude rate differences
//      into Rate Effect + Composition Effect, with Simpson's-paradox detection.
//   2. Keyfitz (1977) life-table entropy H and Vaupel-Canudas-Romo (2003) lifespan disparity e^dagger,
//      satisfying the exact integration-by-parts identity e^dagger = -int S(x) ln S(x) dx = int f(x) e(x) dx
//      and exact elasticity delta e_0 / e_0 = -H * delta_mu / mu under proportional hazard shifts.
// Pure header-only C++20; zero I/O.

#pragma once

#include <demography/lifetable/lifetable.hpp>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace demography::decomposition {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("demography::decomposition: ") + what);
}
}  // namespace detail

struct KitagawaResult {
  double crude_rate_1 = 0.0;
  double crude_rate_2 = 0.0;
  double total_difference = 0.0;     // R2 - R1
  double rate_effect = 0.0;          // sum_i 0.5*(w1_i + w2_i) * (r2_i - r1_i)
  double composition_effect = 0.0;   // sum_i 0.5*(r1_i + r2_i) * (w2_i - w1_i)
  double identity_residual = 0.0;    // |total_difference - (rate_effect + composition_effect)|
  std::vector<double> age_rate_contrib;
  std::vector<double> age_comp_contrib;
  bool simpsons_paradox = false;     // true when every age has r2_i < r1_i yet R2 > R1 (or vice versa)
};

// Exact Kitagawa (1955) decomposition of crude rates R = sum_i w_i r_i.
// Weights need only be non-negative with positive sum; they are normalized to exact proportions internally.
inline KitagawaResult kitagawa_decompose(const std::vector<double>& weights_1,
                                         const std::vector<double>& rates_1,
                                         const std::vector<double>& weights_2,
                                         const std::vector<double>& rates_2) {
  const std::size_t n = weights_1.size();
  detail::require(n >= 1 && rates_1.size() == n && weights_2.size() == n && rates_2.size() == n,
                  "all four vectors must share the same non-zero length");
  double s1 = 0.0, s2 = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    detail::require(weights_1[i] >= 0.0 && weights_2[i] >= 0.0, "weights must be non-negative");
    s1 += weights_1[i];
    s2 += weights_2[i];
  }
  detail::require(s1 > 0.0 && s2 > 0.0, "weight sums must be strictly positive");

  KitagawaResult res;
  res.age_rate_contrib.resize(n);
  res.age_comp_contrib.resize(n);

  bool all_r2_lt_r1 = true;
  bool all_r2_gt_r1 = true;
  for (std::size_t i = 0; i < n; ++i) {
    const double w1 = weights_1[i] / s1;
    const double w2 = weights_2[i] / s2;
    const double r1 = rates_1[i];
    const double r2 = rates_2[i];
    res.crude_rate_1 += w1 * r1;
    res.crude_rate_2 += w2 * r2;
    const double rc = 0.5 * (w1 + w2) * (r2 - r1);
    const double cc = 0.5 * (r1 + r2) * (w2 - w1);
    res.age_rate_contrib[i] = rc;
    res.age_comp_contrib[i] = cc;
    res.rate_effect += rc;
    res.composition_effect += cc;
    if (!(r2 < r1)) all_r2_lt_r1 = false;
    if (!(r2 > r1)) all_r2_gt_r1 = false;
  }
  res.total_difference = res.crude_rate_2 - res.crude_rate_1;
  res.identity_residual = std::fabs(res.total_difference - (res.rate_effect + res.composition_effect));
  res.simpsons_paradox = (all_r2_lt_r1 && res.total_difference > 0.0) ||
                         (all_r2_gt_r1 && res.total_difference < 0.0);
  return res;
}

struct EntropyResult {
  double e0 = 0.0;            // life expectancy at birth
  double e_dagger = 0.0;      // lifespan disparity (average remaining life lost at death)
  double keyfitz_H = 0.0;     // Keyfitz life-table entropy H = e_dagger / e0
};

// Discrete Keyfitz entropy & Vaupel-Canudas-Romo lifespan disparity directly from a demography::lifetable::LifeTable.
// Exact for constant hazard (e_x = 1/m => e^dagger = 1/m = e_0 => H = 1 identically).
inline EntropyResult keyfitz_entropy(const demography::lifetable::LifeTable& lt) {
  const std::size_t k = lt.size();
  detail::require(k >= 2 && lt.radix > 0.0, "valid life table required");
  double lost_years = 0.0;
  for (std::size_t i = 0; i < k; ++i) {
    if (i + 1 < k) {
      // Mean remaining life expectancy at death inside [x_i, x_i + n_i)
      const double frac = (lt.n[i] > 0.0) ? (lt.a[i] / lt.n[i]) : 0.5;
      const double e_at_death = (1.0 - frac) * lt.e[i] + frac * lt.e[i + 1];
      lost_years += lt.d[i] * e_at_death;
    } else {
      // Open age interval: mean remaining life expectancy at death equals e_omega (exact for constant hazard)
      lost_years += lt.d[i] * lt.e[i];
    }
  }
  const double e0 = lt.e[0];
  const double e_dag = lost_years / lt.radix;
  return {e0, e_dag, (e0 > 0.0 ? e_dag / e0 : 0.0)};
}

// Continuous Keyfitz entropy via composite Simpson quadrature on any callable survival function S(x) in [0, 1].
template <typename SurvivalFn>
inline EntropyResult keyfitz_entropy_continuous(SurvivalFn&& S, double max_age = 150.0, int panels = 3000) {
  detail::require(max_age > 0.0 && panels >= 2, "positive max_age and panels >= 2");
  const int N = (panels % 2 == 0) ? panels : panels + 1;
  const double h = max_age / static_cast<double>(N);
  auto neg_s_ln_s = [](double s) {
    return (s > 1e-300 && s < 1.0) ? (-s * std::log(s)) : 0.0;
  };
  double sum_s = S(0.0) + S(max_age);
  double sum_h = neg_s_ln_s(S(0.0)) + neg_s_ln_s(S(max_age));
  for (int i = 1; i < N; ++i) {
    const double x = h * static_cast<double>(i);
    const double sv = S(x);
    const double w = (i % 2 == 0) ? 2.0 : 4.0;
    sum_s += w * sv;
    sum_h += w * neg_s_ln_s(sv);
  }
  const double e0 = (h / 3.0) * sum_s;
  const double e_dag = (h / 3.0) * sum_h;
  return {e0, e_dag, (e0 > 0.0 ? e_dag / e0 : 0.0)};
}

}  // namespace demography::decomposition
