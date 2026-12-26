#pragma once

#include <phainein/energy_info_counterflow.hpp>

namespace economics::abiotic_escape_counterflow {

struct SupplyCounterflowConfig {
    double macro_energy_throughput = 120.0;
    double tier_dissipation_alpha = 0.20;
    std::size_t supply_tiers = 6;
    double thermal_noise_scale = 1.0;
    double protocol_info_bits = 5.0;
    double steering_efficiency = 0.30;
};

struct SupplyCounterflowReport {
    phainein::energy_info_counterflow::CounterflowResult core;
    double thermodynamic_control_roi = 0.0;
};

inline SupplyCounterflowReport evaluate(const SupplyCounterflowConfig& cfg) {
    phainein::energy_info_counterflow::CounterflowConfig c;
    c.free_energy_inflow = cfg.macro_energy_throughput;
    c.cascade_loss_alpha = cfg.tier_dissipation_alpha;
    c.scales = cfg.supply_tiers;
    c.thermal_kbt = cfg.thermal_noise_scale;
    c.feedback_bits = cfg.protocol_info_bits;
    c.gate_efficiency = cfg.steering_efficiency;
    SupplyCounterflowReport rep;
    rep.core = phainein::energy_info_counterflow::analyze(c);
    rep.thermodynamic_control_roi = rep.core.causal_leverage_lambda;
    return rep;
}

} // namespace economics::abiotic_escape_counterflow
