#pragma once

// klimax::crn_deficiency_thermo — Chemical Reaction Network Theory (CRNT), Feinberg
// Deficiency-Zero Theorem (delta = n - l - s = 0), Complex-Balanced Horn-Jackson /
// Rao-Esposito Lyapunov Relative Entropy, and Deficiency-One Schlogl Autocatalytic Bistability.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace klimax::crn_deficiency_thermo {

struct DeficiencyZeroCycleReport {
  int num_complexes{3};
  int num_linkage_classes{1};
  int stoich_rank{2};
  int deficiency{0};  // n - l - s = 3 - 1 - 2 = 0
  std::array<double, 3> steady_state{0.0, 0.0, 0.0};
  double steady_state_residual{0.0};
  double wegscheider_affinity{0.0};  // ln(k1+ k2+ k3+ / (k1- k2- k3-))
  double initial_lyapunov{0.0};
  double final_lyapunov{0.0};
  double max_lyapunov_increase{0.0};
  double mass_conservation_err{0.0};
  bool lyapunov_monotone_decreasing{false};
  std::vector<double> time_grid;
  std::vector<double> lyapunov_curve;
};

struct SchloglAutocatalyticReport {
  int num_complexes{4};
  int num_linkage_classes{2};
  int stoich_rank{1};
  int deficiency{1};  // n - l - s = 4 - 2 - 1 = 1
  double low_root{0.0};
  double saddle_root{0.0};
  double high_root{0.0};
  double low_seed_final_x{0.0};
  double high_seed_final_x{0.0};
  double cubic_discriminant{0.0};
  bool bistable_autocatalysis{false};
  std::vector<double> drive_b_sweep;
  std::vector<double> low_branch_x;
  std::vector<double> high_branch_x;
};

inline double horn_jackson_lyapunov(const std::array<double, 3>& c, const std::array<double, 3>& cs) {
  double val = 0.0;
  for (int i = 0; i < 3; ++i) {
    const double ci = std::max(c[i], 1e-15);
    const double csi = std::max(cs[i], 1e-15);
    val += ci * std::log(ci / csi) - ci + csi;
  }
  return val;
}

// 1. Weakly reversible deficiency-zero 3-species catalytic cycle: A <-> B <-> C <-> A.
// King-Altman / Kirchhoff exact complex-balanced steady state + Horn-Jackson Lyapunov decay.
inline DeficiencyZeroCycleReport audit_deficiency_zero_cycle(
    double k1p = 1.6, double k1m = 0.8,
    double k2p = 1.4, double k2m = 0.7,
    double k3p = 1.2, double k3m = 0.9,
    double total_mass = 3.0) {
  DeficiencyZeroCycleReport rep;
  rep.deficiency = rep.num_complexes - rep.num_linkage_classes - rep.stoich_rank;
  rep.wegscheider_affinity = std::log((k1p * k2p * k3p) / std::max(k1m * k2m * k3m, 1e-15));

  // Exact Kirchhoff spanning-tree weights for the 3-cycle
  const double wa = k2p * k3p + k1m * k3p + k1m * k2m;
  const double wb = k3p * k1p + k2m * k1p + k2m * k3m;
  const double wc = k1p * k2p + k3m * k2p + k3m * k1m;
  const double wsum = wa + wb + wc;
  rep.steady_state = {total_mass * wa / wsum, total_mass * wb / wsum, total_mass * wc / wsum};

  auto rhs = [&](const std::array<double, 3>& c) -> std::array<double, 3> {
    const double j1 = k1p * c[0] - k1m * c[1];
    const double j2 = k2p * c[1] - k2m * c[2];
    const double j3 = k3p * c[2] - k3m * c[0];
    return {j3 - j1, j1 - j2, j2 - j3};
  };

  const auto f_ss = rhs(rep.steady_state);
  rep.steady_state_residual = std::max({std::abs(f_ss[0]), std::abs(f_ss[1]), std::abs(f_ss[2])});

  // Integrate from far-from-equilibrium initial state conserving total_mass
  std::array<double, 3> c = {0.80 * total_mass, 0.15 * total_mass, 0.05 * total_mass};
  const double dt = 0.01;
  const int steps = 800;
  double prev_l = horn_jackson_lyapunov(c, rep.steady_state);
  rep.initial_lyapunov = prev_l;
  double max_inc = 0.0;
  double max_mass_err = 0.0;

  for (int s = 0; s <= steps; ++s) {
    const double cur_l = horn_jackson_lyapunov(c, rep.steady_state);
    if (s > 0) max_inc = std::max(max_inc, cur_l - prev_l);
    prev_l = cur_l;
    max_mass_err = std::max(max_mass_err, std::abs((c[0] + c[1] + c[2]) - total_mass));
    if (s % 40 == 0) {
      rep.time_grid.push_back(static_cast<double>(s) * dt);
      rep.lyapunov_curve.push_back(cur_l);
    }
    const auto k1 = rhs(c);
    std::array<double, 3> c2, c3, c4;
    for (int i = 0; i < 3; ++i) c2[i] = c[i] + 0.5 * dt * k1[i];
    const auto k2 = rhs(c2);
    for (int i = 0; i < 3; ++i) c3[i] = c[i] + 0.5 * dt * k2[i];
    const auto k3 = rhs(c3);
    for (int i = 0; i < 3; ++i) c4[i] = c[i] + dt * k3[i];
    const auto k4 = rhs(c4);
    for (int i = 0; i < 3; ++i) c[i] += (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
  }
  rep.final_lyapunov = prev_l;
  rep.max_lyapunov_increase = max_inc;
  rep.mass_conservation_err = max_mass_err;
  rep.lyapunov_monotone_decreasing = (max_inc <= 1e-12) && (rep.final_lyapunov < 1e-8);
  return rep;
}

// 2. Feinberg Deficiency-One Schlogl autocatalytic network: A + 2X <-> 3X, B <-> X.
// ODE: dx/dt = -k2 * x^3 + a_coeff * x^2 - k4 * x + b_drive.
// Canonical defaults (k2=1, a_coeff=9, k4=23, b_drive=15) factor exactly as -(x-1)(x-3)(x-5)!
inline SchloglAutocatalyticReport analyze_schlogl_autocatalysis(
    double k2 = 1.0, double a_coeff = 9.0, double k4 = 23.0, double b_drive = 15.0) {
  SchloglAutocatalyticReport rep;
  rep.deficiency = rep.num_complexes - rep.num_linkage_classes - rep.stoich_rank;

  // Cubic discriminant of P(x) = -k2 x^3 + a x^2 - k4 x + b (positive => 3 distinct real roots!)
  const double a3 = -k2, a2 = a_coeff, a1 = -k4, a0 = b_drive;
  rep.cubic_discriminant = 18.0 * a3 * a2 * a1 * a0 - 4.0 * a2 * a2 * a2 * a0
                         + a2 * a2 * a1 * a1 - 4.0 * a3 * a1 * a1 * a1 - 27.0 * a3 * a3 * a0 * a0;

  auto integrate = [&](double x0, double b_val) {
    double x = x0;
    const double dt = 0.005;
    for (int i = 0; i < 2000; ++i) {
      auto f = [&](double v) { return -k2 * v * v * v + a_coeff * v * v - k4 * v + b_val; };
      const double rk1 = f(x);
      const double rk2 = f(std::max(0.0, x + 0.5 * dt * rk1));
      const double rk3 = f(std::max(0.0, x + 0.5 * dt * rk2));
      const double rk4 = f(std::max(0.0, x + dt * rk3));
      x = std::clamp(x + (dt / 6.0) * (rk1 + 2.0 * rk2 + 2.0 * rk3 + rk4), 0.0, 20.0);
    }
    return x;
  };

  rep.low_seed_final_x = integrate(0.5, b_drive);
  rep.high_seed_final_x = integrate(6.0, b_drive);
  rep.low_root = rep.low_seed_final_x;
  rep.high_root = rep.high_seed_final_x;

  // Locate middle unstable saddle root via bisection when bistable
  if (rep.high_seed_final_x - rep.low_seed_final_x > 0.25) {
    double lo = rep.low_seed_final_x + 0.05;
    double hi = rep.high_seed_final_x - 0.05;
    for (int it = 0; it < 60; ++it) {
      const double mid = 0.5 * (lo + hi);
      const double fm = -k2 * mid * mid * mid + a_coeff * mid * mid - k4 * mid + b_drive;
      if (fm < 0.0) lo = mid;
      else hi = mid;
    }
    rep.saddle_root = 0.5 * (lo + hi);
    rep.bistable_autocatalysis = true;
  } else {
    rep.saddle_root = rep.low_seed_final_x;
    rep.bistable_autocatalysis = false;
  }

  for (int i = 0; i <= 16; ++i) {
    const double bv = 8.0 + 14.0 * static_cast<double>(i) / 16.0;
    rep.drive_b_sweep.push_back(bv);
    rep.low_branch_x.push_back(integrate(0.4, bv));
    rep.high_branch_x.push_back(integrate(6.2, bv));
  }
  return rep;
}

}  // namespace klimax::crn_deficiency_thermo
