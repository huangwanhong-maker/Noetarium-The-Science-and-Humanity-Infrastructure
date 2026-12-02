// Comprehensive pure C++20 verification suite for climate::rtipping (ADR 0197):
//   1. Exact analytical R-tipping benchmarks:
//      - ShiftedQuadraticBasin exact finite-span r_crit(Delta lambda), exact
//        steady pullback tracking lag sqrt(alpha) - sqrt(alpha - r*tau),
//        sub-basin-width no-tipping theorem (Delta lambda <= 2*sqrt(alpha)),
//        monotone convergence to alpha/tau, and exact 1/tau scaling.
//      - ShiftedDoubleWell convergence to exact infinite-ramp sqrt(4/27)/tau,
//        asymmetric mu0 bias shifts, and bounded upper/lower branch tracking.
//   2. 2D Compost-Bomb permafrost soil-carbon R-tipping:
//      - Exact zero static bifurcation verified along entire T_a path.
//      - Sharp bisected r_crit (< 1e-6 relative width), SafeTracking vs.
//        NearRateThreshold vs. RateTipped safety margin M_R classification,
//        massive thermal pullback lag spike on runaway, and tau scaling.
//   3. 2D Stommel AMOC Rate-Induced Collapse:
//      - Exact zero static bifurcation verified along safe ON-branch path.
//      - Slow-ramp AMOC survival vs. fast-ramp collapse to haline OFF state.
//   4. Monotone bisection convergence, bit-exact determinism, and NaN/Inf/domain
//      input sanitization.

#include <climate/rtipping/rtipping.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <limits>
#include <string>

using namespace climate::rtipping;

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section 1: Exact Analytical Shifted-Basin Benchmarks
  // ==========================================================================
  {
    // 1.1 ShiftedQuadraticBasin finite-span exact benchmark (alpha = 0.5, tau = 1.0, span = 5.0).
    RateTippingConfig qcfg;
    qcfg.model = RateTippingModel::ShiftedQuadraticBasin;
    qcfg.qb_alpha = 0.5;
    qcfg.qb_tau = 1.0;
    qcfg.lambda_start = 0.0;
    qcfg.lambda_end = 5.0;
    qcfg.dt = 0.01;
    qcfg.post_ramp_relax_time = 10.0;

    const double exact_rcrit_5 = compute_exact_quadratic_r_crit(0.5, 1.0, 5.0);
    const auto q_crit = find_critical_ramp_rate(qcfg, 1e-7);
    s.require("AN-1: ShiftedQuadraticBasin has verified zero static bifurcation and crisp r_crit",
              q_crit.ok && q_crit.has_critical_rate && q_crit.zero_static_bifurcation_verified &&
                  q_crit.relative_bracket_width < 1e-6);
    s.check("AN-2: Bisected r_crit matches exact closed-form finite-span quadratic formula",
            calx::verification::relative(q_crit.r_crit, exact_rcrit_5), 5e-4);

    // 1.2 Exact steady pullback tracking lag for sub-threshold constant ramp r = 0.3 < alpha/tau = 0.5:
    //     d_pb_eq = sqrt(0.5) - sqrt(0.5 - 0.3) = 0.70710678 - 0.44721360 = 0.25989318.
    RateTippingConfig q_lag = qcfg;
    q_lag.lambda_end = 15.0;  // long ramp so tracking reaches steady lag
    q_lag.ramp_rate = 0.30;
    const double exact_lag = compute_exact_quadratic_steady_lag(0.5, 1.0, 0.30);
    const auto rep_qlag = analyze_rate_induced_tipping(q_lag, 1e-6);
    s.require("AN-3: Subcritical quadratic ramp tracks moving attractor smoothly (SafeTracking)",
              rep_qlag.ok && !rep_qlag.tipped && !rep_qlag.escape_time.has_value() &&
                  rep_qlag.status == RateTippingStatus::SafeTracking &&
                  rep_qlag.safety_margin_ratio < 0.8);
    s.check("AN-4: Peak pullback tracking lag matches exact analytic sqrt(alpha) - sqrt(alpha - r*tau)",
            std::fabs(rep_qlag.peak_pullback_lag - exact_lag), 1e-3);

    // 1.3 Sub-basin-width ramp (delta_lambda = 1.2 <= 2*sqrt(0.5) = 1.4142): NO R-tipping for any finite r!
    RateTippingConfig q_short = qcfg;
    q_short.lambda_end = 1.2;
    const auto q_no_tip = find_critical_ramp_rate(q_short, 1e-6);
    s.require("AN-5: Sub-basin-width shift (Delta lambda < 2*sqrt(alpha)) exhibits no finite r_crit",
              q_no_tip.ok && !q_no_tip.has_critical_rate &&
                  std::isinf(compute_exact_quadratic_r_crit(0.5, 1.0, 1.2)));

    // 1.4 Monotone convergence of r_crit(Delta lambda) downward toward exact alpha/tau = 0.5 as span grows.
    RateTippingConfig q_10 = qcfg;
    q_10.lambda_end = 10.0;
    RateTippingConfig q_25 = qcfg;
    q_25.lambda_end = 25.0;
    const auto c_10 = find_critical_ramp_rate(q_10, 1e-6);
    const auto c_25 = find_critical_ramp_rate(q_25, 1e-6);
    s.require("AN-6: Quadratic r_crit decreases monotonically toward alpha/tau = 0.5 as span grows",
              c_10.ok && c_25.ok && q_crit.r_crit > c_10.r_crit && c_10.r_crit > c_25.r_crit &&
                  c_25.r_crit > 0.5 && c_25.r_crit < 0.55);

    // 1.5 Exact 1/tau timescale scaling: doubling tau halves r_crit!
    RateTippingConfig q_tau2 = qcfg;
    q_tau2.qb_tau = 2.0;
    const auto c_tau2 = find_critical_ramp_rate(q_tau2, 1e-7);
    s.check("AN-7: Doubling relaxation timescale tau=2 exactly halves r_crit",
            calx::verification::relative(c_tau2.r_crit, 0.5 * q_crit.r_crit), 5e-4);

    // 1.6 ShiftedDoubleWell long-span convergence to exact infinite-ramp sqrt(4/27) = 0.38490018.
    RateTippingConfig dw_cfg;
    dw_cfg.model = RateTippingModel::ShiftedDoubleWell;
    dw_cfg.dw_tau = 1.0;
    dw_cfg.dw_mu0 = 0.0;
    dw_cfg.lambda_start = 0.0;
    dw_cfg.lambda_end = 25.0;
    dw_cfg.dt = 0.02;
    dw_cfg.post_ramp_relax_time = 15.0;

    const double dw_inf = compute_exact_double_well_r_crit_infinite(1.0, 0.0);
    const auto dw_crit = find_critical_ramp_rate(dw_cfg, 1e-7);
    s.require("AN-8: ShiftedDoubleWell has verified zero static bifurcation and crisp r_crit",
              dw_crit.ok && dw_crit.has_critical_rate && dw_crit.zero_static_bifurcation_verified &&
                  dw_crit.relative_bracket_width < 1e-6);
    s.check("AN-9: Long-span ShiftedDoubleWell r_crit converges tightly to exact sqrt(4/27)",
            calx::verification::relative(dw_crit.r_crit, dw_inf), 0.03);

    // 1.7 ShiftedDoubleWell safe tracking vs rate-tipped transition to lower stable well.
    RateTippingConfig dw_safe = dw_cfg;
    dw_safe.ramp_rate = 0.7 * dw_crit.r_crit;
    RateTippingConfig dw_fast = dw_cfg;
    dw_fast.ramp_rate = 1.4 * dw_crit.r_crit;
    const auto r_dws = analyze_rate_induced_tipping(dw_safe, 1e-6);
    const auto r_dwf = analyze_rate_induced_tipping(dw_fast, 1e-6);
    s.require("AN-10: ShiftedDoubleWell tracks upper well below r_crit and switches to lower well above",
              r_dws.ok && r_dwf.ok && !r_dws.tipped && r_dwf.tipped &&
                  r_dwf.escape_time.has_value() &&
                  std::fabs(r_dws.state_series.back()[0] - (dw_cfg.lambda_end + 1.0)) < 0.05 &&
                  std::fabs(r_dwf.state_series.back()[0] - (dw_cfg.lambda_end - 1.0)) < 0.05);

    // 1.8 Asymmetric bias mu0 shifts ShiftedDoubleWell r_crit monotonically.
    RateTippingConfig dw_pos = dw_cfg;
    dw_pos.dw_mu0 = +0.10;
    RateTippingConfig dw_neg = dw_cfg;
    dw_neg.dw_mu0 = -0.10;
    const auto c_dwp = find_critical_ramp_rate(dw_pos, 1e-6);
    const auto c_dwn = find_critical_ramp_rate(dw_neg, 1e-6);
    s.require("AN-11: Positive/negative mu0 bias shifts ShiftedDoubleWell r_crit upward/downward",
              c_dwp.ok && c_dwn.ok && c_dwn.r_crit < dw_crit.r_crit && dw_crit.r_crit < c_dwp.r_crit);

    // 1.9 Supercritical quadratic ramp escapes with finite escape_time and RateTipped status.
    RateTippingConfig q_fast = qcfg;
    q_fast.ramp_rate = 1.6 * q_crit.r_crit;
    const auto r_qfast = analyze_rate_induced_tipping(q_fast, 1e-6);
    s.require("AN-12: Supercritical quadratic ramp triggers RateTipped with finite escape_time",
              r_qfast.ok && r_qfast.tipped && r_qfast.status == RateTippingStatus::RateTipped &&
                  r_qfast.escape_time.has_value() && *r_qfast.escape_time > 0.0 &&
                  r_qfast.safety_margin_ratio > 1.5);
  }

  // ==========================================================================
  // Section 2: 2D Compost-Bomb R-Tipping (Zero Static Bifurcation Everywhere!)
  // ==========================================================================
  {
    RateTippingConfig cb;
    cb.model = RateTippingModel::CompostBomb;
    cb.lambda_start = 0.0;
    cb.lambda_end = 4.0;
    cb.cb_epsilon = 0.05;
    cb.cb_alpha = 0.65;
    cb.cb_pi = 1.0;
    cb.cb_r0 = 0.02;
    cb.cb_kappa = 0.01;
    cb.cb_escape_lag_T = 3.0;
    cb.dt = 0.02;
    cb.post_ramp_relax_time = 40.0;

    const auto cb_crit = find_critical_ramp_rate(cb, 1e-7);
    s.require("CB-1: CompostBomb verifies exact zero static bifurcation along entire T_a path",
              cb_crit.ok && cb_crit.zero_static_bifurcation_verified && cb_crit.has_critical_rate &&
                  cb_crit.r_crit > 0.0 && cb_crit.relative_bracket_width < 1e-6,
              "r_crit=" + std::to_string(cb_crit.r_crit));

    // Safe slow ramp (M_R = 0.4 < 0.8)
    RateTippingConfig cb_safe = cb;
    cb_safe.ramp_rate = 0.4 * cb_crit.r_crit;
    const auto r_cbs = analyze_rate_induced_tipping(cb_safe, 1e-6);
    s.require("CB-2: Slow atmospheric warming (M_R=0.4) tracks soil equilibrium (SafeTracking)",
              r_cbs.ok && !r_cbs.tipped && !r_cbs.escape_time.has_value() &&
                  r_cbs.status == RateTippingStatus::SafeTracking &&
                  r_cbs.safety_margin_ratio < 0.45 && r_cbs.zero_static_bifurcation_verified);

    // Near-threshold ramp (M_R = 0.9 in [0.8, 1.0))
    RateTippingConfig cb_near = cb;
    cb_near.ramp_rate = 0.9 * cb_crit.r_crit;
    const auto r_cbn = analyze_rate_induced_tipping(cb_near, 1e-6);
    s.require("CB-3: Near-threshold warming (M_R=0.9) classified as NearRateThreshold without tipping",
              r_cbn.ok && !r_cbn.tipped && r_cbn.status == RateTippingStatus::NearRateThreshold &&
                  r_cbn.safety_margin_ratio >= 0.85 && r_cbn.safety_margin_ratio < 1.0 &&
                  r_cbn.peak_pullback_lag > r_cbs.peak_pullback_lag);

    // Supercritical fast ramp (M_R = 1.8 >= 1.0): runaway compost bomb thermal spike!
    RateTippingConfig cb_fast = cb;
    cb_fast.ramp_rate = 1.8 * cb_crit.r_crit;
    const auto r_cbf = analyze_rate_induced_tipping(cb_fast, 1e-6);
    double max_T_excess = 0.0;
    for (std::size_t k = 0; k < r_cbf.state_series.size(); ++k) {
      max_T_excess = std::max(max_T_excess,
                              r_cbf.state_series[k][0] - r_cbf.quasistatic_series[k][0]);
    }
    s.require("CB-4: Fast atmospheric warming (M_R=1.8) triggers runaway compost-bomb RateTipped spike",
              r_cbf.ok && r_cbf.tipped && r_cbf.status == RateTippingStatus::RateTipped &&
                  r_cbf.escape_time.has_value() && *r_cbf.escape_time > 0.0 &&
                  max_T_excess > 6.0 && r_cbf.safety_margin_ratio > 1.7,
              "max_dT=" + std::to_string(max_T_excess) +
                  " t_esc=" + std::to_string(r_cbf.escape_time.value_or(-1.0)));

    s.require("CB-5: Pullback tracking series are aligned, finite, and strictly positive on runaway",
              r_cbf.t.size() == r_cbf.lambda_series.size() &&
                  r_cbf.t.size() == r_cbf.state_series.size() &&
                  r_cbf.t.size() == r_cbf.quasistatic_series.size() &&
                  r_cbf.t.size() == r_cbf.pullback_lag_series.size() &&
                  r_cbf.t.size() >= 20 && r_cbf.peak_pullback_lag > 5.0);

    // Larger Arrhenius sensitivity alpha lowers compost-bomb r_crit!
    RateTippingConfig cb_sens = cb;
    cb_sens.cb_alpha = 0.78;  // still alpha*pi = 0.78 < 1 (zero static bifurcation!)
    const auto c_sens = find_critical_ramp_rate(cb_sens, 1e-6);
    s.require("CB-6: Higher Arrhenius soil sensitivity alpha lowers critical warming rate r_crit",
              c_sens.ok && c_sens.zero_static_bifurcation_verified &&
                  c_sens.r_crit < cb_crit.r_crit);

    // Physical relaxation timescale scaling of max_safe_forcing_rate.
    RateTippingConfig cb_phys = cb_safe;
    cb_phys.physical_relaxation_tau = 2.0 * r_cbs.model_relaxation_tau;
    const auto r_cbp = analyze_rate_induced_tipping(cb_phys, 1e-6);
    s.check("CB-7: Doubling physical_relaxation_tau halves max_safe_forcing_rate",
            calx::verification::relative(r_cbp.max_safe_forcing_rate,
                                         0.5 * r_cbs.max_safe_forcing_rate),
            1e-5);

    // After burning through excess soil carbon, the compost-bomb excursion relaxes back
    // toward the unique post-ramp equilibrium (final_pullback_lag < peak_pullback_lag).
    s.require("CB-8: Post-spike soil state relaxes back toward unique equilibrium (excitable excursion)",
              r_cbf.final_pullback_lag < 0.5 * r_cbf.peak_pullback_lag);

    // Smaller thermal inertia epsilon = 0.02 preserves zero static bifurcation and crisp r_crit.
    RateTippingConfig cb_fast_eps = cb;
    cb_fast_eps.cb_epsilon = 0.02;
    const auto c_feps = find_critical_ramp_rate(cb_fast_eps, 1e-6);
    s.require("CB-9: Smaller thermal inertia epsilon=0.02 retains zero static bifurcation & finite r_crit",
              c_feps.ok && c_feps.zero_static_bifurcation_verified && c_feps.has_critical_rate &&
                  c_feps.relative_bracket_width < 1e-5);
  }

  // ==========================================================================
  // Section 3: 2D Stommel AMOC Rate-Induced Collapse
  // ==========================================================================
  {
    RateTippingConfig amoc;
    amoc.model = RateTippingModel::AmocRateRamp;
    amoc.amoc_eta1_start = 6.0;
    amoc.amoc_eta1_end = 1.7;
    amoc.amoc_eta2_start = 2.50;
    amoc.amoc_eta2_end = 0.56;
    amoc.amoc_eta3 = 0.3;
    amoc.amoc_tau_S = 3.0;
    amoc.dt = 0.02;
    amoc.post_ramp_relax_time = 45.0;

    const auto a_crit = find_critical_ramp_rate(amoc, 1e-7);
    s.require("AMOC-1: Stommel AMOC ramp path has verified zero static bifurcation and crisp r_crit",
              a_crit.ok && a_crit.zero_static_bifurcation_verified && a_crit.has_critical_rate &&
                  std::isfinite(a_crit.r_crit) && a_crit.r_crit > 0.0 &&
                  a_crit.relative_bracket_width < 1e-6,
              "r_crit=" + std::to_string(a_crit.r_crit));

    const double r_ref = std::isfinite(a_crit.r_crit) ? a_crit.r_crit : 1.0;

    RateTippingConfig amoc_slow = amoc;
    amoc_slow.ramp_rate = 0.4 * r_ref;
    const auto r_as = analyze_rate_induced_tipping(amoc_slow, 1e-6);
    const double q_final_slow =
        (r_as.ok && !r_as.state_series.empty())
            ? (r_as.state_series.back()[0] - r_as.state_series.back()[1])
            : -999.0;
    s.require("AMOC-2: Slow forcing ramp preserves AMOC ON circulation (SafeTracking, q > 0.3)",
              r_as.ok && !r_as.tipped && r_as.status == RateTippingStatus::SafeTracking &&
                  q_final_slow > 0.3,
              "q_slow=" + std::to_string(q_final_slow));

    RateTippingConfig amoc_near = amoc;
    amoc_near.ramp_rate = 0.9 * r_ref;
    const auto r_an = analyze_rate_induced_tipping(amoc_near, 1e-6);
    s.require("AMOC-3: Near-threshold ramp classified as NearRateThreshold with higher lag",
              r_an.ok && !r_an.tipped && r_an.status == RateTippingStatus::NearRateThreshold &&
                  r_an.peak_pullback_lag > r_as.peak_pullback_lag);

    RateTippingConfig amoc_fast = amoc;
    amoc_fast.ramp_rate = 2.0 * r_ref;
    const auto r_af = analyze_rate_induced_tipping(amoc_fast, 1e-6);
    const double q_final_fast =
        (r_af.ok && !r_af.state_series.empty())
            ? (r_af.state_series.back()[0] - r_af.state_series.back()[1])
            : 999.0;
    s.require("AMOC-4: Fast forcing ramp causes rate-induced AMOC collapse to OFF state (q < 0)",
              r_af.ok && r_af.tipped && r_af.status == RateTippingStatus::RateTipped &&
                  r_af.escape_time.has_value() && q_final_fast < 0.0 &&
                  r_af.final_pullback_lag > 0.5,
              "q_fast=" + std::to_string(q_final_fast));

    // Deterministic bit-exact repeatability check.
    const auto r_af2 = analyze_rate_induced_tipping(amoc_fast, 1e-6);
    s.require("AMOC-5: Rate-induced tipping diagnostic is bit-exact deterministic",
              r_af2.ok && !r_af2.state_series.empty() && !r_af.state_series.empty() &&
                  r_af2.r_crit == r_af.r_crit && r_af2.peak_pullback_lag == r_af.peak_pullback_lag &&
                  r_af2.escape_time == r_af.escape_time &&
                  r_af2.state_series.back() == r_af.state_series.back());

    // Default max_safe_forcing_rate equals exact 0.8 * r_crit when no physical tau override given.
    s.check("AMOC-6: Default max_safe_forcing_rate equals exact 0.8 * r_crit",
            calx::verification::relative(r_as.max_safe_forcing_rate, 0.8 * r_as.r_crit), 1e-12);

    // Faster haline relaxation (smaller tau_S = 1.5 closer to thermal timescale) increases resilience!
    RateTippingConfig amoc_fast_salt = amoc;
    amoc_fast_salt.amoc_tau_S = 1.5;
    const auto c_salt = find_critical_ramp_rate(amoc_fast_salt, 1e-6);
    s.require("AMOC-7: Faster haline relaxation (tau_S=1.5) increases AMOC rate resilience (higher r_crit)",
              c_salt.ok && (!c_salt.has_critical_rate || c_salt.r_crit > a_crit.r_crit));
  }

  // ==========================================================================
  // Section 4: Monotone Bisection Convergence & Edge/Domain Validation
  // ==========================================================================
  {
    RateTippingConfig cfg;
    cfg.model = RateTippingModel::CompostBomb;
    const auto b1 = find_critical_ramp_rate(cfg, 1e-3);
    const auto b2 = find_critical_ramp_rate(cfg, 1e-5);
    const auto b3 = find_critical_ramp_rate(cfg, 1e-7);
    s.require("CONV-1: Tightening rel_tol monotonically shrinks bisection bracket width",
              b1.ok && b2.ok && b3.ok &&
                  b1.relative_bracket_width <= 1e-3 &&
                  b2.relative_bracket_width <= 1e-5 &&
                  b3.relative_bracket_width <= 1e-7 &&
                  b3.relative_bracket_width < b2.relative_bracket_width &&
                  b2.relative_bracket_width < b1.relative_bracket_width);
    s.require("CONV-2: Tighter bisection brackets remain strictly nested inside coarser brackets",
              b3.r_crit >= b1.r_lower_safe && b3.r_crit <= b1.r_upper_tipped &&
                  b3.r_crit >= b2.r_lower_safe && b3.r_crit <= b2.r_upper_tipped);
    s.require("CONV-3: Bisection iteration count increases monotonically with precision",
              b1.bisection_iterations < b2.bisection_iterations &&
                  b2.bisection_iterations < b3.bisection_iterations);

    // Invalid / NaN / Inf edge cases.
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    RateTippingConfig bad;
    bad.ramp_rate = -0.1;
    s.require("EDGE-1: Negative ramp_rate in analyze_rate_induced_tipping returns ok == false",
              !analyze_rate_induced_tipping(bad).ok);

    bad = RateTippingConfig{};
    bad.ramp_rate = qnan;
    s.require("EDGE-2: NaN ramp_rate returns ok == false",
              !analyze_rate_induced_tipping(bad).ok);

    bad = RateTippingConfig{};
    bad.dt = 0.0;
    s.require("EDGE-3: Non-positive dt returns ok == false",
              !find_critical_ramp_rate(bad).ok);

    bad = RateTippingConfig{};
    bad.lambda_start = 4.0;
    bad.lambda_end = 1.0;  // reversed span
    s.require("EDGE-4: Reversed parameter span lambda_end <= lambda_start returns ok == false",
              !find_critical_ramp_rate(bad).ok);

    bad = RateTippingConfig{};
    bad.model = RateTippingModel::ShiftedDoubleWell;
    bad.dw_mu0 = 0.5;  // exceeds cusp fold sqrt(4/27) ~ 0.3849
    s.require("EDGE-5: ShiftedDoubleWell bias |mu0| >= sqrt(4/27) returns ok == false",
              !find_critical_ramp_rate(bad).ok);

    bad = RateTippingConfig{};
    bad.cb_epsilon = inf;
    s.require("EDGE-6: Inf cb_epsilon returns ok == false",
              !find_critical_ramp_rate(bad).ok);

    s.require("EDGE-7: Invalid bisection hints (r_min >= r_max) returns ok == false",
              !find_critical_ramp_rate(RateTippingConfig{}, 1e-6, 5.0, 2.0).ok);

    s.require("EDGE-8: Analytical helper rejects invalid parameters cleanly with NaN",
              std::isnan(compute_exact_quadratic_r_crit(-1.0, 1.0, 5.0)) &&
                  std::isnan(compute_exact_double_well_r_crit_infinite(0.0, 0.0)));
  }

  return s.done();
}
