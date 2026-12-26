#pragma once
#include <ploke/leontief_perron_frobenius.hpp>
namespace economics::leontief_input_output_multiplier {
struct InputOutputConfig {
    double intra_sector_a = 0.20;
    double cross_sector_a = 0.15;
    double demand_energy = 100.0;
    double demand_mfg = 80.0;
    double demand_services = 60.0;
};
struct InputOutputReport {
    ploke::leontief_perron_frobenius::LeontiefResult io;
    double intermediate_output_share = 0.0;
};
inline InputOutputReport evaluate(const InputOutputConfig& cfg) {
    InputOutputReport rep;
    rep.io = ploke::leontief_perron_frobenius::analyze({cfg.intra_sector_a, cfg.cross_sector_a, {{cfg.demand_energy, cfg.demand_mfg, cfg.demand_services}}});
    rep.intermediate_output_share = (rep.io.total_gross_output - rep.io.total_demand) / std::max(1e-12, rep.io.total_gross_output);
    return rep;
}
} // namespace economics::leontief_input_output_multiplier
