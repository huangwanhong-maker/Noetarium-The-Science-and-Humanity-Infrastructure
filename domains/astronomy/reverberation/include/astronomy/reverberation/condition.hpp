#pragma once

#include <astronomy/reverberation/response.hpp>
#include <calx/linalg/cholesky.hpp>
#include <numbers>
#include <numeric>
#include <span>
#include <utility>

namespace astronomy::reverberation {

using Vector = std::vector<double>;
using calx::linalg::Cholesky;
using calx::linalg::Matrix;

// A nonzero group identifies a shared unit Gaussian calibration error.
// 'loading' is signed and in the flux units of the band. Independent noise
// is additional. For a latent query use zero independent noise and group.
struct Epoch {
  double time;
  std::size_t band;
  double noise;
  std::size_t group = 0;
  double loading = 0;
};
struct Reading {
  Epoch epoch;
  double value;
};
struct Forecast {
  Vector mean;
  Matrix covariance;
};

namespace detail {
inline void check(const Epoch& x, std::size_t count) {
  if (!(x.band < count && std::isfinite(x.time) && std::isfinite(x.noise) && x.noise >= 0 && std::isfinite(x.loading) &&
        (x.group || x.loading == 0)))
    throw std::invalid_argument("invalid observation or calibration");
}
inline double shared(const Driver& d, const Epoch& a, const Epoch& b) {
  return signal(d, a.band, b.band, a.time - b.time) + (a.group && a.group == b.group ? a.loading * b.loading : 0.);
}
inline Cholesky factor(const Matrix& m) {
  if (!std::ranges::all_of(m.a, [](double x) { return std::isfinite(x); }))
    throw std::overflow_error("nonfinite echo matrix");
  auto f = calx::linalg::cholesky(m);
  if (!f.positive_definite) throw std::domain_error("singular or unresolved echo covariance");
  return f;
}
inline double logdet(const Cholesky& f) {
  double sum = 0;
  for (std::size_t i = 0; i < f.l.n; ++i)
    sum += std::log(f.l(i, i));
  return 2 * sum;
}
inline double dot(const Vector& a, const Vector& b) { return std::inner_product(a.begin(), a.end(), b.begin(), 0.); }
inline void whiten(const Cholesky& f, Vector& x) {
  for (std::size_t i = 0; i < x.size(); ++i) {
    for (std::size_t j = 0; j < i; ++j)
      x[i] -= f.l(i, j) * x[j];
    x[i] /= f.l(i, i);
    if (!std::isfinite(x[i])) throw std::overflow_error("whitening overflow");
  }
}
inline void size_check(std::size_t n) {
  if (!n || n > 4096) throw std::length_error("expected 1 to 4096 epochs in a dense block");
}
} // namespace detail

// Universal kriging with a separate unknown additive level in each band.
// Integrate levels against Lebesgue measure in the supplied flux units.
class Conditional {
  Driver model_;
  std::vector<Epoch> epochs_;
  Cholesky data_, levels_;
  Vector level_, residual_;
  std::vector<Vector> design_;
  double log_density_ = 0;

public:
  Conditional(Driver model, std::span<const Reading> readings) : model_(std::move(model)) {
    detail::check(model_);
    const auto n = readings.size(), k = model_.bands.size();
    detail::size_check(n);
    if (n < k) throw std::invalid_argument("missing band");
    Matrix v(n);
    level_.resize(k);
    residual_.resize(n);
    design_.assign(k, Vector(n));
    std::vector<bool> seen(k);
    for (std::size_t i = 0; i < n; ++i) {
      auto [a, y] = readings[i];
      detail::check(a, k);
      if (!(std::isfinite(y) && a.noise > 0))
        throw std::invalid_argument("finite reading and positive independent error required");
      epochs_.push_back(a);
      if (!seen[a.band]) {
        level_[a.band] = y;
        seen[a.band] = true;
      }
      residual_[i] = y - level_[a.band];
      design_[a.band][i] = 1;
      for (std::size_t j = 0; j <= i; ++j)
        v(i, j) = v(j, i) = detail::shared(model_, a, epochs_[j]);
      v(i, i) += a.noise * a.noise;
    }
    if (std::ranges::find(seen, false) != seen.end()) throw std::invalid_argument("one reading required per band");
    data_ = detail::factor(v);
    detail::whiten(data_, residual_);
    Matrix gram(k);
    Vector rhs(k);
    for (std::size_t i = 0; i < k; ++i) {
      detail::whiten(data_, design_[i]);
      rhs[i] = detail::dot(design_[i], residual_);
      for (std::size_t j = 0; j <= i; ++j)
        gram(i, j) = gram(j, i) = detail::dot(design_[i], design_[j]);
    }
    levels_ = detail::factor(gram);
    auto shift = calx::linalg::cholesky_solve(levels_, rhs);
    for (std::size_t i = 0; i < k; ++i) {
      level_[i] += shift[i];
      if (!std::isfinite(level_[i])) throw std::overflow_error("nonfinite band level");
      for (std::size_t j = 0; j < n; ++j)
        residual_[j] -= shift[i] * design_[i][j];
    }
    log_density_ = -.5 * ((n - k) * std::log(2 * std::numbers::pi) + detail::logdet(data_) + detail::logdet(levels_) +
                          detail::dot(residual_, residual_));
    if (!std::isfinite(log_density_)) throw std::overflow_error("nonfinite log density");
  }
  const Vector& levels() const { return level_; }
  double log_density() const { return log_density_; }

  Forecast predict(std::span<const Epoch> targets) const {
    detail::size_check(targets.size());
    const auto n = epochs_.size(), k = level_.size(), m = targets.size();
    Forecast out{Vector(m), Matrix(m)};
    std::vector<Vector> cross(m, Vector(n)), adjust(m, Vector(k));
    for (std::size_t i = 0; i < m; ++i) {
      const auto& a = targets[i];
      detail::check(a, k);
      for (std::size_t j = 0; j < n; ++j)
        cross[i][j] = detail::shared(model_, a, epochs_[j]);
      detail::whiten(data_, cross[i]);
      out.mean[i] = level_[a.band] + detail::dot(cross[i], residual_);
      if (!std::isfinite(out.mean[i])) throw std::overflow_error("nonfinite echo prediction");
      for (std::size_t j = 0; j < k; ++j)
        adjust[i][j] = (j == a.band ? 1. : 0.) - detail::dot(cross[i], design_[j]);
      detail::whiten(levels_, adjust[i]);
      for (std::size_t j = 0; j <= i; ++j) {
        const double cov = detail::shared(model_, a, targets[j]);
        double x = cov - detail::dot(cross[i], cross[j]) + detail::dot(adjust[i], adjust[j]);
        if (i == j) {
          if (x < -1.e-9 * std::abs(cov)) throw std::runtime_error("negative conditional variance");
          x = std::max(x, 0.) + a.noise * a.noise;
        }
        if (!std::isfinite(x)) throw std::overflow_error("nonfinite forecast covariance");
        out.covariance(i, j) = out.covariance(j, i) = x;
      }
    }
    return out;
  }
};

inline double log_score(const Forecast& f, std::span<const double> observed) {
  auto y = f.mean;
  const auto n = y.size();
  detail::size_check(n);
  if (n != observed.size() || f.covariance.n != n || f.covariance.a.size() != n * n)
    throw std::invalid_argument("forecast and observation sizes");
  for (std::size_t i = 0; i < n; ++i) {
    if (!(std::isfinite(observed[i]) && std::isfinite(y[i]))) throw std::invalid_argument("nonfinite observation");
    for (std::size_t j = 0; j < i; ++j)
      if (f.covariance(i, j) != f.covariance(j, i)) throw std::invalid_argument("asymmetric forecast covariance");
    y[i] -= observed[i];
  }
  const auto fct = detail::factor(f.covariance);
  detail::whiten(fct, y);
  const double value = -.5 * (n * std::log(2 * std::numbers::pi) + detail::logdet(fct) + detail::dot(y, y));
  if (!std::isfinite(value)) throw std::overflow_error("nonfinite predictive score");
  return value;
}
} // namespace astronomy::reverberation
