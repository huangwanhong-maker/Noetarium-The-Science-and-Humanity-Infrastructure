#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "klimax/feynman_kac_black_scholes.hpp"

int main() {
  klimax::feynman_kac_black_scholes::BlackScholesParams p{};
  const auto r = klimax::feynman_kac_black_scholes::analyze_black_scholes(p);
  assert(r.certified);
  assert(r.put_call_parity_err < 1e-12);
  assert(r.pde_residual < 1e-12);
  assert(std::abs(r.d1 - 0.35) < 1e-12);
  assert(std::abs(r.d2 - 0.15) < 1e-12);
  assert(std::abs(r.delta_call - r.delta_put - 1.0) < 1e-12);
  assert(r.call_price > 10.4 && r.call_price < 10.5);
  assert(r.put_price > 5.5 && r.put_price < 5.6);
  assert(r.gamma > 0.0 && r.vega > 0.0);
  assert(r.call_sweep[0] < r.call_sweep[4] && r.call_sweep[4] < r.call_sweep[8]);
  return 0;
}
