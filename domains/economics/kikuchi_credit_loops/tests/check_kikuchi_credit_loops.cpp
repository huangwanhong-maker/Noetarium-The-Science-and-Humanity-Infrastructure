#include <cstdlib>
#include <iostream>

#include "economics/kikuchi_credit_loops.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = economics::kikuchi_credit_loops::audit_credit_loop_contagion();
  require(rep.credit_loops_certified, "credit loops certified");
  require(rep.banking_tree.bethe_error < 1e-12, "tree exact");
  require(rep.ferro_clearing_cycle.loop_series_error < 1e-13, "ferro CC exact");
  require(rep.frustrated_clearing_cycle.loop_series_error < 1e-13, "frustrated CC exact");
  std::cout << "check_kikuchi_credit_loops passed.\n";
  return 0;
}

