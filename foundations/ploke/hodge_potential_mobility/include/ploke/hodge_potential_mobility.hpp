#pragma once

// ploke::hodge_potential_mobility — Combinatorial Hodge Decomposition of Skew-Symmetric
// Origin-Destination Mobility Flows into Potential Landscapes & Circular Curl Residuals
// (Du, Aoki & Fujiwara 2025, arXiv:2505.20929).
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::hodge_potential_mobility {

struct HodgeMobilityReport {
  std::size_t n_nodes = 4;
  double total_flow_energy = 0.0;        // sum_{i<j} F_{ij}^2
  double gradient_energy = 0.0;          // sum_{i<j} (phi_j - phi_i)^2
  double curl_energy = 0.0;              // sum_{i<j} R_{ij}^2
  double gradient_fraction = 0.0;        // E_grad / E_total
  double curl_fraction = 0.0;            // E_curl / E_total
  double parseval_err = 0.0;             // |E_total - (E_grad + E_curl)|
  double orthogonality_err = 0.0;        // |<F_grad, F_curl>|
  double div_free_curl_err = 0.0;        // max_i |sum_j R_{ij}|
  double potential_variance = 0.0;       // Variance of district attractiveness potentials phi_i
  double max_triangle_curl = 0.0;        // Max |F_{ij} + F_{jk} + F_{ki}| over triples
  std::vector<double> potentials;        // Zero-mean urban attractiveness landscape phi
  bool hodge_certified = false;
};

// Exact Combinatorial Hodge Decomposition on the complete K_n graph:
// For skew-symmetric edge flow F_{ij} = -F_{ji}:
//   div(F)_i = sum_j F_{ij}
//   Exact complete-graph Poisson solve (zero-mean gauge): phi_i = -(1/n) * sum_j F_{ij} = -div(F)_i / n!
//   Check: (L_0 phi)_i = n*phi_i - sum_j phi_j = n*phi_i = -div(F)_i  =>  sum_j (phi_j - phi_i) = -n*phi_i = div(F)_i!
//   So F_grad(i,j) = phi_j - phi_i matches div(F) IDENTICALLY, and F_curl = F - F_grad is EXACTLY divergence-free!
[[nodiscard]] inline HodgeMobilityReport decompose_od_hodge_complete(
    const std::vector<std::vector<double>>& F) {
  HodgeMobilityReport rep;
  const std::size_t n = F.size();
  rep.n_nodes = n;
  if (n < 2) return rep;

  rep.potentials.assign(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    double div_i = 0.0;
    for (std::size_t j = 0; j < n; ++j) div_i += F[i][j];
    rep.potentials[i] = -div_i / static_cast<double>(n);
  }

  double e_tot = 0.0, e_grad = 0.0, e_curl = 0.0, inner = 0.0;
  std::vector<std::vector<double>> R(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      const double fg = rep.potentials[j] - rep.potentials[i];
      const double fc = F[i][j] - fg;
      R[i][j] = fc;
      if (i < j) {
        e_tot += F[i][j] * F[i][j];
        e_grad += fg * fg;
        e_curl += fc * fc;
        inner += fg * fc;
      }
    }
  }

  double max_div_r = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double s = 0.0;
    for (std::size_t j = 0; j < n; ++j) s += R[i][j];
    max_div_r = std::max(max_div_r, std::abs(s));
  }

  double max_tri = 0.0;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = i + 1; j < n; ++j)
      for (std::size_t k = j + 1; k < n; ++k)
        max_tri = std::max(max_tri, std::abs(F[i][j] + F[j][k] + F[k][i]));

  double mean_p = 0.0;
  for (double p : rep.potentials) mean_p += p;
  mean_p /= static_cast<double>(n);
  double var_p = 0.0;
  for (double p : rep.potentials) var_p += (p - mean_p) * (p - mean_p);
  var_p /= static_cast<double>(n);

  rep.total_flow_energy = e_tot;
  rep.gradient_energy = e_grad;
  rep.curl_energy = e_curl;
  rep.gradient_fraction = (e_tot > 1e-15) ? (e_grad / e_tot) : 0.0;
  rep.curl_fraction = (e_tot > 1e-15) ? (e_curl / e_tot) : 0.0;
  rep.parseval_err = std::abs(e_tot - (e_grad + e_curl));
  rep.orthogonality_err = std::abs(inner);
  rep.div_free_curl_err = max_div_r;
  rep.potential_variance = var_p;
  rep.max_triangle_curl = max_tri;
  rep.hodge_certified = (rep.parseval_err < 1e-12 &&
                         rep.orthogonality_err < 1e-12 &&
                         rep.div_free_curl_err < 1e-12);
  return rep;
}

struct UrbanShockHodgeReport {
  HodgeMobilityReport pre_shock_monocentric;
  HodgeMobilityReport post_shock_polycentric;
  double potential_flattening_ratio = 0.0;  // var_post / var_pre < 1 under telework/shock
  double curl_share_increase = 0.0;         // curl_frac_post - curl_frac_pre > 0
  bool regime_shift_certified = false;
  std::vector<double> telework_sweep;
  std::vector<double> grad_frac_sweep;
  std::vector<double> curl_frac_sweep;
};

[[nodiscard]] inline UrbanShockHodgeReport audit_metropolitan_hodge_shift(
    double cbd_pull_pre = 4.0,
    double cbd_pull_post = 1.2,
    double loop_curl_w = 1.5) {
  auto build_flow = [](double pull, double curl) {
    // 4 districts: 0=CBD, 1=North, 2=East, 3=South
    // Gradient potential phi_true = (3*pull/4, -pull/4, -pull/4, -pull/4) -> F_grad(i,0) = +pull
    // Pure circular ring eddy on (1 -> 2 -> 3 -> 1) of strength curl!
    std::vector<std::vector<double>> F(4, std::vector<double>(4, 0.0));
    auto add = [&](std::size_t i, std::size_t j, double v) { F[i][j] += v; F[j][i] -= v; };
    add(1, 0, pull);
    add(2, 0, pull);
    add(3, 0, pull);
    add(1, 2, curl);
    add(2, 3, curl);
    add(3, 1, curl);
    return F;
  };

  UrbanShockHodgeReport rep;
  rep.pre_shock_monocentric = decompose_od_hodge_complete(build_flow(cbd_pull_pre, loop_curl_w));
  rep.post_shock_polycentric = decompose_od_hodge_complete(build_flow(cbd_pull_post, loop_curl_w));
  if (rep.pre_shock_monocentric.potential_variance > 1e-12) {
    rep.potential_flattening_ratio =
        rep.post_shock_polycentric.potential_variance / rep.pre_shock_monocentric.potential_variance;
  }
  rep.curl_share_increase =
      rep.post_shock_polycentric.curl_fraction - rep.pre_shock_monocentric.curl_fraction;

  for (int i = 0; i <= 8; ++i) {
    const double s = static_cast<double>(i) / 8.0;
    const double p = cbd_pull_pre * (1.0 - s) + 0.5 * s;
    const auto d = decompose_od_hodge_complete(build_flow(p, loop_curl_w));
    rep.telework_sweep.push_back(s);
    rep.grad_frac_sweep.push_back(d.gradient_fraction);
    rep.curl_frac_sweep.push_back(d.curl_fraction);
  }

  rep.regime_shift_certified = (rep.pre_shock_monocentric.hodge_certified &&
                                rep.post_shock_polycentric.hodge_certified &&
                                rep.potential_flattening_ratio < 0.25 &&
                                rep.curl_share_increase > 0.20);
  return rep;
}

}  // namespace ploke::hodge_potential_mobility
