#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "ploke/bethe_kikuchi_variational.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace ploke::bethe_kikuchi_variational;

  // 1. 6-node tree (exact Bethe-Peierls free energy & exact marginals)
  const std::vector<IsingEdge> tree = {
      {0, 1, 0.55}, {0, 2, -0.40}, {1, 3, 0.70}, {1, 4, 0.35}, {2, 5, 0.60},
  };
  const std::vector<double> fields = {0.25, -0.15, 0.30, -0.20, 0.10, 0.40};
  const auto bp_tree = solve_bethe_bp(6, tree, fields);
  require(bp_tree.bp_converged, "tree BP converged");
  require(bp_tree.bethe_error < 1e-12, "Bethe exact on tree");
  require(bp_tree.max_marginal_error < 1e-12, "BP marginals exact on tree");

  // 2. Ferromagnetic 4-cycle: positive loop series r > 0, exact Chertkov-Chernyak correction
  const auto ferro = audit_chertkov_chernyak_cycle({0.7, 0.6, 0.8, 0.5});
  require(ferro.loop_correction_r > 0.0, "ferromagnetic loop r > 0");
  require(ferro.bethe_error > 0.05, "Bethe differs on cycle");
  require(ferro.loop_series_exact, "Chertkov-Chernyak exact on ferro cycle");

  // 3. Frustrated 3-cycle (odd negative coupling): negative loop series r < 0, exact correction
  const auto frust = audit_chertkov_chernyak_cycle({0.7, 0.7, -0.7});
  require(frust.loop_correction_r < 0.0, "frustrated loop r < 0");
  require(frust.free_energy_exact > frust.free_energy_bethe, "frustration raises exact F");
  require(frust.loop_series_exact, "Chertkov-Chernyak exact on frustrated cycle");

  std::cout << "check_bethe_kikuchi_variational passed: tree_err=" << bp_tree.bethe_error
            << " ferro_cc_err=" << ferro.loop_series_error
            << " frust_r=" << frust.loop_correction_r << "\n";
  return 0;
}
