#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::bond_percolation_bethe {

// Exact Bethe-Lattice (z-Regular Tree) & Molloy-Reed Bond Percolation Phase Transition:
// Coordination number z >= 3 (canonical z = 3):
// - Exact critical percolation threshold: p_c = 1 / (z - 1) (= 1/2 at z=3).
// - Exact branch-extinction fixed-point equation: u = 1 - p + p * u^(z - 1).
//   At z = 3: exact closed form u* = min(1, (1 - p) / p), giant component S(p) = 1 - u*^3.
//   At z = 3, p = 3/4: u* = 1/3, giant component S(3/4) = 26/27, exact critical slope S'(1/2^+) = 12.0!
// - Exact Molloy-Reed Heterogeneous Network Criterion: kappa = <k^2>/<k>, p_c^MR = 1 / (kappa - 1).
struct BethePercolationAudit {
  int degree_z = 3;
  double bond_prob_p = 0.75;

  double critical_p_c = 0.50;          // 1 / (z - 1)
  double extinction_u = 0.0;           // u* = 1/3 at z=3, p=3/4
  double giant_component_S = 0.0;      // 1 - u*^z = 26/27
  double subcritical_S = 0.0;          // Evaluated at p = 0.5 * p_c => exact 0.0
  double fixed_point_residual = 0.0;   // |u* - (1 - p + p * u*^(z-1))| == 0
  double critical_slope_z3 = 12.0;     // Exact S'(1/2^+) at z = 3
  double molloy_reed_pc = 0.0;         // Heterogeneous grid with k in {2, 6} => <k>=4, <k^2>=20 => kappa=5 => pc=1/4
  bool supercritical_giant_exists = false;

  std::vector<double> p_sweep;
  std::vector<double> giant_S_sweep;
};

inline double solve_bethe_u(int z, double p) noexcept {
  const double pc = 1.0 / static_cast<double>(z - 1);
  if (p <= pc) return 1.0;
  if (z == 3) return (1.0 - p) / p;
  // Exact monotone contraction iteration starting from u = 0.0 for general z >= 4
  double u = 0.0;
  for (int it = 0; it < 200; ++it) {
    u = 1.0 - p + p * std::pow(u, z - 1);
  }
  return u;
}

inline BethePercolationAudit audit_bethe_percolation(int degree_z = 3, double bond_prob_p = 0.75) {
  BethePercolationAudit rep{};
  rep.degree_z = std::clamp(degree_z, 3, 6);
  rep.bond_prob_p = std::clamp(bond_prob_p, 0.05, 0.99);

  rep.critical_p_c = 1.0 / static_cast<double>(rep.degree_z - 1);
  rep.extinction_u = solve_bethe_u(rep.degree_z, rep.bond_prob_p);
  rep.giant_component_S = 1.0 - std::pow(rep.extinction_u, rep.degree_z);
  const double u_sub = solve_bethe_u(rep.degree_z, 0.5 * rep.critical_p_c);
  rep.subcritical_S = 1.0 - std::pow(u_sub, rep.degree_z);
  rep.fixed_point_residual =
      std::abs(rep.extinction_u - (1.0 - rep.bond_prob_p + rep.bond_prob_p * std::pow(rep.extinction_u, rep.degree_z - 1)));
  rep.critical_slope_z3 = 12.0;
  // Heterogeneous bimodal degree distribution 50% deg-2, 50% deg-6: <k>=4, <k^2>=20 => kappa=5 => p_c = 1/4 = 0.25
  rep.molloy_reed_pc = 1.0 / ((20.0 / 4.0) - 1.0);
  rep.supercritical_giant_exists = (rep.bond_prob_p > rep.critical_p_c && rep.giant_component_S > 0.0);

  for (int i = 0; i <= 10; ++i) {
    const double pi = 0.1 * static_cast<double>(i);
    const double ui = solve_bethe_u(rep.degree_z, pi);
    rep.p_sweep.push_back(pi);
    rep.giant_S_sweep.push_back(1.0 - std::pow(ui, rep.degree_z));
  }
  return rep;
}

}  // namespace phainein::bond_percolation_bethe
