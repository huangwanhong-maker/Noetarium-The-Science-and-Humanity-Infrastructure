#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/tropical_eigen_maxplus_sync.hpp>

int main() {
  using namespace ploke::tropical_eigen_maxplus_sync;
  // Canonical: self=2, w01=5, w10=3 (2-cycle=4), w12=4, w20=6 (3-cycle=5 = critical!), shock=3, buf=1.5
  const auto r = analyze_maxplus_sync({});
  assert(r.certified);
  assert(std::abs(r.cycle2_mean - 4.0) < 1e-12);
  assert(std::abs(r.cycle3_mean - 5.0) < 1e-12);
  assert(std::abs(r.maxplus_eigenvalue - 5.0) < 1e-12);
  assert(r.critical_circuit_len == 3);
  assert(r.eigen_residual < 1e-12);
  assert(r.kleene_idempotent_err < 1e-12);
  assert(std::abs(r.eigenvector[0] - 0.0) < 1e-12);
  assert(std::abs(r.eigenvector[1] - 0.0) < 1e-12);
  assert(std::abs(r.eigenvector[2] - (-1.0)) < 1e-12);
  assert(std::abs(r.unbuffered_asymptotic_delay - 3.0) < 1e-12);
  assert(std::abs(r.buffered_residual_delay - 1.5) < 1e-12);

  // Express 2-cycle critical regime: w20=1 -> 3-cycle mean = 10/3 < 4 = 2-cycle mean!
  const auto c2 = analyze_maxplus_sync({2.0, 5.0, 3.0, 4.0, 1.0, 2.0, 2.5});
  assert(c2.certified);
  assert(std::abs(c2.maxplus_eigenvalue - 4.0) < 1e-12);
  assert(c2.critical_circuit_len == 2);
  assert(std::abs(c2.buffered_residual_delay) < 1e-12);
  return 0;
}
