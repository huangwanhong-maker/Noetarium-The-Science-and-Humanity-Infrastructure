#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/dynamic_zigzag_corridor_topology.hpp>

int main() {
  const auto r = urban::dynamic_zigzag_corridor_topology::audit_zigzag_corridor(1);
  assert(r.zigzag_corridor_certified && r.zigzag.h1_bar_count == 3);
  return 0;
}
