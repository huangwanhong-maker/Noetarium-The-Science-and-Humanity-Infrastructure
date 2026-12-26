#include <calx/verification/check.hpp>
#include <urban/renormalization/urban_rg_fluid.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace urban::renormalization;
  calx::verification::Suite s;

  // 1. Urban LRG on a 2-district (6-holding) modular street network + exact Theil mixing conservation.
  const std::vector<std::vector<double>> adj = {
      {0, 4, 4, 0.2, 0, 0},
      {4, 0, 4, 0, 0, 0},
      {4, 4, 0, 0, 0, 0},
      {0.2, 0, 0, 0, 4, 4},
      {0, 0, 0, 4, 0, 4},
      {0, 0, 0, 4, 4, 0},
  };
  const std::vector<std::vector<double>> uses = {
      {40, 10, 5},
      {35, 12, 8},
      {38, 11, 6},
      {6, 15, 39},
      {8, 18, 34},
      {5, 14, 41},
  };
  const auto urg = analyze_urban_lrg(adj, uses, 2);
  s.check("multiscale_theil_exact_conservation", urg.mixing.conservation_residual, 1e-13);
  s.require("lrg_captures_between_district_segregation", urg.mixing.mesoscale_share > 0.85);
  s.require("lrg_positive_specific_heat_peak", urg.lrg.max_specific_heat > 0.1);

  // 2. Conservative viscous LWR urban fluid solver: exact mass conservation & polycentricity detection.
  std::vector<double> rho0(24, 0.2);
  rho0[4] = 0.85;
  rho0[5] = 0.80;
  rho0[16] = 0.82;
  rho0[17] = 0.78;
  const auto fl = solve_urban_lwr_fluid(rho0, 1.0, 1.0, 0.04, 1.0, 0.1, 40);
  s.check("lwr_exact_mass_conservation", fl.mass_conservation_error, 1e-12);
  s.require("lwr_retains_polycentric_peaks", fl.local_centers_count >= 2);

  // 3. Exact McKean discrete street front pinning threshold d_crit(0.25) == 0.75:
  //    d = 0.40 < 0.75 -> pinned (velocity 0); d = 1.50 > 0.75 -> propagates across street!
  s.check("mckean_exact_dcrit_025", std::fabs(mckean_critical_coupling(0.25) - 0.75), 1e-13);
  const auto pinned = simulate_mckean_pinning(24, 0.40, 0.25, 6, 0.02, 500);
  const auto prop = simulate_mckean_pinning(24, 1.50, 0.25, 6, 0.02, 500);
  s.require("mckean_subcritical_pinned", pinned.theoretically_pinned && pinned.numerically_pinned);
  s.require("mckean_supercritical_propagates", !prop.theoretically_pinned && !prop.numerically_pinned &&
                                                   prop.final_active_holdings >= pinned.initial_active_holdings + 5);

  return s.done();
}
