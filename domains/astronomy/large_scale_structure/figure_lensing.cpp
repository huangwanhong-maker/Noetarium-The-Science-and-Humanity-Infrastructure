// Emit dimensionless C_ell in the same model tested against the independent
// Core Cosmology Library references. Only the z = 0 linear power is an input.
#include <iomanip>
#include <iostream>
#include "tests/reference_survey.hpp"

int main() {
  const auto power = reference_survey::history();
  const auto sky = reference_survey::sky();
  std::cout << "ell,gg,gG,gE,GG,EE\n" << std::setprecision(14);
  for (int ell = 60; ell <= 1200; ell += 10) {
    const auto c = sky.spectrum(ell, power);
    std::cout << ell << ',' << c(0, 0) << ',' << c(0, 1) << ',' << c(0, 2) << ',' << c(1, 1) << ',' << c(2, 2) << '\n';
  }
}
