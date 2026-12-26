#pragma once
#include <ploke/discrete_noether_lagrangian.hpp>
namespace urban::noether_corridor_conservation {
struct OrbitalCorridorConfig {
    double traffic_inertia = 1.0;
    double cbd_attraction_k = 1.0;
    double step_dt = 0.12;
    double start_radius = 2.0;
    double tangential_speed = 1.2;
    std::size_t steps = 40;
};
struct OrbitalCorridorReport {
    ploke::discrete_noether_lagrangian::VariationalResult noether;
    double angular_flux_invariant = 0.0;
};
inline OrbitalCorridorReport evaluate(const OrbitalCorridorConfig& cfg) {
    OrbitalCorridorReport rep;
    rep.noether = ploke::discrete_noether_lagrangian::analyze({cfg.traffic_inertia, cfg.cbd_attraction_k, cfg.step_dt, cfg.start_radius, 0.0, 0.0, cfg.tangential_speed, cfg.steps});
    rep.angular_flux_invariant = rep.noether.initial_angular_momentum;
    return rep;
}
} // namespace urban::noether_corridor_conservation
