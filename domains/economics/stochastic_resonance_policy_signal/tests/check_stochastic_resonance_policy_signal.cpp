#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/stochastic_resonance_policy_signal.hpp>

int main() {
  using namespace economics::stochastic_resonance_policy_signal;
  const auto rep = analyze_policy_resonance({});
  assert(rep.policy_resonance_certified);
  assert(std::abs(rep.optimal_market_noise - 1.0) < 1e-12);
  assert(std::abs(rep.snr_efficiency_ratio - 1.0) < 1e-12);
  assert(rep.low_noise_amplification > 25.0);
  return 0;
}
