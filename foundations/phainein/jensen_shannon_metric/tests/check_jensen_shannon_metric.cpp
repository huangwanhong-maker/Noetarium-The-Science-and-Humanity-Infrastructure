#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "phainein/jensen_shannon_metric.hpp"

int main() {
  phainein::jensen_shannon_metric::JsMetricParams p{};
  p.regime_shift_lam = 0.80;
  const auto r = phainein::jensen_shannon_metric::analyze_js_metric(p);
  assert(r.certified);
  assert(r.symmetry_err < 1e-13);
  assert(r.entropy_identity_err < 1e-13);
  assert(r.triangle_slack >= -1e-13);
  assert(r.sandwich_holds);
  // Exact TV(P, Q(0.8)): 0.5 * 0.8 * (0.4 + 0.1 + 0.1 + 0.4) = 0.4
  assert(std::abs(r.tv_distance - 0.4) < 1e-12);
  assert(r.js_bits > 0.0 && r.js_bits < 1.0);
  assert(r.djs_sweep[0] < 1e-12 && r.djs_sweep[8] > r.djs_sweep[4]);
  return 0;
}
