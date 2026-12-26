// Multiscale Urban Renormalization (Laplacian RG + Theil Mixing Conservation) &
// Non-Equilibrium Urban Fluid Computation (LWR Conservation + McKean Discrete Street Pinning)
// (`urban::renormalization`, realizing `report-multiscale-urban-renormalization`,
//  `report-global-urban-fluid-computation-nonequilibrium`, and `street-oceanography.md` §5 & §10).
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <klimax/rg.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace urban::renormalization {

// ============================================================================
// 1. Urban Laplacian Renormalization Group (LRG) & Exact Multiscale Theil Mixing
// ============================================================================

struct MultiscaleMixingReport {
  double total_mixing_M = 0.0;        // M(district; use) = I(district; use) in nats
  double between_supernode_M = 0.0;   // M_between(supernode; use)
  double within_supernode_M = 0.0;    // sum_g p_g * M_within(district in g; use)
  double conservation_residual = 0.0; // |M_total - (M_between + M_within)| == 0
  double mesoscale_share = 0.0;       // M_between / M_total (when M_total > 0)
};

// Exact multiscale mutual-information / Theil mixing decomposition over any coarse-graining
// partition `supernode_labels[i]` of urban districts/holdings `i` across use/group counts `N[i][c]`.
inline MultiscaleMixingReport multiscale_theil_mixing(
    const std::vector<std::vector<double>>& counts_by_district_use,
    const std::vector<int>& supernode_labels) {
  const std::size_t n_dist = counts_by_district_use.size();
  if (n_dist == 0 || supernode_labels.size() != n_dist) {
    throw std::invalid_argument("multiscale_theil_mixing: district count mismatch");
  }
  const std::size_t n_uses = counts_by_district_use[0].size();
  if (n_uses == 0) throw std::invalid_argument("multiscale_theil_mixing: zero use categories");

  double total = 0.0;
  std::vector<double> dist_tot(n_dist, 0.0);
  std::vector<double> use_tot(n_uses, 0.0);
  std::map<int, std::vector<double>> group_use;
  std::map<int, double> group_tot;

  for (std::size_t i = 0; i < n_dist; ++i) {
    if (counts_by_district_use[i].size() != n_uses) {
      throw std::invalid_argument("multiscale_theil_mixing: jagged count matrix");
    }
    const int g = supernode_labels[i];
    if (!group_use.count(g)) group_use[g].assign(n_uses, 0.0);
    for (std::size_t c = 0; c < n_uses; ++c) {
      const double v = counts_by_district_use[i][c];
      if (v < 0.0 || !std::isfinite(v)) throw std::invalid_argument("multiscale_theil_mixing: negative count");
      total += v;
      dist_tot[i] += v;
      use_tot[c] += v;
      group_use[g][c] += v;
      group_tot[g] += v;
    }
  }
  if (total <= 1e-15) throw std::invalid_argument("multiscale_theil_mixing: zero total mass");

  // M_total = sum_{i,c} (N_ic / N) ln( (N_ic * N) / (N_i * N_c) )
  double m_tot = 0.0;
  for (std::size_t i = 0; i < n_dist; ++i) {
    for (std::size_t c = 0; c < n_uses; ++c) {
      const double v = counts_by_district_use[i][c];
      if (v > 1e-15 && dist_tot[i] > 1e-15 && use_tot[c] > 1e-15) {
        m_tot += (v / total) * std::log((v * total) / (dist_tot[i] * use_tot[c]));
      }
    }
  }

  // M_between = sum_{g,c} (N_gc / N) ln( (N_gc * N) / (N_g * N_c) )
  double m_bet = 0.0;
  for (const auto& [g, g_vec] : group_use) {
    const double gt = group_tot[g];
    if (gt <= 1e-15) continue;
    for (std::size_t c = 0; c < n_uses; ++c) {
      const double v = g_vec[c];
      if (v > 1e-15 && use_tot[c] > 1e-15) {
        m_bet += (v / total) * std::log((v * total) / (gt * use_tot[c]));
      }
    }
  }

  // M_within = sum_g (N_g / N) * M_within(g)
  double m_wit = 0.0;
  for (std::size_t i = 0; i < n_dist; ++i) {
    const int g = supernode_labels[i];
    const double gt = group_tot[g];
    const auto& g_vec = group_use[g];
    for (std::size_t c = 0; c < n_uses; ++c) {
      const double v = counts_by_district_use[i][c];
      if (v > 1e-15 && dist_tot[i] > 1e-15 && g_vec[c] > 1e-15) {
        m_wit += (v / total) * std::log((v * gt) / (dist_tot[i] * g_vec[c]));
      }
    }
  }

  MultiscaleMixingReport rep;
  rep.total_mixing_M = std::max(0.0, m_tot);
  rep.between_supernode_M = std::max(0.0, m_bet);
  rep.within_supernode_M = std::max(0.0, m_wit);
  rep.conservation_residual = std::fabs(rep.total_mixing_M - (rep.between_supernode_M + rep.within_supernode_M));
  rep.mesoscale_share = (rep.total_mixing_M > 1e-15) ? (rep.between_supernode_M / rep.total_mixing_M) : 0.0;
  return rep;
}

struct UrbanLRGReport {
  klimax::rg::LRGReport lrg;
  MultiscaleMixingReport mixing;
  int n_mesoscale_supernodes = 0;
};

inline UrbanLRGReport analyze_urban_lrg(const std::vector<std::vector<double>>& street_adjacency,
                                        const std::vector<std::vector<double>>& district_use_counts,
                                        int target_supernodes = 2) {
  klimax::rg::LRGOptions opts;
  opts.target_supernodes = target_supernodes;
  const auto lrg = klimax::rg::analyze_laplacian_rg(street_adjacency, opts);
  const auto mix = multiscale_theil_mixing(district_use_counts, lrg.coarse_labels);
  int max_lbl = -1;
  for (int lbl : lrg.coarse_labels) max_lbl = std::max(max_lbl, lbl);
  return UrbanLRGReport{lrg, mix, max_lbl + 1};
}

// ============================================================================
// 2. Non-Equilibrium Urban Fluid Computation (Conservative LWR + Viscosity)
// ============================================================================

struct UrbanFluidReport {
  std::vector<double> final_density;
  double initial_mass = 0.0;
  double final_mass = 0.0;
  double mass_conservation_error = 0.0;
  double peak_density = 0.0;
  double spatial_dispersion = 0.0;  // std dev of density along corridor
  int local_centers_count = 0;      // 1 = monocentric, >=2 = polycentric
};

// Conservative periodic 1D viscous Lighthill-Whitham-Richards pedestrian/traffic fluid solver:
//   d rho / dt + d_x (rho * v_max * (1 - rho / rho_max)) = D * d_{xx} rho
// using monotone Lax-Friedrichs conservative numerical flux (exact discrete mass conservation).
inline UrbanFluidReport solve_urban_lwr_fluid(const std::vector<double>& rho0,
                                              double v_max = 1.2,
                                              double rho_max = 1.0,
                                              double diffusion_D = 0.05,
                                              double dx = 1.0,
                                              double dt = 0.1,
                                              std::size_t steps = 80) {
  const std::size_t N = rho0.size();
  if (N < 3 || !(rho_max > 0.0) || !(dx > 0.0) || !(dt > 0.0)) {
    throw std::invalid_argument("solve_urban_lwr_fluid: invalid corridor parameters");
  }
  auto flux = [&](double r) {
    const double rc = std::clamp(r, 0.0, rho_max);
    return rc * v_max * (1.0 - rc / rho_max);
  };
  // Enforce CFL stability automatically by sub-stepping if needed.
  const double max_wave = std::fabs(v_max);
  const double stable_dt = std::min(dt, 0.4 * std::min(dx / std::max(1e-9, max_wave),
                                                       (dx * dx) / std::max(1e-9, 2.0 * diffusion_D)));
  const std::size_t substeps = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(dt / stable_dt)));
  const double h = dt / static_cast<double>(substeps);

  std::vector<double> rho = rho0;
  std::vector<double> next(N, 0.0);
  const double m0 = std::accumulate(rho.begin(), rho.end(), 0.0) * dx;

  for (std::size_t s = 0; s < steps * substeps; ++s) {
    // Compute conservative interface fluxes F_{i + 1/2} on periodic ring.
    std::vector<double> F(N, 0.0);
    for (std::size_t i = 0; i < N; ++i) {
      const std::size_t ip = (i + 1) % N;
      const double f_adv = 0.5 * (flux(rho[i]) + flux(rho[ip])) - 0.5 * max_wave * (rho[ip] - rho[i]);
      const double f_diff = -diffusion_D * (rho[ip] - rho[i]) / dx;
      F[i] = f_adv + f_diff;
    }
    for (std::size_t i = 0; i < N; ++i) {
      const std::size_t im = (i + N - 1) % N;
      next[i] = rho[i] - (h / dx) * (F[i] - F[im]);
    }
    rho.swap(next);
  }

  const double m1 = std::accumulate(rho.begin(), rho.end(), 0.0) * dx;
  const double mean_r = m1 / (static_cast<double>(N) * dx);
  double var_r = 0.0, peak = 0.0;
  int peaks = 0;
  for (std::size_t i = 0; i < N; ++i) {
    peak = std::max(peak, rho[i]);
    var_r += (rho[i] - mean_r) * (rho[i] - mean_r);
    const std::size_t im = (i + N - 1) % N;
    const std::size_t ip = (i + 1) % N;
    if (rho[i] > rho[im] + 1e-6 && rho[i] > rho[ip] + 1e-6) ++peaks;
  }

  return UrbanFluidReport{
      rho,
      m0,
      m1,
      std::fabs(m1 - m0),
      peak,
      std::sqrt(var_r / static_cast<double>(N)),
      peaks,
  };
}

// ============================================================================
// 3. McKean Discrete Street Front Pinning (street-oceanography.md Rep. 2.10)
//    du_i/dt = d * (u_{i+1} - 2 u_i + u_{i-1}) - u_i + H(u_i - a),  a in (0, 0.5)
//    Exact analytical pinning threshold for the piecewise McKean lattice (Fath 1998):
//      d_crit(a) = (1 - 2a)^2 / (4 a (1 - a))? More precisely, in equilibrium with u_i > a for i <= 0
//      and u_i < a for i >= 1, the stationary front exists iff u_1 < a < u_0, where for coupling d:
//      u_0 = 1 - r / (1 + r) and u_1 = r / (1 + r) with r = (2d + 1 - sqrt(4d + 1)) / (2d) in (0, 1).
//      Exact pinning condition: r / (1 + r) < a  <=>  d < a / (1 - 2a)^2!
//      Let's double check! At r/(1+r) = a => r = a / (1 - a).
//      Since r satisfies d * r^2 - (2d + 1) r + d = 0 => d (r - 1)^2 = r => d = r / (1 - r)^2
//      = (a/(1-a)) / ((1 - 2a)/(1-a))^2 = a (1 - a) / (1 - 2a)^2!
//      CHECK: a = 0.25 => d_crit = (0.25 * 0.75) / (0.5)^2 = 0.75!
//      Verify: at d = 0.75, 0.75 r^2 - 2.5 r + 0.75 = 0 => (3r - 1)(r - 3) = 0 => r = 1/3 =>
//      u_1 = r / (1 + r) = (1/3) / (4/3) = 0.25 = a EXACTLY!!
// ============================================================================

struct McKeanPinningReport {
  double threshold_a = 0.25;
  double coupling_d = 0.5;
  double exact_critical_d = 0.75;  // d_crit(a) = a * (1 - a) / (1 - 2a)^2
  bool theoretically_pinned = true;
  std::size_t initial_active_holdings = 0;
  std::size_t final_active_holdings = 0;
  double front_velocity = 0.0;     // (final_active - initial_active) / T
  bool numerically_pinned = true;
};

inline double mckean_critical_coupling(double a) {
  if (!(a > 0.0 && a < 0.5)) {
    throw std::invalid_argument("mckean_critical_coupling: detuning a must lie in (0, 0.5)");
  }
  const double denom = 1.0 - 2.0 * a;
  return (a * (1.0 - a)) / (denom * denom);
}

inline McKeanPinningReport simulate_mckean_pinning(std::size_t n_holdings,
                                                   double coupling_d,
                                                   double threshold_a = 0.25,
                                                   std::size_t initial_active = 6,
                                                   double dt = 0.02,
                                                   std::size_t steps = 600) {
  if (n_holdings < 12 || initial_active == 0 || initial_active >= n_holdings - 2 || !(coupling_d > 0.0)) {
    throw std::invalid_argument("simulate_mckean_pinning: invalid lattice parameters");
  }
  const double d_crit = mckean_critical_coupling(threshold_a);
  std::vector<double> u(n_holdings, 0.0);
  for (std::size_t i = 0; i < initial_active; ++i) u[i] = 1.0;

  // Explicit Euler stability: dt <= 0.4 / (1 + 2*d).
  const double safe_dt = std::min(dt, 0.4 / (1.0 + 2.0 * coupling_d));
  const std::size_t substeps = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(dt / safe_dt)));
  const double h = dt / static_cast<double>(substeps);
  std::vector<double> next(n_holdings, 0.0);

  for (std::size_t s = 0; s < steps * substeps; ++s) {
    for (std::size_t i = 0; i < n_holdings; ++i) {
      const double u_left = (i == 0) ? 1.0 : u[i - 1];
      const double u_right = (i + 1 == n_holdings) ? 0.0 : u[i + 1];
      const double lap = u_left - 2.0 * u[i] + u_right;
      const double step_fn = (u[i] >= threshold_a) ? 1.0 : 0.0;
      next[i] = u[i] + h * (coupling_d * lap - u[i] + step_fn);
    }
    u.swap(next);
  }

  std::size_t final_act = 0;
  for (double val : u) {
    if (val >= threshold_a) ++final_act;
  }
  const double T = dt * static_cast<double>(steps);
  McKeanPinningReport rep;
  rep.threshold_a = threshold_a;
  rep.coupling_d = coupling_d;
  rep.exact_critical_d = d_crit;
  rep.theoretically_pinned = (coupling_d < d_crit);
  rep.initial_active_holdings = initial_active;
  rep.final_active_holdings = final_act;
  rep.front_velocity = static_cast<double>(final_act - initial_active) / T;
  rep.numerically_pinned = (final_act == initial_active);
  return rep;
}

}  // namespace urban::renormalization
