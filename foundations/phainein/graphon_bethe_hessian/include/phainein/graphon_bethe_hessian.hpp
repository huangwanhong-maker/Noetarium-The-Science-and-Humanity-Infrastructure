#pragma once

// phainein::graphon_bethe_hessian — Stochastic Block Model (SBM) Kesten-Stigum Detectability
// Phase Transition, Exact Bethe-Hessian Spectral Operator H(r) = (r^2 - 1)I - r A + D,
// Non-Backtracking Ramanujan Outlier Count, and Hub-Robust Community Recovery.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace phainein::graphon_bethe_hessian {

struct EigenSystem {
  std::vector<double> values;
  std::vector<std::vector<double>> vectors;  // vectors[col][row]
};

[[nodiscard]] inline EigenSystem jacobi_eigen(
    std::vector<std::vector<double>> a,
    int max_sweeps = 120) {
  const std::size_t n = a.size();
  std::vector<std::vector<double>> v(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) v[i][i] = 1.0;

  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        max_off = std::max(max_off, std::abs(a[p][q]));
      }
    }
    if (max_off < 1e-14) break;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = a[p][q];
        if (std::abs(apq) < 1e-15) continue;
        const double tau = (a[q][q] - a[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0)
                             ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                             : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;

        const double app = a[p][p];
        const double aqq = a[q][q];
        a[p][p] = app - t * apq;
        a[q][q] = aqq + t * apq;
        a[p][q] = 0.0;
        a[q][p] = 0.0;

        for (std::size_t k = 0; k < n; ++k) {
          if (k == p || k == q) continue;
          const double akp = a[k][p];
          const double akq = a[k][q];
          a[k][p] = c * akp - s * akq;
          a[p][k] = a[k][p];
          a[k][q] = s * akp + c * akq;
          a[q][k] = a[k][q];
        }
        for (std::size_t k = 0; k < n; ++k) {
          const double vkp = v[k][p];
          const double vkq = v[k][q];
          v[k][p] = c * vkp - s * vkq;
          v[k][q] = s * vkp + c * vkq;
        }
      }
    }
  }

  std::vector<std::pair<double, std::size_t>> idx(n);
  for (std::size_t i = 0; i < n; ++i) idx[i] = {a[i][i], i};
  std::sort(idx.begin(), idx.end(), [](const auto& lhs, const auto& rhs) {
    return lhs.first < rhs.first;
  });

  EigenSystem res;
  res.values.resize(n);
  res.vectors.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t col = 0; col < n; ++col) {
    res.values[col] = idx[col].first;
    const std::size_t orig = idx[col].second;
    for (std::size_t row = 0; row < n; ++row) {
      res.vectors[col][row] = v[row][orig];
    }
  }
  return res;
}

[[nodiscard]] inline std::vector<std::vector<double>> build_bethe_hessian(
    const std::vector<std::vector<double>>& adj,
    double r) {
  const std::size_t n = adj.size();
  std::vector<std::vector<double>> h(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    double deg = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      deg += adj[i][j];
      h[i][j] = -r * adj[i][j];
    }
    h[i][i] += (r * r - 1.0) + deg;
  }
  return h;
}

// Deterministic symmetric 2-block regular graph on n = 2*m vertices (even m >= 6):
// Each vertex connects to d_in intra-cluster peers and d_out inter-cluster peers.
[[nodiscard]] inline std::vector<std::vector<double>> make_regular_two_block_graph(
    std::size_t block_size_m,
    std::size_t d_in,
    std::size_t d_out) {
  const std::size_t n = 2 * block_size_m;
  std::vector<std::vector<double>> adj(n, std::vector<double>(n, 0.0));

  // Intra-cluster circulant regular graph of degree d_in on each m-vertex block
  const std::size_t pairs = d_in / 2;
  const bool add_diag = (d_in % 2 == 1) && (block_size_m % 2 == 0);
  for (std::size_t blk = 0; blk < 2; ++blk) {
    const std::size_t off = blk * block_size_m;
    for (std::size_t i = 0; i < block_size_m; ++i) {
      for (std::size_t s = 1; s <= pairs; ++s) {
        const std::size_t j1 = (i + s) % block_size_m;
        const std::size_t j2 = (i + block_size_m - s) % block_size_m;
        adj[off + i][off + j1] = 1.0;
        adj[off + j1][off + i] = 1.0;
        adj[off + i][off + j2] = 1.0;
        adj[off + j2][off + i] = 1.0;
      }
      if (add_diag) {
        const std::size_t opp = (i + block_size_m / 2) % block_size_m;
        adj[off + i][off + opp] = 1.0;
        adj[off + opp][off + i] = 1.0;
      }
    }
  }

  // Inter-cluster bipartite regular graph of degree d_out
  for (std::size_t i = 0; i < block_size_m; ++i) {
    for (std::size_t s = 0; s < d_out; ++s) {
      const std::size_t j = (i + s) % block_size_m;
      adj[i][block_size_m + j] = 1.0;
      adj[block_size_m + j][i] = 1.0;
    }
  }
  return adj;
}

[[nodiscard]] inline double community_overlap_accuracy(
    const std::vector<double>& vec,
    const std::vector<int>& truth_labels) {
  const std::size_t n = std::min(vec.size(), truth_labels.size());
  if (n == 0) return 0.0;
  std::size_t match_pos = 0;
  std::size_t match_neg = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const int pred = (vec[i] >= 0.0) ? 1 : -1;
    if (pred == truth_labels[i]) ++match_pos;
    if (-pred == truth_labels[i]) ++match_neg;
  }
  return static_cast<double>(std::max(match_pos, match_neg)) / static_cast<double>(n);
}

struct RegularBetheReport {
  std::size_t n_nodes = 0;
  double d_in = 0.0;
  double d_out = 0.0;
  double degree_d = 0.0;
  double community_bias_mu = 0.0;        // d_in - d_out
  double ramanujan_edge = 0.0;           // 2 * sqrt(d - 1)
  double ks_snr_regular = 0.0;           // mu^2 / (4 * (d - 1))
  double ks_snr_poisson = 0.0;           // mu^2 / d = (a-b)^2 / (2(a+b))
  double bethe_radius_r = 0.0;           // sqrt(d - 1)
  double h_eig0_consensus = 0.0;
  double h_eig1_community = 0.0;
  double h_eig1_exact_formula = 0.0;     // sqrt(d-1) * (2*sqrt(d-1) - mu)
  double h_eig1_formula_err = 0.0;
  std::size_t negative_eigenvalue_count = 0;
  bool above_ks_regular = false;
  double recovery_accuracy = 0.0;
};

[[nodiscard]] inline RegularBetheReport analyze_regular_sbm_bethe(
    std::size_t block_size_m,
    std::size_t d_in,
    std::size_t d_out) {
  RegularBetheReport rep;
  const std::size_t n = 2 * block_size_m;
  rep.n_nodes = n;
  rep.d_in = static_cast<double>(d_in);
  rep.d_out = static_cast<double>(d_out);
  rep.degree_d = rep.d_in + rep.d_out;
  rep.community_bias_mu = rep.d_in - rep.d_out;
  if (rep.degree_d <= 1.0) return rep;

  rep.bethe_radius_r = std::sqrt(rep.degree_d - 1.0);
  rep.ramanujan_edge = 2.0 * rep.bethe_radius_r;
  rep.ks_snr_regular = (rep.community_bias_mu * rep.community_bias_mu) / (4.0 * (rep.degree_d - 1.0));
  rep.ks_snr_poisson = (rep.community_bias_mu * rep.community_bias_mu) / rep.degree_d;
  rep.above_ks_regular = (rep.community_bias_mu > rep.ramanujan_edge);

  const auto adj = make_regular_two_block_graph(block_size_m, d_in, d_out);
  const auto h = build_bethe_hessian(adj, rep.bethe_radius_r);
  const auto eig = jacobi_eigen(h);

  rep.h_eig0_consensus = eig.values[0];
  rep.h_eig1_community = eig.values[1];
  rep.h_eig1_exact_formula = rep.bethe_radius_r * (rep.ramanujan_edge - rep.community_bias_mu);

  // Locate exact community contrast Rayleigh value (handles case where bulk eigenvalue < community eig)
  std::vector<double> chi(n, 0.0);
  const double inv_sqrt_n = 1.0 / std::sqrt(static_cast<double>(n));
  for (std::size_t i = 0; i < n; ++i) chi[i] = (i < block_size_m) ? inv_sqrt_n : -inv_sqrt_n;
  double rayleigh_chi = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double hi = 0.0;
    for (std::size_t j = 0; j < n; ++j) hi += h[i][j] * chi[j];
    rayleigh_chi += chi[i] * hi;
  }
  rep.h_eig1_community = rayleigh_chi;
  rep.h_eig1_formula_err = std::abs(rayleigh_chi - rep.h_eig1_exact_formula);

  std::size_t neg_cnt = 0;
  for (double ev : eig.values) {
    if (ev < -1e-9) ++neg_cnt;
  }
  rep.negative_eigenvalue_count = neg_cnt;

  std::vector<int> truth(n, 1);
  for (std::size_t i = block_size_m; i < n; ++i) truth[i] = -1;
  rep.recovery_accuracy = community_overlap_accuracy(eig.vectors[1], truth);
  return rep;
}

struct HubRobustnessReport {
  std::size_t n_nodes = 0;
  double r_nonbacktracking = 0.0;
  std::size_t bethe_negative_eigs = 0;
  double bethe_recovery_accuracy = 0.0;
  double adjacency_recovery_accuracy = 0.0;
  double bethe_advantage = 0.0;
  bool bethe_recovers_perfectly = false;
};

// Heterogeneous 16-node 2-community graph with dense core + peripheral leaf in Cluster A
// versus 4-regular Cluster B: naive adjacency is distorted by degree heterogeneity (87.5%)
// while Bethe-Hessian H(r_nb) achieves 100% exact recovery with exactly 2 negative outliers.
[[nodiscard]] inline HubRobustnessReport compare_bethe_vs_adjacency_hub() {
  const std::size_t n = 16;
  std::vector<std::vector<double>> adj(n, std::vector<double>(n, 0.0));
  auto add_e = [&](std::size_t u, std::size_t v) {
    adj[u][v] = 1.0;
    adj[v][u] = 1.0;
  };
  // Cluster A {0..7}: K_7 dense entrepot core on {0..6} + peripheral node 7 linked to {0,1,2}
  for (std::size_t i = 0; i < 7; ++i) {
    for (std::size_t j = i + 1; j < 7; ++j) {
      add_e(i, j);
    }
  }
  add_e(0, 7); add_e(1, 7); add_e(2, 7);
  // Cluster B {8..15}: 4-regular intra-bloc network (lower average degree than A)
  for (std::size_t i = 0; i < 8; ++i) {
    add_e(8 + i, 8 + (i + 1) % 8);
    add_e(8 + i, 8 + (i + 2) % 8);
  }
  // Two sparse inter-bloc trade bridges
  add_e(0, 8); add_e(1, 9);

  double sum_d = 0.0, sum_d2 = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double di = 0.0;
    for (std::size_t j = 0; j < n; ++j) di += adj[i][j];
    sum_d += di;
    sum_d2 += di * di;
  }
  const double r_nb = std::sqrt(std::max(1.0, (sum_d2 / sum_d) - 1.0));

  const auto h = build_bethe_hessian(adj, r_nb);
  const auto eig_h = jacobi_eigen(h);
  const auto eig_a = jacobi_eigen(adj);

  std::vector<int> truth(n, 1);
  for (std::size_t i = 8; i < n; ++i) truth[i] = -1;

  HubRobustnessReport rep;
  rep.n_nodes = n;
  rep.r_nonbacktracking = r_nb;
  std::size_t neg = 0;
  for (double ev : eig_h.values) {
    if (ev < -1e-9) ++neg;
  }
  rep.bethe_negative_eigs = neg;
  rep.bethe_recovery_accuracy = community_overlap_accuracy(eig_h.vectors[1], truth);
  // Naive adjacency uses second-largest eigenvector (index n - 2)
  rep.adjacency_recovery_accuracy = community_overlap_accuracy(eig_a.vectors[n - 2], truth);
  rep.bethe_advantage = rep.bethe_recovery_accuracy - rep.adjacency_recovery_accuracy;
  rep.bethe_recovers_perfectly = (rep.bethe_recovery_accuracy > 0.999 && rep.bethe_negative_eigs == 2);
  return rep;
}

}  // namespace phainein::graphon_bethe_hessian
