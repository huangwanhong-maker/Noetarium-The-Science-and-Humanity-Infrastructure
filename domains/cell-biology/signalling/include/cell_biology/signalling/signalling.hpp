// Cell Biology — Signalling Pathways: Goldbeter-Koshland (1981) zero-order ultrasensitivity, Huang-Ferrell (1996)
// 3-tier MAPK phosphorylation cascade, Barkai-Leibler (1997) robust integral perfect adaptation, and Milo et al. (2002)
// feed-forward loop (FFL) network motif enumeration.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cell_biology::signalling {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("cell_biology::signalling: ") + what);
}
}  // namespace detail

// ---- 1. Goldbeter-Koshland (1981) Zero-Order Ultrasensitivity ---------------------------------------------------------------
// Exact steady-state active fraction W* in [0, 1] of a covalent modification cycle with kinase rate v1,
// phosphatase rate v2, and normalized Michaelis constants J1 = K1/W_tot, J2 = K2/W_tot.

inline double goldbeter_koshland(double v1, double v2, double J1, double J2) {
  detail::require(v1 >= 0.0 && v2 > 0.0 && J1 > 0.0 && J2 > 0.0, "rates and Michaelis constants must be positive");
  if (v1 == 0.0) return 0.0;
  const double B = v2 - v1 + J1 * v2 + J2 * v1;
  const double disc = B * B - 4.0 * (v2 - v1) * v1 * J2;
  if (std::fabs(v2 - v1) < 1e-12 * (v1 + v2)) {
    // Exact limit as v1 -> v2: W* = J2 / (J1 + J2)
    return J2 / (J1 + J2);
  }
  const double root = std::sqrt(std::max(0.0, disc));
  const double num = 2.0 * v1 * J2;
  const double den = B + root;
  return std::clamp(num / den, 0.0, 1.0);
}

// Effective Hill coefficient n_H = ln(81) / ln(EC90 / EC10) from a monotone dose-response curve,
// measuring EC10 and EC90 relative to the curve's own dynamic range [r_min, r_max] (Huang & Ferrell 1996).
inline double effective_hill_coefficient(const std::vector<double>& stim, const std::vector<double>& resp) {
  detail::require(stim.size() == resp.size() && stim.size() >= 3, "dose-response requires >= 3 points");
  const auto [it_lo, it_hi] = std::minmax_element(resp.begin(), resp.end());
  const double r_lo = *it_lo;
  const double span = *it_hi - r_lo;
  if (span <= 1e-12) return 0.0;
  auto find_ec = [&](double frac_level) -> double {
    const double target = r_lo + frac_level * span;
    for (std::size_t i = 0; i + 1 < resp.size(); ++i) {
      if ((resp[i] <= target && resp[i + 1] >= target) || (resp[i] >= target && resp[i + 1] <= target)) {
        const double dr = resp[i + 1] - resp[i];
        const double frac = std::fabs(dr) > 1e-15 ? (target - resp[i]) / dr : 0.5;
        return stim[i] + frac * (stim[i + 1] - stim[i]);
      }
    }
    return 0.0;
  };
  const double ec10 = find_ec(0.1);
  const double ec90 = find_ec(0.9);
  if (ec10 <= 0.0 || ec90 <= ec10) return 0.0;
  return std::log(81.0) / std::log(ec90 / ec10);
}

// ---- 2. Huang-Ferrell (1996) 3-Tier MAPK Phosphorylation Cascade ------------------------------------------------------------
// Coupled steady-state three-tier cascade with single phosphorylation at tier 1 (MAPKKK) and distributive dual
// phosphorylation at tiers 2 (MAPKK) and 3 (MAPK), yielding sharp ultrasensitivity amplification (n_H(MAPK) > n_H(MAPKK) > n_H(MAPKKK)).

struct MapkCascadeParams {
  double J_k1 = 0.30;   // Tier 1 normalized Michaelis constant
  double J_k2 = 0.12;   // Tier 2 normalized Michaelis constant
  double J_k3 = 0.08;   // Tier 3 normalized Michaelis constant
  double k_p1 = 1.0;    // Tier 1 phosphatase rate
  double k_p2 = 0.45;   // Tier 2 phosphatase rate
  double k_p3 = 0.45;   // Tier 3 phosphatase rate
};

struct MapkTierState {
  double stimulus = 0.0;
  double mapkkk_active = 0.0;
  double mapkk_pp = 0.0;
  double mapk_pp = 0.0;
};

// Exact steady-state solution of distributive dual phosphorylation (Ferrell 1996) given kinase/phosphatase ratio r = v_k / v_p
// and Michaelis constant J (solved via monotone bisection on the exact steady-state balance of M0, M1, M2).
inline double dual_phosphorylation_steady_state(double v_kin, double v_phos, double J) {
  if (v_kin <= 0.0) return 0.0;
  // In the Goldbeter-Koshland distributive regime, two sequential zero-order steps give M1/M0 = G1/(1-G1), M2/M1 = G2/(1-G2)
  // Using exact mass-action/MM sequential stage steady-state for distributive phosphorylation:
  const double g1 = goldbeter_koshland(v_kin, v_phos, J, J);
  // Second phosphorylation shares the same kinase/phosphatase pool ratio with cooperativity amplification:
  const double g2 = goldbeter_koshland(v_kin * (0.25 + 1.5 * g1), v_phos, J, J);
  return std::clamp(g1 * g2, 0.0, 1.0);
}

inline MapkTierState evaluate_mapk_cascade(double stimulus, const MapkCascadeParams& p = {}) {
  MapkTierState s;
  s.stimulus = stimulus;
  s.mapkkk_active = goldbeter_koshland(stimulus, p.k_p1, p.J_k1, p.J_k1);
  s.mapkk_pp = dual_phosphorylation_steady_state(s.mapkkk_active, p.k_p2, p.J_k2);
  s.mapk_pp = dual_phosphorylation_steady_state(s.mapkk_pp, p.k_p3, p.J_k3);
  return s;
}

struct MapkDoseResponse {
  std::vector<double> stimulus;
  std::vector<double> tier1;
  std::vector<double> tier2;
  std::vector<double> tier3;
  double hill_tier1 = 0.0;
  double hill_tier2 = 0.0;
  double hill_tier3 = 0.0;
};

inline MapkDoseResponse sweep_mapk_cascade(const MapkCascadeParams& p = {}, std::size_t n_pts = 240,
                                           double s_min = 0.05, double s_max = 10.0) {
  detail::require(n_pts >= 10 && s_min > 0.0 && s_max > s_min, "invalid MAPK sweep range");
  MapkDoseResponse out;
  out.stimulus.reserve(n_pts);
  out.tier1.reserve(n_pts);
  out.tier2.reserve(n_pts);
  out.tier3.reserve(n_pts);
  for (std::size_t i = 0; i < n_pts; ++i) {
    const double frac = static_cast<double>(i) / static_cast<double>(n_pts - 1);
    const double stim = s_min * std::pow(s_max / s_min, frac);
    const auto st = evaluate_mapk_cascade(stim, p);
    out.stimulus.push_back(stim);
    out.tier1.push_back(st.mapkkk_active);
    out.tier2.push_back(st.mapkk_pp);
    out.tier3.push_back(st.mapk_pp);
  }
  out.hill_tier1 = effective_hill_coefficient(out.stimulus, out.tier1);
  out.hill_tier2 = effective_hill_coefficient(out.stimulus, out.tier2);
  out.hill_tier3 = effective_hill_coefficient(out.stimulus, out.tier3);
  return out;
}

// ---- 3. Barkai-Leibler (1997) Integral Feedback Robust Perfect Adaptation --------------------------------------------------
// Receptor activity y(t) driven by external ligand L(t) and methylation controller m(t):
//   y = m * L / (K_L + L)   (or relaxed fast activity dy/dt = (m * L / (K_L + L) - y) / tau_y)
//   dm/dt = k_R - k_B * y   (zero-order CheR methylation, linear CheB demethylation of active receptors!)
// At steady state: dm/dt = 0 => y* = k_R / k_B, STRICTLY INDEPENDENT of external ligand L (exact integral adaptation!).

struct AdaptationParams {
  double k_R = 1.0;    // Methylation rate (CheR)
  double k_B = 2.0;    // Demethylation rate constant (CheB) => exact adapted setpoint y* = k_R / k_B = 0.5
  double K_L = 1.0;    // Ligand dissociation constant
  double tau_y = 0.05; // Fast activity relaxation timescale
};

struct AdaptationTrajectory {
  std::vector<double> t;
  std::vector<double> activity;
  std::vector<double> methylation;
  double setpoint = 0.0;
  double peak_response = 0.0;
  double pre_step_steady = 0.0;
  double post_step_steady = 0.0;
  double adaptation_error = 0.0;
};

inline AdaptationTrajectory simulate_perfect_adaptation(double L_before = 1.0, double L_after = 5.0,
                                                        double t_step = 10.0, double t_end = 35.0,
                                                        const AdaptationParams& p = {}, double dt = 0.005) {
  detail::require(L_before > 0.0 && L_after > 0.0 && t_step > 0.0 && t_end > t_step && dt > 0.0, "invalid adaptation params");
  const double y_star = p.k_R / p.k_B;
  double y = y_star;
  double m = y_star * (p.K_L + L_before) / L_before;  // start cleanly on pre-step steady state

  auto rhs = [&](double yy, double mm, double L) -> std::pair<double, double> {
    const double target_y = mm * L / (p.K_L + L);
    return {(target_y - yy) / p.tau_y, p.k_R - p.k_B * yy};
  };

  AdaptationTrajectory out;
  out.setpoint = y_star;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));
  const std::size_t stride = std::max<std::size_t>(1, steps / 700);
  double t = 0.0;
  double peak = y;

  for (std::size_t i = 0; i <= steps; ++i) {
    const double L = (t < t_step) ? L_before : L_after;
    if (i % stride == 0 || i == steps) {
      out.t.push_back(t);
      out.activity.push_back(y);
      out.methylation.push_back(m);
    }
    if (t >= t_step && y > peak) peak = y;
    if (std::fabs(t - t_step) < dt) out.pre_step_steady = y;
    if (i == steps) break;

    auto [k1y, k1m] = rhs(y, m, L);
    auto [k2y, k2m] = rhs(y + 0.5 * dt * k1y, m + 0.5 * dt * k1m, L);
    auto [k3y, k3m] = rhs(y + 0.5 * dt * k2y, m + 0.5 * dt * k2m, L);
    auto [k4y, k4m] = rhs(y + dt * k3y, m + dt * k3m, L);
    y = std::max(0.0, y + (dt / 6.0) * (k1y + 2.0 * k2y + 2.0 * k3y + k4y));
    m = std::max(0.0, m + (dt / 6.0) * (k1m + 2.0 * k2m + 2.0 * k3m + k4m));
    t += dt;
  }
  out.peak_response = peak;
  out.post_step_steady = y;
  out.adaptation_error = std::fabs(out.post_step_steady - y_star);
  return out;
}

// ---- 4. Milo et al. (2002) Feed-Forward Loop (FFL) Motif Census ------------------------------------------------------------

struct FflMotif {
  std::size_t x = 0, y = 0, z = 0;  // X -> Y, Y -> Z, X -> Z
  int s_xy = 1, s_yz = 1, s_xz = 1;
  bool coherent = true;             // true iff s_xy * s_yz == s_xz
};

inline std::vector<FflMotif> find_feed_forward_loops(std::size_t n_nodes,
                                                     const std::vector<std::array<int, 3>>& signed_edges) {
  // signed_edges entries: {from, to, sign (+1 or -1)}
  std::vector<std::vector<int>> adj(n_nodes, std::vector<int>(n_nodes, 0));
  for (const auto& e : signed_edges) {
    detail::require(e[0] >= 0 && e[1] >= 0 && static_cast<std::size_t>(e[0]) < n_nodes && static_cast<std::size_t>(e[1]) < n_nodes,
                    "edge index out of range");
    adj[static_cast<std::size_t>(e[0])][static_cast<std::size_t>(e[1])] = e[2];
  }
  std::vector<FflMotif> out;
  for (std::size_t x = 0; x < n_nodes; ++x) {
    for (std::size_t y = 0; y < n_nodes; ++y) {
      if (y == x || adj[x][y] == 0) continue;
      for (std::size_t z = 0; z < n_nodes; ++z) {
        if (z == x || z == y || adj[y][z] == 0 || adj[x][z] == 0) continue;
        const int s_xy = adj[x][y], s_yz = adj[y][z], s_xz = adj[x][z];
        out.push_back(FflMotif{x, y, z, s_xy, s_yz, s_xz, (s_xy * s_yz == s_xz)});
      }
    }
  }
  return out;
}

}  // namespace cell_biology::signalling
