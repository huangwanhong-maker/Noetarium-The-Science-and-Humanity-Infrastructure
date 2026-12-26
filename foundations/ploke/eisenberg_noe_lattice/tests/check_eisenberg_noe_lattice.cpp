#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/eisenberg_noe_lattice.hpp>

int main() {
  const auto rep = ploke::eisenberg_noe_lattice::audit_eisenberg_noe(1.0, 0.50);
  assert(rep.tarski_unique_clearing);
  assert(rep.defaulting_banks == 4);
  assert(std::abs(rep.clearing_p[0] - 86.0 / 15.0) < 1e-12);
  assert(std::abs(rep.clearing_p[3] - 142.0 / 15.0) < 1e-12);
  assert(std::abs(rep.total_shortfall - 8.0) < 1e-12);
  assert(std::abs(rep.contagion_multiplier - 2.0) < 1e-12);
  return 0;
}
