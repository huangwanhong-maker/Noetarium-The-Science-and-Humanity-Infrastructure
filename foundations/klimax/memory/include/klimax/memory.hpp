// Delay Differential Equations, Multi-Exponential Volterra Memory Lifting, and
// Mori-Zwanzig Generalized Langevin Kernel Extraction (klimax::memory, ADR 0195).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete;
// zero external dependencies beyond the C++20 standard library and calx::linalg.
//
// Three core mathematical engines:
//   1. solve_dde: Multi-lag Delay Differential Equation solver using classical RK4
//      with exact C^1 cubic Hermite history interpolation over stored (t_n, x_n, dx_n)
//      knots and Picard predictor-corrector iteration when any delay tau_j < h.
//   2. solve_volterra_memory: Multi-exponential distributed-memory integro-differential
//      solver via exact Markovian auxiliary-state lifting (with automatic substepping
//      for fast exponential modes) PLUS solve_volterra_direct_trapezoidal for
//      independent quadrature cross-verification.
//   3. extract_mori_zwanzig_kernel:
//      (a) Exact linear Mori-Zwanzig projection for partitioned block systems
//          (A, B, C, D) using calx::linalg::{expm, solve, eigenvalues}, computing
//          K(tau) = B exp(D tau) C, integral weight M_0 = -B D^-1 C, mean memory
//          time tau_mem, and adiabatic elimination residual.
//      (b) Empirical Volterra GLE deconvolution from observed 1D trajectories (with
//          optional forcing u(t_n)) via Tikhonov-regularized calx::linalg::cholesky
//          solve, returning K(tau_0..tau_L), orthogonal noise residual F(t),
//          2nd fluctuation-dissipation check, tau_mem, and non-Markovianity index
//          eta_NM in [0, 1].

#pragma once

#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <calx/linalg/expm.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <complex>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace klimax::memory {

// ============================================================================
// Cross-Platform Deterministic PRNG (SplitMix64 + xoshiro256** + Box-Muller)
// ============================================================================

struct SplitMix64 {
  std::uint64_t state = 0x9e3779b97f4a7c15ULL;

  explicit constexpr SplitMix64(std::uint64_t seed = 0x9e3779b97f4a7c15ULL) noexcept
      : state(seed) {}

  constexpr std::uint64_t next() noexcept {
    std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }
};

struct Xoshiro256StarStar {
  std::array<std::uint64_t, 4> s{};

  explicit constexpr Xoshiro256StarStar(std::uint64_t seed = 0x243f6a8885a308d3ULL) noexcept {
    SplitMix64 sm(seed);
    for (std::size_t i = 0; i < 4; ++i) {
      s[i] = sm.next();
    }
    if ((s[0] | s[1] | s[2] | s[3]) == 0ULL) {
      s[0] = 0x9e3779b97f4a7c15ULL;
    }
  }

  constexpr std::uint64_t next_u64() noexcept {
    const std::uint64_t result = std::rotl(s[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = std::rotl(s[3], 45);
    return result;
  }

  // Uniform double in [0, 1) with full 53-bit significand precision.
  constexpr double next_uniform() noexcept {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
  }

  // Deterministic standard normal via Box-Muller transform.
  double next_normal() noexcept {
    const double u1 = std::max(next_uniform(), 1e-15);
    const double u2 = next_uniform();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
  }
};

// ============================================================================
// Internal Numerics & Sanitization Helpers
// ============================================================================

namespace detail {

inline double finite_or(double x, double fallback) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double positive_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

inline double nonneg_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x >= 0.0) ? x : fallback;
}

inline bool all_finite(const std::vector<double>& v) noexcept {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

inline double vec_inf_norm(const std::vector<double>& v) noexcept {
  double m = 0.0;
  for (double x : v) {
    m = std::max(m, std::fabs(x));
  }
  return m;
}

inline double vec_l2_norm(const std::vector<double>& v) noexcept {
  double s = 0.0;
  for (double x : v) s += x * x;
  return std::sqrt(std::max(0.0, s));
}

inline double vec_diff_inf_norm(const std::vector<double>& a,
                                const std::vector<double>& b) noexcept {
  const std::size_t n = std::min(a.size(), b.size());
  double m = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    m = std::max(m, std::fabs(a[i] - b[i]));
  }
  return m;
}

inline double rect_frobenius_norm(const std::vector<std::vector<double>>& M) noexcept {
  double s = 0.0;
  for (const auto& row : M) {
    for (double v : row) {
      if (std::isfinite(v)) s += v * v;
    }
  }
  return std::sqrt(std::max(0.0, s));
}

inline std::vector<std::vector<double>> rect_mul(
    const std::vector<std::vector<double>>& A,
    const std::vector<std::vector<double>>& B) {
  const std::size_t m = A.size();
  if (m == 0 || B.empty()) return {};
  const std::size_t k_dim = A[0].size();
  const std::size_t n = B[0].size();
  if (B.size() != k_dim) return {};
  std::vector<std::vector<double>> C(m, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t k = 0; k < k_dim; ++k) {
      const double a_ik = A[i][k];
      if (a_ik == 0.0) continue;
      for (std::size_t j = 0; j < n; ++j) {
        C[i][j] += a_ik * B[k][j];
      }
    }
  }
  return C;
}

inline std::vector<std::vector<double>> rect_add(
    const std::vector<std::vector<double>>& A,
    const std::vector<std::vector<double>>& B,
    double scale_b = 1.0) {
  const std::size_t m = A.size();
  if (m == 0 || m != B.size()) return {};
  const std::size_t n = A[0].size();
  std::vector<std::vector<double>> C(m, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      C[i][j] = A[i][j] + scale_b * B[i][j];
    }
  }
  return C;
}

inline calx::linalg::Matrix to_calx_matrix(const std::vector<std::vector<double>>& M) {
  const std::size_t n = M.size();
  calx::linalg::Matrix out(n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n && j < M[i].size(); ++j) {
      out(i, j) = finite_or(M[i][j], 0.0);
    }
  }
  return out;
}

inline std::vector<std::vector<double>> from_calx_matrix(const calx::linalg::Matrix& M) {
  std::vector<std::vector<double>> out(M.n, std::vector<double>(M.n, 0.0));
  for (std::size_t i = 0; i < M.n; ++i) {
    for (std::size_t j = 0; j < M.n; ++j) {
      out[i][j] = M(i, j);
    }
  }
  return out;
}

// Solve D * X = C for square D (nf x nf) and rectangular C (nf x ns) via calx::linalg::solve.
inline bool solve_rect_system(const calx::linalg::Matrix& D,
                              const std::vector<std::vector<double>>& C,
                              std::vector<std::vector<double>>& X_out) {
  const std::size_t nf = D.n;
  if (nf == 0 || C.size() != nf || C[0].empty()) return false;
  const std::size_t ns = C[0].size();
  calx::linalg::Matrix D_inv;
  try {
    D_inv = calx::linalg::solve(D, calx::linalg::Matrix::identity(nf));
  } catch (...) {
    return false;
  }
  X_out = rect_mul(from_calx_matrix(D_inv), C);
  return X_out.size() == nf && X_out[0].size() == ns;
}

// Exact C^1 cubic Hermite interpolation on [t_lo, t_hi] at time s.
inline void hermite_interp(double t_lo,
                           double t_hi,
                           const std::vector<double>& x_lo,
                           const std::vector<double>& dx_lo,
                           const std::vector<double>& x_hi,
                           const std::vector<double>& dx_hi,
                           double s,
                           std::vector<double>& out) noexcept {
  const std::size_t dim = x_lo.size();
  out.resize(dim);
  const double h = t_hi - t_lo;
  if (h <= 0.0) {
    out = x_lo;
    return;
  }
  const double theta = std::clamp((s - t_lo) / h, 0.0, 1.0);
  const double t2 = theta * theta;
  const double t3 = t2 * theta;
  const double h00 = 2.0 * t3 - 3.0 * t2 + 1.0;
  const double h10 = t3 - 2.0 * t2 + theta;
  const double h01 = -2.0 * t3 + 3.0 * t2;
  const double h11 = t3 - t2;
  for (std::size_t i = 0; i < dim; ++i) {
    out[i] = h00 * x_lo[i] + h10 * h * dx_lo[i] + h01 * x_hi[i] + h11 * h * dx_hi[i];
  }
}

}  // namespace detail

// ============================================================================
// 1. Multi-Lag Delay Differential Equation Solver (RK4 + C^1 Cubic Hermite)
// ============================================================================

struct DdeConfig {
  double t0 = 0.0;
  double t1 = 10.0;
  double dt = 0.01;
  std::vector<double> delays;   // non-negative lags tau_1, ..., tau_k
  int max_picard_iters = 8;     // predictor-corrector iterations when 0 < tau_j < h
  double picard_tol = 1e-12;
  int max_steps = 2000000;
};

struct DdeSolution {
  bool ok = true;
  std::vector<double> t;
  std::vector<std::vector<double>> x;   // x[step][dim]
  std::vector<std::vector<double>> dx;  // dx/dt[step][dim]
  int n_steps = 0;
  int n_picard_steps = 0;
  int total_picard_iters = 0;
  int n_short_delay_evaluations = 0;
  double max_picard_residual = 0.0;
  double dt_used = 0.0;
  double max_state_norm = 0.0;

  // Evaluate solution at any s in [t.front(), t.back()] via exact C^1 cubic Hermite.
  std::vector<double> eval(double s) const {
    if (t.empty()) return {};
    if (s <= t.front()) return x.front();
    if (s >= t.back()) return x.back();
    const auto it = std::upper_bound(t.begin(), t.end(), s);
    const std::size_t hi = static_cast<std::size_t>(it - t.begin());
    const std::size_t lo = hi - 1;
    std::vector<double> out;
    detail::hermite_interp(t[lo], t[hi], x[lo], dx[lo], x[hi], dx[hi], s, out);
    return out;
  }
};

// General multi-lag DDE solver:
//   rhs(double t, const std::vector<double>& x_now,
//       const std::vector<std::vector<double>>& x_delayed) -> std::vector<double>
//   history(double s) -> std::vector<double>   (evaluated for s <= t0)
template <class RhsFn, class HistoryFn>
  requires std::invocable<HistoryFn, double>
inline DdeSolution solve_dde(const DdeConfig& cfg,
                             RhsFn&& rhs,
                             HistoryFn&& history) {
  DdeSolution sol;
  if (!std::isfinite(cfg.t0) || !std::isfinite(cfg.t1) ||
      !std::isfinite(cfg.dt) || cfg.dt <= 0.0 || cfg.t1 < cfg.t0) {
    sol.ok = false;
    return sol;
  }

  std::vector<double> delays;
  delays.reserve(cfg.delays.size());
  for (double tau : cfg.delays) {
    if (!std::isfinite(tau) || tau < 0.0) {
      sol.ok = false;
      return sol;
    }
    delays.push_back(tau);
  }
  const std::size_t n_delays = delays.size();

  const std::vector<double> x0 = history(cfg.t0);
  const std::size_t dim = x0.size();
  if (dim == 0 || !detail::all_finite(x0)) {
    sol.ok = false;
    return sol;
  }

  const double span = cfg.t1 - cfg.t0;
  const int max_steps = std::max(1, cfg.max_steps);
  int n_steps = (span <= 0.0) ? 0 : static_cast<int>(std::ceil(span / cfg.dt - 1e-12));
  if (n_steps > max_steps) {
    sol.ok = false;
    return sol;
  }
  const double h_nom = (n_steps > 0) ? (span / static_cast<double>(n_steps)) : 0.0;
  sol.dt_used = h_nom;

  sol.t.reserve(static_cast<std::size_t>(n_steps) + 1);
  sol.x.reserve(static_cast<std::size_t>(n_steps) + 1);
  sol.dx.reserve(static_cast<std::size_t>(n_steps) + 1);

  std::vector<std::vector<double>> x_del(n_delays, std::vector<double>(dim, 0.0));
  for (std::size_t j = 0; j < n_delays; ++j) {
    const double s = cfg.t0 - delays[j];
    x_del[j] = (delays[j] == 0.0) ? x0 : history(s);
    if (x_del[j].size() != dim || !detail::all_finite(x_del[j])) {
      sol.ok = false;
      return sol;
    }
  }
  const std::vector<double> dx0 = rhs(cfg.t0, x0, x_del);
  if (dx0.size() != dim || !detail::all_finite(dx0)) {
    sol.ok = false;
    return sol;
  }

  sol.t.push_back(cfg.t0);
  sol.x.push_back(x0);
  sol.dx.push_back(dx0);
  sol.max_state_norm = detail::vec_l2_norm(x0);

  if (n_steps == 0) {
    return sol;
  }

  const int max_picard = std::max(1, cfg.max_picard_iters);
  const double picard_tol = detail::positive_or(cfg.picard_tol, 1e-12);

  // Detect whether any positive delay is strictly shorter than h_nom.
  bool has_short_delay = false;
  for (double tau : delays) {
    if (tau > 0.0 && tau < h_nom * (1.0 + 1e-12)) {
      has_short_delay = true;
      break;
    }
  }

  std::vector<double> x_stage(dim, 0.0);
  std::vector<double> x_trial(dim, 0.0);
  std::vector<double> dx_trial(dim, 0.0);
  std::vector<double> x_next(dim, 0.0);
  std::vector<double> dx_next(dim, 0.0);
  std::vector<double> k1(dim, 0.0), k2(dim, 0.0), k3(dim, 0.0), k4(dim, 0.0);

  // Helper to evaluate delayed states at time t_eval, using stored knots for s <= t_n
  // and the trial Hermite polynomial on [t_n, t_np1] whenever t_n < s <= t_np1.
  auto eval_delayed_state = [&](double s,
                                double t_n,
                                double t_np1,
                                const std::vector<double>& x_n,
                                const std::vector<double>& dx_n,
                                const std::vector<double>& x_p,
                                const std::vector<double>& dx_p,
                                bool use_trial,
                                std::vector<double>& out) -> bool {
    if (s <= cfg.t0 + 1e-15) {
      out = history(s);
      return out.size() == dim && detail::all_finite(out);
    }
    if (s <= t_n + 1e-15) {
      if (s >= t_n - 1e-15) {
        out = x_n;
        return true;
      }
      const auto it = std::upper_bound(sol.t.begin(), sol.t.end(), s);
      const std::size_t hi = (it == sol.t.end()) ? (sol.t.size() - 1)
                                                 : static_cast<std::size_t>(it - sol.t.begin());
      const std::size_t lo = (hi > 0) ? (hi - 1) : 0;
      detail::hermite_interp(sol.t[lo], sol.t[hi], sol.x[lo], sol.dx[lo],
                             sol.x[hi], sol.dx[hi], s, out);
      return true;
    }
    // Overlapping short delay: s lies in (t_n, t_np1].
    ++sol.n_short_delay_evaluations;
    if (use_trial) {
      detail::hermite_interp(t_n, t_np1, x_n, dx_n, x_p, dx_p, s, out);
    } else {
      const double ds = s - t_n;
      out.resize(dim);
      for (std::size_t i = 0; i < dim; ++i) {
        out[i] = x_n[i] + ds * dx_n[i];
      }
    }
    return detail::all_finite(out);
  };

  for (int step = 0; step < n_steps; ++step) {
    const double t_n = sol.t.back();
    const double t_np1 = (step + 1 == n_steps)
                             ? cfg.t1
                             : (cfg.t0 + static_cast<double>(step + 1) * h_nom);
    const double h = t_np1 - t_n;
    const double t_mid = t_n + 0.5 * h;
    const std::vector<double>& x_n = sol.x.back();
    const std::vector<double>& dx_n = sol.dx.back();

    // Check if this step actually encounters any overlapping delay (0 < tau_j < h).
    const bool step_needs_picard = has_short_delay;
    if (step_needs_picard) {
      // Predictor seed: Euler / linear extrapolation across [t_n, t_np1].
      for (std::size_t i = 0; i < dim; ++i) {
        x_trial[i] = x_n[i] + h * dx_n[i];
        dx_trial[i] = dx_n[i];
      }
      ++sol.n_picard_steps;
    }

    const int n_iters = step_needs_picard ? max_picard : 1;
    double last_res = 0.0;
    for (int iter = 0; iter < n_iters; ++iter) {
      const bool use_trial = step_needs_picard && (iter > 0);

      // Stage 1: k1 = dx_n (exact at t_n).
      k1 = dx_n;

      // Stage 2: t = t_n + h/2, x = x_n + (h/2) k1.
      for (std::size_t i = 0; i < dim; ++i) x_stage[i] = x_n[i] + 0.5 * h * k1[i];
      for (std::size_t j = 0; j < n_delays; ++j) {
        if (delays[j] == 0.0) {
          x_del[j] = x_stage;
        } else if (!eval_delayed_state(t_mid - delays[j], t_n, t_np1, x_n, dx_n,
                                       x_trial, dx_trial, use_trial, x_del[j])) {
          sol.ok = false;
          return sol;
        }
      }
      k2 = rhs(t_mid, x_stage, x_del);
      if (k2.size() != dim || !detail::all_finite(k2)) {
        sol.ok = false;
        return sol;
      }

      // Stage 3: t = t_n + h/2, x = x_n + (h/2) k2.
      for (std::size_t i = 0; i < dim; ++i) x_stage[i] = x_n[i] + 0.5 * h * k2[i];
      for (std::size_t j = 0; j < n_delays; ++j) {
        if (delays[j] == 0.0) {
          x_del[j] = x_stage;
        }
        // For positive delays, t_mid - delays[j] is identical to Stage 2.
      }
      k3 = rhs(t_mid, x_stage, x_del);
      if (k3.size() != dim || !detail::all_finite(k3)) {
        sol.ok = false;
        return sol;
      }

      // Stage 4: t = t_np1, x = x_n + h k3.
      for (std::size_t i = 0; i < dim; ++i) x_stage[i] = x_n[i] + h * k3[i];
      for (std::size_t j = 0; j < n_delays; ++j) {
        if (delays[j] == 0.0) {
          x_del[j] = x_stage;
        } else if (!eval_delayed_state(t_np1 - delays[j], t_n, t_np1, x_n, dx_n,
                                       x_trial, dx_trial, use_trial, x_del[j])) {
          sol.ok = false;
          return sol;
        }
      }
      k4 = rhs(t_np1, x_stage, x_del);
      if (k4.size() != dim || !detail::all_finite(k4)) {
        sol.ok = false;
        return sol;
      }

      // RK4 state update.
      for (std::size_t i = 0; i < dim; ++i) {
        x_next[i] = x_n[i] + (h / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
      }
      if (!detail::all_finite(x_next)) {
        sol.ok = false;
        return sol;
      }

      // Evaluate exact end-of-step derivative dx_next = f(t_np1, x_next, x_del(t_np1)).
      for (std::size_t j = 0; j < n_delays; ++j) {
        if (delays[j] == 0.0) {
          x_del[j] = x_next;
        } else if (!eval_delayed_state(t_np1 - delays[j], t_n, t_np1, x_n, dx_n,
                                       x_next, dx_trial, step_needs_picard, x_del[j])) {
          sol.ok = false;
          return sol;
        }
      }
      dx_next = rhs(t_np1, x_next, x_del);
      if (dx_next.size() != dim || !detail::all_finite(dx_next)) {
        sol.ok = false;
        return sol;
      }

      if (step_needs_picard) {
        ++sol.total_picard_iters;
        const double dx_diff = detail::vec_diff_inf_norm(x_next, x_trial);
        const double dd_diff = detail::vec_diff_inf_norm(dx_next, dx_trial);
        const double scale_x = 1.0 + detail::vec_inf_norm(x_next);
        const double scale_d = 1.0 + detail::vec_inf_norm(dx_next);
        last_res = std::max(dx_diff / scale_x, dd_diff / scale_d);
        x_trial = x_next;
        dx_trial = dx_next;
        if (iter > 0 && last_res <= picard_tol) {
          break;
        }
      }
    }

    if (step_needs_picard) {
      sol.max_picard_residual = std::max(sol.max_picard_residual, last_res);
    }

    sol.t.push_back(t_np1);
    sol.x.push_back(x_next);
    sol.dx.push_back(dx_next);
    sol.max_state_norm = std::max(sol.max_state_norm, detail::vec_l2_norm(x_next));
    ++sol.n_steps;
  }

  return sol;
}

// Constant-history convenience overload.
template <class RhsFn>
inline DdeSolution solve_dde(const DdeConfig& cfg,
                             RhsFn&& rhs,
                             const std::vector<double>& constant_history) {
  return solve_dde(
      cfg, std::forward<RhsFn>(rhs),
      [&constant_history](double /*s*/) -> std::vector<double> { return constant_history; });
}

// ============================================================================
// 2. Multi-Exponential Volterra Memory Solver (Exact Markovian Lifting + Direct)
// ============================================================================

struct ExponentialKernelMode {
  double weight = 0.0;  // w_m
  double tau = 1.0;     // decay time tau_m > 0
};

struct VolterraConfig {
  double t0 = 0.0;
  double t1 = 10.0;
  double dt = 0.01;
  std::vector<ExponentialKernelMode> modes;
  std::vector<std::vector<double>> initial_memory;  // optional z_m(t0) [mode][dim]
  int max_steps = 2000000;
};

struct VolterraSolution {
  bool ok = true;
  std::vector<double> t;
  std::vector<std::vector<double>> x;               // x[step][dim]
  std::vector<std::vector<double>> memory_term;     // sum_m w_m z_m(t) [step][dim]
  std::vector<std::vector<std::vector<double>>> z;  // auxiliary modes [step][mode][dim]
  int n_steps = 0;
  int n_substeps_per_step = 1;
  double dt_used = 0.0;
  double max_state_norm = 0.0;
};

// Solves:
//   dx/dt = f(t, x, u(t)) + int_{t0}^t sum_m w_m exp(-(t-s)/tau_m) g(x(s)) ds
// via exact Markovian auxiliary-state lifting:
//   dz_m/dt = g(x) - z_m / tau_m,  z_m(t0) = z_{m,0} (default 0)
//   dx/dt   = f(t, x, u(t)) + sum_m w_m z_m.
template <class FFunc, class GFunc, class UFunc>
inline VolterraSolution solve_volterra_memory(const VolterraConfig& cfg,
                                              const std::vector<double>& x0,
                                              FFunc&& f_fn,
                                              GFunc&& g_fn,
                                              UFunc&& u_fn) {
  VolterraSolution sol;
  const std::size_t dim = x0.size();
  if (dim == 0 || !detail::all_finite(x0) || !std::isfinite(cfg.t0) ||
      !std::isfinite(cfg.t1) || !std::isfinite(cfg.dt) || cfg.dt <= 0.0 ||
      cfg.t1 < cfg.t0) {
    sol.ok = false;
    return sol;
  }

  const std::size_t n_modes = cfg.modes.size();
  double min_tau = std::numeric_limits<double>::infinity();
  for (const auto& mode : cfg.modes) {
    if (!std::isfinite(mode.weight) || !std::isfinite(mode.tau) || mode.tau <= 0.0) {
      sol.ok = false;
      return sol;
    }
    min_tau = std::min(min_tau, mode.tau);
  }

  const double span = cfg.t1 - cfg.t0;
  const int max_steps = std::max(1, cfg.max_steps);
  const int n_steps = (span <= 0.0) ? 0 : static_cast<int>(std::ceil(span / cfg.dt - 1e-12));
  if (n_steps > max_steps) {
    sol.ok = false;
    return sol;
  }
  const double h_out = (n_steps > 0) ? (span / static_cast<double>(n_steps)) : 0.0;
  sol.dt_used = h_out;

  // Choose internal RK4 substeps so h_sub <= 0.25 * min_tau for stability of fast modes.
  int substeps = 1;
  if (n_steps > 0 && std::isfinite(min_tau) && h_out > 0.25 * min_tau) {
    substeps = std::min(1000, static_cast<int>(std::ceil(h_out / (0.25 * min_tau))));
  }
  sol.n_substeps_per_step = substeps;

  // Initialize auxiliary states z_m(t0).
  std::vector<std::vector<double>> z_cur(n_modes, std::vector<double>(dim, 0.0));
  for (std::size_t m = 0; m < std::min(n_modes, cfg.initial_memory.size()); ++m) {
    if (cfg.initial_memory[m].size() != dim || !detail::all_finite(cfg.initial_memory[m])) {
      sol.ok = false;
      return sol;
    }
    z_cur[m] = cfg.initial_memory[m];
  }

  auto compute_mem_sum = [&](const std::vector<std::vector<double>>& z_state) {
    std::vector<double> mem(dim, 0.0);
    for (std::size_t m = 0; m < n_modes; ++m) {
      const double w = cfg.modes[m].weight;
      for (std::size_t i = 0; i < dim; ++i) {
        mem[i] += w * z_state[m][i];
      }
    }
    return mem;
  };

  sol.t.reserve(static_cast<std::size_t>(n_steps) + 1);
  sol.x.reserve(static_cast<std::size_t>(n_steps) + 1);
  sol.memory_term.reserve(static_cast<std::size_t>(n_steps) + 1);
  sol.z.reserve(static_cast<std::size_t>(n_steps) + 1);

  std::vector<double> x_cur = x0;
  sol.t.push_back(cfg.t0);
  sol.x.push_back(x_cur);
  sol.memory_term.push_back(compute_mem_sum(z_cur));
  sol.z.push_back(z_cur);
  sol.max_state_norm = detail::vec_l2_norm(x_cur);

  if (n_steps == 0) return sol;

  // Pack (x, z_0, ..., z_{M-1}) into one flat state vector of size (1 + n_modes) * dim.
  const std::size_t total_dim = (1 + n_modes) * dim;
  std::vector<double> y(total_dim, 0.0);
  for (std::size_t i = 0; i < dim; ++i) y[i] = x_cur[i];
  for (std::size_t m = 0; m < n_modes; ++m) {
    for (std::size_t i = 0; i < dim; ++i) {
      y[(1 + m) * dim + i] = z_cur[m][i];
    }
  }

  std::vector<double> x_tmp(dim, 0.0);
  std::vector<double> k1(total_dim, 0.0), k2(total_dim, 0.0), k3(total_dim, 0.0),
      k4(total_dim, 0.0), y_stage(total_dim, 0.0);

  auto eval_lifted_rhs = [&](double t, const std::vector<double>& state,
                             std::vector<double>& deriv) -> bool {
    for (std::size_t i = 0; i < dim; ++i) x_tmp[i] = state[i];
    const auto u_val = u_fn(t);
    const std::vector<double> fx = f_fn(t, x_tmp, u_val);
    const std::vector<double> gx = g_fn(x_tmp);
    if (fx.size() != dim || gx.size() != dim ||
        !detail::all_finite(fx) || !detail::all_finite(gx)) {
      return false;
    }
    for (std::size_t i = 0; i < dim; ++i) {
      double mem = 0.0;
      for (std::size_t m = 0; m < n_modes; ++m) {
        mem += cfg.modes[m].weight * state[(1 + m) * dim + i];
      }
      deriv[i] = fx[i] + mem;
    }
    for (std::size_t m = 0; m < n_modes; ++m) {
      const double inv_tau = 1.0 / cfg.modes[m].tau;
      const std::size_t off = (1 + m) * dim;
      for (std::size_t i = 0; i < dim; ++i) {
        deriv[off + i] = gx[i] - inv_tau * state[off + i];
      }
    }
    return detail::all_finite(deriv);
  };

  for (int step = 0; step < n_steps; ++step) {
    const double t_start = sol.t.back();
    const double t_end = (step + 1 == n_steps)
                             ? cfg.t1
                             : (cfg.t0 + static_cast<double>(step + 1) * h_out);
    const double h_sub = (t_end - t_start) / static_cast<double>(substeps);

    for (int sub = 0; sub < substeps; ++sub) {
      const double ts = t_start + static_cast<double>(sub) * h_sub;
      if (!eval_lifted_rhs(ts, y, k1)) {
        sol.ok = false;
        return sol;
      }
      for (std::size_t i = 0; i < total_dim; ++i) y_stage[i] = y[i] + 0.5 * h_sub * k1[i];
      if (!eval_lifted_rhs(ts + 0.5 * h_sub, y_stage, k2)) {
        sol.ok = false;
        return sol;
      }
      for (std::size_t i = 0; i < total_dim; ++i) y_stage[i] = y[i] + 0.5 * h_sub * k2[i];
      if (!eval_lifted_rhs(ts + 0.5 * h_sub, y_stage, k3)) {
        sol.ok = false;
        return sol;
      }
      for (std::size_t i = 0; i < total_dim; ++i) y_stage[i] = y[i] + h_sub * k3[i];
      if (!eval_lifted_rhs(ts + h_sub, y_stage, k4)) {
        sol.ok = false;
        return sol;
      }
      for (std::size_t i = 0; i < total_dim; ++i) {
        y[i] += (h_sub / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
      }
      if (!detail::all_finite(y)) {
        sol.ok = false;
        return sol;
      }
    }

    for (std::size_t i = 0; i < dim; ++i) x_cur[i] = y[i];
    for (std::size_t m = 0; m < n_modes; ++m) {
      for (std::size_t i = 0; i < dim; ++i) {
        z_cur[m][i] = y[(1 + m) * dim + i];
      }
    }
    sol.t.push_back(t_end);
    sol.x.push_back(x_cur);
    sol.memory_term.push_back(compute_mem_sum(z_cur));
    sol.z.push_back(z_cur);
    sol.max_state_norm = std::max(sol.max_state_norm, detail::vec_l2_norm(x_cur));
    ++sol.n_steps;
  }

  return sol;
}

// Direct trapezoidal Volterra quadrature integrator (2nd-order predictor-corrector)
// for independent cross-checking of solve_volterra_memory (zero initial memory).
template <class FFunc, class GFunc, class UFunc>
inline VolterraSolution solve_volterra_direct_trapezoidal(const VolterraConfig& cfg,
                                                          const std::vector<double>& x0,
                                                          FFunc&& f_fn,
                                                          GFunc&& g_fn,
                                                          UFunc&& u_fn,
                                                          int corrector_iters = 3) {
  VolterraSolution sol;
  const std::size_t dim = x0.size();
  if (dim == 0 || !detail::all_finite(x0) || !std::isfinite(cfg.t0) ||
      !std::isfinite(cfg.t1) || !std::isfinite(cfg.dt) || cfg.dt <= 0.0 ||
      cfg.t1 < cfg.t0) {
    sol.ok = false;
    return sol;
  }
  for (const auto& mode : cfg.modes) {
    if (!std::isfinite(mode.weight) || !std::isfinite(mode.tau) || mode.tau <= 0.0) {
      sol.ok = false;
      return sol;
    }
  }
  const double span = cfg.t1 - cfg.t0;
  const int n_steps = (span <= 0.0) ? 0 : static_cast<int>(std::ceil(span / cfg.dt - 1e-12));
  if (n_steps > std::max(1, cfg.max_steps)) {
    sol.ok = false;
    return sol;
  }
  const double h = (n_steps > 0) ? (span / static_cast<double>(n_steps)) : 0.0;
  sol.dt_used = h;

  auto kernel_eval = [&](double delta) noexcept {
    double s = 0.0;
    for (const auto& mode : cfg.modes) {
      s += mode.weight * std::exp(-delta / mode.tau);
    }
    return s;
  };
  const double k0 = kernel_eval(0.0);

  // Precompute kernel weights K(j * h) for j = 0..n_steps.
  std::vector<double> k_tab(static_cast<std::size_t>(n_steps) + 1, 0.0);
  for (int j = 0; j <= n_steps; ++j) {
    k_tab[static_cast<std::size_t>(j)] = kernel_eval(static_cast<double>(j) * h);
  }

  sol.t.reserve(static_cast<std::size_t>(n_steps) + 1);
  sol.x.reserve(static_cast<std::size_t>(n_steps) + 1);
  sol.memory_term.reserve(static_cast<std::size_t>(n_steps) + 1);

  std::vector<std::vector<double>> g_hist;
  g_hist.reserve(static_cast<std::size_t>(n_steps) + 1);

  std::vector<double> g0 = g_fn(x0);
  if (g0.size() != dim || !detail::all_finite(g0)) {
    sol.ok = false;
    return sol;
  }
  sol.t.push_back(cfg.t0);
  sol.x.push_back(x0);
  sol.memory_term.push_back(std::vector<double>(dim, 0.0));
  g_hist.push_back(std::move(g0));
  sol.max_state_norm = detail::vec_l2_norm(x0);

  const int n_corr = std::max(1, corrector_iters);

  for (int n = 0; n < n_steps; ++n) {
    const double t_n = sol.t[static_cast<std::size_t>(n)];
    const double t_np1 = (n + 1 == n_steps)
                             ? cfg.t1
                             : (cfg.t0 + static_cast<double>(n + 1) * h);
    const std::vector<double>& x_n = sol.x[static_cast<std::size_t>(n)];
    const std::vector<double>& mem_n = sol.memory_term[static_cast<std::size_t>(n)];
    const std::vector<double> fn = f_fn(t_n, x_n, u_fn(t_n));
    if (fn.size() != dim || !detail::all_finite(fn)) {
      sol.ok = false;
      return sol;
    }

    // History part of integral at t_{n+1}: h * (0.5*K((n+1)h) g_0 + sum_{j=1}^n K((n+1-j)h) g_j).
    std::vector<double> hist_integral(dim, 0.0);
    for (int j = 0; j <= n; ++j) {
      const double w_j = (j == 0) ? 0.5 : 1.0;
      const double kw = h * w_j * k_tab[static_cast<std::size_t>(n + 1 - j)];
      const auto& gj = g_hist[static_cast<std::size_t>(j)];
      for (std::size_t i = 0; i < dim; ++i) {
        hist_integral[i] += kw * gj[i];
      }
    }

    // Explicit Euler predictor.
    std::vector<double> x_next(dim, 0.0);
    for (std::size_t i = 0; i < dim; ++i) {
      x_next[i] = x_n[i] + h * (fn[i] + mem_n[i]);
    }
    std::vector<double> mem_np1(dim, 0.0);
    std::vector<double> g_np1(dim, 0.0);

    // Implicit trapezoidal corrector iterations.
    const auto u_np1 = u_fn(t_np1);
    for (int it = 0; it < n_corr; ++it) {
      g_np1 = g_fn(x_next);
      const std::vector<double> f_np1 = f_fn(t_np1, x_next, u_np1);
      if (g_np1.size() != dim || f_np1.size() != dim ||
          !detail::all_finite(g_np1) || !detail::all_finite(f_np1)) {
        sol.ok = false;
        return sol;
      }
      for (std::size_t i = 0; i < dim; ++i) {
        mem_np1[i] = hist_integral[i] + 0.5 * h * k0 * g_np1[i];
        x_next[i] = x_n[i] + 0.5 * h * ((fn[i] + mem_n[i]) + (f_np1[i] + mem_np1[i]));
      }
      if (!detail::all_finite(x_next)) {
        sol.ok = false;
        return sol;
      }
    }
    g_np1 = g_fn(x_next);
    for (std::size_t i = 0; i < dim; ++i) {
      mem_np1[i] = hist_integral[i] + 0.5 * h * k0 * g_np1[i];
    }

    sol.t.push_back(t_np1);
    sol.x.push_back(std::move(x_next));
    sol.memory_term.push_back(std::move(mem_np1));
    g_hist.push_back(std::move(g_np1));
    sol.max_state_norm = std::max(sol.max_state_norm, detail::vec_l2_norm(sol.x.back()));
    ++sol.n_steps;
  }

  return sol;
}

// ============================================================================
// 3A. Exact Linear Mori-Zwanzig Projection for Partitioned System (A, B, C, D)
// ============================================================================

struct LinearMoriZwanzigConfig {
  std::vector<std::vector<double>> A;  // n_s x n_s (slow -> slow)
  std::vector<std::vector<double>> B;  // n_s x n_f (fast -> slow)
  std::vector<std::vector<double>> C;  // n_f x n_s (slow -> fast)
  std::vector<std::vector<double>> D;  // n_f x n_f (fast -> fast, Hurwitz)
  std::vector<double> tau_grid;        // lag points tau >= 0 at which to evaluate K(tau)
};

struct LinearMoriZwanzigReport {
  bool ok = true;
  bool fast_block_hurwitz = false;
  int n_slow = 0;
  int n_fast = 0;
  double max_fast_real_eigenvalue = 0.0;
  std::vector<double> tau_grid;
  // Exact memory kernel K(tau) = B * exp(D * tau) * C for each tau in tau_grid.
  std::vector<std::vector<std::vector<double>>> kernel_samples;
  // Exact integral memory weight M_0 = int_0^inf K(tau) dtau = -B D^-1 C.
  std::vector<std::vector<double>> integral_weight_M0;
  // First kernel moment M_1 = int_0^inf tau K(tau) dtau = B D^-2 C.
  std::vector<std::vector<double>> first_moment_M1;
  // Adiabatic-elimination effective drift A_eff = A + M_0 = A - B D^-1 C.
  std::vector<std::vector<double>> adiabatic_drift_A_eff;
  // Mean memory time tau_mem = ||M_1||_F / ||M_0||_F (when Hurwitz & ||M_0||_F > 0).
  double tau_mem = 0.0;
  // Adiabatic elimination residual: max_{tau in grid} ||Phi_exact(tau) - exp(A_eff tau)||_F
  // where Phi_exact(tau) = [exp(L tau)]_{xx} - [exp(L tau)]_{xy} D^-1 C is the exact slow
  // propagator from the adiabatic manifold y(0) = -D^-1 C x(0).
  double adiabatic_elimination_residual = 0.0;
  double adiabatic_elimination_rel_residual = 0.0;
  double kernel_frobenius_t0 = 0.0;
};

inline LinearMoriZwanzigReport extract_mori_zwanzig_kernel(const LinearMoriZwanzigConfig& cfg) {
  LinearMoriZwanzigReport rep;
  const std::size_t ns = cfg.A.size();
  const std::size_t nf = cfg.D.size();
  if (ns == 0 || nf == 0 || cfg.B.size() != ns || cfg.C.size() != nf) {
    rep.ok = false;
    return rep;
  }
  for (const auto& r : cfg.A) {
    if (r.size() != ns || !detail::all_finite(r)) { rep.ok = false; return rep; }
  }
  for (const auto& r : cfg.B) {
    if (r.size() != nf || !detail::all_finite(r)) { rep.ok = false; return rep; }
  }
  for (const auto& r : cfg.C) {
    if (r.size() != ns || !detail::all_finite(r)) { rep.ok = false; return rep; }
  }
  for (const auto& r : cfg.D) {
    if (r.size() != nf || !detail::all_finite(r)) { rep.ok = false; return rep; }
  }

  rep.n_slow = static_cast<int>(ns);
  rep.n_fast = static_cast<int>(nf);

  const calx::linalg::Matrix D_mat = detail::to_calx_matrix(cfg.D);
  try {
    const auto eigs = calx::linalg::eigenvalues(D_mat);
    double max_re = -std::numeric_limits<double>::infinity();
    for (const auto& ev : eigs) {
      max_re = std::max(max_re, ev.real());
    }
    rep.max_fast_real_eigenvalue = max_re;
    rep.fast_block_hurwitz = (max_re < -1e-12);
  } catch (...) {
    rep.ok = false;
    return rep;
  }

  // Solve D * X1 = C  => X1 = D^-1 C, and M_0 = -B D^-1 C.
  std::vector<std::vector<double>> DinvC;
  if (!detail::solve_rect_system(D_mat, cfg.C, DinvC)) {
    rep.ok = false;
    return rep;
  }
  const auto BDinvC = detail::rect_mul(cfg.B, DinvC);
  rep.integral_weight_M0.assign(ns, std::vector<double>(ns, 0.0));
  for (std::size_t i = 0; i < ns; ++i) {
    for (std::size_t j = 0; j < ns; ++j) {
      rep.integral_weight_M0[i][j] = -BDinvC[i][j];
    }
  }
  rep.adiabatic_drift_A_eff = detail::rect_add(cfg.A, rep.integral_weight_M0, 1.0);

  // Solve D * X2 = DinvC => X2 = D^-2 C, and M_1 = B D^-2 C.
  std::vector<std::vector<double>> Dinv2C;
  if (detail::solve_rect_system(D_mat, DinvC, Dinv2C)) {
    rep.first_moment_M1 = detail::rect_mul(cfg.B, Dinv2C);
  } else {
    rep.first_moment_M1.assign(ns, std::vector<double>(ns, 0.0));
  }

  const double m0_norm = detail::rect_frobenius_norm(rep.integral_weight_M0);
  const double m1_norm = detail::rect_frobenius_norm(rep.first_moment_M1);
  if (rep.fast_block_hurwitz && m0_norm > 1e-15) {
    rep.tau_mem = m1_norm / m0_norm;
  } else {
    rep.tau_mem = 0.0;
  }

  // Build default tau_grid if empty.
  std::vector<double> taus = cfg.tau_grid;
  if (taus.empty()) {
    const double t_scale = (rep.tau_mem > 1e-9) ? (5.0 * rep.tau_mem) : 5.0;
    taus.resize(21);
    for (std::size_t i = 0; i < taus.size(); ++i) {
      taus[i] = t_scale * static_cast<double>(i) / 20.0;
    }
  }
  for (double tau : taus) {
    if (!std::isfinite(tau) || tau < 0.0) {
      rep.ok = false;
      return rep;
    }
  }
  rep.tau_grid = taus;

  // Assemble full block matrix L = [[A, B], [C, D]] and A_eff matrix for residual audit.
  const std::size_t n_tot = ns + nf;
  calx::linalg::Matrix L_mat(n_tot);
  for (std::size_t i = 0; i < ns; ++i) {
    for (std::size_t j = 0; j < ns; ++j) L_mat(i, j) = cfg.A[i][j];
    for (std::size_t j = 0; j < nf; ++j) L_mat(i, ns + j) = cfg.B[i][j];
  }
  for (std::size_t i = 0; i < nf; ++i) {
    for (std::size_t j = 0; j < ns; ++j) L_mat(ns + i, j) = cfg.C[i][j];
    for (std::size_t j = 0; j < nf; ++j) L_mat(ns + i, ns + j) = cfg.D[i][j];
  }
  const calx::linalg::Matrix Aeff_mat = detail::to_calx_matrix(rep.adiabatic_drift_A_eff);

  rep.kernel_samples.reserve(taus.size());
  double max_ad_err = 0.0;
  double max_ref_norm = 0.0;

  for (double tau : taus) {
    calx::linalg::Matrix expDt;
    calx::linalg::Matrix expLt;
    calx::linalg::Matrix expAefft;
    try {
      expDt = calx::linalg::expm(tau * D_mat);
      expLt = calx::linalg::expm(tau * L_mat);
      expAefft = calx::linalg::expm(tau * Aeff_mat);
    } catch (...) {
      rep.ok = false;
      return rep;
    }

    // K(tau) = B * exp(D * tau) * C.
    const auto K_tau = detail::rect_mul(detail::rect_mul(cfg.B, detail::from_calx_matrix(expDt)),
                                        cfg.C);
    rep.kernel_samples.push_back(K_tau);

    // Exact slow propagator starting from adiabatic manifold y(0) = -D^-1 C x(0):
    //   Phi_exact(tau) = [exp(L tau)]_{xx} - [exp(L tau)]_{xy} (D^-1 C).
    std::vector<std::vector<double>> E_xx(ns, std::vector<double>(ns, 0.0));
    std::vector<std::vector<double>> E_xy(ns, std::vector<double>(nf, 0.0));
    for (std::size_t i = 0; i < ns; ++i) {
      for (std::size_t j = 0; j < ns; ++j) E_xx[i][j] = expLt(i, j);
      for (std::size_t j = 0; j < nf; ++j) E_xy[i][j] = expLt(i, ns + j);
    }
    const auto corr = detail::rect_mul(E_xy, DinvC);
    double diff_sq = 0.0;
    double ref_sq = 0.0;
    for (std::size_t i = 0; i < ns; ++i) {
      for (std::size_t j = 0; j < ns; ++j) {
        const double phi_ex = E_xx[i][j] - corr[i][j];
        const double phi_ad = expAefft(i, j);
        const double d = phi_ex - phi_ad;
        diff_sq += d * d;
        ref_sq += phi_ex * phi_ex;
      }
    }
    max_ad_err = std::max(max_ad_err, std::sqrt(diff_sq));
    max_ref_norm = std::max(max_ref_norm, std::sqrt(ref_sq));
  }

  rep.adiabatic_elimination_residual = max_ad_err;
  rep.adiabatic_elimination_rel_residual =
      (max_ref_norm > 1e-15) ? (max_ad_err / max_ref_norm) : max_ad_err;

  const auto K0 = detail::rect_mul(cfg.B, cfg.C);
  rep.kernel_frobenius_t0 = detail::rect_frobenius_norm(K0);

  return rep;
}

// ============================================================================
// 3B. Empirical Volterra GLE Kernel Deconvolution from Observed Time Series
// ============================================================================

struct EmpiricalGleConfig {
  double dt = 0.01;
  int max_lag = 40;
  double tikhonov_lambda = 1e-3;    // dimensionless L2 ridge regularization on normalized M
  double smoothness_lambda = 5e-3;  // dimensionless 1st-difference smoothness penalty on K
};

struct EmpiricalGleReport {
  bool ok = true;
  int n_samples = 0;
  int max_lag = 0;
  double dt = 0.0;
  double mean_x = 0.0;
  double variance_x = 0.0;
  double omega = 0.0;                    // Markovian frequency Omega = dC/dt(0+) / C(0)
  double forcing_coeff = 0.0;            // linear forcing susceptibility beta (if u supplied)
  std::vector<double> tau_grid;          // tau_0 = 0, ..., tau_L = L * dt
  std::vector<double> autocovariance;    // C(0..L)
  std::vector<double> autocorrelation;   // rho(0..L) = C(k) / C(0)
  std::vector<double> dC_dt;             // numerical derivative dC/dt(0..L)
  std::vector<double> kernel;            // deconvolved GLE kernel K(tau_0..tau_L)
  std::vector<double> orthogonal_noise;  // residual F(t_n) = dx/dt - Omega x - beta u + K*x
  std::vector<double> fdt_noise_cov;     // empirical <F(t+tau) F(t)> for tau_0..tau_L
  double memory_integral = 0.0;          // int_0^{tau_L} K(tau) dtau
  double tau_mem = 0.0;                  // int tau |K(tau)| dtau / int |K(tau)| dtau
  double volterra_fit_rel_error = 0.0;   // ||M K - r|| / ||r||
  double orthogonality_residual = 0.0;   // max_{k<=L} |<F(t+k) x(t)>| / sqrt(Var(F) Var(x))
  double fdt_relative_error = 0.0;       // 2nd FDT discrepancy on lags 1..L/2
  double fdt_correlation = 0.0;          // Pearson correlation between C_F(k)/C(0) and K(k)
  double non_markovianity_index = 0.0;   // eta_NM in [0, 1]
};

inline EmpiricalGleReport extract_mori_zwanzig_kernel(
    const std::vector<double>& x_series,
    const EmpiricalGleConfig& cfg,
    const std::vector<double>& forcing_u = {}) {
  EmpiricalGleReport rep;
  const std::size_t N = x_series.size();
  if (N < 16 || !std::isfinite(cfg.dt) || cfg.dt <= 0.0 || !detail::all_finite(x_series)) {
    rep.ok = false;
    return rep;
  }
  const bool has_forcing = !forcing_u.empty();
  if (has_forcing && (forcing_u.size() != N || !detail::all_finite(forcing_u))) {
    rep.ok = false;
    return rep;
  }

  const int L = std::clamp(cfg.max_lag, 2, static_cast<int>(N / 3) - 2);
  if (L < 2) {
    rep.ok = false;
    return rep;
  }
  const double dt = cfg.dt;
  rep.n_samples = static_cast<int>(N);
  rep.max_lag = L;
  rep.dt = dt;

  // 1. Center x (and optional forcing u).
  double sum_x = 0.0;
  for (double v : x_series) sum_x += v;
  const double mean_x = sum_x / static_cast<double>(N);
  rep.mean_x = mean_x;

  std::vector<double> xc(N, 0.0);
  double var_x = 0.0;
  for (std::size_t n = 0; n < N; ++n) {
    xc[n] = x_series[n] - mean_x;
    var_x += xc[n] * xc[n];
  }
  var_x /= static_cast<double>(N);
  rep.variance_x = var_x;
  if (var_x <= 1e-24) {
    rep.ok = false;
    return rep;
  }

  std::vector<double> uc;
  double var_u = 0.0;
  if (has_forcing) {
    double sum_u = 0.0;
    for (double v : forcing_u) sum_u += v;
    const double mean_u = sum_u / static_cast<double>(N);
    uc.assign(N, 0.0);
    for (std::size_t n = 0; n < N; ++n) {
      uc[n] = forcing_u[n] - mean_u;
      var_u += uc[n] * uc[n];
    }
    var_u /= static_cast<double>(N);
  }

  // 2. Compute empirical autocovariance C(0..L+2) and cross-covariance C_ux(0..L+1).
  const std::size_t n_cov = static_cast<std::size_t>(L) + 3;
  std::vector<double> C_ext(n_cov, 0.0);
  std::vector<double> C_ux(static_cast<std::size_t>(L) + 2, 0.0);
  for (std::size_t k = 0; k < n_cov; ++k) {
    const std::size_t cnt = N - k;
    double acc = 0.0;
    for (std::size_t n = 0; n < cnt; ++n) {
      acc += xc[n + k] * xc[n];
    }
    C_ext[k] = acc / static_cast<double>(cnt);
    if (has_forcing && k < C_ux.size()) {
      double acc_u = 0.0;
      for (std::size_t n = 0; n < cnt; ++n) {
        acc_u += uc[n + k] * xc[n];
      }
      C_ux[k] = acc_u / static_cast<double>(cnt);
    }
  }

  // Numerical derivative of x(t) (2nd-order central interior, 2nd-order one-sided ends).
  std::vector<double> dxdt(N, 0.0);
  dxdt[0] = (-3.0 * xc[0] + 4.0 * xc[1] - xc[2]) / (2.0 * dt);
  for (std::size_t n = 1; n + 1 < N; ++n) {
    dxdt[n] = (xc[n + 1] - xc[n - 1]) / (2.0 * dt);
  }
  dxdt[N - 1] = (3.0 * xc[N - 1] - 4.0 * xc[N - 2] + xc[N - 3]) / (2.0 * dt);

  // If non-constant forcing u is present, estimate beta by 2-variable OLS of dx/dt on (x, u).
  double beta = 0.0;
  if (has_forcing && var_u > 1e-24) {
    double s_xx = 0.0, s_xu = 0.0, s_uu = 0.0, s_xd = 0.0, s_ud = 0.0;
    for (std::size_t n = 1; n + 1 < N; ++n) {
      s_xx += xc[n] * xc[n];
      s_xu += xc[n] * uc[n];
      s_uu += uc[n] * uc[n];
      s_xd += xc[n] * dxdt[n];
      s_ud += uc[n] * dxdt[n];
    }
    const double det = s_xx * s_uu - s_xu * s_xu;
    if (std::fabs(det) > 1e-18 * (s_xx * s_uu + 1.0)) {
      beta = (s_xx * s_ud - s_xu * s_xd) / det;
    }
  }
  rep.forcing_coeff = beta;

  // 3. Populate C(0..L), rho(0..L), and 2nd-order derivative dC/dt(0..L).
  const std::size_t Lp1 = static_cast<std::size_t>(L) + 1;
  rep.tau_grid.resize(Lp1);
  rep.autocovariance.resize(Lp1);
  rep.autocorrelation.resize(Lp1);
  rep.dC_dt.resize(Lp1);
  for (std::size_t k = 0; k < Lp1; ++k) {
    rep.tau_grid[k] = static_cast<double>(k) * dt;
    rep.autocovariance[k] = C_ext[k];
    rep.autocorrelation[k] = C_ext[k] / C_ext[0];
  }
  rep.dC_dt[0] = (-3.0 * C_ext[0] + 4.0 * C_ext[1] - C_ext[2]) / (2.0 * dt);
  for (std::size_t k = 1; k < Lp1; ++k) {
    rep.dC_dt[k] = (C_ext[k + 1] - C_ext[k - 1]) / (2.0 * dt);
  }

  // Frequency Omega = (dC/dt(0+) - beta C_ux(0)) / C(0).
  const double omega = (rep.dC_dt[0] - (has_forcing ? beta * C_ux[0] : 0.0)) / C_ext[0];
  rep.omega = omega;

  // 4. Assemble dimensionless Volterra matrix M (L x (L+1)) and RHS r (L):
  //    For k = 1..L:
  //      sum_{j=0}^k w_j^(k) rho(k - j) K(j) = (Omega rho(k) + beta C_ux(k)/C(0) - d rho/dt(k)) / dt.
  std::vector<std::vector<double>> M(static_cast<std::size_t>(L), std::vector<double>(Lp1, 0.0));
  std::vector<double> rhs(static_cast<std::size_t>(L), 0.0);
  for (int k = 1; k <= L; ++k) {
    const std::size_t row = static_cast<std::size_t>(k - 1);
    M[row][0] = 0.5 * rep.autocorrelation[static_cast<std::size_t>(k)];
    for (int j = 1; j < k; ++j) {
      M[row][static_cast<std::size_t>(j)] =
          rep.autocorrelation[static_cast<std::size_t>(k - j)];
    }
    M[row][static_cast<std::size_t>(k)] = 0.5 * rep.autocorrelation[0];

    const double forcing_term = has_forcing ? (beta * C_ux[static_cast<std::size_t>(k)] / C_ext[0]) : 0.0;
    rhs[row] = (omega * rep.autocorrelation[static_cast<std::size_t>(k)] + forcing_term -
                rep.dC_dt[static_cast<std::size_t>(k)] / C_ext[0]) / dt;
  }

  // Normal equations: (M^T M + reg * I + smooth * D1^T D1) K = M^T rhs.
  calx::linalg::Matrix AtA(Lp1);
  std::vector<double> Atr(Lp1, 0.0);
  for (std::size_t row = 0; row < static_cast<std::size_t>(L); ++row) {
    const double r_val = rhs[row];
    for (std::size_t i = 0; i <= row + 1; ++i) {
      const double m_ri = M[row][i];
      if (m_ri == 0.0) continue;
      Atr[i] += m_ri * r_val;
      for (std::size_t j = 0; j <= i; ++j) {
        AtA(i, j) += m_ri * M[row][j];
      }
    }
  }
  for (std::size_t i = 0; i < Lp1; ++i) {
    for (std::size_t j = i + 1; j < Lp1; ++j) {
      AtA(i, j) = AtA(j, i);
    }
  }

  double avg_diag = 0.0;
  for (std::size_t i = 0; i < Lp1; ++i) avg_diag += AtA(i, i);
  avg_diag = std::max(avg_diag / static_cast<double>(Lp1), 1e-12);

  const double reg = detail::nonneg_or(cfg.tikhonov_lambda, 1e-3) * avg_diag;
  const double smooth = detail::nonneg_or(cfg.smoothness_lambda, 5e-3) * avg_diag;

  for (std::size_t i = 0; i < Lp1; ++i) {
    AtA(i, i) += std::max(reg, 1e-12 * avg_diag);
  }
  if (smooth > 0.0) {
    for (std::size_t i = 0; i + 1 < Lp1; ++i) {
      AtA(i, i) += smooth;
      AtA(i + 1, i + 1) += smooth;
      AtA(i, i + 1) -= smooth;
      AtA(i + 1, i) -= smooth;
    }
  }

  const auto chol = calx::linalg::cholesky(AtA);
  if (!chol.positive_definite) {
    rep.ok = false;
    return rep;
  }
  rep.kernel = calx::linalg::cholesky_solve(chol, Atr);

  // Volterra equation residual ||M K - r|| / ||r||.
  double res_sq = 0.0, rhs_sq = 0.0;
  for (std::size_t row = 0; row < static_cast<std::size_t>(L); ++row) {
    double pred = 0.0;
    for (std::size_t j = 0; j <= row + 1; ++j) pred += M[row][j] * rep.kernel[j];
    const double d = pred - rhs[row];
    res_sq += d * d;
    rhs_sq += rhs[row] * rhs[row];
  }
  rep.volterra_fit_rel_error = std::sqrt(res_sq) / (std::sqrt(rhs_sq) + 1e-15);

  // 5. Kernel integral and mean memory time tau_mem.
  double m0 = 0.0;
  double abs_m0 = 0.0;
  double abs_m1 = 0.0;
  for (std::size_t j = 0; j < Lp1; ++j) {
    const double w = (j == 0 || j + 1 == Lp1) ? 0.5 : 1.0;
    m0 += w * rep.kernel[j] * dt;
    abs_m0 += w * std::fabs(rep.kernel[j]) * dt;
    abs_m1 += w * rep.tau_grid[j] * std::fabs(rep.kernel[j]) * dt;
  }
  rep.memory_integral = m0;
  rep.tau_mem = (abs_m0 > 1e-15) ? (abs_m1 / abs_m0) : 0.0;

  // 6. Reconstruct memory convolution I_mem(t_n) and orthogonal noise residual F(t_n).
  rep.orthogonal_noise.assign(N, 0.0);
  double mem_energy = 0.0;
  double markov_energy = 0.0;
  double deriv_energy = 0.0;
  std::size_t n_valid = 0;

  for (std::size_t n = 0; n < N; ++n) {
    const std::size_t j_max = std::min(n, static_cast<std::size_t>(L));
    double conv = 0.0;
    if (j_max > 0) {
      for (std::size_t j = 0; j <= j_max; ++j) {
        const double w = (j == 0 || j == j_max) ? 0.5 : 1.0;
        conv += w * rep.kernel[j] * xc[n - j] * dt;
      }
    }
    const double f_val = dxdt[n] - omega * xc[n] - (has_forcing ? beta * uc[n] : 0.0) + conv;
    rep.orthogonal_noise[n] = f_val;
    if (n >= static_cast<std::size_t>(L) && n + 1 < N) {
      mem_energy += conv * conv;
      markov_energy += (omega * xc[n]) * (omega * xc[n]);
      deriv_energy += dxdt[n] * dxdt[n];
      ++n_valid;
    }
  }

  // Non-Markovianity index eta_NM in [0, 1].
  if (n_valid > 0) {
    const double rms_mem = std::sqrt(mem_energy / static_cast<double>(n_valid));
    const double rms_markov = std::sqrt(markov_energy / static_cast<double>(n_valid));
    const double rms_deriv = std::sqrt(deriv_energy / static_cast<double>(n_valid));
    const double denom = rms_mem + rms_markov + 1e-12 * rms_deriv + 1e-15;
    rep.non_markovianity_index = std::clamp(rms_mem / denom, 0.0, 1.0);
  }

  // 7. Mori-Zwanzig orthogonality check <F_MZ(t+tau | t) x(t)> = 0 and
  //    2nd FDT check <F_stat(t+tau) F_stat(t)> / C(0) vs K(tau).
  const std::size_t n_start = static_cast<std::size_t>(L);
  const std::size_t n_end = (N > 1) ? (N - 1) : N;
  double mean_f = 0.0;
  std::size_t count_f = 0;
  for (std::size_t n = n_start; n < n_end; ++n) {
    mean_f += rep.orthogonal_noise[n];
    ++count_f;
  }
  mean_f = (count_f > 0) ? (mean_f / static_cast<double>(count_f)) : 0.0;

  rep.fdt_noise_cov.assign(Lp1, 0.0);
  for (std::size_t k = 0; k < Lp1; ++k) {
    if (n_start + k >= n_end) break;
    const std::size_t cnt = n_end - (n_start + k);
    double acc_ff = 0.0;
    for (std::size_t n = n_start; n + k < n_end; ++n) {
      const double fn_k = rep.orthogonal_noise[n + k] - mean_f;
      const double fn_0 = rep.orthogonal_noise[n] - mean_f;
      acc_ff += fn_k * fn_0;
    }
    rep.fdt_noise_cov[k] = acc_ff / static_cast<double>(cnt);
  }

  // Exact Mori-Zwanzig projection orthogonality:
  //   <F_MZ(t + tau_k | t) x(t)> = dC/dt(k) - Omega C(k) - beta C_ux(k)
  //                                + sum_{j=0}^k w_j K(j) C(k-j) dt,
  // normalized by sqrt(Var(dx/dt) * Var(x)).
  double var_dx = 0.0;
  for (std::size_t n = 1; n + 1 < N; ++n) var_dx += dxdt[n] * dxdt[n];
  var_dx /= static_cast<double>(std::max<std::size_t>(1, N - 2));
  const double orth_denom = std::sqrt(std::max(0.0, var_dx * var_x)) + 1e-15;
  double max_orth = 0.0;
  for (int k = 1; k <= L; ++k) {
    double mem_cov = 0.0;
    for (int j = 0; j <= k; ++j) {
      const double w = (j == 0 || j == k) ? 0.5 : 1.0;
      mem_cov += w * rep.kernel[static_cast<std::size_t>(j)] *
                 rep.autocovariance[static_cast<std::size_t>(k - j)] * dt;
    }
    const double f_cov = rep.dC_dt[static_cast<std::size_t>(k)] -
                         omega * rep.autocovariance[static_cast<std::size_t>(k)] -
                         (has_forcing ? beta * C_ux[static_cast<std::size_t>(k)] : 0.0) +
                         mem_cov;
    max_orth = std::max(max_orth, std::fabs(f_cov) / orth_denom);
  }
  rep.orthogonality_residual = max_orth;

  // Compare C_F(k) / C(0) against K(k) over lags k = 1 .. L_fdt (skip k=0 white-noise spike).
  const std::size_t L_fdt = std::max<std::size_t>(2, static_cast<std::size_t>(L) / 2);
  double fdt_diff_sq = 0.0;
  double fdt_ref_sq = 0.0;
  double mean_a = 0.0, mean_b = 0.0;
  for (std::size_t k = 1; k <= L_fdt; ++k) {
    const double a = rep.fdt_noise_cov[k] / C_ext[0];
    const double b = rep.kernel[k];
    fdt_diff_sq += (a - b) * (a - b);
    fdt_ref_sq += b * b;
    mean_a += a;
    mean_b += b;
  }
  rep.fdt_relative_error = std::sqrt(fdt_diff_sq) / (std::sqrt(fdt_ref_sq) + 1e-12);
  mean_a /= static_cast<double>(L_fdt);
  mean_b /= static_cast<double>(L_fdt);
  double cov_ab = 0.0, va = 0.0, vb = 0.0;
  for (std::size_t k = 1; k <= L_fdt; ++k) {
    const double da = rep.fdt_noise_cov[k] / C_ext[0] - mean_a;
    const double db = rep.kernel[k] - mean_b;
    cov_ab += da * db;
    va += da * da;
    vb += db * db;
  }
  rep.fdt_correlation = (va > 1e-24 && vb > 1e-24) ? (cov_ab / std::sqrt(va * vb)) : 0.0;

  return rep;
}

}  // namespace klimax::memory
