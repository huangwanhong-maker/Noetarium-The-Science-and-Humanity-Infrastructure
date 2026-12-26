#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/martingale_optimal_transport.hpp>

int main() {
  const auto rep = phainein::martingale_optimal_transport::audit_martingale_ot(0.125);
  assert(rep.convex_order_holds);
  assert(std::abs(rep.var_nu - 3.0) < 1e-14);
  assert(std::abs(rep.variance_swap_exact - 2.0) < 1e-14);
  assert(rep.variance_swap_invariance_err < 1e-14);
  assert(rep.martingale_mean_err < 1e-14);
  assert(std::abs(rep.straddle_mot_inf - 2.0 / 3.0) < 1e-14);
  assert(std::abs(rep.straddle_mot_sup - 1.0) < 1e-14);
  assert(std::abs(rep.straddle_band_width - 1.0 / 3.0) < 1e-14);
  return 0;
}
