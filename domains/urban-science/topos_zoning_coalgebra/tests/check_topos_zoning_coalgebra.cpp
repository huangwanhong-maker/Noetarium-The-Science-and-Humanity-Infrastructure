#include <urban/topos_zoning_coalgebra/zoning_topos_street_coalgebra.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace urban::topos_zoning_coalgebra;

int main() {
  const auto zt = audit_urban_zoning_topos(5u);
  assert(zt.num_open_overlays == 7);
  assert(zt.residuation_violations == 0);
  assert(zt.triple_neg_violations == 0);
  assert(zt.glivenko_violations == 0);
  assert(zt.boundary_breaks_boolean_zoning);
  assert(zt.sheafification_restores_boolean);
  assert(zt.boolean_zoning_states == 4);
  assert(zt.district_localization_valid);

  const auto sg = audit_street_grammar_coalgebra(0.15, 1.0);
  assert(sg.canonical_archetypes == 3);
  assert(std::abs(sg.bisimulation_compression - 2.0) < 1e-12);
  assert(sg.lumpability_residual < 1e-14);
  assert(sg.metric_matches_bisimulation);
  assert(sg.pedestrian_perturbation_dist > 0.12 && sg.pedestrian_perturbation_dist < 0.25);
  assert(sg.hankel_effective_rank == 4);
  assert(std::abs(sg.rp10_inf_to_fin_compression - 5.0) < 1e-12);

  return 0;
}
