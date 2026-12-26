#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/directed_sheaf_laplacian.hpp>

int main() {
  constexpr double pi4 = 0.78539816339744830962;
  const auto rep = ploke::directed_sheaf_laplacian::audit_directed_sheaf(pi4);
  assert(std::abs(rep.lambda_min - (2.0 - std::sqrt(2.0))) < 1e-13);
  assert(std::abs(rep.lambda_max - (2.0 + std::sqrt(2.0))) < 1e-13);
  assert(std::abs(rep.spectral_trace - 8.0) < 1e-13);
  assert(std::abs(rep.spectral_det - 4.0) < 1e-13);
  assert(std::abs(rep.trivial_lambda_min) < 1e-14);
  assert(rep.rayleigh_verification_err < 1e-14);
  assert(rep.oversmoothing_prevented);
  return 0;
}
