#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ploke::spectral_sis_epidemic_control {

// Wang-Chakrabarti-Wang-Faloutsos Spectral SIS Epidemic Threshold & NIMFA Hub Fragility:
// Compares Star Hub K_{1,m} (spectral radius lambda_max = sqrt(m), threshold tau_c = 1/sqrt(m))
// against 2-Regular Ring Mesh C_{m+1} (lambda_max = 2, threshold tau_c = 1/2) at infection ratio tau = beta/delta.
// Exact closed-form NIMFA Endemic Equilibrium on Star Hub K_{1,m} for tau > 1/sqrt(m):
//   x_hub*   = (tau^2 * m - 1) / (tau * (tau * m + 1))
//   x_spoke* = (tau^2 * m - 1) / (m * tau * (tau + 1))
//   satisfying EXACT fixed-point equations x0/(1-x0) == tau*m*x1 and x1/(1-x1) == tau*x0!
// On 2-Regular Ring Mesh: x_ring* = max(0, 1 - 1 / (2*tau)).
// Canonical Hub Fragility Paradox at m = 9, tau = 1/2:
//   - Star Hub: tau_c = 1/3 < 1/2 => sustained endemic state x_hub* = 5/11, x_spoke* = 5/27!
//   - Ring Mesh: tau_c = 1/2 == tau => completely disease-free x_ring* = 0.0!
struct SpectralSisAudit {
  int hub_spokes_m = 9;
  double infection_tau = 0.50;

  double star_lambda_max = 0.0;        // sqrt(m) = 3.0
  double star_threshold_tc = 0.0;      // 1/sqrt(m) = 1/3
  double ring_threshold_tc = 0.5;      // 1/2
  double fragility_ratio = 0.0;        // sqrt(m)/2 = 1.5
  double star_hub_endemic = 0.0;       // 5/11
  double star_spoke_endemic = 0.0;     // 5/27
  double ring_endemic = 0.0;           // 0.0 at tau = 0.5
  double nimfa_fixed_point_err = 0.0;  // Exact 0.0
  bool hub_fragility_paradox = false;
  bool sis_threshold_certified = false;

  std::vector<double> tau_sweep;
  std::vector<double> star_hub_sweep;
  std::vector<double> ring_sweep;
};

inline SpectralSisAudit audit_spectral_sis(int hub_spokes_m = 9, double infection_tau = 0.50) {
  SpectralSisAudit rep{};
  rep.hub_spokes_m = std::clamp(hub_spokes_m, 4, 25);
  rep.infection_tau = std::clamp(infection_tau, 0.10, 1.50);
  const double m = static_cast<double>(rep.hub_spokes_m);
  const double tau = rep.infection_tau;

  rep.star_lambda_max = std::sqrt(m);
  rep.star_threshold_tc = 1.0 / rep.star_lambda_max;
  rep.ring_threshold_tc = 0.5;
  rep.fragility_ratio = rep.ring_threshold_tc / rep.star_threshold_tc;

  if (tau * tau * m > 1.0) {
    const double num = tau * tau * m - 1.0;
    rep.star_hub_endemic = num / (tau * (tau * m + 1.0));
    rep.star_spoke_endemic = num / (m * tau * (tau + 1.0));
  }
  rep.ring_endemic = (tau > 0.5) ? (1.0 - 1.0 / (2.0 * tau)) : 0.0;

  // Verify exact NIMFA steady-state equations:
  const double x0 = rep.star_hub_endemic;
  const double x1 = rep.star_spoke_endemic;
  const double eq0 = std::abs(tau * m * x1 * (1.0 - x0) - x0);
  const double eq1 = std::abs(tau * x0 * (1.0 - x1) - x1);
  rep.nimfa_fixed_point_err = std::max(eq0, eq1);
  rep.hub_fragility_paradox = (rep.star_hub_endemic > 1e-12 && rep.ring_endemic <= 1e-12);
  rep.sis_threshold_certified = (rep.nimfa_fixed_point_err < 1e-13 && rep.star_threshold_tc <= rep.ring_threshold_tc);

  for (int i = 1; i <= 12; ++i) {
    const double ti = 0.1 * static_cast<double>(i);  // 0.1 .. 1.2
    rep.tau_sweep.push_back(ti);
    const double xh = (ti * ti * m > 1.0) ? ((ti * ti * m - 1.0) / (ti * (ti * m + 1.0))) : 0.0;
    const double xr = (ti > 0.5) ? (1.0 - 1.0 / (2.0 * ti)) : 0.0;
    rep.star_hub_sweep.push_back(xh);
    rep.ring_sweep.push_back(xr);
  }
  return rep;
}

}  // namespace ploke::spectral_sis_epidemic_control
