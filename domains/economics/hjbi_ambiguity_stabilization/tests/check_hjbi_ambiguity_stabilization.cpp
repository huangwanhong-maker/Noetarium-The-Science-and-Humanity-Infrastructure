#include <cmath>
#include <cstdlib>
#include <iostream>

#include "economics/hjbi_ambiguity_stabilization.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = economics::hjbi_ambiguity_stabilization::audit_macro_ambiguity_stabilization();
  require(rep.robust_control_stabilizes, "robust macro stabilizes");
  require(rep.ambiguity_breakdown_detected, "breakdown detected");
  require(rep.liquidity_duality_exact, "liquidity hopf-cole exact");
  require(std::abs(rep.macro_hjbi.p_riccati - 3.0) < 1e-12, "exact P*=3");
  require(rep.liquidity_hopf_cole.control_savings_s0 > 2.5, "macro savings");
  std::cout << "check_hjbi_ambiguity_stabilization passed.\n";
  return 0;
}
