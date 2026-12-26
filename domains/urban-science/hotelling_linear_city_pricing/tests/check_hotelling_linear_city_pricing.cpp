#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/hotelling_linear_city_pricing.hpp>

int main() {
  using namespace urban::hotelling_linear_city_pricing;
  const auto rep = analyze_linear_city({});
  assert(rep.hotelling_city_certified);
  assert(std::abs(rep.equilibrium_markup - 12.0) < 1e-12);
  assert(std::abs(rep.excess_commute_cost - 0.75) < 1e-12);
  assert(std::abs(rep.spe_vs_social_ratio - 4.0) < 1e-12);
  return 0;
}
