#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/stabilizer_dissipative_relay.hpp>

int main() {
  const auto rep = klimax::stabilizer_dissipative_relay::audit_stabilizer_dissipative_relay(0.85, 0.30, 12.0);
  assert(std::abs(rep.idle_power_fraction - 0.0225) < 1e-14);
  assert(std::abs(rep.idle_power_savings - 0.9775) < 1e-14);
  assert(std::abs(rep.retention_fidelity - 0.70) < 1e-14);
  assert(std::abs(rep.relay_complexity_gain - (4.0 * 0.85 * 0.30 * 0.49)) < 1e-14);
  assert(rep.optimal_complexity_gain >= rep.relay_complexity_gain - 1e-14);
  assert(rep.snowflake_trap_gain == 0.0);
  assert(rep.tar_dissolution_gain == 0.0);
  assert(rep.bond_corridor_valid);
  assert(rep.two_phase_ablation_impossible);
  assert(rep.p_sweep.size() == 11);
  return 0;
}
