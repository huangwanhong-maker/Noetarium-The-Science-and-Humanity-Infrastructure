#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/boltzmann_kinetic_h_theorem.hpp>

int main() {
  using namespace klimax::boltzmann_kinetic_h_theorem;
  const auto r = analyze_boltzmann_h({});
  assert(r.certified);
  assert(std::abs(r.mean_energy_U - 11.0 / 15.0) < 1e-12);
  assert(std::abs(r.gibbs_ratio_r - 0.5) < 1e-12);
  assert(r.H_monotone_decreasing);
  assert(r.dH_dt_init < -1e-3);
  assert(r.kl_lyapunov_err < 1e-12);
  assert(r.mass_conservation_err < 1e-12);
  assert(r.energy_conservation_err < 1e-12);
  assert(r.gibbs_detailed_balance_err < 1e-14);
  assert(r.kl_final < r.kl_init * 0.2);

  // Zero polarization => already at exact Gibbs equilibrium!
  const auto eq = analyze_boltzmann_h({0.0, 4.0});
  assert(eq.certified);
  assert(std::abs(eq.dH_dt_init) < 1e-13);
  assert(std::abs(eq.kl_init) < 1e-13);
  return 0;
}
