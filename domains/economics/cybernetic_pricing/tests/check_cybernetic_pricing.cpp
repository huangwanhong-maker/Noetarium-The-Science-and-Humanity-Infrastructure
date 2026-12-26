#include <economics/cybernetic_pricing/optic_pricing_fitness.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace economics::cybernetic_pricing;

int main() {
  const auto res = audit_cybernetic_pricing_complexity(12.0, 2.0, 0.5, 0.4, 0.80);
  assert(res.optic_composition_valid);
  assert(res.optic_assoc_err < 1e-14);
  assert(std::abs(res.nash_price - (28.0 / 3.0)) < 1e-13);
  assert(std::abs(res.monopoly_price - 13.0) < 1e-13);
  assert(res.realized_price > res.nash_price && res.realized_price < res.monopoly_price);
  assert(res.collusion_index_delta > 0.0 && res.collusion_index_delta < 1.0);
  assert(res.bellman_contraction_ok);
  assert(std::abs(res.bellman_low_stock_V - 12.0) < 1e-10);
  assert(std::abs(res.bellman_high_stock_V - 15.0) < 1e-10);
  assert(std::abs(res.trade_nodf_nestedness - (15.0 / 16.0)) < 1e-12);
  assert(res.fitness_complexity_ordered);
  return 0;
}
