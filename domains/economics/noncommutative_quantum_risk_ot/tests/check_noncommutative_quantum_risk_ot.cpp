#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/noncommutative_quantum_risk_ot.hpp>

int main() {
  const auto r = economics::noncommutative_quantum_risk_ot::audit_quantum_risk_ot(0.60, 0.80);
  assert(r.quantum_risk_ot_certified && std::abs(r.qot.uhlmann_fidelity_F - 0.74) < 1e-14);
  return 0;
}
