#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/information_design_stress_tests.hpp>

int main() {
  const auto rep = economics::information_design_stress_tests::audit_stress_test_design(0.30, 0.50);
  assert(rep.stress_test_certified);
  assert(rep.persuasion.strictly_improves_transparency);
  return 0;
}
