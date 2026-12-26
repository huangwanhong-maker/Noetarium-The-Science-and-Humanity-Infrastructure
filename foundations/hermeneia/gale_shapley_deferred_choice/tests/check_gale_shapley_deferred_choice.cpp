#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <hermeneia/gale_shapley_deferred_choice.hpp>

int main() {
  using namespace hermeneia::gale_shapley_deferred_choice;
  // Mode 0: Abdulkadiroglu-Sonmez Boston instability & manipulation vs DA stability & strategyproofness
  const auto m0 = analyze_school_choice({0});
  assert(m0.certified);
  assert(m0.boston_assign[0] == 2 && m0.boston_assign[1] == 0 && m0.boston_assign[2] == 1 && m0.boston_assign[3] == 2);
  assert(m0.student_da_assign[0] == 1 && m0.student_da_assign[1] == 2 && m0.student_da_assign[2] == 0 && m0.student_da_assign[3] == 2);
  assert(m0.boston_blocking_pairs == 1);
  assert(m0.boston_max_manip_gain == 1);
  assert(m0.student_da_blocking_pairs == 0);
  assert(m0.school_da_blocking_pairs == 0);
  assert(m0.student_da_max_manip_gain == 0);
  assert(m0.boston_unstable_or_manip);
  assert(m0.da_stable_and_strategyproof);

  // Mode 1: Knuth-Conway Lattice Polarization
  const auto m1 = analyze_school_choice({1});
  assert(m1.certified);
  assert(m1.student_da_assign[0] == 0 && m1.student_da_assign[1] == 1);
  assert(m1.school_da_assign[0] == 1 && m1.school_da_assign[1] == 0);
  assert(m1.lattice_student_advantage == 2);
  assert(m1.lattice_school_advantage == 2);
  assert(m1.lattice_polarization_holds);
  return 0;
}
