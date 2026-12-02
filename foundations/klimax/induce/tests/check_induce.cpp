// Comprehensive pure C++20 verification suite for klimax::induce (ADR 0193):
// (A) Dynamical-System Slow Meta-Structure, Koopman/EDMD Generator Induction,
//     Restoring-Force Norm Signature & Fourth-Channel Rule-Drift Detector
// (B) Generative-Formalism Inverse Maximum-Entropy & Fisher Equivalence-Class
//     Non-Identifiability Diagnostics
// (C) Relational Enforcement & Counterfactual Sanction Discriminator
// (D) Cross-Formalism Epistemic Identifiability & Norm-Taxonomy Adjudicator
// (E) Edge-Case, Constant-Column & NaN/Inf Safety Fortress

#include <klimax/induce.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

using namespace klimax::induce;

namespace {

bool all_finite(const std::vector<double>& v) {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

bool dyn_finite(const DynamicalNormInductionReport& r) {
  return std::isfinite(r.one_step_r2) && std::isfinite(r.slow_mode_eigenvalue) &&
         std::isfinite(r.fast_mode_eigenvalue) && std::isfinite(r.timescale_separation_ratio) &&
         std::isfinite(r.restoring_force_strength) &&
         std::isfinite(r.restoring_asymmetry_score) &&
         std::isfinite(r.fourth_channel_drift_max) &&
         std::isfinite(r.fourth_channel_drift_mean) &&
         all_finite(r.candidate_meta_structure_basis) &&
         all_finite(r.epoch_drift_series);
}

bool gen_finite(const GenerativeNormInductionReport& r) {
  return std::isfinite(r.log_likelihood) && std::isfinite(r.kl_from_baseline) &&
         std::isfinite(r.feature_match_error) && std::isfinite(r.fisher_condition_number) &&
         std::isfinite(r.ambiguity_radius) && std::isfinite(r.sloppy_direction_fraction) &&
         all_finite(r.maxent_weights) && all_finite(r.induced_distribution) &&
         all_finite(r.fisher_eigenvalues) && all_finite(r.sloppy_eigenvector);
}

bool enf_finite(const EnforcementDiscriminationReport& r) {
  return std::isfinite(r.deviation_peer_corr) && std::isfinite(r.deviation_restoration_corr) &&
         std::isfinite(r.exit_openness_rate) && std::isfinite(r.sanction_asymmetry);
}

bool adj_finite(const EmpiricalNormAdjudicationReport& r) {
  return std::isfinite(r.identifiability_confidence) &&
         std::isfinite(r.observational_equivalence_risk);
}

// Compute exact exponential-family distribution p_k \propto q_k * exp(<theta, phi_k>)
// and expected features E_p[phi].
struct ExactExpFamily {
  std::vector<double> p;
  std::vector<double> phi_bar;
};

ExactExpFamily forward_exp_family(const std::vector<std::vector<double>>& Phi,
                                  const std::vector<double>& theta,
                                  const std::vector<double>& q_in = {}) {
  const std::size_t K = Phi.size();
  const std::size_t m = theta.size();
  ExactExpFamily out;
  out.p.assign(K, 0.0);
  out.phi_bar.assign(m, 0.0);
  std::vector<double> q = q_in.empty() ? std::vector<double>(K, 1.0 / static_cast<double>(K)) : q_in;

  std::vector<double> logits(K, 0.0);
  double max_lg = -std::numeric_limits<double>::infinity();
  for (std::size_t k = 0; k < K; ++k) {
    double lg = std::log(q[k]);
    for (std::size_t j = 0; j < m; ++j) {
      lg += theta[j] * Phi[k][j];
    }
    logits[k] = lg;
    max_lg = std::max(max_lg, lg);
  }
  double z = 0.0;
  for (std::size_t k = 0; k < K; ++k) {
    out.p[k] = std::exp(logits[k] - max_lg);
    z += out.p[k];
  }
  for (std::size_t k = 0; k < K; ++k) {
    out.p[k] /= z;
    for (std::size_t j = 0; j < m; ++j) {
      out.phi_bar[j] += out.p[k] * Phi[k][j];
    }
  }
  return out;
}

double vec_max_abs_diff(const std::vector<double>& a, const std::vector<double>& b) {
  double best = 0.0;
  const std::size_t n = std::min(a.size(), b.size());
  for (std::size_t i = 0; i < n; ++i) {
    best = std::max(best, std::fabs(a[i] - b[i]));
  }
  return best;
}

double vec_abs_dot(const std::vector<double>& a, const std::vector<double>& b) {
  double s = 0.0;
  const std::size_t n = std::min(a.size(), b.size());
  for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
  return std::fabs(s);
}

double vec_norm(const std::vector<double>& v) {
  double s = 0.0;
  for (double x : v) s += x * x;
  return std::sqrt(s);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // Section A: Dynamical-System Slow Meta-Structure & Koopman/EDMD Induction
  // ==========================================================================

  // A1. Rotated non-symmetric coupled slow-fast system:
  //     A = R(theta) * [[0.98, 0.12], [0.0, 0.50]] * R(theta)^T, theta = 0.5 rad
  //     Exact eigenvalues: 0.98 (slow), 0.50 (fast).
  //     Exact slow state eigenvector: [cos(0.5), sin(0.5)].
  const double rot_theta = 0.5;
  const double c_th = std::cos(rot_theta);
  const double s_th = std::sin(rot_theta);
  // Exact matrix construction: A = R * T * R^T where R = [[c,-s],[s,c]], T = [[0.98,0.12],[0,0.50]]
  // Note: R^T = [[c, s], [-s, c]], so T * R^T = [[0.98 c - 0.12 s, 0.98 s + 0.12 c], [-0.50 s, 0.50 c]].
  const double m00 = c_th * (0.98 * c_th - 0.12 * s_th) - s_th * (-0.50 * s_th);
  const double m01 = c_th * (0.98 * s_th + 0.12 * c_th) - s_th * (0.50 * c_th);
  const double m10 = s_th * (0.98 * c_th - 0.12 * s_th) + c_th * (-0.50 * s_th);
  const double m11 = s_th * (0.98 * s_th + 0.12 * c_th) + c_th * (0.50 * c_th);

  // A0. Exact low-noise rotated coupled slow-fast system verifying precision spectral recovery.
  {
    Xoshiro256StarStar rng(10000193ULL);
    const std::size_t T = 201;
    std::vector<std::vector<double>> traj_exact(T, std::vector<double>(2, 0.0));
    traj_exact[0] = {2.0, -1.5};
    for (std::size_t t = 0; t + 1 < T; ++t) {
      const double x0 = traj_exact[t][0];
      const double x1 = traj_exact[t][1];
      traj_exact[t + 1][0] = m00 * x0 + m01 * x1 + 1e-4 * rng.next_normal();
      traj_exact[t + 1][1] = m10 * x0 + m11 * x1 + 1e-4 * rng.next_normal();
    }
    const DynamicalNormInductionReport r_ex = induce_dynamical_meta_norm(traj_exact, 1e-8, 50);
    s.require("A0. Low-noise coupled slow-fast exact eigenvalue recovery (0.98 vs 0.50, ratio > 30)",
              dyn_finite(r_ex) && std::fabs(r_ex.slow_mode_eigenvalue - 0.98) < 1e-3 &&
                  std::fabs(r_ex.fast_mode_eigenvalue - 0.50) < 1e-3 &&
                  r_ex.timescale_separation_ratio > 30.0 && r_ex.one_step_r2 > 0.999,
              "slow=" + std::to_string(r_ex.slow_mode_eigenvalue) +
                  ", fast=" + std::to_string(r_ex.fast_mode_eigenvalue) +
                  ", ratio=" + std::to_string(r_ex.timescale_separation_ratio));
  }

  std::vector<std::vector<double>> traj_slow_fast;
  {
    Xoshiro256StarStar rng(20260193ULL);
    const std::size_t T = 1601;
    traj_slow_fast.resize(T, std::vector<double>(2, 0.0));
    traj_slow_fast[0] = {1.8, -1.0};
    for (std::size_t t = 0; t + 1 < T; ++t) {
      const double x0 = traj_slow_fast[t][0];
      const double x1 = traj_slow_fast[t][1];
      traj_slow_fast[t + 1][0] = m00 * x0 + m01 * x1 + 0.03 * rng.next_normal();
      traj_slow_fast[t + 1][1] = m10 * x0 + m11 * x1 + 0.03 * rng.next_normal();
    }
  }

  const DynamicalNormInductionReport r_sf =
      induce_dynamical_meta_norm(traj_slow_fast, 1e-4, 200);

  s.require("A1. Slow-fast report dimensions and finiteness",
            dyn_finite(r_sf) && r_sf.n_steps == 1600 && r_sf.dim == 2 &&
                r_sf.candidate_meta_structure_basis.size() == 2);
  s.check("A2. Slow-fast Koopman slow eigenvalue error vs 0.98",
          std::fabs(r_sf.slow_mode_eigenvalue - 0.98), 0.015);
  s.check("A3. Slow-fast Koopman fast eigenvalue error vs 0.50",
          std::fabs(r_sf.fast_mode_eigenvalue - 0.50), 0.06);
  s.require("A4. Slow-fast timescale separation ratio > 5.0",
            r_sf.timescale_separation_ratio > 5.0,
            "ratio=" + std::to_string(r_sf.timescale_separation_ratio));
  s.require("A5. Slow-fast one-step R^2 > 0.90",
            r_sf.one_step_r2 > 0.90,
            "r2=" + std::to_string(r_sf.one_step_r2));
  s.require("A6. Slow-fast positive restoring force and asymmetry",
            r_sf.restoring_force_strength > 0.25 && r_sf.restoring_asymmetry_score > 0.25,
            "strength=" + std::to_string(r_sf.restoring_force_strength) +
                ", asym=" + std::to_string(r_sf.restoring_asymmetry_score));

  const std::vector<double> true_slow_vec = {c_th, s_th};
  s.check("A7. Slow meta-structure basis alignment error (1 - |dot|)",
          1.0 - vec_abs_dot(r_sf.candidate_meta_structure_basis, true_slow_vec), 0.02);
  s.check("A8. Slow meta-structure basis unit-norm error",
          std::fabs(vec_norm(r_sf.candidate_meta_structure_basis) - 1.0), 1e-12);
  s.require("A9. Stationary slow-fast trajectory has low drift and classifies ENDOGENOUS_RESTORING_NORM_CANDIDATE",
            r_sf.fourth_channel_drift_max < 0.25 && r_sf.detected_rule_shift_epochs.empty() &&
                r_sf.induced_classification == "ENDOGENOUS_RESTORING_NORM_CANDIDATE",
            "drift_max=" + std::to_string(r_sf.fourth_channel_drift_max) +
                ", class=" + r_sf.induced_classification);

  // A2. Nonlinear 3D slow-fast coupled system with cubic restoring potential along orthogonal modes.
  std::vector<std::vector<double>> traj_nl;
  {
    Xoshiro256StarStar rng(987654321ULL);
    const std::size_t T = 701;
    traj_nl.resize(T, std::vector<double>(3, 0.0));
    double u = 1.8;
    double w1 = 0.7;
    double w2 = -0.6;
    const double inv_s2 = 1.0 / std::sqrt(2.0);
    for (std::size_t t = 0; t < T; ++t) {
      traj_nl[t] = {inv_s2 * (u + w1), inv_s2 * (u - w1), w2};
      const double u_next = 0.98 * u + 0.015 * std::sin(w1) + 0.035 * rng.next_normal();
      const double w1_next = 0.52 * w1 - 0.04 * w1 * w1 * w1 + 0.05 * rng.next_normal();
      const double w2_next = 0.48 * w2 - 0.03 * w2 * w2 * w2 + 0.05 * rng.next_normal();
      u = u_next;
      w1 = w1_next;
      w2 = w2_next;
    }
  }
  const DynamicalNormInductionReport r_nl = induce_dynamical_meta_norm(traj_nl, 1e-4, 100);
  s.require("A10. Nonlinear 3D slow-fast system recovers slow~0.98, ratio>5, R^2>0.9, ENDOGENOUS",
            dyn_finite(r_nl) && std::fabs(r_nl.slow_mode_eigenvalue - 0.98) < 0.025 &&
                r_nl.timescale_separation_ratio > 5.0 && r_nl.one_step_r2 > 0.90 &&
                r_nl.restoring_force_strength > 0.20 &&
                r_nl.induced_classification == "ENDOGENOUS_RESTORING_NORM_CANDIDATE",
            "slow=" + std::to_string(r_nl.slow_mode_eigenvalue) +
                ", fast=" + std::to_string(r_nl.fast_mode_eigenvalue) +
                ", ratio=" + std::to_string(r_nl.timescale_separation_ratio));

  // Verify snapshot-pair API matches trajectory API identically.
  {
    std::vector<std::vector<double>> X0(traj_nl.begin(), traj_nl.end() - 1);
    std::vector<std::vector<double>> X1(traj_nl.begin() + 1, traj_nl.end());
    const DynamicalNormInductionReport r_snap =
        induce_dynamical_meta_norm_snapshots(X0, X1, 1e-4, 100);
    s.require("A11. Snapshot-pair API matches trajectory API exactly",
              r_snap.slow_mode_eigenvalue == r_nl.slow_mode_eigenvalue &&
                  r_snap.fast_mode_eigenvalue == r_nl.fast_mode_eigenvalue &&
                  r_snap.one_step_r2 == r_nl.one_step_r2 &&
                  r_snap.restoring_force_strength == r_nl.restoring_force_strength &&
                  r_snap.induced_classification == r_nl.induced_classification);
  }

  // A3. Mid-series Fourth-Channel rule shift (Claim 6.1):
  //     T = 601 (600 pairs), epoch_window = 75 -> 8 epochs; generator flips at t = 300.
  std::vector<std::vector<double>> traj_shift;
  {
    Xoshiro256StarStar rng(44440193ULL);
    const std::size_t T = 601;
    traj_shift.resize(T, std::vector<double>(2, 0.0));
    traj_shift[0] = {1.2, -0.9};
    for (std::size_t t = 0; t + 1 < T; ++t) {
      const double x0 = traj_shift[t][0];
      const double x1 = traj_shift[t][1];
      if (t < 300) {
        // Regime 1: axis 0 slow (0.96), axis 1 fast restoring (0.45)
        traj_shift[t + 1][0] = 0.96 * x0 + 0.05 * rng.next_normal();
        traj_shift[t + 1][1] = 0.45 * x1 + 0.05 * rng.next_normal();
      } else {
        // Regime 2: Fourth-Channel generator shift! Axis 1 slow (0.96), axis 0 fast (0.45)
        traj_shift[t + 1][0] = 0.45 * x0 + 0.05 * rng.next_normal();
        traj_shift[t + 1][1] = 0.96 * x1 + 0.05 * rng.next_normal();
      }
    }
  }
  const DynamicalNormInductionReport r_shift = induce_dynamical_meta_norm(traj_shift, 1e-4, 75);
  std::size_t peak_epoch = 0;
  for (std::size_t e = 1; e < r_shift.epoch_drift_series.size(); ++e) {
    if (r_shift.epoch_drift_series[e] > r_shift.epoch_drift_series[peak_epoch]) {
      peak_epoch = e;
    }
  }
  const bool found_epoch_3 =
      std::find(r_shift.detected_rule_shift_epochs.begin(),
                r_shift.detected_rule_shift_epochs.end(), 3) !=
      r_shift.detected_rule_shift_epochs.end();

  s.require("A12. Mid-series rule shift spikes fourth_channel_drift_max sharply vs stationary",
            dyn_finite(r_shift) && r_shift.fourth_channel_drift_max > 0.50 &&
                r_shift.fourth_channel_drift_max > 3.0 * r_sf.fourth_channel_drift_max &&
                r_shift.fourth_channel_drift_max > 2.0 * r_shift.fourth_channel_drift_mean,
            "shift_max=" + std::to_string(r_shift.fourth_channel_drift_max) +
                ", stat_max=" + std::to_string(r_sf.fourth_channel_drift_max));
  s.require("A13. Rule-shift peak lands right at mid-series transition epoch 3",
            peak_epoch == 3 && found_epoch_3,
            "peak_epoch=" + std::to_string(peak_epoch));
  s.require("A14. Mid-series rule shift classifies as FOURTH_CHANNEL_RULE_SHIFT",
            r_shift.induced_classification == "FOURTH_CHANNEL_RULE_SHIFT",
            "class=" + r_shift.induced_classification);

  // A4. Exogenous isotropic confinement (all modes rapidly damped equally, no slow meta-structure).
  std::vector<std::vector<double>> traj_exo;
  {
    Xoshiro256StarStar rng(77770193ULL);
    const std::size_t T = 501;
    traj_exo.resize(T, std::vector<double>(2, 0.0));
    traj_exo[0] = {1.0, -1.0};
    for (std::size_t t = 0; t + 1 < T; ++t) {
      traj_exo[t + 1][0] = 0.58 * traj_exo[t][0] + 0.15 * rng.next_normal();
      traj_exo[t + 1][1] = 0.56 * traj_exo[t][1] + 0.15 * rng.next_normal();
    }
  }
  const DynamicalNormInductionReport r_exo = induce_dynamical_meta_norm(traj_exo, 1e-4, 80);
  s.require("A15. Isotropic external well classifies as EXOGENOUS_CONFINEMENT_CANDIDATE",
            dyn_finite(r_exo) && r_exo.restoring_force_strength > 0.08 &&
                r_exo.timescale_separation_ratio < 2.0 &&
                r_exo.induced_classification == "EXOGENOUS_CONFINEMENT_CANDIDATE",
            "slow=" + std::to_string(r_exo.slow_mode_eigenvalue) +
                ", ratio=" + std::to_string(r_exo.timescale_separation_ratio) +
                ", class=" + r_exo.induced_classification);

  // A5. Pure i.i.d. white noise -> low restoring force, PASSIVE_DRIFT_OR_NOISE.
  std::vector<std::vector<double>> traj_noise;
  {
    Xoshiro256StarStar rng(11110193ULL);
    const std::size_t T = 501;
    traj_noise.resize(T, std::vector<double>(2, 0.0));
    for (std::size_t t = 0; t < T; ++t) {
      traj_noise[t][0] = rng.next_normal();
      traj_noise[t][1] = rng.next_normal();
    }
  }
  const DynamicalNormInductionReport r_noise = induce_dynamical_meta_norm(traj_noise, 1e-4, 80);
  s.require("A16. Pure white noise yields low R^2, low restoring force, PASSIVE_DRIFT_OR_NOISE",
            dyn_finite(r_noise) && r_noise.one_step_r2 < 0.10 &&
                r_noise.restoring_force_strength < 0.08 &&
                r_noise.detected_rule_shift_epochs.empty() &&
                r_noise.induced_classification == "PASSIVE_DRIFT_OR_NOISE",
            "r2=" + std::to_string(r_noise.one_step_r2) +
                ", restore=" + std::to_string(r_noise.restoring_force_strength) +
                ", class=" + r_noise.induced_classification);

  // A6. Pure 2D random walk -> low restoring force, PASSIVE_DRIFT_OR_NOISE.
  std::vector<std::vector<double>> traj_rw;
  {
    Xoshiro256StarStar rng(22220193ULL);
    const std::size_t T = 601;
    traj_rw.resize(T, std::vector<double>(2, 0.0));
    for (std::size_t t = 0; t + 1 < T; ++t) {
      traj_rw[t + 1][0] = traj_rw[t][0] + 0.1 * rng.next_normal();
      traj_rw[t + 1][1] = traj_rw[t][1] + 0.1 * rng.next_normal();
    }
  }
  const DynamicalNormInductionReport r_rw = induce_dynamical_meta_norm(traj_rw, 1e-4, 100);
  s.require("A17. Pure random walk yields low restoring force and PASSIVE_DRIFT_OR_NOISE",
            dyn_finite(r_rw) && r_rw.restoring_force_strength < 0.08 &&
                r_rw.detected_rule_shift_epochs.empty() &&
                r_rw.induced_classification == "PASSIVE_DRIFT_OR_NOISE",
            "restore=" + std::to_string(r_rw.restoring_force_strength) +
                ", class=" + r_rw.induced_classification);

  // ==========================================================================
  // Section B: Generative-Formalism Inverse MaxEnt & Equivalence-Class Induction
  // ==========================================================================

  // B1. Full-rank feature matrix (K = 8 action profiles, m = 3 independent features).
  const std::vector<std::vector<double>> Phi_full = {
      {0.0, 0.0, 0.0},
      {1.0, 0.0, 0.0},
      {0.0, 1.0, 0.0},
      {1.0, 1.0, 0.0},
      {0.0, 0.0, 1.0},
      {1.0, 0.0, 1.0},
      {0.0, 1.0, 1.0},
      {1.0, 1.0, 1.0},
  };
  const std::vector<double> theta_true = {0.90, -0.70, 0.55};
  const ExactExpFamily exact_full = forward_exp_family(Phi_full, theta_true);

  const GenerativeNormInductionReport g_full =
      induce_generative_norm_class(Phi_full, exact_full.phi_bar, 1e-2, 1e-10);

  s.require("B1. Full-rank MaxEnt converges cleanly and produces normalized distribution",
            gen_finite(g_full) && g_full.converged && g_full.iterations > 0 &&
                g_full.iterations < 40 &&
                std::fabs(std::accumulate(g_full.induced_distribution.begin(),
                                          g_full.induced_distribution.end(), 0.0) -
                          1.0) < 1e-12);
  s.check("B2. Full-rank MaxEnt feature match error", g_full.feature_match_error, 1e-6);
  s.check("B3. Full-rank MaxEnt ground-truth weight recovery max |theta_hat - theta*|",
          vec_max_abs_diff(g_full.maxent_weights, theta_true), 1e-6);
  s.check("B4. Full-rank MaxEnt ground-truth distribution recovery max |p_hat - p*|",
          vec_max_abs_diff(g_full.induced_distribution, exact_full.p), 1e-7);
  s.require("B5. Full-rank MaxEnt Fisher diagnostics confirm full identifiability",
            g_full.identifiable_rank == 3 && g_full.sloppy_direction_fraction == 0.0 &&
                g_full.fisher_condition_number < 20.0 && g_full.ambiguity_radius < 0.1,
            "rank=" + std::to_string(g_full.identifiable_rank) +
                ", cond=" + std::to_string(g_full.fisher_condition_number) +
                ", r_amb=" + std::to_string(g_full.ambiguity_radius));
  s.require("B6. Full-rank MaxEnt reports KL > 0, passive sanction flag = true, WELL_IDENTIFIED_REGULARITY",
            g_full.kl_from_baseline > 0.10 && g_full.requires_perturbation_or_sanction_evidence &&
                g_full.epistemic_status == "WELL_IDENTIFIED_REGULARITY",
            "kl=" + std::to_string(g_full.kl_from_baseline) +
                ", status=" + g_full.epistemic_status);

  // B2. Non-uniform baseline prior recovery & zero-KL null test.
  {
    const std::vector<double> q_prior = {0.25, 0.05, 0.15, 0.10, 0.20, 0.05, 0.12, 0.08};
    const ExactExpFamily exact_prior = forward_exp_family(Phi_full, theta_true, q_prior);
    const GenerativeNormInductionReport g_prior =
        induce_generative_norm_class(Phi_full, exact_prior.phi_bar, 1e-2, 1e-10, q_prior, true);
    s.require("B7. Non-uniform baseline prior exact weight recovery and explicit evidence flag",
              gen_finite(g_prior) && g_prior.converged &&
                  vec_max_abs_diff(g_prior.maxent_weights, theta_true) < 1e-6 &&
                  g_prior.feature_match_error < 1e-6 &&
                  !g_prior.requires_perturbation_or_sanction_evidence);

    const ExactExpFamily null_prior = forward_exp_family(Phi_full, {0.0, 0.0, 0.0}, q_prior);
    const GenerativeNormInductionReport g_null =
        induce_generative_norm_class(Phi_full, null_prior.phi_bar, 1e-2, 1e-10, q_prior);
    s.check("B8. Zero-tilt prior reproduces zero KL divergence from baseline",
            g_null.kl_from_baseline, 1e-12);
  }

  // B3. Collinear / redundant features proving GR observational equivalence-class non-identifiability!
  //     Feature 3 = Feature 0 + Feature 1 identically across all K = 8 profiles.
  //     Two distinct generative rules:
  //       theta_A = [ 0.80, -0.50, 0.60, 0.00]
  //       theta_B = [ 0.20, -1.10, 0.60, 0.60]  (theta_B = theta_A + 0.60 * [-1, -1, 0, 1])
  //     yield IDENTICAL manifest probability distributions p_k!
  const std::vector<std::vector<double>> Phi_collinear = {
      {0.0, 0.0, 0.0, 0.0},
      {1.0, 0.0, 0.0, 1.0},
      {0.0, 1.0, 0.0, 1.0},
      {1.0, 1.0, 0.0, 2.0},
      {0.0, 0.0, 1.0, 0.0},
      {1.0, 0.0, 1.0, 1.0},
      {0.0, 1.0, 1.0, 1.0},
      {1.0, 1.0, 1.0, 2.0},
  };
  const std::vector<double> theta_rule_A = {0.80, -0.50, 0.60, 0.00};
  const std::vector<double> theta_rule_B = {0.20, -1.10, 0.60, 0.60};
  const ExactExpFamily ex_A = forward_exp_family(Phi_collinear, theta_rule_A);
  const ExactExpFamily ex_B = forward_exp_family(Phi_collinear, theta_rule_B);

  s.check("B9. Distinct collinear generative rules A and B produce identical manifest distribution",
          vec_max_abs_diff(ex_A.p, ex_B.p), 1e-15);

  const GenerativeNormInductionReport g_col =
      induce_generative_norm_class(Phi_collinear, ex_A.phi_bar, 1e-2, 1e-9);

  s.require("B10. Collinear MaxEnt still converges and matches manifest distribution accurately",
            gen_finite(g_col) && g_col.converged && g_col.feature_match_error < 1e-6 &&
                vec_max_abs_diff(g_col.induced_distribution, ex_A.p) < 1e-7);
  s.require("B11. Collinear Fisher spectrum exposes rank 3/4, sloppy_fraction = 0.25, lambda_min ~ 0",
            g_col.identifiable_rank == 3 &&
                std::fabs(g_col.sloppy_direction_fraction - 0.25) < 1e-12 &&
                g_col.fisher_eigenvalues[0] < 1e-10,
            "rank=" + std::to_string(g_col.identifiable_rank) +
                ", sloppy=" + std::to_string(g_col.sloppy_direction_fraction) +
                ", lam0=" + std::to_string(g_col.fisher_eigenvalues[0]));
  s.require("B12. Collinear system reports huge condition number, large ambiguity_radius, EQUIVALENCE_CLASS_AMBIGUOUS",
            g_col.fisher_condition_number > 1e6 && g_col.ambiguity_radius > 50.0 &&
                g_col.epistemic_status == "EQUIVALENCE_CLASS_AMBIGUOUS",
            "cond=" + std::to_string(g_col.fisher_condition_number) +
                ", r_amb=" + std::to_string(g_col.ambiguity_radius) +
                ", status=" + g_col.epistemic_status);

  const double inv_s3 = 1.0 / std::sqrt(3.0);
  const std::vector<double> true_null_dir = {inv_s3, inv_s3, 0.0, -inv_s3};
  s.check("B13. Sloppy eigenvector aligns exactly with equivalence-class null direction (1 - |dot|)",
          1.0 - vec_abs_dot(g_col.sloppy_eigenvector, true_null_dir), 1e-10);

  // B4. Structurally underdetermined (m > K - 1) and infeasible target outside convex hull.
  {
    const std::vector<std::vector<double>> Phi_under = {
        {1.0, 0.0, 0.5, -0.5, 0.2},
        {0.0, 1.0, 0.5, 0.5, -0.2},
        {0.5, 0.5, 1.0, 0.0, 0.0},
    };
    const GenerativeNormInductionReport g_under =
        induce_generative_norm_class(Phi_under, {0.5, 0.5, 0.65, 0.0, 0.0}, 1e-2, 1e-8);
    s.require("B14. Underdetermined system (K=3, m=5) reports UNDERDETERMINED_OBSERVATIONAL",
              gen_finite(g_under) && g_under.identifiable_rank <= 2 &&
                  g_under.sloppy_direction_fraction >= 0.5 &&
                  g_under.epistemic_status == "UNDERDETERMINED_OBSERVATIONAL",
              "rank=" + std::to_string(g_under.identifiable_rank) +
                  ", status=" + g_under.epistemic_status);

    // Target [5.0, 5.0, 5.0] lies far outside [0, 1]^3 convex hull of Phi_full.
    const GenerativeNormInductionReport g_infeas =
        induce_generative_norm_class(Phi_full, {5.0, 5.0, 5.0}, 1e-2, 1e-4);
    s.require("B15. Infeasible target stays finite, exposes large match error, UNDERDETERMINED_OBSERVATIONAL",
              gen_finite(g_infeas) && g_infeas.feature_match_error > 1.0 &&
                  g_infeas.epistemic_status == "UNDERDETERMINED_OBSERVATIONAL",
              "err=" + std::to_string(g_infeas.feature_match_error) +
                  ", status=" + g_infeas.epistemic_status);
  }

  // ==========================================================================
  // Section C: Relational Enforcement & Counterfactual Sanction Discriminator
  // ==========================================================================

  // C1. Habitual / Self-Enforcing Regularity: strong self-correction, negligible peer reaction.
  std::vector<EnforcementEpisode> eps_habitual;
  {
    Xoshiro256StarStar rng(314159ULL);
    for (int i = 0; i < 60; ++i) {
      const double d = 0.15 + 1.2 * rng.next_uniform();
      const double p = 0.02 * rng.next_uniform();
      const double c = 0.80 * d + 0.04 * rng.next_normal();
      const double ex = (i % 5 == 0) ? 1.0 : 0.0;
      eps_habitual.push_back({d, p, c, ex});
    }
  }
  const EnforcementDiscriminationReport e_hab = test_relational_enforcement(eps_habitual);
  s.require("C1. Habitual regularity: high restoration corr, low peer corr, HABITUAL_REGULARITY",
            enf_finite(e_hab) && e_hab.deviation_restoration_corr > 0.85 &&
                std::fabs(e_hab.deviation_peer_corr) < 0.30 &&
                e_hab.sanction_asymmetry < -0.50 &&
                e_hab.enforcement_signature == "HABITUAL_REGULARITY",
            "peer_r=" + std::to_string(e_hab.deviation_peer_corr) +
                ", rest_r=" + std::to_string(e_hab.deviation_restoration_corr) +
                ", sig=" + e_hab.enforcement_signature);

  // C2. Relational / Custodial Normative Enforcement: proportional peer response + open exit.
  std::vector<EnforcementEpisode> eps_relational;
  {
    Xoshiro256StarStar rng(271828ULL);
    for (int i = 0; i < 60; ++i) {
      const double d = 0.15 + 1.2 * rng.next_uniform();
      const double p = 0.85 * d + 0.05 * rng.next_uniform();
      const double c = 0.75 * d + 0.04 * rng.next_normal();
      const double ex = (i % 4 == 0) ? 1.0 : 0.0;  // 25% exit openness
      eps_relational.push_back({d, p, c, ex});
    }
  }
  const EnforcementDiscriminationReport e_rel = test_relational_enforcement(eps_relational);
  s.require("C2. Relational enforcement: high peer & rest corr, open exit, RELATIONAL_NORMATIVE_ENFORCEMENT",
            enf_finite(e_rel) && e_rel.deviation_peer_corr > 0.85 &&
                e_rel.deviation_restoration_corr > 0.80 &&
                e_rel.exit_openness_rate >= 0.20 &&
                std::fabs(e_rel.sanction_asymmetry) < 0.30 &&
                e_rel.enforcement_signature == "RELATIONAL_NORMATIVE_ENFORCEMENT",
            "peer_r=" + std::to_string(e_rel.deviation_peer_corr) +
                ", exit=" + std::to_string(e_rel.exit_openness_rate) +
                ", asym=" + std::to_string(e_rel.sanction_asymmetry) +
                ", sig=" + e_rel.enforcement_signature);

  // C3. Coercive / Colonizing Compliance: extreme penalty + suppressed exit.
  std::vector<EnforcementEpisode> eps_coercive;
  {
    Xoshiro256StarStar rng(6660193ULL);
    for (int i = 0; i < 60; ++i) {
      const double d = 0.05 + 0.25 * rng.next_uniform();
      const double p = 4.0 + 3.0 * d + 0.2 * rng.next_uniform();
      const double c = 0.90 * d;
      const double ex = 0.0;  // exit suppressed
      eps_coercive.push_back({d, p, c, ex});
    }
  }
  const EnforcementDiscriminationReport e_coerc = test_relational_enforcement(eps_coercive);
  s.require("C3. Coercive compliance (extreme penalty + suppressed exit): COERCIVE_COMPLIANCE_CANDIDATE",
            enf_finite(e_coerc) && e_coerc.exit_openness_rate < 0.05 &&
                e_coerc.sanction_asymmetry > 0.70 &&
                e_coerc.enforcement_signature == "COERCIVE_COMPLIANCE_CANDIDATE",
            "exit=" + std::to_string(e_coerc.exit_openness_rate) +
                ", asym=" + std::to_string(e_coerc.sanction_asymmetry) +
                ", sig=" + e_coerc.enforcement_signature);

  // C4. Coercive variance-collapsed compliance (tightly clamped deviations + zero exit + punitive floor).
  std::vector<EnforcementEpisode> eps_collapse;
  {
    Xoshiro256StarStar rng(8880193ULL);
    for (int i = 0; i < 50; ++i) {
      const double d = 0.10 + 0.015 * rng.next_uniform();
      const double p = 0.95 + 0.10 * rng.next_uniform();
      const double c = 0.09;
      eps_collapse.push_back({d, p, c, 0.0});
    }
  }
  const EnforcementDiscriminationReport e_col = test_relational_enforcement(eps_collapse);
  s.require("C4. Coercive variance-collapsed compliance classifies as COERCIVE_COMPLIANCE_CANDIDATE",
            enf_finite(e_col) && e_col.exit_openness_rate == 0.0 &&
                e_col.enforcement_signature == "COERCIVE_COMPLIANCE_CANDIDATE",
            "asym=" + std::to_string(e_col.sanction_asymmetry) +
                ", sig=" + e_col.enforcement_signature);

  // C5. Exit-retaliation coercion (exit attempted occasionally but met with extreme retaliation).
  std::vector<EnforcementEpisode> eps_retaliate;
  {
    Xoshiro256StarStar rng(9990193ULL);
    for (int i = 0; i < 50; ++i) {
      const double d = 0.20 + 0.50 * rng.next_uniform();
      const bool ex = (i % 10 == 0);
      const double p = ex ? 8.0 : (0.5 * d);
      const double c = 0.4 * d;
      eps_retaliate.push_back({d, p, c, ex ? 1.0 : 0.0});
    }
  }
  const EnforcementDiscriminationReport e_ret = test_relational_enforcement(eps_retaliate);
  s.require("C5. Exit-retaliation regime classifies as COERCIVE_COMPLIANCE_CANDIDATE",
            enf_finite(e_ret) && e_ret.enforcement_signature == "COERCIVE_COMPLIANCE_CANDIDATE",
            "sig=" + e_ret.enforcement_signature);

  // C6. Unstructured random episodes.
  std::vector<EnforcementEpisode> eps_unstruct;
  {
    Xoshiro256StarStar rng(123456ULL);
    for (int i = 0; i < 60; ++i) {
      eps_unstruct.push_back({0.2 + 1.0 * rng.next_uniform(),
                              0.05 + 0.4 * rng.next_uniform(),
                              rng.next_normal(),
                              (i % 3 == 0) ? 1.0 : 0.0});
    }
  }
  const EnforcementDiscriminationReport e_uns = test_relational_enforcement(eps_unstruct);
  s.require("C6. Unstructured random episodes classify as UNSTRUCTURED",
            enf_finite(e_uns) && std::fabs(e_uns.deviation_peer_corr) < 0.35 &&
                std::fabs(e_uns.deviation_restoration_corr) < 0.35 &&
                e_uns.enforcement_signature == "UNSTRUCTURED",
            "peer_r=" + std::to_string(e_uns.deviation_peer_corr) +
                ", rest_r=" + std::to_string(e_uns.deviation_restoration_corr) +
                ", sig=" + e_uns.enforcement_signature);

  // ==========================================================================
  // Section D: Cross-Formalism Epistemic Identifiability & Norm Adjudicator
  // ==========================================================================

  {
    const EmpiricalNormAdjudicationReport adj_living =
        adjudicate_empirical_norm(r_sf, g_full, e_rel, true);
    s.require("D1. Endogenous dynamics + well-identified MaxEnt + relational enforcement -> LIVING_REFLEXIVE_NORM",
              adj_finite(adj_living) && adj_living.perturbation_evidence_sufficient &&
                  adj_living.identifiability_confidence > 0.70 &&
                  adj_living.observational_equivalence_risk < 0.25 &&
                  adj_living.norm_taxonomy_verdict == "LIVING_REFLEXIVE_NORM",
              "conf=" + std::to_string(adj_living.identifiability_confidence) +
                  ", risk=" + std::to_string(adj_living.observational_equivalence_risk) +
                  ", verdict=" + adj_living.norm_taxonomy_verdict);

    // Without perturbation/enforcement data, passive observations alone cannot claim LIVING_REFLEXIVE_NORM!
    const EmpiricalNormAdjudicationReport adj_passive =
        adjudicate_empirical_norm(r_sf, g_full, {}, false);
    s.require("D2. Passive observational data alone downgrades to STATISTICAL_REGULARITY with risk >= 0.5",
              adj_finite(adj_passive) && !adj_passive.perturbation_evidence_sufficient &&
                  adj_passive.observational_equivalence_risk >= 0.50 &&
                  adj_passive.norm_taxonomy_verdict == "STATISTICAL_REGULARITY",
              "risk=" + std::to_string(adj_passive.observational_equivalence_risk) +
                  ", verdict=" + adj_passive.norm_taxonomy_verdict);

    const EmpiricalNormAdjudicationReport adj_coerc =
        adjudicate_empirical_norm(r_sf, g_full, e_coerc, true);
    s.require("D3. Coercive enforcement report yields COERCED_COMPLIANCE",
              adj_finite(adj_coerc) && adj_coerc.norm_taxonomy_verdict == "COERCED_COMPLIANCE");

    const EmpiricalNormAdjudicationReport adj_exo =
        adjudicate_empirical_norm(r_exo, g_full, e_hab, true);
    s.require("D4. Exogenous confinement without relational enforcement yields EXOGENOUS_CONSTRAINT",
              adj_finite(adj_exo) && adj_exo.norm_taxonomy_verdict == "EXOGENOUS_CONSTRAINT");

    const EmpiricalNormAdjudicationReport adj_amb =
        adjudicate_empirical_norm(r_noise, g_col, {}, false);
    s.require("D5. Ambiguous equivalence class without disambiguating evidence yields UNIDENTIFIABLE_OR_AMBIGUOUS",
              adj_finite(adj_amb) && adj_amb.observational_equivalence_risk > 0.90 &&
                  adj_amb.norm_taxonomy_verdict == "UNIDENTIFIABLE_OR_AMBIGUOUS");
  }

  // ==========================================================================
  // Section E: Edge-Case, Constant-Column & NaN/Inf Safety Fortress
  // ==========================================================================

  // E1. Empty inputs across all four engines.
  {
    const DynamicalNormInductionReport d_emp = induce_dynamical_meta_norm({});
    const GenerativeNormInductionReport g_emp = induce_generative_norm_class({}, {});
    const EnforcementDiscriminationReport e_emp = test_relational_enforcement({});
    const EmpiricalNormAdjudicationReport a_emp = adjudicate_empirical_norm(d_emp, g_emp, e_emp, false);
    s.require("E1. Empty inputs across all four engines return finite NaN-free defaults",
              dyn_finite(d_emp) && gen_finite(g_emp) && enf_finite(e_emp) && adj_finite(a_emp) &&
                  d_emp.n_steps == 0 && d_emp.dim == 0 &&
                  d_emp.induced_classification == "PASSIVE_DRIFT_OR_NOISE" &&
                  g_emp.epistemic_status == "UNDERDETERMINED_OBSERVATIONAL" &&
                  e_emp.enforcement_signature == "UNSTRUCTURED");
  }

  // E2. Short trajectories (T = 1, T = 2, T = 3, i.e., T < 4).
  {
    const DynamicalNormInductionReport d_t1 = induce_dynamical_meta_norm({{1.0, 2.0}});
    const DynamicalNormInductionReport d_t2 = induce_dynamical_meta_norm({{1.0, 2.0}, {1.1, 1.9}});
    const DynamicalNormInductionReport d_t3 =
        induce_dynamical_meta_norm({{1.0, 2.0}, {1.1, 1.9}, {1.2, 1.8}});
    s.require("E2. Short trajectories (T < 4) stay strictly finite with empty drift and PASSIVE_DRIFT_OR_NOISE",
              dyn_finite(d_t1) && dyn_finite(d_t2) && dyn_finite(d_t3) &&
                  d_t1.epoch_drift_series.empty() && d_t2.epoch_drift_series.empty() &&
                  d_t3.epoch_drift_series.empty() &&
                  d_t3.induced_classification == "PASSIVE_DRIFT_OR_NOISE");
  }

  // E3. Constant column alongside active slow-fast dynamics.
  {
    std::vector<std::vector<double>> traj_const_col(traj_slow_fast.size());
    for (std::size_t t = 0; t < traj_slow_fast.size(); ++t) {
      traj_const_col[t] = {traj_slow_fast[t][0], traj_slow_fast[t][1], 7.5};
    }
    const DynamicalNormInductionReport d_cc = induce_dynamical_meta_norm(traj_const_col, 1e-4, 200);
    s.require("E3. Constant column alongside active slow-fast dynamics stays finite and preserves exact spectrum",
              dyn_finite(d_cc) && d_cc.dim == 3 &&
                  std::fabs(d_cc.slow_mode_eigenvalue - r_sf.slow_mode_eigenvalue) < 1e-10 &&
                  std::fabs(d_cc.fast_mode_eigenvalue - r_sf.fast_mode_eigenvalue) < 1e-10 &&
                  std::fabs(d_cc.candidate_meta_structure_basis[2]) < 1e-12 &&
                  d_cc.induced_classification == "ENDOGENOUS_RESTORING_NORM_CANDIDATE");
  }

  // E4. All-constant trajectory (zero variance in every coordinate).
  {
    const std::vector<std::vector<double>> traj_flat(100, {3.14, -2.71, 0.0});
    const DynamicalNormInductionReport d_flat = induce_dynamical_meta_norm(traj_flat);
    s.require("E4. All-constant trajectory yields zero NaN/Inf and PASSIVE_DRIFT_OR_NOISE",
              dyn_finite(d_flat) && d_flat.one_step_r2 == 0.0 &&
                  d_flat.restoring_force_strength == 0.0 &&
                  d_flat.induced_classification == "PASSIVE_DRIFT_OR_NOISE");
  }

  // E5. Adversarial NaN / +Inf / -Inf / negative parameters / ragged rows across all engines.
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const std::vector<std::vector<double>> bad_traj = {
        {1.0, nan, inf},
        {0.9, -inf},
        {nan, 0.5, 1.0, -3.0},
        {0.8, 0.4, nan},
        {0.7, inf, 0.2},
        {0.6, 0.3, 0.1},
    };
    const DynamicalNormInductionReport d_bad = induce_dynamical_meta_norm(bad_traj, nan, -10);

    const std::vector<std::vector<double>> bad_phi = {
        {nan, 1.0, inf},
        {0.0, -inf},
        {1.0, 0.0, 2.0},
        {0.5, nan, -1.0},
    };
    const GenerativeNormInductionReport g_bad =
        induce_generative_norm_class(bad_phi, {nan, 0.5, inf}, -1.0, nan, {nan, -2.0, inf, 1.0});

    const std::vector<EnforcementEpisode> bad_eps = {
        {nan, inf, -inf, nan},
        {-2.0, -1.0, 0.5, 5.0},
        {0.3, 0.2, nan, -3.0},
        {0.8, 0.9, 0.7, 1.0},
        {inf, 0.1, 0.2, 0.0},
    };
    const EnforcementDiscriminationReport e_bad = test_relational_enforcement(bad_eps);
    const EmpiricalNormAdjudicationReport a_bad = adjudicate_empirical_norm(d_bad, g_bad, e_bad, true);

    s.require("E5. Adversarial NaN/Inf/negative/ragged inputs produce zero NaN/Inf across all engines",
              dyn_finite(d_bad) && gen_finite(g_bad) && enf_finite(e_bad) && adj_finite(a_bad));
  }

  // E6. Single profile (K = 1) and constant feature column in MaxEnt.
  {
    const GenerativeNormInductionReport g_k1 =
        induce_generative_norm_class({{1.0, 2.0}}, {1.0, 2.0});
    const std::vector<std::vector<double>> Phi_const_feat = {
        {0.0, 1.0},
        {1.0, 1.0},
        {2.0, 1.0},
        {3.0, 1.0},
    };
    const ExactExpFamily ex_cf = forward_exp_family(Phi_const_feat, {0.4, 0.0});
    const GenerativeNormInductionReport g_cf =
        induce_generative_norm_class(Phi_const_feat, ex_cf.phi_bar, 1e-2, 1e-9);
    s.require("E6. K=1 and constant feature column stay finite and flag non-identifiability",
              gen_finite(g_k1) && gen_finite(g_cf) &&
                  g_k1.epistemic_status == "UNDERDETERMINED_OBSERVATIONAL" &&
                  g_cf.identifiable_rank == 1 && g_cf.sloppy_direction_fraction == 0.5 &&
                  g_cf.epistemic_status == "EQUIVALENCE_CLASS_AMBIGUOUS");
  }

  // E7. Strict bit-for-bit determinism across repeated invocations & PRNG streams.
  {
    Xoshiro256StarStar rng1(1337ULL);
    Xoshiro256StarStar rng2(1337ULL);
    bool prng_exact = true;
    for (int i = 0; i < 64; ++i) {
      if (rng1.next_u64() != rng2.next_u64()) {
        prng_exact = false;
        break;
      }
    }
    const DynamicalNormInductionReport d_rep2 =
        induce_dynamical_meta_norm(traj_slow_fast, 1e-4, 200);
    const GenerativeNormInductionReport g_rep2 =
        induce_generative_norm_class(Phi_full, exact_full.phi_bar, 1e-2, 1e-10);
    s.require("E7. Strict bit-for-bit determinism for PRNG and inverse-problem engines",
              prng_exact &&
                  d_rep2.slow_mode_eigenvalue == r_sf.slow_mode_eigenvalue &&
                  d_rep2.restoring_force_strength == r_sf.restoring_force_strength &&
                  g_rep2.maxent_weights == g_full.maxent_weights &&
                  g_rep2.fisher_eigenvalues == g_full.fisher_eigenvalues);
  }

  // Key numerical summary for traceability.
  std::cout << "\nKey numerical highlights:\n"
            << "  Slow-fast Koopman: mu_slow = " << r_sf.slow_mode_eigenvalue
            << " (true 0.98), mu_fast = " << r_sf.fast_mode_eigenvalue
            << " (true 0.50), tau_ratio = " << r_sf.timescale_separation_ratio
            << ", R^2 = " << r_sf.one_step_r2
            << ", restore = " << r_sf.restoring_force_strength
            << ", class = " << r_sf.induced_classification << "\n"
            << "  Fourth-Channel shift: drift_max = " << r_shift.fourth_channel_drift_max
            << " at epoch " << peak_epoch
            << " (stationary max = " << r_sf.fourth_channel_drift_max
            << "), class = " << r_shift.induced_classification << "\n"
            << "  MaxEnt full-rank: err = " << g_full.feature_match_error
            << ", rank = " << g_full.identifiable_rank << "/3"
            << ", cond = " << g_full.fisher_condition_number
            << ", r_amb = " << g_full.ambiguity_radius
            << ", status = " << g_full.epistemic_status << "\n"
            << "  MaxEnt collinear: err = " << g_col.feature_match_error
            << ", rank = " << g_col.identifiable_rank << "/4"
            << ", sloppy = " << g_col.sloppy_direction_fraction
            << ", cond = " << g_col.fisher_condition_number
            << ", r_amb = " << g_col.ambiguity_radius
            << ", status = " << g_col.epistemic_status << "\n"
            << "  Enforcement: habitual=" << e_hab.enforcement_signature
            << ", relational=" << e_rel.enforcement_signature
            << ", coercive=" << e_coerc.enforcement_signature
            << ", unstructured=" << e_uns.enforcement_signature << "\n";

  return s.done();
}
