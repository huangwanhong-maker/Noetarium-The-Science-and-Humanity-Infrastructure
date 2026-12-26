#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/hotelling_spatial_differentiation.hpp>

int main() {
  using namespace hermeneia::hotelling_spatial_differentiation;
  // Default: t=12, c=2, a=0 (SPE maximal differentiation)
  // p*=14, pi*=6, T_eq = 1.0, T_soc = 0.25, PoA = 4.0, d(pi1)/da = -2.0 < 0!
  const auto r = analyze_hotelling_spatial({});
  assert(r.certified);
  assert(std::abs(r.spe_price - 14.0) < 1e-12);
  assert(std::abs(r.spe_profit - 6.0) < 1e-12);
  assert(std::abs(r.spe_transport_cost - 1.0) < 1e-12);
  assert(std::abs(r.social_min_transport - 0.25) < 1e-12);
  assert(std::abs(r.transport_poa_ratio - 4.0) < 1e-12);
  assert(std::abs(r.strategic_loc_deriv - (-2.0)) < 1e-12);
  assert(r.transport_quad_err < 1e-12);
  assert(r.maximal_diff_certified);

  // Social optimum a = 0.25: transport cost hits exact minimum 0.25, profit halved to 3.0!
  const auto soc = analyze_hotelling_spatial({12.0, 2.0, 0.25});
  assert(soc.certified);
  assert(std::abs(soc.active_transport_cost - 0.25) < 1e-12);
  assert(std::abs(soc.active_profit - 3.0) < 1e-12);
  assert(std::abs(soc.strategic_loc_deriv - (-4.0)) < 1e-12);
  return 0;
}
