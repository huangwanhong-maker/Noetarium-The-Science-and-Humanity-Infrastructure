#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/tropical_bellman_minplus.hpp>

int main() {
  const auto r = ploke::tropical_bellman_minplus::audit_minplus_calculus(6.0, 2.0, 4.0, 1.0, 3.0, 2.0);
  assert(r.minplus_certified);
  assert(std::abs(r.pboo_delay - 5.0) < 1e-14);
  assert(std::abs(r.max_backlog - 12.0) < 1e-14);
  assert(std::abs(r.naive_delay - (43.0 / 6.0)) < 1e-14);
  assert(std::abs(r.pboo_delay_saving - (13.0 / 6.0)) < 1e-14);
  assert(r.inf_conv_grid_err < 1e-13);
  return 0;
}
