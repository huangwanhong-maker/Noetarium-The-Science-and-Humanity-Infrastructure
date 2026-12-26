#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "klimax/hjbi_stochastic_duality.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace klimax::hjbi_stochastic_duality;

  // 1. Stationary HJBI Game-Riccati & Whittle Neurotic Breakdown
  // a = 0.5, b = 1.0, d = 1.0, q = 2.0, r = 1.0 => gamma_crit = 1.0
  const auto hj_safe = solve_hjbi_riccati(0.5, 1.0, 1.0, 2.0, 1.0, 1.5);
  require(hj_safe.stabilizing_exists, "hj_safe stabilizing");
  require(std::abs(hj_safe.gamma_crit - 1.0) < 1e-14, "gamma_crit = 1");
  require(hj_safe.riccati_residual < 1e-13, "riccati residual");
  require(hj_safe.closed_loop_drift < 0.0, "closed loop stable");
  require(hj_safe.robustness_inflation > 1.2, "robustness inflation > 1");
  require(hj_safe.p_sweep.front() > hj_safe.p_sweep.back(), "neurotic blowup monotone");

  const auto hj_break = solve_hjbi_riccati(0.5, 1.0, 1.0, 2.0, 1.0, 0.9);
  require(!hj_break.stabilizing_exists, "neurotic breakdown below gamma_crit");

  // 2. Exact Hopf-Cole / Kappen-Fleming Linearization & Donsker-Varadhan Duality
  const std::vector<std::vector<double>> p0 = {
      {0.60, 0.30, 0.10},
      {0.20, 0.50, 0.30},
      {0.10, 0.25, 0.65},
  };
  const std::vector<double> stage = {0.2, 0.8, 2.5};
  const std::vector<double> term = {0.0, 1.5, 4.0};
  const auto hc = solve_hopf_cole_lmdp(p0, stage, term, 1.2, 6);
  require(hc.duality_verified, "hopf-cole duality verified");
  require(hc.max_hopf_bellman_err < 1e-13, "hopf-bellman err");
  require(hc.max_variational_duality_err < 1e-13, "donsker-varadhan duality err");
  require(hc.control_savings_s0 > 0.2, "strict control savings");
  require(hc.kl_control_effort_s0 > 0.05, "positive kl effort");

  std::cout << "check_hjbi_stochastic_duality passed: P*=" << hj_safe.p_riccati
            << " dv_err=" << hc.max_variational_duality_err
            << " savings=" << hc.control_savings_s0 << "\n";
  return 0;
}
