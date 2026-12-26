#pragma once

#include <ploke/branching_fusion_morphogenesis.hpp>

namespace urban::street_branching_fusion_opt {

struct StreetMorphoConfig {
    std::size_t district_spokes = 12;
    double district_radius_km = 5.0;
    double ring_fusion_ratio = 0.5;
    double construction_cost_weight = 0.45;
    double loop_resilience_value = 0.22;
};

struct StreetMorphoReport {
    ploke::branching_fusion_morphogenesis::MorphogenesisResult morpho;
    double detour_savings_pct = 0.0;
};

inline StreetMorphoReport evaluate(const StreetMorphoConfig& cfg) {
    ploke::branching_fusion_morphogenesis::MorphogenesisConfig c{
        cfg.district_spokes, cfg.district_radius_km, cfg.ring_fusion_ratio,
        cfg.construction_cost_weight, cfg.loop_resilience_value};
    StreetMorphoReport rep;
    rep.morpho = ploke::branching_fusion_morphogenesis::analyze(c);
    rep.detour_savings_pct = 100.0 * (1.0 - rep.morpho.norm_transport_cost);
    return rep;
}

} // namespace urban::street_branching_fusion_opt
