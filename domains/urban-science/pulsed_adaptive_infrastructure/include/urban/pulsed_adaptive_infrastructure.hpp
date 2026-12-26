#pragma once

#include <klimax/stabilizer_dissipative_relay.hpp>

namespace urban::pulsed_adaptive_infrastructure {

struct AdaptiveInfrastructureReport {
  klimax::stabilizer_dissipative_relay::RelayPhaseAudit relay{};
  bool relay_infrastructure_certified = false;
  double adaptive_efficiency_index = 0.0;  // relay_complexity_gain / max(0.01, optimal_complexity_gain)
};

inline AdaptiveInfrastructureReport audit_pulsed_infrastructure(double gamma_arrest = 0.85,
                                                                double p_resorb = 0.30,
                                                                double bond_energy_kbt = 12.0) {
  AdaptiveInfrastructureReport rep{};
  rep.relay = klimax::stabilizer_dissipative_relay::audit_stabilizer_dissipative_relay(
      gamma_arrest, p_resorb, bond_energy_kbt);
  rep.adaptive_efficiency_index =
      rep.relay.relay_complexity_gain / std::max(1e-12, rep.relay.optimal_complexity_gain);
  rep.relay_infrastructure_certified =
      (rep.relay.idle_power_savings > 0.50 &&
       rep.relay.snowflake_trap_gain == 0.0 &&
       rep.relay.tar_dissolution_gain == 0.0 &&
       rep.relay.two_phase_ablation_impossible);
  return rep;
}

}  // namespace urban::pulsed_adaptive_infrastructure
