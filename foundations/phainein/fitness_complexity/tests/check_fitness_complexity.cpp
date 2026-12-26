#include <phainein/fitness_complexity.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace phainein::fitness_complexity;

int main() {
  // 1. Exact 2x2 nested economy M = [[1, 1], [1, 0]]:
  //    Exact analytical fixed point! Let r = F_0 / F_1 > 1:
  //      Q_0 / Q_1 = (1/F_0) / (1/F_0 + 1/F_1) = 1 / (1 + r)
  //      F_0 / F_1 = (Q_0 + Q_1) / Q_0 = 1 + Q_1/Q_0 = 1 + (1 + r)? Wait:
  //      M=[[1,1],[1,0]] gives Q_0 = 1/(1/F_0 + 1/F_1), Q_1 = 1/(1/F_0) = F_0 -> Q_1/Q_0 = 1 + r
  //      F_0 = Q_0 + Q_1 = Q_0*(2 + r), F_1 = Q_0 -> r = 2 + r (diverges to pure dominance F_1 -> 0)!
  //    With tiny smoothing or 3x3 non-degenerate nested matrix (every entity >= 1, last product >= 2?):
  //    Let's test 4x4 nested economy with shared core + rare exclusive high-tech products:
  const std::vector<std::vector<double>> M_econ = {
      {1.0, 1.0, 1.0, 1.0, 1.0},  // Hub city: all 5 sectors
      {1.0, 1.0, 1.0, 1.0, 0.0},  // Tier-2 city: 4 sectors
      {1.0, 1.0, 1.0, 0.0, 0.0},  // Tier-3 city: 3 sectors
      {1.0, 1.0, 0.0, 0.0, 0.0},  // Peripheral town: 2 sectors (breaks pure 0-fitness singularity!)
  };
  const auto res = solve_fitness_complexity(M_econ, 500, 1e-11);
  // 15 of 16 row+col pairs strictly nested (cols 0 and 1 tie at degree 4) -> exact NODF = 15/16
  assert(std::abs(res.nodf_nestedness - (15.0 / 16.0)) < 1e-12);
  // Strictly triangular 4x4 nested matrix has exact NODF = 1.0!
  assert(std::abs(compute_nodf(make_nested_triangular(4)) - 1.0) < 1e-12);
  assert(res.strictly_ordered_fitness);
  assert(res.strictly_ordered_complexity);
  assert(res.fitness_top_bottom_ratio > 2.0);
  assert(res.complexity_top_bottom_ratio > 3.0);

  // 2. Exact symmetric 2x2 balanced block M = [[1, 0.2], [0.2, 1]] -> exact F = (1, 1), Q = (1, 1)
  const std::vector<std::vector<double>> M_sym = {{1.0, 0.2}, {0.2, 1.0}};
  const auto sym = solve_fitness_complexity(M_sym, 100, 1e-13);
  assert(sym.fixed_point_residual < 1e-13);
  assert(std::abs(sym.fitness[0] - 1.0) < 1e-13 && std::abs(sym.complexity[0] - 1.0) < 1e-13);

  return 0;
}
