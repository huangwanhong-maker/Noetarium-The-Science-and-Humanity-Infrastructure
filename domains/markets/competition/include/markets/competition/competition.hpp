// Antitrust market competition, market definition, and oligopoly equilibrium:
//   - Herfindahl-Hirschman Index (HHI) & exact merger identity Delta HHI == 2 * s_1 * s_2
//   - Elzinga & Hogarty (1973) geographic market definition (LIFO / LOFI import/export flow bounds)
//   - Hypothetical Monopolist SSNIP Critical Loss & Farrell-Shapiro (2010) Upward Pricing Pressure (UPP)
//   - Symmetric n-firm Cournot oligopoly exact Nash equilibrium (price, quantity, Lerner index, CS)
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact industrial-organization algebraic identities): (s1 + s2)^2 - s1^2 - s2^2 == 2 s1 s2,
//     Cournot Nash equilibrium q* = (a - c) / ((n + 1) b) approaching competitive p = c as n -> inf,
//     Critical Loss CL = s / (s + m), and UPP_1 = D_12 (p_2 - c_2) - e_1 c_1.

#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace markets::competition {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("markets::competition: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. HHI Concentration & Exact Merger Delta-HHI
// ============================================================================================

// HHI on [0, 10000] scale from market shares in [0, 1] summing to 1 (within tolerance).
inline double hhi_10000(const std::vector<double>& shares) {
  detail::require(!shares.empty(), "non-empty market shares required");
  double sum = 0.0, hhi = 0.0;
  for (double s : shares) {
    detail::require(s >= 0.0 && s <= 1.0, "each market share must lie in [0, 1]");
    sum += s;
    hhi += (100.0 * s) * (100.0 * s);
  }
  detail::require(std::abs(sum - 1.0) < 1e-6, "market shares must sum to 1");
  return hhi;
}

// Exact merger HHI increase on 10,000 scale: Delta HHI = 20000 * s1 * s2.
inline double merger_delta_hhi_10000(double share1, double share2) {
  detail::require(share1 >= 0.0 && share2 >= 0.0 && share1 + share2 <= 1.0 + 1e-9,
                  "valid merging shares required");
  return 20000.0 * share1 * share2;
}

// ============================================================================================
// 2. Elzinga-Hogarty (1973) Geographic Market Definition & Hypothetical Monopolist UPP / SSNIP
// ============================================================================================

struct ElzingaHogartyResult {
  double lofi = 0.0;  // Little Out From Inside: local sales / total local production in [0, 1]
  double lifo = 0.0;  // Little In From Outside: local sales / total local consumption in [0, 1]
  bool passes_weak   = false;  // both >= 0.75
  bool passes_strong = false;  // both >= 0.90
};

inline ElzingaHogartyResult elzinga_hogarty(double local_produced_and_consumed,
                                            double exports_out, double imports_in) {
  detail::require(local_produced_and_consumed >= 0.0 && exports_out >= 0.0 && imports_in >= 0.0,
                  "non-negative trade flows required");
  const double prod = local_produced_and_consumed + exports_out;
  const double cons = local_produced_and_consumed + imports_in;
  detail::require(prod > 0.0 && cons > 0.0, "positive local production and consumption required");
  const double lofi = local_produced_and_consumed / prod;
  const double lifo = local_produced_and_consumed / cons;
  return {lofi, lifo, (lofi >= 0.75 && lifo >= 0.75), (lofi >= 0.90 && lifo >= 0.90)};
}

// Harris & Simons (1989) SSNIP Critical Loss: CL = s / (s + m), where s = SSNIP (e.g. 0.05) and m = gross margin (p-c)/p.
inline double ssnip_critical_loss(double ssnip_frac, double gross_margin_frac) {
  detail::require(ssnip_frac > 0.0 && gross_margin_frac > 0.0 && gross_margin_frac <= 1.0,
                  "positive SSNIP and gross margin in (0, 1] required");
  return ssnip_frac / (ssnip_frac + gross_margin_frac);
}

// Farrell & Shapiro (2010) Upward Pricing Pressure: UPP_1 = D_12 * (p_2 - c_2) - e_1 * c_1.
inline double upward_pricing_pressure(double diversion_12, double rival_price, double rival_mc,
                                      double efficiency_e1, double own_mc) {
  detail::require(diversion_12 >= 0.0 && diversion_12 <= 1.0 && rival_price >= rival_mc &&
                  efficiency_e1 >= 0.0 && own_mc >= 0.0,
                  "valid UPP inputs required");
  return diversion_12 * (rival_price - rival_mc) - efficiency_e1 * own_mc;
}

// ============================================================================================
// 3. Symmetric n-Firm Linear Cournot Oligopoly Nash Equilibrium
// ============================================================================================
// Inverse demand P(Q) = a - b * Q, constant marginal cost c < a, n >= 1 symmetric firms.

struct CournotEquilibrium {
  double firm_output_q    = 0.0;  // (a - c) / ((n + 1) b)
  double total_output_Q   = 0.0;  // n * q
  double price_P          = 0.0;  // (a + n c) / (n + 1)
  double firm_profit      = 0.0;  // (a - c)^2 / ((n + 1)^2 b)
  double lerner_index     = 0.0;  // (P - c) / P
  double consumer_surplus = 0.0;  // 0.5 * b * Q^2
  double deadweight_loss  = 0.0;  // 0.5 * (P - c) * (Q_comp - Q)
};

inline CournotEquilibrium solve_symmetric_cournot(double intercept_a, double slope_b,
                                                  double marginal_cost_c, int n_firms) {
  detail::require(slope_b > 0.0 && intercept_a > marginal_cost_c && marginal_cost_c >= 0.0 && n_firms >= 1,
                  "valid Cournot market parameters required");
  const double n = static_cast<double>(n_firms);
  const double q = (intercept_a - marginal_cost_c) / ((n + 1.0) * slope_b);
  const double Q = n * q;
  const double P = intercept_a - slope_b * Q;
  const double prof = (P - marginal_cost_c) * q;
  const double lerner = (P - marginal_cost_c) / P;
  const double cs = 0.5 * slope_b * Q * Q;
  const double Q_comp = (intercept_a - marginal_cost_c) / slope_b;
  const double dwl = 0.5 * (P - marginal_cost_c) * (Q_comp - Q);
  return {q, Q, P, prof, lerner, cs, dwl};
}

}  // namespace markets::competition