#include "ploke/tensor_networks.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace ploke::tensor_networks;

    // 1. Exact MPS entanglement area law: Product state S = 0, GHZ state S = ln(2) independent of L!
    const auto prod = audit_mps_entanglement(make_product_mps(6, 0.4), 3);
    const auto ghz4 = audit_mps_entanglement(make_ghz_mps(4), 2);
    const auto ghz6 = audit_mps_entanglement(make_ghz_mps(6), 3);

    if (std::abs(prod.state_norm_sq - 1.0) > 1e-12 || prod.von_neumann_entropy > 1e-12) {
        std::cerr << "Product MPS entropy != 0: " << prod.von_neumann_entropy << "\n";
        return 1;
    }
    const double ln2 = std::log(2.0);
    if (std::abs(ghz4.von_neumann_entropy - ln2) > 1e-11 ||
        std::abs(ghz6.von_neumann_entropy - ln2) > 1e-11 ||
        !ghz6.area_law_satisfied) {
        std::cerr << "GHZ MPS area law failed: S4=" << ghz4.von_neumann_entropy
                  << " S6=" << ghz6.von_neumann_entropy << "\n";
        return 1;
    }

    // 2. Exact 1D Ising transfer matrix at h = 0: lambda_+ = 2 cosh(bJ), lambda_- = 2 sinh(bJ),
    //    exact correlation length xi = -1 / ln(tanh(bJ))!
    const double bJ = 0.8;
    const auto is0 = solve_1d_ising_transfer_matrix(1.0, bJ, 0.0, 12);
    const double xi_exact = -1.0 / std::log(std::tanh(bJ));
    if (std::abs(is0.lambda_plus - 2.0 * std::cosh(bJ)) > 1e-12 ||
        std::abs(is0.lambda_minus - 2.0 * std::sinh(bJ)) > 1e-12 ||
        std::abs(is0.correlation_length_xi - xi_exact) > 1e-11 ||
        std::abs(is0.exact_magnetization) > 1e-12) {
        std::cerr << "1D Ising transfer matrix exact match failed\n";
        return 1;
    }

    // Positive external field h > 0 induces positive magnetization
    const auto ish = solve_1d_ising_transfer_matrix(1.0, bJ, 0.4, 12);
    if (ish.exact_magnetization <= 0.5) {
        std::cerr << "Ising magnetization under positive field too small: " << ish.exact_magnetization << "\n";
        return 1;
    }

    std::cout << "check_ploke_tensor_networks PASSED (Product S=0, GHZ S=ln2 area-law, Ising xi="
              << is0.correlation_length_xi << ")\n";
    return 0;
}
