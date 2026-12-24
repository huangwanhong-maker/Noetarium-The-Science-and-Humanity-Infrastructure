// Comprehensive deterministic C++20 verification suite for ADR 0221
// (ploke::lean_field::phys_proof, physical_proof_engines.hpp, Suites DP1-DP8):
//   (DP1) Eight-Class Substrate Adequacy & Obstruction Atlas
//   (DP2) Analog Gradient / Langevin / Ising BPS Proof Relaxer
//   (DP3) Molecular CRN & DNA Polymer-Tethered Proof Engine
//   (DP4) Photonic / Optical Interferometric Holonomy & Non-Local Proof Engine
//   (DP5) Fluid-Morphological & Neuromorphic Spiking Proof Engines
//   (DP6) Closed Adiabatic Quantum & Open-Quantum GKSL/Lindblad DFS Proof Engines
//   (DP7) Energy-Time-Error Pareto Frontier & Readout Crossover Across All 8 Substrates
//   (DP8) Hybrid Physical-Discovery + Zero-Error de Bruijn Kernel Architecture

#include <ploke/lean_field.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>

using namespace ploke::lean_field;
using namespace ploke::lean_field::phys_proof;

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // (DP1) Eight-Class Substrate Adequacy & Obstruction Atlas
  // =========================================================================
  {
    const SubstrateAdequacyAtlas atlas = run_substrate_adequacy_atlas();
    s.require("DP1 All 8 dynamical-system classes profiled with exact rational scores",
              atlas.profiles.size() == 8U && atlas.atlas_verified);
    s.require("DP1 No single substrate hits all 6 native criteria & no continuous class is T=0 exact",
              atlas.no_single_substrate_hits_all_six &&
                  atlas.no_continuous_substrate_zero_error &&
                  atlas.max_single_substrate_native_count < 6U);
    s.require("DP1 All 8 substrate profiles pairwise distinct (min L1 >= 1)",
              atlas.all_eight_profiles_distinct && atlas.min_offdiag_separation_l1 >= 1);
    s.require("DP1 Hybrid unions cover all 6 criteria natively (12/12)",
              atlas.hybrid_covers_all_six_native &&
                  atlas.every_criterion_realized_natively_by_some_class);
    s.check("DP1 DiscreteAutomaton exact rational score |9/12 - 0.75|",
            std::fabs(atlas.profiles[0U].rational_score - 0.75), 1e-15);
    s.check("DP1 OpenQuantumLindbladDFS exact rational score |9/12 - 0.75|",
            std::fabs(atlas.profiles[7U].rational_score - 0.75), 1e-15);
  }

  // =========================================================================
  // (DP2) Analog Gradient / Langevin / Ising BPS Proof Relaxer
  // =========================================================================
  {
    const AnalogBpsRelaxerReport dp2 = run_analog_bps_relaxer();
    s.check("DP2 BPS verification mass gap |Delta E - 1.0|",
            std::fabs(dp2.mass_gap_delta_E - 1.0), 1e-13);
    s.check("DP2 Initial valid fidelity |F_valid(0) - 1/9|",
            std::fabs(dp2.initial_valid_fidelity - (1.0 / 9.0)), 1e-14);
    s.check("DP2 Max RK4 vs closed-form spectral L2 error over t in [0, 10]",
            dp2.max_rk4_vs_exact_err, 1e-7);
    s.check("DP2 Asymptotic exponential decay rate |rate - 2 Delta E_err|",
            dp2.decay_rate_err, 5e-3);
    s.check("DP2 Double-well trap local minimum energy |E_trap - 4/3|",
            std::fabs(dp2.trap_final_energy - (4.0 / 3.0)), 1e-10);
    s.check("DP2 Valid-basin relaxation global minimum |E_valid - 0|",
            std::fabs(dp2.valid_basin_final_energy), 1e-12);
    s.require("DP2 Final F_valid > 0.999999, exp bound holds, trap & thermal dilemma verified",
              dp2.bps_trajectory.size() == 11U && dp2.final_valid_fidelity > 0.999999 &&
                  dp2.final_energy < 1e-6 && dp2.exp_bound_holds_all_times &&
                  dp2.gradient_trapping_demonstrated && dp2.thermal_tradeoff.size() == 7U &&
                  dp2.escape_vs_soundness_dilemma_verified && dp2.all_dp2_checks_verified);
  }

  // =========================================================================
  // (DP3) Molecular CRN & DNA Polymer-Tethered Proof Engine
  // =========================================================================
  {
    const MolecularCrnReport dp3 = run_molecular_crn_proof_engine();
    s.check("DP3 Well-mixed bosonic distinguishability (exact 0 collision)",
            dp3.bosonic_distinguishability, 1e-15);
    s.check("DP3 Well-mixed stoichiometric U(1) charge conservation residual",
            dp3.max_u1_stoich_conservation_err, 1e-15);
    s.check("DP3 1D polymer Cuntz-Toeplitz isometry ||L_i* L_j - delta_ij I||",
            dp3.cuntz_isometry_err, 1e-14);
    s.check("DP3 1D polymer Cuntz resolution ||sum L_i L_i* + P_vac - I||",
            dp3.cuntz_resolution_err, 1e-14);
    s.check("DP3 1D polymer order distinguishability |dist - 1.0|",
            std::fabs(dp3.polymer_order_distinguishability - 1.0), 1e-15);
    s.check("DP3 1D polymer decoy leakage (exact 0)", dp3.polymer_decoy_leakage, 1e-15);
    s.check("DP3 Autocatalytic RK4 vs exact analytical logistic error",
            dp3.autocat_rk4_vs_analytic_err, 1e-9);
    s.check("DP3 Autocatalytic mass conservation |(S+P) - 1|",
            dp3.autocat_mass_conservation_err, 1e-15);
    s.require("DP3 Bosonic collision=1 vs polymer=0, 7-point steric sweep, autocatalytic gain > 3x",
              dp3.bosonic_false_collision_rate == 1.0 && dp3.polymer_false_collision_rate == 0.0 &&
                  dp3.steric_sweep.size() == 7U &&
                  std::fabs(dp3.steric_sweep.back().mismatch_suppression - std::exp(-15.0)) <= 1e-15 &&
                  dp3.autocatalytic_gain > 3.4 && dp3.peak_rate_gain > 3.5 &&
                  dp3.all_dp3_checks_verified);
  }

  // =========================================================================
  // (DP4) Photonic / Optical Interferometric Holonomy & Non-Local Engine
  // =========================================================================
  {
    const PhotonicHolonomyReport dp4 = run_photonic_holonomy_engine();
    s.check("DP4 Interferometer Ward photon-number conservation |I_out + I_dark - 1|",
            dp4.max_ward_intensity_err, 1e-14);
    s.check("DP4 SO(2) Wilson loop parity |W(theta) - 2(1 - 2 I_dark)|",
            dp4.max_wilson_parity_err, 1e-14);
    s.check("DP4 Coherent diamond (theta=0) dark-port intensity", dp4.coherent_I_dark, 1e-15);
    s.check("DP4 Frustrated diamond (theta=pi/3) |I_dark - 0.25|",
            std::fabs(dp4.frustrated_I_dark - 0.25), 1e-14);
    s.check("DP4 Mobius twist (theta=pi) |I_dark - 1.0|",
            std::fabs(dp4.mobius_I_dark - 1.0), 1e-14);
    s.check("DP4 Linear-optics (chi3=0) dependent cross-coupling (exact 0)",
            dp4.linear_optics_cross_term, 1e-15);
    s.check("DP4 WDM vs 3D Manhattan speedup at N=1000 |speedup - 9.9|",
            std::fabs(dp4.wdm_scaling.back().wdm_routing_speedup - 9.9), 1e-13);
    s.require("DP4 8-angle holonomy, 7-point WDM scaling, and 5-point Kerr sweep verified",
              dp4.holonomy_sweep.size() == 8U && dp4.wdm_scaling.size() == 7U &&
                  dp4.kerr_sweep.size() == 5U && dp4.linear_optics_obstruction_verified &&
                  dp4.all_dp4_checks_verified);
  }

  // =========================================================================
  // (DP5) Fluid-Morphological & Neuromorphic Spiking Proof Engines
  // =========================================================================
  {
    const FluidAndSpikingReport dp5 = run_fluid_and_spiking_engines();
    s.check("DP5 Fluid-morphological initial geodesic flux |Q_geo(0) - 1/3|",
            std::fabs(dp5.fluid.initial_geodesic_share - (1.0 / 3.0)), 1e-14);
    s.check("DP5 Fluid-morphological exact Kirchhoff/Ward conservation residual",
            dp5.fluid.max_kirchhoff_err, 1e-15);
    s.require("DP5 Fluid reinforces geodesic (>0.90), prunes malformed (<0.02), reduces dissipation",
              dp5.fluid.trajectory.size() == 21U && dp5.fluid.final_geodesic_share > 0.90 &&
                  dp5.fluid.final_malformed_share < 0.02 &&
                  dp5.fluid.final_viscous_dissipation < dp5.fluid.initial_viscous_dissipation &&
                  dp5.fluid.laminar_regime_verified && dp5.fluid.fluid_morphological_verified);

    s.check("DP5 Neuromorphic spike-timing order distinguishability |dist - 1.0|",
            std::fabs(dp5.spiking.spike_order_distinguishability - 1.0), 1e-15);
    s.check("DP5 Neuromorphic matched App(f,a,b) peak voltage |V - 3.0|",
            std::fabs(dp5.spiking.peak_voltage_matched_ab - 3.0), 1e-15);
    s.check("DP5 Neuromorphic swapped App(f,b,a) peak voltage |V - 1.75|",
            std::fabs(dp5.spiking.peak_voltage_swapped_ba - 1.75), 1e-15);
    s.require("DP5 Spiking verifies add_2_3_eq_5, rejects off-by-one & Girard cycle, sparse 9/144",
              dp5.spiking.spike_false_collisions == 0U && dp5.spiking.valid_add23_verified &&
                  dp5.spiking.off_by_one_decoy_rejected &&
                  dp5.spiking.girard_cycle_alarm_triggered && dp5.spiking.girard_cycle_rejected &&
                  dp5.spiking.girard_detected_cycle_len == 2U &&
                  dp5.spiking.active_synapses_valid_proof == 9U &&
                  dp5.spiking.event_sparsity_ratio < 0.1 && dp5.all_dp5_checks_verified);
  }

  // =========================================================================
  // (DP6) Closed Adiabatic Quantum & Open-Quantum GKSL/Lindblad DFS Engines
  // =========================================================================
  {
    const QuantumAndLindbladReport dp6 = run_quantum_and_lindblad_dfs_engines();
    s.check("DP6 Adiabatic unitary propagation norm error | ||psi|| - 1 |",
            dp6.adiabatic.max_unitarity_err, 1e-13);
    s.check("DP6 Adiabatic Crank-Nicolson vs midpoint consistency at T=40",
            dp6.adiabatic.time_sweep.back().cn_vs_midpoint_diff, 5e-3);
    s.require("DP6 Adiabatic 21-pt spectrum, Delta_min > 0.35, F_ad(40) > 0.99",
              dp6.adiabatic.spectrum_sweep.size() == 21U &&
                  dp6.adiabatic.time_sweep.size() == 6U &&
                  dp6.adiabatic.min_gap_delta_min > 0.35 &&
                  dp6.adiabatic.time_sweep.back().valid_fidelity > 0.99 &&
                  dp6.adiabatic.adiabatic_verified);

    s.check("DP6 Lindblad exact DFS annihilation ||L_k P_valid||_F",
            dp6.lindblad.dfs_annihilation_err, 1e-15);
    s.check("DP6 Lindblad zero-T RK4 vs analytical population max error",
            dp6.lindblad.max_zero_T_analytic_err, 1e-9);
    s.check("DP6 Lindblad trace conservation |Tr(rho) - 1|",
            dp6.lindblad.max_trace_err, 1e-14);
    s.check("DP6 Lindblad Hermiticity ||rho - rho^dag||_F",
            dp6.lindblad.max_hermiticity_err, 1e-15);
    s.check("DP6 Lindblad finite-bath steady-state detailed balance max error",
            dp6.lindblad.max_thermal_steady_err, 1e-12);
    s.require("DP6 Lindblad purifies 0.20 -> >0.99995, strictly positive (lambda_min >= -1e-15)",
              dp6.lindblad.zero_T_trajectory.size() == 11U &&
                  dp6.lindblad.thermal_sweep.size() == 6U &&
                  dp6.lindblad.final_valid_pop_zero_T > 0.99995 &&
                  dp6.lindblad.min_density_eigenvalue >= -1e-15 &&
                  dp6.lindblad.lindblad_dfs_verified && dp6.all_dp6_checks_verified);
  }

  // =========================================================================
  // (DP7) Energy-Time-Error Pareto Frontier & Readout Crossover
  // =========================================================================
  {
    const SubstrateParetoReport dp7 = run_substrate_pareto_scaling();
    s.check("DP7 CODATA 300K Landauer floor |E_L - 2.870979263976e-21|",
            std::fabs(dp7.landauer_300K_J - 2.870979263976e-21), 1e-26);
    s.require("DP7 All 8 substrates x 6 complexity scales, CMOS unique at N=16, multi-frontier at N=16384",
              dp7.specs.size() == 8U && dp7.slices.size() == 6U &&
                  dp7.cmos_nondominated_at_all_N && dp7.cmos_unique_frontier_at_N16 &&
                  dp7.multi_substrate_frontier_at_N16384 && dp7.all_dp7_checks_verified);
    // Verify FluidMorphological is strictly Pareto-dominated at N=16384 while Photonic & CMOS are non-dominated.
    const auto& last_slice = dp7.slices.back();
    s.require("DP7 At N=16384 CMOS & Photonic non-dominated, FluidMorphological strictly dominated",
              last_slice.points[0U].is_pareto_nondominated &&
                  last_slice.points[3U].is_pareto_nondominated &&
                  !last_slice.points[4U].is_pareto_nondominated);
  }

  // =========================================================================
  // (DP8) Hybrid Physical-Discovery + Zero-Error de Bruijn Kernel Architecture
  // =========================================================================
  {
    const HybridArchitectureReport dp8 = run_hybrid_physical_kernel_architecture();
    s.check("DP8 Hybrid overall false-accept rate (literal 0.0 across 120 corrupted decoys)",
            dp8.overall_hybrid_false_accept_rate, 0.0);
    s.check("DP8 Hybrid overall valid proof recovery rate |rec - 1.0|",
            std::fabs(dp8.overall_valid_recovery_rate - 1.0), 1e-15);
    s.require("DP8 5 substrates x 40 candidates = 200 total, raw leakage > 0, hybrid leakage == 0, speedup > 25x",
              dp8.substrates.size() == 5U && dp8.total_candidates == 200U &&
                  dp8.total_valid == 80U && dp8.total_corrupted == 120U &&
                  dp8.total_raw_false_accepted > 0U && dp8.total_hybrid_false_accepted == 0U &&
                  dp8.total_hybrid_valid_accepted == 80U && dp8.mean_net_search_speedup > 25.0 &&
                  dp8.zero_soundness_leakage_verified && dp8.all_dp8_checks_verified);
    for (const auto& sub : dp8.substrates) {
      s.require("DP8 Substrate zero leakage & 100% valid recovery: " + sub.name,
                sub.raw_false_accepted > 0U && sub.hybrid_false_accepted == 0U &&
                    sub.hybrid_valid_accepted == 16U && sub.kernel_rejected_count == 24U &&
                    sub.four_locus_rejected_count == 24U && sub.net_search_speedup > 10.0);
    }
  }

  return s.done();
}
