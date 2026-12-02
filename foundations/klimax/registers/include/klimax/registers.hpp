// Three-Register Operator Formalism for Initial Manifesture Norm Formation
// (klimax::registers, ADR 0194):
//
// Pure header-only C++20 implementation of all ten formal results from
// "A Three-Register Operator Formalism for Initial Manifesture Norm Formation"
// (Wanhong Huang, 2026):
//
//   1. Typed Causal 2-Complex, Situated Initiality, 2-Cell Procedural Holonomy,
//      Cellular Sheaf Coboundary Frustration, Cross-Interpreter Non-Commutativity,
//      and Principal-Weighted Replication-Invariant Recognition
//      (Proposition 2, Theorem 3, Proposition 10).
//   2. Relation-Seeded Norm-Center Coformation vs. Closed-Symbolic Vacuum Trap
//      with Bendixson-Dulac Global Convergence and Center-Free Peer Maintenance
//      (Theorem 1).
//   3. Separated R/M Regimes (Pre-Symbolic Tacit Equilibrium, Bottom-Up
//      Crystallization, Dead-Letter Norms, Top-Down Directive Capture) and
//      Decoupled Retentive "Zombie" Hysteresis (Theorems 4 & 5).
//   4. Non-Gradient Oscillatory Contestation, Supercritical Hopf Bifurcation,
//      Exact First Lyapunov Coefficient, and Global Poincare-Bendixson Cycles
//      (Theorem 6).
//   5. Endogenous Manifestation Operator Dynamics: Dynamic Kernel Rotation
//      (Horizon-Shift Initial Manifesture), Interpretive Capture vs. Attuned
//      Zombie Dissolution, and the Full 4D Coupled System (Theorems 7 & 8).
//   6. Hidden-Mode Observational Equivalence and Directional Passive-Filter
//      Quorum + Continuous-Dwell Recognition Gate with Transient Audit
//      (Proposition 9).
//
// Strictly pure header-only C++20: zero file, network, or stdout I/O; zero raw
// new/delete; zero external dependencies beyond the C++20 standard library;
// complete NaN/Inf sanitization; adaptive Dormand-Prince RK45 (DOPRI5) ODE
// integration and Brent-Dekker root finding.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace klimax::registers {

namespace detail {

inline double finite_or(double x, double fallback) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double clamp_finite(double x, double lo, double hi, double fallback) noexcept {
  return std::clamp(finite_or(x, fallback), lo, hi);
}

inline double positive_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

inline double nonneg_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x >= 0.0) ? x : fallback;
}

inline double vec_norm(const std::vector<double>& v) noexcept {
  double s = 0.0;
  for (double x : v) s += x * x;
  return std::sqrt(std::max(0.0, s));
}

template <std::size_t N>
inline double arr_norm(const std::array<double, N>& a) noexcept {
  double s = 0.0;
  for (double x : a) s += x * x;
  return std::sqrt(std::max(0.0, s));
}

inline std::vector<double> linspace(double t0, double t1, int n_points) {
  const int n = std::max(2, n_points);
  std::vector<double> grid(static_cast<std::size_t>(n), t0);
  if (n == 1) return grid;
  const double span = t1 - t0;
  const double denom = static_cast<double>(n - 1);
  for (int i = 0; i < n; ++i) {
    grid[static_cast<std::size_t>(i)] = t0 + span * (static_cast<double>(i) / denom);
  }
  grid.back() = t1;
  return grid;
}

// Brent-Dekker root finder on a sign-changing bracket [a, b] (matches scipy.optimize.brentq).
template <class Fn>
inline std::optional<double> brentq(Fn&& f, double a, double b,
                                    double xtol = 1e-13, double rtol = 1e-13,
                                    int max_iter = 200) {
  if (!std::isfinite(a) || !std::isfinite(b)) return std::nullopt;
  double fa = f(a);
  double fb = f(b);
  if (!std::isfinite(fa) || !std::isfinite(fb)) return std::nullopt;
  if (fa == 0.0) return a;
  if (fb == 0.0) return b;
  if ((fa > 0.0 && fb > 0.0) || (fa < 0.0 && fb < 0.0)) return std::nullopt;

  double c = a;
  double fc = fa;
  double d = b - a;
  double e = d;

  for (int iter = 0; iter < max_iter; ++iter) {
    if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
      c = a;
      fc = fa;
      d = b - a;
      e = d;
    }
    if (std::fabs(fc) < std::fabs(fb)) {
      a = b;
      b = c;
      c = a;
      fa = fb;
      fb = fc;
      fc = fa;
    }
    const double tol1 = 2.0 * std::numeric_limits<double>::epsilon() * std::fabs(b) +
                        0.5 * (xtol + rtol * std::fabs(b));
    const double xm = 0.5 * (c - b);
    if (std::fabs(xm) <= tol1 || fb == 0.0) return b;

    if (std::fabs(e) >= tol1 && std::fabs(fa) > std::fabs(fb)) {
      const double s = fb / fa;
      double p = 0.0;
      double q = 0.0;
      if (a == c) {
        p = 2.0 * xm * s;
        q = 1.0 - s;
      } else {
        q = fa / fc;
        const double r = fb / fc;
        p = s * (2.0 * xm * q * (q - r) - (b - a) * (r - 1.0));
        q = (q - 1.0) * (r - 1.0) * (s - 1.0);
      }
      if (p > 0.0) q = -q;
      p = std::fabs(p);
      const double min1 = 3.0 * xm * q - std::fabs(tol1 * q);
      const double min2 = std::fabs(e * q);
      if (2.0 * p < std::min(min1, min2)) {
        e = d;
        d = p / q;
      } else {
        d = xm;
        e = d;
      }
    } else {
      d = xm;
      e = d;
    }
    a = b;
    fa = fb;
    if (std::fabs(d) > tol1) {
      b += d;
    } else {
      b += (xm >= 0.0) ? std::fabs(tol1) : -std::fabs(tol1);
    }
    fb = f(b);
    if (!std::isfinite(fb)) return std::nullopt;
  }
  return b;
}

// Adaptive Dormand-Prince 5(4) (DOPRI5) ODE solver with FSAL and exact node hitting
// on every requested t_eval point (zero interpolation error on output grids).
struct OdeSolution {
  bool ok = true;
  std::vector<double> t;
  std::vector<std::vector<double>> y;  // y[step_idx][component]
};

template <class RhsFn>
inline OdeSolution integrate_dopri5(RhsFn&& rhs,
                                    double t0,
                                    double t1,
                                    const std::vector<double>& y0,
                                    const std::vector<double>& t_eval,
                                    double rtol = 1e-11,
                                    double atol = 1e-13,
                                    double max_step = std::numeric_limits<double>::infinity(),
                                    int max_steps = 2000000) {
  OdeSolution sol;
  const std::size_t dim = y0.size();
  if (dim == 0 || !std::isfinite(t0) || !std::isfinite(t1)) {
    sol.ok = false;
    return sol;
  }
  for (double v : y0) {
    if (!std::isfinite(v)) {
      sol.ok = false;
      return sol;
    }
  }

  // Dormand-Prince 5(4) Butcher tableau (Hairer, Norsett, Wanner, Vol. I, Table 5.2).
  constexpr double c2 = 1.0 / 5.0;
  constexpr double c3 = 3.0 / 10.0;
  constexpr double c4 = 4.0 / 5.0;
  constexpr double c5 = 8.0 / 9.0;

  constexpr double a21 = 1.0 / 5.0;

  constexpr double a31 = 3.0 / 40.0;
  constexpr double a32 = 9.0 / 40.0;

  constexpr double a41 = 44.0 / 45.0;
  constexpr double a42 = -56.0 / 15.0;
  constexpr double a43 = 32.0 / 9.0;

  constexpr double a51 = 19372.0 / 6561.0;
  constexpr double a52 = -25360.0 / 2187.0;
  constexpr double a53 = 64448.0 / 6561.0;
  constexpr double a54 = -212.0 / 729.0;

  constexpr double a61 = 9017.0 / 3168.0;
  constexpr double a62 = -355.0 / 33.0;
  constexpr double a63 = 46732.0 / 5247.0;
  constexpr double a64 = 49.0 / 176.0;
  constexpr double a65 = -5103.0 / 18656.0;

  constexpr double b1 = 35.0 / 384.0;
  constexpr double b3 = 500.0 / 1113.0;
  constexpr double b4 = 125.0 / 192.0;
  constexpr double b5 = -2187.0 / 6784.0;
  constexpr double b6 = 11.0 / 84.0;

  // Embedded error estimator e_i = b_i - b_hat_i.
  constexpr double e1 = 71.0 / 57600.0;
  constexpr double e3 = -71.0 / 16695.0;
  constexpr double e4 = 71.0 / 1920.0;
  constexpr double e5 = -17253.0 / 339200.0;
  constexpr double e6 = 22.0 / 525.0;
  constexpr double e7 = -1.0 / 40.0;

  // Prepare target output milestones.
  std::vector<double> targets;
  if (!t_eval.empty()) {
    targets = t_eval;
  } else {
    targets = {t0, t1};
  }
  sol.t.reserve(targets.size());
  sol.y.reserve(targets.size());

  std::vector<double> y = y0;
  double t = t0;

  std::size_t next_idx = 0;
  while (next_idx < targets.size() && targets[next_idx] <= t + 1e-14) {
    sol.t.push_back(targets[next_idx]);
    sol.y.push_back(y);
    ++next_idx;
  }

  if (t1 <= t0 || next_idx >= targets.size()) {
    return sol;
  }

  std::vector<double> k1(dim, 0.0), k2(dim, 0.0), k3(dim, 0.0), k4(dim, 0.0);
  std::vector<double> k5(dim, 0.0), k6(dim, 0.0), k7(dim, 0.0);
  std::vector<double> yt(dim, 0.0), y_new(dim, 0.0);

  auto all_finite = [](const std::vector<double>& v) noexcept {
    for (double x : v) {
      if (!std::isfinite(x)) return false;
    }
    return true;
  };

  rhs(t, y, k1);
  if (!all_finite(k1)) {
    sol.ok = false;
    return sol;
  }

  // Hairer-Norsett-Wanner initial step size estimate.
  double d0 = 0.0;
  double d1 = 0.0;
  for (std::size_t i = 0; i < dim; ++i) {
    const double sc = atol + rtol * std::fabs(y[i]);
    d0 += (y[i] / sc) * (y[i] / sc);
    d1 += (k1[i] / sc) * (k1[i] / sc);
  }
  d0 = std::sqrt(d0 / static_cast<double>(dim));
  d1 = std::sqrt(d1 / static_cast<double>(dim));
  double h = (d0 < 1e-5 || d1 < 1e-5) ? 1e-6 : 0.01 * (d0 / d1);
  h = std::clamp(h, 1e-9, std::min(max_step, t1 - t0));

  int step_count = 0;
  while (next_idx < targets.size() && step_count < max_steps) {
    const double t_target = std::min(targets[next_idx], t1);
    const double rem = t_target - t;
    if (rem <= 1e-14) {
      sol.t.push_back(targets[next_idx]);
      sol.y.push_back(y);
      ++next_idx;
      continue;
    }

    bool hit_target = false;
    double h_try = std::min(h, max_step);
    if (h_try >= rem) {
      h_try = rem;
      hit_target = true;
    } else if (rem < 1.05 * h_try) {
      // Avoid tiny trailing sliver steps just before a target node.
      h_try = 0.5 * rem;
    }

    // Stage 2
    for (std::size_t i = 0; i < dim; ++i) yt[i] = y[i] + h_try * (a21 * k1[i]);
    rhs(t + c2 * h_try, yt, k2);

    // Stage 3
    for (std::size_t i = 0; i < dim; ++i) yt[i] = y[i] + h_try * (a31 * k1[i] + a32 * k2[i]);
    rhs(t + c3 * h_try, yt, k3);

    // Stage 4
    for (std::size_t i = 0; i < dim; ++i) {
      yt[i] = y[i] + h_try * (a41 * k1[i] + a42 * k2[i] + a43 * k3[i]);
    }
    rhs(t + c4 * h_try, yt, k4);

    // Stage 5
    for (std::size_t i = 0; i < dim; ++i) {
      yt[i] = y[i] + h_try * (a51 * k1[i] + a52 * k2[i] + a53 * k3[i] + a54 * k4[i]);
    }
    rhs(t + c5 * h_try, yt, k5);

    // Stage 6
    for (std::size_t i = 0; i < dim; ++i) {
      yt[i] = y[i] + h_try * (a61 * k1[i] + a62 * k2[i] + a63 * k3[i] + a64 * k4[i] + a65 * k5[i]);
    }
    rhs(t + h_try, yt, k6);

    // 5th-order candidate y_new
    for (std::size_t i = 0; i < dim; ++i) {
      y_new[i] = y[i] + h_try * (b1 * k1[i] + b3 * k3[i] + b4 * k4[i] + b5 * k5[i] + b6 * k6[i]);
    }
    const double t_new = hit_target ? t_target : (t + h_try);
    rhs(t_new, y_new, k7);

    ++step_count;
    if (!all_finite(y_new) || !all_finite(k7)) {
      h = 0.25 * h_try;
      if (h < 1e-14) {
        sol.ok = false;
        return sol;
      }
      continue;
    }

    double err_sq = 0.0;
    for (std::size_t i = 0; i < dim; ++i) {
      const double err_i = h_try * (e1 * k1[i] + e3 * k3[i] + e4 * k4[i] +
                                    e5 * k5[i] + e6 * k6[i] + e7 * k7[i]);
      const double sc = atol + rtol * std::max(std::fabs(y[i]), std::fabs(y_new[i]));
      const double ratio = err_i / sc;
      err_sq += ratio * ratio;
    }
    const double err = std::sqrt(err_sq / static_cast<double>(dim));

    if (err <= 1.0 || h_try <= 1e-14) {
      t = t_new;
      y.swap(y_new);
      k1.swap(k7);  // FSAL reuse

      if (hit_target) {
        while (next_idx < targets.size() && targets[next_idx] <= t + 1e-14) {
          sol.t.push_back(targets[next_idx]);
          sol.y.push_back(y);
          ++next_idx;
        }
      }

      if (!hit_target) {
        const double factor =
            (err <= 1e-16) ? 5.0 : std::clamp(0.9 * std::pow(err, -0.2), 0.2, 5.0);
        h = std::min(max_step, std::max(1e-14, h_try * factor));
      } else if (err > 0.25) {
        const double factor = std::clamp(0.9 * std::pow(err, -0.2), 0.2, 2.0);
        h = std::min(max_step, std::max(1e-14, h_try * factor));
      }
    } else {
      const double factor = std::clamp(0.9 * std::pow(err, -0.2), 0.1, 0.5);
      h = std::max(1e-14, h_try * factor);
    }
  }

  if (next_idx < targets.size()) {
    sol.ok = false;
  }
  return sol;
}

}  // namespace detail

// ============================================================================
// 1. Typed Causal 2-Complex, Cellular Sheaf, 2-Cell Holonomy, Interpreter
//    Non-Commutativity & Principal-Weighted Recognition
//    (Proposition 2, Theorem 3, Proposition 10)
// ============================================================================

struct SituatedInitialityReport {
  int n_occasions = 0;
  bool is_dag = true;
  std::vector<int> certified_set;
  std::vector<int> minimal_antichain;
  bool has_concurrent_onsets = false;
  bool covering_holds = true;
  bool is_antichain = true;
  int n_certified = 0;
  int n_minimal = 0;
  int n_incomparable_minimal_pairs = 0;
  std::vector<int> topological_order;
};

inline SituatedInitialityReport compute_situated_initiality(
    int n_occasions,
    const std::vector<std::pair<int, int>>& causal_edges,
    const std::vector<int>& certified_occasions) {
  SituatedInitialityReport rep;
  const int n = std::max(0, n_occasions);
  rep.n_occasions = n;
  if (n == 0) {
    return rep;
  }

  std::vector<std::vector<int>> adj(static_cast<std::size_t>(n));
  std::vector<int> indeg(static_cast<std::size_t>(n), 0);
  bool has_self_loop = false;

  std::set<std::pair<int, int>> dedup_edges;
  for (const auto& [u, v] : causal_edges) {
    if (u < 0 || u >= n || v < 0 || v >= n) continue;
    if (u == v) {
      has_self_loop = true;
      continue;
    }
    if (dedup_edges.insert({u, v}).second) {
      adj[static_cast<std::size_t>(u)].push_back(v);
      indeg[static_cast<std::size_t>(v)]++;
    }
  }

  // Kahn topological sort to certify strict DAG acyclicity.
  std::priority_queue<int, std::vector<int>, std::greater<int>> q;
  for (int i = 0; i < n; ++i) {
    if (indeg[static_cast<std::size_t>(i)] == 0) q.push(i);
  }
  std::vector<int> topo;
  topo.reserve(static_cast<std::size_t>(n));
  while (!q.empty()) {
    const int u = q.top();
    q.pop();
    topo.push_back(u);
    for (int v : adj[static_cast<std::size_t>(u)]) {
      if (--indeg[static_cast<std::size_t>(v)] == 0) q.push(v);
    }
  }

  rep.is_dag = (!has_self_loop && static_cast<int>(topo.size()) == n);
  if (rep.is_dag) {
    rep.topological_order = topo;
  }

  // Deduplicated sorted certified set Q_F(n).
  std::set<int> cert_set;
  for (int v : certified_occasions) {
    if (v >= 0 && v < n) cert_set.insert(v);
  }
  rep.certified_set.assign(cert_set.begin(), cert_set.end());
  rep.n_certified = static_cast<int>(rep.certified_set.size());

  if (!rep.is_dag || rep.certified_set.empty()) {
    rep.covering_holds = rep.is_dag;
    return rep;
  }

  // Exact strict transitive closure reach[u][v] (true iff u < v in causal order).
  std::vector<std::vector<std::uint8_t>> reach(
      static_cast<std::size_t>(n), std::vector<std::uint8_t>(static_cast<std::size_t>(n), 0));
  for (int idx = n - 1; idx >= 0; --idx) {
    const int u = topo[static_cast<std::size_t>(idx)];
    auto& ru = reach[static_cast<std::size_t>(u)];
    for (int v : adj[static_cast<std::size_t>(u)]) {
      ru[static_cast<std::size_t>(v)] = 1;
      const auto& rv = reach[static_cast<std::size_t>(v)];
      for (int k = 0; k < n; ++k) {
        if (rv[static_cast<std::size_t>(k)]) ru[static_cast<std::size_t>(k)] = 1;
      }
    }
  }

  // Init_F(n) = Min_<= Q_F(n).
  for (int v : rep.certified_set) {
    bool has_strict_pred = false;
    for (int w : rep.certified_set) {
      if (w != v && reach[static_cast<std::size_t>(w)][static_cast<std::size_t>(v)]) {
        has_strict_pred = true;
        break;
      }
    }
    if (!has_strict_pred) rep.minimal_antichain.push_back(v);
  }
  rep.n_minimal = static_cast<int>(rep.minimal_antichain.size());
  rep.has_concurrent_onsets = (rep.minimal_antichain.size() >= 2);

  // Verify antichain property and covering property.
  rep.is_antichain = true;
  int incomp_pairs = 0;
  for (std::size_t i = 0; i < rep.minimal_antichain.size(); ++i) {
    for (std::size_t j = i + 1; j < rep.minimal_antichain.size(); ++j) {
      const int a = rep.minimal_antichain[i];
      const int b = rep.minimal_antichain[j];
      if (reach[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)] ||
          reach[static_cast<std::size_t>(b)][static_cast<std::size_t>(a)]) {
        rep.is_antichain = false;
      } else {
        ++incomp_pairs;
      }
    }
  }
  rep.n_incomparable_minimal_pairs = incomp_pairs;

  rep.covering_holds = true;
  for (int v : rep.certified_set) {
    bool covered = false;
    for (int v0 : rep.minimal_antichain) {
      if (v0 == v || reach[static_cast<std::size_t>(v0)][static_cast<std::size_t>(v)]) {
        covered = true;
        break;
      }
    }
    if (!covered) {
      rep.covering_holds = false;
      break;
    }
  }
  return rep;
}

struct ProceduralHolonomyReport {
  std::vector<double> initial_state;
  std::vector<double> path1_terminal;
  std::vector<double> path2_terminal;
  std::vector<double> holonomy;
  double holonomy_norm = 0.0;
  double manifesture_diff_norm = 0.0;
  bool identical_terminal_manifesture = true;
  bool has_nonzero_holonomy = false;
};

template <class Path1Fn, class Path2Fn>
  requires std::invocable<Path1Fn, const std::vector<double>&> &&
           std::invocable<Path2Fn, const std::vector<double>&>
inline ProceduralHolonomyReport evaluate_procedural_holonomy(
    const std::vector<double>& x0,
    Path1Fn&& path1_fn,
    Path2Fn&& path2_fn,
    int manifesture_dim = 1,
    double tol = 1e-12) {
  ProceduralHolonomyReport rep;
  rep.initial_state.reserve(x0.size());
  for (double v : x0) rep.initial_state.push_back(detail::finite_or(v, 0.0));

  std::vector<double> p1 = path1_fn(rep.initial_state);
  std::vector<double> p2 = path2_fn(rep.initial_state);
  const std::size_t dim = std::max({rep.initial_state.size(), p1.size(), p2.size()});
  p1.resize(dim, 0.0);
  p2.resize(dim, 0.0);
  for (double& v : p1) v = detail::finite_or(v, 0.0);
  for (double& v : p2) v = detail::finite_or(v, 0.0);

  rep.path1_terminal = p1;
  rep.path2_terminal = p2;
  rep.holonomy.assign(dim, 0.0);
  for (std::size_t i = 0; i < dim; ++i) {
    rep.holonomy[i] = p1[i] - p2[i];
  }
  rep.holonomy_norm = detail::vec_norm(rep.holonomy);

  const std::size_t mdim = static_cast<std::size_t>(
      std::clamp(manifesture_dim, 0, static_cast<int>(dim)));
  double mdiff_sq = 0.0;
  for (std::size_t i = 0; i < mdim; ++i) {
    mdiff_sq += rep.holonomy[i] * rep.holonomy[i];
  }
  rep.manifesture_diff_norm = std::sqrt(std::max(0.0, mdiff_sq));
  const double safe_tol = detail::nonneg_or(tol, 1e-12);
  rep.identical_terminal_manifesture = (rep.manifesture_diff_norm <= safe_tol);
  rep.has_nonzero_holonomy = (rep.holonomy_norm > safe_tol);
  return rep;
}

// Named-step sequence overload supporting canonical Proposition 2(b) steps
// ("revise", "allocate", "reset_manifesture", "reset_allocation") on (m, a).
inline std::vector<double> apply_procedural_step_sequence(
    std::vector<double> state,
    const std::vector<std::string>& steps,
    double revised_value = 1.0) {
  if (state.size() < 2) state.resize(2, 0.0);
  const double rv = detail::finite_or(revised_value, 1.0);
  for (const auto& step : steps) {
    if (step == "revise" || step == "U_R" || step == "revise_standard") {
      state[0] = rv;
    } else if (step == "allocate" || step == "U_A" || step == "allocate_by_standard") {
      state[1] = state[0];
    } else if (step == "reset_manifesture") {
      state[0] = 0.0;
    } else if (step == "reset_allocation") {
      state[1] = 0.0;
    }
  }
  return state;
}

inline ProceduralHolonomyReport evaluate_procedural_holonomy(
    const std::vector<double>& x0,
    const std::vector<std::string>& path1_steps,
    const std::vector<std::string>& path2_steps,
    int manifesture_dim = 1,
    double revised_value = 1.0,
    double tol = 1e-12) {
  return evaluate_procedural_holonomy(
      x0,
      [&](const std::vector<double>& s) {
        return apply_procedural_step_sequence(s, path1_steps, revised_value);
      },
      [&](const std::vector<double>& s) {
        return apply_procedural_step_sequence(s, path2_steps, revised_value);
      },
      manifesture_dim, tol);
}

// Canonical Proposition 2(b) witness: U_R(m,a)=(1,a), U_A(m,a)=(m,m),
// p1 = U_A o U_R (revise then allocate) vs p2 = U_R o U_A (allocate then revise).
inline ProceduralHolonomyReport evaluate_canonical_revision_allocation_holonomy(
    double m0 = 0.0, double a0 = 0.0, double revised_value = 1.0) {
  return evaluate_procedural_holonomy(
      {m0, a0},
      std::vector<std::string>{"revise", "allocate"},
      std::vector<std::string>{"allocate", "revise"},
      1, revised_value, 1e-12);
}

// Cellular sheaf restriction map pair for an oriented 1-cell e = (v, w):
// (delta_0 rho)_e = F_{w <= e}(rho_w) - F_{v <= e}(rho_v).
// Empty map_source / map_target defaults to the stalk_dim x stalk_dim identity.
struct EdgeRestrictionMaps {
  std::vector<std::vector<double>> map_source;  // F_{v <= e} (d_e x stalk_dim)
  std::vector<std::vector<double>> map_target;  // F_{w <= e} (d_e x stalk_dim)
};

struct SheafFrustrationReport {
  int n_nodes = 0;
  int n_edges = 0;
  int stalk_dim = 1;
  double frustration_energy = 0.0;
  double laplacian_quadratic_energy = 0.0;
  double coboundary_residual_norm = 0.0;
  bool is_global_section = true;
  std::vector<double> coboundary_vector;
  std::vector<double> edge_disagreement_norms;
  std::vector<std::vector<double>> sheaf_laplacian;
};

inline SheafFrustrationReport evaluate_sheaf_frustration(
    int n_nodes,
    const std::vector<std::pair<int, int>>& edges,
    int stalk_dim,
    const std::vector<EdgeRestrictionMaps>& restriction_mats,
    const std::vector<double>& section_rho,
    double section_tol = 1e-12) {
  SheafFrustrationReport rep;
  const int n = std::max(0, n_nodes);
  const int d = std::max(1, stalk_dim);
  rep.n_nodes = n;
  rep.stalk_dim = d;
  if (n == 0) return rep;

  const std::size_t total_d0 = static_cast<std::size_t>(n) * static_cast<std::size_t>(d);
  std::vector<double> rho(total_d0, 0.0);
  for (std::size_t i = 0; i < std::min(total_d0, section_rho.size()); ++i) {
    rho[i] = detail::finite_or(section_rho[i], 0.0);
  }

  // Filter valid oriented edges and build explicit coboundary rows.
  struct ValidEdge {
    int u;
    int v;
    int edge_dim;
    std::vector<std::vector<double>> fu;
    std::vector<std::vector<double>> fv;
  };
  std::vector<ValidEdge> valid;
  valid.reserve(edges.size());

  auto make_identity = [&](int dim) {
    std::vector<std::vector<double>> id(static_cast<std::size_t>(dim),
                                        std::vector<double>(static_cast<std::size_t>(dim), 0.0));
    for (int i = 0; i < dim; ++i) {
      id[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 1.0;
    }
    return id;
  };

  for (std::size_t e_idx = 0; e_idx < edges.size(); ++e_idx) {
    const int u = edges[e_idx].first;
    const int v = edges[e_idx].second;
    if (u < 0 || u >= n || v < 0 || v >= n) continue;

    ValidEdge ve;
    ve.u = u;
    ve.v = v;
    const bool has_r = (e_idx < restriction_mats.size()) &&
                       !restriction_mats[e_idx].map_source.empty() &&
                       !restriction_mats[e_idx].map_target.empty();
    if (has_r) {
      const auto& ms = restriction_mats[e_idx].map_source;
      const auto& mt = restriction_mats[e_idx].map_target;
      const int de = static_cast<int>(std::min(ms.size(), mt.size()));
      if (de > 0) {
        ve.edge_dim = de;
        ve.fu.assign(static_cast<std::size_t>(de),
                     std::vector<double>(static_cast<std::size_t>(d), 0.0));
        ve.fv.assign(static_cast<std::size_t>(de),
                     std::vector<double>(static_cast<std::size_t>(d), 0.0));
        for (int r = 0; r < de; ++r) {
          for (int c = 0; c < d; ++c) {
            if (static_cast<std::size_t>(c) < ms[static_cast<std::size_t>(r)].size()) {
              ve.fu[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] =
                  detail::finite_or(ms[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)], 0.0);
            }
            if (static_cast<std::size_t>(c) < mt[static_cast<std::size_t>(r)].size()) {
              ve.fv[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] =
                  detail::finite_or(mt[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)], 0.0);
            }
          }
        }
      } else {
        ve.edge_dim = d;
        ve.fu = make_identity(d);
        ve.fv = make_identity(d);
      }
    } else {
      ve.edge_dim = d;
      ve.fu = make_identity(d);
      ve.fv = make_identity(d);
    }
    valid.push_back(std::move(ve));
  }

  rep.n_edges = static_cast<int>(valid.size());

  // Compute coboundary (delta_0 rho)_e = F_{v <= e}(rho_v) - F_{u <= e}(rho_u)
  // and assemble sheaf Laplacian L_F = delta_0^T delta_0 when total_d0 <= 256.
  const bool build_lap = (total_d0 <= 256);
  if (build_lap) {
    rep.sheaf_laplacian.assign(total_d0, std::vector<double>(total_d0, 0.0));
  }

  double norm_sq = 0.0;
  for (const auto& ve : valid) {
    const std::size_t off_u = static_cast<std::size_t>(ve.u) * static_cast<std::size_t>(d);
    const std::size_t off_v = static_cast<std::size_t>(ve.v) * static_cast<std::size_t>(d);
    double edge_sq = 0.0;
    for (int r = 0; r < ve.edge_dim; ++r) {
      double val = 0.0;
      for (int c = 0; c < d; ++c) {
        val += ve.fv[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] *
                   rho[off_v + static_cast<std::size_t>(c)] -
               ve.fu[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] *
                   rho[off_u + static_cast<std::size_t>(c)];
      }
      rep.coboundary_vector.push_back(val);
      edge_sq += val * val;

      if (build_lap) {
        // Accumulate outer product of row r of delta_0 into L_F = delta_0^T delta_0.
        // Row r has -fu[r][c] at off_u + c and +fv[r][c] at off_v + c.
        for (int c1 = 0; c1 < d; ++c1) {
          const double a_u = -ve.fu[static_cast<std::size_t>(r)][static_cast<std::size_t>(c1)];
          const double a_v = ve.fv[static_cast<std::size_t>(r)][static_cast<std::size_t>(c1)];
          for (int c2 = 0; c2 < d; ++c2) {
            const double b_u = -ve.fu[static_cast<std::size_t>(r)][static_cast<std::size_t>(c2)];
            const double b_v = ve.fv[static_cast<std::size_t>(r)][static_cast<std::size_t>(c2)];
            rep.sheaf_laplacian[off_u + static_cast<std::size_t>(c1)]
                               [off_u + static_cast<std::size_t>(c2)] += a_u * b_u;
            rep.sheaf_laplacian[off_u + static_cast<std::size_t>(c1)]
                               [off_v + static_cast<std::size_t>(c2)] += a_u * b_v;
            rep.sheaf_laplacian[off_v + static_cast<std::size_t>(c1)]
                               [off_u + static_cast<std::size_t>(c2)] += a_v * b_u;
            rep.sheaf_laplacian[off_v + static_cast<std::size_t>(c1)]
                               [off_v + static_cast<std::size_t>(c2)] += a_v * b_v;
          }
        }
      }
    }
    rep.edge_disagreement_norms.push_back(std::sqrt(std::max(0.0, edge_sq)));
    norm_sq += edge_sq;
  }

  rep.coboundary_residual_norm = std::sqrt(std::max(0.0, norm_sq));
  rep.frustration_energy = 0.5 * norm_sq;
  if (build_lap) {
    double qf = 0.0;
    for (std::size_t i = 0; i < total_d0; ++i) {
      double row_dot = 0.0;
      for (std::size_t j = 0; j < total_d0; ++j) {
        row_dot += rep.sheaf_laplacian[i][j] * rho[j];
      }
      qf += rho[i] * row_dot;
    }
    rep.laplacian_quadratic_energy = 0.5 * std::max(0.0, qf);
  } else {
    rep.laplacian_quadratic_energy = rep.frustration_energy;
  }

  const double tol = detail::nonneg_or(section_tol, 1e-12);
  rep.is_global_section = (rep.coboundary_residual_norm <= tol);
  return rep;
}

struct InterpreterCommutatorReport {
  std::array<double, 3> state_ab{0.0, 0.0, 0.0};
  std::array<double, 3> state_ba{0.0, 0.0, 0.0};
  std::array<double, 3> commutator_vec{0.0, 0.0, 0.0};
  std::array<double, 3> analytical_commutator_vec{0.0, 0.0, 0.0};
  double commutator_norm = 0.0;
  double analytical_residual_norm = 0.0;
  bool noncommuting = false;
};

inline InterpreterCommutatorReport evaluate_interpreter_commutator(
    std::array<double, 2> rho0,
    double m0,
    double theta_a,
    double theta_b,
    double dt = 0.25,
    double gamma_rm = 0.8,
    double gamma_mr = 0.6) {
  InterpreterCommutatorReport rep;
  const double r1 = detail::finite_or(rho0[0], 0.0);
  const double r2 = detail::finite_or(rho0[1], 0.0);
  const double m = detail::finite_or(m0, 0.0);
  const double ta = detail::finite_or(theta_a, 0.0);
  const double tb = detail::finite_or(theta_b, 0.0);
  const double h = detail::finite_or(dt, 0.25);
  const double g_rm = detail::finite_or(gamma_rm, 0.8);
  const double g_mr = detail::finite_or(gamma_mr, 0.6);

  auto step = [&](const std::array<double, 3>& s, double theta) {
    const double c = std::cos(theta);
    const double sn = std::sin(theta);
    return std::array<double, 3>{
        s[0] + h * g_mr * s[2] * c,
        s[1] + h * g_mr * s[2] * sn,
        s[2] + h * g_rm * (c * s[0] + sn * s[1]),
    };
  };

  const std::array<double, 3> s0{r1, r2, m};
  rep.state_ab = step(step(s0, tb), ta);  // M_A o M_B
  rep.state_ba = step(step(s0, ta), tb);  // M_B o M_A

  for (std::size_t i = 0; i < 3; ++i) {
    rep.commutator_vec[i] = rep.state_ab[i] - rep.state_ba[i];
  }
  const double pref = h * h * g_mr * g_rm * std::sin(tb - ta);
  rep.analytical_commutator_vec = {pref * r2, -pref * r1, 0.0};

  rep.commutator_norm = detail::arr_norm(rep.commutator_vec);
  std::array<double, 3> diff{};
  for (std::size_t i = 0; i < 3; ++i) {
    diff[i] = rep.commutator_vec[i] - rep.analytical_commutator_vec[i];
  }
  rep.analytical_residual_norm = detail::arr_norm(diff);
  rep.noncommuting = (rep.commutator_norm > 1e-12);
  return rep;
}

struct PrincipalRecognitionReport {
  int n_instances = 0;
  int n_principals = 0;
  double raw_instance_share = 0.0;
  double principal_weighted_score = 0.0;
  double sybil_inflation_gap = 0.0;
  double abs_sybil_gap = 0.0;
  int max_clones_per_principal = 0;
  std::vector<int> principal_ids_sorted;
  std::vector<int> principal_instance_counts;
  std::vector<double> principal_endorsement_rates;
  std::vector<double> normalized_principal_weights;
};

inline PrincipalRecognitionReport evaluate_principal_weighted_recognition(
    const std::vector<int>& principal_ids,
    const std::vector<double>& principal_weights,
    const std::vector<double>& signals,
    double polarity = 1.0,
    double theta_gate = 0.5) {
  PrincipalRecognitionReport rep;
  const std::size_t n = std::min(principal_ids.size(), signals.size());
  if (n == 0) return rep;

  const double s = (detail::finite_or(polarity, 1.0) >= 0.0) ? 1.0 : -1.0;
  const double gate = detail::finite_or(theta_gate, 0.5);

  // Group instances by distinct accountable principal ID.
  struct Acc {
    int total = 0;
    int endorsed = 0;
  };
  std::map<int, Acc> by_principal;
  int total_endorsed = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const int pid = principal_ids[i];
    const double sig = detail::finite_or(signals[i], 0.0);
    const bool ok = (s * sig >= gate);
    auto& acc = by_principal[pid];
    acc.total += 1;
    if (ok) {
      acc.endorsed += 1;
      total_endorsed += 1;
    }
  }

  rep.n_instances = static_cast<int>(n);
  rep.n_principals = static_cast<int>(by_principal.size());
  rep.raw_instance_share = static_cast<double>(total_endorsed) / static_cast<double>(n);

  const std::size_t p_count = by_principal.size();
  rep.principal_ids_sorted.reserve(p_count);
  rep.principal_instance_counts.reserve(p_count);
  rep.principal_endorsement_rates.reserve(p_count);
  std::vector<double> raw_w(p_count, 1.0);

  std::size_t idx = 0;
  int max_clones = 0;
  for (const auto& [pid, acc] : by_principal) {
    rep.principal_ids_sorted.push_back(pid);
    rep.principal_instance_counts.push_back(acc.total);
    rep.principal_endorsement_rates.push_back(
        static_cast<double>(acc.endorsed) / static_cast<double>(acc.total));
    max_clones = std::max(max_clones, acc.total);

    if (principal_weights.size() == p_count) {
      raw_w[idx] = detail::nonneg_or(principal_weights[idx], 0.0);
    } else if (pid >= 0 && static_cast<std::size_t>(pid) < principal_weights.size()) {
      raw_w[idx] = detail::nonneg_or(principal_weights[static_cast<std::size_t>(pid)], 0.0);
    } else {
      raw_w[idx] = 1.0;
    }
    ++idx;
  }
  rep.max_clones_per_principal = max_clones;

  double w_sum = 0.0;
  for (double w : raw_w) w_sum += w;
  rep.normalized_principal_weights.resize(p_count, 0.0);
  if (w_sum > 0.0) {
    for (std::size_t i = 0; i < p_count; ++i) {
      rep.normalized_principal_weights[i] = raw_w[i] / w_sum;
    }
  } else {
    for (std::size_t i = 0; i < p_count; ++i) {
      rep.normalized_principal_weights[i] = 1.0 / static_cast<double>(p_count);
    }
  }

  double q_prin = 0.0;
  for (std::size_t i = 0; i < p_count; ++i) {
    q_prin += rep.normalized_principal_weights[i] * rep.principal_endorsement_rates[i];
  }
  rep.principal_weighted_score = q_prin;
  rep.sybil_inflation_gap = rep.raw_instance_share - rep.principal_weighted_score;
  rep.abs_sybil_gap = std::fabs(rep.sybil_inflation_gap);
  return rep;
}

// ============================================================================
// 2. Relation-Seeded Norm-Center Coformation (Theorem 1)
// ============================================================================

struct CoformationConfig {
  double beta_n = 1.6;
  double beta_c = 1.5;
  double delta_n = 1.0;
  double delta_c = 1.0;
  double sigma = 0.0;
  double eta_0 = 0.18;
  double seed_duration = -1.0;  // <= 0 or >= t_end => persistent seed over [0, t_end]
  double u0 = 0.0;
  double v0 = 0.0;
  double t_end = 30.0;
  int n_eval = 1501;
  bool return_series = false;
};

struct CoformationReport {
  double r0 = 0.0;
  std::array<double, 2> unseeded_equilibrium{0.0, 0.0};
  std::array<double, 2> seeded_equilibrium{0.0, 0.0};
  double peer_equilibrium_u = 0.0;
  double dulac_max_divergence = 0.0;
  std::array<double, 2> terminal_state{0.0, 0.0};
  double terminal_error_to_active_eq = 0.0;
  double max_state_norm = 0.0;
  std::string regime_classification = "CLOSED_SYMBOLIC_VACUUM";
  std::vector<double> t_series;
  std::vector<double> u_series;
  std::vector<double> v_series;
};

inline CoformationReport simulate_relation_seeded_coformation(const CoformationConfig& cfg) {
  CoformationReport rep;
  const double beta_n = detail::positive_or(cfg.beta_n, 1.6);
  const double beta_c = detail::nonneg_or(cfg.beta_c, 1.5);
  const double delta_n = detail::positive_or(cfg.delta_n, 1.0);
  const double delta_c = detail::positive_or(cfg.delta_c, 1.0);
  const double sigma = detail::nonneg_or(cfg.sigma, 0.0);
  const double eta_0 = detail::nonneg_or(cfg.eta_0, 0.0);
  const double t_end = detail::positive_or(cfg.t_end, 30.0);
  const double seed_dur = detail::finite_or(cfg.seed_duration, -1.0);
  const double u0 = detail::clamp_finite(cfg.u0, 0.0, 1.0, 0.0);
  const double v0 = detail::clamp_finite(cfg.v0, 0.0, 1.0, 0.0);
  const int n_eval = std::clamp(cfg.n_eval, 2, 200000);

  rep.r0 = (beta_n * beta_c) / (delta_n * delta_c);
  rep.peer_equilibrium_u = (sigma > delta_n) ? (1.0 - delta_n / sigma) : 0.0;

  // Analytical unseeded positive equilibrium (eta = 0).
  if (beta_c > 0.0 && sigma == 0.0) {
    if (rep.r0 > 1.0) {
      const double num = beta_n * beta_c - delta_n * delta_c;
      rep.unseeded_equilibrium = {
          num / (beta_c * (beta_n + delta_n)),
          num / (beta_n * (beta_c + delta_c)),
      };
    }
  } else if (beta_c == 0.0) {
    rep.unseeded_equilibrium = {rep.peer_equilibrium_u, 0.0};
  } else {
    // General sigma > 0, beta_c > 0, eta = 0: equilibrium solves
    // (beta_n * beta_c / (beta_c * u + delta_c) + sigma) = delta_n / (1 - u).
    if (rep.r0 + sigma / delta_n > 1.0) {
      auto eq_fn = [&](double u) {
        return (beta_n * beta_c) / (beta_c * u + delta_c) + sigma - delta_n / (1.0 - u);
      };
      if (auto root = detail::brentq(eq_fn, 1e-12, 1.0 - 1e-12)) {
        const double ue = *root;
        rep.unseeded_equilibrium = {ue, (beta_c * ue) / (beta_c * ue + delta_c)};
      }
    }
  }

  // Unique seeded positive equilibrium (eta = eta_0 > 0) via Brent root finding.
  if (eta_0 > 0.0) {
    auto eq_seeded = [&](double u) {
      const double v_term = (beta_c > 0.0) ? ((beta_n * beta_c) / (beta_c * u + delta_c)) : 0.0;
      return (eta_0 / u + v_term + sigma) - delta_n / (1.0 - u);
    };
    if (auto root = detail::brentq(eq_seeded, 1e-12, 1.0 - 1e-12)) {
      const double ue = *root;
      const double ve = (beta_c > 0.0) ? ((beta_c * ue) / (beta_c * ue + delta_c)) : 0.0;
      rep.seeded_equilibrium = {ue, ve};
    }
  } else {
    rep.seeded_equilibrium = rep.unseeded_equilibrium;
  }

  // Bendixson-Dulac negative divergence check with B(u, v) = 1/(u*v) on 25x25 grid in (0, 1)^2.
  double max_div = -std::numeric_limits<double>::infinity();
  for (int i = 0; i < 25; ++i) {
    const double u = 0.05 + 0.90 * (static_cast<double>(i) / 24.0);
    for (int j = 0; j < 25; ++j) {
      const double v = 0.05 + 0.90 * (static_cast<double>(j) / 24.0);
      const double div = -(eta_0 + beta_n * v) / (v * u * u) - sigma / v - beta_c / (v * v);
      if (div > max_div) max_div = div;
    }
  }
  rep.dulac_max_divergence = std::isfinite(max_div) ? max_div : 0.0;

  const bool finite_window = (eta_0 > 0.0 && seed_dur > 0.0 && seed_dur < t_end);

  auto make_rhs = [&](double eta_val) {
    return [beta_n, beta_c, delta_n, delta_c, sigma, eta_val](
               double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
      const double u = x[0];
      const double v = x[1];
      dx[0] = (eta_val + beta_n * v + sigma * u) * (1.0 - u) - delta_n * u;
      dx[1] = beta_c * u * (1.0 - v) - delta_c * v;
    };
  };

  std::vector<double> t_all;
  std::vector<std::vector<double>> y_all;

  if (!finite_window) {
    const std::vector<double> t_grid =
        cfg.return_series ? detail::linspace(0.0, t_end, n_eval)
                          : std::vector<double>{0.0, t_end};
    const auto sol = detail::integrate_dopri5(
        make_rhs(eta_0), 0.0, t_end, {u0, v0}, t_grid, 1e-11, 1e-13);
    t_all = sol.t;
    y_all = sol.y;
  } else {
    int n1 = 2;
    int n2 = 2;
    if (cfg.return_series) {
      n1 = std::max(2, static_cast<int>(std::round(static_cast<double>(n_eval - 1) * (seed_dur / t_end))) + 1);
      n2 = std::max(2, n_eval - n1 + 1);
    }
    const std::vector<double> t_g1 =
        cfg.return_series ? detail::linspace(0.0, seed_dur, n1)
                          : std::vector<double>{0.0, seed_dur};
    const std::vector<double> t_g2 =
        cfg.return_series ? detail::linspace(seed_dur, t_end, n2)
                          : std::vector<double>{seed_dur, t_end};

    const auto sol1 = detail::integrate_dopri5(
        make_rhs(eta_0), 0.0, seed_dur, {u0, v0}, t_g1, 1e-11, 1e-13);
    const std::vector<double> y_mid = sol1.y.empty() ? std::vector<double>{u0, v0} : sol1.y.back();
    const auto sol2 = detail::integrate_dopri5(
        make_rhs(0.0), seed_dur, t_end, y_mid, t_g2, 1e-11, 1e-13);

    t_all = sol1.t;
    y_all = sol1.y;
    for (std::size_t i = 1; i < sol2.t.size(); ++i) {
      t_all.push_back(sol2.t[i]);
      y_all.push_back(sol2.y[i]);
    }
  }

  double max_norm = 0.0;
  for (const auto& st : y_all) {
    if (st.size() >= 2) {
      max_norm = std::max(max_norm, std::max(std::fabs(st[0]), std::fabs(st[1])));
    }
  }
  rep.max_state_norm = max_norm;

  if (!y_all.empty() && y_all.back().size() >= 2) {
    rep.terminal_state = {y_all.back()[0], y_all.back()[1]};
  }

  const auto& target_eq = (!finite_window && eta_0 > 0.0) ? rep.seeded_equilibrium
                                                          : rep.unseeded_equilibrium;
  rep.terminal_error_to_active_eq = std::hypot(
      rep.terminal_state[0] - target_eq[0], rep.terminal_state[1] - target_eq[1]);

  if (eta_0 == 0.0 && u0 == 0.0 && v0 == 0.0) {
    rep.regime_classification = "CLOSED_SYMBOLIC_VACUUM";
  } else if (beta_c == 0.0 && sigma > delta_n) {
    rep.regime_classification = "PEER_MAINTAINED_CENTER_FREE";
  } else if (!finite_window && eta_0 > 0.0) {
    rep.regime_classification = "PERSISTENT_SEEDED_COFORMATION";
  } else if (rep.r0 > 1.0 || sigma > delta_n) {
    rep.regime_classification = "POST_SEED_SUPERCRITICAL_PERSISTENCE";
  } else {
    rep.regime_classification = "POST_SEED_SUBCRITICAL_DECAY";
  }

  if (cfg.return_series) {
    rep.t_series = std::move(t_all);
    rep.u_series.reserve(y_all.size());
    rep.v_series.reserve(y_all.size());
    for (const auto& st : y_all) {
      rep.u_series.push_back(st[0]);
      rep.v_series.push_back(st[1]);
    }
  }
  return rep;
}

// ============================================================================
// 3. Separated R/M Regimes & Decoupled Zombie Hysteresis (Theorems 4 & 5)
// ============================================================================

inline double f_rel(double r, double mu_r, double b_r) noexcept {
  return mu_r * r - b_r * r * r * r;
}

inline double f_man(double m, double kappa_m, double c_m, double b_m) noexcept {
  const double m2 = m * m;
  return (-kappa_m + c_m * m2 - b_m * m2 * m2) * m;
}

inline double f_man_prime(double m, double kappa_m, double c_m, double b_m) noexcept {
  const double m2 = m * m;
  return -kappa_m + 3.0 * c_m * m2 - 5.0 * b_m * m2 * m2;
}

struct ManifestureThresholds {
  bool is_retentive = false;
  double m_minus = 0.0;
  double m_u = 0.0;
  double m_plus = 0.0;
  double m_s = 0.0;
  double F_cryst = 0.0;
  double F_diss = 0.0;
  double FM_prime_ms = 0.0;
};

inline ManifestureThresholds compute_manifesture_thresholds(
    double kappa_m, double c_m, double b_m) noexcept {
  ManifestureThresholds th;
  if (!std::isfinite(kappa_m) || !std::isfinite(c_m) || !std::isfinite(b_m) ||
      kappa_m <= 0.0 || b_m <= 0.0 || c_m <= 0.0) {
    return th;
  }
  const double disc_eq = c_m * c_m - 4.0 * b_m * kappa_m;
  const double disc_fold = 9.0 * c_m * c_m - 20.0 * b_m * kappa_m;
  if (disc_eq <= 0.0 || disc_fold <= 0.0) {
    return th;
  }
  th.is_retentive = true;
  th.m_u = std::sqrt((c_m - std::sqrt(disc_eq)) / (2.0 * b_m));
  th.m_s = std::sqrt((c_m + std::sqrt(disc_eq)) / (2.0 * b_m));
  th.m_minus = std::sqrt((3.0 * c_m - std::sqrt(disc_fold)) / (10.0 * b_m));
  th.m_plus = std::sqrt((3.0 * c_m + std::sqrt(disc_fold)) / (10.0 * b_m));
  th.F_cryst = -f_man(th.m_minus, kappa_m, c_m, b_m);
  th.F_diss = -f_man(th.m_plus, kappa_m, c_m, b_m);
  th.FM_prime_ms = f_man_prime(th.m_s, kappa_m, c_m, b_m);
  return th;
}

inline double compute_relational_fold_threshold(double mu_r, double b_r) noexcept {
  if (!std::isfinite(mu_r) || !std::isfinite(b_r) || mu_r <= 0.0 || b_r <= 0.0) {
    return 0.0;
  }
  return (2.0 * std::pow(mu_r, 1.5)) / (3.0 * std::sqrt(3.0 * b_r));
}

struct SeparatedRMConfig {
  double mu_r = 1.0;
  double b_r = 1.0;
  double kappa_m = 0.60;
  double c_m = 2.20;
  double b_m = 1.00;
  double tau_r = 1.5;
  double tau_m = 1.0;
  double gamma_rm = 0.35;
  double gamma_mr = 0.15;
  double h_m = 0.0;
  double r0 = 1.0;
  double m0 = 0.0;
  double t_end = 40.0;
  bool enable_collapse = false;
  double t_collapse = 10.0;
  double mu_r_post = -1.2;
  int n_eval = 2001;
  bool return_series = false;
};

struct SeparatedRMReport {
  ManifestureThresholds thresholds;
  double g_crit = 0.0;
  double r_tacit = 0.0;
  double terminal_r = 0.0;
  double terminal_m = 0.0;
  double upward_forcing_terminal = 0.0;
  double downward_forcing_terminal = 0.0;
  double rhs_residual_norm = 0.0;
  double zombie_distance_from_ms = 0.0;
  std::string regime_classification = "UNMANIFESTED_DECAY";
  std::vector<double> t_series;
  std::vector<double> r_series;
  std::vector<double> m_series;
};

inline SeparatedRMReport analyze_separated_rm_regimes(const SeparatedRMConfig& cfg) {
  SeparatedRMReport rep;
  const double mu_r = detail::finite_or(cfg.mu_r, 1.0);
  const double b_r = detail::positive_or(cfg.b_r, 1.0);
  const double kappa_m = detail::positive_or(cfg.kappa_m, 0.60);
  const double c_m = detail::nonneg_or(cfg.c_m, 2.20);
  const double b_m = detail::positive_or(cfg.b_m, 1.00);
  const double tau_r = detail::positive_or(cfg.tau_r, 1.5);
  const double tau_m = detail::positive_or(cfg.tau_m, 1.0);
  const double g_rm = detail::finite_or(cfg.gamma_rm, 0.35);
  const double g_mr = detail::finite_or(cfg.gamma_mr, 0.15);
  const double h_m = detail::finite_or(cfg.h_m, 0.0);
  const double r0 = detail::finite_or(cfg.r0, 1.0);
  const double m0 = detail::finite_or(cfg.m0, 0.0);
  const double t_end = detail::positive_or(cfg.t_end, 40.0);
  const double t_col = detail::finite_or(cfg.t_collapse, 10.0);
  const double mu_r_post = detail::finite_or(cfg.mu_r_post, -1.2);
  const int n_eval = std::clamp(cfg.n_eval, 2, 200000);

  rep.thresholds = compute_manifesture_thresholds(kappa_m, c_m, b_m);
  rep.g_crit = compute_relational_fold_threshold(mu_r, b_r);
  rep.r_tacit = (mu_r > 0.0) ? std::sqrt(mu_r / b_r) : 0.0;

  auto make_rhs = [&](double mu_val) {
    return [mu_val, b_r, kappa_m, c_m, b_m, tau_r, tau_m, g_rm, g_mr, h_m](
               double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
      const double r = x[0];
      const double m = x[1];
      dx[0] = (f_rel(r, mu_val, b_r) + g_mr * m) / tau_r;
      dx[1] = (f_man(m, kappa_m, c_m, b_m) + g_rm * r + h_m) / tau_m;
    };
  };

  const bool split_collapse = (cfg.enable_collapse && t_col > 0.0 && t_col < t_end);
  std::vector<double> t_all;
  std::vector<std::vector<double>> y_all;

  if (!split_collapse) {
    const std::vector<double> t_grid =
        cfg.return_series ? detail::linspace(0.0, t_end, n_eval)
                          : std::vector<double>{0.0, t_end};
    const auto sol = detail::integrate_dopri5(
        make_rhs(mu_r), 0.0, t_end, {r0, m0}, t_grid, 1e-11, 1e-13);
    t_all = sol.t;
    y_all = sol.y;
  } else {
    int n1 = 2;
    int n2 = 2;
    if (cfg.return_series) {
      n1 = std::max(2, static_cast<int>(std::round(static_cast<double>(n_eval - 1) * (t_col / t_end))) + 1);
      n2 = std::max(2, n_eval - n1 + 1);
    }
    const std::vector<double> t_g1 =
        cfg.return_series ? detail::linspace(0.0, t_col, n1)
                          : std::vector<double>{0.0, t_col};
    const std::vector<double> t_g2 =
        cfg.return_series ? detail::linspace(t_col, t_end, n2)
                          : std::vector<double>{t_col, t_end};

    const auto sol1 = detail::integrate_dopri5(
        make_rhs(mu_r), 0.0, t_col, {r0, m0}, t_g1, 1e-11, 1e-13);
    const std::vector<double> y_mid = sol1.y.empty() ? std::vector<double>{r0, m0} : sol1.y.back();
    const auto sol2 = detail::integrate_dopri5(
        make_rhs(mu_r_post), t_col, t_end, y_mid, t_g2, 1e-11, 1e-13);

    t_all = sol1.t;
    y_all = sol1.y;
    for (std::size_t i = 1; i < sol2.t.size(); ++i) {
      t_all.push_back(sol2.t[i]);
      y_all.push_back(sol2.y[i]);
    }
  }

  if (!y_all.empty() && y_all.back().size() >= 2) {
    rep.terminal_r = y_all.back()[0];
    rep.terminal_m = y_all.back()[1];
  }
  rep.upward_forcing_terminal = g_rm * rep.terminal_r + h_m;
  rep.downward_forcing_terminal = g_mr * rep.terminal_m;

  const double mu_terminal = split_collapse ? mu_r_post : mu_r;
  std::vector<double> dx(2, 0.0);
  make_rhs(mu_terminal)(t_end, {rep.terminal_r, rep.terminal_m}, dx);
  rep.rhs_residual_norm = detail::vec_norm(dx);
  rep.zombie_distance_from_ms =
      rep.thresholds.is_retentive ? std::fabs(std::fabs(rep.terminal_m) - rep.thresholds.m_s) : 0.0;

  const double m_bar = rep.thresholds.is_retentive ? rep.thresholds.m_u : 0.25;
  const bool manifested = (std::fabs(rep.terminal_m) > m_bar);

  if (rep.thresholds.is_retentive &&
      std::fabs(rep.terminal_m) >= rep.thresholds.m_plus &&
      std::fabs(rep.terminal_r) < 1e-2 &&
      (split_collapse || std::fabs(h_m) < 1e-9)) {
    rep.regime_classification = "DECOUPLED_ZOMBIE_HYSTERESIS";
  } else if (manifested && (rep.terminal_r * rep.terminal_m < 0.0) &&
             std::fabs(rep.terminal_r) > 0.05) {
    rep.regime_classification = "DEAD_LETTER_NORM";
  } else if (manifested && std::fabs(h_m) > 1e-9 &&
             ((r0 * h_m < 0.0 && rep.terminal_r * h_m > 0.0) ||
              (rep.g_crit > 0.0 && std::fabs(rep.downward_forcing_terminal) > rep.g_crit &&
               rep.terminal_r * rep.terminal_m > 0.0 && r0 * rep.terminal_r <= 0.0))) {
    rep.regime_classification = "TOP_DOWN_DIRECTIVE_CAPTURE";
  } else if (manifested && rep.terminal_r * rep.terminal_m > 0.0) {
    rep.regime_classification = "BOTTOM_UP_CRYSTALLIZATION";
  } else if (!manifested && std::fabs(rep.terminal_r) > 0.1) {
    rep.regime_classification = "TACIT_EQUILIBRIUM";
  } else {
    rep.regime_classification = "UNMANIFESTED_DECAY";
  }

  if (cfg.return_series) {
    rep.t_series = std::move(t_all);
    rep.r_series.reserve(y_all.size());
    rep.m_series.reserve(y_all.size());
    for (const auto& st : y_all) {
      rep.r_series.push_back(st[0]);
      rep.m_series.push_back(st[1]);
    }
  }
  return rep;
}

// ============================================================================
// 4. Non-Gradient Oscillatory Contestation & Hopf Limit Cycles (Theorem 6)
// ============================================================================

struct HopfContestationConfig {
  double mu_r = 1.35;
  double b_r = 1.0;
  double kappa_m = 0.8;
  double c_m = 0.0;
  double b_m = 0.25;
  double gamma = 2.0;
  double beta = 1.5;
  double tau_r = 1.0;
  double tau_m = 1.0;
  double r0 = 0.05;
  double m0 = 0.0;
  double t_end = 120.0;
  int n_eval = 6001;
  double tail_fraction = 0.25;
  bool return_series = false;
};

struct HopfContestationReport {
  double mu_H = 0.0;
  bool hopf_condition_holds = false;
  double omega0 = 0.0;
  double transversality = 0.0;
  double first_lyapunov_ell1 = 0.0;
  double unique_eq_rhs = 0.0;
  bool global_unique_equilibrium_holds = false;
  double terminal_r = 0.0;
  double terminal_m = 0.0;
  double terminal_norm = 0.0;
  double asymptotic_r_amplitude = 0.0;
  double asymptotic_m_amplitude = 0.0;
  double estimated_period = 0.0;
  int n_oscillation_cycles = 0;
  std::string regime_classification = "SUBCRITICAL_DAMPED_SPIRAL";
  std::vector<double> t_series;
  std::vector<double> r_series;
  std::vector<double> m_series;
};

inline HopfContestationReport analyze_hopf_contestation(const HopfContestationConfig& cfg) {
  HopfContestationReport rep;
  const double mu_r = detail::finite_or(cfg.mu_r, 1.35);
  const double b_r = detail::positive_or(cfg.b_r, 1.0);
  const double kappa_m = detail::positive_or(cfg.kappa_m, 0.8);
  const double c_m = detail::nonneg_or(cfg.c_m, 0.0);
  const double b_m = detail::positive_or(cfg.b_m, 0.25);
  const double gamma = detail::positive_or(cfg.gamma, 2.0);
  const double beta = detail::positive_or(cfg.beta, 1.5);
  const double tau_r = detail::positive_or(cfg.tau_r, 1.0);
  const double tau_m = detail::positive_or(cfg.tau_m, 1.0);
  const double r0 = detail::finite_or(cfg.r0, 0.05);
  const double m0 = detail::finite_or(cfg.m0, 0.0);
  const double t_end = detail::positive_or(cfg.t_end, 120.0);
  const int n_eval = std::clamp(cfg.n_eval, 20, 200000);
  const double tail_frac = detail::clamp_finite(cfg.tail_fraction, 0.05, 1.0, 0.25);

  rep.mu_H = (tau_r / tau_m) * kappa_m;
  rep.transversality = 1.0 / (2.0 * tau_r);
  const double det_crit = beta * gamma - rep.mu_H * kappa_m;
  rep.hopf_condition_holds = (det_crit > 0.0);
  if (rep.hopf_condition_holds) {
    rep.omega0 = std::sqrt(det_crit / (tau_r * tau_m));
    rep.first_lyapunov_ell1 =
        (3.0 * beta / (2.0 * rep.omega0 * tau_r)) *
        ((c_m * gamma) / (tau_m * tau_m) - (b_r * beta) / (tau_r * tau_r));
  }

  if (mu_r > 0.0) {
    const double m_max = (2.0 * std::pow(mu_r, 1.5)) / (3.0 * beta * std::sqrt(3.0 * b_r));
    const double m_max4 = m_max * m_max * m_max * m_max;
    rep.unique_eq_rhs = (mu_r / beta) * (kappa_m + b_m * m_max4);
    rep.global_unique_equilibrium_holds =
        (c_m == 0.0 && mu_r > rep.mu_H && gamma > rep.unique_eq_rhs);
  }

  auto rhs = [mu_r, b_r, kappa_m, c_m, b_m, gamma, beta, tau_r, tau_m](
                 double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
    const double r = x[0];
    const double m = x[1];
    dx[0] = (mu_r * r - b_r * r * r * r - beta * m) / tau_r;
    dx[1] = (f_man(m, kappa_m, c_m, b_m) + gamma * r) / tau_m;
  };

  const std::vector<double> t_grid = detail::linspace(0.0, t_end, n_eval);
  const auto sol = detail::integrate_dopri5(rhs, 0.0, t_end, {r0, m0}, t_grid, 1e-11, 1e-13);

  if (!sol.y.empty()) {
    rep.terminal_r = sol.y.back()[0];
    rep.terminal_m = sol.y.back()[1];
    rep.terminal_norm = std::hypot(rep.terminal_r, rep.terminal_m);

    const std::size_t n_pts = sol.y.size();
    const std::size_t tail_len = std::max<std::size_t>(
        10, std::min<std::size_t>(n_pts, static_cast<std::size_t>(std::round(tail_frac * static_cast<double>(n_pts)))));
    const std::size_t tail_start = n_pts - tail_len;

    double amp_r = 0.0;
    double amp_m = 0.0;
    for (std::size_t i = tail_start; i < n_pts; ++i) {
      amp_r = std::max(amp_r, std::fabs(sol.y[i][0]));
      amp_m = std::max(amp_m, std::fabs(sol.y[i][1]));
    }
    rep.asymptotic_r_amplitude = amp_r;
    rep.asymptotic_m_amplitude = amp_m;

    // Estimate limit-cycle period from upward zero crossings of r(t) on tail window.
    std::vector<double> crossings;
    for (std::size_t i = tail_start; i + 1 < n_pts; ++i) {
      const double r_curr = sol.y[i][0];
      const double r_next = sol.y[i + 1][0];
      if (r_curr <= 0.0 && r_next > 0.0) {
        const double frac = -r_curr / (r_next - r_curr);
        crossings.push_back(sol.t[i] + frac * (sol.t[i + 1] - sol.t[i]));
      }
    }
    if (crossings.size() >= 2) {
      double sum_dt = 0.0;
      for (std::size_t i = 0; i + 1 < crossings.size(); ++i) {
        sum_dt += crossings[i + 1] - crossings[i];
      }
      rep.n_oscillation_cycles = static_cast<int>(crossings.size() - 1);
      rep.estimated_period = sum_dt / static_cast<double>(rep.n_oscillation_cycles);
    }
  }

  if (rep.hopf_condition_holds && rep.first_lyapunov_ell1 > 0.0) {
    rep.regime_classification = "SUBCRITICAL_HOPF_BISTABLE";
  } else if (rep.hopf_condition_holds && mu_r > rep.mu_H &&
             rep.asymptotic_r_amplitude > 1e-2 && rep.estimated_period > 0.0) {
    rep.regime_classification = "SUPERCRITICAL_CONTESTATION_CYCLE";
  } else {
    rep.regime_classification = "SUBCRITICAL_DAMPED_SPIRAL";
  }

  if (cfg.return_series) {
    rep.t_series = sol.t;
    rep.r_series.reserve(sol.y.size());
    rep.m_series.reserve(sol.y.size());
    for (const auto& st : sol.y) {
      rep.r_series.push_back(st[0]);
      rep.m_series.push_back(st[1]);
    }
  }
  return rep;
}

// ============================================================================
// 5. Endogenous Operator Dynamics: Horizon-Shift Onset, Interpretive Capture &
//    Full 4D Coupled System (Theorems 7 & 8, Eq. eq:reduced-4d)
// ============================================================================

enum class EndogenousOperatorMode {
  HorizonShift,
  InterpretiveCapture,
  FullCoupled4D
};

struct EndogenousOperatorConfig {
  EndogenousOperatorMode mode = EndogenousOperatorMode::HorizonShift;
  double mu_r = 1.0;
  double b_r = 1.0;
  double lambda_q = 0.5;
  double kappa_m = 0.60;
  double c_m = 2.20;
  double b_m = 1.00;
  double tau_r = 1.5;
  double tau_m = 1.0;
  double tau_alpha = 4.0;
  double gamma_rm = 0.40;
  double gamma_mr = 0.0;
  double h_m = 0.0;
  double lambda_r = 1.0;
  double lambda_m = 0.0;
  double theta_m = 0.0;
  double r_const = 1.0;
  double r1_0 = 1.0;
  double r2_0 = 0.0;
  double m0 = 0.0;
  double theta0 = 0.5 * std::numbers::pi - 0.12;
  double t_end = 25.0;
  int n_eval = 1251;
  bool return_series = false;
};

struct EndogenousOperatorReport {
  std::string mode_name = "HorizonShift";
  ManifestureThresholds thresholds;
  // Horizon-Shift exact diagnostics (Theorem 7)
  double theta_cryst = 0.0;
  double t_hor_exact = 0.0;
  double theta_formula_max_error = 0.0;
  // Interpretive Capture / Breakthrough diagnostics (Theorem 8)
  double m_eq = 0.0;
  double chi_cap = 0.0;
  double chi_eq = 0.0;
  double echo_eigenvalue_1 = 0.0;
  double echo_eigenvalue_2 = 0.0;
  bool invariant_rectangle_holds = true;
  // Terminal states
  double terminal_r1 = 0.0;
  double terminal_r2 = 0.0;
  double terminal_m = 0.0;
  double terminal_theta = 0.0;
  double terminal_projection = 0.0;
  double kernel_blindness_terminal = 0.0;
  std::string regime_classification = "SUB_THRESHOLD_KERNEL_ROTATION";
  // Optional trajectory series
  std::vector<double> t_series;
  std::vector<double> r1_series;
  std::vector<double> r2_series;
  std::vector<double> m_series;
  std::vector<double> theta_series;
};

inline EndogenousOperatorReport simulate_endogenous_operator_dynamics(
    const EndogenousOperatorConfig& cfg) {
  EndogenousOperatorReport rep;
  const double mu_r = detail::finite_or(cfg.mu_r, 1.0);
  const double b_r = detail::positive_or(cfg.b_r, 1.0);
  const double lambda_q = detail::positive_or(cfg.lambda_q, 0.5);
  const double kappa_m = detail::positive_or(cfg.kappa_m, 0.60);
  const double c_m = detail::nonneg_or(cfg.c_m, 2.20);
  const double b_m = detail::positive_or(cfg.b_m, 1.00);
  const double tau_r = detail::positive_or(cfg.tau_r, 1.5);
  const double tau_m = detail::positive_or(cfg.tau_m, 1.0);
  const double tau_alpha = detail::positive_or(cfg.tau_alpha, 4.0);
  const double g_rm = detail::finite_or(cfg.gamma_rm, 0.40);
  const double g_mr = detail::finite_or(cfg.gamma_mr, 0.0);
  const double h_m = detail::finite_or(cfg.h_m, 0.0);
  const double lam_r = detail::nonneg_or(cfg.lambda_r, 1.0);
  const double lam_m = detail::nonneg_or(cfg.lambda_m, 0.0);
  const double theta_m = detail::finite_or(cfg.theta_m, 0.0);
  const double r_const = detail::nonneg_or(cfg.r_const, 1.0);
  const double r1_0 = detail::finite_or(cfg.r1_0, 1.0);
  const double r2_0 = detail::finite_or(cfg.r2_0, 0.0);
  const double m0 = detail::finite_or(cfg.m0, 0.0);
  const double theta0 = detail::finite_or(cfg.theta0, 0.5 * std::numbers::pi - 0.12);
  const double t_end = detail::positive_or(cfg.t_end, 25.0);
  const int n_eval = std::clamp(cfg.n_eval, 2, 200000);

  rep.thresholds = compute_manifesture_thresholds(kappa_m, c_m, b_m);
  const std::vector<double> t_grid = detail::linspace(0.0, t_end, n_eval);

  if (cfg.mode == EndogenousOperatorMode::HorizonShift) {
    rep.mode_name = "HorizonShift";
    const double r_star = r_const;
    if (rep.thresholds.is_retentive && g_rm * r_star > rep.thresholds.F_cryst) {
      rep.theta_cryst = std::acos(std::clamp(rep.thresholds.F_cryst / (g_rm * r_star), -1.0, 1.0));
      if (theta0 > rep.theta_cryst && theta0 < 0.5 * std::numbers::pi &&
          lam_r > 0.0 && r_star > 0.0) {
        rep.t_hor_exact =
            (tau_alpha / (lam_r * r_star * r_star)) *
            std::log(std::tan(theta0) / std::tan(rep.theta_cryst));
      }
    }

    auto rhs = [kappa_m, c_m, b_m, g_rm, r_star, tau_m, lam_r, tau_alpha](
                   double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
      const double m = x[0];
      const double th = x[1];
      dx[0] = (f_man(m, kappa_m, c_m, b_m) + g_rm * r_star * std::cos(th)) / tau_m;
      dx[1] = (-0.5 * lam_r * r_star * r_star * std::sin(2.0 * th)) / tau_alpha;
    };

    const auto sol = detail::integrate_dopri5(rhs, 0.0, t_end, {m0, theta0}, t_grid, 1e-11, 1e-13);

    double max_th_err = 0.0;
    if (theta0 > 0.0 && theta0 < 0.5 * std::numbers::pi) {
      const double tan0 = std::tan(theta0);
      const double rate = (lam_r * r_star * r_star) / tau_alpha;
      for (std::size_t i = 0; i < sol.t.size(); ++i) {
        const double th_exact = std::atan(tan0 * std::exp(-rate * sol.t[i]));
        max_th_err = std::max(max_th_err, std::fabs(sol.y[i][1] - th_exact));
      }
    }
    rep.theta_formula_max_error = max_th_err;

    rep.terminal_r1 = r_star;
    rep.terminal_r2 = 0.0;
    if (!sol.y.empty()) {
      rep.terminal_m = sol.y.back()[0];
      rep.terminal_theta = sol.y.back()[1];
    }
    rep.terminal_projection = r_star * std::cos(rep.terminal_theta);
    rep.kernel_blindness_terminal = std::fabs(std::sin(rep.terminal_theta));
    rep.regime_classification =
        (rep.thresholds.is_retentive && rep.terminal_m > rep.thresholds.m_s)
            ? "HORIZON_SHIFT_CRYSTALLIZED"
            : "SUB_THRESHOLD_KERNEL_ROTATION";

    if (cfg.return_series) {
      rep.t_series = sol.t;
      rep.r1_series.assign(sol.t.size(), r_star);
      rep.r2_series.assign(sol.t.size(), 0.0);
      rep.m_series.reserve(sol.y.size());
      rep.theta_series.reserve(sol.y.size());
      for (const auto& st : sol.y) {
        rep.m_series.push_back(st[0]);
        rep.theta_series.push_back(st[1]);
      }
    }
    return rep;
  }

  if (cfg.mode == EndogenousOperatorMode::InterpretiveCapture) {
    rep.mode_name = "InterpretiveCapture";
    const double r_new = r_const;
    const double forcing = g_rm * r_new;

    // Solve unique positive root m_eq of F_M(m_eq) + g_rm * r_new = 0 above m_s (or 0).
    const double lo = rep.thresholds.is_retentive ? rep.thresholds.m_s : 0.0;
    double hi = std::max(3.0, lo + 1.0);
    auto meq_fn = [&](double m) { return f_man(m, kappa_m, c_m, b_m) + forcing; };
    while (meq_fn(hi) > 0.0 && hi < 1e6) hi *= 2.0;
    if (auto root = detail::brentq(meq_fn, lo, hi)) {
      rep.m_eq = *root;
    } else {
      rep.m_eq = lo;
    }

    const double denom_r = lam_r * r_new * r_new;
    if (denom_r > 0.0) {
      rep.chi_cap = (lam_m * rep.thresholds.m_s * rep.thresholds.m_s) / denom_r;
      rep.chi_eq = (lam_m * rep.m_eq * rep.m_eq) / denom_r;
    }
    rep.echo_eigenvalue_1 = rep.thresholds.FM_prime_ms / tau_m;
    rep.echo_eigenvalue_2 = (denom_r - lam_m * rep.thresholds.m_s * rep.thresholds.m_s) / tau_alpha;

    auto rhs = [kappa_m, c_m, b_m, g_rm, r_new, tau_m, lam_r, lam_m, tau_alpha](
                   double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
      const double m = x[0];
      const double th = x[1];
      dx[0] = (f_man(m, kappa_m, c_m, b_m) - g_rm * r_new * std::sin(th)) / tau_m;
      dx[1] = (0.5 * (lam_r * r_new * r_new - lam_m * m * m) * std::sin(2.0 * th)) / tau_alpha;
    };

    const auto sol = detail::integrate_dopri5(rhs, 0.0, t_end, {m0, theta0}, t_grid, 1e-11, 1e-13);

    bool rect_ok = true;
    const double half_pi = 0.5 * std::numbers::pi;
    for (const auto& st : sol.y) {
      if (st[0] < -rep.m_eq - 1e-7 || st[0] > rep.thresholds.m_s + 1e-7 ||
          st[1] < -1e-7 || st[1] > half_pi + 1e-7) {
        rect_ok = false;
        break;
      }
    }
    rep.invariant_rectangle_holds = rect_ok;

    rep.terminal_r1 = 0.0;
    rep.terminal_r2 = -r_new;
    if (!sol.y.empty()) {
      rep.terminal_m = sol.y.back()[0];
      rep.terminal_theta = sol.y.back()[1];
    }
    rep.terminal_projection = -r_new * std::sin(rep.terminal_theta);
    rep.kernel_blindness_terminal = std::fabs(std::cos(rep.terminal_theta));

    if (rep.chi_cap > 1.0 && std::fabs(rep.terminal_theta) < 1e-2 &&
        rep.terminal_m > rep.thresholds.m_u) {
      rep.regime_classification = "ECHO_CHAMBER_CAPTURE";
    } else if (rep.chi_eq < 1.0 &&
               std::fabs(rep.terminal_m + rep.m_eq) < 1e-2 &&
               std::fabs(rep.terminal_theta - half_pi) < 1e-2) {
      rep.regime_classification = "ATTUNED_ZOMBIE_BREAKTHROUGH";
    } else if (rep.terminal_m < -rep.thresholds.m_u &&
               rep.kernel_blindness_terminal < 0.05) {
      rep.regime_classification = "ATTUNED_ZOMBIE_BREAKTHROUGH";
    } else {
      rep.regime_classification = "PARTIAL_ATTUNEMENT_TENSION";
    }

    if (cfg.return_series) {
      rep.t_series = sol.t;
      rep.r1_series.assign(sol.t.size(), 0.0);
      rep.r2_series.assign(sol.t.size(), -r_new);
      rep.m_series.reserve(sol.y.size());
      rep.theta_series.reserve(sol.y.size());
      for (const auto& st : sol.y) {
        rep.m_series.push_back(st[0]);
        rep.theta_series.push_back(st[1]);
      }
    }
    return rep;
  }

  // Full 4D coupled reduced system (Eq. eq:reduced-4d): (r1, r2, m, theta).
  rep.mode_name = "FullCoupled4D";
  auto rhs4 = [mu_r, b_r, lambda_q, kappa_m, c_m, b_m, tau_r, tau_m, tau_alpha,
               g_rm, g_mr, h_m, lam_r, lam_m, theta_m](
                  double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
    const double r1 = x[0];
    const double r2 = x[1];
    const double m = x[2];
    const double th = x[3];
    const double c = std::cos(th);
    const double s = std::sin(th);
    const double w_dot_rho = r1 * c + r2 * s;
    const double wperp_dot_rho = -r1 * s + r2 * c;
    dx[0] = (f_rel(r1, mu_r, b_r) + g_mr * m * c) / tau_r;
    dx[1] = (-lambda_q * r2 + g_mr * m * s) / tau_r;
    dx[2] = (f_man(m, kappa_m, c_m, b_m) + g_rm * w_dot_rho + h_m) / tau_m;
    dx[3] = (lam_r * w_dot_rho * wperp_dot_rho -
             0.5 * lam_m * m * m * std::sin(2.0 * (th - theta_m))) / tau_alpha;
  };

  const auto sol4 = detail::integrate_dopri5(
      rhs4, 0.0, t_end, {r1_0, r2_0, m0, theta0}, t_grid, 1e-11, 1e-13);
  if (!sol4.y.empty()) {
    const auto& last = sol4.y.back();
    rep.terminal_r1 = last[0];
    rep.terminal_r2 = last[1];
    rep.terminal_m = last[2];
    rep.terminal_theta = last[3];
  }
  rep.terminal_projection =
      rep.terminal_r1 * std::cos(rep.terminal_theta) +
      rep.terminal_r2 * std::sin(rep.terminal_theta);
  rep.kernel_blindness_terminal = std::fabs(std::cos(rep.terminal_theta));
  const double m_bar = rep.thresholds.is_retentive ? rep.thresholds.m_u : 0.25;
  rep.regime_classification =
      (std::fabs(rep.terminal_m) > m_bar) ? "COUPLED_4D_MANIFESTED" : "COUPLED_4D_UNMANIFESTED";

  if (cfg.return_series) {
    rep.t_series = sol4.t;
    rep.r1_series.reserve(sol4.y.size());
    rep.r2_series.reserve(sol4.y.size());
    rep.m_series.reserve(sol4.y.size());
    rep.theta_series.reserve(sol4.y.size());
    for (const auto& st : sol4.y) {
      rep.r1_series.push_back(st[0]);
      rep.r2_series.push_back(st[1]);
      rep.m_series.push_back(st[2]);
      rep.theta_series.push_back(st[3]);
    }
  }
  return rep;
}

// ============================================================================
// 6. Hidden-Mode Observational Equivalence & Directional Passive-Filter
//    Recognition Gate (Proposition 9)
// ============================================================================

struct RecognitionGateConfig {
  double mu_r = 1.0;
  double b_r = 1.0;
  double kappa_m = 0.60;
  double c_m = 2.20;
  double b_m = 1.00;
  double gamma_rm = 0.35;
  double gamma_mr = 0.15;
  double tau_r = 1.5;
  double tau_m = 1.0;
  double r1_0 = 1.0;
  double m0 = 0.0;
  // Two hidden-mode trajectories for observational equivalence check.
  double r2_0_a = 0.90;
  double lambda_q_a = 0.25;
  double r2_0_b = -0.75;
  double lambda_q_b = 2.40;
  // Passive role filters and directional dwell gate.
  std::vector<double> role_lags = {0.6, 1.8, 4.0};
  std::vector<double> y0;  // empty => all 0.0
  double polarity = 1.0;
  double theta_gate = 0.85;
  int quorum = 2;
  double dwell = 3.0;
  double t_end = 28.0;
  int n_eval = 1401;
  double max_step = 0.05;
  // Optional non-retentive decaying transient false-certification audit.
  bool run_transient_audit = true;
  double transient_kappa_m = 0.16;
  double transient_b_m = 0.005;
  double transient_m0 = 1.85;
  double transient_y0 = 1.5;
  bool return_series = false;
};

struct RecognitionGateReport {
  double max_public_m_difference = 0.0;
  double max_filter_y_difference = 0.0;
  double max_hidden_r2_difference = 0.0;
  bool observational_equivalence_holds = false;
  bool has_direct_crossing = false;
  double t_direct = -1.0;
  bool has_raw_quorum = false;
  double t_raw_quorum = -1.0;
  bool certified = false;
  double t_certified = -1.0;
  double dwell_lag = 0.0;
  double terminal_r1 = 0.0;
  double terminal_m = 0.0;
  double terminal_r2_a = 0.0;
  double terminal_r2_b = 0.0;
  std::vector<double> terminal_filter_y;
  bool transient_audit_run = false;
  bool transient_false_certified = false;
  double transient_certified_time = -1.0;
  double transient_terminal_m = 0.0;
  std::vector<double> t_series;
  std::vector<double> m_series;
  std::vector<double> r2_a_series;
  std::vector<double> r2_b_series;
  std::vector<std::vector<double>> y_series;
};

inline RecognitionGateReport evaluate_recognition_equivalence_gate(
    const RecognitionGateConfig& cfg) {
  RecognitionGateReport rep;
  const double mu_r = detail::finite_or(cfg.mu_r, 1.0);
  const double b_r = detail::positive_or(cfg.b_r, 1.0);
  const double kappa_m = detail::positive_or(cfg.kappa_m, 0.60);
  const double c_m = detail::nonneg_or(cfg.c_m, 2.20);
  const double b_m = detail::positive_or(cfg.b_m, 1.00);
  const double g_rm = detail::finite_or(cfg.gamma_rm, 0.35);
  const double g_mr = detail::finite_or(cfg.gamma_mr, 0.15);
  const double tau_r = detail::positive_or(cfg.tau_r, 1.5);
  const double tau_m = detail::positive_or(cfg.tau_m, 1.0);
  const double r1_0 = detail::finite_or(cfg.r1_0, 1.0);
  const double m0 = detail::finite_or(cfg.m0, 0.0);
  const double r2_0_a = detail::finite_or(cfg.r2_0_a, 0.90);
  const double lam_q_a = detail::positive_or(cfg.lambda_q_a, 0.25);
  const double r2_0_b = detail::finite_or(cfg.r2_0_b, -0.75);
  const double lam_q_b = detail::positive_or(cfg.lambda_q_b, 2.40);
  const double s = (detail::finite_or(cfg.polarity, 1.0) >= 0.0) ? 1.0 : -1.0;
  const double theta_gate = detail::positive_or(cfg.theta_gate, 0.85);
  const double dwell = detail::nonneg_or(cfg.dwell, 3.0);
  const double t_end = detail::positive_or(cfg.t_end, 28.0);
  const int n_eval = std::clamp(cfg.n_eval, 2, 200000);
  const double max_step = detail::positive_or(cfg.max_step, 0.05);

  std::vector<double> lags;
  for (double lg : cfg.role_lags) {
    if (std::isfinite(lg) && lg > 0.0) lags.push_back(lg);
  }
  if (lags.empty()) lags = {0.6, 1.8, 4.0};
  const std::size_t J = lags.size();
  const int quorum = std::clamp(cfg.quorum, 1, static_cast<int>(J));

  std::vector<double> y_init(J, 0.0);
  for (std::size_t j = 0; j < std::min(J, cfg.y0.size()); ++j) {
    y_init[j] = detail::finite_or(cfg.y0[j], 0.0);
  }

  auto make_frozen_rhs = [&](double lam_q) {
    return [mu_r, b_r, kappa_m, c_m, b_m, g_rm, g_mr, tau_r, tau_m, lam_q, &lags, J](
               double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
      const double r1 = x[0];
      const double r2 = x[1];
      const double m = x[2];
      dx[0] = (f_rel(r1, mu_r, b_r) + g_mr * m) / tau_r;
      dx[1] = (-lam_q * r2) / tau_r;
      dx[2] = (f_man(m, kappa_m, c_m, b_m) + g_rm * r1) / tau_m;
      for (std::size_t j = 0; j < J; ++j) {
        dx[3 + j] = (m - x[3 + j]) / lags[j];
      }
    };
  };

  std::vector<double> x0_a(3 + J, 0.0);
  std::vector<double> x0_b(3 + J, 0.0);
  x0_a[0] = r1_0;
  x0_a[1] = r2_0_a;
  x0_a[2] = m0;
  x0_b[0] = r1_0;
  x0_b[1] = r2_0_b;
  x0_b[2] = m0;
  for (std::size_t j = 0; j < J; ++j) {
    x0_a[3 + j] = y_init[j];
    x0_b[3 + j] = y_init[j];
  }

  const std::vector<double> t_grid = detail::linspace(0.0, t_end, n_eval);
  const auto sol_a = detail::integrate_dopri5(
      make_frozen_rhs(lam_q_a), 0.0, t_end, x0_a, t_grid, 1e-12, 1e-14, max_step);
  const auto sol_b = detail::integrate_dopri5(
      make_frozen_rhs(lam_q_b), 0.0, t_end, x0_b, t_grid, 1e-12, 1e-14, max_step);

  const std::size_t n_pts = std::min(sol_a.y.size(), sol_b.y.size());
  double max_m_diff = 0.0;
  double max_y_diff = 0.0;
  double max_r2_diff = 0.0;

  std::optional<std::size_t> dwell_start;
  for (std::size_t i = 0; i < n_pts; ++i) {
    const double ma = sol_a.y[i][2];
    const double mb = sol_b.y[i][2];
    max_m_diff = std::max(max_m_diff, std::fabs(ma - mb));
    max_r2_diff = std::max(max_r2_diff, std::fabs(sol_a.y[i][1] - sol_b.y[i][1]));

    int role_votes = 0;
    for (std::size_t j = 0; j < J; ++j) {
      const double ya = sol_a.y[i][3 + j];
      const double yb = sol_b.y[i][3 + j];
      max_y_diff = std::max(max_y_diff, std::fabs(ya - yb));
      if (s * ya >= theta_gate) ++role_votes;
    }

    const bool direct_ok = (s * ma >= theta_gate);
    if (direct_ok && !rep.has_direct_crossing) {
      rep.has_direct_crossing = true;
      rep.t_direct = sol_a.t[i];
    }

    const bool raw_ok = (direct_ok && role_votes >= quorum);
    if (raw_ok && !rep.has_raw_quorum) {
      rep.has_raw_quorum = true;
      rep.t_raw_quorum = sol_a.t[i];
    }

    if (!raw_ok) {
      dwell_start.reset();
    } else {
      if (!dwell_start.has_value()) dwell_start = i;
      if (!rep.certified && (sol_a.t[i] - sol_a.t[*dwell_start]) >= dwell - 1e-10) {
        rep.certified = true;
        rep.t_certified = sol_a.t[i];
      }
    }
  }

  rep.max_public_m_difference = max_m_diff;
  rep.max_filter_y_difference = max_y_diff;
  rep.max_hidden_r2_difference = max_r2_diff;
  rep.observational_equivalence_holds = (max_m_diff < 1e-9 && max_y_diff < 1e-9);
  if (rep.certified && rep.has_direct_crossing) {
    rep.dwell_lag = rep.t_certified - rep.t_direct;
  }

  if (n_pts > 0) {
    rep.terminal_r1 = sol_a.y[n_pts - 1][0];
    rep.terminal_m = sol_a.y[n_pts - 1][2];
    rep.terminal_r2_a = sol_a.y[n_pts - 1][1];
    rep.terminal_r2_b = sol_b.y[n_pts - 1][1];
    rep.terminal_filter_y.resize(J, 0.0);
    for (std::size_t j = 0; j < J; ++j) {
      rep.terminal_filter_y[j] = sol_a.y[n_pts - 1][3 + j];
    }
  }

  // Optional non-retentive decaying transient false-certification audit.
  if (cfg.run_transient_audit) {
    rep.transient_audit_run = true;
    const double tr_k = detail::positive_or(cfg.transient_kappa_m, 0.16);
    const double tr_b = detail::nonneg_or(cfg.transient_b_m, 0.005);
    const double tr_m0 = detail::finite_or(cfg.transient_m0, 1.85);
    const double tr_y0 = detail::finite_or(cfg.transient_y0, 1.5);

    auto tr_rhs = [tr_k, tr_b, &lags, J](
                      double /*t*/, const std::vector<double>& x, std::vector<double>& dx) {
      const double m = x[0];
      const double m2 = m * m;
      dx[0] = -tr_k * m - tr_b * m * m2 * m2;
      for (std::size_t j = 0; j < J; ++j) {
        dx[1 + j] = (m - x[1 + j]) / lags[j];
      }
    };
    std::vector<double> x0_tr(1 + J, tr_y0);
    x0_tr[0] = tr_m0;
    const auto sol_tr = detail::integrate_dopri5(
        tr_rhs, 0.0, t_end, x0_tr, t_grid, 1e-11, 1e-13, max_step);

    std::optional<std::size_t> tr_start;
    for (std::size_t i = 0; i < sol_tr.y.size(); ++i) {
      const double m = sol_tr.y[i][0];
      int votes = 0;
      for (std::size_t j = 0; j < J; ++j) {
        if (s * sol_tr.y[i][1 + j] >= theta_gate) ++votes;
      }
      const bool raw_ok = (s * m >= theta_gate && votes >= quorum);
      if (!raw_ok) {
        tr_start.reset();
      } else {
        if (!tr_start.has_value()) tr_start = i;
        if (!rep.transient_false_certified &&
            (sol_tr.t[i] - sol_tr.t[*tr_start]) >= dwell - 1e-10) {
          rep.transient_false_certified = true;
          rep.transient_certified_time = sol_tr.t[i];
        }
      }
    }
    if (!sol_tr.y.empty()) {
      rep.transient_terminal_m = sol_tr.y.back()[0];
    }
  }

  if (cfg.return_series && n_pts > 0) {
    rep.t_series.assign(sol_a.t.begin(), sol_a.t.begin() + static_cast<std::ptrdiff_t>(n_pts));
    rep.m_series.reserve(n_pts);
    rep.r2_a_series.reserve(n_pts);
    rep.r2_b_series.reserve(n_pts);
    rep.y_series.assign(J, std::vector<double>(n_pts, 0.0));
    for (std::size_t i = 0; i < n_pts; ++i) {
      rep.m_series.push_back(sol_a.y[i][2]);
      rep.r2_a_series.push_back(sol_a.y[i][1]);
      rep.r2_b_series.push_back(sol_b.y[i][1]);
      for (std::size_t j = 0; j < J; ++j) {
        rep.y_series[j][i] = sol_a.y[i][3 + j];
      }
    }
  }
  return rep;
}

}  // namespace klimax::registers
