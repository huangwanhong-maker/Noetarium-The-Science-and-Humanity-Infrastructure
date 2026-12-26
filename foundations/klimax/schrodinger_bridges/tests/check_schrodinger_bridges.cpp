#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

#include "klimax/schrodinger_bridges.hpp"

int main() {
  using namespace klimax::schrodinger_bridges;

  // 4-node cycle urban/economic graph
  const Matrix adj = {
      {0, 1, 0, 1},
      {1, 0, 1, 0},
      {0, 1, 0, 1},
      {1, 0, 1, 0},
  };
  const Matrix k_step = make_graph_markov_step(adj, 0.45);

  // 1. Nontrivial bridge from concentrated origin [0.7, 0.1, 0.1, 0.1] to shifted target [0.1, 0.2, 0.6, 0.1]
  {
    const std::vector<double> mu0 = {0.70, 0.10, 0.10, 0.10};
    const std::vector<double> mu1 = {0.10, 0.20, 0.60, 0.10};
    const auto res = solve_graph_schrodinger_bridge(k_step, mu0, mu1, 6);
    assert(res.converged);
    assert(res.row_marginal_err < 1e-11);
    assert(res.col_marginal_err < 1e-11);
    assert(res.max_interp_mass_err < 1e-11);
    assert(res.kl_bridge_to_prior > 0.0);
    assert(res.kl_optimality_gain > 0.0);  // strictly beats independent product coupling!
    // Check endpoints of dynamic Chapman-Kolmogorov interpolation match mu0 and mu1 identically
    for (std::size_t i = 0; i < 4; ++i) {
      assert(std::abs(res.interp_densities.front()[i] - mu0[i]) < 1e-10);
      assert(std::abs(res.interp_densities.back()[i] - mu1[i]) < 1e-10);
    }
  }

  // 2. Natural reference evolution mu1 = mu0 * K^M yields EXACT zero KL divergence!
  {
    const std::vector<double> mu0 = {0.50, 0.25, 0.15, 0.10};
    const Matrix km = mat_pow(k_step, 4);
    std::vector<double> mu1_nat(4, 0.0);
    for (std::size_t i = 0; i < 4; ++i) {
      for (std::size_t j = 0; j < 4; ++j) mu1_nat[j] += mu0[i] * km[i][j];
    }
    const auto nat = solve_graph_schrodinger_bridge(k_step, mu0, mu1_nat, 4);
    assert(nat.converged);
    assert(nat.kl_bridge_to_prior < 1e-12);
  }

  std::cout << "check_schrodinger_bridges passed all assertions.\n";
  return 0;
}
