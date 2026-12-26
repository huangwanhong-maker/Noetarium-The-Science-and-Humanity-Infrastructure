#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "hermeneia/nonorientable_simplicial.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace hermeneia::nonorientable_simplicial;

  {
    const std::vector<std::vector<int>> condorcet = {
        {0, 1, -1},
        {-1, 0, 1},
        {1, -1, 0},
    };
    const auto tc = audit_condorcet_surface(condorcet);
    require(!tc.is_transitive && tc.is_nonorientable, "condorcet nonorientable");
    require(tc.stiefel_whitney_w1 == 1, "condorcet w1");
    require(tc.condorcet_cycle_count == 1, "condorcet cycles");
    require(tc.euler_characteristic == 1 && tc.double_cover_euler == 2 && tc.double_cover_w1 == 0, "condorcet cover");

    const std::vector<std::vector<int>> transitive = {
        {0, 1, 1},
        {-1, 0, 1},
        {-1, -1, 0},
    };
    const auto tt = audit_condorcet_surface(transitive);
    require(tt.is_transitive && !tt.is_nonorientable, "transitive orientable");
    require(tt.stiefel_whitney_w1 == 0 && tt.condorcet_cycle_count == 0, "transitive w1");
  }

  {
    const auto rep = analyze_simplicial_contagion(0.60, 4.0, 1.0);
    require(rep.explosive_regime, "explosive regime");
    require(std::abs(rep.saddle_node_beta1 - 0.0) < 1e-13, "sn beta1");
    require(std::abs(rep.bistability_width - 1.0) < 1e-13, "bistability width");
    require(std::abs(rep.explosive_jump_size - 0.5) < 1e-13, "jump size");
    require(rep.in_bistable_zone, "bistable zone");
    require(rep.ode_fixed_point_err < 1e-13, "ode err");
    require(rep.forward_final_rho < 1e-3, "fwd rho");
    require(std::abs(rep.backward_final_rho - rep.endemic_upper_branch) < 1e-3, "bwd rho");
  }

  {
    const auto cont = analyze_simplicial_contagion(0.80, 0.50, 1.0);
    require(!cont.explosive_regime, "cont regime");
    require(std::abs(cont.bistability_width) < 1e-14, "cont width");
    require(std::abs(cont.explosive_jump_size) < 1e-14, "cont jump");
    require(cont.forward_final_rho < 1e-3 && cont.backward_final_rho < 1e-3, "cont rho");
  }

  std::cout << "check_nonorientable_simplicial passed all assertions.\n";
  return 0;
}
