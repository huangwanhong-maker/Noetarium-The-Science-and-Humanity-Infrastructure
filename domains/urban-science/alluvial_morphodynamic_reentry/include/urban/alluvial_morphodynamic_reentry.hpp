#pragma once

#include <klimax/constitutive_reentry_helix.hpp>

namespace urban::alluvial_morphodynamic_reentry {

struct BasinReentryConfig {
    double sediment_retention = 0.74;
    double levee_feedback_kappa = 0.52;
    double scour_activation = 1.0;
    double flood_cycle_energy = 3.0;
    double avulsion_erasure = 5.0;
    double annual_silt_info = 1.0;
    double initial_channel_order = 1.0;
    std::size_t flood_cycles = 12;
};

struct BasinReentryReport {
    klimax::constitutive_reentry_helix::ReentryResult core;
    double structural_persistence_gain = 0.0;
    double optimal_flood_energy = 0.0;
};

inline BasinReentryReport evaluate(const BasinReentryConfig& cfg) {
    klimax::constitutive_reentry_helix::ReentryConfig c;
    c.retention_rho = cfg.sediment_retention;
    c.coupling_kappa = cfg.levee_feedback_kappa;
    c.e_act = cfg.scour_activation;
    c.e_cyc = cfg.flood_cycle_energy;
    c.e_erase = cfg.avulsion_erasure;
    c.info_inflow = cfg.annual_silt_info;
    c.initial_complexity = cfg.initial_channel_order;
    c.cycles = cfg.flood_cycles;
    BasinReentryReport rep;
    rep.core = klimax::constitutive_reentry_helix::analyze(c);
    rep.structural_persistence_gain = rep.core.helix_complexity_cn - rep.core.passive_archive_cn;
    rep.optimal_flood_energy = rep.core.e_optimal;
    return rep;
}

} // namespace urban::alluvial_morphodynamic_reentry
