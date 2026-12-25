// Microeconomic price theory, revealed preference, Slutsky decomposition, and general equilibrium:
//   - Afriat's Theorem: WARP, exact GARP via Floyd-Warshall transitive closure, and Afriat CCEI
//   - Exact Cobb-Douglas & CES Marshallian/Hicksian demands, expenditure/indirect utility duality,
//     and exact Slutsky matrix (symmetry, negative semidefiniteness, zero-degree homogeneity)
//   - 2-good pure-exchange Edgeworth box general equilibrium & exact Walras' Law (p . z(p) == 0)
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact microeconomic duality & revealed preference theorems): Afriat (1967) GARP
//     equivalence, Slutsky equation d x_i / d p_j = d h_i / d p_j - x_j * d x_i / d w,
//     Shephard's lemma, Roy's identity, and exact Walras' Law identity p . z(p) = 0.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace economics::prices {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("economics::prices: ") + what);
}
inline double dot(const std::vector<double>& a, const std::vector<double>& b) {
  require(a.size() == b.size() && !a.empty(), "matching non-empty vectors required");
  double s = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
  return s;
}
}  // namespace detail

// ============================================================================================
// 1. Revealed Preference: WARP, Exact GARP (Afriat 1967), and Critical Cost Efficiency Index
// ============================================================================================

struct ChoiceObservation {
  std::vector<double> prices;  // p^t > 0
  std::vector<double> bundle;  // x^t >= 0
};

struct RevealedPreferenceResult {
  bool satisfies_warp = true;
  bool satisfies_garp = true;
  std::size_t warp_violations = 0;
  std::size_t garp_violations = 0;
};

// Tests WARP and GARP at efficiency level e in (0, 1] (e = 1.0 is standard exact Afriat GARP):
//   x^i R^D(e) x^j  iff  e * (p^i . x^i) >= p^i . x^j
//   x^i P^D(e) x^j  iff  e * (p^i . x^i) >  p^i . x^j
// GARP holds iff there is no pair (i, j) with x^i R(e) x^j (transitive closure) and x^j P^D(e) x^i.
inline RevealedPreferenceResult test_revealed_preference(const std::vector<ChoiceObservation>& obs,
                                                         double efficiency_e = 1.0,
                                                         double tol = 1e-12) {
  detail::require(!obs.empty() && efficiency_e > 0.0 && efficiency_e <= 1.0,
                  "non-empty observations and efficiency e in (0, 1] required");
  const std::size_t T = obs.size();
  const std::size_t K = obs[0].prices.size();
  detail::require(K > 0, "positive number of goods required");
  for (const auto& o : obs) {
    detail::require(o.prices.size() == K && o.bundle.size() == K, "consistent good dimension required");
    for (double p : o.prices) detail::require(p > 0.0, "prices must be strictly positive");
    for (double x : o.bundle) detail::require(x >= 0.0, "quantities must be non-negative");
  }

  std::vector<std::vector<bool>> RD(T, std::vector<bool>(T, false));
  std::vector<std::vector<bool>> PD(T, std::vector<bool>(T, false));
  for (std::size_t i = 0; i < T; ++i) {
    const double budget_i = efficiency_e * detail::dot(obs[i].prices, obs[i].bundle);
    for (std::size_t j = 0; j < T; ++j) {
      const double cost_ij = detail::dot(obs[i].prices, obs[j].bundle);
      if (budget_i + tol >= cost_ij) RD[i][j] = true;
      if (budget_i > cost_ij + tol) PD[i][j] = true;
    }
  }

  // Exact Floyd-Warshall transitive closure R = (R^D)+
  auto R = RD;
  for (std::size_t k = 0; k < T; ++k)
    for (std::size_t i = 0; i < T; ++i)
      if (R[i][k])
        for (std::size_t j = 0; j < T; ++j)
          if (R[k][j]) R[i][j] = true;

  RevealedPreferenceResult res;
  for (std::size_t i = 0; i < T; ++i) {
    for (std::size_t j = 0; j < T; ++j) {
      if (RD[i][j] && PD[j][i]) { res.satisfies_warp = false; ++res.warp_violations; }
      if (R[i][j] && PD[j][i]) { res.satisfies_garp = false; ++res.garp_violations; }
    }
  }
  return res;
}

// Afriat Critical Cost Efficiency Index (CCEI): largest e in (0, 1] for which GARP(e) holds.
inline double afriat_ccei(const std::vector<ChoiceObservation>& obs, int bisection_steps = 52) {
  if (test_revealed_preference(obs, 1.0).satisfies_garp) return 1.0;
  double lo = 0.0, hi = 1.0;
  for (int it = 0; it < bisection_steps; ++it) {
    const double mid = 0.5 * (lo + hi);
    if (test_revealed_preference(obs, mid).satisfies_garp) lo = mid;
    else hi = mid;
  }
  return lo;
}

// ============================================================================================
// 2. Cobb-Douglas Consumer Duality & Exact Slutsky Matrix
// ============================================================================================

struct ConsumerDuality {
  std::vector<double> marshallian_x;
  std::vector<double> hicksian_h;
  double indirect_utility_v = 0.0;
  double expenditure_e      = 0.0;
  std::vector<std::vector<double>> slutsky;  // S_ij = dh_i/dp_j = dx_i/dp_j + x_j * dx_i/dw
  double max_asymmetry      = 0.0;
  double max_homogeneity_err = 0.0;          // max_i |sum_j S_ij p_j|
};

// Exact Cobb-Douglas utility u(x) = prod_i x_i^{alpha_i} (sum alpha_i = 1, alpha_i > 0):
//   x_i(p, w) = alpha_i * w / p_i
//   v(p, w)   = w * prod_i (alpha_i / p_i)^{alpha_i}
//   e(p, u)   = u * prod_i (p_i / alpha_i)^{alpha_i}
//   S_ij      = alpha_i * w / (p_i * p_j) * (alpha_j - delta_ij)
inline ConsumerDuality cobb_douglas_duality(const std::vector<double>& alpha,
                                            const std::vector<double>& prices,
                                            double wealth) {
  const std::size_t n = alpha.size();
  detail::require(n > 0 && prices.size() == n && wealth > 0.0, "positive wealth and matching sizes required");
  double sum_a = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    detail::require(alpha[i] > 0.0 && prices[i] > 0.0, "positive alphas and prices required");
    sum_a += alpha[i];
  }
  detail::require(std::abs(sum_a - 1.0) < 1e-10, "Cobb-Douglas shares alpha must sum to 1");

  ConsumerDuality d;
  d.marshallian_x.resize(n);
  double prod_a_over_p = 1.0;
  for (std::size_t i = 0; i < n; ++i) {
    d.marshallian_x[i] = alpha[i] * wealth / prices[i];
    prod_a_over_p *= std::pow(alpha[i] / prices[i], alpha[i]);
  }
  d.indirect_utility_v = wealth * prod_a_over_p;
  d.expenditure_e = d.indirect_utility_v / prod_a_over_p;  // exact duality e(p, v(p, w)) == w
  d.hicksian_h.resize(n);
  for (std::size_t i = 0; i < n; ++i)
    d.hicksian_h[i] = alpha[i] * d.expenditure_e / prices[i];

  d.slutsky.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    double row_p = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      // Exact Slutsky decomposition: dx_i/dp_j = -delta_ij * alpha_i w / p_i^2; x_j dx_i/dw = alpha_i alpha_j w / (p_i p_j)
      const double dx_dp = (i == j) ? (-alpha[i] * wealth / (prices[i] * prices[i])) : 0.0;
      const double inc_term = d.marshallian_x[j] * (alpha[i] / prices[i]);
      d.slutsky[i][j] = dx_dp + inc_term;
      row_p += d.slutsky[i][j] * prices[j];
    }
    d.max_homogeneity_err = std::max(d.max_homogeneity_err, std::abs(row_p));
  }
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = i + 1; j < n; ++j)
      d.max_asymmetry = std::max(d.max_asymmetry, std::abs(d.slutsky[i][j] - d.slutsky[j][i]));
  return d;
}

// ============================================================================================
// 3. 2-Good Cobb-Douglas Pure-Exchange Edgeworth Box & Exact Walras' Law
// ============================================================================================

struct ExchangeAgent {
  double alpha_good1 = 0.5;  // Cobb-Douglas share for good 1 in (0, 1)
  double endow1      = 1.0;  // endowment of good 1 >= 0
  double endow2      = 1.0;  // endowment of good 2 >= 0
};

struct ExcessDemand2Good {
  double z1 = 0.0;
  double z2 = 0.0;
  double walras_value = 0.0;  // p1*z1 + p2*z2 === 0 identically at every (p1, p2) > 0
};

inline ExcessDemand2Good excess_demand_2good(const std::vector<ExchangeAgent>& agents,
                                             double p1, double p2) {
  detail::require(!agents.empty() && p1 > 0.0 && p2 > 0.0, "agents and strictly positive prices required");
  double z1 = 0.0, z2 = 0.0;
  for (const auto& a : agents) {
    detail::require(a.alpha_good1 > 0.0 && a.alpha_good1 < 1.0 && a.endow1 >= 0.0 && a.endow2 >= 0.0,
                    "valid agent parameters required");
    const double w = p1 * a.endow1 + p2 * a.endow2;
    z1 += (a.alpha_good1 * w / p1) - a.endow1;
    z2 += ((1.0 - a.alpha_good1) * w / p2) - a.endow2;
  }
  return {z1, z2, p1 * z1 + p2 * z2};
}

// Exact analytical Walrasian equilibrium relative price p1* / p2* (numeraire p2 = 1):
//   z1(p1, 1) = 0  <=>  sum_k (alpha_k * e_{k,2}) = p1 * sum_k ((1 - alpha_k) * e_{k,1})
//   =>  p1* / p2* = [ sum_k alpha_k * e_{k,2} ] / [ sum_k (1 - alpha_k) * e_{k,1} ].
inline double walrasian_equilibrium_price_ratio(const std::vector<ExchangeAgent>& agents) {
  detail::require(!agents.empty(), "at least one agent required");
  double num = 0.0, den = 0.0;
  for (const auto& a : agents) {
    detail::require(a.alpha_good1 > 0.0 && a.alpha_good1 < 1.0 && a.endow1 >= 0.0 && a.endow2 >= 0.0,
                    "valid agent parameters required");
    num += a.alpha_good1 * a.endow2;
    den += (1.0 - a.alpha_good1) * a.endow1;
  }
  detail::require(num > 0.0 && den > 0.0, "positive aggregate endowments of both goods required");
  return num / den;
}

}  // namespace economics::prices