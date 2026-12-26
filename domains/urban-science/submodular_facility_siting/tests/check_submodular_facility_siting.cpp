#include <cmath>
#include <cstdlib>
#include <iostream>

#include "urban/submodular_facility_siting.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = urban::submodular_facility_siting::audit_metropolitan_facility_siting(3, 0.45);
  require(rep.siting_certificate_valid, "siting cert valid");
  require(rep.facility_audit.curvature_sharpened_bound > rep.facility_audit.nemhauser_wolsey_bound, "tighter bound");
  require(rep.curvature_sweep.back() < 1e-12, "alpha=1 modular zero curvature");
  require(std::abs(rep.bound_sweep.back() - 1.0) < 1e-12, "alpha=1 exact bound 1.0");
  std::cout << "check_submodular_facility_siting passed.\n";
  return 0;
}
