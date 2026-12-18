// Local calibration of two NRTL interaction laws from measured liquid
// coexistence pairs. Check the convex envelope after fitting the activities.
#pragma once

#include <chemistry/phases/miscibility.hpp>
#include <calx/solvers/systems.hpp>

#include <span>

namespace chemistry::phases::liquid {

struct Observation {
  double T;
  double lean, rich;                  // component-zero mole fractions
  std::array<double, 2> weight{1, 1}; // inverse variance weights on log-activity differences
};
struct Diagnostic {
  std::array<double, 2> residual;  // lean minus rich, unweighted
  std::array<double, 2> curvature; // at the measured compositions
  std::vector<Tie> predicted;      // stable model ties at this temperature
};

struct Calibration {
  Nrtl<2> model;
  double weighted_rms;
  int iterations;
  std::vector<Diagnostic> comparisons;
};

// Unknowns [tau01(T0), b01/1000 K, tau10(T0), b10/1000 K], where
// tau_ij = a_ij + b_ij/T. The reference T0 is the harmonic mean.
inline Calibration calibrate(std::span<const Observation> rows, double alpha, std::array<double, 4> initial = {1, 0, 3, 0},
                             std::size_t intervals = 512) {
  detail::require(rows.size() >= 2 && alpha > 0 && std::isfinite(alpha),
                  "NRTL fit: need at least two pairs and positive nonrandomness");
  for (double x : initial)
    detail::require(std::isfinite(x), "NRTL fit: nonfinite starting point");
  double origin = 0, weight = 0;
  for (const auto& r : rows) {
    detail::require(r.T > 0 && std::isfinite(r.T) && r.lean > 0 && r.lean < r.rich && r.rich < 1,
                    "NRTL fit: invalid temperature or composition pair");
    for (double w : r.weight) {
      detail::require(w > 0 && std::isfinite(w), "NRTL fit: invalid weight");
      weight += w;
    }
    origin += 1000 / r.T;
  }
  detail::finite(weight);
  origin = detail::finite(origin / static_cast<double>(rows.size()));
  detail::require(std::any_of(rows.begin(), rows.end(), [&](auto r) { return r.T != rows.front().T; }),
                  "NRTL fit: temperature variation required");

  // Differentiate the potential jointly in the two amounts and two
  // interactions. Mixed second partials give the log-activity Jacobian.
  auto at = [&](const std::vector<double>& p, double x, double delta) {
    auto v = calx::differentiation::variables(std::array{x, 1 - x, p[0] + p[1] * delta, p[2] + p[3] * delta});
    return Nrtl<2>::potential(
        std::array{v[0], v[1]},
        [&](std::size_t i, std::size_t j) { return i == j ? calx::differentiation::Jet<4>{0} : v[2 + i]; },
        [&](std::size_t, std::size_t) { return alpha; });
  };
  auto residual = [&](const std::vector<double>& p) {
    std::vector<double> f(2 * rows.size());
    try {
      for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        const double t = 1000 / r.T - origin;
        const auto l = at(p, r.lean, t), h = at(p, r.rich, t);
        f[2 * i] = std::sqrt(r.weight[0]) * (std::log(r.lean) - std::log(r.rich) + l.d[0] - h.d[0]);
        f[2 * i + 1] = std::sqrt(r.weight[1]) * (std::log1p(-r.lean) - std::log1p(-r.rich) + l.d[1] - h.d[1]);
      }
    } catch (const std::overflow_error&) {
      f.front() = std::numeric_limits<double>::infinity(); // reject an out-of-range trial step
    }
    return f;
  };
  auto jacobian = [&](const std::vector<double>& p) {
    calx::linalg::Rectangular J(2 * rows.size(), 4);
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const auto& r = rows[i];
      const double t = 1000 / r.T - origin;
      const auto l = at(p, r.lean, t), h = at(p, r.rich, t);
      for (std::size_t j = 0; j < 2; ++j)
        for (std::size_t b = 0; b < 2; ++b) {
          const double v = detail::finite(std::sqrt(r.weight[j]) * (l.h[j][2 + b] - h.h[j][2 + b]));
          J(2 * i + j, 2 * b) = v;
          J(2 * i + j, 2 * b + 1) = detail::finite(t * v);
        }
    }
    return J;
  };
  const std::vector<double> start(initial.begin(), initial.end());
  for (double v : residual(start))
    detail::finite(v);
  const auto fit = calx::solvers::levenberg_marquardt(residual, jacobian, start);
  if (!fit.converged || !std::isfinite(fit.cost)) throw std::runtime_error("NRTL fit: no finite local solution");
  if (calx::linalg::qr(fit.jacobian, true, 1e-10).rank != 4)
    throw std::runtime_error("NRTL fit: unidentified interaction laws");
  const auto& p = fit.x;
  Calibration c{{}, detail::finite(std::sqrt(2 * fit.cost / weight)), fit.iterations, {}};
  auto& m = c.model;
  m.alpha[0][1] = m.alpha[1][0] = {alpha};
  m.tau[0][1] = {p[0] - p[1] * origin, p[1] * 1000};
  m.tau[1][0] = {p[2] - p[3] * origin, p[3] * 1000};
  for (const auto& r : rows) {
    Diagram d(m, r.T, intervals);
    const auto l = d.point(r.lean), h = d.point(r.rich);
    c.comparisons.push_back({{l.log_activity[0] - h.log_activity[0], l.log_activity[1] - h.log_activity[1]},
                             {l.curvature, h.curvature},
                             d.ties()});
  }
  return c;
}
} // namespace chemistry::phases::liquid
