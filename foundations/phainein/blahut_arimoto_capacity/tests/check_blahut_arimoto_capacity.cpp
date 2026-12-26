#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/blahut_arimoto_capacity.hpp>

int main() {
  const auto r = phainein::blahut_arimoto_capacity::audit_blahut_arimoto(0.25, 4.0, 1.0, 3.0);
  assert(r.capacity_certified);
  assert(r.ba_convergence_err < 1e-12 && r.ba_sandwich_gap < 1e-12);
  assert(std::abs(r.wf_water_level - 4.0) < 1e-14);
  assert(std::abs(r.wf_power_1 - 3.0) < 1e-14 && std::abs(r.wf_power_2 - 1.0) < 1e-14);
  assert(std::abs(r.wf_attention_gain - 0.5 * std::log(16.0 / 15.0)) < 1e-14);
  return 0;
}
