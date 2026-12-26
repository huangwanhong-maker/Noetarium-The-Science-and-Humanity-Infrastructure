#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/graphon_mean_field_games.hpp>

int main() {
  const auto rep = ploke::graphon_mean_field_games::audit_graphon_mfg(0.80, 0.20, 0.50, 4.0, 2.0);
  assert(std::abs(rep.lambda_plus - 0.50) < 1e-14);
  assert(std::abs(rep.lambda_minus - 0.30) < 1e-14);
  assert(std::abs(rep.contraction_rate - 0.25) < 1e-14);
  assert(rep.banach_contraction);
  assert(std::abs(rep.eq_symmetric_mean - 4.0) < 1e-13);
  assert(std::abs(rep.eq_polarization_gap - 40.0 / 17.0) < 1e-13);
  assert(rep.fixed_point_residual < 1e-14);
  assert(rep.picard_convergence_err < 1e-13);
  return 0;
}
