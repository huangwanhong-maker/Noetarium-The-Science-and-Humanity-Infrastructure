// Ihara Graph Zeta Function, Ramanujan Optimal Interbank Liquidity Expanders,
// and Rissanen MDL / Krichevsky-Trofimov Regime Complexity
// (`economics::ramanujan_financial_expanders`, ADR 0310).
//
// Composes `ploke::quantum_walks_spectral_zeta` and `phainein::algorithmic_kolmogorov_mdl`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <phainein/algorithmic_kolmogorov_mdl.hpp>
#include <ploke/quantum_walks_spectral_zeta.hpp>

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace economics::ramanujan_financial_expanders {

struct RamanujanMarketMDLAudit {
  // Ihara zeta & Ramanujan optimality on K_4 clearing core vs ring C_4
  bool k4_is_ramanujan{false};
  double k4_ramanujan_bound{0.0};
  double k4_ramanujan_margin{0.0};
  double k4_spectral_gap{0.0};
  double k4_bass_inv_zeta{0.0};
  double k4_bass_hashimoto_residual{0.0};
  // Algorithmic MDL & KT universal coding diagnostics
  std::size_t lz_calm_phrases{0};
  std::size_t lz_turbulent_phrases{0};
  double lz_calm_norm{0.0};
  double lz_turbulent_norm{0.0};
  double kt_universal_regret{0.0};
  double kt_minimax_bound{0.0};
  bool kt_bound_holds{false};
  std::size_t mdl_selected_degree{0};
  bool mdl_recovers_quadratic{false};
  std::vector<double> mdl_by_degree{};
  std::vector<double> u_grid{};
  std::vector<double> bass_inv_curve{};
};

inline RamanujanMarketMDLAudit audit_ramanujan_market_mdl(double zeta_u = 0.25,
                                                          double mdl_noise = 0.08,
                                                          std::size_t kt_hits = 32) {
  using namespace ploke::quantum_walks_spectral_zeta;
  using namespace phainein::algorithmic_kolmogorov_mdl;

  const std::vector<std::vector<double>> K4 = {
      {0, 1, 1, 1}, {1, 0, 1, 1}, {1, 1, 0, 1}, {1, 1, 1, 0}
  };
  const auto iz = audit_ihara_ramanujan(K4, zeta_u);

  std::string calm;
  for (int i = 0; i < 32; ++i) calm += "01";
  const std::string turb = "0000010001100101001110101101111100010111001001101000111101100001";
  const auto c_calm = compute_lz76(calm);
  const auto c_turb = compute_lz76(turb);
  const auto kt = audit_krichevsky_trofimov(64, std::min<std::size_t>(kt_hits, 64));
  const auto mdl = audit_mdl_polynomial_selection(mdl_noise, 4);

  RamanujanMarketMDLAudit out{};
  out.k4_is_ramanujan = iz.is_ramanujan;
  out.k4_ramanujan_bound = iz.ramanujan_bound;
  out.k4_ramanujan_margin = iz.ramanujan_margin;
  out.k4_spectral_gap = iz.spectral_gap;
  out.k4_bass_inv_zeta = iz.bass_inv_zeta_u;
  out.k4_bass_hashimoto_residual = iz.bass_hashimoto_residual;
  out.lz_calm_phrases = c_calm.phrase_count_c;
  out.lz_turbulent_phrases = c_turb.phrase_count_c;
  out.lz_calm_norm = c_calm.normalized_complexity;
  out.lz_turbulent_norm = c_turb.normalized_complexity;
  out.kt_universal_regret = kt.universal_regret_bits;
  out.kt_minimax_bound = kt.minimax_upper_bound;
  out.kt_bound_holds = kt.minimax_bound_holds;
  out.mdl_selected_degree = mdl.selected_degree;
  out.mdl_recovers_quadratic = mdl.recovers_true_order;
  out.mdl_by_degree = mdl.mdl_by_degree;

  for (int i = 0; i <= 10; ++i) {
    const double u = 0.05 * static_cast<double>(i);
    const auto z = audit_ihara_ramanujan(K4, u);
    out.u_grid.push_back(u);
    out.bass_inv_curve.push_back(z.bass_inv_zeta_u);
  }
  return out;
}

}  // namespace economics::ramanujan_financial_expanders
