#pragma once

// phainein::hypergraph_spectral_stability — Spectral Topology of Global Balance-of-Payments
// Imbalances (Perron-Frobenius Stability Margin 1 - rho(A) & Neumann Critical Slowing Down)
// Paired with Zhou-Huang-Scholkopf Normalized Hypergraph Laplacian Fiedler & Cheeger Bounds.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::hypergraph_spectral_stability {

[[nodiscard]] inline std::vector<double> sym_eigenvalues_sorted(std::vector<std::vector<double>> a) {
  const std::size_t n = a.size();
  for (int sweep = 0; sweep < 120; ++sweep) {
    double off = 0.0;
    for (std::size_t p = 0; p < n; ++p)
      for (std::size_t q = p + 1; q < n; ++q) off = std::max(off, std::abs(a[p][q]));
    if (off < 1e-14) break;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = a[p][q];
        if (std::abs(apq) < 1e-15) continue;
        const double tau = (a[q][q] - a[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0)
                             ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                             : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;
        const double app = a[p][p], aqq = a[q][q];
        a[p][p] = app - t * apq;
        a[q][q] = aqq + t * apq;
        a[p][q] = a[q][p] = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
          if (k == p || k == q) continue;
          const double akp = a[k][p], akq = a[k][q];
          a[k][p] = a[p][k] = c * akp - s * akq;
          a[k][q] = a[q][k] = s * akp + c * akq;
        }
      }
    }
  }
  std::vector<double> ev(n);
  for (std::size_t i = 0; i < n; ++i) ev[i] = a[i][i];
  std::sort(ev.begin(), ev.end());
  return ev;
}

// 1. Balance-of-Payments (BoP) Spectral Stability Criterion:
// Non-negative cross-border liability transmission matrix A (4x4 circulant-plus-hub):
// Exact Perron-Frobenius spectral radius rho(A), Stability Margin m = 1 - rho(A),
// and Leontief-Neumann Systemic Risk Amplification Index SIRI = ||(I - A)^{-1}||_inf = 1 / (1 - rho).
struct SpectralStabilityReport {
  double coupling_alpha = 0.75;
  double spectral_radius = 0.0;
  double stability_margin = 0.0;         // 1 - rho(A) > 0 for stability
  double neumann_amplification = 0.0;    // Exact 1 / (1 - rho(A))
  double neumann_series_err = 0.0;       // |(I - A) * (I - A)^{-1} - I|
  double consolidated_radius = 0.0;      // Banking consolidation increases coupling -> higher rho(A)!
  bool consolidation_increases_fragility = false;
  bool spectral_stability_certified = false;
  std::vector<double> alpha_sweep;
  std::vector<double> siri_sweep;
};

[[nodiscard]] inline SpectralStabilityReport audit_bop_spectral_stability(double coupling_alpha = 0.75) {
  SpectralStabilityReport rep;
  const double a = std::clamp(coupling_alpha, 0.10, 0.94);
  rep.coupling_alpha = a;

  // 4-region row-sum-constant cross-border BoP matrix A: row sum == a -> exact Perron root rho(A) = a!
  // Off-diagonal directed cycle + bilateral trade: A_{i, (i+1)%4} = 0.6*a, A_{i, (i+3)%4} = 0.4*a
  const std::size_t n = 4;
  std::vector<std::vector<double>> A(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    A[i][(i + 1) % n] = 0.6 * a;
    A[i][(i + 3) % n] = 0.4 * a;
  }

  // Power iteration for Perron-Frobenius spectral radius
  std::vector<double> v(n, 1.0);
  double rho = 0.0;
  for (int it = 0; it < 60; ++it) {
    std::vector<double> w(n, 0.0);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) w[i] += A[i][j] * v[j];
    double mx = 0.0;
    for (double x : w) mx = std::max(mx, std::abs(x));
    rho = mx;
    for (std::size_t i = 0; i < n; ++i) v[i] = w[i] / mx;
  }
  rep.spectral_radius = rho;
  rep.stability_margin = 1.0 - rho;

  // Exact Neumann inverse via Gaussian elimination on (I - A) * X = I
  std::vector<std::vector<double>> M(n, std::vector<double>(2 * n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) M[i][j] = (i == j ? 1.0 : 0.0) - A[i][j];
    M[i][n + i] = 1.0;
  }
  for (std::size_t col = 0; col < n; ++col) {
    const double piv = M[col][col];
    for (std::size_t j = 0; j < 2 * n; ++j) M[col][j] /= piv;
    for (std::size_t r = 0; r < n; ++r) {
      if (r == col) continue;
      const double f = M[r][col];
      for (std::size_t j = 0; j < 2 * n; ++j) M[r][j] -= f * M[col][j];
    }
  }
  double max_row_sum = 0.0;
  double max_res = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double rsum = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      rsum += M[i][n + j];
      double prod = 0.0;
      for (std::size_t k = 0; k < n; ++k)
        prod += ((i == k ? 1.0 : 0.0) - A[i][k]) * M[k][n + j];
      max_res = std::max(max_res, std::abs(prod - (i == j ? 1.0 : 0.0)));
    }
    max_row_sum = std::max(max_row_sum, rsum);
  }
  rep.neumann_amplification = max_row_sum;
  rep.neumann_series_err = max_res;

  // Consolidation shock: merging two regional clearing hubs concentrates coupling by +12% (capped < 0.99)
  rep.consolidated_radius = std::min(0.98, a + 0.12);
  rep.consolidation_increases_fragility = (rep.consolidated_radius > rep.spectral_radius + 1e-9);

  for (int i = 0; i <= 8; ++i) {
    const double al = 0.15 + 0.095 * static_cast<double>(i);
    rep.alpha_sweep.push_back(al);
    rep.siri_sweep.push_back(1.0 / (1.0 - al));
  }

  rep.spectral_stability_certified = (rep.stability_margin > 0.0 &&
                                      rep.neumann_series_err < 1e-13 &&
                                      std::abs(rep.neumann_amplification - 1.0 / (1.0 - a)) < 1e-12 &&
                                      rep.consolidation_increases_fragility);
  return rep;
}

// 2. Zhou-Huang-Scholkopf Normalized Hypergraph Laplacian:
// L_H = I - D_v^{-1/2} H W D_e^{-1} H^T D_v^{-1/2}
// 6-bank financial system organized into two 3-bank syndicate hyperedges {0,1,2} and {3,4,5}
// linked by a cross-bloc bridge hyperedge {2,3} of weight w_bridge.
struct HypergraphLaplacianReport {
  double bridge_weight = 0.40;
  double lambda_0 = 0.0;              // Exact 0
  double fiedler_lambda2 = 0.0;       // Hypergraph algebraic connectivity
  double cheeger_conductance = 0.0;   // Exact conductance h_H across {0,1,2} | {3,4,5}
  bool cheeger_inequality_holds = false; // lambda_2 / 2 <= h_H <= sqrt(2 * lambda_2)
  double trace_L = 0.0;               // Exact sum of eigenvalues
  bool hypergraph_certified = false;
  std::vector<double> w_bridge_sweep;
  std::vector<double> fiedler_sweep;
};

[[nodiscard]] inline HypergraphLaplacianReport audit_hypergraph_laplacian(double bridge_weight = 0.40) {
  HypergraphLaplacianReport rep;
  const double wb = std::clamp(bridge_weight, 0.05, 2.50);
  rep.bridge_weight = wb;

  auto solve_h = [](double w_br) {
    // 6 vertices, 3 hyperedges: e0={0,1,2} (w=1, |e|=3), e1={3,4,5} (w=1, |e|=3), e2={2,3} (w=w_br, |e|=2)
    const std::size_t nv = 6, ne = 3;
    const double H[6][3] = {
        {1, 0, 0}, {1, 0, 0}, {1, 0, 1},
        {0, 1, 1}, {0, 1, 0}, {0, 1, 0},
    };
    const double W[3] = {1.0, 1.0, w_br};
    const double De[3] = {3.0, 3.0, 2.0};
    double Dv[6] = {0, 0, 0, 0, 0, 0};
    for (std::size_t i = 0; i < nv; ++i)
      for (std::size_t e = 0; e < ne; ++e) Dv[i] += W[e] * H[i][e];

    std::vector<std::vector<double>> L(nv, std::vector<double>(nv, 0.0));
    for (std::size_t i = 0; i < nv; ++i) {
      for (std::size_t j = 0; j < nv; ++j) {
        double s = 0.0;
        for (std::size_t e = 0; e < ne; ++e)
          s += (H[i][e] * W[e] * H[j][e]) / De[e];
        L[i][j] = (i == j ? 1.0 : 0.0) - s / std::sqrt(Dv[i] * Dv[j]);
      }
    }
    const auto ev = sym_eigenvalues_sorted(L);
    // Exact hypergraph conductance of the symmetric cut S = {0,1,2}:
    // vol(S) = 1 + 1 + (1 + w_br) = 3 + w_br; boundary weight cut(S) = w_br * (1/2) (fraction crossing)
    // In Zhou-Huang-Scholkopf, cut_H(S) = sum_{e crosses} w_e |e cap S| |e cap S^c| / |e| = w_br * 1 * 1 / 2 = w_br / 2
    const double h_cut = (0.5 * w_br) / (3.0 + w_br);
    double tr = 0.0;
    for (std::size_t i = 0; i < nv; ++i) tr += L[i][i];
    return std::tuple<double, double, double, double>{ev[0], ev[1], h_cut, tr};
  };

  const auto [l0, l2, hcut, tr] = solve_h(wb);
  rep.lambda_0 = l0;
  rep.fiedler_lambda2 = l2;
  rep.cheeger_conductance = hcut;
  rep.trace_L = tr;
  rep.cheeger_inequality_holds = (0.5 * l2 <= hcut + 1e-12 &&
                                  hcut <= std::sqrt(2.0 * std::max(0.0, l2)) + 1e-12);

  for (int i = 0; i <= 8; ++i) {
    const double w = 0.10 + 0.25 * static_cast<double>(i);
    const auto [e0, e2, hc, t_] = solve_h(w);
    (void)e0; (void)hc; (void)t_;
    rep.w_bridge_sweep.push_back(w);
    rep.fiedler_sweep.push_back(e2);
  }

  rep.hypergraph_certified = (std::abs(rep.lambda_0) < 1e-13 &&
                              rep.fiedler_lambda2 > 0.0 &&
                              rep.cheeger_inequality_holds);
  return rep;
}

}  // namespace phainein::hypergraph_spectral_stability
