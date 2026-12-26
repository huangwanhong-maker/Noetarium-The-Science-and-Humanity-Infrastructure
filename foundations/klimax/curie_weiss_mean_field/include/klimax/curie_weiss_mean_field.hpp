#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::curie_weiss_mean_field {

// Curie-Weiss Mean-Field Ising Herding & Pitchfork Spontaneous Symmetry Breaking:
// Self-consistency equation: m = tanh(beta * J * m) with dimensionless coupling K = beta * J.
// Landau-Curie-Weiss free energy per agent:
//   f(m) = -(1/2) * J * m^2 + (1/beta) * [((1+m)/2)*ln((1+m)/2) + ((1-m)/2)*ln((1-m)/2)]
// - Critical threshold: K_c = beta * J == 1.
// - Subcritical / Paramagnetic (K <= 1): unique symmetric equilibrium m* = 0,
//   exact Curie-Weiss susceptibility chi = beta / (1 - K) (diverges as (1 - K)^(-1)!).
// - Supercritical / Ferromagnetic Herding (K > 1): spontaneous symmetry breaking to +/- m* > 0,
//   strict free-energy drop f(m*) < f(0) = -(1/beta)*ln(2), susceptibility chi = beta*(1-m*^2)/(1 - K*(1-m*^2)) > 0!
struct CurieWeissAudit {
  double beta = 1.5;
  double coupling_J = 1.0;

  double coupling_K = 0.0;             // beta * J = 1.5
  double magnetization_m = 0.0;        // Positive herding branch m* > 0 when K > 1
  double self_consistency_err = 0.0;   // |m* - tanh(K*m*)| < 1e-14
  double free_energy_at_m = 0.0;
  double free_energy_at_0 = 0.0;       // -ln(2)/beta
  double free_energy_gain = 0.0;       // f(0) - f(m*) > 0 when K > 1
  double susceptibility_chi = 0.0;
  bool symmetry_broken = false;
  bool curie_weiss_certified = false;

  std::vector<double> K_sweep;
  std::vector<double> m_sweep;
};

inline double free_energy(double m, double beta, double J) noexcept {
  const double p = std::clamp(0.5 * (1.0 + m), 1e-15, 1.0 - 1e-15);
  const double q = 1.0 - p;
  return -0.5 * J * m * m + (p * std::log(p) + q * std::log(q)) / beta;
}

inline double solve_magnetization(double K) noexcept {
  if (K <= 1.0) return 0.0;
  double m = std::sqrt(std::min(0.99, 3.0 * (K - 1.0) / K));
  for (int iter = 0; iter < 50; ++iter) {
    const double t = std::tanh(K * m);
    const double g = m - t;
    const double gp = 1.0 - K * (1.0 - t * t);
    m -= g / gp;
    m = std::clamp(m, 1e-12, 1.0 - 1e-14);
  }
  return m;
}

inline CurieWeissAudit audit_curie_weiss(double beta = 1.5, double coupling_J = 1.0) {
  CurieWeissAudit rep{};
  rep.beta = std::clamp(beta, 0.25, 4.0);
  rep.coupling_J = std::clamp(coupling_J, 0.25, 4.0);
  const double K = rep.beta * rep.coupling_J;
  rep.coupling_K = K;

  rep.magnetization_m = solve_magnetization(K);
  rep.self_consistency_err = std::abs(rep.magnetization_m - std::tanh(K * rep.magnetization_m));
  rep.free_energy_at_0 = -std::log(2.0) / rep.beta;
  rep.free_energy_at_m = free_energy(rep.magnetization_m, rep.beta, rep.coupling_J);
  rep.free_energy_gain = rep.free_energy_at_0 - rep.free_energy_at_m;

  const double om2 = 1.0 - rep.magnetization_m * rep.magnetization_m;
  const double denom = 1.0 - K * om2;
  rep.susceptibility_chi = (std::abs(denom) > 1e-12) ? (rep.beta * om2 / denom) : 1e6;
  rep.symmetry_broken = (K > 1.0 + 1e-12 && rep.magnetization_m > 0.0);
  rep.curie_weiss_certified =
      (rep.self_consistency_err < 1e-13 &&
       (K <= 1.0 ? (rep.magnetization_m == 0.0) : (rep.free_energy_gain > 0.0 && rep.susceptibility_chi > 0.0)));

  for (int i = 1; i <= 12; ++i) {
    const double Ki = 0.2 * static_cast<double>(i);  // 0.2 .. 2.4
    rep.K_sweep.push_back(Ki);
    rep.m_sweep.push_back(solve_magnetization(Ki));
  }
  return rep;
}

}  // namespace klimax::curie_weiss_mean_field
