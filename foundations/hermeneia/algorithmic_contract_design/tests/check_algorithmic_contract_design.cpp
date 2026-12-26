#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/algorithmic_contract_design.hpp>

int main() {
  const auto rep = hermeneia::algorithmic_contract_design::audit_algorithmic_contracts(20.0, 3.0, 0.25, 0.75);
  assert(std::abs(rep.first_best_surplus - 12.0) < 1e-14);
  assert(std::abs(rep.opt_high_bonus - 6.0) < 1e-14);
  assert(std::abs(rep.agent_info_rent - 1.5) < 1e-14);
  assert(std::abs(rep.opt_principal_profit - 10.5) < 1e-14);
  assert(rep.ic_binding_err < 1e-14);
  assert(std::abs(rep.opt_over_linear_ratio - 18.0 / 13.0) < 1e-14);
  return 0;
}
