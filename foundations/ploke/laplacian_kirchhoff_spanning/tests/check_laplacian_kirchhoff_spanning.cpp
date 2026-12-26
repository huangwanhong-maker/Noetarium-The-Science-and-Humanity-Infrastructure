#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/laplacian_kirchhoff_spanning.hpp>

int main() {
  using namespace ploke::laplacian_kirchhoff_spanning;
  // K4 (w=1, c=1): Cayley's formula 4^(4-2) = 16 spanning trees, all 6 edges prob = 1/2, Foster sum = 3!
  const auto k4 = analyze_kirchhoff_trees({1.0, 1.0});
  assert(k4.certified);
  assert(std::abs(k4.det_reduced_L - 16.0) < 1e-12);
  assert(std::abs(k4.enumerated_tree_sum - 16.0) < 1e-12);
  assert(std::abs(k4.prob_chord_w - 0.5) < 1e-12);
  assert(std::abs(k4.prob_cycle_edge - 0.5) < 1e-12);
  assert(k4.matrix_tree_err < 1e-12);
  assert(k4.foster_sum_err < 1e-12);

  // Diamond K4-e (w=1, c=0): tau = 8; C4 (w=0, c=0): tau = 4, cycle edge prob = 3/4!
  const auto dia = analyze_kirchhoff_trees({1.0, 0.0});
  assert(dia.certified && std::abs(dia.det_reduced_L - 8.0) < 1e-12);
  const auto c4 = analyze_kirchhoff_trees({0.0, 0.0});
  assert(c4.certified && std::abs(c4.det_reduced_L - 4.0) < 1e-12);
  assert(std::abs(c4.prob_cycle_edge - 0.75) < 1e-12);
  return 0;
}
