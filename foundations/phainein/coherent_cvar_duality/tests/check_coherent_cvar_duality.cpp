#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/coherent_cvar_duality.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace phainein::coherent_cvar_duality;

  const auto cr = audit_var_vs_cvar_subadditivity(0.95, 0.04, 100.0);
  require(cr.var_violates_subadditivity, "VaR violates subadditivity (+100)");
  require(cr.cvar_coherence_certified, "CVaR coherence & RU primal-dual certified");
  require(std::abs(cr.var_single - 0.0) < 1e-13 && std::abs(cr.var_portfolio - 100.0) < 1e-13, "VaR 0 vs 100");
  require(std::abs(cr.cvar_single - 80.0) < 1e-12 && std::abs(cr.cvar_portfolio - 103.2) < 1e-12, "CVaR 80 vs 103.2");
  require(std::abs(cr.cvar_diversification_gain - 56.8) < 1e-12, "diversification gain 56.8");
  require(cr.max_primal_dual_err < 1e-12, "primal == dual CVaR");

  std::cout << "check_coherent_cvar_duality passed: VaR_viol=" << cr.var_subadditivity_violation
            << " CVaR_gain=" << cr.cvar_diversification_gain << " pd_err=" << cr.max_primal_dual_err << "\n";
  return 0;
}
