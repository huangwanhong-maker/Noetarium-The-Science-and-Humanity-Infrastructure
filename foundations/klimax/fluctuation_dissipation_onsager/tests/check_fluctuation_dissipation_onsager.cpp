#include <cmath>
#include <cstdlib>
#include <iostream>

#include "klimax/fluctuation_dissipation_onsager.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace klimax::fluctuation_dissipation_onsager;
  const auto rep = audit_onsager_prigogine(4.0, 3.0, 1.5, 0.8, 2.0);
  require(rep.onsager_prigogine_certified, "onsager prigogine certified");
  require(std::abs(rep.sylvester_det - 9.75) < 1e-13, "det == 39/4 = 9.75");
  require(std::abs(rep.prigogine_x2_star - (-1.0)) < 1e-13, "x2* == -1");
  require(std::abs(rep.prigogine_sigma_min - 13.0) < 1e-13, "sigma_min == 13");
  require(std::abs(rep.off_eq_sigma - 16.0) < 1e-13, "off_eq sigma == 16");
  require(rep.casimir_dissipation_err < 1e-13, "casimir hall dissipation zero");

  std::cout << "check_fluctuation_dissipation_onsager passed: det=" << rep.sylvester_det
            << " smin=" << rep.prigogine_sigma_min << " x2*=" << rep.prigogine_x2_star << "\n";
  return 0;
}
