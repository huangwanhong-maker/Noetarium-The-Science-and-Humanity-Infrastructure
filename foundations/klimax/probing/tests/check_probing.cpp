// Pure C++20 verification suite for klimax::probing (ADR 0262):
//   1. Multi-field Schur-complement decimation & Mori-Zwanzig memory kernel
//   2. High-frequency bare-vs-mediated factor separation
//   3. Recursive Dyson expansion (1st-3rd order), Pade [2/1], exact Newton parity
//   4. Probe-Conditioned Fisher Information monotonicity & rank restoration
//   5. Ethical Perturbation Cone Gate (EP1-EP5)
//   6. Non-normal Kreiss/Henrici transient amplification vs. negative eigenvalues
//   7. Exact Active-Probe Collapse Limit (eps_max * chi ~ sqrt(lambda_min))
//   8. Rate-induced tipping (R-tipping) ramp threshold 2*w / (3*sqrt(3))
//   9. Two-Tier Twin-Discrepancy Certificate status routing
//  10. Cellular 2-complex discrete Hodge orthogonality & gauge holonomy invariance
//  11. Port-equivalent hidden-sector non-identifiability witness (O2)

#include <klimax/probing.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstddef>
#include <vector>

using namespace klimax::probing;

namespace {

MultiFieldModel make_three_slow_two_fast_model() {
  MultiFieldModel m;
  m.n_slow = 3;
  m.n_fast = 2;
  m.tau_slow = {1.0, 1.5, 2.0};
  m.tau_fast = {0.04, 0.08};
  // Bare observable coupling matrix: M_SS(0, 2) = M_SS(2, 0) = 0 (no direct 0-2 edge)
  m.M_SS = calx::linalg::Matrix(3);
  m.M_SS(0, 0) = 1.4; m.M_SS(0, 1) = -0.3; m.M_SS(0, 2) = 0.0;
  m.M_SS(1, 0) = -0.2; m.M_SS(1, 1) = 1.8; m.M_SS(1, 2) = -0.25;
  m.M_SS(2, 0) = 0.0; m.M_SS(2, 1) = -0.15; m.M_SS(2, 2) = 1.2;
  // Latent fast factors mediate strong effective coupling between 0 and 2
  m.M_SF = {
      0.8, 0.1,
      0.2, 0.6,
      0.75, -0.3
  };
  m.M_FS = {
      0.7, 0.15, 0.85,
      -0.2, 0.5, 0.4
  };
  m.M_FF = calx::linalg::Matrix(2);
  m.M_FF(0, 0) = 2.5; m.M_FF(0, 1) = -0.3;
  m.M_FF(1, 0) = 0.2; m.M_FF(1, 1) = 3.0;
  return m;
}

OrientedTwoComplex make_collar_2complex() {
  // 4 vertices (0,1,2,3), 5 edges: e0=(0->1), e1=(1->2), e2=(2->3), e3=(3->0), e4=(0->2)
  // 1 filled triangular face f0 = (+e0 + e1 - e4), leaving cycle (e2 + e3 + e4) as beta_1 = 1 cavity
  OrientedTwoComplex K;
  K.n_vertices = 4;
  K.n_edges = 5;
  K.n_faces = 1;
  K.d0.assign(5 * 4, 0.0);
  auto set_e = [&](std::size_t e, std::size_t u, std::size_t v) {
    K.d0[e * 4 + u] = -1.0;
    K.d0[e * 4 + v] = +1.0;
  };
  set_e(0, 0, 1);
  set_e(1, 1, 2);
  set_e(2, 2, 3);
  set_e(3, 3, 0);
  set_e(4, 0, 2);
  K.d1 = {1.0, 1.0, 0.0, 0.0, -1.0};
  return K;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1 & 2: Schur decimation, bare-vs-mediated separation, and Mori-Zwanzig kernel
  {
    auto m = make_three_slow_two_fast_model();
    auto p0 = evaluate_schur_frequency(m, 0.0);
    s.require("schur_dc_nonsingular", !p0.singular);
    s.require("schur_mediated_confounding_nonzero",
              std::fabs(p0.mediated_delta(0, 2).real()) > 0.2);

    auto sep = separate_bare_and_mediated_from_probes(m, 0.0, 1e4);
    s.check("bare_coupling_recovery", sep.bare_max_abs_err, 1e-4);
    s.check("mediated_coupling_recovery", sep.mediated_max_abs_err, 1e-4);
    s.require("static_confounding_detected", sep.static_confounding_error > 0.2);
    s.check("tau_slow_0_recovery", sep.recovered_tau_slow[0] - 1.0, 1e-4);
    s.check("tau_slow_2_recovery", sep.recovered_tau_slow[2] - 2.0, 1e-4);

    // Mori-Zwanzig memory kernel integrates to -mediated_delta(0)
    std::vector<double> lags;
    const double dt = 0.0005;
    for (int k = 0; k <= 1200; ++k) lags.push_back(k * dt);
    auto mz = evaluate_mori_zwanzig_kernel(m, lags);
    double integral_02 = 0.0;
    for (std::size_t k = 0; k + 1 < mz.size(); ++k) {
      integral_02 += 0.5 * dt * (mz[k].K(0, 2) + mz[k + 1].K(0, 2));
    }
    s.check("mori_zwanzig_integral_matches_static_schur",
            integral_02 - (-p0.mediated_delta(0, 2).real()), 1e-3);
    s.require("mori_zwanzig_memory_decay",
              mz.front().frobenius_norm > mz.back().frobenius_norm * 100.0);
  }

  // 3: Recursive Dyson expansion & Pade [2/1] accuracy
  {
    calx::linalg::Matrix H(2);
    H(0, 0) = 2.0; H(0, 1) = -0.4;
    H(1, 0) = -0.4; H(1, 1) = 1.6;
    auto rep = compute_dyson_expansion(H, {0.8, 0.5}, {0.3, 0.2}, {1.0, 0.5}, 0.15);
    s.require("dyson_newton_converged", rep.newton_converged);
    s.require("dyson3_beats_linear", rep.dyson3_err < rep.linear_err * 1e-2);
    s.require("pade21_accurate", rep.pade21_err <= rep.dyson3_err + 1e-12);
    s.require("r_pert_positive", rep.r_pert_cubic > 0.0);
  }

  // 4: Probe-Conditioned Fisher Information monotonicity & rank restoration
  {
    std::vector<std::vector<double>> passive_J = {
        {1.0, 0.0, 0.0},
        {0.5, 0.0, 0.0}
    };
    auto f_pass = analyze_probe_fisher(passive_J, 0.1);
    s.require("passive_fisher_rank_deficient",
              f_pass.numerical_rank == 1 && !f_pass.full_rank);

    auto active_J = passive_J;
    active_J.push_back({0.2, 1.0, 0.0});
    active_J.push_back({-0.1, 0.3, 1.2});
    auto f_act = analyze_probe_fisher(active_J, 0.1);
    s.require("active_fisher_full_rank_restored",
              f_act.full_rank && f_act.numerical_rank == 3);
    s.require("fisher_loewner_monotone", f_act.lambda_min > f_pass.lambda_min);
  }

  // 5: Ethical Perturbation Cone Gate (EP1-EP5)
  {
    EthicalConeSpec spec;
    ProbeProposal valid_p;
    valid_p.t_apply = 1.0;
    valid_p.predicted_min_state = 0.6;
    valid_p.amplitude_eps = 0.05;
    valid_p.duration = 2.0;
    valid_p.informed_scope = true;
    valid_p.audit_probe_fraction = 0.05;
    s.require("ethical_cone_admits_valid",
              check_ethical_perturbation_cone(spec, valid_p).admitted);

    ProbeProposal hindsight_p = valid_p;
    hindsight_p.t_apply = -0.1;
    s.require("ethical_cone_blocks_ep1_hindsight",
              !check_ethical_perturbation_cone(spec, hindsight_p).admitted);

    ProbeProposal unsafe_amp = valid_p;
    unsafe_amp.amplitude_eps = 0.30;
    s.require("ethical_cone_blocks_ep3_oversize",
              !check_ethical_perturbation_cone(spec, unsafe_amp).admitted);

    ProbeProposal suppressed_audit = valid_p;
    suppressed_audit.audit_probe_fraction = 0.001;
    s.require("ethical_cone_blocks_ep5_suppressed_audit",
              !check_ethical_perturbation_cone(spec, suppressed_audit).admitted);
  }

  // 6: Non-normal transient amplification despite strictly negative eigenvalues
  {
    calx::linalg::Matrix A(2);
    A(0, 0) = -1.0; A(0, 1) = 12.0;
    A(1, 0) = 0.0;  A(1, 1) = -1.0;
    auto nn = analyze_non_normal_amplification(
        A, 5.0, 200, {0.1, 0.25, 0.5, 1.0, 2.0}, {0.0, 0.5, 1.0, 2.0});
    s.check("non_normal_stable_abscissa", nn.spectral_abscissa - (-1.0), 1e-12);
    s.check("non_normal_henrici_exact", nn.henrici_departure - 12.0, 1e-12);
    s.require("non_normal_large_transient_surge", nn.max_transient_gain > 4.0);
    s.require("non_normal_kreiss_exceeds_unity", nn.kreiss_lower_bound > 1.5);
    s.require("kreiss_lower_bounds_peak_gain",
              nn.max_transient_gain >= nn.kreiss_lower_bound - 1e-9);
  }

  // 7: Exact Active-Probe Collapse Limit scaling sqrt(lambda_min)
  {
    auto p_far = evaluate_active_collapse_limit(0.64, 1.0, 0.25, 0.02);
    auto p_near = evaluate_active_collapse_limit(0.01, 1.0, 0.25, 0.02);
    s.check("active_collapse_exact_sqrt_scaling",
            (p_far.max_safe_signal / p_near.max_safe_signal) - 8.0, 1e-12);
    s.require("active_collapse_crosses_detection_floor",
              !p_far.below_detection_floor && p_near.below_detection_floor);
  }

  // 8: Rate-induced tipping (R-tipping) ramp probe
  {
    double w = 1.0;
    double rc = 2.0 * w / (3.0 * std::sqrt(3.0));
    auto r_safe = simulate_rtipping_ramp_probe(0.90 * rc, w);
    auto r_tip = simulate_rtipping_ramp_probe(1.08 * rc, w);
    s.require("rtipping_below_rcrit_tracks", !r_safe.tipped);
    s.require("rtipping_above_rcrit_escapes", r_tip.tipped);
  }

  // 9: Two-Tier Twin-Discrepancy Certificate
  {
    auto c_ok = certify_twin_discrepancy(0.02, 0.03, 0.04, 0.05, 0.15, false);
    s.require("twin_cert_valid_extrapolation",
              c_ok.bound_valid &&
                  c_ok.status == TwinCertificateStatus::CertifiedSimulatedExtrapolation);
    auto c_stop = certify_twin_discrepancy(0.05, 0.12, 0.08, 0.10, 0.15, false);
    s.require("twin_cert_triggers_restraint",
              c_stop.status == TwinCertificateStatus::StopActRegardingRestraint);
  }

  // 10: Cellular 2-complex discrete Hodge orthogonality & gauge holonomy invariance
  {
    auto K = make_collar_2complex();
    std::vector<double> omega = {1.2, -0.7, 0.9, 1.5, -0.4};
    auto hd = decompose_hodge_1cochain(K, omega);
    s.check("hodge_d1_d0_nilpotent", hd.nilpotency_d1_d0_norm, 1e-13);
    s.check("hodge_exact_coexact_orth", hd.inner_exact_coexact, 1e-12);
    s.check("hodge_exact_harmonic_orth", hd.inner_exact_harmonic, 1e-12);
    s.check("hodge_coexact_harmonic_orth", hd.inner_coexact_harmonic, 1e-12);
    s.check("hodge_pythagorean_exact", hd.pythagorean_residual, 1e-12);
    s.require("hodge_harmonic_cavity_detected", hd.energy_harmonic > 0.1);

    double gdiff = check_gauge_holonomy_invariance(K, omega, {3.1, -2.4, 0.8, 5.5});
    s.check("gauge_holonomy_exact_invariance", gdiff, 1e-12);
  }

  // 11: Port-equivalent hidden sectors (Obstruction O2)
  {
    MultiFieldModel m1;
    m1.n_slow = 2; m1.n_fast = 1;
    m1.tau_slow = {1.0, 1.0}; m1.tau_fast = {0.1};
    m1.M_SS = calx::linalg::Matrix(2);
    m1.M_SS(0, 0) = 1.5; m1.M_SS(0, 1) = 0.0;
    m1.M_SS(1, 0) = 0.0; m1.M_SS(1, 1) = 1.5;
    m1.M_SF = {1.0, 1.0};
    m1.M_FS = {1.0, 1.0};
    m1.M_FF = calx::linalg::Matrix(1);
    m1.M_FF(0, 0) = 2.0;

    MultiFieldModel m2 = m1;
    m2.n_fast = 2;
    m2.tau_fast = {0.1, 0.1};
    const double s2 = 1.0 / std::sqrt(2.0);
    m2.M_SF = {s2, s2, s2, s2};
    m2.M_FS = {s2, s2, s2, s2};
    m2.M_FF = calx::linalg::Matrix(2);
    m2.M_FF(0, 0) = 2.0; m2.M_FF(0, 1) = 0.0;
    m2.M_FF(1, 0) = 0.0; m2.M_FF(1, 1) = 2.0;

    auto pe = verify_port_equivalent_hidden_sectors(m1, m2, {0.0, 0.5, 2.0, 10.0, 50.0});
    s.require("obstruction_o2_port_equivalent_hidden_sectors",
              pe.port_indistinguishable);
    s.check("obstruction_o2_zero_boundary_diff", pe.max_transfer_diff, 1e-13);
  }

  return s.done();
}
