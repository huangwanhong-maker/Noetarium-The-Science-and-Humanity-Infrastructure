#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/neutrality_dynamical_stability.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace phainein::neutrality_dynamical_stability;

  const auto nn = audit_naive_neutrality_instability(0.50, 0.40);
  require(nn.pitchfork_verified, "pitchfork verified");
  require(nn.lam_low < 0.0 && nn.lam_high > 0.0, "pitchfork eigenvalues");

  const auto df = audit_dissipative_neutrality_floor(0.40, 0.25, 0.20, 1.0);
  require(df.tight_strictly_costlier, "tight strictly costlier");
  require(std::abs(df.r_star - 0.15625) < 1e-12, "r_star exact");
  require(std::abs(df.e_crit_loose - 0.05) < 1e-12, "e_crit_loose exact");
  require(std::abs(df.t_exhaustion - 16.0) < 1e-12, "t_exhaustion exact");

  const auto hy = audit_neutrality_hysteresis(1.0, 1.0);
  require(hy.hysteresis_lockin_verified, "hysteresis lockin");
  require(std::abs(hy.mu_c - (2.0 / (3.0 * std::sqrt(3.0)))) < 1e-12, "mu_c exact");

  const auto ac = audit_neutrality_anti_capture(0.80, 2.0);
  require(ac.anti_capture_separated, "anti capture separated");
  require(ac.util_non_appropriable < 0.0 && ac.util_appropriable > 0.0, "anti capture signs");

  std::cout << "[PASS] check_neutrality_dynamical_stability (kappa_c=" << nn.kappa_c
            << ", mu_c=" << hy.mu_c << ", var_inf=" << hy.variance_inflation_ratio << ")\n";
  return 0;
}
