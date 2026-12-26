#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/epistemic_standing_commons/epistemic_standing_commons.hpp"

int main() {
  using namespace urban::epistemic_standing_commons;

  const auto aud = audit_epistemic_standing_commons(0.88, 3.5, 2, 6, 1.40);
  assert(aud.civic_audit_certified);
  assert(aud.standing.pareto_dominates_4d);
  assert(aud.standing.binary_quotient_reverses_pareto);
  assert(aud.standing.type3_criticality_asymmetry);
  assert(aud.standing.type4_horizon_truncation);
  assert(aud.fairness_gap_index > 0.60);
  assert(aud.neighborhood_mobius.exact_recovery);
  assert(aud.commons_flux_probe.exact_recovery);
  assert(std::abs(aud.commons_flux_probe.recovered_flux_rad - 1.40) < 1e-12);

  std::cout << "[PASS] check_epistemic_standing_commons (fairness_gap=" << aud.fairness_gap_index
            << ", flux_err=" << aud.commons_flux_probe.flux_err << ")\n";
  return 0;
}
