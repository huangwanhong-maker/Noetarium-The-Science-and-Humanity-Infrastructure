#pragma once

#include <klimax/buckingham_pi_similitude.hpp>

namespace urban::landscape_similitude_wall {

struct FlumeSimilitudeConfig {
    double basin_scale_ratio = 0.01;
    double centrifuge_g_ratio = 1.0;
    double fluid_viscosity_ratio = 1.0;
    double river_froude = 0.65;
    double river_reynolds = 1.0e5;
};

struct FlumeSimilitudeReport {
    klimax::buckingham_pi_similitude::SimilitudeResult sim;
    double log10_reynolds_loss = 0.0;
};

inline FlumeSimilitudeReport evaluate(const FlumeSimilitudeConfig& cfg) {
    klimax::buckingham_pi_similitude::SimilitudeConfig c{
        cfg.basin_scale_ratio, cfg.centrifuge_g_ratio, cfg.fluid_viscosity_ratio,
        cfg.river_froude, cfg.river_reynolds};
    FlumeSimilitudeReport rep;
    rep.sim = klimax::buckingham_pi_similitude::analyze(c);
    rep.log10_reynolds_loss = -std::log10(std::max(1e-12, rep.sim.reynolds_compression_ratio));
    return rep;
}

} // namespace urban::landscape_similitude_wall
