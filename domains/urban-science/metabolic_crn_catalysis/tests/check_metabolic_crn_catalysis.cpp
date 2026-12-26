#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/metabolic_crn_catalysis/metabolic_crn_catalysis.hpp"

int main() {
  using namespace urban::metabolic_crn_catalysis;
  const auto aud = audit_urban_metabolic_crn(1.6, 15.0, 0.22, 0.12);
  assert(aud.urban_crn_petz_certified);
  assert(aud.circular_metabolism.lyapunov_monotone_decreasing);
  assert(aud.district_autocatalysis.bistable_autocatalysis);
  assert(std::abs(aud.census_petz_exact.recovery_gap_residual) < 1e-13);
  assert(aud.census_petz_noisy.petz_bound_holds);
  std::cout << "[PASS] check_metabolic_crn_catalysis (petz_eq_err="
            << std::abs(aud.census_petz_exact.recovery_gap_residual) << ")\n";
  return 0;
}
