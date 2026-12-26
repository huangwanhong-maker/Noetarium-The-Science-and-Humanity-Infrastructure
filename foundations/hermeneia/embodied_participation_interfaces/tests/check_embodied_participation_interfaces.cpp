#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/embodied_participation_interfaces.hpp>

int main() {
  const auto rep = hermeneia::embodied_participation_interfaces::audit_embodied_participation(80, 0.08, 0.25);
  assert(rep.full_embodied.valid_embodied_participant);
  assert(rep.external_ga.final_betti == 1);
  assert(rep.full_embodied.final_betti == 11);
  assert(std::abs(rep.polling_savings_vs_ga - 80.0) < 1e-12);
  assert(rep.four_way_ablation_verified);
  assert(rep.reward_hacking_closure_necessary);
  assert(rep.coopt_escapes_static_optimum);
  assert(rep.frontier_escape_ratio > 3.5);
  assert(rep.cycle_axis.size() == 9);
  return 0;
}
