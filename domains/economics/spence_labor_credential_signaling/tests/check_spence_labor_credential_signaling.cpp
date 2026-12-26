#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/spence_labor_credential_signaling.hpp>

int main() {
  using namespace economics::spence_labor_credential_signaling;
  const auto rep = analyze_credential_signaling({});
  assert(rep.signaling_certified);
  assert(std::abs(rep.riley_credential_level - 24.0) < 1e-12);
  assert(std::abs(rep.aggregate_deadweight_loss - 1.68) < 1e-12);
  assert(std::abs(rep.first_best_avg_wage - 8.2) < 1e-12);
  assert(std::abs(rep.riley_net_avg_welfare - 6.52) < 1e-12);
  return 0;
}
