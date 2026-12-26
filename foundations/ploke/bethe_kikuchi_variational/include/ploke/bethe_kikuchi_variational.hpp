#pragma once

// ploke::bethe_kikuchi_variational — Exact Bethe-Peierls Variational Free Energy,
// Belief Propagation Tree Exactness, and Chertkov-Chernyak Loop-Series Correction
// on Ferromagnetic and Frustrated Ising Cycles.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace ploke::bethe_kikuchi_variational {

struct IsingEdge {
  std::size_t u = 0;
  std::size_t v = 0;
  double J = 0.0;
};

struct ExactIsingReport {
  double log_z_exact = 0.0;
  double free_energy_exact = 0.0;
  std::vector<double> magnetizations;
};

[[nodiscard]] inline ExactIsingReport solve_ising_exact(
    std::size_t n,
    const std::vector<IsingEdge>& edges,
    const std::vector<double>& fields) {
  ExactIsingReport rep;
  rep.magnetizations.assign(n, 0.0);
  const std::size_t total = static_cast<std::size_t>(1) << n;
  double max_neg_e = -1e300;
  std::vector<double> neg_e(total, 0.0);
  for (std::size_t mask = 0; mask < total; ++mask) {
    double e_pos = 0.0;  // -E(sigma) = sum J s_u s_v + sum h_i s_i
    for (std::size_t i = 0; i < n; ++i) {
      const double si = ((mask >> i) & 1U) ? 1.0 : -1.0;
      e_pos += fields[i] * si;
    }
    for (const auto& ed : edges) {
      const double su = ((mask >> ed.u) & 1U) ? 1.0 : -1.0;
      const double sv = ((mask >> ed.v) & 1U) ? 1.0 : -1.0;
      e_pos += ed.J * su * sv;
    }
    neg_e[mask] = e_pos;
    if (e_pos > max_neg_e) max_neg_e = e_pos;
  }
  double z_shifted = 0.0;
  for (std::size_t mask = 0; mask < total; ++mask) {
    const double w = std::exp(neg_e[mask] - max_neg_e);
    z_shifted += w;
    for (std::size_t i = 0; i < n; ++i) {
      const double si = ((mask >> i) & 1U) ? 1.0 : -1.0;
      rep.magnetizations[i] += w * si;
    }
  }
  for (std::size_t i = 0; i < n; ++i) rep.magnetizations[i] /= z_shifted;
  rep.log_z_exact = max_neg_e + std::log(z_shifted);
  rep.free_energy_exact = -rep.log_z_exact;
  return rep;
}

struct BetheBpReport {
  double free_energy_bethe = 0.0;
  double free_energy_exact = 0.0;
  double bethe_error = 0.0;
  double max_marginal_error = 0.0;
  std::vector<double> bp_magnetizations;
  bool bp_converged = false;
};

[[nodiscard]] inline BetheBpReport solve_bethe_bp(
    std::size_t n,
    const std::vector<IsingEdge>& edges,
    const std::vector<double>& fields,
    int max_iters = 200) {
  const auto exact = solve_ising_exact(n, edges, fields);
  const std::size_t m = edges.size();
  std::vector<std::vector<std::pair<std::size_t, std::size_t>>> adj(n);
  for (std::size_t e = 0; e < m; ++e) {
    adj[edges[e].u].push_back({edges[e].v, e});
    adj[edges[e].v].push_back({edges[e].u, e});
  }

  // Directed messages: msg_p[dir] = m(+1), msg_m[dir] = m(-1); dir = 2*e (u->v), 2*e+1 (v->u)
  std::vector<std::array<double, 2>> msg(2 * m, {0.5, 0.5});
  std::vector<std::array<double, 2>> next_msg = msg;

  bool converged = false;
  for (int it = 0; it < max_iters; ++it) {
    double max_diff = 0.0;
    for (std::size_t e = 0; e < m; ++e) {
      for (int rev = 0; rev < 2; ++rev) {
        const std::size_t src = (rev == 0) ? edges[e].u : edges[e].v;
        const std::size_t dir = 2 * e + static_cast<std::size_t>(rev);
        const double J = edges[e].J;

        // Cavity belief on src excluding edge e
        double cav_m = std::exp(-fields[src]);
        double cav_p = std::exp(fields[src]);
        for (const auto& [nb, e_in] : adj[src]) {
          if (e_in == e) continue;
          const std::size_t in_dir = (edges[e_in].u == nb) ? (2 * e_in) : (2 * e_in + 1);
          cav_m *= msg[in_dir][0];
          cav_p *= msg[in_dir][1];
        }
        const double out_m = cav_m * std::exp(J) + cav_p * std::exp(-J);
        const double out_p = cav_m * std::exp(-J) + cav_p * std::exp(J);
        const double z = out_m + out_p;
        const double nm = out_m / z;
        const double np = out_p / z;
        max_diff = std::max(max_diff, std::abs(nm - msg[dir][0]) + std::abs(np - msg[dir][1]));
        next_msg[dir] = {nm, np};
      }
    }
    msg = next_msg;
    if (max_diff < 1e-13) {
      converged = true;
      break;
    }
  }

  // Node beliefs b_i(s) and Bethe free energy F_Bethe
  std::vector<std::array<double, 2>> b_node(n, {0.5, 0.5});
  std::vector<double> bp_mag(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    double bm = std::exp(-fields[i]);
    double bp = std::exp(fields[i]);
    for (const auto& [nb, e_in] : adj[i]) {
      const std::size_t in_dir = (edges[e_in].u == nb) ? (2 * e_in) : (2 * e_in + 1);
      bm *= msg[in_dir][0];
      bp *= msg[in_dir][1];
    }
    const double z = bm + bp;
    b_node[i] = {bm / z, bp / z};
    bp_mag[i] = b_node[i][1] - b_node[i][0];
  }

  auto xlogx = [](double x) { return (x > 1e-300) ? (x * std::log(x)) : 0.0; };

  double f_bethe = 0.0;
  // Pairwise terms: sum_{e=(u,v)} sum_{su,sv} b_{uv}(su,sv) * (ln b_{uv}(su,sv) - J su sv)
  for (std::size_t e = 0; e < m; ++e) {
    const std::size_t u = edges[e].u;
    const std::size_t v = edges[e].v;
    const double J = edges[e].J;
    double cu[2] = {std::exp(-fields[u]), std::exp(fields[u])};
    double cv[2] = {std::exp(-fields[v]), std::exp(fields[v])};
    for (const auto& [nb, e_in] : adj[u]) {
      if (e_in == e) continue;
      const std::size_t in_dir = (edges[e_in].u == nb) ? (2 * e_in) : (2 * e_in + 1);
      cu[0] *= msg[in_dir][0];
      cu[1] *= msg[in_dir][1];
    }
    for (const auto& [nb, e_in] : adj[v]) {
      if (e_in == e) continue;
      const std::size_t in_dir = (edges[e_in].u == nb) ? (2 * e_in) : (2 * e_in + 1);
      cv[0] *= msg[in_dir][0];
      cv[1] *= msg[in_dir][1];
    }
    double pair[2][2];
    double zp = 0.0;
    for (int a = 0; a < 2; ++a) {
      for (int b = 0; b < 2; ++b) {
        const double sa = (a == 1) ? 1.0 : -1.0;
        const double sb = (b == 1) ? 1.0 : -1.0;
        pair[a][b] = cu[a] * cv[b] * std::exp(J * sa * sb);
        zp += pair[a][b];
      }
    }
    for (int a = 0; a < 2; ++a) {
      for (int b = 0; b < 2; ++b) {
        const double sa = (a == 1) ? 1.0 : -1.0;
        const double sb = (b == 1) ? 1.0 : -1.0;
        const double p = pair[a][b] / zp;
        f_bethe += xlogx(p) - p * (J * sa * sb);
      }
    }
  }
  // Node overcounting entropy correction & local field energy
  for (std::size_t i = 0; i < n; ++i) {
    const double deg = static_cast<double>(adj[i].size());
    const double ent_term = xlogx(b_node[i][0]) + xlogx(b_node[i][1]);
    f_bethe -= (deg - 1.0) * ent_term;
    f_bethe -= fields[i] * bp_mag[i];
  }

  BetheBpReport rep;
  rep.free_energy_bethe = f_bethe;
  rep.free_energy_exact = exact.free_energy_exact;
  rep.bethe_error = std::abs(f_bethe - exact.free_energy_exact);
  double mmax = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    mmax = std::max(mmax, std::abs(bp_mag[i] - exact.magnetizations[i]));
  }
  rep.max_marginal_error = mmax;
  rep.bp_magnetizations = std::move(bp_mag);
  rep.bp_converged = converged;
  return rep;
}

struct LoopSeriesCycleReport {
  std::size_t cycle_len = 0;
  double free_energy_exact = 0.0;
  double free_energy_bethe = 0.0;
  double loop_correction_r = 0.0;          // prod_e tanh(J_e)
  double free_energy_chertkov_chernyak = 0.0;  // F_Bethe - ln(1 + r)
  double bethe_error = 0.0;
  double loop_series_error = 0.0;
  bool loop_series_exact = false;
};

[[nodiscard]] inline LoopSeriesCycleReport audit_chertkov_chernyak_cycle(
    const std::vector<double>& edge_couplings) {
  const std::size_t n = edge_couplings.size();
  std::vector<IsingEdge> edges;
  edges.reserve(n);
  double r_loop = 1.0;
  double log_z_bethe = static_cast<double>(n) * std::log(2.0);
  for (std::size_t i = 0; i < n; ++i) {
    edges.push_back({i, (i + 1) % n, edge_couplings[i]});
    r_loop *= std::tanh(edge_couplings[i]);
    log_z_bethe += std::log(std::cosh(edge_couplings[i]));
  }
  const std::vector<double> zero_h(n, 0.0);
  const auto ex = solve_ising_exact(n, edges, zero_h);

  LoopSeriesCycleReport rep;
  rep.cycle_len = n;
  rep.free_energy_exact = ex.free_energy_exact;
  rep.free_energy_bethe = -log_z_bethe;
  rep.loop_correction_r = r_loop;
  rep.free_energy_chertkov_chernyak = rep.free_energy_bethe - std::log(1.0 + r_loop);
  rep.bethe_error = std::abs(rep.free_energy_bethe - rep.free_energy_exact);
  rep.loop_series_error = std::abs(rep.free_energy_chertkov_chernyak - rep.free_energy_exact);
  rep.loop_series_exact = (rep.loop_series_error < 1e-13);
  return rep;
}

}  // namespace ploke::bethe_kikuchi_variational
