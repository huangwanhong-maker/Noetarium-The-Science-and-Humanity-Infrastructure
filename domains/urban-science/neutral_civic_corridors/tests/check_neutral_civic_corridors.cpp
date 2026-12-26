#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

#include "urban/neutral_civic_corridors/neutral_civic_corridors.hpp"

int main() {
  using namespace urban::neutral_civic_corridors;
  const auto aud = audit_neutral_civic_corridors(0.20, 0.80, 1.80);
  assert(aud.neutral_corridor_certified);
  assert(aud.plaza_anti_capture.anti_capture_separated);
  assert(aud.peer_norm_coformation.theorem1_certified);
  std::cout << "[PASS] check_neutral_civic_corridors (mu_c=" << aud.polarization_hysteresis.mu_c << ")\n";
  return 0;
}
