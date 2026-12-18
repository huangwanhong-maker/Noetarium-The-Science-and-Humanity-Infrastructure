// Bias-reduced binomial event probabilities. Covariates exclude the intercept.
#pragma once

#include "risks.hpp"
#include <calx/linalg/qr.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace climate::event_risk {

using Vector = std::vector<double>;
using View = std::span<const double>;
struct Record {
  int year;
  Counts count;
  Vector predictors;
};
struct Options {
  bool recalibrate_intercept = false;
  std::size_t max_iterations = 200;
  double tolerance = 1e-9, rank_tolerance = 1e-10;
};
struct Scores {
  double brier, log_loss; // Mean per Bernoulli trial, including grouped rows.
  double deviance;        // Against a saturated model with one probability per row.
};

namespace detail {
using calx::linalg::Rectangular;
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::invalid_argument("event risk: nonfinite value");
  return x;
}
inline double sigmoid(double eta) {
  const double t = std::exp(-std::abs(eta));
  return eta >= 0 ? 1 / (1 + t) : t / (1 + t);
}
inline double softplus(double x) { return std::max(x, 0.) + std::log1p(std::exp(-std::abs(x))); }
inline double norm_inf(View x) {
  double result = 0;
  for (auto a : x)
    result = std::max(result, std::abs(finite(a)));
  return result;
}
inline void check(const Record& r, std::size_t p) {
  if (r.predictors.size() != p || !r.count.trials || r.count.events > r.count.trials)
    throw std::invalid_argument("event risk: invalid grouped observation");
  norm_inf(r.predictors);
}
inline double dot(const Rectangular& x, std::size_t row, View beta) {
  double y = 0;
  for (std::size_t j = 0; j < beta.size(); ++j)
    y += x(row, j) * beta[j];
  return finite(y);
}
struct State {
  double objective;
  Vector leverage, step;
  double gain;
};

// Firth adjusted score X^T[y-mp+h(1/2-p)] with grouped leverages.
// At a fixed leverage, the directions are ordinary logistic scoring steps
// on augmented totals m+h and successes y+h/2.
inline State state(const Rectangular& x, View y, View m, View beta, double tolerance) {
  const auto n = x.rows, p = x.cols;
  Rectangular weighted(n, p);
  Vector prob(n), v(n);
  double objective = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto eta = dot(x, i, beta);
    objective -= y[i] * softplus(-eta) + (m[i] - y[i]) * softplus(eta);
    prob[i] = sigmoid(eta);
    v[i] = prob[i] * sigmoid(-eta);
    const double root = std::sqrt(m[i] * v[i]);
    for (std::size_t j = 0; j < p; ++j)
      weighted(i, j) = x(i, j) * root;
  }
  const auto factor = calx::linalg::qr(std::move(weighted), true, tolerance);
  if (factor.rank != p) throw std::domain_error("event risk: rank-deficient information");
  for (std::size_t j = 0; j < p; ++j)
    objective += std::log(std::abs(factor.factors(j, j)));
  const auto q = calx::linalg::thin_q(factor, p);
  Vector h(n), rhs(n), score(p);
  Rectangular augmented(n, p);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < p; ++j)
      h[i] += q(i, j) * q(i, j);
    const double residual = y[i] - m[i] * prob[i] + h[i] * (.5 - prob[i]);
    const double root = std::sqrt((m[i] + h[i]) * v[i]);
    if (!(root > 0)) throw std::domain_error("event risk: unresolved working weights");
    rhs[i] = residual / root;
    for (std::size_t j = 0; j < p; ++j) {
      score[j] += residual * x(i, j);
      augmented(i, j) = root * x(i, j);
    }
  }
  const auto a = calx::linalg::qr(std::move(augmented), true, tolerance);
  if (a.rank != p) throw std::domain_error("event risk: unusable scoring direction");
  auto step = calx::linalg::least_squares(a, rhs);
  const auto gain = std::inner_product(score.begin(), score.end(), step.begin(), 0.);
  return {finite(objective), std::move(h), std::move(step), finite(gain)};
}

// Monotone root of total predicted minus observed events at fixed slopes.
inline double calibration(const Rectangular& x, View y, View m, View beta) {
  const double events = std::accumulate(y.begin(), y.end(), 0.);
  const double total = std::accumulate(m.begin(), m.end(), 0.);
  if (!(events > 0 && events < total)) throw std::domain_error("event risk: no finite calibrated intercept");
  const double target = std::log(events) - std::log(total - events);
  Vector eta(x.rows);
  for (std::size_t i = 0; i < x.rows; ++i)
    eta[i] = dot(x, i, beta);
  const auto [least, greatest] = std::minmax_element(eta.begin(), eta.end());
  double lower = target - *greatest, upper = target - *least;
  for (int k = 0; k < 80; ++k) {
    const double offset = std::midpoint(lower, upper);
    long double sum = 0;
    for (std::size_t i = 0; i < x.rows; ++i)
      sum += m[i] * sigmoid(eta[i] + offset);
    if (sum < events)
      lower = offset;
    else
      upper = offset;
  }
  return std::midpoint(lower, upper);
}
} // namespace detail

struct Model {
  Vector coefficients;       // Intercept first, then original predictor units.
  Vector variance_inflation; // Trial-weighted design VIF per predictor.
  Vector leverage;           // Diagonal of the Fisher hat matrix at the Firth optimum.
  std::size_t iterations;
  double intercept_shift;
  bool single_outcome;
  // Internal standardized coordinates are also available for auditing support.
  Vector center, scale, standardized;
  calx::linalg::Rectangular design;

  Vector coordinates(View x) const {
    if (x.size() != center.size() || x.size() != scale.size())
      throw std::invalid_argument("event risk: incorrect covariate count");
    Vector z(x.size());
    for (std::size_t j = 0; j < x.size(); ++j)
      z[j] = detail::finite((x[j] - center[j]) / scale[j]);
    return z;
  }
  double linear_predictor(View x) const {
    const auto z = coordinates(x);
    if (standardized.size() != z.size() + 1) throw std::invalid_argument("event risk: inconsistent model");
    return detail::finite(std::inner_product(z.begin(), z.end(), standardized.begin() + 1, standardized[0]));
  }
  double probability(View x) const { return detail::sigmoid(linear_predictor(x)); }
};

inline Scores score(const Model& model, std::span<const Record> sample) {
  if (sample.empty()) throw std::invalid_argument("event risk: missing evaluation data");
  long double count = 0, loss = 0, brier = 0, saturated = 0;
  for (const auto& row : sample) {
    detail::check(row, model.center.size());
    const auto eta = model.linear_predictor(row.predictors);
    const double p = detail::sigmoid(eta), q = detail::sigmoid(-eta);
    const double n = row.count.trials, y = row.count.events, f = n - y;
    count += n;
    loss += y * detail::softplus(-eta) + f * detail::softplus(eta);
    brier += y * q * q + f * p * p;
    if (y) saturated -= y * std::log(y / n);
    if (f) saturated -= f * std::log(f / n);
  }
  return {double(brier / count), detail::finite(double(loss / count)),
          std::max(0., detail::finite(double(2 * (loss - saturated))))};
}

inline Model fit(std::span<const Record> records, Options options = {}, View weights = {}) {
  using namespace detail;
  const auto n = records.size();
  if (!n || (!weights.empty() && weights.size() != n) || !options.max_iterations ||
      !(options.tolerance > 0 && options.tolerance < 1 && options.rank_tolerance > 0 && options.rank_tolerance < 1))
    throw std::invalid_argument("event risk: invalid input or solver controls");
  const auto d = records.front().predictors.size(), p = d + 1;
  if (n < p || n > Vector().max_size() / p)
    throw std::invalid_argument("event risk: insufficient rows or invalid dimensions");
  Vector center(d), scale(d), m(n), y(n);
  bool yes = false, no = false;
  long double total = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto& row = records[i];
    check(row, d);
    const auto w = weights.empty() ? 1 : finite(weights[i]);
    if (!(w > 0)) throw std::invalid_argument("event risk: positive case weights required");
    m[i] = finite(w * row.count.trials);
    y[i] = finite(w * row.count.events);
    total += m[i];
    yes |= row.count.events > 0;
    no |= row.count.events < row.count.trials;
    for (std::size_t j = 0; j < d; ++j)
      center[j] += double((m[i] / total) * (row.predictors[j] - center[j]));
  }
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < d; ++j)
      scale[j] = std::hypot(scale[j], double(std::sqrt(m[i] / total) * (records[i].predictors[j] - center[j])));
  for (auto v : scale)
    if (!(v > 0 && std::isfinite(v))) throw std::domain_error("event risk: constant or unresolved predictor");
  Rectangular design(n, p), base(n, p);
  for (std::size_t i = 0; i < n; ++i) {
    design(i, 0) = 1;
    for (std::size_t j = 0; j < d; ++j)
      design(i, j + 1) = finite((records[i].predictors[j] - center[j]) / scale[j]);
    for (std::size_t j = 0; j < p; ++j)
      base(i, j) = design(i, j) * double(std::sqrt(m[i] / total));
  }
  const auto rank = calx::linalg::qr(std::move(base), true, options.rank_tolerance);
  if (rank.rank != p) throw std::domain_error("event risk: collinear predictors");
  const auto inverse = calx::linalg::normal_inverse(rank);
  Vector vif(d);
  for (std::size_t j = 0; j < d; ++j)
    vif[j] = finite(inverse(j + 1, j + 1));

  Vector beta(p), trial(p);
  auto current = state(design, y, m, beta, options.rank_tolerance);
  std::size_t iterations = 0;
  while (norm_inf(current.step) > options.tolerance * (1 + norm_inf(beta))) {
    if (iterations >= options.max_iterations) throw std::runtime_error("event risk: iteration limit");
    ++iterations;
    bool accepted = false;
    for (double alpha = 1.; alpha >= 1e-10; alpha *= .5) {
      for (std::size_t j = 0; j < p; ++j)
        trial[j] = beta[j] + alpha * current.step[j];
      try {
        auto next = state(design, y, m, trial, options.rank_tolerance);
        const double slack = 64 * std::numeric_limits<double>::epsilon() * (1 + std::abs(current.objective));
        if (next.objective + slack >= current.objective + 1e-4 * alpha * current.gain) {
          beta = trial;
          current = std::move(next);
          accepted = true;
          break;
        }
      } catch (const std::domain_error&) {
        // Reject a direction that temporarily loses numerical rank.
      }
    }
    if (!accepted) throw std::runtime_error("event risk: failed line search");
  }
  const double shift = options.recalibrate_intercept ? calibration(design, y, m, beta) : 0.;
  beta[0] += shift;
  Vector original = beta;
  for (std::size_t j = 0; j < d; ++j) {
    original[j + 1] = finite(beta[j + 1] / scale[j]);
    original[0] -= center[j] * original[j + 1];
  }
  finite(original[0]);
  return {std::move(original),
          std::move(vif),
          std::move(current.leverage),
          iterations,
          shift,
          !yes || !no,
          std::move(center),
          std::move(scale),
          std::move(beta),
          std::move(design)};
}

} // namespace climate::event_risk
