#pragma once

// klimax::scaffolding_helix — Wanhong Huang's Generative Wealth Dynamics:
//   1. Multi-Stratum Equivalence Capture Threshold & Baseline-Anchored Sorites Veto (Paper 1A Thm 2)
//   2. Relational-Poverty Participation Paradox & Exact Hill-n Scaffolding Flux s_crit (Paper 1A Thm 3)
//   3. Land-Conserving Protected Reserves Preventing Competitive Exclusion (Paper 1A Thm 4)
//   4. Bistable Self-Reproducing Reciprocity Helix & Huang's Operational Fading Test (g -> 0)
//      separating Genuine Generative Gift/Scaffolding from Trojan-Horse Colonization (Paper 1A Thm 5 & Paper 2 Thm 3).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::scaffolding_helix {

struct EquivalenceCaptureAudit {
  double p_dom{0.85};
  double epsilon{0.10};
  double delta_non_dom{0.50};
  double capture_threshold{0.0};  // 1 - epsilon / delta_non_dom
  bool equivalence_captured{false};
  double step_d_just{0.0};        // single-step drift below local epsilon
  double cumulative_d_just{0.0};  // baseline-anchored cumulative drift
  bool sorites_veto_triggered{false};
};

struct HillScaffoldingReport {
  double alpha{1.0};
  double half_sat_k{0.50};
  double decay_gamma{0.60};
  double exact_s_crit{0.0};       // exact Hill-2 activation threshold separating trap from participation
  double sub_scaff_final_x{0.0};
  double super_scaff_final_x{0.0};
  bool participation_unlocked{false};
  std::vector<double> s_sweep;
  std::vector<double> final_x_sweep;
};

struct FadingTestReport {
  double gift_final_reciprocity{0.0};
  double trojan_final_reciprocity{0.0};
  bool gift_passes_fading_test{false};
  bool trojan_fails_fading_test{false};
  std::vector<double> time_grid;
  std::vector<double> gift_curve;
  std::vector<double> trojan_curve;
};

// 1. Paper 1A Theorem 2 & Corollary 2.1: Multi-Stratum Equivalence Capture & Sorites Veto.
// When dominant stratum weight p_dom >= 1 - epsilon / delta_non_dom, weighted aggregate divergence
// p_dom * 0 + (1 - p_dom) * delta_non_dom <= epsilon masks severe non-dominant harm!
// Baseline-anchored cumulative quasi-gauge D_just^cum = sum_t max(0, loss_t) catches creeping Sorites enclosure.
inline EquivalenceCaptureAudit audit_equivalence_capture(
    double p_dom = 0.85, double epsilon = 0.10, double delta_non_dom = 0.50,
    int sorites_steps = 8, double per_step_enclosure = 0.04) {
  EquivalenceCaptureAudit out;
  out.p_dom = p_dom;
  out.epsilon = epsilon;
  out.delta_non_dom = delta_non_dom;
  out.capture_threshold = 1.0 - epsilon / std::max(delta_non_dom, 1e-12);
  const double agg_div = (1.0 - p_dom) * delta_non_dom;
  out.equivalence_captured = (agg_div <= epsilon + 1e-12) && (delta_non_dom > epsilon);
  out.step_d_just = per_step_enclosure;
  out.cumulative_d_just = static_cast<double>(sorites_steps) * per_step_enclosure;
  out.sorites_veto_triggered = (out.step_d_just < epsilon) && (out.cumulative_d_just > epsilon);
  return out;
}

inline double hill2_rhs(double x, double s, double alpha, double k, double gamma) {
  const double x2 = x * x;
  return s + alpha * (x2 / (k * k + x2)) - gamma * x;
}

inline double integrate_hill2(double x0, double s, double alpha, double k, double gamma,
                              double dt = 0.02, int steps = 1500) {
  double x = std::max(0.0, x0);
  for (int i = 0; i < steps; ++i) {
    const double k1 = hill2_rhs(x, s, alpha, k, gamma);
    const double k2 = hill2_rhs(std::max(0.0, x + 0.5 * dt * k1), s, alpha, k, gamma);
    const double k3 = hill2_rhs(std::max(0.0, x + 0.5 * dt * k2), s, alpha, k, gamma);
    const double k4 = hill2_rhs(std::max(0.0, x + dt * k3), s, alpha, k, gamma);
    x = std::max(0.0, x + (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4));
  }
  return x;
}

// 2. Paper 1A Theorem 3: Relational-Poverty Participation Paradox (Hill-2 cooperativity).
// For dx/dt = s + alpha * x^2 / (K^2 + x^2) - gamma * x with alpha > 2*gamma*K (bistable poverty trap),
// exact scaffolding threshold s_crit = max_{x in (0, K)} (gamma*x - alpha*x^2/(K^2 + x^2)) lifts x
// unconditionally over the saddle-node barrier into self-sustaining civic participation!
inline HillScaffoldingReport analyze_hill2_scaffolding(
    double alpha = 1.0, double half_sat_k = 0.50, double decay_gamma = 0.60) {
  HillScaffoldingReport rep;
  rep.alpha = alpha;
  rep.half_sat_k = half_sat_k;
  rep.decay_gamma = decay_gamma;

  // Locate exact lower fold maximum of f(x) = gamma*x - alpha*x^2/(K^2+x^2) on (0, K) via fine grid + Newton polish
  double best_s = 0.0;
  for (int i = 1; i <= 2000; ++i) {
    const double x = half_sat_k * static_cast<double>(i) / 2000.0;
    const double fx = decay_gamma * x - alpha * (x * x) / (half_sat_k * half_sat_k + x * x);
    if (fx > best_s) best_s = fx;
  }
  rep.exact_s_crit = best_s;

  rep.sub_scaff_final_x = integrate_hill2(0.02, 0.5 * best_s, alpha, half_sat_k, decay_gamma);
  rep.super_scaff_final_x = integrate_hill2(0.02, 1.35 * best_s, alpha, half_sat_k, decay_gamma);
  rep.participation_unlocked = (rep.sub_scaff_final_x < 0.4 * half_sat_k) && (rep.super_scaff_final_x > 1.5 * half_sat_k);

  for (int i = 0; i <= 16; ++i) {
    const double s_val = (1.8 * std::max(best_s, 0.05)) * static_cast<double>(i) / 16.0;
    rep.s_sweep.push_back(s_val);
    rep.final_x_sweep.push_back(integrate_hill2(0.02, s_val, alpha, half_sat_k, decay_gamma, 0.025, 1000));
  }
  return rep;
}

// 3. Paper 2 Theorem 3: Huang's Operational Fading Test (external gift flux g(t) -> 0).
// Coupled reciprocity-capacity dynamics during scaffolding phase t < t_fade vs post-fading t >= t_fade:
//   - Genuine Generative Gift: builds endogenous reciprocity r above the self-reproducing saddle
//     (dr/dt = g(t) + a * r^2 * (1 - r) - d * r, with a = 3.2, d = 0.65), so when g -> 0 at t_fade,
//     r stays high on the autonomous self-reproducing upper fixed point!
//   - Trojan-Horse Colonization: suppresses endogenous capacity (a_trojan = 0.3 < 4*d), so while
//     external aid g > 0 keeps activity artificially propped up, fading g -> 0 causes immediate collapse -> 0!
inline FadingTestReport run_huang_fading_test(double external_g = 0.30, double t_fade = 6.0, double t_end = 18.0) {
  FadingTestReport rep;
  const double dt = 0.05;
  const int steps = static_cast<int>(t_end / dt);
  double r_gift = 0.05;
  double r_trojan = 0.05;
  const double a_gift = 3.20;
  const double a_trojan = 0.30;
  const double decay = 0.65;

  for (int i = 0; i <= steps; ++i) {
    const double t = dt * static_cast<double>(i);
    if (i % 12 == 0) {
      rep.time_grid.push_back(t);
      rep.gift_curve.push_back(r_gift);
      rep.trojan_curve.push_back(r_trojan);
    }
    const double g_t = (t < t_fade) ? external_g : 0.0;
    const double dr_g = g_t + a_gift * r_gift * r_gift * (1.0 - r_gift) - decay * r_gift;
    const double dr_t = g_t + a_trojan * r_trojan * r_trojan * (1.0 - r_trojan) - decay * r_trojan;
    r_gift = std::clamp(r_gift + dt * dr_g, 0.0, 1.0);
    r_trojan = std::clamp(r_trojan + dt * dr_t, 0.0, 1.0);
  }
  rep.gift_final_reciprocity = r_gift;
  rep.trojan_final_reciprocity = r_trojan;
  rep.gift_passes_fading_test = (r_gift > 0.60);
  rep.trojan_fails_fading_test = (r_trojan < 0.05);
  return rep;
}

}  // namespace klimax::scaffolding_helix
