#pragma once

// ploke::persistent_hodge — Exact F_2 Vietoris-Rips Persistent Homology
// (beta_0 and beta_1 Persistence Diagrams, Total Persistence, Persistence Entropy)
// and Persistent Combinatorial Hodge Laplacians Delta_1^{s, t} (Persistent Betti
// Harmonic Nullity + Persistent Non-Harmonic Fiedler Spectral Gap).
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <utility>
#include <vector>

namespace ploke::persistent_hodge {

struct PersistencePair {
    int dim{0};
    double birth{0.0};
    double death{std::numeric_limits<double>::infinity()}; // inf for essential feature

    bool is_finite() const { return std::isfinite(death); }
    double lifetime() const { return is_finite() ? (death - birth) : std::numeric_limits<double>::infinity(); }
};

struct PersistenceReport {
    std::vector<PersistencePair> pairs;
    std::size_t n_vertices{0};
    std::size_t n_edges{0};
    std::size_t n_triangles{0};
    double total_h0_persistence{0.0};
    double total_h1_persistence{0.0};
    double max_h1_persistence{0.0};
    double h1_persistence_entropy{0.0};
    std::size_t essential_h0{0};
    std::size_t essential_h1{0};

    // Exact persistent Betti number beta_k^{s, t} = #{bars in dim k with birth <= s and death > t}.
    std::size_t persistent_betti(int dim, double s, double t) const {
        std::size_t cnt = 0;
        for (const auto& p : pairs) {
            if (p.dim == dim && p.birth <= s + 1e-12 && p.death > t + 1e-12) ++cnt;
        }
        return cnt;
    }
};

struct PersistentHodge1Report {
    double scale_s{0.0};
    double scale_t{0.0};
    std::size_t edges_at_s{0};
    std::size_t triangles_at_t{0};
    std::size_t persistent_betti_1{0};   // dim ker(Delta_1^{s, t})
    double persistent_fiedler_1{0.0};    // smallest positive eigenvalue of Delta_1^{s, t}
    double max_eigenvalue{0.0};
    std::vector<double> eigenvalues;
};

namespace detail {

struct Simplex {
    int dim{0};
    double filt{0.0};
    std::vector<std::size_t> verts; // sorted ascending
    std::vector<std::size_t> boundary; // sorted descending simplex indices in filtration
};

inline std::vector<double> symmetric_eigenvalues_jacobi(std::vector<std::vector<double>> A,
                                                        std::vector<std::vector<double>>* evecs_out = nullptr) {
    const std::size_t n = A.size();
    std::vector<std::vector<double>> V(n, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) V[i][i] = 1.0;

    const std::size_t max_sweeps = n * n * 25 + 64;
    for (std::size_t sw = 0; sw < max_sweeps; ++sw) {
        std::size_t p = 0, q = 0;
        double max_off = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                if (std::abs(A[i][j]) > max_off) {
                    max_off = std::abs(A[i][j]);
                    p = i;
                    q = j;
                }
            }
        }
        if (max_off < 1e-13) break;
        const double app = A[p][p], aqq = A[q][q], apq = A[p][q];
        const double tau = (aqq - app) / (2.0 * apq);
        const double t = (tau >= 0.0)
            ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
            : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;

        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = A[q][p] = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
            if (k == p || k == q) continue;
            const double akp = A[k][p], akq = A[k][q];
            A[k][p] = A[p][k] = c * akp - s * akq;
            A[k][q] = A[q][k] = s * akp + c * akq;
        }
        for (std::size_t k = 0; k < n; ++k) {
            const double vkp = V[k][p], vkq = V[k][q];
            V[k][p] = c * vkp - s * vkq;
            V[k][q] = s * vkp + c * vkq;
        }
    }

    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](std::size_t i, std::size_t j) { return A[i][i] < A[j][j]; });

    std::vector<double> evals(n);
    if (evecs_out) evecs_out->assign(n, std::vector<double>(n, 0.0));
    for (std::size_t col = 0; col < n; ++col) {
        const std::size_t idx = order[col];
        evals[col] = (std::abs(A[idx][idx]) < 1e-11) ? 0.0 : A[idx][idx];
        if (evecs_out) {
            for (std::size_t row = 0; row < n; ++row) (*evecs_out)[row][col] = V[row][idx];
        }
    }
    return evals;
}

// Symmetric difference (F_2 XOR addition) of two sorted descending index lists.
inline std::vector<std::size_t> xor_sorted_desc(const std::vector<std::size_t>& a,
                                                const std::vector<std::size_t>& b) {
    std::vector<std::size_t> out;
    out.reserve(a.size() + b.size());
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] > b[j]) {
            out.push_back(a[i++]);
        } else if (b[j] > a[i]) {
            out.push_back(b[j++]);
        } else {
            ++i;
            ++j; // cancel mod 2
        }
    }
    while (i < a.size()) out.push_back(a[i++]);
    while (j < b.size()) out.push_back(b[j++]);
    return out;
}

} // namespace detail

// Compute exact Vietoris-Rips persistent homology (H_0 and H_1) over F_2
// up to max_radius on a finite symmetric distance matrix D.
inline PersistenceReport compute_vr_persistence(
    const std::vector<std::vector<double>>& dist,
    double max_radius = std::numeric_limits<double>::infinity()) {

    PersistenceReport rep;
    const std::size_t n = dist.size();
    rep.n_vertices = n;
    if (n == 0) return rep;

    std::vector<detail::Simplex> simplices;
    // 0-simplices
    for (std::size_t i = 0; i < n; ++i) {
        simplices.push_back({0, 0.0, {i}, {}});
    }
    // 1-simplices
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            const double d = dist[i][j];
            if (d <= max_radius) {
                simplices.push_back({1, d, {i, j}, {}});
                ++rep.n_edges;
            }
        }
    }
    // 2-simplices
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (dist[i][j] > max_radius) continue;
            for (std::size_t k = j + 1; k < n; ++k) {
                const double f = std::max({dist[i][j], dist[i][k], dist[j][k]});
                if (f <= max_radius) {
                    simplices.push_back({2, f, {i, j, k}, {}});
                    ++rep.n_triangles;
                }
            }
        }
    }

    // Sort strictly by (filtration, dimension, vertex lex)
    std::sort(simplices.begin(), simplices.end(), [](const detail::Simplex& a, const detail::Simplex& b) {
        if (std::abs(a.filt - b.filt) > 1e-12) return a.filt < b.filt;
        if (a.dim != b.dim) return a.dim < b.dim;
        return a.verts < b.verts;
    });

    std::map<std::vector<std::size_t>, std::size_t> index_of;
    for (std::size_t idx = 0; idx < simplices.size(); ++idx) {
        index_of[simplices[idx].verts] = idx;
    }

    // Build boundary columns (sorted descending so front() is pivot = low(j))
    for (auto& s : simplices) {
        if (s.dim == 1) {
            s.boundary = {index_of[{s.verts[0]}], index_of[{s.verts[1]}]};
            std::sort(s.boundary.begin(), s.boundary.end(), std::greater<std::size_t>());
        } else if (s.dim == 2) {
            s.boundary = {
                index_of[{s.verts[0], s.verts[1]}],
                index_of[{s.verts[0], s.verts[2]}],
                index_of[{s.verts[1], s.verts[2]}]
            };
            std::sort(s.boundary.begin(), s.boundary.end(), std::greater<std::size_t>());
        }
    }

    // Standard ELZ left-to-right column reduction over F_2
    const std::size_t M = simplices.size();
    std::vector<std::vector<std::size_t>> cols(M);
    std::map<std::size_t, std::size_t> pivot_to_col;
    std::vector<bool> paired(M, false);

    for (std::size_t j = 0; j < M; ++j) {
        cols[j] = simplices[j].boundary;
        while (!cols[j].empty()) {
            const std::size_t low = cols[j].front();
            auto it = pivot_to_col.find(low);
            if (it == pivot_to_col.end()) break;
            cols[j] = detail::xor_sorted_desc(cols[j], cols[it->second]);
        }
        if (!cols[j].empty()) {
            const std::size_t low = cols[j].front();
            pivot_to_col[low] = j;
            paired[low] = true;
            paired[j] = true;
            const double b = simplices[low].filt;
            const double d = simplices[j].filt;
            if (d > b + 1e-12) {
                rep.pairs.push_back({simplices[low].dim, b, d});
            }
        }
    }

    // Unpaired 0- and 1-simplices with empty reduced boundary represent essential features (death = inf)
    for (std::size_t j = 0; j < M; ++j) {
        if (!paired[j] && simplices[j].dim <= 1 && cols[j].empty()) {
            rep.pairs.push_back({simplices[j].dim, simplices[j].filt, std::numeric_limits<double>::infinity()});
        }
    }

    std::vector<double> h1_lengths;
    for (const auto& p : rep.pairs) {
        if (p.dim == 0) {
            if (p.is_finite()) rep.total_h0_persistence += p.lifetime();
            else ++rep.essential_h0;
        } else if (p.dim == 1) {
            if (p.is_finite()) {
                const double len = p.lifetime();
                rep.total_h1_persistence += len;
                rep.max_h1_persistence = std::max(rep.max_h1_persistence, len);
                h1_lengths.push_back(len);
            } else {
                ++rep.essential_h1;
            }
        }
    }

    if (rep.total_h1_persistence > 0.0) {
        double ent = 0.0;
        for (double len : h1_lengths) {
            const double prob = len / rep.total_h1_persistence;
            if (prob > 1e-15) ent -= prob * std::log(prob);
        }
        rep.h1_persistence_entropy = ent;
    }
    return rep;
}

// Compute exact Persistent 1-Hodge Laplacian Delta_1^{s, t} for scales s <= t on distance matrix D.
// Harmonic nullity dim ker(Delta_1^{s, t}) equals exact persistent Betti number beta_1^{s, t},
// while its smallest positive eigenvalue lambda_min^+(s, t) tracks geometric stiffening!
inline PersistentHodge1Report persistent_hodge_laplacian_1(
    const std::vector<std::vector<double>>& dist,
    double scale_s,
    double scale_t) {

    PersistentHodge1Report rep;
    rep.scale_s = scale_s;
    rep.scale_t = scale_t;
    const std::size_t n = dist.size();
    if (n == 0 || scale_t < scale_s) return rep;

    // Collect edges in K_s and extra edges in K_t \ K_s
    std::vector<std::pair<std::size_t, std::size_t>> edges_s;
    std::vector<std::pair<std::size_t, std::size_t>> edges_out;
    std::map<std::pair<std::size_t, std::size_t>, std::size_t> idx_s;
    std::map<std::pair<std::size_t, std::size_t>, std::size_t> idx_out;

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (dist[i][j] <= scale_s + 1e-12) {
                idx_s[{i, j}] = edges_s.size();
                edges_s.push_back({i, j});
            } else if (dist[i][j] <= scale_t + 1e-12) {
                idx_out[{i, j}] = edges_out.size();
                edges_out.push_back({i, j});
            }
        }
    }

    const std::size_t E_s = edges_s.size();
    const std::size_t E_out = edges_out.size();
    rep.edges_at_s = E_s;
    if (E_s == 0) return rep;

    // Collect oriented triangles in K_t
    std::vector<std::array<std::size_t, 3>> tris_t;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (dist[i][j] > scale_t + 1e-12) continue;
            for (std::size_t k = j + 1; k < n; ++k) {
                if (dist[i][k] <= scale_t + 1e-12 && dist[j][k] <= scale_t + 1e-12) {
                    tris_t.push_back({i, j, k});
                }
            }
        }
    }
    const std::size_t F_t = tris_t.size();
    rep.triangles_at_t = F_t;

    // 1. Down-Laplacian L1_dn(s) = B1(s)^T B1(s) (E_s x E_s)
    std::vector<std::vector<double>> Delta1(E_s, std::vector<double>(E_s, 0.0));
    for (std::size_t a = 0; a < E_s; ++a) {
        const auto [u1, v1] = edges_s[a];
        for (std::size_t b = 0; b < E_s; ++b) {
            const auto [u2, v2] = edges_s[b];
            double dot = 0.0;
            if (u1 == u2) dot += 1.0;
            if (u1 == v2) dot -= 1.0;
            if (v1 == u2) dot -= 1.0;
            if (v1 == v2) dot += 1.0;
            Delta1[a][b] = dot;
        }
    }

    // 2. Persistent Up-Laplacian L1_up(s, t) = B_{2,in} P_{ker(B_{2,out})} B_{2,in}^T
    if (F_t > 0) {
        std::vector<std::vector<double>> B2_in(E_s, std::vector<double>(F_t, 0.0));
        std::vector<std::vector<double>> B2_out(E_out, std::vector<double>(F_t, 0.0));

        for (std::size_t f = 0; f < F_t; ++f) {
            const auto [i, j, k] = tris_t[f];
            // Oriented boundary d2[i,j,k] = [j,k] - [i,k] + [i,j]
            const std::array<std::pair<std::pair<std::size_t, std::size_t>, double>, 3> bdy = {{
                {{j, k}, +1.0}, {{i, k}, -1.0}, {{i, j}, +1.0}
            }};
            for (const auto& [edge, sgn] : bdy) {
                auto it_s = idx_s.find(edge);
                if (it_s != idx_s.end()) {
                    B2_in[it_s->second][f] = sgn;
                } else {
                    auto it_o = idx_out.find(edge);
                    if (it_o != idx_out.end()) B2_out[it_o->second][f] = sgn;
                }
            }
        }

        // Compute orthonormal basis Z of ker(B2_out) inside R^{F_t}
        std::vector<std::vector<double>> Z_cols; // each vector has length F_t
        if (E_out == 0) {
            Z_cols.assign(F_t, std::vector<double>(F_t, 0.0));
            for (std::size_t f = 0; f < F_t; ++f) Z_cols[f][f] = 1.0;
        } else {
            // Gram matrix G = B2_out^T B2_out (F_t x F_t); zero eigenvectors span ker(B2_out)
            std::vector<std::vector<double>> G(F_t, std::vector<double>(F_t, 0.0));
            for (std::size_t a = 0; a < F_t; ++a) {
                for (std::size_t b = a; b < F_t; ++b) {
                    double s = 0.0;
                    for (std::size_t r = 0; r < E_out; ++r) s += B2_out[r][a] * B2_out[r][b];
                    G[a][b] = G[b][a] = s;
                }
            }
            std::vector<std::vector<double>> V;
            const auto evals_g = detail::symmetric_eigenvalues_jacobi(G, &V);
            for (std::size_t col = 0; col < F_t; ++col) {
                if (evals_g[col] < 1e-9) {
                    std::vector<double> z(F_t);
                    for (std::size_t r = 0; r < F_t; ++r) z[r] = V[r][col];
                    Z_cols.push_back(std::move(z));
                }
            }
        }

        // Add (B2_in Z)(B2_in Z)^T to Delta1
        for (const auto& z : Z_cols) {
            std::vector<double> u(E_s, 0.0);
            for (std::size_t e = 0; e < E_s; ++e) {
                double s = 0.0;
                for (std::size_t f = 0; f < F_t; ++f) s += B2_in[e][f] * z[f];
                u[e] = s;
            }
            for (std::size_t a = 0; a < E_s; ++a) {
                for (std::size_t b = 0; b < E_s; ++b) {
                    Delta1[a][b] += u[a] * u[b];
                }
            }
        }
    }

    rep.eigenvalues = detail::symmetric_eigenvalues_jacobi(Delta1);
    for (double ev : rep.eigenvalues) {
        if (ev < 1e-8) {
            ++rep.persistent_betti_1;
        } else if (rep.persistent_fiedler_1 == 0.0) {
            rep.persistent_fiedler_1 = ev;
        }
        rep.max_eigenvalue = std::max(rep.max_eigenvalue, ev);
    }
    return rep;
}

} // namespace ploke::persistent_hodge
