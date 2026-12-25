// Early warning of accelerating slope and material failure via the Voight (1988) differential law
// and Fukuzono (1985) inverse-velocity method. Pure header-only C++20; zero I/O.
//
// Governing differential law (Voight 1988, Nature 332:125-128):
//   d^2 Omega / dt^2 = A * (d Omega / dt)^alpha,    A > 0, alpha > 1.
// Setting v(t) = d Omega / dt > 0:
//   v(t)^(1 - alpha) = v_0^(1 - alpha) - A * (alpha - 1) * (t - t_0)
//                    = A * (alpha - 1) * (t_f - t),
// with exact finite-time singularity (failure time):
//   t_f = t_0 + 1 / [ A * (alpha - 1) * v_0^(alpha - 1) ].
// For the canonical Fukuzono (1985) case alpha = 2, inverse velocity 1 / v(t) = A * (t_f - t)
// decreases strictly linearly and crosses zero exactly at t = t_f.
//
// Epistemic provenance:
//   - Grade A (exact ODE integration & regression identities): closed-form Voight finite-time failure
//     time t_f, exact linear inverse-velocity root for alpha = 2, time-translation invariance of lead
//     time, and exact OLS zero-crossing recovery on noise-free trajectories.
//   - Grade B/C (empirical geomechanical monitoring): empirical exponent alpha ~ 1.7-2.2 across rock
//     slopes and volcanic domes (research diagnostic; never sole life-safety trigger).

#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace disaster_risk::warning {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("disaster_risk::warning: ") + what);
}
}  // namespace detail

struct VoightParams {
  double A     = 0.05;  // accelerating creep constant A > 0
  double alpha = 2.0;   // Voight exponent alpha > 1 (alpha = 2 => Fukuzono linear 1/v)
  double t0    = 0.0;   // reference time
  double v0    = 0.2;   // initial displacement velocity v(t0) > 0
};

// Exact finite-time failure singularity t_f = t_0 + 1 / [ A * (alpha - 1) * v_0^(alpha - 1) ].
inline double voight_failure_time(const VoightParams& p) {
  detail::require(p.A > 0.0 && p.alpha > 1.0 && p.v0 > 0.0, "A > 0, alpha > 1, v0 > 0 required");
  return p.t0 + 1.0 / (p.A * (p.alpha - 1.0) * std::pow(p.v0, p.alpha - 1.0));
}

// Exact analytical velocity v(t) for t in [t0, t_f).
inline double voight_velocity(double t, const VoightParams& p) {
  const double tf = voight_failure_time(p);
  detail::require(t < tf, "time t must precede failure singularity t_f");
  const double inv_pow = p.A * (p.alpha - 1.0) * (tf - t);
  return std::pow(inv_pow, -1.0 / (p.alpha - 1.0));
}

// Exact generalized inverse velocity Lambda(t) = v(t)^(1 - alpha) = A * (alpha - 1) * (t_f - t).
// At alpha = 2, this is Fukuzono's 1 / v(t) = A * (t_f - t).
inline double voight_inverse_velocity(double t, const VoightParams& p) {
  const double tf = voight_failure_time(p);
  return p.A * (p.alpha - 1.0) * (tf - t);
}

// Exact displacement Omega(t) - Omega(t0) for alpha != 2 (power law) and alpha == 2 (logarithmic):
//   alpha == 2: Delta Omega(t) = -(1 / A) * ln(1 - A * v_0 * (t - t_0)) = (1 / A) * ln((t_f - t_0)/(t_f - t)).
inline double voight_displacement(double t, const VoightParams& p) {
  const double tf = voight_failure_time(p);
  detail::require(t >= p.t0 && t < tf, "t must lie in [t0, t_f)");
  if (std::fabs(p.alpha - 2.0) < 1e-12) {
    return (1.0 / p.A) * std::log((tf - p.t0) / (tf - t));
  }
  const double q = (p.alpha - 2.0) / (p.alpha - 1.0);
  const double c = std::pow(p.A * (p.alpha - 1.0), -1.0 / (p.alpha - 1.0));
  return (c / q) * (std::pow(tf - p.t0, q) - std::pow(tf - t, q));
}

struct InverseVelocityEstimate {
  double predicted_tf       = 0.0;  // zero-crossing time where fitted Lambda(t) = 0
  double remaining_lead     = 0.0;  // predicted_tf - t_last
  double slope              = 0.0;  // negative slope m = -A*(alpha - 1)
  double intercept          = 0.0;  // fitted b in Lambda(t) = b + m * t
  double inferred_A         = 0.0;  // -slope / (alpha - 1)
  double r_squared          = 0.0;  // linearity goodness-of-fit R^2 in [0, 1]
  double tf_std_error       = 0.0;  // first-order delta-method standard error of t_f
  bool   accelerating       = false;
};

// Fits generalized Fukuzono-Voight linear trend y_i = v_i^(1 - alpha) = b + m * t_i via OLS
// and solves the exact x-intercept t_f = -b / m with delta-method uncertainty.
inline InverseVelocityEstimate fit_inverse_velocity(const std::vector<double>& times,
                                                    const std::vector<double>& velocities,
                                                    double alpha = 2.0) {
  const std::size_t n = times.size();
  detail::require(n >= 2 && velocities.size() == n && alpha > 1.0,
                  "need >= 2 paired (time, velocity) samples and alpha > 1");
  std::vector<double> y(n);
  double st = 0.0, sy = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    detail::require(velocities[i] > 0.0, "velocities must be strictly positive");
    y[i] = std::pow(velocities[i], 1.0 - alpha);
    st += times[i];
    sy += y[i];
  }
  const double mt = st / static_cast<double>(n);
  const double my = sy / static_cast<double>(n);
  double stt = 0.0, sty = 0.0, syy = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double dt = times[i] - mt;
    const double dy = y[i] - my;
    stt += dt * dt;
    sty += dt * dy;
    syy += dy * dy;
  }
  detail::require(stt > 0.0, "times must not all be identical");
  const double m = sty / stt;
  const double b = my - m * mt;

  double sse = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double r = y[i] - (b + m * times[i]);
    sse += r * r;
  }
  const double r2 = (syy > 1e-24) ? std::max(0.0, 1.0 - sse / syy) : 1.0;

  InverseVelocityEstimate est;
  est.slope = m;
  est.intercept = b;
  est.r_squared = r2;
  est.accelerating = (m < 0.0);
  if (m < 0.0) {
    est.predicted_tf = -b / m;
    est.remaining_lead = est.predicted_tf - times.back();
    est.inferred_A = -m / (alpha - 1.0);
    if (n >= 3 && sse > 0.0) {
      const double s2 = sse / static_cast<double>(n - 2);
      const double var_y_at_tf = s2 * (1.0 / static_cast<double>(n) +
                                       (est.predicted_tf - mt) * (est.predicted_tf - mt) / stt);
      est.tf_std_error = std::sqrt(var_y_at_tf) / std::fabs(m);
    }
  }
  return est;
}

}  // namespace disaster_risk::warning
