#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/school_choice_boston_vs_da.hpp>

int main() {
  using namespace urban::school_choice_boston_vs_da;
  const auto r0 = analyze_district_choice({0});
  assert(r0.school_choice_certified);
  assert(r0.boston_justified_envy == 1);
  assert(r0.da_justified_envy == 0);
  assert(r0.boston_gamable);
  assert(r0.da_strategyproof);

  const auto r1 = analyze_district_choice({1});
  assert(r1.school_choice_certified);
  assert(r1.da_justified_envy == 0 && r1.da_strategyproof);
  return 0;
}
