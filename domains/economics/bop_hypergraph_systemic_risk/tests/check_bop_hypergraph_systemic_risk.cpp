#include <cstdlib>
#include <iostream>

#include "economics/bop_hypergraph_systemic_risk.hpp"

int main() {
  const auto rep = economics::bop_hypergraph_systemic_risk::audit_global_systemic_spectra(0.75, 0.40);
  if (!rep.systemic_spectral_certified) {
    std::cerr << "FAIL: bop_hypergraph_systemic_risk\n";
    return 1;
  }
  std::cout << "check_bop_hypergraph_systemic_risk passed.\n";
  return 0;
}
