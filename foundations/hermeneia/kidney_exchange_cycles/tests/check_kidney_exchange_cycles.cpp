#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <hermeneia/kidney_exchange_cycles.hpp>

int main() {
  const auto r0 = hermeneia::kidney_exchange_cycles::audit_kidney_ttc(0);
  assert(r0.ttc_unique_core_certified);
  assert(r0.ttc_rounds == 2);
  assert(r0.ttc_allocation[0] == 1 && r0.ttc_allocation[1] == 2 && r0.ttc_allocation[2] == 0 && r0.ttc_allocation[3] == 3);
  assert(r0.blocking_coalitions == 0 && r0.total_core_allocations == 1 && r0.pareto_dominating_count == 0);
  assert(r0.welfare_rank_gain == 6);

  const auto r1 = hermeneia::kidney_exchange_cycles::audit_kidney_ttc(1);
  assert(r1.ttc_unique_core_certified && r1.ttc_rounds == 1);
  assert(r1.ttc_allocation[0] == 1 && r1.ttc_allocation[1] == 2 && r1.ttc_allocation[2] == 3 && r1.ttc_allocation[3] == 0);
  assert(r1.welfare_rank_gain == 10);
  return 0;
}
