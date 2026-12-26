#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/voronoi_power_laguerre.hpp>

int main() {
  using namespace ploke::voronoi_power_laguerre;
  // Default q=(5, 4, 3): w=(8, 0, -8), b01=5, b12=9, cost = 16 + 4*1 + 4*1 = 24!
  const auto r = analyze_laguerre_diagram({});
  assert(r.certified);
  assert(std::abs(r.target_q[0] - 5.0) < 1e-13);
  assert(std::abs(r.target_q[1] - 4.0) < 1e-13);
  assert(std::abs(r.target_q[2] - 3.0) < 1e-13);
  assert(std::abs(r.dual_weights_w[0] - 8.0) < 1e-13);
  assert(std::abs(r.dual_weights_w[2] - (-8.0)) < 1e-13);
  assert(std::abs(r.total_transport_cost - 24.0) < 1e-12);
  assert(std::abs(r.capacity_cost_excess - 8.0) < 1e-12);
  assert(r.quota_match_err < 1e-12);
  assert(r.radical_axis_err < 1e-12);

  // Unweighted Voronoi optimum q=(4,4,4): w=(0,0,0), cost = 16.0, excess = 0.0!
  const auto vor = analyze_laguerre_diagram({4.0, 4.0});
  assert(vor.certified);
  assert(std::abs(vor.total_transport_cost - 16.0) < 1e-12);
  assert(std::abs(vor.capacity_cost_excess) < 1e-12);
  return 0;
}
