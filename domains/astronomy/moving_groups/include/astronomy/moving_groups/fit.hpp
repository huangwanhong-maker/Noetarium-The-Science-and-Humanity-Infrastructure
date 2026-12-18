// Local maximization of the marginalized catalogue likelihood with shared calibration priors.
#pragma once

#include <astronomy/moving_groups/likelihood.hpp>
#include <calx/linalg/cholesky.hpp>
#include <utility>

namespace astronomy::moving_groups {

enum class Stop { converged, iteration_limit, stalled };
struct FitOptions {
  std::optional<Parameters> initial;
  std::size_t max_iterations = 80;
  double tolerance = 1.e-5; // norm of Newton step in the local information metric
};
struct Fit {
  Parameters value{};
  Evaluation evaluation;
  std::optional<Symmetric> covariance; // inactive rows and columns zero
  Stop stop = Stop::stalled;
  std::size_t iterations = 0, em_steps = 0;
  double decrement = std::numeric_limits<double>::infinity();
  bool converged() const noexcept { return stop == Stop::converged; }
};

namespace detail {
// Seed the bulk motion from the angular data alone. Only this starting point plugs in a
// measured parallax. For low S/N or negative measurements use the prior mean instead.
inline Parameters seed(const Likelihood& likelihood) {
  long double total = 0, mean = 0;
  for (auto node : likelihood.model().grid) {
    total += node.weight;
    mean += static_cast<long double>(node.weight) / total * (node.parallax - mean);
  }
  calx::linalg::Rectangular a(2 * likelihood.size(), 3);
  std::vector<double> b(a.rows);
  for (std::size_t i = 0; i < likelihood.size(); ++i) {
    const auto& s = likelihood.star(i);
    const auto g = basis(s.direction);
    const double q = s.parallax - s.known_offset;
    const double scale = (q > 3 * s.error.parallax ? q : finite(mean)) / au_per_year_kms;
    for (std::size_t j = 0; j < 3; ++j) {
      a(2 * i, j) = scale * g.east[j];
      a(2 * i + 1, j) = scale * g.north[j];
    }
    b[2 * i] = s.pmra;
    b[2 * i + 1] = s.pmdec;
  }
  const auto w = calx::linalg::least_squares(calx::linalg::qr(std::move(a), true, 1.e-12), b);
  return {w[0], w[1], w[2]};
}

struct Step {
  Parameters direction{};
  double decrement;
  Symmetric covariance{};
};

// Scale the curvature before factorization. A small angular extent can make the
// line-of-sight motion numerically unresolved even when the two tangent axes are precise.
inline std::optional<Step> solve(const Symmetric& matrix, const Parameters& score, std::span<const std::size_t> active) {
  calx::linalg::Matrix scaled(active.size());
  std::vector<double> norm(active.size()), rhs(active.size());
  for (std::size_t i = 0; i < active.size(); ++i) {
    const auto a = active[i];
    if (!(matrix[a][a] > 0)) return std::nullopt;
    norm[i] = std::sqrt(matrix[a][a]);
    rhs[i] = score[a] / norm[i];
  }
  for (std::size_t i = 0; i < active.size(); ++i)
    for (std::size_t j = 0; j < active.size(); ++j)
      scaled(i, j) = matrix[active[i]][active[j]] / norm[i] / norm[j];
  const auto factor = calx::linalg::cholesky(scaled);
  if (!factor.positive_definite) return std::nullopt;
  for (std::size_t i = 0; i < active.size(); ++i)
    if (!(factor.l(i, i) > 1.e-7)) return std::nullopt;
  const auto step = calx::linalg::cholesky_solve(factor, rhs);
  Step result{};
  long double slope = 0;
  for (std::size_t i = 0; i < active.size(); ++i) {
    result.direction[active[i]] = finite(step[i] / norm[i]);
    slope += static_cast<long double>(step[i]) * rhs[i];
    std::vector<double> unit(active.size());
    unit[i] = 1;
    const auto col = calx::linalg::cholesky_solve(factor, unit);
    for (std::size_t j = 0; j <= i; ++j)
      result.covariance[active[i]][active[j]] = result.covariance[active[j]][active[i]] =
          finite(col[j] / norm[i] / norm[j]);
  }
  result.decrement = std::sqrt(std::max(0., finite(slope)));
  return result;
}
} // namespace detail

// Newton when the observed curvature is positive, otherwise an EM update from the
// conditional Gaussian normal equations. Only a positive observed factor certifies a fit.
inline Fit fit(const Likelihood& likelihood, const FitOptions& options = {}) {
  if (!detail::positive(options.tolerance) || !options.max_iterations)
    throw std::invalid_argument("moving groups: invalid solver tolerance or iteration budget");
  if (likelihood.model().fit_expansion) {
    bool radial = false;
    for (std::size_t i = 0; i < likelihood.size(); ++i)
      radial |= likelihood.star(i).radial.has_value();
    if (!radial) throw std::domain_error("moving groups: isotropic expansion is degenerate without radial velocities");
  }
  Fit result;
  result.value = options.initial ? *options.initial : detail::seed(likelihood);
  for (;;) {
    auto& e = result.evaluation;
    e = likelihood.evaluate(result.value);
    const auto active = likelihood.active();
    const auto full = detail::solve(e.complete, e.score, active);
    if (!full) throw std::domain_error("moving groups: rank deficient kinematic design");
    const auto newton = detail::solve(e.information, e.score, active);
    result.decrement = newton ? newton->decrement : std::numeric_limits<double>::infinity();
    if (newton && result.decrement <= options.tolerance) {
      result.stop = Stop::converged;
      result.covariance = newton->covariance;
      return result;
    }
    if (result.iterations >= options.max_iterations) {
      result.stop = Stop::iteration_limit;
      return result;
    }
    const auto advance = [&](const detail::Step& step) {
      if (!(step.decrement > 0)) return false;
      double length = 1;
      for (int j = 0; j < 28; ++j, length *= .5) {
        auto trial = result.value;
        for (auto a : active)
          trial[a] += length * step.direction[a];
        const double increase = likelihood.objective(trial) - e.objective;
        if (increase > 0 && increase >= 1.e-4 * length * step.decrement * step.decrement) {
          result.value = trial;
          return true;
        }
      }
      return false;
    };
    if (!(newton && advance(*newton))) {
      if (!advance(*full)) {
        result.stop = Stop::stalled;
        return result;
      }
      ++result.em_steps;
    }
    ++result.iterations;
  }
}

// Local covariance from the shared group and calibration parameters only.
inline double parameter_covariance(const Fit& result, const Parameters& a, const Parameters& b) {
  if (!result.converged() || !result.covariance) throw std::domain_error("moving groups: no converged uncertainty");
  detail::validate(a, {});
  detail::validate(b, {});
  long double v = 0;
  for (std::size_t i = 0; i < dimension; ++i)
    for (std::size_t j = 0; j < dimension; ++j)
      v += static_cast<long double>(a[i]) * b[j] * (*result.covariance)[i][j];
  return detail::finite(v);
}
inline double parameter_sd(const Fit& result, const Parameters& gradient) {
  const double v = parameter_covariance(result, gradient, gradient);
  if (v < 0) throw std::domain_error("moving groups: negative prediction variance");
  return std::sqrt(v);
}

// Approximate posterior block in the order (parallax, distance, true radial velocity).
// Retain conditional variability for the same star and the cross-object term J_i Cov(theta) J_j^T.
// The latter alone couples distinct objects under the model.
inline std::array<Vector, 3> member_covariance(const Fit& result, std::size_t first, std::size_t second) {
  const auto& x = result.evaluation.stars.at(first);
  const auto& y = result.evaluation.stars.at(second);
  std::array<Vector, 3> out{};
  if (first == second) {
    out[0] = {x.parallax_sd * x.parallax_sd, x.parallax_distance, x.parallax_radial};
    out[1] = {x.parallax_distance, x.distance_sd * x.distance_sd, x.distance_radial};
    out[2] = {x.parallax_radial, x.distance_radial, x.radial_sd * x.radial_sd};
  }
  const std::array<const Parameters*, 3> a{&x.parallax_gradient, &x.distance_gradient, &x.radial_gradient};
  const std::array<const Parameters*, 3> b{&y.parallax_gradient, &y.distance_gradient, &y.radial_gradient};
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j)
      out[i][j] = detail::finite(out[i][j] + parameter_covariance(result, *a[i], *b[j]));
  return out;
}

} // namespace astronomy::moving_groups
