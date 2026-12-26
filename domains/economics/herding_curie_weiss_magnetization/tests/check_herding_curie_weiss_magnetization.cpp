#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/herding_curie_weiss_magnetization.hpp>

int main() {
  const auto r = economics::herding_curie_weiss_magnetization::audit_herding_curie_weiss(1.5, 1.0);
  assert(r.herding_curie_weiss_certified && r.curie_weiss.symmetry_broken);
  return 0;
}
