#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/urban_evacuation_maxflow_mincut.hpp>

int main() {
  using namespace urban::urban_evacuation_maxflow_mincut;
  const auto rep = analyze_evacuation({});
  assert(rep.evacuation_certified);
  assert(std::abs(rep.max_evacuation_rate - 13.0) < 1e-12);
  assert(std::abs(rep.bottleneck_cut_cap - 13.0) < 1e-12);
  assert(rep.bridge_is_binding);

  const auto sat = analyze_evacuation({10.0, 10.0, 10.0});
  assert(sat.evacuation_certified);
  assert(std::abs(sat.max_evacuation_rate - 17.0) < 1e-12);
  assert(!sat.bridge_is_binding);
  return 0;
}
