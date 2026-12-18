// Annual dynamic regression with observed lagged growth, distributed
// climate lags and calendar-time HAC covariance. Units remain explicit.
#pragma once
#include "chronology.hpp"
#include <calx/linalg/qr.hpp>

namespace ecology::tree_rings {
struct Annual {
  Years years;
  std::vector<double> growth, climate;
};
struct Memory {
  Years training;
  std::vector<int> years_used;
  std::vector<double> coefficients; // intercept, AR(1), climate at lags 0,...,L
  calx::linalg::Matrix covariance;
  int bandwidth;
  double rmse, qr_ratio; // residual RMS and smallest/largest scaled R diagonal
};

namespace detail {
inline void validate(const Annual& a) {
  require(a.growth.size() == a.years.size() && a.climate.size() == a.growth.size(), "tree_rings: misaligned annual data");
  check_growth(a.growth);
  for (double v : a.climate)
    require(!std::isinf(v), "tree_rings: infinite driver");
}
inline bool available(const Annual& a, int i, int lag) {
  if (i < std::max(1, lag) || std::isnan(a.growth[i - 1])) return false;
  for (int j = 0; j <= lag; ++j)
    if (std::isnan(a.climate[i - j])) return false;
  return true;
}
inline double fitted(std::span<const double> c, const Annual& a, int i) {
  long double value = c[0] + static_cast<long double>(c[1]) * a.growth[i - 1];
  for (std::size_t j = 2; j < c.size(); ++j)
    value += static_cast<long double>(c[j]) * a.climate[i - (j - 2)];
  return checked(value);
}
inline int order(const Memory& m) {
  const auto k = m.coefficients.size();
  require(k >= 3 && k <= std::numeric_limits<int>::max(), "tree_rings: invalid model");
  for (double v : m.coefficients)
    require(std::isfinite(v), "tree_rings: infinite or missing coefficient");
  return static_cast<int>(k) - 3;
}
inline double delta_se(const calx::linalg::Matrix& covariance, std::span<const double> d) {
  long double var = 0, scale = 0;
  for (std::size_t i = 0; i < d.size(); ++i)
    for (std::size_t j = 0; j < d.size(); ++j) {
      const long double value = static_cast<long double>(d[i]) * d[j] * covariance(i, j);
      scale += std::abs(value);
      var += value;
    }
  require(var >= -1.e-12L * scale, "tree_rings: negative variance");
  return checked(std::sqrt(std::max(0.L, var)));
}
} // namespace detail

// All regressors, including lags, must be from the training window.
// Missing rows contribute no score but retain their full calendar distance.
inline Memory fit_memory(const Annual& a, Years training, int lags, int bandwidth) {
  using namespace calx::linalg;
  detail::validate(a);
  const int begin = detail::offset(a.years, training);
  const int n = static_cast<int>(training.size());
  detail::require(lags >= 0 && lags <= n - 4 && bandwidth >= 0 && bandwidth < n,
                  "tree_rings: invalid lag or HAC bandwidth");
  const int k = 3 + lags;
  const int first = std::max(1, lags);
  std::vector<int> years;
  std::vector<double> response;
  for (int t = first; t < n; ++t)
    if (!std::isnan(a.growth[begin + t]) && detail::available(a, begin + t, lags)) {
      years.push_back(training.first + t);
      response.push_back(a.growth[begin + t]);
    }
  const auto count = years.size();
  detail::require(count > static_cast<std::size_t>(k), "tree_rings: insufficient complete years");
  Rectangular X(count, k);
  std::vector<double> scale(k, 0);
  for (std::size_t row = 0; row < count; ++row) {
    const auto i = years[row] - a.years.first;
    X(row, 0) = 1;
    X(row, 1) = a.growth[i - 1];
    for (int j = 0; j <= lags; ++j)
      X(row, j + 2) = a.climate[i - j];
    for (int j = 0; j < k; ++j)
      scale[j] = std::max(scale[j], std::abs(X(row, j)));
  }
  for (int j = 0; j < k; ++j) {
    detail::require(scale[j] > 0, "tree_rings: zero predictor");
    for (std::size_t row = 0; row < count; ++row)
      X(row, j) /= scale[j];
  }
  // Avoid normal equations, including in the mapping of residuals to
  // coefficient influence. Reject near collinearity at a declared scale.
  const auto f = qr(std::move(X), true, 1.e-9);
  detail::require(f.rank == static_cast<std::size_t>(k), "tree_rings: growth or climate lags not resolved");
  auto beta = least_squares(f, response);
  for (int j = 0; j < k; ++j)
    beta[j] = detail::checked(beta[j] / scale[j]);
  const auto Q = thin_q(f);
  const auto R = r_factor(f);
  const auto inverse = upper_inverse(R);
  long double rss = 0;
  Rectangular score(n, k);
  for (std::size_t row = 0; row < count; ++row) {
    const auto t = years[row] - training.first;
    const long double e = static_cast<long double>(response[row]) - detail::fitted(beta, a, begin + t);
    rss += e * e;
    for (int j = 0; j < k; ++j) {
      const auto col = f.permutation[j];
      long double value = 0;
      for (int s = j; s < k; ++s)
        value += static_cast<long double>(inverse(j, s)) * Q(row, s);
      score(t, col) = detail::checked(e * value / scale[col]);
    }
  }
  // A Bartlett kernel is a Gram matrix of overlapping rectangular windows.
  // Include windows crossing the two boundaries with zero padding so each
  // diagonal has unit weight. H=0 gives uncorrected HC0.
  std::vector<long double> sum(k), meat(static_cast<std::size_t>(k) * k);
  for (std::int64_t t = 0; t < std::int64_t(n) + bandwidth; ++t) {
    for (int j = 0; j < k; ++j) {
      if (t < n) sum[j] += score(t, j);
      if (t > bandwidth) sum[j] -= score(t - bandwidth - 1, j);
    }
    for (int j = 0; j < k; ++j)
      for (int r = 0; r <= j; ++r)
        meat[static_cast<std::size_t>(j) * k + r] += sum[j] * sum[r];
  }
  Matrix cov(k);
  for (int j = 0; j < k; ++j)
    for (int r = 0; r <= j; ++r)
      cov(j, r) = cov(r, j) = detail::checked(meat[static_cast<std::size_t>(j) * k + r] / (bandwidth + 1));
  double lo = std::abs(R(0, 0)), hi = lo;
  for (int j = 1; j < k; ++j) {
    lo = std::min(lo, std::abs(R(j, j)));
    hi = std::max(hi, std::abs(R(j, j)));
  }
  return {training, std::move(years), std::move(beta), std::move(cov), bandwidth, detail::checked(std::sqrt(rss / count)),
          lo / hi};
}

struct Pulse {
  double direct, inherited, total, standard_error, cumulative, cumulative_error;
};
namespace detail {
inline std::vector<Pulse> propagate(const Memory& model, std::span<const double> change) {
  const auto lag = static_cast<std::size_t>(detail::order(model));
  const auto& c = model.coefficients;
  const auto& cov = model.covariance;
  const auto k = c.size();
  detail::require(cov.n == k && cov.a.size() == k * k, "tree_rings: invalid horizon or covariance");
  const auto ar = c[1];
  detail::require(std::abs(ar) < 1, "tree_rings: unstable memory model");
  std::vector<double> d(k), cum(k);
  std::vector<Pulse> out;
  double previous = 0, sum = 0;
  for (std::size_t h = 0; h < change.size(); ++h) {
    long double delta = 0;
    for (std::size_t j = 0; j <= std::min(h, lag); ++j)
      delta += static_cast<long double>(c[2 + j]) * change[h - j];
    const auto direct = detail::checked(delta);
    const auto inherited = ar * previous;
    const auto total = detail::checked(direct + inherited);
    sum = detail::checked(sum + total);
    for (auto& v : d)
      v *= ar;
    d[1] = detail::checked(d[1] + previous);
    for (std::size_t j = 0; j <= std::min(h, lag); ++j)
      d[2 + j] = detail::checked(d[2 + j] + change[h - j]);
    for (std::size_t j = 0; j < k; ++j)
      cum[j] = detail::checked(cum[j] + d[j]);
    out.push_back({direct, inherited, total, detail::delta_se(cov, d), sum, detail::delta_se(cov, cum)});
    previous = total;
  }
  return out;
}

} // namespace detail

// One unit change in the climate index, other climate years held fixed.
inline std::vector<Pulse> pulse(const Memory& model, int horizon) {
  detail::require(horizon >= 0, "tree_rings: negative pulse horizon");
  std::vector<double> change(static_cast<std::size_t>(horizon) + 1);
  change.front() = 1;
  return detail::propagate(model, change);
}

struct Scenario {
  double actual_driver_fit, reference_driver_fit, residual;
  Pulse difference; // actual climate minus reference climate
};

// Propagate both paths from the same observed initial growth. Never feed
// post-event outcomes into either prediction. The difference uses a single
// shared parameter vector and its joint covariance.
inline std::vector<Scenario> contrast(const Memory& model, const Annual& a, Years window,
                                      std::span<const double> reference) {
  detail::validate(a);
  const auto lag = detail::order(model);
  const int start = detail::offset(a.years, window);
  detail::require(window.first > model.training.last && reference.size() == window.size() &&
                      detail::available(a, start, lag),
                  "tree_rings: missing initial history, overlapping training or bad reference");
  std::vector<double> change;
  for (std::size_t j = 0; j < reference.size(); ++j) {
    detail::require(std::isfinite(reference[j]) && std::isfinite(a.climate[start + j]),
                    "tree_rings: incomplete climate scenario");
    change.push_back(detail::checked(a.climate[start + j] - reference[j]));
  }
  const auto delta = detail::propagate(model, change);
  std::vector<Scenario> out;
  double previous = a.growth[start - 1], previous_reference = previous;
  for (int j = 0; j < static_cast<int>(window.size()); ++j) {
    const int i = start + j;
    const auto& c = model.coefficients;
    long double p = c[0] + static_cast<long double>(c[1]) * previous;
    // Compute each level explicitly as well as the contrast. Neither
    // small levels nor small contrasts should depend on subtracting
    // two much larger projected values.
    long double q = c[0] + static_cast<long double>(c[1]) * previous_reference;
    for (int k = 0; k <= lag; ++k) {
      p += static_cast<long double>(c[2 + k]) * a.climate[i - k];
      q += static_cast<long double>(c[2 + k]) * (k > j ? a.climate[i - k] : reference[j - k]);
    }
    const auto predicted = detail::checked(p);
    const auto residual = std::isnan(a.growth[i]) ? missing : detail::checked(a.growth[i] - predicted);
    previous_reference = detail::checked(q);
    out.push_back({predicted, previous_reference, residual, delta[j]});
    previous = predicted;
  }
  return out;
}

struct Score {
  std::vector<int> years;
  std::vector<double> predicted;
  double rmse, mae, bias, persistence_rmse;
};
// Comparison with the previous observed growth value at exactly the same
// validation years. The score uses actual lagged observations, not recursion.
inline Score evaluate(const Memory& model, const Annual& a, Years validation) {
  detail::validate(a);
  const auto lag = detail::order(model);
  const auto start = detail::offset(a.years, validation);
  detail::require(validation.first > model.training.last, "tree_rings: overlap with training years");
  long double sse = 0, sae = 0, sum = 0, baseline = 0;
  Score out{};
  for (int t = 0; t < static_cast<int>(validation.size()); ++t) {
    const auto i = t + start;
    if (!detail::available(a, i, lag) || std::isnan(a.growth[i])) continue;
    const auto prediction = detail::fitted(model.coefficients, a, i);
    const long double residual = static_cast<long double>(prediction) - a.growth[i];
    const long double previous = static_cast<long double>(a.growth[i - 1]) - a.growth[i];
    out.predicted.push_back(prediction);
    out.years.push_back(validation.first + t);
    sse += residual * residual;
    sae += std::abs(residual);
    sum += residual;
    baseline += previous * previous;
  }
  auto n = out.years.size();
  detail::require(n > 0, "tree_rings: empty validation");
  out.rmse = detail::checked(std::sqrt(sse / n));
  out.mae = detail::checked(sae / n);
  out.bias = detail::checked(sum / n);
  out.persistence_rmse = detail::checked(std::sqrt(baseline / n));
  return out;
}
} // namespace ecology::tree_rings
