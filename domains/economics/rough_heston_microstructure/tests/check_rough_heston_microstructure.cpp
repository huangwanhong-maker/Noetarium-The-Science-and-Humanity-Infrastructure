#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/rough_heston_microstructure.hpp>

int main() {
  const auto r = economics::rough_heston_microstructure::audit_rough_heston(0.25, 1.0, 1.0);
  assert(r.rough_heston_certified && r.rough.rough_regime_active);
  return 0;
}
