#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/graph_cut_maxflow_mincut.hpp>

int main() {
  using namespace ploke::graph_cut_maxflow_mincut;
  // Default bridge_cb = 4: middle cut = 4 + 9 = 13 < 17; bridge shadow price = 1!
  const auto r = analyze_maxflow_mincut({});
  assert(r.certified);
  assert(std::abs(r.max_flow - 13.0) < 1e-12);
  assert(std::abs(r.min_cut_cap - 13.0) < 1e-12);
  assert(r.duality_gap < 1e-12);
  assert(r.max_conservation_err < 1e-12);
  assert(r.comp_slackness_err < 1e-12);
  assert(std::abs(r.bridge_shadow_price - 1.0) < 1e-9);
  assert(r.in_cut_S[0] == 1 && r.in_cut_S[1] == 1 && r.in_cut_S[2] == 1 && r.in_cut_S[5] == 0);

  // Saturated regime bridge_cb = 10 > 8: north-source cut {0,2} = 17 binds, shadow price = 0!
  const auto sat = analyze_maxflow_mincut({10.0, 10.0, 10.0});
  assert(sat.certified);
  assert(std::abs(sat.max_flow - 17.0) < 1e-12);
  assert(std::abs(sat.min_cut_cap - 17.0) < 1e-12);
  assert(std::abs(sat.bridge_shadow_price) < 1e-9);
  return 0;
}
