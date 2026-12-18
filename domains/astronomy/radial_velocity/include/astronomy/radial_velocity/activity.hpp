// Joint Gaussian process model for stellar activity in one or more
// velocity and indicator channels. Exposure timing for activity uses
// the observation midpoint.
#pragma once

#include <astronomy/radial_velocity/orbit.hpp>
#include <calx/linalg/cholesky.hpp>
#include <span>

namespace astronomy::radial_velocity {
namespace la = calx::linalg;
struct Datum {
  double time, value, sigma; // days, m/s for velocities, indicator units otherwise
  Index channel = 0;
  double exposure = 0; // days, velocity averaging only
};
struct Channel {
  bool velocity = true;
  double jitter = 0;          // independent 1 sigma, same units as the observation
  double level = 0, rate = 0; // coefficients of G(t) and dG/dt, t in days
};
struct Kernel {
  double rotation = 1, lifetime = 1, smoothness = 1;
};
struct Model {
  double epoch = 0;
  std::vector<Channel> channels{{}};
  Kernel activity{};
  bool trend = false; // shared linear acceleration across velocity channels
  double rank_tolerance = 1.e-10;
};

namespace detail {
inline void validate(Channel c) {
  require(c.jitter >= 0 && std::isfinite(c.jitter) && std::isfinite(c.level) && std::isfinite(c.rate),
          "radial velocity: invalid channel");
}
inline void validate(Kernel k) {
  require(k.rotation > 0 && std::isfinite(k.rotation) && k.lifetime > 0 && std::isfinite(k.lifetime) && k.smoothness > 0 &&
              std::isfinite(k.smoothness),
          "radial velocity: invalid activity kernel");
}

inline bool active(Channel c) { return c.level != 0 || c.rate != 0; }
inline void validate(const Model& model) {
  require(std::isfinite(model.epoch) && model.rank_tolerance > 0 && model.rank_tolerance < 1,
          "radial velocity: invalid reference epoch or tolerance");
  validate(model.activity);
  bool rv = false;
  for (auto& c : model.channels) {
    validate(c);
    rv |= c.velocity;
  }
  require(rv, "radial velocity: at least one velocity channel required");
}
inline void validate(const Datum& d, const Model& m) {
  require(d.channel < m.channels.size() && d.sigma > 0 && std::isfinite(d.sigma) && std::isfinite(d.time) &&
              std::isfinite(d.value) && d.exposure >= 0 && std::isfinite(d.exposure),
          "radial velocity: invalid observation");
}

inline double latent(Kernel k, Channel a, Channel b, double lag) {
  if (!active(a) || !active(b)) return 0;
  auto z = lag / k.lifetime;
  if (std::abs(z) > 40) return 0;
  auto theta = tau * (std::remainder(lag, k.rotation) / k.rotation);
  auto d = std::sin(theta / 2) / k.smoothness;
  if (std::abs(d) > 20) return 0;
  auto v = tau / k.rotation;
  auto w = 1 / k.smoothness;
  auto c = std::exp(-.5 * z * z - 2 * d * d);
  if (a.rate == 0 && b.rate == 0) return finite(c * a.level * b.level);
  // First two derivatives of log k with respect to the signed time difference.
  auto u = -z / k.lifetime - v * w * w * std::sin(theta);
  auto q = -1 / k.lifetime / k.lifetime - (v * w) * (v * w) * std::cos(theta);
  return finite(c * (a.level * b.level + (a.rate * b.level - a.level * b.rate) * u - a.rate * b.rate * (q + u * u)));
}

inline double variance(const Datum& d, const Model& m) {
  auto j = m.channels[d.channel].jitter;
  auto v = finite(d.sigma * d.sigma + j * j);
  if (!(v > 0)) throw std::underflow_error("radial velocity: unresolved measurement variance");
  return v;
}

inline Index checked_size(Index n, Index p) {
  require(n > 0 && p > 0 && n <= std::numeric_limits<Index>::max() / p, "radial velocity: invalid dimensions");
  return n * p;
}
} // namespace detail

// Covariance without independent measurement noise or jitter.
inline double covariance(Kernel k, Channel a, Channel b, double lag) {
  detail::validate(k);
  detail::validate(a);
  detail::validate(b);
  detail::require(std::isfinite(lag), "radial velocity: nonfinite lag");
  return detail::latent(k, a, b, lag);
}

namespace detail {
inline la::Cholesky factor(const la::Matrix& c) {
  auto f = la::cholesky(c);
  if (!f.positive_definite) throw std::domain_error("radial velocity: covariance is not positive definite");
  return f;
}

// L^{-1} applied to data or a column of the design. Diagonal noise
// bypasses dense covariance construction altogether.
class Whitening {
  Vector sd_;
  la::Matrix lower_;
  double logdet_ = 0;

public:
  Whitening(std::span<const Datum> rows, const Model& model) : sd_(rows.size()) {
    validate(model);
    require(!rows.empty(), "radial velocity: no observations");
    bool dense = std::any_of(model.channels.begin(), model.channels.end(), active);
    for (const auto& d : rows)
      validate(d, model);
    if (dense) {
      checked_size(rows.size(), rows.size());
      la::Matrix c(rows.size());
      for (Index i = 0; i < rows.size(); ++i) {
        auto a = rows[i];
        for (Index j = 0; j <= i; ++j) {
          auto b = rows[j];
          c(i, j) = latent(model.activity, model.channels[a.channel], model.channels[b.channel], finite(a.time - b.time));
        }
        c(i, i) = finite(c(i, i) + variance(a, model));
      }
      lower_ = factor(c).l;
    }
    for (Index i = 0; i < rows.size(); ++i) {
      sd_[i] = dense ? lower_(i, i) : std::sqrt(variance(rows[i], model));
      logdet_ = finite(logdet_ + 2 * std::log(sd_[i]));
    }
  }
  double logdet() const { return logdet_; }
  void whiten(Vector& v) const {
    require(v.size() == sd_.size(), "radial velocity: wrong column length");
    for (Index i = 0; i < v.size(); ++i) {
      if (lower_.n)
        for (Index j = 0; j < i; ++j)
          v[i] -= lower_(i, j) * v[j];
      v[i] = finite(v[i] / sd_[i]);
    }
  }
};
} // namespace detail
} // namespace astronomy::radial_velocity
