// Cellular biomechanics: Worm-Like Chain (Marko-Siggia 1995) semiflexible polymer elasticity,
// Euler buckling of cytoskeletal filaments (F-actin, microtubules), and Brownian ratchet /
// two-state molecular motor load-velocity thermodynamics (Peskin-Odell-Oster 1993; Fisher-Kolomeisky).
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact continuum/thermodynamic identities): WLC small-extension Hooke stiffness
//     k_eff = 3 k_B T / (2 L L_p), Euler buckling critical force F_crit = pi^2 k_B T L_p / L^2,
//     exact motor stall force F_stall = (k_B T / delta) ln(k_+ / k_-), zero velocity at stall,
//     and thermodynamic ATP efficiency bound eta = F * delta / dG_ATP <= 1.
//   - Grade B (canonical biophysics interpolations): Marko-Siggia (1995) WLC force-extension law
//     (exact in both small- and large-force limits, < 7% max deviation in crossover) and kinesin-1
//     parameter benchmarks (delta = 8 nm, F_stall ~ 6-8 pN).

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace cell_biology::mechanics {

inline constexpr double kBoltzmann = 1.380649e-23;  // J K^-1 (exact SI 2019)
inline constexpr double kPi        = 3.14159265358979323846;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("cell_biology::mechanics: ") + what);
}
}  // namespace detail

inline double thermal_energy_J(double temp_K = 310.15) {
  detail::require(temp_K > 0.0, "positive temperature required");
  return kBoltzmann * temp_K;
}

// ============================================================================================
// 1. Semiflexible Polymer Mechanics (Marko-Siggia WLC & Cytoskeletal Euler Buckling)
// ============================================================================================

// Marko-Siggia (1995) Worm-Like Chain force [N] for relative extension r = x / L in [0, 1):
//   F(r) = (k_B T / L_p) * [ 1 / (4 * (1 - r)^2) - 1/4 + r ].
inline double wlc_force_N(double rel_extension, double persistence_length_m, double temp_K = 310.15) {
  detail::require(rel_extension >= 0.0 && rel_extension < 1.0, "relative extension must lie in [0, 1)");
  detail::require(persistence_length_m > 0.0 && temp_K > 0.0, "positive persistence length and temperature");
  const double one_minus_r = 1.0 - rel_extension;
  return (thermal_energy_J(temp_K) / persistence_length_m) *
         (0.25 / (one_minus_r * one_minus_r) - 0.25 + rel_extension);
}

// Exact small-extension entropic spring constant [N/m]: dF/dx|_{x=0} = 3 k_B T / (2 L L_p).
inline double wlc_entropic_stiffness_N_m(double contour_length_m,
                                         double persistence_length_m,
                                         double temp_K = 310.15) {
  detail::require(contour_length_m > 0.0 && persistence_length_m > 0.0 && temp_K > 0.0,
                  "positive contour length, persistence length, and temperature");
  return (1.5 * thermal_energy_J(temp_K)) / (contour_length_m * persistence_length_m);
}

// Exact flexural rigidity kappa = k_B T * L_p [N m^2] and pinned-pinned Euler buckling load [N]:
//   F_crit = pi^2 * kappa / L^2 = pi^2 * k_B T * L_p / L^2.
inline double filament_buckling_force_N(double length_m,
                                        double persistence_length_m,
                                        double temp_K = 310.15) {
  detail::require(length_m > 0.0 && persistence_length_m > 0.0 && temp_K > 0.0,
                  "positive length, persistence length, and temperature");
  const double kappa = thermal_energy_J(temp_K) * persistence_length_m;
  return (kPi * kPi * kappa) / (length_m * length_m);
}

// ============================================================================================
// 2. Molecular Motor Load-Velocity Thermodynamics (Brownian Ratchet / Kinesin-Myosin)
// ============================================================================================

struct MotorParams {
  double step_size_m      = 8.0e-9;   // discrete step size delta (kinesin-1: 8 nm)
  double k_forward_s      = 100.0;    // zero-load forward stepping rate k_+ (s^-1)
  double k_backward_s     = 0.01;     // zero-load backward stepping rate k_- (s^-1)
  double load_dist_theta  = 0.5;      // load distribution factor theta in [0, 1]
  double atp_free_energy_J = 20.0 * kBoltzmann * 310.15;  // |Delta G_ATP| (~20 k_B T)
  double temp_K           = 310.15;
};

struct MotorPoint {
  double force_N             = 0.0;
  double velocity_m_s        = 0.0;
  double mechanical_power_W  = 0.0;  // F * v(F)
  double thermo_efficiency   = 0.0;  // F * delta / |Delta G_ATP| (strictly <= 1 below thermodynamic stall)
};

// Exact kinetic stall force where forward and backward stepping balance identically:
//   k_+ exp(-theta F delta / kT) = k_- exp((1 - theta) F delta / kT)  <=>  F_stall = (kT / delta) ln(k_+ / k_-).
inline double motor_stall_force_N(const MotorParams& p) {
  detail::require(p.step_size_m > 0.0 && p.k_forward_s > 0.0 && p.k_backward_s > 0.0 && p.temp_K > 0.0,
                  "positive step size, rates, and temperature");
  return (thermal_energy_J(p.temp_K) / p.step_size_m) * std::log(p.k_forward_s / p.k_backward_s);
}

// Exact upper thermodynamic stall force bounded by ATP hydrolysis free energy: F_max = |Delta G_ATP| / delta.
inline double motor_thermodynamic_stall_N(const MotorParams& p) {
  detail::require(p.step_size_m > 0.0 && p.atp_free_energy_J > 0.0, "positive step size and ATP free energy");
  return p.atp_free_energy_J / p.step_size_m;
}

inline MotorPoint evaluate_motor(double opposing_force_N, const MotorParams& p) {
  detail::require(p.step_size_m > 0.0 && p.k_forward_s > 0.0 && p.k_backward_s > 0.0 &&
                  p.load_dist_theta >= 0.0 && p.load_dist_theta <= 1.0 && p.temp_K > 0.0,
                  "valid motor parameters required");
  const double kT = thermal_energy_J(p.temp_K);
  const double beta_fd = (opposing_force_N * p.step_size_m) / kT;
  const double kf = p.k_forward_s * std::exp(-p.load_dist_theta * beta_fd);
  const double kb = p.k_backward_s * std::exp((1.0 - p.load_dist_theta) * beta_fd);
  const double v = p.step_size_m * (kf - kb);
  const double power = opposing_force_N * v;
  const double eff = (p.atp_free_energy_J > 0.0) ? (opposing_force_N * p.step_size_m / p.atp_free_energy_J) : 0.0;
  return {opposing_force_N, v, power, eff};
}

// Finds opposing load F* in [0, F_stall] maximizing mechanical output power P(F) = F * v(F) via golden-section search.
inline MotorPoint motor_peak_power(const MotorParams& p) {
  const double f_stall = motor_stall_force_N(p);
  if (f_stall <= 0.0) return evaluate_motor(0.0, p);
  double lo = 0.0, hi = f_stall;
  const double gr = (std::sqrt(5.0) - 1.0) * 0.5;
  for (int i = 0; i < 60; ++i) {
    const double m1 = hi - gr * (hi - lo);
    const double m2 = lo + gr * (hi - lo);
    if (evaluate_motor(m1, p).mechanical_power_W < evaluate_motor(m2, p).mechanical_power_W) {
      lo = m1;
    } else {
      hi = m2;
    }
  }
  return evaluate_motor(0.5 * (lo + hi), p);
}

}  // namespace cell_biology::mechanics
