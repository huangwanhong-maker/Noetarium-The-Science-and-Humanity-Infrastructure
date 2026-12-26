#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/lotka_volterra_hamiltonian.hpp>

int main() {
  using namespace klimax::lotka_volterra_hamiltonian;
  // Default: a=b=g=d=1, amp=0.4 => u*=1, v*=1, H_min=2, H_init = 1.4 - ln(1.4) + 1
  const auto r = analyze_lotka_volterra({});
  assert(r.certified);
  assert(std::abs(r.u_star - 1.0) < 1e-14);
  assert(std::abs(r.v_star - 1.0) < 1e-14);
  assert(std::abs(r.H_min - 2.0) < 1e-14);
  assert(std::abs(r.H_excess - (0.4 - std::log(1.4))) < 1e-13);
  assert(r.dH_dt_analytic_err < 1e-13);
  assert(r.max_H_drift < 1e-5);
  assert(std::abs(r.orbit_avg_u - 1.0) < 0.02);
  assert(std::abs(r.orbit_avg_v - 1.0) < 0.02);
  return 0;
}
