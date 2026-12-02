// Multilayer Urban Criticality, Functional Diversity, Inclusion & Geodesic GIS Topology
// (ploke::multilayer, ADR 0192).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Reuses calx::linalg::Matrix and calx::linalg::symmetric_eigen for deterministic,
// backward-stable spectral decompositions.
//
// Four mathematically rigorous, deterministic, NaN-safe engines:
//   (A) Supra-Laplacian & Radicchi-Arenas Multilayer Criticality Engine
//       (Radicchi & Arenas 2013, Nature Physics 9, 717-720; Gomez et al. 2013, PRL 110, 028701)
//   (B) Multilayer Percolation & Inclusion Barrier-Removal Engine
//       (Buldyrev et al. 2010, Nature 464, 1025; Baxter et al. 2012, PRL 109, 248701)
//   (C) Relational Functional Diversity, Exposure/Isolation & Augmented Forman-Ricci Curvature
//       (Hill 1973; Rao 1982; Massey & Denton 1988; Forman 2003; Samal et al. 2018)
//   (D) Pure C++20 Geodesic GIS Spatial Autocorrelation & Spatial-Relational Divergence Kernel
//       (Cliff & Ord 1981; Anselin 1995; Ord & Getis 1995)

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <queue>
#include <string>
#include <utility>
#include <vector>

namespace ploke::multilayer {

inline constexpr double kEarthMeanRadiusKm = 6371.0088;
inline constexpr double kZCriticalTwoSided05 = 1.959963984540054;

inline const std::vector<std::string>& canonical_urban_strata_names() {
  static const std::vector<std::string> kNames = {
      "person-person",
      "community-person",
      "community-community",
      "city-city",
      "human-object",
  };
  return kNames;
}

// ============================================================================
// Data Structures
// ============================================================================

struct MultilayerGraph {
  int n_nodes = 0;
  int n_layers = 0;
  std::vector<std::string> layer_names;
  std::vector<std::vector<std::vector<double>>> layer_adj;
  double interlayer_coupling = 1.0;
};

struct SupraLaplacianReport {
  double fiedler_lambda2 = 0.0;
  double lambda_max = 0.0;
  double spectral_gap_ratio = 0.0;
  double layer_participation_entropy = 0.0;
  double diffusion_susceptibility = 0.0;
  double p_critical_est = 0.0;
  double max_dlambda2_dp = 0.0;
  std::string regime = "DECOUPLED_FRAGMENTED";
  std::vector<double> coupling_grid;
  std::vector<double> fiedler_curve;
  std::vector<double> eigenvalues_low;
};

struct BarrierCandidate {
  int layer = 0;
  int u = 0;
  int v = 0;
  double delta_gmcc = 0.0;
  double delta_inclusion_index = 0.0;
};

struct PercolationReport {
  double gmcc_fraction = 0.0;
  double mean_layer_gcc_fraction = 0.0;
  double percolation_susceptibility = 0.0;
  double critical_threshold_est = 0.0;
  int n_mutually_connected_components = 0;
  double inclusion_accessibility_index = 0.0;
  std::vector<double> threshold_grid;
  std::vector<double> gmcc_curve;
  std::vector<double> susceptibility_curve;
  std::vector<BarrierCandidate> top_bridges;
};

struct DiversityInclusionReport {
  double hill_d0_richness = 0.0;
  double hill_d1_shannon = 0.0;
  double hill_d2_simpson = 0.0;
  double rao_quadratic_entropy = 0.0;
  double cross_group_bridging_ratio = 0.0;
  double exposure_index = 0.0;
  double isolation_index = 0.0;
  double mean_forman_ricci = 0.0;
  double min_forman_ricci = 0.0;
  double negative_curvature_fraction = 0.0;
  double inclusion_diversity_balance = 0.0;
};

struct SpatialUnit {
  double lat_deg = 0.0;
  double lon_deg = 0.0;
  double value = 0.0;
};

struct SpatialGISReport {
  int n_units = 0;
  double morans_i = 0.0;
  double morans_i_expected = 0.0;
  double morans_i_variance = 0.0;
  double morans_i_z = 0.0;
  double morans_i_p_two_sided = 1.0;
  double spatial_relational_divergence = 0.0;
  int n_hotspots_p05 = 0;
  int n_coldspots_p05 = 0;
  std::vector<double> getis_ord_gi_star_z;
  std::vector<double> local_moran_i;
};

// ============================================================================
// Internal Sanitization & Graph Primitives
// ============================================================================

namespace detail {

inline double finite_or(double x, double fallback = 0.0) {
  return std::isfinite(x) ? x : fallback;
}

inline double nonneg_finite(double x) {
  return (std::isfinite(x) && x > 0.0) ? x : 0.0;
}

inline double clamp_nonneg_eigenvalue(double x) {
  if (!std::isfinite(x)) return 0.0;
  return x < 0.0 ? 0.0 : x;
}

// Sanitize a possibly ragged or asymmetric adjacency matrix into an exact symmetric
// N x N non-negative zero-diagonal matrix stored in flat row-major layout.
inline std::vector<double> sanitize_symmetric_adj(
    const std::vector<std::vector<double>>& raw, std::size_t n) {
  std::vector<double> W(n * n, 0.0);
  if (n == 0) return W;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      double a_ij = 0.0;
      double a_ji = 0.0;
      if (i < raw.size() && j < raw[i].size()) a_ij = nonneg_finite(raw[i][j]);
      if (j < raw.size() && i < raw[j].size()) a_ji = nonneg_finite(raw[j][i]);
      const double w = 0.5 * (a_ij + a_ji);
      W[i * n + j] = w;
      W[j * n + i] = w;
    }
  }
  return W;
}

// Extract effective node count, layer count, and sanitized symmetric adjacencies.
struct CleanMultilayer {
  std::size_t n = 0;
  std::size_t l = 0;
  std::vector<std::vector<double>> layers;  // l vectors, each n * n symmetric
};

inline CleanMultilayer sanitize_multilayer(const MultilayerGraph& g) {
  CleanMultilayer out;
  if (g.n_nodes <= 0 || g.n_layers <= 0) return out;
  out.n = static_cast<std::size_t>(g.n_nodes);
  out.l = static_cast<std::size_t>(g.n_layers);
  out.layers.resize(out.l);
  for (std::size_t alpha = 0; alpha < out.l; ++alpha) {
    if (alpha < g.layer_adj.size()) {
      out.layers[alpha] = sanitize_symmetric_adj(g.layer_adj[alpha], out.n);
    } else {
      out.layers[alpha].assign(out.n * out.n, 0.0);
    }
  }
  return out;
}

// Build combinatorial Laplacian L = D - W of an N x N symmetric adjacency W.
inline calx::linalg::Matrix build_layer_laplacian(const std::vector<double>& W, std::size_t n) {
  calx::linalg::Matrix L(n);
  for (std::size_t i = 0; i < n; ++i) {
    double deg = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      const double w = W[i * n + j];
      if (w > 0.0) {
        L(i, j) = -w;
        deg += w;
      }
    }
    L(i, i) = deg;
  }
  return L;
}

// Build symmetric (N * L) x (N * L) Supra-Laplacian:
//   L_supra(p) = block_diag(L^(0), ..., L^(L-1)) + p * (L_inter \otimes I_N)
// where for L >= 2:
//   (L_inter)_{a,a} = 1.0,  (L_inter)_{a,b} = -1.0 / (L - 1) for a != b.
// For L == 2, L_inter = [[1, -1], [-1, 1]], matching the exact canonical Radicchi-Arenas
// (2013) supra-Laplacian, while for any L >= 2 the per-node interlayer degree stays p
// and lambda_2(L_supra(p)) -> lambda_2( (1/L) sum_a L^(a) ) as p -> infinity.
inline calx::linalg::Matrix build_supra_laplacian(
    const std::vector<calx::linalg::Matrix>& layer_laps,
    std::size_t n,
    std::size_t l,
    double p) {
  const std::size_t dim = n * l;
  calx::linalg::Matrix S(dim);
  const double coupling = nonneg_finite(p);

  for (std::size_t a = 0; a < l; ++a) {
    const std::size_t off = a * n;
    const calx::linalg::Matrix& La = layer_laps[a];
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        S(off + i, off + j) = La(i, j);
      }
    }
  }

  if (l >= 2 && coupling > 0.0) {
    const double off_val = -coupling / static_cast<double>(l - 1);
    for (std::size_t a = 0; a < l; ++a) {
      const std::size_t off_a = a * n;
      for (std::size_t i = 0; i < n; ++i) {
        S(off_a + i, off_a + i) += coupling;
      }
      for (std::size_t b = a + 1; b < l; ++b) {
        const std::size_t off_b = b * n;
        for (std::size_t i = 0; i < n; ++i) {
          S(off_a + i, off_b + i) += off_val;
          S(off_b + i, off_a + i) += off_val;
        }
      }
    }
  }
  return S;
}

// Compute single-layer connected components on an adjacency matrix with threshold condition:
// if threshold <= 0.0 -> edge active iff w > 0.0; else iff w > threshold.
struct ComponentPartition {
  std::vector<int> comp_id;
  std::vector<int> comp_sizes;
  int max_size = 0;
};

inline ComponentPartition single_layer_components(
    const std::vector<double>& W,
    std::size_t n,
    double threshold,
    int extra_u = -1,
    int extra_v = -1) {
  ComponentPartition res;
  res.comp_id.assign(n, -1);
  if (n == 0) return res;

  const double thr = (threshold > 0.0) ? threshold : 0.0;
  std::queue<std::size_t> q;
  int cid = 0;
  for (std::size_t s = 0; s < n; ++s) {
    if (res.comp_id[s] != -1) continue;
    res.comp_id[s] = cid;
    q.push(s);
    int sz = 0;
    while (!q.empty()) {
      const std::size_t u = q.front();
      q.pop();
      ++sz;
      const std::size_t row = u * n;
      for (std::size_t v = 0; v < n; ++v) {
        if (res.comp_id[v] != -1 || v == u) continue;
        bool connected = (W[row + v] > thr);
        if (!connected && extra_u >= 0 && extra_v >= 0) {
          const auto eu = static_cast<std::size_t>(extra_u);
          const auto ev = static_cast<std::size_t>(extra_v);
          if ((u == eu && v == ev) || (u == ev && v == eu)) connected = true;
        }
        if (connected) {
          res.comp_id[v] = cid;
          q.push(v);
        }
      }
    }
    res.comp_sizes.push_back(sz);
    if (sz > res.max_size) res.max_size = sz;
    ++cid;
  }
  return res;
}

// Exact Buldyrev/Baxter fixed-point Mutually Connected Component (MCC) decomposition.
// Repeatedly refines the partition by restricting each layer's BFS to stay inside
// the current blocks until convergence. Optionally injects one candidate bridge edge
// (extra_u, extra_v) into extra_layer.
inline ComponentPartition compute_mccs(
    const std::vector<std::vector<double>>& layers,
    std::size_t n,
    double threshold,
    int extra_layer = -1,
    int extra_u = -1,
    int extra_v = -1) {
  ComponentPartition res;
  if (n == 0) return res;
  res.comp_id.assign(n, 0);
  if (layers.empty()) {
    res.comp_sizes.push_back(static_cast<int>(n));
    res.max_size = static_cast<int>(n);
    return res;
  }

  const double thr = (threshold > 0.0) ? threshold : 0.0;
  int n_blocks = 1;
  std::vector<int> next_id(n, -1);
  std::queue<std::size_t> q;

  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t alpha = 0; alpha < layers.size(); ++alpha) {
      const std::vector<double>& W = layers[alpha];
      const bool has_extra = (extra_layer >= 0 &&
                              static_cast<std::size_t>(extra_layer) == alpha &&
                              extra_u >= 0 && extra_v >= 0);
      const auto eu = has_extra ? static_cast<std::size_t>(extra_u) : n;
      const auto ev = has_extra ? static_cast<std::size_t>(extra_v) : n;

      std::fill(next_id.begin(), next_id.end(), -1);
      int next_blocks = 0;
      for (std::size_t s = 0; s < n; ++s) {
        if (next_id[s] != -1) continue;
        const int cur_block = res.comp_id[s];
        next_id[s] = next_blocks;
        q.push(s);
        while (!q.empty()) {
          const std::size_t u = q.front();
          q.pop();
          const std::size_t row = u * n;
          for (std::size_t v = 0; v < n; ++v) {
            if (next_id[v] != -1 || v == u) continue;
            if (res.comp_id[v] != cur_block) continue;
            bool connected = (W[row + v] > thr);
            if (!connected && has_extra &&
                ((u == eu && v == ev) || (u == ev && v == eu))) {
              connected = true;
            }
            if (connected) {
              next_id[v] = next_blocks;
              q.push(v);
            }
          }
        }
        ++next_blocks;
      }
      if (next_blocks > n_blocks) {
        res.comp_id.swap(next_id);
        n_blocks = next_blocks;
        changed = true;
      }
    }
  }

  res.comp_sizes.assign(static_cast<std::size_t>(n_blocks), 0);
  for (std::size_t i = 0; i < n; ++i) {
    const int c = res.comp_id[i];
    ++res.comp_sizes[static_cast<std::size_t>(c)];
  }
  res.max_size = 0;
  for (int sz : res.comp_sizes) {
    if (sz > res.max_size) res.max_size = sz;
  }
  return res;
}

// Finite-cluster percolation susceptibility chi_perc = sum s^2 / sum s over non-giant
// clusters. Returns 0 when fully connected (1 component) or completely shattered (max_size <= 1).
// Excludes one largest component (exact match to sum_{s < s_max} whenever the giant cluster
// is unique, and properly captures symmetric critical splits such as {N/2, N/2}).
inline double compute_percolation_susceptibility(const ComponentPartition& part) {
  if (part.comp_sizes.size() <= 1 || part.max_size <= 1) return 0.0;
  bool skipped_giant = false;
  double num = 0.0;
  double den = 0.0;
  for (int s : part.comp_sizes) {
    if (!skipped_giant && s == part.max_size) {
      skipped_giant = true;
      continue;
    }
    const double ds = static_cast<double>(s);
    num += ds * ds;
    den += ds;
  }
  return (den > 0.0) ? (num / den) : 0.0;
}

// Pairwise reachability fraction within a component partition: sum s(s-1) / (N(N-1)).
inline double pairwise_reachability(const ComponentPartition& part, std::size_t n) {
  if (n == 0) return 0.0;
  if (n == 1) return 1.0;
  double pairs = 0.0;
  for (int s : part.comp_sizes) {
    const double ds = static_cast<double>(s);
    pairs += ds * (ds - 1.0);
  }
  const double total_pairs = static_cast<double>(n) * static_cast<double>(n - 1);
  return pairs / total_pairs;
}

inline double normal_two_sided_p(double z) {
  if (!std::isfinite(z)) return 1.0;
  return std::erfc(std::fabs(z) / std::numbers::sqrt2);
}

}  // namespace detail

// ============================================================================
// (A) Supra-Laplacian & Radicchi-Arenas Multilayer Criticality Engine
// ============================================================================

inline SupraLaplacianReport analyze_supra_laplacian(
    const MultilayerGraph& g,
    const std::vector<double>& coupling_sweep = {}) {
  SupraLaplacianReport report;
  const detail::CleanMultilayer cm = detail::sanitize_multilayer(g);
  if (cm.n == 0 || cm.l == 0) return report;

  const std::size_t n = cm.n;
  const std::size_t l = cm.l;
  const std::size_t dim = n * l;

  // Build intralayer Laplacians and mean aggregate Laplacian L_bar = (1/L) sum_a L^(a).
  std::vector<calx::linalg::Matrix> layer_laps;
  layer_laps.reserve(l);
  calx::linalg::Matrix L_bar(n);
  const double inv_l = 1.0 / static_cast<double>(l);
  for (std::size_t a = 0; a < l; ++a) {
    layer_laps.push_back(detail::build_layer_laplacian(cm.layers[a], n));
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        L_bar(i, j) += inv_l * layer_laps[a](i, j);
      }
    }
  }

  double lambda2_agg = 0.0;
  double lambda_max_agg = 0.0;
  if (n >= 2) {
    const calx::linalg::SymmetricEigen eig_agg = calx::linalg::symmetric_eigen(L_bar);
    lambda2_agg = detail::clamp_nonneg_eigenvalue(eig_agg.values[1]);
    lambda_max_agg = detail::clamp_nonneg_eigenvalue(eig_agg.values[n - 1]);
  }

  // Evaluate operating point p_op = max(0, g.interlayer_coupling).
  const double p_op = detail::nonneg_finite(g.interlayer_coupling);
  const calx::linalg::Matrix L_op = detail::build_supra_laplacian(layer_laps, n, l, p_op);
  const calx::linalg::SymmetricEigen eig_op = calx::linalg::symmetric_eigen(L_op);

  report.lambda_max = detail::clamp_nonneg_eigenvalue(eig_op.values[dim - 1]);
  report.fiedler_lambda2 = (dim >= 2) ? detail::clamp_nonneg_eigenvalue(eig_op.values[1]) : 0.0;
  report.spectral_gap_ratio =
      (report.lambda_max > 1e-15) ? (report.fiedler_lambda2 / report.lambda_max) : 0.0;

  const std::size_t n_low = std::min<std::size_t>(dim, 12);
  report.eigenvalues_low.reserve(n_low);
  for (std::size_t k = 0; k < n_low; ++k) {
    report.eigenvalues_low.push_back(detail::clamp_nonneg_eigenvalue(eig_op.values[k]));
  }

  // Diffusion susceptibility (mean Laplacian pseudoinverse trace / linear-response resistance).
  const double eig_tol = 1e-12 * std::max(1.0, report.lambda_max);
  double inv_sum = 0.0;
  for (std::size_t k = 0; k < dim; ++k) {
    const double lam = detail::clamp_nonneg_eigenvalue(eig_op.values[k]);
    if (lam > eig_tol) inv_sum += 1.0 / lam;
  }
  report.diffusion_susceptibility = inv_sum / static_cast<double>(dim);

  // Normalized Shannon layer-participation entropy of the Fiedler eigenvector in [0, 1].
  if (dim >= 2 && l >= 2) {
    std::vector<double> layer_mass(l, 0.0);
    double total_mass = 0.0;
    for (std::size_t a = 0; a < l; ++a) {
      double m = 0.0;
      const std::size_t off = a * n;
      for (std::size_t i = 0; i < n; ++i) {
        const double v = eig_op.vectors(off + i, 1);
        m += v * v;
      }
      layer_mass[a] = m;
      total_mass += m;
    }
    if (total_mass > 1e-15) {
      double h = 0.0;
      for (double m : layer_mass) {
        const double prob = m / total_mass;
        if (prob > 1e-15) h -= prob * std::log(prob);
      }
      const double h_norm = h / std::log(static_cast<double>(l));
      report.layer_participation_entropy = std::clamp(h_norm, 0.0, 1.0);
    }
  } else {
    report.layer_participation_entropy = 0.0;
  }

  // Construct deterministic coupling sweep grid.
  if (!coupling_sweep.empty()) {
    report.coupling_grid.reserve(coupling_sweep.size());
    for (double p : coupling_sweep) {
      report.coupling_grid.push_back(detail::nonneg_finite(p));
    }
    std::sort(report.coupling_grid.begin(), report.coupling_grid.end());
  } else {
    // Analytical Radicchi-Arenas upper bound: p* <= ((L - 1) / L) * lambda2(L_bar).
    double p_scale = 1.0;
    if (l >= 2) {
      const double bound =
          (static_cast<double>(l - 1) / static_cast<double>(l)) * lambda2_agg;
      if (bound > 1e-9) {
        p_scale = bound;
      } else if (lambda_max_agg > 1e-9) {
        p_scale = 0.25 * lambda_max_agg;
      }
    } else if (lambda_max_agg > 1e-9) {
      p_scale = 0.25 * lambda_max_agg;
    }
    // 41-point hybrid log + linear grid resolving both small weak-bridge transitions
    // (0.01*p_scale .. 0.5*p_scale) and strong transitions (0.5*p_scale .. 1.5*p_scale),
    // plus an asymptotic tail up to 12*p_scale for saturation verification.
    report.coupling_grid.reserve(41);
    report.coupling_grid.push_back(0.0);
    const double log_lo = std::log(0.01 * p_scale);
    const double log_hi = std::log(0.5 * p_scale);
    for (int k = 0; k < 16; ++k) {
      const double frac = static_cast<double>(k) / 15.0;
      report.coupling_grid.push_back(std::exp(log_lo + frac * (log_hi - log_lo)));
    }
    for (int k = 1; k <= 16; ++k) {
      const double frac = static_cast<double>(k) / 16.0;
      report.coupling_grid.push_back((0.5 + frac) * p_scale);
    }
    const double tail_mults[8] = {1.8, 2.3, 3.0, 4.0, 5.5, 7.5, 9.5, 12.0};
    for (double mult : tail_mults) {
      report.coupling_grid.push_back(mult * p_scale);
    }
  }

  // Evaluate Fiedler curve lambda_2(p) across coupling_grid.
  report.fiedler_curve.reserve(report.coupling_grid.size());
  for (double p : report.coupling_grid) {
    if (dim < 2) {
      report.fiedler_curve.push_back(0.0);
      continue;
    }
    const calx::linalg::Matrix Lp = detail::build_supra_laplacian(layer_laps, n, l, p);
    const calx::linalg::SymmetricEigen eig_p = calx::linalg::symmetric_eigen(Lp);
    report.fiedler_curve.push_back(detail::clamp_nonneg_eigenvalue(eig_p.values[1]));
  }

  // Locate Radicchi-Arenas structural transition p* from d lambda_2 / d p.
  const std::size_t m = report.coupling_grid.size();
  if (m >= 2) {
    std::vector<double> slopes(m - 1, 0.0);
    double max_slope = 0.0;
    for (std::size_t k = 0; k + 1 < m; ++k) {
      const double dp = report.coupling_grid[k + 1] - report.coupling_grid[k];
      if (dp > 1e-15) {
        slopes[k] = std::fabs(report.fiedler_curve[k + 1] - report.fiedler_curve[k]) / dp;
        if (slopes[k] > max_slope) max_slope = slopes[k];
      }
    }
    report.max_dlambda2_dp = max_slope;

    if (max_slope > 1e-12) {
      // Collect all intervals achieving the maximum slope (within relative tolerance 1e-3).
      // In a connected L-layer multiplex, lambda_2(p) = (L/(L-1)) * p forms an exact linear
      // plateau on [0, p*] followed by a sharp break onto the monotone structural branch.
      const double thresh = max_slope * (1.0 - 1e-3);
      std::size_t first_idx = m;
      std::size_t last_idx = 0;
      std::size_t count_max = 0;
      for (std::size_t k = 0; k + 1 < m; ++k) {
        if (slopes[k] >= thresh) {
          if (first_idx == m) first_idx = k;
          last_idx = k;
          ++count_max;
        }
      }
      const double s_inter =
          (l >= 2) ? (static_cast<double>(l) / static_cast<double>(l - 1)) : 0.0;
      const bool on_interlayer_plateau =
          (l >= 2) && (first_idx == 0) &&
          (count_max >= 2 || std::fabs(max_slope - s_inter) <= 1e-2 * s_inter);

      if (on_interlayer_plateau) {
        const double p_lo = report.coupling_grid[last_idx + 1];
        if (last_idx + 2 < m) {
          // Certified bracket: p_lo <= p* <= min(p_hi, fiedler(p_hi) / s_inter).
          const double p_hi = report.coupling_grid[last_idx + 2];
          const double p_upper =
              std::clamp(report.fiedler_curve[last_idx + 2] / s_inter, p_lo, p_hi);
          report.p_critical_est = 0.5 * (p_lo + p_upper);
        } else {
          report.p_critical_est = p_lo;
        }
      } else {
        // Unique interior peak (or single steepest interval).
        report.p_critical_est =
            0.5 * (report.coupling_grid[last_idx] + report.coupling_grid[last_idx + 1]);
      }
    } else {
      report.p_critical_est = 0.0;
    }
  } else if (m == 1) {
    report.p_critical_est = report.coupling_grid[0];
  }

  // Classify dynamical coupling regime at operating coupling p_op.
  if (dim < 2 || report.fiedler_lambda2 <= 1e-9) {
    report.regime = "DECOUPLED_FRAGMENTED";
  } else if (l == 1) {
    if (report.spectral_gap_ratio < 0.15) {
      report.regime = "NEAR_CRITICAL_COUPLED";
    } else {
      report.regime = "RIGIDLY_SYNCHRONIZED";
    }
  } else {
    const bool above_agg_lock =
        (lambda2_agg > 1e-12) && (report.fiedler_lambda2 >= 0.80 * lambda2_agg);
    if (report.p_critical_est > 1e-12 && p_op < 0.70 * report.p_critical_est) {
      report.regime = "DECOUPLED_FRAGMENTED";
    } else if (above_agg_lock ||
               (report.p_critical_est > 1e-12 && p_op > 1.50 * report.p_critical_est &&
                (lambda2_agg <= 1e-12 || report.fiedler_lambda2 >= 0.70 * lambda2_agg))) {
      report.regime = "RIGIDLY_SYNCHRONIZED";
    } else {
      report.regime = "NEAR_CRITICAL_COUPLED";
    }
  }

  return report;
}

// ============================================================================
// (B) Multilayer Percolation & Inclusion Barrier-Removal Engine
// ============================================================================

inline PercolationReport analyze_multilayer_percolation(
    const MultilayerGraph& g,
    int n_thresholds = 25,
    int max_bridge_candidates = 10) {
  PercolationReport report;
  const detail::CleanMultilayer cm = detail::sanitize_multilayer(g);
  if (cm.n == 0 || cm.l == 0) return report;

  const std::size_t n = cm.n;
  const std::size_t l = cm.l;
  const double inv_n = 1.0 / static_cast<double>(n);

  // Compute global max weight for normalized threshold sweep theta in [0, 1].
  double w_max = 0.0;
  for (std::size_t a = 0; a < l; ++a) {
    for (double w : cm.layers[a]) {
      if (w > w_max) w_max = w;
    }
  }

  // Baseline (theta = 0: all positive edges active) single-layer GCCs and MCCs.
  std::vector<double> layer_reach(l, 0.0);
  double gcc_sum = 0.0;
  double layer_reach_sum = 0.0;
  for (std::size_t a = 0; a < l; ++a) {
    const detail::ComponentPartition lp = detail::single_layer_components(cm.layers[a], n, 0.0);
    gcc_sum += static_cast<double>(lp.max_size) * inv_n;
    layer_reach[a] = detail::pairwise_reachability(lp, n);
    layer_reach_sum += layer_reach[a];
  }
  const double mean_layer_reach = layer_reach_sum / static_cast<double>(l);
  report.mean_layer_gcc_fraction = gcc_sum / static_cast<double>(l);

  const detail::ComponentPartition base_mcc = detail::compute_mccs(cm.layers, n, 0.0);
  report.gmcc_fraction = static_cast<double>(base_mcc.max_size) * inv_n;
  report.n_mutually_connected_components = static_cast<int>(base_mcc.comp_sizes.size());
  report.percolation_susceptibility = detail::compute_percolation_susceptibility(base_mcc);
  const double base_mcc_reach = detail::pairwise_reachability(base_mcc, n);
  report.inclusion_accessibility_index = 0.7 * base_mcc_reach + 0.3 * mean_layer_reach;

  // Sweep normalized edge-weight threshold theta in [0, 1].
  const int n_thr = std::max(2, n_thresholds);
  report.threshold_grid.reserve(static_cast<std::size_t>(n_thr));
  report.gmcc_curve.reserve(static_cast<std::size_t>(n_thr));
  report.susceptibility_curve.reserve(static_cast<std::size_t>(n_thr));

  double max_chi = -1.0;
  std::size_t best_chi_idx = 0;
  for (int k = 0; k < n_thr; ++k) {
    const double theta = static_cast<double>(k) / static_cast<double>(n_thr - 1);
    report.threshold_grid.push_back(theta);

    const double raw_thr = (w_max > 0.0) ? (theta * w_max) : 0.0;
    detail::ComponentPartition p_thr;
    if (w_max <= 0.0 || k == n_thr - 1) {
      // At theta = 1.0 (or zero-weight graph), strictly > w_max leaves all singletons.
      p_thr.comp_id.resize(n);
      std::iota(p_thr.comp_id.begin(), p_thr.comp_id.end(), 0);
      p_thr.comp_sizes.assign(n, 1);
      p_thr.max_size = 1;
    } else {
      p_thr = detail::compute_mccs(cm.layers, n, raw_thr);
    }

    const double gmcc = static_cast<double>(p_thr.max_size) * inv_n;
    const double chi = detail::compute_percolation_susceptibility(p_thr);
    report.gmcc_curve.push_back(gmcc);
    report.susceptibility_curve.push_back(chi);

    if (chi > max_chi + 1e-12) {
      max_chi = chi;
      best_chi_idx = static_cast<std::size_t>(k);
    }
  }

  if (max_chi > 1e-12) {
    report.critical_threshold_est = report.threshold_grid[best_chi_idx];
  } else if (w_max > 0.0) {
    // Fallback for sharp uniform-weight transitions where finite-cluster chi is zero:
    // locate the steepest drop in gmcc_curve.
    double max_drop = 0.0;
    std::size_t drop_idx = 0;
    for (std::size_t k = 0; k + 1 < report.gmcc_curve.size(); ++k) {
      const double drop = report.gmcc_curve[k] - report.gmcc_curve[k + 1];
      if (drop > max_drop + 1e-12) {
        max_drop = drop;
        drop_idx = k;
      }
    }
    report.critical_threshold_est =
        (max_drop > 1e-12)
            ? 0.5 * (report.threshold_grid[drop_idx] + report.threshold_grid[drop_idx + 1])
            : 0.0;
  } else {
    report.critical_threshold_est = 0.0;
  }

  // Evaluate barrier-removal bridge candidates across distinct MCC pairs.
  // Because every MCC is internally connected in every layer, any two missing edges
  // connecting the same pair of MCCs (C_a, C_b) in layer alpha induce the exact same
  // coarsened MCC partition and layer component sizes; evaluating one canonical missing
  // representative per (alpha, C_a, C_b) is both exact and non-redundant.
  const int max_cand = std::max(0, max_bridge_candidates);
  const std::size_t n_mccs = base_mcc.comp_sizes.size();
  if (max_cand > 0 && n >= 2 && n_mccs >= 2) {
    std::vector<std::vector<std::size_t>> members(n_mccs);
    for (std::size_t u = 0; u < n; ++u) {
      members[static_cast<std::size_t>(base_mcc.comp_id[u])].push_back(u);
    }

    // Order MCC indices by descending size (ties broken by lowest member node id)
    // and cap to top 24 MCCs for large graphs to keep complexity strictly bounded.
    std::vector<std::size_t> mcc_order(n_mccs);
    std::iota(mcc_order.begin(), mcc_order.end(), 0);
    std::sort(mcc_order.begin(), mcc_order.end(), [&](std::size_t a, std::size_t b) {
      if (base_mcc.comp_sizes[a] != base_mcc.comp_sizes[b]) {
        return base_mcc.comp_sizes[a] > base_mcc.comp_sizes[b];
      }
      return members[a].front() < members[b].front();
    });
    const std::size_t active_mccs = std::min<std::size_t>(n_mccs, 24);

    std::vector<BarrierCandidate> candidates;
    for (std::size_t alpha = 0; alpha < l; ++alpha) {
      const std::vector<double>& W = cm.layers[alpha];
      for (std::size_t ia = 0; ia < active_mccs; ++ia) {
        const auto& ca = members[mcc_order[ia]];
        for (std::size_t ib = ia + 1; ib < active_mccs; ++ib) {
          const auto& cb = members[mcc_order[ib]];
          // Find the lexicographically smallest missing edge between ca and cb in layer alpha.
          bool found = false;
          std::size_t rep_u = 0;
          std::size_t rep_v = 0;
          for (std::size_t u : ca) {
            for (std::size_t v : cb) {
              if (W[u * n + v] <= 0.0) {
                const std::size_t lo = std::min(u, v);
                const std::size_t hi = std::max(u, v);
                if (!found || lo < rep_u || (lo == rep_u && hi < rep_v)) {
                  found = true;
                  rep_u = lo;
                  rep_v = hi;
                }
              }
            }
          }
          if (!found) continue;

          const detail::ComponentPartition new_mcc = detail::compute_mccs(
              cm.layers,
              n,
              0.0,
              static_cast<int>(alpha),
              static_cast<int>(rep_u),
              static_cast<int>(rep_v));
          const double new_gmcc = static_cast<double>(new_mcc.max_size) * inv_n;
          const double d_gmcc = new_gmcc - report.gmcc_fraction;

          const detail::ComponentPartition new_lp = detail::single_layer_components(
              W, n, 0.0, static_cast<int>(rep_u), static_cast<int>(rep_v));
          const double new_layer_r = detail::pairwise_reachability(new_lp, n);
          const double new_mean_layer_r =
              (layer_reach_sum - layer_reach[alpha] + new_layer_r) / static_cast<double>(l);
          const double new_mcc_r = detail::pairwise_reachability(new_mcc, n);
          const double new_inc = 0.7 * new_mcc_r + 0.3 * new_mean_layer_r;
          const double d_inc = new_inc - report.inclusion_accessibility_index;

          if (d_gmcc > 1e-12 || d_inc > 1e-12) {
            BarrierCandidate cand;
            cand.layer = static_cast<int>(alpha);
            cand.u = static_cast<int>(rep_u);
            cand.v = static_cast<int>(rep_v);
            cand.delta_gmcc = std::max(0.0, d_gmcc);
            cand.delta_inclusion_index = std::max(0.0, d_inc);
            candidates.push_back(cand);
          }
        }
      }
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const BarrierCandidate& x, const BarrierCandidate& y) {
                if (std::fabs(x.delta_gmcc - y.delta_gmcc) > 1e-12) {
                  return x.delta_gmcc > y.delta_gmcc;
                }
                if (std::fabs(x.delta_inclusion_index - y.delta_inclusion_index) > 1e-12) {
                  return x.delta_inclusion_index > y.delta_inclusion_index;
                }
                if (x.layer != y.layer) return x.layer < y.layer;
                if (x.u != y.u) return x.u < y.u;
                return x.v < y.v;
              });

    const std::size_t take = std::min(candidates.size(), static_cast<std::size_t>(max_cand));
    report.top_bridges.assign(candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>(take));
  }

  return report;
}

// ============================================================================
// (C) Relational Functional Diversity, Bridging & Exclusion Curvature Engine
// ============================================================================

inline DiversityInclusionReport analyze_relational_diversity_inclusion(
    const std::vector<std::vector<double>>& adj,
    const std::vector<int>& group_labels,
    const std::vector<std::vector<double>>& functional_dissimilarity = {}) {
  DiversityInclusionReport report;
  const std::size_t n = std::min(adj.size(), group_labels.size());
  if (n == 0) return report;

  // Map distinct group labels deterministically in sorted order.
  std::map<int, std::size_t> label_to_idx;
  std::vector<int> idx_to_label;
  std::vector<std::size_t> counts;
  std::vector<std::size_t> node_group(n, 0);
  for (std::size_t i = 0; i < n; ++i) {
    const int lbl = group_labels[i];
    auto it = label_to_idx.find(lbl);
    if (it == label_to_idx.end()) {
      const std::size_t idx = idx_to_label.size();
      label_to_idx.emplace(lbl, idx);
      idx_to_label.push_back(lbl);
      counts.push_back(1);
      node_group[i] = idx;
    } else {
      ++counts[it->second];
      node_group[i] = it->second;
    }
  }

  const std::size_t g_count = idx_to_label.size();
  std::vector<double> props(g_count, 0.0);
  const double inv_n = 1.0 / static_cast<double>(n);
  for (std::size_t a = 0; a < g_count; ++a) {
    props[a] = static_cast<double>(counts[a]) * inv_n;
  }

  // Hill numbers: ^0D (richness), ^1D (exp Shannon), ^2D (inverse Simpson).
  report.hill_d0_richness = static_cast<double>(g_count);
  double shannon = 0.0;
  double simpson_sum = 0.0;
  for (double p : props) {
    if (p > 0.0) {
      shannon -= p * std::log(p);
      simpson_sum += p * p;
    }
  }
  report.hill_d1_shannon = std::exp(shannon);
  report.hill_d2_simpson = (simpson_sum > 0.0) ? (1.0 / simpson_sum) : 0.0;

  // Rao's quadratic entropy Q = sum_{a,b} p_a p_b d_{ab}.
  auto get_dissimilarity = [&](std::size_t a, std::size_t b) -> double {
    if (a == b) return 0.0;
    const int la = idx_to_label[a];
    const int lb = idx_to_label[b];
    if (!functional_dissimilarity.empty() && la >= 0 && lb >= 0) {
      const auto ua = static_cast<std::size_t>(la);
      const auto ub = static_cast<std::size_t>(lb);
      if (ua < functional_dissimilarity.size() && ub < functional_dissimilarity.size() &&
          ub < functional_dissimilarity[ua].size() && ua < functional_dissimilarity[ub].size()) {
        const double dab = detail::nonneg_finite(functional_dissimilarity[ua][ub]);
        const double dba = detail::nonneg_finite(functional_dissimilarity[ub][ua]);
        return 0.5 * (dab + dba);
      }
    }
    return 1.0;  // Default binary dissimilarity 1 - delta_{ab}.
  };

  double rao = 0.0;
  for (std::size_t a = 0; a < g_count; ++a) {
    for (std::size_t b = 0; b < g_count; ++b) {
      if (a == b) continue;
      rao += props[a] * props[b] * get_dissimilarity(a, b);
    }
  }
  report.rao_quadratic_entropy = rao;

  // Sanitize symmetric adjacency and compute bridging, exposure/isolation, and edges.
  const std::vector<double> W = detail::sanitize_symmetric_adj(adj, n);

  struct Edge {
    std::size_t u = 0;
    std::size_t v = 0;
    double w = 0.0;
  };
  std::vector<Edge> edges;
  std::vector<std::vector<std::size_t>> neighbors(n);
  double total_edge_weight = 0.0;
  double cross_edge_weight = 0.0;

  for (std::size_t u = 0; u < n; ++u) {
    for (std::size_t v = u + 1; v < n; ++v) {
      const double w = W[u * n + v];
      if (w > 0.0) {
        edges.push_back(Edge{u, v, w});
        neighbors[u].push_back(v);
        neighbors[v].push_back(u);
        total_edge_weight += w;
        if (node_group[u] != node_group[v]) cross_edge_weight += w;
      }
    }
  }

  report.cross_group_bridging_ratio =
      (total_edge_weight > 0.0) ? (cross_edge_weight / total_edge_weight) : 0.0;

  // Lieberson-Massey relational exposure and isolation indices over active nodes.
  std::size_t active_nodes = 0;
  double iso_sum = 0.0;
  double exp_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double deg_w = 0.0;
    double same_w = 0.0;
    for (std::size_t j : neighbors[i]) {
      const double w = W[i * n + j];
      deg_w += w;
      if (node_group[j] == node_group[i]) same_w += w;
    }
    if (deg_w > 0.0) {
      const double iso_i = same_w / deg_w;
      iso_sum += iso_i;
      exp_sum += (1.0 - iso_i);
      ++active_nodes;
    }
  }
  if (active_nodes > 0) {
    report.isolation_index = iso_sum / static_cast<double>(active_nodes);
    report.exposure_index = exp_sum / static_cast<double>(active_nodes);
  } else {
    report.isolation_index = 1.0;
    report.exposure_index = 0.0;
  }

  // Exact generalized weighted Augmented Forman-Ricci Curvature (Forman 2003; Samal et al. 2018).
  // Normalize affinities by mean edge weight so curvature is scale-invariant, convert affinity
  // to Forman edge cost c_e = 1 / w_norm (weaker bridge => higher cost => stronger negative
  // bottleneck curvature), set unit vertex costs c_v = 1 and geometric-mean triangle costs
  // c_t = (c_uv * c_uw * c_vw)^(1/3). For any unweighted or uniform-weight graph this reduces
  // identically to: F(e) = 4 - deg(u) - deg(v) + 3 * triangles(e).
  if (!edges.empty()) {
    const double mean_w = total_edge_weight / static_cast<double>(edges.size());
    auto edge_cost = [&](std::size_t a, std::size_t b) -> double {
      const double w_norm = std::max(W[a * n + b] / mean_w, 1e-6);
      return 1.0 / w_norm;
    };

    double sum_curv = 0.0;
    double min_curv = std::numeric_limits<double>::infinity();
    std::size_t neg_count = 0;

    for (const Edge& e : edges) {
      const std::size_t u = e.u;
      const std::size_t v = e.v;
      const double c_e = edge_cost(u, v);

      double f_val = 2.0;  // c_e * (c_u / c_e + c_v / c_e) with c_u = c_v = 1.

      // Triangle face coboundary contributions and parallel edges incident to u.
      for (std::size_t x : neighbors[u]) {
        if (x == v) continue;
        const double c_ux = edge_cost(u, x);
        if (W[v * n + x] > 0.0) {
          const double c_vx = edge_cost(v, x);
          const double c_t = std::cbrt(c_e * c_ux * c_vx);
          f_val += (c_e * c_e) / c_t;
          const double root_prod = std::sqrt(c_e * c_ux);
          f_val -= c_e * std::fabs(root_prod / c_t - 1.0 / root_prod);
        } else {
          f_val -= std::sqrt(c_e / c_ux);
        }
      }

      // Parallel edges incident to v (triangle coboundary already counted above).
      for (std::size_t y : neighbors[v]) {
        if (y == u) continue;
        const double c_vy = edge_cost(v, y);
        if (W[u * n + y] > 0.0) {
          const double c_uy = edge_cost(u, y);
          const double c_t = std::cbrt(c_e * c_uy * c_vy);
          const double root_prod = std::sqrt(c_e * c_vy);
          f_val -= c_e * std::fabs(root_prod / c_t - 1.0 / root_prod);
        } else {
          f_val -= std::sqrt(c_e / c_vy);
        }
      }

      sum_curv += f_val;
      if (f_val < min_curv) min_curv = f_val;
      if (f_val < -1e-12) ++neg_count;
    }

    const double inv_e = 1.0 / static_cast<double>(edges.size());
    report.mean_forman_ricci = sum_curv * inv_e;
    report.min_forman_ricci = min_curv;
    report.negative_curvature_fraction = static_cast<double>(neg_count) * inv_e;
  }

  // Composite inclusion-diversity balance in [0, 1]: geometric mean of effective diversity,
  // cross-group relational exposure, and non-bottleneck curvature regularity.
  const double d_eff =
      (report.hill_d1_shannon > 1.0) ? (1.0 - 1.0 / report.hill_d1_shannon) : 0.0;
  const double e_inc = std::clamp(report.exposure_index, 0.0, 1.0);
  const double c_reg = std::clamp(1.0 - report.negative_curvature_fraction, 0.0, 1.0);
  report.inclusion_diversity_balance = std::cbrt(d_eff * e_inc * c_reg);

  return report;
}

// ============================================================================
// (D) Geodesic GIS Spatial Autocorrelation & Spatial-Relational Divergence
// ============================================================================

inline double haversine_km(double lat1, double lon1, double lat2, double lon2) {
  if (!std::isfinite(lat1) || !std::isfinite(lon1) ||
      !std::isfinite(lat2) || !std::isfinite(lon2)) {
    return 0.0;
  }
  constexpr double kDegToRad = std::numbers::pi / 180.0;
  const double phi1 = lat1 * kDegToRad;
  const double phi2 = lat2 * kDegToRad;
  const double dphi = (lat2 - lat1) * kDegToRad;
  const double dlam = (lon2 - lon1) * kDegToRad;
  const double s_phi = std::sin(0.5 * dphi);
  const double s_lam = std::sin(0.5 * dlam);
  const double a = std::clamp(
      s_phi * s_phi + std::cos(phi1) * std::cos(phi2) * s_lam * s_lam, 0.0, 1.0);
  return 2.0 * kEarthMeanRadiusKm * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
}

// Construct row-standardized k-NN inverse-distance geodesic spatial weight matrix W_geo.
inline std::vector<std::vector<double>> build_geodesic_weights(
    const std::vector<SpatialUnit>& units,
    int k_nearest = 6,
    double idw_power = 1.0) {
  const std::size_t n = units.size();
  std::vector<std::vector<double>> W(n, std::vector<double>(n, 0.0));
  if (n <= 1) return W;

  const std::size_t k = static_cast<std::size_t>(
      std::clamp(k_nearest, 1, static_cast<int>(n - 1)));
  const double power = (std::isfinite(idw_power) && idw_power >= 0.0) ? idw_power : 1.0;

  std::vector<std::pair<double, std::size_t>> dists;
  dists.reserve(n - 1);
  for (std::size_t i = 0; i < n; ++i) {
    dists.clear();
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      const double d = haversine_km(
          units[i].lat_deg, units[i].lon_deg, units[j].lat_deg, units[j].lon_deg);
      dists.emplace_back(d, j);
    }
    std::sort(dists.begin(), dists.end());

    double row_sum = 0.0;
    for (std::size_t r = 0; r < k; ++r) {
      const double d_eff = std::max(dists[r].first, 1e-6);
      const double w_raw = (power == 0.0) ? 1.0 : std::pow(d_eff, -power);
      const std::size_t j = dists[r].second;
      W[i][j] = w_raw;
      row_sum += w_raw;
    }
    if (row_sum > 0.0) {
      for (std::size_t r = 0; r < k; ++r) {
        W[i][dists[r].second] /= row_sum;
      }
    }
  }
  return W;
}

inline SpatialGISReport analyze_spatial_gis_field(
    const std::vector<SpatialUnit>& units,
    int k_nearest = 6,
    double idw_power = 1.0,
    const std::vector<std::vector<double>>& relational_adj = {}) {
  SpatialGISReport report;
  const std::size_t n = units.size();
  report.n_units = static_cast<int>(n);
  report.getis_ord_gi_star_z.assign(n, 0.0);
  report.local_moran_i.assign(n, 0.0);
  if (n <= 1) return report;

  const std::vector<std::vector<double>> W_geo =
      build_geodesic_weights(units, k_nearest, idw_power);

  // Spatial-Relational Divergence: ||W_geo - W_rel||_F / sqrt(N).
  if (!relational_adj.empty()) {
    double sq_diff_sum = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      double row_sum = 0.0;
      std::vector<double> rel_row(n, 0.0);
      if (i < relational_adj.size()) {
        for (std::size_t j = 0; j < n; ++j) {
          if (i == j) continue;
          if (j < relational_adj[i].size()) {
            const double w = detail::nonneg_finite(relational_adj[i][j]);
            rel_row[j] = w;
            row_sum += w;
          }
        }
      }
      if (row_sum > 0.0) {
        for (std::size_t j = 0; j < n; ++j) rel_row[j] /= row_sum;
      }
      for (std::size_t j = 0; j < n; ++j) {
        const double diff = W_geo[i][j] - rel_row[j];
        sq_diff_sum += diff * diff;
      }
    }
    report.spatial_relational_divergence =
        std::sqrt(sq_diff_sum) / std::sqrt(static_cast<double>(n));
  }

  // Extract sanitized field values and centered moments.
  std::vector<double> x(n, 0.0);
  double mean_x = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    x[i] = detail::finite_or(units[i].value, 0.0);
    mean_x += x[i];
  }
  mean_x /= static_cast<double>(n);

  std::vector<double> z(n, 0.0);
  double sum_z2 = 0.0;
  double sum_z4 = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    z[i] = x[i] - mean_x;
    const double z2 = z[i] * z[i];
    sum_z2 += z2;
    sum_z4 += z2 * z2;
  }

  const double dn = static_cast<double>(n);
  report.morans_i_expected = -1.0 / (dn - 1.0);
  const double m2 = sum_z2 / dn;
  if (m2 <= 1e-30) {
    // Zero-variance field: return finite, NaN-free null inference.
    report.morans_i = 0.0;
    report.morans_i_variance = 0.0;
    report.morans_i_z = 0.0;
    report.morans_i_p_two_sided = 1.0;
    return report;
  }

  // Weight sums S0, S1, S2 (Cliff & Ord 1981) and global/local Moran's I.
  double s0 = 0.0;
  double s1 = 0.0;
  double s2 = 0.0;
  double cross_sum = 0.0;
  std::vector<double> row_sums(n, 0.0);
  std::vector<double> col_sums(n, 0.0);

  for (std::size_t i = 0; i < n; ++i) {
    double lag_z = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      const double wij = W_geo[i][j];
      const double wji = W_geo[j][i];
      s0 += wij;
      const double sym = wij + wji;
      s1 += sym * sym;
      row_sums[i] += wij;
      col_sums[j] += wij;
      lag_z += wij * z[j];
    }
    report.local_moran_i[i] = (z[i] / m2) * lag_z;
    cross_sum += z[i] * lag_z;
  }
  s1 *= 0.5;
  for (std::size_t i = 0; i < n; ++i) {
    const double rc = row_sums[i] + col_sums[i];
    s2 += rc * rc;
  }

  if (s0 > 1e-30) {
    report.morans_i = (dn / s0) * (cross_sum / sum_z2);
    const double s0_sq = s0 * s0;
    double var_i = 0.0;
    if (n >= 4) {
      // Exact analytical randomization variance (Cliff & Ord 1981).
      const double b2 = (dn * sum_z4) / (sum_z2 * sum_z2);
      const double num1 = dn * ((dn * dn - 3.0 * dn + 3.0) * s1 - dn * s2 + 3.0 * s0_sq);
      const double num2 = b2 * ((dn * dn - dn) * s1 - 2.0 * dn * s2 + 6.0 * s0_sq);
      const double den = (dn - 1.0) * (dn - 2.0) * (dn - 3.0) * s0_sq;
      const double e_i2 = (num1 - num2) / den;
      var_i = e_i2 - report.morans_i_expected * report.morans_i_expected;
    } else {
      // Exact normality variance fallback for N in {2, 3}.
      const double e_i2 = (dn * dn * s1 - dn * s2 + 3.0 * s0_sq) / ((dn * dn - 1.0) * s0_sq);
      var_i = e_i2 - report.morans_i_expected * report.morans_i_expected;
    }
    report.morans_i_variance = (std::isfinite(var_i) && var_i > 0.0) ? var_i : 0.0;
    if (report.morans_i_variance > 1e-30) {
      report.morans_i_z =
          (report.morans_i - report.morans_i_expected) / std::sqrt(report.morans_i_variance);
      report.morans_i_p_two_sided = detail::normal_two_sided_p(report.morans_i_z);
    } else {
      report.morans_i_z = 0.0;
      report.morans_i_p_two_sided = 1.0;
    }
  }

  // Local Getis-Ord Gi* hotspot/coldspot z-scores (Ord & Getis 1995, self-weight included).
  const double std_x = std::sqrt(m2);
  int hotspots = 0;
  int coldspots = 0;
  for (std::size_t i = 0; i < n; ++i) {
    double max_nb_w = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      if (i != j && W_geo[i][j] > max_nb_w) max_nb_w = W_geo[i][j];
    }
    const double w_self = (max_nb_w > 0.0) ? max_nb_w : 1.0;

    double sum_wx = w_self * x[i];
    double sum_w = w_self;
    double sum_w2 = w_self * w_self;
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      const double w = W_geo[i][j];
      if (w > 0.0) {
        sum_wx += w * x[j];
        sum_w += w;
        sum_w2 += w * w;
      }
    }

    const double rad = (dn * sum_w2 - sum_w * sum_w) / (dn - 1.0);
    if (rad > 1e-30 && std_x > 1e-30) {
      const double gi_z = (sum_wx - mean_x * sum_w) / (std_x * std::sqrt(rad));
      report.getis_ord_gi_star_z[i] = detail::finite_or(gi_z, 0.0);
      if (report.getis_ord_gi_star_z[i] > kZCriticalTwoSided05) ++hotspots;
      if (report.getis_ord_gi_star_z[i] < -kZCriticalTwoSided05) ++coldspots;
    } else {
      report.getis_ord_gi_star_z[i] = 0.0;
    }
  }
  report.n_hotspots_p05 = hotspots;
  report.n_coldspots_p05 = coldspots;

  return report;
}

}  // namespace ploke::multilayer
