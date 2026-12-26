#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/bezout_nash_algebraic.hpp>

int main() {
  const auto r = hermeneia::bezout_nash_algebraic::audit_walrasian_cubic(3.0, 0.0);
  assert(r.index_theorem_certified);
  assert(std::abs(r.discriminant_delta - 108.0) < 1e-13);
  assert(std::abs(r.cusp_critical_b - 2.0) < 1e-13);
  assert(r.real_equilibria_count == 3 && r.stable_count == 2 && r.unstable_count == 1);
  assert(r.dierker_index_sum == 1);
  assert(r.max_root_residual < 1e-13);

  const auto u = hermeneia::bezout_nash_algebraic::audit_walrasian_cubic(1.0, 2.0);
  assert(u.index_theorem_certified && u.real_equilibria_count == 1 && u.dierker_index_sum == 1);
  return 0;
}
