#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "ploke/multilateral_clearing_operators.hpp"

int main() {
  using namespace ploke::multilateral_clearing_operators;

  const auto mc = audit_multilateral_credit_clearing();
  assert(mc.compositional_deadlock_cured);
  assert(mc.bilateral_channels_for_a1 == 0);
  assert(mc.net_balance_a3 == 0);
  assert(mc.post_clearing_channels_for_a1 == 1);

  const auto ld = audit_leontief_deterrence(0.05, 0.65);
  assert(ld.theorem41_verified);
  assert(ld.du0_asym > 0.0);
  assert(ld.du0_with_shield < 0.0);

  const auto cr = audit_control_response_asymmetry(0.50, 0.40, 0.25, 0.20);
  assert(cr.asymmetry_verified);
  assert(std::abs(cr.blowup_ratio - 625.0) < 1e-9);
  assert(cr.iss_max_theta < 0.20);

  std::cout << "[PASS] check_multilateral_clearing_operators (blowup=" << cr.blowup_ratio
            << ", k_crash=" << ld.k_crash_threshold << ")\n";
  return 0;
}
