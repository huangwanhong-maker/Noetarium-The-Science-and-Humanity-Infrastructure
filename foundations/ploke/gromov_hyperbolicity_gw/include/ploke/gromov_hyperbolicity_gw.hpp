#pragma once

// ploke::gromov_hyperbolicity_gw — Exact 4-Point Gromov Delta-Hyperbolicity
// and Coordinate-Free Gromov-Wasserstein Metric-Measure Network Distortion
// (Gromov 1987; Memoli 2011; 2025-2026 Urban & Economic Network Geometry).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <vector>

namespace ploke::gromov_hyperbolicity_gw {

using DistMatrix = std::vector<std::vector<double>>;

struct HyperbolicityReport {
  std::size_t n_nodes{0};
  double delta_hyperbolicity{0.0};
  double diameter{0.0};
  double relative_hyperbolicity{0.0};  // 2 * delta / diameter
  bool is_exact_tree{false};           // delta == 0
};

struct GromovWassersteinReport {
  std::size_t n_nodes{0};
  double gw2_squared{0.0};
  double gw2_distance{0.0};
  std::vector<std::size_t> optimal_permutation;
};

// All-pairs shortest-path metric via Floyd-Warshall from weighted adjacency (0 = no edge).
inline DistMatrix shortest_path_metric(const DistMatrix& weight_adj) {
  const std::size_t n = weight_adj.size();
  constexpr double kInf = 1e12;
  DistMatrix d(n, std::vector<double>(n, kInf));
  for (std::size_t i = 0; i < n; ++i) {
    d[i][i] = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      if (i != j && weight_adj[i][j] > 0.0) d[i][j] = weight_adj[i][j];
    }
  }
  for (std::size_t k = 0; k < n; ++k) {
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        if (d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
      }
    }
  }
  return d;
}

// Exact 4-point Gromov delta-hyperbolicity:
//   delta(X) = max_{x,y,z,w} 0.5 * (S_(1) - S_(2)),
// where S_(1) >= S_(2) >= S_(3) are the three pairwise sums
//   d(x,y)+d(z,w), d(x,z)+d(y,w), d(x,w)+d(y,z).
// Exact theorem: delta(X) == 0 iff (X, d) embeds isometrically in a tree!
inline HyperbolicityReport compute_gromov_hyperbolicity(const DistMatrix& d) {
  HyperbolicityReport rep;
  const std::size_t n = d.size();
  rep.n_nodes = n;
  if (n < 2) return rep;

  double diam = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) diam = std::max(diam, d[i][j]);
  }
  rep.diameter = diam;

  double max_delta = 0.0;
  for (std::size_t x = 0; x < n; ++x) {
    for (std::size_t y = x + 1; y < n; ++y) {
      for (std::size_t z = y + 1; z < n; ++z) {
        for (std::size_t w = z + 1; w < n; ++w) {
          double s1 = d[x][y] + d[z][w];
          double s2 = d[x][z] + d[y][w];
          double s3 = d[x][w] + d[y][z];
          if (s1 < s2) std::swap(s1, s2);
          if (s2 < s3) std::swap(s2, s3);
          if (s1 < s2) std::swap(s1, s2);
          const double del = 0.5 * (s1 - s2);
          if (del > max_delta) max_delta = del;
        }
      }
    }
  }
  rep.delta_hyperbolicity = max_delta;
  rep.relative_hyperbolicity = (diam > 1e-12) ? (2.0 * max_delta / diam) : 0.0;
  rep.is_exact_tree = (max_delta < 1e-11);
  return rep;
}

// Exact permutation-minimized Gromov-Wasserstein-2 distance on uniform n-node metric measure spaces
// (n <= 8 exact via std::next_permutation over S_n; invariant under arbitrary vertex relabeling!).
//   GW_2^2(X, Y) = min_{sigma in S_n} (1 / n^2) * sum_{i, k} |dX(i, k) - dY(sigma(i), sigma(k))|^2.
inline GromovWassersteinReport compute_exact_gw2_uniform(const DistMatrix& d_x, const DistMatrix& d_y) {
  GromovWassersteinReport rep;
  const std::size_t n = d_x.size();
  rep.n_nodes = n;
  if (n == 0 || d_y.size() != n) return rep;

  std::vector<std::size_t> perm(n);
  std::iota(perm.begin(), perm.end(), 0);
  double best_sq = std::numeric_limits<double>::infinity();
  std::vector<std::size_t> best_perm = perm;
  const double inv_n2 = 1.0 / static_cast<double>(n * n);

  do {
    double acc = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const std::size_t pi = perm[i];
      for (std::size_t k = 0; k < n; ++k) {
        const double diff = d_x[i][k] - d_y[pi][perm[k]];
        acc += diff * diff;
      }
    }
    const double gw_sq = acc * inv_n2;
    if (gw_sq < best_sq) {
      best_sq = gw_sq;
      best_perm = perm;
    }
  } while (std::next_permutation(perm.begin(), perm.end()));

  rep.gw2_squared = best_sq;
  rep.gw2_distance = std::sqrt(std::max(0.0, best_sq));
  rep.optimal_permutation = std::move(best_perm);
  return rep;
}

inline DistMatrix permute_metric(const DistMatrix& d, const std::vector<std::size_t>& perm) {
  const std::size_t n = d.size();
  DistMatrix out(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) out[i][j] = d[perm[i]][perm[j]];
  }
  return out;
}

}  // namespace ploke::gromov_hyperbolicity_gw
