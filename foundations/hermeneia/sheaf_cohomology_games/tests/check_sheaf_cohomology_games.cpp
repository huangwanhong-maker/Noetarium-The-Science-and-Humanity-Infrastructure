#include <hermeneia/sheaf_cohomology_games.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

using namespace hermeneia::sheaf_cohomology_games;

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto au = audit_aumann_agreement(0.20, 0.15);
  require(au.agreement_theorem_verified, "aumann verified");
  require(std::abs(au.common_prior_qA - 0.40) < 1e-14, "aumann qA");
  require(au.common_prior_disagreement < 1e-14, "aumann diag");
  require(std::abs(au.hetero_prior_disagreement - 0.30) < 1e-14, "aumann hetero");

  const std::vector<SheafEdge> flat = {
      {0, 1, 1.0, 1.0}, {1, 2, 1.0, 1.0}, {2, 0, 1.0, 1.0}
  };
  const auto sh_flat = audit_sheaf_cohomology(3, flat);
  require(sh_flat.dim_H0 == 1 && sh_flat.dim_H1 == 1, "flat H0 H1");
  require(sh_flat.euler_poincare_residual == 0, "flat ep");
  require(sh_flat.global_consensus_exists, "flat consensus");
  require(sh_flat.min_sheaf_laplacian_eig < 1e-13, "flat eig");

  const std::vector<SheafEdge> twist = {
      {0, 1, 1.0, 1.0}, {1, 2, 1.0, 1.0}, {2, 0, 1.0, -1.0}
  };
  const auto sh_tw = audit_sheaf_cohomology(3, twist);
  require(sh_tw.dim_H0 == 0 && sh_tw.dim_H1 == 0, "twist H0 H1");
  require(sh_tw.euler_poincare_residual == 0, "twist ep");
  require(!sh_tw.global_consensus_exists, "twist consensus");
  require(std::abs(sh_tw.min_sheaf_laplacian_eig - 1.0) < 1e-12, "twist eig");

  return 0;
}
