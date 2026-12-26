#pragma once

// klimax::fluctuation_dissipation_onsager — Onsager-Casimir Linear Irreversible
// Thermodynamics: Exact Reciprocity (L_12 = L_21), Sylvester Second-Law Positivity,
// Prigogine Minimum Entropy Production Theorem, and Non-Reciprocal Casimir Hall Curl.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::fluctuation_dissipation_onsager {

struct OnsagerPrigogineReport {
  double l11 = 4.0;
  double l22 = 3.0;
  double l12 = 1.5;
  double casimir_antisym_b = 0.8;
  double fixed_force_x1 = 2.0;
  double sylvester_det = 0.0;           // L11*L22 - L12^2 > 0
  double prigogine_x2_star = 0.0;       // Exact stationary force -(L12/L22)*X1 making J2 == 0
  double prigogine_j2_at_star = 0.0;    // Exact 0
  double prigogine_sigma_min = 0.0;     // Exact (det L / L22) * X1^2
  double off_eq_sigma = 0.0;            // sigma at X2 = 0 (strictly > sigma_min whenever L12 != 0)
  double prigogine_excess_err = 0.0;    // |sigma(X1, X2) - (sigma_min + L22*(X2 - X2*)^2)| == 0
  double casimir_dissipation_err = 0.0; // |X^T (L_sym + B_anti) X - X^T L_sym X| == 0 (Hall is lossless!)
  double casimir_cross_flux_shift = 0.0;// Non-reciprocal antisymmetric cross-flux b*X2
  bool onsager_prigogine_certified = false;
  std::vector<double> x2_sweep;
  std::vector<double> sigma_sweep;
};

[[nodiscard]] inline OnsagerPrigogineReport audit_onsager_prigogine(
    double l11 = 4.0,
    double l22 = 3.0,
    double l12 = 1.5,
    double casimir_b = 0.8,
    double x1 = 2.0) {
  OnsagerPrigogineReport rep;
  rep.l11 = l11;
  rep.l22 = l22;
  rep.l12 = l12;
  rep.casimir_antisym_b = casimir_b;
  rep.fixed_force_x1 = x1;

  rep.sylvester_det = l11 * l22 - l12 * l12;
  rep.prigogine_x2_star = -(l12 / l22) * x1;
  rep.prigogine_j2_at_star = l12 * x1 + l22 * rep.prigogine_x2_star;

  auto sigma_sym = [&](double fx1, double fx2) {
    return l11 * fx1 * fx1 + 2.0 * l12 * fx1 * fx2 + l22 * fx2 * fx2;
  };

  rep.prigogine_sigma_min = sigma_sym(x1, rep.prigogine_x2_star);
  rep.off_eq_sigma = sigma_sym(x1, 0.0);

  // Check exact completing-the-square identity at probe x2 = 1.0:
  const double probe_x2 = 1.0;
  const double lhs = sigma_sym(x1, probe_x2);
  const double rhs = rep.prigogine_sigma_min + l22 * (probe_x2 - rep.prigogine_x2_star) * (probe_x2 - rep.prigogine_x2_star);
  rep.prigogine_excess_err = std::abs(lhs - rhs);

  // Casimir antisymmetric matrix B = [[0, b], [-b, 0]]: J_tot = (L + B) X
  // Dissipation X^T (L + B) X == X^T L X identically (non-reciprocal Hall circulation is work-free!)
  const double j1_tot = l11 * x1 + (l12 + casimir_b) * probe_x2;
  const double j2_tot = (l12 - casimir_b) * x1 + l22 * probe_x2;
  const double sigma_casimir = x1 * j1_tot + probe_x2 * j2_tot;
  rep.casimir_dissipation_err = std::abs(sigma_casimir - lhs);
  rep.casimir_cross_flux_shift = casimir_b * probe_x2;

  for (int i = 0; i <= 10; ++i) {
    const double x2 = -2.5 + 0.45 * static_cast<double>(i);
    rep.x2_sweep.push_back(x2);
    rep.sigma_sweep.push_back(sigma_sym(x1, x2));
  }

  rep.onsager_prigogine_certified = (l11 > 0.0 && l22 > 0.0 && rep.sylvester_det > 0.0 &&
                                     std::abs(rep.prigogine_j2_at_star) < 1e-14 &&
                                     rep.prigogine_excess_err < 1e-13 &&
                                     rep.casimir_dissipation_err < 1e-13 &&
                                     rep.off_eq_sigma > rep.prigogine_sigma_min);
  return rep;
}

}  // namespace klimax::fluctuation_dissipation_onsager
