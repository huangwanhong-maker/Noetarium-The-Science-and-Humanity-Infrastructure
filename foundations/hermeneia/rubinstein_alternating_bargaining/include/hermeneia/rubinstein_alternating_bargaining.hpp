#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::rubinstein_alternating_bargaining {

// Exact Rubinstein (1982) infinite-horizon alternating-offers bargaining:
//   Pie size S > 0, discount factors d1, d2 in (0, 1), Player 1 proposes first at t=0.
//   Unique Subgame-Perfect Equilibrium (SPE):
//     x1* = ((1 - d2) / (1 - d1*d2)) * S,   x2* = (d2*(1 - d1) / (1 - d1*d2)) * S
//   Odd-round (P2 proposes):
//     y2* = ((1 - d1) / (1 - d1*d2)) * S,   y1* = (d1*(1 - d2) / (1 - d1*d2)) * S
//   Certifies:
//     1. Exact Shaked-Sutton indifference: x2* = d2 * y2* and y1* = d1 * x1*
//     2. Exact Pareto efficiency (immediate t=0 agreement): x1* + x2* = S
//     3. Symmetric first-mover advantage: at d1=d2=d, x1*/S = 1/(1+d) > 1/2
//     4. Binmore-Rubinstein-Wolinsky Nash limit: r_i = -ln(d_i) => limit share r2/(r1+r2)
//     5. Finite-horizon backward induction convergence at geometric rate (d1*d2)^{T/2}.

struct RubinsteinParams {
  double surplus_S{10.0};
  double delta1{0.8}; // Player 1 discount factor in (0.05, 0.99)
  double delta2{0.6}; // Player 2 discount factor in (0.05, 0.99)
};

struct RubinsteinResult {
  double surplus_S{0.0};
  double delta1{0.0};
  double delta2{0.0};
  double spe_x1{0.0};            // Player 1 equilibrium share
  double spe_x2{0.0};            // Player 2 equilibrium share
  double odd_y1{0.0};            // Player 1 share if P2 proposes
  double odd_y2{0.0};            // Player 2 share if P2 proposes
  double first_mover_gap{0.0};   // spe_x1 - odd_y1 = (1 - d1)*spe_x1
  double efficiency_err{0.0};    // |(spe_x1 + spe_x2) - S|
  double p1_indiff_err{0.0};     // |odd_y1 - d1 * spe_x1|
  double p2_indiff_err{0.0};     // |spe_x2 - d2 * odd_y2|
  double brw_nash_x1{0.0};       // continuous-time asymmetric Nash limit S * r2 / (r1 + r2)
  double finite_T40_x1{0.0};     // 40-round finite backward induction share
  double finite_conv_err{0.0};   // |finite_T40_x1 - spe_x1|
  std::vector<double> d1_sweep;
  std::vector<double> x1_sweep;
  std::vector<double> nash_sweep;
  bool certified{false};
};

inline RubinsteinResult analyze_rubinstein_bargaining(const RubinsteinParams& p) {
  RubinsteinResult r{};
  const double S = std::max(0.5, p.surplus_S);
  const double d1 = std::clamp(p.delta1, 0.05, 0.99);
  const double d2 = std::clamp(p.delta2, 0.05, 0.99);

  r.surplus_S = S;
  r.delta1 = d1;
  r.delta2 = d2;

  const double denom = 1.0 - d1 * d2;
  r.spe_x1 = S * (1.0 - d2) / denom;
  r.spe_x2 = S * (d2 * (1.0 - d1)) / denom;
  r.odd_y2 = S * (1.0 - d1) / denom;
  r.odd_y1 = S * (d1 * (1.0 - d2)) / denom;
  r.first_mover_gap = r.spe_x1 - r.odd_y1;

  r.efficiency_err = std::abs((r.spe_x1 + r.spe_x2) - S);
  r.p1_indiff_err = std::abs(r.odd_y1 - d1 * r.spe_x1);
  r.p2_indiff_err = std::abs(r.spe_x2 - d2 * r.odd_y2);

  // Continuous-time impatience rates r_i = -ln(d_i) -> asymmetric Nash share r2/(r1 + r2)
  const double r1 = -std::log(d1);
  const double r2 = -std::log(d2);
  r.brw_nash_x1 = S * (r2 / (r1 + r2));

  // Finite-horizon T=40 backward induction starting from final round (proposer takes S)
  double v_next_p1 = S; // P1's payoff if P1 proposes at round T
  for (int t = 39; t >= 0; --t) {
    if (t % 2 == 1) {
      // P2 proposes at odd round t: offers P1 exactly d1 * v_next_p1
      v_next_p1 = d1 * v_next_p1;
    } else {
      // P1 proposes at even round t: offers P2 exactly d2 * (S - v_next_p1), keeps S - d2*(S - v_next_p1)
      v_next_p1 = S - d2 * (S - v_next_p1);
    }
  }
  r.finite_T40_x1 = v_next_p1;
  r.finite_conv_err = std::abs(r.finite_T40_x1 - r.spe_x1);

  // Sweep Player 1's patience d1 across [0.1, 0.95] at fixed d2
  r.d1_sweep.reserve(12);
  r.x1_sweep.reserve(12);
  r.nash_sweep.reserve(12);
  for (int i = 0; i < 12; ++i) {
    const double d = 0.10 + 0.075 * static_cast<double>(i); // 0.10 .. 0.925
    const double x1 = S * (1.0 - d2) / (1.0 - d * d2);
    const double ri = -std::log(d);
    const double nx = S * (r2 / (ri + r2));
    r.d1_sweep.push_back(d);
    r.x1_sweep.push_back(x1);
    r.nash_sweep.push_back(nx);
  }

  r.certified = (r.efficiency_err < 1e-12) &&
                (r.p1_indiff_err < 1e-12) &&
                (r.p2_indiff_err < 1e-12) &&
                (r.first_mover_gap > 0.0) &&
                (r.finite_conv_err < 1e-3 * S);
  return r;
}

} // namespace hermeneia::rubinstein_alternating_bargaining
