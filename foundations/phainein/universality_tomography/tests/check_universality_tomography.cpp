#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/universality_tomography.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace phainein::universality_tomography;

  // 1. Boolean Mobius inversion on 2-simplex
  const auto mob = audit_boolean_mobius_2simplex(0.40, -0.25, 0.35, 0.55, -0.45, 0.30, 0.75);
  require(mob.exact_recovery, "mobius exact recovery");
  require(mob.max_recovery_err < 1e-13, "mobius max recovery err");

  // 2. Four-quadrature classical tomography of U(1) gauge holonomy
  const auto q4 = audit_four_quadrature_u1_holonomy(0.55, 0.65, 0.45);
  require(q4.all_quadratures_nonneg, "quadratures nonneg");
  require(q4.exact_recovery, "q4 exact recovery");
  require(q4.max_amplitude_err < 1e-13, "q4 amplitude err");
  require(q4.holonomy_err < 1e-13, "q4 holonomy err");
  require(std::abs(q4.recovered_holonomy_rad - 1.65) < 1e-12, "q4 holonomy 1.65");

  // 3. Eigenvalue-only rank-1 spectral trace-probe reconstruction of 4x4 Hermitian H = K + iA
  const auto sp = audit_rank1_spectral_probe_hermitian(1.75);
  require(sp.dim == 4, "sp dim");
  require(sp.probe_count == 16, "sp probe count");
  require(sp.exact_recovery, "sp exact recovery");
  require(sp.max_entry_err < 1e-13, "sp max entry err");
  require(sp.flux_err < 1e-13, "sp flux err");
  require(std::abs(sp.cospectral_v6_trace_diff - 2.0) < 1e-12, "sp cospectral diff");

  // Check zero-flux symmetric limit as well
  const auto sp0 = audit_rank1_spectral_probe_hermitian(0.0);
  require(sp0.exact_recovery, "sp0 exact recovery");
  require(std::abs(sp0.recovered_flux_rad) < 1e-13, "sp0 zero flux");

  std::cout << "[PASS] check_universality_tomography (mob_err=" << mob.max_recovery_err
            << ", q4_err=" << q4.holonomy_err << ", sp_err=" << sp.max_entry_err << ")\n";
  return 0;
}
