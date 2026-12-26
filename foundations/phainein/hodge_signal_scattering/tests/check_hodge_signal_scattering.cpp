#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/hodge_signal_scattering.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace phainein::hodge_signal_scattering;

  const auto rep = audit_canonical_hodge_scattering(1.0, 0.80, 0.65, 1.50);
  require(rep.hodge_certified, "Hodge scattering certified");
  require(rep.betti_1 == 1, "central ring beta_1 = 1");
  require(rep.boundary_sq_err < 1e-14, "B1 B2 = 0 exact");
  require(rep.parseval_err < 1e-12, "Parseval exact");
  require(rep.max_orthogonality_err < 1e-12, "3-way orthogonality exact");
  require(rep.grad_energy > 1.0 && rep.curl_energy > 1.0 && rep.harm_energy > 0.3, "all 3 subspaces active");
  require(rep.harmonic_filter_invariance_err < 1e-12, "heat filter preserves harmonic exactly");
  require(rep.filtered_nonharm_attenuation < 0.25, "heat filter strongly damps non-harmonic noise");

  std::cout << "check_hodge_signal_scattering passed: parseval_err=" << rep.parseval_err
            << " ortho_err=" << rep.max_orthogonality_err
            << " harm_inv_err=" << rep.harmonic_filter_invariance_err << "\n";
  return 0;
}
