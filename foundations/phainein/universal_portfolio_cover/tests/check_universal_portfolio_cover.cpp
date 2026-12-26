#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/universal_portfolio_cover.hpp>

int main() {
  const auto r = phainein::universal_portfolio_cover::audit_universal_portfolio(2.0, 0.5, 0.5);
  assert(r.volatility_pumping_certified);
  assert(std::abs(r.opt_crp_b_star - 0.5) < 1e-14);
  assert(std::abs(r.opt_crp_cycle_wealth - 1.125) < 1e-14);
  assert(std::abs(r.cover_univ_1cycle - (13.0 / 12.0)) < 1e-14);
  assert(std::abs(r.cover_univ_2cycle - (47.0 / 40.0)) < 1e-14);
  assert(std::abs(r.cover_2cycle_regret - std::log(405.0 / 376.0)) < 1e-14);
  assert(r.cover_2cycle_regret < r.cover_regret_bound);
  return 0;
}
