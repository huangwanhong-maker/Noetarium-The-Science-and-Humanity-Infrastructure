#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/blackwell_information_dominance.hpp>

int main() {
  using namespace economics::blackwell_information_dominance;
  const auto rep = analyze_info_dominance({});
  assert(rep.blackwell_certified);
  assert(std::abs(rep.zonoid_contraction_factor - 0.60) < 1e-14);
  assert(std::abs(rep.decision_value_retained - (0.74 / 0.90)) < 1e-13);
  assert(rep.info_bits_destroyed > 0.25);
  return 0;
}
