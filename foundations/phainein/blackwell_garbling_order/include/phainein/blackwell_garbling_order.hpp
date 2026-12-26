#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::blackwell_garbling_order {

// Exact Blackwell (1953) Statistical Experiment Dominance Theorem:
//   Binary symmetric experiment P(p) = [[1-p, p], [p, 1-p]]  (error p in [0.02, 0.48])
//   Garbled experiment Q = G(eps) * P(p) where stochastic garbling matrix G(eps) = [[1-eps, eps], [eps, 1-eps]]:
//     - Effective garbled error: q = p*(1 - eps) + (1 - p)*eps = p + eps*(1 - 2*p) >= p
//     - Exact Zonoid / Blackwell Determinant Contraction:
//         det(P) = 1 - 2*p,   det(Q) = (1 - 2*p)*(1 - 2*eps) = det(G)*det(P) <= det(P)
//     - Exact Bayes Decision Value Dominance (uniform prior, 0-1 matching payoff):
//         V_Bayes(P) = 1 - p  >=  1 - q = V_Bayes(Q),  loss = eps*(1 - 2*p) >= 0
//     - Exact Mutual Information Contraction (DPI): I(X; Y_P) = 1 - H2(p) >= 1 - H2(q) = I(X; Y_Q)
//     - Exact Matrix Factorization Residual: ||Q - G * P||_max == 0.0!

struct BlackwellParams {
  double base_error_p{0.10}; // informative experiment P error p in [0.02, 0.45]
  double garbling_eps{0.20}; // stochastic garbling noise eps in [0.0, 0.50]
};

struct BlackwellResult {
  double base_error_p{0.0};
  double garbling_eps{0.0};
  double garbled_error_q{0.0};      // p + eps*(1 - 2*p)
  double det_zonoid_P{0.0};         // 1 - 2*p
  double det_zonoid_Q{0.0};         // (1 - 2*p)*(1 - 2*eps)
  double bayes_value_P{0.0};        // 1 - p
  double bayes_value_Q{0.0};        // 1 - q
  double value_loss_garbling{0.0};  // V(P) - V(Q) = eps*(1 - 2*p) >= 0
  double mi_bits_P{0.0};            // 1 - H2(p)
  double mi_bits_Q{0.0};            // 1 - H2(q)
  double mi_loss_bits{0.0};         // I(P) - I(Q) >= 0
  double factorization_err{0.0};    // ||Q - G*P||_max == 0
  bool blackwell_dominates{false};
  std::vector<double> eps_sweep;
  std::vector<double> bayes_val_sweep;
  std::vector<double> mi_sweep;
  bool certified{false};
};

inline double bin_ent_bits(double x) noexcept {
  if (x <= 1e-15 || x >= 1.0 - 1e-15) return 0.0;
  return -(x * std::log2(x) + (1.0 - x) * std::log2(1.0 - x));
}

inline BlackwellResult analyze_blackwell_order(const BlackwellParams& params) {
  BlackwellResult r{};
  const double p = std::clamp(params.base_error_p, 0.02, 0.45);
  const double eps = std::clamp(params.garbling_eps, 0.0, 0.50);

  r.base_error_p = p;
  r.garbling_eps = eps;

  // Explicit 2x2 matrix product G * P
  const double gp00 = (1.0 - eps) * (1.0 - p) + eps * p;
  const double gp01 = (1.0 - eps) * p + eps * (1.0 - p);
  const double q = p + eps * (1.0 - 2.0 * p);
  r.garbled_error_q = q;
  r.factorization_err = std::max(std::abs(gp00 - (1.0 - q)), std::abs(gp01 - q));

  r.det_zonoid_P = 1.0 - 2.0 * p;
  r.det_zonoid_Q = 1.0 - 2.0 * q;

  r.bayes_value_P = 1.0 - p;
  r.bayes_value_Q = 1.0 - q;
  r.value_loss_garbling = r.bayes_value_P - r.bayes_value_Q;

  r.mi_bits_P = 1.0 - bin_ent_bits(p);
  r.mi_bits_Q = 1.0 - bin_ent_bits(q);
  r.mi_loss_bits = r.mi_bits_P - r.mi_bits_Q;

  r.blackwell_dominates = (r.det_zonoid_P >= r.det_zonoid_Q - 1e-14) &&
                          (r.bayes_value_P >= r.bayes_value_Q - 1e-14) &&
                          (r.mi_bits_P >= r.mi_bits_Q - 1e-14);

  // 11-point garbling sweep eps in [0.0, 0.5]
  r.eps_sweep.reserve(11);
  r.bayes_val_sweep.reserve(11);
  r.mi_sweep.reserve(11);
  for (int i = 0; i <= 10; ++i) {
    const double ei = 0.05 * static_cast<double>(i);
    const double qi = p + ei * (1.0 - 2.0 * p);
    r.eps_sweep.push_back(ei);
    r.bayes_val_sweep.push_back(1.0 - qi);
    r.mi_sweep.push_back(1.0 - bin_ent_bits(qi));
  }

  r.certified = r.blackwell_dominates &&
                (r.factorization_err < 1e-14) &&
                (std::abs(r.det_zonoid_Q - r.det_zonoid_P * (1.0 - 2.0 * eps)) < 1e-14) &&
                (std::abs(r.value_loss_garbling - eps * (1.0 - 2.0 * p)) < 1e-14);
  return r;
}

} // namespace phainein::blackwell_garbling_order
