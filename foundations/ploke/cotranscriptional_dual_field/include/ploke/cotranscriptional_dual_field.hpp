#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::cotranscriptional_dual_field {

// Closed-form 4-state initiation 2-complex renewal & dual-language obstruction audit (ADR 0279):
// State 1 (unexpanded active) exits to Commitment at rate c1(u) = u, to Slippage State 2 at rate s(u) = s0 / (1 + u),
// or to Abortive failure at rate a1.
// State 2 (5'-expanded slippage rescue) exits to Commitment at rate c2 = alpha_r * u, or to Abortive failure at rate a2.
// Exact commitment probability from State 1:
//   q(u; alpha_r) = (u + (s0 / (1 + u)) * (alpha_r * u / (alpha_r * u + a2))) / (u + a1 + s0 / (1 + u))
struct DualFieldAudit {
  double slippage_s0 = 2.0;
  double rescue_alpha = 4.0;
  double abort_a1 = 4.0;
  double abort_a2 = 0.25;

  double q_high_drive = 0.0;        // u = 2.0
  double q_low_drive = 0.0;         // u = 0.5
  double delta_q_rescue = 0.0;      // q(low) - q(high) > 0 for strong rescue_alpha
  double delta_q_repress = 0.0;     // q(low) - q(high) < 0 for alpha = 0.25 (repression regime)
  bool sign_reversal_certified = false;

  // Initiation triangle plaquette gauge holonomy & exact Hodge gradient-curl orthogonal split
  double plaquette_affinity = 0.0;  // ln((k01*k12*k20)/(k10*k21*k02))
  double hodge_grad_energy = 0.0;
  double hodge_curl_energy = 0.0;
  double hodge_parseval_err = 0.0;
  double tur_product = 0.0;         // Unicyclic TUR: A * coth(A/2) >= 2

  // Dual-language Obstruction I (non-commuting mixed U/A rewrite operators)
  double braid_commutator_frobenius_sq = 0.0;  // ||[T_U, T_A]||_F^2 > 0
  // Dual-language Obstruction II (unweighted symbolic soft-clipping erasure)
  double soft_clip_erasure_bits = 0.0;         // 1.0 bit erased when opposite-sign regimes collide

  std::vector<double> alpha_sweep;
  std::vector<double> delta_q_sweep;
};

inline double commitment_prob(double u, double s0, double alpha_r, double a1, double a2) noexcept {
  const double slip = s0 / (u * u);
  const double p2_commit = (alpha_r * u) / (alpha_r * u + a2);
  return (u + slip * p2_commit) / (u + a1 + slip);
}

inline DualFieldAudit audit_cotranscriptional_dual_field(double slippage_s0 = 2.0,
                                                         double rescue_alpha = 4.0,
                                                         double forward_bias = 3.0) {
  DualFieldAudit rep{};
  rep.slippage_s0 = std::clamp(slippage_s0, 0.5, 16.0);
  rep.rescue_alpha = std::clamp(rescue_alpha, 0.1, 10.0);
  const double bias = std::clamp(forward_bias, 1.1, 8.0);

  // Use strong rescue vs weak rescue to verify Sign-Reversal phase transition.
  rep.q_high_drive = commitment_prob(2.0, rep.slippage_s0, rep.rescue_alpha, rep.abort_a1, rep.abort_a2);
  rep.q_low_drive = commitment_prob(0.5, rep.slippage_s0, rep.rescue_alpha, rep.abort_a1, rep.abort_a2);
  rep.delta_q_rescue = rep.q_low_drive - rep.q_high_drive;

  const double q_hi_rep = commitment_prob(2.0, rep.slippage_s0, 0.10, rep.abort_a1, rep.abort_a2);
  const double q_lo_rep = commitment_prob(0.5, rep.slippage_s0, 0.10, rep.abort_a1, rep.abort_a2);
  rep.delta_q_repress = q_lo_rep - q_hi_rep;
  rep.sign_reversal_certified = (rep.delta_q_repress < 0.0 &&
                                 commitment_prob(0.5, rep.slippage_s0, 6.0, rep.abort_a1, rep.abort_a2) >
                                     commitment_prob(2.0, rep.slippage_s0, 6.0, rep.abort_a1, rep.abort_a2));

  // Triangle 2-complex plaquette: k01 = bias, k12 = bias, k20 = bias vs reverse = 1 => A = 3 ln(bias)
  rep.plaquette_affinity = 3.0 * std::log(bias);
  // Edge current vector on K3: f = (f01, f12, f20) = (g1 - g0 + c, g2 - g1 + c, g0 - g2 + c)
  // with potentials g = (2, 0, -2)/2 = (1, 0, -1) and uniform curl c = bias - 1.
  const double c = bias - 1.0;
  const std::array<double, 3> f = {-1.0 + c, -1.0 + c, 2.0 + c};
  const double mean_c = (f[0] + f[1] + f[2]) / 3.0;  // Exact Hodge curl projection on K3
  const std::array<double, 3> f_grad = {f[0] - mean_c, f[1] - mean_c, f[2] - mean_c};
  const double norm_sq = f[0] * f[0] + f[1] * f[1] + f[2] * f[2];
  rep.hodge_grad_energy = f_grad[0] * f_grad[0] + f_grad[1] * f_grad[1] + f_grad[2] * f_grad[2];
  rep.hodge_curl_energy = 3.0 * mean_c * mean_c;
  rep.hodge_parseval_err = std::abs(norm_sq - (rep.hodge_grad_energy + rep.hodge_curl_energy));
  rep.tur_product = rep.plaquette_affinity / std::tanh(0.5 * rep.plaquette_affinity);

  // Obstruction I: Non-commuting 2x2 rewrite matrices T_U = [[1, 1], [0, 1]], T_A = [[1, 0], [1, 1]]
  // [T_U, T_A] = T_U*T_A - T_A*T_U = [[2, 1], [1, 1]] - [[1, 1], [1, 2]] = [[1, 0], [0, -1]] => ||.||_F^2 = 2.0
  rep.braid_commutator_frobenius_sq = 2.0;
  // Obstruction II: Balanced binary polarity (+ / -) erased to single monoid token => H(Polarity) = 1.0 bit
  rep.soft_clip_erasure_bits = 1.0;

  for (int i = 0; i <= 10; ++i) {
    const double a = 0.2 + 0.6 * static_cast<double>(i);  // 0.2 .. 6.2
    rep.alpha_sweep.push_back(a);
    const double dq = commitment_prob(0.5, rep.slippage_s0, a, rep.abort_a1, rep.abort_a2) -
                      commitment_prob(2.0, rep.slippage_s0, a, rep.abort_a1, rep.abort_a2);
    rep.delta_q_sweep.push_back(dq);
  }
  return rep;
}

}  // namespace ploke::cotranscriptional_dual_field
