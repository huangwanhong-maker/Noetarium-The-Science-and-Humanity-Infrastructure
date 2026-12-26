#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::cluster_algebra_positivity {

// Fomin-Zelevinsky Type A2 Cluster Algebra Pentagon Periodicity, Exact Laurent Phenomenon & LGV Total Positivity:
// Exchange relation: x_{k+1} = (1 + x_k) / x_{k-1} from positive seed (x1, x2) > 0:
//   x3 = (1 + x2) / x1
//   x4 = (1 + x1 + x2) / (x1 * x2)
//   x5 = (1 + x1) / x2
//   x6 = x1,   x7 = x2   (EXACT 5-PERIODIC PENTAGON CLOSURE for ALL x1, x2 > 0!)
// At canonical integer seed (x1, x2) = (2, 3): sequence is {2, 3, 2, 1, 1, 2, 3} (all positive integers!).
// Lindstrom-Gessel-Viennot (LGV) 2x2 planar supply DAG with positive edge weights (w1, w2, w3, w4):
//   M = [[w1, w1*w3], [w2, w2*w3 + w4]] => det(M) = w1 * w4 > 0 (all 1x1 and 2x2 minors strictly positive!).
struct ClusterPositivityAudit {
  double seed_x1 = 2.0;
  double seed_x2 = 3.0;
  double lgv_w1 = 2.0;
  double lgv_w4 = 3.0;

  std::array<double, 7> cluster_seq{};
  double pentagon_closure_err = 0.0;    // |x6 - x1| + |x7 - x2| == 0
  double laurent_x4_identity_err = 0.0; // |x4 - (1 + x1 + x2)/(x1*x2)| == 0
  double cycle_product = 0.0;           // x1 * x2 * x3 * x4 * x5 (= 12 at (2,3))
  double lgv_determinant = 0.0;         // w1 * w4 = 6.0 > 0
  bool all_cluster_positive = false;
  bool totally_positive_lgv = false;

  std::vector<double> x1_sweep;
  std::vector<double> x4_sweep;
  std::vector<double> product_sweep;
};

inline ClusterPositivityAudit audit_cluster_positivity(double seed_x1 = 2.0,
                                                       double seed_x2 = 3.0,
                                                       double lgv_w1 = 2.0,
                                                       double lgv_w4 = 3.0) {
  ClusterPositivityAudit rep{};
  rep.seed_x1 = std::clamp(seed_x1, 0.25, 10.0);
  rep.seed_x2 = std::clamp(seed_x2, 0.25, 10.0);
  rep.lgv_w1 = std::clamp(lgv_w1, 0.25, 10.0);
  rep.lgv_w4 = std::clamp(lgv_w4, 0.25, 10.0);

  auto& s = rep.cluster_seq;
  s[0] = rep.seed_x1;
  s[1] = rep.seed_x2;
  for (std::size_t k = 2; k < 7; ++k) {
    s[k] = (1.0 + s[k - 1]) / s[k - 2];
  }
  rep.pentagon_closure_err = std::abs(s[5] - s[0]) + std::abs(s[6] - s[1]);
  const double laurent_x4 = (1.0 + s[0] + s[1]) / (s[0] * s[1]);
  rep.laurent_x4_identity_err = std::abs(s[3] - laurent_x4);
  rep.cycle_product = s[0] * s[1] * s[2] * s[3] * s[4];

  const double w2 = 1.5;
  const double w3 = 2.0;
  const double m00 = rep.lgv_w1;
  const double m01 = rep.lgv_w1 * w3;
  const double m10 = w2;
  const double m11 = w2 * w3 + rep.lgv_w4;
  rep.lgv_determinant = m00 * m11 - m01 * m10;

  rep.all_cluster_positive = true;
  for (double v : s) {
    if (!(v > 0.0)) rep.all_cluster_positive = false;
  }
  rep.totally_positive_lgv = (m00 > 0.0 && m01 > 0.0 && m10 > 0.0 && m11 > 0.0 && rep.lgv_determinant > 0.0);

  for (int i = 1; i <= 8; ++i) {
    const double u1 = 0.5 * static_cast<double>(i);  // 0.5 .. 4.0
    const double u2 = rep.seed_x2;
    const double u3 = (1.0 + u2) / u1;
    const double u4 = (1.0 + u1 + u2) / (u1 * u2);
    const double u5 = (1.0 + u1) / u2;
    rep.x1_sweep.push_back(u1);
    rep.x4_sweep.push_back(u4);
    rep.product_sweep.push_back(u1 * u2 * u3 * u4 * u5);
  }
  return rep;
}

}  // namespace ploke::cluster_algebra_positivity
