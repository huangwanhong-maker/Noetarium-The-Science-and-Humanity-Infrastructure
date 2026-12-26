#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/metapopulation_innovation_arenas.hpp>

int main() {
  const auto rep = economics::metapopulation_innovation_arenas::audit_innovation_arenas(0.40, 0.30, 1.60, 1.20);
  assert(rep.innovation_arenas_certified);
  assert(rep.arena.all_kinetic_criteria_met);
  return 0;
}
