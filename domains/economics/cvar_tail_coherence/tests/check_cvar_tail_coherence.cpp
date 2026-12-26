#include <cstdlib>
#include <iostream>

#include "economics/cvar_tail_coherence.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = economics::cvar_tail_coherence::audit_systemic_tail_coherence();
  require(rep.tail_coherence_certified, "systemic tail coherence certified");
  std::cout << "check_cvar_tail_coherence passed.\n";
  return 0;
}
