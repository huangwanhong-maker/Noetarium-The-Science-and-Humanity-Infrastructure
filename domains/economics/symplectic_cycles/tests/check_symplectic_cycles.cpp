#include <economics/symplectic_cycles/goodwin_rg_cycles.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace economics::symplectic_cycles;

int main() {
  const auto gw = audit_symplectic_goodwin(1.0, 1.5, 0.8, 1.2, 0.85, 0.80, 0.06, 400);
  assert(std::abs(gw.eq_wage_share - (2.0 / 3.0)) < 1e-14);
  assert(std::abs(gw.eq_employment - (2.0 / 3.0)) < 1e-14);
  assert(gw.initial_hamiltonian > gw.min_hamiltonian);
  assert(gw.symplectic_dominates_euler);
  assert(gw.yoshida4_max_H_err < 1e-6);
  assert(gw.yoshida_symplectic_err < 1e-8);
  assert(gw.euler_max_H_err > 0.05);

  const auto mc = audit_macro_cusp_rg(2.5, 3.0);
  assert(std::abs(mc.leverage_splitting_a - (-1.5)) < 1e-14);
  assert(mc.all_scaling_laws_exact);
  assert(std::abs(mc.wf_u_star - (1.0 / 3.0)) < 1e-14);
  assert(mc.exact_rescue_hysteresis_width > 1.4);
  assert(std::abs(mc.numeric_hysteresis_width - mc.exact_rescue_hysteresis_width) < 0.04);

  return 0;
}
