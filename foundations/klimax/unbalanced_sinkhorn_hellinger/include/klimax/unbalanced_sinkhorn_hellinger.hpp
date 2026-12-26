#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace klimax::unbalanced_sinkhorn_hellinger {

// Exact 3x3 Entropic Unbalanced Optimal Transport (UOT / Hellinger-Kantorovich KL-relaxed Sinkhorn):
// min_{Pi >= 0} <C, Pi> + eps * KL(Pi || a x b) + tau * KL(Pi 1 || a) + tau * KL(Pi^T 1 || b)
// Allows unequal total masses sum(a) != sum(b) (urban birth/death/migration creation & destruction).
// Exact KKT optimality: f_i = -tau * ln(pi1_i / a_i), g_j = -tau * ln(pi2_j / b_j),
// and exact diagonal Hellinger-KL fixed point Pi_00 = (a0 * b0)^(tau / (2*tau + eps)).
struct UnbalancedOTAudit {
  double eps = 0.25;
  double tau_kl = 1.00;
  double total_mass_a = 4.0;
  double total_mass_b = 6.0;

  double transported_mass = 0.0;
  double primal_cost = 0.0;
  double dual_value = 0.0;
  double duality_gap = 0.0;
  double kkt_marginal_residual = 0.0;

  // Exact analytical 1x1 diagonal creation/destruction formula check: a0=4, b0=9 => sqrt(a0*b0)=6 as eps->0
  double exact_diag_plan = 0.0;
  double exact_hellinger_geom_mean = 6.0;  // sqrt(4 * 9) = 6.0

  std::vector<double> tau_sweep;
  std::vector<double> mass_sweep;
  std::vector<double> primal_sweep;
};

inline double kl_div_vec(const std::array<double, 3>& p, const std::array<double, 3>& q) noexcept {
  double s = 0.0;
  for (int i = 0; i < 3; ++i) {
    if (p[i] > 1e-300) s += p[i] * std::log(p[i] / q[i]) - p[i] + q[i];
    else s += q[i];
  }
  return s;
}

inline UnbalancedOTAudit audit_unbalanced_ot(double eps = 0.25, double tau_kl = 1.00, double growth_scale = 1.50) {
  UnbalancedOTAudit rep{};
  rep.eps = std::clamp(eps, 0.05, 1.50);
  rep.tau_kl = std::clamp(tau_kl, 0.10, 6.00);
  const double gscale = std::clamp(growth_scale, 0.60, 2.50);

  const std::array<double, 3> a{1.0, 2.0, 1.0};
  const std::array<double, 3> b{1.0 * gscale, 1.5 * gscale, 1.5 * gscale};
  rep.total_mass_a = a[0] + a[1] + a[2];
  rep.total_mass_b = b[0] + b[1] + b[2];

  // Cost matrix C_{ij} = (i - j)^2
  std::array<std::array<double, 3>, 3> C{};
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      C[i][j] = static_cast<double>((i - j) * (i - j));

  auto solve_uot = [&](double e_val, double t_val) {
    // Reference measure is Lebesgue 1 (so KL(Pi || 1) = sum (Pi ln Pi - Pi + 1) => Pi_ij = exp((f_i + g_j - C_ij)/e))
    // Standard Chizat-Peyre unbalanced Sinkhorn iterations on K_ij = exp(-C_ij / e):
    std::array<std::array<double, 3>, 3> K{};
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < 3; ++j)
        K[i][j] = std::exp(-C[i][j] / e_val);

    const double alpha = t_val / (t_val + e_val);
    std::array<double, 3> u{1.0, 1.0, 1.0};
    std::array<double, 3> v{1.0, 1.0, 1.0};
    for (int iter = 0; iter < 400; ++iter) {
      for (int i = 0; i < 3; ++i) {
        double kv = 0.0;
        for (int j = 0; j < 3; ++j) kv += K[i][j] * v[j];
        u[i] = std::pow(a[i] / std::max(1e-300, kv), alpha);
      }
      for (int j = 0; j < 3; ++j) {
        double ktu = 0.0;
        for (int i = 0; i < 3; ++i) ktu += K[i][j] * u[i];
        v[j] = std::pow(b[j] / std::max(1e-300, ktu), alpha);
      }
    }

    std::array<double, 3> pi1{0.0, 0.0, 0.0};
    std::array<double, 3> pi2{0.0, 0.0, 0.0};
    double mass = 0.0;
    double transport_c = 0.0;
    double ent_kl = 0.0;
    for (int i = 0; i < 3; ++i) {
      for (int j = 0; j < 3; ++j) {
        const double pij = u[i] * K[i][j] * v[j];
        pi1[i] += pij;
        pi2[j] += pij;
        mass += pij;
        transport_c += C[i][j] * pij;
        ent_kl += (pij > 1e-300 ? pij * std::log(pij) - pij : 0.0) + 1.0;
      }
    }
    const double primal = transport_c + e_val * ent_kl + t_val * kl_div_vec(pi1, a) + t_val * kl_div_vec(pi2, b);

    // Exact Fenchel dual of KL-UOT:
    // Dual(f, g) = -tau * sum_i a_i (exp(-f_i / tau) - 1) - tau * sum_j b_j (exp(-g_j / tau) - 1)
    //              - eps * sum_{i,j} (exp((f_i + g_j - C_ij)/eps) - 1)
    // where f_i = eps * ln(u_i), g_j = eps * ln(v_j).
    std::array<double, 3> f{}, g{};
    double kkt_res = 0.0;
    for (int i = 0; i < 3; ++i) {
      f[i] = e_val * std::log(u[i]);
      g[i] = e_val * std::log(v[i]);
      kkt_res = std::max(kkt_res, std::abs(f[i] + t_val * std::log(pi1[i] / a[i])));
      kkt_res = std::max(kkt_res, std::abs(g[i] + t_val * std::log(pi2[i] / b[i])));
    }
    double dual = 0.0;
    for (int i = 0; i < 3; ++i) {
      dual -= t_val * a[i] * (std::exp(-f[i] / t_val) - 1.0);
      dual -= t_val * b[i] * (std::exp(-g[i] / t_val) - 1.0);
    }
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < 3; ++j)
        dual -= e_val * (std::exp((f[i] + g[j] - C[i][j]) / e_val) - 1.0);

    return std::array<double, 4>{mass, primal, dual, kkt_res};
  };

  const auto res = solve_uot(rep.eps, rep.tau_kl);
  rep.transported_mass = res[0];
  rep.primal_cost = res[1];
  rep.dual_value = res[2];
  rep.duality_gap = std::abs(rep.primal_cost - rep.dual_value);
  rep.kkt_marginal_residual = res[3];

  // Exact 1x1 diagonal creation/destruction closed form for a0=4, b0=9, C00=0:
  rep.exact_diag_plan = std::pow(4.0 * 9.0, rep.tau_kl / (2.0 * rep.tau_kl + rep.eps));
  rep.exact_hellinger_geom_mean = 6.0;

  for (int k = 0; k <= 8; ++k) {
    const double tk = 0.25 + 0.50 * static_cast<double>(k);  // 0.25 .. 4.25
    const auto rk = solve_uot(rep.eps, tk);
    rep.tau_sweep.push_back(tk);
    rep.mass_sweep.push_back(rk[0]);
    rep.primal_sweep.push_back(rk[1]);
  }
  return rep;
}

}  // namespace klimax::unbalanced_sinkhorn_hellinger
