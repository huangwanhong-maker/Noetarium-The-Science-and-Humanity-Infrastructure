#include <urban/critical_scaling_cities/urban_scaling_catastrophe.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace urban::critical_scaling_cities;

int main() {
  const auto bw = audit_urban_allometric_scaling(1.0, 2.0);
  assert(std::abs(bw.bettencourt_delta - (1.0 / 6.0)) < 1e-15);
  assert(std::abs(bw.beta_superlinear - (7.0 / 6.0)) < 1e-15);
  assert(std::abs(bw.beta_sublinear - (5.0 / 6.0)) < 1e-15);
  assert(bw.conservation_residual < 1e-15);
  assert(bw.ten_x_innovation_factor > 14.6 && bw.ten_x_innovation_factor < 14.75);
  assert(bw.ten_x_infra_factor > 6.8 && bw.ten_x_infra_factor < 6.85);
  assert(bw.rg_hyperscaling_exact);

  const auto tr = audit_urban_transit_hysteresis(1.5, 0.05);
  assert(tr.exact_hysteresis_width > 1.4);
  assert(tr.width_error < 0.04);
  assert(std::abs(tr.transit_branch_at_zero - std::sqrt(1.5)) < 1e-10);
  assert(std::abs(tr.car_branch_at_zero + std::sqrt(1.5)) < 1e-10);
  assert(tr.yoshida_urban_symplectic);
  assert(tr.yoshida_urban_cycle_H_err < 1e-6);

  return 0;
}
