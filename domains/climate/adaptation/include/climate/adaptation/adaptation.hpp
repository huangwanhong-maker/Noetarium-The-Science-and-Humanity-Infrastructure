// Coupled Socio-Ecological Resilience, Adaptation-Time Dynamics (tau_adapt vs.
// tau_phase), Multi-Cycle Disaster-Depletion Ratchet Simulation, and Cross-
// Territory Preventive Adaptation-Lag Ranking with Neutrality Declaration s3.6
// Care-Ethics Guardrail.
//
// Module: climate::adaptation (ADR 0197).
// Strictly pure header-only C++20 depending ONLY on the C++20 standard library:
// zero external libraries, zero file/network/stdout I/O, zero raw new/delete,
// complete NaN/Inf/domain input validation, finite JSON-safe outputs.
//
// Three core engines:
//   1. evaluate_adaptation_timescales:
//      Decomposes total adaptation timescale tau_adapt = tau_rec + tau_gov + tau_build
//      against physical phase-transition time tau_phase = dH_crit / max(r_H, eps),
//      yielding dimensionless Adaptation-Lag Ratio R_adapt = tau_adapt / tau_phase,
//      exact linear/exponential steady-state tracking deficits, four-tier resilience
//      regime classification, and exact readiness compression / forcing slowdown targets.
//   2. simulate_adaptation_ratchet & evaluate_early_intervention_sweep:
//      Deterministic RK4 integration of coupled nonlinear hazard-adaptation-buffer
//      dynamics (H(t), A(t), B(t)) with depletion-slowed adaptation
//      tau_adapt(B) = tau_0 / (eps_B + B^eta), per-cycle damage integrals dD_k,
//      buffer drain dB_k, cycle-to-cycle snowball amplification rho_ratchet,
//      signed state-space Levy circulation in (H, B) and (A, B), snowball-trap /
//      buffer-exhaustion detection, and early-intervention counterfactual sweep
//      reporting avoided cumulative loss and adaptation benefit-to-cost ratio (BCR).
//   3. rank_territories_adaptation_lag (+ compile-time checked overload):
//      Calibrates tau_adapt, tau_phase, R_adapt, disaster-depletion pressure, and
//      snowball-trap risk tier across batches of territories (e.g. 180+ UN M49
//      economies), guarded at both compile time and runtime by the Neutrality
//      Declaration s3.6 Care-Ethics Firewall (strictly preventive resilience-support
//      prioritization; deterministic refusal of punitive exclusion or risk-redlining).

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace climate::adaptation {

// ============================================================================
// Internal Helpers
// ============================================================================

namespace detail {

inline bool finite_nonneg(double x) noexcept {
  return std::isfinite(x) && x >= 0.0;
}

inline bool finite_pos(double x) noexcept {
  return std::isfinite(x) && x > 0.0;
}

// Signed discrete state-space Levy circulation area:
//   A_Levy(x, y) = 0.5 * sum_{i=i0}^{i1-1} [(x_i - x_bar)*(y_{i+1} - y_i)
//                                          - (y_i - y_bar)*(x_{i+1} - x_i)].
// Positive for counterclockwise phase-space circulation; translation-invariant;
// identically zero for constant or collinear trajectories.
inline double signed_levy_circulation(const std::vector<double>& x,
                                      const std::vector<double>& y,
                                      std::size_t i0,
                                      std::size_t i1) noexcept {
  if (i1 <= i0 || i1 >= x.size() || i1 >= y.size()) return 0.0;
  const std::size_t count = i1 - i0 + 1;
  double mx = 0.0, my = 0.0;
  for (std::size_t i = i0; i <= i1; ++i) {
    mx += x[i];
    my += y[i];
  }
  const double inv_n = 1.0 / static_cast<double>(count);
  mx *= inv_n;
  my *= inv_n;

  double area2 = 0.0;
  for (std::size_t i = i0; i < i1; ++i) {
    const double dx = x[i + 1] - x[i];
    const double dy = y[i + 1] - y[i];
    area2 += (x[i] - mx) * dy - (y[i] - my) * dx;
  }
  return 0.5 * area2;
}

}  // namespace detail

// ============================================================================
// 1. Dimensionless Adaptation-Lag Ratio & Rate-Mismatch Diagnostics
// ============================================================================

enum class ResilienceRegime {
  ProactiveBuffer,        // R_adapt < 0.5
  MarginalTracking,       // 0.5 <= R_adapt < 1.0
  AdaptationLagLockIn,    // 1.0 <= R_adapt < 2.0
  IrreversibleRunawayGap  // R_adapt >= 2.0
};

inline ResilienceRegime classify_resilience_regime(double r_adapt) noexcept {
  if (!std::isfinite(r_adapt) || r_adapt < 0.5) return ResilienceRegime::ProactiveBuffer;
  if (r_adapt < 1.0) return ResilienceRegime::MarginalTracking;
  if (r_adapt < 2.0) return ResilienceRegime::AdaptationLagLockIn;
  return ResilienceRegime::IrreversibleRunawayGap;
}

struct AdaptationTimescaleParams {
  double hazard_rate = 0.03;               // r_H = |dH/dt| >= 0 (hazard units / yr)
  double phase_transition_distance = 1.5;  // Delta H_crit > 0 (hazard units)
  double tau_recognition = 3.0;            // Institutional/scientific recognition delay (yr)
  double tau_governance = 5.0;             // Financing/permitting/governance mobilization lag (yr)
  double tau_build = 10.0;                 // Physical/ecological build-out time (yr)
  double r_safe = 0.75;                    // Target safe adaptation-lag ceiling R_safe in (0, 1]
  double hazard_rate_floor = 1e-12;        // Floor eps > 0 for tau_phase = dH_crit / max(r_H, eps)
  double exponential_growth_rate = 0.0;    // Optional exponential ramp rate alpha_H >= 0 (1/yr)
};

struct AdaptationTimescaleReport {
  bool ok = false;
  double tau_adapt = 0.0;                         // tau_rec + tau_gov + tau_build
  double tau_phase = 0.0;                         // dH_crit / max(r_H, eps)
  double adaptation_lag_ratio = 0.0;              // R_adapt = tau_adapt / tau_phase
  double tracking_deficit = 0.0;                  // Exact linear steady-state lag Delta_lag = r_H * tau_adapt
  double normalized_tracking_deficit = 0.0;       // Delta_lag / dH_crit
  double exponential_relative_lag = 0.0;          // (alpha_H * tau_adapt) / (1 + alpha_H * tau_adapt)
  ResilienceRegime regime = ResilienceRegime::ProactiveBuffer;

  double r_safe_used = 0.75;
  double tau_adapt_safe_ceiling = 0.0;            // R_safe * tau_phase
  double required_tau_reduction = 0.0;            // max(0, tau_adapt - R_safe * tau_phase)
  double required_tau_compression_fraction = 0.0; // required_tau_reduction / tau_adapt
  double required_forcing_slowdown_factor = 1.0;  // s in (0, 1] so s * r_H achieves R_adapt <= R_safe
  double required_forcing_reduction_fraction = 0.0;

  double recognition_share = 0.0;
  double governance_share = 0.0;
  double build_share = 0.0;
};

inline AdaptationTimescaleReport evaluate_adaptation_timescales(
    const AdaptationTimescaleParams& p) noexcept {
  AdaptationTimescaleReport rep;
  if (!detail::finite_nonneg(p.hazard_rate) ||
      !detail::finite_pos(p.phase_transition_distance) ||
      !detail::finite_nonneg(p.tau_recognition) ||
      !detail::finite_nonneg(p.tau_governance) ||
      !detail::finite_nonneg(p.tau_build) ||
      !detail::finite_pos(p.r_safe) || p.r_safe > 1.0 ||
      !detail::finite_pos(p.hazard_rate_floor) ||
      !detail::finite_nonneg(p.exponential_growth_rate)) {
    return rep;
  }

  const double tau_adapt = p.tau_recognition + p.tau_governance + p.tau_build;
  const double eff_rate = std::max(p.hazard_rate, p.hazard_rate_floor);
  const double tau_phase = p.phase_transition_distance / eff_rate;
  const double r_adapt = (p.hazard_rate <= 0.0) ? 0.0 : (tau_adapt / tau_phase);
  const double delta_lag = p.hazard_rate * tau_adapt;

  rep.tau_adapt = tau_adapt;
  rep.tau_phase = tau_phase;
  rep.adaptation_lag_ratio = r_adapt;
  rep.tracking_deficit = delta_lag;
  rep.normalized_tracking_deficit = delta_lag / p.phase_transition_distance;

  const double alpha_tau = p.exponential_growth_rate * tau_adapt;
  rep.exponential_relative_lag = (alpha_tau > 0.0) ? (alpha_tau / (1.0 + alpha_tau)) : 0.0;
  rep.regime = classify_resilience_regime(r_adapt);

  rep.r_safe_used = p.r_safe;
  rep.tau_adapt_safe_ceiling = p.r_safe * tau_phase;
  rep.required_tau_reduction = std::max(0.0, tau_adapt - rep.tau_adapt_safe_ceiling);
  rep.required_tau_compression_fraction =
      (tau_adapt > 1e-15) ? (rep.required_tau_reduction / tau_adapt) : 0.0;

  if (r_adapt > p.r_safe && r_adapt > 1e-15) {
    rep.required_forcing_slowdown_factor = std::clamp(p.r_safe / r_adapt, 0.0, 1.0);
    rep.required_forcing_reduction_fraction = 1.0 - rep.required_forcing_slowdown_factor;
  } else {
    rep.required_forcing_slowdown_factor = 1.0;
    rep.required_forcing_reduction_fraction = 0.0;
  }

  if (tau_adapt > 1e-15) {
    rep.recognition_share = p.tau_recognition / tau_adapt;
    rep.governance_share = p.tau_governance / tau_adapt;
    rep.build_share = p.tau_build / tau_adapt;
  }

  rep.ok = true;
  return rep;
}

// ============================================================================
// 2. Coupled Multi-Cycle Hazard-Depletion-Adaptation Ratchet Simulation
// ============================================================================

struct AdaptationRatchetParams {
  // Physical hazard trajectory: H(t) = H0 + r_H * t + A_cyc * sin(2*pi*t / P_cyc + phi_0)
  double H0 = 0.50;
  double hazard_rate = 0.015;       // r_H secular climate trend (hazard units / yr)
  double cycle_amplitude = 0.45;    // A_cyc >= 0 recurrent cycle amplitude (ENSO/seasonal/return period)
  double cycle_period = 5.0;        // P_cyc > 0 cycle period (yr)
  double cycle_phase = 0.0;         // phi_0 (radians)

  // Protection capacity & nonlinear damage law:
  //   H_prot(A) = H_prot_base + H_prot_gain * A
  //   L(H, A)   = max(0, H - H_prot(A))^damage_exponent
  double H_prot_base = 0.35;
  double H_prot_gain = 1.00;
  double damage_exponent = 2.0;     // q > 0

  // Adaptation timescale & depletion feedback:
  //   tau_0        = tau_recognition + tau_governance + tau_build
  //   tau_adapt(B) = tau_0 / (eps_buffer + B^buffer_exponent)
  //   u_inv(B)     = u_inv_max * B / (B + buffer_half_sat)
  double tau_recognition = 4.0;
  double tau_governance = 3.0;
  double tau_build = 5.0;
  double eps_buffer = 0.08;
  double buffer_exponent = 1.5;
  double u_inv_max = 1.0;
  double buffer_half_sat = 0.15;
  double gamma_deg = 0.35;          // Infrastructure/ecological degradation rate per unit L

  // Fiscal / ecological recovery buffer dynamics:
  //   dB/dt = (B_eq - B) / tau_recov - kappa_loss * L - c_inv * dA_build/dt
  double B_eq = 0.80;
  double tau_recov = 10.0;
  double kappa_loss = 0.90;
  double c_inv = 0.25;
  double B_floor = 0.05;            // Buffer exhaustion threshold

  // Initial conditions & RK4 integration controls
  double A0 = 0.20;
  double B0 = 0.70;
  double t_end = 40.0;
  double dt = 0.05;
  int output_stride = 1;
};

struct AdaptationCycleSummary {
  int cycle_index = 0;
  double t_start = 0.0;
  double t_end = 0.0;
  double damage_integral = 0.0;     // Delta D_k = integral_{t_k}^{t_{k+1}} L(t) dt
  double buffer_start = 0.0;
  double buffer_end = 0.0;
  double buffer_drain = 0.0;        // Delta B_k = B(t_{k+1}) - B(t_k) (negative = depletion)
  double adaptation_end = 0.0;
  double peak_hazard = 0.0;
  double peak_damage = 0.0;
  double amplification_ratio = 0.0; // Delta D_k / Delta D_{k-1} for k >= 1
  double levy_circulation_HB = 0.0;
  double levy_circulation_AB = 0.0;
};

struct AdaptationRatchetReport {
  bool ok = false;
  double dt_used = 0.0;
  int n_steps = 0;
  int n_complete_cycles = 0;

  // Full trajectories (optionally strided by output_stride)
  std::vector<double> t;
  std::vector<double> H;
  std::vector<double> A;
  std::vector<double> B;
  std::vector<double> L;
  std::vector<double> cumulative_damage_series;

  // Per-cycle diagnostics
  std::vector<AdaptationCycleSummary> cycles;

  // Global summary & snowball-trap diagnostics
  double total_cumulative_damage = 0.0;
  double total_investment_cost = 0.0;
  double final_A = 0.0;
  double final_B = 0.0;
  double min_B = 1.0;
  double max_L = 0.0;
  double mean_ratchet_ratio = 0.0;     // Geometric mean of consecutive Delta D_{k+1} / Delta D_k
  double max_ratchet_ratio = 0.0;
  int max_consecutive_drain_cycles = 0;
  double levy_circulation_HB = 0.0;    // Full-trajectory signed state-space Levy area in (H, B)
  double levy_circulation_AB = 0.0;    // Full-trajectory signed state-space Levy area in (A, B)

  bool entered_snowball_trap = false;
  bool buffer_exhausted = false;
  double time_to_buffer_exhaustion = -1.0;  // >= 0 when exhausted; -1.0 if never exhausted
};

namespace detail {

inline double eval_hazard(const AdaptationRatchetParams& p, double t) noexcept {
  const double omega = (2.0 * std::numbers::pi) / p.cycle_period;
  return p.H0 + p.hazard_rate * t + p.cycle_amplitude * std::sin(omega * t + p.cycle_phase);
}

inline double eval_protection(const AdaptationRatchetParams& p, double A) noexcept {
  return p.H_prot_base + p.H_prot_gain * std::clamp(A, 0.0, 1.0);
}

inline double eval_damage(const AdaptationRatchetParams& p, double H, double A) noexcept {
  const double excess = H - eval_protection(p, A);
  if (excess <= 0.0) return 0.0;
  return std::pow(excess, p.damage_exponent);
}

struct RatchetDeriv {
  double dA = 0.0;
  double dB = 0.0;
  double dD = 0.0;
  double dI = 0.0;
};

inline RatchetDeriv eval_ratchet_rhs(const AdaptationRatchetParams& p,
                                     double t,
                                     double A_raw,
                                     double B_raw) noexcept {
  const double A = std::clamp(A_raw, 0.0, 1.0);
  const double B = std::clamp(B_raw, 0.0, 1.0);
  const double H = eval_hazard(p, t);
  const double L = eval_damage(p, H, A);

  const double A_req = std::clamp((H - p.H_prot_base) / p.H_prot_gain, 0.0, 1.0);
  const double gap_A = std::max(0.0, A_req - A);

  const double tau_0 = p.tau_recognition + p.tau_governance + p.tau_build;
  const double b_pow = (B > 0.0) ? std::pow(B, p.buffer_exponent) : 0.0;
  const double tau_eff = tau_0 / (p.eps_buffer + b_pow);
  const double u_inv = p.u_inv_max * B / (B + p.buffer_half_sat);

  const double build_rate = (tau_eff > 1e-15) ? ((u_inv * gap_A) / tau_eff) : 0.0;
  double dA = build_rate - p.gamma_deg * L;
  double dB = (p.B_eq - B) / p.tau_recov - p.kappa_loss * L - p.c_inv * build_rate;

  if (A <= 0.0 && dA < 0.0) dA = 0.0;
  if (A >= 1.0 && dA > 0.0) dA = 0.0;
  if (B <= 0.0 && dB < 0.0) dB = 0.0;
  if (B >= 1.0 && dB > 0.0) dB = 0.0;

  return {dA, dB, L, p.c_inv * build_rate};
}

}  // namespace detail

inline AdaptationRatchetReport simulate_adaptation_ratchet(const AdaptationRatchetParams& p) {
  AdaptationRatchetReport rep;
  const double tau_0 = p.tau_recognition + p.tau_governance + p.tau_build;
  if (!std::isfinite(p.H0) || !std::isfinite(p.hazard_rate) ||
      !detail::finite_nonneg(p.cycle_amplitude) || !detail::finite_pos(p.cycle_period) ||
      !std::isfinite(p.cycle_phase) || !std::isfinite(p.H_prot_base) ||
      !detail::finite_pos(p.H_prot_gain) || !detail::finite_pos(p.damage_exponent) ||
      !detail::finite_nonneg(p.tau_recognition) || !detail::finite_nonneg(p.tau_governance) ||
      !detail::finite_nonneg(p.tau_build) || !detail::finite_pos(tau_0) ||
      !detail::finite_pos(p.eps_buffer) || !detail::finite_pos(p.buffer_exponent) ||
      !detail::finite_nonneg(p.u_inv_max) || !detail::finite_pos(p.buffer_half_sat) ||
      !detail::finite_nonneg(p.gamma_deg) || !std::isfinite(p.B_eq) || p.B_eq < 0.0 ||
      p.B_eq > 1.0 || !detail::finite_pos(p.tau_recov) || !detail::finite_nonneg(p.kappa_loss) ||
      !detail::finite_nonneg(p.c_inv) || !std::isfinite(p.B_floor) || p.B_floor < 0.0 ||
      p.B_floor > 1.0 || !std::isfinite(p.A0) || p.A0 < 0.0 || p.A0 > 1.0 ||
      !std::isfinite(p.B0) || p.B0 < 0.0 || p.B0 > 1.0 || !detail::finite_pos(p.t_end) ||
      !detail::finite_pos(p.dt)) {
    return rep;
  }

  // Choose an exact sub-step divisor of cycle_period so cycle boundaries land on exact grid points.
  const int steps_per_cycle = std::max(
      20, static_cast<int>(std::ceil(p.cycle_period / std::min(p.dt, p.cycle_period / 20.0))));
  const double h = p.cycle_period / static_cast<double>(steps_per_cycle);
  const int total_steps = std::max(1, static_cast<int>(std::ceil(p.t_end / h)));
  if (total_steps > 2000000) return rep;

  rep.dt_used = h;
  rep.n_steps = total_steps;

  const std::size_t n_pts = static_cast<std::size_t>(total_steps) + 1;
  std::vector<double> t_all(n_pts, 0.0);
  std::vector<double> H_all(n_pts, 0.0);
  std::vector<double> A_all(n_pts, 0.0);
  std::vector<double> B_all(n_pts, 0.0);
  std::vector<double> L_all(n_pts, 0.0);
  std::vector<double> D_all(n_pts, 0.0);

  double A = p.A0;
  double B = p.B0;
  double D_cum = 0.0;
  double I_cum = 0.0;

  double min_B = B;
  double max_L = 0.0;
  bool exhausted = (B <= p.B_floor);
  double t_exhaust = exhausted ? 0.0 : -1.0;

  for (int step = 0; step <= total_steps; ++step) {
    const double t_now = static_cast<double>(step) * h;
    const double H_now = detail::eval_hazard(p, t_now);
    const double L_now = detail::eval_damage(p, H_now, A);
    const std::size_t idx = static_cast<std::size_t>(step);

    t_all[idx] = t_now;
    H_all[idx] = H_now;
    A_all[idx] = A;
    B_all[idx] = B;
    L_all[idx] = L_now;
    D_all[idx] = D_cum;

    min_B = std::min(min_B, B);
    max_L = std::max(max_L, L_now);

    if (step == total_steps) break;

    const double B_prev = B;
    const auto k1 = detail::eval_ratchet_rhs(p, t_now, A, B);
    const auto k2 = detail::eval_ratchet_rhs(p, t_now + 0.5 * h, A + 0.5 * h * k1.dA, B + 0.5 * h * k1.dB);
    const auto k3 = detail::eval_ratchet_rhs(p, t_now + 0.5 * h, A + 0.5 * h * k2.dA, B + 0.5 * h * k2.dB);
    const auto k4 = detail::eval_ratchet_rhs(p, t_now + h, A + h * k3.dA, B + h * k3.dB);

    const double h6 = h / 6.0;
    A = std::clamp(A + h6 * (k1.dA + 2.0 * k2.dA + 2.0 * k3.dA + k4.dA), 0.0, 1.0);
    B = std::clamp(B + h6 * (k1.dB + 2.0 * k2.dB + 2.0 * k3.dB + k4.dB), 0.0, 1.0);
    D_cum += h6 * (k1.dD + 2.0 * k2.dD + 2.0 * k3.dD + k4.dD);
    I_cum += h6 * (k1.dI + 2.0 * k2.dI + 2.0 * k3.dI + k4.dI);

    if (!exhausted && B <= p.B_floor) {
      exhausted = true;
      const double dB_step = B_prev - B;
      const double frac = (dB_step > 1e-15) ? std::clamp((B_prev - p.B_floor) / dB_step, 0.0, 1.0) : 1.0;
      t_exhaust = t_now + frac * h;
    }
  }

  rep.total_cumulative_damage = D_cum;
  rep.total_investment_cost = I_cum;
  rep.final_A = A;
  rep.final_B = B;
  rep.min_B = min_B;
  rep.max_L = max_L;
  rep.buffer_exhausted = exhausted;
  rep.time_to_buffer_exhaustion = t_exhaust;

  // Full-trajectory signed state-space Levy circulation in (H, B) and (A, B).
  rep.levy_circulation_HB = detail::signed_levy_circulation(H_all, B_all, 0, n_pts - 1);
  rep.levy_circulation_AB = detail::signed_levy_circulation(A_all, B_all, 0, n_pts - 1);

  // Per-cycle diagnostics across complete cycles of length P_cyc.
  const int n_cycles = total_steps / steps_per_cycle;
  rep.n_complete_cycles = n_cycles;
  rep.cycles.reserve(static_cast<std::size_t>(std::max(0, n_cycles)));

  double log_ratio_sum = 0.0;
  int ratio_count = 0;
  double max_ratio = 0.0;
  int cur_drain_streak = 0;
  int max_drain_streak = 0;
  bool consecutive_drain_with_amp = false;

  for (int cyc = 0; cyc < n_cycles; ++cyc) {
    const std::size_t i0 = static_cast<std::size_t>(cyc * steps_per_cycle);
    const std::size_t i1 = static_cast<std::size_t>((cyc + 1) * steps_per_cycle);
    AdaptationCycleSummary cs;
    cs.cycle_index = cyc;
    cs.t_start = t_all[i0];
    cs.t_end = t_all[i1];
    cs.damage_integral = std::max(0.0, D_all[i1] - D_all[i0]);
    cs.buffer_start = B_all[i0];
    cs.buffer_end = B_all[i1];
    cs.buffer_drain = cs.buffer_end - cs.buffer_start;
    cs.adaptation_end = A_all[i1];

    double pk_H = H_all[i0];
    double pk_L = L_all[i0];
    for (std::size_t i = i0; i <= i1; ++i) {
      pk_H = std::max(pk_H, H_all[i]);
      pk_L = std::max(pk_L, L_all[i]);
    }
    cs.peak_hazard = pk_H;
    cs.peak_damage = pk_L;
    cs.levy_circulation_HB = detail::signed_levy_circulation(H_all, B_all, i0, i1);
    cs.levy_circulation_AB = detail::signed_levy_circulation(A_all, B_all, i0, i1);

    if (cs.buffer_drain < -1e-3) {
      ++cur_drain_streak;
      max_drain_streak = std::max(max_drain_streak, cur_drain_streak);
    } else {
      cur_drain_streak = 0;
    }

    if (cyc > 0) {
      const double prev_D = rep.cycles.back().damage_integral;
      if (prev_D > 1e-10 && cs.damage_integral > 1e-10) {
        cs.amplification_ratio = cs.damage_integral / prev_D;
        log_ratio_sum += std::log(cs.amplification_ratio);
        ++ratio_count;
        max_ratio = std::max(max_ratio, cs.amplification_ratio);

        const bool materially_depleted = (p.B_eq <= 1e-9) || (cs.buffer_end < 0.75 * p.B_eq);
        if (cur_drain_streak >= 2 && cs.amplification_ratio > 1.001 && materially_depleted) {
          consecutive_drain_with_amp = true;
        }
      }
    }

    rep.cycles.push_back(cs);
  }

  rep.mean_ratchet_ratio =
      (ratio_count > 0) ? std::exp(log_ratio_sum / static_cast<double>(ratio_count)) : 0.0;
  rep.max_ratchet_ratio = max_ratio;
  rep.max_consecutive_drain_cycles = max_drain_streak;
  rep.entered_snowball_trap =
      consecutive_drain_with_amp ||
      (rep.buffer_exhausted && (rep.mean_ratchet_ratio > 1.001 || rep.max_ratchet_ratio > 1.05));

  // Populate output trajectories with optional stride.
  const std::size_t stride = static_cast<std::size_t>(std::max(1, p.output_stride));
  for (std::size_t i = 0; i < n_pts; i += stride) {
    rep.t.push_back(t_all[i]);
    rep.H.push_back(H_all[i]);
    rep.A.push_back(A_all[i]);
    rep.B.push_back(B_all[i]);
    rep.L.push_back(L_all[i]);
    rep.cumulative_damage_series.push_back(D_all[i]);
  }
  if ((n_pts - 1) % stride != 0) {
    rep.t.push_back(t_all.back());
    rep.H.push_back(H_all.back());
    rep.A.push_back(A_all.back());
    rep.B.push_back(B_all.back());
    rep.L.push_back(L_all.back());
    rep.cumulative_damage_series.push_back(D_all.back());
  }

  rep.ok = true;
  return rep;
}

// Early-Intervention Counterfactual Sweep:
// Evaluates reducing recognition delay tau_rec and/or injecting pre-cycle buffer Delta B_0.
struct EarlyInterventionSweepConfig {
  std::vector<double> tau_recognition_reductions = {0.0, 1.5, 3.0};
  std::vector<double> buffer_injections = {0.0, 0.15, 0.30};
  double buffer_eq_boost_fraction = 0.5;        // Fraction of Delta B_0 strengthening B_eq
  double cost_per_year_tau_reduction = 0.08;    // Institutional readiness cost per yr compressed
  double cost_per_unit_buffer_injection = 0.60; // Resilience capitalization cost per unit Delta B_0
  double damage_valuation_scale = 1.0;          // Monetary/welfare scale per unit cumulative loss
};

struct CounterfactualInterventionPoint {
  double tau_recognition_reduction = 0.0;
  double buffer_injection = 0.0;
  double effective_tau_recognition = 0.0;
  double effective_B0 = 0.0;
  bool entered_snowball_trap = false;
  bool escaped_snowball_trap = false;
  bool buffer_exhausted = false;
  double min_B = 0.0;
  double cumulative_damage = 0.0;
  double avoided_cumulative_loss = 0.0;
  double intervention_cost = 0.0;
  double benefit_to_cost_ratio = 0.0;
  double mean_ratchet_ratio = 0.0;
};

struct EarlyInterventionSweepReport {
  bool ok = false;
  AdaptationRatchetReport baseline;
  std::vector<CounterfactualInterventionPoint> scenarios;
  bool any_escaped_snowball_trap = false;
  int best_bcr_index = -1;
  int minimal_cost_escape_index = -1;
};

inline EarlyInterventionSweepReport evaluate_early_intervention_sweep(
    const AdaptationRatchetParams& base_params,
    const EarlyInterventionSweepConfig& cfg = {}) {
  EarlyInterventionSweepReport sweep;
  if (!detail::finite_nonneg(cfg.buffer_eq_boost_fraction) ||
      !detail::finite_nonneg(cfg.cost_per_year_tau_reduction) ||
      !detail::finite_nonneg(cfg.cost_per_unit_buffer_injection) ||
      !detail::finite_pos(cfg.damage_valuation_scale) ||
      cfg.tau_recognition_reductions.empty() || cfg.buffer_injections.empty()) {
    return sweep;
  }

  sweep.baseline = simulate_adaptation_ratchet(base_params);
  if (!sweep.baseline.ok) return sweep;

  double best_bcr = -1.0;
  double min_escape_cost = std::numeric_limits<double>::infinity();

  for (double dtau_req : cfg.tau_recognition_reductions) {
    if (!detail::finite_nonneg(dtau_req)) return EarlyInterventionSweepReport{};
    for (double dB_req : cfg.buffer_injections) {
      if (!detail::finite_nonneg(dB_req)) return EarlyInterventionSweepReport{};

      AdaptationRatchetParams cf_p = base_params;
      const double actual_dtau = std::min(dtau_req, cf_p.tau_recognition);
      cf_p.tau_recognition = std::max(0.0, cf_p.tau_recognition - actual_dtau);
      // Ensure total tau_0 remains strictly positive.
      if (cf_p.tau_recognition + cf_p.tau_governance + cf_p.tau_build <= 1e-9) {
        cf_p.tau_recognition = 1e-6;
      }

      const double target_B0 = std::min(1.0, cf_p.B0 + dB_req);
      const double actual_dB = std::max(0.0, target_B0 - cf_p.B0);
      cf_p.B0 = target_B0;
      cf_p.B_eq = std::min(1.0, cf_p.B_eq + cfg.buffer_eq_boost_fraction * actual_dB);

      const auto cf_rep = simulate_adaptation_ratchet(cf_p);
      if (!cf_rep.ok) return EarlyInterventionSweepReport{};

      CounterfactualInterventionPoint pt;
      pt.tau_recognition_reduction = actual_dtau;
      pt.buffer_injection = actual_dB;
      pt.effective_tau_recognition = cf_p.tau_recognition;
      pt.effective_B0 = cf_p.B0;
      pt.entered_snowball_trap = cf_rep.entered_snowball_trap;
      pt.escaped_snowball_trap =
          (sweep.baseline.entered_snowball_trap && !cf_rep.entered_snowball_trap);
      pt.buffer_exhausted = cf_rep.buffer_exhausted;
      pt.min_B = cf_rep.min_B;
      pt.cumulative_damage = cf_rep.total_cumulative_damage;
      pt.avoided_cumulative_loss =
          std::max(0.0, sweep.baseline.total_cumulative_damage - cf_rep.total_cumulative_damage);

      const double delta_inv =
          std::max(0.0, cf_rep.total_investment_cost - sweep.baseline.total_investment_cost);
      pt.intervention_cost = cfg.cost_per_year_tau_reduction * actual_dtau +
                             cfg.cost_per_unit_buffer_injection * actual_dB + delta_inv;
      pt.benefit_to_cost_ratio =
          (pt.intervention_cost > 1e-12)
              ? ((cfg.damage_valuation_scale * pt.avoided_cumulative_loss) / pt.intervention_cost)
              : 0.0;
      pt.mean_ratchet_ratio = cf_rep.mean_ratchet_ratio;

      const int cur_idx = static_cast<int>(sweep.scenarios.size());
      if (pt.intervention_cost > 1e-12 && pt.benefit_to_cost_ratio > best_bcr) {
        best_bcr = pt.benefit_to_cost_ratio;
        sweep.best_bcr_index = cur_idx;
      }
      if (pt.escaped_snowball_trap) {
        sweep.any_escaped_snowball_trap = true;
        if (pt.intervention_cost < min_escape_cost) {
          min_escape_cost = pt.intervention_cost;
          sweep.minimal_cost_escape_index = cur_idx;
        }
      }
      sweep.scenarios.push_back(pt);
    }
  }

  sweep.ok = true;
  return sweep;
}

// ============================================================================
// 3. Cross-Territory Adaptation-Lag Ranking & Neutrality Declaration s3.6
//    Care-Ethics Anti-Utilitarian Guardrail
// ============================================================================

enum class RankingPurposeMode {
  // Admissible preventive resilience-support modes:
  PreventiveResilienceSupport,
  AdaptationFinancePrioritization,
  DiagnosticVulnerabilityAudit,

  // Prohibited modes under Neutrality Declaration s3.6 (strictly refused):
  PunitiveExclusion,
  RiskRedlining,
  InsuranceOrCreditDenial,
  CoerciveRiskScoring
};

inline constexpr bool is_admissible_ranking_purpose(RankingPurposeMode mode) noexcept {
  switch (mode) {
    case RankingPurposeMode::PreventiveResilienceSupport:
    case RankingPurposeMode::AdaptationFinancePrioritization:
    case RankingPurposeMode::DiagnosticVulnerabilityAudit:
      return true;
    case RankingPurposeMode::PunitiveExclusion:
    case RankingPurposeMode::RiskRedlining:
    case RankingPurposeMode::InsuranceOrCreditDenial:
    case RankingPurposeMode::CoerciveRiskScoring:
      return false;
  }
  return false;
}

template <RankingPurposeMode Mode>
concept AdmissibleAdaptationPurpose = is_admissible_ranking_purpose(Mode);

enum class FirewallVerdict {
  Admitted,
  RejectedProhibitedUse
};

enum class SnowballRiskTier {
  LowProactive,
  ModerateWatch,
  HighAdaptationLag,
  CriticalSnowballTrap
};

struct TerritoryAdaptationInput {
  std::string territory_id;              // e.g. UN M49 numeric code or ISO3
  std::string territory_name;
  double hazard_rate = 0.03;             // Observed warming / climate hazard velocity r_H >= 0
  double phase_transition_distance = 1.5;// Critical hazard threshold distance dH_crit > 0
  double ndgain_readiness = 0.50;        // ND-GAIN readiness in [0, 1] (higher = faster mobilization)
  double ndgain_vulnerability = 0.45;    // ND-GAIN vulnerability in [0, 1] (higher = lower headroom)
  double disaster_loss_rate = 0.01;      // Annualized climate disaster loss / GDP >= 0
  double fiscal_buffer_ratio = 0.35;     // Fiscal/ecological resilience reserve capacity in [0, 1]
};

struct TerritoryRankingConfig {
  RankingPurposeMode purpose_mode = RankingPurposeMode::PreventiveResilienceSupport;
  double r_safe = 0.75;

  // Transparent empirical calibration parameters for tau_adapt and depletion pressure:
  double tau_rec_min = 1.0;
  double tau_rec_span = 5.0;             // tau_rec = tau_rec_min + (1 - readiness) * tau_rec_span
  double tau_gov_min = 2.0;
  double tau_gov_span = 10.0;            // tau_gov = tau_gov_min + (1 - readiness) * tau_gov_span
  double tau_build_min = 4.0;
  double tau_build_buffer_span = 10.0;
  double tau_build_vuln_span = 6.0;
  double vulnerability_margin_penalty = 0.35; // dH_eff = dH_crit * (1 - penalty * vuln)
  double depletion_weight = 0.60;             // Weight of disaster depletion pressure in support score
};

struct TerritoryAdaptationEntry {
  int rank = 0;                          // 1 = highest preventive resilience-support priority
  std::string territory_id;
  std::string territory_name;
  double tau_recognition = 0.0;
  double tau_governance = 0.0;
  double tau_build = 0.0;
  double tau_adapt = 0.0;
  double tau_phase = 0.0;
  double adaptation_lag_ratio = 0.0;     // R_adapt = tau_adapt / tau_phase
  double tracking_deficit = 0.0;
  double required_tau_reduction = 0.0;
  double disaster_depletion_pressure = 0.0;
  double preventive_support_priority_score = 0.0;
  ResilienceRegime resilience_regime = ResilienceRegime::ProactiveBuffer;
  SnowballRiskTier snowball_risk_tier = SnowballRiskTier::LowProactive;
};

struct TerritoryAdaptationRankingReport {
  bool ok = false;
  bool care_ethics_guardrail_passed = false;
  bool admitted = false;
  RankingPurposeMode purpose_mode = RankingPurposeMode::PreventiveResilienceSupport;
  FirewallVerdict firewall_verdict = FirewallVerdict::RejectedProhibitedUse;
  std::string neutrality_citation;
  std::string refusal_reason;

  int n_territories = 0;
  double mean_adaptation_lag_ratio = 0.0;
  double median_adaptation_lag_ratio = 0.0;
  int count_proactive = 0;
  int count_marginal = 0;
  int count_lock_in = 0;
  int count_runaway = 0;
  int count_critical_snowball = 0;

  std::vector<TerritoryAdaptationEntry> ranked_territories;
};

inline TerritoryAdaptationRankingReport rank_territories_adaptation_lag(
    const std::vector<TerritoryAdaptationInput>& territories,
    const TerritoryRankingConfig& cfg = {}) {
  TerritoryAdaptationRankingReport rep;
  rep.purpose_mode = cfg.purpose_mode;
  rep.neutrality_citation =
      "Neutrality Declaration s3.6 (Care-Ethics Anti-Utilitarian Guardrail): "
      "adaptation-lag rankings are strictly restricted to preventive resilience-support "
      "prioritization, adaptation finance mobilization, and vulnerability diagnostics; "
      "punitive exclusion, risk-redlining, and credit/insurance denial are refused.";

  // Enforce Neutrality Declaration s3.6 Care-Ethics Guardrail BEFORE any scoring!
  if (!is_admissible_ranking_purpose(cfg.purpose_mode)) {
    rep.ok = false;
    rep.care_ethics_guardrail_passed = false;
    rep.admitted = false;
    rep.firewall_verdict = FirewallVerdict::RejectedProhibitedUse;
    rep.refusal_reason =
        "Refused prohibited purpose mode under Neutrality Declaration s3.6: "
        "territory rankings and snowball-risk tiers suppressed to prevent punitive "
        "exclusion, risk-redlining, or coercive risk scoring.";
    rep.ranked_territories.clear();
    return rep;
  }

  rep.care_ethics_guardrail_passed = true;
  rep.admitted = true;
  rep.firewall_verdict = FirewallVerdict::Admitted;

  if (territories.empty() || !detail::finite_pos(cfg.r_safe) || cfg.r_safe > 1.0 ||
      !detail::finite_nonneg(cfg.tau_rec_min) || !detail::finite_nonneg(cfg.tau_rec_span) ||
      !detail::finite_nonneg(cfg.tau_gov_min) || !detail::finite_nonneg(cfg.tau_gov_span) ||
      !detail::finite_nonneg(cfg.tau_build_min) ||
      !detail::finite_nonneg(cfg.tau_build_buffer_span) ||
      !detail::finite_nonneg(cfg.tau_build_vuln_span) ||
      !std::isfinite(cfg.vulnerability_margin_penalty) ||
      cfg.vulnerability_margin_penalty < 0.0 || cfg.vulnerability_margin_penalty >= 0.95 ||
      !detail::finite_nonneg(cfg.depletion_weight)) {
    rep.ok = false;
    return rep;
  }

  rep.ranked_territories.reserve(territories.size());
  std::vector<double> all_r_adapt;
  all_r_adapt.reserve(territories.size());

  for (const auto& t : territories) {
    if (!detail::finite_nonneg(t.hazard_rate) ||
        !detail::finite_pos(t.phase_transition_distance) ||
        !std::isfinite(t.ndgain_readiness) || t.ndgain_readiness < 0.0 ||
        t.ndgain_readiness > 1.0 || !std::isfinite(t.ndgain_vulnerability) ||
        t.ndgain_vulnerability < 0.0 || t.ndgain_vulnerability > 1.0 ||
        !detail::finite_nonneg(t.disaster_loss_rate) ||
        !std::isfinite(t.fiscal_buffer_ratio) || t.fiscal_buffer_ratio < 0.0 ||
        t.fiscal_buffer_ratio > 1.0) {
      rep.ok = false;
      rep.ranked_territories.clear();
      return rep;
    }

    const double rd = t.ndgain_readiness;
    const double vd = t.ndgain_vulnerability;
    const double bf = t.fiscal_buffer_ratio;

    AdaptationTimescaleParams tp;
    tp.hazard_rate = t.hazard_rate;
    tp.phase_transition_distance =
        t.phase_transition_distance * (1.0 - cfg.vulnerability_margin_penalty * vd);
    tp.tau_recognition = cfg.tau_rec_min + (1.0 - rd) * cfg.tau_rec_span;
    tp.tau_governance = cfg.tau_gov_min + (1.0 - rd) * cfg.tau_gov_span;
    tp.tau_build = cfg.tau_build_min + (1.0 - bf) * cfg.tau_build_buffer_span +
                   vd * cfg.tau_build_vuln_span;
    tp.r_safe = cfg.r_safe;

    const auto tr = evaluate_adaptation_timescales(tp);
    if (!tr.ok) {
      rep.ok = false;
      rep.ranked_territories.clear();
      return rep;
    }

    const double depl_pressure =
        t.disaster_loss_rate / (std::max(0.05, bf) * std::max(0.10, rd));
    const double support_score =
        tr.adaptation_lag_ratio * (1.0 + cfg.depletion_weight * depl_pressure);

    SnowballRiskTier tier = SnowballRiskTier::LowProactive;
    if (tr.adaptation_lag_ratio >= 2.0 ||
        (support_score >= 2.2 && tr.adaptation_lag_ratio >= 1.0)) {
      tier = SnowballRiskTier::CriticalSnowballTrap;
      ++rep.count_critical_snowball;
    } else if (tr.adaptation_lag_ratio >= 1.0 || depl_pressure >= 0.60) {
      tier = SnowballRiskTier::HighAdaptationLag;
    } else if (tr.adaptation_lag_ratio >= 0.5 || depl_pressure >= 0.25) {
      tier = SnowballRiskTier::ModerateWatch;
    }

    switch (tr.regime) {
      case ResilienceRegime::ProactiveBuffer:
        ++rep.count_proactive;
        break;
      case ResilienceRegime::MarginalTracking:
        ++rep.count_marginal;
        break;
      case ResilienceRegime::AdaptationLagLockIn:
        ++rep.count_lock_in;
        break;
      case ResilienceRegime::IrreversibleRunawayGap:
        ++rep.count_runaway;
        break;
    }

    TerritoryAdaptationEntry entry;
    entry.territory_id = t.territory_id;
    entry.territory_name = t.territory_name;
    entry.tau_recognition = tp.tau_recognition;
    entry.tau_governance = tp.tau_governance;
    entry.tau_build = tp.tau_build;
    entry.tau_adapt = tr.tau_adapt;
    entry.tau_phase = tr.tau_phase;
    entry.adaptation_lag_ratio = tr.adaptation_lag_ratio;
    entry.tracking_deficit = tr.tracking_deficit;
    entry.required_tau_reduction = tr.required_tau_reduction;
    entry.disaster_depletion_pressure = depl_pressure;
    entry.preventive_support_priority_score = support_score;
    entry.resilience_regime = tr.regime;
    entry.snowball_risk_tier = tier;

    all_r_adapt.push_back(tr.adaptation_lag_ratio);
    rep.ranked_territories.push_back(std::move(entry));
  }

  // Deterministic ranking: highest preventive support priority first, tie-break by R_adapt then ID.
  std::sort(rep.ranked_territories.begin(), rep.ranked_territories.end(),
            [](const TerritoryAdaptationEntry& a, const TerritoryAdaptationEntry& b) {
              if (a.preventive_support_priority_score != b.preventive_support_priority_score) {
                return a.preventive_support_priority_score > b.preventive_support_priority_score;
              }
              if (a.adaptation_lag_ratio != b.adaptation_lag_ratio) {
                return a.adaptation_lag_ratio > b.adaptation_lag_ratio;
              }
              return a.territory_id < b.territory_id;
            });

  for (std::size_t i = 0; i < rep.ranked_territories.size(); ++i) {
    rep.ranked_territories[i].rank = static_cast<int>(i + 1);
  }

  rep.n_territories = static_cast<int>(rep.ranked_territories.size());
  double sum_r = 0.0;
  for (double r : all_r_adapt) sum_r += r;
  rep.mean_adaptation_lag_ratio = sum_r / static_cast<double>(all_r_adapt.size());
  std::sort(all_r_adapt.begin(), all_r_adapt.end());
  const std::size_t mid = all_r_adapt.size() / 2;
  rep.median_adaptation_lag_ratio =
      (all_r_adapt.size() % 2 == 1) ? all_r_adapt[mid]
                                    : (0.5 * (all_r_adapt[mid - 1] + all_r_adapt[mid]));

  rep.ok = true;
  return rep;
}

// Compile-time s3.6 checked overload: fails to compile if invoked with a prohibited purpose mode.
template <RankingPurposeMode Mode>
  requires AdmissibleAdaptationPurpose<Mode>
inline TerritoryAdaptationRankingReport rank_territories_adaptation_lag_checked(
    const std::vector<TerritoryAdaptationInput>& territories,
    TerritoryRankingConfig cfg = {}) {
  cfg.purpose_mode = Mode;
  return rank_territories_adaptation_lag(territories, cfg);
}

}  // namespace climate::adaptation
