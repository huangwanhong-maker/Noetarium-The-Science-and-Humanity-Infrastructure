#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

namespace ploke {

struct MengerGraph6 {
    std::array<std::array<int, 6>, 6> cap{};
};

struct MengerSolveResult {
    int max_disjoint_paths = 0;
    int min_edge_cut = 0;
    int menger_duality_gap = 0;
    int source_out_degree = 0;
    int sink_in_degree = 0;
    int min_endpoint_degree = 0;
    int reachable_cut_side_size = 0;
    bool whitney_bound_holds = false;
    bool survives_single_cut = false;
    bool survives_double_cut = false;
};

struct MengerRedundancyResult {
    int trunks = 4;
    int cross_ties = 2;
    int staggered_faults = 2;
    MengerSolveResult active{};
    MengerSolveResult baseline_no_ties{};
    int rerouting_gain = 0;
    std::array<int, 4> lambda_curve_no_ties{};
    std::array<int, 4> lambda_curve_with_ties{};
};

[[nodiscard]] inline MengerSolveResult solve_menger_6(
    const MengerGraph6& g, int s = 0, int t = 5) noexcept {
    MengerSolveResult out{};
    if (s < 0 || s >= 6 || t < 0 || t >= 6 || s == t) {
        return out;
    }

    for (int j = 0; j < 6; ++j) {
        out.source_out_degree += std::max(0, g.cap[static_cast<std::size_t>(s)][static_cast<std::size_t>(j)]);
        out.sink_in_degree += std::max(0, g.cap[static_cast<std::size_t>(j)][static_cast<std::size_t>(t)]);
    }
    out.min_endpoint_degree = std::min(out.source_out_degree, out.sink_in_degree);

    std::array<std::array<int, 6>, 6> res{};
    for (std::size_t i = 0; i < 6; ++i) {
        for (std::size_t j = 0; j < 6; ++j) {
            res[i][j] = std::max(0, g.cap[i][j]);
        }
    }

    int total_flow = 0;
    while (true) {
        std::array<int, 6> parent{};
        parent.fill(-1);
        std::array<int, 6> q{};
        int head = 0;
        int tail = 0;
        parent[static_cast<std::size_t>(s)] = s;
        q[static_cast<std::size_t>(tail++)] = s;

        while (head < tail && parent[static_cast<std::size_t>(t)] == -1) {
            const int u = q[static_cast<std::size_t>(head++)];
            for (int v = 0; v < 6; ++v) {
                if (parent[static_cast<std::size_t>(v)] == -1 &&
                    res[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] > 0) {
                    parent[static_cast<std::size_t>(v)] = u;
                    q[static_cast<std::size_t>(tail++)] = v;
                }
            }
        }
        if (parent[static_cast<std::size_t>(t)] == -1) {
            break;
        }

        int push = 1000000;
        for (int v = t; v != s; v = parent[static_cast<std::size_t>(v)]) {
            const int u = parent[static_cast<std::size_t>(v)];
            push = std::min(push, res[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)]);
        }
        for (int v = t; v != s; v = parent[static_cast<std::size_t>(v)]) {
            const int u = parent[static_cast<std::size_t>(v)];
            res[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] -= push;
            res[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)] += push;
        }
        total_flow += push;
    }

    // Residual BFS for exact min s-t edge cut (S, V \ S)
    std::array<bool, 6> vis{};
    std::array<int, 6> q{};
    int head = 0;
    int tail = 0;
    vis[static_cast<std::size_t>(s)] = true;
    q[static_cast<std::size_t>(tail++)] = s;
    while (head < tail) {
        const int u = q[static_cast<std::size_t>(head++)];
        for (int v = 0; v < 6; ++v) {
            if (!vis[static_cast<std::size_t>(v)] &&
                res[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] > 0) {
                vis[static_cast<std::size_t>(v)] = true;
                q[static_cast<std::size_t>(tail++)] = v;
            }
        }
    }

    int cut_cap = 0;
    int cut_size = 0;
    for (std::size_t u = 0; u < 6; ++u) {
        if (vis[u]) {
            ++cut_size;
            for (std::size_t v = 0; v < 6; ++v) {
                if (!vis[v] && g.cap[u][v] > 0) {
                    cut_cap += g.cap[u][v];
                }
            }
        }
    }

    out.max_disjoint_paths = total_flow;
    out.min_edge_cut = cut_cap;
    out.menger_duality_gap = total_flow - cut_cap;
    out.reachable_cut_side_size = cut_size;
    out.whitney_bound_holds = (total_flow <= out.min_endpoint_degree);
    out.survives_single_cut = (total_flow >= 2);
    out.survives_double_cut = (total_flow >= 3);
    return out;
}

[[nodiscard]] inline MengerGraph6 build_staggered_corridor_graph(
    int trunks, int cross_ties, int staggered_faults) noexcept {
    const int k = std::clamp(trunks, 1, 4);
    const int ties = std::clamp(cross_ties, 0, 3);
    const int faults = std::clamp(staggered_faults, 0, 3);

    MengerGraph6 g{};
    for (int i = 1; i <= k; ++i) {
        g.cap[0][static_cast<std::size_t>(i)] = 1;
        g.cap[static_cast<std::size_t>(i)][5] = 1;
    }
    const int max_ties = std::min(ties, k - 1);
    for (int i = 1; i <= max_ties; ++i) {
        g.cap[static_cast<std::size_t>(i)][static_cast<std::size_t>(i + 1)] = 1;
        g.cap[static_cast<std::size_t>(i + 1)][static_cast<std::size_t>(i)] = 1;
    }

    // Staggered opposite-side faults expose cross-tie rerouting resilience
    if (faults >= 1 && k >= 1) {
        g.cap[0][1] = 0;
    }
    if (faults >= 2 && k >= 2) {
        g.cap[2][5] = 0;
    }
    if (faults >= 3 && k >= 3) {
        g.cap[0][3] = 0;
    }
    return g;
}

[[nodiscard]] inline MengerRedundancyResult evaluate_menger_redundancy(
    int trunks, int cross_ties, int staggered_faults) noexcept {
    MengerRedundancyResult out{};
    out.trunks = std::clamp(trunks, 1, 4);
    out.cross_ties = std::clamp(cross_ties, 0, 3);
    out.staggered_faults = std::clamp(staggered_faults, 0, 3);

    out.active = solve_menger_6(
        build_staggered_corridor_graph(out.trunks, out.cross_ties, out.staggered_faults));
    out.baseline_no_ties = solve_menger_6(
        build_staggered_corridor_graph(out.trunks, 0, out.staggered_faults));
    out.rerouting_gain = out.active.max_disjoint_paths - out.baseline_no_ties.max_disjoint_paths;

    for (int f = 0; f < 4; ++f) {
        out.lambda_curve_no_ties[static_cast<std::size_t>(f)] =
            solve_menger_6(build_staggered_corridor_graph(out.trunks, 0, f)).max_disjoint_paths;
        out.lambda_curve_with_ties[static_cast<std::size_t>(f)] =
            solve_menger_6(build_staggered_corridor_graph(out.trunks, out.cross_ties, f))
                .max_disjoint_paths;
    }
    return out;
}

}  // namespace ploke
