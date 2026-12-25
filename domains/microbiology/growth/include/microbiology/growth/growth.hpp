// Microbiology — Growth Laws, Chemostat Dynamics, Biphasic Persistence, and Luria-Delbruck Fluctuation Theory:
// Monod (1949) kinetics & chemostat washout/productivity optima, Scott-Hwa (2010) proteome allocation growth laws,
// Balaban et al. (2004) exact biphasic antibiotic persistence killing curves, and Ma-Sandri-Sarkar (1992) exact
// recursive Luria-Delbruck (1943) / Lea-Coulson (1949) mutant fluctuation distribution.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace microbiology::growth {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("microbiology::growth: ") + what);
}
}  // namespace detail

// ---- 1. Monod (1949) Kinetics & Chemostat Washout / Productivity -----------------------------------------------------------

struct ChemostatParams {
  double mu_max_per_hr = 1.0;   // Maximum specific growth rate (h^-1)
  double Ks_g_L = 0.05;         // Half-saturation substrate concentration (g/L)
  double yield_Y = 0.5;         // Biomass yield per substrate mass (g biomass / g substrate)
  double s_in_g_L = 2.0;        // Feed substrate concentration (g/L)
  double dilution_D_per_hr = 0.4; // Dilution rate D = F / V (h^-1)
};

inline double monod_rate(double s, double mu_max, double Ks) {
  detail::require(s >= 0.0 && mu_max > 0.0 && Ks > 0.0, "invalid Monod parameters");
  return mu_max * s / (Ks + s);
}

struct ChemostatEquilibrium {
  bool washed_out = false;
  double D_critical = 0.0;      // Washout dilution rate mu(s_in)
  double D_optimal = 0.0;       // Dilution rate maximizing biomass productivity D * x*
  double s_star = 0.0;          // Steady-state substrate (g/L)
  double x_star = 0.0;          // Steady-state biomass (g/L)
  double productivity = 0.0;    // Biomass output rate D * x* (g L^-1 h^-1)
};

inline ChemostatEquilibrium chemostat_steady_state(const ChemostatParams& p) {
  detail::require(p.mu_max_per_hr > 0.0 && p.Ks_g_L > 0.0 && p.yield_Y > 0.0 &&
                      p.s_in_g_L > 0.0 && p.dilution_D_per_hr > 0.0,
                  "invalid chemostat parameters");
  ChemostatEquilibrium out;
  out.D_critical = monod_rate(p.s_in_g_L, p.mu_max_per_hr, p.Ks_g_L);
  out.D_optimal = p.mu_max_per_hr * (1.0 - std::sqrt(p.Ks_g_L / (p.Ks_g_L + p.s_in_g_L)));
  if (p.dilution_D_per_hr >= out.D_critical) {
    out.washed_out = true;
    out.s_star = p.s_in_g_L;
    out.x_star = 0.0;
    out.productivity = 0.0;
  } else {
    out.washed_out = false;
    out.s_star = (p.Ks_g_L * p.dilution_D_per_hr) / (p.mu_max_per_hr - p.dilution_D_per_hr);
    out.x_star = p.yield_Y * (p.s_in_g_L - out.s_star);
    out.productivity = p.dilution_D_per_hr * out.x_star;
  }
  return out;
}

struct ChemostatTrajectory {
  std::vector<double> t_hr;
  std::vector<double> substrate;
  std::vector<double> biomass;
};

inline ChemostatTrajectory simulate_chemostat(const ChemostatParams& p, double s0, double x0,
                                              double t_end_hr = 40.0, double dt_hr = 0.05) {
  detail::require(s0 >= 0.0 && x0 >= 0.0 && t_end_hr > 0.0 && dt_hr > 0.0, "invalid chemostat simulation parameters");
  const std::size_t n = static_cast<std::size_t>(std::ceil(t_end_hr / dt_hr));
  ChemostatTrajectory out;
  out.t_hr.reserve(n + 1);
  out.substrate.reserve(n + 1);
  out.biomass.reserve(n + 1);

  double s = s0, x = x0;
  auto rhs = [&](double sv, double xv, double& ds, double& dx) {
    const double mu = p.mu_max_per_hr * std::max(0.0, sv) / (p.Ks_g_L + std::max(0.0, sv));
    ds = p.dilution_D_per_hr * (p.s_in_g_L - sv) - (mu / p.yield_Y) * xv;
    dx = (mu - p.dilution_D_per_hr) * xv;
  };

  for (std::size_t i = 0; i <= n; ++i) {
    out.t_hr.push_back(static_cast<double>(i) * dt_hr);
    out.substrate.push_back(s);
    out.biomass.push_back(x);
    if (i == n) break;
    double k1s, k1x, k2s, k2x, k3s, k3x, k4s, k4x;
    rhs(s, x, k1s, k1x);
    rhs(s + 0.5 * dt_hr * k1s, x + 0.5 * dt_hr * k1x, k2s, k2x);
    rhs(s + 0.5 * dt_hr * k2s, x + 0.5 * dt_hr * k2x, k3s, k3x);
    rhs(s + dt_hr * k3s, x + dt_hr * k3x, k4s, k4x);
    s = std::max(0.0, s + (dt_hr / 6.0) * (k1s + 2.0 * k2s + 2.0 * k3s + k4s));
    x = std::max(0.0, x + (dt_hr / 6.0) * (k1x + 2.0 * k2x + 2.0 * k3x + k4x));
  }
  return out;
}

// ---- 2. Scott-Hwa (2010, Science 330:1099-1102) Bacterial Proteome Allocation Growth Laws ----------------------------------

struct ProteomeParams {
  double phi_R0 = 0.066;        // Basal inactive ribosomal fraction at zero growth
  double phi_max = 0.484;       // Maximum variable proteome budget (phi_R - phi_R0) + phi_P = phi_max
  double kappa_t_per_hr = 4.5;  // Translational capacity (h^-1; reduced by chloramphenicol)
  double kappa_n_per_hr = 3.0;  // Nutritional capacity (h^-1; set by carbon/nitrogen medium quality)
};

struct ProteomeState {
  double growth_rate_per_hr = 0.0; // lambda = (kappa_t * kappa_n / (kappa_t + kappa_n)) * phi_max
  double doubling_time_min = 0.0;  // 60 * ln(2) / lambda
  double phi_R = 0.0;              // Ribosomal mass fraction: phi_R0 + lambda / kappa_t
  double phi_P = 0.0;              // Metabolic/catabolic mass fraction: lambda / kappa_n
  double phi_Q = 0.0;              // Housekeeping core: 1 - phi_R0 - phi_max
};

inline ProteomeState scott_hwa_growth_law(const ProteomeParams& p) {
  detail::require(p.phi_R0 >= 0.0 && p.phi_max > 0.0 && p.phi_R0 + p.phi_max <= 1.0 &&
                      p.kappa_t_per_hr > 0.0 && p.kappa_n_per_hr > 0.0,
                  "invalid Scott-Hwa proteome allocation parameters");
  ProteomeState out;
  out.growth_rate_per_hr = (p.kappa_t_per_hr * p.kappa_n_per_hr) / (p.kappa_t_per_hr + p.kappa_n_per_hr) * p.phi_max;
  out.doubling_time_min = 60.0 * std::log(2.0) / out.growth_rate_per_hr;
  out.phi_R = p.phi_R0 + out.growth_rate_per_hr / p.kappa_t_per_hr;
  out.phi_P = out.growth_rate_per_hr / p.kappa_n_per_hr;
  out.phi_Q = 1.0 - p.phi_R0 - p.phi_max;
  return out;
}

// ---- 3. Balaban et al. (2004, Science 305:1622) Exact Biphasic Persistence Killing Curve -----------------------------------

struct PersistenceParams {
  double k_normal_per_hr = 2.0;    // Antibiotic killing rate of normal growing cells (h^-1)
  double k_persister_per_hr = 0.05; // Slow killing rate of dormant persisters (h^-1)
  double switch_N_to_P = 1e-4;     // Rate a: normal -> persister (h^-1)
  double switch_P_to_N = 0.1;      // Rate b: persister -> normal resuscitation (h^-1)
  double persister_frac0 = 1e-3;   // Initial fraction of persisters P(0) / (N(0) + P(0))
};

struct PersistencePoint {
  double t_hr = 0.0;
  double normal_frac = 0.0;
  double persister_frac = 0.0;
  double total_survival = 0.0;
};

// Exact closed-form eigendecomposition solution of d[N, P]^T/dt = [[-k_N - a, b], [a, -k_P - b]] [N, P]^T.
inline PersistencePoint persistence_survival(const PersistenceParams& p, double t_hr) {
  detail::require(t_hr >= 0.0 && p.k_normal_per_hr >= 0.0 && p.k_persister_per_hr >= 0.0 &&
                      p.switch_N_to_P >= 0.0 && p.switch_P_to_N >= 0.0 &&
                      p.persister_frac0 >= 0.0 && p.persister_frac0 <= 1.0,
                  "invalid persistence parameters");
  const double A = -(p.k_normal_per_hr + p.switch_N_to_P);
  const double B = p.switch_P_to_N;
  const double C = p.switch_N_to_P;
  const double D = -(p.k_persister_per_hr + p.switch_P_to_N);

  const double tr = A + D;
  const double disc = std::sqrt(std::max(0.0, (A - D) * (A - D) + 4.0 * B * C));
  const double l1 = 0.5 * (tr + disc);
  const double l2 = 0.5 * (tr - disc);

  const double N0 = 1.0 - p.persister_frac0;
  const double P0 = p.persister_frac0;
  double N = N0, P = P0;
  if (disc < 1e-14) {
    const double e = std::exp(l1 * t_hr);
    N = e * (N0 + t_hr * ((A - l1) * N0 + B * P0));
    P = e * (P0 + t_hr * (C * N0 + (D - l1) * P0));
  } else {
    // Sylvester's formula: exp(M t) = (e^{l1 t} (M - l2 I) - e^{l2 t} (M - l1 I)) / (l1 - l2)
    const double e1 = std::exp(l1 * t_hr) / disc;
    const double e2 = std::exp(l2 * t_hr) / disc;
    const double m11 = e1 * (A - l2) - e2 * (A - l1);
    const double m12 = (e1 - e2) * B;
    const double m21 = (e1 - e2) * C;
    const double m22 = e1 * (D - l2) - e2 * (D - l1);
    N = m11 * N0 + m12 * P0;
    P = m21 * N0 + m22 * P0;
  }
  return {t_hr, std::max(0.0, N), std::max(0.0, P), std::max(0.0, N + P)};
}

// ---- 4. Luria-Delbruck (1943) / Ma-Sandri-Sarkar (1992) Exact Fluctuation Distribution -------------------------------------

struct LuriaDelbruckDist {
  double expected_mutations_m = 0.0;
  std::vector<double> prob;     // Exact p_k = P(K = k mutants) for k = 0..k_max
  double tail_prob = 0.0;       // 1 - sum_{k=0}^{k_max} p_k
  double trunc_mean = 0.0;      // Mean over 0..k_max
  double trunc_variance = 0.0;  // Variance over 0..k_max
  double fano_factor = 0.0;     // Variance / Mean (>> 1 for jackpot Luria-Delbruck vs 1 for Poisson!)
};

// Exact Ma-Sandri-Sarkar (1992) recursion: p_0 = exp(-m), p_k = (m / k) * sum_{i=0}^{k-1} p_i / (k - i + 1).
inline LuriaDelbruckDist luria_delbruck_distribution(double m, std::size_t k_max = 120) {
  detail::require(m > 0.0 && k_max >= 4, "invalid Luria-Delbruck parameters");
  LuriaDelbruckDist out;
  out.expected_mutations_m = m;
  out.prob.assign(k_max + 1, 0.0);
  out.prob[0] = std::exp(-m);
  double sum_p = out.prob[0];
  for (std::size_t k = 1; k <= k_max; ++k) {
    double acc = 0.0;
    for (std::size_t i = 0; i < k; ++i) {
      acc += out.prob[i] / static_cast<double>(k - i + 1);
    }
    out.prob[k] = (m / static_cast<double>(k)) * acc;
    sum_p += out.prob[k];
  }
  out.tail_prob = std::max(0.0, 1.0 - sum_p);
  double mu = 0.0, m2 = 0.0;
  for (std::size_t k = 0; k <= k_max; ++k) {
    const double pk = out.prob[k] / std::max(sum_p, 1e-15);
    const double kf = static_cast<double>(k);
    mu += kf * pk;
    m2 += kf * kf * pk;
  }
  out.trunc_mean = mu;
  out.trunc_variance = std::max(0.0, m2 - mu * mu);
  out.fano_factor = mu > 0.0 ? out.trunc_variance / mu : 0.0;
  return out;
}

// Luria-Delbruck p_0 method: estimate expected mutations m = -ln(n_zero / n_total).
inline double p0_mutation_estimator(std::size_t n_zero_cultures, std::size_t n_total_cultures) {
  detail::require(n_total_cultures > 0 && n_zero_cultures > 0 && n_zero_cultures <= n_total_cultures,
                  "p0 estimator requires 0 < n_zero <= n_total");
  return -std::log(static_cast<double>(n_zero_cultures) / static_cast<double>(n_total_cultures));
}

}  // namespace microbiology::growth
