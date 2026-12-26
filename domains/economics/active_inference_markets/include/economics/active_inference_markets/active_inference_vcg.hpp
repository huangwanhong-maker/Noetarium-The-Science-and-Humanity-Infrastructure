#pragma once

// economics::active_inference_markets — Active-Inference Bayesian Market
// Beliefs on Amari Dually Flat Manifolds (VFE Complexity-Accuracy Identity,
// Generalized Pythagorean Projection, Fisher-Rao Geodesics, Epistemic vs.
// Pragmatic Trading) and Operadic Truthful VCG Public-Asset Allocation.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include "hermeneia/operadic_social_choice.hpp"
#include "phainein/information_geometry.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace economics::active_inference_markets {

struct ActiveMarketBeliefReport {
    double amari_duality_residual{0.0};
    double pythagorean_residual{0.0};
    double fisher_rao_regime_distance{0.0};
    double vfe_approx{0.0};
    double vfe_exact_posterior{0.0};
    double vfe_identity_residual{0.0};
    double epistemic_policy_info_gain{0.0};
    double blind_policy_info_gain{0.0};
    double epistemic_policy_G{0.0};
    double blind_policy_G{0.0};
    bool epistemic_policy_preferred{false};
};

// Diagnose an active-inference trader updating macroeconomic regime beliefs on
// an Amari dually flat statistical manifold and choosing between an informative
// research policy vs. a noisy momentum policy via Expected Free Energy G(pi).
inline ActiveMarketBeliefReport evaluate_active_inference_market(
    const std::vector<double>& market_prior,
    const std::vector<double>& signal_likelihood,
    double sensor_precision = 0.92) {

    using namespace phainein::information_geometry;

    const auto vfe_prior = evaluate_variational_free_energy(market_prior, market_prior, signal_likelihood);
    const auto vfe_post = evaluate_variational_free_energy(vfe_prior.exact_posterior, market_prior, signal_likelihood);
    const auto amari = audit_amari_dually_flat(vfe_prior.exact_posterior, market_prior);

    const double p_hi = std::clamp(sensor_precision, 0.55, 0.99);
    const double p_lo = 1.0 - p_hi;
    const std::vector<std::vector<double>> A_research = {{p_hi, p_lo}, {p_lo, p_hi}};
    const std::vector<std::vector<double>> A_noisy = {{0.50, 0.50}, {0.50, 0.50}};
    const std::vector<double> neutral_pref = {0.50, 0.50};

    const auto efe_res = evaluate_expected_free_energy({0.5, 0.5}, A_research, neutral_pref);
    const auto efe_noi = evaluate_expected_free_energy({0.5, 0.5}, A_noisy, neutral_pref);

    return {
        amari.duality_residual,
        amari.pythagorean_residual,
        amari.fisher_rao_dist,
        vfe_prior.variational_free_energy,
        vfe_post.variational_free_energy,
        vfe_prior.vfe_identity_residual,
        efe_res.epistemic_info_gain,
        efe_noi.epistemic_info_gain,
        efe_res.expected_free_energy,
        efe_noi.expected_free_energy,
        (efe_res.expected_free_energy < efe_noi.expected_free_energy) &&
        (efe_res.epistemic_info_gain > efe_noi.epistemic_info_gain)
    };
}

} // namespace economics::active_inference_markets
