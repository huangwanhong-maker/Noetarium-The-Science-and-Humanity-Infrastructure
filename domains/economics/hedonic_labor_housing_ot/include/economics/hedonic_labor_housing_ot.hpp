#pragma once

#include <phainein/galichon_hedonic_matching_ot.hpp>

namespace economics::hedonic_labor_housing_ot {

struct HedonicMarketConfig {
    double skill_low = 1.0;
    double skill_mid = 2.0;
    double skill_high = 3.5;
    double amenity_low = 1.0;
    double amenity_mid = 2.2;
    double amenity_high = 4.0;
    double complementarity_gamma = 1.5;
};

struct HedonicMarketReport {
    phainein::galichon_hedonic_matching_ot::HedonicOTResult ot;
    double sorting_efficiency_gain = 0.0;
};

inline HedonicMarketReport evaluate(const HedonicMarketConfig& cfg) {
    phainein::galichon_hedonic_matching_ot::HedonicOTConfig c;
    c.worker_types = {{cfg.skill_low, cfg.skill_mid, cfg.skill_high}};
    c.firm_types = {{cfg.amenity_low, cfg.amenity_mid, cfg.amenity_high}};
    c.complementarity_gamma = cfg.complementarity_gamma;
    HedonicMarketReport rep;
    rep.ot = phainein::galichon_hedonic_matching_ot::analyze(c);
    rep.sorting_efficiency_gain = rep.ot.optimal_surplus - rep.ot.random_surplus;
    return rep;
}

} // namespace economics::hedonic_labor_housing_ot
