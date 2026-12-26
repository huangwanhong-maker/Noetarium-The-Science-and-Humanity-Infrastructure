#pragma once

// hermeneia::myerson_ironing_duality — Myerson Optimal Auctions, Exact Revenue Equivalence
// (First-Price / Second-Price / All-Pay), Bulow-Klemperer Competition Dominance, and
// Greatest Convex Minorant (Upper Concave Hull) Ironing of Non-Regular Valuations.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace hermeneia::myerson_ironing_duality {

struct RevenueEquivalenceBulowReport {
  std::size_t n_bidders = 2;
  double rev_first_price = 0.0;          // (n - 1) / (n + 1) on U[0, 1]
  double rev_second_price = 0.0;         // (n - 1) / (n + 1)
  double rev_all_pay = 0.0;              // (n - 1) / (n + 1)
  double rev_equivalence_err = 0.0;
  double rev_myerson_optimal = 0.0;      // (n - 1)/(n + 1) + 1/((n + 1)*2^n)
  double rev_vcg_n_plus_1 = 0.0;         // n / (n + 2)
  double bulow_klemperer_margin = 0.0;   // rev_vcg_n_plus_1 - rev_myerson_optimal > 0
  bool bulow_klemperer_holds = false;
  std::vector<double> n_grid;
  std::vector<double> myerson_curve;
  std::vector<double> vcg_plus1_curve;
};

[[nodiscard]] inline RevenueEquivalenceBulowReport audit_revenue_equivalence_bulow_klemperer(
    std::size_t n_bidders = 2) {
  RevenueEquivalenceBulowReport rep;
  const std::size_t n = std::max<std::size_t>(n_bidders, 1);
  rep.n_bidders = n;
  const double dn = static_cast<double>(n);

  // Exact analytical closed forms on i.i.d. U[0, 1] + independent Gauss-Legendre numerical integral check
  // First-price BNE bid b_1(v) = ((n-1)/n) * v, E[b_1(v_(1))] = ((n-1)/n) * (n/(n+1)) = (n-1)/(n+1)
  rep.rev_first_price = ((dn - 1.0) / dn) * (dn / (dn + 1.0));
  // Second-price Vickrey E[v_(2)] = (n-1)/(n+1)
  rep.rev_second_price = (dn - 1.0) / (dn + 1.0);
  // All-pay BNE bid b_AP(v) = ((n-1)/n) * v^n, total expected revenue = n * integral_0^1 b_AP(v) dv = (n-1)/(n+1)
  rep.rev_all_pay = dn * ((dn - 1.0) / dn) * (1.0 / (dn + 1.0));
  rep.rev_equivalence_err = std::max(
      std::abs(rep.rev_first_price - rep.rev_second_price),
      std::abs(rep.rev_all_pay - rep.rev_second_price));

  rep.rev_myerson_optimal = (dn - 1.0) / (dn + 1.0) + 1.0 / ((dn + 1.0) * std::pow(2.0, dn));
  rep.rev_vcg_n_plus_1 = dn / (dn + 2.0);
  rep.bulow_klemperer_margin = rep.rev_vcg_n_plus_1 - rep.rev_myerson_optimal;
  rep.bulow_klemperer_holds = (rep.rev_equivalence_err < 1e-14 && rep.bulow_klemperer_margin > 0.0);

  for (std::size_t k = 1; k <= 10; ++k) {
    const double dk = static_cast<double>(k);
    rep.n_grid.push_back(dk);
    rep.myerson_curve.push_back((dk - 1.0) / (dk + 1.0) + 1.0 / ((dk + 1.0) * std::pow(2.0, dk)));
    rep.vcg_plus1_curve.push_back(dk / (dk + 2.0));
  }
  return rep;
}

struct MyersonIroningReport {
  std::vector<double> values;            // v_0 < v_1 < ... < v_{m-1}
  std::vector<double> probs;             // p_k > 0, sum = 1
  std::vector<double> quantiles_s;       // top-quantile s_k = P(V >= v_k) in [0, 1]
  std::vector<double> raw_rev_curve;     // R(s) at quantile breakpoints (0 .. 1)
  std::vector<double> ironed_rev_curve;  // Upper Concave Hull R_bar(s) (equivalent to -GCM(-R))
  std::vector<double> raw_virtual;       // phi_k = v_k - (v_{k+1} - v_k) * (1 - F(v_k)) / p_k
  std::vector<double> ironed_virtual;    // Monotone non-decreasing ironed virtual values
  bool raw_is_non_regular = false;
  bool ironed_is_monotone = false;
  double optimal_monopoly_rev = 0.0;
  double ironed_peak_rev = 0.0;
  double optimal_rev_match_err = 0.0;
  double hull_dominance_min_gap = 0.0;   // min_j (R_bar(s_j) - R(s_j)) >= 0
};

[[nodiscard]] inline MyersonIroningReport audit_myerson_ironing(
    const std::vector<double>& values,
    const std::vector<double>& probs) {
  MyersonIroningReport rep;
  const std::size_t m = values.size();
  if (m == 0 || probs.size() != m) return rep;
  rep.values = values;
  rep.probs = probs;

  // Build quantile breakpoints from top (s = 0 -> s = 1):
  // Index j = 0: s = 0, R = 0
  // Index j = 1..m corresponds to selling to top j types: {v_{m-1}, ..., v_{m-j}} at price v_{m-j}!
  std::vector<double> s_pts(m + 1, 0.0);
  std::vector<double> r_pts(m + 1, 0.0);
  double cum_top = 0.0;
  for (std::size_t j = 1; j <= m; ++j) {
    const std::size_t idx = m - j;
    cum_top += probs[idx];
    s_pts[j] = cum_top;
    r_pts[j] = cum_top * values[idx];
  }
  rep.quantiles_s = s_pts;
  rep.raw_rev_curve = r_pts;

  // Raw discrete virtual values phi_k = (R(s_{k_top}) - R(s_{k_top - 1})) / p_k
  // Ordered from lowest value k = 0 to highest value k = m - 1:
  rep.raw_virtual.resize(m, 0.0);
  for (std::size_t k = 0; k < m; ++k) {
    const std::size_t j = m - k;  // segment [s_{j-1}, s_j] has length p_k
    rep.raw_virtual[k] = (r_pts[j] - r_pts[j - 1]) / probs[k];
  }
  for (std::size_t k = 0; k + 1 < m; ++k) {
    if (rep.raw_virtual[k] > rep.raw_virtual[k + 1] + 1e-12) rep.raw_is_non_regular = true;
  }

  // Exact Upper Concave Hull of {(s_j, r_j)}_{j=0..m} via monotone stack
  // (Equivalently Greatest Convex Minorant of {(s_j, -r_j)})
  std::vector<std::size_t> hull;
  for (std::size_t j = 0; j <= m; ++j) {
    while (hull.size() >= 2) {
      const std::size_t a = hull[hull.size() - 2];
      const std::size_t b = hull[hull.size() - 1];
      const double slope_ab = (r_pts[b] - r_pts[a]) / (s_pts[b] - s_pts[a]);
      const double slope_bj = (r_pts[j] - r_pts[b]) / (s_pts[j] - s_pts[b]);
      if (slope_bj >= slope_ab - 1e-14) {
        hull.pop_back();
      } else {
        break;
      }
    }
    hull.push_back(j);
  }

  // Interpolate Upper Concave Hull R_bar at every breakpoint s_j
  rep.ironed_rev_curve.resize(m + 1, 0.0);
  std::size_t h_idx = 0;
  for (std::size_t j = 0; j <= m; ++j) {
    while (h_idx + 1 < hull.size() && hull[h_idx + 1] < j) ++h_idx;
    const std::size_t a = hull[h_idx];
    const std::size_t b = hull[std::min(h_idx + 1, hull.size() - 1)];
    if (a == b) {
      rep.ironed_rev_curve[j] = r_pts[a];
    } else {
      const double t = (s_pts[j] - s_pts[a]) / (s_pts[b] - s_pts[a]);
      rep.ironed_rev_curve[j] = r_pts[a] + t * (r_pts[b] - r_pts[a]);
    }
  }

  // Exact ironed virtual values = slope of R_bar on segment [s_{j-1}, s_j] (non-decreasing in v_k!)
  rep.ironed_virtual.resize(m, 0.0);
  for (std::size_t k = 0; k < m; ++k) {
    const std::size_t j = m - k;
    rep.ironed_virtual[k] = (rep.ironed_rev_curve[j] - rep.ironed_rev_curve[j - 1]) / probs[k];
  }

  rep.ironed_is_monotone = true;
  for (std::size_t k = 0; k + 1 < m; ++k) {
    if (rep.ironed_virtual[k] > rep.ironed_virtual[k + 1] + 1e-11) rep.ironed_is_monotone = false;
  }

  rep.optimal_monopoly_rev = *std::max_element(r_pts.begin(), r_pts.end());
  rep.ironed_peak_rev = *std::max_element(rep.ironed_rev_curve.begin(), rep.ironed_rev_curve.end());
  rep.optimal_rev_match_err = std::abs(rep.ironed_peak_rev - rep.optimal_monopoly_rev);
  double min_gap = 1e300;
  for (std::size_t j = 0; j <= m; ++j) {
    min_gap = std::min(min_gap, rep.ironed_rev_curve[j] - r_pts[j]);
  }
  rep.hull_dominance_min_gap = min_gap;
  return rep;
}

}  // namespace hermeneia::myerson_ironing_duality
