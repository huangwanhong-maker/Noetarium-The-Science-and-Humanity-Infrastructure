// Comprehensive pure C++20 verification suite for climate::adaptation (ADR 0197):
//   1. evaluate_adaptation_timescales:
//      Exact tau_adapt decomposition, tau_phase, R_adapt, analytical linear tracking lag
//      Delta_lag = r_H * tau_adapt, exponential lag, all four ResilienceRegime states &
//      boundaries, and exact readiness compression / forcing slowdown recovery.
//   2. Signed state-space Levy circulation (unit circle exact +-pi) & zero-damage recovery
//      equilibrium when H(t) <= H_prot(A) (exact analytical exponential relaxation of B(t)).
//   3. Coupled multi-cycle hazard-depletion-adaptation ratchet dynamics:
//      Emergence of monotonic multi-cycle buffer drain, cycle-to-cycle damage amplification
//      rho_ratchet > 1, buffer exhaustion, non-zero Levy circulation, RK4 grid convergence,
//      and proactive fast-adaptation control avoiding collapse.
//   4. Early-intervention counterfactual sweep:
//      Escaping the snowball trap via recognition delay compression & pre-cycle buffer
//      injection, avoided cumulative loss, and adaptation benefit-to-cost ratio (BCR).
//   5. Cross-territory empirical adaptation-lag ranking (185 UN M49 cohort) and compile-time
//      + runtime Neutrality Declaration s3.6 Care-Ethics Guardrail refusal of punitive
//      exclusion, risk-redlining, insurance/credit denial, and coercive risk scoring.
//   6. NaN/Inf/domain input validation checks.

#include <climate/adaptation/adaptation.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace climate::adaptation;

// Compile-time verification of Neutrality Declaration s3.6 purpose concept.
static_assert(AdmissibleAdaptationPurpose<RankingPurposeMode::PreventiveResilienceSupport>);
static_assert(AdmissibleAdaptationPurpose<RankingPurposeMode::AdaptationFinancePrioritization>);
static_assert(AdmissibleAdaptationPurpose<RankingPurposeMode::DiagnosticVulnerabilityAudit>);
static_assert(!AdmissibleAdaptationPurpose<RankingPurposeMode::PunitiveExclusion>);
static_assert(!AdmissibleAdaptationPurpose<RankingPurposeMode::RiskRedlining>);
static_assert(!AdmissibleAdaptationPurpose<RankingPurposeMode::InsuranceOrCreditDenial>);
static_assert(!AdmissibleAdaptationPurpose<RankingPurposeMode::CoerciveRiskScoring>);

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: Adaptation-Lag Ratio & Rate-Mismatch Diagnostics
  // ==========================================================================
  {
    AdaptationTimescaleParams p;
    p.hazard_rate = 0.04;                 // 0.04 K/yr
    p.phase_transition_distance = 1.20;   // 1.20 K => tau_phase = 30.0 yr
    p.tau_recognition = 4.0;
    p.tau_governance = 8.0;
    p.tau_build = 18.0;                   // tau_adapt = 30.0 yr => R_adapt = 1.0
    p.r_safe = 0.75;
    p.exponential_growth_rate = 0.05;

    const auto r = evaluate_adaptation_timescales(p);
    s.require("TS-1: Timescale diagnostic succeeds with exact tau_adapt = 30 yr, tau_phase = 30 yr",
              r.ok && std::fabs(r.tau_adapt - 30.0) < 1e-13 &&
                  std::fabs(r.tau_phase - 30.0) < 1e-13);
    s.check("TS-2: Exact analytical linear tracking lag Delta_lag = r_H * tau_adapt",
            std::fabs(r.tracking_deficit - (p.hazard_rate * r.tau_adapt)), 1e-14);
    s.check("TS-3: Identity normalized_tracking_deficit == adaptation_lag_ratio",
            std::fabs(r.normalized_tracking_deficit - r.adaptation_lag_ratio), 1e-14);
    s.check("TS-4: Exact exponential steady-state relative lag (alpha*tau)/(1+alpha*tau)",
            std::fabs(r.exponential_relative_lag - (1.5 / 2.5)), 1e-14);
    s.check("TS-5: Decomposition shares sum identically to 1.0",
            std::fabs((r.recognition_share + r.governance_share + r.build_share) - 1.0), 1e-14);

    // Verify all four ResilienceRegime classifications and boundary transitions.
    auto eval_for_ratio = [](double target_r) {
      AdaptationTimescaleParams q;
      q.hazard_rate = 0.05;
      q.phase_transition_distance = 1.0;  // tau_phase = 20.0 yr
      q.tau_recognition = 0.2 * target_r * 20.0;
      q.tau_governance = 0.3 * target_r * 20.0;
      q.tau_build = 0.5 * target_r * 20.0;
      q.r_safe = 0.75;
      return evaluate_adaptation_timescales(q);
    };

    const auto r_pro = eval_for_ratio(0.35);
    const auto r_m0 = eval_for_ratio(0.50);
    const auto r_m1 = eval_for_ratio(0.85);
    const auto r_l0 = eval_for_ratio(1.00);
    const auto r_l1 = eval_for_ratio(1.60);
    const auto r_run0 = eval_for_ratio(2.00);
    const auto r_run1 = eval_for_ratio(2.75);

    s.require("TS-6: R_adapt = 0.35 classified as ProactiveBuffer with zero required reduction",
              r_pro.ok && r_pro.regime == ResilienceRegime::ProactiveBuffer &&
                  r_pro.required_tau_reduction == 0.0 &&
                  r_pro.required_forcing_slowdown_factor == 1.0);
    s.require("TS-7: R_adapt in [0.5, 1.0) classified as MarginalTracking",
              r_m0.ok && r_m0.regime == ResilienceRegime::MarginalTracking &&
                  r_m1.ok && r_m1.regime == ResilienceRegime::MarginalTracking);
    s.require("TS-8: R_adapt in [1.0, 2.0) classified as AdaptationLagLockIn",
              r_l0.ok && r_l0.regime == ResilienceRegime::AdaptationLagLockIn &&
                  r_l1.ok && r_l1.regime == ResilienceRegime::AdaptationLagLockIn);
    s.require("TS-9: R_adapt >= 2.0 classified as IrreversibleRunawayGap",
              r_run0.ok && r_run0.regime == ResilienceRegime::IrreversibleRunawayGap &&
                  r_run1.ok && r_run1.regime == ResilienceRegime::IrreversibleRunawayGap);

    // Exact readiness compression and forcing slowdown verification on R_adapt = 1.60.
    AdaptationTimescaleParams p_comp;
    p_comp.hazard_rate = 0.05;
    p_comp.phase_transition_distance = 1.0;
    p_comp.tau_recognition = 0.0;
    p_comp.tau_governance = 0.0;
    p_comp.tau_build = r_l1.tau_adapt - r_l1.required_tau_reduction;
    p_comp.r_safe = 0.75;
    const auto r_after_comp = evaluate_adaptation_timescales(p_comp);
    s.check("TS-10: Applying required_tau_reduction restores R_adapt == R_safe = 0.75",
            std::fabs(r_after_comp.adaptation_lag_ratio - 0.75), 1e-13);

    AdaptationTimescaleParams p_slow;
    p_slow.hazard_rate = 0.05 * r_l1.required_forcing_slowdown_factor;
    p_slow.phase_transition_distance = 1.0;
    p_slow.tau_recognition = 0.0;
    p_slow.tau_governance = 0.0;
    p_slow.tau_build = r_l1.tau_adapt;
    p_slow.r_safe = 0.75;
    const auto r_after_slow = evaluate_adaptation_timescales(p_slow);
    s.check("TS-11: Applying required_forcing_slowdown_factor restores R_adapt == R_safe = 0.75",
            std::fabs(r_after_slow.adaptation_lag_ratio - 0.75), 1e-13);

    // Zero hazard rate edge case: R_adapt == 0, finite tau_phase, ProactiveBuffer.
    AdaptationTimescaleParams p_zero = p;
    p_zero.hazard_rate = 0.0;
    const auto r_zero = evaluate_adaptation_timescales(p_zero);
    s.require("TS-12: Zero hazard rate yields R_adapt=0, Delta_lag=0, finite tau_phase, ProactiveBuffer",
              r_zero.ok && r_zero.adaptation_lag_ratio == 0.0 && r_zero.tracking_deficit == 0.0 &&
                  std::isfinite(r_zero.tau_phase) && r_zero.tau_phase > 1e10 &&
                  r_zero.regime == ResilienceRegime::ProactiveBuffer);
  }

  // ==========================================================================
  // Section 2: Levy Circulation & Zero-Damage Recovery Equilibrium
  // ==========================================================================
  {
    // 2.1 Exact unit-circle Levy circulation area (+pi CCW, -pi CW, 0 collinear).
    const std::size_t M_circ = 2000;
    std::vector<double> cx(M_circ + 1), cy(M_circ + 1), cy_rev(M_circ + 1), lin_y(M_circ + 1);
    for (std::size_t i = 0; i <= M_circ; ++i) {
      const double th = (2.0 * std::numbers::pi * static_cast<double>(i)) / static_cast<double>(M_circ);
      cx[i] = 3.5 + std::cos(th);  // Offset center tests translation invariance
      cy[i] = -2.0 + std::sin(th);
      cy_rev[i] = -2.0 - std::sin(th);
      lin_y[i] = 1.7 * cx[i] - 4.2;
    }
    const double area_ccw = detail::signed_levy_circulation(cx, cy, 0, M_circ);
    const double area_cw = detail::signed_levy_circulation(cx, cy_rev, 0, M_circ);
    const double area_lin = detail::signed_levy_circulation(cx, lin_y, 0, M_circ);
    s.check("EQ-1: Signed Levy circulation on translated unit circle matches +pi",
            std::fabs(area_ccw - std::numbers::pi), 1e-4);
    s.check("EQ-2: Reversed orientation Levy circulation matches -pi",
            std::fabs(area_cw - (-std::numbers::pi)), 1e-4);
    s.check("EQ-3: Collinear trajectory has identically zero Levy circulation",
            std::fabs(area_lin), 1e-12);

    // 2.2 Zero-damage recovery equilibrium when H(t) <= H_prot(A0) for all t.
    AdaptationRatchetParams p_safe;
    p_safe.H0 = 0.25;
    p_safe.hazard_rate = 0.0;
    p_safe.cycle_amplitude = 0.10;   // Max H = 0.35 <= H_prot(0.5) = 0.85
    p_safe.cycle_period = 4.0;
    p_safe.H_prot_base = 0.35;
    p_safe.H_prot_gain = 1.00;
    p_safe.A0 = 0.50;
    p_safe.B0 = 0.25;                // Start depleted to verify exact exponential recovery
    p_safe.B_eq = 0.85;
    p_safe.tau_recov = 6.0;
    p_safe.t_end = 24.0;
    p_safe.dt = 0.05;

    const auto rep_safe = simulate_adaptation_ratchet(p_safe);
    const double exact_B_end =
        p_safe.B_eq + (p_safe.B0 - p_safe.B_eq) * std::exp(-rep_safe.t.back() / p_safe.tau_recov);

    s.require("EQ-4: Zero-damage regime has identically zero cumulative loss and zero max_L",
              rep_safe.ok && rep_safe.total_cumulative_damage == 0.0 && rep_safe.max_L == 0.0 &&
                  rep_safe.total_investment_cost == 0.0);
    s.check("EQ-5: Adaptation A(t) stays invariant at A0 when H(t) <= H_prot(A0)",
            std::fabs(rep_safe.final_A - p_safe.A0), 1e-14);
    s.check("EQ-6: Buffer B(t) matches exact closed-form exponential recovery B_eq + (B0-B_eq)*exp(-t/tau)",
            std::fabs(rep_safe.final_B - exact_B_end), 1e-9);
    s.require("EQ-7: Zero-damage recovery never triggers snowball trap or buffer exhaustion",
              !rep_safe.entered_snowball_trap && !rep_safe.buffer_exhausted &&
                  rep_safe.time_to_buffer_exhaustion == -1.0 && rep_safe.n_complete_cycles == 6);
  }

  // ==========================================================================
  // Section 3: Multi-Cycle Disaster-Depletion Ratchet & Snowball Trap
  // ==========================================================================
  {
    // Severe adaptation-lag + slow recovery + strong hazard cycling => structural snowball trap!
    AdaptationRatchetParams p_trap;
    p_trap.H0 = 0.62;
    p_trap.hazard_rate = 0.012;
    p_trap.cycle_amplitude = 0.45;
    p_trap.cycle_period = 5.0;
    p_trap.H_prot_base = 0.35;
    p_trap.H_prot_gain = 1.20;
    p_trap.damage_exponent = 2.0;
    p_trap.tau_recognition = 6.0;
    p_trap.tau_governance = 5.0;
    p_trap.tau_build = 7.0;
    p_trap.eps_buffer = 0.06;
    p_trap.buffer_exponent = 1.6;
    p_trap.gamma_deg = 0.45;
    p_trap.B_eq = 0.72;
    p_trap.tau_recov = 20.0;
    p_trap.kappa_loss = 0.95;
    p_trap.c_inv = 0.20;
    p_trap.B_floor = 0.06;
    p_trap.A0 = 0.32;
    p_trap.B0 = 0.68;
    p_trap.t_end = 40.0;
    p_trap.dt = 0.05;

    const auto rep_trap = simulate_adaptation_ratchet(p_trap);
    s.require("RAT-1: Multi-cycle ratchet simulation succeeds with 8 complete cycles",
              rep_trap.ok && rep_trap.n_complete_cycles == 8 && rep_trap.cycles.size() == 8);
    s.require("RAT-2: Slow-recovery recurrent hazard triggers entered_snowball_trap == true",
              rep_trap.entered_snowball_trap,
              "mean_rho=" + std::to_string(rep_trap.mean_ratchet_ratio) +
                  " streak=" + std::to_string(rep_trap.max_consecutive_drain_cycles));
    s.require("RAT-3: Cycle-to-cycle damage amplifies strictly (mean_ratchet_ratio > 1.05, max > 1.15)",
              rep_trap.mean_ratchet_ratio > 1.05 && rep_trap.max_ratchet_ratio > 1.15,
              "mean_rho=" + std::to_string(rep_trap.mean_ratchet_ratio) +
                  " max_rho=" + std::to_string(rep_trap.max_ratchet_ratio));
    s.require("RAT-4: Monotonic multi-cycle buffer drain persists across >= 3 consecutive cycles",
              rep_trap.max_consecutive_drain_cycles >= 3 &&
                  rep_trap.final_B < 0.20 * p_trap.B0,
              "streak=" + std::to_string(rep_trap.max_consecutive_drain_cycles) +
                  " final_B=" + std::to_string(rep_trap.final_B));
    s.require("RAT-5: Buffer hits exhaustion floor B_floor with finite time_to_buffer_exhaustion in (0, T)",
              rep_trap.buffer_exhausted && rep_trap.time_to_buffer_exhaustion > 0.0 &&
                  rep_trap.time_to_buffer_exhaustion < p_trap.t_end &&
                  rep_trap.min_B <= p_trap.B_floor + 1e-12,
              "t_exhaust=" + std::to_string(rep_trap.time_to_buffer_exhaustion));
    s.require("RAT-6: Non-zero signed state-space Levy circulation in (H, B) and (A, B) planes",
              std::fabs(rep_trap.levy_circulation_HB) > 1e-2 &&
                  std::fabs(rep_trap.levy_circulation_AB) > 1e-4,
              "HB=" + std::to_string(rep_trap.levy_circulation_HB) +
                  " AB=" + std::to_string(rep_trap.levy_circulation_AB));

    // Verify per-cycle damage integrals sum exactly to total_cumulative_damage!
    double sum_cyc_D = 0.0;
    for (const auto& c : rep_trap.cycles) sum_cyc_D += c.damage_integral;
    s.check("RAT-7: Per-cycle damage integrals telescope identically to total_cumulative_damage",
            std::fabs(sum_cyc_D - rep_trap.total_cumulative_damage), 1e-11);

    // RK4 step-refinement convergence check (dt = 0.05 vs dt = 0.025).
    AdaptationRatchetParams p_fine = p_trap;
    p_fine.dt = 0.025;
    const auto rep_fine = simulate_adaptation_ratchet(p_fine);
    s.check("RAT-8: RK4 trajectory convergence on halving dt (cumulative damage)",
            calx::verification::relative(rep_trap.total_cumulative_damage,
                                         rep_fine.total_cumulative_damage),
            1e-4);

    // Proactive fast-adaptation + healthy recovery avoids snowball trap under identical hazard!
    AdaptationRatchetParams p_resilient = p_trap;
    p_resilient.tau_recognition = 0.5;
    p_resilient.tau_governance = 0.5;
    p_resilient.tau_build = 1.0;
    p_resilient.tau_recov = 3.0;
    p_resilient.B_eq = 0.90;
    p_resilient.B0 = 0.85;
    const auto rep_res = simulate_adaptation_ratchet(p_resilient);
    s.require("RAT-9: Proactive fast-adaptation system avoids buffer exhaustion and slashes cumulative loss",
              rep_res.ok && !rep_res.buffer_exhausted && !rep_res.entered_snowball_trap &&
                  rep_res.final_A > rep_trap.final_A + 0.25 &&
                  rep_res.final_B > 0.60 &&
                  rep_res.total_cumulative_damage < 0.25 * rep_trap.total_cumulative_damage,
              "D_res=" + std::to_string(rep_res.total_cumulative_damage) +
                  " vs D_trap=" + std::to_string(rep_trap.total_cumulative_damage));
  }

  // ==========================================================================
  // Section 4: Early-Intervention Counterfactual Sweep & Snowball-Trap Escape
  // ==========================================================================
  {
    // Borderline trapped system: baseline enters snowball trap & depletes buffer,
    // while compressing tau_recognition + injecting pre-cycle buffer escapes the trap!
    AdaptationRatchetParams p_base;
    p_base.H0 = 0.56;
    p_base.hazard_rate = 0.008;
    p_base.cycle_amplitude = 0.36;
    p_base.cycle_period = 5.0;
    p_base.H_prot_base = 0.32;
    p_base.H_prot_gain = 0.95;
    p_base.damage_exponent = 2.0;
    p_base.tau_recognition = 9.0;
    p_base.tau_governance = 1.0;
    p_base.tau_build = 1.5;
    p_base.eps_buffer = 0.08;
    p_base.buffer_exponent = 1.5;
    p_base.gamma_deg = 0.30;
    p_base.B_eq = 0.60;
    p_base.tau_recov = 14.0;
    p_base.kappa_loss = 0.80;
    p_base.c_inv = 0.15;
    p_base.B_floor = 0.08;
    p_base.A0 = 0.24;
    p_base.B0 = 0.48;
    p_base.t_end = 40.0;
    p_base.dt = 0.05;

    EarlyInterventionSweepConfig scfg;
    scfg.tau_recognition_reductions = {0.0, 4.5, 8.5};
    scfg.buffer_injections = {0.0, 0.25, 0.48};
    scfg.buffer_eq_boost_fraction = 0.80;
    scfg.cost_per_year_tau_reduction = 0.05;
    scfg.cost_per_unit_buffer_injection = 0.45;
    scfg.damage_valuation_scale = 2.5;

    const auto sweep = evaluate_early_intervention_sweep(p_base, scfg);
    s.require("CF-1: Counterfactual sweep succeeds with 9 scenarios and trapped baseline",
              sweep.ok && sweep.scenarios.size() == 9 && sweep.baseline.entered_snowball_trap);
    s.require("CF-2: Zero-intervention scenario (0, 0) reproduces baseline identically",
              sweep.scenarios[0].tau_recognition_reduction == 0.0 &&
                  sweep.scenarios[0].buffer_injection == 0.0 &&
                  sweep.scenarios[0].avoided_cumulative_loss == 0.0 &&
                  sweep.scenarios[0].intervention_cost == 0.0 &&
                  !sweep.scenarios[0].escaped_snowball_trap);
    s.require("CF-3: Early intervention shifts system OUT of snowball trap (escaped_snowball_trap == true)",
              sweep.any_escaped_snowball_trap && sweep.minimal_cost_escape_index >= 0 &&
                  sweep.scenarios[static_cast<std::size_t>(sweep.minimal_cost_escape_index)]
                      .escaped_snowball_trap &&
                  !sweep.scenarios[static_cast<std::size_t>(sweep.minimal_cost_escape_index)]
                       .entered_snowball_trap);

    const auto& best_bcr = sweep.scenarios[static_cast<std::size_t>(sweep.best_bcr_index)];
    const auto& max_int = sweep.scenarios.back();
    s.require("CF-4: Early intervention yields strictly positive avoided loss and BCR > 1.0",
              sweep.best_bcr_index >= 0 && best_bcr.avoided_cumulative_loss > 0.2 &&
                  best_bcr.benefit_to_cost_ratio > 1.0,
              "avoided=" + std::to_string(best_bcr.avoided_cumulative_loss) +
                  " BCR=" + std::to_string(best_bcr.benefit_to_cost_ratio));
    s.require("CF-5: Strongest intervention achieves huge loss avoidance and protects buffer above floor",
              max_int.escaped_snowball_trap && !max_int.buffer_exhausted &&
                  max_int.min_B > p_base.B_floor + 0.20 &&
                  max_int.cumulative_damage < 0.35 * sweep.baseline.total_cumulative_damage,
              "min_B=" + std::to_string(max_int.min_B) +
                  " D_cf=" + std::to_string(max_int.cumulative_damage) +
                  " vs D_base=" + std::to_string(sweep.baseline.total_cumulative_damage));

    // Monotonicity check: compressing tau_rec alone reduces cumulative damage monotonically.
    const double d_t0 = sweep.scenarios[0].cumulative_damage;  // (0.0, 0.0)
    const double d_t1 = sweep.scenarios[3].cumulative_damage;  // (4.5, 0.0)
    const double d_t2 = sweep.scenarios[6].cumulative_damage;  // (8.5, 0.0)
    s.require("CF-6: Compressing recognition delay tau_rec reduces cumulative loss monotonically",
              d_t2 < d_t1 && d_t1 < d_t0,
              "D0=" + std::to_string(d_t0) + " D1=" + std::to_string(d_t1) +
                  " D2=" + std::to_string(d_t2));
  }

  // ==========================================================================
  // Section 5: Cross-Territory Adaptation-Lag Ranking (185 UN M49 Economies)
  //            & Neutrality Declaration s3.6 Care-Ethics Guardrail
  // ==========================================================================
  {
    // Build a deterministic 185-territory UN M49 cohort spanning all resilience regimes.
    std::vector<TerritoryAdaptationInput> cohort;
    cohort.reserve(185);
    for (int i = 0; i < 185; ++i) {
      TerritoryAdaptationInput t;
      t.territory_id = "M49_" + std::to_string(100 + i);
      t.territory_name = "Territory_" + std::to_string(i);
      const double u = static_cast<double>(i) / 184.0;  // 0 = proactive, 1 = acute climate frontline
      t.hazard_rate = 0.015 + 0.085 * u;
      t.phase_transition_distance = 1.6 - 0.5 * u;
      t.ndgain_readiness = 0.85 - 0.65 * u;
      t.ndgain_vulnerability = 0.18 + 0.62 * u;
      t.disaster_loss_rate = 0.002 + 0.048 * u * u;
      t.fiscal_buffer_ratio = 0.80 - 0.70 * u;
      cohort.push_back(std::move(t));
    }

    // 5.1 Admissible mode via compile-time checked overload.
    const auto rk = rank_territories_adaptation_lag_checked<
        RankingPurposeMode::PreventiveResilienceSupport>(cohort);
    s.require("TER-1: 185-territory ranking succeeds and passes Neutrality Declaration s3.6 guardrail",
              rk.ok && rk.admitted && rk.care_ethics_guardrail_passed &&
                  rk.firewall_verdict == FirewallVerdict::Admitted && rk.n_territories == 185 &&
                  rk.ranked_territories.size() == 185);

    // Verify strict non-increasing priority ordering and consecutive ranks 1..185.
    bool sorted_ok = true;
    for (std::size_t i = 0; i < rk.ranked_territories.size(); ++i) {
      if (rk.ranked_territories[i].rank != static_cast<int>(i + 1)) sorted_ok = false;
      if (i > 0 && rk.ranked_territories[i].preventive_support_priority_score >
                       rk.ranked_territories[i - 1].preventive_support_priority_score + 1e-15) {
        sorted_ok = false;
      }
    }
    s.require("TER-2: Territories sorted strictly non-increasing by preventive support score (ranks 1..185)",
              sorted_ok);
    s.require("TER-3: Top priority territory is acute frontline (M49_284, CriticalSnowballTrap); bottom is proactive (M49_100, LowProactive)",
              rk.ranked_territories.front().territory_id == "M49_284" &&
                  rk.ranked_territories.front().snowball_risk_tier ==
                      SnowballRiskTier::CriticalSnowballTrap &&
                  rk.ranked_territories.back().territory_id == "M49_100" &&
                  rk.ranked_territories.back().snowball_risk_tier == SnowballRiskTier::LowProactive);
    s.require("TER-4: Regime counts partition all 185 territories exactly and span all 4 regimes",
              (rk.count_proactive + rk.count_marginal + rk.count_lock_in + rk.count_runaway) == 185 &&
                  rk.count_proactive > 0 && rk.count_marginal > 0 &&
                  rk.count_lock_in > 0 && rk.count_runaway > 0 &&
                  rk.count_critical_snowball > 0 &&
                  rk.mean_adaptation_lag_ratio > 0.0 && rk.median_adaptation_lag_ratio > 0.0);

    // 5.2 Other admissible preventive/diagnostic modes succeed cleanly.
    TerritoryRankingConfig cfg_fin;
    cfg_fin.purpose_mode = RankingPurposeMode::AdaptationFinancePrioritization;
    const auto rk_fin = rank_territories_adaptation_lag(cohort, cfg_fin);
    TerritoryRankingConfig cfg_aud;
    cfg_aud.purpose_mode = RankingPurposeMode::DiagnosticVulnerabilityAudit;
    const auto rk_aud = rank_territories_adaptation_lag(cohort, cfg_aud);
    s.require("TER-5: AdaptationFinancePrioritization and DiagnosticVulnerabilityAudit are admitted",
              rk_fin.ok && rk_fin.admitted && rk_aud.ok && rk_aud.admitted);

    // 5.3 Deterministic lexicographic tie-breaking on identical territories.
    TerritoryAdaptationInput ta{"ZZZ", "Zed", 0.04, 1.5, 0.5, 0.5, 0.01, 0.4};
    TerritoryAdaptationInput tb{"AAA", "Alpha", 0.04, 1.5, 0.5, 0.5, 0.01, 0.4};
    const auto rk_tie = rank_territories_adaptation_lag({ta, tb});
    s.require("TER-6: Identical territories tie-break deterministically by territory_id",
              rk_tie.ok && rk_tie.ranked_territories[0].territory_id == "AAA" &&
                  rk_tie.ranked_territories[1].territory_id == "ZZZ");

    // 5.4 Neutrality Declaration s3.6 Guardrail MUST REFUSE ALL FOUR prohibited modes
    //     and suppress all territory rankings!
    const RankingPurposeMode prohibited_modes[4] = {
        RankingPurposeMode::PunitiveExclusion,
        RankingPurposeMode::RiskRedlining,
        RankingPurposeMode::InsuranceOrCreditDenial,
        RankingPurposeMode::CoerciveRiskScoring,
    };
    bool all_refused_cleanly = true;
    for (RankingPurposeMode pm : prohibited_modes) {
      TerritoryRankingConfig bad_cfg;
      bad_cfg.purpose_mode = pm;
      const auto rej = rank_territories_adaptation_lag(cohort, bad_cfg);
      if (rej.ok || rej.admitted || rej.care_ethics_guardrail_passed ||
          rej.firewall_verdict != FirewallVerdict::RejectedProhibitedUse ||
          !rej.ranked_territories.empty() || rej.refusal_reason.empty() ||
          rej.neutrality_citation.find("s3.6") == std::string::npos) {
        all_refused_cleanly = false;
      }
    }
    s.require("ETH-1: Neutrality Declaration s3.6 refuses PunitiveExclusion, RiskRedlining, InsuranceOrCreditDenial, and CoerciveRiskScoring",
              all_refused_cleanly);

    TerritoryRankingConfig redline_cfg;
    redline_cfg.purpose_mode = RankingPurposeMode::RiskRedlining;
    const auto rej_red = rank_territories_adaptation_lag(cohort, redline_cfg);
    s.require("ETH-2: RiskRedlining returns RejectedProhibitedUse with empty ranked_territories and s3.6 citation",
              !rej_red.ok && !rej_red.admitted &&
                  rej_red.firewall_verdict == FirewallVerdict::RejectedProhibitedUse &&
                  rej_red.ranked_territories.empty() && !rej_red.refusal_reason.empty());
  }

  // ==========================================================================
  // Section 6: NaN / Inf / Domain Input Validation
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();

    AdaptationTimescaleParams bad_ts;
    bad_ts.hazard_rate = -0.01;
    s.require("EDGE-1: Negative hazard_rate rejected by evaluate_adaptation_timescales",
              !evaluate_adaptation_timescales(bad_ts).ok);

    bad_ts = AdaptationTimescaleParams{};
    bad_ts.phase_transition_distance = 0.0;
    s.require("EDGE-2: Zero phase_transition_distance rejected",
              !evaluate_adaptation_timescales(bad_ts).ok);

    bad_ts = AdaptationTimescaleParams{};
    bad_ts.r_safe = 1.5;
    s.require("EDGE-3: r_safe > 1.0 rejected", !evaluate_adaptation_timescales(bad_ts).ok);

    bad_ts = AdaptationTimescaleParams{};
    bad_ts.tau_build = qnan;
    s.require("EDGE-4: NaN tau_build rejected", !evaluate_adaptation_timescales(bad_ts).ok);

    AdaptationRatchetParams bad_r;
    bad_r.B0 = 1.25;
    s.require("EDGE-5: Out-of-range B0 > 1.0 rejected by simulate_adaptation_ratchet",
              !simulate_adaptation_ratchet(bad_r).ok);

    bad_r = AdaptationRatchetParams{};
    bad_r.cycle_period = 0.0;
    s.require("EDGE-6: Zero cycle_period rejected by simulate_adaptation_ratchet",
              !simulate_adaptation_ratchet(bad_r).ok);

    bad_r = AdaptationRatchetParams{};
    bad_r.H0 = pinf;
    s.require("EDGE-7: Infinite H0 rejected by simulate_adaptation_ratchet",
              !simulate_adaptation_ratchet(bad_r).ok);

    TerritoryAdaptationInput bad_t{"BAD", "Bad", 0.03, 1.5, 1.2, 0.4, 0.01, 0.5};
    s.require("EDGE-8: Empty batch or out-of-range ND-GAIN readiness rejected by rank_territories_adaptation_lag",
              !rank_territories_adaptation_lag({}).ok &&
                  !rank_territories_adaptation_lag({bad_t}).ok);
  }

  return s.done();
}
