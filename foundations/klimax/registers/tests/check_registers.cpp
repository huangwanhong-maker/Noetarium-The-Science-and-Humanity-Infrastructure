// Comprehensive pure C++20 verification suite for klimax::registers (ADR 0194):
// Verifies all ten formal results (Theorems 1, 3, 4, 5, 6, 7, 8 and
// Propositions 2, 9, 10) from "A Three-Register Operator Formalism for Initial
// Manifesture Norm Formation" against both exact analytical formulas and the
// reference numerical ground truth in data/metrics.json, plus FullCoupled4D,
// non-identity vector sheaf restrictions, and NaN/Inf/degenerate sanitization.

#include <klimax/registers.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

using namespace klimax::registers;

namespace {

bool all_finite_coform(const CoformationReport& r) {
  bool ok = std::isfinite(r.r0) &&
            std::isfinite(r.unseeded_equilibrium[0]) && std::isfinite(r.unseeded_equilibrium[1]) &&
            std::isfinite(r.seeded_equilibrium[0]) && std::isfinite(r.seeded_equilibrium[1]) &&
            std::isfinite(r.peer_equilibrium_u) && std::isfinite(r.dulac_max_divergence) &&
            std::isfinite(r.terminal_state[0]) && std::isfinite(r.terminal_state[1]) &&
            std::isfinite(r.terminal_error_to_active_eq) && std::isfinite(r.max_state_norm);
  for (double v : r.t_series) ok = ok && std::isfinite(v);
  for (double v : r.u_series) ok = ok && std::isfinite(v);
  for (double v : r.v_series) ok = ok && std::isfinite(v);
  return ok;
}

bool all_finite_rm(const SeparatedRMReport& r) {
  bool ok = std::isfinite(r.thresholds.m_minus) && std::isfinite(r.thresholds.m_u) &&
            std::isfinite(r.thresholds.m_plus) && std::isfinite(r.thresholds.m_s) &&
            std::isfinite(r.thresholds.F_cryst) && std::isfinite(r.thresholds.F_diss) &&
            std::isfinite(r.thresholds.FM_prime_ms) && std::isfinite(r.g_crit) &&
            std::isfinite(r.r_tacit) && std::isfinite(r.terminal_r) &&
            std::isfinite(r.terminal_m) && std::isfinite(r.upward_forcing_terminal) &&
            std::isfinite(r.downward_forcing_terminal) && std::isfinite(r.rhs_residual_norm) &&
            std::isfinite(r.zombie_distance_from_ms);
  for (double v : r.t_series) ok = ok && std::isfinite(v);
  for (double v : r.r_series) ok = ok && std::isfinite(v);
  for (double v : r.m_series) ok = ok && std::isfinite(v);
  return ok;
}

bool all_finite_hopf(const HopfContestationReport& r) {
  bool ok = std::isfinite(r.mu_H) && std::isfinite(r.omega0) && std::isfinite(r.transversality) &&
            std::isfinite(r.first_lyapunov_ell1) && std::isfinite(r.unique_eq_rhs) &&
            std::isfinite(r.terminal_r) && std::isfinite(r.terminal_m) &&
            std::isfinite(r.terminal_norm) && std::isfinite(r.asymptotic_r_amplitude) &&
            std::isfinite(r.asymptotic_m_amplitude) && std::isfinite(r.estimated_period);
  for (double v : r.t_series) ok = ok && std::isfinite(v);
  for (double v : r.r_series) ok = ok && std::isfinite(v);
  for (double v : r.m_series) ok = ok && std::isfinite(v);
  return ok;
}

bool all_finite_op(const EndogenousOperatorReport& r) {
  bool ok = std::isfinite(r.theta_cryst) && std::isfinite(r.t_hor_exact) &&
            std::isfinite(r.theta_formula_max_error) && std::isfinite(r.m_eq) &&
            std::isfinite(r.chi_cap) && std::isfinite(r.chi_eq) &&
            std::isfinite(r.echo_eigenvalue_1) && std::isfinite(r.echo_eigenvalue_2) &&
            std::isfinite(r.terminal_r1) && std::isfinite(r.terminal_r2) &&
            std::isfinite(r.terminal_m) && std::isfinite(r.terminal_theta) &&
            std::isfinite(r.terminal_projection) && std::isfinite(r.kernel_blindness_terminal);
  for (double v : r.t_series) ok = ok && std::isfinite(v);
  for (double v : r.r1_series) ok = ok && std::isfinite(v);
  for (double v : r.r2_series) ok = ok && std::isfinite(v);
  for (double v : r.m_series) ok = ok && std::isfinite(v);
  for (double v : r.theta_series) ok = ok && std::isfinite(v);
  return ok;
}

bool all_finite_gate(const RecognitionGateReport& r) {
  bool ok = std::isfinite(r.max_public_m_difference) && std::isfinite(r.max_filter_y_difference) &&
            std::isfinite(r.max_hidden_r2_difference) && std::isfinite(r.t_direct) &&
            std::isfinite(r.t_raw_quorum) && std::isfinite(r.t_certified) &&
            std::isfinite(r.dwell_lag) && std::isfinite(r.terminal_r1) &&
            std::isfinite(r.terminal_m) && std::isfinite(r.terminal_r2_a) &&
            std::isfinite(r.terminal_r2_b) && std::isfinite(r.transient_certified_time) &&
            std::isfinite(r.transient_terminal_m);
  for (double v : r.terminal_filter_y) ok = ok && std::isfinite(v);
  for (double v : r.t_series) ok = ok && std::isfinite(v);
  for (double v : r.m_series) ok = ok && std::isfinite(v);
  return ok;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: Proposition 2, Theorem 3(c), Proposition 10 (Algebraic & Complex)
  // ==========================================================================
  {
    // 1.1 Proposition 2(a): Concurrent minimal antichain on a causal diamond DAG.
    // 0 -> 1 -> 3, 0 -> 2 -> 3, 2 -> 4; certified = {1, 2, 3, 4} => Init_F = {1, 2}.
    const std::vector<std::pair<int, int>> edges = {{0, 1}, {0, 2}, {1, 3}, {2, 3}, {2, 4}};
    const auto init = compute_situated_initiality(5, edges, {1, 2, 3, 4, 2});
    s.require("P2a-1: Situated initiality recovers concurrent minimal antichain {1, 2} & covering",
              init.is_dag && init.is_antichain && init.covering_holds &&
                  init.has_concurrent_onsets && init.n_certified == 4 &&
                  init.minimal_antichain == std::vector<int>({1, 2}) &&
                  init.n_incomparable_minimal_pairs == 1);

    // 1.2 Proposition 2(a): Cyclic graph is cleanly flagged as non-DAG.
    const auto cyc = compute_situated_initiality(3, {{0, 1}, {1, 2}, {2, 0}}, {0, 1});
    s.require("P2a-2: Causal cycle is detected with is_dag == false", !cyc.is_dag);

    // 1.3 Proposition 2(b): Canonical 2-cell procedural holonomy U_A o U_R vs U_R o U_A.
    const auto hol = evaluate_canonical_revision_allocation_holonomy(0.0, 0.0, 1.0);
    s.require("P2b-1: Canonical revision-vs-allocation holonomy gives p1=(1,1), p2=(1,0), Omega=(0,1)",
              hol.path1_terminal == std::vector<double>({1.0, 1.0}) &&
                  hol.path2_terminal == std::vector<double>({1.0, 0.0}) &&
                  hol.holonomy == std::vector<double>({0.0, 1.0}) &&
                  std::fabs(hol.holonomy_norm - 1.0) < 1e-12 &&
                  hol.identical_terminal_manifesture && hol.has_nonzero_holonomy);

    // 1.4 Proposition 2(b): Generic lambda & non-const step-sequence overloads agree identically.
    const auto hol_fn = evaluate_procedural_holonomy(
        {0.0, 0.0},
        [](const std::vector<double>& x) { return std::vector<double>{1.0, 1.0 + 0.0 * x[0]}; },
        [](const std::vector<double>& x) { return std::vector<double>{1.0, x[0]}; },
        1);
    std::vector<std::string> step_p1 = {"revise", "allocate"};
    std::vector<std::string> step_p2 = {"allocate", "revise"};
    const auto hol_seq = evaluate_procedural_holonomy({0.0, 0.0}, step_p1, step_p2, 1, 1.0);
    s.require("P2b-2: Generic callable & step-sequence overloads preserve holonomy=(0,1) & identical manifesture",
              hol_fn.identical_terminal_manifesture &&
                  std::fabs(hol_fn.holonomy_norm - 1.0) < 1e-12 &&
                  hol_seq.holonomy == std::vector<double>({0.0, 1.0}) &&
                  hol_seq.identical_terminal_manifesture);

    // 1.5 Proposition 2(c): Triangle audience sheaf consensus vs. divergence (metrics.json: 0.0 vs 0.52).
    const std::vector<std::pair<int, int>> tri_edges = {{0, 1}, {1, 2}, {0, 2}};
    const auto sh_cons = evaluate_sheaf_frustration(3, tri_edges, 1, {}, {1.0, 1.0, 1.0});
    const auto sh_div = evaluate_sheaf_frustration(3, tri_edges, 1, {}, {1.0, 0.2, 0.8});
    s.require("P2c-1: Triangle consensus is exact global section (frustration == 0)",
              sh_cons.is_global_section && sh_cons.frustration_energy == 0.0 &&
                  sh_cons.coboundary_residual_norm == 0.0);
    s.check("P2c-2: Triangle divergent section matches exact frustration 0.52 and Laplacian quadratic form",
            std::max(std::fabs(sh_div.frustration_energy - 0.52),
                     std::fabs(sh_div.laplacian_quadratic_energy - 0.52)),
            1e-12);
    s.require("P2c-3: Divergent section is not a global section", !sh_div.is_global_section);

    // 1.6 Proposition 2(c): Non-identity 2D vector sheaf restriction maps (rotation/sign flip).
    EdgeRestrictionMaps rm_flip;
    rm_flip.map_source = {{1.0, 0.0}, {0.0, 1.0}};
    rm_flip.map_target = {{1.0, 0.0}, {0.0, -1.0}};
    const auto sh_vec_ok = evaluate_sheaf_frustration(2, {{0, 1}}, 2, {rm_flip}, {1.0, 2.0, 1.0, -2.0});
    const auto sh_vec_bad = evaluate_sheaf_frustration(2, {{0, 1}}, 2, {rm_flip}, {1.0, 2.0, 1.0, 2.0});
    s.require("P2c-4: Vector sheaf with non-identity restriction maps separates compatible vs frustrated",
              sh_vec_ok.is_global_section && sh_vec_ok.frustration_energy < 1e-12 &&
                  !sh_vec_bad.is_global_section &&
                  std::fabs(sh_vec_bad.frustration_energy - 8.0) < 1e-12 &&
                  std::fabs(sh_vec_bad.laplacian_quadratic_energy - 8.0) < 1e-12);

    // 1.7 Theorem 3(c): Cross-interpreter noncommutativity (metrics.json: 0.029047375096555667).
    const auto comm = evaluate_interpreter_commutator(
        {1.0, 0.5}, 0.4, 0.0, std::numbers::pi / 3.0, 0.25, 0.8, 0.6);
    s.check("T3c-1: Interpreter commutator matches Theorem 3(c) formula to < 1e-12",
            comm.analytical_residual_norm, 1e-12);
    s.check("T3c-2: Interpreter commutator norm matches metrics.json (0.029047375096555667)",
            std::fabs(comm.commutator_norm - 0.029047375096555667), 1e-12);
    const auto comm_aligned = evaluate_interpreter_commutator(
        {1.0, 0.5}, 0.4, 0.7, 0.7, 0.25, 0.8, 0.6);
    s.require("T3c-3: Aligned interpreters commute identically",
              !comm_aligned.noncommuting && comm_aligned.commutator_norm < 1e-15);

    // 1.8 Proposition 10: Replication invariance under principal weighting vs 10 Sybil clones.
    std::vector<int> pids_10 = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2};
    std::vector<double> sigs_10 = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1};
    const auto pr_10 = evaluate_principal_weighted_recognition(pids_10, {}, sigs_10, 1.0, 0.5);

    // Replicate Principal 0 from 10 clones to 50 clones -> principal score strictly invariant!
    std::vector<int> pids_50(50, 0);
    pids_50.push_back(1);
    pids_50.push_back(2);
    std::vector<double> sigs_50(50, 1.0);
    sigs_50.push_back(-1.0);
    sigs_50.push_back(-1.0);
    const auto pr_50 = evaluate_principal_weighted_recognition(pids_50, {}, sigs_50, 1.0, 0.5);

    s.check("P10-1: 10 Sybil clones match metrics.json raw=10/12, principal=1/3, gap=0.5",
            std::max({std::fabs(pr_10.raw_instance_share - 10.0 / 12.0),
                      std::fabs(pr_10.principal_weighted_score - 1.0 / 3.0),
                      std::fabs(pr_10.sybil_inflation_gap - 0.5)}),
            1e-12);
    s.check("P10-2: Scaling clones 10 -> 50 leaves principal_weighted_score strictly invariant",
            std::fabs(pr_50.principal_weighted_score - pr_10.principal_weighted_score), 1e-15);
    s.require("P10-3: Scaling clones 10 -> 50 inflates raw_instance_share above 0.95",
              pr_50.raw_instance_share > 0.95 && pr_50.sybil_inflation_gap > 0.60);
  }

  // ==========================================================================
  // Section 2: Theorem 1 — Relation-Seeded Norm-Center Coformation
  // ==========================================================================
  {
    // 2.1 Closed symbolic vacuum trap (eta = 0 from (0,0)): strictly stays at (0,0).
    CoformationConfig c_vac;
    c_vac.eta_0 = 0.0;
    c_vac.return_series = true;
    const auto r_vac = simulate_relation_seeded_coformation(c_vac);
    s.require("T1-1: Closed symbolic vacuum trap remains identically at (0, 0)",
              all_finite_coform(r_vac) && r_vac.max_state_norm == 0.0 &&
                  std::fabs(r_vac.r0 - 2.4) < 1e-12 &&
                  r_vac.regime_classification == "CLOSED_SYMBOLIC_VACUUM" &&
                  r_vac.t_series.size() == static_cast<std::size_t>(c_vac.n_eval));

    // 2.2 Persistent relational seed eta = 0.18: matches seeded_equilibrium & Dulac divergence.
    CoformationConfig c_seed;
    c_seed.eta_0 = 0.18;
    c_seed.seed_duration = -1.0;
    c_seed.t_end = 30.0;
    const auto r_seed = simulate_relation_seeded_coformation(c_seed);
    s.check("T1-2: Unseeded analytical equilibrium matches metrics.json (0.358974358974359, 0.35)",
            std::hypot(r_seed.unseeded_equilibrium[0] - 0.35897435897435903,
                       r_seed.unseeded_equilibrium[1] - 0.35),
            1e-12);
    s.check("T1-3: Brent-solved seeded equilibrium matches metrics.json (0.45267134009656185, 0.4044098720506634)",
            std::hypot(r_seed.seeded_equilibrium[0] - 0.45267134009656185,
                       r_seed.seeded_equilibrium[1] - 0.4044098720506634),
            1e-11);
    s.check("T1-4: Persistent seeded trajectory converges to seeded equilibrium (< 1e-8)",
            r_seed.terminal_error_to_active_eq, 1e-8);
    s.check("T1-5: Bendixson-Dulac max divergence matches metrics.json (-3.644846187490888)",
            std::fabs(r_seed.dulac_max_divergence - (-3.644846187490888)), 1e-12);
    s.require("T1-6: Persistent seeded regime classified as PERSISTENT_SEEDED_COFORMATION",
              r_seed.regime_classification == "PERSISTENT_SEEDED_COFORMATION");

    // 2.3 Finite-window seed (T0 = 4.0) supercritical long horizon (T = 120): persists at (u0*, v0*).
    CoformationConfig c_sup;
    c_sup.eta_0 = 0.18;
    c_sup.seed_duration = 4.0;
    c_sup.t_end = 120.0;
    const auto r_sup = simulate_relation_seeded_coformation(c_sup);
    s.check("T1-7: Finite seed (T0=4, R0=2.4) persists at unseeded supercritical equilibrium (< 1e-9)",
            r_sup.terminal_error_to_active_eq, 1e-9);
    s.require("T1-8: Supercritical finite seed classifies as POST_SEED_SUPERCRITICAL_PERSISTENCE",
              r_sup.regime_classification == "POST_SEED_SUPERCRITICAL_PERSISTENCE");

    // 2.4 Finite-window seed subcritical (beta_n = beta_c = 0.7 => R0 = 0.49 < 1): decays to (0,0).
    CoformationConfig c_sub;
    c_sub.beta_n = 0.7;
    c_sub.beta_c = 0.7;
    c_sub.eta_0 = 0.18;
    c_sub.seed_duration = 4.0;
    c_sub.t_end = 30.0;
    const auto r_sub = simulate_relation_seeded_coformation(c_sub);
    const double sub_norm = std::hypot(r_sub.terminal_state[0], r_sub.terminal_state[1]);
    s.check("T1-9: Subcritical finite seed terminal norm matches metrics.json (6.603845e-5)",
            std::fabs(sub_norm - 6.603845076140741e-05), 1e-8);
    s.require("T1-10: Subcritical finite seed classifies as POST_SEED_SUBCRITICAL_DECAY",
              r_sub.regime_classification == "POST_SEED_SUBCRITICAL_DECAY");

    // 2.5 Center-free peer maintenance (beta_c = 0, sigma = 1.8 > delta_n = 1.0).
    CoformationConfig c_peer;
    c_peer.beta_c = 0.0;
    c_peer.sigma = 1.8;
    c_peer.eta_0 = 0.18;
    c_peer.seed_duration = 4.0;
    c_peer.t_end = 30.0;
    const auto r_peer = simulate_relation_seeded_coformation(c_peer);
    s.check("T1-11: Peer-maintained center-free u matches 4/9 and v == 0",
            std::max({std::fabs(r_peer.peer_equilibrium_u - 4.0 / 9.0),
                      std::fabs(r_peer.terminal_state[0] - 0.4444444445049812),
                      std::fabs(r_peer.terminal_state[1])}),
            1e-8);
    s.require("T1-12: Peer-maintained regime classifies as PEER_MAINTAINED_CENTER_FREE",
              r_peer.regime_classification == "PEER_MAINTAINED_CENTER_FREE");
  }

  // ==========================================================================
  // Section 3: Theorems 4 & 5 — Separated R/M Regimes & Zombie Hysteresis
  // ==========================================================================
  {
    const auto th = compute_manifesture_thresholds(0.60, 2.20, 1.00);
    const double g_crit = compute_relational_fold_threshold(1.0, 1.0);
    s.require("T45-1: Exact threshold ordering 0 < m_minus < m_u < m_plus < m_s & F_diss < 0 < F_cryst",
              th.is_retentive && 0.0 < th.m_minus && th.m_minus < th.m_u &&
                  th.m_u < th.m_plus && th.m_plus < th.m_s &&
                  th.F_diss < 0.0 && 0.0 < th.F_cryst);
    s.check("T45-2: All 7 manifesture thresholds & G_crit match metrics.json to < 1e-12",
            std::max({std::fabs(th.m_minus - 0.31339611323766353),
                      std::fabs(th.m_u - 0.5647787464214058),
                      std::fabs(th.m_plus - 1.1053428772139104),
                      std::fabs(th.m_s - 1.371504636372282),
                      std::fabs(th.F_cryst - 0.12334297328612782),
                      std::fabs(th.F_diss - (-0.6578657386890869)),
                      std::fabs(th.FM_prime_ms - (-5.876509857398929)),
                      std::fabs(g_crit - 0.3849001794597505)}),
            1e-12);

    // 4a. Pre-symbolic tacit equilibrium.
    SeparatedRMConfig c_tac;
    c_tac.gamma_rm = 0.0;
    c_tac.gamma_mr = 0.0;
    c_tac.h_m = 0.0;
    c_tac.r0 = 0.15;
    c_tac.m0 = 0.12;
    const auto r_tac = analyze_separated_rm_regimes(c_tac);
    s.check("T45-3: Pre-symbolic tacit equilibrium matches (1.0, 0.0)",
            std::hypot(r_tac.terminal_r - 1.0, r_tac.terminal_m), 1e-8);
    s.require("T45-4: Pre-symbolic tacit regime classifies as TACIT_EQUILIBRIUM",
              all_finite_rm(r_tac) && r_tac.regime_classification == "TACIT_EQUILIBRIUM");

    // 4b. Bottom-up crystallization.
    SeparatedRMConfig c_bu;
    c_bu.gamma_rm = 0.35;
    c_bu.gamma_mr = 0.15;
    c_bu.r0 = 1.0;
    c_bu.m0 = 0.0;
    const auto r_bu = analyze_separated_rm_regimes(c_bu);
    s.check("T45-5: Bottom-up crystallization matches metrics.json (1.0935179188, 1.4272700761)",
            std::hypot(r_bu.terminal_r - 1.0935179187892723,
                       r_bu.terminal_m - 1.4272700760521366),
            1e-8);
    s.require("T45-6: Bottom-up crystallization residual < 1e-9 & BOTTOM_UP_CRYSTALLIZATION",
              r_bu.rhs_residual_norm < 1e-9 &&
                  r_bu.regime_classification == "BOTTOM_UP_CRYSTALLIZATION");

    // 5a-i. Dead-letter norm.
    SeparatedRMConfig c_dl;
    c_dl.gamma_rm = 0.20;
    c_dl.gamma_mr = 0.18;
    c_dl.h_m = 0.65;
    c_dl.r0 = -1.0;
    c_dl.m0 = 0.0;
    const auto r_dl = analyze_separated_rm_regimes(c_dl);
    s.check("T45-7: Dead-letter norm matches metrics.json (-0.8291210, 1.4397150)",
            std::hypot(r_dl.terminal_r - (-0.8291209992443468),
                       r_dl.terminal_m - 1.4397150383599788),
            1e-8);
    s.require("T45-8: Dead-letter downward forcing < G_crit & DEAD_LETTER_NORM",
              r_dl.downward_forcing_terminal < r_dl.g_crit &&
                  std::fabs(r_dl.downward_forcing_terminal - 0.2591487069047962) < 1e-8 &&
                  r_dl.regime_classification == "DEAD_LETTER_NORM");

    // 5a-ii. Top-down directive capture.
    SeparatedRMConfig c_cap = c_dl;
    c_cap.gamma_mr = 0.45;
    const auto r_cap = analyze_separated_rm_regimes(c_cap);
    s.check("T45-9: Directive capture matches metrics.json (1.2403289, 1.4840284)",
            std::hypot(r_cap.terminal_r - 1.2403289339441284,
                       r_cap.terminal_m - 1.4840283890553287),
            1e-8);
    s.require("T45-10: Directive capture downward forcing > G_crit & TOP_DOWN_DIRECTIVE_CAPTURE",
              r_cap.downward_forcing_terminal > r_cap.g_crit &&
                  std::fabs(r_cap.downward_forcing_terminal - 0.667812775074898) < 1e-8 &&
                  r_cap.regime_classification == "TOP_DOWN_DIRECTIVE_CAPTURE");

    // 5b. Decoupled zombie hysteresis (relational collapse at t = 10: mu_r -> -1.2, g_mr = 0).
    SeparatedRMConfig c_zom;
    c_zom.gamma_rm = 0.35;
    c_zom.gamma_mr = 0.0;
    c_zom.h_m = 0.0;
    c_zom.r0 = 1.0;
    c_zom.m0 = 0.0;
    c_zom.enable_collapse = true;
    c_zom.t_collapse = 10.0;
    c_zom.mu_r_post = -1.2;
    c_zom.return_series = true;
    const auto r_zom = analyze_separated_rm_regimes(c_zom);
    s.check("T45-11: Decoupled zombie locks at (0, m_s) after collapse (< 1e-8)",
            std::hypot(r_zom.terminal_r, r_zom.zombie_distance_from_ms), 1e-8);
    s.require("T45-12: Zombie hysteresis classifies as DECOUPLED_ZOMBIE_HYSTERESIS with series",
              all_finite_rm(r_zom) &&
                  r_zom.regime_classification == "DECOUPLED_ZOMBIE_HYSTERESIS" &&
                  r_zom.t_series.size() == static_cast<std::size_t>(c_zom.n_eval));

    // Unmanifested decay.
    SeparatedRMConfig c_dec;
    c_dec.mu_r = -1.0;
    c_dec.gamma_rm = 0.1;
    c_dec.gamma_mr = 0.0;
    c_dec.r0 = 0.2;
    c_dec.m0 = 0.1;
    const auto r_dec = analyze_separated_rm_regimes(c_dec);
    s.require("T45-13: Negative mu_r with weak initial state decays to UNMANIFESTED_DECAY",
              r_dec.regime_classification == "UNMANIFESTED_DECAY" &&
                  std::hypot(r_dec.terminal_r, r_dec.terminal_m) < 1e-6);
  }

  // ==========================================================================
  // Section 4: Theorem 6 — Non-Gradient Oscillatory Contestation (Hopf Cycle)
  // ==========================================================================
  {
    // Subcritical damped spiral (mu_r = 0.55 < mu_H = 0.8).
    HopfContestationConfig c_hsub;
    c_hsub.mu_r = 0.55;
    c_hsub.r0 = 0.45;
    c_hsub.m0 = 0.0;
    c_hsub.t_end = 45.0;
    c_hsub.n_eval = 2251;
    const auto r_hsub = analyze_hopf_contestation(c_hsub);
    s.check("T6-1: Exact mu_H=0.8, omega0, ell1 match metrics.json to < 1e-12",
            std::max({std::fabs(r_hsub.mu_H - 0.8),
                      std::fabs(r_hsub.omega0 - 1.5362291495737217),
                      std::fabs(r_hsub.first_lyapunov_ell1 - (-2.1969378728014024))}),
            1e-12);
    s.check("T6-2: Subcritical damped spiral terminal norm matches metrics.json (0.0010954513)",
            std::fabs(r_hsub.terminal_norm - 0.001095451293989487), 1e-7);
    s.require("T6-3: Subcritical Hopf classifies as SUBCRITICAL_DAMPED_SPIRAL",
              all_finite_hopf(r_hsub) &&
                  r_hsub.regime_classification == "SUBCRITICAL_DAMPED_SPIRAL");

    // Supercritical contestation limit cycle from inside & outside initial states (mu_r = 1.35).
    HopfContestationConfig c_hin;
    c_hin.mu_r = 1.35;
    c_hin.r0 = 0.05;
    c_hin.m0 = 0.0;
    c_hin.t_end = 120.0;
    c_hin.n_eval = 6001;
    const auto r_hin = analyze_hopf_contestation(c_hin);

    HopfContestationConfig c_hout = c_hin;
    c_hout.r0 = 1.8;
    c_hout.m0 = 1.2;
    const auto r_hout = analyze_hopf_contestation(c_hout);

    s.check("T6-4: Poincare-Bendixson unique_eq_rhs matches metrics.json (0.7259049)",
            std::fabs(r_hin.unique_eq_rhs - 0.7259049000000001), 1e-12);
    s.check("T6-5: Inner & outer trajectories converge to identical limit-cycle amplitude (0.7763795)",
            std::max({std::fabs(r_hin.asymptotic_r_amplitude - 0.77637950754675),
                      std::fabs(r_hout.asymptotic_r_amplitude - 0.7763794806929101),
                      std::fabs(r_hin.asymptotic_r_amplitude - r_hout.asymptotic_r_amplitude)}),
            1e-5);
    s.check("T6-6: Limit-cycle period matches metrics.json (4.2715652255)",
            std::fabs(r_hin.estimated_period - 4.27156522550703), 1e-5);
    s.require("T6-7: Global unique-eq holds & classifies as SUPERCRITICAL_CONTESTATION_CYCLE",
              r_hin.global_unique_equilibrium_holds &&
                  r_hin.regime_classification == "SUPERCRITICAL_CONTESTATION_CYCLE" &&
                  r_hout.regime_classification == "SUPERCRITICAL_CONTESTATION_CYCLE");

    // Subcritical Hopf bistable sign check (c_m * gamma / tau_m^2 > b_r * beta / tau_r^2 => ell1 > 0).
    HopfContestationConfig c_bist = c_hin;
    c_bist.c_m = 2.0;
    const auto r_bist = analyze_hopf_contestation(c_bist);
    s.require("T6-8: Positive first Lyapunov coefficient classifies as SUBCRITICAL_HOPF_BISTABLE",
              r_bist.first_lyapunov_ell1 > 0.0 &&
                  r_bist.regime_classification == "SUBCRITICAL_HOPF_BISTABLE");
  }

  // ==========================================================================
  // Section 5: Theorems 7 & 8 — Endogenous Operator Dynamics + Full 4D Mode
  // ==========================================================================
  {
    // Theorem 7: Horizon-Shift Initial Manifesture (constant rho* = (1, 0)).
    EndogenousOperatorConfig c_hor;
    c_hor.mode = EndogenousOperatorMode::HorizonShift;
    c_hor.kappa_m = 0.60;
    c_hor.c_m = 2.20;
    c_hor.b_m = 1.00;
    c_hor.tau_m = 1.0;
    c_hor.tau_alpha = 4.0;
    c_hor.gamma_rm = 0.40;
    c_hor.lambda_r = 1.0;
    c_hor.r_const = 1.0;
    c_hor.m0 = 0.0;
    c_hor.theta0 = 0.5 * std::numbers::pi - 0.12;
    c_hor.t_end = 25.0;
    c_hor.n_eval = 1251;
    const auto r_hor = simulate_endogenous_operator_dynamics(c_hor);

    s.check("T7-1: theta_cryst & t_hor_exact match metrics.json to < 1e-12",
            std::max(std::fabs(r_hor.theta_cryst - 1.2573304870183777),
                     std::fabs(r_hor.t_hor_exact - 3.9556336769934823)),
            1e-12);
    s.check("T7-2: Closed-form tan(theta(t)) formula max error < 1e-9",
            r_hor.theta_formula_max_error, 1e-9);
    s.check("T7-3: Horizon-shift terminal m matches metrics.json (1.42943627)",
            std::fabs(r_hor.terminal_m - 1.4294362699412793), 1e-8);
    s.require("T7-4: Horizon-shift classifies as HORIZON_SHIFT_CRYSTALLIZED",
              all_finite_op(r_hor) && r_hor.regime_classification == "HORIZON_SHIFT_CRYSTALLIZED");

    // Theorem 8 Case A: Echo-chamber interpretive capture (chi_cap = 2.35128 > 1).
    const auto th = compute_manifesture_thresholds(0.60, 2.20, 1.00);
    EndogenousOperatorConfig c_blind;
    c_blind.mode = EndogenousOperatorMode::InterpretiveCapture;
    c_blind.kappa_m = 0.60;
    c_blind.c_m = 2.20;
    c_blind.b_m = 1.00;
    c_blind.tau_m = 1.0;
    c_blind.tau_alpha = 4.0;
    c_blind.gamma_rm = 0.75;
    c_blind.lambda_r = 0.80;
    c_blind.lambda_m = 1.00;
    c_blind.r_const = 1.0;
    c_blind.m0 = th.m_s;
    c_blind.theta0 = 0.18;
    c_blind.t_end = 55.0;
    c_blind.n_eval = 2751;
    const auto r_blind = simulate_endogenous_operator_dynamics(c_blind);

    s.check("T8-1: Capture m_eq & chi_blind match metrics.json to < 1e-11",
            std::max(std::fabs(r_blind.m_eq - 1.4691934033816783),
                     std::fabs(r_blind.chi_cap - 2.3512812094883317)),
            1e-11);
    s.check("T8-2: Echo-chamber capture terminal (m, theta) matches metrics.json (< 1e-7)",
            std::hypot(r_blind.terminal_m - 1.3715046272939444,
                       r_blind.terminal_theta - 6.785747763113224e-08),
            1e-7);
    s.require("T8-3: Echo-chamber has negative eigenvalues, kernel blindness ~ 1, ECHO_CHAMBER_CAPTURE",
              r_blind.echo_eigenvalue_1 < 0.0 && r_blind.echo_eigenvalue_2 < 0.0 &&
                  r_blind.kernel_blindness_terminal > 0.999999 &&
                  r_blind.invariant_rectangle_holds &&
                  r_blind.regime_classification == "ECHO_CHAMBER_CAPTURE");

    // Theorem 8 Case B: Relationally attuned breakthrough (lam_R = 3.20 => chi_eq = 0.67454 < 1).
    EndogenousOperatorConfig c_open = c_blind;
    c_open.lambda_r = 3.20;
    const auto r_open = simulate_endogenous_operator_dynamics(c_open);
    s.check("T8-4: Breakthrough chi_cap & chi_eq match metrics.json to < 1e-11",
            std::max(std::fabs(r_open.chi_cap - 0.5878203023720829),
                     std::fabs(r_open.chi_eq - 0.6745403926688246)),
            1e-11);
    s.check("T8-5: Breakthrough terminal (m, theta) matches metrics.json (-1.4691934, pi/2)",
            std::hypot(r_open.terminal_m - (-1.4691934032823646),
                       r_open.terminal_theta - 1.5707961226125566),
            1e-7);
    s.require("T8-6: Breakthrough satisfies invariant rectangle, kernel blindness ~ 0, ATTUNED_ZOMBIE_BREAKTHROUGH",
              r_open.echo_eigenvalue_2 > 0.0 && r_open.invariant_rectangle_holds &&
                  r_open.kernel_blindness_terminal < 1e-5 &&
                  r_open.regime_classification == "ATTUNED_ZOMBIE_BREAKTHROUGH");

    // Full 4D coupled mode (Eq. eq:reduced-4d): verifies joint (r1, r2, m, theta) crystallization.
    EndogenousOperatorConfig c_4d;
    c_4d.mode = EndogenousOperatorMode::FullCoupled4D;
    c_4d.mu_r = 1.0;
    c_4d.b_r = 1.0;
    c_4d.lambda_q = 0.5;
    c_4d.gamma_rm = 0.40;
    c_4d.gamma_mr = 0.12;
    c_4d.lambda_r = 1.0;
    c_4d.lambda_m = 0.0;
    c_4d.r1_0 = 1.0;
    c_4d.r2_0 = 0.4;
    c_4d.m0 = 0.0;
    c_4d.theta0 = 0.5 * std::numbers::pi - 0.15;
    c_4d.t_end = 100.0;
    c_4d.n_eval = 1001;
    c_4d.return_series = true;
    const auto r_4d = simulate_endogenous_operator_dynamics(c_4d);
    s.require("T8-7: FullCoupled4D mode integrates (r1, r2, m, theta) cleanly to manifested equilibrium",
              all_finite_op(r_4d) && r_4d.mode_name == "FullCoupled4D" &&
                  r_4d.regime_classification == "COUPLED_4D_MANIFESTED" &&
                  r_4d.terminal_m > th.m_s && r_4d.terminal_r1 > 1.0 &&
                  std::fabs(r_4d.terminal_r2) < 1e-4 &&
                  std::fabs(r_4d.terminal_theta) < 1e-4 &&
                  r_4d.t_series.size() == 1001 && r_4d.r1_series.size() == 1001 &&
                  r_4d.r2_series.size() == 1001);
  }

  // ==========================================================================
  // Section 6: Proposition 9 — Observational Equivalence & Recognition Gate
  // ==========================================================================
  {
    RecognitionGateConfig c_gate;
    c_gate.return_series = true;
    const auto r_gate = evaluate_recognition_equivalence_gate(c_gate);

    s.require("P9-1: Exact hidden-mode observational equivalence holds while hidden r2 diverges by 1.65",
              all_finite_gate(r_gate) && r_gate.observational_equivalence_holds &&
                  r_gate.max_public_m_difference < 1e-10 &&
                  r_gate.max_filter_y_difference < 1e-10 &&
                  std::fabs(r_gate.max_hidden_r2_difference - 1.65) < 1e-12);

    s.check("P9-2: Gate timings match metrics.json (t_direct=2.66, t_raw=3.96, t_cert=6.96, lag=4.30)",
            std::max({std::fabs(r_gate.t_direct - 2.66),
                      std::fabs(r_gate.t_raw_quorum - 3.96),
                      std::fabs(r_gate.t_certified - 6.96),
                      std::fabs(r_gate.dwell_lag - 4.30)}),
            1e-9);

    s.require("P9-3: Transient false-certification audit certifies at t=3.0 despite decaying to m < 0.02",
              r_gate.transient_audit_run && r_gate.transient_false_certified &&
                  std::fabs(r_gate.transient_certified_time - 3.0) < 1e-9 &&
                  std::fabs(r_gate.transient_terminal_m - 0.01939393938498915) < 1e-8);

    // Sub-threshold equilibrium never certifies (Proposition 9b).
    RecognitionGateConfig c_sub_gate = c_gate;
    c_sub_gate.theta_gate = 2.0;  // above terminal m (~1.427)
    c_sub_gate.run_transient_audit = false;
    c_sub_gate.return_series = false;
    const auto r_sub_gate = evaluate_recognition_equivalence_gate(c_sub_gate);
    s.require("P9-4: Sub-threshold stable equilibrium never certifies (certified == false)",
              all_finite_gate(r_sub_gate) && !r_sub_gate.certified &&
                  !r_sub_gate.has_direct_crossing && r_sub_gate.t_certified < 0.0);
  }

  // ==========================================================================
  // Section 7: NaN / Inf / Degenerate Input Sanitization Guards
  // ==========================================================================
  {
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    const double inf_v = std::numeric_limits<double>::infinity();

    CoformationConfig c_nan;
    c_nan.beta_n = nan_v;
    c_nan.eta_0 = inf_v;
    c_nan.u0 = nan_v;
    c_nan.t_end = -5.0;
    const auto r_c_nan = simulate_relation_seeded_coformation(c_nan);

    SeparatedRMConfig rm_nan;
    rm_nan.mu_r = nan_v;
    rm_nan.b_r = -1.0;
    rm_nan.tau_r = 0.0;
    rm_nan.r0 = inf_v;
    const auto r_rm_nan = analyze_separated_rm_regimes(rm_nan);

    HopfContestationConfig h_nan;
    h_nan.gamma = nan_v;
    h_nan.beta = -2.0;
    h_nan.t_end = nan_v;
    h_nan.n_eval = 100;
    const auto r_h_nan = analyze_hopf_contestation(h_nan);

    EndogenousOperatorConfig op_nan;
    op_nan.mode = EndogenousOperatorMode::InterpretiveCapture;
    op_nan.lambda_r = nan_v;
    op_nan.theta0 = inf_v;
    op_nan.t_end = 5.0;
    op_nan.n_eval = 50;
    const auto r_op_nan = simulate_endogenous_operator_dynamics(op_nan);

    RecognitionGateConfig g_nan;
    g_nan.role_lags = {nan_v, -1.0};
    g_nan.theta_gate = -0.5;
    g_nan.t_end = 5.0;
    g_nan.n_eval = 50;
    const auto r_g_nan = evaluate_recognition_equivalence_gate(g_nan);

    const auto sh_empty = evaluate_sheaf_frustration(0, {}, 0, {}, {});
    const auto pr_empty = evaluate_principal_weighted_recognition({}, {}, {});

    s.require("SAN-1: All simulators and algebraic functions stay 100% NaN/Inf-free on malformed inputs",
              all_finite_coform(r_c_nan) && all_finite_rm(r_rm_nan) &&
                  all_finite_hopf(r_h_nan) && all_finite_op(r_op_nan) &&
                  all_finite_gate(r_g_nan) && std::isfinite(sh_empty.frustration_energy) &&
                  std::isfinite(pr_empty.principal_weighted_score));
  }

  return s.done();
}
