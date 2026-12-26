#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/berry_phase_ssh_band.hpp>

int main() {
  const auto topo = ploke::berry_phase_ssh_band::audit_ssh_band(1.0, 2.0);
  assert(topo.topological_edge_protected);
  assert(topo.winding_number == 1);
  assert(std::abs(topo.zak_phase - 3.14159265358979323846) < 1e-13);
  assert(std::abs(topo.bulk_band_gap - 2.0) < 1e-14);
  assert(std::abs(topo.edge_decay_ratio - 0.5) < 1e-14);
  assert(std::abs(topo.numerical_winding - 1.0) < 1e-9);
  assert(topo.edge_bulk_eq_residual < 1e-14);

  const auto triv = ploke::berry_phase_ssh_band::audit_ssh_band(2.0, 1.0);
  assert(triv.topological_edge_protected && triv.winding_number == 0 && std::abs(triv.numerical_winding) < 1e-9);
  return 0;
}
