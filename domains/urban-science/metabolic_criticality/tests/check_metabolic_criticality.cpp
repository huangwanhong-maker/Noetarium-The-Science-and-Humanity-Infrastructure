#include <calx/verification/check.hpp>
#include <urban/metabolic_criticality/water_multiplex.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace urban::metabolic_criticality;
  calx::verification::Suite s;

  // 1. SOC urban stormwater cascade: sponge-city retention strictly reduces overflow & upholds WHO 50 L/cap/day floor!
  const std::vector<double> storm(20, 3.0);
  const auto gray_only = simulate_urban_water_soc(4, 4.0, 0.0, storm, 70.0, 52.0);
  const auto sponge_city = simulate_urban_water_soc(4, 4.0, 4.5, storm, 70.0, 52.0);
  s.require("sponge_reduces_overflow_strictly", sponge_city.total_overflow_volume < gray_only.total_overflow_volume);
  s.require("who_50_lpd_floor_upheld", sponge_city.who_survival_floor_upheld && gray_only.who_survival_floor_upheld);

  // 2. Climate-Urban-Nature 3-layer multiplex transitions from decoupled to fused systemic cooling resilience!
  const auto cun = audit_climate_urban_nature_multiplex(1.0, 1.0);
  s.require("cun_multiplex_starts_decoupled_ends_fused",
            cun.multiplex.is_decoupled_regime.front() && !cun.multiplex.is_decoupled_regime.back());
  s.require("cun_resilience_gain_gt_4x", cun.resilience_gain_ratio > 4.0);

  // 3. Cyclic urban spacetime scaffold: balanced 3-slot 24h civic sharing achieves H = log2(3) & zero displacement!
  const auto sc = audit_cyclic_urban_scaffold({7.5, 7.5, 7.5}, 0.5);
  s.require("scaffold_zero_displacement_feasible", sc.zero_displacement_feasible);
  s.check("scaffold_max_temporal_entropy", std::fabs(sc.normalized_utilization - 1.0), 1e-12);
  s.require("scaffold_architectural_entrenchment", sc.entrenchment.upstream_strictly_more_entrenched);

  return s.done();
}
