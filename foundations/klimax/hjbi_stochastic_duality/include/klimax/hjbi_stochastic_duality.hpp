#pragma once

// klimax::hjbi_stochastic_duality — Risk-Sensitive Hamilton-Jacobi-Bellman-Isaacs (HJBI)
// Differential Games, Whittle-Glover-Doyle Neurotic Breakdown, and Exact Hopf-Cole /
// Kappen-Fleming Path-Integral Linearization & Donsker-Varadhan Variational Duality.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace klimax::hjbi_stochastic_duality {

struct HjbiRiccatiReport {
  double a = 0.0;
  double b = 0.0;
  double d = 0.0;
  double q = 0.0;
  double r = 0.0;
  double gamma = 0.0;
  double theta_ambiguity = 0.0;      // 1 / gamma^2
  double gamma_crit = 0.0;           // d * sqrt(r) / b
  double gamma_margin = 0.0;         // gamma - gamma_crit
  double effective_authority = 0.0;  // Gamma = b^2/r - d^2/gamma^2
  bool stabilizing_exists = false;
  double p_riccati = 0.0;            // stabilizing positive root of q + 2aP - Gamma P^2 = 0
  double p_lqr_neutral = 0.0;        // risk-neutral limit gamma -> infinity
  double robustness_inflation = 0.0; // p_riccati / p_lqr_neutral >= 1
  double control_gain_ku = 0.0;      // (b/r) * P
  double adversary_gain_kw = 0.0;    // (d/gamma^2) * P
  double closed_loop_drift = 0.0;    // a - Gamma * P = -sqrt(a^2 + q*Gamma)
  double riccati_residual = 0.0;     // |q + 2aP - Gamma P^2|
  std::vector<double> gamma_sweep;
  std::vector<double> p_sweep;
};

[[nodiscard]] inline HjbiRiccatiReport solve_hjbi_riccati(
    double a,
    double b,
    double d,
    double q,
    double r,
    double gamma) {
  HjbiRiccatiReport rep;
  rep.a = a;
  rep.b = b;
  rep.d = d;
  rep.q = q;
  rep.r = r;
  rep.gamma = gamma;
  rep.theta_ambiguity = (gamma > 0.0) ? (1.0 / (gamma * gamma)) : std::numeric_limits<double>::infinity();
  rep.gamma_crit = (b > 0.0 && r > 0.0) ? (d * std::sqrt(r) / b) : 0.0;
  rep.gamma_margin = gamma - rep.gamma_crit;

  const double gamma_lqr = (b * b) / r;
  rep.p_lqr_neutral = (a + std::sqrt(a * a + q * gamma_lqr)) / gamma_lqr;

  const double eff = gamma_lqr - (d * d) / (gamma * gamma);
  rep.effective_authority = eff;
  if (eff > 1e-12) {
    rep.stabilizing_exists = true;
    const double disc = std::sqrt(a * a + q * eff);
    rep.p_riccati = (a + disc) / eff;
    rep.robustness_inflation = rep.p_riccati / rep.p_lqr_neutral;
    rep.control_gain_ku = (b / r) * rep.p_riccati;
    rep.adversary_gain_kw = (d / (gamma * gamma)) * rep.p_riccati;
    rep.closed_loop_drift = a - eff * rep.p_riccati;
    rep.riccati_residual = std::abs(q + 2.0 * a * rep.p_riccati - eff * rep.p_riccati * rep.p_riccati);
  } else {
    rep.stabilizing_exists = false;
    rep.p_riccati = std::numeric_limits<double>::infinity();
    rep.robustness_inflation = std::numeric_limits<double>::infinity();
  }

  // Sweep gamma from 1.06 * gamma_crit up to 3.5 * gamma_crit to trace neurotic blowup curve
  const double g_base = std::max(rep.gamma_crit, 1e-6);
  const std::vector<double> mults = {1.06, 1.12, 1.20, 1.35, 1.55, 1.85, 2.25, 2.80, 3.50};
  rep.gamma_sweep.reserve(mults.size());
  rep.p_sweep.reserve(mults.size());
  for (double m : mults) {
    const double g = m * g_base;
    const double e = gamma_lqr - (d * d) / (g * g);
    const double p = (a + std::sqrt(a * a + q * e)) / e;
    rep.gamma_sweep.push_back(g);
    rep.p_sweep.push_back(p);
  }
  return rep;
}

struct HopfColeDualityReport {
  std::size_t n_states = 0;
  std::size_t horizon = 0;
  double temperature_lambda = 1.0;
  std::vector<double> value_hopf_cole;      // V_0(i) = -lambda * ln(psi_0(i))
  std::vector<double> value_bellman;        // Independent nonlinear KL-Bellman backward recursion
  std::vector<double> value_variational;    // Independent Donsker-Varadhan E_P*[cost + lambda KL(P*||P0)]
  std::vector<double> value_passive;        // Uncontrolled passive chain cost J_0(P0)
  std::vector<double> desirability_psi0;    // Linear Feynman-Kac desirability psi_0(i)
  double max_hopf_bellman_err = 0.0;        // max_i |V_HC(i) - V_Bellman(i)|
  double max_variational_duality_err = 0.0; // max_i |V_HC(i) - J_var(i)|
  double passive_cost_s0 = 0.0;
  double optimal_cost_s0 = 0.0;
  double control_savings_s0 = 0.0;          // passive_cost_s0 - optimal_cost_s0 >= 0
  double kl_control_effort_s0 = 0.0;        // Total expected KL effort from state 0
  bool duality_verified = false;
};

[[nodiscard]] inline HopfColeDualityReport solve_hopf_cole_lmdp(
    const std::vector<std::vector<double>>& p0,
    const std::vector<double>& stage_cost,
    const std::vector<double>& terminal_cost,
    double lambda,
    std::size_t horizon) {
  HopfColeDualityReport rep;
  const std::size_t n = p0.size();
  rep.n_states = n;
  rep.horizon = horizon;
  rep.temperature_lambda = lambda;
  if (n == 0 || lambda <= 0.0) return rep;

  // 1. Exact linear Hopf-Cole desirability propagation: psi_t(i) = exp(-l_i/lam) sum_j P0(i,j) psi_{t+1}(j)
  std::vector<std::vector<double>> psi(horizon + 1, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    psi[horizon][i] = std::exp(-terminal_cost[i] / lambda);
  }
  for (std::size_t step = horizon; step > 0; --step) {
    const std::size_t t = step - 1;
    for (std::size_t i = 0; i < n; ++i) {
      double acc = 0.0;
      for (std::size_t j = 0; j < n; ++j) {
        acc += p0[i][j] * psi[t + 1][j];
      }
      psi[t][i] = std::exp(-stage_cost[i] / lambda) * acc;
    }
  }

  rep.desirability_psi0 = psi[0];
  rep.value_hopf_cole.resize(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    rep.value_hopf_cole[i] = -lambda * std::log(std::max(psi[0][i], 1e-300));
  }

  // 2. Independent nonlinear Bellman-KL recursion: V_t(i) = l_i - lambda * ln sum_j P0(i,j) exp(-V_{t+1}(j)/lam)
  std::vector<double> v_next = terminal_cost;
  for (std::size_t step = horizon; step > 0; --step) {
    std::vector<double> v_curr(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      double min_v = std::numeric_limits<double>::infinity();
      for (std::size_t j = 0; j < n; ++j) {
        if (p0[i][j] > 0.0 && v_next[j] < min_v) min_v = v_next[j];
      }
      double sum_exp = 0.0;
      for (std::size_t j = 0; j < n; ++j) {
        if (p0[i][j] > 0.0) {
          sum_exp += p0[i][j] * std::exp(-(v_next[j] - min_v) / lambda);
        }
      }
      v_curr[i] = stage_cost[i] + min_v - lambda * std::log(std::max(sum_exp, 1e-300));
    }
    v_next = std::move(v_curr);
  }
  rep.value_bellman = v_next;

  // 3. Independent Donsker-Varadhan Variational Evaluation under exponentially tilted policy P_t*
  std::vector<double> j_var = terminal_cost;
  std::vector<double> kl_acc(n, 0.0);
  std::vector<double> j_pass = terminal_cost;
  for (std::size_t step = horizon; step > 0; --step) {
    const std::size_t t = step - 1;
    std::vector<double> j_var_curr(n, 0.0);
    std::vector<double> kl_curr(n, 0.0);
    std::vector<double> j_pass_curr(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      double z = 0.0;
      for (std::size_t j = 0; j < n; ++j) {
        z += p0[i][j] * psi[t + 1][j];
      }
      double exp_kl = 0.0;
      double exp_next_var = 0.0;
      double exp_next_kl = 0.0;
      double exp_next_pass = 0.0;
      for (std::size_t j = 0; j < n; ++j) {
        exp_next_pass += p0[i][j] * j_pass[j];
        if (p0[i][j] > 0.0 && z > 0.0) {
          const double p_star = (p0[i][j] * psi[t + 1][j]) / z;
          if (p_star > 1e-300) {
            exp_kl += p_star * std::log(p_star / p0[i][j]);
            exp_next_var += p_star * j_var[j];
            exp_next_kl += p_star * kl_acc[j];
          }
        }
      }
      j_var_curr[i] = stage_cost[i] + lambda * exp_kl + exp_next_var;
      kl_curr[i] = exp_kl + exp_next_kl;
      j_pass_curr[i] = stage_cost[i] + exp_next_pass;
    }
    j_var = std::move(j_var_curr);
    kl_acc = std::move(kl_curr);
    j_pass = std::move(j_pass_curr);
  }
  rep.value_variational = j_var;
  rep.value_passive = j_pass;

  double max_hb = 0.0;
  double max_dv = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    max_hb = std::max(max_hb, std::abs(rep.value_hopf_cole[i] - rep.value_bellman[i]));
    max_dv = std::max(max_dv, std::abs(rep.value_hopf_cole[i] - rep.value_variational[i]));
  }
  rep.max_hopf_bellman_err = max_hb;
  rep.max_variational_duality_err = max_dv;
  rep.passive_cost_s0 = rep.value_passive[0];
  rep.optimal_cost_s0 = rep.value_hopf_cole[0];
  rep.control_savings_s0 = rep.passive_cost_s0 - rep.optimal_cost_s0;
  rep.kl_control_effort_s0 = kl_acc[0];
  rep.duality_verified = (max_hb < 1e-12 && max_dv < 1e-12 && rep.control_savings_s0 >= -1e-12);
  return rep;
}

}  // namespace klimax::hjbi_stochastic_duality
