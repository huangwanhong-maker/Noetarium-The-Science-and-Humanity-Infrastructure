#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/pdmp_propagation_chaos.hpp>

int main() {
  const auto rep = klimax::pdmp_propagation_chaos::audit_pdmp_chaos(3.0, 1.0, 0.25, 100);
  assert(std::abs(rep.p_star - 0.75) < 1e-14);
  assert(std::abs(rep.spectral_gap - 4.0) < 1e-14);
  assert(std::abs(rep.scaled_fluctuation_const - 0.1875) < 1e-14);
  assert(std::abs(rep.finite_n_variance - 0.001875) < 1e-15);
  assert(rep.log_sobolev_decay_holds);
  assert(rep.chaos_scaling_exact);
  return 0;
}
