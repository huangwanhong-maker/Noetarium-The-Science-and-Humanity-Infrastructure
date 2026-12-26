#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/symplectic_pontryagin_control.hpp>

int main() {
  const auto rep = klimax::symplectic_pontryagin_control::audit_pontryagin_turnpike(2.0, 1.0, 4.0, 4.0);
  assert(std::abs(rep.trace_M - 2.0) < 1e-14);
  assert(std::abs(rep.det_M - (-3.0)) < 1e-14);
  assert(std::abs(rep.mu_unstable - 3.0) < 1e-14);
  assert(std::abs(rep.mu_stable - (-1.0)) < 1e-14);
  assert(std::abs(rep.saddle_feedback_slope - (-2.0)) < 1e-14);
  assert(rep.saddle_eigen_residual < 1e-14);
  assert(rep.undiscounted_H_err < 1e-12);
  assert(rep.saddle_path_certified);
  return 0;
}
