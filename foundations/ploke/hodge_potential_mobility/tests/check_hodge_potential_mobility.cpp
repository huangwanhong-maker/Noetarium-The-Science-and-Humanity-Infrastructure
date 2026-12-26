#include <cmath>
#include <cstdlib>
#include <iostream>

#include "ploke/hodge_potential_mobility.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace ploke::hodge_potential_mobility;
  const auto rep = audit_metropolitan_hodge_shift(4.0, 1.2, 1.5);
  require(rep.regime_shift_certified, "regime shift certified");
  require(rep.pre_shock_monocentric.hodge_certified, "pre-shock hodge certified");
  require(rep.post_shock_polycentric.hodge_certified, "post-shock hodge certified");
  require(std::abs(rep.pre_shock_monocentric.potentials[0] - 3.0) < 1e-13, "pre-shock CBD potential == 3.0");
  require(std::abs(rep.pre_shock_monocentric.gradient_energy - 48.0) < 1e-12, "pre-shock E_grad == 48");
  require(std::abs(rep.pre_shock_monocentric.curl_energy - 6.75) < 1e-12, "pre-shock E_curl == 6.75");
  require(std::abs(rep.potential_flattening_ratio - 0.09) < 1e-12, "flattening ratio == (1.2/4)^2 = 0.09");

  std::cout << "check_hodge_potential_mobility passed: pre_g=" << rep.pre_shock_monocentric.gradient_fraction
            << " post_c=" << rep.post_shock_polycentric.curl_fraction
            << " flat=" << rep.potential_flattening_ratio << "\n";
  return 0;
}
