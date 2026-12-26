#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "klimax/active_matter_fluctuation.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace klimax::active_matter_fluctuation;

  // 1. Exact 3-state Jarzynski, Crooks & Kawai-Parrondo-Van den Broeck protocol
  const std::vector<double> e0 = {0.0, 1.2, 2.5};
  const std::vector<double> e1 = {0.8, 0.3, 1.8};
  const std::vector<double> e2 = {2.2, 0.5, 0.1};
  const auto jc = audit_jarzynski_crooks_protocol(e0, e1, e2, 1.2);
  require(jc.theorems_certified, "Jarzynski & Crooks & KPV certified");
  require(jc.jarzynski_err < 1e-13, "Jarzynski equality exact");
  require(jc.max_crooks_log_err < 1e-13, "Crooks detailed relation exact");
  require(jc.kawai_parrondo_err < 1e-13, "KPV path-KL exact");
  require(jc.dissipated_work > 0.1, "irreversible shock work positive");

  // 2. Exact Harada-Sasa AOUP active dissipation equality
  const auto hs = audit_harada_sasa_active(1.0, 1.0, 1.0, 2.0, 0.50);
  require(hs.harada_sasa_verified, "Harada-Sasa active dissipation verified");
  // Exact (1*2) / (0.5 * (1 + 0.5)) = 2 / 0.75 = 8/3
  require(std::abs(hs.dissipation_exact - (8.0 / 3.0)) < 1e-14, "exact 8/3 formula");
  require(hs.harada_sasa_err < 1e-9, "quadrature matches contour integral");

  std::cout << "check_active_matter_fluctuation passed: jarz_err=" << jc.jarzynski_err
            << " crooks_err=" << jc.max_crooks_log_err
            << " hs_err=" << hs.harada_sasa_err << "\n";
  return 0;
}
