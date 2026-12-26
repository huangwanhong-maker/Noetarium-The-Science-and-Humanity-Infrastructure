#include "urban/spatial_mfg/urban_mfg_curvature.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace urban::spatial_mfg;
    using namespace ploke::discrete_ricci;

    // 1. Urban Mean-Field Game phase transition: monocentric agglomeration vs polycentric congestion
    const std::vector<double> init_pop = {0.2, 0.2, 0.2, 0.2, 0.2};
    const std::vector<double> pot = {0.35, 0.15, 0.0, 0.15, 0.35};
    const std::vector<std::vector<double>> travel = {
        {0.0, 0.15, 0.35, 0.60, 0.90},
        {0.15, 0.0, 0.15, 0.35, 0.60},
        {0.35, 0.15, 0.0, 0.15, 0.35},
        {0.60, 0.35, 0.15, 0.0, 0.15},
        {0.90, 0.60, 0.35, 0.15, 0.0}
    };
    const auto city = analyze_urban_city_formation(init_pop, pot, travel, -0.35, 1.8, 0.22, 10);
    if (!city.phase_separation_verified || city.free_energy_drop <= 0.0 || city.w2_mass_drift > 1e-11) {
        std::cerr << "Urban MFG city formation phase transition failed: HHI_mono="
                  << city.monocentric_hhi << " HHI_poly=" << city.polycentric_hhi << "\n";
        return 1;
    }

    // 2. Street network Ollivier-Ricci bottleneck surgery (two river-separated districts joined by 1 bridge)
    WeightedGraph streets;
    streets.n_vertices = 8;
    // West district K4 + East district K4 + 1 river bridge (3, 4)
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = i + 1; j < 4; ++j)
            streets.edges.push_back({i, j, 1.0});
    for (std::size_t i = 4; i < 8; ++i)
        for (std::size_t j = i + 1; j < 8; ++j)
            streets.edges.push_back({i, j, 1.0});
    const std::size_t river_bridge = streets.edges.size();
    streets.edges.push_back({3, 4, 1.0});

    const auto srep = diagnose_street_curvature_bottlenecks(streets, 12);
    if (srep.min_ollivier_ricci >= -0.2 || srep.max_duality_gap > 1e-10) {
        std::cerr << "Street river bridge bottleneck not detected\n";
        return 1;
    }
    bool found_bridge = false;
    for (std::size_t idx : srep.bottleneck_street_edges) {
        if (idx == river_bridge) found_bridge = true;
    }
    if (!found_bridge) {
        std::cerr << "Ricci flow surgery failed to isolate river bridge\n";
        return 1;
    }

    // 3. Urban street-grid nematic +/- 1/2 disclination diagnostics on 12x12 district
    const std::size_t L = 12;
    std::vector<double> directors(L * L, 0.0);
    for (std::size_t y = 0; y < L; ++y) {
        for (std::size_t x = 0; x < L; ++x) {
            directors[y * L + x] = 0.5 * (
                std::atan2(static_cast<double>(y) - 5.5, static_cast<double>(x) - 3.5) -
                std::atan2(static_cast<double>(y) - 5.5, static_cast<double>(x) - 8.5));
        }
    }
    const auto drep = diagnose_urban_orientation_defects(L, L, directors);
    if (!drep.poincare_hopf_exact || drep.plus_half_defects < 1 || drep.minus_half_defects < 1) {
        std::cerr << "Urban nematic disclination conservation failed\n";
        return 1;
    }

    std::cout << "check_urban_spatial_mfg PASSED (HHI_mono=" << city.monocentric_hhi
              << " > HHI_poly=" << city.polycentric_hhi
              << ", river_bridge ORC=" << srep.min_ollivier_ricci << ")\n";
    return 0;
}
