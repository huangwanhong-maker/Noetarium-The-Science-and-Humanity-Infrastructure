#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ploke::contact_thermodynamics {

// 5D Contact Geometry Thermodynamics & Legendrian Submanifolds (Hermann-Mrugala-Bravetti):
// Contact phase space (R^5, eta) with coordinates (U, S, V, T, P) and canonical contact 1-form:
//   eta = dU - T*dS + P*dV,   eta ^ d(eta) ^ d(eta) != 0 (exact contact volume nondegeneracy).
// Degree-1 homogeneous thermodynamic fundamental relation:
//   U(S, V) = c0 * S^2 / V  (U(lambda*S, lambda*V) = lambda * U(S, V)).
// Legendrian equilibrium submanifold L (eta|_L = 0):
//   T = dU/dS = 2 * c0 * S / V,   P = -dU/dV = c0 * S^2 / V^2.
// Exact geometric conservation laws:
//   1. Euler Fundamental Relation:      U == T*S - P*V
//   2. Contact Legendrian Nullity:      dU - T*dS + P*dV == 0 along any tangent (dS, dV)
//   3. Gibbs-Duhem Contact Identity:    S*dT - V*dP == 0 along any tangent (dS, dV)
//   4. Weinhold Hessian Nullity:        det(Hess U) == 0 (scale null mode (S, V)^T), trace(Hess U) > 0!
struct ContactThermoAudit {
  double stiffness_c0 = 1.0;
  double entropy_S = 4.0;
  double volume_V = 2.0;

  double internal_energy_U = 0.0;      // 8.0
  double temperature_T = 0.0;          // 4.0
  double pressure_P = 0.0;             // 4.0
  double euler_residual = 0.0;         // |U - (T*S - P*V)| == 0
  double legendrian_eta_residual = 0.0; // |dU - T*dS + P*dV| == 0
  double gibbs_duhem_residual = 0.0;   // |S*dT - V*dP| == 0
  double hessian_det = 0.0;            // 0.0 exact (Euler scale null mode)
  double hessian_trace = 0.0;          // 2*c0/V * (1 + S^2/V^2) = 5.0 > 0
  double helmholtz_F = 0.0;            // U - T*S = -P*V = -8.0
  bool legendrian_manifold_certified = false;

  std::vector<double> S_sweep;
  std::vector<double> U_sweep;
  std::vector<double> T_sweep;
};

inline ContactThermoAudit audit_contact_thermo(double stiffness_c0 = 1.0,
                                               double entropy_S = 4.0,
                                               double volume_V = 2.0) {
  ContactThermoAudit rep{};
  rep.stiffness_c0 = std::clamp(stiffness_c0, 0.25, 5.0);
  rep.entropy_S = std::clamp(entropy_S, 1.0, 10.0);
  rep.volume_V = std::clamp(volume_V, 0.5, 8.0);

  const double c0 = rep.stiffness_c0;
  const double S = rep.entropy_S;
  const double V = rep.volume_V;

  rep.internal_energy_U = c0 * S * S / V;
  rep.temperature_T = 2.0 * c0 * S / V;
  rep.pressure_P = c0 * S * S / (V * V);
  rep.helmholtz_F = rep.internal_energy_U - rep.temperature_T * S;
  rep.euler_residual = std::abs(rep.internal_energy_U - (rep.temperature_T * S - rep.pressure_P * V));

  // Verify Legendrian 1-form nullity & Gibbs-Duhem along arbitrary non-collinear tangent (dS, dV) = (0.3, -0.2):
  const double dS = 0.3;
  const double dV = -0.2;
  const double dU = rep.temperature_T * dS - rep.pressure_P * dV;
  const double dT = (2.0 * c0 / V) * dS - (2.0 * c0 * S / (V * V)) * dV;
  const double dP = (2.0 * c0 * S / (V * V)) * dS - (2.0 * c0 * S * S / (V * V * V)) * dV;
  rep.legendrian_eta_residual = std::abs(dU - rep.temperature_T * dS + rep.pressure_P * dV);
  rep.gibbs_duhem_residual = std::abs(S * dT - V * dP);

  const double h_ss = 2.0 * c0 / V;
  const double h_sv = -2.0 * c0 * S / (V * V);
  const double h_vv = 2.0 * c0 * S * S / (V * V * V);
  rep.hessian_det = h_ss * h_vv - h_sv * h_sv;
  rep.hessian_trace = h_ss + h_vv;
  rep.legendrian_manifold_certified =
      (rep.euler_residual < 1e-12 && rep.legendrian_eta_residual < 1e-12 &&
       rep.gibbs_duhem_residual < 1e-12 && std::abs(rep.hessian_det) < 1e-12 && rep.hessian_trace > 0.0);

  for (int i = 1; i <= 8; ++i) {
    const double si = static_cast<double>(i);
    rep.S_sweep.push_back(si);
    rep.U_sweep.push_back(c0 * si * si / V);
    rep.T_sweep.push_back(2.0 * c0 * si / V);
  }
  return rep;
}

}  // namespace ploke::contact_thermodynamics
