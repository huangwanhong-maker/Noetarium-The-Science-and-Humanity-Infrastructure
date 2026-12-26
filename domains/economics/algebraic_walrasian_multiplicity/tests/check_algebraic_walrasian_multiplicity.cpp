#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/algebraic_walrasian_multiplicity.hpp>

int main() {
  const auto r = economics::algebraic_walrasian_multiplicity::audit_walrasian_multiplicity(3.0, 0.0);
  assert(r.walrasian_index_certified && r.walras.real_equilibria_count == 3 && r.walras.dierker_index_sum == 1);
  return 0;
}
