#include <cstdlib>
#include <iostream>

#include "urban/active_crowd_fluctuation.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = urban::active_crowd_fluctuation::audit_urban_crowd_fluctuation();
  require(rep.urban_fluctuation_certified, "urban fluctuation certified");
  require(rep.policy_shock_jarzynski.jarzynski_err < 1e-13, "jarzynski exact");
  require(rep.crowd_harada_sasa.harada_sasa_err < 1e-11, "harada-sasa exact");
  std::cout << "check_active_crowd_fluctuation passed.\n";
  return 0;
}
