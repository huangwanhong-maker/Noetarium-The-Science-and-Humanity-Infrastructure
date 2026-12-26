#include "ploke/discrete_ricci.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace ploke::discrete_ricci;

    // 1. Exact Forman-Ricci curvature on K3 (triangle) vs 2-complex with filled triangle
    WeightedGraph k3;
    k3.n_vertices = 3;
    k3.edges = {{0, 1, 1.0}, {1, 2, 1.0}, {2, 0, 1.0}};
    const auto fr_g = forman_ricci_graph(k3);
    // Unweighted graph Forman: 4 - deg(u) - deg(v) = 4 - 2 - 2 = 0
    for (double c : fr_g.edge_curvatures) {
        if (std::abs(c - 0.0) > 1e-12) {
            std::cerr << "K3 graph Forman mismatch: " << c << "\n";
            return 1;
        }
    }

    WeightedComplex2D tri2d;
    tri2d.graph = k3;
    tri2d.faces = {{{0, 1, 2}, 1.0}};
    const auto fr_2d = forman_ricci_2complex(tri2d);
    // Filled unweighted triangle raises Forman-Ricci from 0 to +3 on every edge!
    for (double c : fr_2d.edge_curvatures) {
        if (std::abs(c - 3.0) > 1e-12) {
            std::cerr << "Filled triangle 2D Forman mismatch: " << c << "\n";
            return 1;
        }
    }

    // 2. Exact Ollivier-Ricci curvature on K4 (alpha = 0): exact kappa = (n-2)/(n-1) = 2/3
    WeightedGraph k4;
    k4.n_vertices = 4;
    for (std::size_t i = 0; i < 4; ++i) {
        for (std::size_t j = i + 1; j < 4; ++j) {
            k4.edges.push_back({i, j, 1.0});
        }
    }
    const auto orc_k4 = ollivier_ricci(k4, 0.0, 0.0);
    if (orc_k4.max_duality_gap > 1e-10) {
        std::cerr << "K4 duality gap too large: " << orc_k4.max_duality_gap << "\n";
        return 1;
    }
    for (double k : orc_k4.edge_curvatures) {
        if (std::abs(k - (2.0 / 3.0)) > 1e-10) {
            std::cerr << "K4 Ollivier-Ricci mismatch: " << k << " expected 2/3\n";
            return 1;
        }
    }

    // 3. Bridge between two 3-stars (u=0 connected to leaves 1,2; v=3 connected to leaves 4,5; bridge 0-3)
    // Exact analytical Ollivier-Ricci (alpha = 0) on bridge 0-3 is 1 - 5/3 = -2/3!
    WeightedGraph bridge_stars;
    bridge_stars.n_vertices = 6;
    bridge_stars.edges = {
        {0, 1, 1.0}, {0, 2, 1.0},
        {3, 4, 1.0}, {3, 5, 1.0},
        {0, 3, 1.0} // edge 4 = bottleneck bridge
    };
    const auto orc_bridge = ollivier_ricci(bridge_stars, 0.0, 0.0);
    if (std::abs(orc_bridge.edge_curvatures[4] - (-2.0 / 3.0)) > 1e-10) {
        std::cerr << "Bridge Ollivier-Ricci mismatch: " << orc_bridge.edge_curvatures[4]
                  << " expected -2/3\n";
        return 1;
    }

    // 4. Barbell (two K4 cliques joined by a single bridge): Ricci flow stretches the bridge!
    WeightedGraph barbell;
    barbell.n_vertices = 8;
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = i + 1; j < 4; ++j)
            barbell.edges.push_back({i, j, 1.0});
    for (std::size_t i = 4; i < 8; ++i)
        for (std::size_t j = i + 1; j < 8; ++j)
            barbell.edges.push_back({i, j, 1.0});
    const std::size_t bridge_idx = barbell.edges.size();
    barbell.edges.push_back({3, 4, 1.0});

    const auto flow = run_ricci_flow(barbell, 12, 0.25, 0.5, true);
    if (flow.final_curvatures[bridge_idx] >= 0.0) {
        std::cerr << "Barbell bridge should remain negatively curved: "
                  << flow.final_curvatures[bridge_idx] << "\n";
        return 1;
    }
    if (flow.final_weights[bridge_idx] <= flow.final_weights[0] * 1.5) {
        std::cerr << "Ricci flow failed to stretch barbell bridge relative to clique edges\n";
        return 1;
    }

    // 5. Soft-matter topological defect dipole (+1, -1) on periodic 12x12 torus:
    // Exact Poincare-Hopf conservation sum(q) == 0!
    const std::size_t L = 12;
    std::vector<double> polar_field(L * L, 0.0);
    std::vector<double> nematic_field(L * L, 0.0);
    for (std::size_t y = 0; y < L; ++y) {
        for (std::size_t x = 0; x < L; ++x) {
            const double dx1 = static_cast<double>(x) - 3.5;
            const double dy1 = static_cast<double>(y) - 5.5;
            const double dx2 = static_cast<double>(x) - 8.5;
            const double dy2 = static_cast<double>(y) - 5.5;
            const double th = std::atan2(dy1, dx1) - std::atan2(dy2, dx2);
            polar_field[y * L + x] = th;
            nematic_field[y * L + x] = 0.5 * th;
        }
    }
    const auto rep_polar = analyze_periodic_defects(L, L, polar_field, false);
    if (!rep_polar.charge_conserved || rep_polar.positive_count < 1 || rep_polar.negative_count < 1) {
        std::cerr << "Polar defect dipole conservation failed: total=" << rep_polar.total_charge
                  << " pos=" << rep_polar.positive_count << " neg=" << rep_polar.negative_count << "\n";
        return 1;
    }
    const auto rep_nematic = analyze_periodic_defects(L, L, nematic_field, true);
    if (!rep_nematic.charge_conserved || rep_nematic.positive_count < 1 || rep_nematic.negative_count < 1) {
        std::cerr << "Nematic half-integer defect conservation failed: total=" << rep_nematic.total_charge << "\n";
        return 1;
    }

    std::cout << "check_ploke_discrete_ricci PASSED (K4 ORC=2/3, bridge=-2/3, 2D Forman=+3, Poincare-Hopf=0)\n";
    return 0;
}
