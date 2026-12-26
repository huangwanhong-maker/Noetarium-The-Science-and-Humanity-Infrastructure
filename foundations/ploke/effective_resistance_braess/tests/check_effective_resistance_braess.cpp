#include <cmath>
#include <cstdlib>
#include <iostream>

#include "ploke/effective_resistance_braess.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace ploke::effective_resistance_braess;

  // 1. Foster's exact topological invariant sum_e w_e R_eff(e) == n - 1 == 3 & Rayleigh monotonicity
  const auto fr = audit_foster_effective_resistance(2.0);
  require(fr.foster_certified, "Foster & Rayleigh certified");
  require(fr.foster_err_base < 1e-13 && fr.foster_err_shortcut < 1e-13, "Foster sum == 3");
  require(fr.rayleigh_monotone, "Rayleigh monotonicity R_eff strictly drops");

  // 2. Selfish Wardrop Braess Paradox (PoA = 4/3 at eps = 0) & Pigouvian marginal-cost cure
  const auto bp = audit_braess_paradox_pigou(0.0);
  require(bp.braess_paradox_occurs && bp.pigou_cures_paradox, "Braess occurs & Pigou cures");
  require(std::abs(bp.travel_time_with_shortcut - 2.0) < 1e-14, "T_with == 2.0");
  require(std::abs(bp.price_of_anarchy - (4.0 / 3.0)) < 1e-14, "PoA == 4/3");
  require(std::abs(bp.travel_time_pigouvian - 1.5) < 1e-14, "Pigou restores 3/2");

  std::cout << "check_effective_resistance_braess passed: R_base=" << fr.r_eff_st_base
            << " R_sc=" << fr.r_eff_st_shortcut << " PoA=" << bp.price_of_anarchy << "\n";
  return 0;
}
