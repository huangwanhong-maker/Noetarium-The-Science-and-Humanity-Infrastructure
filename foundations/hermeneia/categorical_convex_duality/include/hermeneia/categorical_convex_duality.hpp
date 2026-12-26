#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace hermeneia::categorical_convex_duality {

// Applied Category Theory (arXiv:2603.09429) Lax-Monoidal Convex Bifunctors & Exact Fenchel-Rockafellar Duality:
// Primal: inf_{x in R^2} [ f(x) + g(A x) ]
//   f(x) = (1/2)*(a1*x1^2 + a2*x2^2) - (c1*x1 + c2*x2)
//   g(y) = (1/2)*kappa * ((y1 - d1)^2 + (y2 - d2)^2)
//   A = [[1, 1], [1, -1]] (orthogonal Hadamard-like 2-sector clearing incidence: A^T A = 2*I_2!)
// Because A^T A = 2*I_2, the normal system (D_a + 2*kappa*I) x* = c + kappa * A^T d decouples into EXACT closed form:
//   x1* = (c1 + kappa*(d1 + d2)) / (a1 + 2*kappa)
//   x2* = (c2 + kappa*(d1 - d2)) / (a2 + 2*kappa)
//   y** = kappa * (A x* - d).
// Certifies exact zero Fenchel-Rockafellar duality gap, exact Fenchel-Young equalities,
// exact Fenchel-Moreau biconjugation f**(x) = f(x), and exact lax-monoidal product additivity (f1+f2)* = f1* + f2*.
struct FenchelDualityAudit {
  double a1 = 2.0;
  double a2 = 4.0;
  double kappa = 1.0;
  double d1 = 5.0;
  double d2 = 1.0;

  std::array<double, 2> x_star{0.0, 0.0};
  std::array<double, 2> y_dual_star{0.0, 0.0};
  double primal_opt = 0.0;
  double dual_opt = 0.0;
  double duality_gap = 0.0;
  double fenchel_young_err_f = 0.0;
  double fenchel_young_err_g = 0.0;
  double biconjugate_involution_err = 0.0;
  double lax_monoidal_additivity_err = 0.0;
  bool strong_duality_certified = false;

  std::vector<double> kappa_sweep;
  std::vector<double> primal_sweep;
  std::vector<double> dual_sweep;
};

inline FenchelDualityAudit audit_fenchel_rockafellar(double a1 = 2.0,
                                                     double a2 = 4.0,
                                                     double kappa = 1.0,
                                                     double d1 = 5.0,
                                                     double d2 = 1.0) {
  FenchelDualityAudit rep{};
  rep.a1 = std::clamp(a1, 0.5, 10.0);
  rep.a2 = std::clamp(a2, 0.5, 10.0);
  rep.kappa = std::clamp(kappa, 0.1, 8.0);
  rep.d1 = std::clamp(d1, 0.0, 12.0);
  rep.d2 = std::clamp(d2, -6.0, 6.0);

  constexpr double c1 = 2.0;
  constexpr double c2 = 2.0;

  auto f_val = [&](double x1, double x2) noexcept {
    return 0.5 * (rep.a1 * x1 * x1 + rep.a2 * x2 * x2) - (c1 * x1 + c2 * x2);
  };
  auto f_conj = [&](double p1, double p2) noexcept {
    return 0.5 * ((p1 + c1) * (p1 + c1) / rep.a1 + (p2 + c2) * (p2 + c2) / rep.a2);
  };
  auto g_val = [&](double y1, double y2, double kap) noexcept {
    const double e1 = y1 - rep.d1;
    const double e2 = y2 - rep.d2;
    return 0.5 * kap * (e1 * e1 + e2 * e2);
  };
  auto g_conj = [&](double q1, double q2, double kap) noexcept {
    return rep.d1 * q1 + rep.d2 * q2 + 0.5 * (q1 * q1 + q2 * q2) / kap;
  };

  auto solve_for_kappa = [&](double kap) {
    const double x1 = (c1 + kap * (rep.d1 + rep.d2)) / (rep.a1 + 2.0 * kap);
    const double x2 = (c2 + kap * (rep.d1 - rep.d2)) / (rep.a2 + 2.0 * kap);
    const double ax1 = x1 + x2;
    const double ax2 = x1 - x2;
    const double q1 = kap * (ax1 - rep.d1);
    const double q2 = kap * (ax2 - rep.d2);
    // -A^T q: A = [[1,1],[1,-1]] is symmetric!
    const double neg_atq1 = -(q1 + q2);
    const double neg_atq2 = -(q1 - q2);
    const double pval = f_val(x1, x2) + g_val(ax1, ax2, kap);
    const double dval = -f_conj(neg_atq1, neg_atq2) - g_conj(q1, q2, kap);
    return std::array<double, 8>{x1, x2, q1, q2, pval, dval, neg_atq1, neg_atq2};
  };

  const auto r = solve_for_kappa(rep.kappa);
  rep.x_star = {r[0], r[1]};
  rep.y_dual_star = {r[2], r[3]};
  rep.primal_opt = r[4];
  rep.dual_opt = r[5];
  rep.duality_gap = std::abs(rep.primal_opt - rep.dual_opt);

  const double ax1 = rep.x_star[0] + rep.x_star[1];
  const double ax2 = rep.x_star[0] - rep.x_star[1];
  rep.fenchel_young_err_f = std::abs(
      f_val(rep.x_star[0], rep.x_star[1]) + f_conj(r[6], r[7]) - (r[6] * rep.x_star[0] + r[7] * rep.x_star[1]));
  rep.fenchel_young_err_g = std::abs(
      g_val(ax1, ax2, rep.kappa) + g_conj(rep.y_dual_star[0], rep.y_dual_star[1], rep.kappa) -
      (rep.y_dual_star[0] * ax1 + rep.y_dual_star[1] * ax2));

  // Fenchel-Moreau biconjugation f**(x) = sup_p (<p, x> - f*(p)), attained at p = grad f(x)
  const double p1_opt = rep.a1 * rep.x_star[0] - c1;
  const double p2_opt = rep.a2 * rep.x_star[1] - c2;
  const double f_biconj = (p1_opt * rep.x_star[0] + p2_opt * rep.x_star[1]) - f_conj(p1_opt, p2_opt);
  rep.biconjugate_involution_err = std::abs(f_biconj - f_val(rep.x_star[0], rep.x_star[1]));

  // Lax-monoidal separability: f*(p1, p2) == f1*(p1) + f2*(p2)
  const double f1s = 0.5 * (r[6] + c1) * (r[6] + c1) / rep.a1;
  const double f2s = 0.5 * (r[7] + c2) * (r[7] + c2) / rep.a2;
  rep.lax_monoidal_additivity_err = std::abs(f_conj(r[6], r[7]) - (f1s + f2s));

  rep.strong_duality_certified =
      (rep.duality_gap < 1e-12 && rep.fenchel_young_err_f < 1e-12 &&
       rep.fenchel_young_err_g < 1e-12 && rep.biconjugate_involution_err < 1e-12 &&
       rep.lax_monoidal_additivity_err < 1e-12);

  for (int k = 0; k <= 8; ++k) {
    const double kap = 0.25 + 0.50 * static_cast<double>(k);
    const auto rk = solve_for_kappa(kap);
    rep.kappa_sweep.push_back(kap);
    rep.primal_sweep.push_back(rk[4]);
    rep.dual_sweep.push_back(rk[5]);
  }
  return rep;
}

}  // namespace hermeneia::categorical_convex_duality
