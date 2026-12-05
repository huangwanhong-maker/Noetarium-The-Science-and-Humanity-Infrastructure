// Ecological Communities & Metapopulations: Levins Metapopulation Equilibrium
// p* = 1 - e/c, Hanski-Ovaskainen Metapopulation Capacity (Perron Root),
// Generalized Lotka-Volterra (GLV) Community Integrator with Exact Interior
// Equilibrium, May (1972) / Allesina-Tang (2012) Stability Bounds, and
// Declared Random-Walk Naive Baseline (Ward et al. 2014).
//
// Module: ecology::communities (ADR 0213).
// Strictly pure header-only C++20 reusing calx::linalg.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ecology::communities {

// 1. Levins (1969) metapopulation: dp/dt = c * p * (1 - p) - e * p
// Exact non-trivial equilibrium p* = max(0, 1 - e / c), stable iff c > e.
inline double levins_equilibrium(double colonization_c, double extinction_e) noexcept {
  if (!std::isfinite(colonization_c) || !std::isfinite(extinction_e) ||
      colonization_c <= 0.0 || extinction_e < 0.0) {
    return 0.0;
  }
  return (colonization_c > extinction_e) ? (1.0 - extinction_e / colonization_c) : 0.0;
}

// 2. Hanski & Ovaskainen (2000) Metapopulation Capacity lambda_M:
// Leading (Perron-Frobenius) eigenvalue of symmetric non-negative landscape matrix M,
// where M_{ij} = exp(-alpha * d_{ij}) * A_i * A_j for i != j and M_{ii} = 0.
// Persistence threshold: lambda_M > e / c.
struct MetapopulationCapacity {
  bool valid = false;
  double lambda_M = 0.0;
  std::vector<double> patch_weights; // Leading eigenvector squared (patch contributions)
};

inline MetapopulationCapacity metapopulation_capacity(const std::vector<double>& areas,
                                                      const std::vector<double>& dist_matrix,
                                                      double alpha_dispersal) {
  MetapopulationCapacity out;
  const std::size_t n = areas.size();
  if (n == 0 || dist_matrix.size() != n * n || !std::isfinite(alpha_dispersal) || alpha_dispersal < 0.0) {
    return out;
  }
  calx::linalg::Matrix M(n);
  for (std::size_t i = 0; i < n; ++i) {
    if (!std::isfinite(areas[i]) || areas[i] < 0.0) return out;
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) {
        M(i, j) = 0.0;
      } else {
        const double d = dist_matrix[i * n + j];
        if (!std::isfinite(d) || d < 0.0) return out;
        M(i, j) = std::exp(-alpha_dispersal * d) * areas[i] * areas[j];
      }
    }
  }
  const auto eig = calx::linalg::symmetric_eigen(M);
  std::size_t best = 0;
  for (std::size_t i = 1; i < n; ++i) {
    if (eig.values[i] > eig.values[best]) best = i;
  }
  out.lambda_M = std::max(0.0, eig.values[best]);
  out.patch_weights.resize(n);
  double wsum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double v = eig.vectors(i, best);
    out.patch_weights[i] = v * v;
    wsum += out.patch_weights[i];
  }
  if (wsum > 0.0) {
    for (double& w : out.patch_weights) w /= wsum;
  }
  out.valid = true;
  return out;
}

// 3. Generalized Lotka-Volterra: dx_i/dt = x_i * (r_i + sum_j A_{ij} x_j)
struct GlvSystem {
  std::size_t S = 0;
  std::vector<double> r; // intrinsic growth rates (size S)
  std::vector<double> A; // interaction matrix row-major S x S
};

struct GlvEquilibrium {
  bool feasible = false; // All x*_i > 0
  std::vector<double> x_star;
};

inline GlvEquilibrium glv_interior_equilibrium(const GlvSystem& sys) {
  GlvEquilibrium out;
  const std::size_t S = sys.S;
  if (S == 0 || sys.r.size() != S || sys.A.size() != S * S) return out;
  calx::linalg::Rectangular M(S, S);
  std::vector<double> rhs(S, 0.0);
  for (std::size_t i = 0; i < S; ++i) {
    rhs[i] = -sys.r[i];
    for (std::size_t j = 0; j < S; ++j) M(i, j) = sys.A[i * S + j];
  }
  const auto qrf = calx::linalg::qr(M);
  if (qrf.rank < S) return out;
  const auto x = calx::linalg::least_squares(qrf, rhs);
  out.x_star.resize(S);
  out.feasible = true;
  for (std::size_t i = 0; i < S; ++i) {
    out.x_star[i] = x[i];
    if (!std::isfinite(x[i]) || x[i] <= 0.0) out.feasible = false;
  }
  return out;
}

inline std::vector<std::vector<double>> simulate_glv(const GlvSystem& sys,
                                                     const std::vector<double>& x0,
                                                     double dt,
                                                     std::size_t n_steps) {
  std::vector<std::vector<double>> traj;
  const std::size_t S = sys.S;
  if (S == 0 || x0.size() != S || sys.r.size() != S || sys.A.size() != S * S || dt <= 0.0) {
    return traj;
  }
  traj.reserve(n_steps + 1);
  std::vector<double> x = x0;
  traj.push_back(x);

  auto rhs = [&](const std::vector<double>& st) {
    std::vector<double> dx(S, 0.0);
    for (std::size_t i = 0; i < S; ++i) {
      double acc = sys.r[i];
      for (std::size_t j = 0; j < S; ++j) acc += sys.A[i * S + j] * st[j];
      dx[i] = st[i] * acc;
    }
    return dx;
  };

  for (std::size_t step = 0; step < n_steps; ++step) {
    const auto k1 = rhs(x);
    std::vector<double> tmp(S);
    for (std::size_t i = 0; i < S; ++i) tmp[i] = std::max(0.0, x[i] + 0.5 * dt * k1[i]);
    const auto k2 = rhs(tmp);
    for (std::size_t i = 0; i < S; ++i) tmp[i] = std::max(0.0, x[i] + 0.5 * dt * k2[i]);
    const auto k3 = rhs(tmp);
    for (std::size_t i = 0; i < S; ++i) tmp[i] = std::max(0.0, x[i] + dt * k3[i]);
    const auto k4 = rhs(tmp);
    for (std::size_t i = 0; i < S; ++i) {
      x[i] = std::max(0.0, x[i] + (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]));
    }
    traj.push_back(x);
  }
  return traj;
}

// 4. May (1972) & Allesina-Tang (2012) community stability bounds:
// Random:           sigma * sqrt(S * C) < d
// Predator-prey:    sigma * sqrt(S * C) * (1 - 2/pi) < d (asymptotic half-normal correlation bound)
struct StabilityBounds {
  double may_complexity = 0.0;        // sigma * sqrt(S * C)
  bool may_stable = false;            // may_complexity < d
  double predator_prey_radius = 0.0;  // sigma * sqrt(S * C) * (1 - 2/pi)
  bool predator_prey_stable = false;
};

inline StabilityBounds random_matrix_stability(std::size_t S, double connectance_C,
                                               double sigma, double self_damping_d) noexcept {
  StabilityBounds b;
  if (S == 0 || connectance_C < 0.0 || connectance_C > 1.0 || sigma < 0.0 || self_damping_d <= 0.0) {
    return b;
  }
  b.may_complexity = sigma * std::sqrt(static_cast<double>(S) * connectance_C);
  b.may_stable = (b.may_complexity < self_damping_d);
  constexpr double kPi = 3.14159265358979323846;
  b.predator_prey_radius = b.may_complexity * (1.0 - 2.0 / kPi);
  b.predator_prey_stable = (b.predator_prey_radius < self_damping_d);
  return b;
}

// 5. Declared Naive Random-Walk Forecast Baseline (Ward et al. 2014):
// Computes one-step-ahead RMSE of a candidate forecast series vs. naive persistence x_hat(t) = x(t-1).
struct ForecastComparison {
  double model_rmse = 0.0;
  double naive_rw_rmse = 0.0;
  double skill_vs_rw = 0.0; // 1 - (model_rmse / naive_rw_rmse)^2
};

inline ForecastComparison compare_vs_random_walk(const std::vector<double>& observed,
                                                 const std::vector<double>& model_one_step_pred) noexcept {
  ForecastComparison out;
  if (observed.size() < 2 || observed.size() != model_one_step_pred.size()) return out;
  double sse_m = 0.0, sse_rw = 0.0;
  const std::size_t n = observed.size() - 1;
  for (std::size_t t = 1; t < observed.size(); ++t) {
    const double em = model_one_step_pred[t] - observed[t];
    const double er = observed[t - 1] - observed[t];
    sse_m += em * em;
    sse_rw += er * er;
  }
  out.model_rmse = std::sqrt(sse_m / static_cast<double>(n));
  out.naive_rw_rmse = std::sqrt(sse_rw / static_cast<double>(n));
  out.skill_vs_rw = (sse_rw > 1e-18) ? (1.0 - sse_m / sse_rw) : 0.0;
  return out;
}

}  // namespace ecology::communities
