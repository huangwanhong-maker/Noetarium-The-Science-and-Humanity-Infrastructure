// Comprehensive deterministic C++20 verification suite for ADR 0222
// (ploke::lean_field::deform, bv_deformation_moduli.hpp, Suites DM1-DM8):
//   (DM1) Four-Tier Evolutionary Perturbation Survival Hierarchy (I_4 < I_3 < I_2 < I_1: 6->5->3->2)
//   (DM2) Barnich-Henneaux BV Action Deformation Theory (Coboundary, Unobstructed H^0, Obstructed H^1)
//   (DM3) L_infinity Homotopy Algebras, Stasheff Identities, Maurer-Cartan Moduli, & Massey Obstruction
//   (DM4) Coupling Perturbations, Kato-Rellich Stability, Witten Index, & Gap-Closing Phase Transition
//   (DM5) Simultaneous Co-Evolution of (Phi_t, g_t, S_t) Along a Non-Autonomous Flow
//   (DM6) Quantum BV Action Deformations & 1-Loop Counterterm Repair vs. Irreparable Fujikawa Anomalies
//   (DM7) Topology-Changing Action Surgery, SNF Torsion Birth, Cobordism Balance, & Landauer Cost
//   (DM8) End-to-End Perturbed Formalism Verification & Live cic_kernel Parity (5/5)

#include <ploke/lean_field.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

using namespace ploke::lean_field::deform;

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // (DM1) Four-Tier Evolutionary Perturbation Survival Hierarchy
  // =========================================================================
  {
    const PerturbationSurvivalReport dm1 = run_perturbation_survival_hierarchy();
    s.require("DM1 Four evolutionary tiers evaluated with strict monotone nesting 6 -> 5 -> 3 -> 2",
              dm1.strict_monotone_nesting_verified && dm1.tiers.size() == 4U &&
                  dm1.surviving_counts == std::array<std::size_t, 4>{6U, 5U, 3U, 2U});
    s.check("DM1 Tier1 FieldPerturbation max surviving drift",
            *std::max_element(dm1.tiers[0U].invariant_drifts.begin(),
                              dm1.tiers[0U].invariant_drifts.end()),
            1e-14);
    s.require("DM1 Tier2 CouplingPerturbation breaks BPS_Ground_Zero while preserving 5 invariants",
              !dm1.tiers[1U].invariant_survives[0U] && dm1.tiers[1U].invariant_drifts[0U] > 0.05 &&
                  dm1.tiers[1U].invariant_survives[1U] && dm1.tiers[1U].invariant_survives[2U] &&
                  dm1.tiers[1U].invariant_survives[3U] && dm1.tiers[1U].invariant_survives[4U] &&
                  dm1.tiers[1U].invariant_survives[5U]);
    s.require("DM1 Tier3 ActionDeformation preserves SNF/Wilson, BV CME, and Cobordism (3/6)",
              !dm1.tiers[2U].invariant_survives[0U] && !dm1.tiers[2U].invariant_survives[1U] &&
                  !dm1.tiers[2U].invariant_survives[2U] && dm1.tiers[2U].invariant_survives[3U] &&
                  dm1.tiers[2U].invariant_survives[4U] && dm1.tiers[2U].invariant_survives[5U]);
    s.require("DM1 Tier4 TopologySurgery breaks SNF/Wilson while preserving BV CME & Cobordism (2/6)",
              !dm1.tiers[3U].invariant_survives[3U] && dm1.tiers[3U].invariant_drifts[3U] >= 3.0 &&
                  dm1.tiers[3U].invariant_survives[4U] && dm1.tiers[3U].invariant_survives[5U]);
  }

  // =========================================================================
  // (DM2) Barnich-Henneaux BV Action Deformation Theory
  // =========================================================================
  {
    const BarnichHenneauxReport dm2 = run_barnich_henneaux_deformations();
    s.check("DM2 Base CME ||(S_0, S_0)_BV||_inf", dm2.base_cme_err, 1e-15);
    s.check("DM2 Cochain nilpotency ||D_0 D_{-1}||_inf", dm2.cochain_d_sq_err, 1e-15);

    // Case A: Trivial coboundary S_1 = s_0(Psi)
    s.check("DM2 Case A coboundary cocycle ||s_0 S_1||_inf", dm2.caseA_s0_S1_err, 1e-15);
    s.check("DM2 Case A dist(S_1, im s_0)", dm2.caseA_dist_to_im_s0, 1e-14);
    s.check("DM2 Case A canonical transform max CME residual", dm2.caseA_max_cme_err, 1e-15);
    s.check("DM2 Case A canonical transform max observable drift", dm2.caseA_max_obs_drift, 1e-15);

    // Case B: Unobstructed genuine H^0 cocycle
    s.check("DM2 Case B cocycle ||s_0 S_1||_inf", dm2.caseB_s0_S1_err, 1e-15);
    s.check("DM2 Case B vanishing H^1 obstruction dist((1/2)(S_1,S_1), im s_0)",
            dm2.caseB_obstruction_dist, 1e-14);
    s.check("DM2 Case B all-orders Maurer-Cartan max ||(S(eps), S(eps))||_inf",
            dm2.caseB_max_cme_err, 1e-15);
    s.require("DM2 Case B non-exact H^0 class (dist>0.5), non-zero (S_1,S_1), coupling shift > 0.5",
              dm2.caseB_dist_to_im_s0 > 0.5 && dm2.caseB_half_bracket_norm > 0.5 &&
                  dm2.caseB_coupling_shift_at_1 > 0.5 && dm2.caseB_sweep.size() == 6U);

    // Case C: H^1-obstructed deformation
    s.check("DM2 Case C 1st-order soundness ||s_0 S_1^{obs}||_inf", dm2.caseC_s0_S1_err, 1e-15);
    s.check("DM2 Case C quadratic scaling |min_res - c_obs eps^2|",
            dm2.caseC_max_quadratic_fit_err, 1e-14);
    s.require("DM2 Case C positive H^1 obstruction c_obs = 1.0 and all three cases verified",
              std::fabs(dm2.caseC_h1_obstruction_c_obs - 1.0) <= 1e-14 &&
                  dm2.caseC_sweep.size() == 5U && dm2.all_three_cases_verified);
  }

  // =========================================================================
  // (DM3) L_infinity Homotopy Algebras & Maurer-Cartan Moduli Space M_MC
  // =========================================================================
  {
    const LInftyModuliReport dm3 = run_linfty_maurer_cartan_moduli();
    s.check("DM3 Stasheff n=1 ||l_1^2||_inf", dm3.stasheff_n1_l1_sq_err, 1e-15);
    s.check("DM3 Stasheff n=2 Leibniz ||l_1 l_2 - l_2 l_1||_inf", dm3.stasheff_n2_leibniz_err,
            1e-15);
    s.check("DM3 Stasheff n=3 Homotopy Jacobi ||Jac(l_2) + l_1 l_3 + l_3 l_1||_inf",
            dm3.stasheff_n3_homotopy_jac_err, 1e-15);
    s.check("DM3 Stasheff n=4 ||b_2 o b_3 + b_3 o b_2||_inf", dm3.stasheff_n4_l2_l3_err, 1e-15);
    s.check("DM3 Stasheff n=5 ||b_3 o b_3||_inf", dm3.stasheff_n5_l3_l3_err, 1e-15);
    s.check("DM3 11-point curved Maurer-Cartan curve max residual", dm3.max_mc_err, 1e-15);
    s.check("DM3 Ternary Massey obstruction l_1(x_1)", dm3.massey_l1_err, 1e-15);
    s.check("DM3 Ternary Massey obstruction l_2(x_1, x_1)", dm3.massey_l2_err, 1e-15);
    s.check("DM3 Ternary Massey cubic scaling |dist - eps^3|", dm3.massey_max_cubic_fit_err,
            1e-14);
    s.require("DM3 Non-trivial Jacobi defect repaired by l_3, curve needs l_3, Massey dist = 1.0",
              dm3.raw_jacobi_l2_defect >= 1.0 - 1e-12 && dm3.mc_curve.size() == 11U &&
                  dm3.max_binary_dgla_defect >= 1.0 - 1e-12 &&
                  std::fabs(dm3.massey_l3_dist_to_im_l1 - 1.0) <= 1e-14 &&
                  dm3.all_linfty_checks_verified);
  }

  // =========================================================================
  // (DM4) Coupling Perturbations, Kato-Rellich, Witten Index, & Gap Transition
  // =========================================================================
  {
    const WittenGapTransitionReport dm4 = run_witten_index_gap_transition();
    s.check("DM4 All 4 valid BPS states remain at exact E=0 across 21 lambdas",
            dm4.max_valid_energy_all, 1e-14);
    s.check("DM4 Soft doublet analytic gap max |E_soft(lambda) - (1-lambda)^2|",
            dm4.max_gap_analytic_err, 1e-13);
    s.check("DM4 Jacobi eigen-reconstruction max ||H V - V E||_F", dm4.max_eigen_recon_err, 1e-12);
    s.check("DM4 Exact gap collapse at critical lambda_c = 1.0", dm4.critical_gap_at_lambda_c,
            1e-14);
    s.require("DM4 Subcritical dim ker=4, Kato-Rellich holds, chi diverges (>2000), jump 4 -> 6 at lc=1",
              dm4.sweep.size() == 21U && dm4.all_subcritical_dim_ker_eq_4 &&
                  dm4.all_kato_rellich_bounds_hold &&
                  dm4.susceptibility_strictly_diverging_to_lc && dm4.critical_ker_dim == 6U &&
                  dm4.max_subcritical_chi >= 2499.9 && dm4.all_dm4_checks_verified);
  }

  // =========================================================================
  // (DM5) Simultaneous Co-Evolution of (Phi_t, g_t, S_t)
  // =========================================================================
  {
    const CoevolutionFlowReport dm5 = run_simultaneous_coevolution_flow();
    s.check("DM5 Co-evolution max CME residual ||(S_t, S_t)_BV||_inf", dm5.max_cme_err, 1e-14);
    s.check("DM5 Co-evolution max quantum BV Laplacian ||Delta_BV S_t||_inf",
            dm5.max_bv_laplacian_err, 1e-14);
    s.check("DM5 Co-evolution max Dirac constraint ||chi(t)||_2", dm5.max_dirac_err, 1e-14);
    s.check("DM5 Co-evolution RK4 Dirac shadow cross-check", dm5.max_dirac_rk4_shadow_err, 1e-10);
    s.check("DM5 Co-evolution max U(1) Ward charge residual", dm5.max_ward_err, 1e-14);
    s.check("DM5 Co-evolution max 't Hooft anomaly matching error", dm5.max_thooft_err, 1e-14);
    s.check("DM5 Co-evolution logistic RG RK4 vs exact analytic g(t)", dm5.max_g_analytic_err,
            1e-10);
    s.require("DM5 All three layers evolve O(1) while invariants lock & off-manifold fails strongly",
              dm5.trajectory.size() == 21U && dm5.field_displacement_l2 > 0.5 &&
                  dm5.coupling_growth_ratio > 5.0 && dm5.action_displacement_l2 > 0.8 &&
                  dm5.final_off_manifold_cme_err > 1.5 && dm5.all_coevolution_invariants_locked);
  }

  // =========================================================================
  // (DM6) Quantum BV Deformations & 1-Loop Counterterm Repair vs. Fujikawa Anomaly
  // =========================================================================
  {
    const QuantumBvCountertermReport dm6 = run_quantum_bv_counterterm_audit(1.0);
    s.check("DM6 Regime 1 Unimodular max QME residual", dm6.unimodular.max_repaired_qme_err, 1e-15);
    s.check("DM6 Regime 2 Exact counterterm distance dist(Delta_BV S_1, im s_0)",
            dm6.counterterm_repair.min_irreparable_slope, 1e-14);
    s.check("DM6 Regime 2 Repaired full nonlinear QME residual",
            dm6.counterterm_repair.max_repaired_qme_err, 1e-15);
    s.require("DM6 Regime 2 raw anomaly c_1 = 1.0 repaired to 0; Regime 3 irreparable c_irr = 1.0",
              std::fabs(dm6.counterterm_repair.anomaly_slope_c - 1.0) <= 1e-14 &&
                  std::fabs(dm6.irreparable_fujikawa.min_irreparable_slope - 1.0) <= 1e-14 &&
                  dm6.irreparable_fujikawa.sweep.back().classical_cme_err <= 1e-15 &&
                  dm6.irreparable_fujikawa.sweep.back().min_irreparable_dist > 0.99 &&
                  dm6.all_three_quantum_regimes_verified);
  }

  // =========================================================================
  // (DM7) Topology-Changing Action Surgery & Cobordism Index Balance
  // =========================================================================
  {
    const TopologySurgeryReport dm7 = run_topology_surgery_cobordism();
    s.require("DM7 Exact d_1 d_2 == 0 and exact Cobordism Euler-Poincare balance across all 4 steps",
              dm7.snapshots.size() == 5U && dm7.transitions.size() == 4U &&
                  dm7.max_boundary_sq_err == 0 && dm7.max_cobordism_residual == 0 &&
                  dm7.torsion_birth_z2_verified && dm7.all_surgery_stages_verified);
    s.check("DM7 Total Landauer surgery entropy cost |Q_tot - 6 ln 2|",
            std::fabs(dm7.total_landauer_cost_kBT - 6.0 * std::numbers::ln2), 1e-14);
  }

  // =========================================================================
  // (DM8) End-to-End Perturbed Formalism Verification & Live cic_kernel Parity
  // =========================================================================
  {
    const PerturbedFormalismReport dm8 = run_e2e_perturbed_formalism_verification();
    s.require("DM8 All 5 perturbed formalism benchmarks achieve 5/5 (100%) live cic_kernel parity",
              dm8.all_five_benchmarks_verified && dm8.total_benchmarks == 5U &&
                  dm8.parity_matches == 5U);
    for (const auto& b : dm8.benchmarks) {
      s.require("DM8 Benchmark parity: " + b.benchmark_name, b.parity_match, b.diagnostic_summary);
    }
  }

  return s.done();
}
