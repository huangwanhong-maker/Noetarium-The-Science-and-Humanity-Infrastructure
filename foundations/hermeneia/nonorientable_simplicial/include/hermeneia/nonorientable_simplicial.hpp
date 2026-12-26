#pragma once

// hermeneia::nonorientable_simplicial — Non-Orientable Condorcet Surface Topology
// (First Stiefel-Whitney Orientation Cocycle w_1 in H^1(K; Z_2), Double Cover Lift;
// Livson-Pritam-Prokopenko 2026) and Higher-Order Simplicial Explosive Contagion
// (Discontinuous First-Order Saddle-Node Bifurcation & Bistable Hysteresis;
// Iacopini-Petri-Barrat-Latora 2019-2026).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::nonorientable_simplicial {

struct CondorcetSurfaceTopology {
  bool is_transitive{false};
  bool is_nonorientable{false};
  int stiefel_whitney_w1{0};      // 0 = orientable (disk/cylinder), 1 = non-orientable (Mobius/RP^2)
  int euler_characteristic{0};    // chi = V - E + F
  int double_cover_euler{0};      // chi_tilde = 2 * chi (exact 2-sheeted orientation cover)
  int double_cover_w1{0};         // always 0 (orientable double cover)
  int condorcet_cycle_count{0};
};

struct SimplicialContagionReport {
  double mu{1.0};
  double beta1{0.85};             // pairwise spreading rate lambda_1 * <k_1>
  double beta2{2.50};             // 2-simplex (triangle/group) spreading rate lambda_2 * <k_2>
  bool explosive_regime{false};   // beta2 > mu
  double pairwise_threshold{1.0}; // beta1_c = mu
  double saddle_node_beta1{1.0};  // beta1_SN = 2*sqrt(mu*beta2) - beta2 when beta2 > mu
  double bistability_width{0.0};  // mu - beta1_SN = (sqrt(beta2) - sqrt(mu))^2
  double explosive_jump_size{0.0};// rho_+(beta1_SN) = 1 - sqrt(mu / beta2)
  bool in_bistable_zone{false};   // beta1_SN < beta1 < mu
  double endemic_upper_branch{0.0};
  double unstable_separatrix{0.0};
  double forward_final_rho{0.0};  // starting from small seed rho0 = 0.02
  double backward_final_rho{0.0}; // starting from high seed rho0 = 0.85
  double ode_fixed_point_err{0.0};
  std::vector<double> beta1_sweep;
  std::vector<double> rho_forward_sweep;
  std::vector<double> rho_backward_sweep;
};

// Audit majority-rule tournament matrix `maj[i][j] in {+1, -1}` (0 on diagonal) on 3 alternatives:
// Each directed 3-cycle A > B > C > A creates an orientation-reversing holonomy (-1)^3 = -1
// (w_1 = 1 in Z_2), topologically realizing a non-orientable Mobius / RP^2 preference complex
// (Livson, Pritam, Prokopenko, arXiv:2601.07283, 2026), whose 2-sheeted orientable double cover
// doubles Euler characteristic (chi(RP^2)=1 -> chi(S^2)=2) and kills w_1 -> 0!
inline CondorcetSurfaceTopology audit_condorcet_surface(const std::vector<std::vector<int>>& maj) {
  CondorcetSurfaceTopology out;
  const std::size_t m = maj.size();
  if (m < 3) return out;

  int cycles = 0;
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = i + 1; j < m; ++j) {
      for (std::size_t k = j + 1; k < m; ++k) {
        const int prod = maj[i][j] * maj[j][k] * maj[k][i];
        // A directed cycle has maj[i][j] == maj[j][k] == maj[k][i] (either all +1 or all -1):
        if ((maj[i][j] > 0 && maj[j][k] > 0 && maj[k][i] > 0) ||
            (maj[i][j] < 0 && maj[j][k] < 0 && maj[k][i] < 0)) {
          ++cycles;
        }
        (void)prod;
      }
    }
  }
  out.condorcet_cycle_count = cycles;
  out.is_transitive = (cycles == 0);
  out.is_nonorientable = (cycles > 0);
  out.stiefel_whitney_w1 = (cycles > 0) ? 1 : 0;
  // Canonical topological model of the 3-alternative preference complex:
  //   Transitive (w_1 = 0): contractible 2-simplex disk (V=3, E=3, F=1 => chi = 1)
  //   Condorcet (w_1 = 1): real projective plane RP^2 quotient (chi = 1, double cover S^2 has chi = 2)
  out.euler_characteristic = 1;
  out.double_cover_euler = 2 * out.euler_characteristic;
  out.double_cover_w1 = 0;
  return out;
}

inline double simplicial_sis_rhs(double rho, double mu, double beta1, double beta2) {
  return -mu * rho + beta1 * rho * (1.0 - rho) + beta2 * rho * rho * (1.0 - rho);
}

inline double integrate_simplicial_sis(double rho0, double mu, double beta1, double beta2,
                                       double dt = 0.02, int steps = 1500) {
  double r = std::clamp(rho0, 0.0, 1.0);
  for (int s = 0; s < steps; ++s) {
    const double k1 = simplicial_sis_rhs(r, mu, beta1, beta2);
    const double k2 = simplicial_sis_rhs(std::clamp(r + 0.5 * dt * k1, 0.0, 1.0), mu, beta1, beta2);
    const double k3 = simplicial_sis_rhs(std::clamp(r + 0.5 * dt * k2, 0.0, 1.0), mu, beta1, beta2);
    const double k4 = simplicial_sis_rhs(std::clamp(r + dt * k3, 0.0, 1.0), mu, beta1, beta2);
    r = std::clamp(r + (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4), 0.0, 1.0);
  }
  return r;
}

// Higher-Order Simplicial Contagion (2-simplex group reinforcement SIS):
//   drho/dt = -mu*rho + beta1*rho*(1 - rho) + beta2*rho^2*(1 - rho)
// Non-zero equilibria solve: beta2 * rho^2 + (beta1 - beta2) * rho + (mu - beta1) = 0,
// with discriminant D = (beta1 + beta2)^2 - 4 * mu * beta2.
// Explosive first-order transition occurs iff beta2 > mu, with saddle-node threshold
//   beta1_SN = 2 * sqrt(mu * beta2) - beta2 < mu,
// bistability width mu - beta1_SN = (sqrt(beta2) - sqrt(mu))^2 > 0, and
// exact discontinuous jump Delta_rho = 1 - sqrt(mu / beta2) at beta1 = beta1_SN!
inline SimplicialContagionReport analyze_simplicial_contagion(
    double beta1 = 0.85, double beta2 = 2.50, double mu = 1.0) {
  SimplicialContagionReport rep;
  rep.mu = mu;
  rep.beta1 = beta1;
  rep.beta2 = beta2;
  rep.pairwise_threshold = mu;
  rep.explosive_regime = (beta2 > mu);

  if (rep.explosive_regime) {
    rep.saddle_node_beta1 = 2.0 * std::sqrt(mu * beta2) - beta2;
    rep.bistability_width = mu - rep.saddle_node_beta1;
    rep.explosive_jump_size = 1.0 - std::sqrt(mu / beta2);
  } else {
    rep.saddle_node_beta1 = mu;
    rep.bistability_width = 0.0;
    rep.explosive_jump_size = 0.0;
  }

  const double disc = (beta1 + beta2) * (beta1 + beta2) - 4.0 * mu * beta2;
  if (beta2 > 1e-12 && disc >= 0.0) {
    const double rt = std::sqrt(disc);
    const double r_plus = ((beta2 - beta1) + rt) / (2.0 * beta2);
    const double r_minus = ((beta2 - beta1) - rt) / (2.0 * beta2);
    if (r_plus > 0.0 && r_plus < 1.0) rep.endemic_upper_branch = r_plus;
    if (r_minus > 0.0 && r_minus < 1.0) rep.unstable_separatrix = r_minus;
  } else if (beta2 <= 1e-12 && beta1 > mu) {
    rep.endemic_upper_branch = 1.0 - mu / beta1;
  }

  rep.in_bistable_zone = rep.explosive_regime && (beta1 > rep.saddle_node_beta1) && (beta1 < mu);
  rep.forward_final_rho = integrate_simplicial_sis(0.02, mu, beta1, beta2);
  rep.backward_final_rho = integrate_simplicial_sis(0.85, mu, beta1, beta2);
  rep.ode_fixed_point_err = std::abs(simplicial_sis_rhs(rep.endemic_upper_branch, mu, beta1, beta2));

  // Sweep beta1 across [0.2, 1.5] for forward (low seed) & backward (high seed) hysteresis diagram
  for (int i = 0; i <= 26; ++i) {
    const double b1 = 0.20 + 0.05 * i;
    rep.beta1_sweep.push_back(b1);
    rep.rho_forward_sweep.push_back(integrate_simplicial_sis(0.015, mu, b1, beta2, 0.02, 1000));
    rep.rho_backward_sweep.push_back(integrate_simplicial_sis(0.85, mu, b1, beta2, 0.02, 1000));
  }
  return rep;
}

}  // namespace hermeneia::nonorientable_simplicial
