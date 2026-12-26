#include <calx/verification/check.hpp>
#include <urban/spin_foam/street_spinfoam.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace urban::spin_foam;
  calx::verification::Suite s;

  // 1. Driven triangular urban plaza (3 junctions, 3 footpaths, 1 central plaza block).
  StreetSpinFoam plaza;
  plaza.junctions = {"NorthGate", "MarketCorner", "StationPlaza"};
  plaza.segments = {
      {0, 1, 120.0, 40.0, 0.6, 0.4, 1.0},
      {1, 2, 120.0, 40.0, 0.5, 0.6, 1.0},
      {2, 0, 120.0, 40.0, 0.7, 0.5, 1.0},
  };
  plaza.blocks = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};

  const auto regge = analyze_regge_curvature(plaza);
  s.check("gauss_bonnet_exact", regge.gauss_bonnet_error, 1e-12);
  s.require("filled_plaza_euler_1", regge.euler_characteristic == 1 && regge.betti1 == 0);
  s.check("dirac_squaring_exact", regge.dirac_squaring_error, 1e-12);

  // Purely circulating flow (n+ = 120, n- = 40 around all 3 edges -> divergence 0!):
  // gradient flow share must be 0, curl share 1, and topological power == total power!
  const auto circ = audit_street_circulation(plaza);
  s.check("pure_circulation_zero_gradient_share", circ.gradient_flow_share, 1e-12);
  s.check("pure_circulation_unit_curl_share", std::fabs(circ.curl_flow_share - 1.0), 1e-12);
  s.check("hodge_power_orthogonality", circ.hodge_orthogonality_err, 1e-12);
  s.check("potential_power_zero_on_cycle", std::fabs(circ.potential_power), 1e-12);
  s.require("topological_power_positive", circ.topological_power > 100.0);
  s.check("schnakenberg_exact_sigma",
          std::fabs(circ.schnakenberg_sigma - 3.0 * 80.0 * std::log(3.0)), 1e-10);
  s.require("tur_lower_bound_le_sigma", circ.tur_sigma_lower_bound <= circ.schnakenberg_sigma + 1e-9);
  s.check("spin_foam_so2_gauge_invariance", circ.gauge_invariance_error, 1e-12);

  // 2. Cellular sheaf of urban observers: compatible vs frustrated group weighting.
  const auto obs_ok = audit_urban_observer_sheaf(
      3, {{0, 1}, {1, 2}, {2, 0}}, {{1.0, 1.0}, {1.0, 1.0}, {1.0, 1.0}}, {2.0, 5.0, 8.0});
  s.require("urban_sheaf_consensus_exists", obs_ok.unified_dominance_exists && obs_ok.dim_h0_shared_dominance == 1);
  s.check("urban_sheaf_diffuses_to_zero", obs_ok.post_diffusion_disagreement, 1e-8);

  const auto obs_frust = audit_urban_observer_sheaf(
      3, {{0, 1}, {1, 2}, {2, 0}}, {{1.0, 1.0}, {1.0, 1.0}, {1.0, -1.0}}, {2.0, 5.0, 8.0});
  s.require("urban_sheaf_frustrated_no_consensus", !obs_frust.unified_dominance_exists);

  return s.done();
}
