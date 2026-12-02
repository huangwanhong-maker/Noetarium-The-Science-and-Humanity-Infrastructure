// Formal Rate-Induced Tipping (R-Tipping), Critical Ramp-Rate Bisection, and
// Non-Autonomous Pullback-Attractor Tracking (climate::rtipping, ADR 0197).
//
// Strictly pure standalone header-only C++20: zero external libraries, zero
// file/network/stdout I/O, zero raw new/delete, complete NaN/Inf/domain input
// validation.
//
// Implements Ashwin, Wieczorek, Vitolo & Cox (2012), Wieczorek et al. (2011),
// Alkhayuon et al. (2019), and Ritchie et al. (2021) rate-induced tipping across
// four canonical non-autonomous systems (all verified free of static bifurcations
// along their default parameter paths):
//   1. CompostBomb: 2D permafrost / soil-carbon thermal runaway model
//        eps * dT/dt = C * r(T) - (T - T_a(t)),  dC/dt = Pi - C * r(T),
//        r(T) = r0 * exp(alpha * T) / (1 + kappa * exp(alpha * T))
//      with unique hyperbolically stable equilibrium (T*(T_a), C*(T_a)) for ALL T_a
//      whenever alpha * Pi < 1 (exact zero static bifurcation everywhere!).
//   2. ShiftedDoubleWell: 1D moving double-well basin
//        tau * dx/dt = -(x - lambda(t))^3 + (x - lambda(t)) + mu0
//      with exact infinite-ramp threshold r_crit = (sqrt(4/27) + mu0) / tau.
//   3. ShiftedQuadraticBasin: 1D canonical Ashwin et al. (2012) moving basin
//        tau * dx/dt = -(x - lambda(t))^2 + alpha
//      with exact analytical finite-span and infinite-span r_crit(Delta lambda)
//      and exact steady pullback tracking lag sqrt(alpha) - sqrt(alpha - r*tau).
//   4. AmocRateRamp: 2D Stommel thermohaline overturning box model with fast
//      thermal vs. slow haline relaxation along a safe-equilibrium parameter path
//      (eta_1(s), eta_2(s)) exhibiting pure rate-induced AMOC collapse.
//
// Core capabilities:
//   - find_critical_ramp_rate: Adaptive exponential bracketing + high-precision
//     bisection locating r_crit to relative tolerance < 1e-6, plus frozen-path
//     Jacobian verification of zero static bifurcation.
//   - analyze_rate_induced_tipping: Pullback-attractor tracking, quasistatic
//     branch x*(lambda(t)), lag d_pb(t) = ||x(t) - x*(lambda(t))||_2, escape time
//     t_escape, R-tipping safety margin M_R = r / r_crit (SafeTracking,
//     NearRateThreshold, RateTipped), and maximum safe forcing rate.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace climate::rtipping {

inline constexpr double kCuspFoldConstant = 0.38490017945975050967;  // sqrt(4.0 / 27.0)

enum class RateTippingModel {
  CompostBomb,
  ShiftedDoubleWell,
  ShiftedQuadraticBasin,
  AmocRateRamp
};

enum class RateTippingStatus {
  SafeTracking,       // M_R < 0.8 and trajectory tracks moving attractor
  NearRateThreshold,  // 0.8 <= M_R < 1.0 and trajectory still tracks
  RateTipped          // trajectory escaped moving basin OR M_R >= 1.0
};

struct RateTippingConfig {
  RateTippingModel model = RateTippingModel::CompostBomb;
  double ramp_rate = 0.2;            // r > 0
  double lambda_start = 0.0;         // initial parameter value (for AMOC: 0.0)
  double lambda_end = 4.0;           // terminal parameter value (for AMOC: 1.0)

  // Model 1 (CompostBomb) parameters: alpha * pi < 1 guarantees zero static bifurcation!
  double cb_epsilon = 0.05;          // thermal inertia ratio eps > 0
  double cb_alpha = 0.65;            // Arrhenius sensitivity alpha > 0
  double cb_pi = 1.0;                // carbon input flux Pi > 0
  double cb_r0 = 0.02;               // baseline respiration rate r0 > 0
  double cb_kappa = 0.01;            // high-T saturation regularizer kappa >= 0
  double cb_escape_lag_T = 3.0;      // T(t) - T*(T_a(t)) > cb_escape_lag_T flags compost bomb

  // Model 2 (ShiftedDoubleWell) parameters:
  double dw_tau = 1.0;
  double dw_mu0 = 0.0;               // |mu0| < sqrt(4/27)

  // Model 3 (ShiftedQuadraticBasin) parameters:
  double qb_tau = 1.0;
  double qb_alpha = 0.5;             // alpha > 0

  // Model 4 (AmocRateRamp) 2D Stommel box parameters (zero-bifurcation safe ON path
  // with thermal-vs-haline inertia separation amoc_tau_S > 1 yielding pure R-tipping):
  double amoc_eta1_start = 6.0;
  double amoc_eta1_end = 1.7;
  double amoc_eta2_start = 2.50;
  double amoc_eta2_end = 0.56;
  double amoc_eta3 = 0.3;
  double amoc_tau_S = 3.0;           // haline-to-thermal adjustment timescale ratio > 0
  double amoc_escape_q = 0.05;       // q = T - S dropping below this flags AMOC collapse

  // Integration & relaxation controls:
  double dt = 0.02;
  double post_ramp_relax_time = 25.0;
  int max_steps = 400000;
  int max_recorded_points = 2000;

  // Optional physical relaxation timescale override (> 0 scales max_safe_forcing_rate).
  double physical_relaxation_tau = 0.0;
};

struct CriticalRampRateReport {
  bool ok = true;
  bool has_critical_rate = false;
  double r_crit = std::numeric_limits<double>::infinity();
  double r_lower_safe = 0.0;
  double r_upper_tipped = 0.0;
  double relative_bracket_width = 0.0;
  int bisection_iterations = 0;
  int total_simulations = 0;
  bool zero_static_bifurcation_verified = false;
};

struct RateTippingReport {
  bool ok = true;
  RateTippingModel model = RateTippingModel::CompostBomb;
  double ramp_rate = 0.0;
  double r_crit = std::numeric_limits<double>::infinity();
  bool has_critical_rate = false;
  double safety_margin_ratio = 0.0;        // M_R = r / r_crit (0 if r_crit == inf)
  RateTippingStatus status = RateTippingStatus::SafeTracking;
  bool tipped = false;
  bool zero_static_bifurcation_verified = false;

  std::optional<double> escape_time;       // t_escape when basin boundary / bomb threshold crossed
  double peak_pullback_lag = 0.0;          // max_t ||x(t) - x*(lambda(t))||_2
  double peak_lag_time = 0.0;
  double final_pullback_lag = 0.0;
  double model_relaxation_tau = 0.0;       // intrinsic relaxation time 1 / |Re lambda_max(J)|
  double max_safe_forcing_rate = 0.0;      // max forcing rate keeping M_R <= 0.8

  // Recorded trajectories:
  std::vector<double> t;
  std::vector<double> lambda_series;
  std::vector<std::vector<double>> state_series;
  std::vector<std::vector<double>> quasistatic_series;
  std::vector<double> pullback_lag_series;
};

// ============================================================================
// Exact Analytical R-Tipping Benchmarks
// ============================================================================

// Exact infinite-ramp critical rate for ShiftedDoubleWell:
//   tau * dx/dt = -(x - r*t)^3 + (x - r*t) + mu0  =>  r_crit_inf = (sqrt(4/27) + mu0) / tau.
inline double compute_exact_double_well_r_crit_infinite(double tau, double mu0 = 0.0) noexcept {
  if (!std::isfinite(tau) || tau <= 0.0 || !std::isfinite(mu0) ||
      std::fabs(mu0) >= kCuspFoldConstant) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  return (kCuspFoldConstant + mu0) / tau;
}

// Exact analytical critical rate for ShiftedQuadraticBasin:
//   tau * dx/dt = -(x - lambda(t))^2 + alpha,  lambda ramps by delta_lambda > 0.
//   - If delta_lambda <= 2*sqrt(alpha): no finite r triggers tipping (returns +inf).
//   - If delta_lambda > 2*sqrt(alpha): solves the exact closed-form transcendental equation
//       (2 * tau * r / sqrt(tau*r - alpha)) * atan(sqrt(alpha / (tau*r - alpha))) = delta_lambda.
inline double compute_exact_quadratic_r_crit(double alpha,
                                             double tau,
                                             double delta_lambda) noexcept {
  if (!std::isfinite(alpha) || alpha <= 0.0 || !std::isfinite(tau) || tau <= 0.0 ||
      !std::isfinite(delta_lambda) || delta_lambda <= 0.0) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  const double sa = std::sqrt(alpha);
  if (delta_lambda <= 2.0 * sa + 1e-14) {
    return std::numeric_limits<double>::infinity();
  }
  auto g = [alpha, sa](double u) noexcept {
    const double w = std::sqrt(std::max(u - alpha, 1e-30));
    return (2.0 * u / w) * std::atan(sa / w);
  };
  // g(u) strictly decreases from +inf (at u -> alpha+) to 2*sqrt(alpha) (as u -> +inf).
  double lo = alpha + 1e-12 * alpha;
  while (g(lo) < delta_lambda) lo = alpha + 0.1 * (lo - alpha);
  double hi = alpha + std::max(1.0, alpha);
  while (g(hi) > delta_lambda && hi < 1e14) hi = alpha + 2.0 * (hi - alpha);
  for (int it = 0; it < 100; ++it) {
    const double mid = 0.5 * (lo + hi);
    if (g(mid) > delta_lambda) lo = mid;
    else hi = mid;
  }
  return 0.5 * (lo + hi) / tau;
}

// Exact analytical steady pullback tracking lag for ShiftedQuadraticBasin when r < alpha / tau:
//   d_pb_eq(r) = sqrt(alpha) - sqrt(alpha - r * tau).
inline double compute_exact_quadratic_steady_lag(double alpha, double tau, double r) noexcept {
  if (!std::isfinite(alpha) || alpha <= 0.0 || !std::isfinite(tau) || tau <= 0.0 ||
      !std::isfinite(r) || r < 0.0 || r * tau >= alpha) {
    return std::numeric_limits<double>::quiet_NaN();
  }
  return std::sqrt(alpha) - std::sqrt(alpha - r * tau);
}

// ============================================================================
// Internal Model Equations, Quasistatic Branches & Adaptive RK4 Integrator
// ============================================================================

namespace detail {

inline bool validate_config(const RateTippingConfig& cfg, bool require_positive_rate) noexcept {
  if (require_positive_rate && (!std::isfinite(cfg.ramp_rate) || cfg.ramp_rate <= 0.0)) return false;
  if (!std::isfinite(cfg.lambda_start) || !std::isfinite(cfg.lambda_end) ||
      !std::isfinite(cfg.dt) || cfg.dt <= 0.0 ||
      !std::isfinite(cfg.post_ramp_relax_time) || cfg.post_ramp_relax_time < 0.0 ||
      cfg.max_steps <= 0) {
    return false;
  }
  switch (cfg.model) {
    case RateTippingModel::CompostBomb:
      return std::isfinite(cfg.cb_epsilon) && cfg.cb_epsilon > 0.0 &&
             std::isfinite(cfg.cb_alpha) && cfg.cb_alpha > 0.0 &&
             std::isfinite(cfg.cb_pi) && cfg.cb_pi > 0.0 &&
             std::isfinite(cfg.cb_r0) && cfg.cb_r0 > 0.0 &&
             std::isfinite(cfg.cb_kappa) && cfg.cb_kappa >= 0.0 &&
             std::isfinite(cfg.cb_escape_lag_T) && cfg.cb_escape_lag_T > 0.0 &&
             cfg.lambda_end > cfg.lambda_start;
    case RateTippingModel::ShiftedDoubleWell:
      return std::isfinite(cfg.dw_tau) && cfg.dw_tau > 0.0 &&
             std::isfinite(cfg.dw_mu0) && std::fabs(cfg.dw_mu0) < kCuspFoldConstant - 1e-6 &&
             cfg.lambda_end > cfg.lambda_start;
    case RateTippingModel::ShiftedQuadraticBasin:
      return std::isfinite(cfg.qb_tau) && cfg.qb_tau > 0.0 &&
             std::isfinite(cfg.qb_alpha) && cfg.qb_alpha > 0.0 &&
             cfg.lambda_end > cfg.lambda_start;
    case RateTippingModel::AmocRateRamp:
      return std::isfinite(cfg.amoc_eta1_start) && cfg.amoc_eta1_start > 0.0 &&
             std::isfinite(cfg.amoc_eta1_end) && cfg.amoc_eta1_end > 0.0 &&
             std::isfinite(cfg.amoc_eta2_start) && cfg.amoc_eta2_start >= 0.0 &&
             std::isfinite(cfg.amoc_eta2_end) && cfg.amoc_eta2_end >= 0.0 &&
             std::isfinite(cfg.amoc_eta3) && cfg.amoc_eta3 > 0.0 &&
             std::isfinite(cfg.amoc_tau_S) && cfg.amoc_tau_S > 0.0;
  }
  return false;
}

inline std::size_t state_dim(RateTippingModel m) noexcept {
  switch (m) {
    case RateTippingModel::CompostBomb:
    case RateTippingModel::AmocRateRamp:
      return 2;
    case RateTippingModel::ShiftedDoubleWell:
    case RateTippingModel::ShiftedQuadraticBasin:
      return 1;
  }
  return 1;
}

inline double ramp_span(const RateTippingConfig& cfg) noexcept {
  if (cfg.model == RateTippingModel::AmocRateRamp) return 1.0;
  return cfg.lambda_end - cfg.lambda_start;
}

inline double eval_lambda(const RateTippingConfig& cfg, double r, double t) noexcept {
  if (cfg.model == RateTippingModel::AmocRateRamp) {
    return std::clamp(r * t, 0.0, 1.0);
  }
  return std::min(cfg.lambda_start + r * t, cfg.lambda_end);
}

// Smoothly saturated Arrhenius soil respiration rate r(T) = r0*exp(a*T) / (1 + kappa*exp(a*T)).
inline double compost_respiration(const RateTippingConfig& cfg, double T) noexcept {
  const double u = std::clamp(cfg.cb_alpha * T, -60.0, 60.0);
  const double e = std::exp(u);
  return (cfg.cb_r0 * e) / (1.0 + cfg.cb_kappa * e);
}

// Exact roots of -y^3 + y + mu0 = 0 on the upper well (y > 1/sqrt(3)) and middle saddle.
inline std::pair<double, double> double_well_roots(double mu0) noexcept {
  auto f = [mu0](double y) noexcept { return -y * y * y + y + mu0; };
  // Upper stable root in [1/sqrt(3), 2.0]: f(1/sqrt(3)) > 0, f(2.0) < 0.
  double lo = 1.0 / std::sqrt(3.0), hi = 2.0;
  for (int it = 0; it < 80; ++it) {
    const double mid = 0.5 * (lo + hi);
    if (f(mid) > 0.0) lo = mid;
    else hi = mid;
  }
  const double y_upper = 0.5 * (lo + hi);

  // Middle unstable saddle in [-1/sqrt(3), +1/sqrt(3)]: f(-1/sqrt(3)) < 0, f(+1/sqrt(3)) > 0.
  lo = -1.0 / std::sqrt(3.0);
  hi = 1.0 / std::sqrt(3.0);
  for (int it = 0; it < 80; ++it) {
    const double mid = 0.5 * (lo + hi);
    if (f(mid) < 0.0) lo = mid;
    else hi = mid;
  }
  const double y_saddle = 0.5 * (lo + hi);
  return {y_upper, y_saddle};
}

// Exact Stommel ON-branch equilibrium (T*, S*) at parameter progress s in [0, 1].
// Returns false if no positive-q ON stable equilibrium exists (i.e. past static fold).
inline bool stommel_on_equilibrium(const RateTippingConfig& cfg,
                                   double s,
                                   double& T_out,
                                   double& S_out,
                                   double& q_saddle_out) noexcept {
  const double e1 = cfg.amoc_eta1_start + s * (cfg.amoc_eta1_end - cfg.amoc_eta1_start);
  const double e2 = cfg.amoc_eta2_start + s * (cfg.amoc_eta2_end - cfg.amoc_eta2_start);
  const double e3 = cfg.amoc_eta3;

  // ON branch satisfies g(q) = (e3 + q)*(e1/(1 + q) - q) - e2 = 0 for q > 0.
  auto g = [e1, e2, e3](double q) noexcept {
    return (e3 + q) * (e1 / (1.0 + q) - q) - e2;
  };
  // Golden-section search for maximum of g(q) on [0, q_max] where e1/(1+q) - q = 0.
  const double q_max = 0.5 * (-1.0 + std::sqrt(1.0 + 4.0 * e1));
  const double phi = 0.5 * (std::sqrt(5.0) - 1.0);
  double l = 0.0, r = q_max;
  double m1 = r - phi * (r - l), m2 = l + phi * (r - l);
  double f1 = g(m1), f2 = g(m2);
  for (int it = 0; it < 70; ++it) {
    if (f1 > f2) {
      r = m2; m2 = m1; f2 = f1;
      m1 = r - phi * (r - l); f1 = g(m1);
    } else {
      l = m1; m1 = m2; f1 = f2;
      m2 = l + phi * (r - l); f2 = g(m2);
    }
  }
  const double q_fold = 0.5 * (l + r);
  const double g_fold = g(q_fold);
  if (g_fold <= 1e-10) return false;

  // Stable ON root lies in (q_fold, q_max]: g(q_fold) > 0, g(q_max) = -e2 <= 0.
  double lo = q_fold, hi = q_max;
  for (int it = 0; it < 80; ++it) {
    const double mid = 0.5 * (lo + hi);
    if (g(mid) > 0.0) lo = mid;
    else hi = mid;
  }
  const double q_on = 0.5 * (lo + hi);

  // Unstable saddle (if bistable, g(0) < 0) lies in [0, q_fold).
  if (g(0.0) < 0.0) {
    double slo = 0.0, shi = q_fold;
    for (int it = 0; it < 60; ++it) {
      const double mid = 0.5 * (slo + shi);
      if (g(mid) < 0.0) slo = mid;
      else shi = mid;
    }
    q_saddle_out = 0.5 * (slo + shi);
  } else {
    q_saddle_out = 0.0;
  }

  T_out = e1 / (1.0 + q_on);
  S_out = e2 / (e3 + q_on);
  return true;
}

// Compute frozen quasistatic equilibrium x*(lambda) and local stability (re_max_eig < 0).
inline bool quasistatic_equilibrium(const RateTippingConfig& cfg,
                                    double lam,
                                    std::vector<double>& x_eq_out,
                                    double& max_real_eig_out) {
  switch (cfg.model) {
    case RateTippingModel::CompostBomb: {
      const double T_star = lam + cfg.cb_pi;
      const double r_val = compost_respiration(cfg, T_star);
      const double C_star = cfg.cb_pi / std::max(r_val, 1e-30);
      x_eq_out = {T_star, C_star};

      // Exact 2x2 Jacobian at (T*, C*):
      //   J = [[(C* r'(T*) - 1)/eps, r(T*)/eps], [-C* r'(T*), -r(T*)]]
      //   where C* r'(T*) = alpha * Pi / (1 + kappa * exp(alpha * T*)).
      const double u = std::clamp(cfg.cb_alpha * T_star, -60.0, 60.0);
      const double c_rp = (cfg.cb_alpha * cfg.cb_pi) / (1.0 + cfg.cb_kappa * std::exp(u));
      const double tr = (c_rp - 1.0) / cfg.cb_epsilon - r_val;
      const double det = r_val / cfg.cb_epsilon;
      const double disc = tr * tr - 4.0 * det;
      max_real_eig_out = (disc >= 0.0) ? (0.5 * (tr + std::sqrt(disc))) : (0.5 * tr);
      return (det > 0.0 && max_real_eig_out < 0.0);
    }
    case RateTippingModel::ShiftedDoubleWell: {
      const auto [y_up, y_sad] = double_well_roots(cfg.dw_mu0);
      (void)y_sad;
      x_eq_out = {lam + y_up};
      max_real_eig_out = (-3.0 * y_up * y_up + 1.0) / cfg.dw_tau;
      return max_real_eig_out < 0.0;
    }
    case RateTippingModel::ShiftedQuadraticBasin: {
      const double sa = std::sqrt(cfg.qb_alpha);
      x_eq_out = {lam + sa};
      max_real_eig_out = (-2.0 * sa) / cfg.qb_tau;
      return max_real_eig_out < 0.0;
    }
    case RateTippingModel::AmocRateRamp: {
      double T_star = 0.0, S_star = 0.0, q_sad = 0.0;
      if (!stommel_on_equilibrium(cfg, lam, T_star, S_star, q_sad)) return false;
      x_eq_out = {T_star, S_star};
      // For q = T - S > 0:
      //   dT/dt = e1 - T*(1 + T - S)  => d/dT = -(1 + 2T - S), d/dS = +T
      //   dS/dt = e2 - S*(e3 + T - S) => d/dT = -S,            d/dS = -(e3 + T - 2S)
      const double j00 = -(1.0 + 2.0 * T_star - S_star);
      const double j01 = T_star;
      const double j10 = -S_star / cfg.amoc_tau_S;
      const double j11 = -(cfg.amoc_eta3 + T_star - 2.0 * S_star) / cfg.amoc_tau_S;
      const double tr = j00 + j11;
      const double det = j00 * j11 - j01 * j10;
      const double disc = tr * tr - 4.0 * det;
      max_real_eig_out = (disc >= 0.0) ? (0.5 * (tr + std::sqrt(disc))) : (0.5 * tr);
      return (det > 0.0 && max_real_eig_out < 0.0);
    }
  }
  return false;
}

inline void model_rhs(const RateTippingConfig& cfg,
                      const std::vector<double>& x,
                      double lam,
                      std::vector<double>& dx_out) {
  switch (cfg.model) {
    case RateTippingModel::CompostBomb: {
      const double T = x[0];
      const double C = std::max(0.0, x[1]);
      const double flux = C * compost_respiration(cfg, T);
      dx_out.resize(2);
      dx_out[0] = (flux - (T - lam)) / cfg.cb_epsilon;
      dx_out[1] = cfg.cb_pi - flux;
      break;
    }
    case RateTippingModel::ShiftedDoubleWell: {
      const double y = x[0] - lam;
      dx_out.resize(1);
      dx_out[0] = (-y * y * y + y + cfg.dw_mu0) / cfg.dw_tau;
      break;
    }
    case RateTippingModel::ShiftedQuadraticBasin: {
      const double y = x[0] - lam;
      dx_out.resize(1);
      dx_out[0] = (-y * y + cfg.qb_alpha) / cfg.qb_tau;
      break;
    }
    case RateTippingModel::AmocRateRamp: {
      const double T = x[0];
      const double S = x[1];
      const double q_abs = std::fabs(T - S);
      const double e1 = cfg.amoc_eta1_start + lam * (cfg.amoc_eta1_end - cfg.amoc_eta1_start);
      const double e2 = cfg.amoc_eta2_start + lam * (cfg.amoc_eta2_end - cfg.amoc_eta2_start);
      dx_out.resize(2);
      dx_out[0] = e1 - T * (1.0 + q_abs);
      dx_out[1] = (e2 - S * (cfg.amoc_eta3 + q_abs)) / cfg.amoc_tau_S;
      break;
    }
  }
}

// Verify zero static bifurcation across 65 frozen samples along the entire parameter path.
inline bool verify_zero_static_bifurcation(const RateTippingConfig& cfg,
                                           double& initial_relax_tau_out) {
  const double l0 = (cfg.model == RateTippingModel::AmocRateRamp) ? 0.0 : cfg.lambda_start;
  const double l1 = (cfg.model == RateTippingModel::AmocRateRamp) ? 1.0 : cfg.lambda_end;
  std::vector<double> x_eq;
  double max_re = 0.0;
  bool all_stable = true;
  constexpr int kSamples = 64;
  for (int k = 0; k <= kSamples; ++k) {
    const double lam = l0 + (l1 - l0) * static_cast<double>(k) / static_cast<double>(kSamples);
    if (!quasistatic_equilibrium(cfg, lam, x_eq, max_re) || max_re >= -1e-9) {
      all_stable = false;
    }
    if (k == 0) {
      initial_relax_tau_out = (max_re < -1e-12) ? (-1.0 / max_re) : 1.0;
    }
  }
  return all_stable;
}

struct SimulationTrace {
  bool ok = true;
  bool tipped = false;
  std::optional<double> escape_time;
  double peak_pullback_lag = 0.0;
  double peak_lag_time = 0.0;
  double final_pullback_lag = 0.0;
  std::vector<double> t;
  std::vector<double> lambda_series;
  std::vector<std::vector<double>> state_series;
  std::vector<std::vector<double>> quasistatic_series;
  std::vector<double> pullback_lag_series;
};

// Integrate one non-autonomous ramp simulation at ramp rate r with adaptive step-size
// substepping for crisp accuracy across both slow ramps and rapid compost-bomb spikes.
inline SimulationTrace run_single_ramp(const RateTippingConfig& cfg,
                                       double r,
                                       bool record_series,
                                       bool stop_on_escape) {
  SimulationTrace tr;
  const std::size_t dim = state_dim(cfg.model);
  const double lam0 = (cfg.model == RateTippingModel::AmocRateRamp) ? 0.0 : cfg.lambda_start;
  const double span = ramp_span(cfg);

  std::vector<double> x, x_eq;
  double max_re = 0.0;
  if (!quasistatic_equilibrium(cfg, lam0, x, max_re)) {
    tr.ok = false;
    return tr;
  }

  const double t_ramp = span / std::max(r, 1e-12);
  const double t_total = t_ramp + cfg.post_ramp_relax_time;

  // Choose base integration step h so both ramp resolution and fast dynamics stay accurate.
  double h_base = cfg.dt;
  if (cfg.model == RateTippingModel::CompostBomb) {
    h_base = std::min(h_base, 0.25 * cfg.cb_epsilon);
  }
  if (t_ramp > 0.0) {
    // Ensure at least 60 steps across the active ramp phase (capped below for huge r).
    h_base = std::min(h_base, std::max(t_ramp / 120.0, 1e-5));
  }
  // Ensure total step count remains bounded even for very slow ramps.
  const double min_h_for_cap = t_total / static_cast<double>(std::max(1000, cfg.max_steps));
  h_base = std::max(h_base, min_h_for_cap);

  const int n_steps = std::max(1, static_cast<int>(std::ceil(t_total / h_base - 1e-12)));
  const double h = t_total / static_cast<double>(n_steps);
  const int rec_stride =
      record_series ? std::max(1, n_steps / std::max(50, cfg.max_recorded_points)) : 0;

  double dw_saddle = 0.0;
  if (cfg.model == RateTippingModel::ShiftedDoubleWell) {
    dw_saddle = double_well_roots(cfg.dw_mu0).second;
  }
  const double qb_edge_offset =
      (cfg.model == RateTippingModel::ShiftedQuadraticBasin) ? std::sqrt(cfg.qb_alpha) : 0.0;

  auto check_escaped = [&](const std::vector<double>& state, double lam) -> bool {
    switch (cfg.model) {
      case RateTippingModel::CompostBomb: {
        const double T_star = lam + cfg.cb_pi;
        return (state[0] - T_star) > cfg.cb_escape_lag_T;
      }
      case RateTippingModel::ShiftedDoubleWell:
        return (state[0] - lam) < dw_saddle;
      case RateTippingModel::ShiftedQuadraticBasin:
        return (state[0] - lam) < -qb_edge_offset;
      case RateTippingModel::AmocRateRamp:
        return (state[0] - state[1]) < cfg.amoc_escape_q;
    }
    return false;
  };

  auto compute_lag = [&](const std::vector<double>& state,
                         double lam,
                         std::vector<double>& eq_out) -> double {
    double tmp_re = 0.0;
    if (!quasistatic_equilibrium(cfg, lam, eq_out, tmp_re)) {
      eq_out = state;
      return 0.0;
    }
    double d2 = 0.0;
    for (std::size_t i = 0; i < dim; ++i) {
      const double diff = state[i] - eq_out[i];
      d2 += diff * diff;
    }
    return std::sqrt(std::max(0.0, d2));
  };

  auto maybe_record = [&](double t_now, double lam_now, const std::vector<double>& state_now,
                          bool force_record) {
    const double lag = compute_lag(state_now, lam_now, x_eq);
    if (lag > tr.peak_pullback_lag) {
      tr.peak_pullback_lag = lag;
      tr.peak_lag_time = t_now;
    }
    tr.final_pullback_lag = lag;
    if (record_series && force_record) {
      tr.t.push_back(t_now);
      tr.lambda_series.push_back(lam_now);
      tr.state_series.push_back(state_now);
      tr.quasistatic_series.push_back(x_eq);
      tr.pullback_lag_series.push_back(lag);
    }
  };

  maybe_record(0.0, lam0, x, true);

  std::vector<double> k1(dim), k2(dim), k3(dim), k4(dim), xt(dim);
  double t_cur = 0.0;
  for (int step = 0; step < n_steps; ++step) {
    const double t_next = (step + 1 == n_steps) ? t_total : (static_cast<double>(step + 1) * h);
    const double dt_step = t_next - t_cur;

    // Adaptive substepping guard for stiff bursts (e.g. compost bomb spike or quadratic escape).
    model_rhs(cfg, x, eval_lambda(cfg, r, t_cur), k1);
    double max_rate = 0.0;
    for (std::size_t i = 0; i < dim; ++i) max_rate = std::max(max_rate, std::fabs(k1[i]));
    int sub = 1;
    if (max_rate * dt_step > 0.2) {
      sub = std::min(64, static_cast<int>(std::ceil((max_rate * dt_step) / 0.2)));
    }
    const double hs = dt_step / static_cast<double>(sub);

    bool abort_blowup = false;
    for (int s = 0; s < sub; ++s) {
      const double ts = t_cur + static_cast<double>(s) * hs;
      const double tm = ts + 0.5 * hs;
      const double te = ts + hs;
      const double l0 = eval_lambda(cfg, r, ts);
      const double lm = eval_lambda(cfg, r, tm);
      const double l1 = eval_lambda(cfg, r, te);

      model_rhs(cfg, x, l0, k1);
      for (std::size_t i = 0; i < dim; ++i) xt[i] = x[i] + 0.5 * hs * k1[i];
      model_rhs(cfg, xt, lm, k2);
      for (std::size_t i = 0; i < dim; ++i) xt[i] = x[i] + 0.5 * hs * k2[i];
      model_rhs(cfg, xt, lm, k3);
      for (std::size_t i = 0; i < dim; ++i) xt[i] = x[i] + hs * k3[i];
      model_rhs(cfg, xt, l1, k4);

      for (std::size_t i = 0; i < dim; ++i) {
        x[i] += (hs / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
        if (!std::isfinite(x[i]) || std::fabs(x[i]) > 1e6) {
          tr.tipped = true;
          if (!tr.escape_time.has_value()) tr.escape_time = te;
          abort_blowup = true;
          break;
        }
      }
      if (abort_blowup) break;

      if (!tr.tipped && check_escaped(x, l1)) {
        tr.tipped = true;
        tr.escape_time = te;
      }

      // Stop ShiftedQuadraticBasin cleanly once well past unstable basin edge to avoid -inf blowup.
      if (cfg.model == RateTippingModel::ShiftedQuadraticBasin &&
          (x[0] - l1) < -qb_edge_offset - 1.5) {
        tr.tipped = true;
        if (!tr.escape_time.has_value()) tr.escape_time = te;
        abort_blowup = true;
        break;
      }
    }

    t_cur = t_next;
    const double lam_now = eval_lambda(cfg, r, t_cur);
    if (!abort_blowup) {
      const bool do_rec =
          record_series && ((step + 1) % rec_stride == 0 || step + 1 == n_steps);
      maybe_record(t_cur, lam_now, x, do_rec);
    }

    if (abort_blowup || (stop_on_escape && tr.tipped)) break;
  }

  return tr;
}

}  // namespace detail

// ============================================================================
// 1. Exact Critical Ramp-Rate Finder (Adaptive Bracketing + Bisection)
// ============================================================================

inline CriticalRampRateReport find_critical_ramp_rate(const RateTippingConfig& cfg,
                                                      double rel_tol = 1e-7,
                                                      double r_min_hint = 1e-3,
                                                      double r_max_hint = 2.0) {
  CriticalRampRateReport rep;
  if (!detail::validate_config(cfg, false) || !std::isfinite(rel_tol) || rel_tol <= 0.0 ||
      !std::isfinite(r_min_hint) || r_min_hint <= 0.0 ||
      !std::isfinite(r_max_hint) || r_max_hint <= r_min_hint) {
    rep.ok = false;
    return rep;
  }

  double init_tau = 1.0;
  rep.zero_static_bifurcation_verified = detail::verify_zero_static_bifurcation(cfg, init_tau);

  auto tips_at = [&](double r) -> bool {
    ++rep.total_simulations;
    const auto tr = detail::run_single_ramp(cfg, r, false, true);
    return tr.tipped;
  };

  // Adaptive exponential bracketing for r_lo (safe) < r_crit < r_hi (tipped).
  double r_lo = r_min_hint;
  double r_hi = r_max_hint;

  int guard = 0;
  while (tips_at(r_lo) && guard < 35) {
    r_hi = r_lo;
    r_lo *= 0.25;
    ++guard;
  }
  if (guard >= 35) {
    // Even ultra-slow rate tips (e.g. static bifurcation along path).
    rep.has_critical_rate = true;
    rep.r_crit = r_lo;
    rep.r_lower_safe = 0.0;
    rep.r_upper_tipped = r_lo;
    rep.relative_bracket_width = 1.0;
    return rep;
  }

  guard = 0;
  while (!tips_at(r_hi) && guard < 30) {
    r_lo = r_hi;
    r_hi *= 2.5;
    ++guard;
    if (r_hi > 1e6) {
      rep.has_critical_rate = false;
      rep.r_crit = std::numeric_limits<double>::infinity();
      rep.r_lower_safe = r_lo;
      rep.r_upper_tipped = std::numeric_limits<double>::infinity();
      return rep;
    }
  }

  if (!tips_at(r_hi)) {
    rep.has_critical_rate = false;
    rep.r_crit = std::numeric_limits<double>::infinity();
    return rep;
  }

  // High-precision bisection locating r_crit to relative tolerance rel_tol.
  const double target_tol = std::clamp(rel_tol, 1e-12, 1e-2);
  for (int it = 0; it < 64; ++it) {
    const double mid = 0.5 * (r_lo + r_hi);
    const double rel_w = (r_hi - r_lo) / std::max(mid, 1e-15);
    if (rel_w <= target_tol) break;
    if (tips_at(mid)) r_hi = mid;
    else r_lo = mid;
    ++rep.bisection_iterations;
  }

  rep.has_critical_rate = true;
  rep.r_lower_safe = r_lo;
  rep.r_upper_tipped = r_hi;
  rep.r_crit = 0.5 * (r_lo + r_hi);
  rep.relative_bracket_width = (r_hi - r_lo) / std::max(rep.r_crit, 1e-15);
  return rep;
}

// ============================================================================
// 2. Pullback-Attractor Tracking & Early Divergence Diagnostic
// ============================================================================

inline RateTippingReport analyze_rate_induced_tipping(const RateTippingConfig& cfg,
                                                      double rel_tol = 1e-7) {
  RateTippingReport rep;
  if (!detail::validate_config(cfg, true) || !std::isfinite(rel_tol) || rel_tol <= 0.0) {
    rep.ok = false;
    return rep;
  }

  rep.model = cfg.model;
  rep.ramp_rate = cfg.ramp_rate;

  double model_tau = 1.0;
  rep.zero_static_bifurcation_verified = detail::verify_zero_static_bifurcation(cfg, model_tau);
  rep.model_relaxation_tau = model_tau;

  // Locate critical ramp rate r_crit via adaptive bracketing + bisection.
  const auto crit = find_critical_ramp_rate(cfg, rel_tol);
  if (!crit.ok) {
    rep.ok = false;
    return rep;
  }
  rep.has_critical_rate = crit.has_critical_rate;
  rep.r_crit = crit.r_crit;

  // Run full recorded pullback-tracking trajectory at cfg.ramp_rate.
  const auto tr = detail::run_single_ramp(cfg, cfg.ramp_rate, true, false);
  if (!tr.ok) {
    rep.ok = false;
    return rep;
  }

  rep.tipped = tr.tipped;
  rep.escape_time = tr.escape_time;
  rep.peak_pullback_lag = tr.peak_pullback_lag;
  rep.peak_lag_time = tr.peak_lag_time;
  rep.final_pullback_lag = tr.final_pullback_lag;
  rep.t = tr.t;
  rep.lambda_series = tr.lambda_series;
  rep.state_series = tr.state_series;
  rep.quasistatic_series = tr.quasistatic_series;
  rep.pullback_lag_series = tr.pullback_lag_series;

  // Compute R-tipping safety margin M_R = r / r_crit and status classification.
  if (rep.has_critical_rate && std::isfinite(rep.r_crit) && rep.r_crit > 1e-15) {
    rep.safety_margin_ratio = cfg.ramp_rate / rep.r_crit;
    const double tau_scale =
        (std::isfinite(cfg.physical_relaxation_tau) && cfg.physical_relaxation_tau > 0.0)
            ? (model_tau / cfg.physical_relaxation_tau)
            : 1.0;
    rep.max_safe_forcing_rate = 0.8 * rep.r_crit * tau_scale;
  } else {
    rep.safety_margin_ratio = 0.0;
    rep.max_safe_forcing_rate = std::numeric_limits<double>::infinity();
  }

  if (rep.tipped || rep.safety_margin_ratio >= 1.0) {
    rep.status = RateTippingStatus::RateTipped;
  } else if (rep.safety_margin_ratio >= 0.8) {
    rep.status = RateTippingStatus::NearRateThreshold;
  } else {
    rep.status = RateTippingStatus::SafeTracking;
  }

  return rep;
}

}  // namespace climate::rtipping
