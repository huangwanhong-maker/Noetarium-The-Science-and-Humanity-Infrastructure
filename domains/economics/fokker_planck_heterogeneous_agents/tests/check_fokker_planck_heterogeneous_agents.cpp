#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/fokker_planck_heterogeneous_agents.hpp>

int main() {
  const auto rep = economics::fokker_planck_heterogeneous_agents::audit_hact_fokker_planck(2.0, 0.25, 2.5);
  assert(rep.hact_fp_certified);
  assert(rep.fp.central_diff_violates_positivity);
  return 0;
}
