#pragma once

#include <ploke/spectral_heat_kernel_signature.hpp>

namespace urban::heat_kernel_district_signature {

struct DistrictHKSConfig {
    std::size_t stations_n = 12;
    double diffusion_scale_t = 0.45;
};

struct DistrictHKSReport {
    ploke::spectral_heat_kernel_signature::HeatKernelResult hks;
    double hub_centrality_contrast = 0.0;
};

inline DistrictHKSReport evaluate(const DistrictHKSConfig& cfg) {
    ploke::spectral_heat_kernel_signature::HeatKernelConfig c{cfg.stations_n, cfg.diffusion_scale_t};
    DistrictHKSReport rep;
    rep.hks = ploke::spectral_heat_kernel_signature::analyze(c);
    rep.hub_centrality_contrast = rep.hks.hks_star_leaf / std::max(1e-12, rep.hks.hks_star_hub);
    return rep;
}

} // namespace urban::heat_kernel_district_signature
