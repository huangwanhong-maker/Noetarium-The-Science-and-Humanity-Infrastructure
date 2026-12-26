#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/noether_growth_conservation.hpp>

int main() {
  const auto r = klimax::noether_growth_conservation::audit_noether_growth(0.08, 0.04, 10.0);
  assert(r.noether_growth_certified);
  assert(std::abs(r.growth_rate_g - 0.04) < 1e-14);
  assert(std::abs(r.optimal_saving_rate - 0.50) < 1e-14);
  assert(std::abs(r.noether_I2_shadow_k - 25.0) < 1e-13);
  assert(std::abs(r.weitzman_nnp_t0 - (std::log(0.4) + 1.0)) < 1e-13);
  assert(r.max_noether_drift < 1e-13 && r.weitzman_nnp_err < 1e-13);
  return 0;
}
