// Separable Keplerian fitting. For fixed shapes the velocities are
// linear in two coefficients per orbit, offsets and a common trend.
#pragma once

#include <astronomy/radial_velocity/activity.hpp>
#include <calx/linalg/qr.hpp>
#include <optional>

namespace astronomy::radial_velocity {

struct Fit {
  std::vector<Orbit> orbits;
  // Offsets in channel order, optional trend, then
  // (K cos omega, -K sin omega) for each orbit.
  Vector coefficients, fitted, whitened_residual;
  la::Matrix covariance; // conditional on shapes and covariance parameters
  double chi2, log_likelihood;
  Index dof; // residual dimension conditional on shapes
};

struct Prediction {
  Vector mean;
  la::Matrix covariance;  // noisy future data including linear fit uncertainty
  double chi2, log_score; // joint score on supplied target values
};

struct NormalPrior {
  Vector mean, sd;
};
struct Marginal {
  double log_evidence;
  Vector mean;
  la::Matrix covariance;
  std::optional<Prediction> forecast;
};

namespace detail {
inline double norm2(std::span<const double> a) {
  double sum = 0;
  for (auto x : a)
    sum += x * x;
  return finite(sum);
}
inline double likelihood(double chi2, Index n, double logdet) { return finite(-.5 * (chi2 + n * std::log(tau) + logdet)); }

struct Factor {
  Vector scales;
  la::Qr qr;
};

inline std::optional<Factor> factor_design(la::Rectangular a, double tolerance, std::optional<Index> paired = {}) {
  Vector scales(a.cols);
  for (Index k = 0; k < a.cols; ++k) {
    double sum = 0;
    for (Index i = 0; i < a.rows; ++i)
      sum = std::hypot(sum, a(i, k));
    if (!(finite(sum) > 0)) return {};
    scales[k] = sum;
    for (Index i = 0; i < a.rows; ++i)
      a(i, k) /= sum;
  }
  // A sine column at integer/half-integer phases can be roundoff
  // relative to its cosine even if it scales to a nominal unit norm.
  if (paired)
    for (Index k = *paired; k + 1 < scales.size(); k += 2) {
      auto a = scales[k], b = scales[k + 1];
      if (std::min(a, b) <= tolerance * std::max(a, b)) return {};
    }
  auto q = la::qr(std::move(a), true, tolerance);
  if (q.rank != scales.size()) return {};
  return Factor{std::move(scales), std::move(q)};
}

inline Vector features(const Model& model, const Datum& d, std::span<const Shape> shapes) {
  auto p = model.channels.size() + (model.trend ? 1 : 0);
  Vector row(p + 2 * shapes.size());
  row[d.channel] = 1;
  if (!model.channels[d.channel].velocity) return row;
  double dt = finite(d.time - model.epoch);
  if (model.trend) row[p - 1] = dt;
  for (auto z : shapes) {
    auto b = basis(z, dt, d.exposure);
    row[p++] = b.cosine;
    row[p++] = b.sine;
  }
  return row;
}
} // namespace detail

class Series {
  std::vector<Datum> rows_;
  Model model_;
  detail::Whitening noise_;
  Vector y_;
  Index nuisance_;

public:
  explicit Series(std::vector<Datum> rows, Model model = {})
      : rows_(std::move(rows)), model_(std::move(model)), noise_(rows_, model_), y_(rows_.size()),
        nuisance_(model_.channels.size() + (model_.trend ? 1 : 0)) {
    detail::require(rows_.size() > nuisance_, "radial velocity: insufficient data");
    std::vector<bool> used(model_.channels.size());
    for (Index i = 0; i < rows_.size(); ++i) {
      y_[i] = rows_[i].value;
      used[rows_[i].channel] = true;
    }
    detail::require(std::all_of(used.begin(), used.end(), [](bool x) { return x; }),
                    "radial velocity: channel without data");
    noise_.whiten(y_);
  }

  const Model& model() const { return model_; }
  std::span<const Datum> rows() const { return rows_; }
  const Vector& whitened_values() const { return y_; }
  void whiten(Vector& v) const { noise_.whiten(v); }
  Index nuisance() const { return nuisance_; }

  void check_capacity(Index orbit_count) const {
    detail::require(orbit_count <= (rows_.size() - 1 - nuisance_) / 2,
                    "radial velocity: insufficient residual dimensions for these orbits");
  }

  std::pair<Vector, Vector> columns(Shape p) const {
    detail::validate(p);
    Vector a(rows_.size()), b(rows_.size());
    for (Index i = 0; i < rows_.size(); ++i) {
      const auto& d = rows_[i];
      if (!model_.channels[d.channel].velocity) continue;
      auto v = basis(p, d.time - model_.epoch, d.exposure);
      a[i] = v.cosine;
      b[i] = v.sine;
    }
    noise_.whiten(a);
    noise_.whiten(b);
    return {std::move(a), std::move(b)};
  }

  la::Rectangular design(std::span<const Shape> shapes) const {
    check_capacity(shapes.size());
    auto n = rows_.size(), p = nuisance_ + 2 * shapes.size();
    detail::checked_size(n, p);
    la::Rectangular a(n, p);
    for (Index i = 0; i < n; ++i) {
      auto row = detail::features(model_, rows_[i], shapes);
      for (Index k = 0; k < p; ++k)
        a(i, k) = row[k];
    }
    Vector v(n);
    for (Index k = 0; k < p; ++k) {
      for (Index i = 0; i < n; ++i)
        v[i] = a(i, k);
      noise_.whiten(v);
      for (Index i = 0; i < n; ++i)
        a(i, k) = v[i];
    }
    return a;
  }

  std::optional<detail::Factor> factor(std::span<const Shape> shapes) const {
    return detail::factor_design(design(shapes), model_.rank_tolerance, nuisance_);
  }

  Fit fit(std::span<const Shape> shapes = {}) const {
    auto f = factor(shapes);
    if (!f) throw std::domain_error("radial velocity: rank-deficient model");
    auto coeff = la::least_squares(f->qr, y_);
    auto cov = la::normal_inverse(f->qr);
    for (Index i = 0; i < coeff.size(); ++i) {
      coeff[i] = detail::finite(coeff[i] / f->scales[i]);
      for (Index j = 0; j < coeff.size(); ++j)
        cov(i, j) = detail::finite(cov(i, j) / f->scales[i] / f->scales[j]);
    }
    std::vector<Orbit> orbits;
    for (Index k = 0; k < shapes.size(); ++k) {
      auto a = coeff[nuisance_ + 2 * k], b = coeff[nuisance_ + 2 * k + 1];
      orbits.push_back({shapes[k], detail::finite(std::hypot(a, b)), (a == 0 && b == 0) ? 0 : std::atan2(-b, a)});
    }
    Vector fitted(rows_.size()), resid(rows_.size());
    for (Index i = 0; i < rows_.size(); ++i) {
      auto x = detail::features(model_, rows_[i], shapes);
      fitted[i] = detail::finite(std::inner_product(x.begin(), x.end(), coeff.begin(), 0.));
      resid[i] = rows_[i].value - fitted[i];
    }
    noise_.whiten(resid);
    auto chi2 = detail::norm2(resid);
    auto dof = rows_.size() - coeff.size();
    return {std::move(orbits),
            std::move(coeff),
            std::move(fitted),
            std::move(resid),
            std::move(cov),
            chi2,
            detail::likelihood(chi2, rows_.size(), noise_.logdet()),
            dof};
  }

  // Universal kriging with fixed orbital shapes and a flat prior on
  // the linear coefficients. Values affect the scores, never the forecasts.
  Prediction predict(std::span<const Shape> shapes, std::span<const Datum> targets) const {
    auto f = fit(shapes);
    return forecast(shapes, targets, design(shapes), f.coefficients, f.covariance, f.whitened_residual);
  }

  // Independent proper Normal priors on the linear coefficients. QR on
  // [W X diag(sd); I] gives both a stable posterior and the determinant
  // correction to the integrated Gaussian likelihood.
  Marginal marginal(std::span<const Shape> shapes, const NormalPrior& prior, std::span<const Datum> targets = {}) const {
    auto w = design(shapes);
    auto n = w.rows, p = w.cols;
    detail::require(prior.mean.size() == p && prior.sd.size() == p, "radial velocity: prior dimension mismatch");
    for (Index j = 0; j < p; ++j)
      detail::require(prior.sd[j] > 0 && std::isfinite(prior.sd[j]) && std::isfinite(prior.mean[j]),
                      "radial velocity: invalid coefficient prior");
    detail::require(n <= std::numeric_limits<Index>::max() - p, "radial velocity: augmented dimension overflow");
    detail::checked_size(n + p, p);
    la::Rectangular aug(n + p, p);
    Vector rhs(n + p);
    for (Index i = 0; i < n; ++i) {
      rhs[i] = y_[i];
      for (Index j = 0; j < p; ++j) {
        aug(i, j) = detail::finite(w(i, j) * prior.sd[j]);
        rhs[i] = detail::finite(rhs[i] - w(i, j) * prior.mean[j]);
      }
    }
    for (Index j = 0; j < p; ++j)
      aug(n + j, j) = 1;
    auto f = detail::factor_design(std::move(aug), model_.rank_tolerance);
    if (!f) throw std::domain_error("radial velocity: prior too ill-conditioned");
    auto z = la::least_squares(f->qr, rhs);
    auto cov = la::normal_inverse(f->qr);
    auto rotated = la::apply_qt(f->qr, rhs);
    auto chi = detail::norm2(std::span<const double>(rotated).subspan(p));
    auto ld = noise_.logdet();
    for (Index j = 0; j < p; ++j) {
      ld += 2 * (std::log(f->scales[j]) + std::log(std::abs(f->qr.factors(j, j))));
      z[j] = detail::finite(prior.mean[j] + (prior.sd[j] / f->scales[j]) * z[j]);
      for (Index k = 0; k < p; ++k)
        cov(j, k) = detail::finite(cov(j, k) * (prior.sd[j] / f->scales[j]) * (prior.sd[k] / f->scales[k]));
    }
    Marginal result{detail::likelihood(chi, n, ld), std::move(z), std::move(cov), {}};
    if (!targets.empty()) {
      auto residual = y_;
      for (Index i = 0; i < n; ++i)
        for (Index j = 0; j < p; ++j)
          residual[i] = detail::finite(residual[i] - w(i, j) * result.mean[j]);
      result.forecast = forecast(shapes, targets, w, result.mean, result.covariance, residual);
    }
    return result;
  }

private:
  Prediction forecast(std::span<const Shape> shapes, std::span<const Datum> targets, const la::Rectangular& w,
                      const Vector& coefficients, const la::Matrix& covariance, const Vector& residual) const {
    auto m = targets.size();
    detail::checked_size(m, m);
    detail::checked_size(m, rows_.size());
    std::vector<Vector> cross, delta;
    Vector mean(m);
    for (Index i = 0; i < m; ++i) {
      auto a = targets[i];
      detail::validate(a, model_);
      Vector v;
      for (const auto& b : rows_)
        v.push_back(detail::latent(model_.activity, model_.channels[a.channel], model_.channels[b.channel],
                                   detail::finite(a.time - b.time)));
      noise_.whiten(v);
      auto d = detail::features(model_, a, shapes);
      mean[i] = detail::finite(std::inner_product(d.begin(), d.end(), coefficients.begin(), 0.) +
                               std::inner_product(v.begin(), v.end(), residual.begin(), 0.));
      for (Index j = 0; j < w.cols; ++j)
        for (Index r = 0; r < w.rows; ++r)
          d[j] -= v[r] * w(r, j);
      cross.push_back(std::move(v));
      delta.push_back(std::move(d));
    }
    la::Matrix cov(m);
    for (Index i = 0; i < m; ++i) {
      auto a = targets[i];
      Vector v(w.cols);
      for (Index j = 0; j < w.cols; ++j)
        for (Index k = 0; k < w.cols; ++k)
          v[j] += covariance(j, k) * delta[i][k];
      for (Index j = 0; j <= i; ++j) {
        auto b = targets[j];
        auto c = detail::latent(model_.activity, model_.channels[a.channel], model_.channels[b.channel],
                                detail::finite(a.time - b.time));
        if (i == j) c += detail::variance(a, model_);
        c -= std::inner_product(cross[i].begin(), cross[i].end(), cross[j].begin(), 0.);
        c += std::inner_product(delta[j].begin(), delta[j].end(), v.begin(), 0.);
        cov(i, j) = cov(j, i) = detail::finite(c);
      }
    }
    auto l = detail::factor(cov);
    Vector z(m);
    double ld = 0;
    for (Index i = 0; i < m; ++i) {
      double r = targets[i].value - mean[i];
      for (Index j = 0; j < i; ++j)
        r -= l.l(i, j) * z[j];
      z[i] = detail::finite(r / l.l(i, i));
      ld += 2 * std::log(l.l(i, i));
    }
    auto chi2 = detail::norm2(z);
    return {std::move(mean), std::move(cov), chi2, detail::likelihood(chi2, m, ld)};
  }
};
} // namespace astronomy::radial_velocity
