#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/tiebout_fiscal_sorting.hpp>

int main() {
  using namespace hermeneia::tiebout_fiscal_sorting;
  // Default: tH=12, tL=4, c=1 => G_mix=8, G_H=12, G_L=4, p=(3/4, 1/4)
  // Exact avg gain = 8 * [ (3/4)*ln(3/2) + (1/4)*ln(1/2) ] = 6*ln(3/2) - 2*ln(2)
  const auto r = analyze_tiebout_sorting({});
  assert(r.certified);
  assert(std::abs(r.G_mixed - 8.0) < 1e-14);
  assert(std::abs(r.G_sorted_H - 12.0) < 1e-14);
  assert(std::abs(r.G_sorted_L - 4.0) < 1e-14);
  const double expected_gain = 6.0 * std::log(1.5) - 2.0 * std::log(2.0);
  assert(std::abs(r.avg_sorting_gain - expected_gain) < 1e-13);
  assert(r.kl_identity_err < 1e-13);
  assert(r.samuelson_mixed_err < 1e-13);
  assert(r.gain_high_type > 0.0 && r.gain_low_type > 0.0);
  assert(r.strict_pareto_gain);

  // Homogeneous city tH = tL = 6: zero sorting gain!
  const auto hom = analyze_tiebout_sorting({6.0, 6.0, 1.0});
  assert(hom.certified && std::abs(hom.avg_sorting_gain) < 1e-13);
  return 0;
}
