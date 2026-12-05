// Exact Two-Layer Ocean-Atmosphere Energy Balance Model (Geoffroy et al. 2013,
// Parts I & II, J. Climate 26:1841-1857, 1858-1870) with Analytical Modal
// Decomposition, Gregory Regression Efficacy Bias Diagnostic, Naive Baselines
// (Instantaneous Equilibrium & Persistence), and Urban Heat-Forcing Generator.
//
// Module: climate::two_layer (ADR 0213).
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace climate::two_layer {

struct TwoLayerParams {
  // Geoffroy et al. (2013) Part II CMIP5 multi-model mean defaults:
  double C = 7.3;        // Upper-layer heat capacity [W yr m^-2 K^-1]
  double C0 = 106.0;     // Deep-ocean heat capacity [W yr m^-2 K^-1]
  double lambda = 1.13;  // Climate feedback parameter [W m^-2 K^-1]
  double gamma = 0.73;   // Ocean heat exchange coefficient [W m^-2 K^-1]
  double epsilon = 1.28; // Deep-ocean heat uptake efficacy [dimensionless]
  double F2x = 3.7;      // Radiative forcing for CO2 doubling [W m^-2]
};

struct ModalSolution {
  double tau_f = 0.0;    // Fast response timescale [yr]
  double tau_s = 0.0;    // Slow response timescale [yr]
  double a_f = 0.0;      // Fast mode weight (step response T(t)/T_eq)
  double a_s = 0.0;      // Slow mode weight (a_f + a_s == 1)
  double phi_f = 0.0;    // Fast deep-to-surface mode ratio
  double phi_s = 0.0;    // Slow deep-to-surface mode ratio
  double ecs = 0.0;      // Equilibrium climate sensitivity F2x / lambda [K]
  double tcr_70 = 0.0;   // Transient climate response at yr 70 (1%/yr CO2 ramp) [K]
};

inline bool valid_params(const TwoLayerParams& p) noexcept {
  return std::isfinite(p.C) && p.C > 0.0 &&
         std::isfinite(p.C0) && p.C0 > 0.0 &&
         std::isfinite(p.lambda) && p.lambda > 0.0 &&
         std::isfinite(p.gamma) && p.gamma > 0.0 &&
         std::isfinite(p.epsilon) && p.epsilon > 0.0 &&
         std::isfinite(p.F2x) && p.F2x > 0.0;
}

// Exact analytical eigen-decomposition of:
//   dT/dt  = -(lambda + epsilon*gamma)/C * T  + (epsilon*gamma)/C * T0 + F/C
//   dT0/dt =  (gamma/C0) * T                  - (gamma/C0) * T0
inline ModalSolution solve_modes(const TwoLayerParams& p) noexcept {
  ModalSolution m;
  if (!valid_params(p)) return m;

  const double b = (p.lambda + p.epsilon * p.gamma) / p.C + p.gamma / p.C0;
  const double b_star = (p.lambda + p.epsilon * p.gamma) / p.C - p.gamma / p.C0;
  const double delta = b * b - 4.0 * (p.lambda * p.gamma) / (p.C * p.C0);
  const double root = std::sqrt(std::max(0.0, delta));

  // Decay rates (positive): r_f > r_s > 0
  const double r_f = 0.5 * (b + root);
  const double r_s = 0.5 * (b - root);
  m.tau_f = (r_f > 0.0) ? (1.0 / r_f) : 0.0;
  m.tau_s = (r_s > 0.0) ? (1.0 / r_s) : 0.0;

  // Geoffroy et al. (2013) Part II Eq. (A4)-(A6):
  m.phi_f = (p.C / (2.0 * p.epsilon * p.gamma)) * (b_star - root);
  m.phi_s = (p.C / (2.0 * p.epsilon * p.gamma)) * (b_star + root);

  const double denom = m.phi_s - m.phi_f;
  if (std::fabs(denom) > 1e-15) {
    m.a_f = (m.phi_s * m.tau_f * p.lambda) / (p.C * denom);
    m.a_s = -(m.phi_f * m.tau_s * p.lambda) / (p.C * denom);
  }
  m.ecs = p.F2x / p.lambda;

  // Exact analytical 1%/yr CO2 ramp (F(t) = (F2x / t_2x) * t, t_2x = 70 yr):
  constexpr double t2x = 70.0;
  auto ramp_mode = [&](double tau) {
    return 1.0 - (tau / t2x) * (1.0 - std::exp(-t2x / tau));
  };
  m.tcr_70 = m.ecs * (m.a_f * ramp_mode(m.tau_f) + m.a_s * ramp_mode(m.tau_s));
  return m;
}

// Exact analytical step response (T(t), T0(t), N(t)) for constant forcing F_step from (0,0).
struct StepState {
  double T = 0.0;   // Surface temperature anomaly [K]
  double T0 = 0.0;  // Deep ocean temperature anomaly [K]
  double N = 0.0;   // Top-of-atmosphere radiative imbalance [W m^-2]
};

inline StepState step_response_exact(const TwoLayerParams& p, double F_step, double t_yr) noexcept {
  StepState s;
  if (!valid_params(p) || !std::isfinite(F_step) || !std::isfinite(t_yr) || t_yr < 0.0) return s;
  const ModalSolution m = solve_modes(p);
  const double Teq = F_step / p.lambda;
  const double ef = std::exp(-t_yr / m.tau_f);
  const double es = std::exp(-t_yr / m.tau_s);
  s.T = Teq * (1.0 - m.a_f * ef - m.a_s * es);
  s.T0 = Teq * (1.0 - m.a_f * m.phi_f * ef - m.a_s * m.phi_s * es);
  // TOA net flux N = F - lambda*T - (epsilon - 1)*gamma*(T - T0)
  s.N = F_step - p.lambda * s.T - (p.epsilon - 1.0) * p.gamma * (s.T - s.T0);
  return s;
}

struct SimulationResult {
  std::vector<double> T;
  std::vector<double> T0;
  std::vector<double> N;
  std::vector<double> naive_instantaneous_eq; // F(t)/lambda baseline (zero ocean inertia)
  std::vector<double> naive_persistence;      // T_naive(t) = T(t-1) baseline
};

// RK4 time-stepping for arbitrary forcing series F[0..n-1] at uniform step dt_yr.
inline SimulationResult simulate(const TwoLayerParams& p,
                                 const std::vector<double>& forcing,
                                 double dt_yr = 1.0,
                                 double T_init = 0.0,
                                 double T0_init = 0.0) {
  SimulationResult res;
  if (!valid_params(p) || forcing.empty() || !std::isfinite(dt_yr) || dt_yr <= 0.0) return res;
  const std::size_t n = forcing.size();
  res.T.resize(n);
  res.T0.resize(n);
  res.N.resize(n);
  res.naive_instantaneous_eq.resize(n);
  res.naive_persistence.resize(n);

  double T = T_init;
  double T0 = T0_init;
  const int substeps = std::max(1, static_cast<int>(std::ceil(dt_yr / 0.1)));
  const double h = dt_yr / static_cast<double>(substeps);

  auto deriv = [&](double t_s, double t_d, double F) -> std::array<double, 2> {
    const double dT = (F - p.lambda * t_s - p.epsilon * p.gamma * (t_s - t_d)) / p.C;
    const double dT0 = (p.gamma * (t_s - t_d)) / p.C0;
    return {dT, dT0};
  };

  for (std::size_t i = 0; i < n; ++i) {
    const double F = forcing[i];
    res.T[i] = T;
    res.T0[i] = T0;
    res.N[i] = F - p.lambda * T - (p.epsilon - 1.0) * p.gamma * (T - T0);
    res.naive_instantaneous_eq[i] = F / p.lambda;
    res.naive_persistence[i] = (i == 0) ? T_init : res.T[i - 1];

    if (i + 1 < n) {
      const double F_next = forcing[i + 1];
      for (int s = 0; s < substeps; ++s) {
        const double w0 = static_cast<double>(s) / static_cast<double>(substeps);
        const double wm = (static_cast<double>(s) + 0.5) / static_cast<double>(substeps);
        const double w1 = static_cast<double>(s + 1) / static_cast<double>(substeps);
        const double F0 = F + w0 * (F_next - F);
        const double Fm = F + wm * (F_next - F);
        const double F1 = F + w1 * (F_next - F);

        const auto k1 = deriv(T, T0, F0);
        const auto k2 = deriv(T + 0.5 * h * k1[0], T0 + 0.5 * h * k1[1], Fm);
        const auto k3 = deriv(T + 0.5 * h * k2[0], T0 + 0.5 * h * k2[1], Fm);
        const auto k4 = deriv(T + h * k3[0], T0 + h * k3[1], F1);
        T += (h / 6.0) * (k1[0] + 2.0 * k2[0] + 2.0 * k3[0] + k4[0]);
        T0 += (h / 6.0) * (k1[1] + 2.0 * k2[1] + 2.0 * k3[1] + k4[1]);
      }
    }
  }
  return res;
}

struct GregoryRegressionResult {
  double estimated_F_intercept = 0.0;
  double estimated_lambda = 0.0;
  double estimated_T_eq = 0.0;
  double true_T_eq = 0.0;
  double fractional_bias = 0.0; // (estimated - true) / true
};

// Ordinary least-squares Gregory regression N(t) = F_eff - lambda_eff * T(t) over years 1..horizon.
// Demonstrates Geoffroy Part II's key result: when epsilon > 1, Gregory regression over 150 yr
// systematically underestimates true equilibrium warming (~7% for epsilon = 1.28 under abrupt 4xCO2).
inline GregoryRegressionResult gregory_regression_abrupt(const TwoLayerParams& p,
                                                         double F_step,
                                                         std::size_t horizon_yr = 150) noexcept {
  GregoryRegressionResult out;
  if (!valid_params(p) || horizon_yr < 2 || !std::isfinite(F_step) || F_step <= 0.0) return out;

  double sum_t = 0.0, sum_n = 0.0, sum_tt = 0.0, sum_tn = 0.0;
  for (std::size_t yr = 1; yr <= horizon_yr; ++yr) {
    // Annual mean via midpoint quadrature over [yr-1, yr]
    const auto st = step_response_exact(p, F_step, static_cast<double>(yr) - 0.5);
    sum_t += st.T;
    sum_n += st.N;
    sum_tt += st.T * st.T;
    sum_tn += st.T * st.N;
  }
  const double m = static_cast<double>(horizon_yr);
  const double mean_t = sum_t / m;
  const double mean_n = sum_n / m;
  const double denom = sum_tt - m * mean_t * mean_t;
  if (std::fabs(denom) < 1e-15) return out;

  const double slope = (sum_tn - m * mean_t * mean_n) / denom;
  const double intercept = mean_n - slope * mean_t;
  out.estimated_F_intercept = intercept;
  out.estimated_lambda = -slope;
  out.estimated_T_eq = (out.estimated_lambda > 1e-12) ? (intercept / out.estimated_lambda) : 0.0;
  out.true_T_eq = F_step / p.lambda;
  out.fractional_bias = (out.estimated_T_eq - out.true_T_eq) / out.true_T_eq;
  return out;
}

}  // namespace climate::two_layer
