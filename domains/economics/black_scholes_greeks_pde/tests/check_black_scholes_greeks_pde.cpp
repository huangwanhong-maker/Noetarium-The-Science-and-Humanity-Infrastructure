#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "economics/black_scholes_greeks_pde.hpp"

int main() {
  economics::black_scholes_greeks_pde::OptionPdeParams p{};
  const auto rep = economics::black_scholes_greeks_pde::analyze_option_pde(p);
  assert(rep.bs_pde_certified);
  assert(std::abs(rep.intrinsic_call) < 1e-12);
  assert(std::abs(rep.time_value_call - rep.bs.call_price) < 1e-12);
  assert(rep.bs.pde_residual < 1e-12);
  assert(rep.bs.put_call_parity_err < 1e-12);
  return 0;
}
