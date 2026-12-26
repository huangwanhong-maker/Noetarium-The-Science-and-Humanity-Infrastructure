#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/topological_edge_transit_modes.hpp>

int main() {
  const auto r = urban::topological_edge_transit_modes::audit_edge_transit_band(1.0, 2.0);
  assert(r.edge_transit_certified && r.ssh.winding_number == 1);
  return 0;
}
