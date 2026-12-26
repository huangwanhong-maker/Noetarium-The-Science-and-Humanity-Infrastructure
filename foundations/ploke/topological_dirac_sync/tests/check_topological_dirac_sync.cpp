#include <ploke/topological_dirac_sync.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace ploke::topological_dirac_sync;

int main() {
  // 4-node cycle C_4 (n0=4, n1=4, beta_0=1, beta_1=1 -> 2 harmonic zero modes of D)
  const std::vector<Edge> c4 = {{0, 1}, {1, 2}, {2, 3}, {3, 0}};
  const auto sp = audit_topological_dirac(4, c4, 0.5);
  assert(sp.supersymmetric_sq_residual < 1e-14);
  assert(sp.dispersion_residual < 1e-13);
  assert(sp.harmonic_zero_modes == 2);
  assert(std::abs(sp.spectral_gap - 1.0) < 1e-13);  // exact 2 * |m| = 1.0!

  // Higher-order Dirac-Kuramoto synchronization on C_4 with chord
  const std::vector<Edge> c4_chord = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {0, 2}};
  const auto sync = simulate_dirac_kuramoto(4, c4_chord, 2.5, 0.20, 0.04, 240);
  assert(sync.final_node_order_R > 0.98);
  assert(sync.final_edge_sync_mismatch < 0.02);
  assert(sync.synchronized);

  return 0;
}
