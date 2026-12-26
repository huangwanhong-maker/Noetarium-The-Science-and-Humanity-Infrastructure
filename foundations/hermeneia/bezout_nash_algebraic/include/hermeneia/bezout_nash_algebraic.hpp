#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hermeneia::bezout_nash_algebraic {

// Debreu-Dierker Index Theorem & Algebraic Walrasian Multiplicity Bifurcation:
// Cubic excess demand Z(p) = -p^3 + a*p + b (Walrasian boundary behavior Z(+inf) = -inf, Z(-inf) = +inf).
// Exact Cardano/Bezout discriminant: Delta = 4*a^3 - 27*b^2:
//   - Delta > 0: 3 distinct real regular Walrasian equilibria (2 locally stable index +1, 1 unstable index -1).
//   - Delta < 0: 1 unique real regular Walrasian equilibrium (locally stable index +1).
//   - Delta == 0 (cusp catastrophe curve b_c = sqrt(4*a^3 / 27)): degenerate double root bifurcation!
// Exact Poincare-Hopf / Dierker Index Sum Theorem:
//   sum_{Z(p*)=0} sgn(-Z'(p*)) == +1 for EVERY regular economy (Delta != 0)!
struct WalrasianAlgebraicAudit {
  double linear_a = 3.0;
  double shift_b = 0.0;

  double discriminant_delta = 0.0;  // 4*a^3 - 27*b^2 = 108 at (3, 0)
  double cusp_critical_b = 0.0;     // sqrt(4*a^3/27) = 2.0 at a = 3
  int real_equilibria_count = 0;    // 3 when Delta > 0, 1 when Delta < 0
  int stable_count = 0;             // 2 when Delta > 0, 1 when Delta < 0
  int unstable_count = 0;           // 1 when Delta > 0, 0 when Delta < 0
  int dierker_index_sum = 0;        // ALWAYS +1 for regular economies!
  double max_root_residual = 0.0;
  std::vector<double> roots;
  bool index_theorem_certified = false;

  std::vector<double> p_sweep;
  std::vector<double> z_sweep;
};

inline double eval_Z(double p, double a, double b) noexcept {
  return -p * p * p + a * p + b;
}

inline double eval_Zp(double p, double a) noexcept {
  return -3.0 * p * p + a;
}

inline WalrasianAlgebraicAudit audit_walrasian_cubic(double linear_a = 3.0, double shift_b = 0.0) {
  WalrasianAlgebraicAudit rep{};
  rep.linear_a = std::clamp(linear_a, -3.0, 6.0);
  rep.shift_b = std::clamp(shift_b, -5.0, 5.0);
  const double a = rep.linear_a;
  const double b = rep.shift_b;

  rep.discriminant_delta = 4.0 * a * a * a - 27.0 * b * b;
  rep.cusp_critical_b = (a > 0.0) ? std::sqrt(4.0 * a * a * a / 27.0) : 0.0;

  constexpr double kPi = 3.14159265358979323846;
  if (rep.discriminant_delta > 1e-10 && a > 0.0) {
    // Exact trigonometric Vieta solution for 3 distinct real roots of p^3 - a*p - b = 0:
    const double r = 2.0 * std::sqrt(a / 3.0);
    const double cos_arg = std::clamp((3.0 * b / (2.0 * a)) * std::sqrt(3.0 / a), -1.0, 1.0);
    const double theta = std::acos(cos_arg);
    rep.roots = {
        r * std::cos((theta + 2.0 * kPi) / 3.0),
        r * std::cos((theta + 4.0 * kPi) / 3.0),
        r * std::cos(theta / 3.0),
    };
    std::sort(rep.roots.begin(), rep.roots.end());
  } else if (rep.discriminant_delta < -1e-10) {
    // Exact Cardano formula for unique real root of p^3 - a*p - b = 0:
    const double q2 = 0.5 * b;
    const double p3 = -a / 3.0;
    const double sq = std::sqrt(std::max(0.0, q2 * q2 + p3 * p3 * p3));
    const double root = std::cbrt(q2 + sq) + std::cbrt(q2 - sq);
    rep.roots = {root};
  } else {
    // On cusp degeneracy Delta == 0 (a >= 0): simple root + double root
    const double sgn = (b >= 0.0) ? 1.0 : -1.0;
    const double u = (a > 0.0) ? sgn * std::sqrt(a / 3.0) : 0.0;
    rep.roots = {-u, 2.0 * u};
    std::sort(rep.roots.begin(), rep.roots.end());
  }

  rep.real_equilibria_count = static_cast<int>(rep.roots.size());
  rep.stable_count = 0;
  rep.unstable_count = 0;
  rep.dierker_index_sum = 0;
  rep.max_root_residual = 0.0;
  for (double rt : rep.roots) {
    rep.max_root_residual = std::max(rep.max_root_residual, std::abs(eval_Z(rt, a, b)));
    const double dz = eval_Zp(rt, a);
    if (dz < -1e-10) {
      ++rep.stable_count;
      rep.dierker_index_sum += 1;
    } else if (dz > 1e-10) {
      ++rep.unstable_count;
      rep.dierker_index_sum -= 1;
    }
  }
  rep.index_theorem_certified =
      (rep.max_root_residual < 1e-12 &&
       ((std::abs(rep.discriminant_delta) <= 1e-10) || (rep.dierker_index_sum == 1 && (rep.real_equilibria_count % 2 == 1))));

  for (int i = 0; i <= 20; ++i) {
    const double pi = -2.5 + 0.25 * static_cast<double>(i);
    rep.p_sweep.push_back(pi);
    rep.z_sweep.push_back(eval_Z(pi, a, b));
  }
  return rep;
}

}  // namespace hermeneia::bezout_nash_algebraic
