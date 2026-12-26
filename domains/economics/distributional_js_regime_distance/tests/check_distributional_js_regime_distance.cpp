#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "economics/distributional_js_regime_distance.hpp"

int main() {
  economics::distributional_js_regime_distance::RegimeDistanceParams p{};
  const auto rep = economics::distributional_js_regime_distance::analyze_regime_distance(p);
  assert(rep.regime_metric_certified);
  assert(std::abs(rep.tv_divergence - 0.4) < 1e-12);
  assert(rep.metric_distance_bits > 0.3 && rep.metric_distance_bits < 1.0);
  return 0;
}
