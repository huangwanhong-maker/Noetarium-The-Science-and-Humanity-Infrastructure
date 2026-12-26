#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/longitudinal_urban_scaling.hpp>

int main() {
  const auto rep = phainein::longitudinal_urban_scaling::audit_longitudinal_scaling(0.95, 0.20, 0.25);
  assert(std::abs(rep.beta_cross_ols - 1.15) < 1e-13);
  assert(std::abs(rep.beta_long_fe - 0.95) < 1e-13);
  assert(std::abs(rep.ergodicity_bias - 0.20) < 1e-13);
  assert(rep.bias_identity_err < 1e-14);
  assert(rep.fe_recovery_err < 1e-14);
  assert(rep.spurious_superlinear_paradox);
  return 0;
}
