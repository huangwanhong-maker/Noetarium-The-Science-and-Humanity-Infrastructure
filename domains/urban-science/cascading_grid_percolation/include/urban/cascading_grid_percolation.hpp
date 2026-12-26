#pragma once

#include <phainein/bond_percolation_bethe.hpp>

namespace urban::cascading_grid_percolation {

struct GridPercolationReport {
  phainein::bond_percolation_bethe::BethePercolationAudit percolation{};
  bool grid_percolation_certified = false;
};

inline GridPercolationReport audit_grid_percolation(int degree_z = 3, double bond_prob_p = 0.75) {
  GridPercolationReport rep{};
  rep.percolation = phainein::bond_percolation_bethe::audit_bethe_percolation(degree_z, bond_prob_p);
  rep.grid_percolation_certified =
      (rep.percolation.fixed_point_residual < 1e-13 && rep.percolation.subcritical_S == 0.0);
  return rep;
}

}  // namespace urban::cascading_grid_percolation
