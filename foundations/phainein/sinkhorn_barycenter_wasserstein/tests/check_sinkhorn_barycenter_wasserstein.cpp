#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/sinkhorn_barycenter_wasserstein.hpp>

int main() {
  using namespace phainein::sinkhorn_barycenter_wasserstein;
  // Default: N(2, 1^2) & N(8, 3^2) at lambda=0.5
  // W2^2 = 36 + 4 = 40; bary = N(5, 2^2) (var=4); mix var = 0.5*(1+9) + 0.25*36 = 14
  // variance_inflation = 14 - 4 = 10 == 0.25 * 40 == Frechet objective!
  const auto r = analyze_wasserstein_barycenter({});
  assert(r.certified);
  assert(std::abs(r.w2_sq - 40.0) < 1e-12);
  assert(std::abs(r.bary_mean - 5.0) < 1e-12);
  assert(std::abs(r.bary_std - 2.0) < 1e-12);
  assert(std::abs(r.bary_var - 4.0) < 1e-12);
  assert(std::abs(r.mixture_var - 14.0) < 1e-12);
  assert(std::abs(r.variance_inflation - 10.0) < 1e-12);
  assert(std::abs(r.frechet_objective - 10.0) < 1e-12);
  assert(r.inflation_identity_err < 1e-12);
  assert(r.geodesic_speed_err < 1e-12);
  assert(r.bures_fp_err < 1e-12);

  // Asymmetric weight lambda = 0.25 => Frechet = (3/16)*40 = 7.5
  const auto a = analyze_wasserstein_barycenter({2.0, 1.0, 8.0, 3.0, 0.25});
  assert(a.certified);
  assert(std::abs(a.frechet_objective - 7.5) < 1e-12);
  assert(std::abs(a.variance_inflation - 7.5) < 1e-12);
  return 0;
}
