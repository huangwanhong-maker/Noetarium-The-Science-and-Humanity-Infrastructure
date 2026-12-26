#pragma once

// economics::lorentzian_auctions — Lorentzian Polynomial Gross-Substitutes Auction
// Certification vs. Complementarity Failure, Greedy Matroid Demand Clearing, and
// Cole-Hopf Order-Book Liquidity Shock Propagation.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "hermeneia/lorentzian_matroids.hpp"
#include "klimax/cole_hopf_kpz.hpp"

namespace economics::lorentzian_auctions {

struct AuctionLorentzianReport {
  bool gs_m_natural_concave{true};
  bool gs_all_slices_lorentzian{true};
  double gs_lambda_1{0.0};
  double gs_lambda_2{0.0};
  double gs_greedy_gap{0.0};
  bool comp_m_natural_concave{false};
  bool comp_all_slices_lorentzian{false};
  std::size_t comp_positive_eigs{0};
  double comp_lambda_1{0.0};
  double comp_lambda_2{0.0};
  double comp_greedy_gap{0.0};
  std::vector<double> synergy_sweep;
  std::vector<double> lambda2_sweep;
  std::vector<double> greedy_gap_sweep;
};

struct LiquidityShockReport {
  double shock_speed{0.0};
  double cole_hopf_match_err{0.0};
  double burgers_pde_residual{0.0};
  double kpz_pde_residual{0.0};
  double kpz_galilean_residual{0.0};
  double momentum_err{0.0};
  double max_price_gradient{0.0};
  std::vector<double> x_grid;
  std::vector<double> shock_profile;
};

struct LorentzianAuctionMarketReport {
  AuctionLorentzianReport auction;
  LiquidityShockReport liquidity_shock;
};

inline LorentzianAuctionMarketReport analyze_lorentzian_auctions(
    double pair_synergy = 2.5,
    double inverse_temp_beta = 1.0,
    double shock_viscosity = 0.18,
    double u_left_bid = 2.2,
    double u_right_ask = 0.4) {
  LorentzianAuctionMarketReport rep;

  // 1. Gross-Substitutes (2-Demand Weighted Uniform Matroid U_{2,4}) vs. Complementarity Spectrum Auction
  const std::vector<double> gs_val = hermeneia::lorentzian_matroids::make_k_demand_matroid_gs(
      {2.0, 1.8, 1.5, 1.2}, 2);
  const auto gs_cert = hermeneia::lorentzian_matroids::certify_valuation_lorentzian(gs_val, 4, inverse_temp_beta);
  const auto gs_dem = hermeneia::lorentzian_matroids::greedy_vs_exact_demand(gs_val, {0.7, 0.8, 0.9, 1.0}, 4);

  const std::vector<double> comp_val = hermeneia::lorentzian_matroids::make_complementarity_valuation(
      {0.5, 0.5, 0.5, 0.5}, pair_synergy);
  const auto comp_cert = hermeneia::lorentzian_matroids::certify_valuation_lorentzian(comp_val, 4, inverse_temp_beta);
  const auto comp_dem = hermeneia::lorentzian_matroids::greedy_vs_exact_demand(comp_val, {1.1, 1.1, 1.1, 1.1}, 4);

  rep.auction.gs_m_natural_concave = gs_cert.m_natural.is_m_natural_concave;
  rep.auction.gs_all_slices_lorentzian = gs_cert.all_slices_lorentzian;
  rep.auction.gs_lambda_1 = gs_cert.pair_basis_hessian.lambda_1;
  rep.auction.gs_lambda_2 = gs_cert.pair_basis_hessian.lambda_2;
  rep.auction.gs_greedy_gap = gs_dem.optimality_gap;

  rep.auction.comp_m_natural_concave = comp_cert.m_natural.is_m_natural_concave;
  rep.auction.comp_all_slices_lorentzian = comp_cert.all_slices_lorentzian;
  rep.auction.comp_positive_eigs = comp_cert.pair_basis_hessian.positive_eigenvalue_count;
  rep.auction.comp_lambda_1 = comp_cert.pair_basis_hessian.lambda_1;
  rep.auction.comp_lambda_2 = comp_cert.pair_basis_hessian.lambda_2;
  rep.auction.comp_greedy_gap = comp_dem.optimality_gap;

  // Sweep pair synergy from 0.0 (additive/Lorentzian) through positive complementarity
  for (int i = 0; i <= 10; ++i) {
    const double syn = 0.35 * i;
    const auto vs = hermeneia::lorentzian_matroids::make_complementarity_valuation({0.5, 0.5, 0.5, 0.5}, syn);
    const auto cs = hermeneia::lorentzian_matroids::certify_valuation_lorentzian(vs, 4, inverse_temp_beta);
    const auto ds = hermeneia::lorentzian_matroids::greedy_vs_exact_demand(vs, {1.1, 1.1, 1.1, 1.1}, 4);
    rep.auction.synergy_sweep.push_back(syn);
    rep.auction.lambda2_sweep.push_back(cs.pair_basis_hessian.lambda_2);
    rep.auction.greedy_gap_sweep.push_back(ds.optimality_gap);
  }

  // 2. Cole-Hopf Order-Book Liquidity Shock Propagation
  const double t_eval = 1.0;
  const auto shock_mid = klimax::cole_hopf_kpz::evaluate_exact_shock(0.5 * (u_left_bid + u_right_ask) * t_eval, t_eval, u_left_bid, u_right_ask, shock_viscosity);
  const auto exp_kpz = klimax::cole_hopf_kpz::exact_1d_kpz_exponents();

  rep.liquidity_shock.shock_speed = shock_mid.shock_speed;
  rep.liquidity_shock.cole_hopf_match_err = shock_mid.cole_hopf_match_err;
  rep.liquidity_shock.burgers_pde_residual = shock_mid.burgers_pde_residual;
  rep.liquidity_shock.kpz_pde_residual = shock_mid.kpz_pde_residual;
  rep.liquidity_shock.kpz_galilean_residual = exp_kpz.galilean_residual;

  for (int i = 0; i <= 24; ++i) {
    const double x = -1.5 + 0.25 * i;
    const auto ev = klimax::cole_hopf_kpz::evaluate_exact_shock(x, t_eval, u_left_bid, u_right_ask, shock_viscosity);
    rep.liquidity_shock.x_grid.push_back(x);
    rep.liquidity_shock.shock_profile.push_back(ev.burgers_velocity);
  }

  // Periodic order-book wave momentum check
  std::vector<double> h0(32);
  const double L = 2.0 * klimax::cole_hopf_kpz::kPi;
  for (std::size_t j = 0; j < 32; ++j) {
    h0[j] = 0.5 * std::cos(L * static_cast<double>(j) / 32.0);
  }
  const auto per = klimax::cole_hopf_kpz::evolve_periodic_cole_hopf(h0, L, shock_viscosity, 0.7);
  rep.liquidity_shock.momentum_err = per.momentum_conservation_err;
  rep.liquidity_shock.max_price_gradient = per.max_shock_gradient;

  return rep;
}

}  // namespace economics::lorentzian_auctions
