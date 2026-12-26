#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/cellular_automata_conservation.hpp>

int main() {
  using namespace ploke::cellular_automata_conservation;
  // Critical peak: L=60, N=15, v_max=3 => rho = 1/4 == rho_c, J = 3/4 == J_max!
  const auto r = analyze_traffic_ca({});
  assert(r.certified);
  assert(std::abs(r.density_rho - 0.25) < 1e-12);
  assert(std::abs(r.critical_rho_c - 0.25) < 1e-12);
  assert(std::abs(r.max_capacity_J - 0.75) < 1e-12);
  assert(std::abs(r.analytic_flux_J - 0.75) < 1e-12);
  assert(r.flux_diagram_err < 1e-12);
  assert(r.mass_conservation_err == 0);
  assert(r.collision_free);
  assert(!r.jammed_phase);

  // Jammed phase: L=60, N=36, v_max=3 => rho = 0.6 > 0.25, J = 1 - 0.6 = 0.4, wave_speed = -1
  const auto jam = analyze_traffic_ca({60, 36, 3});
  assert(jam.certified);
  assert(std::abs(jam.analytic_flux_J - 0.4) < 1e-12);
  assert(jam.flux_diagram_err < 1e-12);
  assert(jam.jammed_phase);
  assert(std::abs(jam.wave_speed - (-1.0)) < 1e-12);

  // Wolfram Rule 184 particle-hole symmetry: v_max=1, N=18 (rho=0.3) vs N=42 (rho=0.7) -> J=0.3 identically!
  const auto r184_a = analyze_traffic_ca({60, 18, 1});
  const auto r184_b = analyze_traffic_ca({60, 42, 1});
  assert(r184_a.certified && r184_b.certified);
  assert(std::abs(r184_a.simulated_flux_J - r184_b.simulated_flux_J) < 1e-12);
  assert(std::abs(r184_a.simulated_flux_J - 0.3) < 1e-12);
  return 0;
}
