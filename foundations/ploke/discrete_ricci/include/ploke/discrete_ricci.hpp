#pragma once

// ploke::discrete_ricci — Discrete Ollivier-Ricci & Forman-Ricci Curvature,
// Exact Bipartite Earth Mover's Distance (W1), Discrete Ricci Flow, and
// Soft-Matter Topological Defect Winding Conservation on 2D Periodic Grids.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ploke::discrete_ricci {

inline constexpr double kPi = 3.141592653589793238462643383279502884;

struct WeightedEdge {
    std::size_t u{0};
    std::size_t v{0};
    double weight{1.0}; // positive edge weight / length
};

struct WeightedGraph {
    std::size_t n_vertices{0};
    std::vector<double> vertex_weights; // defaults to 1.0 if empty
    std::vector<WeightedEdge> edges;

    double vertex_weight(std::size_t i) const {
        if (vertex_weights.empty()) return 1.0;
        return vertex_weights.at(i);
    }
};

struct Face2D {
    std::vector<std::size_t> edge_indices;
    double weight{1.0};
};

struct WeightedComplex2D {
    WeightedGraph graph;
    std::vector<Face2D> faces;
};

struct TransportSolution {
    double distance{0.0};
    double dual_objective{0.0};
    double duality_gap{0.0};
    std::vector<std::vector<double>> plan;
    bool converged{false};
};

struct OllivierRicciResult {
    std::vector<double> edge_curvatures;
    std::vector<double> edge_w1_distances;
    std::vector<double> vertex_scalar_curvatures;
    double mean_curvature{0.0};
    double min_curvature{0.0};
    double max_curvature{0.0};
    double max_duality_gap{0.0};
};

struct FormanRicciResult {
    std::vector<double> edge_curvatures;
    std::vector<double> vertex_scalar_curvatures;
    double mean_curvature{0.0};
    double min_curvature{0.0};
    double max_curvature{0.0};
};

struct RicciFlowStep {
    std::size_t iteration{0};
    std::vector<double> edge_weights;
    std::vector<double> edge_curvatures;
    double min_curvature{0.0};
    double max_curvature{0.0};
    double weight_gap_ratio{1.0}; // max_weight / min_weight
};

struct RicciFlowResult {
    std::vector<RicciFlowStep> history;
    std::vector<double> final_weights;
    std::vector<double> final_curvatures;
    std::vector<std::size_t> bottleneck_edges; // edges with negative final curvature
};

struct TopologicalDefect {
    std::size_t x{0};
    std::size_t y{0};
    double charge{0.0}; // integer for polar phase, half-integer for nematic director
};

struct DefectFieldReport {
    std::size_t lx{0};
    std::size_t ly{0};
    std::vector<TopologicalDefect> defects;
    double total_charge{0.0};
    double total_abs_charge{0.0};
    std::size_t positive_count{0};
    std::size_t negative_count{0};
    double coulomb_energy{0.0};
    bool charge_conserved{false};
};

namespace detail {

inline double wrap_angle_pi(double dtheta) {
    double x = std::fmod(dtheta + kPi, 2.0 * kPi);
    if (x < 0.0) x += 2.0 * kPi;
    return x - kPi;
}

inline double wrap_angle_half_pi(double dphi) {
    double x = std::fmod(dphi + 0.5 * kPi, kPi);
    if (x < 0.0) x += kPi;
    return x - 0.5 * kPi;
}

struct MinCostEdge {
    std::size_t to;
    std::size_t rev;
    double cap;
    double cost;
};

// Exact continuous min-cost flow via successive shortest augmenting paths with
// Bellman-Ford / SPFA on small bipartite supports. Produces exact W1 and dual potentials.
inline TransportSolution exact_bipartite_w1(
    const std::vector<double>& mu,
    const std::vector<double>& nu,
    const std::vector<std::vector<double>>& cost_matrix) {

    const std::size_t n = mu.size();
    const std::size_t m = nu.size();
    TransportSolution sol;
    sol.plan.assign(n, std::vector<double>(m, 0.0));
    if (n == 0 || m == 0) {
        sol.converged = true;
        return sol;
    }

    const std::size_t src = 0;
    const std::size_t snk = n + m + 1;
    const std::size_t V = n + m + 2;
    std::vector<std::vector<MinCostEdge>> adj(V);

    auto add_edge = [&](std::size_t u, std::size_t v, double cap, double cost) {
        MinCostEdge fwd{v, adj[v].size(), cap, cost};
        MinCostEdge bwd{u, adj[u].size(), 0.0, -cost};
        adj[u].push_back(fwd);
        adj[v].push_back(bwd);
    };

    double total_supply = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        if (mu[i] > 0.0) {
            add_edge(src, 1 + i, mu[i], 0.0);
            total_supply += mu[i];
        }
    }
    double total_demand = 0.0;
    for (std::size_t j = 0; j < m; ++j) {
        if (nu[j] > 0.0) {
            add_edge(1 + n + j, snk, nu[j], 0.0);
            total_demand += nu[j];
        }
    }
    const double target_flow = std::min(total_supply, total_demand);

    // Record indices of bipartite edges so we can read off the optimal transport plan.
    std::vector<std::vector<std::size_t>> edge_idx(n, std::vector<std::size_t>(m, 0));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            edge_idx[i][j] = adj[1 + i].size();
            add_edge(1 + i, 1 + n + j, std::max(mu[i], nu[j]) + 1.0, cost_matrix[i][j]);
        }
    }

    constexpr double kInf = 1e100;
    constexpr double kEps = 1e-13;
    double pushed = 0.0;
    double total_cost = 0.0;

    std::vector<double> dist(V);
    std::vector<std::size_t> parent_v(V);
    std::vector<std::size_t> parent_e(V);
    std::vector<bool> in_queue(V);

    const std::size_t max_augmentations = (n + 1) * (m + 1) * 4 + 32;
    for (std::size_t iter = 0; iter < max_augmentations && pushed + kEps < target_flow; ++iter) {
        std::fill(dist.begin(), dist.end(), kInf);
        std::fill(in_queue.begin(), in_queue.end(), false);
        dist[src] = 0.0;

        // Bellman-Ford relaxation (guaranteed termination even with tiny floating noise)
        bool updated = true;
        for (std::size_t pass = 0; pass < V && updated; ++pass) {
            updated = false;
            for (std::size_t u = 0; u < V; ++u) {
                if (dist[u] >= kInf * 0.5) continue;
                for (std::size_t ei = 0; ei < adj[u].size(); ++ei) {
                    const auto& e = adj[u][ei];
                    if (e.cap > kEps && dist[u] + e.cost + 1e-14 < dist[e.to]) {
                        dist[e.to] = dist[u] + e.cost;
                        parent_v[e.to] = u;
                        parent_e[e.to] = ei;
                        updated = true;
                    }
                }
            }
        }
        if (dist[snk] >= kInf * 0.5) break;

        double aug = target_flow - pushed;
        for (std::size_t v = snk; v != src; v = parent_v[v]) {
            const auto& e = adj[parent_v[v]][parent_e[v]];
            aug = std::min(aug, e.cap);
        }
        if (aug <= kEps) break;

        for (std::size_t v = snk; v != src; v = parent_v[v]) {
            const std::size_t u = parent_v[v];
            const std::size_t ei = parent_e[v];
            const std::size_t rev = adj[u][ei].rev;
            adj[u][ei].cap -= aug;
            adj[v][rev].cap += aug;
        }
        pushed += aug;
        total_cost += aug * dist[snk];
    }

    // Extract primal plan
    double primal = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            const auto& fwd = adj[1 + i][edge_idx[i][j]];
            const double flow = adj[fwd.to][fwd.rev].cap;
            sol.plan[i][j] = flow;
            primal += flow * cost_matrix[i][j];
        }
    }

    // Extract Kantorovich dual potentials via shortest paths on residual bipartite graph
    // (nodes 1..n and 1+n..n+m with active arcs and zero-cost reverse arcs).
    std::vector<double> pot(n + m, 0.0);
    for (std::size_t pass = 0; pass < n + m; ++pass) {
        bool changed = false;
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < m; ++j) {
                // Dual constraint: pot[n+j] - pot[i] <= cost_matrix[i][j]
                if (pot[n + j] > pot[i] + cost_matrix[i][j] + 1e-14) {
                    pot[n + j] = pot[i] + cost_matrix[i][j];
                    changed = true;
                }
                // Complementary slackness on positive flow arcs: pot[i] <= pot[n+j] - cost_matrix[i][j]
                if (sol.plan[i][j] > kEps && pot[i] > pot[n + j] - cost_matrix[i][j] + 1e-14) {
                    pot[i] = pot[n + j] - cost_matrix[i][j];
                    changed = true;
                }
            }
        }
        if (!changed) break;
    }

    double dual_obj = 0.0;
    for (std::size_t j = 0; j < m; ++j) dual_obj += nu[j] * pot[n + j];
    for (std::size_t i = 0; i < n; ++i) dual_obj -= mu[i] * pot[i];

    sol.distance = primal;
    sol.dual_objective = dual_obj;
    sol.duality_gap = std::abs(primal - dual_obj);
    sol.converged = (std::abs(pushed - target_flow) < 1e-9);
    return sol;
}

} // namespace detail

// All-pairs shortest-path metric via Floyd-Warshall.
inline std::vector<std::vector<double>> all_pairs_shortest_paths(const WeightedGraph& g) {
    const std::size_t n = g.n_vertices;
    constexpr double kInf = 1e100;
    std::vector<std::vector<double>> d(n, std::vector<double>(n, kInf));
    for (std::size_t i = 0; i < n; ++i) d[i][i] = 0.0;
    for (const auto& e : g.edges) {
        if (e.u < n && e.v < n && e.weight > 0.0) {
            d[e.u][e.v] = std::min(d[e.u][e.v], e.weight);
            d[e.v][e.u] = std::min(d[e.v][e.u], e.weight);
        }
    }
    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            if (d[i][k] >= kInf * 0.5) continue;
            for (std::size_t j = 0; j < n; ++j) {
                if (d[k][j] >= kInf * 0.5) continue;
                const double cand = d[i][k] + d[k][j];
                if (cand < d[i][j]) d[i][j] = cand;
            }
        }
    }
    return d;
}

// Forman-Ricci curvature on weighted graphs (Samal-Sreejith-Jost-Saucan 2018).
// On unweighted graphs (w_v = w_e = 1), F(e) = 4 - deg(u) - deg(v).
inline FormanRicciResult forman_ricci_graph(const WeightedGraph& g) {
    const std::size_t n = g.n_vertices;
    const std::size_t m = g.edges.size();
    std::vector<std::vector<std::size_t>> inc(n);
    for (std::size_t ei = 0; ei < m; ++ei) {
        const auto& e = g.edges[ei];
        if (e.u < n) inc[e.u].push_back(ei);
        if (e.v < n && e.v != e.u) inc[e.v].push_back(ei);
    }

    FormanRicciResult res;
    res.edge_curvatures.resize(m, 0.0);
    res.vertex_scalar_curvatures.assign(n, 0.0);
    std::vector<std::size_t> deg(n, 0);

    for (std::size_t ei = 0; ei < m; ++ei) {
        const auto& e = g.edges[ei];
        const double we = e.weight;
        const double wu = g.vertex_weight(e.u);
        const double wv = g.vertex_weight(e.v);
        double term = (wu / we) + (wv / we);
        for (std::size_t eu : inc[e.u]) {
            if (eu == ei) continue;
            term -= wu / std::sqrt(we * g.edges[eu].weight);
        }
        for (std::size_t ev : inc[e.v]) {
            if (ev == ei) continue;
            term -= wv / std::sqrt(we * g.edges[ev].weight);
        }
        const double f = we * term;
        res.edge_curvatures[ei] = f;
        res.vertex_scalar_curvatures[e.u] += f;
        res.vertex_scalar_curvatures[e.v] += f;
        ++deg[e.u];
        ++deg[e.v];
    }

    if (m > 0) {
        res.min_curvature = *std::min_element(res.edge_curvatures.begin(), res.edge_curvatures.end());
        res.max_curvature = *std::max_element(res.edge_curvatures.begin(), res.edge_curvatures.end());
        res.mean_curvature = std::accumulate(res.edge_curvatures.begin(), res.edge_curvatures.end(), 0.0)
                           / static_cast<double>(m);
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (deg[i] > 0) res.vertex_scalar_curvatures[i] /= static_cast<double>(deg[i]);
    }
    return res;
}

// Augmented 2-complex Forman-Ricci curvature incorporating 2-faces f containing edge e.
// For unweighted simplicial complexes, each triangle containing edge e raises F(e) by +3.
inline FormanRicciResult forman_ricci_2complex(const WeightedComplex2D& c) {
    const auto& g = c.graph;
    const std::size_t n = g.n_vertices;
    const std::size_t m = g.edges.size();

    std::vector<std::vector<std::size_t>> inc_v(n);
    for (std::size_t ei = 0; ei < m; ++ei) {
        inc_v[g.edges[ei].u].push_back(ei);
        if (g.edges[ei].v != g.edges[ei].u) inc_v[g.edges[ei].v].push_back(ei);
    }

    std::vector<std::vector<std::size_t>> edge_faces(m);
    for (std::size_t fi = 0; fi < c.faces.size(); ++fi) {
        for (std::size_t ei : c.faces[fi].edge_indices) {
            if (ei < m) edge_faces[ei].push_back(fi);
        }
    }

    FormanRicciResult res;
    res.edge_curvatures.resize(m, 0.0);
    res.vertex_scalar_curvatures.assign(n, 0.0);
    std::vector<std::size_t> deg(n, 0);

    for (std::size_t ei = 0; ei < m; ++ei) {
        const auto& e = g.edges[ei];
        const double we = e.weight;
        const double wu = g.vertex_weight(e.u);
        const double wv = g.vertex_weight(e.v);

        double sum_faces = 0.0;
        for (std::size_t fi : edge_faces[ei]) {
            sum_faces += we / c.faces[fi].weight;
        }
        double sum_verts = (wu / we) + (wv / we);

        // Collect all edges sharing either a vertex or a 2-face with ei.
        std::vector<std::size_t> parallel_candidates;
        for (std::size_t ej : inc_v[e.u]) if (ej != ei) parallel_candidates.push_back(ej);
        for (std::size_t ej : inc_v[e.v]) if (ej != ei) parallel_candidates.push_back(ej);
        for (std::size_t fi : edge_faces[ei]) {
            for (std::size_t ej : c.faces[fi].edge_indices) {
                if (ej != ei) parallel_candidates.push_back(ej);
            }
        }
        std::sort(parallel_candidates.begin(), parallel_candidates.end());
        parallel_candidates.erase(
            std::unique(parallel_candidates.begin(), parallel_candidates.end()),
            parallel_candidates.end());

        double sum_parallel = 0.0;
        for (std::size_t ej : parallel_candidates) {
            const auto& ep = g.edges[ej];
            const double wep = ep.weight;

            double face_part = 0.0;
            for (std::size_t fi : edge_faces[ei]) {
                const auto& fe = c.faces[fi].edge_indices;
                if (std::find(fe.begin(), fe.end(), ej) != fe.end()) {
                    face_part += std::sqrt(we * wep) / c.faces[fi].weight;
                }
            }
            double vert_part = 0.0;
            if (ep.u == e.u || ep.v == e.u) vert_part += wu / std::sqrt(we * wep);
            if (ep.u == e.v || ep.v == e.v) vert_part += wv / std::sqrt(we * wep);

            // Parallel neighbors are those sharing exclusively a face OR exclusively a vertex
            // (in Forman's formula, edges sharing BOTH a face and a vertex cancel inside |face - vert|).
            sum_parallel += std::abs(face_part - vert_part);
        }

        const double f = we * (sum_faces + sum_verts - sum_parallel);
        res.edge_curvatures[ei] = f;
        res.vertex_scalar_curvatures[e.u] += f;
        res.vertex_scalar_curvatures[e.v] += f;
        ++deg[e.u];
        ++deg[e.v];
    }

    if (m > 0) {
        res.min_curvature = *std::min_element(res.edge_curvatures.begin(), res.edge_curvatures.end());
        res.max_curvature = *std::max_element(res.edge_curvatures.begin(), res.edge_curvatures.end());
        res.mean_curvature = std::accumulate(res.edge_curvatures.begin(), res.edge_curvatures.end(), 0.0)
                           / static_cast<double>(m);
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (deg[i] > 0) res.vertex_scalar_curvatures[i] /= static_cast<double>(deg[i]);
    }
    return res;
}

// Exact Ollivier-Ricci curvature on a weighted graph.
// Edge weights act as edge lengths d(u,v) = w_e; transition conductance is c_e = exp(-p * w_e)
// (default p = 0.0 gives uniform neighbor weights 1/deg, matching standard combinatorial Ollivier-Ricci).
inline OllivierRicciResult ollivier_ricci(
    const WeightedGraph& g,
    double alpha = 0.0,
    double weight_power = 0.0) {

    const std::size_t n = g.n_vertices;
    const std::size_t m = g.edges.size();
    const auto dist = all_pairs_shortest_paths(g);

    std::vector<std::vector<std::pair<std::size_t, double>>> adj(n);
    for (const auto& e : g.edges) {
        if (e.u < n && e.v < n && e.weight > 0.0) {
            const double cond = (weight_power == 0.0) ? 1.0 : std::exp(-weight_power * e.weight);
            adj[e.u].push_back({e.v, cond});
            if (e.v != e.u) adj[e.v].push_back({e.u, cond});
        }
    }

    // Build sparse lazy random walk measure mu_x on support nodes.
    auto build_measure = [&](std::size_t x) {
        std::vector<std::size_t> supp;
        std::vector<double> prob;
        double sum_c = 0.0;
        for (const auto& [nb, c] : adj[x]) sum_c += c;
        if (sum_c <= 0.0) {
            supp.push_back(x);
            prob.push_back(1.0);
            return std::make_pair(supp, prob);
        }
        if (alpha > 0.0) {
            supp.push_back(x);
            prob.push_back(alpha);
        }
        for (const auto& [nb, c] : adj[x]) {
            supp.push_back(nb);
            prob.push_back((1.0 - alpha) * c / sum_c);
        }
        return std::make_pair(supp, prob);
    };

    OllivierRicciResult res;
    res.edge_curvatures.resize(m, 0.0);
    res.edge_w1_distances.resize(m, 0.0);
    res.vertex_scalar_curvatures.assign(n, 0.0);
    std::vector<std::size_t> deg(n, 0);

    for (std::size_t ei = 0; ei < m; ++ei) {
        const auto& e = g.edges[ei];
        auto [supp_u, mu_u] = build_measure(e.u);
        auto [supp_v, mu_v] = build_measure(e.v);

        std::vector<std::vector<double>> C(supp_u.size(), std::vector<double>(supp_v.size(), 0.0));
        for (std::size_t i = 0; i < supp_u.size(); ++i) {
            for (std::size_t j = 0; j < supp_v.size(); ++j) {
                C[i][j] = dist[supp_u[i]][supp_v[j]];
            }
        }
        const auto ot = detail::exact_bipartite_w1(mu_u, mu_v, C);
        const double d_uv = dist[e.u][e.v];
        const double kappa = (d_uv > 0.0) ? (1.0 - ot.distance / d_uv) : 0.0;

        res.edge_w1_distances[ei] = ot.distance;
        res.edge_curvatures[ei] = kappa;
        res.max_duality_gap = std::max(res.max_duality_gap, ot.duality_gap);
        res.vertex_scalar_curvatures[e.u] += kappa;
        res.vertex_scalar_curvatures[e.v] += kappa;
        ++deg[e.u];
        ++deg[e.v];
    }

    if (m > 0) {
        res.min_curvature = *std::min_element(res.edge_curvatures.begin(), res.edge_curvatures.end());
        res.max_curvature = *std::max_element(res.edge_curvatures.begin(), res.edge_curvatures.end());
        res.mean_curvature = std::accumulate(res.edge_curvatures.begin(), res.edge_curvatures.end(), 0.0)
                           / static_cast<double>(m);
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (deg[i] > 0) res.vertex_scalar_curvatures[i] /= static_cast<double>(deg[i]);
    }
    return res;
}

// Discrete Ollivier-Ricci flow (Ni-Lin-Luo-Gao 2019):
// w_e^{t+1} = w_e^t * (1 - eta * kappa(e)), optionally renormalized to conserve total length.
inline RicciFlowResult run_ricci_flow(
    WeightedGraph g,
    std::size_t iterations = 15,
    double step_size = 0.25,
    double alpha = 0.5,
    bool normalize_total_weight = true) {

    RicciFlowResult out;
    const std::size_t m = g.edges.size();
    if (m == 0) return out;

    double initial_sum = 0.0;
    for (const auto& e : g.edges) initial_sum += e.weight;

    for (std::size_t it = 0; it <= iterations; ++it) {
        const auto orc = ollivier_ricci(g, alpha, 0.5);
        RicciFlowStep step;
        step.iteration = it;
        step.edge_curvatures = orc.edge_curvatures;
        step.min_curvature = orc.min_curvature;
        step.max_curvature = orc.max_curvature;
        step.edge_weights.resize(m);
        double wmin = std::numeric_limits<double>::infinity();
        double wmax = 0.0;
        for (std::size_t ei = 0; ei < m; ++ei) {
            step.edge_weights[ei] = g.edges[ei].weight;
            wmin = std::min(wmin, g.edges[ei].weight);
            wmax = std::max(wmax, g.edges[ei].weight);
        }
        step.weight_gap_ratio = (wmin > 0.0) ? (wmax / wmin) : 1.0;
        out.history.push_back(step);

        if (it == iterations) {
            out.final_weights = step.edge_weights;
            out.final_curvatures = step.edge_curvatures;
            for (std::size_t ei = 0; ei < m; ++ei) {
                if (step.edge_curvatures[ei] < 0.0) out.bottleneck_edges.push_back(ei);
            }
            break;
        }

        double new_sum = 0.0;
        for (std::size_t ei = 0; ei < m; ++ei) {
            const double factor = std::clamp(1.0 - step_size * orc.edge_curvatures[ei], 0.15, 2.5);
            g.edges[ei].weight = std::max(1e-6, g.edges[ei].weight * factor);
            new_sum += g.edges[ei].weight;
        }
        if (normalize_total_weight && new_sum > 0.0) {
            const double scale = initial_sum / new_sum;
            for (auto& e : g.edges) e.weight *= scale;
        }
    }
    return out;
}

// Soft-matter topological defect winding analysis on a periodic Lx x Ly torus grid.
// If nematic == false: polar angle field theta in [-pi, pi), integer winding charges q in Z.
// If nematic == true:  director field phi in [-pi/2, pi/2), half-integer charges q in (1/2) Z.
// Exact Discrete Poincare-Hopf Conservation: sum_{x,y} q_{x,y} == 0 on any closed torus T^2.
inline DefectFieldReport analyze_periodic_defects(
    std::size_t lx,
    std::size_t ly,
    const std::vector<double>& angles_row_major,
    bool nematic = false) {

    DefectFieldReport rep;
    rep.lx = lx;
    rep.ly = ly;
    if (lx < 2 || ly < 2 || angles_row_major.size() != lx * ly) return rep;

    auto at = [&](std::size_t x, std::size_t y) -> double {
        return angles_row_major[(y % ly) * lx + (x % lx)];
    };

    for (std::size_t y = 0; y < ly; ++y) {
        for (std::size_t x = 0; x < lx; ++x) {
            const double a00 = at(x, y);
            const double a10 = at(x + 1, y);
            const double a11 = at(x + 1, y + 1);
            const double a01 = at(x, y + 1);

            double sum_d = 0.0;
            if (!nematic) {
                sum_d = detail::wrap_angle_pi(a10 - a00)
                      + detail::wrap_angle_pi(a11 - a10)
                      + detail::wrap_angle_pi(a01 - a11)
                      + detail::wrap_angle_pi(a00 - a01);
            } else {
                sum_d = detail::wrap_angle_half_pi(a10 - a00)
                      + detail::wrap_angle_half_pi(a11 - a10)
                      + detail::wrap_angle_half_pi(a01 - a11)
                      + detail::wrap_angle_half_pi(a00 - a01);
            }
            const double q_raw = sum_d / (2.0 * kPi);
            const double step = nematic ? 0.5 : 1.0;
            const double q = std::round(q_raw / step) * step;

            rep.total_charge += q;
            if (std::abs(q) > 1e-6) {
                rep.defects.push_back({x, y, q});
                rep.total_abs_charge += std::abs(q);
                if (q > 0.0) ++rep.positive_count;
                else ++rep.negative_count;
            }
        }
    }

    // Periodic toroidal Coulomb energy E = -sum_{a < b} q_a q_b ln(r_ab + 1e-6)
    double energy = 0.0;
    for (std::size_t a = 0; a < rep.defects.size(); ++a) {
        for (std::size_t b = a + 1; b < rep.defects.size(); ++b) {
            double dx = std::abs(static_cast<double>(rep.defects[a].x) - static_cast<double>(rep.defects[b].x));
            double dy = std::abs(static_cast<double>(rep.defects[a].y) - static_cast<double>(rep.defects[b].y));
            dx = std::min(dx, static_cast<double>(lx) - dx);
            dy = std::min(dy, static_cast<double>(ly) - dy);
            const double r = std::sqrt(dx * dx + dy * dy + 1e-6);
            energy -= rep.defects[a].charge * rep.defects[b].charge * std::log(r);
        }
    }
    rep.coulomb_energy = energy;
    rep.charge_conserved = (std::abs(rep.total_charge) < 1e-9);
    return rep;
}

} // namespace ploke::discrete_ricci
