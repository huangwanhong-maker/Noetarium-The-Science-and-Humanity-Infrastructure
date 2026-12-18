// Online square-root regression for a conditional response. The last
// predictor is the coefficient of interest, all earlier ones are nuisance.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace klimax::warnings {
using Real = long double;
using Row = std::vector<Real>;

namespace detail {
inline void require(bool ok, const char* msg) {
  if (!ok) throw std::invalid_argument(msg);
}
inline Real checked(Real x) {
  if (!std::isfinite(x)) throw std::overflow_error("warnings: rescale the regression");
  return x;
}
inline Real square(Real x) { return checked(x * x); }

class Root {
  size_t n_;
  Row r_;
  size_t at(size_t i, size_t j) const { return i * (n_ + 1) + j; }

public:
  explicit Root(size_t predictors) : n_(predictors) {
    require(n_ && n_ < Row().max_size() && n_ + 1 <= Row().max_size() / (n_ + 1), "warnings: invalid predictor count");
    r_.resize((n_ + 1) * (n_ + 1));
  }
  size_t size() const { return n_; }
  Real operator()(size_t i, size_t j) const { return r_[at(i, j)]; }
  void discount(Real weight) {
    const Real scale = std::sqrt(weight);
    for (auto& v : r_)
      v *= scale;
  }
  void add(std::span<const Real> x, Real y) {
    require(x.size() == n_ && std::isfinite(y), "warnings: shape or response");
    Row a(x.begin(), x.end());
    for (auto v : a)
      require(std::isfinite(v), "warnings: nonfinite predictor");
    a.push_back(y);
    for (size_t i = 0; i <= n_; ++i) {
      if (a[i] == 0) continue;
      const Real old = r_[at(i, i)], d = checked(std::hypot(old, a[i]));
      const Real c = old / d, s = a[i] / d;
      r_[at(i, i)] = d;
      for (size_t j = i + 1; j <= n_; ++j) {
        const Real b = r_[at(i, j)];
        r_[at(i, j)] = checked(c * b + s * a[j]);
        a[j] = checked(-s * b + c * a[j]);
      }
    }
  }
  // x = R' w, so the predicted response is w' z. The last column
  // of the triangular summary holds z and the residual norm.
  std::pair<Real, Real> predict(std::span<const Real> x) const {
    require(x.size() == n_, "warnings: predictive design");
    Row w(x.begin(), x.end());
    Real mu = 0, leverage = 0;
    for (size_t i = 0; i < n_; ++i) {
      require(std::isfinite(x[i]), "warnings: nonfinite predictor");
      if ((*this)(i, i) == 0) throw std::runtime_error("warnings: singular predictive fit");
      for (size_t j = 0; j < i; ++j)
        w[i] -= (*this)(j, i) * w[j];
      w[i] = checked(w[i] / (*this)(i, i));
      mu += w[i] * (*this)(i, n_);
      leverage += square(w[i]);
    }
    return {checked(mu), checked(leverage)};
  }
};
} // namespace detail

struct Interval {
  Real low = -std::numeric_limits<Real>::infinity(), high = std::numeric_limits<Real>::infinity();
  bool empty() const { return low > high; }
  bool contains(Real value) const { return low <= value && value <= high; }
  Interval intersect(Interval b) const { return {std::max(low, b.low), std::min(high, b.high)}; }
};

// With an unknown constant conditional standard deviation bounded below
// by floor, optimize the likelihood over variance and nuisance slopes.
class Regression {
  detail::Root root_;
  Real floor_;
  size_t n_ = 0;
  static Real log_tau() { return std::log(2 * std::numbers::pi_v<Real>); }
  Real log_density(Real rss) const {
    if (!n_) return 0;
    const Real v = std::max(floor_ * floor_, rss / n_);
    return detail::checked(-.5L * (n_ * (log_tau() + std::log(v)) + rss / v));
  }

public:
  Regression(size_t predictors, Real sigma_floor) : root_(predictors), floor_(sigma_floor) {
    detail::require(floor_ > 0 && std::isfinite(floor_ * floor_) && floor_ * floor_ > 0,
                    "warnings: positive representable standard deviation floor");
  }
  void append(std::span<const Real> x, Real y) {
    auto next = root_;
    next.add(x, y);
    root_ = std::move(next);
    ++n_;
  }
  size_t count() const { return n_; }
  size_t predictors() const { return root_.size(); }
  bool full_rank() const {
    for (size_t i = 0; i < root_.size(); ++i)
      if (root_(i, i) == 0) return false;
    return true;
  }
  std::optional<Real> estimate() const {
    const size_t p = root_.size();
    if (!full_rank()) return std::nullopt;
    return detail::checked(root_(p - 1, p) / root_(p - 1, p - 1));
  }
  Real rss() const { return detail::square(root_(root_.size(), root_.size())); }

  // Before all directions are observed, relax the null to a perfect
  // fit at the variance floor. The upper bound remains conservative.
  Real maximum(Interval band = {}) const {
    detail::require(band.low <= band.high && band.low < std::numeric_limits<Real>::infinity() &&
                        band.high > -std::numeric_limits<Real>::infinity(),
                    "warnings: invalid slope limits");
    auto b = estimate();
    if (!b) return log_density(0);
    const size_t p = root_.size();
    const Real extra = root_(p - 1, p - 1) * (*b - std::clamp(*b, band.low, band.high));
    return log_density(detail::checked(rss() + detail::square(extra)));
  }

  // Invert the profile, retaining the boundary for conservative intervals.
  Interval compatible(Real minimum_log_likelihood) const {
    detail::require(std::isfinite(minimum_log_likelihood), "warnings: invalid likelihood cutoff");
    const auto b = estimate();
    if (!b) return {};
    if (minimum_log_likelihood > maximum()) return {1, 0};
    const Real v = floor_ * floor_;
    const Real bound = log_density(n_ * v);
    const Real cap = minimum_log_likelihood >= bound ? 2 * v * (log_density(0) - minimum_log_likelihood)
                                                     : n_ * std::exp(-2 * minimum_log_likelihood / n_ - log_tau() - 1);
    if (!std::isfinite(cap)) return {};
    const size_t p = root_.size();
    const Real radius = std::sqrt(std::max(0.L, cap - rss())) / root_(p - 1, p - 1);
    return {*b - radius, *b + radius};
  }
};

// A normalized conditional density, fitted to prior observations only.
struct Student {
  Real mean, scale, degrees;
  Real log_density(Real y) const {
    detail::require(std::isfinite(mean) && std::isfinite(scale) && scale > 0 && std::isfinite(degrees) && degrees > 0 &&
                        std::isfinite(y),
                    "warnings: invalid Student density");
    const Real half = degrees / 2;
    return detail::checked(std::lgamma(half + .5L) - std::lgamma(half) -
                           .5L * (std::log(degrees) + std::log(std::numbers::pi_v<Real>)) - std::log(scale) -
                           (half + .5L) * std::log1p(detail::square((y - mean) / scale) / degrees));
  }
};

struct Prior {
  Row center;               // prior coefficient mean
  Row precision;            // diagonal prior precision in units of inverse residual variance
  Real shape = 2, rate = 1; // gamma law on precision
  Real retention = 1;       // weight carried by an observation one sample later
};

class Predictor {
  detail::Root data_;
  Prior prior_;
  Real mass_ = 0;

public:
  explicit Predictor(Prior prior) : data_(prior.center.size()), prior_(std::move(prior)) {
    const auto& p = prior_;
    detail::require(p.center.size() == p.precision.size() && p.shape > 0 && std::isfinite(p.shape) && p.rate > 0 &&
                        std::isfinite(p.rate) && p.retention > 0 && p.retention <= 1,
                    "warnings: invalid precision prior");
    for (size_t i = 0; i < p.center.size(); ++i)
      detail::require(std::isfinite(p.center[i]) && p.precision[i] > 0 && std::isfinite(p.precision[i]),
                      "warnings: invalid coefficient prior");
  }
  size_t predictors() const { return data_.size(); }
  Real effective_mass() const { return mass_; }
  Student forecast(std::span<const Real> x) const {
    auto fit = data_;
    const size_t p = data_.size();
    Row row(p);
    // Keep the ridge undiminished even when forgetting old data.
    for (size_t i = 0; i < p; ++i) {
      row[i] = std::sqrt(prior_.precision[i]);
      fit.add(row, row[i] * prior_.center[i]);
      row[i] = 0;
    }
    const auto [mu, h] = fit.predict(x);
    const Real shape = prior_.shape + mass_ / 2;
    const Real rate = prior_.rate + detail::square(fit(p, p)) / 2;
    const Real scale = detail::checked(std::sqrt((1 + h) * (rate / shape)));
    if (!(scale > 0)) throw std::underflow_error("warnings: unresolved forecast scale");
    return {mu, scale, 2 * shape};
  }
  void append(std::span<const Real> x, Real y) {
    auto next = data_;
    next.discount(prior_.retention);
    next.add(x, y);
    data_ = std::move(next);
    mass_ = mass_ * prior_.retention + 1;
  }
};
} // namespace klimax::warnings
