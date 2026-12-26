#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/bottleneck_wasserstein_stability.hpp>

int main() {
  const auto rep = phainein::bottleneck_wasserstein_stability::audit_bottleneck_stability(0.60);
  assert(std::abs(rep.exact_bottleneck_dist - 0.60) < 1e-14);
  assert(std::abs(rep.exact_wasserstein1_dist - 1.20) < 1e-14);
  assert(std::abs(rep.perturbed_total_persistence - 3.60) < 1e-13);
  assert(rep.stability_theorem_holds);
  assert(rep.tight_bound_attained);
  const auto rep_hi = phainein::bottleneck_wasserstein_stability::audit_bottleneck_stability(2.0);
  assert(std::abs(rep_hi.exact_bottleneck_dist - 1.5) < 1e-14);
  assert(rep_hi.stability_theorem_holds);
  return 0;
}
