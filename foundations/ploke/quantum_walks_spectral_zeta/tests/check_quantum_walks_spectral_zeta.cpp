#include <ploke/quantum_walks_spectral_zeta.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace ploke::quantum_walks_spectral_zeta;

int main() {
  // 1. Complete graph K_4 (3-regular, |V|=4, |E|=6, r = 2):
  //    Exact eigenvalues {3, -1, -1, -1} -> Ramanujan bound 2*sqrt(2) = 2.8284 > 1 -> RAMANUJAN!
  const std::vector<std::vector<double>> K4 = {
      {0, 1, 1, 1}, {1, 0, 1, 1}, {1, 1, 0, 1}, {1, 1, 1, 0}
  };
  const auto iz = audit_ihara_ramanujan(K4, 0.25);
  assert(iz.is_regular && iz.is_ramanujan);
  assert(iz.euler_rank_r == 2);
  assert(std::abs(iz.max_nontrivial_abs_eig - 1.0) < 1e-13);
  assert(std::abs(iz.ramanujan_bound - 2.0 * std::sqrt(2.0)) < 1e-13);
  assert(iz.bass_hashimoto_residual < 1e-13);
  // Exact Bass value at u = 1/4 for K4: (1 - u^2)^2 * (1 - 3u + 2u^2) * (1 + u + 2u^2)^3
  const double u = 0.25;
  const double exact_inv = std::pow(1.0 - u * u, 2.0) * (1.0 - 3.0 * u + 2.0 * u * u) *
                           std::pow(1.0 + u + 2.0 * u * u, 3.0);
  assert(std::abs(iz.bass_inv_zeta_u - exact_inv) < 1e-13);

  // 2. CTQW on K_4: exact periodic revival at t = pi/2 (p_0(pi/2) = 1.0, p_1(pi/4) = 0.25)
  const auto qw = simulate_ctqw(K4, 0, 1, 3.14159265358979323846, 40);
  assert(qw.unitarity_error < 1e-13);
  assert(std::abs(qw.revival_fidelity - 1.0) < 1e-12);
  assert(std::abs(qw.max_target_prob_quantum - 0.25) < 1e-12);

  return 0;
}
