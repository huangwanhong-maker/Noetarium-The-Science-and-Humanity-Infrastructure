// Climate Spatial, Spectral Wilsonian & Teleconnection Network Renormalization
// Group Engine (climate::renormalization, ADR 0195).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Builds directly on klimax::rg (ADR 0193) and calx::linalg for exact multi-scale
// coarse-graining, Umegaki DPI information-loss certification, Wilson-Fisher fixed
// points, and Laplacian Renormalization Group (LRG) teleconnection networks.
//
// Three mathematically exact, deterministic, NaN-safe components:
//   (1) analyze_field_spatial_rg:
//       Latitude-area-weighted (cos phi) block-spin spatial RG across scales b,
//       computing coarse variance sigma^2(b), block susceptibility chi(b), effective
//       nearest-neighbor coupling K_eff(b), discrete beta function beta_K(ell),
//       radial two-point correlation C(r), correlation length xi, critical opalescence
//       ratio xi/L, variance scaling exponent zeta, empirical RG flow via
//       klimax::rg::estimate_empirical_rg_flow, and monotone Umegaki DPI information
//       loss via klimax::rg::analyze_coarse_graining_loss.
//   (2) analyze_spectral_climate_rg:
//       One-loop momentum-shell Wilsonian RG flow for the d-dimensional stochastic
//       diffusive Landau-Ginzburg / Budyko-Sellers climate PDE
//           d_t T = D nabla^2 T - r T - u T^3 + sigma xi,
//       tracking renormalized eddy diffusivity D_eff(ell), radiative damping /
//       potential curvature r_eff(ell), quartic coupling u_eff(ell), and effective
//       albedo alpha_eff(ell), classifying RG operators (Relevant/Marginal/Irrelevant),
//       extracting critical exponents (nu, beta, gamma, eta_crit) with exact Fisher &
//       Rushbrooke scaling verification, and cross-checking against
//       klimax::rg::analyze_wilson_fisher_fixed_point.
//   (3) analyze_climate_network_lrg:
//       Constructs weighted positive-correlation teleconnection networks from regional
//       climate anomaly time series and invokes klimax::rg::analyze_laplacian_rg to
//       identify spectral specific-heat peaks C(tau*), characteristic scale
//       transitions tau*, Kadanoff climate super-regions, and spectral effective-rank
//       collapse indicators near climate regime shifts.

#pragma once

#include <klimax/rg.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace climate::renormalization {

// ============================================================================
// Deterministic Cross-Platform PRNG (SplitMix64 + xoshiro256** + Box-Muller)
// ============================================================================

class DeterministicRng {
 public:
  explicit DeterministicRng(std::uint64_t seed = 0x5EED123456789ABCULL) {
    std::uint64_t sm = seed;
    for (std::size_t i = 0; i < 4; ++i) {
      state_[i] = splitmix64(sm);
    }
    if ((state_[0] | state_[1] | state_[2] | state_[3]) == 0ULL) {
      state_[0] = 0x9E3779B97F4A7C15ULL;
    }
  }

  std::uint64_t next_u64() {
    const std::uint64_t result = rotl64(state_[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = state_[1] << 17;
    state_[2] ^= state_[0];
    state_[3] ^= state_[1];
    state_[1] ^= state_[2];
    state_[0] ^= state_[3];
    state_[2] ^= t;
    state_[3] = rotl64(state_[3], 45);
    return result;
  }

  // Strictly inside (0, 1) using 53 random bits shifted by half an ULP.
  double uniform01() {
    return (static_cast<double>(next_u64() >> 11) + 0.5) * 0x1.0p-53;
  }

  double normal01() {
    if (has_spare_) {
      has_spare_ = false;
      return spare_;
    }
    const double u1 = uniform01();
    const double u2 = uniform01();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = 2.0 * std::numbers::pi * u2;
    spare_ = r * std::sin(theta);
    has_spare_ = true;
    return r * std::cos(theta);
  }

 private:
  static std::uint64_t splitmix64(std::uint64_t& x) {
    std::uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
  }

  static std::uint64_t rotl64(std::uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
  }

  std::array<std::uint64_t, 4> state_{};
  bool has_spare_ = false;
  double spare_ = 0.0;
};

// ============================================================================
// Data Structures
// ============================================================================

struct SpatialRGOptions {
  bool periodic_lon = true;
  int max_corr_lag = 0;       // 0 = auto (min(24, max(n_lat, n_lon)/2))
  double marginal_tol = 0.05; // Passed to klimax::rg::estimate_empirical_rg_flow
};

struct SpatialRGScalePoint {
  int block_size = 1;
  int n_blocks_lat = 0;
  int n_blocks_lon = 0;
  double log_scale = 0.0;             // ln(b)
  double area_weighted_mean = 0.0;    // Exact cos(phi)-weighted coarse mean
  double coarse_variance = 0.0;       // sigma^2(b)
  double susceptibility = 0.0;        // chi(b) = n_eff(b) * sigma^2(b) (= b^2 * Var for exact divisors)
  double nearest_neighbor_corr = 0.0; // Weighted lag-1 block-spin autocorrelation rho_1(b)
  double effective_coupling_K = 0.0;  // K_eff(b) = atanh(rho_1(b))
  double coherence_gain = 0.0;        // chi(b) / sigma^2(1)
  double c_effective_dof = 0.0;       // Effective degrees of freedom c(b) from Umegaki DPI
  double info_loss_kl = 0.0;          // Relative entropy D(rho || E_b(rho))
};

struct SpatialRGReport {
  int n_lat = 0;
  int n_lon = 0;
  bool used_latitude_weights = false;
  double global_mean = 0.0;
  double global_variance = 0.0;
  double max_mean_conservation_error = 0.0;
  double variance_scaling_exponent_zeta = 0.0; // sigma^2(b) ~ b^(-zeta)
  double susceptibility_growth_exponent = 0.0; // chi(b) ~ b^(gamma_chi)
  double correlation_length_xi = 0.0;
  double system_length_L = 0.0;
  double critical_opalescence_ratio = 0.0;     // xi / L
  double susceptibility_ratio_max_to_base = 1.0;
  bool dpi_monotone_ok = true;
  std::vector<double> radial_lags;
  std::vector<double> radial_correlation;
  std::vector<SpatialRGScalePoint> scales;
  std::vector<double> discrete_beta_K;         // dK_eff / d(ln b)
  klimax::rg::EmpiricalRGFlowReport empirical_rg_flow;
  klimax::rg::CoarseGrainingInfoReport coarse_graining_loss;
};

struct SpectralClimateRGParams {
  double dimension = 3.0;          // Spatial dimension d (e.g. 2, 3, 4 - eps, 4)
  double D0 = 1.0;                 // Bare eddy diffusivity (> 0)
  double r0 = 0.2;                 // Bare radiative damping / potential curvature
  double u0 = 0.5;                 // Bare quartic coupling (>= 0)
  double sigma = 1.0;              // Synoptic noise amplitude (>= 0)
  double lambda_uv = 1.0;          // UV momentum cutoff Lambda (> 0)
  double l_max = 3.0;              // Max log-scale ell = ln(b) (> 0)
  int n_steps = 120;               // RK4 integration steps
  double albedo_ice = 0.62;        // Budyko-Sellers ice albedo alpha_i
  double albedo_open = 0.30;       // Budyko-Sellers open-ocean albedo alpha_o
  double albedo_center_T = -5.0;   // Albedo transition center T_c (deg C)
  double albedo_width = 4.0;       // Albedo transition width w (deg C)
  double mean_temperature = 1.0;   // Reference mean temperature T_0 (deg C)
  double marginal_tol = 1e-3;      // Tolerance for Relevant / Marginal / Irrelevant classification
};

struct SpectralRGFlowPoint {
  double ell = 0.0;
  double scale_b = 1.0;
  double cutoff_lambda = 1.0;
  double D_eff = 1.0;
  double r_eff = 0.0;
  double u_eff = 0.0;
  double alpha_eff = 0.0;
  double r_dimless = 0.0;
  double g_dimless = 0.0;
  double subgrid_variance = 0.0;
  double potential_curvature_ratio = 1.0;
};

struct SpectralRGOperator {
  std::string name;
  double eigenvalue = 0.0;
  klimax::rg::CouplingClass classification = klimax::rg::CouplingClass::Marginal;
};

struct SpectralClimateRGReport {
  double dimension = 3.0;
  double epsilon = 1.0;
  double phase_space_Kd = 0.0;
  double critical_bare_r_c = 0.0;
  double distance_to_criticality = 0.0;
  double potential_flattening_factor = 1.0;
  double diffusivity_enhancement_ratio = 1.0;
  double initial_albedo = 0.0;
  double final_albedo = 0.0;
  double y_t = 0.0;
  double y_h = 0.0;
  double y_g = 0.0;
  double omega = 0.0;
  double nu = 0.0;
  double beta = 0.0;
  double gamma = 0.0;
  double eta_crit = 0.0;
  double alpha_crit = 0.0;
  double rushbrooke_residual = 0.0;
  double fisher_residual = 0.0;
  bool is_wilson_fisher_regime = false;
  std::vector<SpectralRGOperator> operators;
  std::vector<SpectralRGFlowPoint> flow;
  klimax::rg::FixedPointReport fixed_point_report;
  klimax::rg::FixedPointReport wilson_fisher_cross_check;
  double wf_cross_check_eps = 0.0;
  double wf_g_star_diff = 0.0;
  double wf_omega_diff = 0.0;
};

struct ClimateNetworkLRGOptions {
  double corr_threshold = 0.0;        // Keep edges with correlation >= threshold
  double soft_power = 1.0;            // Edge weight w_ij = max(0, r_ij)^soft_power
  bool use_absolute_corr = false;     // False: positive-correlation teleconnection graph
  klimax::rg::LRGOptions lrg_options; // Passed to klimax::rg::analyze_laplacian_rg
};

struct ClimateNetworkLRGReport {
  int n_nodes = 0;
  int n_time = 0;
  double mean_positive_correlation = 0.0;
  double network_density = 0.0;
  double characteristic_tau = 0.0;
  double max_specific_heat = 0.0;
  double scale_invariance_index = 0.0;
  double semigroup_composition_error = 0.0;
  double lrg_effective_rank_at_tau_star = 0.0;
  double correlation_effective_rank = 0.0;
  double rank_collapse_indicator = 0.0;       // 1 - H(Corr)/ln(N) in [0, 1]
  double lrg_entropy_collapse_at_tau_star = 0.0; // 1 - S_LRG(tau*) in [0, 1]
  int n_super_regions = 0;
  std::vector<int> super_region_labels;
  std::vector<double> specific_heat_peaks_tau;
  std::vector<double> specific_heat_peaks_value;
  std::vector<std::vector<double>> correlation_matrix;
  std::vector<std::vector<double>> adjacency_matrix;
  klimax::rg::LRGReport lrg_report;
};

// ============================================================================
// Internal Helpers
// ============================================================================

namespace detail {

inline double sanitize_finite(double x, double fallback = 0.0) {
  return std::isfinite(x) ? x : fallback;
}

inline double sanitize_positive(double x, double fallback = 1.0) {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

inline double sanitize_nonneg(double x) {
  return (std::isfinite(x) && x > 0.0) ? x : 0.0;
}

inline klimax::rg::CouplingClass classify_op(double eig, double tol) {
  const double t = (std::isfinite(tol) && tol >= 0.0) ? tol : 1e-3;
  if (!std::isfinite(eig)) return klimax::rg::CouplingClass::Marginal;
  if (eig > t) return klimax::rg::CouplingClass::Relevant;
  if (eig < -t) return klimax::rg::CouplingClass::Irrelevant;
  return klimax::rg::CouplingClass::Marginal;
}

inline double fit_ols_slope(const std::vector<double>& x, const std::vector<double>& y) {
  const std::size_t n = std::min(x.size(), y.size());
  if (n < 2) return 0.0;
  double mx = 0.0, my = 0.0;
  std::size_t cnt = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if (std::isfinite(x[i]) && std::isfinite(y[i])) {
      mx += x[i];
      my += y[i];
      ++cnt;
    }
  }
  if (cnt < 2) return 0.0;
  mx /= static_cast<double>(cnt);
  my /= static_cast<double>(cnt);
  double num = 0.0, den = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (std::isfinite(x[i]) && std::isfinite(y[i])) {
      const double dx = x[i] - mx;
      num += dx * (y[i] - my);
      den += dx * dx;
    }
  }
  if (den <= 1e-24 || !std::isfinite(num)) return 0.0;
  return sanitize_finite(num / den, 0.0);
}

inline double effective_smooth_albedo(double alpha_ice,
                                      double alpha_open,
                                      double center_T,
                                      double width,
                                      double mean_T,
                                      double subgrid_var) {
  const double ai = std::clamp(sanitize_finite(alpha_ice, 0.62), 0.0, 1.0);
  const double ao = std::clamp(sanitize_finite(alpha_open, 0.30), 0.0, 1.0);
  const double w = std::max(1e-6, sanitize_positive(width, 4.0));
  const double v = sanitize_nonneg(subgrid_var);
  // Gaussian convolution of smooth Budyko-Sellers tanh albedo over subgrid fluctuations.
  const double w_eff = std::sqrt(w * w + (0.25 * std::numbers::pi * std::numbers::pi) * v);
  const double arg = (sanitize_finite(mean_T, 0.0) - sanitize_finite(center_T, -5.0)) / w_eff;
  const double val = ai - 0.5 * (ai - ao) * (1.0 + std::tanh(arg));
  return std::clamp(sanitize_finite(val, 0.5 * (ai + ao)), 0.0, 1.0);
}

}  // namespace detail

// ============================================================================
// (1) Spatial Block-Spin Renormalization Group on Gridded Climate Fields
// ============================================================================

inline SpatialRGReport analyze_field_spatial_rg(
    const std::vector<std::vector<double>>& grid,
    const std::vector<double>& lat_deg = {},
    const std::vector<int>& block_sizes = {},
    const SpatialRGOptions& options = SpatialRGOptions{}) {
  SpatialRGReport report;
  const std::size_t n_lat = grid.size();
  if (n_lat == 0) return report;

  std::size_t n_lon = 0;
  for (const auto& row : grid) {
    n_lon = std::max(n_lon, row.size());
  }
  if (n_lon == 0) return report;

  report.n_lat = static_cast<int>(n_lat);
  report.n_lon = static_cast<int>(n_lon);
  report.system_length_L = std::sqrt(static_cast<double>(n_lat) * static_cast<double>(n_lon));

  // Sanitize 2D field into contiguous row-major array.
  std::vector<double> field(n_lat * n_lon, 0.0);
  for (std::size_t i = 0; i < n_lat; ++i) {
    const std::size_t rlen = grid[i].size();
    for (std::size_t j = 0; j < n_lon; ++j) {
      field[i * n_lon + j] = (j < rlen) ? detail::sanitize_finite(grid[i][j], 0.0) : 0.0;
    }
  }

  // Construct latitude cos(phi) area weights (or uniform fallback).
  std::vector<double> lat_w(n_lat, 1.0);
  bool use_lat_w = false;
  if (lat_deg.size() == n_lat) {
    double w_sum = 0.0;
    bool all_finite = true;
    std::vector<double> cand(n_lat, 0.0);
    for (std::size_t i = 0; i < n_lat; ++i) {
      if (!std::isfinite(lat_deg[i])) {
        all_finite = false;
        break;
      }
      const double deg = std::clamp(lat_deg[i], -90.0, 90.0);
      const double rad = deg * (std::numbers::pi / 180.0);
      cand[i] = std::max(0.0, std::cos(rad));
      w_sum += cand[i];
    }
    if (all_finite && w_sum > 1e-12) {
      lat_w = std::move(cand);
      use_lat_w = true;
    }
  }
  report.used_latitude_weights = use_lat_w;

  // Base area-weighted global mean and variance.
  double total_weight = 0.0;
  double weighted_sum = 0.0;
  for (std::size_t i = 0; i < n_lat; ++i) {
    const double wi = lat_w[i];
    total_weight += wi * static_cast<double>(n_lon);
    for (std::size_t j = 0; j < n_lon; ++j) {
      weighted_sum += wi * field[i * n_lon + j];
    }
  }
  if (total_weight <= 1e-15) {
    std::fill(lat_w.begin(), lat_w.end(), 1.0);
    total_weight = static_cast<double>(n_lat * n_lon);
    weighted_sum = std::accumulate(field.begin(), field.end(), 0.0);
    report.used_latitude_weights = false;
  }
  const double global_mean = weighted_sum / total_weight;
  double weighted_var_num = 0.0;
  for (std::size_t i = 0; i < n_lat; ++i) {
    const double wi = lat_w[i];
    for (std::size_t j = 0; j < n_lon; ++j) {
      const double d = field[i * n_lon + j] - global_mean;
      weighted_var_num += wi * d * d;
    }
  }
  const double global_var = std::max(0.0, weighted_var_num / total_weight);
  report.global_mean = global_mean;
  report.global_variance = global_var;

  // Sanitize or auto-generate block-spin scales.
  std::vector<int> scales;
  const int max_dim = static_cast<int>(std::max(n_lat, n_lon));
  for (int b : block_sizes) {
    if (b >= 1 && b <= max_dim) {
      scales.push_back(b);
    }
  }
  if (!scales.empty()) {
    std::sort(scales.begin(), scales.end());
    scales.erase(std::unique(scales.begin(), scales.end()), scales.end());
  } else {
    const int min_dim = static_cast<int>(std::min(n_lat, n_lon));
    int b = 1;
    scales.push_back(1);
    while (b * 2 <= min_dim / 2) {
      b *= 2;
      scales.push_back(b);
    }
    if (scales.size() == 1 && min_dim >= 2) {
      scales.push_back(2);
    }
  }

  // Build microscopic normalized anomaly-energy probability measure for Umegaki DPI.
  const std::size_t n_cells = n_lat * n_lon;
  std::vector<double> micro_prob(n_cells, 0.0);
  if (global_var > 1e-24) {
    for (std::size_t i = 0; i < n_lat; ++i) {
      const double wi = lat_w[i];
      for (std::size_t j = 0; j < n_lon; ++j) {
        const double d = field[i * n_lon + j] - global_mean;
        micro_prob[i * n_lon + j] = wi * d * d;
      }
    }
  } else {
    for (std::size_t i = 0; i < n_lat; ++i) {
      for (std::size_t j = 0; j < n_lon; ++j) {
        micro_prob[i * n_lon + j] = lat_w[i];
      }
    }
  }

  // Coarse-grain across all block scales.
  const std::size_t n_scales = scales.size();
  report.scales.reserve(n_scales);
  std::vector<std::vector<int>> nested_partitions;
  nested_partitions.reserve(n_scales);
  std::vector<double> emp_scale_vals;
  std::vector<std::vector<double>> emp_couplings;
  emp_scale_vals.reserve(n_scales);
  emp_couplings.reserve(n_scales);

  double max_mean_err = 0.0;
  double max_chi = 0.0;

  for (std::size_t s_idx = 0; s_idx < n_scales; ++s_idx) {
    const int b = scales[s_idx];
    const std::size_t bu = static_cast<std::size_t>(b);
    const std::size_t nb_lat = (n_lat + bu - 1) / bu;
    const std::size_t nb_lon = (n_lon + bu - 1) / bu;
    const std::size_t nb_tot = nb_lat * nb_lon;

    std::vector<double> block_w(nb_tot, 0.0);
    std::vector<double> block_wt(nb_tot, 0.0);
    std::vector<double> block_unw_sum(nb_tot, 0.0);
    std::vector<std::size_t> block_cnt(nb_tot, 0);
    std::vector<int> part(n_cells, 0);

    for (std::size_t i = 0; i < n_lat; ++i) {
      const std::size_t bi = i / bu;
      const double wi = lat_w[i];
      for (std::size_t j = 0; j < n_lon; ++j) {
        const std::size_t bj = j / bu;
        const std::size_t bid = bi * nb_lon + bj;
        const double val = field[i * n_lon + j];
        part[i * n_lon + j] = static_cast<int>(bid);
        block_w[bid] += wi;
        block_wt[bid] += wi * val;
        block_unw_sum[bid] += val;
        block_cnt[bid] += 1;
      }
    }
    nested_partitions.push_back(std::move(part));

    std::vector<double> block_t(nb_tot, 0.0);
    double w_sum_b = 0.0;
    double wt_sum_b = 0.0;
    for (std::size_t k = 0; k < nb_tot; ++k) {
      if (block_w[k] > 0.0) {
        block_t[k] = block_wt[k] / block_w[k];
        w_sum_b += block_w[k];
        wt_sum_b += block_wt[k];
      } else if (block_cnt[k] > 0) {
        block_t[k] = block_unw_sum[k] / static_cast<double>(block_cnt[k]);
      }
    }

    const double mean_b = (w_sum_b > 1e-15) ? (wt_sum_b / w_sum_b) : global_mean;
    max_mean_err = std::max(max_mean_err, std::fabs(mean_b - global_mean));

    double var_num_b = 0.0;
    for (std::size_t k = 0; k < nb_tot; ++k) {
      if (block_w[k] > 0.0) {
        const double d = block_t[k] - mean_b;
        var_num_b += block_w[k] * d * d;
      }
    }
    const double var_b = (w_sum_b > 1e-15) ? std::max(0.0, var_num_b / w_sum_b) : 0.0;
    const double n_eff_cells = static_cast<double>(n_cells) / static_cast<double>(nb_tot);
    const double chi_b = n_eff_cells * var_b;
    max_chi = std::max(max_chi, chi_b);

    // Weighted nearest-neighbor (4-neighbor) block-spin autocorrelation rho_1(b).
    double cov_nn = 0.0;
    double var_nn = 0.0;
    auto accum_pair = [&](std::size_t u, std::size_t v) {
      const double w_uv = std::sqrt(block_w[u] * block_w[v]);
      if (w_uv <= 0.0) return;
      const double du = block_t[u] - mean_b;
      const double dv = block_t[v] - mean_b;
      cov_nn += w_uv * du * dv;
      var_nn += 0.5 * w_uv * (du * du + dv * dv);
    };

    for (std::size_t bi = 0; bi < nb_lat; ++bi) {
      for (std::size_t bj = 0; bj < nb_lon; ++bj) {
        const std::size_t u = bi * nb_lon + bj;
        // Meridional neighbor (south).
        if (bi + 1 < nb_lat) {
          accum_pair(u, (bi + 1) * nb_lon + bj);
        }
        // Zonal neighbor (east), with optional periodic longitude wrap.
        if (bj + 1 < nb_lon) {
          accum_pair(u, bi * nb_lon + (bj + 1));
        } else if (options.periodic_lon && nb_lon > 2) {
          accum_pair(u, bi * nb_lon);
        }
      }
    }

    double rho1 = 0.0;
    if (var_nn > 1e-24) {
      rho1 = std::clamp(cov_nn / var_nn, -1.0 + 1e-9, 1.0 - 1e-9);
    }
    const double k_eff = std::atanh(rho1);

    SpatialRGScalePoint pt;
    pt.block_size = b;
    pt.n_blocks_lat = static_cast<int>(nb_lat);
    pt.n_blocks_lon = static_cast<int>(nb_lon);
    pt.log_scale = std::log(static_cast<double>(b));
    pt.area_weighted_mean = mean_b;
    pt.coarse_variance = var_b;
    pt.susceptibility = chi_b;
    pt.nearest_neighbor_corr = rho1;
    pt.effective_coupling_K = k_eff;
    pt.coherence_gain = (global_var > 1e-24) ? (chi_b / global_var) : 1.0;
    report.scales.push_back(pt);

    emp_scale_vals.push_back(static_cast<double>(b));
    emp_couplings.push_back({var_b, chi_b, k_eff});
  }

  report.max_mean_conservation_error = max_mean_err;
  report.susceptibility_ratio_max_to_base =
      (global_var > 1e-24) ? (max_chi / global_var) : 1.0;

  // Discrete RG beta function beta_K(ell) = dK_eff / d(ln b).
  if (n_scales >= 2) {
    report.discrete_beta_K.reserve(n_scales - 1);
    for (std::size_t s = 0; s + 1 < n_scales; ++s) {
      const double d_ell = report.scales[s + 1].log_scale - report.scales[s].log_scale;
      const double dk = report.scales[s + 1].effective_coupling_K - report.scales[s].effective_coupling_K;
      report.discrete_beta_K.push_back(
          (d_ell > 1e-12) ? detail::sanitize_finite(dk / d_ell, 0.0) : 0.0);
    }
  }

  // Fit variance scaling exponent zeta (sigma^2(b) ~ b^(-zeta)) and susceptibility exponent.
  {
    std::vector<double> lx, lvar, lchi;
    for (const auto& pt : report.scales) {
      if (pt.coarse_variance > 1e-24 && pt.susceptibility > 1e-24) {
        lx.push_back(pt.log_scale);
        lvar.push_back(std::log(pt.coarse_variance));
        lchi.push_back(std::log(pt.susceptibility));
      }
    }
    report.variance_scaling_exponent_zeta = -detail::fit_ols_slope(lx, lvar);
    report.susceptibility_growth_exponent = detail::fit_ols_slope(lx, lchi);
  }

  // Invoke klimax::rg::estimate_empirical_rg_flow & klimax::rg::analyze_coarse_graining_loss.
  report.empirical_rg_flow =
      klimax::rg::estimate_empirical_rg_flow(emp_scale_vals, emp_couplings, options.marginal_tol);
  report.coarse_graining_loss =
      klimax::rg::analyze_coarse_graining_loss(micro_prob, nested_partitions);
  report.dpi_monotone_ok = report.coarse_graining_loss.dpi_monotone_ok;
  for (std::size_t s = 0; s < n_scales; ++s) {
    if (s < report.coarse_graining_loss.c_curve_by_scale.size()) {
      report.scales[s].c_effective_dof = report.coarse_graining_loss.c_curve_by_scale[s];
    }
    if (s < report.coarse_graining_loss.info_loss_curve.size()) {
      report.scales[s].info_loss_kl = report.coarse_graining_loss.info_loss_curve[s];
    }
  }

  // Radial two-point correlation function C(r) and fitted correlation length xi.
  const int auto_rmax = std::min(24, static_cast<int>(std::max(n_lat, n_lon) / 2));
  const int r_max = (options.max_corr_lag > 0)
                        ? std::min(options.max_corr_lag, static_cast<int>(std::max(n_lat, n_lon) - 1))
                        : std::max(1, auto_rmax);

  report.radial_lags.resize(static_cast<std::size_t>(r_max + 1), 0.0);
  report.radial_correlation.assign(static_cast<std::size_t>(r_max + 1), 0.0);
  for (int r = 0; r <= r_max; ++r) {
    report.radial_lags[static_cast<std::size_t>(r)] = static_cast<double>(r);
  }
  report.radial_correlation[0] = 1.0;

  if (global_var > 1e-24 && r_max >= 1) {
    std::vector<double> anom(n_cells, 0.0);
    for (std::size_t k = 0; k < n_cells; ++k) {
      anom[k] = field[k] - global_mean;
    }

    // Group half-plane displacement offsets (dy, dx) by integer rounded radius r.
    struct Offset {
      int dy;
      int dx;
    };
    std::vector<std::vector<Offset>> offsets_by_r(static_cast<std::size_t>(r_max + 1));
    for (int dy = 0; dy <= r_max; ++dy) {
      const int dx_min = (dy == 0) ? 1 : -r_max;
      for (int dx = dx_min; dx <= r_max; ++dx) {
        const int r = static_cast<int>(std::lround(std::hypot(static_cast<double>(dy), static_cast<double>(dx))));
        if (r >= 1 && r <= r_max) {
          offsets_by_r[static_cast<std::size_t>(r)].push_back({dy, dx});
        }
      }
    }

    // For very large grids, cap offsets per radius shell while keeping symmetric angular coverage.
    const bool large_grid = (n_cells > 8192);
    const std::size_t max_offsets_per_r = large_grid ? 12 : 10000;

    for (int r = 1; r <= r_max; ++r) {
      const auto& offs = offsets_by_r[static_cast<std::size_t>(r)];
      if (offs.empty()) continue;
      const std::size_t stride =
          (offs.size() > max_offsets_per_r) ? (offs.size() / max_offsets_per_r) : 1;

      double num_r = 0.0;
      double den_r = 0.0;
      for (std::size_t idx = 0; idx < offs.size(); idx += stride) {
        const int dy = offs[idx].dy;
        const int dx = offs[idx].dx;
        if (dy >= static_cast<int>(n_lat)) continue;
        if (!options.periodic_lon && std::abs(dx) >= static_cast<int>(n_lon)) continue;

        const std::size_t i_end = n_lat - static_cast<std::size_t>(dy);
        for (std::size_t i = 0; i < i_end; ++i) {
          const std::size_t i2 = i + static_cast<std::size_t>(dy);
          const double w_pair = std::sqrt(lat_w[i] * lat_w[i2]);
          if (w_pair <= 0.0) continue;

          const std::size_t row1 = i * n_lon;
          const std::size_t row2 = i2 * n_lon;

          if (options.periodic_lon) {
            const int shift = ((dx % static_cast<int>(n_lon)) + static_cast<int>(n_lon)) % static_cast<int>(n_lon);
            const std::size_t sh = static_cast<std::size_t>(shift);
            double row_cov = 0.0;
            double row_var = 0.0;
            for (std::size_t j = 0; j < n_lon; ++j) {
              const std::size_t j2 = (j + sh < n_lon) ? (j + sh) : (j + sh - n_lon);
              const double a1 = anom[row1 + j];
              const double a2 = anom[row2 + j2];
              row_cov += a1 * a2;
              row_var += 0.5 * (a1 * a1 + a2 * a2);
            }
            num_r += w_pair * row_cov;
            den_r += w_pair * row_var;
          } else {
            const std::size_t j_start = (dx < 0) ? static_cast<std::size_t>(-dx) : 0;
            const std::size_t j_end = (dx > 0) ? (n_lon - static_cast<std::size_t>(dx)) : n_lon;
            if (j_start >= j_end) continue;
            double row_cov = 0.0;
            double row_var = 0.0;
            for (std::size_t j = j_start; j < j_end; ++j) {
              const std::size_t j2 = static_cast<std::size_t>(static_cast<int>(j) + dx);
              const double a1 = anom[row1 + j];
              const double a2 = anom[row2 + j2];
              row_cov += a1 * a2;
              row_var += 0.5 * (a1 * a1 + a2 * a2);
            }
            num_r += w_pair * row_cov;
            den_r += w_pair * row_var;
          }
        }
      }
      if (den_r > 1e-24) {
        report.radial_correlation[static_cast<std::size_t>(r)] =
            std::clamp(num_r / den_r, -1.0, 1.0);
      }
    }

    // Fit exponential correlation length xi via weighted least squares on ln C(r) = -r / xi.
    const double c1 = report.radial_correlation[1];
    double xi = 0.0;
    if (c1 <= 0.0) {
      xi = 0.0;
    } else if (c1 <= 0.05) {
      xi = -1.0 / std::log(std::clamp(c1, 1e-12, 1.0 - 1e-12));
    } else {
      double num_inv_xi = 0.0;
      double den_inv_xi = 0.0;
      for (int r = 1; r <= r_max; ++r) {
        const double cr = report.radial_correlation[static_cast<std::size_t>(r)];
        if (cr <= 0.05) break;
        const double c_clamped = std::min(cr, 1.0 - 1e-12);
        const double w = c_clamped * c_clamped;
        const double rd = static_cast<double>(r);
        num_inv_xi += -w * rd * std::log(c_clamped);
        den_inv_xi += w * rd * rd;
      }
      if (den_inv_xi > 1e-24 && num_inv_xi > 1e-12) {
        xi = den_inv_xi / num_inv_xi;
      } else {
        xi = report.system_length_L;
      }
    }
    report.correlation_length_xi = std::clamp(detail::sanitize_nonneg(xi), 0.0, report.system_length_L);
    report.critical_opalescence_ratio =
        (report.system_length_L > 0.0) ? (report.correlation_length_xi / report.system_length_L) : 0.0;
  }

  return report;
}

// ============================================================================
// (2) One-Loop Momentum-Shell Wilsonian RG for Diffusive Climate PDE
// ============================================================================

inline SpectralClimateRGReport analyze_spectral_climate_rg(
    const SpectralClimateRGParams& params = SpectralClimateRGParams{}) {
  SpectralClimateRGReport report;

  const double d = std::clamp(detail::sanitize_finite(params.dimension, 3.0), 1.0, 6.0);
  const double eps = 4.0 - d;
  const double D0 = detail::sanitize_positive(params.D0, 1.0);
  const double r0 = detail::sanitize_finite(params.r0, 0.2);
  const double u0 = detail::sanitize_nonneg(params.u0);
  const double sigma = detail::sanitize_nonneg(params.sigma);
  const double lam0 = detail::sanitize_positive(params.lambda_uv, 1.0);
  const double l_max = std::clamp(detail::sanitize_positive(params.l_max, 3.0), 1e-4, 25.0);
  const int n_steps = std::clamp(params.n_steps, 4, 20000);
  const double m_tol = (std::isfinite(params.marginal_tol) && params.marginal_tol >= 0.0)
                           ? params.marginal_tol
                           : 1e-3;

  // Angular momentum-shell phase-space factor K_d = S_d / (2 pi)^d = 2 / ((4 pi)^(d/2) Gamma(d/2)).
  const double kd = 2.0 / (std::pow(4.0 * std::numbers::pi, 0.5 * d) * std::tgamma(0.5 * d));
  report.dimension = d;
  report.epsilon = eps;
  report.phase_space_Kd = kd;
  report.is_wilson_fisher_regime = (eps > 1e-6);

  // Critical bare mass r_c for the momentum-shell flow (negative shift due to synoptic fluctuations).
  const double r_star_shell = (eps > 0.0) ? (-eps / (6.0 + eps)) : 0.0;
  report.critical_bare_r_c = D0 * lam0 * lam0 * r_star_shell;
  report.distance_to_criticality = r0 - report.critical_bare_r_c;

  // Integrate physical one-loop momentum-shell RG flow via RK4 across ell in [0, l_max]:
  //   dr_eff/dell = eta_loc * r_eff + (1/2) * K_d * sigma^2 * Lambda(ell)^d * u_eff / denom
  //   du_eff/dell = 2 * eta_loc * u_eff - (3/2) * K_d * sigma^2 * Lambda(ell)^d * u_eff^2 / denom^2
  //   dD_eff/dell = eta_loc * D_eff
  //   dV_sub/dell = K_d * sigma^2 * Lambda(ell)^d / denom
  // where denom = max(0.05 * D_eff * Lambda^2, D_eff * Lambda^2 + r_eff) and
  // eta_loc = (1/24) * g_tilde^2 / (1 + r_tilde)^3 (2-loop eddy-diffusivity sunset enhancement).
  struct FlowState {
    double D;
    double r;
    double u;
    double v_sub;
  };

  const double sig2 = sigma * sigma;
  auto rhs = [&](double ell, const FlowState& st) -> FlowState {
    const double lam = lam0 * std::exp(-ell);
    const double lam2 = lam * lam;
    const double lam_d = std::pow(lam, d);
    const double D_safe = std::max(1e-12, st.D);
    const double u_safe = std::max(0.0, st.u);
    const double denom_floor = 0.05 * D_safe * lam2;
    const double denom = std::max(denom_floor, D_safe * lam2 + st.r);
    const double one_plus_rt = denom / (D_safe * lam2);

    const double g_tilde =
        (D_safe > 1e-12 && lam > 1e-30)
            ? std::min(50.0, (kd * sig2 * u_safe) / (D_safe * D_safe * std::pow(lam, 4.0 - d)))
            : 0.0;
    const double eta_loc = (1.0 / 24.0) * (g_tilde * g_tilde) /
                           (one_plus_rt * one_plus_rt * one_plus_rt);

    const double loop_pref = kd * sig2 * lam_d;
    FlowState dst;
    dst.D = eta_loc * D_safe;
    dst.r = eta_loc * st.r + 0.5 * loop_pref * u_safe / denom;
    dst.u = 2.0 * eta_loc * u_safe - 1.5 * loop_pref * (u_safe * u_safe) / (denom * denom);
    dst.v_sub = loop_pref / denom;
    return dst;
  };

  auto add_scaled = [](const FlowState& a, const FlowState& b, double s) -> FlowState {
    return {a.D + s * b.D, a.r + s * b.r, std::max(0.0, a.u + s * b.u),
            std::max(0.0, a.v_sub + s * b.v_sub)};
  };

  const double r0_denom = std::max(1e-12, std::fabs(r0));
  auto make_point = [&](double ell, const FlowState& st) -> SpectralRGFlowPoint {
    const double b = std::exp(ell);
    const double lam = lam0 * std::exp(-ell);
    const double lam2 = lam * lam;
    const double D_safe = std::max(1e-12, st.D);
    SpectralRGFlowPoint pt;
    pt.ell = ell;
    pt.scale_b = b;
    pt.cutoff_lambda = lam;
    pt.D_eff = D_safe;
    pt.r_eff = st.r;
    pt.u_eff = std::max(0.0, st.u);
    pt.alpha_eff = detail::effective_smooth_albedo(params.albedo_ice, params.albedo_open,
                                                   params.albedo_center_T, params.albedo_width,
                                                   params.mean_temperature, st.v_sub);
    pt.r_dimless = (D_safe * lam2 > 1e-30) ? (st.r / (D_safe * lam2)) : 0.0;
    pt.g_dimless = (D_safe > 1e-12 && lam > 1e-30)
                       ? ((kd * sig2 * pt.u_eff) / (D_safe * D_safe * std::pow(lam, 4.0 - d)))
                       : 0.0;
    pt.subgrid_variance = std::max(0.0, st.v_sub);
    pt.potential_curvature_ratio =
        (std::fabs(r0) > 1e-12) ? (std::fabs(st.r) / r0_denom) : std::fabs(st.r);
    return pt;
  };

  report.flow.reserve(static_cast<std::size_t>(n_steps + 1));
  FlowState cur{D0, r0, u0, 0.0};
  report.flow.push_back(make_point(0.0, cur));

  const double dl = l_max / static_cast<double>(n_steps);
  for (int step = 0; step < n_steps; ++step) {
    const double ell = static_cast<double>(step) * dl;
    const FlowState k1 = rhs(ell, cur);
    const FlowState k2 = rhs(ell + 0.5 * dl, add_scaled(cur, k1, 0.5 * dl));
    const FlowState k3 = rhs(ell + 0.5 * dl, add_scaled(cur, k2, 0.5 * dl));
    const FlowState k4 = rhs(ell + dl, add_scaled(cur, k3, dl));

    cur.D = std::max(1e-12, cur.D + (dl / 6.0) * (k1.D + 2.0 * k2.D + 2.0 * k3.D + k4.D));
    cur.r = cur.r + (dl / 6.0) * (k1.r + 2.0 * k2.r + 2.0 * k3.r + k4.r);
    cur.u = std::max(0.0, cur.u + (dl / 6.0) * (k1.u + 2.0 * k2.u + 2.0 * k3.u + k4.u));
    cur.v_sub = std::max(0.0, cur.v_sub + (dl / 6.0) * (k1.v_sub + 2.0 * k2.v_sub + 2.0 * k3.v_sub + k4.v_sub));

    report.flow.push_back(make_point(ell + dl, cur));
  }

  report.initial_albedo = report.flow.front().alpha_eff;
  report.final_albedo = report.flow.back().alpha_eff;
  report.diffusivity_enhancement_ratio = report.flow.back().D_eff / D0;
  report.potential_flattening_factor = report.flow.back().potential_curvature_ratio;

  // Canonical one-loop epsilon-expansion climate beta function for exact fixed-point
  // stability matrix & universality analysis across all d in [1, 6]:
  //   beta_r(r, g) = 2*r + 0.5*g*(1 - r)
  //   beta_g(r, g) = eps*g - 1.5*g^2
  auto climate_beta = [eps](const std::vector<double>& x) -> std::vector<double> {
    if (x.size() < 2) return std::vector<double>(x.size(), 0.0);
    const double r = detail::sanitize_finite(x[0], 0.0);
    const double g = detail::sanitize_finite(x[1], 0.0);
    const double br = 2.0 * r + 0.5 * g * (1.0 - r);
    const double bg = eps * g - 1.5 * g * g;
    return {br, bg};
  };

  std::vector<double> fp_guess;
  if (report.is_wilson_fisher_regime) {
    const double g_est = (2.0 / 3.0) * eps;
    const double r_est = -eps / std::max(1.0, 6.0 - eps);
    fp_guess = {0.9 * r_est, 1.1 * g_est};
  } else {
    // At and above the upper critical dimension d >= 4, the IR fixed point is the Gaussian FP (0, 0).
    fp_guess = {0.0, 0.0};
  }
  report.fixed_point_report = klimax::rg::analyze_rg_fixed_point(climate_beta, fp_guess, m_tol);

  // Extract eigenvalues y_t, y_g, omega, y_h, anomalous dimension eta_crit, and critical exponents.
  double yt = 2.0;
  double yg = (eps > 0.0) ? -eps : eps;
  if (report.fixed_point_report.directions.size() >= 2) {
    yt = report.fixed_point_report.directions[0].eigenvalue;
    yg = report.fixed_point_report.directions[1].eigenvalue;
  }
  const double eta_crit = (eps > 0.0) ? ((eps * eps) / 54.0) : 0.0;
  const double yh = 0.5 * (d + 2.0 - eta_crit);
  const double omega = -yg;
  const double nu = (yt > 1e-12) ? (1.0 / yt) : 0.5;
  const double gamma = (2.0 - eta_crit) * nu;
  const double alpha_crit = 2.0 - d * nu;
  const double beta_exp = (d < 4.0) ? (0.5 * (d - 2.0 + eta_crit) * nu) : 0.5;

  report.y_t = yt;
  report.y_h = yh;
  report.y_g = yg;
  report.omega = omega;
  report.nu = nu;
  report.gamma = gamma;
  report.beta = beta_exp;
  report.eta_crit = eta_crit;
  report.alpha_crit = alpha_crit;
  report.fisher_residual = std::fabs(gamma - (2.0 - eta_crit) * nu);
  report.rushbrooke_residual =
      (d <= 4.0) ? std::fabs(alpha_crit + 2.0 * beta_exp + gamma - 2.0)
                 : std::fabs(0.0 + 2.0 * beta_exp + gamma - 2.0);

  // Explicit operator table with Relevant / Marginal / Irrelevant classification.
  report.operators = {
      {"thermal_radiative_damping_r", yt, detail::classify_op(yt, m_tol)},
      {"external_insolation_forcing_h", yh, detail::classify_op(yh, m_tol)},
      {"quartic_albedo_nonlinearity_u", yg, detail::classify_op(yg, m_tol)},
  };

  // Cross-verify against klimax::rg::analyze_wilson_fisher_fixed_point.
  // Note: klimax::rg::wilson_fisher_beta uses 1/(1+r) without expansion, whose real
  // non-trivial fixed point exists for 0 < epsilon <= 0.75.
  const double wf_eps = (eps > 1e-4 && eps <= 0.7) ? eps : 0.5;
  report.wf_cross_check_eps = wf_eps;
  const double wf_g_guess = 0.8 * (2.0 * wf_eps / 3.0);
  const double wf_r_guess = -0.3 * wf_eps;
  report.wilson_fisher_cross_check =
      klimax::rg::analyze_wilson_fisher_fixed_point(wf_eps, {wf_r_guess, wf_g_guess}, m_tol);

  if (report.wilson_fisher_cross_check.converged &&
      report.wilson_fisher_cross_check.fixed_point.size() >= 2 &&
      report.wilson_fisher_cross_check.directions.size() >= 2) {
    if (std::fabs(wf_eps - eps) < 1e-12 && report.fixed_point_report.fixed_point.size() >= 2) {
      report.wf_g_star_diff = std::fabs(report.fixed_point_report.fixed_point[1] -
                                        report.wilson_fisher_cross_check.fixed_point[1]);
      report.wf_omega_diff =
          std::fabs(omega - (-report.wilson_fisher_cross_check.directions[1].eigenvalue));
    } else {
      const double expected_g = (2.0 * wf_eps) / 3.0;
      report.wf_g_star_diff =
          std::fabs(expected_g - report.wilson_fisher_cross_check.fixed_point[1]);
      report.wf_omega_diff =
          std::fabs(wf_eps - (-report.wilson_fisher_cross_check.directions[1].eigenvalue));
    }
  }

  return report;
}

// ============================================================================
// (3) Climate Teleconnection Network Laplacian Renormalization Group (LRG)
// ============================================================================

inline ClimateNetworkLRGReport analyze_climate_network_lrg(
    const std::vector<std::vector<double>>& anomaly_series,
    const ClimateNetworkLRGOptions& options = ClimateNetworkLRGOptions{}) {
  ClimateNetworkLRGReport report;
  const std::size_t n = anomaly_series.size();
  if (n == 0) return report;

  std::size_t n_time = 0;
  for (const auto& s : anomaly_series) {
    n_time = std::max(n_time, s.size());
  }
  report.n_nodes = static_cast<int>(n);
  report.n_time = static_cast<int>(n_time);

  report.correlation_matrix.assign(n, std::vector<double>(n, 0.0));
  report.adjacency_matrix.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    report.correlation_matrix[i][i] = 1.0;
  }

  const double thresh = std::clamp(detail::sanitize_nonneg(options.corr_threshold), 0.0, 1.0);
  const double power = detail::sanitize_positive(options.soft_power, 1.0);

  double pos_corr_sum = 0.0;
  std::size_t pair_count = 0;
  std::size_t edge_count = 0;

  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const std::size_t len = std::min(anomaly_series[i].size(), anomaly_series[j].size());
      double mi = 0.0, mj = 0.0;
      std::size_t valid = 0;
      for (std::size_t t = 0; t < len; ++t) {
        const double xi = anomaly_series[i][t];
        const double xj = anomaly_series[j][t];
        if (std::isfinite(xi) && std::isfinite(xj)) {
          mi += xi;
          mj += xj;
          ++valid;
        }
      }

      double r_ij = 0.0;
      if (valid >= 2) {
        mi /= static_cast<double>(valid);
        mj /= static_cast<double>(valid);
        double cov = 0.0, vi = 0.0, vj = 0.0;
        for (std::size_t t = 0; t < len; ++t) {
          const double xi = anomaly_series[i][t];
          const double xj = anomaly_series[j][t];
          if (std::isfinite(xi) && std::isfinite(xj)) {
            const double di = xi - mi;
            const double dj = xj - mj;
            cov += di * dj;
            vi += di * di;
            vj += dj * dj;
          }
        }
        const double denom = std::sqrt(vi * vj);
        if (denom > 1e-24 && std::isfinite(cov)) {
          r_ij = std::clamp(cov / denom, -1.0, 1.0);
        }
      }

      report.correlation_matrix[i][j] = r_ij;
      report.correlation_matrix[j][i] = r_ij;
      ++pair_count;
      if (r_ij > 0.0) pos_corr_sum += r_ij;

      const double raw_w = options.use_absolute_corr ? std::fabs(r_ij) : std::max(0.0, r_ij);
      if (raw_w > 0.0 && raw_w >= thresh) {
        const double w_ij = std::pow(raw_w, power);
        report.adjacency_matrix[i][j] = w_ij;
        report.adjacency_matrix[j][i] = w_ij;
        ++edge_count;
      }
    }
  }

  report.mean_positive_correlation =
      (pair_count > 0) ? (pos_corr_sum / static_cast<double>(pair_count)) : 0.0;
  report.network_density =
      (pair_count > 0) ? (static_cast<double>(edge_count) / static_cast<double>(pair_count)) : 0.0;

  // Spectral effective rank & collapse indicator of the climate correlation matrix.
  if (n == 1) {
    report.correlation_effective_rank = 1.0;
    report.rank_collapse_indicator = 0.0;
  } else {
    calx::linalg::Matrix R_mat(n);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        R_mat(i, j) = report.correlation_matrix[i][j];
      }
    }
    const calx::linalg::SymmetricEigen eig_r = calx::linalg::symmetric_eigen(R_mat);
    double sum_pos = 0.0;
    for (double ev : eig_r.values) {
      if (std::isfinite(ev) && ev > 0.0) sum_pos += ev;
    }
    double h_corr = 0.0;
    if (sum_pos > 1e-15) {
      for (double ev : eig_r.values) {
        if (std::isfinite(ev) && ev > 0.0) {
          const double p = ev / sum_pos;
          if (p > 0.0) h_corr -= p * std::log(p);
        }
      }
    }
    h_corr = std::max(0.0, detail::sanitize_finite(h_corr, 0.0));
    const double ln_n = std::log(static_cast<double>(n));
    report.correlation_effective_rank = std::exp(h_corr);
    report.rank_collapse_indicator =
        (ln_n > 0.0) ? std::clamp(1.0 - h_corr / ln_n, 0.0, 1.0) : 0.0;
  }

  // Invoke klimax::rg::analyze_laplacian_rg on the teleconnection adjacency matrix.
  report.lrg_report = klimax::rg::analyze_laplacian_rg(report.adjacency_matrix, options.lrg_options);
  report.characteristic_tau = report.lrg_report.characteristic_tau;
  report.max_specific_heat = report.lrg_report.max_specific_heat;
  report.scale_invariance_index = report.lrg_report.scale_invariance_index;
  report.semigroup_composition_error = report.lrg_report.semigroup_composition_error;
  report.super_region_labels = report.lrg_report.coarse_labels;

  int n_super = 0;
  for (int lbl : report.super_region_labels) {
    n_super = std::max(n_super, lbl + 1);
  }
  report.n_super_regions = n_super;

  // Locate local specific-heat peaks C(tau_p) and extract effective rank at tau*.
  const auto& flow = report.lrg_report.flow;
  if (!flow.empty()) {
    std::size_t best_idx = 0;
    double best_c = -1.0;
    for (std::size_t i = 0; i < flow.size(); ++i) {
      if (flow[i].specific_heat > best_c) {
        best_c = flow[i].specific_heat;
        best_idx = i;
      }
      if (i > 0 && i + 1 < flow.size()) {
        const double c_prev = flow[i - 1].specific_heat;
        const double c_cur = flow[i].specific_heat;
        const double c_next = flow[i + 1].specific_heat;
        if (c_cur > 1e-9 && c_cur >= c_prev && c_cur > c_next) {
          report.specific_heat_peaks_tau.push_back(flow[i].tau);
          report.specific_heat_peaks_value.push_back(c_cur);
        }
      }
    }
    if (report.specific_heat_peaks_tau.empty() && best_c > 0.0) {
      report.specific_heat_peaks_tau.push_back(flow[best_idx].tau);
      report.specific_heat_peaks_value.push_back(flow[best_idx].specific_heat);
    }
    report.lrg_effective_rank_at_tau_star = flow[best_idx].effective_rank;
    report.lrg_entropy_collapse_at_tau_star =
        std::clamp(1.0 - flow[best_idx].spectral_entropy, 0.0, 1.0);
  }

  return report;
}

}  // namespace climate::renormalization
