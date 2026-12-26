#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/rough_volatility_volterra.hpp>

int main() {
  const auto r = klimax::rough_volatility_volterra::audit_rough_volterra(0.25, 1.0, 1.0);
  assert(r.rough_vol_certified && r.rough_regime_active);
  assert(std::abs(r.skew_exponent - (-0.25)) < 1e-14);
  assert(std::abs(r.quarter_maturity_ratio - std::sqrt(2.0)) < 1e-14);
  assert(r.log_log_slope_err < 1e-14);

  const auto br = klimax::rough_volatility_volterra::audit_rough_volterra(0.50, 1.0, 2.0);
  assert(br.rough_vol_certified && !br.rough_regime_active);
  assert(std::abs(br.volterra_L2_variance - 2.0) < 1e-13);
  assert(std::abs(br.quarter_maturity_ratio - 1.0) < 1e-14);
  return 0;
}
