#include <cstdlib>
#include <iostream>

#include "urban/hodge_traffic_scattering.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = urban::hodge_traffic_scattering::audit_urban_traffic_hodge();
  require(rep.traffic_hodge_certified, "urban traffic hodge certified");
  require(rep.street_hodge.parseval_err < 1e-12, "parseval exact");
  require(rep.street_hodge.harmonic_filter_invariance_err < 1e-12, "harmonic preserved");
  std::cout << "check_hodge_traffic_scattering passed.\n";
  return 0;
}
