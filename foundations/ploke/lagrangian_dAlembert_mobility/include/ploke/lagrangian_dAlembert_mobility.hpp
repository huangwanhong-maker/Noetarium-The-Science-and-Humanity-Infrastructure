#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ploke::lagrangian_dAlembert_mobility {

// Vaquero del Pino et al. (arXiv:2510.01787) Variational Lagrange-d'Alembert Stochastic Thermodynamics
// coupled with Lagrangian Urban Population Redistribution Dynamics:
// Coordinates (q, v, S) with L = (1/2) m v^2 - (1/2) k q^2 and nonholonomic constraint T_env * dS/dt = gamma * v^2.
// - Mechanical energy: E(t) = (1/2) m v(t)^2 + (1/2) k q(t)^2, dE/dt = -gamma v(t)^2 <= 0
// - First Law Total Thermo-Mechanical Energy: U(t) = E(t) + T_env * S(t) = E(0) identically!
// - Exact Critical Damping Threshold: gamma_crit = 2 * sqrt(m * k)
// - Asymptotic Entropy Produced (t -> inf): Delta S_inf = E(0) / T_env.
struct LagrangeDAlembertAudit {
  double mass_m = 1.0;
  double stiffness_k = 4.0;
  double damping_gamma = 4.0;  // Critically damped at m=1, k=4 => gamma_crit = 4.0!
  double env_temp = 2.0;
  double init_q0 = 3.0;

  double init_energy_E0 = 0.0;        // (1/2) * k * q0^2 = 18.0
  double critical_gamma = 0.0;        // 2 * sqrt(m * k) = 4.0
  double damping_ratio_zeta = 0.0;    // gamma / (2 * sqrt(m * k))
  double asymptotic_entropy_dS = 0.0; // E0 / T_env = 9.0

  double final_q = 0.0;
  double final_energy = 0.0;
  double final_entropy = 0.0;
  double first_law_conservation_err = 0.0;  // max_t |E(t) + T_env*S(t) - E0|
  bool second_law_monotone = false;
  bool critically_damped_regime = false;

  std::vector<double> time_axis;
  std::vector<double> q_trajectory;
  std::vector<double> energy_trajectory;
  std::vector<double> entropy_heat_trajectory;  // T_env * S(t)
};

inline LagrangeDAlembertAudit audit_lagrangian_dAlembert(double mass_m = 1.0,
                                                         double stiffness_k = 4.0,
                                                         double damping_gamma = 4.0,
                                                         double env_temp = 2.0,
                                                         double init_q0 = 3.0) {
  LagrangeDAlembertAudit rep{};
  rep.mass_m = std::clamp(mass_m, 0.25, 4.0);
  rep.stiffness_k = std::clamp(stiffness_k, 0.50, 9.0);
  rep.damping_gamma = std::clamp(damping_gamma, 0.25, 12.0);
  rep.env_temp = std::clamp(env_temp, 0.50, 5.0);
  rep.init_q0 = std::clamp(init_q0, 0.50, 6.0);

  rep.init_energy_E0 = 0.5 * rep.stiffness_k * rep.init_q0 * rep.init_q0;
  rep.critical_gamma = 2.0 * std::sqrt(rep.mass_m * rep.stiffness_k);
  rep.damping_ratio_zeta = rep.damping_gamma / rep.critical_gamma;
  rep.asymptotic_entropy_dS = rep.init_energy_E0 / rep.env_temp;
  rep.critically_damped_regime = (std::abs(rep.damping_ratio_zeta - 1.0) < 0.05);

  // Exact analytical solution (q(t), v(t)) starting from q(0)=q0, v(0)=0, S(0)=0:
  const double alpha = rep.damping_gamma / (2.0 * rep.mass_m);
  const double w0_sq = rep.stiffness_k / rep.mass_m;
  const double disc = alpha * alpha - w0_sq;

  auto eval_qv = [&](double t) -> std::pair<double, double> {
    if (std::abs(disc) < 1e-10) {
      // Critically damped exact closed form: q(t) = q0 * (1 + alpha*t) * exp(-alpha*t), v(t) = -q0 * alpha^2 * t * exp(-alpha*t)
      const double e = std::exp(-alpha * t);
      return {rep.init_q0 * (1.0 + alpha * t) * e, -rep.init_q0 * alpha * alpha * t * e};
    } else if (disc < 0.0) {
      // Underdamped exact closed form
      const double wd = std::sqrt(-disc);
      const double e = std::exp(-alpha * t);
      const double c = std::cos(wd * t);
      const double s = std::sin(wd * t);
      const double q = rep.init_q0 * e * (c + (alpha / wd) * s);
      const double v = -rep.init_q0 * e * ((w0_sq / wd) * s);
      return {q, v};
    } else {
      // Overdamped exact closed form
      const double beta = std::sqrt(disc);
      const double r1 = -alpha + beta;
      const double r2 = -alpha - beta;
      const double c1 = rep.init_q0 * (-r2) / (r1 - r2);
      const double c2 = rep.init_q0 * r1 / (r1 - r2);
      const double e1 = std::exp(r1 * t);
      const double e2 = std::exp(r2 * t);
      return {c1 * e1 + c2 * e2, c1 * r1 * e1 + c2 * r2 * e2};
    }
  };

  // Exact Simpson quadrature of T_env * S(t) = int_0^t gamma * v(s)^2 ds (with 200 sub-intervals per unit time)
  double max_err = 0.0;
  bool monotone = true;
  double prev_S = 0.0;
  double cum_Q = 0.0;
  const int n_out = 10;
  const double dt_out = 0.4;  // t in [0, 4.0]
  const int sub = 500;
  const double h = dt_out / static_cast<double>(sub);

  for (int i = 0; i <= n_out; ++i) {
    const double t = dt_out * static_cast<double>(i);
    if (i > 0) {
      const double t_prev = dt_out * static_cast<double>(i - 1);
      for (int s = 0; s < sub; ++s) {
        const double ta = t_prev + h * static_cast<double>(s);
        const double tm = ta + 0.5 * h;
        const double tb = ta + h;
        const double va = eval_qv(ta).second;
        const double vm = eval_qv(tm).second;
        const double vb = eval_qv(tb).second;
        cum_Q += (h / 6.0) * rep.damping_gamma * (va * va + 4.0 * vm * vm + vb * vb);
      }
    }
    const auto [qt, vt] = eval_qv(t);
    const double Et = 0.5 * rep.mass_m * vt * vt + 0.5 * rep.stiffness_k * qt * qt;
    const double St = cum_Q / rep.env_temp;
    if (St < prev_S - 1e-13) monotone = false;
    prev_S = St;
    max_err = std::max(max_err, std::abs((Et + rep.env_temp * St) - rep.init_energy_E0));
    rep.time_axis.push_back(t);
    rep.q_trajectory.push_back(qt);
    rep.energy_trajectory.push_back(Et);
    rep.entropy_heat_trajectory.push_back(rep.env_temp * St);
    if (i == n_out) {
      rep.final_q = qt;
      rep.final_energy = Et;
      rep.final_entropy = St;
    }
  }
  rep.first_law_conservation_err = max_err;
  rep.second_law_monotone = monotone;
  return rep;
}

}  // namespace ploke::lagrangian_dAlembert_mobility
