#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/crn_production_cycles/crn_production_cycles.hpp"

int main() {
  using namespace economics::crn_production_cycles;
  const auto aud = audit_crn_production_cycles(1.6, 1.4, 15.0, 0.60);
  assert(aud.production_catalysis_certified);
  assert(aud.clearing_cycle.deficiency == 0);
  assert(aud.clearing_cycle.final_lyapunov < 1e-10);
  assert(aud.capital_autocatalysis.deficiency == 1);
  assert(std::abs(aud.capital_autocatalysis.high_root - 5.0) < 1e-8);
  assert(aud.catalytic_redistribution.directly_incomparable);
  assert(aud.catalytic_redistribution.catalytic_xc_maj_yc);
  std::cout << "[PASS] check_crn_production_cycles (delta0_lyap=" << aud.clearing_cycle.final_lyapunov
            << ", cat_trumping=" << aud.catalytic_redistribution.catalytic_xc_maj_yc << ")\n";
  return 0;
}
