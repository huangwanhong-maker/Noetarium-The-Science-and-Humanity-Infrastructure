#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/lagrangian_dAlembert_mobility.hpp>

int main() {
  const auto rep = ploke::lagrangian_dAlembert_mobility::audit_lagrangian_dAlembert(1.0, 4.0, 4.0, 2.0, 3.0);
  assert(std::abs(rep.init_energy_E0 - 18.0) < 1e-14);
  assert(std::abs(rep.critical_gamma - 4.0) < 1e-14);
  assert(std::abs(rep.damping_ratio_zeta - 1.0) < 1e-14);
  assert(std::abs(rep.asymptotic_entropy_dS - 9.0) < 1e-14);
  assert(rep.critically_damped_regime);
  assert(rep.second_law_monotone);
  assert(rep.first_law_conservation_err < 1e-11);
  assert(rep.final_entropy > 8.9);
  return 0;
}
