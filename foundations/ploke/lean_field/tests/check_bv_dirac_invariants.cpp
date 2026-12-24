// Comprehensive deterministic C++20 verification suite for ADR 0220
// (ploke::lean_field::bv_dirac_invariants.hpp, Suites FV1-FV8):
//   (FV1) Four-Locus Separation & Pairwise Irreducibility Atlas
//   (FV2) Dirac-Bergmann Constrained Symplectic Mechanics (6D & 8D coupled systems)
//   (FV3) Field-Dependent Couplings & BPS Ground-State Verification Hamiltonian
//   (FV4) Batalin-Vilkovisky (BV) Antifield Algebra, CME, Cohomology, & Quantum Anomaly
//   (FV5) Coupling-Space RG Non-Renormalization & 't Hooft Anomaly Matching
//   (FV6) Vacuum Stability (|-/- False), Girard's Paradox Collapse, & Chronology Protection
//   (FV7) Non-Local Topological Observables: Wilson Loops, SNF Torsion, & pi_0 Sector Barriers
//   (FV8) End-to-End Field-Theoretic Verification Benchmarks with Live CIC Kernel Parity

#include <ploke/lean_field.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

using namespace ploke::lean_field;

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // (FV1) Four-Locus Separation & Pairwise Irreducibility Atlas
  // =========================================================================
  {
    const FourLocusAtlasReport atlas = run_four_locus_separation_atlas();
    const double base_max = std::max({atlas.sound_baseline.ward_symmetry_err,
                                      atlas.sound_baseline.dirac_coupling_err,
                                      atlas.sound_baseline.top_holonomy_err,
                                      atlas.sound_baseline.chronology_bv_err});
    s.check("FV1 SoundBaseline max four-locus residual", base_max, 1e-14);
    s.require("FV1 SoundBaseline passes all four loci", atlas.sound_baseline.all_four_pass);
    s.require("FV1 Four-locus pairwise irreducibility 4x4 diagonal matrix verified",
              atlas.pairwise_irreducibility_verified && atlas.adversarial_witnesses.size() == 4U);

    // Explicit numerical checks on each single-locus adversarial witness.
    const auto& w_coup = atlas.adversarial_witnesses[0];
    const auto& w_top = atlas.adversarial_witnesses[1];
    const auto& w_sym = atlas.adversarial_witnesses[2];
    const auto& w_chr = atlas.adversarial_witnesses[3];

    const double expected_pi12_gap = 2.0 * (1.0 - std::cos(std::numbers::pi / 12.0));
    s.check("FV1 SymmetryOnly_CouplingFail |dirac_err - 1.0|",
            std::fabs(w_coup.dirac_coupling_err - 1.0), 1e-14);
    s.check("FV1 CouplingOnly_TopologyFail |top_err - 2(1-cos(pi/12))|",
            std::fabs(w_top.top_holonomy_err - expected_pi12_gap), 1e-14);
    s.require("FV1 TopologyOnly_SymmetryFail ward_err > 0.25 and 3 other loci <= 1e-14",
              w_sym.ward_symmetry_err > 0.25 && w_sym.dirac_coupling_err <= 1e-14 &&
                  w_sym.top_holonomy_err <= 1e-14 && w_sym.chronology_bv_err <= 1e-14 &&
                  w_sym.failing_locus == "symmetry_ward");
    s.require("FV1 LocalOnly_ChronologyBvFail chrono_bv_err > 0.5 and 3 other loci <= 1e-14",
              w_chr.chronology_bv_err > 0.5 && w_chr.ward_symmetry_err <= 1e-14 &&
                  w_chr.dirac_coupling_err <= 1e-14 && w_chr.top_holonomy_err <= 1e-14 &&
                  w_chr.failing_locus == "chronology_bv");
  }

  // =========================================================================
  // (FV2) Dirac-Bergmann Constrained Symplectic Mechanics (6D & 8D)
  // =========================================================================
  {
    const DiracDualSweepReport sweep = run_dirac_constraint_suite();
    const auto& d6 = sweep.minimal_6d;
    const auto& d8 = sweep.coupled_8d;

    s.check("FV2 6D DepVec |det(M) - 1.0|", std::fabs(d6.det_M - 1.0), 1e-14);
    s.check("FV2 6D DepVec ||M M^-1 - I||_inf", d6.M_inv_err, 1e-14);
    s.check("FV2 6D DepVec antisymmetry ||D + D^T||_inf", d6.antisymmetry_err, 1e-15);
    s.check("FV2 6D DepVec constraint annihilation max |{chi, z}_D|",
            d6.constraint_annihilation_err, 1e-15);
    s.check("FV2 6D DepVec quadratic Jacobi identity residual", d6.jacobi_max_err, 1e-14);
    s.check("FV2 6D DepVec gauge invariance |{O_phys, phi_1}_D|",
            std::fabs(d6.gauge_variation_O_phys), 1e-15);
    s.check("FV2 6D DepVec raw coordinate shift |{q2, phi_1}_D - 1|",
            std::fabs(d6.gauge_variation_raw_coord - 1.0), 1e-15);
    s.require("FV2 6D DepVec rank drop 6 -> 4 & Dirac twists naive Poisson leak",
              d6.rank_J == 6U && d6.rank_D == 4U && d6.naive_poisson_constraint_leak > 1.0 &&
                  d6.first_class_vs_second_class_dirac_err <= 1e-15 &&
                  d6.all_dirac_axioms_verified);

    s.check("FV2 8D Coupled 2-pair |det(M) - 9/16|", std::fabs(d8.det_M - 0.5625), 1e-14);
    s.check("FV2 8D Coupled 2-pair ||M M^-1 - I||_inf", d8.M_inv_err, 1e-14);
    s.check("FV2 8D Coupled 2-pair antisymmetry ||D + D^T||_inf", d8.antisymmetry_err, 1e-15);
    s.check("FV2 8D Coupled 2-pair constraint annihilation max |{chi, z}_D|",
            d8.constraint_annihilation_err, 1e-15);
    s.check("FV2 8D Coupled 2-pair quadratic Jacobi identity residual", d8.jacobi_max_err, 1e-14);
    s.require("FV2 8D Coupled 2-pair rank drop 8 -> 4 & gauge invariance verified",
              d8.rank_J == 8U && d8.rank_D == 4U &&
                  std::fabs(d8.gauge_variation_O_phys) <= 1e-15 &&
                  std::fabs(d8.gauge_variation_raw_coord - 1.0) <= 1e-15 &&
                  sweep.both_systems_verified);
  }

  // =========================================================================
  // (FV3) BPS Ground-State Verification Hamiltonian & Thermal Wall
  // =========================================================================
  {
    const BpsAuditReport bps = audit_bps_thermal_wall();
    s.check("FV3 BPS Hamiltonian symmetry ||H - H^T||_F", bps.symmetry_err, 1e-14);
    s.check("FV3 BPS Jacobi eigen-reconstruction ||H V - V E||_F", bps.eigen_recon_err, 1e-13);
    s.check("FV3 BPS valid ground-state max energy", bps.max_valid_energy, 1e-14);
    s.check("FV3 BPS exact verification mass gap |Delta E - 1.0|",
            std::fabs(bps.mass_gap_delta_E - 1.0), 1e-13);

    double max_scale_err = 0.0;
    for (const auto& sp : bps.stiffness_sweep) {
      max_scale_err = std::max(max_scale_err, sp.gap_scaling_err);
    }
    s.check("FV3 BPS stiffness scaling max |Delta E(lambda) - lambda|", max_scale_err, 1e-13);

    bool thermal_monotone = true;
    for (std::size_t i = 1U; i < bps.thermal_wall.size(); ++i) {
      if (bps.thermal_wall[i].P_false_exact >= bps.thermal_wall[i - 1U].P_false_exact) {
        thermal_monotone = false;
      }
    }
    s.require("FV3 BPS dim(ker H)=4, Dirac ablation collapses gap, Gibbs bound holds for all beta",
              bps.zero_ground_dim == 4U && bps.ablated_no_dirac_gap <= 1e-14 &&
                  bps.thermal_wall.size() == 8U && thermal_monotone &&
                  bps.thermal_wall.back().P_false_exact < 1e-7 && bps.all_bps_checks_verified);
  }

  // =========================================================================
  // (FV4) Batalin-Vilkovisky (BV) Antifield Algebra, CME, & Higher Homotopies
  // =========================================================================
  {
    const BvAntifieldReport bv = audit_bv_antifield_algebra();
    s.check("FV4 Reducible BV Classical Master Equation ||(S_BV, S_BV)||_inf",
            bv.reducible_cme_err, 1e-15);
    s.check("FV4 Sound unimodular BV Laplacian ||Delta_BV S_BV||_inf",
            bv.reducible_sound_laplacian_err, 1e-15);
    s.check("FV4 Classical BV differential nilpotency max ||s_BV^2(x)||_inf",
            bv.s_bv_nilpotency_err, 1e-15);
    s.check("FV4 BV Laplacian nilpotency ||Delta_BV^2(FG)||_inf",
            bv.delta_sq_nilpotency_err, 1e-15);
    s.check("FV4 BV Leibniz-antibracket identity residual", bv.bv_leibniz_identity_err, 1e-15);
    s.check("FV4 Cochain differential ||d_{k+1} d_k||_inf", bv.cochain_d_sq_err, 1e-15);
    s.check("FV4 Non-Abelian so(3) CME ||(S_so3, S_so3)||_inf", bv.so3_cme_err, 1e-15);
    s.check("FV4 Non-Abelian so(3) nilpotency max ||s_BV^2||_inf",
            bv.so3_s_bv_nilpotency_err, 1e-15);

    double max_anom_fit = 0.0;
    for (const auto& pt : bv.anomaly_sweep) {
      max_anom_fit = std::max(max_anom_fit, pt.linear_fit_err);
    }
    s.check("FV4 Quantum BV anomaly linear law |Delta_BV S(alpha) - 2 alpha|",
            max_anom_fit, 1e-14);
    s.require("FV4 Betti cohomology dim H^0(s_BV)=1 collapses 3 proof reps & syzygy kills H^-2/H^+1",
              bv.dim_H_minus3 == 0U && bv.dim_H_minus2 == 0U && bv.dim_H_minus1 == 1U &&
                  bv.dim_H_0 == 1U && bv.dim_H_plus1 == 0U && bv.dim_H_plus2 == 0U &&
                  bv.anomaly_sweep.size() == 5U && bv.all_bv_axioms_verified);
  }

  // =========================================================================
  // (FV5) Coupling-Space RG Non-Renormalization & 't Hooft Anomaly Matching
  // =========================================================================
  {
    const RgNonRenormalizationReport rg = audit_rg_nonrenormalization_and_thooft();
    s.check("FV5 Sound submanifold max Dirac violation drift across 6 scales",
            rg.max_dirac_viol_drift, 1e-15);
    s.check("FV5 Sound submanifold max BV anomaly drift across 6 scales",
            rg.max_bv_anom_drift, 1e-15);
    s.check("FV5 Sound submanifold max Ward residual across 6 RG scales",
            rg.max_ward_residual, 1e-15);
    s.check("FV5 't Hooft anomaly matching max |A_IR(k) - A_UV| across all UV charges",
            rg.max_thooft_matching_err, 1e-15);
    s.require("FV5 Macro grows >=5.4x, L compresses 1600 -> <=280, UV Dirac fault amplifies",
              rg.sound_flow.size() == 6U && rg.macro_growth_factor >= 5.4 &&
                  rg.final_derivation_len <= 280.0 && rg.perturbed_dirac_ir > 2.0 * rg.perturbed_dirac_uv &&
                  rg.thooft_trajectories.size() == 4U && rg.nonrenormalization_and_thooft_verified);
  }

  // =========================================================================
  // (FV6) Vacuum Stability (|-/- False), Girard's Paradox, & Chronology
  // =========================================================================
  {
    const VacuumStabilityAndChronologyAudit vac = audit_vacuum_stability_and_chronology();
    const auto& r_cic = vac.regimes[0];
    const auto& r_pos = vac.regimes[1];
    const auto& r_gir = vac.regimes[2];
    const auto& r_neg = vac.regimes[3];

    s.check("FV6 Stratified CIC nilpotent ||A^4||_inf", r_cic.nilpotent_A4_norm, 1e-15);
    s.check("FV6 Stratified CIC spectral radius rho(A)", r_cic.spectral_radius, 1e-14);
    s.check("FV6 StrictlyPositive Nat/List spectral radius rho(A)", r_pos.spectral_radius, 1e-14);
    s.check("FV6 Girard Type:Type |rho(A) - 1.0|", std::fabs(r_gir.spectral_radius - 1.0), 1e-13);
    s.check("FV6 NegativePolarity BadInductive |rho(A) - 1.0|",
            std::fabs(r_neg.spectral_radius - 1.0), 1e-13);
    s.require("FV6 Consistent regimes stable/acyclic/gapped vs Girard & NegativePolarity collapse",
              vac.consistent_vs_paradox_separated && r_gir.V_at_R10 < -1000.0 &&
                  r_neg.V_at_R10 < -1000.0 && r_gir.min_cycle_length == 1U &&
                  r_neg.min_cycle_length == 2U && r_neg.min_cycle_polarity == -1);
  }

  // =========================================================================
  // (FV7) Non-Local Topological Observables: Wilson Loops, Torsion, & Sectors
  // =========================================================================
  {
    const TopologicalWilsonAudit top = audit_topological_wilson_and_sectors();
    double max_gauge_err = 0.0;
    double max_analytic_err = 0.0;
    for (const auto& wc : top.wilson_cases) {
      max_gauge_err = std::max(max_gauge_err, wc.gauge_invariance_err);
      max_analytic_err = std::max(max_analytic_err, std::fabs(wc.wilson_before - wc.expected_wilson));
    }
    s.check("FV7 SO(2) & S_3 Wilson loop exact local gauge invariance |W' - W|",
            max_gauge_err, 1e-14);
    s.check("FV7 SO(2) & S_3 Wilson loop exact analytic trace match", max_analytic_err, 1e-14);
    s.check("FV7 Disconnected Godel sector max perturbative reach (k=1..10)",
            top.sector_barrier.max_pert_reach, 1e-15);
    s.require("FV7 Wilson coherence separation, RP2 Z/2 & Moore Z/3 gauge-invariant torsion, pi_0 jump",
              top.all_topological_checks_verified && top.wilson_cases.size() == 5U &&
                  top.wilson_cases[0].globally_coherent && !top.wilson_cases[1].globally_coherent &&
                  !top.wilson_cases[2].globally_coherent && top.wilson_cases[3].globally_coherent &&
                  !top.wilson_cases[4].globally_coherent &&
                  top.torsion_cases.size() == 2U &&
                  top.sector_barrier.pert_reach_by_order.size() == 10U);
  }

  // =========================================================================
  // (FV8) End-to-End Field-Theoretic Verification Benchmarks (CIC Parity)
  // =========================================================================
  {
    const EndToEndFieldVerifier e2e = run_end_to_end_field_verification();
    s.require("FV8 All 5 end-to-end tasks achieve 100% CIC kernel <-> field verifier parity",
              e2e.all_five_tasks_verified && e2e.total_tasks == 5U && e2e.parity_matches == 5U);
    for (const auto& t : e2e.tasks) {
      s.require("FV8 Task parity: " + t.task_name, t.parity_match, t.diagnostic_summary);
    }
  }

  return s.done();
}
