#pragma once

// urban::signature_mobility_matroids — Reparametrization-Invariant Commuter Trajectory
// Rough-Path Signatures, Levy Loop Circulation Area, and Lorentzian Gross-Substitutes
// Curb-Space & Transit-Slot Matroid Allocation.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "hermeneia/lorentzian_matroids.hpp"
#include "ploke/rough_path_signatures.hpp"

namespace urban::signature_mobility_matroids {

struct CommuterSignatureReport {
  double eccentricity{0.80};
  double levy_loop_area{0.0};
  double chen_split_err{0.0};
  double shuffle_err{0.0};
  double reparam_err{0.0};
  double displacement_x{0.0};
  double displacement_y{0.0};
  bool all_rough_path_laws_exact{false};
  std::vector<double> traj_x;
  std::vector<double> traj_y;
};

struct CurbMatroidReport {
  bool unit_demand_lorentzian{true};
  bool unit_demand_m_natural{true};
  double unit_demand_lambda_2{0.0};
  double unit_demand_greedy_gap{0.0};
  bool bundle_comp_lorentzian{false};
  std::size_t bundle_comp_pos_eigs{0};
  double bundle_comp_lambda_2{0.0};
  double bundle_comp_greedy_gap{0.0};
  std::vector<double> curb_synergy_sweep;
  std::vector<double> curb_lambda2_sweep;
};

struct SignatureMobilityMatroidReport {
  CommuterSignatureReport mobility_signature;
  CurbMatroidReport curb_matroid;
};

inline SignatureMobilityMatroidReport analyze_signature_mobility_matroids(
    double loop_aspect = 0.80,
    double curb_bundle_synergy = 2.20,
    double inverse_temp_beta = 1.0) {
  SignatureMobilityMatroidReport rep;

  // 1. Elliptical urban commute loop (home -> workplace -> retail -> home)
  const std::size_t steps = 48;
  constexpr double kTwoPi = 6.28318530717958647692;
  std::vector<std::vector<double>> loop;
  loop.reserve(steps + 1);
  for (std::size_t k = 0; k <= steps; ++k) {
    const double th = kTwoPi * static_cast<double>(k) / static_cast<double>(steps);
    const double x = std::cos(th);
    const double y = loop_aspect * std::sin(th);
    loop.push_back({x, y});
    rep.mobility_signature.traj_x.push_back(x);
    rep.mobility_signature.traj_y.push_back(y);
  }

  const auto sig = ploke::rough_path_signatures::compute_signature_2(loop);
  const auto aud = ploke::rough_path_signatures::audit_path_signature(loop);

  rep.mobility_signature.eccentricity = loop_aspect;
  rep.mobility_signature.levy_loop_area = aud.levy_area_01;
  rep.mobility_signature.chen_split_err = aud.chen_identity_residual;
  rep.mobility_signature.shuffle_err = aud.shuffle_identity_residual;
  rep.mobility_signature.reparam_err = aud.reparam_invariance_residual;
  rep.mobility_signature.displacement_x = sig.s1[0];
  rep.mobility_signature.displacement_y = sig.s1[1];
  rep.mobility_signature.all_rough_path_laws_exact = aud.all_rough_path_laws_exact;

  // 2. Curb-Space / Transit-Slot Allocation: Unit-Demand Lorentzian Matroid vs. Complementary Bundling
  const auto v_curb_gs = hermeneia::lorentzian_matroids::make_unit_demand_gs({3.2, 2.7, 2.1, 1.6});
  const auto cert_gs = hermeneia::lorentzian_matroids::certify_valuation_lorentzian(v_curb_gs, 4, inverse_temp_beta);
  const auto dem_gs = hermeneia::lorentzian_matroids::greedy_vs_exact_demand(v_curb_gs, {1.0, 0.9, 0.8, 0.7}, 4);

  const auto v_curb_comp = hermeneia::lorentzian_matroids::make_complementarity_valuation({0.4, 0.4, 0.4, 0.4}, curb_bundle_synergy);
  const auto cert_comp = hermeneia::lorentzian_matroids::certify_valuation_lorentzian(v_curb_comp, 4, inverse_temp_beta);
  const auto dem_comp = hermeneia::lorentzian_matroids::greedy_vs_exact_demand(v_curb_comp, {0.9, 0.9, 0.9, 0.9}, 4);

  rep.curb_matroid.unit_demand_lorentzian = cert_gs.all_slices_lorentzian;
  rep.curb_matroid.unit_demand_m_natural = cert_gs.m_natural.is_m_natural_concave;
  rep.curb_matroid.unit_demand_lambda_2 = cert_gs.pair_basis_hessian.lambda_2;
  rep.curb_matroid.unit_demand_greedy_gap = dem_gs.optimality_gap;

  rep.curb_matroid.bundle_comp_lorentzian = cert_comp.all_slices_lorentzian;
  rep.curb_matroid.bundle_comp_pos_eigs = cert_comp.pair_basis_hessian.positive_eigenvalue_count;
  rep.curb_matroid.bundle_comp_lambda_2 = cert_comp.pair_basis_hessian.lambda_2;
  rep.curb_matroid.bundle_comp_greedy_gap = dem_comp.optimality_gap;

  for (int i = 0; i <= 10; ++i) {
    const double syn = 0.30 * i;
    const auto vs = hermeneia::lorentzian_matroids::make_complementarity_valuation({0.4, 0.4, 0.4, 0.4}, syn);
    const auto cs = hermeneia::lorentzian_matroids::certify_valuation_lorentzian(vs, 4, inverse_temp_beta);
    rep.curb_matroid.curb_synergy_sweep.push_back(syn);
    rep.curb_matroid.curb_lambda2_sweep.push_back(cs.pair_basis_hessian.lambda_2);
  }

  return rep;
}

}  // namespace urban::signature_mobility_matroids
