#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/arrow_gibbard_obstruction.hpp>

int main() {
  const auto rep = hermeneia::arrow_gibbard_obstruction::audit_social_choice_obstructions(1.0, 4.0, 9.0);
  assert(rep.condorcet_cycle_detected);
  assert(rep.sen_liberal_paradox_witnessed);
  assert(rep.gibbard_manipulation_witnessed);
  assert(rep.borda_manipulator_gain == 1);
  assert(std::abs(rep.black_median_outcome - 4.0) < 1e-14);
  assert(rep.black_max_manipulation_gain < 1e-14);
  assert(rep.black_condorcet_winner_verified);
  assert(std::abs(rep.mean_rule_manipulation_gain - 1.0) < 1e-13);
  return 0;
}
