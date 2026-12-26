#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/heterogeneous_graphon_commuting.hpp>

int main() {
  const auto rep = urban::heterogeneous_graphon_commuting::audit_graphon_commuting(0.80, 0.20, 0.50, 4.0, 2.0);
  assert(rep.graphon_commuting_certified);
  return 0;
}
