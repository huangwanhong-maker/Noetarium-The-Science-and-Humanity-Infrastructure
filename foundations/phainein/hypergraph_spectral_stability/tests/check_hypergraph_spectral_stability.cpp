#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/hypergraph_spectral_stability.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace phainein::hypergraph_spectral_stability;
  const auto bop = audit_bop_spectral_stability(0.75);
  require(bop.spectral_stability_certified, "bop spectral stability certified");
  require(std::abs(bop.spectral_radius - 0.75) < 1e-12, "rho == 0.75");
  require(std::abs(bop.stability_margin - 0.25) < 1e-12, "margin == 0.25");
  require(std::abs(bop.neumann_amplification - 4.0) < 1e-11, "siri == 4.0");
  require(bop.neumann_series_err < 1e-13, "neumann inverse exact");

  const auto hg = audit_hypergraph_laplacian(0.40);
  require(hg.hypergraph_certified, "hypergraph laplacian certified");
  require(std::abs(hg.lambda_0) < 1e-13, "lambda_0 == 0");
  require(hg.fiedler_lambda2 > 0.04, "fiedler > 0");
  require(hg.cheeger_inequality_holds, "cheeger inequality holds");

  std::cout << "check_hypergraph_spectral_stability passed: siri=" << bop.neumann_amplification
            << " lam2=" << hg.fiedler_lambda2 << " h=" << hg.cheeger_conductance << "\n";
  return 0;
}
