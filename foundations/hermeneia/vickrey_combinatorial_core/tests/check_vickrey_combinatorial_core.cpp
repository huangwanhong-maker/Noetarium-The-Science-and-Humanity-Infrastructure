#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/vickrey_combinatorial_core.hpp>

int main() {
  const auto rep = hermeneia::vickrey_combinatorial_core::audit_core_selecting_auction(6.0, 10.0);
  assert(std::abs(rep.efficient_welfare - 12.0) < 1e-14);
  assert(std::abs(rep.vcg_total_revenue - 8.0) < 1e-14);
  assert(std::abs(rep.vcg_core_blocking_deficit - 2.0) < 1e-14);
  assert(!rep.vcg_in_core);
  assert(std::abs(rep.core_total_revenue - 10.0) < 1e-14);
  assert(rep.core_blocking_deficit == 0.0);
  assert(rep.nearest_vcg_in_core);
  assert(std::abs(rep.max_shading_incentive - 1.0) < 1e-14);
  assert(rep.vcg_collapse_at_equal_v == 0.0);
  return 0;
}
