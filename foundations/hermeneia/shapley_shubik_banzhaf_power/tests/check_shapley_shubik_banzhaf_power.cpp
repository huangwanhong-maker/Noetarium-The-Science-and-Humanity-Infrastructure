#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/shapley_shubik_banzhaf_power.hpp>

int main() {
  const auto rep = hermeneia::shapley_shubik_banzhaf_power::audit_weighted_voting_power(6, 4, 2, 2, 1);
  assert(std::abs(rep.shapley_shubik[0] - 2.0 / 3.0) < 1e-14);
  assert(std::abs(rep.shapley_shubik[1] - 1.0 / 6.0) < 1e-14);
  assert(std::abs(rep.shapley_shubik[3]) < 1e-14);
  assert(std::abs(rep.banzhaf[0] - 3.0 / 5.0) < 1e-14);
  assert(std::abs(rep.banzhaf[1] - 1.0 / 5.0) < 1e-14);
  assert(std::abs(rep.banzhaf[3]) < 1e-14);
  assert(std::abs(rep.top_player_ss_banzhaf_diff - 1.0 / 15.0) < 1e-14);
  assert(std::abs(rep.ss_vs_banzhaf_l1_gap - 2.0 / 15.0) < 1e-14);
  assert(rep.dummy_player_detected);
  assert(rep.top_player_has_veto);
  return 0;
}
