#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/signature_rmt_markets/signature_rmt_markets.hpp"

int main() {
  using namespace economics::signature_rmt_markets;

  const auto rep = analyze_signature_rmt_markets(1.05, 0.25, 1.10, 1.0);
  // Rough-path signature algebra
  assert(rep.lead_lag.all_rough_path_laws_exact);
  assert(rep.lead_lag.chen_identity_err < 1e-12);
  assert(rep.lead_lag.shuffle_identity_err < 1e-12);
  assert(rep.lead_lag.reparam_invariance_err < 1e-12);
  assert(rep.lead_lag.antisymmetry_err < 1e-12);
  assert(std::abs(rep.lead_lag.levy_signed_area) > 2.0);  // pi * sin(1.05) ~ 2.72
  assert(std::abs(rep.lead_lag.levy_signed_area + rep.lead_lag.reversed_levy_area) < 1e-12);

  // Marchenko-Pastur & BBP systemic spike
  assert(std::abs(rep.systemic_rmt.mp_lambda_minus - 0.25) < 1e-12);
  assert(std::abs(rep.systemic_rmt.mp_lambda_plus - 2.25) < 1e-12);
  assert(std::abs(rep.systemic_rmt.bbp_threshold_theta - 0.5) < 1e-12);
  assert(rep.systemic_rmt.spike_detached);
  assert(rep.systemic_rmt.bbp_outlier_lambda > rep.systemic_rmt.mp_lambda_plus);
  assert(rep.systemic_rmt.bbp_overlap_sq > 0.5);
  assert(rep.systemic_rmt.r_transform_additivity_err < 1e-12);
  assert(rep.systemic_rmt.moment_cumulant_err < 1e-12);

  // Subcritical spike theta = 0.3 < sqrt(0.25) = 0.5 sticks to bulk edge 2.25
  const auto sub = analyze_signature_rmt_markets(1.05, 0.25, 0.30, 1.0);
  assert(!sub.systemic_rmt.spike_detached);
  assert(std::abs(sub.systemic_rmt.bbp_outlier_lambda - 2.25) < 1e-12);
  assert(std::abs(sub.systemic_rmt.bbp_overlap_sq) < 1e-12);

  std::cout << "check_signature_rmt_markets passed all assertions.\n";
  return 0;
}
