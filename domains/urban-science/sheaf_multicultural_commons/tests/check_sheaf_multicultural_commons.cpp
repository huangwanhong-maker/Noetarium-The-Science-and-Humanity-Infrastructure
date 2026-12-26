#include <cmath>
#include <cstdlib>
#include <iostream>

#include "urban/sheaf_multicultural_commons.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = urban::sheaf_multicultural_commons::audit_urban_pluralistic_sheaf();
  require(rep.pluralistic_commons_verified, "pluralistic sheaf verified");
  require(rep.diversity_preservation_ratio > 0.70, "high diversity preservation");
  require(rep.homogenization_loss_ratio > 0.9999, "trivial sheaf homogenizes completely");
  require(rep.district_triad.frustrated_cycle_formula_err < 1e-12, "exact frustration gap");
  std::cout << "check_sheaf_multicultural_commons passed.\n";
  return 0;
}
