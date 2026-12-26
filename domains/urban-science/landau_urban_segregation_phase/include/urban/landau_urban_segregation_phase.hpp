#pragma once

#include <klimax/landau_ginzburg_phase_order.hpp>

namespace urban::landau_urban_segregation_phase {

struct SegregationPhaseConfig {
    double mixing_temp_r = -0.8;
    double congestion_u = 1.0;
    double zoning_bias_h = 0.0;
};

struct SegregationPhaseReport {
    klimax::landau_ginzburg_phase_order::LandauResult lg;
    double segregation_index = 0.0;
};

inline SegregationPhaseReport evaluate(const SegregationPhaseConfig& cfg) {
    klimax::landau_ginzburg_phase_order::LandauConfig c{
        cfg.mixing_temp_r, cfg.congestion_u, cfg.zoning_bias_h};
    SegregationPhaseReport rep;
    rep.lg = klimax::landau_ginzburg_phase_order::analyze(c);
    rep.segregation_index = std::abs(rep.lg.order_param_eq);
    return rep;
}

} // namespace urban::landau_urban_segregation_phase
