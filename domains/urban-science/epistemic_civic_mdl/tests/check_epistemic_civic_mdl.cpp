#include <urban/epistemic_civic_mdl/civic_sheaf_mdl.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace urban::epistemic_civic_mdl;

int main() {
  const auto res = audit_civic_epistemic_mdl(0.25, 0.15, 0.08);
  assert(res.deliberation_agreement_holds);
  assert(res.common_prior_agreement_err < 1e-14);
  assert(res.aligned_coalition_H0 == 1 && res.polarized_cycle_H0 == 0);
  assert(std::abs(res.polarized_frustration_energy - 1.0) < 1e-12);
  assert(res.morphology_complexity_ordered);
  assert(res.grid_lz_phrases == 2);
  assert(res.kt_minimax_holds);
  assert(res.mdl_recovers_order && res.mdl_selected_order == 2);
  return 0;
}
