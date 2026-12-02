// Unit checks for phainein::markers (Method 3: Model-Free System Markers).
// Verifies I1 (static mixture vs. true attraction), I2 (detailed-balance breaking and
// rotational flux), natural-shock recovery, hysteresis, asymmetry, cross-context invariance,
// I3 (plural reading union), and Section 3.6 / H7 anti-manipulation safeguards.

#include <calx/verification/check.hpp>
#include <phainein/markers/system_markers.hpp>

#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace phainein::markers;

SpacetimeStream make_static_bimodal_mixture() {
  SpacetimeStream stream;
  stream.name = "static_bimodal_mixture";
  stream.coordinate_names = {"value_axis"};
  std::mt19937_64 rng(2026112901ULL);
  std::normal_distribution<double> init_spread(0.0, 0.25);
  std::normal_distribution<double> jitter(0.0, 0.025);

  const int n_subjects = 60;
  const int n_steps = 25;
  for (int s = 0; s < n_subjects; ++s) {
    const double base_mode = (s % 2 == 0) ? -1.0 : 1.0;
    const double fixed_trait = base_mode + init_spread(rng);
    for (int t = 0; t < n_steps; ++t) {
      SpacetimeSample sample;
      sample.time = 0.1 * static_cast<double>(t);
      sample.subject_id = "sub_" + std::to_string(s);
      sample.context_id = "ctx_0";
      sample.state = {fixed_trait + jitter(rng)};
      stream.samples.push_back(std::move(sample));
    }
  }
  return stream;
}

SpacetimeStream make_double_well_langevin() {
  SpacetimeStream stream;
  stream.name = "double_well_langevin";
  stream.coordinate_names = {"value_axis"};
  std::mt19937_64 rng(2026112902ULL);
  std::normal_distribution<double> init_spread(0.0, 0.28);
  std::normal_distribution<double> std_normal(0.0, 1.0);

  const int n_subjects = 60;
  const int n_steps = 30;
  const double dt = 0.1;
  const double sigma = 0.35;
  const double sqrt_dt = std::sqrt(dt);

  for (int s = 0; s < n_subjects; ++s) {
    double x = ((s % 2 == 0) ? -1.0 : 1.0) + init_spread(rng);
    for (int t = 0; t < n_steps; ++t) {
      SpacetimeSample sample;
      sample.time = dt * static_cast<double>(t);
      sample.subject_id = "sub_" + std::to_string(s);
      sample.context_id = "ctx_0";
      sample.state = {x};
      stream.samples.push_back(std::move(sample));
      // Overdamped double-well SDE: dx = (x - x^3) dt + sigma dW.
      const double drift = x - x * x * x;
      x += drift * dt + sigma * sqrt_dt * std_normal(rng);
    }
  }
  return stream;
}

SpacetimeStream make_2d_system(double k_grad, double omega_rot, double dt, double sigma, std::uint64_t seed) {
  SpacetimeStream stream;
  stream.name = (omega_rot == 0.0) ? "2d_gradient_well" : "2d_circulating_well";
  stream.coordinate_names = {"v0", "v1"};
  std::mt19937_64 rng(seed);
  std::normal_distribution<double> std_normal(0.0, 1.0);

  const int n_subjects = 40;
  const int n_steps = 60;
  const double sqrt_dt = std::sqrt(dt);

  for (int s = 0; s < n_subjects; ++s) {
    double x0 = 0.5 * std_normal(rng);
    double x1 = 0.5 * std_normal(rng);
    // Burn-in 15 steps to reach stationary measure.
    for (int b = 0; b < 15; ++b) {
      const double d0 = -k_grad * x0 - omega_rot * x1;
      const double d1 = omega_rot * x0 - k_grad * x1;
      x0 += d0 * dt + sigma * sqrt_dt * std_normal(rng);
      x1 += d1 * dt + sigma * sqrt_dt * std_normal(rng);
    }
    for (int t = 0; t < n_steps; ++t) {
      SpacetimeSample sample;
      sample.time = dt * static_cast<double>(t);
      sample.subject_id = "sub_" + std::to_string(s);
      sample.context_id = "ctx_0";
      sample.state = {x0, x1};
      stream.samples.push_back(std::move(sample));
      const double d0 = -k_grad * x0 - omega_rot * x1;
      const double d1 = omega_rot * x0 - k_grad * x1;
      x0 += d0 * dt + sigma * sqrt_dt * std_normal(rng);
      x1 += d1 * dt + sigma * sqrt_dt * std_normal(rng);
    }
  }
  return stream;
}

SpacetimeStream make_linear_shock_stream(double lambda_pos, double lambda_neg) {
  SpacetimeStream stream;
  stream.name = "shock_recovery_well";
  stream.coordinate_names = {"x"};
  std::mt19937_64 rng(2026112903ULL);
  std::normal_distribution<double> tiny_noise(0.0, 0.01);

  double x = 0.0;
  const int n_steps = 90;
  for (int t = 0; t < n_steps; ++t) {
    if (t == 15 || t == 55) x += 1.6;
    if (t == 35 || t == 75) x -= 1.6;

    SpacetimeSample sample;
    sample.time = static_cast<double>(t);
    sample.subject_id = "subj_0";
    sample.context_id = "ctx_0";
    sample.state = {x};
    stream.samples.push_back(std::move(sample));

    const double lam = (x >= 0.0) ? lambda_pos : lambda_neg;
    x = x * std::exp(-lam) + tiny_noise(rng);
  }
  return stream;
}

SpacetimeStream make_bistable_hysteresis_shock_stream() {
  SpacetimeStream stream;
  stream.name = "bistable_shock_hysteresis";
  stream.coordinate_names = {"x"};

  double x = -1.0;
  const double dt = 0.25;
  for (int t = 0; t < 40; ++t) {
    if (t == 12) {
      x += 1.55;  // Exogenous shock pushing state across saddle x = 0 to +0.55.
    }
    SpacetimeSample sample;
    sample.time = dt * static_cast<double>(t);
    sample.subject_id = "subj_0";
    sample.context_id = "ctx_0";
    sample.state = {x};
    stream.samples.push_back(std::move(sample));

    // Double-well gradient relaxation dx/dt = x - x^3.
    x += dt * (x - x * x * x);
  }
  return stream;
}

SpacetimeStream make_context_stream(bool shared_centroid) {
  SpacetimeStream stream;
  stream.name = shared_centroid ? "shared_context_centroid" : "shifted_context_centroids";
  stream.coordinate_names = {"v0", "v1"};
  std::mt19937_64 rng(shared_centroid ? 2026112904ULL : 2026112905ULL);
  std::normal_distribution<double> spread(0.0, 0.35);

  const std::vector<std::pair<double, double>> centers = shared_centroid
      ? std::vector<std::pair<double, double>>{{1.0, -0.5}, {1.0, -0.5}, {1.0, -0.5}, {1.0, -0.5}}
      : std::vector<std::pair<double, double>>{{-1.6, 0.0}, {-0.5, 0.8}, {0.6, -0.8}, {1.7, 0.1}};

  for (std::size_t c = 0; c < centers.size(); ++c) {
    for (int i = 0; i < 60; ++i) {
      SpacetimeSample sample;
      sample.time = static_cast<double>(i);
      sample.subject_id = "sub_" + std::to_string(c) + "_" + std::to_string(i);
      sample.context_id = "ctx_" + std::to_string(c);
      sample.state = {centers[c].first + spread(rng), centers[c].second + spread(rng)};
      stream.samples.push_back(std::move(sample));
    }
  }
  return stream;
}

}  // namespace

int main() {
  calx::verification::Suite suite;

  // 1. Stream validation checks.
  {
    const auto valid_stream = make_context_stream(true);
    suite.require("validate_stream returns uniform dimension", validate_stream(valid_stream) == 2);

    bool rejected_empty = false;
    try {
      validate_stream(SpacetimeStream{});
    } catch (const std::invalid_argument&) {
      rejected_empty = true;
    }

    bool rejected_nan = false;
    try {
      SpacetimeStream bad = valid_stream;
      bad.samples[3].state[1] = std::numeric_limits<double>::quiet_NaN();
      validate_stream(bad);
    } catch (const std::invalid_argument&) {
      rejected_nan = true;
    }

    bool rejected_dim = false;
    try {
      SpacetimeStream bad = valid_stream;
      bad.samples[5].state.push_back(0.0);
      validate_stream(bad);
    } catch (const std::invalid_argument&) {
      rejected_dim = true;
    }

    suite.require("validate_stream rejects empty, non-finite, and non-uniform streams",
                  rejected_empty && rejected_nan && rejected_dim);
  }

  // 2. I1 Truth Test: Static bimodal mixture vs. genuine double-well Langevin attraction.
  {
    const auto mix_report = analyze_landscape_and_flux(make_static_bimodal_mixture(), 24);
    suite.require("I1 static mixture detects two empirical cross-sectional modes",
                  mix_report.wells.size() == 2,
                  "wells=" + std::to_string(mix_report.wells.size()));
    suite.require("I1 static mixture refuses longitudinal attraction claim",
                  !mix_report.longitudinal_attraction_confirmed &&
                      mix_report.mixture_vs_attraction_score < 0.15 &&
                      mix_report.verdict == "static-mixture-modes-unconfirmed-attraction",
                  "score=" + std::to_string(mix_report.mixture_vs_attraction_score) + " verdict=" + mix_report.verdict);

    const auto dw_report = analyze_landscape_and_flux(make_double_well_langevin(), 24);
    suite.require("I1 double-well Langevin detects two empirical wells with positive barrier",
                  dw_report.wells.size() == 2 &&
                      dw_report.wells[0].potential_depth > 0.5 &&
                      dw_report.wells[1].potential_depth > 0.5,
                  "wells=" + std::to_string(dw_report.wells.size()));
    suite.require("I1 double-well Langevin confirms longitudinal attraction",
                  dw_report.longitudinal_attraction_confirmed &&
                      dw_report.mixture_vs_attraction_score > 0.35 &&
                      dw_report.verdict == "multi-well-gradient-attractor",
                  "score=" + std::to_string(dw_report.mixture_vs_attraction_score) + " verdict=" + dw_report.verdict);
    suite.require("I1 double-well inward drift score strictly positive in both wells",
                  dw_report.wells.size() == 2 &&
                      dw_report.wells[0].inward_drift_score > 0.5 &&
                      dw_report.wells[1].inward_drift_score > 0.5);
  }

  // 3. I2 Truth Test: Pure 2D gradient well vs. 2D circulating value cycle.
  {
    const auto grad_report = analyze_landscape_and_flux(make_2d_system(1.5, 0.0, 0.1, 0.45, 2026112910ULL), 25);
    const auto circ_report = analyze_landscape_and_flux(make_2d_system(0.6, 2.4, 0.08, 0.30, 2026112911ULL), 25);

    suite.require("I2 pure 2D gradient well maintains near-zero detailed-balance breaking",
                  grad_report.entropy_production_rate < 0.45 && grad_report.flux_to_gradient_ratio < 0.25,
                  "ep=" + std::to_string(grad_report.entropy_production_rate) +
                      " flux_ratio=" + std::to_string(grad_report.flux_to_gradient_ratio));
    suite.require("I2 circulating 2D value cycle exhibits high entropy production",
                  circ_report.entropy_production_rate > 2.0 &&
                      circ_report.entropy_production_rate > 5.0 * (grad_report.entropy_production_rate + 1e-6),
                  "circ_ep=" + std::to_string(circ_report.entropy_production_rate));
    suite.require("I2 circulating 2D value cycle exhibits high rotational flux-to-gradient ratio",
                  circ_report.flux_to_gradient_ratio > 0.45 &&
                      circ_report.verdict == "non-equilibrium-circulating-attractor",
                  "flux_ratio=" + std::to_string(circ_report.flux_to_gradient_ratio) + " verdict=" + circ_report.verdict);
  }

  // 4. Natural-Shock Recovery, Asymmetry & Bistable Hysteresis.
  {
    const auto sym_shocks = detect_shock_recovery(make_linear_shock_stream(0.60, 0.60), 3.0, 8, 0.25);
    suite.require("shock recovery detects all four exogenous shocks in linear well",
                  sym_shocks.shocks_detected == 4,
                  "detected=" + std::to_string(sym_shocks.shocks_detected));
    suite.require("linear well recovers with high return fidelity and near-zero hysteresis",
                  sym_shocks.mean_return_fidelity > 0.85 && sym_shocks.mean_hysteresis_residual < 0.15,
                  "fidelity=" + std::to_string(sym_shocks.mean_return_fidelity) +
                      " residual=" + std::to_string(sym_shocks.mean_hysteresis_residual));
    suite.check("linear well contraction rate matches analytical lambda = 0.60",
                std::fabs(sym_shocks.mean_recovery_rate - 0.60), 0.12);

    const auto asym_shocks = detect_shock_recovery(make_linear_shock_stream(0.95, 0.15), 3.0, 8, 0.25);
    suite.require("asymmetric well reports strong positive recovery asymmetry",
                  asym_shocks.shocks_detected == 4 && asym_shocks.recovery_asymmetry > 0.45,
                  "asymmetry=" + std::to_string(asym_shocks.recovery_asymmetry));

    const auto hyst_shocks = detect_shock_recovery(make_bistable_hysteresis_shock_stream(), 3.0, 10, 0.25);
    suite.require("bistable saddle crossing produces persistent hysteresis residual",
                  hyst_shocks.shocks_detected == 1 &&
                      hyst_shocks.mean_hysteresis_residual > 1.5 &&
                      hyst_shocks.mean_return_fidelity < 0.15,
                  "residual=" + std::to_string(hyst_shocks.mean_hysteresis_residual) +
                      " fidelity=" + std::to_string(hyst_shocks.mean_return_fidelity));
  }

  // 5. Cross-Context Invariance.
  {
    const auto inv_true = measure_cross_context_invariance(make_context_stream(true));
    suite.require("shared centroid across four contexts yields deep invariance",
                  inv_true.contexts_count == 4 && inv_true.deep_invariance && inv_true.invariance_score > 0.85,
                  "score=" + std::to_string(inv_true.invariance_score));

    const auto inv_false = measure_cross_context_invariance(make_context_stream(false));
    suite.require("shifted context centroids reject deep invariance",
                  inv_false.contexts_count == 4 && !inv_false.deep_invariance && inv_false.invariance_score < 0.30,
                  "score=" + std::to_string(inv_false.invariance_score));
  }

  // 6. I3 Plural Reading Union & Section 3.6 / H7 Anti-Manipulation Constitutional Guard.
  {
    const auto clear_rep = evaluate_plural_reading_union({
        {"dictionary_schwartz", true, true, 0.72, 1.4},
        {"trained_coders_kappa", true, true, 0.69, 1.8},
        {"unvalidated_llm_draft", false, false, 0.0, 0.0},
    });
    suite.require("I3 plural union yields Clear when every admissible reading agrees",
                  clear_rep.standing == AttractorStanding::Clear &&
                      clear_rep.admissible_count == 2 &&
                      clear_rep.supporting_count == 2 &&
                      clear_rep.dissenting_pivot_readings.empty() &&
                      std::fabs(clear_rep.min_depth - 1.4) < 1e-12 &&
                      std::fabs(clear_rep.max_depth - 1.8) < 1e-12);

    const auto arg_rep = evaluate_plural_reading_union({
        {"dictionary_schwartz", true, true, 0.72, 1.4},
        {"institutional_grammar", true, true, 0.70, 1.2},
        {"construal_neighbourhood_alt", true, false, 0.0, 0.0},
    });
    suite.require("I3 plural union yields Arguable and names exact dissenting pivot reading",
                  arg_rep.standing == AttractorStanding::Arguable &&
                      arg_rep.supporting_count == 2 &&
                      arg_rep.dissenting_pivot_readings.size() == 1 &&
                      arg_rep.dissenting_pivot_readings[0] == "construal_neighbourhood_alt");

    const auto unt_rep = evaluate_plural_reading_union({
        {"dictionary_schwartz", true, false, 0.0, 0.0},
        {"trained_coders_kappa", true, false, 0.0, 0.0},
    });
    suite.require("I3 plural union yields Untenable when no admissible reading finds attractor",
                  unt_rep.standing == AttractorStanding::Untenable && unt_rep.supporting_count == 0);

    const auto admitted = check_anti_manipulation_guard(
        {"bridging_transit_plan", true, false, false});
    const auto refused_manip = check_anti_manipulation_guard(
        {"nudge_citizen_preferences", true, true, false});
    const auto refused_unmarked = check_anti_manipulation_guard(
        {"post_hoc_confirmation_loop", true, false, true});
    const auto refused_non_policy = check_anti_manipulation_guard(
        {"direct_opinion_target", false, false, false});

    suite.require("Section 3.6 guard admits valid policy-option objective", admitted.admitted);
    suite.require("Section 3.6 guard strictly refuses value-shift manipulation and unmarked post-decision records",
                  !refused_manip.admitted &&
                      refused_manip.reason == "refused: targeting population value shift violates humanist anti-manipulation safeguard (§3.6)" &&
                      !refused_unmarked.admitted &&
                      refused_unmarked.reason == "refused: unmarked post-decision records violate H7 / I4 self-confirmation guard" &&
                      !refused_non_policy.admitted);

    // 7. M8 regression: center_spread exposes distant centers among agreeing admissible readings.
    const auto distant_rep = evaluate_plural_reading_union({
        {"reading_left", true, true, -10.0, 1.5},
        {"reading_right", true, true, 10.0, 1.7},
        {"inadmissible_outlier", false, true, 1000.0, 5.0},
    });
    suite.require("M8: evaluate_plural_reading_union reports exact center_spread across supporting admissible readings",
                  distant_rep.standing == AttractorStanding::Clear &&
                      std::fabs(distant_rep.center_spread - 20.0) < 1e-12 &&
                      std::fabs(unt_rep.center_spread) < 1e-12);
  }

  // 8. M1 regression (H7 / I4): under_decision transitions excluded from unforced longitudinal attraction.
  {
    SpacetimeStream all_decision = make_double_well_langevin();
    for (auto& sample : all_decision.samples) sample.under_decision = true;
    const auto all_dec_rep = analyze_landscape_and_flux(all_decision, 24);
    suite.require("M1: all-under_decision stream refuses unforced attraction claim with explicit H7 verdict",
                  !all_dec_rep.longitudinal_attraction_confirmed &&
                      all_dec_rep.excluded_decision_transitions > 0 &&
                      all_dec_rep.verdict == "unverified-all-transitions-under-decision-h7",
                  "verdict=" + all_dec_rep.verdict);

    // Mixed stream: unforced steps are static zero-drift, while under_decision steps push strongly inward.
    SpacetimeStream mixed;
    mixed.name = "static_unforced_forced_decision";
    mixed.coordinate_names = {"x"};
    std::mt19937_64 rng_m1(2026112991ULL);
    std::normal_distribution<double> init_d(0.0, 0.4);
    std::normal_distribution<double> eps_d(0.0, 0.005);
    for (int s = 0; s < 40; ++s) {
      double x = init_d(rng_m1);
      for (int t = 0; t < 20; ++t) {
        const bool dec = (t >= 10);
        mixed.samples.push_back({0.1 * static_cast<double>(t), "sub_" + std::to_string(s), "ctx_0", {x},
                                 dec ? (-3.0 * x) : 0.0, dec});
        if (dec) {
          x += (-3.0 * x) * 0.1 + eps_d(rng_m1);
        } else {
          x += eps_d(rng_m1);
        }
      }
    }
    const auto mixed_rep = analyze_landscape_and_flux(mixed, 20);
    suite.require("M1: under_decision inward forcing cannot self-confirm attraction on static unforced steps",
                  !mixed_rep.longitudinal_attraction_confirmed && mixed_rep.excluded_decision_transitions > 0,
                  "confirmed=" + std::to_string(mixed_rep.longitudinal_attraction_confirmed) +
                      " excluded=" + std::to_string(mixed_rep.excluded_decision_transitions));
  }

  // 9. M4 regression: periodic Markov cycle converges via lazy damping; constant coord 0 with active coord 1
  //    is NOT misclassified as degenerate-constant-state.
  {
    SpacetimeStream periodic;
    periodic.name = "deterministic_4_cycle";
    periodic.coordinate_names = {"x", "y"};
    const double pts[4][2] = {{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}};
    for (int t = 0; t < 120; ++t) {
      const int idx = t % 4;
      periodic.samples.push_back({static_cast<double>(t), "cyc_0", "ctx_0", {pts[idx][0], pts[idx][1]}, 0.0, false});
    }
    const auto per_rep = analyze_landscape_and_flux(periodic, 16);
    suite.require("M4: strictly periodic 4-cycle converges cleanly with high rotational flux and entropy production",
                  std::isfinite(per_rep.entropy_production_rate) &&
                      per_rep.entropy_production_rate > 1.0 &&
                      per_rep.flux_to_gradient_ratio > 0.90,
                  "ep=" + std::to_string(per_rep.entropy_production_rate) +
                      " flux=" + std::to_string(per_rep.flux_to_gradient_ratio));

    // Constant coordinate 0, genuine double-well dynamics in coordinate 1!
    SpacetimeStream const_c0 = make_double_well_langevin();
    const_c0.coordinate_names = {"const_x0", "active_x1"};
    for (auto& sample : const_c0.samples) {
      const double active = sample.state[0];
      sample.state = {5.0, active};
    }
    const auto c0_rep = analyze_landscape_and_flux(const_c0, 24);

    SpacetimeStream all_const;
    all_const.name = "all_constant_2d";
    for (int t = 0; t < 15; ++t) {
      all_const.samples.push_back({static_cast<double>(t), "s0", "c0", {5.0, -2.0}, 0.0, false});
    }
    const auto ac_rep = analyze_landscape_and_flux(all_const, 12);
    suite.require("M4: constant coord 0 with active coord 1 analyzes active dynamics; all-constant returns degenerate",
                  c0_rep.verdict != "degenerate-constant-state" &&
                      c0_rep.longitudinal_attraction_confirmed &&
                      c0_rep.wells.size() == 2 &&
                      ac_rep.verdict == "degenerate-constant-state",
                  "c0_verdict=" + c0_rep.verdict + " ac_verdict=" + ac_rep.verdict);
  }

  return suite.done();
}
