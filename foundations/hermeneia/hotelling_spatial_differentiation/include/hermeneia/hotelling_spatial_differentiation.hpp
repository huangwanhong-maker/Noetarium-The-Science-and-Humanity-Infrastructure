#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::hotelling_spatial_differentiation {

// Exact d'Aspremont-Gabszewicz-Thisse (1979) Quadratic-Transport Hotelling Linear City [0, 1]:
//   Two firms located symmetrically at x1 = a, x2 = 1 - a (0 <= a < 0.5), marginal cost c >= 0,
//   quadratic transport cost t * (x - x_i)^2 (t > 0):
//     - Stage-2 Price Nash Equilibrium: p*(a) = c + t*(1 - 2*a),  pi*(a) = (t/2)*(1 - 2*a)
//     - Stage-1 Strategic Location Derivative (from exact asymmetric pi1(a,b) = (t/18)*(1-a-b)*(3+a-b)^2):
//         d(pi1)/da |_{b=a} = -(t/6)*(1 + 4*a) < 0  STRICTLY EVERYWHERE on [0, 0.5)!
//       => Unique SPE is MAXIMAL DIFFERENTIATION: a* = 0 (x1=0, x2=1), p* = c + t, pi* = t/2!
//     - Exact Social Consumer Transport Cost:
//         T(a) = t/48 + t*(a - 1/4)^2
//       => Unique Social Optimum: a_soc = 1/4 (x1=1/4, x2=3/4), T_min = t/48!
//       => Equilibrium Excess Transport Cost: T_eq = T(0) = t/12 == EXACT 4.0x * T_min!

struct HotellingParams {
  double transport_t{12.0};    // quadratic transport cost coefficient t > 0
  double marginal_cost_c{2.0}; // firm marginal production cost c >= 0
  double active_loc_a{0.0};    // active symmetric inward shift a in [0, 0.45] (0 = SPE, 0.25 = SocOpt)
};

struct HotellingResult {
  double transport_t{0.0};
  double marginal_cost_c{0.0};
  double active_loc_a{0.0};
  double active_price{0.0};           // c + t*(1 - 2*a)
  double active_profit{0.0};          // (t/2)*(1 - 2*a)
  double active_transport_cost{0.0};  // t/48 + t*(a - 1/4)^2
  double spe_location_a{0.0};         // 0.0 (maximal differentiation!)
  double spe_price{0.0};              // c + t
  double spe_profit{0.0};             // t / 2
  double spe_transport_cost{0.0};     // t / 12
  double social_opt_a{0.25};          // 1 / 4
  double social_min_transport{0.0};   // t / 48
  double transport_poa_ratio{0.0};    // T(0) / T(1/4) == EXACT 4.0!
  double strategic_loc_deriv{0.0};    // d(pi1)/da |_{b=a} = -(t/6)*(1 + 4*a) < 0
  double transport_quad_err{0.0};     // |T(a) - (t/12)*(1 - 6*a + 12*a^2)|
  bool maximal_diff_certified{false};
  std::vector<double> a_sweep;
  std::vector<double> profit_sweep;
  std::vector<double> transport_sweep;
  bool certified{false};
};

inline HotellingResult analyze_hotelling_spatial(const HotellingParams& p) {
  HotellingResult r{};
  const double t = std::clamp(p.transport_t, 1.0, 48.0);
  const double c = std::clamp(p.marginal_cost_c, 0.0, 20.0);
  const double a = std::clamp(p.active_loc_a, 0.0, 0.45);

  r.transport_t = t;
  r.marginal_cost_c = c;
  r.active_loc_a = a;

  r.active_price = c + t * (1.0 - 2.0 * a);
  r.active_profit = 0.5 * t * (1.0 - 2.0 * a);
  r.active_transport_cost = (t / 48.0) + t * (a - 0.25) * (a - 0.25);

  r.spe_location_a = 0.0;
  r.spe_price = c + t;
  r.spe_profit = 0.5 * t;
  r.spe_transport_cost = t / 12.0;

  r.social_opt_a = 0.25;
  r.social_min_transport = t / 48.0;
  r.transport_poa_ratio = r.spe_transport_cost / r.social_min_transport;

  r.strategic_loc_deriv = -(t / 6.0) * (1.0 + 4.0 * a);
  const double expanded_T = (t / 12.0) * (1.0 - 6.0 * a + 12.0 * a * a);
  r.transport_quad_err = std::abs(r.active_transport_cost - expanded_T);

  // Verify numerical finite-difference of asymmetric Stage-2 profit pi1(a, b) = (t/18)*(1-a-b)*(3+a-b)^2
  auto pi1_asym = [&](double x1, double b2) {
    return (t / 18.0) * (1.0 - x1 - b2) * (3.0 + x1 - b2) * (3.0 + x1 - b2);
  };
  const double eps = 1e-6;
  const double fd = (pi1_asym(a + eps, a) - pi1_asym(a - eps, a)) / (2.0 * eps);
  const bool fd_ok = std::abs(fd - r.strategic_loc_deriv) < 1e-6 * t;
  r.maximal_diff_certified = fd_ok && (r.strategic_loc_deriv < 0.0);

  // 10-point inward-shift sweep across a in [0.0, 0.45]
  r.a_sweep.reserve(10);
  r.profit_sweep.reserve(10);
  r.transport_sweep.reserve(10);
  for (int i = 0; i < 10; ++i) {
    const double ai = 0.05 * static_cast<double>(i);
    r.a_sweep.push_back(ai);
    r.profit_sweep.push_back(0.5 * t * (1.0 - 2.0 * ai));
    r.transport_sweep.push_back((t / 48.0) + t * (ai - 0.25) * (ai - 0.25));
  }

  r.certified = r.maximal_diff_certified &&
                (r.transport_quad_err < 1e-12) &&
                (std::abs(r.transport_poa_ratio - 4.0) < 1e-12) &&
                (r.active_transport_cost >= r.social_min_transport - 1e-12);
  return r;
}

} // namespace hermeneia::hotelling_spatial_differentiation
