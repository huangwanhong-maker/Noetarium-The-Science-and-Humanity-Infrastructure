#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

#include "urban/manifesture_norm_commons/manifesture_norm_commons.hpp"

int main() {
  using namespace urban::manifesture_norm_commons;
  const auto aud = audit_manifesture_norm_commons(0.60, 2.40, 1.60, 1.50, 1.80);
  assert(aud.manifesture_commons_certified);
  assert(aud.manifesture_thresholds.retentive_ordered);
  assert(aud.coformation.theorem1_certified);
  std::cout << "[PASS] check_manifesture_norm_commons (F_cryst=" << aud.manifesture_thresholds.f_cryst << ")\n";
  return 0;
}
