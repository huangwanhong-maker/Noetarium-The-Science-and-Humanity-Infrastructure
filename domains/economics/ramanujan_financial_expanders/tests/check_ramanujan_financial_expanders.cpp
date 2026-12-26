#include <economics/ramanujan_financial_expanders/ihara_expander_mdl.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace economics::ramanujan_financial_expanders;

int main() {
  const auto res = audit_ramanujan_market_mdl(0.25, 0.08, 32);
  assert(res.k4_is_ramanujan);
  assert(std::abs(res.k4_spectral_gap - 4.0) < 1e-13);
  assert(res.k4_bass_hashimoto_residual < 1e-13);
  assert(res.lz_turbulent_phrases > res.lz_calm_phrases);
  assert(res.kt_bound_holds);
  assert(res.mdl_recovers_quadratic && res.mdl_selected_degree == 2);
  return 0;
}
