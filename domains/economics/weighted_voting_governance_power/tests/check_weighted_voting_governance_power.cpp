#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/weighted_voting_governance_power.hpp>

int main() {
  const auto rep = economics::weighted_voting_governance_power::audit_governance_power(6, 4, 2, 2, 1);
  assert(rep.governance_power_certified);
  assert(rep.power.dummy_player_detected);
  assert(rep.power.top_player_has_veto);
  return 0;
}
