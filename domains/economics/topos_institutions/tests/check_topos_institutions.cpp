#include <economics/topos_institutions/regulatory_topos_coalgebra.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace economics::topos_institutions;

int main() {
  const auto rt = audit_regulatory_topos(5u);
  assert(rt.num_open_jurisdictions == 7);
  assert(rt.residuation_violations == 0);
  assert(rt.excluded_middle_fails);
  assert(rt.cross_border_mask == 7u);
  assert(rt.neg_cross_border == 0u);
  assert(rt.double_neg_cross_border == 15u);
  assert(rt.double_negation_modality_valid);
  assert(rt.double_negation_restores_boolean);
  assert(rt.boolean_sheaf_size == 4);
  assert(rt.treaty_localization_valid);
  assert(rt.treaty_restores_boolean);
  assert(rt.treaty_harmonized_mask == 15u);

  const auto ib = audit_institutional_bisimulation(0.20, 0.85);
  assert(ib.harmonized_classes == 3);
  assert(std::abs(ib.compression_ratio - 2.0) < 1e-12);
  assert(ib.harmonized_lump_residual < 1e-14);
  assert(ib.harmonized_kernel_exact);
  assert(ib.drifted_classes == 4);
  assert(ib.drift_kernel_exact);
  // Exact Kantorovich first-order sensitivity: 0.85 * 0.20 * 1.0 = 0.17 (with fixed point >= 0.17)
  assert(ib.drift_behavioral_distance > 0.16 && ib.drift_behavioral_distance < 0.25);

  return 0;
}
