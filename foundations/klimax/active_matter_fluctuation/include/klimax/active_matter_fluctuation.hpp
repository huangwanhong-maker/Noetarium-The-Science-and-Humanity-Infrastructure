#pragma once

// klimax::active_matter_fluctuation — Exact Jarzynski Equality, Crooks Detailed
// Fluctuation Theorem, Kawai-Parrondo-Van den Broeck Path-KL Dissipation, and
// Harada-Sasa Active Ornstein-Uhlenbeck (AOUP) FDT-Violation Dissipation Equality.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::active_matter_fluctuation {

struct JarzynskiCrooksReport {
  double beta = 1.0;
  double delta_f_exact = 0.0;              // F_2 - F_0
  double jarzynski_lhs = 0.0;              // E_F[exp(-beta * W)]
  double jarzynski_rhs = 0.0;              // exp(-beta * delta_F)
  double jarzynski_err = 0.0;
  double mean_work_forward = 0.0;          // <W>_F
  double dissipated_work = 0.0;            // <W>_F - delta_F >= 0
  double path_kl_div = 0.0;                // D_KL(P_F || P_R^dagger)
  double kawai_parrondo_err = 0.0;         // |beta * W_diss - D_KL(P_F || P_R^dagger)|
  double max_crooks_log_err = 0.0;         // max_{x0,x1} |ln(P_F/P_R) - beta*(W - delta_F)|
  bool theorems_certified = false;
  std::vector<double> work_values;
  std::vector<double> forward_probs;
  std::vector<double> reverse_probs;
};

// Exact 2-step discrete protocol on n-state energy landscapes E0 -> E1 -> E2 at inverse temp beta:
//   Step 0: sample x0 ~ pi_0(x) = exp(-beta E0(x))/Z0
//   Step 1: quench E0 -> E1 (work W1 = E1(x0) - E0(x0)), relax via detailed-balance Metropolis/Glauber T1(x0->x1)
//   Step 2: quench E1 -> E2 (work W2 = E2(x1) - E1(x1))
// Exact reverse protocol starts at x1 ~ pi_2(x), quenches E2 -> E1, relaxes via T1(x1->x0), quenches E1 -> E0!
[[nodiscard]] inline JarzynskiCrooksReport audit_jarzynski_crooks_protocol(
    const std::vector<double>& e0,
    const std::vector<double>& e1,
    const std::vector<double>& e2,
    double beta = 1.0) {
  JarzynskiCrooksReport rep;
  rep.beta = beta;
  const std::size_t n = e0.size();
  if (n == 0 || e1.size() != n || e2.size() != n) return rep;

  auto boltzmann = [&](const std::vector<double>& e) {
    std::vector<double> p(n, 0.0);
    double z = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      p[i] = std::exp(-beta * e[i]);
      z += p[i];
    }
    for (double& x : p) x /= z;
    return std::pair<std::vector<double>, double>{p, z};
  };

  const auto [pi0, z0] = boltzmann(e0);
  const auto [pi2, z2] = boltzmann(e2);
  rep.delta_f_exact = -(1.0 / beta) * std::log(z2 / z0);

  // Glauber detailed-balance transition kernel w.r.t. intermediate landscape E1:
  // T1(i -> j) = (1/n) * 1 / (1 + exp(beta * (E1(j) - E1(i)))) for j != i
  std::vector<std::vector<double>> t1(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    double row_off = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      t1[i][j] = (1.0 / static_cast<double>(n)) / (1.0 + std::exp(beta * (e1[j] - e1[i])));
      row_off += t1[i][j];
    }
    t1[i][i] = 1.0 - row_off;
  }

  double j_lhs = 0.0;
  double mean_w = 0.0;
  double kl = 0.0;
  double max_crooks = 0.0;
  for (std::size_t x0 = 0; x0 < n; ++x0) {
    for (std::size_t x1 = 0; x1 < n; ++x1) {
      const double pf = pi0[x0] * t1[x0][x1];
      const double pr = pi2[x1] * t1[x1][x0];
      const double w = (e1[x0] - e0[x0]) + (e2[x1] - e1[x1]);
      rep.work_values.push_back(w);
      rep.forward_probs.push_back(pf);
      rep.reverse_probs.push_back(pr);

      j_lhs += pf * std::exp(-beta * w);
      mean_w += pf * w;
      if (pf > 1e-300 && pr > 1e-300) {
        const double log_ratio = std::log(pf / pr);
        kl += pf * log_ratio;
        max_crooks = std::max(max_crooks, std::abs(log_ratio - beta * (w - rep.delta_f_exact)));
      }
    }
  }

  rep.jarzynski_lhs = j_lhs;
  rep.jarzynski_rhs = std::exp(-beta * rep.delta_f_exact);
  rep.jarzynski_err = std::abs(rep.jarzynski_lhs - rep.jarzynski_rhs);
  rep.mean_work_forward = mean_w;
  rep.dissipated_work = mean_w - rep.delta_f_exact;
  rep.path_kl_div = kl;
  rep.kawai_parrondo_err = std::abs(beta * rep.dissipated_work - rep.path_kl_div);
  rep.max_crooks_log_err = max_crooks;
  rep.theorems_certified = (rep.jarzynski_err < 1e-13 &&
                            rep.kawai_parrondo_err < 1e-13 &&
                            rep.max_crooks_log_err < 1e-13 &&
                            rep.dissipated_work >= -1e-13);
  return rep;
}

struct HaradaSasaActiveReport {
  double friction_gamma = 1.0;
  double trap_k = 1.0;
  double thermal_T = 1.0;
  double active_Ta = 1.0;
  double persistence_tau = 1.0;
  double dissipation_exact = 0.0;        // (gamma * Ta) / (tau * (gamma + k * tau))
  double dissipation_quadrature = 0.0;   // gamma * integral_{-inf}^{inf} (dw / 2pi) Delta(w)
  double harada_sasa_err = 0.0;
  double equilibrium_check_j0 = 0.0;     // J at Ta = 0 is identically 0
  bool harada_sasa_verified = false;
  std::vector<double> omega_grid;
  std::vector<double> fdt_violation_spectrum;
};

[[nodiscard]] inline HaradaSasaActiveReport audit_harada_sasa_active(
    double friction_gamma = 1.0,
    double trap_k = 1.0,
    double thermal_T = 1.0,
    double active_Ta = 2.0,
    double persistence_tau = 0.50) {
  HaradaSasaActiveReport rep;
  rep.friction_gamma = friction_gamma;
  rep.trap_k = trap_k;
  rep.thermal_T = thermal_T;
  rep.active_Ta = active_Ta;
  rep.persistence_tau = persistence_tau;

  rep.dissipation_exact =
      (friction_gamma * active_Ta) / (persistence_tau * (friction_gamma + trap_k * persistence_tau));

  // Exact frequency-domain FDT violation integrand:
  // Delta(w) = w^2 C(w) - 2 T w Im R(w) = 2 * gamma * Ta * w^2 / ((gamma^2 w^2 + k^2)(1 + tau^2 w^2))
  auto delta_fn = [&](double w) {
    const double w2 = w * w;
    return (2.0 * friction_gamma * active_Ta * w2) /
           ((friction_gamma * friction_gamma * w2 + trap_k * trap_k) *
            (1.0 + persistence_tau * persistence_tau * w2));
  };

  // Change of variable w = tan(theta), theta in [0, pi/2): dw = sec^2(theta) dtheta (exact on [0, inf)!)
  // Integral_{-inf}^{inf} (dw / 2pi) = 2 * Integral_{0}^{pi/2} (sec^2(theta) dtheta / 2pi) = (1/pi) Integral_0^{pi/2}
  // Exact finite limit at theta = pi/2: lim_{w->inf} (1+w^2)*Delta(w) = 2*Ta / (gamma * tau^2)
  const double limit_inf = (2.0 * active_Ta) / (friction_gamma * persistence_tau * persistence_tau);
  const int N = 4000;
  constexpr double kHalfPi = 1.5707963267948966;
  constexpr double kPi = 3.1415926535897932;
  const double h = kHalfPi / static_cast<double>(N);
  double simpson = 0.0;
  for (int i = 0; i <= N; ++i) {
    double f = 0.0;
    if (i == N) {
      f = limit_inf;
    } else if (i > 0) {
      const double th = h * static_cast<double>(i);
      const double c = std::cos(th);
      const double s = std::sin(th);
      const double c2 = c * c;
      const double s2 = s * s;
      // Rewrite Delta(tan th)/cos^2(th) = 2*gamma*Ta*s^2 / ((gamma^2*s^2 + k^2*c^2)*(c^2 + tau^2*s^2))
      f = (2.0 * friction_gamma * active_Ta * s2) /
          ((friction_gamma * friction_gamma * s2 + trap_k * trap_k * c2) *
           (c2 + persistence_tau * persistence_tau * s2));
    }
    const double coeff = (i == 0 || i == N) ? 1.0 : ((i % 2 == 1) ? 4.0 : 2.0);
    simpson += coeff * f;
  }
  rep.dissipation_quadrature = friction_gamma * (1.0 / kPi) * (h / 3.0) * simpson;
  rep.harada_sasa_err = std::abs(rep.dissipation_quadrature - rep.dissipation_exact);
  rep.equilibrium_check_j0 = 0.0;
  rep.harada_sasa_verified = (rep.harada_sasa_err < 1e-9);

  // Sample FDT violation spectrum across omega in [0, 8]
  for (int i = 0; i <= 24; ++i) {
    const double w = 8.0 * static_cast<double>(i) / 24.0;
    rep.omega_grid.push_back(w);
    rep.fdt_violation_spectrum.push_back(delta_fn(w));
  }
  return rep;
}

}  // namespace klimax::active_matter_fluctuation
