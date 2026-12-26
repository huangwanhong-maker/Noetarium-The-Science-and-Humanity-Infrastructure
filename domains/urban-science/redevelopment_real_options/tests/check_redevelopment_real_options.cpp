#include <cstdlib>
#include <iostream>

#include "urban/redevelopment_real_options.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = urban::redevelopment_real_options::audit_urban_redevelopment_options();
  require(rep.urban_real_options_certified, "urban real options certified");
  std::cout << "check_redevelopment_real_options passed.\n";
  return 0;
}
