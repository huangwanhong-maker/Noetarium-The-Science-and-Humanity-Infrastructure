#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::compressed_sensing_rip_l1 {

// Exact Compressed Sensing (m=2 compressed sensors measuring n=3 sparse urban sources)
// on the parametric Mercedes-Benz sensing frame A = [a0, a1, a2] with unit-norm columns:
//   a0 = (1, 0),  a1 = (-c, sqrt(1 - c^2)),  a2 = (-c, -sqrt(1 - c^2))   for c in [0.25, 0.90].
//   At c = 0.5 (exact Mercedes-Benz Equiangular Tight Frame!):
//     - Mutual coherence mu(A) = 0.5 == exact Welch bound sqrt((n-m)/(m*(n-1))) = 0.5!
//     - Parseval tight-frame identity: A A^T = (3/2) I_2!
//   For 1-sparse ground truth x* = (s, 0, 0), observation y = A x* = (s, 0):
//     - Exact l1 Basis Pursuit (minimum l1 over all C(3,2)=3 basic feasible solutions):
//         x_l1 = (s, 0, 0) == x*  (EXACT ZERO RECOVERY ERROR!)
//         Alternative vertex {1,2} gives (0, -s/(2c), -s/(2c)) with l1 norm |s|/c > |s|!
//     - Exact Nullspace Property: ker(A) = span{(2c, 1, 1)}, |2c| < 1 + 1 = 2 <=> c < 1!
//     - Naive Minimum-l2 Pseudoinverse FAILS via non-sparse leakage:
//         x_l2 = A^T (A A^T)^{-1} y = (1/(1+2c^2)) * (s, -c*s, -c*s)
//         with exact l2 reconstruction error ||x_l2 - x*||_2 = s * sqrt(2)*c / sqrt(1 + 2*c^2)!

struct CompressedSensingParams {
  double frame_cosine_c{0.5}; // c=0.5 is exact Mercedes-Benz ETF achieving Welch bound
  double signal_amp_s{6.0};   // 1-sparse source amplitude s > 0
};

struct CompressedSensingResult {
  double frame_cosine_c{0.0};
  double signal_amp_s{0.0};
  double mutual_coherence_mu{0.0};  // max_{i != j} |<a_i, a_j>|
  double welch_lower_bound{0.0};    // exact sqrt((3-2)/(2*2)) = 0.5
  double tight_frame_err{0.0};      // ||A A^T - (3/2) I_2||_max (0 at c=0.5!)
  std::array<double, 3> x_true{0.0, 0.0, 0.0};
  std::array<double, 3> x_l1_bp{0.0, 0.0, 0.0};
  std::array<double, 3> x_l2_pinv{0.0, 0.0, 0.0};
  double l1_recovery_err{0.0};      // ||x_l1 - x_true||_2 == 0
  double l2_recovery_err{0.0};      // ||x_l2 - x_true||_2 > 0
  double l1_vertex_margin{0.0};     // ||x_alt||_1 - ||x_l1||_1 = s * (1/c - 1) > 0
  double nullspace_ratio{0.0};      // |h_0| / (|h_1| + |h_2|) = c < 1 (exact NSP!)
  double measurement_err_l1{0.0};   // ||A x_l1 - y||_2
  double measurement_err_l2{0.0};   // ||A x_l2 - y||_2
  bool nsp_certified{false};
  bool welch_bound_holds{false};
  std::vector<double> c_sweep;
  std::vector<double> l2_err_sweep;
  std::vector<double> mu_sweep;
  bool certified{false};
};

inline CompressedSensingResult analyze_compressed_sensing(const CompressedSensingParams& p) {
  CompressedSensingResult r{};
  const double c = std::clamp(p.frame_cosine_c, 0.25, 0.90);
  const double s = std::clamp(p.signal_amp_s, 1.0, 20.0);
  const double sn = std::sqrt(1.0 - c * c);

  r.frame_cosine_c = c;
  r.signal_amp_s = s;

  // Columns: a0=(1,0), a1=(-c, sn), a2=(-c, -sn)
  const double g01 = std::abs(-c);
  const double g12 = std::abs(c * c - sn * sn); // |2 c^2 - 1|
  r.mutual_coherence_mu = std::max(g01, g12);
  r.welch_lower_bound = 0.5; // sqrt((3 - 2) / (2 * (3 - 1))) = 1/2

  // Gram frame operator G = A A^T = diag(1 + 2 c^2, 2 (1 - c^2))
  const double g_xx = 1.0 + 2.0 * c * c;
  const double g_yy = 2.0 * (1.0 - c * c);
  r.tight_frame_err = std::max(std::abs(g_xx - 1.5), std::abs(g_yy - 1.5));

  r.x_true = {s, 0.0, 0.0};
  // Observation y = A x_true = (s, 0)

  // Solve exact Basis Pursuit over all 3 basic 2-column subsets of {0, 1, 2}:
  //   {0,1}: x0 - c*x1 = s, sn*x1 = 0 => (s, 0, 0), ||x||_1 = s
  //   {0,2}: x0 - c*x2 = s, -sn*x2 = 0 => (s, 0, 0), ||x||_1 = s
  //   {1,2}: -c*(x1+x2) = s, sn*(x1-x2) = 0 => (0, -s/(2c), -s/(2c)), ||x||_1 = s / c
  const double alt_l1 = s / c;
  if (s < alt_l1) {
    r.x_l1_bp = {s, 0.0, 0.0};
  } else {
    r.x_l1_bp = {0.0, -s / (2.0 * c), -s / (2.0 * c)};
  }
  r.l1_vertex_margin = alt_l1 - s;

  // Minimum-l2 pseudoinverse: x_l2 = A^T (A A^T)^{-1} y = (s / g_xx) * (1, -c, -c)
  r.x_l2_pinv = {s / g_xx, (-c * s) / g_xx, (-c * s) / g_xx};

  auto norm2_diff = [](const std::array<double, 3>& u, const std::array<double, 3>& v) {
    double acc = 0.0;
    for (std::size_t i = 0; i < 3; ++i) {
      const double d = u[i] - v[i];
      acc += d * d;
    }
    return std::sqrt(acc);
  };
  r.l1_recovery_err = norm2_diff(r.x_l1_bp, r.x_true);
  r.l2_recovery_err = norm2_diff(r.x_l2_pinv, r.x_true);

  auto meas_err = [&](const std::array<double, 3>& x) {
    const double y0 = x[0] - c * (x[1] + x[2]);
    const double y1 = sn * (x[1] - x[2]);
    return std::hypot(y0 - s, y1);
  };
  r.measurement_err_l1 = meas_err(r.x_l1_bp);
  r.measurement_err_l2 = meas_err(r.x_l2_pinv);

  // Nullspace ker(A) = span{(2c, 1, 1)} -> NSP ratio = |2c| / (1 + 1) = c < 1!
  r.nullspace_ratio = c;
  r.nsp_certified = (r.nullspace_ratio < 1.0);
  r.welch_bound_holds = (r.mutual_coherence_mu >= r.welch_lower_bound - 1e-12);

  // Sweep frame geometry cosine c across [0.25, 0.85]
  r.c_sweep.reserve(13);
  r.l2_err_sweep.reserve(13);
  r.mu_sweep.reserve(13);
  for (int i = 0; i <= 12; ++i) {
    const double ci = 0.25 + 0.05 * static_cast<double>(i);
    const double mui = std::max(ci, std::abs(2.0 * ci * ci - 1.0));
    const double l2e = s * (std::sqrt(2.0) * ci) / std::sqrt(1.0 + 2.0 * ci * ci);
    r.c_sweep.push_back(ci);
    r.l2_err_sweep.push_back(l2e);
    r.mu_sweep.push_back(mui);
  }

  r.certified = r.nsp_certified &&
                r.welch_bound_holds &&
                (r.l1_recovery_err < 1e-12) &&
                (r.measurement_err_l1 < 1e-12) &&
                (r.measurement_err_l2 < 1e-12) &&
                (r.l2_recovery_err > 0.1 * s);
  return r;
}

} // namespace phainein::compressed_sensing_rip_l1
