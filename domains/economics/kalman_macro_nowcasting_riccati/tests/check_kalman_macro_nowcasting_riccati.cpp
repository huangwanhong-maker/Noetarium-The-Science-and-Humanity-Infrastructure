#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/kalman_macro_nowcasting_riccati.hpp>

int main() {
  using namespace economics::kalman_macro_nowcasting_riccati;
  const auto rep = analyze_macro_nowcast({});
  assert(rep.nowcasting_certified);
  assert(rep.optimal_nowcast_weight > 0.3 && rep.optimal_nowcast_weight < 0.7);
  assert(rep.steady_nowcast_mse < 1.5);
  assert(rep.noise_filtering_pct > 40.0);
  return 0;
}
