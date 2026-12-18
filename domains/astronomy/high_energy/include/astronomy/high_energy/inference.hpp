#pragma once
#include <astronomy/high_energy/response.hpp>
#include <calx/linalg/cholesky.hpp>
#include <optional>
#include <numeric>

namespace astronomy::high_energy {
using calx::linalg::Matrix;
struct Options {
  bool curved = true;
  Vector log_scale_sd{}; // empty fixes all calibration shifts to zero
  std::size_t max_steps = 80;
  double tolerance = 1e-9;
  std::size_t first_shift() const { return curved ? 3 : 2; }
};
struct Objective {
  double deviance, penalty; // twice negative log likelihood relative to saturation and Gaussian penalty
  Vector gradient;          // derivatives of (deviance + penalty)/2
  Matrix information;
  double value() const { return .5 * (deviance + penalty); }
};
struct Estimate {
  Spectrum model;
  Vector shifts;
  Matrix covariance;
  double deviance, penalty;
  std::size_t steps;
};

inline Objective evaluate(std::span<const Observation> sample, Spectrum s, const Options& options,
                          std::span<const double> shifts) {
  const auto q = options.first_shift(), p = q + shifts.size();
  if (sample.empty() || shifts.size() != options.log_scale_sd.size() || p < q ||
      p > std::numeric_limits<std::size_t>::max() / p)
    throw std::invalid_argument("invalid spectral design");
  if (!options.curved && s.curvature != 0) throw std::invalid_argument("power law requires zero curvature");
  Objective r{0., 0., Vector(p), Matrix(p)};
  for (std::size_t i = 0; i < shifts.size(); ++i) {
    auto sd = options.log_scale_sd[i];
    if (!(sd > 0 && std::isfinite(sd) && std::isfinite(shifts[i])))
      throw std::invalid_argument("invalid scale constraint");
    auto z = shifts[i] / sd;
    r.penalty += z * z;
    r.gradient[q + i] = z / sd;
    r.information(q + i, q + i) = 1. / sd / sd;
  }
  for (auto& data : sample) {
    if (!shifts.empty() && data.instrument >= shifts.size()) throw std::invalid_argument("absent scale parameter");
    auto predictions = fold(data, s, shifts.empty() ? 0. : shifts[data.instrument]);
    const auto size = q + (!shifts.empty());
    for (std::size_t i = 0; i < predictions.size(); ++i) {
      const auto& v = predictions[i];
      auto bin = profile(data.counts[i], v.value);
      r.deviance += bin.deviance;
      for (std::size_t j = 0; j < size; ++j) {
        auto jj = j == q ? q + data.instrument : j;
        auto u = j == q ? 3 : j;
        r.gradient[jj] += v.gradient[u] * bin.slope;
        for (std::size_t k = 0; k < size; ++k) {
          auto kk = k == q ? q + data.instrument : k;
          auto w = k == q ? 3 : k;
          r.information(jj, kk) += bin.slope * v.hessian[u][w] + bin.curvature * v.gradient[u] * v.gradient[w];
        }
      }
    }
  }
  detail::checked(r.value());
  for (auto x : r.gradient)
    detail::checked(x);
  for (auto x : r.information.a)
    detail::checked(x);
  return r;
}

namespace detail {
struct Solver {
  calx::linalg::Cholesky factor;
  Vector scale;
  Vector solve(Vector rhs) const {
    for (std::size_t j = 0; j < rhs.size(); ++j)
      rhs[j] /= scale[j];
    auto x = calx::linalg::cholesky_solve(factor, rhs);
    for (std::size_t j = 0; j < x.size(); ++j)
      x[j] = checked(x[j] / scale[j]);
    return x;
  }
};
inline std::optional<Solver> system(Matrix a, double damping) {
  Vector scale(a.n);
  for (std::size_t j = 0; j < a.n; ++j)
    scale[j] = std::sqrt(std::max(1., std::abs(a(j, j))));
  for (std::size_t j = 0; j < a.n; ++j) {
    for (std::size_t k = 0; k < a.n; ++k)
      a(j, k) = a(j, k) / scale[j] / scale[k];
    a(j, j) += damping;
  }
  auto factor = calx::linalg::cholesky(a);
  if (!factor.positive_definite) return {};
  for (std::size_t j = 0; j < a.n; ++j)
    if (!(factor.l(j, j) > 1e-7)) return {};
  return Solver{std::move(factor), std::move(scale)};
}
} // namespace detail

// Local penalized likelihood, with additive damping on the scaled
// observed information. Report covariance only from an undamped solve.
inline Estimate fit(std::span<const Observation> sample, Spectrum initial, Options opt = {}) {
  if (!(opt.max_steps && opt.tolerance > 0 && opt.tolerance < 1))
    throw std::invalid_argument("invalid spectral fit controls");
  initial.validate();
  if (!opt.curved) initial.curvature = 0.;
  Vector shifts(opt.log_scale_sd.size());
  const std::size_t q = opt.first_shift(), p = q + shifts.size();
  auto r = evaluate(sample, initial, opt, shifts);
  for (std::size_t step = 0; step <= opt.max_steps; ++step) {
    bool moved = false;
    for (double damping = 0.; damping <= 1e9; damping = damping == 0 ? 1.e-5 : damping * 10) {
      auto sys = detail::system(r.information, damping);
      if (!sys) continue;
      auto delta = sys->solve(r.gradient);
      double slope = std::inner_product(delta.begin(), delta.end(), r.gradient.begin(), 0.);
      double norm = 0;
      for (double x : delta)
        norm = std::max(norm, std::abs(x));
      if (damping == 0 && norm < opt.tolerance && slope < opt.tolerance) {
        Matrix cov(p);
        for (std::size_t j = 0; j < p; ++j) {
          Vector unit(p);
          unit[j] = 1;
          auto column = sys->solve(unit);
          for (std::size_t k = 0; k < p; ++k)
            cov(k, j) = column[k];
        }
        return {initial, std::move(shifts), std::move(cov), r.deviance, r.penalty, step};
      }
      if (!(slope > 0) || step == opt.max_steps) break;
      double slack = 128 * std::numeric_limits<double>::epsilon() * (1 + r.value());
      for (double t = 1; t >= 0x1p-35; t *= .5) {
        auto trial = initial;
        trial.log_normalization -= t * delta[0];
        trial.index -= t * delta[1];
        if (opt.curved) trial.curvature -= t * delta[2];
        auto change = shifts;
        for (std::size_t k = 0; k < shifts.size(); ++k)
          change[k] -= t * delta[q + k];
        try {
          auto next = evaluate(sample, trial, opt, change);
          if (next.value() <= r.value() - 1e-4 * t * slope + slack) {
            r = std::move(next);
            initial = trial;
            shifts = std::move(change);
            moved = true;
            break;
          }
        } catch (const std::overflow_error&) { /* reduce the trial step */
        }
      }
      if (moved) break;
    }
    if (!moved) break;
  }
  throw std::runtime_error("no converged spectral fit with positive definite information");
}

struct Band {
  double flux, se;
};
inline Band flux(const Estimate& fit, double low, double high, bool energy_flux = false) {
  const auto v = integrate(fit.model, low, high, energy_flux);
  const auto p = fit.covariance.n;
  auto q = p - fit.shifts.size();
  if ((q != 2 && q != 3) || q > p || p > std::numeric_limits<std::size_t>::max() / p || fit.covariance.a.size() != p * p)
    throw std::invalid_argument("invalid flux covariance");
  long double variance = 0;
  for (std::size_t j = 0; j < q; ++j)
    for (std::size_t k = 0; k < q; ++k)
      variance += static_cast<long double>(v.gradient[j]) * fit.covariance(j, k) * v.gradient[k];
  if (!(variance >= 0)) throw std::invalid_argument("negative flux variance");
  return {v.value, detail::checked(std::sqrt(variance))};
}
} // namespace astronomy::high_energy
