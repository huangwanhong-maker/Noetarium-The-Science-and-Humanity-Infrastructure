#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace phainein::fiedler_cheeger_partition {

// Alon-Milman / Chung Normalized Cheeger Inequality on 6-Node Urban Barbell Network (K3 --w-- K3):
// Two 3-node urban districts {0,1,2} and {3,4,5} (all intra-district edges weight 1.0) linked by bridge (2,3) of weight w > 0.
// - Exact optimal bisection conductance (cut S = {0,1,2}): h_G(w) = w / (6 + w) (= 1/7 at w = 1.0!).
// - Exact Normalized Laplacian L_norm = I - D^(-1/2) A D^(-1/2) Fiedler Eigenvalue:
//     lambda_2(w) = (6 + 5*w - sqrt(36 + 28*w + 9*w^2)) / (4 * (2 + w))
//   (At w = 1.0: lambda_2 = (11 - sqrt(73)) / 12 ~= 0.20466635!).
// - Exact Discrete Cheeger Sandwich:
//     lambda_2 / 2 <= h_G <= sqrt(2 * lambda_2)   for ALL w > 0!
// - Explicit 6x6 Fiedler eigenvector verification: ||L_norm * u - lambda_2 * u||_2 < 1e-13 AND sign(u) recovers {0,1,2}|{3,4,5}!
struct FiedlerCheegerAudit {
  double bridge_weight_w = 1.0;

  double cheeger_h_G = 0.0;          // w / (6 + w) = 1/7
  double fiedler_lambda2 = 0.0;      // (11 - sqrt(73)) / 12
  double cheeger_lower = 0.0;        // lambda_2 / 2
  double cheeger_upper = 0.0;        // sqrt(2 * lambda_2)
  double fiedler_eig_residual = 0.0; // ||L_norm * u - lam2 * u||_2 == 0
  bool exact_bisection_recovered = false;
  bool cheeger_sandwich_certified = false;

  std::vector<double> w_sweep;
  std::vector<double> lam2_half_sweep;
  std::vector<double> h_G_sweep;
  std::vector<double> sqrt_2lam2_sweep;
};

inline double exact_barbell_lambda2(double w) noexcept {
  return (6.0 + 5.0 * w - std::sqrt(36.0 + 28.0 * w + 9.0 * w * w)) / (4.0 * (2.0 + w));
}

inline FiedlerCheegerAudit audit_fiedler_cheeger(double bridge_weight_w = 1.0) {
  FiedlerCheegerAudit rep{};
  rep.bridge_weight_w = std::clamp(bridge_weight_w, 0.10, 3.0);
  const double w = rep.bridge_weight_w;

  rep.cheeger_h_G = w / (6.0 + w);
  rep.fiedler_lambda2 = exact_barbell_lambda2(w);
  rep.cheeger_lower = 0.5 * rep.fiedler_lambda2;
  rep.cheeger_upper = std::sqrt(2.0 * rep.fiedler_lambda2);

  // Build explicit 6x6 adjacency A, degrees d, and exact unnormalized Fiedler eigenvector v = (a, a, b, -b, -a, -a):
  // From (1/2 - lam2)*a = (1/2)*b => a = 1.0, b = 1.0 - 2.0 * lam2!
  const double a = 1.0;
  const double b = 1.0 - 2.0 * rep.fiedler_lambda2;
  const std::array<double, 6> d{2.0, 2.0, 2.0 + w, 2.0 + w, 2.0, 2.0};
  const std::array<double, 6> v{a, a, b, -b, -a, -a};
  // Normalized eigenvector u_i = sqrt(d_i) * v_i (normalized to unit L2 norm):
  std::array<double, 6> u{};
  double unorm = 0.0;
  for (std::size_t i = 0; i < 6; ++i) {
    u[i] = std::sqrt(d[i]) * v[i];
    unorm += u[i] * u[i];
  }
  unorm = std::sqrt(unorm);
  for (double& x : u) x /= unorm;

  // Explicit 6x6 adjacency matrix A of K3--w--K3:
  std::array<std::array<double, 6>, 6> A{};
  A[0][1] = A[1][0] = A[0][2] = A[2][0] = A[1][2] = A[2][1] = 1.0;
  A[3][4] = A[4][3] = A[3][5] = A[5][3] = A[4][5] = A[5][4] = 1.0;
  A[2][3] = A[3][2] = w;

  double res_sq = 0.0;
  for (std::size_t i = 0; i < 6; ++i) {
    double lu = u[i];
    for (std::size_t j = 0; j < 6; ++j) {
      if (A[i][j] > 0.0) lu -= (A[i][j] / std::sqrt(d[i] * d[j])) * u[j];
    }
    const double diff = lu - rep.fiedler_lambda2 * u[i];
    res_sq += diff * diff;
  }
  rep.fiedler_eig_residual = std::sqrt(res_sq);
  rep.exact_bisection_recovered = (u[0] > 0.0 && u[1] > 0.0 && u[2] > 0.0 && u[3] < 0.0 && u[4] < 0.0 && u[5] < 0.0);
  rep.cheeger_sandwich_certified =
      (rep.fiedler_eig_residual < 1e-13 && rep.exact_bisection_recovered &&
       rep.cheeger_lower <= rep.cheeger_h_G + 1e-13 && rep.cheeger_h_G <= rep.cheeger_upper + 1e-13);

  for (int i = 1; i <= 10; ++i) {
    const double wi = 0.25 * static_cast<double>(i);  // 0.25 .. 2.50
    const double l2 = exact_barbell_lambda2(wi);
    rep.w_sweep.push_back(wi);
    rep.lam2_half_sweep.push_back(0.5 * l2);
    rep.h_G_sweep.push_back(wi / (6.0 + wi));
    rep.sqrt_2lam2_sweep.push_back(std::sqrt(2.0 * l2));
  }
  return rep;
}

}  // namespace phainein::fiedler_cheeger_partition
