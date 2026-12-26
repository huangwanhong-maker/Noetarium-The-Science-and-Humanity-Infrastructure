#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/wasserstein_multimodal_barycenter.hpp>

int main() {
  using namespace urban::wasserstein_multimodal_barycenter;
  const auto rep = analyze_multimodal_barycenter({});
  assert(rep.multimodal_barycenter_certified);
  assert(std::abs(rep.fused_travel_mean_min - 5.0) < 1e-12);
  assert(std::abs(rep.fused_w2_dispersion_min - 2.0) < 1e-12);
  assert(std::abs(rep.spurious_blurring_var - 10.0) < 1e-12);
  assert(rep.naive_mixture_dispersion_min > rep.fused_w2_dispersion_min);
  return 0;
}
