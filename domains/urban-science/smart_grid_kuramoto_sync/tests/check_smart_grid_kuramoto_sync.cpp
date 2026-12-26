#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "urban/smart_grid_kuramoto_sync.hpp"

int main() {
  urban::smart_grid_kuramoto_sync::SmartGridSyncParams p{};
  const auto rep = urban::smart_grid_kuramoto_sync::analyze_smart_grid_sync(p);
  assert(rep.grid_sync_certified);
  assert(std::abs(rep.sync_stability_margin - 1.5) < 1e-12);
  assert(rep.phase_coherence_pct > 90.0 && rep.phase_coherence_pct < 100.0);
  assert(rep.kuramoto.rk4_lock_err < 1e-5);
  return 0;
}
