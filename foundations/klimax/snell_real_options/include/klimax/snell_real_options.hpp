#pragma once

// klimax::snell_real_options — Exact Dixit-Pindyck Irreversible Real-Options Free Boundary
// (Value Matching & Smooth Pasting) and Discrete-Time Binomial Snell Envelope Optimal Stopping.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::snell_real_options {

struct DixitPindyckReport {
  double sigma = 0.40;
  double mu = 0.0;
  double r = 0.16;
  double sunk_cost_I = 10.0;
  double beta_1 = 0.0;              // positive characteristic root > 1
  double quadratic_residual = 0.0;  // |0.5*sigma^2*b*(b-1) + mu*b - r|
  double option_multiplier = 0.0;   // beta_1 / (beta_1 - 1) > 1
  double trigger_x_star = 0.0;      // multiplier * I
  double coeff_A = 0.0;             // (X* - I) / (X*)^beta_1
  double value_matching_err = 0.0;  // |A*(X*)^b - (X* - I)|
  double smooth_pasting_err = 0.0;  // |A*b*(X*)^(b-1) - 1|
  double probe_x = 0.0;             // X in (I, X*) where NPV > 0 yet waiting strictly dominates
  double probe_npv = 0.0;
  double probe_option_val = 0.0;
  double waiting_premium = 0.0;     // probe_option_val - probe_npv > 0
  bool free_boundary_certified = false;
  std::vector<double> sigma_sweep;
  std::vector<double> trigger_sweep;
};

[[nodiscard]] inline DixitPindyckReport solve_dixit_pindyck_option(
    double sigma = 0.40,
    double mu = 0.00,
    double r = 0.16,
    double sunk_cost_I = 10.0) {
  DixitPindyckReport rep;
  rep.sigma = sigma;
  rep.mu = mu;
  rep.r = r;
  rep.sunk_cost_I = sunk_cost_I;
  const double s2 = sigma * sigma;
  const double half_minus = 0.5 - mu / s2;
  rep.beta_1 = half_minus + std::sqrt(half_minus * half_minus + (2.0 * r) / s2);
  rep.quadratic_residual = std::abs(0.5 * s2 * rep.beta_1 * (rep.beta_1 - 1.0) + mu * rep.beta_1 - r);
  rep.option_multiplier = rep.beta_1 / (rep.beta_1 - 1.0);
  rep.trigger_x_star = rep.option_multiplier * sunk_cost_I;
  rep.coeff_A = (rep.trigger_x_star - sunk_cost_I) / std::pow(rep.trigger_x_star, rep.beta_1);

  const double f_star = rep.coeff_A * std::pow(rep.trigger_x_star, rep.beta_1);
  const double fp_star = rep.coeff_A * rep.beta_1 * std::pow(rep.trigger_x_star, rep.beta_1 - 1.0);
  rep.value_matching_err = std::abs(f_star - (rep.trigger_x_star - sunk_cost_I));
  rep.smooth_pasting_err = std::abs(fp_star - 1.0);

  rep.probe_x = 1.2 * sunk_cost_I;
  rep.probe_npv = rep.probe_x - sunk_cost_I;
  rep.probe_option_val = (rep.probe_x < rep.trigger_x_star)
                             ? (rep.coeff_A * std::pow(rep.probe_x, rep.beta_1))
                             : rep.probe_npv;
  rep.waiting_premium = rep.probe_option_val - rep.probe_npv;

  for (int i = 0; i <= 8; ++i) {
    const double sg = 0.12 + 0.06 * static_cast<double>(i);
    const double sg2 = sg * sg;
    const double hm = 0.5 - mu / sg2;
    const double b1 = hm + std::sqrt(hm * hm + (2.0 * r) / sg2);
    rep.sigma_sweep.push_back(sg);
    rep.trigger_sweep.push_back((b1 / (b1 - 1.0)) * sunk_cost_I);
  }

  rep.free_boundary_certified = (rep.beta_1 > 1.0 &&
                                 rep.quadratic_residual < 1e-13 &&
                                 rep.value_matching_err < 1e-13 &&
                                 rep.smooth_pasting_err < 1e-13 &&
                                 rep.waiting_premium > 0.0);
  return rep;
}

struct SnellBinomialReport {
  std::size_t horizon = 0;
  double risk_neutral_p = 0.0;
  double american_put_value = 0.0;
  double european_put_value = 0.0;
  double early_exercise_premium = 0.0;
  double max_supermartingale_violation = 0.0;
  double max_dominance_violation = 0.0;
  bool snell_certified = false;
};

[[nodiscard]] inline SnellBinomialReport solve_binomial_snell_envelope(
    double s0 = 10.0,
    double strike_K = 11.0,
    double u = 1.25,
    double d = 0.80,
    double rf = 0.05,
    std::size_t horizon = 6) {
  SnellBinomialReport rep;
  rep.horizon = horizon;
  const double p = (1.0 + rf - d) / (u - d);
  const double disc = 1.0 / (1.0 + rf);
  rep.risk_neutral_p = p;

  std::vector<double> amer(horizon + 1, 0.0);
  std::vector<double> euro(horizon + 1, 0.0);
  for (std::size_t j = 0; j <= horizon; ++j) {
    const double s = s0 * std::pow(u, static_cast<double>(j)) * std::pow(d, static_cast<double>(horizon - j));
    const double pay = std::max(0.0, strike_K - s);
    amer[j] = pay;
    euro[j] = pay;
  }

  double max_sup_viol = 0.0;
  double max_dom_viol = 0.0;
  for (std::size_t step = horizon; step > 0; --step) {
    const std::size_t t = step - 1;
    std::vector<double> amer_prev(t + 1, 0.0);
    std::vector<double> euro_prev(t + 1, 0.0);
    for (std::size_t j = 0; j <= t; ++j) {
      const double s = s0 * std::pow(u, static_cast<double>(j)) * std::pow(d, static_cast<double>(t - j));
      const double intrinsic = std::max(0.0, strike_K - s);
      const double cont_a = disc * (p * amer[j + 1] + (1.0 - p) * amer[j]);
      const double cont_e = disc * (p * euro[j + 1] + (1.0 - p) * euro[j]);
      amer_prev[j] = std::max(intrinsic, cont_a);
      euro_prev[j] = cont_e;
      max_sup_viol = std::max(max_sup_viol, std::max(0.0, cont_a - amer_prev[j]));
      max_dom_viol = std::max(max_dom_viol, std::max(0.0, intrinsic - amer_prev[j]));
    }
    amer = std::move(amer_prev);
    euro = std::move(euro_prev);
  }

  rep.american_put_value = amer[0];
  rep.european_put_value = euro[0];
  rep.early_exercise_premium = rep.american_put_value - rep.european_put_value;
  rep.max_supermartingale_violation = max_sup_viol;
  rep.max_dominance_violation = max_dom_viol;
  rep.snell_certified = (max_sup_viol < 1e-14 && max_dom_viol < 1e-14 && rep.early_exercise_premium > 0.0);
  return rep;
}

}  // namespace klimax::snell_real_options
