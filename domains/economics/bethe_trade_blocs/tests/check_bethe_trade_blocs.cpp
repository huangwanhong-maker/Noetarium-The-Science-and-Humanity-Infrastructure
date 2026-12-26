#include <cmath>
#include <cstdlib>
#include <iostream>

#include "economics/bethe_trade_blocs.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = economics::bethe_trade_blocs::audit_trade_bloc_detectability();
  require(rep.phase_transition_certified, "trade bloc phase transition certified");
  require(rep.supercritical_blocs.h_eig1_formula_err < 1e-12, "exact bethe formula");
  require(rep.entrepot_hub_audit.bethe_recovery_accuracy > 0.999, "bethe 100%");
  require(rep.entrepot_hub_audit.adjacency_recovery_accuracy < 0.90, "adj distorted by hub");
  std::cout << "check_bethe_trade_blocs passed.\n";
  return 0;
}
