#pragma once

// klimax::three_register_norms — Wanhong Huang's "A Three-Register Operator Formalism for
// Initial Manifesture Norm Formation" (2026-12-01):
//   1. Quintic Retentive Manifesture Drift F_M(m) = -kappa_m m + c_m m^3 - b_m m^5 with exact
//      equilibria (m_u, m_s), saddle-node crystallization forcing F_cryst > 0 & dissolution F_diss < 0
//   2. Theorem 1 (Symbolic-Vacuum Closure vs Relation-Seeded Coformation): R_0 = (beta_n beta_c)/(delta_n delta_c),
//      Dulac negative divergence certificate, supercritical self-sustaining persistence after finite seed withdrawal,
//      subcritical decay to vacuum, and center-free distributed peer maintenance u_peer = 1 - delta_n / sigma.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace klimax::three_register_norms {

struct ManifestureThresholdReport {
  double m_minus{0.0};
  double m_u{0.0};
  double m_plus{0.0};
  double m_s{0.0};
  double f_cryst{0.0};
  double f_diss{0.0};
  double fm_prime_ms{0.0};
  bool retentive_ordered{false};  // 0 < m_- < m_u < m_+ < m_s and F_diss < 0 < F_cryst and F_M'(m_s) < 0
};

struct CoformationReport {
  double r0_supercritical{0.0};
  double r0_subcritical{0.0};
  double vacuum_max_drift{0.0};
  double u_star_analytic{0.0};
  double v_star_analytic{0.0};
  double super_final_u{0.0};
  double super_final_v{0.0};
  double super_equilibrium_err{0.0};
  double sub_final_norm{0.0};
  double peer_final_u{0.0};
  double peer_analytic_u{0.0};
  double peer_err{0.0};
  double max_dulac_div{0.0};
  bool theorem1_certified{false};
  std::vector<double> time_grid;
  std::vector<double> super_u_curve;
  std::vector<double> sub_u_curve;
  std::vector<double> peer_u_curve;
};

inline double f_man(double m, double kappa_m, double c_m, double b_m) {
  return -kappa_m * m + c_m * m * m * m - b_m * m * m * m * m * m;
}

inline double f_man_prime(double m, double kappa_m, double c_m, double b_m) {
  return -kappa_m + 3.0 * c_m * m * m - 5.0 * b_m * m * m * m * m;
}

// 1. Exact closed-form quintic retentive manifesture thresholds (c_m^2 > 4 b_m kappa_m).
inline ManifestureThresholdReport analyze_manifesture_thresholds(
    double kappa_m = 0.60, double c_m = 2.40, double b_m = 1.00) {
  ManifestureThresholdReport rep;
  const double disc_eq = c_m * c_m - 4.0 * b_m * kappa_m;
  const double disc_fold = 9.0 * c_m * c_m - 20.0 * b_m * kappa_m;
  if (disc_eq <= 0.0 || disc_fold <= 0.0) return rep;

  rep.m_u = std::sqrt((c_m - std::sqrt(disc_eq)) / (2.0 * b_m));
  rep.m_s = std::sqrt((c_m + std::sqrt(disc_eq)) / (2.0 * b_m));
  rep.m_minus = std::sqrt((3.0 * c_m - std::sqrt(disc_fold)) / (10.0 * b_m));
  rep.m_plus = std::sqrt((3.0 * c_m + std::sqrt(disc_fold)) / (10.0 * b_m));
  rep.f_cryst = -f_man(rep.m_minus, kappa_m, c_m, b_m);
  rep.f_diss = -f_man(rep.m_plus, kappa_m, c_m, b_m);
  rep.fm_prime_ms = f_man_prime(rep.m_s, kappa_m, c_m, b_m);
  rep.retentive_ordered = (0.0 < rep.m_minus) && (rep.m_minus < rep.m_u) &&
                          (rep.m_u < rep.m_plus) && (rep.m_plus < rep.m_s) &&
                          (rep.f_diss < 0.0) && (0.0 < rep.f_cryst) && (rep.fm_prime_ms < 0.0);
  return rep;
}

// 2. Theorem 1: Symbolic-Vacuum Closure vs Relation-Seeded Coformation & Center-Free Peer Maintenance.
inline CoformationReport audit_coformation_theorem1(
    double beta_n = 1.6, double beta_c = 1.5, double delta_n = 1.0, double delta_c = 1.0,
    double eta_seed = 0.18, double seed_duration = 4.0, double peer_sigma = 1.8) {
  CoformationReport rep;
  rep.r0_supercritical = (beta_n * beta_c) / std::max(delta_n * delta_c, 1e-12);
  rep.r0_subcritical = (0.7 * 0.7) / (1.0 * 1.0);

  rep.u_star_analytic = (beta_n * beta_c - delta_n * delta_c) / (beta_c * (beta_n + delta_n));
  rep.v_star_analytic = (beta_n * beta_c - delta_n * delta_c) / (beta_n * (beta_c + delta_c));
  rep.peer_analytic_u = 1.0 - delta_n / peer_sigma;

  // Dulac negative divergence check on (0,1)^2 for seeded coformation
  double max_div = -1e9;
  for (int i = 1; i <= 10; ++i) {
    for (int j = 1; j <= 10; ++j) {
      const double u = 0.08 * static_cast<double>(i);
      const double v = 0.08 * static_cast<double>(j);
      const double div = -(eta_seed + beta_n * v) / (v * u * u) - beta_c / (v * v);
      max_div = std::max(max_div, div);
    }
  }
  rep.max_dulac_div = max_div;

  auto integrate_pair = [&](double bn, double bc, double dn, double dc, double sig,
                            double eta_val, double t_seed, double t_end,
                            std::vector<double>* t_out, std::vector<double>* u_out) {
    double u = 0.0, v = 0.0;
    const double dt = 0.02;
    const int steps = static_cast<int>(std::llround(t_end / dt));
    for (int s = 0; s <= steps; ++s) {
      const double t = dt * static_cast<double>(s);
      if (t_out && u_out && (s % 100 == 0) && t <= 30.0 + 1e-9) {
        t_out->push_back(t);
        u_out->push_back(u);
      }
      if (s == steps) break;
      const double eta_t = (t < t_seed) ? eta_val : 0.0;
      auto rhs = [&](double uu, double vv) -> std::array<double, 2> {
        return {
            (eta_t + bn * vv + sig * uu) * (1.0 - uu) - dn * uu,
            bc * uu * (1.0 - vv) - dc * vv,
        };
      };
      const auto k1 = rhs(u, v);
      const auto k2 = rhs(u + 0.5 * dt * k1[0], v + 0.5 * dt * k1[1]);
      const auto k3 = rhs(u + 0.5 * dt * k2[0], v + 0.5 * dt * k2[1]);
      const auto k4 = rhs(u + dt * k3[0], v + dt * k3[1]);
      u = std::clamp(u + (dt / 6.0) * (k1[0] + 2.0 * k2[0] + 2.0 * k3[0] + k4[0]), 0.0, 1.0);
      v = std::clamp(v + (dt / 6.0) * (k1[1] + 2.0 * k2[1] + 2.0 * k3[1] + k4[1]), 0.0, 1.0);
    }
    return std::array<double, 2>{u, v};
  };

  // 1a. Symbolic vacuum closure (eta = 0)
  const auto vac = integrate_pair(beta_n, beta_c, delta_n, delta_c, 0.0, 0.0, 0.0, 20.0, nullptr, nullptr);
  rep.vacuum_max_drift = std::hypot(vac[0], vac[1]);

  // 1b. Supercritical finite relational seed (t_end = 80 for tight convergence)
  std::vector<double> t_tmp;
  const auto sup = integrate_pair(beta_n, beta_c, delta_n, delta_c, 0.0, eta_seed, seed_duration, 80.0,
                                  &rep.time_grid, &rep.super_u_curve);
  rep.super_final_u = sup[0];
  rep.super_final_v = sup[1];
  rep.super_equilibrium_err = std::hypot(sup[0] - rep.u_star_analytic, sup[1] - rep.v_star_analytic);

  // 1c. Subcritical finite relational seed -> decays back to vacuum
  const auto sub = integrate_pair(0.7, 0.7, 1.0, 1.0, 0.0, eta_seed, seed_duration, 40.0,
                                  &t_tmp, &rep.sub_u_curve);
  rep.sub_final_norm = std::hypot(sub[0], sub[1]);

  // 1d. Center-free distributed peer maintenance (beta_c = 0, sigma = peer_sigma > delta_n)
  t_tmp.clear();
  const auto peer = integrate_pair(0.0, 0.0, delta_n, delta_c, peer_sigma, eta_seed, seed_duration, 60.0,
                                   &t_tmp, &rep.peer_u_curve);
  rep.peer_final_u = peer[0];
  rep.peer_err = std::abs(peer[0] - rep.peer_analytic_u) + std::abs(peer[1]);

  rep.theorem1_certified = (rep.vacuum_max_drift < 1e-14) && (rep.max_dulac_div < 0.0) &&
                           (rep.super_equilibrium_err < 1e-6) && (rep.sub_final_norm < 1e-3) &&
                           (rep.peer_err < 1e-6);
  return rep;
}

}  // namespace klimax::three_register_norms
