#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/categorical_convex_duality.hpp>

int main() {
  const auto rep = hermeneia::categorical_convex_duality::audit_fenchel_rockafellar(2.0, 4.0, 1.0, 5.0, 1.0);
  // At a1=2, a2=4, kappa=1, d1=5, d2=1, c=(2,2):
  // x1* = (2 + 6)/(2 + 2) = 2.0, x2* = (2 + 4)/(4 + 2) = 1.0!
  // Ax* = (3, 1), y** = 1 * (3-5, 1-1) = (-2, 0)!
  assert(std::abs(rep.x_star[0] - 2.0) < 1e-14);
  assert(std::abs(rep.x_star[1] - 1.0) < 1e-14);
  assert(std::abs(rep.y_dual_star[0] - (-2.0)) < 1e-14);
  assert(std::abs(rep.y_dual_star[1] - 0.0) < 1e-14);
  // f(2,1) = 0.5*(8 + 4) - (4 + 2) = 0, g(3,1) = 0.5*1*(4 + 0) = 2.0 => primal_opt = 2.0!
  assert(std::abs(rep.primal_opt - 2.0) < 1e-13);
  assert(std::abs(rep.dual_opt - 2.0) < 1e-13);
  assert(rep.strong_duality_certified);
  return 0;
}
