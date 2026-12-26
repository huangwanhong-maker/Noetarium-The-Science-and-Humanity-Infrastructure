#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/shapley_airport_cost_game.hpp>

int main() {
  using namespace hermeneia::shapley_airport_cost_game;
  // Default c=(12, 24, 36, 60):
  //   phi_0 = 3, phi_1 = 3 + 4 = 7, phi_2 = 7 + 6 = 13, phi_3 = 13 + 24 = 37; sum = 60!
  const auto r = analyze_airport_game({});
  assert(r.certified);
  assert(std::abs(r.shapley_phi[0] - 3.0) < 1e-13);
  assert(std::abs(r.shapley_phi[1] - 7.0) < 1e-13);
  assert(std::abs(r.shapley_phi[2] - 13.0) < 1e-13);
  assert(std::abs(r.shapley_phi[3] - 37.0) < 1e-13);
  assert(r.efficiency_err < 1e-13);
  assert(r.perm_shapley_err < 1e-13);
  assert(r.core_blocking_coalitions == 0);
  assert(r.in_core);
  return 0;
}
