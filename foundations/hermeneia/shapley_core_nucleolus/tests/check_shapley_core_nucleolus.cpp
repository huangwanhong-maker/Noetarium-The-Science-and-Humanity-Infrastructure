#include <cmath>
#include <cstdlib>
#include <iostream>

#include "hermeneia/shapley_core_nucleolus.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace hermeneia::shapley_core_nucleolus;
  const auto rep = audit_cooperative_cost_sharing(12.0);
  require(rep.cooperative_duality_certified, "cooperative duality certified");
  require(std::abs(rep.shapley[0] - 17.0 / 3.0) < 1e-13, "shapley[0] == 17/3");
  require(std::abs(rep.shapley[1] - 11.0 / 3.0) < 1e-13, "shapley[1] == 11/3");
  require(std::abs(rep.shapley[2] - 8.0 / 3.0) < 1e-13, "shapley[2] == 8/3");
  require(std::abs(rep.shapley_max_excess - (-8.0 / 3.0)) < 1e-12, "shapley max excess == -8/3");
  require(std::abs(rep.nucleolus_max_excess - (-3.0)) < 1e-12, "nucleolus max excess == -3");
  require(std::abs(rep.empty_core_bondareva_deficit - 0.5) < 1e-14, "bondareva deficit == 0.5");

  std::cout << "check_shapley_core_nucleolus passed: sh_ex=" << rep.shapley_max_excess
            << " nuc_ex=" << rep.nucleolus_max_excess << "\n";
  return 0;
}
