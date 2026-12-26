#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "klimax/crn_deficiency_thermo.hpp"

int main() {
  using namespace klimax::crn_deficiency_thermo;

  // 1. Feinberg Deficiency-Zero catalytic 3-cycle
  const auto dz = audit_deficiency_zero_cycle(1.6, 0.8, 1.4, 0.7, 1.2, 0.9, 3.0);
  assert(dz.deficiency == 0);
  assert(dz.steady_state_residual < 1e-13);
  assert(dz.mass_conservation_err < 1e-13);
  assert(dz.lyapunov_monotone_decreasing);
  assert(dz.final_lyapunov < 1e-10);
  assert(std::abs(dz.wegscheider_affinity - std::log((1.6 * 1.4 * 1.2) / (0.8 * 0.7 * 0.9))) < 1e-13);

  // Detailed balance case (Wegscheider affinity == 0)
  const auto db = audit_deficiency_zero_cycle(2.0, 1.0, 1.0, 2.0, 1.5, 1.5, 3.0);
  assert(std::abs(db.wegscheider_affinity) < 1e-14);
  assert(db.lyapunov_monotone_decreasing);

  // 2. Feinberg Deficiency-One Schlogl autocatalytic bistability: -(x-1)(x-3)(x-5)
  const auto sc = analyze_schlogl_autocatalysis(1.0, 9.0, 23.0, 15.0);
  assert(sc.deficiency == 1);
  assert(sc.cubic_discriminant > 0.0);
  assert(sc.bistable_autocatalysis);
  assert(std::abs(sc.low_root - 1.0) < 1e-8);
  assert(std::abs(sc.saddle_root - 3.0) < 1e-8);
  assert(std::abs(sc.high_root - 5.0) < 1e-8);

  std::cout << "[PASS] check_crn_deficiency_thermo (delta0_lyap=" << dz.final_lyapunov
            << ", schlogl_roots=" << sc.low_root << "/" << sc.saddle_root << "/" << sc.high_root << ")\n";
  return 0;
}
