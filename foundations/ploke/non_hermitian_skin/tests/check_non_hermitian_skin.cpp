#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "ploke/non_hermitian_skin.hpp"

int main() {
  using namespace ploke::non_hermitian_skin;

  // 1. Asymmetric Hatano-Nelson chain: exact real OBC spectrum + exponential right skin localization
  {
    const auto rep = analyze_hatano_nelson(12, 1.8, 0.6);
    assert(rep.similarity_hermitian_err < 1e-13);
    assert(rep.obc_eigen_max_residual < 1e-12);
    assert(std::abs(rep.reciprocal_hopping - std::sqrt(1.08)) < 1e-14);
    assert(rep.obc_spectral_radius < rep.pbc_spectral_radius);  // 2*sqrt(tR*tL) < tR + tL strictly!
    assert(rep.winding_number_at_origin == -1);
    assert(rep.skin_effect_active);
    assert(rep.right_half_skin_weight > 0.95);
    assert(std::abs(rep.pbc_ellipse_area - kPi * (1.8 * 1.8 - 0.6 * 0.6)) < 1e-12);
  }

  // 2. Reciprocal Hermitian chain (tR == tL): zero winding, symmetric 50/50 density, no skin effect
  {
    const auto sym = analyze_hatano_nelson(12, 1.2, 1.2);
    assert(sym.winding_number_at_origin == 0);
    assert(!sym.skin_effect_active);
    assert(std::abs(sym.right_half_skin_weight - 0.5) < 1e-12);
    assert(std::abs(sym.pbc_ellipse_area) < 1e-14);
  }

  // 3. PT-Symmetric dimer across unbroken -> EP -> broken phases
  {
    const auto unb = analyze_pt_symmetric_dimer(1.0, 0.6);
    assert(unb.pt_unbroken && !unb.at_exceptional_point);
    assert(std::abs(unb.lambda_plus.real() - 0.8) < 1e-14);
    assert(std::abs(unb.lambda_plus.imag()) < 1e-14);

    const auto ep = analyze_pt_symmetric_dimer(1.0, 1.0);
    assert(ep.at_exceptional_point && std::abs(ep.discriminant) < 1e-14);

    const auto brk = analyze_pt_symmetric_dimer(1.0, 1.25);
    assert(!brk.pt_unbroken && !brk.at_exceptional_point);
    assert(std::abs(brk.lambda_plus.imag() - 0.75) < 1e-14);
  }

  std::cout << "check_non_hermitian_skin passed all assertions.\n";
  return 0;
}
