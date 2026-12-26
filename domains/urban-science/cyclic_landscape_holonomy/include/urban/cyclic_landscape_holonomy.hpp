#pragma once

#include <ploke/cyclic_holonomy_geometric_phase.hpp>

namespace urban::cyclic_landscape_holonomy {

struct SeasonalHolonomyConfig {
    double thermal_forcing_amp = 1.25;
    double moisture_forcing_amp = 0.95;
    double monsoon_phase_lag_rad = 0.30;
    double soil_curvature_omega = 0.20;
    double geomorphic_backreaction = 0.10;
    double wet_season_op = 0.70;
    double freeze_season_op = 0.85;
    std::size_t years = 10;
};

struct SeasonalHolonomyReport {
    ploke::cyclic_holonomy_geometric_phase::HolonomyResult core;
    double net_chiral_ratchet_drift = 0.0;
    double hysteresis_commutator = 0.0;
};

inline SeasonalHolonomyReport evaluate(const SeasonalHolonomyConfig& cfg) {
    ploke::cyclic_holonomy_geometric_phase::HolonomyConfig c;
    c.amp_a1 = cfg.thermal_forcing_amp;
    c.amp_a2 = cfg.moisture_forcing_amp;
    c.phase_delta_rad = cfg.monsoon_phase_lag_rad;
    c.curvature_omega0 = cfg.soil_curvature_omega;
    c.backreaction_beta = cfg.geomorphic_backreaction;
    c.season_a = cfg.wet_season_op;
    c.season_b = cfg.freeze_season_op;
    c.cycles = cfg.years;
    SeasonalHolonomyReport rep;
    rep.core = ploke::cyclic_holonomy_geometric_phase::analyze(c);
    rep.net_chiral_ratchet_drift = rep.core.backreacted_psi_n;
    rep.hysteresis_commutator = rep.core.commutator_frobenius_norm;
    return rep;
}

} // namespace urban::cyclic_landscape_holonomy
