#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/hodge_magnetic_helmholtz.hpp>

int main() {
  const auto r = ploke::hodge_magnetic_helmholtz::audit_torus_helmholtz(1.0, 1.0, 1.5, 0.5);
  assert(r.helmholtz_certified);
  assert(std::abs(r.grad_energy - 12.0) < 1e-12);
  assert(std::abs(r.curl_energy - 12.0) < 1e-12);
  assert(std::abs(r.harmonic_energy - 10.0) < 1e-12);
  assert(std::abs(r.total_energy - 34.0) < 1e-12);
  assert(r.parseval_err < 1e-12 && r.max_orthogonality_err < 1e-12);
  assert(r.d1_d0_cochain_err < 1e-13 && r.harm_div_curl_err < 1e-12);
  return 0;
}
