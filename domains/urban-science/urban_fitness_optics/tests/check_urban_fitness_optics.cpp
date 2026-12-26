#include <urban/urban_fitness_optics/city_fitness_tolling.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace urban::urban_fitness_optics;

int main() {
  const auto res = audit_urban_fitness_tolling(0.85, 4.0, 1.0);
  assert(std::abs(res.urban_nodf_nestedness - (15.0 / 16.0)) < 1e-12);
  assert(std::abs(res.strict_triangular_nodf - 1.0) < 1e-12);
  assert(res.urban_hierarchy_strict);
  assert(res.megacity_to_town_fitness_ratio > 2.0);
  assert(res.deep_tech_to_retail_complexity_ratio > 3.0);
  assert(res.optic_associativity_ok);
  assert(res.toll_contraction_valid);
  // Exact closed form: V*(1) = 4 / (1 - 0.85) = 80/3, V*(0) = 0.5 + 0.85 * (80/3) = 23.1666667!
  const double v1_exact = 4.0 / 0.15;
  const double v0_exact = 0.5 + 0.85 * v1_exact;
  assert(std::abs(res.toll_bellman_freeflow_V - v1_exact) < 1e-9);
  assert(std::abs(res.toll_bellman_congested_V - v0_exact) < 1e-9);
  return 0;
}
