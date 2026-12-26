// Koopman Operator Exact Finite-Dimensional Spectral Linearization, Extended
// Dynamic Mode Decomposition (EDMD), and Perron-Frobenius Metastable Basins
// (`klimax::koopman_edmd`, ADR 0309).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace klimax::koopman_edmd {

namespace detail {

// Solve dense m x m linear system A * X = B for multiple RHS columns
inline std::vector<std::vector<double>> solve_multi_rhs(std::vector<std::vector<double>> A,
                                                        std::vector<std::vector<double>> B) {
  const std::size_t m = A.size();
  const std::size_t k = B[0].size();
  for (std::size_t col = 0; col < m; ++col) {
    std::size_t piv = col;
    for (std::size_t r = col + 1; r < m; ++r) {
      if (std::abs(A[r][col]) > std::abs(A[piv][col])) piv = r;
    }
    if (std::abs(A[piv][col]) < 1e-15) {
      throw std::runtime_error("Singular Gram matrix in EDMD");
    }
    std::swap(A[piv], A[col]);
    std::swap(B[piv], B[col]);
    const double diag = A[col][col];
    for (std::size_t j = col; j < m; ++j) A[col][j] /= diag;
    for (std::size_t j = 0; j < k; ++j) B[col][j] /= diag;
    for (std::size_t r = 0; r < m; ++r) {
      if (r == col) continue;
      const double f = A[r][col];
      for (std::size_t j = col; j < m; ++j) A[r][j] -= f * A[col][j];
      for (std::size_t j = 0; j < k; ++j) B[r][j] -= f * B[col][j];
    }
  }
  return B;
}

}  // namespace detail

// ============================================================================
// 1. Exact Finite-Dimensional Koopman EDMD on Brunton-Kutz Nonlinear System:
//    x1_{t+1} = alpha * x1_t
//    x2_{t+1} = beta * x2_t + (alpha^2 - beta) * x1_t^2
//    Dictionary Psi(x) = [x1, x2, x1^2]^T -> exact linear closure K_exact!
// ============================================================================

struct KoopmanEDMDAudit {
  double alpha{0.85};
  double beta{0.60};
  double matrix_recovery_error{0.0};    // || K_EDMD - K_exact ||_F
  double multi_step_prediction_err{0.0};
  double eig_1{0.0};
  double eig_2{0.0};
  double eig_3{0.0};
  bool exact_closure_verified{false};
  std::vector<double> steps{};
  std::vector<double> true_x2_curve{};
  std::vector<double> koopman_x2_curve{};
};

inline KoopmanEDMDAudit audit_koopman_edmd(double alpha = 0.85,
                                           double beta = 0.60,
                                           std::size_t horizon = 25) {
  if (std::abs(alpha) >= 0.99 || std::abs(beta) >= 0.99 || std::abs(alpha) < 0.1 || std::abs(beta) < 0.1) {
    throw std::invalid_argument("Require |alpha|, |beta| in [0.1, 0.99)");
  }
  auto step_nl = [alpha, beta](double x1, double x2) {
    return std::pair<double, double>{alpha * x1, beta * x2 + (alpha * alpha - beta) * x1 * x1};
  };
  auto lift = [](double x1, double x2) {
    return std::vector<double>{x1, x2, x1 * x1};
  };

  // Generate rich deterministic snapshot pairs (Psi(x_k), Psi(f(x_k)))
  std::vector<std::vector<double>> X_snap{}, Y_snap{};
  const double seeds[6][2] = {
      {1.2, 0.5}, {-0.9, 1.1}, {0.6, -0.8}, {1.5, -0.4}, {-1.3, -0.7}, {0.4, 1.4}
  };
  for (int s = 0; s < 6; ++s) {
    double x1 = seeds[s][0], x2 = seeds[s][1];
    for (int t = 0; t < 8; ++t) {
      auto [nx1, nx2] = step_nl(x1, x2);
      X_snap.push_back(lift(x1, x2));
      Y_snap.push_back(lift(nx1, nx2));
      x1 = nx1;
      x2 = nx2;
    }
  }

  // Fit K^T via normal equations: (X^T X) * K^T = X^T Y  (3x3)
  std::vector<std::vector<double>> G(3, std::vector<double>(3, 0.0));
  std::vector<std::vector<double>> A(3, std::vector<double>(3, 0.0));
  for (std::size_t s = 0; s < X_snap.size(); ++s) {
    for (std::size_t i = 0; i < 3; ++i) {
      for (std::size_t j = 0; j < 3; ++j) {
        G[i][j] += X_snap[s][i] * X_snap[s][j];
        A[i][j] += X_snap[s][i] * Y_snap[s][j];
      }
    }
  }
  const auto K_T = detail::solve_multi_rhs(G, A);
  std::vector<std::vector<double>> K_edmd(3, std::vector<double>(3, 0.0));
  for (std::size_t i = 0; i < 3; ++i) {
    for (std::size_t j = 0; j < 3; ++j) K_edmd[i][j] = K_T[j][i];
  }

  const std::vector<std::vector<double>> K_exact = {
      {alpha, 0.0, 0.0},
      {0.0, beta, alpha * alpha - beta},
      {0.0, 0.0, alpha * alpha},
  };

  double frob2 = 0.0;
  for (std::size_t i = 0; i < 3; ++i) {
    for (std::size_t j = 0; j < 3; ++j) {
      const double d = K_edmd[i][j] - K_exact[i][j];
      frob2 += d * d;
    }
  }

  // Roll out multi-step nonlinear trajectory vs pure linear lifted Koopman operator
  double tx1 = 1.4, tx2 = -0.3;
  std::vector<double> psi = lift(tx1, tx2);
  double max_pred_err = 0.0;
  KoopmanEDMDAudit out{};
  out.alpha = alpha;
  out.beta = beta;
  out.matrix_recovery_error = std::sqrt(frob2);
  out.eig_1 = alpha;
  out.eig_2 = beta;
  out.eig_3 = alpha * alpha;

  for (std::size_t t = 0; t <= horizon; ++t) {
    out.steps.push_back(static_cast<double>(t));
    out.true_x2_curve.push_back(tx2);
    out.koopman_x2_curve.push_back(psi[1]);
    max_pred_err = std::max(max_pred_err, std::abs(psi[1] - tx2));
    if (t < horizon) {
      auto [nx1, nx2] = step_nl(tx1, tx2);
      tx1 = nx1;
      tx2 = nx2;
      std::vector<double> next_psi(3, 0.0);
      for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) next_psi[i] += K_edmd[i][j] * psi[j];
      }
      psi = std::move(next_psi);
    }
  }
  out.multi_step_prediction_err = max_pred_err;
  out.exact_closure_verified = (out.matrix_recovery_error < 1e-11 && max_pred_err < 1e-11);
  return out;
}

// ============================================================================
// 2. Perron-Frobenius Transfer Operator Metastable Basins (4-State 2-Basin System)
//    Two basins {0,1} and {2,3} with internal mixing m and inter-basin leakage eps.
//    Exact eigenvalues: 1, 1 - 2*eps (metastable!), 1 - 2*m - eps?
//    Symmetric doubly-stochastic P: within-basin offdiag = p_in, bridge = eps:
//      Exact metastable eigenvalue lambda_2 = 1 - 2*eps!
//      Exact basin almost-invariance coherence rho = 1 - eps!
// ============================================================================

struct PerronFrobeniusAudit {
  double bridge_leakage_eps{0.05};
  double lambda_1{1.0};
  double lambda_2_metastable{0.9};     // exact 1 - 2*eps
  double spectral_gap{0.1};            // 2*eps
  double implied_timescale_tau{0.0};   // -1 / ln(lambda_2)
  double basin_coherence_rho{0.95};    // exact 1 - eps
  double power_iter_residual{0.0};
};

inline PerronFrobeniusAudit audit_perron_frobenius_basins(double bridge_eps = 0.05,
                                                          double intra_mix = 0.35) {
  if (bridge_eps <= 0.0 || bridge_eps >= 0.40 || intra_mix <= 0.05 || intra_mix + bridge_eps >= 0.95) {
    throw std::invalid_argument("Invalid Perron-Frobenius basin mixing parameters");
  }
  const double self = 1.0 - intra_mix - bridge_eps;
  const std::vector<std::vector<double>> P = {
      {self, intra_mix, bridge_eps, 0.0},
      {intra_mix, self, 0.0, bridge_eps},
      {bridge_eps, 0.0, self, intra_mix},
      {0.0, bridge_eps, intra_mix, self},
  };
  // Verify exact action of P on metastable eigenvector v2 = (+1, +1, -1, -1)/2
  const double v2[4] = {0.5, 0.5, -0.5, -0.5};
  double lam2_num = 0.0;
  double pv2[4] = {0, 0, 0, 0};
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) pv2[i] += P[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] * v2[j];
    lam2_num += v2[i] * pv2[i];
  }
  double eig_res = 0.0;
  for (int i = 0; i < 4; ++i) eig_res = std::max(eig_res, std::abs(pv2[i] - lam2_num * v2[i]));

  // Basin A = {0, 1} almost-invariance coherence: (1/2) * sum_{i in A, j in A} P_{ij}
  const double rho_A = 0.5 * (P[0][0] + P[0][1] + P[1][0] + P[1][1]);

  PerronFrobeniusAudit out{};
  out.bridge_leakage_eps = bridge_eps;
  out.lambda_1 = 1.0;
  out.lambda_2_metastable = lam2_num;
  out.spectral_gap = 1.0 - lam2_num;
  out.implied_timescale_tau = -1.0 / std::log(std::max(1e-12, lam2_num));
  out.basin_coherence_rho = rho_A;
  out.power_iter_residual = eig_res;
  return out;
}

}  // namespace klimax::koopman_edmd
