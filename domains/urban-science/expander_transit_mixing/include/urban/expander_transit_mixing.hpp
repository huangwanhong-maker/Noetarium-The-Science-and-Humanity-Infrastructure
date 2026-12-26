#pragma once

#include <ploke/spectral_cheeger_expander.hpp>

namespace urban::expander_transit_mixing {

struct TransitExpanderConfig {
    std::size_t hub_degree_d = 6;
    double second_eig_lam = 4.2;
    std::size_t stations_n = 1000;
    double origin_share = 0.25;
    double dest_share = 0.25;
};

struct TransitExpanderReport {
    ploke::spectral_cheeger_expander::ExpanderResult exp;
    double ramanujan_margin = 0.0;
};

inline TransitExpanderReport evaluate(const TransitExpanderConfig& cfg) {
    ploke::spectral_cheeger_expander::ExpanderConfig c{
        cfg.hub_degree_d, cfg.second_eig_lam, cfg.stations_n, cfg.origin_share, cfg.dest_share};
    TransitExpanderReport rep;
    rep.exp = ploke::spectral_cheeger_expander::analyze(c);
    rep.ramanujan_margin = rep.exp.alon_boppana_ramanujan - cfg.second_eig_lam;
    return rep;
}

} // namespace urban::expander_transit_mixing
