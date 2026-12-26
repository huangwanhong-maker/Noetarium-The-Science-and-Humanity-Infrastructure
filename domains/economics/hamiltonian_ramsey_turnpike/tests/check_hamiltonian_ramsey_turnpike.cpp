#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/hamiltonian_ramsey_turnpike.hpp>

int main() {
  const auto rep = economics::hamiltonian_ramsey_turnpike::audit_ramsey_turnpike(2.0, 1.0, 4.0, 4.0);
  assert(rep.ramsey_turnpike_certified);
  return 0;
}
