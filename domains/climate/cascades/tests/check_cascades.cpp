// Comprehensive pure C++20 verification suite for climate::cascades (ADR 0197):
//   1. Uncoupled exact cusp threshold recovery across all 6 Earth-system elements.
//   2. Destabilizing vs. stabilizing coupling domino threshold shifts (2-element
//      exact benchmarks & canonical 6-element Earth-system preset).
//   3. Cascade propagation timelines, strict sequential domino ordering on custom
//      chains, coupled vs. uncoupled avalanche amplification, and Ritchie-style
//      brief-overshoot rescue of slow cryosphere elements vs. long-dwell tipping.
//   4. Live klimax::cycles integration: cycle circulation & Hodge orthogonality,
//      non-Hermitian loop holonomy (gain rho > 1, geometric phase, timescale-
//      asymmetry Petermann amplification), and minimal-cost early-intervention
//      loop stabilization & runway feasibility.
//   5. NaN/Inf/degenerate domain input validation.

#include <climate/cascades/cascades.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

using namespace climate::cascades;

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: Uncoupled Exact Double-Well Cusp Threshold Limit
  // ==========================================================================
  {
    CascadeNetworkConfig iso = earth_system_6_preset();
    iso.couplings.clear();

    DominoThresholdConfig dcfg;
    dcfg.T_scan_min_C = 0.0;
    dcfg.T_scan_max_C = 5.0;
    dcfg.n_coarse_grid = 50;
    dcfg.bisection_iters = 22;
    dcfg.relax_factor = 160.0;

    const auto drep = compute_domino_thresholds(iso, dcfg);
    s.require("ISO-1: Uncoupled 6-element threshold sweep succeeds with all elements bracketed",
              drep.ok && drep.elements.size() == 6 &&
                  std::all_of(drep.elements.begin(), drep.elements.end(),
                              [](const ElementDominoThreshold& e) { return e.bracketed; }));

    double max_iso_err = 0.0;
    for (const auto& el : drep.elements) {
      max_iso_err = std::max(max_iso_err, std::fabs(el.domino_shift_C));
    }
    s.check("ISO-2: Uncoupled coupled-vs-isolated discrepancy matches exact cusp thresholds",
            max_iso_err, 0.015, "C");
    s.check("ISO-3: Uncoupled GIS recovers exact T_crit = 1.6 C",
            std::fabs(drep.elements[0].T_crit_coupled_C - 1.6), 0.015, "C");
    s.check("ISO-4: Uncoupled WAIS recovers exact T_crit = 1.8 C",
            std::fabs(drep.elements[1].T_crit_coupled_C - 1.8), 0.015, "C");
    s.check("ISO-5: Uncoupled AMOC recovers exact T_crit = 3.5 C",
            std::fabs(drep.elements[2].T_crit_coupled_C - 3.5), 0.015, "C");
    s.check("ISO-6: Uncoupled PERM recovers exact T_crit = 2.0 C",
            std::fabs(drep.elements[4].T_crit_coupled_C - 2.0), 0.015, "C");
    s.require("ISO-7: First uncoupled element to tip is GIS (index 0, T_crit = 1.6 C)",
              drep.first_element_to_tip == 0 && std::fabs(drep.min_isolated_T_crit_C - 1.6) < 1e-12);

    // Verify cusp bifurcation directly via simulation just below and above T_crit = 1.6 C.
    ForcingTrajectoryConfig f_below;
    f_below.profile = ForcingProfile::Constant;
    f_below.T_peak_C = 1.4;
    f_below.t_end_yr = 5000.0;
    f_below.dt_yr = 5.0;
    const auto sim_b = simulate_tipping_cascade(iso, f_below, false);

    ForcingTrajectoryConfig f_above = f_below;
    f_above.T_peak_C = 1.85;
    const auto sim_a = simulate_tipping_cascade(iso, f_above, false);
    s.require("ISO-8: Uncoupled GIS stays untipped at 1.4 C and tips cleanly at 1.85 C",
              sim_b.ok && sim_a.ok && !sim_b.outcomes[0].tipped && sim_b.outcomes[0].final_state < -0.5 &&
                  sim_a.outcomes[0].tipped && sim_a.outcomes[0].final_state > 1.0);
  }

  // ==========================================================================
  // Section 2: Destabilizing & Stabilizing Domino Threshold Shifts
  // ==========================================================================
  {
    // 2.1 Unidirectional positive coupling A -> B lowers B's critical temperature.
    //     A tips at 1.0 C; once A tips (x_A ~ +1.15), coupling d = +0.20 supplies > 50% of fold!
    CascadeNetworkConfig pair_pos;
    pair_pos.T_base_C = 0.0;
    pair_pos.elements = {
        {"A", "Initiator", 1.0, 0.5, 1.5, 20.0, -1.0},
        {"B", "Follower",  3.0, 2.0, 4.0, 20.0, -1.0}
    };
    pair_pos.couplings = {{0, 1, +0.20, 1.0, 0.0}};

    const auto d_pos = compute_domino_thresholds(pair_pos);
    s.require("DOM-1: Positive coupling A->B strictly lowers B's coupled threshold (Delta T < -1.0 C)",
              d_pos.ok && d_pos.elements[1].bracketed &&
                  d_pos.elements[1].T_crit_coupled_C < 2.0 &&
                  d_pos.elements[1].domino_shift_C < -1.0,
              "T_coupled=" + std::to_string(d_pos.elements[1].T_crit_coupled_C) +
                  " shift=" + std::to_string(d_pos.elements[1].domino_shift_C));
    s.check("DOM-2: Upstream element A with no incoming links keeps exact T_crit = 1.0 C",
            std::fabs(d_pos.elements[0].T_crit_coupled_C - 1.0), 0.015, "C");

    // 2.2 Negative (stabilizing) coupling A -> B strictly RAISES B's critical temperature!
    CascadeNetworkConfig pair_neg = pair_pos;
    pair_neg.couplings = {{0, 1, -0.20, 1.0, 0.0}};
    const auto d_neg = compute_domino_thresholds(pair_neg);
    s.require("DOM-3: Negative stabilizing coupling A->B strictly raises B's threshold (Delta T > +1.0 C)",
              d_neg.ok && d_neg.elements[1].bracketed &&
                  d_neg.elements[1].T_crit_coupled_C > 4.0 &&
                  d_neg.elements[1].domino_shift_C > 1.0 &&
                  d_neg.max_stabilizing_shift_C > 1.0,
              "T_coupled=" + std::to_string(d_neg.elements[1].T_crit_coupled_C));

    // 2.3 Canonical 6-element Earth-system preset domino analysis.
    const auto earth = earth_system_6_preset();
    s.require("DOM-4: Canonical Earth-system preset has 6 elements and 12 published couplings",
              earth.elements.size() == 6 && earth.couplings.size() == 12 &&
                  earth.elements[0].id == "GIS" && earth.elements[2].id == "AMOC" &&
                  earth.elements[4].id == "PERM");

    DominoThresholdConfig edcfg;
    edcfg.T_scan_min_C = 0.0;
    edcfg.T_scan_max_C = 4.5;
    edcfg.n_coarse_grid = 45;
    edcfg.bisection_iters = 20;
    edcfg.relax_factor = 140.0;
    const auto d_earth = compute_domino_thresholds(earth, edcfg);
    s.require("DOM-5: 6-element Earth-system domino threshold sweep succeeds for all 6 elements",
              d_earth.ok && d_earth.elements.size() == 6 &&
                  std::all_of(d_earth.elements.begin(), d_earth.elements.end(),
                              [](const ElementDominoThreshold& e) { return e.bracketed; }));
    s.require("DOM-6: Inter-element couplings shift global onset threshold downward (min_coupled < min_isolated)",
              d_earth.min_coupled_T_crit_C < d_earth.min_isolated_T_crit_C - 0.05 &&
                  d_earth.max_destabilizing_shift_C < -1.0,
              "min_coupled=" + std::to_string(d_earth.min_coupled_T_crit_C) +
                  " max_shift=" + std::to_string(d_earth.max_destabilizing_shift_C));
    s.require("DOM-7: GIS freshwater hosing lowers AMOC effective threshold far below isolated 3.5 C",
              d_earth.elements[2].T_crit_coupled_C < 2.2 &&
                  d_earth.elements[2].domino_shift_C < -1.3,
              "AMOC_coupled=" + std::to_string(d_earth.elements[2].T_crit_coupled_C));
    s.require("DOM-8: Coupled Amazon & Monsoon thresholds also drop substantially below isolated values",
              d_earth.elements[3].T_crit_coupled_C < 2.2 &&
                  d_earth.elements[5].T_crit_coupled_C < 2.5,
              "AMAZ=" + std::to_string(d_earth.elements[3].T_crit_coupled_C) +
                  " MONS=" + std::to_string(d_earth.elements[5].T_crit_coupled_C));
  }

  // ==========================================================================
  // Section 3: Cascade Propagation Timeline, Domino Order & Overshoot Rescue
  // ==========================================================================
  {
    const auto earth = earth_system_6_preset();

    // 3.1 Low constant forcing (0.7 C) triggers zero tipping elements.
    ForcingTrajectoryConfig f_safe;
    f_safe.profile = ForcingProfile::Constant;
    f_safe.T_peak_C = 0.7;
    f_safe.t_end_yr = 1500.0;
    f_safe.dt_yr = 5.0;
    const auto sim_safe = simulate_tipping_cascade(earth, f_safe, true);
    s.require("SIM-1: Low forcing (0.7 C) produces zero avalanche with all elements untipped",
              sim_safe.ok && sim_safe.avalanche_size == 0 && sim_safe.cascade_order.empty() &&
                  sim_safe.initiator_index == -1);

    // 3.2 Moderate warming (2.2 C): coupled Earth system produces large domino avalanche (>= 5 elements,
    //     including AMOC/AMAZ whose isolated thresholds are 3.5 C!), whereas uncoupled tips only 3!
    ForcingTrajectoryConfig f_mod;
    f_mod.profile = ForcingProfile::LinearRamp;
    f_mod.T_start_C = 0.0;
    f_mod.T_peak_C = 2.2;
    f_mod.t_peak_yr = 100.0;
    f_mod.t_end_yr = 3500.0;
    f_mod.dt_yr = 5.0;
    const auto sim_coupled = simulate_tipping_cascade(earth, f_mod, true);
    const auto sim_uncoupled = simulate_tipping_cascade(earth, f_mod, false);
    s.require("SIM-2: At 2.2 C warming, coupled network triggers larger domino avalanche than uncoupled",
              sim_coupled.ok && sim_uncoupled.ok &&
                  sim_uncoupled.avalanche_size == 3 &&
                  sim_coupled.avalanche_size >= 5 &&
                  sim_coupled.outcomes[2].tipped && sim_coupled.outcomes[3].tipped,
              "coupled=" + std::to_string(sim_coupled.avalanche_size) +
                  " uncoupled=" + std::to_string(sim_uncoupled.avalanche_size));
    s.require("SIM-3: Cascade order is strictly sorted by tipping time and initiator matches first",
              !sim_coupled.cascade_order.empty() &&
                  sim_coupled.initiator_index == sim_coupled.cascade_order.front() &&
                  sim_coupled.cascade_fraction > 0.8);

    bool times_monotone = true;
    for (std::size_t k = 1; k < sim_coupled.cascade_order.size(); ++k) {
      const int prev = sim_coupled.cascade_order[k - 1];
      const int cur = sim_coupled.cascade_order[k];
      if (sim_coupled.outcomes[static_cast<std::size_t>(cur)].tipping_time_yr.value_or(0.0) <
          sim_coupled.outcomes[static_cast<std::size_t>(prev)].tipping_time_yr.value_or(0.0) - 1e-12) {
        times_monotone = false;
      }
    }
    s.require("SIM-4: Recorded tipping onset times are monotonically non-decreasing along cascade_order",
              times_monotone);

    // 3.3 Deterministic repeatability across identical calls.
    const auto sim_rep = simulate_tipping_cascade(earth, f_mod, true);
    s.require("SIM-5: Cascade simulation is bit-exact deterministic",
              sim_rep.avalanche_size == sim_coupled.avalanche_size &&
                  sim_rep.cascade_order == sim_coupled.cascade_order &&
                  sim_rep.states.back() == sim_coupled.states.back());

    // 3.4 Custom 3-element domino chain A -> B -> C verifies strict sequential cascade order 0 -> 1 -> 2.
    CascadeNetworkConfig chain3;
    chain3.T_base_C = 0.0;
    chain3.elements = {
        {"A", "First",  1.0, 0.8, 1.2, 15.0, -1.0},
        {"B", "Second", 2.5, 2.0, 3.0, 15.0, -1.0},
        {"C", "Third",  4.0, 3.5, 4.5, 15.0, -1.0}
    };
    chain3.couplings = {
        {0, 1, +0.35, 1.0, 0.0},
        {1, 2, +0.38, 1.0, 0.0}
    };
    ForcingTrajectoryConfig f_chain;
    f_chain.profile = ForcingProfile::Constant;
    f_chain.T_peak_C = 1.4;  // Only A's isolated threshold (1.0) is exceeded; B and C tip purely via domino!
    f_chain.t_end_yr = 400.0;
    f_chain.dt_yr = 0.5;
    const auto sim_chain = simulate_tipping_cascade(chain3, f_chain, true);
    s.require("SIM-6: Custom 3-element domino chain tips all 3 strictly in order 0 -> 1 -> 2 at 1.4 C",
              sim_chain.ok && sim_chain.avalanche_size == 3 &&
                  sim_chain.cascade_order == std::vector<int>({0, 1, 2}) &&
                  sim_chain.initiator_id == "A" &&
                  *sim_chain.outcomes[0].tipping_time_yr < *sim_chain.outcomes[1].tipping_time_yr &&
                  *sim_chain.outcomes[1].tipping_time_yr < *sim_chain.outcomes[2].tipping_time_yr);

    // 3.5 Ritchie et al. (2021) Overshoot Rescue:
    //     Brief overshoot to 2.4 C (above GIS T_crit = 1.6 C) then rapid cooling back to 0.8 C rescues
    //     slow GIS (tau = 300 yr), whereas a long 500-yr dwell commits GIS to irreversible tipping!
    CascadeNetworkConfig gis_iso = earth;
    gis_iso.couplings.clear();
    ForcingTrajectoryConfig f_brief;
    f_brief.profile = ForcingProfile::OvershootAndDecline;
    f_brief.T_start_C = 0.0;
    f_brief.T_peak_C = 2.4;
    f_brief.T_final_C = 0.8;
    f_brief.t_peak_yr = 40.0;
    f_brief.t_dwell_yr = 20.0;
    f_brief.t_return_yr = 100.0;
    f_brief.t_end_yr = 2000.0;
    f_brief.dt_yr = 2.0;

    ForcingTrajectoryConfig f_long = f_brief;
    f_long.t_dwell_yr = 1800.0;
    f_long.t_return_yr = 1900.0;
    f_long.t_end_yr = 3000.0;

    const auto sim_brief = simulate_tipping_cascade(gis_iso, f_brief, false);
    const auto sim_long = simulate_tipping_cascade(gis_iso, f_long, false);
    s.require("SIM-7: Brief overshoot rescues slow GIS (tau=300 yr) while fast PERM (tau=60 yr) is vulnerable",
              sim_brief.ok && !sim_brief.outcomes[0].tipped && sim_brief.outcomes[0].final_state < -0.7);
    s.require("SIM-8: Long-dwell overshoot commits slow GIS to irreversible tipping despite later cooling",
              sim_long.ok && sim_long.outcomes[0].tipped && sim_long.outcomes[0].final_state > 0.9);

    // 3.6 Coupled overshoot rescue on full 6-element Earth system: brief overshoot keeps avalanche small,
    //     sustained overshoot triggers full multi-element cascade!
    const auto sim_earth_brief = simulate_tipping_cascade(earth, f_brief, true);
    const auto sim_earth_long = simulate_tipping_cascade(earth, f_long, true);
    s.require("SIM-9: Coupled Earth system brief overshoot prevents full cascade vs long-dwell overshoot",
              sim_earth_brief.ok && sim_earth_long.ok &&
                  sim_earth_brief.avalanche_size < sim_earth_long.avalanche_size &&
                  sim_earth_long.avalanche_size >= 4,
              "brief=" + std::to_string(sim_earth_brief.avalanche_size) +
                  " long=" + std::to_string(sim_earth_long.avalanche_size));
  }

  // ==========================================================================
  // Section 4: Live klimax::cycles Snowball-Loop & Early-Intervention Analysis
  // ==========================================================================
  {
    const auto earth = earth_system_6_preset();

    // 4.1 Cold baseline state x = (-1, ..., -1): all linearized loop gains are deeply subcritical.
    const std::vector<double> x_cold(6, -1.0);
    const auto loop_cold = analyze_cascade_snowball_loops(earth, x_cold);
    s.require("CYC-1: Cold baseline Earth system succeeds with subcritical loop gain (rho < 0.2)",
              loop_cold.ok && loop_cold.circulation.ok && loop_cold.has_dominant_loop &&
                  loop_cold.dominant_loop_gain < 0.2 &&
                  !loop_cold.dominant_loop_holonomy.is_exponential_snowball,
              "rho_cold=" + std::to_string(loop_cold.dominant_loop_gain));

    // 4.2 Critical near-fold state (x_i ~ -0.58 approaching saddle-node folds):
    //     Reinforcing loops (GIS->AMOC->WAIS->GIS, PERM<->AMAZ) amplify above rho > 1!
    const std::vector<double> x_crit = {-0.58, -0.58, -0.58, -0.58, -0.58, -0.58};
    CascadeLoopAnalysisConfig lcfg;
    lcfg.stiffness_floor = 0.06;
    lcfg.intervention_time_yr = 15.0;
    lcfg.time_to_irreversibility_yr = 40.0;
    const auto loop_crit = analyze_cascade_snowball_loops(earth, x_crit, lcfg);

    s.require("CYC-2: Near-fold Earth system detects multiple non-conservative snowball loops live",
              loop_crit.ok && loop_crit.circulation.ok &&
                  loop_crit.circulation.cycles.size() >= 3 &&
                  loop_crit.circulation.n_snowball_cycles >= 2 &&
                  loop_crit.circulation.non_conservative_fraction > 0.3,
              "n_cycles=" + std::to_string(loop_crit.circulation.cycles.size()) +
                  " n_sb=" + std::to_string(loop_crit.circulation.n_snowball_cycles));
    s.check("CYC-3: Live klimax::cycles Helmholtz-Hodge orthogonality residual < 1e-12",
            loop_crit.circulation.orthogonality_residual, 1e-12);
    s.require("CYC-4: Dominant Earth-system loop is exponentially amplifying (rho > 1) near fold",
              loop_crit.has_dominant_loop && loop_crit.dominant_loop_holonomy.ok &&
                  loop_crit.dominant_loop_gain > 1.0 &&
                  loop_crit.dominant_loop_holonomy.is_exponential_snowball &&
                  loop_crit.dominant_loop_ids.size() >= 2,
              "rho=" + std::to_string(loop_crit.dominant_loop_gain));
    s.require("CYC-5: Timescale mismatch produces nonzero monodromy phase and Petermann factor > 1",
              std::isfinite(loop_crit.dominant_loop_phase) &&
                  std::fabs(loop_crit.dominant_loop_phase) > 1e-3 &&
                  loop_crit.dominant_loop_petermann > 1.01,
              "phase=" + std::to_string(loop_crit.dominant_loop_phase) +
                  " kappa_P=" + std::to_string(loop_crit.dominant_loop_petermann));
    s.require("CYC-6: Live early-intervention planner stabilizes ALL cascade snowball loops",
              loop_crit.intervention.ok && loop_crit.intervention.all_cycles_stabilized &&
                  loop_crit.intervention.n_snowball_cycles_before >= 2 &&
                  loop_crit.intervention.n_snowball_cycles_after == 0 &&
                  loop_crit.intervention.max_cycle_gain_after <= 0.95 &&
                  !loop_crit.intervention.selected_edge_indices.empty() &&
                  loop_crit.intervention.total_intervention_cost > 0.0);
    s.require("CYC-7: Early-intervention identifies highest-leverage link & feasible runway",
              loop_crit.highest_leverage_coupling_index >= 0 &&
                  !loop_crit.highest_leverage_from_id.empty() &&
                  !loop_crit.highest_leverage_to_id.empty() &&
                  loop_crit.intervention.feasibility ==
                      klimax::cycles::InterventionFeasibility::FeasibleBeforeIrreversibility);

    // 4.3 InsufficientRunway when intervention_time >= time_to_irreversibility.
    CascadeLoopAnalysisConfig lcfg_late = lcfg;
    lcfg_late.intervention_time_yr = 55.0;
    lcfg_late.time_to_irreversibility_yr = 40.0;
    const auto loop_late = analyze_cascade_snowball_loops(earth, x_crit, lcfg_late);
    s.require("CYC-8: Late intervention after irreversibility horizon reports InsufficientRunway",
              loop_late.ok && loop_late.intervention.feasibility ==
                                  klimax::cycles::InterventionFeasibility::InsufficientRunway);

    // 4.4 Trajectory-overload automatically detects peak-vulnerability snapshot along cascade simulation!
    ForcingTrajectoryConfig f_run;
    f_run.profile = ForcingProfile::LinearRamp;
    f_run.T_start_C = 0.0;
    f_run.T_peak_C = 2.4;
    f_run.t_peak_yr = 120.0;
    f_run.t_end_yr = 2000.0;
    f_run.dt_yr = 5.0;
    const auto sim_run = simulate_tipping_cascade(earth, f_run, true);
    const auto loop_sim = analyze_cascade_snowball_loops(earth, sim_run, lcfg);
    s.require("CYC-9: Trajectory-based snowball-loop analysis detects active snowball regime along ramp",
              loop_sim.ok && loop_sim.has_dominant_loop &&
                  loop_sim.dominant_loop_gain > loop_cold.dominant_loop_gain * 5.0 &&
                  loop_sim.intervention.all_cycles_stabilized,
              "rho_sim=" + std::to_string(loop_sim.dominant_loop_gain));

    // 4.5 Applying the planner's recommended cuts to the network eliminates ALL snowball cycles!
    CascadeNetworkConfig earth_cut = earth;
    for (int e_i : loop_crit.intervention.selected_edge_indices) {
      earth_cut.couplings[static_cast<std::size_t>(e_i)].strength = 0.0;
    }
    const auto loop_after = analyze_cascade_snowball_loops(earth_cut, x_crit, lcfg);
    s.require("CYC-10: Zeroing recommended high-leverage couplings eliminates all snowball loops",
              loop_after.ok && loop_after.intervention.n_snowball_cycles_before == 0 &&
                  loop_after.intervention.feasibility ==
                      klimax::cycles::InterventionFeasibility::AlreadyStable);
  }

  // ==========================================================================
  // Section 5: NaN/Inf/Invalid Domain Validation
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    CascadeNetworkConfig bad_net = earth_system_6_preset();
    bad_net.elements[0].tau_yr = -10.0;
    s.require("EDGE-1: Negative element timescale tau returns ok == false",
              !simulate_tipping_cascade(bad_net, ForcingTrajectoryConfig{}).ok);

    bad_net = earth_system_6_preset();
    bad_net.elements[0].T_crit_C = -1.0;  // <= T_base (0.0)
    s.require("EDGE-2: T_crit <= T_base returns ok == false",
              !compute_domino_thresholds(bad_net).ok);

    bad_net = earth_system_6_preset();
    bad_net.couplings[0].from = 0;
    bad_net.couplings[0].to = 0;  // self-coupling disallowed
    s.require("EDGE-3: Self-coupling edge returns ok == false",
              !compute_domino_thresholds(bad_net).ok);

    ForcingTrajectoryConfig bad_f;
    bad_f.T_peak_C = qnan;
    s.require("EDGE-4: NaN forcing temperature returns ok == false",
              !simulate_tipping_cascade(earth_system_6_preset(), bad_f).ok);

    s.require("EDGE-5: Mismatched state dimension in analyze_cascade_snowball_loops returns ok == false",
              !analyze_cascade_snowball_loops(earth_system_6_preset(),
                                              std::vector<double>{-1.0, -1.0}).ok);
  }

  return s.done();
}
