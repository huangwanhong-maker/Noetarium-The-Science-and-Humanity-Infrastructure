#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::graphon_mean_field_games {

// Exact Rank-2 Piecewise-Constant Graphon Mean-Field Game (Caines-Huang Graphon MFG):
// Symmetric 2-block graphon kernel W(x, y) on [0,1]^2 with intra-block density w_in and inter-block density w_out:
// Integral operator reduces exactly to 2x2 matrix W = (1/2) * [[w_in, w_out], [w_out, w_in]]
// with exact eigenvalues lambda_+ = (w_in + w_out)/2 (aggregate) and lambda_- = (w_in - w_out)/2 (polarization).
// Fixed-point equilibrium u* = h + beta * W * u* contracts uniquely iff |beta| * lambda_+ < 1.
struct GraphonMfgAudit {
  double w_in = 0.80;
  double w_out = 0.20;
  double coupling_beta = 0.50;
  double h_core = 4.0;
  double h_periph = 2.0;

  double lambda_plus = 0.0;        // (w_in + w_out) / 2 = 0.50
  double lambda_minus = 0.0;       // (w_in - w_out) / 2 = 0.30
  double contraction_rate = 0.0;   // |beta| * lambda_+ = 0.25 < 1
  bool banach_contraction = false;

  std::array<double, 2> eq_exact{};     // (u_core*, u_periph*)
  double eq_symmetric_mean = 0.0;       // (h_c + h_p) / (2 * (1 - beta*lambda_+)) = 4.0
  double eq_polarization_gap = 0.0;     // (h_c - h_p) / (1 - beta*lambda_-) = 40/17
  double fixed_point_residual = 0.0;
  double picard_convergence_err = 0.0;

  std::vector<double> beta_sweep;
  std::vector<double> core_eq_sweep;
  std::vector<double> gap_sweep;
};

inline GraphonMfgAudit audit_graphon_mfg(double w_in = 0.80,
                                         double w_out = 0.20,
                                         double coupling_beta = 0.50,
                                         double h_core = 4.0,
                                         double h_periph = 2.0) {
  GraphonMfgAudit rep{};
  rep.w_in = std::clamp(w_in, 0.10, 1.0);
  rep.w_out = std::clamp(w_out, 0.0, rep.w_in);
  rep.coupling_beta = std::clamp(coupling_beta, 0.05, 0.90);
  rep.h_core = std::clamp(h_core, 1.0, 10.0);
  rep.h_periph = std::clamp(h_periph, 0.5, rep.h_core);

  rep.lambda_plus = 0.5 * (rep.w_in + rep.w_out);
  rep.lambda_minus = 0.5 * (rep.w_in - rep.w_out);
  rep.contraction_rate = std::abs(rep.coupling_beta) * rep.lambda_plus;
  rep.banach_contraction = (rep.contraction_rate < 1.0);

  auto solve_beta = [&](double b) {
    const double u_mean = 0.5 * (rep.h_core + rep.h_periph) / (1.0 - b * rep.lambda_plus);
    const double u_half_diff = 0.5 * (rep.h_core - rep.h_periph) / (1.0 - b * rep.lambda_minus);
    return std::array<double, 2>{u_mean + u_half_diff, u_mean - u_half_diff};
  };

  rep.eq_exact = solve_beta(rep.coupling_beta);
  rep.eq_symmetric_mean = 0.5 * (rep.eq_exact[0] + rep.eq_exact[1]);
  rep.eq_polarization_gap = rep.eq_exact[0] - rep.eq_exact[1];

  // Fixed-point residual ||u* - (h + beta * W u*)||
  const double wu0 = 0.5 * (rep.w_in * rep.eq_exact[0] + rep.w_out * rep.eq_exact[1]);
  const double wu1 = 0.5 * (rep.w_out * rep.eq_exact[0] + rep.w_in * rep.eq_exact[1]);
  rep.fixed_point_residual = std::hypot(rep.eq_exact[0] - (rep.h_core + rep.coupling_beta * wu0),
                                        rep.eq_exact[1] - (rep.h_periph + rep.coupling_beta * wu1));

  // Verify Banach Picard fixed-point iteration from u^(0) = (0, 0)
  std::array<double, 2> u{0.0, 0.0};
  for (int it = 0; it < 60; ++it) {
    const double n0 = rep.h_core + rep.coupling_beta * 0.5 * (rep.w_in * u[0] + rep.w_out * u[1]);
    const double n1 = rep.h_periph + rep.coupling_beta * 0.5 * (rep.w_out * u[0] + rep.w_in * u[1]);
    u = {n0, n1};
  }
  rep.picard_convergence_err = std::hypot(u[0] - rep.eq_exact[0], u[1] - rep.eq_exact[1]);

  for (int k = 0; k <= 8; ++k) {
    const double bk = 0.1 * static_cast<double>(k);  // 0.0 .. 0.8
    const auto uk = solve_beta(bk);
    rep.beta_sweep.push_back(bk);
    rep.core_eq_sweep.push_back(uk[0]);
    rep.gap_sweep.push_back(uk[0] - uk[1]);
  }
  return rep;
}

}  // namespace ploke::graphon_mean_field_games
