#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/linear_vs_optimal_contracts.hpp>

int main() {
  const auto rep = economics::linear_vs_optimal_contracts::audit_linear_vs_optimal_contracts(20.0, 3.0, 0.25, 0.75);
  assert(rep.contract_design_certified);
  return 0;
}
