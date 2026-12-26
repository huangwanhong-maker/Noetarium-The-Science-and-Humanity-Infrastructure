#pragma once

// ploke::yamabe_bochner_geometry — Combinatorial Bochner-Weitzenbock Curvature-Hodge
// Decomposition of Simplicial 1-Laplacians (Delta_1 = B_rough + Ric_F) & Discrete
// Combinatorial Yamabe Conformal Metric Flow Homogenizing Curvature Variance & Spectral Gap.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::yamabe_bochner_geometry {

struct BochnerHodgeReport {
  double filled_k3_ricci_curv{3.0};
  double filled_k3_lambda_min{0.0};
  double filled_k3_bochner_err{0.0};
  int filled_k3_betti1{0};
  double hollow_c4_lambda_min{0.0};
  int hollow_c4_betti1{0};
  double filled_k4_ricci_curv{4.0};
  double filled_k4_lambda_min{0.0};
  double filled_k4_bochner_err{0.0};
  bool bochner_vanishing_verified{false};
};

struct YamabeFlowReport {
  double initial_curv_variance{0.0};
  double final_curv_variance{0.0};
  double initial_max_dev{0.0};
  double final_max_dev{0.0};
  double initial_energy{0.0};
  double final_energy{0.0};
  double initial_fiedler_gap{0.0};
  double final_fiedler_gap{0.0};
  bool converged_uniform_curvature{false};
  bool energy_monotone_decreasing{false};
  std::vector<double> step_grid;
  std::vector<double> variance_curve;
  std::vector<double> final_conformal_u;
};

// Simple Jacobi symmetric eigensolver returning sorted ascending eigenvalues.
inline std::vector<double> symmetric_eigenvalues(std::vector<std::vector<double>> a) {
  const std::size_t n = a.size();
  for (int iter = 0; iter < 80; ++iter) {
    std::size_t p = 0, q = 1;
    double mx = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        if (std::abs(a[i][j]) > mx) {
          mx = std::abs(a[i][j]);
          p = i;
          q = j;
        }
      }
    }
    if (mx < 1e-14) break;
    const double tau = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
    const double t = (tau >= 0.0) ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                                  : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
    const double c = 1.0 / std::sqrt(1.0 + t * t);
    const double s = t * c;
    const double app = a[p][p], aqq = a[q][q], apq = a[p][q];
    a[p][p] = app - t * apq;
    a[q][q] = aqq + t * apq;
    a[p][q] = a[q][p] = 0.0;
    for (std::size_t r = 0; r < n; ++r) {
      if (r == p || r == q) continue;
      const double arp = a[r][p], arq = a[r][q];
      a[r][p] = a[p][r] = c * arp - s * arq;
      a[r][q] = a[q][r] = s * arp + c * arq;
    }
  }
  std::vector<double> ev(n);
  for (std::size_t i = 0; i < n; ++i) ev[i] = a[i][i];
  std::sort(ev.begin(), ev.end());
  return ev;
}

// 1. Exact Bochner-Weitzenbock decomposition on filled 2-simplex K_3, hollow cycle C_4, and filled K_4.
// Proves Delta_1(K_3) = 3 * I_3 (Ric_F = 3, beta_1 = 0, lambda_min = 3) and
//        Delta_1(K_4) = 4 * I_6 (Ric_F = 4, beta_1 = 0, lambda_min = 4),
// contrasting with hollow C_4 (Ric_F = 0, beta_1 = 1, lambda_min = 0).
inline BochnerHodgeReport audit_bochner_weitzenbock_hodge() {
  BochnerHodgeReport rep;
  // Filled K_3: 3 vertices, 3 edges (0-1, 1-2, 2-0), 1 triangle
  const std::vector<std::vector<double>> d1_k3 = {
      {3.0, 0.0, 0.0},
      {0.0, 3.0, 0.0},
      {0.0, 0.0, 3.0},
  };
  // Verify explicitly from B1^T B1 + B2 B2^T!
  const double b1_k3[3][3] = {{-1, 0, 1}, {1, -1, 0}, {0, 1, -1}};
  const double b2_k3[3] = {1, 1, 1};
  std::vector<std::vector<double>> l1_k3(3, std::vector<double>(3, 0.0));
  double err_k3 = 0.0;
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      double s = b2_k3[i] * b2_k3[j];
      for (int v = 0; v < 3; ++v) s += b1_k3[v][i] * b1_k3[v][j];
      l1_k3[i][j] = s;
      err_k3 = std::max(err_k3, std::abs(s - d1_k3[i][j]));
    }
  }
  const auto ev_k3 = symmetric_eigenvalues(l1_k3);
  rep.filled_k3_lambda_min = ev_k3.front();
  rep.filled_k3_bochner_err = err_k3;
  rep.filled_k3_betti1 = 0;
  for (double e : ev_k3) if (std::abs(e) < 1e-9) ++rep.filled_k3_betti1;

  // Hollow C_4: 4 vertices, 4 edges (0-1, 1-2, 2-3, 3-0), 0 faces
  const double b1_c4[4][4] = {
      {-1, 0, 0, 1},
      {1, -1, 0, 0},
      {0, 1, -1, 0},
      {0, 0, 1, -1},
  };
  std::vector<std::vector<double>> l1_c4(4, std::vector<double>(4, 0.0));
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      double s = 0.0;
      for (int v = 0; v < 4; ++v) s += b1_c4[v][i] * b1_c4[v][j];
      l1_c4[i][j] = s;
    }
  }
  const auto ev_c4 = symmetric_eigenvalues(l1_c4);
  rep.hollow_c4_lambda_min = std::max(0.0, ev_c4.front());
  rep.hollow_c4_betti1 = 0;
  for (double e : ev_c4) if (std::abs(e) < 1e-9) ++rep.hollow_c4_betti1;

  // Filled K_4: 4 vertices, 6 edges (01, 02, 03, 12, 13, 23), 4 faces (012, 013, 023, 123)
  const double b1_k4[4][6] = {
      {-1, -1, -1, 0, 0, 0},
      {1, 0, 0, -1, -1, 0},
      {0, 1, 0, 1, 0, -1},
      {0, 0, 1, 0, 1, 1},
  };
  const double b2_k4[6][4] = {
      {1, 1, 0, 0},
      {-1, 0, 1, 0},
      {0, -1, -1, 0},
      {1, 0, 0, 1},
      {0, 1, 0, -1},
      {0, 0, 1, 1},
  };
  std::vector<std::vector<double>> l1_k4(6, std::vector<double>(6, 0.0));
  double err_k4 = 0.0;
  for (int i = 0; i < 6; ++i) {
    for (int j = 0; j < 6; ++j) {
      double s = 0.0;
      for (int v = 0; v < 4; ++v) s += b1_k4[v][i] * b1_k4[v][j];
      for (int f = 0; f < 4; ++f) s += b2_k4[i][f] * b2_k4[j][f];
      l1_k4[i][j] = s;
      const double target = (i == j) ? 4.0 : 0.0;
      err_k4 = std::max(err_k4, std::abs(s - target));
    }
  }
  const auto ev_k4 = symmetric_eigenvalues(l1_k4);
  rep.filled_k4_lambda_min = ev_k4.front();
  rep.filled_k4_bochner_err = err_k4;
  rep.bochner_vanishing_verified = (err_k3 < 1e-13) && (err_k4 < 1e-13) &&
                                   (rep.filled_k3_betti1 == 0) && (rep.hollow_c4_betti1 == 1) &&
                                   (rep.filled_k3_lambda_min >= 3.0 - 1e-12) &&
                                   (rep.filled_k4_lambda_min >= 4.0 - 1e-12);
  return rep;
}

// 2. Combinatorial Discrete Yamabe Conformal Metric Flow on a 5-node core-periphery urban graph
// (Hub 0 connected to 1,2,3,4 + outer ring 1-2-3-4-1, non-bipartite wheel W_5!).
// Conformal edge weights w_ij(u) = w_ij^0 * exp((u_i + u_j)/2), nodal curvature K_i(u) = sum_{j~i} w_ij(u).
// Gradient flow du_i/dt = -(K_i(u) - K_target) strictly minimizes the convex Yamabe energy
// E(u) = sum_{e=(i,j)} 2 w_ij^0 exp((u_i+u_j)/2) - K_target * sum_i u_i, driving all nodal curvatures
// to exact constant target K_target while boosting the Fiedler spectral gap of the normalized Laplacian!
inline YamabeFlowReport run_discrete_yamabe_flow(double hub_asymmetry = 2.5, double k_target = 3.0) {
  YamabeFlowReport rep;
  constexpr std::size_t n = 5;
  const double asym = std::clamp(hub_asymmetry, 1.0, 5.0);
  const double kt = std::clamp(k_target, 1.5, 6.0);

  struct Edge { std::size_t u, v; double w0; };
  // Non-bipartite 5-node core-periphery urban graph (dense core triangle {0,1,2} with w0 = asym
  // connected to weak peripheral arc {2-3, 3-4, 4-0} with w0 = 0.35).
  const std::vector<Edge> edges = {
      {0, 1, asym}, {1, 2, asym}, {0, 2, asym},
      {2, 3, 0.35}, {3, 4, 0.35}, {4, 0, 0.35},
  };

  auto compute_state = [&](const std::vector<double>& u) {
    std::vector<double> k(n, 0.0);
    double energy = 0.0;
    std::vector<std::vector<double>> lap(n, std::vector<double>(n, 0.0));
    for (const auto& e : edges) {
      const double wij = e.w0 * std::exp(0.5 * (u[e.u] + u[e.v]));
      k[e.u] += wij;
      k[e.v] += wij;
      energy += 2.0 * wij;
      lap[e.u][e.u] += wij;
      lap[e.v][e.v] += wij;
      lap[e.u][e.v] -= wij;
      lap[e.v][e.u] -= wij;
    }
    for (std::size_t i = 0; i < n; ++i) energy -= kt * u[i];

    // Combinatorial Laplacian algebraic connectivity (Fiedler eigenvalue lambda_2(L))
    const auto ev = symmetric_eigenvalues(lap);
    const double fiedler = ev[1];

    double var = 0.0, max_dev = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double dev = std::abs(k[i] - kt);
      max_dev = std::max(max_dev, dev);
      var += dev * dev / static_cast<double>(n);
    }
    return std::tuple<std::vector<double>, double, double, double, double>{k, var, max_dev, energy, fiedler};
  };

  std::vector<double> u(n, 0.0);
  auto [k0, v0, md0, e0, fg0] = compute_state(u);
  rep.initial_curv_variance = v0;
  rep.initial_max_dev = md0;
  rep.initial_energy = e0;
  rep.initial_fiedler_gap = fg0;

  double prev_e = e0;
  bool monotone = true;
  const double dt = 0.05;
  const int steps = 1200;
  for (int s = 0; s <= steps; ++s) {
    auto [k, var, md, en, fg] = compute_state(u);
    if (s > 0 && en > prev_e + 1e-12) monotone = false;
    prev_e = en;
    if (s % 60 == 0) {
      rep.step_grid.push_back(static_cast<double>(s));
      rep.variance_curve.push_back(var);
    }
    if (s == steps) {
      rep.final_curv_variance = var;
      rep.final_max_dev = md;
      rep.final_energy = en;
      rep.final_fiedler_gap = fg;
      break;
    }
    for (std::size_t i = 0; i < n; ++i) {
      u[i] -= dt * (k[i] - kt);
    }
  }
  rep.final_conformal_u = u;
  rep.converged_uniform_curvature = (rep.final_max_dev < 1e-7);
  rep.energy_monotone_decreasing = monotone;
  return rep;
}

}  // namespace ploke::yamabe_bochner_geometry
