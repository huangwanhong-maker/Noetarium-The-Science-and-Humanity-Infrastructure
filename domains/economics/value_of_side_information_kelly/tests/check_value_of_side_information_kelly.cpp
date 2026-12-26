#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/value_of_side_information_kelly.hpp>

int main() {
  using namespace economics::value_of_side_information_kelly;
  const auto rep = analyze_side_info_value({});
  assert(rep.kelly_shannon_certified);
  assert(std::abs(rep.growth_rate_gain_bits - rep.mutual_info_bits) < 1e-13);
  assert(rep.ten_round_wealth_mult > 30.0);
  return 0;
}
