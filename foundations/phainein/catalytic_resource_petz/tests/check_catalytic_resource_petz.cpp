#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/catalytic_resource_petz.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace phainein::catalytic_resource_petz;

  // 1. Canonical Jonathan-Plenio Catalytic Majorization Trumping
  const auto cat = audit_catalytic_majorization(0.60);
  require(!cat.direct_x_maj_y, "direct x not maj y");
  require(!cat.direct_y_maj_x, "direct y not maj x");
  require(cat.directly_incomparable, "directly incomparable");
  require(cat.catalytic_xc_maj_yc, "catalytic xc maj yc");
  require(cat.min_catalytic_margin >= -1e-14, "min catalytic margin");
  require(cat.shannon_entropy_x > cat.shannon_entropy_y, "shannon entropy ordering");

  // 2. Exact Petz transpose recovery map on deterministic block coarse-graining (mix_noise = 0)
  const auto petz0 = audit_petz_recovery(0.20, 0.0);
  require(petz0.dpi_holds, "petz0 dpi");
  require(petz0.petz_bound_holds, "petz0 bound");
  require(petz0.prior_preservation_err < 1e-14, "petz0 prior preservation");
  require(petz0.sufficient_recovery_err < 1e-14, "petz0 sufficient recovery");
  require(std::abs(petz0.recovery_gap_residual) < 1e-13, "petz0 exact equality");
  require(petz0.dpi_drop > 0.1, "petz0 dpi drop");

  // 3. Noisy channel Petz recovery inequality: DPI drop >= D_KL(rho || R(T rho)) >= 0
  const auto petz1 = audit_petz_recovery(0.20, 0.15);
  require(petz1.dpi_holds, "petz1 dpi");
  require(petz1.petz_bound_holds, "petz1 bound");
  require(petz1.prior_preservation_err < 1e-14, "petz1 prior preservation");
  require(petz1.recovery_gap_residual >= -1e-13, "petz1 nonneg gap");

  std::cout << "[PASS] check_catalytic_resource_petz (cat_trumping=" << cat.catalytic_xc_maj_yc
            << ", petz_eq_err=" << std::abs(petz0.recovery_gap_residual) << ")\n";
  return 0;
}
