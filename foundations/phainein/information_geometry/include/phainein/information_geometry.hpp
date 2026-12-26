#pragma once

// phainein::information_geometry — Amari Dually Flat Exponential-Family
// Manifolds (Legendre Potential Duality, Generalized Pythagorean Theorem,
// Exact Fisher-Rao Geodesic Distance), Variational Free Energy & Active
// Inference (Complexity-Accuracy Split, Expected Free Energy, Natural Gradient).
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace phainein::information_geometry {

// Normalize a positive vector onto the open probability simplex Delta_n.
inline std::vector<double> normalize_simplex(const std::vector<double>& p) {
    std::vector<double> out = p;
    double s = 0.0;
    for (double& x : out) {
        x = std::max(x, 1e-15);
        s += x;
    }
    if (s > 0.0) for (double& x : out) x /= s;
    return out;
}

// Kullback-Leibler divergence D_KL(p || q) = sum_i p_i ln(p_i / q_i) >= 0 (nats).
inline double kl_divergence(const std::vector<double>& p_in, const std::vector<double>& q_in) {
    const auto p = normalize_simplex(p_in);
    const auto q = normalize_simplex(q_in);
    double kl = 0.0;
    for (std::size_t i = 0; i < p.size() && i < q.size(); ++i) {
        if (p[i] > 1e-30) kl += p[i] * std::log(p[i] / q[i]);
    }
    return std::max(0.0, kl);
}

// Exact Fisher-Rao geodesic distance on the probability simplex:
//   d_FR(p, q) = 2 * arccos( sum_i sqrt(p_i * q_i) ) in [0, pi].
inline double fisher_rao_distance(const std::vector<double>& p_in, const std::vector<double>& q_in) {
    const auto p = normalize_simplex(p_in);
    const auto q = normalize_simplex(q_in);
    double bc = 0.0;
    for (std::size_t i = 0; i < p.size() && i < q.size(); ++i) {
        bc += std::sqrt(std::max(0.0, p[i] * q[i]));
    }
    return 2.0 * std::acos(std::clamp(bc, 0.0, 1.0));
}

struct AmariDualityReport {
    double kl_direct{0.0};
    double bregman_legendre{0.0};    // psi(theta_q) + phi(eta_p) - theta_q . eta_p
    double duality_residual{0.0};
    double fisher_rao_dist{0.0};
    double pythagorean_lhs{0.0};     // D_KL(p || r)
    double pythagorean_rhs{0.0};     // D_KL(p || q_proj) + D_KL(q_proj || r)
    double pythagorean_residual{0.0};
};

// Verify Amari Legendre-Fenchel duality (theta = log(q_i/q_0), eta = p_i) and the
// Generalized Pythagorean Theorem on an e-flat exponential family submanifold
// { r_t : r_t(i) proportional to r(i) * exp(t * f_i) } projected from p onto q_proj
// matching E_{q_proj}[f] = E_p[f] (exact m-projection!).
inline AmariDualityReport audit_amari_dually_flat(
    const std::vector<double>& p_in,
    const std::vector<double>& q_in) {

    const auto p = normalize_simplex(p_in);
    const auto q = normalize_simplex(q_in);
    const std::size_t n = std::min(p.size(), q.size());
    AmariDualityReport rep;
    if (n < 2) return rep;

    // Natural coordinates theta_i = ln(q_i / q_0) for i = 1..n-1; cumulant psi(theta) = -ln(q_0)
    // Expectation coordinates eta_i = p_i for i = 1..n-1; dual potential phi(eta) = sum_{i=0}^{n-1} p_i ln(p_i)
    const double psi_q = -std::log(q[0]);
    double phi_p = 0.0;
    for (std::size_t i = 0; i < n; ++i) phi_p += p[i] * std::log(p[i]);
    double dot_th_eta = 0.0;
    for (std::size_t i = 1; i < n; ++i) {
        dot_th_eta += std::log(q[i] / q[0]) * p[i];
    }

    rep.kl_direct = kl_divergence(p, q);
    rep.bregman_legendre = psi_q + phi_p - dot_th_eta;
    rep.duality_residual = std::abs(rep.kl_direct - rep.bregman_legendre);
    rep.fisher_rao_dist = fisher_rao_distance(p, q);

    // Generalized Pythagorean Theorem on 1-parameter e-geodesic through q with feature f_i = i:
    // Find unique q* proportional to q_i * exp(lambda * f_i) matching E_{q*}[f] = E_p[f] via Newton!
    double target_ef = 0.0;
    for (std::size_t i = 0; i < n; ++i) target_ef += p[i] * static_cast<double>(i);

    double lam = 0.0;
    std::vector<double> q_proj = q;
    for (int it = 0; it < 40; ++it) {
        double Z = 0.0, m1 = 0.0, m2 = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            const double w = q[i] * std::exp(lam * static_cast<double>(i));
            Z += w;
            m1 += w * static_cast<double>(i);
            m2 += w * static_cast<double>(i * i);
        }
        const double mean = m1 / Z;
        const double var = std::max(1e-12, (m2 / Z) - mean * mean);
        const double diff = mean - target_ef;
        if (std::abs(diff) < 1e-13) break;
        lam -= diff / var;
    }
    double Z = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        q_proj[i] = q[i] * std::exp(lam * static_cast<double>(i));
        Z += q_proj[i];
    }
    for (double& x : q_proj) x /= Z;

    rep.pythagorean_lhs = kl_divergence(p, q);
    rep.pythagorean_rhs = kl_divergence(p, q_proj) + kl_divergence(q_proj, q);
    rep.pythagorean_residual = std::abs(rep.pythagorean_lhs - rep.pythagorean_rhs);
    return rep;
}

// ============================================================================
// Variational Free Energy & Active Inference Engine
// ============================================================================

struct VariationalFreeEnergyReport {
    double complexity_kl{0.0};        // D_KL(q(s) || p(s))
    double expected_log_lik{0.0};     // E_q[ln p(o | s)]
    double variational_free_energy{0.0}; // F[q] = Complexity - Accuracy
    double exact_surprisal{0.0};      // -ln p(o)
    double posterior_kl_gap{0.0};     // D_KL(q(s) || p(s | o)) == F[q] - (-ln p(o)) >= 0
    double vfe_identity_residual{0.0};
    std::vector<double> exact_posterior;
};

// Evaluate Variational Free Energy F[q] against exact Bayesian generative model
// (prior p(s), likelihood vector p(o | s)), certifying exact ELBO / VFE identity:
//   F[q] = Complexity - Accuracy = D_KL(q || p(s|o)) + (-ln p(o)) >= -ln p(o).
inline VariationalFreeEnergyReport evaluate_variational_free_energy(
    const std::vector<double>& q_belief_in,
    const std::vector<double>& prior_in,
    const std::vector<double>& likelihood_o_given_s) {

    const auto q = normalize_simplex(q_belief_in);
    const auto prior = normalize_simplex(prior_in);
    const std::size_t n = std::min({q.size(), prior.size(), likelihood_o_given_s.size()});

    double evidence_po = 0.0;
    std::vector<double> post(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        const double lik = std::max(likelihood_o_given_s[i], 1e-15);
        post[i] = prior[i] * lik;
        evidence_po += post[i];
    }
    for (double& x : post) x /= std::max(evidence_po, 1e-30);

    const double complexity = kl_divergence(q, prior);
    double accuracy = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        accuracy += q[i] * std::log(std::max(likelihood_o_given_s[i], 1e-15));
    }
    const double vfe = complexity - accuracy;
    const double surprisal = -std::log(std::max(evidence_po, 1e-30));
    const double post_kl = kl_divergence(q, post);

    return {
        complexity,
        accuracy,
        vfe,
        surprisal,
        post_kl,
        std::abs(vfe - (post_kl + surprisal)),
        post
    };
}

struct ExpectedFreeEnergyPolicy {
    double risk_kl{0.0};             // D_KL(q(o | pi) || p_pref(o))
    double ambiguity_entropy{0.0};   // E_{q(s|pi)}[ H(p(o | s)) ]
    double epistemic_info_gain{0.0}; // I(S; O | pi) = H(q(o|pi)) - Ambiguity >= 0
    double expected_free_energy{0.0};// G(pi) = Risk + Ambiguity
};

// Evaluate Active-Inference Expected Free Energy G(pi) = Risk + Ambiguity
// for a candidate policy inducing predictive state belief q_s and observation matrix A[o][s] = P(o | s).
inline ExpectedFreeEnergyPolicy evaluate_expected_free_energy(
    const std::vector<double>& q_state_in,
    const std::vector<std::vector<double>>& obs_model_A, // [n_obs][n_states]
    const std::vector<double>& preferred_obs_in) {

    const auto q_s = normalize_simplex(q_state_in);
    const auto pref = normalize_simplex(preferred_obs_in);
    const std::size_t n_o = obs_model_A.size();
    const std::size_t n_s = q_s.size();

    std::vector<double> q_o(n_o, 0.0);
    for (std::size_t o = 0; o < n_o; ++o) {
        for (std::size_t s = 0; s < n_s && s < obs_model_A[o].size(); ++s) {
            q_o[o] += obs_model_A[o][s] * q_s[s];
        }
    }
    q_o = normalize_simplex(q_o);

    double ambig = 0.0;
    for (std::size_t s = 0; s < n_s; ++s) {
        double h_s = 0.0;
        for (std::size_t o = 0; o < n_o; ++o) {
            const double p = obs_model_A[o][s];
            if (p > 1e-15) h_s -= p * std::log(p);
        }
        ambig += q_s[s] * h_s;
    }
    double h_qo = 0.0;
    for (double p : q_o) if (p > 1e-15) h_qo -= p * std::log(p);

    const double risk = kl_divergence(q_o, pref);
    const double ig = std::max(0.0, h_qo - ambig);
    return {risk, ambig, ig, risk + ambig};
}

} // namespace phainein::information_geometry
