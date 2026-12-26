#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/unbalanced_migration_transport.hpp>

int main() {
  const auto rep = urban::unbalanced_migration_transport::audit_unbalanced_migration(0.25, 1.00, 1.50);
  assert(rep.unbalanced_migration_certified);
  assert(rep.uot.transported_mass > 4.0 && rep.uot.transported_mass < 6.0);
  return 0;
}
