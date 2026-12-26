#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/myerson_satterthwaite_trade.hpp>

int main() {
  const auto r = hermeneia::myerson_satterthwaite_trade::audit_myerson_satterthwaite(1.0, 0.25);
  assert(r.impossibility_certified && r.active_budget_feasible);
  assert(std::abs(r.first_best_welfare - (1.0 / 6.0)) < 1e-14);
  assert(std::abs(r.vcg_budget_balance - (-1.0 / 6.0)) < 1e-14);
  assert(std::abs(r.second_best_welfare - (9.0 / 64.0)) < 1e-14);
  assert(std::abs(r.second_best_eff_ratio - (27.0 / 32.0)) < 1e-14);
  assert(std::abs(r.info_deadweight_loss - (5.0 / 192.0)) < 1e-14);
  assert(std::abs(r.active_budget_balance) < 1e-14);
  return 0;
}
