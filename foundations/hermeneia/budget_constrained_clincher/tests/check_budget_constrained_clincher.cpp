#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/budget_constrained_clincher.hpp>

int main() {
  const auto r = hermeneia::budget_constrained_clincher::audit_budget_clincher(10.0, 4.0, 6.0, 8.0);
  assert(r.clinching_certified);
  assert(std::abs(r.alloc_x1 - (2.0 / 3.0)) < 1e-14);
  assert(std::abs(r.alloc_x2 - (1.0 / 3.0)) < 1e-14);
  assert(std::abs(r.pay_t1 - 4.0) < 1e-14);
  assert(std::abs(r.pay_t2 - 4.0 * std::log(1.5)) < 1e-14);
  assert(std::abs(r.util_u1 - (8.0 / 3.0)) < 1e-14);
  assert(std::abs(r.vcg_budget_deficit - 2.0) < 1e-14);
  return 0;
}
