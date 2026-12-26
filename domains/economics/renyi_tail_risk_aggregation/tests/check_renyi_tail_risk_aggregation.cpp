#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/renyi_tail_risk_aggregation.hpp>

int main() {
  using namespace economics::renyi_tail_risk_aggregation;
  const auto rep = analyze_tail_risk({});
  assert(rep.tail_risk_certified);
  assert(rep.tail_amplification_ratio > 1.0);
  assert(std::abs(rep.worst_case_ratio_log - std::log(4.0)) < 1e-12);
  assert(rep.coarsening_info_loss > 0.1);
  return 0;
}
