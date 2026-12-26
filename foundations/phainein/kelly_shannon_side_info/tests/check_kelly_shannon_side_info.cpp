#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/kelly_shannon_side_info.hpp>

int main() {
  using namespace phainein::kelly_shannon_side_info;
  // Fair coin p=0.5, BSC error q=0.1: g*(X)=0, g*(X|Y) == I(X;Y) == 1 - H2(0.1)
  const auto r = analyze_kelly_side_info({0.5, 0.1});
  assert(r.certified);
  assert(std::abs(r.kelly_no_info_bits) < 1e-14);
  const double h01 = -(0.1 * std::log2(0.1) + 0.9 * std::log2(0.9));
  assert(std::abs(r.mutual_info_bits - (1.0 - h01)) < 1e-13);
  assert(std::abs(r.kelly_growth_gain - r.mutual_info_bits) < 1e-13);
  assert(r.kelly_mi_err < 1e-13);

  // Biased prior p=0.75, q=0.20: still satisfies exact Delta g* == I(X;Y)!
  const auto b = analyze_kelly_side_info({0.75, 0.20});
  assert(b.certified);
  assert(b.kelly_no_info_bits > 0.1);
  assert(b.kelly_mi_err < 1e-13);
  return 0;
}
