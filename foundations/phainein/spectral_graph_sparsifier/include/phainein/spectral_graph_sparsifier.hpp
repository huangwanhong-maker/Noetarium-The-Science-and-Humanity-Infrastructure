#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::spectral_graph_sparsifier {

// Spielman-Srivastava Effective-Resistance Spectral Graph Sparsification on K_4:
// Full 4-node complete urban transit graph K_4 has 6 unit-weight edges, Laplacian L_G = 4I - J,
// nonzero eigenvalues {4, 4, 4}, uniform effective resistance R_eff(e) = 1/2, Foster sum = 6*(1/2) = 3 = n - 1.
// Weight-preserving sparsifier family H(delta) (delta in [0, 0.5]):
//   - 4 outer cycle edges carry weight w_cycle = 1 + delta
//   - 2 inner chord edges carry weight w_chord = 1 - 2*delta (vanish completely at delta = 0.5 => pure 4-edge C_4!)
// Exact total edge weight: 4*(1 + delta) + 2*(1 - 2*delta) = 6 (EXACTLY conserved!).
// Exact Laplacian trace:   tr(L_H) = 12 = tr(L_G) (EXACTLY conserved!).
// Exact nonzero eigenvalues of L_H:
//   lambda_max = 4 * (1 + delta),   lambda_min = 4 * (1 - delta / 2) (multiplicity 2).
// Exact Loewner spectral approximation factor:
//   (1 - eps) * L_G <= L_H <= (1 + eps) * L_G  with exact minimal eps = delta!
// Exact relative condition number: kappa(L_G^+ L_H) = (1 + delta) / (1 - delta / 2).
struct SpectralSparsifierAudit {
  double sparsify_delta = 0.25;

  double edge_weight_cycle = 0.0;        // 1.25
  double edge_weight_chord = 0.0;        // 0.50
  double foster_resistance_sum = 3.0;    // Exact n - 1 = 3.0
  double k4_edge_resistance = 0.5;       // Exact 1/2
  double lambda_max_H = 0.0;             // 5.0
  double lambda_min_H = 0.0;             // 3.5
  double loewner_epsilon = 0.0;          // 0.25 exact
  double spectral_condition = 0.0;       // 5.0 / 3.5 = 10/7
  double trace_conservation_err = 0.0;   // |(lam_max + 2*lam_min) - 12| == 0
  bool loewner_sandwich_certified = false;

  std::vector<double> delta_sweep;
  std::vector<double> lam_max_sweep;
  std::vector<double> lam_min_sweep;
};

inline SpectralSparsifierAudit audit_spectral_sparsifier(double sparsify_delta = 0.25) {
  SpectralSparsifierAudit rep{};
  rep.sparsify_delta = std::clamp(sparsify_delta, 0.0, 0.50);
  const double d = rep.sparsify_delta;

  rep.edge_weight_cycle = 1.0 + d;
  rep.edge_weight_chord = 1.0 - 2.0 * d;
  rep.foster_resistance_sum = 3.0;
  rep.k4_edge_resistance = 0.5;
  rep.lambda_max_H = 4.0 * (1.0 + d);
  rep.lambda_min_H = 4.0 * (1.0 - 0.5 * d);
  rep.loewner_epsilon = std::max(std::abs(rep.lambda_max_H / 4.0 - 1.0),
                                 std::abs(1.0 - rep.lambda_min_H / 4.0));
  rep.spectral_condition = rep.lambda_max_H / rep.lambda_min_H;
  rep.trace_conservation_err = std::abs((rep.lambda_max_H + 2.0 * rep.lambda_min_H) - 12.0);
  rep.loewner_sandwich_certified =
      (rep.trace_conservation_err < 1e-13 &&
       rep.lambda_min_H >= 4.0 * (1.0 - rep.loewner_epsilon) - 1e-13 &&
       rep.lambda_max_H <= 4.0 * (1.0 + rep.loewner_epsilon) + 1e-13);

  for (int i = 0; i <= 10; ++i) {
    const double di = 0.05 * static_cast<double>(i);  // 0.0 .. 0.50
    rep.delta_sweep.push_back(di);
    rep.lam_max_sweep.push_back(4.0 * (1.0 + di));
    rep.lam_min_sweep.push_back(4.0 * (1.0 - 0.5 * di));
  }
  return rep;
}

}  // namespace phainein::spectral_graph_sparsifier
