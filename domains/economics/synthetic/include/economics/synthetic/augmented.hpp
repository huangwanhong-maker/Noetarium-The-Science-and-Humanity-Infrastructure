// Ridge augmentation of a simplex synthetic control (Ben-Michael, Feller
// and Rothstein, JASA 2021). Donor centering leaves an unpenalized intercept.
#pragma once
#include "sdid.hpp"

namespace economics::synthetic {

struct Augmentation {
  Balance anchor;
  Estimate original, corrected;
  Series weights;
  double ridge = 0, negative_mass = 0, squared_norm = 0, correction_norm = 0;
};

namespace detail {
struct Design {
  Balance anchor;
  Rows centered; // donor rows, pre periods only, columns centered over donors
  Series error;
};
inline Design design(const Panel& p, double anchor_zeta, Solver solver) {
  auto target = mean_rows(p.treated);
  target.resize(p.pre);
  auto x = before(p.controls, p.pre);
  auto base = balance(x, target, anchor_zeta, false, solver);
  const auto center = mean_rows(x);
  for (std::size_t t = 0; t < p.pre; ++t) {
    long double e = target[t];
    for (std::size_t i = 0; i < x.size(); ++i) {
      e -= static_cast<long double>(x[i][t]) * base.weights[i];
      x[i][t] = number(x[i][t] - center[t]);
    }
    target[t] = number(e);
  }
  return {std::move(base), std::move(x), std::move(target)};
}

// Compute X(X'X+lambda I)^-1 error in the smaller of the time and donor
// spaces. The two forms are equal by the push-through identity.
inline Series adjust(const Design& design, double ridge) {
  require(ridge > 0 && std::isfinite(ridge), "ridge penalty must be finite and strictly positive");
  const auto n = design.centered.size(), t = design.error.size(), m = std::min(n, t);
  require(m <= Series{}.max_size() / m, "ridge system too large");
  const bool donor_space = n <= t;
  Rows rows(m, Series(std::max(n, t)));
  double scale = std::sqrt(ridge);
  for (const auto& a : design.centered)
    for (double v : a)
      scale = std::max(scale, std::abs(v));
  const double penalty = (ridge / scale) / scale;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < t; ++j)
      rows[donor_space ? i : j][donor_space ? j : i] = design.centered[i][j] / scale;
  Series error = design.error;
  for (double& v : error)
    v = number(v / scale);
  calx::linalg::Matrix system(m);
  Series rhs(m);
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j <= i; ++j)
      system(i, j) = system(j, i) = dot(rows[i], rows[j]);
    system(i, i) += penalty;
    rhs[i] = donor_space ? dot(rows[i], error) : error[i];
  }
  const auto sol = calx::linalg::cholesky_solve(calx::linalg::cholesky(system), rhs);
  Series delta(n);
  if (donor_space)
    delta = sol;
  else {
    for (std::size_t i = 0; i < n; ++i) {
      long double value = 0;
      for (std::size_t j = 0; j < t; ++j)
        value += static_cast<long double>(rows[j][i]) * sol[j];
      delta[i] = number(value);
    }
  }
  const double drift = mean(delta);
  for (double& d : delta)
    d = number(d - drift);
  return delta;
}
inline Augmentation augmented_fit(const Panel& p, const Design& d, double ridge) {
  Augmentation out;
  out.ridge = ridge;
  out.anchor = d.anchor;
  out.original = evaluate(p, d.anchor.weights, {});
  const auto delta = adjust(d, ridge);
  for (std::size_t j = 0; j < delta.size(); ++j) {
    double w = number(d.anchor.weights[j] + delta[j]);
    out.weights.push_back(w);
    out.negative_mass += std::max(0., -w);
  }
  out.squared_norm = dot(out.weights, out.weights);
  out.correction_norm = std::sqrt(dot(delta, delta));
  out.corrected = evaluate(p, out.weights, {}, true);
  return out;
}
} // namespace detail

inline Augmentation augment(const Panel& panel, double ridge, double anchor_zeta = 0, Solver solver = {}) {
  detail::validate(panel);
  return detail::augmented_fit(panel, detail::design(panel, anchor_zeta, solver), ridge);
}

struct RollingFit {
  Series penalties, rms;
  Rows errors; // penalty x held-out date in chronological order
  std::size_t selected = 0;
  Augmentation model;
};

// Rolling one-step forecasts before adoption. The first window uses
// dates [0, initial). Refit the anchor for each subsequent forecast.
inline RollingFit tune(const Panel& p, std::span<const double> penalties, std::size_t initial, double anchor_zeta = 0,
                       Solver solver = {}) {
  detail::validate(p);
  detail::require(initial > 0 && initial < p.pre && !penalties.empty(), "no pre-policy forecasts or penalties");
  RollingFit out;
  out.penalties.assign(penalties.begin(), penalties.end());
  out.errors.resize(penalties.size());
  for (std::size_t t = initial; t < p.pre; ++t) {
    const Panel fold{detail::before(p.controls, t + 1), detail::before(p.treated, t + 1), t};
    const auto d = detail::design(fold, anchor_zeta, solver);
    for (std::size_t j = 0; j < penalties.size(); ++j)
      out.errors[j].push_back(detail::augmented_fit(fold, d, penalties[j]).corrected.estimate);
  }
  for (std::size_t j = 0; j < penalties.size(); ++j) {
    out.rms.push_back(detail::rms(out.errors[j]));
    const auto best = out.selected;
    if (out.rms[j] < out.rms[best] || (out.rms[j] == out.rms[best] && penalties[j] > penalties[best])) out.selected = j;
  }
  out.model = augment(p, penalties[out.selected], anchor_zeta, solver);
  return out;
}
} // namespace economics::synthetic
