#include "klimax/optimal_transport.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace klimax::optimal_transport;

    // 1. Log-domain Sinkhorn-Knopp optimal transport: 1D shift exactness + strong duality
    const std::vector<double> mu = {0.6, 0.3, 0.1};
    const std::vector<double> nu = {0.1, 0.3, 0.6};
    const std::vector<std::vector<double>> C = {
        {0.0, 1.0, 2.0},
        {1.0, 0.0, 1.0},
        {2.0, 1.0, 0.0}
    };
    // Exact W1 between (0.6,0.3,0.1) and (0.1,0.3,0.6) on line {0,1,2} is 0.5 * 2 = 1.0!
    const auto ot = sinkhorn_ot(mu, nu, C, 0.02, 4000, 1e-12);
    if (!ot.converged || ot.row_marginal_l1 > 1e-9 || ot.col_marginal_l1 > 1e-9) {
        std::cerr << "Sinkhorn marginal failure: row=" << ot.row_marginal_l1
                  << " col=" << ot.col_marginal_l1 << "\n";
        return 1;
    }
    if (ot.duality_gap > 1e-8) {
        std::cerr << "Sinkhorn strong duality gap too large: " << ot.duality_gap << "\n";
        return 1;
    }
    if (std::abs(ot.transport_cost - 1.0) > 1e-3) {
        std::cerr << "Sinkhorn W1 mismatch: " << ot.transport_cost << " expected ~1.0\n";
        return 1;
    }

    // 2. Debiased Sinkhorn divergence: S_eps(mu, mu) == 0 and S_eps(mu, nu) > 0
    const double s_self = sinkhorn_divergence(mu, mu, C, C, C, 0.1);
    const double s_diff = sinkhorn_divergence(mu, nu, C, C, C, 0.1);
    if (std::abs(s_self) > 1e-10 || s_diff <= 0.1) {
        std::cerr << "Sinkhorn divergence axioms violated: self=" << s_self << " diff=" << s_diff << "\n";
        return 1;
    }

    // 3. Maas discrete Wasserstein-2 gradient flow: exact mass conservation + strict F[rho] descent
    // Pure linear potential V with K = 0 converges to exact Boltzmann Gibbs distribution exp(-V/T)/Z!
    const std::vector<double> rho0 = {0.7, 0.2, 0.1};
    const std::vector<double> V = {1.0, 0.0, 0.5};
    const std::vector<std::vector<double>> K0(3, std::vector<double>(3, 0.0));
    const std::vector<std::vector<double>> W = {
        {0.0, 1.0, 0.5},
        {1.0, 0.0, 1.0},
        {0.5, 1.0, 0.0}
    };
    const double T = 0.5;
    const auto flow = discrete_wasserstein_flow(rho0, V, K0, W, T, 0.02, 400);
    if (!flow.strictly_monotone || flow.max_mass_drift > 1e-12) {
        std::cerr << "Maas W2 flow monotonicity/mass conservation failed: drift=" << flow.max_mass_drift << "\n";
        return 1;
    }
    // Check Gibbs equilibrium match
    double Z = 0.0;
    for (double vi : V) Z += std::exp(-vi / T);
    for (std::size_t i = 0; i < 3; ++i) {
        const double gibbs = std::exp(-V[i] / T) / Z;
        if (std::abs(flow.final_density[i] - gibbs) > 1e-4) {
            std::cerr << "Gibbs stationary match failed at " << i << ": got "
                      << flow.final_density[i] << " expected " << gibbs << "\n";
            return 1;
        }
    }

    // 4. Potential Mean-Field Game: agglomeration (gamma < 0) concentrates vs congestion (gamma > 0) disperses!
    PotentialMFGConfig base_cfg;
    base_cfg.initial_density = {0.25, 0.25, 0.25, 0.25};
    base_cfg.base_potential = {0.2, 0.0, 0.15, 0.25};
    base_cfg.move_cost = {
        {0.0, 0.1, 0.3, 0.6},
        {0.1, 0.0, 0.1, 0.3},
        {0.3, 0.1, 0.0, 0.1},
        {0.6, 0.3, 0.1, 0.0}
    };
    base_cfg.temperature = 0.2;
    base_cfg.horizon = 10;

    auto agg_cfg = base_cfg;
    agg_cfg.congestion_gamma = -0.35; // agglomeration
    const auto mfg_agg = solve_potential_mfg(agg_cfg);

    auto cong_cfg = base_cfg;
    cong_cfg.congestion_gamma = 1.5; // strong congestion
    const auto mfg_cong = solve_potential_mfg(cong_cfg);

    if (!mfg_agg.converged || !mfg_cong.converged || mfg_agg.mass_drift > 1e-11 || mfg_cong.mass_drift > 1e-11) {
        std::cerr << "MFG convergence or mass conservation failed\n";
        return 1;
    }
    if (!(mfg_agg.terminal_herfindahl > mfg_cong.terminal_herfindahl &&
          mfg_cong.terminal_entropy > mfg_agg.terminal_entropy)) {
        std::cerr << "MFG agglomeration vs congestion ordering failed: HHI_agg="
                  << mfg_agg.terminal_herfindahl << " HHI_cong=" << mfg_cong.terminal_herfindahl << "\n";
        return 1;
    }

    std::cout << "check_klimax_optimal_transport PASSED (Sinkhorn W1=1.0, Maas Gibbs exact, MFG HHI separation)\n";
    return 0;
}
