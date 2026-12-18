// One common adoption date, balanced histories, untreated controls throughout.
// Synthetic difference-in-differences (Arkhangelsky et al., AER 2021).
#pragma once

#include "balance.hpp"
#include <optional>
#include <utility>

namespace economics::synthetic {

struct Panel {
  Rows controls, treated; // one row per unit, chronological
  std::size_t pre = 0;    // number of untreated periods for all units
};

struct Settings {
  // zeta in outcome units. Omit for the reference noise-based rule.
  std::optional<double> unit_zeta, time_zeta;
  Solver solver{};
};
struct Estimate {
  Series treated, synthetic, gap; // raw means, donor-weighted means, differences at every date
  Series counterfactual, effects; // post only, with pre-gap adjustment when applicable
  double baseline = 0, estimate = 0, pre_rms = 0;
};
struct Sdid {
  Balance unit, time;
  Estimate effect;
  double unit_zeta = 0, time_zeta = 0;
};

namespace detail {
inline std::size_t validate(const Panel& p) {
  require(!p.controls.empty() && !p.treated.empty(), "need control and treated units");
  const auto t = p.controls.front().size();
  require(p.pre > 0 && p.pre < t, "need pre and post periods");
  for (const auto& y : p.controls)
    check_values(y, t);
  for (const auto& y : p.treated)
    check_values(y, t);
  return t;
}
inline Series mean_rows(const Rows& a) {
  Series values(a.front().size());
  for (std::size_t t = 0; t < values.size(); ++t) {
    long double s = 0;
    for (const auto& y : a)
      s += y[t];
    values[t] = number(s / a.size());
  }
  return values;
}
inline Rows before(const Rows& a, std::size_t pre) {
  Rows out;
  for (const auto& row : a)
    out.emplace_back(row.begin(), row.begin() + pre);
  return out;
}
inline void weights(std::span<const double> w, std::size_t n, bool signed_ok = false) {
  check_values(w, n);
  if (!signed_ok)
    for (double x : w)
      require(x >= 0, "negative simplex weight");
  require(std::abs(std::accumulate(w.begin(), w.end(), 0.L) - 1) <= 1e-9, "weights must sum to one");
}
// For ridge augmentation a signed donor vector is allowed. Empty lambda
// means no baseline correction. Caller has checked the panel dimensions.
inline Estimate evaluate(const Panel& p, std::span<const double> omega, std::span<const double> lambda,
                         bool signed_ok = false) {
  weights(omega, p.controls.size(), signed_ok);
  Estimate out;
  out.treated = mean_rows(p.treated);
  const auto total = out.treated.size();
  for (std::size_t t = 0; t < total; ++t) {
    long double y = 0;
    for (std::size_t i = 0; i < omega.size(); ++i)
      y += static_cast<long double>(omega[i]) * p.controls[i][t];
    out.synthetic.push_back(number(y));
    out.gap.push_back(number(out.treated[t] - y));
  }
  if (!lambda.empty()) {
    weights(lambda, p.pre);
    out.baseline = dot(lambda, std::span(out.gap).first(p.pre));
  }
  Series residual;
  for (std::size_t t = 0; t < p.pre; ++t)
    residual.push_back(number(out.gap[t] - out.baseline));
  out.pre_rms = rms(residual);
  for (std::size_t t = p.pre; t < total; ++t) {
    out.counterfactual.push_back(number(out.synthetic[t] + out.baseline));
    out.effects.push_back(number(out.gap[t] - out.baseline));
  }
  out.estimate = mean(out.effects);
  return out;
}
} // namespace detail

// Fixed donor and pre-period weights also cover ordinary DID with uniform
// weights and weighted comparison designs chosen outside this sample.
inline Estimate contrast(const Panel& panel, std::span<const double> donors, std::span<const double> times) {
  detail::validate(panel);
  detail::require(!times.empty(), "time weights required");
  return detail::evaluate(panel, donors, times);
}
inline Estimate did(const Panel& p) {
  detail::validate(p);
  return detail::evaluate(p, Series(p.controls.size(), 1. / p.controls.size()), Series(p.pre, 1. / p.pre));
}

// Sample SD across pooled first differences of untreated pre-period outcomes.
inline double noise_level(const Panel& p) {
  detail::validate(p);
  std::size_t n = 0;
  long double mu = 0, m2 = 0;
  for (const auto& row : p.controls)
    for (std::size_t t = 1; t < p.pre; ++t) {
      const auto difference = static_cast<long double>(row[t]) - row[t - 1];
      const auto delta = difference - mu;
      mu += delta / ++n;
      m2 += delta * (difference - mu);
    }
  detail::require(n > 1, "supply both zeta scales when fewer than two pre differences are available");
  return detail::number(std::sqrt(m2 / (n - 1)));
}

inline Sdid fit(const Panel& p, Settings settings = {}) {
  const auto total = detail::validate(p);
  const auto n = p.controls.size(), post = total - p.pre;
  const double sigma = settings.unit_zeta && settings.time_zeta ? 0 : noise_level(p);
  Sdid out;
  out.unit_zeta = settings.unit_zeta.value_or(sigma * std::pow(static_cast<double>(p.treated.size()) * post, .25));
  out.time_zeta = settings.time_zeta.value_or(1e-6 * sigma);
  auto target = detail::mean_rows(p.treated);
  target.resize(p.pre);
  out.unit = balance(detail::before(p.controls, p.pre), target, out.unit_zeta, true, settings.solver);
  Rows pre_time(p.pre, Series(n));
  Series post_mean(n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t t = 0; t < p.pre; ++t)
      pre_time[t][i] = p.controls[i][t];
    post_mean[i] = detail::mean(std::span(p.controls[i]).subspan(p.pre));
  }
  out.time = balance(pre_time, post_mean, out.time_zeta, true, settings.solver);
  out.effect = detail::evaluate(p, out.unit.weights, out.time.weights);
  return out;
}

// Truncate before the policy and designate the last h pre periods as a
// sham exposure. Relearn both weight vectors and noise scale from this panel.
inline Sdid backtest(const Panel& p, std::size_t h, Settings settings = {}) {
  detail::validate(p);
  detail::require(h > 0 && h < p.pre, "invalid held-out horizon");
  return fit({detail::before(p.controls, p.pre), detail::before(p.treated, p.pre), p.pre - h}, settings);
}
} // namespace economics::synthetic
