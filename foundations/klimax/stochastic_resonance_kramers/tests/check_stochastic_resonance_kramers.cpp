#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/stochastic_resonance_kramers.hpp>

int main() {
  using namespace klimax::stochastic_resonance_kramers;
  // Default: dV=2.0, A=0.2, active_noise_D=1.0 == D* = dV/2!
  const auto r = analyze_stochastic_resonance({});
  assert(r.certified);
  assert(std::abs(r.optimal_noise_D_star - 1.0) < 1e-12);
  assert(std::abs(r.snr_active - r.snr_peak) < 1e-12);
  assert(r.stationarity_err < 1e-14);
  assert(std::abs(r.log_concavity_at_peak - (-2.0)) < 1e-12);
  assert(std::abs(r.resonance_gain_vs_low - std::exp(6.0) / 16.0) < 1e-10);
  assert(std::abs(r.resonance_gain_vs_high - 16.0 * std::exp(-1.5)) < 1e-10);
  assert(r.non_monotone_peak_holds);

  // Off-peak noise D=0.3 < D* strictly lowers SNR below peak!
  const auto sub = analyze_stochastic_resonance({2.0, 0.2, 0.3, 0.1});
  assert(sub.certified);
  assert(sub.snr_active < sub.snr_peak * 0.5);
  return 0;
}
