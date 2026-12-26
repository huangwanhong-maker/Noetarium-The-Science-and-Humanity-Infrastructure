#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/kpz_urban_fronts/kpz_urban_fronts.hpp"

int main() {
  using namespace urban::kpz_urban_fronts;

  const auto rep = analyze_kpz_urban_fronts(0.12, 0.60, 2.00, 0.36, 1.20);
  // Cole-Hopf urban traffic/sprawl front
  assert(std::abs(rep.front.shock_speed - 1.1) < 1e-13);
  assert(rep.front.cole_hopf_match_err < 1e-13);
  assert(rep.front.burgers_pde_max_res < 1e-9);
  assert(rep.front.momentum_conservation_err < 1e-12);
  assert(std::abs(rep.front.kpz_alpha - 0.5) < 1e-15);
  assert(std::abs(rep.front.kpz_z - 1.5) < 1e-15);
  assert(std::abs(rep.front.kpz_beta - 1.0 / 3.0) < 1e-15);
  assert(rep.front.galilean_residual < 1e-15);

  // Urban sensor RMT BBP event detectability (theta=1.2 > sqrt(0.36)=0.6)
  assert(std::abs(rep.sensor_rmt.bbp_critical_theta - 0.6) < 1e-12);
  assert(std::abs(rep.sensor_rmt.mp_lambda_plus - 2.56) < 1e-12);
  assert(rep.sensor_rmt.event_detectable);
  assert(rep.sensor_rmt.bbp_top_eigenvalue > 2.56);
  // Decreasing viscosity sharpens congestion shock and approaches tropical Hopf-Lax!
  assert(rep.sensor_rmt.gradient_sweep.back() > rep.sensor_rmt.gradient_sweep.front() * 2.5);
  assert(rep.sensor_rmt.hopf_lax_gap_sweep.back() < rep.sensor_rmt.hopf_lax_gap_sweep.front());

  std::cout << "check_kpz_urban_fronts passed all assertions.\n";
  return 0;
}
