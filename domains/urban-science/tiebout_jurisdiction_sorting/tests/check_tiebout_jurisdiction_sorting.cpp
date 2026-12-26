#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/tiebout_jurisdiction_sorting.hpp>

int main() {
  using namespace urban::tiebout_jurisdiction_sorting;
  const auto rep = analyze_jurisdiction_sorting({});
  assert(rep.tiebout_certified);
  assert(std::abs(rep.fiscal_divergence_ratio - 3.0) < 1e-14);
  assert(rep.per_capita_sorting_dividend > 1.0);
  assert(rep.taste_heterogeneity_kl > 0.12);
  return 0;
}
