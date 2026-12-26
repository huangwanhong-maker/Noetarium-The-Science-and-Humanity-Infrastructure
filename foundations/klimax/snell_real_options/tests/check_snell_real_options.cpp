#include <cmath>
#include <cstdlib>
#include <iostream>

#include "klimax/snell_real_options.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace klimax::snell_real_options;

  // 1. Canonical Dixit-Pindyck exact integer beta_1 = 2 => X* = 2*I = 20.0, A = 0.025, F(12) = 3.6 > NPV = 2.0
  const auto dp = solve_dixit_pindyck_option(0.40, 0.00, 0.16, 10.0);
  require(dp.free_boundary_certified, "DP free boundary certified");
  require(std::abs(dp.beta_1 - 2.0) < 1e-13, "beta_1 == 2");
  require(std::abs(dp.trigger_x_star - 20.0) < 1e-13, "X* == 20");
  require(std::abs(dp.probe_option_val - 3.6) < 1e-13, "F(12) == 3.6");
  require(std::abs(dp.waiting_premium - 1.6) < 1e-13, "waiting premium == 1.6");
  require(dp.value_matching_err < 1e-14 && dp.smooth_pasting_err < 1e-14, "VM & SP exact");

  // 2. Discrete Binomial Snell Envelope
  const auto sn = solve_binomial_snell_envelope(10.0, 11.0, 1.25, 0.80, 0.05, 6);
  require(sn.snell_certified, "Snell envelope certified");
  require(std::abs(sn.risk_neutral_p - (5.0 / 9.0)) < 1e-14, "risk-neutral p = 5/9");
  require(sn.early_exercise_premium > 0.15, "strict early exercise premium");

  std::cout << "check_snell_real_options passed: beta1=" << dp.beta_1
            << " X*=" << dp.trigger_x_star << " snell_prem=" << sn.early_exercise_premium << "\n";
  return 0;
}
