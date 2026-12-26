#include <cmath>
#include <cstdlib>
#include <iostream>

#include "hermeneia/rochet_cyclical_monotonicity.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace hermeneia::rochet_cyclical_monotonicity;
  const auto rep = audit_multidimensional_rochet(0.75);
  require(rep.rochet_theorem_certified, "rochet theorem certified");
  require(rep.implementable_rule.cyclically_monotone, "efficient rule cyclically monotone");
  require(rep.implementable_rule.max_ic_regret < 1e-13, "zero ic regret");
  require(std::abs(rep.implementable_rule.min_cycle_weight - 4.0) < 1e-12, "efficient min cycle == 4");
  require(!rep.cyclic_obstruction_rule.cyclically_monotone, "twisted rule fails cyclical monotonicity");
  require(std::abs(rep.cyclic_obstruction_rule.min_cycle_weight - (-4.0)) < 1e-12, "twisted min cycle == -4");

  std::cout << "check_rochet_cyclical_monotonicity passed: eff_cyc=" << rep.implementable_rule.min_cycle_weight
            << " twist_cyc=" << rep.cyclic_obstruction_rule.min_cycle_weight << "\n";
  return 0;
}
