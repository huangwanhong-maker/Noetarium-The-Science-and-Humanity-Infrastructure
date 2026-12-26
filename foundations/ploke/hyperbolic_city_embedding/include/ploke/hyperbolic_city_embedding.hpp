#pragma once

// ploke::hyperbolic_city_embedding — Exact Poincare-Disk / Hyperboloid H^2 Geometry,
// SU(1,1) Mobius Isometry Invariance, Gauss-Bonnet Negative-Curvature Triangle Area,
// and Hierarchical Urban Tree Embedding Distortion vs. Euclidean Crowding (arXiv:2604.04459).
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

namespace ploke::hyperbolic_city_embedding {

using Complex = std::complex<double>;

// Exact Poincare disk hyperbolic distance d_H(z1, z2) = acosh(1 + 2|z1-z2|^2 / ((1-|z1|^2)(1-|z2|^2)))
[[nodiscard]] inline double poincare_distance(Complex z1, Complex z2) {
  const double n1 = std::norm(z1);
  const double n2 = std::norm(z2);
  const double d2 = std::norm(z1 - z2);
  const double arg = 1.0 + (2.0 * d2) / ((1.0 - n1) * (1.0 - n2));
  return std::acosh(std::max(1.0, arg));
}

// Exact Polar-Hyperboloid law of cosines: cosh d = cosh r1 cosh r2 - sinh r1 sinh r2 cos(dtheta)
[[nodiscard]] inline double polar_hyperbolic_distance(double r1, double th1, double r2, double th2) {
  const double arg = std::cosh(r1) * std::cosh(r2) -
                     std::sinh(r1) * std::sinh(r2) * std::cos(th1 - th2);
  return std::acosh(std::max(1.0, arg));
}

// Exact SU(1,1) disk automorphism M(z) = e^{i phi} (z - a) / (1 - conj(a) * z) for |a| < 1
[[nodiscard]] inline Complex mobius_isometry(Complex z, Complex a, double phi) {
  const Complex rot = std::polar(1.0, phi);
  return rot * (z - a) / (Complex(1.0, 0.0) - std::conj(a) * z);
}

struct HyperbolicGeometryReport {
  double polar_vs_poincare_err = 0.0;      // Exact match between hyperboloid & Poincare formulas
  double mobius_isometry_err = 0.0;        // |d_H(Mz1, Mz2) - d_H(z1, z2)| == 0
  double triangle_angle_sum = 0.0;         // alpha + beta + gamma < pi in H^2
  double gauss_bonnet_area = 0.0;          // Exact area = pi - (alpha + beta + gamma) > 0
  double tree_embedding_distortion_h2 = 0.0;  // Low distortion on 7-node binary urban hierarchy in H^2
  double tree_embedding_distortion_e2 = 0.0;  // Higher crowding distortion in flat Euclidean R^2
  double distortion_improvement_ratio = 0.0;  // dist_E2 / dist_H2 > 1
  bool hyperbolic_hierarchy_certified = false;
  std::vector<double> radius_sweep;
  std::vector<double> h2_distortion_sweep;
};

[[nodiscard]] inline HyperbolicGeometryReport audit_hyperbolic_urban_geometry(
    double shell_step_r = 2.4,
    double mobius_shift = 0.35) {
  HyperbolicGeometryReport rep;
  const double pi = 3.14159265358979323846;

  // 1. Verify Polar Hyperboloid == Poincare Disk distance & SU(1,1) Mobius isometry invariance
  const double r1 = 1.2, th1 = 0.3;
  const double r2 = 1.8, th2 = 1.9;
  const Complex z1 = std::polar(std::tanh(0.5 * r1), th1);
  const Complex z2 = std::polar(std::tanh(0.5 * r2), th2);
  const double d_pol = polar_hyperbolic_distance(r1, th1, r2, th2);
  const double d_poi = poincare_distance(z1, z2);
  rep.polar_vs_poincare_err = std::abs(d_pol - d_poi);

  const Complex a(mobius_shift, 0.20);
  const Complex mz1 = mobius_isometry(z1, a, 0.7);
  const Complex mz2 = mobius_isometry(z2, a, 0.7);
  rep.mobius_isometry_err = std::abs(poincare_distance(mz1, mz2) - d_poi);

  // 2. Equilateral hyperbolic geodesic triangle of side length s = 1.5:
  // By hyperbolic law of cosines: cos(A) = (cosh^2(s) - cosh(s)) / sinh^2(s) = cosh(s) / (cosh(s) + 1)
  const double side = 1.5;
  const double cos_A = std::cosh(side) / (std::cosh(side) + 1.0);
  const double angle_A = std::acos(std::clamp(cos_A, -1.0, 1.0));
  rep.triangle_angle_sum = 3.0 * angle_A;
  rep.gauss_bonnet_area = pi - rep.triangle_angle_sum;

  // 3. 7-node complete binary urban hierarchy tree (Capital=0; Regional Hubs=1,2; Districts=3,4,5,6)
  // Exact unweighted tree shortest-path distances D_tree(i,j):
  const double D_tree[7][7] = {
      {0, 1, 1, 2, 2, 2, 2},
      {1, 0, 2, 1, 1, 3, 3},
      {1, 2, 0, 3, 3, 1, 1},
      {2, 1, 3, 0, 2, 4, 4},
      {2, 1, 3, 2, 0, 4, 4},
      {2, 3, 1, 4, 4, 0, 2},
      {2, 3, 1, 4, 4, 2, 0},
  };
  const int depth[7] = {0, 1, 1, 2, 2, 2, 2};

  // Exact Sarkar hyperbolic cone angle: sin(alpha) = 1 / (2 cosh(step_r)) makes sibling H^2
  // distance equal 2*step_r identically so tree distortion approaches 1.0 as step_r grows!
  auto compute_h2_distortion = [&](double step_r) {
    const double alpha = std::asin(std::clamp(1.0 / (2.0 * std::cosh(step_r)), 0.0, 0.99));
    const double th_h[7] = {0.0, 0.0, pi, alpha, -alpha, pi + alpha, pi - alpha};
    double max_ratio = 0.0;
    double min_ratio = 1e300;
    for (int i = 0; i < 7; ++i) {
      for (int j = i + 1; j < 7; ++j) {
        const double dh = polar_hyperbolic_distance(depth[i] * step_r, th_h[i], depth[j] * step_r, th_h[j]);
        const double ratio = dh / D_tree[i][j];
        max_ratio = std::max(max_ratio, ratio);
        min_ratio = std::min(min_ratio, ratio);
      }
    }
    return max_ratio / min_ratio;
  };

  // Comparable radial Euclidean embedding (standard balanced angular layout in flat R^2):
  auto compute_e2_distortion = [&]() {
    const double th_e[7] = {0.0, 0.0, pi, pi / 3.0, -pi / 3.0, 2.0 * pi / 3.0, -2.0 * pi / 3.0};
    double max_ratio = 0.0;
    double min_ratio = 1e300;
    for (int i = 0; i < 7; ++i) {
      for (int j = i + 1; j < 7; ++j) {
        const double xi = depth[i] * std::cos(th_e[i]), yi = depth[i] * std::sin(th_e[i]);
        const double xj = depth[j] * std::cos(th_e[j]), yj = depth[j] * std::sin(th_e[j]);
        const double de = std::hypot(xi - xj, yi - yj);
        const double ratio = de / D_tree[i][j];
        max_ratio = std::max(max_ratio, ratio);
        min_ratio = std::min(min_ratio, ratio);
      }
    }
    return max_ratio / min_ratio;
  };

  rep.tree_embedding_distortion_h2 = compute_h2_distortion(shell_step_r);
  rep.tree_embedding_distortion_e2 = compute_e2_distortion();
  rep.distortion_improvement_ratio = rep.tree_embedding_distortion_e2 / rep.tree_embedding_distortion_h2;

  for (int i = 0; i <= 8; ++i) {
    const double sr = 0.6 + 0.45 * static_cast<double>(i);
    rep.radius_sweep.push_back(sr);
    rep.h2_distortion_sweep.push_back(compute_h2_distortion(sr));
  }

  rep.hyperbolic_hierarchy_certified = (rep.polar_vs_poincare_err < 1e-13 &&
                                        rep.mobius_isometry_err < 1e-13 &&
                                        rep.gauss_bonnet_area > 0.2 &&
                                        rep.tree_embedding_distortion_h2 < rep.tree_embedding_distortion_e2);
  return rep;
}

}  // namespace ploke::hyperbolic_city_embedding
