#pragma once

// ploke::tropical_geometry — Tropical Max-Plus Semiring Algebra, Karp's Exact
// Maximum Cycle Mean Eigenvalue & Eigenvector, Kleene Star Linear Solver, and
// Baldwin-Klemperer Tropical Demand Hypersurfaces / Product-Mix Walrasian Clearing.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

namespace ploke::tropical_geometry {

inline constexpr double kTropZero = -1e100;

inline bool is_trop_zero(double x) { return x <= kTropZero * 0.5; }

inline double trop_add(double a, double b) { return std::max(a, b); }

inline double trop_mul(double a, double b) {
    if (is_trop_zero(a) || is_trop_zero(b)) return kTropZero;
    return a + b;
}

using TropMatrix = std::vector<std::vector<double>>;

inline TropMatrix trop_identity(std::size_t n) {
    TropMatrix I(n, std::vector<double>(n, kTropZero));
    for (std::size_t i = 0; i < n; ++i) I[i][i] = 0.0;
    return I;
}

inline TropMatrix trop_matmul(const TropMatrix& A, const TropMatrix& B) {
    const std::size_t m = A.size();
    const std::size_t k = m ? A[0].size() : 0;
    const std::size_t n = (k && !B.empty()) ? B[0].size() : 0;
    TropMatrix C(m, std::vector<double>(n, kTropZero));
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t r = 0; r < k; ++r) {
            if (is_trop_zero(A[i][r])) continue;
            for (std::size_t j = 0; j < n; ++j) {
                C[i][j] = trop_add(C[i][j], trop_mul(A[i][r], B[r][j]));
            }
        }
    }
    return C;
}

inline std::vector<double> trop_matvec(const TropMatrix& A, const std::vector<double>& x) {
    const std::size_t m = A.size();
    std::vector<double> y(m, kTropZero);
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = 0; j < A[i].size() && j < x.size(); ++j) {
            y[i] = trop_add(y[i], trop_mul(A[i][j], x[j]));
        }
    }
    return y;
}

// Kleene star A* = I (+) A (+) A^(2) (+) ... (+) A^(n-1) via max-plus Floyd-Warshall.
// Well-defined whenever the maximum cycle mean (tropical eigenvalue) is <= 0.
inline TropMatrix trop_kleene_star(const TropMatrix& A) {
    const std::size_t n = A.size();
    TropMatrix D = A;
    for (std::size_t i = 0; i < n; ++i) D[i][i] = trop_add(D[i][i], 0.0);
    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            if (is_trop_zero(D[i][k])) continue;
            for (std::size_t j = 0; j < n; ++j) {
                if (is_trop_zero(D[k][j])) continue;
                D[i][j] = trop_add(D[i][j], D[i][k] + D[k][j]);
            }
        }
    }
    return D;
}

struct TropicalEigenReport {
    double eigenvalue{kTropZero};        // exact maximum cycle mean via Karp's algorithm
    std::vector<double> eigenvector;     // normalized so min finite entry == 0
    std::vector<std::size_t> critical_nodes;
    double eigen_residual_linf{0.0};     // || A (x) v - (lambda + v) ||_inf
    bool has_cycle{false};
};

// Karp's exact O(n^3) algorithm for the tropical eigenvalue (maximum cycle mean)
// plus exact tropical eigenvector extraction from critical columns of (A - lambda)^*.
inline TropicalEigenReport karp_tropical_eigen(const TropMatrix& A) {
    TropicalEigenReport rep;
    const std::size_t n = A.size();
    if (n == 0) return rep;

    // F[k][i] = max weight of a k-step walk ending at i (using transposed direction for row-convention A x = l x)
    // Convention: (A (x) v)_i = max_j (A_{ij} + v_j) -> directed arc j -> i of weight A_{ij}.
    std::vector<std::vector<double>> F(n + 1, std::vector<double>(n, kTropZero));
    for (std::size_t i = 0; i < n; ++i) F[0][i] = 0.0;

    for (std::size_t k = 1; k <= n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            double best = kTropZero;
            for (std::size_t j = 0; j < n; ++j) {
                if (!is_trop_zero(A[i][j]) && !is_trop_zero(F[k - 1][j])) {
                    best = std::max(best, A[i][j] + F[k - 1][j]);
                }
            }
            F[k][i] = best;
        }
    }

    double lam = kTropZero;
    for (std::size_t i = 0; i < n; ++i) {
        if (is_trop_zero(F[n][i])) continue;
        double min_ratio = std::numeric_limits<double>::infinity();
        bool valid = false;
        for (std::size_t k = 0; k < n; ++k) {
            if (!is_trop_zero(F[k][i])) {
                const double r = (F[n][i] - F[k][i]) / static_cast<double>(n - k);
                min_ratio = std::min(min_ratio, r);
                valid = true;
            }
        }
        if (valid) {
            lam = std::max(lam, min_ratio);
            rep.has_cycle = true;
        }
    }
    rep.eigenvalue = lam;
    if (!rep.has_cycle) return rep;

    // Shifted matrix A_lam = A - lam has maximum cycle mean 0; critical nodes satisfy (A_lam^+)_ii == 0.
    TropMatrix A_shift(n, std::vector<double>(n, kTropZero));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            if (!is_trop_zero(A[i][j])) A_shift[i][j] = A[i][j] - lam;
        }
    }
    const TropMatrix star = trop_kleene_star(A_shift);
    const TropMatrix plus = trop_matmul(A_shift, star);

    for (std::size_t i = 0; i < n; ++i) {
        if (!is_trop_zero(plus[i][i]) && std::abs(plus[i][i]) < 1e-8) {
            rep.critical_nodes.push_back(i);
        }
    }

    // Column c of star for any critical node c is an exact eigenvector (for irreducible matrices, all entries finite).
    // For reducible graphs, take tropical sum of all critical columns to maximize finite support.
    rep.eigenvector.assign(n, kTropZero);
    if (!rep.critical_nodes.empty()) {
        for (std::size_t c : rep.critical_nodes) {
            for (std::size_t i = 0; i < n; ++i) {
                rep.eigenvector[i] = trop_add(rep.eigenvector[i], star[i][c]);
            }
        }
    } else {
        for (std::size_t i = 0; i < n; ++i) rep.eigenvector[i] = star[i][0];
    }

    // Shift finite entries so minimum finite entry is 0.0
    double min_fin = std::numeric_limits<double>::infinity();
    for (double x : rep.eigenvector) {
        if (!is_trop_zero(x)) min_fin = std::min(min_fin, x);
    }
    if (std::isfinite(min_fin)) {
        for (double& x : rep.eigenvector) {
            if (!is_trop_zero(x)) x -= min_fin;
        }
    }

    // Verify exact eigenvector residual || A (x) v - (lam + v) ||_inf on finite entries
    const auto Av = trop_matvec(A, rep.eigenvector);
    double max_err = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        if (!is_trop_zero(rep.eigenvector[i]) && !is_trop_zero(Av[i])) {
            max_err = std::max(max_err, std::abs(Av[i] - (lam + rep.eigenvector[i])));
        }
    }
    rep.eigen_residual_linf = max_err;
    return rep;
}

// ============================================================================
// Baldwin-Klemperer Tropical Demand Geometry & Product-Mix Walrasian Clearing
// ============================================================================

struct BundleValuation {
    std::vector<int> bundle; // integer quantities in Z_{\ge 0}^d
    double value{0.0};       // gross valuation v(b)
};

struct TropicalBidder {
    std::vector<BundleValuation> bids;
};

struct DemandEvaluation {
    double indirect_utility{0.0};
    std::vector<std::size_t> optimal_bundle_indices;
    bool on_tropical_hypersurface{false}; // true iff |D(p)| >= 2 (indifference locus!)
};

inline DemandEvaluation evaluate_tropical_demand(
    const TropicalBidder& bidder,
    const std::vector<double>& prices,
    double tie_tol = 1e-9) {

    DemandEvaluation ev;
    if (bidder.bids.empty()) return ev;

    double best = -std::numeric_limits<double>::infinity();
    std::vector<double> net_vals(bidder.bids.size(), 0.0);
    for (std::size_t idx = 0; idx < bidder.bids.size(); ++idx) {
        double cost = 0.0;
        for (std::size_t g = 0; g < prices.size() && g < bidder.bids[idx].bundle.size(); ++g) {
            cost += prices[g] * static_cast<double>(bidder.bids[idx].bundle[g]);
        }
        net_vals[idx] = bidder.bids[idx].value - cost;
        best = std::max(best, net_vals[idx]);
    }
    ev.indirect_utility = best;
    for (std::size_t idx = 0; idx < net_vals.size(); ++idx) {
        if (net_vals[idx] >= best - tie_tol) {
            ev.optimal_bundle_indices.push_back(idx);
        }
    }
    ev.on_tropical_hypersurface = (ev.optimal_bundle_indices.size() >= 2);
    return ev;
}

// Check 2x2 unimodularity condition (Baldwin-Klemperer 2019):
// Every pair of demand-type edge vectors has determinant in {-1, 0, +1}.
inline bool is_2d_unimodular(const std::vector<std::pair<int, int>>& edge_vectors) {
    for (std::size_t i = 0; i < edge_vectors.size(); ++i) {
        for (std::size_t j = i + 1; j < edge_vectors.size(); ++j) {
            const int det = edge_vectors[i].first * edge_vectors[j].second
                          - edge_vectors[i].second * edge_vectors[j].first;
            if (std::abs(det) > 1) return false;
        }
    }
    return true;
}

struct WalrasianClearingReport {
    std::vector<double> clearing_prices;
    double dual_lyapunov_value{0.0}; // L(p) = sum_k U_k(p) + p . S
    double total_welfare{0.0};
    std::vector<int> aggregate_demand;
    double excess_demand_l1{0.0};
    bool market_cleared{false};
};

// Solve convex dual Lyapunov function L(p) = sum_k U_k(p) + p . S via Polyak/diminishing
// subgradient descent for Baldwin-Klemperer multi-item product-mix auctions.
inline WalrasianClearingReport solve_tropical_walrasian(
    const std::vector<TropicalBidder>& bidders,
    const std::vector<int>& supply,
    std::size_t max_iters = 600) {

    WalrasianClearingReport rep;
    const std::size_t d = supply.size();
    if (d == 0 || bidders.empty()) return rep;

    std::vector<double> p(d, 0.0);
    std::vector<double> best_p = p;
    double best_L = std::numeric_limits<double>::infinity();

    for (std::size_t it = 1; it <= max_iters; ++it) {
        double L = 0.0;
        std::vector<double> grad(d, 0.0);
        for (std::size_t g = 0; g < d; ++g) {
            L += p[g] * static_cast<double>(supply[g]);
            grad[g] = static_cast<double>(supply[g]);
        }
        for (const auto& b : bidders) {
            const auto ev = evaluate_tropical_demand(b, p, 1e-12);
            L += ev.indirect_utility;
            const auto& chosen = b.bids[ev.optimal_bundle_indices[0]].bundle;
            for (std::size_t g = 0; g < d && g < chosen.size(); ++g) {
                grad[g] -= static_cast<double>(chosen[g]);
            }
        }
        if (L < best_L) {
            best_L = L;
            best_p = p;
        }
        const double step = 1.5 / std::sqrt(static_cast<double>(it) + 4.0);
        for (std::size_t g = 0; g < d; ++g) {
            p[g] = std::max(0.0, p[g] - step * grad[g]);
        }
    }

    // Check if an exact market-clearing allocation exists among optimal bundles at best_p (with tie_tol = 0.05)
    rep.clearing_prices = best_p;
    rep.dual_lyapunov_value = best_L;
    rep.aggregate_demand.assign(d, 0);

    // Backtracking search over tie-broken optimal bundles at best_p (exact for small bidder counts <= 8)
    std::vector<DemandEvaluation> evals;
    evals.reserve(bidders.size());
    for (const auto& b : bidders) evals.push_back(evaluate_tropical_demand(b, best_p, 0.05));

    std::vector<int> best_alloc_demand(d, 0);
    double best_excess = std::numeric_limits<double>::infinity();
    double best_welfare = 0.0;

    auto dfs = [&](auto&& self, std::size_t k, std::vector<int>& cur_dem, double cur_welf) -> void {
        if (k == bidders.size()) {
            double ex = 0.0;
            for (std::size_t g = 0; g < d; ++g) {
                ex += std::abs(static_cast<double>(cur_dem[g] - supply[g]));
            }
            if (ex < best_excess - 1e-12 || (std::abs(ex - best_excess) < 1e-12 && cur_welf > best_welfare)) {
                best_excess = ex;
                best_alloc_demand = cur_dem;
                best_welfare = cur_welf;
            }
            return;
        }
        for (std::size_t bi : evals[k].optimal_bundle_indices) {
            const auto& bund = bidders[k].bids[bi].bundle;
            for (std::size_t g = 0; g < d && g < bund.size(); ++g) cur_dem[g] += bund[g];
            self(self, k + 1, cur_dem, cur_welf + bidders[k].bids[bi].value);
            for (std::size_t g = 0; g < d && g < bund.size(); ++g) cur_dem[g] -= bund[g];
        }
    };

    std::vector<int> cur(d, 0);
    dfs(dfs, 0, cur, 0.0);

    rep.aggregate_demand = best_alloc_demand;
    rep.excess_demand_l1 = best_excess;
    rep.total_welfare = best_welfare;
    rep.market_cleared = (best_excess < 1e-9);
    return rep;
}

} // namespace ploke::tropical_geometry
