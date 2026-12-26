// Coalgebras, Final-Coalgebra Coinductive Behaviors, Probabilistic Bisimulation,
// and Kantorovich Behavioral Pseudometrics (`phainein::coalgebra_bisimulation`, ADR 0305).
//
// Directly mechanizes the coinductive nu-X final-coalgebra and Inf->Fin bisimulation
// compression pillar (`RP10`) of the Four Universal Formalisms for Generativity (ADR 0282).
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace phainein::coalgebra_bisimulation {

// ============================================================================
// 1. Probabilistic Labelled Transition System (Coalgebra S -> D(A x S) x O)
// ============================================================================

struct ProbabilisticLTS {
  std::size_t num_states{0};
  std::size_t num_actions{0};
  // transitions[a][s][s_next] >= 0, sum_{s_next} transitions[a][s][s_next] == 1
  std::vector<std::vector<std::vector<double>>> transitions{};
  // Discrete observable class per state (e.g. syntactic/institutional type)
  std::vector<int> labels{};
  // Continuous observable output in [0, 1] for behavioral pseudometric
  std::vector<double> outputs{};
};

struct BisimulationResult {
  std::vector<std::size_t> block_of{};
  std::size_t num_blocks{0};
  double compression_ratio{1.0};
  std::size_t refinement_rounds{0};
  double lumpability_residual{0.0};
  bool is_exact_lumpable{false};
  // Quotient transitions[a][B][C]
  std::vector<std::vector<std::vector<double>>> quotient_transitions{};
};

inline void validate_lts(const ProbabilisticLTS& lts) {
  if (lts.num_states == 0 || lts.num_actions == 0) {
    throw std::invalid_argument("ProbabilisticLTS requires num_states > 0 and num_actions > 0");
  }
  if (lts.transitions.size() != lts.num_actions) {
    throw std::invalid_argument("transitions outer size must equal num_actions");
  }
  if (lts.labels.size() != lts.num_states || lts.outputs.size() != lts.num_states) {
    throw std::invalid_argument("labels and outputs must have size num_states");
  }
  for (std::size_t a = 0; a < lts.num_actions; ++a) {
    if (lts.transitions[a].size() != lts.num_states) {
      throw std::invalid_argument("transitions[a] must have num_states rows");
    }
    for (std::size_t s = 0; s < lts.num_states; ++s) {
      if (lts.transitions[a][s].size() != lts.num_states) {
        throw std::invalid_argument("transitions[a][s] must have num_states cols");
      }
      double row_sum = 0.0;
      for (double p : lts.transitions[a][s]) {
        if (p < -1e-12) throw std::invalid_argument("negative transition probability");
        row_sum += p;
      }
      if (std::abs(row_sum - 1.0) > 1e-9) {
        throw std::invalid_argument("transition row must sum to 1");
      }
    }
  }
}

// ============================================================================
// 2. Exact Larsen-Skou Probabilistic Bisimulation Partition Refinement
// ============================================================================

inline BisimulationResult bisimulation_quotient(const ProbabilisticLTS& lts,
                                                double tol = 1e-10) {
  validate_lts(lts);
  const std::size_t n = lts.num_states;
  const std::size_t A = lts.num_actions;

  // Initial partition by (label, output within tol)
  std::vector<std::size_t> block_of(n, 0);
  std::vector<std::size_t> reps{};
  for (std::size_t s = 0; s < n; ++s) {
    bool found = false;
    for (std::size_t b = 0; b < reps.size(); ++b) {
      const std::size_t r = reps[b];
      if (lts.labels[s] == lts.labels[r] &&
          std::abs(lts.outputs[s] - lts.outputs[r]) <= tol) {
        block_of[s] = b;
        found = true;
        break;
      }
    }
    if (!found) {
      block_of[s] = reps.size();
      reps.push_back(s);
    }
  }
  std::size_t num_blocks = reps.size();
  std::size_t rounds = 0;

  while (true) {
    ++rounds;
    // Compute signature sig[s][a * num_blocks + C] = sum_{u in C} P[a][s][u]
    std::vector<std::vector<double>> sig(n, std::vector<double>(A * num_blocks, 0.0));
    for (std::size_t a = 0; a < A; ++a) {
      for (std::size_t s = 0; s < n; ++s) {
        for (std::size_t u = 0; u < n; ++u) {
          sig[s][a * num_blocks + block_of[u]] += lts.transitions[a][s][u];
        }
      }
    }

    // Refine each current block by signature equivalence within tol
    std::vector<std::size_t> next_block(n, 0);
    std::size_t next_num_blocks = 0;
    for (std::size_t b = 0; b < num_blocks; ++b) {
      std::vector<std::size_t> members{};
      for (std::size_t s = 0; s < n; ++s) {
        if (block_of[s] == b) members.push_back(s);
      }
      std::vector<std::size_t> sub_reps{};
      std::vector<std::size_t> sub_ids{};
      for (std::size_t s : members) {
        bool matched = false;
        for (std::size_t k = 0; k < sub_reps.size(); ++k) {
          const std::size_t r = sub_reps[k];
          double max_diff = 0.0;
          for (std::size_t j = 0; j < sig[s].size(); ++j) {
            max_diff = std::max(max_diff, std::abs(sig[s][j] - sig[r][j]));
          }
          if (max_diff <= tol) {
            next_block[s] = sub_ids[k];
            matched = true;
            break;
          }
        }
        if (!matched) {
          sub_reps.push_back(s);
          sub_ids.push_back(next_num_blocks);
          next_block[s] = next_num_blocks++;
        }
      }
    }

    if (next_num_blocks == num_blocks) {
      break;
    }
    block_of = std::move(next_block);
    num_blocks = next_num_blocks;
  }

  // Construct quotient transition kernel and exact lumpability residual
  BisimulationResult res{};
  res.block_of = block_of;
  res.num_blocks = num_blocks;
  res.compression_ratio = static_cast<double>(n) / static_cast<double>(num_blocks);
  res.refinement_rounds = rounds;
  res.quotient_transitions.assign(
      A, std::vector<std::vector<double>>(num_blocks, std::vector<double>(num_blocks, 0.0)));

  std::vector<std::size_t> block_rep(num_blocks, n);
  for (std::size_t s = 0; s < n; ++s) {
    if (block_rep[block_of[s]] == n) block_rep[block_of[s]] = s;
  }

  double max_lump_err = 0.0;
  for (std::size_t a = 0; a < A; ++a) {
    for (std::size_t b = 0; b < num_blocks; ++b) {
      const std::size_t r = block_rep[b];
      for (std::size_t u = 0; u < n; ++u) {
        res.quotient_transitions[a][b][block_of[u]] += lts.transitions[a][r][u];
      }
      for (std::size_t s = 0; s < n; ++s) {
        if (block_of[s] != b) continue;
        std::vector<double> agg(num_blocks, 0.0);
        for (std::size_t u = 0; u < n; ++u) {
          agg[block_of[u]] += lts.transitions[a][s][u];
        }
        for (std::size_t c = 0; c < num_blocks; ++c) {
          max_lump_err = std::max(max_lump_err,
                                  std::abs(agg[c] - res.quotient_transitions[a][b][c]));
        }
      }
    }
  }
  res.lumpability_residual = max_lump_err;
  res.is_exact_lumpable = (max_lump_err <= 10.0 * tol);
  return res;
}

// ============================================================================
// 3. Exact Finite Bipartite W_1 (Earth Mover / Kantorovich) Solver
// ============================================================================

namespace detail {

struct Edge {
  int to;
  int rev;
  double cap;
  double cost;
};

// Exact minimum-cost bipartite transport W_1(mu, nu; dist) via successive shortest
// augmenting paths (Bellman-Ford on residual graph of size 2n + 2).
inline double exact_wasserstein_1(const std::vector<double>& mu,
                                  const std::vector<double>& nu,
                                  const std::vector<std::vector<double>>& dist) {
  const int n = static_cast<int>(mu.size());
  const int S = 2 * n;
  const int T = 2 * n + 1;
  const int V = 2 * n + 2;
  std::vector<std::vector<Edge>> g(static_cast<std::size_t>(V));

  auto add_edge = [&](int u, int v, double cap, double cost) {
    Edge a{v, static_cast<int>(g[static_cast<std::size_t>(v)].size()), cap, cost};
    Edge b{u, static_cast<int>(g[static_cast<std::size_t>(u)].size()), 0.0, -cost};
    g[static_cast<std::size_t>(u)].push_back(a);
    g[static_cast<std::size_t>(v)].push_back(b);
  };

  double total_supply = 0.0;
  for (int i = 0; i < n; ++i) {
    if (mu[static_cast<std::size_t>(i)] > 1e-15) {
      add_edge(S, i, mu[static_cast<std::size_t>(i)], 0.0);
      total_supply += mu[static_cast<std::size_t>(i)];
    }
    if (nu[static_cast<std::size_t>(i)] > 1e-15) {
      add_edge(n + i, T, nu[static_cast<std::size_t>(i)], 0.0);
    }
    for (int j = 0; j < n; ++j) {
      add_edge(i, n + j, 1.0, dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]);
    }
  }

  double flow = 0.0;
  double total_cost = 0.0;
  const double INF = 1e100;

  while (flow < total_supply - 1e-14) {
    std::vector<double> d(static_cast<std::size_t>(V), INF);
    std::vector<int> pv(static_cast<std::size_t>(V), -1);
    std::vector<int> pe(static_cast<std::size_t>(V), -1);
    d[static_cast<std::size_t>(S)] = 0.0;

    for (int it = 0; it < V - 1; ++it) {
      bool updated = false;
      for (int u = 0; u < V; ++u) {
        if (d[static_cast<std::size_t>(u)] >= INF * 0.5) continue;
        const auto& adj = g[static_cast<std::size_t>(u)];
        for (int ei = 0; ei < static_cast<int>(adj.size()); ++ei) {
          const auto& e = adj[static_cast<std::size_t>(ei)];
          if (e.cap > 1e-15) {
            const double nd = d[static_cast<std::size_t>(u)] + e.cost;
            if (nd + 1e-14 < d[static_cast<std::size_t>(e.to)]) {
              d[static_cast<std::size_t>(e.to)] = nd;
              pv[static_cast<std::size_t>(e.to)] = u;
              pe[static_cast<std::size_t>(e.to)] = ei;
              updated = true;
            }
          }
        }
      }
      if (!updated) break;
    }

    if (pv[static_cast<std::size_t>(T)] == -1) break;
    double push = total_supply - flow;
    for (int v = T; v != S; v = pv[static_cast<std::size_t>(v)]) {
      const int u = pv[static_cast<std::size_t>(v)];
      const int ei = pe[static_cast<std::size_t>(v)];
      push = std::min(push, g[static_cast<std::size_t>(u)][static_cast<std::size_t>(ei)].cap);
    }
    for (int v = T; v != S; v = pv[static_cast<std::size_t>(v)]) {
      const int u = pv[static_cast<std::size_t>(v)];
      const int ei = pe[static_cast<std::size_t>(v)];
      auto& e = g[static_cast<std::size_t>(u)][static_cast<std::size_t>(ei)];
      e.cap -= push;
      g[static_cast<std::size_t>(v)][static_cast<std::size_t>(e.rev)].cap += push;
    }
    flow += push;
    total_cost += push * d[static_cast<std::size_t>(T)];
  }
  return std::max(0.0, total_cost);
}

// Symmetric Jacobi eigenvalues for small PSD Gram matrices (Hankel SVD)
inline std::vector<double> symmetric_jacobi_eigenvalues(std::vector<std::vector<double>> A,
                                                        int max_sweeps = 80) {
  const std::size_t n = A.size();
  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        max_off = std::max(max_off, std::abs(A[p][q]));
      }
    }
    if (max_off < 1e-14) break;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = A[p][q];
        if (std::abs(apq) < 1e-15) continue;
        const double tau = (A[q][q] - A[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0) ? 1.0 / (tau + std::sqrt(1.0 + tau * tau))
                                      : -1.0 / (-tau + std::sqrt(1.0 + tau * tau));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;
        const double app = A[p][p];
        const double aqq = A[q][q];
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = 0.0;
        A[q][p] = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
          if (r == p || r == q) continue;
          const double arp = A[r][p];
          const double arq = A[r][q];
          A[r][p] = c * arp - s * arq;
          A[p][r] = A[r][p];
          A[r][q] = s * arp + c * arq;
          A[q][r] = A[r][q];
        }
      }
    }
  }
  std::vector<double> eigs(n);
  for (std::size_t i = 0; i < n; ++i) eigs[i] = std::max(0.0, A[i][i]);
  std::sort(eigs.begin(), eigs.end(), std::greater<double>());
  return eigs;
}

}  // namespace detail

// ============================================================================
// 4. Desharnais-van Breugel-Worrell Kantorovich Behavioral Pseudometric
// ============================================================================

struct BehavioralMetricResult {
  std::vector<std::vector<double>> dist{};
  std::size_t iterations{0};
  double fixed_point_residual{0.0};
  double max_triangle_violation{0.0};
  double max_within_block_dist{0.0};
  double min_between_block_dist{0.0};
  bool kernel_matches_bisimulation{false};
};

inline BehavioralMetricResult behavioral_pseudometric(const ProbabilisticLTS& lts,
                                                      double discount = 0.85,
                                                      std::size_t max_iters = 200,
                                                      double tol = 1e-11) {
  validate_lts(lts);
  if (discount <= 0.0 || discount >= 1.0) {
    throw std::invalid_argument("discount must lie strictly inside (0, 1)");
  }
  const std::size_t n = lts.num_states;
  const std::size_t A = lts.num_actions;

  std::vector<std::vector<double>> d(n, std::vector<double>(n, 0.0));
  std::size_t iter = 0;
  double residual = 0.0;

  for (iter = 1; iter <= max_iters; ++iter) {
    std::vector<std::vector<double>> d_next(n, std::vector<double>(n, 0.0));
    residual = 0.0;
    for (std::size_t s = 0; s < n; ++s) {
      for (std::size_t t = s + 1; t < n; ++t) {
        double base = (lts.labels[s] != lts.labels[t])
                          ? 1.0
                          : std::abs(lts.outputs[s] - lts.outputs[t]);
        double val = base;
        for (std::size_t a = 0; a < A; ++a) {
          const double w1 = detail::exact_wasserstein_1(
              lts.transitions[a][s], lts.transitions[a][t], d);
          val = std::max(val, discount * w1);
        }
        val = std::min(1.0, val);
        d_next[s][t] = val;
        d_next[t][s] = val;
        residual = std::max(residual, std::abs(val - d[s][t]));
      }
    }
    d = std::move(d_next);
    if (residual <= tol) break;
  }

  // Verify triangle inequality across all triples
  double max_tri = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      for (std::size_t k = 0; k < n; ++k) {
        max_tri = std::max(max_tri, d[i][k] - (d[i][j] + d[j][k]));
      }
    }
  }

  // Cross-check kernel d(s,t) == 0 against exact Larsen-Skou bisimulation quotient
  const auto bisim = bisimulation_quotient(lts, 1e-10);
  double max_in = 0.0;
  double min_out = std::numeric_limits<double>::infinity();
  for (std::size_t s = 0; s < n; ++s) {
    for (std::size_t t = s + 1; t < n; ++t) {
      if (bisim.block_of[s] == bisim.block_of[t]) {
        max_in = std::max(max_in, d[s][t]);
      } else {
        min_out = std::min(min_out, d[s][t]);
      }
    }
  }
  if (!std::isfinite(min_out)) min_out = 0.0;

  BehavioralMetricResult out{};
  out.dist = std::move(d);
  out.iterations = iter;
  out.fixed_point_residual = residual;
  out.max_triangle_violation = max_tri;
  out.max_within_block_dist = max_in;
  out.min_between_block_dist = min_out;
  out.kernel_matches_bisimulation =
      (max_in <= 1e-8) && (bisim.num_blocks == 1 || min_out > 1e-7);
  return out;
}

// ============================================================================
// 5. Coinductive Final-Coalgebra Stream Hankel Compression (ADR 0282 RP10)
// ============================================================================

struct HankelCoalgebraResult {
  std::size_t window{0};
  std::size_t effective_rank{0};
  double compression_ratio{1.0};
  std::vector<double> singular_values{};
};

inline HankelCoalgebraResult coinductive_hankel_audit(const std::vector<double>& stream_obs,
                                                      std::size_t window,
                                                      double sv_tol = 1e-6) {
  if (window == 0 || stream_obs.size() < 2 * window - 1) {
    throw std::invalid_argument("stream_obs must have length >= 2*window - 1");
  }
  // Gram matrix G = H^T H where H_{i,j} = stream_obs[i + j]
  std::vector<std::vector<double>> G(window, std::vector<double>(window, 0.0));
  for (std::size_t i = 0; i < window; ++i) {
    for (std::size_t j = 0; j < window; ++j) {
      double s = 0.0;
      for (std::size_t k = 0; k < window; ++k) {
        s += stream_obs[k + i] * stream_obs[k + j];
      }
      G[i][j] = s;
    }
  }
  const auto eigs = detail::symmetric_jacobi_eigenvalues(G);
  HankelCoalgebraResult res{};
  res.window = window;
  res.singular_values.resize(window);
  for (std::size_t i = 0; i < window; ++i) {
    res.singular_values[i] = std::sqrt(std::max(0.0, eigs[i]));
    if (res.singular_values[i] > sv_tol) ++res.effective_rank;
  }
  res.compression_ratio =
      static_cast<double>(stream_obs.size()) /
      static_cast<double>(std::max<std::size_t>(1, res.effective_rank));
  return res;
}

}  // namespace phainein::coalgebra_bisimulation
