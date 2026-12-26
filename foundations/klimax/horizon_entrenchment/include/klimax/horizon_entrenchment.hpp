// Horizon-Stratified Invariants, Wimsatt Generative Entrenchment & Non-Markovian
// Mori-Zwanzig Memory Kernels (`klimax::horizon_entrenchment`, ADR 0193 / ADR 0295).
//
// Realizes `paper-horizon-stratified-invariants-generative-entrenchment`,
// `paper-cumulative-meta-knowledge-nonmarkovian-generativity`, and
// `paper-developmental-cascades-vs-timeless-gauge-compression`.
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <vector>

namespace klimax::horizon_entrenchment {

// ============================================================================
// 1. Wimsatt Generative Entrenchment & Horizon-Stratified Persistence
// ============================================================================

struct HorizonLayerNode {
  double timescale_tau = 1.0;          // slow structural (large tau) vs fast tactical (small tau)
  double local_perturbation_cost = 1.0;// direct alteration cost
};

struct EntrenchmentReport {
  std::vector<std::size_t> downstream_cone_size;  // number of downstream dependent invariants
  std::vector<double> entrenchment_cost;          // total cascading alteration cost across cone
  std::vector<double> fast_shock_persistence;     // exp(-dt_fast / tau_i)
  std::vector<double> slow_shock_persistence;     // exp(-dt_slow / tau_i)
  bool upstream_strictly_more_entrenched = false;
  std::size_t most_entrenched_node = 0;
};

// Directed edge (u -> v) means downstream invariant v depends structurally on upstream invariant u.
inline EntrenchmentReport audit_generative_entrenchment(
    const std::vector<HorizonLayerNode>& nodes,
    const std::vector<std::pair<std::size_t, std::size_t>>& dependencies,
    double fast_shock_dt = 0.5,
    double slow_shock_dt = 25.0) {
  const std::size_t n = nodes.size();
  if (n == 0) throw std::invalid_argument("audit_generative_entrenchment: empty node list");
  std::vector<std::vector<std::size_t>> adj(n);
  for (const auto& [u, v] : dependencies) {
    if (u >= n || v >= n) throw std::invalid_argument("audit_generative_entrenchment: edge out of range");
    adj[u].push_back(v);
  }

  EntrenchmentReport rep;
  rep.downstream_cone_size.assign(n, 0);
  rep.entrenchment_cost.assign(n, 0.0);
  rep.fast_shock_persistence.assign(n, 0.0);
  rep.slow_shock_persistence.assign(n, 0.0);

  for (std::size_t src = 0; src < n; ++src) {
    if (!(nodes[src].timescale_tau > 0.0)) {
      throw std::invalid_argument("audit_generative_entrenchment: timescale_tau must be > 0");
    }
    rep.fast_shock_persistence[src] = std::exp(-fast_shock_dt / nodes[src].timescale_tau);
    rep.slow_shock_persistence[src] = std::exp(-slow_shock_dt / nodes[src].timescale_tau);

    // BFS downstream reachability cone
    std::vector<char> vis(n, 0);
    std::queue<std::size_t> q;
    vis[src] = 1;
    q.push(src);
    double cost = 0.0;
    std::size_t cone = 0;
    while (!q.empty()) {
      const std::size_t u = q.front();
      q.pop();
      cost += nodes[u].local_perturbation_cost;
      if (u != src) ++cone;
      for (std::size_t v : adj[u]) {
        if (!vis[v]) {
          vis[v] = 1;
          q.push(v);
        }
      }
    }
    rep.downstream_cone_size[src] = cone;
    rep.entrenchment_cost[src] = cost;
    if (cost > rep.entrenchment_cost[rep.most_entrenched_node]) rep.most_entrenched_node = src;
  }

  // Check whether every edge (u -> v) satisfies entrenchment_cost[u] > entrenchment_cost[v]
  // (holds strictly on any DAG with positive local costs!).
  bool mono = !dependencies.empty();
  for (const auto& [u, v] : dependencies) {
    if (!(rep.entrenchment_cost[u] > rep.entrenchment_cost[v])) {
      mono = false;
      break;
    }
  }
  rep.upstream_strictly_more_entrenched = mono;
  return rep;
}

// ============================================================================
// 2. Non-Markovian Mori-Zwanzig Volterra Memory Kernel vs Markovian Projection
//    x_{t+1} = x_t + dt * (-alpha * x_t - dt * sum_{s=0}^t K(t-s) * x_s + forcing[t])
//    with exponential memory kernel K(tau) = gamma * exp(-tau / tau_mem) vs.
//    memoryless Markov approximation x_{t+1} = x_t + dt * (-(alpha + gamma_eff) * x_t + forcing[t])
//    where gamma_eff = integral_0^infty K(tau) d tau = gamma * tau_mem.
// ============================================================================

struct MoriZwanzigReport {
  std::vector<double> nonmarkov_trajectory;
  std::vector<double> markov_trajectory;
  double max_memory_projection_error = 0.0;  // max_t |x_NM(t) - x_M(t)|
  double final_memory_hysteresis = 0.0;      // |x_NM(T) - x_M(T)|
  double integrated_memory_weight = 0.0;     // gamma * tau_mem
  bool nonmarkovian_memory_significant = false;
};

inline MoriZwanzigReport simulate_mori_zwanzig_memory(double x0,
                                                      double base_decay_alpha,
                                                      double memory_gamma,
                                                      double memory_tau,
                                                      const std::vector<double>& forcing,
                                                      double dt = 0.05) {
  if (!(memory_tau > 0.0) || !(dt > 0.0) || forcing.empty()) {
    throw std::invalid_argument("simulate_mori_zwanzig_memory: invalid parameters");
  }
  const std::size_t T = forcing.size();
  std::vector<double> x_nm(T + 1, 0.0), x_m(T + 1, 0.0);
  x_nm[0] = x0;
  x_m[0] = x0;

  // Discrete quadrature weight matching integral of memory kernel over [0, infty)
  const double gamma_eff = memory_gamma * memory_tau;
  double max_err = 0.0;
  for (std::size_t t = 0; t < T; ++t) {
    double mem_term = 0.0;
    for (std::size_t s = 0; s <= t; ++s) {
      const double lag = static_cast<double>(t - s) * dt;
      mem_term += memory_gamma * std::exp(-lag / memory_tau) * x_nm[s] * dt;
    }
    x_nm[t + 1] = x_nm[t] + dt * (-base_decay_alpha * x_nm[t] - mem_term + forcing[t]);
    x_m[t + 1] = x_m[t] + dt * (-(base_decay_alpha + gamma_eff) * x_m[t] + forcing[t]);
    max_err = std::max(max_err, std::fabs(x_nm[t + 1] - x_m[t + 1]));
  }

  return MoriZwanzigReport{
      x_nm,
      x_m,
      max_err,
      std::fabs(x_nm.back() - x_m.back()),
      gamma_eff,
      max_err > 1e-2,
  };
}

}  // namespace klimax::horizon_entrenchment
