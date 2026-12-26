#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/four_formalism_market_tomography/four_formalism_market_tomography.hpp"

int main() {
  using namespace economics::four_formalism_market_tomography;

  const auto aud = audit_four_formalism_market_tomography(0.75, 1.65, 1.75, 8, 5);
  assert(aud.all_four_formalisms_exact);
  assert(aud.orderbook_mobius.max_recovery_err < 1e-13);
  assert(aud.fx_quadrature_holonomy.holonomy_err < 1e-13);
  assert(aud.clearing_spectral_probe.max_entry_err < 1e-13);
  assert(aud.dual_place_lte.exact_v2_direct == 6);
  assert(aud.clearing_crt_210.exact_reconstructions == 210);
  assert(aud.clearing_fp_probe.defect_detected);

  std::cout << "[PASS] check_four_formalism_market_tomography (mob_err="
            << aud.orderbook_mobius.max_recovery_err
            << ", sp_err=" << aud.clearing_spectral_probe.max_entry_err << ")\n";
  return 0;
}
