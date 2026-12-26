#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

#include "economics/neutrality_clearing_deterrence/neutrality_clearing_deterrence.hpp"

int main() {
  using namespace economics::neutrality_clearing_deterrence;
  const auto aud = audit_neutrality_clearing_deterrence(0.20, 0.05, 0.80);
  assert(aud.neutrality_clearing_certified);
  assert(aud.deterrence.theorem41_verified);
  assert(aud.control_asymmetry.asymmetry_verified);
  std::cout << "[PASS] check_neutrality_clearing_deterrence (blowup=" << aud.control_asymmetry.blowup_ratio << ")\n";
  return 0;
}

