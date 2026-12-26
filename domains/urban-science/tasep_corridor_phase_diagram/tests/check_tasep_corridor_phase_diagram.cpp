#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/tasep_corridor_phase_diagram.hpp>

int main() {
  const auto r = urban::tasep_corridor_phase_diagram::audit_tasep_corridor(0.30, 0.60, 10);
  assert(r.tasep_corridor_certified);
  assert(std::abs(r.tasep.stationary_current - 0.21) < 1e-14);
  return 0;
}
