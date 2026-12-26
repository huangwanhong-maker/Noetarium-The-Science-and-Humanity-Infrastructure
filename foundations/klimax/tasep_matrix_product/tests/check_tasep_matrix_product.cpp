#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/tasep_matrix_product.hpp>

int main() {
  const auto r = klimax::tasep_matrix_product::audit_tasep_mpa(0.30, 0.60, 10);
  assert(r.phase == klimax::tasep_matrix_product::TasepPhase::LowDensity);
  assert(std::abs(r.bulk_density - 0.30) < 1e-14);
  assert(std::abs(r.stationary_current - 0.21) < 1e-14);
  assert(std::abs(r.shock_density_jump - 0.40) < 1e-14);
  assert(std::abs(r.finite_L_mc_current - (2.0 / 7.0)) < 1e-14);
  assert(r.particle_hole_current_err < 1e-14);
  assert(r.particle_hole_density_err < 1e-14);
  assert(r.current_bounded_by_quarter);

  const auto mc = klimax::tasep_matrix_product::audit_tasep_mpa(0.75, 0.80, 10);
  assert(mc.phase == klimax::tasep_matrix_product::TasepPhase::MaximalCurrent);
  assert(std::abs(mc.stationary_current - 0.25) < 1e-14);
  assert(std::abs(mc.bulk_density - 0.50) < 1e-14);
  return 0;
}
