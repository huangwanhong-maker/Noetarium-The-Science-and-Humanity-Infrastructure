#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/freidlin_wentzell_quasipotential.hpp>

int main() {
  const auto rep = klimax::freidlin_wentzell_quasipotential::audit_freidlin_wentzell(4.0, 1.0);
  assert(std::abs(rep.barrier_height - 1.0) < 1e-14);
  assert(std::abs(rep.quasipotential_V - 2.0) < 1e-14);
  assert(std::abs(rep.log_escape_halving_ratio - 6.0) < 1e-13);
  assert(rep.arrhenius_slope_err < 1e-13);
  assert(rep.instanton_action_exact);
  return 0;
}
