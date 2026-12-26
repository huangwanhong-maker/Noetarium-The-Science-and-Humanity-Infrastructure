#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "klimax/three_register_norms.hpp"

int main() {
  using namespace klimax::three_register_norms;

  const auto th = analyze_manifesture_thresholds(0.60, 2.40, 1.00);
  assert(th.retentive_ordered);
  assert(th.f_diss < 0.0 && th.f_cryst > 0.0);
  assert(th.fm_prime_ms < 0.0);

  const auto cf = audit_coformation_theorem1(1.6, 1.5, 1.0, 1.0, 0.18, 4.0, 1.8);
  assert(cf.theorem1_certified);
  assert(std::abs(cf.r0_supercritical - 2.4) < 1e-12);
  assert(cf.vacuum_max_drift < 1e-14);
  assert(cf.super_equilibrium_err < 1e-6);
  assert(cf.sub_final_norm < 1e-3);
  assert(cf.peer_err < 1e-6);
  assert(std::abs(cf.peer_analytic_u - (4.0 / 9.0)) < 1e-12);

  std::cout << "[PASS] check_three_register_norms (F_cryst=" << th.f_cryst
            << ", R0=" << cf.r0_supercritical << ", peer_u=" << cf.peer_final_u << ")\n";
  return 0;
}
