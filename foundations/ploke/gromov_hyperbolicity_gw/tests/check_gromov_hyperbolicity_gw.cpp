#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

#include "ploke/gromov_hyperbolicity_gw.hpp"

int main() {
  using namespace ploke::gromov_hyperbolicity_gw;

  // 1. Hierarchical 6-node tree has EXACT Gromov delta-hyperbolicity == 0!
  {
    const DistMatrix tree_adj = {
        {0, 1, 1, 0, 0, 0},
        {1, 0, 0, 1, 1, 0},
        {1, 0, 0, 0, 0, 1},
        {0, 1, 0, 0, 0, 0},
        {0, 1, 0, 0, 0, 0},
        {0, 0, 1, 0, 0, 0},
    };
    const auto d_tree = shortest_path_metric(tree_adj);
    const auto hyp = compute_gromov_hyperbolicity(d_tree);
    assert(hyp.is_exact_tree);
    assert(std::abs(hyp.delta_hyperbolicity) < 1e-13);
    assert(std::abs(hyp.diameter - 4.0) < 1e-13);  // path 3-1-0-2-5 has length 4

    // Coordinate-free GW_2 invariance under arbitrary relabeling sigma!
    const auto d_perm = permute_metric(d_tree, {3, 0, 5, 2, 1, 4});
    const auto gw_iso = compute_exact_gw2_uniform(d_tree, d_perm);
    assert(gw_iso.gw2_distance < 1e-13);
  }

  // 2. 4-cycle C_4 has exact delta = 1.0, while removing one edge breaks cycle into path P_4 (delta = 0, GW > 0)
  {
    const DistMatrix c4_adj = {
        {0, 1, 0, 1},
        {1, 0, 1, 0},
        {0, 1, 0, 1},
        {1, 0, 1, 0},
    };
    const DistMatrix p4_adj = {
        {0, 1, 0, 0},
        {1, 0, 1, 0},
        {0, 1, 0, 1},
        {0, 0, 1, 0},
    };
    const auto d_c4 = shortest_path_metric(c4_adj);
    const auto d_p4 = shortest_path_metric(p4_adj);
    const auto hc4 = compute_gromov_hyperbolicity(d_c4);
    const auto hp4 = compute_gromov_hyperbolicity(d_p4);
    assert(std::abs(hc4.delta_hyperbolicity - 1.0) < 1e-13);
    assert(hp4.is_exact_tree && std::abs(hp4.delta_hyperbolicity) < 1e-13);

    const auto gw = compute_exact_gw2_uniform(d_c4, d_p4);
    // Exact GW_2^2(C_4, P_4): optimal bijection aligns path edges along 3 of C_4's 4 edges;
    // only endpoints (0, 3) & (3, 0) differ: |1 - 3|^2 * 2 / 16 = 8 / 16 = 0.5!
    assert(std::abs(gw.gw2_squared - 0.5) < 1e-12);
    assert(std::abs(gw.gw2_distance - std::sqrt(0.5)) < 1e-12);
  }

  std::cout << "check_gromov_hyperbolicity_gw passed all assertions.\n";
  return 0;
}
