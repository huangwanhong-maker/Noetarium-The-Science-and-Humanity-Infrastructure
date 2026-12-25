// Cell Biology — Gene Regulatory Networks: signed interaction graphs & Thomas's circuit rules (Gouzé 1998; Soulé 2003),
// Gardner-Cantor-Collins (2000) bistable toggle switch, Elowitz-Leibler (2000) repressilator, exact telegraph transcriptional
// bursting model + Gillespie SSA, and Kauffman Boolean network attractor enumeration.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cell_biology::regulation {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("cell_biology::regulation: ") + what);
}
// Deterministic SplitMix64 + xoshiro256** PRNG (pure, reproducible, zero global state).
struct Rng {
  std::uint64_t s = 0x9e3779b97f4a7c15ULL;
  explicit Rng(std::uint64_t seed) : s(seed ? seed : 0x9e3779b97f4a7c15ULL) {}
  std::uint64_t next_u64() noexcept {
    std::uint64_t z = (s += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }
  double uniform01() noexcept {
    return (static_cast<double>(next_u64() >> 11) + 0.5) * (1.0 / 9007199254740992.0);
  }
};
}  // namespace detail

// ---- 1. Signed Interaction Graph & Thomas's Circuit Rules (Gouzé 1998; Soulé 2003) ------------------------------------------

struct RegEdge {
  std::size_t from = 0;
  std::size_t to = 0;
  int sign = 1;  // +1 activation, -1 repression
};

struct Circuit {
  std::vector<std::size_t> nodes;  // canonical rotation starting at smallest node id
  int sign = 1;                    // product of edge signs around the circuit
};

struct ThomasReport {
  std::vector<Circuit> circuits;
  std::size_t positive_count = 0;
  std::size_t negative_count = 0;
  bool multistationarity_necessary_met = false;  // Thomas Rule 1: >= 1 positive circuit
  bool oscillation_necessary_met = false;        // Thomas Rule 2: >= 1 negative circuit
};

inline ThomasReport thomas_circuit_analysis(std::size_t n_genes, const std::vector<RegEdge>& edges) {
  detail::require(n_genes >= 1 && n_genes <= 20, "n_genes must lie in [1, 20]");
  std::vector<std::vector<std::pair<std::size_t, int>>> adj(n_genes);
  for (const auto& e : edges) {
    detail::require(e.from < n_genes && e.to < n_genes, "edge index out of range");
    detail::require(e.sign == 1 || e.sign == -1, "edge sign must be +1 or -1");
    adj[e.from].emplace_back(e.to, e.sign);
  }

  ThomasReport rep;
  std::set<std::pair<std::vector<std::size_t>, int>> seen;

  // Elementary cycle enumeration starting at each anchor vertex `start` (visiting only vertices >= start).
  std::vector<std::size_t> path;
  std::vector<bool> in_path(n_genes, false);

  auto dfs = [&](auto&& self, std::size_t start, std::size_t u, int prod_sign) -> void {
    path.push_back(u);
    in_path[u] = true;
    for (const auto& [v, sgn] : adj[u]) {
      const int next_sign = prod_sign * sgn;
      if (v == start) {
        if (seen.insert({path, next_sign}).second) {
          rep.circuits.push_back(Circuit{path, next_sign});
          if (next_sign > 0) ++rep.positive_count;
          else ++rep.negative_count;
        }
      } else if (v > start && !in_path[v]) {
        self(self, start, v, next_sign);
      }
    }
    in_path[u] = false;
    path.pop_back();
  };

  for (std::size_t start = 0; start < n_genes; ++start) {
    dfs(dfs, start, start, 1);
  }
  rep.multistationarity_necessary_met = (rep.positive_count > 0);
  rep.oscillation_necessary_met = (rep.negative_count > 0);
  return rep;
}

// ---- 2. Gardner-Cantor-Collins (2000) Genetic Toggle Switch -----------------------------------------------------------------
// du/dt = alpha1 / (1 + v^beta) - u
// dv/dt = alpha2 / (1 + u^gamma) - v

struct ToggleParams {
  double alpha1 = 4.0;
  double alpha2 = 4.0;
  double beta = 3.0;
  double gamma = 3.0;
};

struct ToggleTrajectory {
  std::vector<double> t;
  std::vector<double> u;
  std::vector<double> v;
  double final_u = 0.0;
  double final_v = 0.0;
};

inline ToggleTrajectory simulate_toggle_switch(double u0, double v0, const ToggleParams& p = {},
                                               double t_end = 25.0, double dt = 0.02) {
  detail::require(u0 >= 0.0 && v0 >= 0.0 && t_end > 0.0 && dt > 0.0, "invalid toggle parameters");
  auto rhs = [&](double u, double v) -> std::pair<double, double> {
    const double uu = std::max(0.0, u);
    const double vv = std::max(0.0, v);
    const double du = p.alpha1 / (1.0 + std::pow(vv, p.beta)) - uu;
    const double dv = p.alpha2 / (1.0 + std::pow(uu, p.gamma)) - vv;
    return {du, dv};
  };

  ToggleTrajectory out;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));
  double t = 0.0, u = u0, v = v0;
  out.t.reserve(steps + 1);
  out.u.reserve(steps + 1);
  out.v.reserve(steps + 1);
  out.t.push_back(t); out.u.push_back(u); out.v.push_back(v);

  for (std::size_t i = 0; i < steps; ++i) {
    auto [k1u, k1v] = rhs(u, v);
    auto [k2u, k2v] = rhs(u + 0.5 * dt * k1u, v + 0.5 * dt * k1v);
    auto [k3u, k3v] = rhs(u + 0.5 * dt * k2u, v + 0.5 * dt * k2v);
    auto [k4u, k4v] = rhs(u + dt * k3u, v + dt * k3v);
    u = std::max(0.0, u + (dt / 6.0) * (k1u + 2.0 * k2u + 2.0 * k3u + k4u));
    v = std::max(0.0, v + (dt / 6.0) * (k1v + 2.0 * k2v + 2.0 * k3v + k4v));
    t += dt;
    out.t.push_back(t); out.u.push_back(u); out.v.push_back(v);
  }
  out.final_u = u;
  out.final_v = v;
  return out;
}

// ---- 3. Elowitz-Leibler (2000) Repressilator (6-ODE ring of 3 mRNAs + 3 proteins) ------------------------------------------
// dm_i/dt = -m_i + alpha / (1 + p_{i-1}^n) + alpha0
// dp_i/dt = -beta * (p_i - m_i)

struct RepressilatorParams {
  double alpha = 216.0;
  double alpha0 = 0.216;
  double beta = 5.0;
  double n_hill = 2.0;
};

struct RepressilatorTrajectory {
  std::vector<double> t;
  std::array<std::vector<double>, 3> protein;
  double amplitude_p0 = 0.0;
  double period_estimate = 0.0;
};

inline RepressilatorTrajectory simulate_repressilator(const std::array<double, 6>& y0 = {0.0, 0.0, 0.0, 2.0, 1.0, 3.0},
                                                      const RepressilatorParams& p = {},
                                                      double t_end = 40.0, double dt = 0.01) {
  detail::require(t_end > 0.0 && dt > 0.0, "t_end and dt must be positive");
  using Vec6 = std::array<double, 6>;
  auto rhs = [&](const Vec6& y) -> Vec6 {
    Vec6 dy{};
    for (std::size_t i = 0; i < 3; ++i) {
      const std::size_t prev = (i + 2) % 3;
      const double p_prev = std::max(0.0, y[3 + prev]);
      dy[i] = -y[i] + p.alpha / (1.0 + std::pow(p_prev, p.n_hill)) + p.alpha0;
      dy[3 + i] = -p.beta * (y[3 + i] - y[i]);
    }
    return dy;
  };
  auto add = [](const Vec6& a, const Vec6& b, double s) {
    Vec6 r{};
    for (std::size_t i = 0; i < 6; ++i) r[i] = a[i] + s * b[i];
    return r;
  };

  RepressilatorTrajectory out;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));
  Vec6 y = y0;
  double t = 0.0;
  const std::size_t stride = std::max<std::size_t>(1, steps / 1000);

  for (std::size_t i = 0; i <= steps; ++i) {
    if (i % stride == 0 || i == steps) {
      out.t.push_back(t);
      for (std::size_t g = 0; g < 3; ++g) out.protein[g].push_back(y[3 + g]);
    }
    if (i == steps) break;
    const Vec6 k1 = rhs(y);
    const Vec6 k2 = rhs(add(y, k1, 0.5 * dt));
    const Vec6 k3 = rhs(add(y, k2, 0.5 * dt));
    const Vec6 k4 = rhs(add(y, k3, dt));
    for (std::size_t j = 0; j < 6; ++j) {
      y[j] = std::max(0.0, y[j] + (dt / 6.0) * (k1[j] + 2.0 * k2[j] + 2.0 * k3[j] + k4[j]));
    }
    t += dt;
  }

  // Measure limit-cycle amplitude and peak-to-peak period over second half of trajectory.
  const std::size_t half = out.t.size() / 2;
  double lo = 1e30, hi = -1e30;
  std::vector<double> peaks;
  for (std::size_t i = half; i < out.t.size(); ++i) {
    const double v = out.protein[0][i];
    lo = std::min(lo, v);
    hi = std::max(hi, v);
    if (i > half && i + 1 < out.t.size() && v > out.protein[0][i - 1] && v >= out.protein[0][i + 1]) {
      peaks.push_back(out.t[i]);
    }
  }
  out.amplitude_p0 = (hi > lo) ? (hi - lo) : 0.0;
  if (peaks.size() >= 2) {
    double sum_dt = 0.0;
    for (std::size_t i = 1; i < peaks.size(); ++i) sum_dt += (peaks[i] - peaks[i - 1]);
    out.period_estimate = sum_dt / static_cast<double>(peaks.size() - 1);
  }
  return out;
}

// ---- 4. Exact Telegraph Transcriptional Bursting Model & Gillespie SSA ------------------------------------------------------
// Promoter switches OFF -> ON at rate k_on, ON -> OFF at rate k_off; ON transcribes mRNA at rate k_tx; mRNA decays at gamma.

struct TelegraphParams {
  double k_on = 0.4;
  double k_off = 1.6;
  double k_tx = 20.0;
  double gamma = 1.0;
};

struct TelegraphMoments {
  double p_on = 0.0;
  double mean_mrna = 0.0;
  double var_mrna = 0.0;
  double fano_factor = 1.0;     // Var / Mean (> 1 whenever promoter switches)
  double burst_size = 0.0;      // k_tx / k_off
  double burst_frequency = 0.0; // k_on / gamma
};

inline TelegraphMoments telegraph_exact_moments(const TelegraphParams& p) {
  detail::require(p.k_on > 0.0 && p.k_off > 0.0 && p.k_tx >= 0.0 && p.gamma > 0.0, "telegraph rates must be positive");
  TelegraphMoments m;
  const double s = p.k_on + p.k_off;
  m.p_on = p.k_on / s;
  m.mean_mrna = (p.k_tx / p.gamma) * m.p_on;
  // Exact steady-state Fano factor (Peccoud & Ycart 1995; Raj et al. 2006):
  m.fano_factor = 1.0 + (p.k_tx * p.k_off) / (s * (s + p.gamma));
  m.var_mrna = m.mean_mrna * m.fano_factor;
  m.burst_size = p.k_tx / p.k_off;
  m.burst_frequency = p.k_on / p.gamma;
  return m;
}

struct TelegraphSSAResult {
  double empirical_mean = 0.0;
  double empirical_var = 0.0;
  double empirical_fano = 1.0;
  std::size_t reactions_executed = 0;
};

// Exact time-averaged Gillespie SSA over [t_burn, t_end] verifying ergodic convergence to telegraph_exact_moments.
inline TelegraphSSAResult telegraph_gillespie_ssa(const TelegraphParams& p, double t_burn = 40.0, double t_measure = 400.0,
                                                  std::uint64_t seed = 20261225ULL) {
  detail::require(t_burn >= 0.0 && t_measure > 0.0, "invalid SSA durations");
  detail::Rng rng(seed);
  bool on = false;
  std::int64_t n = 0;
  double t = 0.0;
  const double t_end = t_burn + t_measure;
  double sum_n = 0.0, sum_n2 = 0.0;
  std::size_t rxns = 0;

  while (t < t_end) {
    const double a_switch = on ? p.k_off : p.k_on;
    const double a_tx = on ? p.k_tx : 0.0;
    const double a_deg = p.gamma * static_cast<double>(n);
    const double a0 = a_switch + a_tx + a_deg;
    const double tau = -std::log(rng.uniform01()) / a0;
    const double t_next = std::min(t + tau, t_end);
    if (t_next > t_burn) {
      const double dt_obs = t_next - std::max(t, t_burn);
      sum_n += dt_obs * static_cast<double>(n);
      sum_n2 += dt_obs * static_cast<double>(n * n);
    }
    t = t_next;
    if (t >= t_end) break;
    const double r = rng.uniform01() * a0;
    if (r < a_switch) {
      on = !on;
    } else if (r < a_switch + a_tx) {
      ++n;
    } else if (n > 0) {
      --n;
    }
    ++rxns;
  }

  TelegraphSSAResult out;
  out.empirical_mean = sum_n / t_measure;
  out.empirical_var = std::max(0.0, sum_n2 / t_measure - out.empirical_mean * out.empirical_mean);
  out.empirical_fano = out.empirical_mean > 0.0 ? out.empirical_var / out.empirical_mean : 1.0;
  out.reactions_executed = rxns;
  return out;
}

// ---- 5. Synchronous Boolean Network Attractors (Kauffman 1969) --------------------------------------------------------------

struct BooleanAttractor {
  std::vector<std::uint32_t> states;  // bitmasks forming the attractor cycle (length 1 = fixed point)
  std::size_t basin_size = 0;
};

template <class UpdateFn>
inline std::vector<BooleanAttractor> boolean_attractors(std::size_t n_genes, UpdateFn&& step) {
  detail::require(n_genes >= 1 && n_genes <= 12, "boolean_attractors supports 1 <= n_genes <= 12");
  const std::uint32_t total = static_cast<std::uint32_t>(1u << n_genes);
  std::vector<int> state_attr(total, -1);  // index into attractors
  std::vector<BooleanAttractor> attrs;

  for (std::uint32_t s = 0; s < total; ++s) {
    if (state_attr[s] != -1) continue;
    std::vector<std::uint32_t> trace;
    std::map<std::uint32_t, std::size_t> pos;
    std::uint32_t cur = s;
    int target_attr = -1;
    while (true) {
      if (state_attr[cur] != -1) {
        target_attr = state_attr[cur];
        break;
      }
      if (auto it = pos.find(cur); it != pos.end()) {
        BooleanAttractor a;
        a.states.assign(trace.begin() + static_cast<std::ptrdiff_t>(it->second), trace.end());
        target_attr = static_cast<int>(attrs.size());
        attrs.push_back(std::move(a));
        break;
      }
      pos[cur] = trace.size();
      trace.push_back(cur);
      cur = static_cast<std::uint32_t>(step(cur)) & (total - 1u);
    }
    for (std::uint32_t st : trace) {
      state_attr[st] = target_attr;
      ++attrs[static_cast<std::size_t>(target_attr)].basin_size;
    }
  }
  return attrs;
}

}  // namespace cell_biology::regulation
