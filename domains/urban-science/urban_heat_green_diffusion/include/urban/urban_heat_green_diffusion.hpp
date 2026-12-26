#pragma once
#include <klimax/fourier_green_heat_kernel.hpp>
namespace urban::urban_heat_green_diffusion {
struct HeatIslandConfig {
    double thermal_diffusivity = 1.5;
    double elapsed_hours = 2.0;
    double probe_km = 2.0;
    double plume_energy = 100.0;
};
struct HeatIslandReport {
    klimax::fourier_green_heat_kernel::HeatGreenResult green;
    double plume_decay_fraction = 0.0;
};
inline HeatIslandReport evaluate(const HeatIslandConfig& cfg) {
    HeatIslandReport rep;
    rep.green = klimax::fourier_green_heat_kernel::analyze({cfg.thermal_diffusivity, cfg.elapsed_hours, cfg.probe_km, cfg.plume_energy});
    rep.plume_decay_fraction = rep.green.probe_temp_2d / std::max(1e-12, rep.green.peak_temp_2d);
    return rep;
}
} // namespace urban::urban_heat_green_diffusion
