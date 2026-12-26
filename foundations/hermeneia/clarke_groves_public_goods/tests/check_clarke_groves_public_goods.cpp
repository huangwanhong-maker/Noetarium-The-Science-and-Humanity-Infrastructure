#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "hermeneia/clarke_groves_public_goods.hpp"

int main() {
  hermeneia::clarke_groves_public_goods::ClarkeGrovesParams p{};
  const auto r = hermeneia::clarke_groves_public_goods::analyze_clarke_groves(p);
  assert(r.certified);
  assert(r.project_built);
  assert(r.dsic_verified);
  assert(r.no_deficit_verified);
  assert(std::abs(r.total_valuation - 110.0) < 1e-12);
  assert(std::abs(r.total_net_surplus - 10.0) < 1e-12);
  // Only District 0 is pivotal (n_{-0} = -10 < 0 -> t_0 = 10)
  assert(r.pivotal_count == 1);
  assert(std::abs(r.pivot_taxes[0] - 10.0) < 1e-12);
  assert(std::abs(r.pivot_taxes[1]) < 1e-12);
  assert(std::abs(r.pivot_taxes[2]) < 1e-12);
  assert(std::abs(r.pivot_taxes[3]) < 1e-12);
  assert(std::abs(r.total_pivot_revenue - 10.0) < 1e-12);
  assert(r.max_misreport_gain < 1e-11);

  // When cost C = 120 > 110 -> NOT built, check no-build pivotal agent (v3=15, n3=-15, n_{-3}=+5 >= 0 -> t3=5!)
  p.project_cost_C = 120.0;
  const auto r2 = hermeneia::clarke_groves_public_goods::analyze_clarke_groves(p);
  assert(r2.certified && !r2.project_built && r2.dsic_verified);
  assert(std::abs(r2.pivot_taxes[3] - 5.0) < 1e-12);
  return 0;
}
