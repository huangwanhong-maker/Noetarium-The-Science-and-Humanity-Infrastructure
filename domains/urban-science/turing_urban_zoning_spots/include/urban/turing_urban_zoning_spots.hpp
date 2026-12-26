#pragma once

#include <klimax/turing_reaction_diffusion.hpp>

namespace urban::turing_urban_zoning_spots {

struct ZoningTuringConfig {
    double agglomeration_a = 1.0;
    double rent_crowding_b = -2.0;
    double demand_pressure_c = 1.5;
    double rent_decay_d = -2.2;
    double firm_mobility_du = 1.0;
    double rent_spillover_dv = 12.0;
};

struct ZoningTuringReport {
    klimax::turing_reaction_diffusion::TuringResult core;
    double district_spacing_km = 0.0;
    double instability_margin = 0.0;
};

inline ZoningTuringReport evaluate(const ZoningTuringConfig& cfg) {
    klimax::turing_reaction_diffusion::TuringConfig c{
        cfg.agglomeration_a, cfg.rent_crowding_b, cfg.demand_pressure_c,
        cfg.rent_decay_d, cfg.firm_mobility_du, cfg.rent_spillover_dv};
    ZoningTuringReport rep;
    rep.core = klimax::turing_reaction_diffusion::analyze(c);
    rep.district_spacing_km = rep.core.critical_wavelength;
    rep.instability_margin = rep.core.diffusivity_ratio - rep.core.critical_ratio_dc;
    return rep;
}

} // namespace urban::turing_urban_zoning_spots
