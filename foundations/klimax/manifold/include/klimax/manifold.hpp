// Smooth-Manifold Multi-Community Relational Equilibration & Emergent Power Dynamics
// (klimax::manifold, ADR 0193).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Reuses calx::linalg::Matrix and calx::linalg::symmetric_eigen for deterministic,
// backward-stable spectral centrality computations on co-evolving relational graphs.
//
// Two mathematically rigorous, deterministic, NaN-safe subsystems:
//   (A) Intrinsic Smooth-Manifold Geometry Primitives
//       - ManifoldType::Euclidean (R^d, standard Euclidean metric)
//       - ManifoldType::Hypersphere (S^{d-1}, round metric, Kahan exact great-circle distance,
//         exact spherical exp/log maps and Levi-Civita parallel transport)
//       - ManifoldType::FisherSimplex (int(Delta^{d-1}), exact Fisher-Rao metric
//         g_p(u, v) = sum_k u_k v_k / p_k via the square-root sphere isometry
//         Phi(p) = sqrt(p) in S^{d-1}_+, giving exact geodesic distance
//         d_FR(p, q) = 2 arccos(sum_k sqrt(p_k q_k)) and boundary-safe exp/log maps)
//       - Intrinsic Riemannian Frechet / Karcher mean (intrinsic_frechet_mean)
//   (B) Multi-Community Heterogeneous Relational Equilibration Simulator
//       - Intrinsic Riemannian RK2 (Heun retraction with Levi-Civita parallel transport)
//       - Exact relational + prior-anchor Lyapunov potential V(X; W)
//       - Exact tangent Helmholtz-Hodge decomposition into orthogonal gradient and
//         non-gradient rotational/curl vector fields (gradient_energy_share +
//         rotational_energy_share == 1.0)
//       - Co-evolving bilateral relational weights W_ij(t) via homophily-replicator
//         plasticity & positional power reinforcement (conserving total tie weight)
//       - Emergent Katz-Bonacich spectral power centrality (calx::linalg::symmetric_eigen),
//         Gini concentration, normalized Shannon entropy, and deterministic
//         SplitMix64 + xoshiro256** intrinsic Riemannian tangent Brownian noise.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <utility>
#include <vector>

namespace klimax::manifold {

inline constexpr double kSimplexEps = 1e-12;

enum class ManifoldType {
  Euclidean,
  Hypersphere,
  FisherSimplex,
};

// ============================================================================
// Data Structures
// ============================================================================

struct CommunityAgentSpec {
  int id = 0;
  bool is_ai = false;
  std::vector<int> communities;
  double adaptation_rate = 0.25;
  double prior_stiffness = 0.0;
  std::vector<double> prior_state;
  std::vector<double> initial_state;
};

struct ManifoldEquilibrationParams {
  ManifoldType manifold = ManifoldType::Hypersphere;
  int dim = 4;
  double dt = 0.04;
  int steps = 400;
  double intra_community_coupling = 1.0;
  double inter_community_coupling = 0.35;
  double rotational_curl = 0.15;
  double weight_plasticity = 0.12;
  double power_reinforcement = 0.20;
  double noise_sigma = 0.02;
  std::uint64_t seed = 20261130ULL;
  bool return_trajectories = false;
};

struct RelationalEquilibriumReport {
  int n_agents = 0;
  int n_communities = 0;
  int dim = 0;
  bool reached_quasi_equilibrium = false;
  double final_tangent_norm = 0.0;
  double initial_tangent_norm = 0.0;
  double equilibration_ratio = 0.0;  // final_tangent_norm / initial_tangent_norm (0 if stationary)
  double lyapunov_potential_initial = 0.0;
  double lyapunov_potential_final = 0.0;
  double gradient_energy_share = 0.0;
  double rotational_energy_share = 0.0;
  double mean_intra_community_coherence = 0.0;
  double mean_inter_community_distance = 0.0;
  double global_order_parameter = 0.0;
  double emergent_power_gini = 0.0;
  double emergent_power_entropy = 0.0;
  int dominant_center_agent = -1;
  double dominant_center_share = 0.0;
  std::vector<double> emergent_power_weights;
  std::vector<std::vector<double>> final_states;
  std::vector<std::vector<double>> community_centroids;
  std::vector<std::vector<double>> final_weights;
  std::vector<double> tangent_norm_history;
  std::vector<double> power_gini_history;
  std::vector<double> lyapunov_history;
  std::vector<std::vector<std::vector<double>>> state_trajectories;
};

namespace detail {

inline double finite_or(double v, double fallback = 0.0) {
  return std::isfinite(v) ? v : fallback;
}

inline double nonneg_finite(double v) {
  return (std::isfinite(v) && v > 0.0) ? v : 0.0;
}

inline std::vector<double> sanitize_vec(const std::vector<double>& v, std::size_t target_dim) {
  std::vector<double> out(target_dim, 0.0);
  const std::size_t lim = std::min(v.size(), target_dim);
  for (std::size_t k = 0; k < lim; ++k) {
    out[k] = finite_or(v[k], 0.0);
  }
  return out;
}

inline double dot_euclid(const std::vector<double>& a, const std::vector<double>& b) {
  const std::size_t n = std::min(a.size(), b.size());
  double s = 0.0;
  for (std::size_t k = 0; k < n; ++k) {
    s += a[k] * b[k];
  }
  return s;
}

inline double norm_euclid(const std::vector<double>& a) {
  double max_abs = 0.0;
  for (double val : a) {
    max_abs = std::max(max_abs, std::fabs(val));
  }
  if (max_abs == 0.0 || !std::isfinite(max_abs)) return 0.0;
  double sum_sq = 0.0;
  for (double val : a) {
    const double r = val / max_abs;
    sum_sq += r * r;
  }
  return max_abs * std::sqrt(sum_sq);
}

inline std::vector<double> project_sphere_clean(const std::vector<double>& x) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  std::vector<double> out(d, 0.0);
  for (std::size_t k = 0; k < d; ++k) {
    out[k] = finite_or(x[k], 0.0);
  }
  const double r = norm_euclid(out);
  if (r > 1e-15) {
    const double inv_r = 1.0 / r;
    for (double& val : out) val *= inv_r;
    return out;
  }
  out[0] = 1.0;
  return out;
}

// Project onto the closed probability simplex (nonnegative, sum == 1) without interior floor.
// Used by geodesic_distance on FisherSimplex so orthogonal vertices have exact distance pi.
inline std::vector<double> project_closed_simplex(const std::vector<double>& x) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  if (d == 1) return {1.0};
  std::vector<double> out(d, 0.0);
  double sum = 0.0;
  for (std::size_t k = 0; k < d; ++k) {
    const double v = nonneg_finite(x[k]);
    out[k] = v;
    sum += v;
  }
  if (sum > 0.0) {
    const double inv_s = 1.0 / sum;
    for (double& val : out) val *= inv_s;
    return out;
  }
  const double unif = 1.0 / static_cast<double>(d);
  std::fill(out.begin(), out.end(), unif);
  return out;
}

// Idempotent projection onto the interior simplex {p : sum p_k = 1, p_k >= eps_eff}.
inline std::vector<double> project_interior_simplex(const std::vector<double>& x, double eps) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  if (d == 1) return {1.0};
  std::vector<double> p = project_closed_simplex(x);
  const double eps_eff = std::min(nonneg_finite(eps), 0.5 / static_cast<double>(d));

  bool needs_floor = false;
  for (double val : p) {
    if (val < eps_eff) {
      needs_floor = true;
      break;
    }
  }
  if (!needs_floor) {
    double s = 0.0;
    for (double val : p) s += val;
    if (s > 0.0) {
      const double inv_s = 1.0 / s;
      for (double& val : p) val *= inv_s;
    }
    return p;
  }

  double excess_sum = 0.0;
  std::vector<double> excess(d, 0.0);
  for (std::size_t k = 0; k < d; ++k) {
    const double e = p[k] - eps_eff;
    if (e > 0.0) {
      excess[k] = e;
      excess_sum += e;
    }
  }
  const double rem = 1.0 - static_cast<double>(d) * eps_eff;
  if (excess_sum > 0.0) {
    const double scale = rem / excess_sum;
    for (std::size_t k = 0; k < d; ++k) {
      p[k] = eps_eff + scale * excess[k];
    }
  } else {
    const double unif = 1.0 / static_cast<double>(d);
    std::fill(p.begin(), p.end(), unif);
  }
  return p;
}

// Kahan's exact great-circle angle on S^{d-1}, accurate to ~1-2 ULPs across [0, pi].
inline double sphere_distance_unit(const std::vector<double>& sx, const std::vector<double>& sy) {
  const std::size_t d = std::min(sx.size(), sy.size());
  if (d == 0) return 0.0;
  double diff_sq = 0.0;
  double sum_sq = 0.0;
  for (std::size_t k = 0; k < d; ++k) {
    const double dm = sy[k] - sx[k];
    const double sp = sy[k] + sx[k];
    diff_sq += dm * dm;
    sum_sq += sp * sp;
  }
  return 2.0 * std::atan2(std::sqrt(diff_sq), std::sqrt(sum_sq));
}

inline std::vector<double> sphere_tangent_unit(
    const std::vector<double>& sx, const std::vector<double>& v) {
  const std::size_t d = sx.size();
  std::vector<double> vt = sanitize_vec(v, d);
  const double ip = dot_euclid(sx, vt);
  for (std::size_t k = 0; k < d; ++k) {
    vt[k] -= ip * sx[k];
  }
  return vt;
}

inline std::vector<double> sphere_exp_unit(
    const std::vector<double>& sx, const std::vector<double>& v_tan) {
  const std::size_t d = sx.size();
  if (d == 0) return {};
  const std::vector<double> vt = sphere_tangent_unit(sx, v_tan);
  const double n = norm_euclid(vt);
  std::vector<double> out(d, 0.0);
  if (n < 1e-6) {
    const double n2 = n * n;
    const double c = 1.0 - 0.5 * n2 + (n2 * n2) / 24.0;
    const double sc = 1.0 - n2 / 6.0 + (n2 * n2) / 120.0;
    for (std::size_t k = 0; k < d; ++k) {
      out[k] = c * sx[k] + sc * vt[k];
    }
  } else {
    const double c = std::cos(n);
    const double sc = std::sin(n) / n;
    for (std::size_t k = 0; k < d; ++k) {
      out[k] = c * sx[k] + sc * vt[k];
    }
  }
  return project_sphere_clean(out);
}

inline std::vector<double> sphere_log_unit(
    const std::vector<double>& sx, const std::vector<double>& sy) {
  const std::size_t d = sx.size();
  if (d == 0) return {};
  const double theta = sphere_distance_unit(sx, sy);
  if (theta < 1e-15) {
    return std::vector<double>(d, 0.0);
  }
  // Cancellation-free tangent projection of (sy - sx).
  std::vector<double> diff(d, 0.0);
  for (std::size_t k = 0; k < d; ++k) {
    diff[k] = sy[k] - sx[k];
  }
  const double ip = dot_euclid(sx, diff);
  std::vector<double> u(d, 0.0);
  for (std::size_t k = 0; k < d; ++k) {
    u[k] = diff[k] - ip * sx[k];
  }
  const double nu = norm_euclid(u);
  if (nu > 1e-14) {
    const double scale = theta / nu;
    for (double& val : u) val *= scale;
    return sphere_tangent_unit(sx, u);
  }
  // Exact antipodal fallback: deterministic unit vector orthogonal to sx, scaled by pi.
  if (d == 1) {
    return {0.0};
  }
  std::size_t best_k = 0;
  double min_abs = std::fabs(sx[0]);
  for (std::size_t k = 1; k < d; ++k) {
    const double a = std::fabs(sx[k]);
    if (a < min_abs) {
      min_abs = a;
      best_k = k;
    }
  }
  std::vector<double> orth(d, 0.0);
  orth[best_k] = 1.0;
  orth = sphere_tangent_unit(sx, orth);
  const double no = norm_euclid(orth);
  if (no > 1e-15) {
    const double scale = theta / no;
    for (double& val : orth) val *= scale;
  }
  return orth;
}

inline std::vector<double> sphere_parallel_transport_unit(
    const std::vector<double>& sx,
    const std::vector<double>& sy,
    const std::vector<double>& v_tan) {
  const std::size_t d = sx.size();
  if (d == 0) return {};
  const std::vector<double> vt = sphere_tangent_unit(sx, v_tan);
  const std::vector<double> w = sphere_log_unit(sx, sy);
  const double theta = norm_euclid(w);
  if (theta < 1e-14) {
    return sphere_tangent_unit(sy, vt);
  }
  const double inv_theta = 1.0 / theta;
  double vw = 0.0;
  for (std::size_t k = 0; k < d; ++k) {
    vw += vt[k] * (w[k] * inv_theta);
  }
  const double s_th = std::sin(theta);
  const double one_minus_c = 2.0 * std::sin(0.5 * theta) * std::sin(0.5 * theta);
  std::vector<double> out(d, 0.0);
  for (std::size_t k = 0; k < d; ++k) {
    const double w_hat = w[k] * inv_theta;
    out[k] = vt[k] - vw * (s_th * sx[k] + one_minus_c * w_hat);
  }
  return sphere_tangent_unit(sy, out);
}

inline std::vector<double> simplex_to_sqrt_sphere(const std::vector<double>& p_closed) {
  std::vector<double> s(p_closed.size(), 0.0);
  for (std::size_t k = 0; k < p_closed.size(); ++k) {
    s[k] = std::sqrt(nonneg_finite(p_closed[k]));
  }
  return project_sphere_clean(s);
}

inline std::vector<double> sphere_frechet_mean_unit(
    const std::vector<std::vector<double>>& pts,
    const std::vector<double>& weights,
    int max_iter,
    double tol) {
  const std::size_t n = pts.size();
  if (n == 0) return {};
  const std::size_t d = pts[0].size();
  if (d == 0) return {};
  if (n == 1) return pts[0];

  // Initialize from extrinsic weighted mean projected onto S^{d-1}.
  std::vector<double> mu(d, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    const double wi = weights[i];
    for (std::size_t k = 0; k < d; ++k) {
      mu[k] += wi * pts[i][k];
    }
  }
  if (norm_euclid(mu) > 1e-12) {
    mu = project_sphere_clean(mu);
  } else {
    std::size_t best_i = 0;
    for (std::size_t i = 1; i < n; ++i) {
      if (weights[i] > weights[best_i]) best_i = i;
    }
    mu = pts[best_i];
  }

  auto frechet_energy = [&](const std::vector<double>& cand) {
    double e = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if (weights[i] <= 0.0) continue;
      const double dist = sphere_distance_unit(cand, pts[i]);
      e += 0.5 * weights[i] * dist * dist;
    }
    return e;
  };

  double cur_e = frechet_energy(mu);
  const int iters = std::max(1, max_iter);
  for (int it = 0; it < iters; ++it) {
    std::vector<double> grad(d, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      if (weights[i] <= 0.0) continue;
      const std::vector<double> lg = sphere_log_unit(mu, pts[i]);
      for (std::size_t k = 0; k < d; ++k) {
        grad[k] += weights[i] * lg[k];
      }
    }
    const double gnorm = norm_euclid(grad);
    if (gnorm <= tol) break;

    double step = 1.0;
    bool accepted = false;
    for (int bt = 0; bt < 16; ++bt) {
      std::vector<double> scaled_grad(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) scaled_grad[k] = step * grad[k];
      const std::vector<double> cand = sphere_exp_unit(mu, scaled_grad);
      const double cand_e = frechet_energy(cand);
      if (cand_e <= cur_e + 1e-15) {
        mu = cand;
        cur_e = cand_e;
        accepted = true;
        break;
      }
      step *= 0.5;
    }
    if (!accepted) break;
  }
  return mu;
}

// ============================================================================
// Deterministic SplitMix64 + xoshiro256** PRNG
// ============================================================================

inline std::uint64_t splitmix64_next(std::uint64_t& state) {
  std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

class Xoshiro256SS {
 public:
  explicit Xoshiro256SS(std::uint64_t seed) {
    std::uint64_t sm = seed;
    for (int i = 0; i < 4; ++i) {
      s_[i] = splitmix64_next(sm);
    }
    if ((s_[0] | s_[1] | s_[2] | s_[3]) == 0ULL) {
      s_[0] = 0x9e3779b97f4a7c15ULL;
    }
  }

  std::uint64_t next_u64() {
    const std::uint64_t result = rotl(s_[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl(s_[3], 45);
    return result;
  }

  double next_uniform01() {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
  }

  double next_normal() {
    if (has_spare_) {
      has_spare_ = false;
      return spare_;
    }
    const double u1 = std::max(next_uniform01(), 1e-300);
    const double u2 = next_uniform01();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double phi = 2.0 * std::numbers::pi * u2;
    spare_ = r * std::sin(phi);
    has_spare_ = true;
    return r * std::cos(phi);
  }

 private:
  static std::uint64_t rotl(std::uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
  }

  std::uint64_t s_[4] = {0, 0, 0, 0};
  bool has_spare_ = false;
  double spare_ = 0.0;
};

// Skew-symmetric operator J (J^T = -J) on R^d for canonical Killing rotational drift.
inline std::vector<double> apply_skew_rotation(const std::vector<double>& v) {
  const std::size_t d = v.size();
  std::vector<double> out(d, 0.0);
  if (d < 2) return out;
  for (std::size_t k = 0; k + 1 < d; k += 2) {
    out[k] -= v[k + 1];
    out[k + 1] += v[k];
  }
  if ((d % 2U) == 1U && d >= 3) {
    // Preserve skew-symmetry while coupling the final odd coordinate.
    constexpr double c = 0.5;
    out[d - 2] -= c * v[d - 1];
    out[d - 1] += c * v[d - 2];
    out[0] -= c * v[d - 1];
    out[d - 1] += c * v[0];
  }
  return out;
}

// Cyclic skew-symmetric operator J_simp (J^T = -J, J * 1 = 0) on S^{d-1}_+ for FisherSimplex.
inline std::vector<double> apply_simplex_skew(const std::vector<double>& s) {
  const std::size_t d = s.size();
  std::vector<double> out(d, 0.0);
  if (d < 3) return out;
  constexpr double kScale = 1.0 / std::numbers::sqrt2;
  for (std::size_t k = 0; k < d; ++k) {
    const std::size_t next_k = (k + 1) % d;
    const std::size_t prev_k = (k + d - 1) % d;
    out[k] = kScale * (s[next_k] - s[prev_k]);
  }
  return out;
}

// Exact spectral Katz-Bonacich / Perron-Frobenius centrality via calx::linalg::symmetric_eigen.
// Returns normalized probability vector p summing to 1.0 (uniform 1/N on empty/zero graphs).
inline std::vector<double> compute_spectral_power_centrality(
    const std::vector<std::vector<double>>& W) {
  const std::size_t n = W.size();
  if (n == 0) return {};
  if (n == 1) return {1.0};

  double max_w = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double w = 0.5 * (nonneg_finite(W[i][j]) + nonneg_finite(W[j][i]));
      if (w > max_w) max_w = w;
    }
  }
  if (max_w <= 1e-15) {
    return std::vector<double>(n, 1.0 / static_cast<double>(n));
  }

  calx::linalg::Matrix M(n);
  const double inv_max = 1.0 / max_w;
  for (std::size_t i = 0; i < n; ++i) {
    M(i, i) = 0.0;
    for (std::size_t j = i + 1; j < n; ++j) {
      const double w = 0.5 * (nonneg_finite(W[i][j]) + nonneg_finite(W[j][i])) * inv_max;
      M(i, j) = w;
      M(j, i) = w;
    }
  }

  const calx::linalg::SymmetricEigen eig = calx::linalg::symmetric_eigen(M);
  const double lambda_max = eig.values[n - 1];
  if (!std::isfinite(lambda_max) || lambda_max <= 1e-15) {
    return std::vector<double>(n, 1.0 / static_cast<double>(n));
  }

  // Attenuation beta = 0.95 / lambda_max: strictly PD (I - beta M), closely aligned with
  // the Perron-Frobenius principal eigenvector while staying smooth on disconnected graphs.
  const double beta = 0.95 / lambda_max;
  std::vector<double> c(n, 0.0);
  for (std::size_t k = 0; k < n; ++k) {
    double v_sum = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      v_sum += eig.vectors(j, k);
    }
    const double denom = std::max(1e-6, 1.0 - beta * eig.values[k]);
    const double coeff = v_sum / denom;
    for (std::size_t i = 0; i < n; ++i) {
      c[i] += coeff * eig.vectors(i, k);
    }
  }

  double sum_c = 0.0;
  for (double& val : c) {
    val = (std::isfinite(val) && val > 1e-15) ? val : 1e-15;
    sum_c += val;
  }
  const double inv_sum = 1.0 / sum_c;
  for (double& val : c) val *= inv_sum;
  return c;
}

// Fast O(N^2) Katz-Bonacich power centrality for large-N inner loops (uses exact spectral for N <= 32).
inline std::vector<double> compute_power_centrality_fast(
    const std::vector<std::vector<double>>& W,
    const std::vector<double>& prev_p) {
  const std::size_t n = W.size();
  if (n <= 32) {
    return compute_spectral_power_centrality(W);
  }
  double max_w = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      max_w = std::max(max_w, nonneg_finite(W[i][j]));
    }
  }
  if (max_w <= 1e-15) {
    return std::vector<double>(n, 1.0 / static_cast<double>(n));
  }
  // Power iteration for spectral radius lambda_max.
  std::vector<double> u = (prev_p.size() == n)
                              ? prev_p
                              : std::vector<double>(n, 1.0 / static_cast<double>(n));
  double nu = norm_euclid(u);
  if (nu <= 1e-15) {
    std::fill(u.begin(), u.end(), 1.0 / std::sqrt(static_cast<double>(n)));
  } else {
    for (double& x : u) x /= nu;
  }
  std::vector<double> wu(n, 0.0);
  double lambda_max = 0.0;
  for (int it = 0; it < 12; ++it) {
    for (std::size_t i = 0; i < n; ++i) {
      double acc = 0.0;
      for (std::size_t j = 0; j < n; ++j) acc += W[i][j] * u[j];
      wu[i] = acc;
    }
    const double nwu = norm_euclid(wu);
    if (nwu <= 1e-15) {
      return std::vector<double>(n, 1.0 / static_cast<double>(n));
    }
    lambda_max = dot_euclid(u, wu);
    for (std::size_t i = 0; i < n; ++i) u[i] = wu[i] / nwu;
  }
  if (lambda_max <= 1e-15) {
    return std::vector<double>(n, 1.0 / static_cast<double>(n));
  }
  const double beta = 0.95 / lambda_max;
  std::vector<double> c(n, 1.0);
  std::vector<double> c_next(n, 1.0);
  for (int it = 0; it < 28; ++it) {
    for (std::size_t i = 0; i < n; ++i) {
      double acc = 0.0;
      for (std::size_t j = 0; j < n; ++j) acc += W[i][j] * c[j];
      c_next[i] = 1.0 + beta * acc;
    }
    c.swap(c_next);
  }
  double sum_c = 0.0;
  for (double val : c) sum_c += val;
  if (sum_c <= 1e-15) return std::vector<double>(n, 1.0 / static_cast<double>(n));
  for (double& val : c) val /= sum_c;
  return c;
}

inline double compute_gini(const std::vector<double>& p) {
  const std::size_t n = p.size();
  if (n <= 1) return 0.0;
  double sum_p = 0.0;
  for (double val : p) sum_p += nonneg_finite(val);
  if (sum_p <= 1e-15) return 0.0;
  double diff_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double pi = nonneg_finite(p[i]);
    for (std::size_t j = 0; j < n; ++j) {
      diff_sum += std::fabs(pi - nonneg_finite(p[j]));
    }
  }
  return diff_sum / (2.0 * static_cast<double>(n) * sum_p);
}

inline double compute_normalized_entropy(const std::vector<double>& p) {
  const std::size_t n = p.size();
  if (n <= 1) return 0.0;
  double h = 0.0;
  for (double val : p) {
    if (std::isfinite(val) && val > 1e-15) {
      h -= val * std::log(val);
    }
  }
  const double max_h = std::log(static_cast<double>(n));
  if (max_h <= 1e-15) return 0.0;
  return std::clamp(h / max_h, 0.0, 1.0);
}

inline double sum_off_diagonal(const std::vector<std::vector<double>>& W) {
  const std::size_t n = W.size();
  double s = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (i != j) s += nonneg_finite(W[i][j]);
    }
  }
  return s;
}

inline void normalize_symmetric_weights(
    std::vector<std::vector<double>>& W, double target_total) {
  const std::size_t n = W.size();
  if (n <= 1 || target_total <= 1e-15) {
    for (std::size_t i = 0; i < n; ++i) {
      std::fill(W[i].begin(), W[i].end(), 0.0);
    }
    return;
  }
  double total = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    W[i][i] = 0.0;
    for (std::size_t j = i + 1; j < n; ++j) {
      const double sym = 0.5 * (nonneg_finite(W[i][j]) + nonneg_finite(W[j][i]));
      W[i][j] = sym;
      W[j][i] = sym;
      total += 2.0 * sym;
    }
  }
  if (total > 1e-15) {
    const double scale = target_total / total;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        W[i][j] *= scale;
      }
    }
  }
}

}  // namespace detail

// ============================================================================
// (A) Intrinsic Smooth-Manifold Geometry Primitives
// ============================================================================

inline std::vector<double> project_to_manifold(
    const std::vector<double>& x, ManifoldType type) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  switch (type) {
    case ManifoldType::Euclidean:
      return detail::sanitize_vec(x, d);
    case ManifoldType::Hypersphere:
      return detail::project_sphere_clean(x);
    case ManifoldType::FisherSimplex:
      return detail::project_interior_simplex(x, kSimplexEps);
  }
  return detail::sanitize_vec(x, d);
}

inline std::vector<double> project_to_tangent(
    const std::vector<double>& x, const std::vector<double>& v, ManifoldType type) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  switch (type) {
    case ManifoldType::Euclidean:
      return detail::sanitize_vec(v, d);
    case ManifoldType::Hypersphere: {
      const std::vector<double> sx = detail::project_sphere_clean(x);
      return detail::sphere_tangent_unit(sx, v);
    }
    case ManifoldType::FisherSimplex: {
      // Exact Fisher-Rao g_x-orthogonal projection onto T_x Delta^{d-1} = {w : sum w_k = 0}:
      //   P_x(v) = v - (sum_j v_j) * x
      // Commutes identically with the square-root sphere isometry Phi(x) = sqrt(x).
      const std::vector<double> px = detail::project_interior_simplex(x, kSimplexEps);
      std::vector<double> vt = detail::sanitize_vec(v, d);
      double sum_v = 0.0;
      for (double val : vt) sum_v += val;
      for (std::size_t k = 0; k < d; ++k) {
        vt[k] -= sum_v * px[k];
      }
      return vt;
    }
  }
  return detail::sanitize_vec(v, d);
}

inline double inner_product(
    const std::vector<double>& x,
    const std::vector<double>& u,
    const std::vector<double>& v,
    ManifoldType type) {
  const std::size_t d = std::min({x.size(), u.size(), v.size()});
  if (d == 0) return 0.0;
  switch (type) {
    case ManifoldType::Euclidean:
    case ManifoldType::Hypersphere: {
      double acc = 0.0;
      for (std::size_t k = 0; k < d; ++k) {
        acc += detail::finite_or(u[k]) * detail::finite_or(v[k]);
      }
      return acc;
    }
    case ManifoldType::FisherSimplex: {
      const std::vector<double> px = detail::project_interior_simplex(x, kSimplexEps);
      double acc = 0.0;
      for (std::size_t k = 0; k < d; ++k) {
        acc += (detail::finite_or(u[k]) * detail::finite_or(v[k])) / px[k];
      }
      return acc;
    }
  }
  return 0.0;
}

inline double tangent_norm(
    const std::vector<double>& x,
    const std::vector<double>& v,
    ManifoldType type) {
  const double ip = inner_product(x, v, v, type);
  return (std::isfinite(ip) && ip > 0.0) ? std::sqrt(ip) : 0.0;
}

inline double geodesic_distance(
    const std::vector<double>& x,
    const std::vector<double>& y,
    ManifoldType type) {
  const std::size_t d = std::min(x.size(), y.size());
  if (d == 0) return 0.0;
  std::vector<double> xc = detail::sanitize_vec(x, d);
  std::vector<double> yc = detail::sanitize_vec(y, d);
  switch (type) {
    case ManifoldType::Euclidean: {
      std::vector<double> diff(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) diff[k] = xc[k] - yc[k];
      return detail::norm_euclid(diff);
    }
    case ManifoldType::Hypersphere: {
      const std::vector<double> sx = detail::project_sphere_clean(xc);
      const std::vector<double> sy = detail::project_sphere_clean(yc);
      return detail::sphere_distance_unit(sx, sy);
    }
    case ManifoldType::FisherSimplex: {
      // Exact Fisher-Rao geodesic distance: d_FR(p, q) = 2 arccos(sum_k sqrt(p_k q_k))
      // computed via Kahan's cancellation-free spherical distance on closed simplex sqrt map.
      const std::vector<double> px = detail::project_closed_simplex(xc);
      const std::vector<double> py = detail::project_closed_simplex(yc);
      const std::vector<double> sx = detail::simplex_to_sqrt_sphere(px);
      const std::vector<double> sy = detail::simplex_to_sqrt_sphere(py);
      return 2.0 * detail::sphere_distance_unit(sx, sy);
    }
  }
  return 0.0;
}

inline std::vector<double> exp_map(
    const std::vector<double>& x,
    const std::vector<double>& v,
    ManifoldType type) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  switch (type) {
    case ManifoldType::Euclidean: {
      std::vector<double> out = detail::sanitize_vec(x, d);
      const std::vector<double> vt = detail::sanitize_vec(v, d);
      for (std::size_t k = 0; k < d; ++k) out[k] += vt[k];
      return out;
    }
    case ManifoldType::Hypersphere: {
      const std::vector<double> sx = detail::project_sphere_clean(x);
      return detail::sphere_exp_unit(sx, v);
    }
    case ManifoldType::FisherSimplex: {
      if (d == 1) return {1.0};
      const std::vector<double> px = detail::project_interior_simplex(x, kSimplexEps);
      const std::vector<double> vt = project_to_tangent(px, v, ManifoldType::FisherSimplex);
      const std::vector<double> s = detail::simplex_to_sqrt_sphere(px);
      std::vector<double> s_dot(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) {
        s_dot[k] = vt[k] / (2.0 * s[k]);
      }
      const std::vector<double> s_next = detail::sphere_exp_unit(s, s_dot);
      std::vector<double> p_next(d, 0.0);
      double sum_p = 0.0;
      const double eps_eff = std::min(kSimplexEps, 0.5 / static_cast<double>(d));
      bool needs_floor = false;
      for (std::size_t k = 0; k < d; ++k) {
        const double pk = s_next[k] * s_next[k];
        p_next[k] = pk;
        sum_p += pk;
        if (pk < eps_eff) needs_floor = true;
      }
      if (needs_floor || sum_p <= 1e-15) {
        return detail::project_interior_simplex(p_next, kSimplexEps);
      }
      const double inv_s = 1.0 / sum_p;
      for (double& val : p_next) val *= inv_s;
      return p_next;
    }
  }
  return detail::sanitize_vec(x, d);
}

inline std::vector<double> log_map(
    const std::vector<double>& x,
    const std::vector<double>& y,
    ManifoldType type) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  const std::vector<double> yc = detail::sanitize_vec(y, d);
  switch (type) {
    case ManifoldType::Euclidean: {
      const std::vector<double> xc = detail::sanitize_vec(x, d);
      std::vector<double> out(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) out[k] = yc[k] - xc[k];
      return out;
    }
    case ManifoldType::Hypersphere: {
      const std::vector<double> sx = detail::project_sphere_clean(x);
      const std::vector<double> sy = detail::project_sphere_clean(yc);
      return detail::sphere_log_unit(sx, sy);
    }
    case ManifoldType::FisherSimplex: {
      if (d == 1) return {0.0};
      const std::vector<double> px = detail::project_interior_simplex(x, kSimplexEps);
      const std::vector<double> py = detail::project_interior_simplex(yc, kSimplexEps);
      const std::vector<double> sx = detail::simplex_to_sqrt_sphere(px);
      const std::vector<double> sy = detail::simplex_to_sqrt_sphere(py);
      const std::vector<double> s_dot = detail::sphere_log_unit(sx, sy);
      std::vector<double> out(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) {
        out[k] = 2.0 * sx[k] * s_dot[k];
      }
      return project_to_tangent(px, out, ManifoldType::FisherSimplex);
    }
  }
  return std::vector<double>(d, 0.0);
}

inline std::vector<double> parallel_transport(
    const std::vector<double>& x,
    const std::vector<double>& y,
    const std::vector<double>& v,
    ManifoldType type) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  const std::vector<double> yc = detail::sanitize_vec(y, d);
  switch (type) {
    case ManifoldType::Euclidean:
      return detail::sanitize_vec(v, d);
    case ManifoldType::Hypersphere: {
      const std::vector<double> sx = detail::project_sphere_clean(x);
      const std::vector<double> sy = detail::project_sphere_clean(yc);
      return detail::sphere_parallel_transport_unit(sx, sy, v);
    }
    case ManifoldType::FisherSimplex: {
      if (d == 1) return {0.0};
      const std::vector<double> px = detail::project_interior_simplex(x, kSimplexEps);
      const std::vector<double> py = detail::project_interior_simplex(yc, kSimplexEps);
      const std::vector<double> vt = project_to_tangent(px, v, ManifoldType::FisherSimplex);
      const std::vector<double> sx = detail::simplex_to_sqrt_sphere(px);
      const std::vector<double> sy = detail::simplex_to_sqrt_sphere(py);
      std::vector<double> s_dot(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) s_dot[k] = vt[k] / (2.0 * sx[k]);
      const std::vector<double> r_dot = detail::sphere_parallel_transport_unit(sx, sy, s_dot);
      std::vector<double> out(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) out[k] = 2.0 * sy[k] * r_dot[k];
      return project_to_tangent(py, out, ManifoldType::FisherSimplex);
    }
  }
  return detail::sanitize_vec(v, d);
}

// Intrinsic Riemannian Frechet / Karcher mean minimizing (1/2) sum_i w_i d_M(mu, x_i)^2.
inline std::vector<double> intrinsic_frechet_mean(
    const std::vector<std::vector<double>>& states,
    const std::vector<double>& weights,
    ManifoldType type,
    int max_iter = 100,
    double tol = 1e-13) {
  const std::size_t n = states.size();
  if (n == 0) return {};

  std::size_t d = 0;
  for (const auto& st : states) {
    if (!st.empty()) {
      d = st.size();
      break;
    }
  }
  if (d == 0) return {};

  // Sanitize and normalize weights; fallback to uniform if empty or all non-positive.
  std::vector<double> w(n, 0.0);
  double w_sum = 0.0;
  if (weights.size() == n) {
    for (std::size_t i = 0; i < n; ++i) {
      w[i] = detail::nonneg_finite(weights[i]);
      w_sum += w[i];
    }
  } else if (!weights.empty()) {
    const std::size_t lim = std::min(n, weights.size());
    for (std::size_t i = 0; i < lim; ++i) {
      w[i] = detail::nonneg_finite(weights[i]);
      w_sum += w[i];
    }
  }
  if (w_sum <= 1e-15) {
    const double unif = 1.0 / static_cast<double>(n);
    std::fill(w.begin(), w.end(), unif);
  } else {
    const double inv_ws = 1.0 / w_sum;
    for (double& val : w) val *= inv_ws;
  }

  std::vector<std::vector<double>> pts(n);
  for (std::size_t i = 0; i < n; ++i) {
    pts[i] = project_to_manifold(detail::sanitize_vec(states[i], d), type);
  }

  switch (type) {
    case ManifoldType::Euclidean: {
      std::vector<double> mu(d, 0.0);
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t k = 0; k < d; ++k) mu[k] += w[i] * pts[i][k];
      }
      return mu;
    }
    case ManifoldType::Hypersphere:
      return detail::sphere_frechet_mean_unit(pts, w, max_iter, tol);
    case ManifoldType::FisherSimplex: {
      if (d == 1) return {1.0};
      // Isometry to positive orthant S^{d-1}_+: unique strictly convex Karcher mean.
      std::vector<std::vector<double>> s_pts(n);
      for (std::size_t i = 0; i < n; ++i) {
        s_pts[i] = detail::simplex_to_sqrt_sphere(pts[i]);
      }
      const std::vector<double> s_mu = detail::sphere_frechet_mean_unit(s_pts, w, max_iter, tol);
      std::vector<double> p_mu(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) p_mu[k] = s_mu[k] * s_mu[k];
      return detail::project_interior_simplex(p_mu, kSimplexEps);
    }
  }
  return pts[0];
}

// ============================================================================
// (B) Multi-Community Heterogeneous Relational Equilibration Simulator
// ============================================================================

inline RelationalEquilibriumReport simulate_relational_equilibration(
    const std::vector<CommunityAgentSpec>& agents,
    const ManifoldEquilibrationParams& params = {}) {
  RelationalEquilibriumReport report;
  const std::size_t n = agents.size();

  // Determine effective ambient dimension.
  int eff_dim = params.dim;
  if (eff_dim <= 0) {
    for (const auto& ag : agents) {
      if (!ag.initial_state.empty()) {
        eff_dim = static_cast<int>(ag.initial_state.size());
        break;
      }
      if (!ag.prior_state.empty()) {
        eff_dim = static_cast<int>(ag.prior_state.size());
        break;
      }
    }
    if (eff_dim <= 0) eff_dim = 1;
  }
  const std::size_t d = static_cast<std::size_t>(eff_dim);
  report.n_agents = static_cast<int>(n);
  report.dim = eff_dim;

  if (n == 0) {
    report.reached_quasi_equilibrium = true;
    report.dominant_center_agent = -1;
    return report;
  }

  const ManifoldType mtype = params.manifold;
  const double dt_total = detail::nonneg_finite(params.dt);
  const int steps = std::max(0, params.steps);
  const double k_intra = detail::nonneg_finite(params.intra_community_coupling);
  const double k_inter = detail::nonneg_finite(params.inter_community_coupling);
  const double curl = detail::nonneg_finite(params.rotational_curl);
  const double plasticity = detail::nonneg_finite(params.weight_plasticity);
  const double power_reinf = detail::nonneg_finite(params.power_reinforcement);
  const double noise_sigma = detail::nonneg_finite(params.noise_sigma);
  const double scale_n = std::sqrt(static_cast<double>(std::max<std::size_t>(1, n - 1)));

  detail::Xoshiro256SS rng(params.seed);

  // Discover sorted unique non-negative community IDs and sanitize per-agent community lists.
  std::vector<int> unique_comms;
  std::vector<std::vector<int>> clean_comms(n);
  for (std::size_t i = 0; i < n; ++i) {
    std::vector<int> c_list;
    c_list.reserve(agents[i].communities.size());
    for (int cid : agents[i].communities) {
      if (cid >= 0) c_list.push_back(cid);
    }
    std::sort(c_list.begin(), c_list.end());
    c_list.erase(std::unique(c_list.begin(), c_list.end()), c_list.end());
    for (int cid : c_list) unique_comms.push_back(cid);
    clean_comms[i] = std::move(c_list);
  }
  std::sort(unique_comms.begin(), unique_comms.end());
  unique_comms.erase(std::unique(unique_comms.begin(), unique_comms.end()), unique_comms.end());
  const std::size_t n_comms = unique_comms.size();
  report.n_communities = static_cast<int>(n_comms);

  // Map each community slot to member indices.
  std::vector<std::vector<std::size_t>> comm_members(n_comms);
  for (std::size_t i = 0; i < n; ++i) {
    for (int cid : clean_comms[i]) {
      const auto it = std::lower_bound(unique_comms.begin(), unique_comms.end(), cid);
      const auto slot = static_cast<std::size_t>(std::distance(unique_comms.begin(), it));
      comm_members[slot].push_back(i);
    }
  }

  // Determine whether caller provided distinct agent IDs (for dominant_center_agent reporting).
  bool distinct_ids = true;
  {
    std::vector<int> sorted_ids(n);
    for (std::size_t i = 0; i < n; ++i) sorted_ids[i] = agents[i].id;
    std::sort(sorted_ids.begin(), sorted_ids.end());
    for (std::size_t i = 1; i < n; ++i) {
      if (sorted_ids[i] == sorted_ids[i - 1]) {
        distinct_ids = false;
        break;
      }
    }
  }

  // Initialize states, prior anchors, adaptation rates, and stiffnesses.
  std::vector<std::vector<double>> X(n, std::vector<double>(d, 0.0));
  std::vector<std::vector<double>> priors(n, std::vector<double>(d, 0.0));
  std::vector<double> adapt(n, 0.25);
  std::vector<double> stiff(n, 0.0);

  for (std::size_t i = 0; i < n; ++i) {
    adapt[i] = detail::nonneg_finite(agents[i].adaptation_rate);
    stiff[i] = detail::nonneg_finite(agents[i].prior_stiffness);

    if (!agents[i].initial_state.empty()) {
      X[i] = project_to_manifold(detail::sanitize_vec(agents[i].initial_state, d), mtype);
    } else {
      std::vector<double> draw(d, 0.0);
      if (mtype == ManifoldType::FisherSimplex) {
        for (std::size_t k = 0; k < d; ++k) {
          draw[k] = std::exp(0.35 * rng.next_normal());
        }
      } else {
        for (std::size_t k = 0; k < d; ++k) {
          draw[k] = rng.next_normal();
        }
      }
      X[i] = project_to_manifold(draw, mtype);
    }

    if (!agents[i].prior_state.empty()) {
      priors[i] = project_to_manifold(detail::sanitize_vec(agents[i].prior_state, d), mtype);
    } else {
      priors[i] = X[i];
    }
  }

  // Initialize symmetric bilateral relational weight matrix W(0) via cosine community overlap.
  std::vector<std::vector<double>> W0(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      // Count shared communities via two-pointer intersection on sorted clean_comms.
      std::size_t a = 0;
      std::size_t b = 0;
      std::size_t shared = 0;
      while (a < clean_comms[i].size() && b < clean_comms[j].size()) {
        if (clean_comms[i][a] == clean_comms[j][b]) {
          ++shared;
          ++a;
          ++b;
        } else if (clean_comms[i][a] < clean_comms[j][b]) {
          ++a;
        } else {
          ++b;
        }
      }
      double w0 = k_inter;
      if (shared > 0) {
        const double overlap =
            static_cast<double>(shared) /
            std::sqrt(static_cast<double>(clean_comms[i].size() * clean_comms[j].size()));
        w0 = k_inter * (1.0 - overlap) + k_intra * overlap;
      }
      W0[i][j] = w0;
      W0[j][i] = w0;
    }
  }
  const double total_w0 = detail::sum_off_diagonal(W0);
  std::vector<std::vector<double>> W = W0;

  // Exact antisymmetric cyclic tournament sign matrix for inter-agent relational curl.
  std::vector<std::vector<double>> skew_sign(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      const std::size_t fwd = (j + n - i) % n;
      const std::size_t bwd = (i + n - j) % n;
      if (fwd < bwd) {
        skew_sign[i][j] = 1.0;
      } else if (fwd > bwd) {
        skew_sign[i][j] = -1.0;
      }
    }
  }

  // Exact Riemannian Lyapunov potential V(X; W).
  auto eval_lyapunov = [&](const std::vector<std::vector<double>>& states,
                           const std::vector<std::vector<double>>& weights_mat) {
    double pot = 0.0;
    if (n >= 2) {
      double rel = 0.0;
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
          const double wij = weights_mat[i][j];
          if (wij <= 0.0) continue;
          const double dist = geodesic_distance(states[i], states[j], mtype);
          rel += wij * dist * dist;
        }
      }
      pot += 0.5 * rel / scale_n;
    }
    for (std::size_t i = 0; i < n; ++i) {
      if (stiff[i] > 0.0) {
        const double dp = geodesic_distance(states[i], priors[i], mtype);
        pot += 0.5 * stiff[i] * dp * dp;
      }
    }
    return pot;
  };

  struct DriftDecomposition {
    std::vector<std::vector<double>> v_total;
    std::vector<std::vector<double>> v_grad;
    std::vector<std::vector<double>> v_rot;
    double e_grad = 0.0;
    double e_rot = 0.0;
    double rms_norm = 0.0;
  };

  // Evaluate deterministic tangent vector field and exact orthogonal Helmholtz-Hodge split.
  auto eval_drift = [&](const std::vector<std::vector<double>>& states,
                        const std::vector<std::vector<double>>& weights_mat) {
    DriftDecomposition dd;
    dd.v_grad.assign(n, std::vector<double>(d, 0.0));
    dd.v_rot.assign(n, std::vector<double>(d, 0.0));
    dd.v_total.assign(n, std::vector<double>(d, 0.0));

    // Precompute Euclidean global center for Euclidean Killing rotation when curl > 0.
    std::vector<double> euclid_mean(d, 0.0);
    if (curl > 0.0 && mtype == ManifoldType::Euclidean) {
      const double inv_n = 1.0 / static_cast<double>(n);
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t k = 0; k < d; ++k) euclid_mean[k] += inv_n * states[i][k];
      }
    }

    std::vector<std::vector<double>> raw_rot(n, std::vector<double>(d, 0.0));

    for (std::size_t i = 0; i < n; ++i) {
      std::vector<double> f_grad(d, 0.0);
      std::vector<double> f_skew(d, 0.0);
      double row_w = 0.0;

      for (std::size_t j = 0; j < n; ++j) {
        if (i == j) continue;
        const double wij = weights_mat[i][j];
        if (wij <= 0.0) continue;
        row_w += wij;
        const std::vector<double> lg = log_map(states[i], states[j], mtype);
        const double c_grad = wij / scale_n;
        for (std::size_t k = 0; k < d; ++k) {
          f_grad[k] += c_grad * lg[k];
        }
        if (curl > 0.0) {
          const double b_ij = skew_sign[i][j] * wij / scale_n;
          if (b_ij != 0.0) {
            for (std::size_t k = 0; k < d; ++k) {
              f_skew[k] += b_ij * lg[k];
            }
          }
        }
      }

      if (stiff[i] > 0.0) {
        const std::vector<double> lp = log_map(states[i], priors[i], mtype);
        for (std::size_t k = 0; k < d; ++k) {
          f_grad[k] += stiff[i] * lp[k];
        }
      }

      for (std::size_t k = 0; k < d; ++k) {
        dd.v_grad[i][k] = adapt[i] * f_grad[k];
      }
      dd.v_grad[i] = project_to_tangent(states[i], dd.v_grad[i], mtype);

      if (curl > 0.0) {
        const double deg_scale = row_w / scale_n;
        std::vector<double> u_kill(d, 0.0);
        if (deg_scale > 0.0) {
          if (mtype == ManifoldType::Hypersphere && d >= 2) {
            u_kill = project_to_tangent(
                states[i], detail::apply_skew_rotation(states[i]), mtype);
          } else if (mtype == ManifoldType::Euclidean && d >= 2) {
            std::vector<double> rel(d, 0.0);
            for (std::size_t k = 0; k < d; ++k) rel[k] = states[i][k] - euclid_mean[k];
            u_kill = detail::apply_skew_rotation(rel);
          } else if (mtype == ManifoldType::FisherSimplex && d >= 3) {
            const std::vector<double> si = detail::simplex_to_sqrt_sphere(states[i]);
            const std::vector<double> s_rot = detail::apply_simplex_skew(si);
            for (std::size_t k = 0; k < d; ++k) {
              u_kill[k] = 2.0 * si[k] * s_rot[k];
            }
            u_kill = project_to_tangent(states[i], u_kill, mtype);
          }
        }
        for (std::size_t k = 0; k < d; ++k) {
          raw_rot[i][k] = adapt[i] * curl * (f_skew[k] + deg_scale * u_kill[k]);
        }
        raw_rot[i] = project_to_tangent(states[i], raw_rot[i], mtype);
      }
    }

    // Exact Riemannian product inner product <v_grad, v_grad> and <v_grad, raw_rot>.
    double e_grad = 0.0;
    double ip_gr = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      e_grad += inner_product(states[i], dd.v_grad[i], dd.v_grad[i], mtype);
      if (curl > 0.0) {
        ip_gr += inner_product(states[i], dd.v_grad[i], raw_rot[i], mtype);
      }
    }
    if (!std::isfinite(e_grad) || e_grad < 0.0) e_grad = 0.0;

    // Orthogonal Helmholtz-Hodge projection of raw_rot against v_grad on T_X M^N.
    const double proj_coeff = (curl > 0.0 && e_grad > 1e-24) ? (ip_gr / e_grad) : 0.0;
    double e_rot = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if (curl > 0.0) {
        for (std::size_t k = 0; k < d; ++k) {
          dd.v_rot[i][k] = raw_rot[i][k] - proj_coeff * dd.v_grad[i][k];
        }
        dd.v_rot[i] = project_to_tangent(states[i], dd.v_rot[i], mtype);
        e_rot += inner_product(states[i], dd.v_rot[i], dd.v_rot[i], mtype);
      }
      for (std::size_t k = 0; k < d; ++k) {
        dd.v_total[i][k] = dd.v_grad[i][k] + dd.v_rot[i][k];
      }
    }
    if (!std::isfinite(e_rot) || e_rot < 0.0) e_rot = 0.0;

    dd.e_grad = e_grad;
    dd.e_rot = e_rot;
    dd.rms_norm = std::sqrt((e_grad + e_rot) / static_cast<double>(n));
    return dd;
  };

  // Replicator-homeostatic co-evolution ODE dW/dt for bilateral relational ties.
  constexpr double kHomophilySigmaSq = 0.90;
  constexpr double kHomeostaticReg = 0.015;

  auto eval_weight_rate = [&](const std::vector<std::vector<double>>& states,
                              const std::vector<std::vector<double>>& cur_W,
                              const std::vector<double>& power_vec) {
    std::vector<std::vector<double>> dW(n, std::vector<double>(n, 0.0));
    if (plasticity <= 0.0 || n <= 1 || total_w0 <= 1e-15) return dW;

    std::vector<std::vector<double>> fit(n, std::vector<double>(n, 0.0));
    double weighted_fit = 0.0;
    double sum_w = 0.0;
    const double dn = static_cast<double>(n);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        const double wij = cur_W[i][j];
        if (wij <= 0.0 && W0[i][j] <= 0.0) continue;
        const double dist = geodesic_distance(states[i], states[j], mtype);
        const double homophily = std::exp(-(dist * dist) / (2.0 * kHomophilySigmaSq));
        const double power_term = 3.0 * power_reinf * (0.5 * dn * (power_vec[i] + power_vec[j]));
        const double fij = homophily + power_term;
        fit[i][j] = fij;
        fit[j][i] = fij;
        weighted_fit += 2.0 * wij * fij;
        sum_w += 2.0 * wij;
      }
    }
    const double mean_fit = (sum_w > 1e-15) ? (weighted_fit / sum_w) : 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        const double rate =
            plasticity * (cur_W[i][j] * (fit[i][j] - mean_fit) -
                          kHomeostaticReg * (cur_W[i][j] - W0[i][j]));
        dW[i][j] = rate;
        dW[j][i] = rate;
      }
    }
    return dW;
  };

  // Sample intrinsic Riemannian Gaussian tangent noise with E[||xi||_x^2] = sigma^2 * h.
  auto sample_tangent_noise = [&](const std::vector<double>& x, double h) {
    std::vector<double> xi(d, 0.0);
    if (noise_sigma <= 0.0 || h <= 0.0 || d == 0) return xi;
    const double std_step = noise_sigma * std::sqrt(h);
    if (mtype == ManifoldType::Euclidean) {
      const double scale = std_step / std::sqrt(static_cast<double>(d));
      for (std::size_t k = 0; k < d; ++k) xi[k] = scale * rng.next_normal();
      return xi;
    }
    if (d == 1) return xi;
    const double dof = std::sqrt(static_cast<double>(d - 1));
    if (mtype == ManifoldType::Hypersphere) {
      std::vector<double> z(d, 0.0);
      for (std::size_t k = 0; k < d; ++k) z[k] = rng.next_normal();
      z = project_to_tangent(x, z, ManifoldType::Hypersphere);
      const double scale = std_step / dof;
      for (std::size_t k = 0; k < d; ++k) xi[k] = scale * z[k];
      return xi;
    }
    // FisherSimplex: isotropic tangent Brownian increment on S^{d-1}_+ mapped back via 2 s_k.
    const std::vector<double> s = detail::simplex_to_sqrt_sphere(x);
    std::vector<double> z(d, 0.0);
    for (std::size_t k = 0; k < d; ++k) z[k] = rng.next_normal();
    z = detail::sphere_tangent_unit(s, z);
    const double scale = std_step / (2.0 * dof);
    for (std::size_t k = 0; k < d; ++k) {
      xi[k] = 2.0 * s[k] * (scale * z[k]);
    }
    return project_to_tangent(x, xi, ManifoldType::FisherSimplex);
  };

  // Compute safe CFL substep count per outer step so RK2 stays strictly stable.
  double max_rate_bound = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double row_s = 0.0;
    for (std::size_t j = 0; j < n; ++j) row_s += W0[i][j];
    const double local_rate = adapt[i] * ((1.0 + curl) * (row_s / scale_n) + stiff[i]);
    max_rate_bound = std::max(max_rate_bound, local_rate);
  }
  const double cfl =
      dt_total * std::max(max_rate_bound,
                          plasticity * (2.0 + 3.0 * power_reinf * static_cast<double>(n)));
  int n_sub = 1;
  if (cfl > 0.35 && dt_total > 0.0) {
    n_sub = std::clamp(static_cast<int>(std::ceil(cfl / 0.35)), 1, 64);
  }
  const double h = (n_sub > 0) ? (dt_total / static_cast<double>(n_sub)) : 0.0;

  // Initial diagnostics (t = 0).
  std::vector<double> cur_power = detail::compute_spectral_power_centrality(W);
  DriftDecomposition cur_drift = eval_drift(X, W);
  const double init_pot = eval_lyapunov(X, W);

  report.initial_tangent_norm = cur_drift.rms_norm;
  report.lyapunov_potential_initial = init_pot;

  const auto hist_len = static_cast<std::size_t>(steps) + 1U;
  report.tangent_norm_history.reserve(hist_len);
  report.power_gini_history.reserve(hist_len);
  report.lyapunov_history.reserve(hist_len);
  report.tangent_norm_history.push_back(cur_drift.rms_norm);
  report.power_gini_history.push_back(detail::compute_gini(cur_power));
  report.lyapunov_history.push_back(init_pot);
  if (params.return_trajectories) {
    report.state_trajectories.reserve(hist_len);
    report.state_trajectories.push_back(X);
  }

  double cum_e_grad = cur_drift.e_grad;
  double cum_e_rot = cur_drift.e_rot;

  // Main time-stepping loop: intrinsic Riemannian RK2 (Heun retraction).
  for (int step = 0; step < steps; ++step) {
    for (int sub = 0; sub < n_sub; ++sub) {
      const DriftDecomposition d1 = (sub == 0) ? cur_drift : eval_drift(X, W);
      const std::vector<std::vector<double>> dW1 =
          (plasticity > 0.0) ? eval_weight_rate(X, W, cur_power)
                             : std::vector<std::vector<double>>{};

      // Predictor state on manifold via exact exp_map.
      std::vector<std::vector<double>> X_pred(n);
      for (std::size_t i = 0; i < n; ++i) {
        std::vector<double> step_v(d, 0.0);
        for (std::size_t k = 0; k < d; ++k) step_v[k] = h * d1.v_total[i][k];
        // Safeguard extreme step lengths under pathological parameters.
        const double step_len = tangent_norm(X[i], step_v, mtype);
        if (step_len > 1.0 && mtype != ManifoldType::Euclidean) {
          const double cap = 1.0 / step_len;
          for (double& val : step_v) val *= cap;
        }
        X_pred[i] = exp_map(X[i], step_v, mtype);
      }

      // Predictor weights and centrality (only if plasticity > 0).
      std::vector<std::vector<double>> W_pred = W;
      std::vector<double> p_pred = cur_power;
      if (plasticity > 0.0 && total_w0 > 1e-15) {
        for (std::size_t i = 0; i < n; ++i) {
          for (std::size_t j = i + 1; j < n; ++j) {
            const double wp = std::max(0.0, W[i][j] + h * dW1[i][j]);
            W_pred[i][j] = wp;
            W_pred[j][i] = wp;
          }
        }
        detail::normalize_symmetric_weights(W_pred, total_w0);
        p_pred = detail::compute_power_centrality_fast(W_pred, cur_power);
      }

      // Corrector drift at predicted state, parallel-transported back to T_{X_i} M.
      const DriftDecomposition d2 = eval_drift(X_pred, W_pred);
      std::vector<std::vector<double>> X_next(n);
      for (std::size_t i = 0; i < n; ++i) {
        const std::vector<double> v2_back =
            parallel_transport(X_pred[i], X[i], d2.v_total[i], mtype);
        std::vector<double> delta = sample_tangent_noise(X[i], h);
        for (std::size_t k = 0; k < d; ++k) {
          delta[k] += 0.5 * h * (d1.v_total[i][k] + v2_back[k]);
        }
        const double d_len = tangent_norm(X[i], delta, mtype);
        if (d_len > 1.0 && mtype != ManifoldType::Euclidean) {
          const double cap = 1.0 / d_len;
          for (double& val : delta) val *= cap;
        }
        X_next[i] = exp_map(X[i], delta, mtype);
      }

      // Corrector weights.
      if (plasticity > 0.0 && total_w0 > 1e-15) {
        const std::vector<std::vector<double>> dW2 = eval_weight_rate(X_pred, W_pred, p_pred);
        for (std::size_t i = 0; i < n; ++i) {
          for (std::size_t j = i + 1; j < n; ++j) {
            const double wn = std::max(0.0, W[i][j] + 0.5 * h * (dW1[i][j] + dW2[i][j]));
            W[i][j] = wn;
            W[j][i] = wn;
          }
        }
        detail::normalize_symmetric_weights(W, total_w0);
        cur_power = detail::compute_power_centrality_fast(W, p_pred);
      }

      X.swap(X_next);
    }

    cur_drift = eval_drift(X, W);
    cum_e_grad += cur_drift.e_grad;
    cum_e_rot += cur_drift.e_rot;

    report.tangent_norm_history.push_back(cur_drift.rms_norm);
    report.power_gini_history.push_back(detail::compute_gini(cur_power));
    report.lyapunov_history.push_back(eval_lyapunov(X, W));
    if (params.return_trajectories) {
      report.state_trajectories.push_back(X);
    }
  }

  // Exact spectral centrality on final co-evolved relational graph W(T).
  const std::vector<double> final_power = detail::compute_spectral_power_centrality(W);
  const double final_pot = eval_lyapunov(X, W);
  const double final_tnorm = cur_drift.rms_norm;

  report.final_tangent_norm = final_tnorm;
  report.lyapunov_potential_final = final_pot;
  if (report.initial_tangent_norm > 1e-15) {
    report.equilibration_ratio = final_tnorm / report.initial_tangent_norm;
  } else {
    report.equilibration_ratio = (final_tnorm <= 1e-15) ? 0.0 : 1.0;
  }
  report.reached_quasi_equilibrium =
      (n <= 1) ||
      (final_tnorm < 1e-3) ||
      (final_tnorm < 2.5e-2 && report.initial_tangent_norm > 1e-12 &&
       report.equilibration_ratio < 0.05);

  // Exact orthogonal Helmholtz-Hodge energy shares.
  const double cum_e_tot = cum_e_grad + cum_e_rot;
  if (cum_e_tot > 1e-24) {
    report.gradient_energy_share = cum_e_grad / cum_e_tot;
    report.rotational_energy_share = cum_e_rot / cum_e_tot;
  } else {
    report.gradient_energy_share = 0.0;
    report.rotational_energy_share = 0.0;
  }

  // Intrinsic Frechet/Karcher centroids per community, intra-coherence, and inter-distance.
  report.community_centroids.resize(n_comms);
  double coh_sum = 0.0;
  for (std::size_t c = 0; c < n_comms; ++c) {
    std::vector<std::vector<double>> mem_states;
    mem_states.reserve(comm_members[c].size());
    for (std::size_t idx : comm_members[c]) {
      mem_states.push_back(X[idx]);
    }
    report.community_centroids[c] = intrinsic_frechet_mean(mem_states, {}, mtype);

    double disp = 0.0;
    for (const auto& st : mem_states) {
      disp += geodesic_distance(st, report.community_centroids[c], mtype);
    }
    const double mean_disp = mem_states.empty() ? 0.0 : (disp / static_cast<double>(mem_states.size()));
    coh_sum += std::exp(-mean_disp);
  }
  report.mean_intra_community_coherence =
      (n_comms > 0) ? (coh_sum / static_cast<double>(n_comms)) : 0.0;

  if (n_comms >= 2) {
    double pair_dist = 0.0;
    std::size_t pair_cnt = 0;
    for (std::size_t a = 0; a < n_comms; ++a) {
      for (std::size_t b = a + 1; b < n_comms; ++b) {
        pair_dist += geodesic_distance(
            report.community_centroids[a], report.community_centroids[b], mtype);
        ++pair_cnt;
      }
    }
    report.mean_inter_community_distance =
        (pair_cnt > 0) ? (pair_dist / static_cast<double>(pair_cnt)) : 0.0;
  } else {
    report.mean_inter_community_distance = 0.0;
  }

  // Global order parameter in [0, 1].
  if (n <= 1) {
    report.global_order_parameter = 1.0;
  } else if (mtype == ManifoldType::Hypersphere) {
    std::vector<double> mean_v(d, 0.0);
    const double inv_n = 1.0 / static_cast<double>(n);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t k = 0; k < d; ++k) mean_v[k] += inv_n * X[i][k];
    }
    report.global_order_parameter = std::clamp(detail::norm_euclid(mean_v), 0.0, 1.0);
  } else {
    const std::vector<double> g_mean = intrinsic_frechet_mean(X, {}, mtype);
    double g_disp = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      g_disp += geodesic_distance(X[i], g_mean, mtype);
    }
    report.global_order_parameter = std::exp(-g_disp / static_cast<double>(n));
  }

  // Emergent power hierarchy metrics.
  report.emergent_power_weights = final_power;
  report.emergent_power_gini = detail::compute_gini(final_power);
  report.emergent_power_entropy = detail::compute_normalized_entropy(final_power);
  if (!report.power_gini_history.empty()) {
    report.power_gini_history.back() = report.emergent_power_gini;
  }

  std::size_t best_idx = 0;
  for (std::size_t i = 1; i < n; ++i) {
    if (final_power[i] > final_power[best_idx]) best_idx = i;
  }
  report.dominant_center_agent = distinct_ids ? agents[best_idx].id : static_cast<int>(best_idx);
  report.dominant_center_share = final_power[best_idx];

  report.final_states = std::move(X);
  report.final_weights = std::move(W);
  return report;
}

}  // namespace klimax::manifold
