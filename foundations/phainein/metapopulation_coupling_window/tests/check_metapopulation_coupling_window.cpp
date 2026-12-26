#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/metapopulation_coupling_window.hpp>

int main() {
  const auto rep = phainein::metapopulation_coupling_window::audit_metapopulation_window(0.40, 0.30, 1.60, 1.20, 0.90, 0.25);
  assert(std::abs(rep.d_min - 0.15) < 1e-14);
  assert(std::abs(rep.d_max - 0.80) < 1e-14);
  assert(rep.inside_coupling_window);
  assert(std::abs(rep.persistence_score - (1.0 - 0.15 / 0.40)) < 1e-14);
  assert(std::abs(rep.niche_diversity_score - 0.50) < 1e-14);
  assert(std::abs(rep.joint_generativity_score - 0.3125) < 1e-14);
  assert(std::abs(rep.optimal_d_midpoint - std::sqrt(0.12)) < 1e-14);
  assert(std::abs(rep.damkohler_lock - 3.0) < 1e-14);
  assert(std::abs(rep.catalytic_snr - 3.6) < 1e-14);
  assert(rep.all_kinetic_criteria_met);
  return 0;
}
