#include "phainein/information_geometry.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace phainein::information_geometry;

    // 1. Amari dually flat Legendre-Bregman KL identity & Generalized Pythagorean Theorem
    const std::vector<double> p = {0.50, 0.30, 0.20};
    const std::vector<double> q = {0.20, 0.35, 0.45};
    const auto amari = audit_amari_dually_flat(p, q);
    if (amari.duality_residual > 1e-12 || amari.pythagorean_residual > 1e-11 || amari.fisher_rao_dist <= 0.1) {
        std::cerr << "Amari dually flat verification failed: dual=" << amari.duality_residual
                  << " pyth=" << amari.pythagorean_residual << "\n";
        return 1;
    }

    // Exact analytical Fisher-Rao distance between orthogonal simplex corners (1,0) and (0,1) is pi!
    const double fr_orth = fisher_rao_distance({1.0, 0.0}, {0.0, 1.0});
    if (std::abs(fr_orth - 3.14159265358979323846) > 1e-5) {
        std::cerr << "Orthogonal Fisher-Rao distance != pi: " << fr_orth << "\n";
        return 1;
    }

    // 2. Variational Free Energy exact ELBO / VFE identity:
    //    F[q] = Complexity - Accuracy == D_KL(q || p(s|o)) + (-ln p(o)) >= -ln p(o)
    const std::vector<double> prior = {0.6, 0.4};
    const std::vector<double> lik = {0.2, 0.8};
    const auto vfe_approx = evaluate_variational_free_energy({0.5, 0.5}, prior, lik);
    const auto vfe_exact = evaluate_variational_free_energy(vfe_approx.exact_posterior, prior, lik);
    if (vfe_approx.vfe_identity_residual > 1e-12 || vfe_exact.posterior_kl_gap > 1e-12 ||
        vfe_approx.variational_free_energy <= vfe_exact.variational_free_energy) {
        std::cerr << "VFE identity or exact posterior minimum failed\n";
        return 1;
    }

    // 3. Expected Free Energy: informative sensor yields strictly higher epistemic info gain & lower G
    const std::vector<std::vector<double>> A_clear = {{0.95, 0.05}, {0.05, 0.95}};
    const std::vector<std::vector<double>> A_noisy = {{0.50, 0.50}, {0.50, 0.50}};
    const auto efe_clear = evaluate_expected_free_energy({0.5, 0.5}, A_clear, {0.5, 0.5});
    const auto efe_noisy = evaluate_expected_free_energy({0.5, 0.5}, A_noisy, {0.5, 0.5});
    if (!(efe_clear.epistemic_info_gain > efe_noisy.epistemic_info_gain + 0.3 &&
          efe_clear.expected_free_energy < efe_noisy.expected_free_energy)) {
        std::cerr << "Active inference EFE epistemic ordering failed\n";
        return 1;
    }

    std::cout << "check_phainein_information_geometry PASSED (Amari pyth=" << amari.pythagorean_residual
              << ", VFE id=" << vfe_approx.vfe_identity_residual
              << ", EFE info gain=" << efe_clear.epistemic_info_gain << ")\n";
    return 0;
}
