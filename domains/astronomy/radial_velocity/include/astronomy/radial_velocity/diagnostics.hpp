// Tangent uncertainty and conditional leave-one-out diagnostics.
#pragma once
#include <astronomy/radial_velocity/profile.hpp>

namespace astronomy::radial_velocity {
struct Partials {
  double amplitude, omega, period, eccentricity, mean;
};

inline Partials partials(Orbit p, double elapsed, double exposure = 0) {
  const auto& z = p.shape;
  detail::require(p.amplitude >= 0 && std::isfinite(p.amplitude) && std::isfinite(p.omega),
                  "radial velocity: invalid amplitude or periastron");
  auto b = basis(z, elapsed, exposure);
  auto e = z.eccentricity;
  auto c = std::cos(p.omega), s = std::sin(p.omega), a = p.amplitude * c, h = -p.amplitude * s;
  double da = c * b.cosine - s * b.sine;
  double dw = -p.amplitude * (s * b.cosine + c * b.sine);
  double beta2 = (1 - e) * (1 + e), beta = std::sqrt(beta2);
  double angle = tau * (std::remainder(elapsed, z.period) / z.period) + std::remainder(z.mean, tau);
  double dM = tau * (exposure / z.period), mean_motion = tau * (elapsed / z.period);
  double dm, de, dp;
  if (dM < 1.e-5 * std::pow(1 - e, 1.5)) {
    // Short exposures: endpoint differences lose precision. The
    // midpoint limit has O((dM/(1-e)^(3/2))^2) truncation error.
    auto E = physis::mechanics::eccentric_anomaly(angle, e);
    auto d = 1 - e * std::cos(E);
    auto cn = (std::cos(E) - e) / d, sn = beta * std::sin(E) / d;
    auto dn = -a * sn + h * cn;
    dm = dn * beta / (d * d);
    de = a + dn * sn * (2 + e * cn) / beta2;
    dp = -mean_motion * dm / z.period;
  } else {
    // Differentiate the two antiderivatives at the moving endpoints.
    auto at = [&](double m) {
      auto E = physis::mechanics::eccentric_anomaly(m, e);
      auto u = std::cos(E), v = std::sin(E);
      auto value = beta * (a * beta * u + h * v) / (1 - e * u);
      return std::pair{value, value * v};
    };
    auto half = std::numbers::pi * std::remainder(exposure / z.period, 2.);
    auto [left, l] = at(angle - half);
    auto [right, r] = at(angle + half);
    dm = (right - left) / dM;
    de = (r - l) / dM - e * (2 * a * b.cosine + h * b.sine) / beta2;
    dp = (p.amplitude * da - std::midpoint(left, right) - mean_motion * dm) / z.period;
  }
  return {detail::finite(da), detail::finite(dw), detail::finite(dp), detail::finite(de), detail::finite(dm)};
}

// Inverse Fisher information with known covariance, without empirical
// residual rescaling. Offsets and optional trend, then K, omega, period,
// e, M for each eccentric orbit. Exact circles hold e=0 and use only
// K, longitude at epoch, period.
inline std::optional<la::Matrix> local_covariance(const Series& series, std::span<const Orbit> orbits) {
  series.check_capacity(orbits.size());
  auto p = series.nuisance(), n = series.rows().size();
  for (auto orbit : orbits) {
    auto width = orbit.shape.eccentricity == 0 ? 3u : 5u;
    if (width >= n - p) return {};
    p += width;
  }
  detail::checked_size(n, p);
  auto linear = series.design({});
  la::Rectangular jac(n, p);
  for (Index i = 0; i < n; ++i) {
    for (Index k = 0; k < linear.cols; ++k)
      jac(i, k) = linear(i, k);
    const auto& d = series.rows()[i];
    if (!series.model().channels[d.channel].velocity) continue;
    Index j = linear.cols;
    for (auto& o : orbits) {
      auto f = partials(o, d.time - series.model().epoch, d.exposure);
      jac(i, j++) = f.amplitude;
      jac(i, j++) = f.omega;
      jac(i, j++) = f.period;
      if (o.shape.eccentricity != 0) {
        jac(i, j++) = f.eccentricity;
        jac(i, j++) = f.mean;
      }
    }
  }
  Vector v(n);
  for (Index j = linear.cols; j < p; ++j) {
    for (Index i = 0; i < n; ++i)
      v[i] = jac(i, j);
    series.whiten(v);
    for (Index i = 0; i < n; ++i)
      jac(i, j) = v[i];
  }
  auto f = detail::factor_design(std::move(jac), series.model().rank_tolerance);
  if (!f) return {};
  auto cov = la::normal_inverse(f->qr);
  for (Index i = 0; i < p; ++i)
    for (Index j = 0; j < p; ++j)
      cov(i, j) = detail::finite(cov(i, j) / f->scales[i] / f->scales[j]);
  return cov;
}

struct HeldOut {
  double mean, sd, standardized, log_score;
};

// P = W^T (I - QQ^T) W. With a flat prior on linear coefficients,
// leave-one-out variance is 1/P_ii and the residual is (P y)_i/P_ii.
// An empty entry denotes a non-estimable deletion, e.g. a lone offset.
inline std::vector<std::optional<HeldOut>> leave_one_out(const Series& series, std::span<const Shape> shapes = {}) {
  auto f = series.factor(shapes);
  if (!f) throw std::domain_error("radial velocity: singular diagnostic design");
  auto n = series.rows().size();
  auto y = la::apply_qt(f->qr, series.whitened_values());
  std::vector<std::optional<HeldOut>> out(n);
  for (Index i = 0; i < n; ++i) {
    Vector v(n);
    v[i] = 1;
    series.whiten(v);
    auto w = la::apply_qt(f->qr, v);
    double d = 0, a = 0;
    for (Index j = f->qr.rank; j < n; ++j) {
      d += w[j] * w[j];
      a += w[j] * y[j];
    }
    auto tol = series.model().rank_tolerance;
    if (!(detail::finite(d) > tol * tol * detail::norm2(v))) continue;
    auto sd = detail::finite(1 / std::sqrt(d));
    auto z = detail::finite(a * sd);
    out[i] =
        HeldOut{detail::finite(series.rows()[i].value - z * sd), sd, z, detail::likelihood(z * z, 1, 2 * std::log(sd))};
  }
  return out;
}
} // namespace astronomy::radial_velocity
