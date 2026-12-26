#pragma once

#include <ploke/cotranscriptional_dual_field.hpp>

namespace urban::cotranscriptional_code_zoning {

struct CotranscriptionalZoningReport {
  ploke::cotranscriptional_dual_field::DualFieldAudit dual_field{};
  bool dual_zoning_certified = false;
};

inline CotranscriptionalZoningReport audit_cotranscriptional_zoning(double slippage_s0 = 2.0,
                                                                    double rescue_alpha = 4.0,
                                                                    double forward_bias = 3.0) {
  CotranscriptionalZoningReport rep{};
  rep.dual_field = ploke::cotranscriptional_dual_field::audit_cotranscriptional_dual_field(
      slippage_s0, rescue_alpha, forward_bias);
  rep.dual_zoning_certified =
      (rep.dual_field.sign_reversal_certified &&
       rep.dual_field.hodge_parseval_err < 1e-12 &&
       rep.dual_field.tur_product >= 2.0 &&
       rep.dual_field.braid_commutator_frobenius_sq > 0.0 &&
       rep.dual_field.soft_clip_erasure_bits > 0.0);
  return rep;
}

}  // namespace urban::cotranscriptional_code_zoning
