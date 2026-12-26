#include <cstdlib>
#include <iostream>

#include "urban/cooperative_infrastructure_cost_sharing.hpp"

int main() {
  const auto rep = urban::cooperative_infrastructure_cost_sharing::audit_municipal_cost_sharing(12.0);
  if (!rep.municipal_sharing_certified || rep.nucleolus_fairness_gain <= 0.30) {
    std::cerr << "FAIL: cooperative_infrastructure_cost_sharing\n";
    return 1;
  }
  std::cout << "check_cooperative_infrastructure_cost_sharing passed.\n";
  return 0;
}
