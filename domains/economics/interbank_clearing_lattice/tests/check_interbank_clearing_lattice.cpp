#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/interbank_clearing_lattice.hpp>

int main() {
  const auto rep = economics::interbank_clearing_lattice::audit_interbank_clearing(1.0, 0.50);
  assert(rep.clearing_lattice_certified);
  assert(rep.clearing.defaulting_banks == 4);
  return 0;
}
