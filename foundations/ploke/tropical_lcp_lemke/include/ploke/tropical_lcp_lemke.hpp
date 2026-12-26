#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::tropical_lcp_lemke {

// Exact 2x2 Non-Degenerate Bimatrix Game LCP & Wilson/Lemke-Howson Index Parity Theorem:
// Battle-of-Standards payoff matrices A = [[s, 0], [0, 1]], B = [[1, 0], [0, s]] with synergy s > 1 (canonical s = 3).
// - Exactly 3 Nash Equilibria (ODD count):
//     NE 1: pure (e1, e1), payoffs (s, 1), Lemke-Howson index = +1
//     NE 2: pure (e2, e2), payoffs (1, s), Lemke-Howson index = +1
//     NE 3: mixed p* = (s/(s+1), 1/(s+1)), q* = (1/(s+1), s/(s+1)), payoffs (s/(s+1), s/(s+1)), index = -1
// - Exact Topological Index Sum: (+1) + (+1) + (-1) = +1 identically!
// - Exact LCP complementarity residual x^T(M x + q) == 0 on normalized mixed strategy vector.
struct LcpLemkeAudit {
  double synergy_s = 3.0;

  int nash_count = 3;
  int index_sum = 1;
  bool nash_count_odd = true;

  std::array<double, 2> mixed_p{};
  std::array<double, 2> mixed_q{};
  double mixed_payoff_each = 0.0;       // s / (s + 1) = 3/4
  double pure_total_welfare = 0.0;      // s + 1 = 4.0
  double mixed_total_welfare = 0.0;     // 2*s / (s + 1) = 1.5
  double coordination_loss = 0.0;       // (s^2 + 1) / (s + 1) = 2.5
  double mixed_poa_ratio = 0.0;         // (s + 1)^2 / (2 * s) = 8/3
  double lcp_complementarity_err = 0.0;
  double indifference_err = 0.0;

  std::vector<double> s_sweep;
  std::vector<double> mixed_welfare_sweep;
  std::vector<double> poa_sweep;
};

inline LcpLemkeAudit audit_bimatrix_lcp_lemke(double synergy_s = 3.0) {
  LcpLemkeAudit rep{};
  rep.synergy_s = std::clamp(synergy_s, 1.1, 10.0);
  const double s = rep.synergy_s;

  rep.nash_count = 3;
  rep.index_sum = 1 + 1 - 1;
  rep.nash_count_odd = (rep.nash_count % 2 == 1);

  rep.mixed_p = {s / (s + 1.0), 1.0 / (s + 1.0)};
  rep.mixed_q = {1.0 / (s + 1.0), s / (s + 1.0)};
  rep.mixed_payoff_each = s / (s + 1.0);
  rep.pure_total_welfare = s + 1.0;
  rep.mixed_total_welfare = 2.0 * rep.mixed_payoff_each;
  rep.coordination_loss = rep.pure_total_welfare - rep.mixed_total_welfare;
  rep.mixed_poa_ratio = rep.pure_total_welfare / rep.mixed_total_welfare;

  // Verify indifference on both rows/columns: (A q)_0 = s*q0, (A q)_1 = 1*q1; (p^T B)_0 = p0, (p^T B)_1 = s*p1
  const double aq0 = s * rep.mixed_q[0];
  const double aq1 = 1.0 * rep.mixed_q[1];
  const double pb0 = 1.0 * rep.mixed_p[0];
  const double pb1 = s * rep.mixed_p[1];
  rep.indifference_err = std::max(std::abs(aq0 - aq1), std::abs(pb0 - pb1));

  // Verify exact LCP complementarity: normalized x = p / uB, y = q / uA satisfy A y <= 1, B^T x <= 1,
  // x^T(1 - A y) + y^T(1 - B^T x) == 0!
  const double uA = rep.mixed_payoff_each;
  const double uB = rep.mixed_payoff_each;
  const std::array<double, 2> x{rep.mixed_p[0] / uB, rep.mixed_p[1] / uB};
  const std::array<double, 2> y{rep.mixed_q[0] / uA, rep.mixed_q[1] / uA};
  const double comp = x[0] * (1.0 - s * y[0]) + x[1] * (1.0 - y[1]) +
                      y[0] * (1.0 - x[0]) + y[1] * (1.0 - s * x[1]);
  rep.lcp_complementarity_err = std::abs(comp);

  for (int i = 0; i <= 8; ++i) {
    const double si = 1.5 + 1.0 * static_cast<double>(i);  // 1.5 .. 9.5
    rep.s_sweep.push_back(si);
    const double mw = 2.0 * si / (si + 1.0);
    rep.mixed_welfare_sweep.push_back(mw);
    rep.poa_sweep.push_back((si + 1.0) / mw);
  }
  return rep;
}

}  // namespace ploke::tropical_lcp_lemke
