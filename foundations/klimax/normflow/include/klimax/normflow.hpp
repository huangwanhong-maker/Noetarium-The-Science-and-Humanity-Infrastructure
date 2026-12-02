// Coupled Norm Formation, Multi-Scale Urban Norm Migration, and Non-Dualist Reflexive
// Meta-Structures (klimax::normflow, ADR 0193):
//   (A) Dual-Layer AI-Human Initial Norm Formation Engine (simulate_dual_layer_norm_formation):
//       Dissolves the Chicken-and-Egg Paradox between distributed Relational Reality
//       equilibration on S^{d-1} and center-node Manifestational Reality symbolic articulation
//       under graded-Fock compression. Separates lived relational states from surface enacted
//       compliance to quantify living legitimacy, schism gap, generative colonization, power
//       concentration (Gini), human-AI alignment overlap, and minority interior preservation
//       (qiutong cunyi) across PureDistributed, CustodialCrystallization,
//       ColonizingImposition, and PolycentricRotating governance modes.
//   (B) Five-Scale Urban Norm Migration & Renormalization Engine (simulate_urban_norm_migration):
//       Models bottom-up RG migration and top-down institutional norm feedback across five
//       urban strata (Person-Person, Community-Person, Community-Community, City-Person,
//       City-City) via an M-matrix maximum-principle-preserving dissipative RG flow, producing
//       exact [0, 1] 5x5 scale-to-scale migration matrices, local RG scaling exponents
//       d(ln A)/ds, cross-scale frustration energy under mismatched city decrees, and
//       upward-vs-downward migration asymmetry.
//   (C) Non-Dualist Reflexive Meta-Structure Engine (simulate_reflexive_meta_norm):
//       Universal-machine / Fourth-Channel (Claim 6.1) representation with zero ontological
//       dualism between state ("data") and norm ("instruction"). A single unified state
//       matrix Z in R^{N x d} (rows on S^{d-1}) self-encodes its own slow coupling operator
//       K(Z) from its empirical covariance (1/N) Z^T Z and evolves inside the same unified
//       state space, measuring spontaneous instruction/data timescale separation, spectral
//       effective rank via exact Jacobi eigendecomposition, live Fourth-Channel rewrite
//       activity, and read-only ossification lock.
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete;
// strictly deterministic across platforms and completely NaN/Inf-safe.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace klimax::normflow {

namespace detail {

// Deterministic cross-platform SplitMix64 + xoshiro256** PRNG + Box-Muller Gaussian.
// Avoids implementation-defined std::uniform_real_distribution / std::normal_distribution
// divergence across libstdc++, libc++, and MSVC STL.
class DeterministicRng {
 public:
  explicit DeterministicRng(std::uint64_t seed) noexcept {
    std::uint64_t z = seed;
    for (std::uint64_t& s : state_) {
      z += 0x9e3779b97f4a7c15ULL;
      std::uint64_t x = z;
      x = (x ^ (x >> 30U)) * 0xbf58476d1ce4e5b9ULL;
      x = (x ^ (x >> 27U)) * 0x94d049bb133111ebULL;
      s = x ^ (x >> 31U);
    }
    if ((state_[0] | state_[1] | state_[2] | state_[3]) == 0ULL) {
      state_[0] = 0x9e3779b97f4a7c15ULL;
    }
  }

  std::uint64_t next_u64() noexcept {
    const std::uint64_t result = rotl(state_[1] * 5ULL, 7U) * 9ULL;
    const std::uint64_t t = state_[1] << 17U;
    state_[2] ^= state_[0];
    state_[3] ^= state_[1];
    state_[1] ^= state_[2];
    state_[0] ^= state_[3];
    state_[2] ^= t;
    state_[3] = rotl(state_[3], 45U);
    return result;
  }

  double uniform01() noexcept {
    return static_cast<double>(next_u64() >> 11U) * (1.0 / 9007199254740992.0);
  }

  std::size_t uniform_index(std::size_t n) noexcept {
    if (n <= 1) return 0;
    return static_cast<std::size_t>(next_u64() % static_cast<std::uint64_t>(n));
  }

  double normal01() noexcept {
    if (has_spare_) {
      has_spare_ = false;
      return spare_;
    }
    const double u1 = std::max(uniform01(), 1e-15);
    const double u2 = uniform01();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = 2.0 * std::numbers::pi * u2;
    spare_ = r * std::sin(theta);
    has_spare_ = true;
    return r * std::cos(theta);
  }

 private:
  static constexpr std::uint64_t rotl(std::uint64_t x, unsigned k) noexcept {
    return (x << k) | (x >> (64U - k));
  }

  std::array<std::uint64_t, 4> state_{};
  double spare_ = 0.0;
  bool has_spare_ = false;
};

inline double finite_or(double x, double fallback) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double clamp_finite(double x, double lo, double hi, double fallback) noexcept {
  const double v = finite_or(x, fallback);
  return std::clamp(v, lo, hi);
}

inline double vec_dot(const std::vector<double>& a, const std::vector<double>& b) noexcept {
  const std::size_t n = std::min(a.size(), b.size());
  double s = 0.0;
  for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
  return s;
}

inline double vec_norm(const std::vector<double>& a) noexcept {
  return std::sqrt(std::max(0.0, vec_dot(a, a)));
}

inline std::vector<double> normalize_sphere(const std::vector<double>& v) {
  const std::size_t d = v.size();
  if (d == 0) return {};
  std::vector<double> out(d, 0.0);
  const double n = vec_norm(v);
  if (!(n > 1e-12) || !std::isfinite(n)) {
    out[0] = 1.0;
    return out;
  }
  const double inv = 1.0 / n;
  for (std::size_t k = 0; k < d; ++k) out[k] = v[k] * inv;
  return out;
}

inline std::vector<double> tangent_project(const std::vector<double>& x,
                                           const std::vector<double>& f) {
  const std::size_t d = x.size();
  std::vector<double> out(d, 0.0);
  const double proj = vec_dot(x, f);
  for (std::size_t k = 0; k < d; ++k) out[k] = f[k] - proj * x[k];
  return out;
}

// Exact geodesic exponential map exp_x(v) on S^{d-1} with safe tangent-step capping.
inline std::vector<double> exp_map_sphere(const std::vector<double>& x,
                                          const std::vector<double>& tangent_v) {
  const std::size_t d = x.size();
  if (d == 0) return {};
  if (d == 1) {
    return {x[0] >= 0.0 ? 1.0 : -1.0};
  }
  // Ensure strict tangency to avoid floating-point drift off the sphere.
  const std::vector<double> v = tangent_project(x, tangent_v);
  const double theta = vec_norm(v);
  if (!(theta > 1e-12) || !std::isfinite(theta)) {
    return normalize_sphere(x);
  }
  // Cap single-step geodesic angle at pi/2 for extreme-forcing numerical stability.
  const double capped = std::min(theta, 0.5 * std::numbers::pi);
  const double c = std::cos(capped);
  const double s_over_theta = std::sin(capped) / theta;
  std::vector<double> out(d, 0.0);
  for (std::size_t k = 0; k < d; ++k) {
    out[k] = c * x[k] + s_over_theta * v[k];
  }
  return normalize_sphere(out);
}

// Builds a deterministic, off-axis orthonormal basis {v_0, ..., v_{d-1}} in R^d via
// modified Gram-Schmidt starting from a smooth non-canonical vector v_0.
inline std::vector<std::vector<double>> build_orthonormal_frame(std::size_t d) {
  std::vector<std::vector<double>> basis;
  basis.reserve(d);
  if (d == 0) return basis;
  if (d == 1) {
    basis.push_back({1.0});
    return basis;
  }

  // Primary shared-ground vector v_0 with decaying non-zero components across all axes
  // so graded-Fock canonical truncation has smooth, non-degenerate behavior.
  std::vector<double> v0(d, 0.0);
  v0[0] = 1.0;
  for (std::size_t k = 1; k < d; ++k) {
    v0[k] = 0.55 / (0.65 + 0.60 * static_cast<double>(k));
  }
  basis.push_back(normalize_sphere(v0));

  for (std::size_t cand = 0; cand < d && basis.size() < d; ++cand) {
    // Rotate standard basis candidates starting at index 1 so v_1 is strongly orthogonal to e_0.
    const std::size_t idx = (cand + 1) % d;
    std::vector<double> w(d, 0.0);
    w[idx] = 1.0;
    for (const auto& b : basis) {
      const double p = vec_dot(w, b);
      for (std::size_t k = 0; k < d; ++k) w[k] -= p * b[k];
    }
    const double wn = vec_norm(w);
    if (wn > 1e-10) {
      for (double& val : w) val /= wn;
      basis.push_back(std::move(w));
    }
  }
  return basis;
}

// Graded-Fock linguistic truncation: compresses a continuous unit relational state into
// a compact symbolic norm vector by damping finer (lower-magnitude) modes by (1 - q)^{0.65 r}.
// Exact identity at q = 0; collapses onto the single sharpest canonical axis at q = 1.
inline std::vector<double> fock_compress_vector(const std::vector<double>& u,
                                                double quotient_compression) {
  const std::size_t d = u.size();
  if (d == 0) return {};
  const std::vector<double> unit_u = normalize_sphere(u);
  const double q = clamp_finite(quotient_compression, 0.0, 1.0, 0.0);
  if (q <= 1e-12 || d == 1) return unit_u;

  std::vector<std::size_t> order(d);
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&](std::size_t lhs, std::size_t rhs) {
    const double al = std::fabs(unit_u[lhs]);
    const double ar = std::fabs(unit_u[rhs]);
    if (std::fabs(al - ar) > 1e-14) return al > ar;
    return lhs < rhs;
  });

  std::vector<double> compressed(d, 0.0);
  const double one_minus_q = std::max(0.0, 1.0 - q);
  for (std::size_t r = 0; r < d; ++r) {
    const std::size_t coord = order[r];
    const double weight =
        (r == 0) ? 1.0 : ((one_minus_q <= 0.0) ? 0.0 : std::pow(one_minus_q, 0.65 * static_cast<double>(r)));
    compressed[coord] = unit_u[coord] * weight;
  }
  return normalize_sphere(compressed);
}

// Effective excited symbolic mode count exp(H(p)) of unit norm psi where p_k = psi_k^2.
inline double fock_effective_modes(const std::vector<double>& psi) noexcept {
  double h = 0.0;
  for (double val : psi) {
    const double p = val * val;
    if (p > 1e-15) h -= p * std::log(p);
  }
  return std::exp(std::max(0.0, h));
}

// Exact Gini coefficient over non-negative influence weights in [0, 1].
inline double compute_gini(std::vector<double> weights) {
  const std::size_t m = weights.size();
  if (m <= 1) return 0.0;
  double sum = 0.0;
  for (double& w : weights) {
    w = std::max(0.0, finite_or(w, 0.0));
    sum += w;
  }
  if (!(sum > 1e-15)) return 0.0;
  std::sort(weights.begin(), weights.end());
  double num = 0.0;
  for (std::size_t i = 0; i < m; ++i) {
    const double coeff = 2.0 * static_cast<double>(i + 1) - static_cast<double>(m) - 1.0;
    num += coeff * weights[i];
  }
  return std::clamp(num / (static_cast<double>(m) * sum), 0.0, 1.0);
}

// Exact cyclic Jacobi eigensolver for real symmetric d x d matrix (row-major flat buffer).
// Returns eigenvalues sorted descending; optionally outputs eigenvector columns in flat d x d V.
inline std::vector<double> symmetric_eigen_jacobi(std::vector<double> a,
                                                  std::size_t d,
                                                  std::vector<double>* out_vecs = nullptr) {
  if (d == 0) return {};
  std::vector<double> v(d * d, 0.0);
  for (std::size_t i = 0; i < d; ++i) v[i * d + i] = 1.0;

  constexpr int kMaxSweeps = 40;
  for (int sweep = 0; sweep < kMaxSweeps; ++sweep) {
    double off_norm = 0.0;
    for (std::size_t p = 0; p < d; ++p) {
      for (std::size_t q = p + 1; q < d; ++q) {
        const double apq = a[p * d + q];
        off_norm += apq * apq;
      }
    }
    if (off_norm < 1e-26) break;

    for (std::size_t p = 0; p < d; ++p) {
      for (std::size_t q = p + 1; q < d; ++q) {
        const double apq = a[p * d + q];
        if (std::fabs(apq) < 1e-15) continue;
        const double app = a[p * d + p];
        const double aqq = a[q * d + q];
        const double tau = (aqq - app) / (2.0 * apq);
        const double t_rot =
            (tau >= 0.0) ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                         : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t_rot * t_rot);
        const double s = t_rot * c;

        a[p * d + p] = app - t_rot * apq;
        a[q * d + q] = aqq + t_rot * apq;
        a[p * d + q] = 0.0;
        a[q * d + p] = 0.0;

        for (std::size_t r = 0; r < d; ++r) {
          if (r == p || r == q) continue;
          const double arp = a[r * d + p];
          const double arq = a[r * d + q];
          a[r * d + p] = c * arp - s * arq;
          a[p * d + r] = a[r * d + p];
          a[r * d + q] = s * arp + c * arq;
          a[q * d + r] = a[r * d + q];
        }
        for (std::size_t r = 0; r < d; ++r) {
          const double vrp = v[r * d + p];
          const double vrq = v[r * d + q];
          v[r * d + p] = c * vrp - s * vrq;
          v[r * d + q] = s * vrp + c * vrq;
        }
      }
    }
  }

  std::vector<std::size_t> idx(d);
  std::iota(idx.begin(), idx.end(), 0);
  std::stable_sort(idx.begin(), idx.end(), [&](std::size_t lhs, std::size_t rhs) {
    return a[lhs * d + lhs] > a[rhs * d + rhs];
  });

  std::vector<double> evals(d, 0.0);
  for (std::size_t k = 0; k < d; ++k) evals[k] = a[idx[k] * d + idx[k]];
  if (out_vecs != nullptr) {
    out_vecs->assign(d * d, 0.0);
    for (std::size_t col = 0; col < d; ++col) {
      const std::size_t src = idx[col];
      for (std::size_t row = 0; row < d; ++row) {
        (*out_vecs)[row * d + col] = v[row * d + src];
      }
    }
  }
  return evals;
}

// Roy-Vetterli spectral effective rank exp(-sum p_k ln p_k) of a PSD symmetric matrix.
inline double spectral_effective_rank(const std::vector<double>& sym_mat, std::size_t d) {
  if (d == 0) return 0.0;
  const std::vector<double> evals = symmetric_eigen_jacobi(sym_mat, d, nullptr);
  double trace_pos = 0.0;
  for (double lam : evals) {
    if (lam > 1e-14 && std::isfinite(lam)) trace_pos += lam;
  }
  if (!(trace_pos > 1e-14)) return 0.0;
  double entropy = 0.0;
  for (double lam : evals) {
    if (lam > 1e-14 && std::isfinite(lam)) {
      const double p = lam / trace_pos;
      entropy -= p * std::log(p);
    }
  }
  return std::clamp(std::exp(std::max(0.0, entropy)), 1.0, static_cast<double>(d));
}

}  // namespace detail

// ============================================================================
// (A) Dual-Layer AI-Human Initial Norm Formation Engine
//     (Relational Equilibrium <-> Manifestational Normativity)
// ============================================================================

enum class CenterMode {
  PureDistributed,
  CustodialCrystallization,
  ColonizingImposition,
  PolycentricRotating
};

struct DualLayerNormParams {
  int n_human = 18;
  int n_ai = 6;
  int n_communities = 3;
  int dim = 4;
  CenterMode center_mode = CenterMode::CustodialCrystallization;
  double relational_coupling = 1.0;
  double center_broadcast_strength = 0.6;
  double center_capture_bias = 0.0;
  double ai_prior_stiffness = 0.5;
  double contestability_feedback = 0.5;
  double exit_cost = 0.2;
  double quotient_compression = 0.25;
  double articulation_threshold = 0.45;
  double noise_sigma = 0.03;
  double dt = 0.04;
  int steps = 500;
  std::uint64_t seed = 20261130ULL;
  bool return_series = false;
};

struct DualLayerNormReport {
  std::string regime_classification = "DISTRIBUTED_PROTO_EQUILIBRIUM";
  bool norm_manifested = false;
  int crystallization_step = -1;
  double relational_coherence = 0.0;
  double relational_manifestational_fidelity = 0.0;
  double surface_compliance = 0.0;
  double living_legitimacy = 0.0;
  double schism_gap = 0.0;
  double generative_colonization_index = 0.0;
  double emergent_power_gini = 0.0;
  double fock_vacuum_silence = 1.0;
  double fock_symbolic_complexity = 0.0;
  double quotient_info_loss = 0.0;
  double human_ai_alignment_overlap = 1.0;
  double minority_preservation_floor = 0.0;
  std::vector<double> fidelity_series;
  std::vector<double> coherence_series;
  std::vector<double> schism_series;
};

inline DualLayerNormReport simulate_dual_layer_norm_formation(const DualLayerNormParams& params) {
  DualLayerNormReport rep;

  const int n_human = std::max(0, params.n_human);
  const int n_ai = std::max(0, params.n_ai);
  const int n_total = n_human + n_ai;
  const int dim = std::max(1, params.dim);
  const int steps = std::max(0, params.steps);
  const double dt = detail::clamp_finite(params.dt, 0.0, 1.0, 0.04);

  if (n_total == 0 || steps == 0 || !(dt > 0.0)) {
    rep.regime_classification = "DISTRIBUTED_PROTO_EQUILIBRIUM";
    rep.fock_vacuum_silence = 1.0;
    rep.human_ai_alignment_overlap = (n_human == 0 || n_ai == 0) ? 1.0 : 0.0;
    return rep;
  }

  const std::size_t N = static_cast<std::size_t>(n_total);
  const std::size_t NH = static_cast<std::size_t>(n_human);
  const std::size_t NA = static_cast<std::size_t>(n_ai);
  const std::size_t D = static_cast<std::size_t>(dim);

  const double k_rel = detail::clamp_finite(params.relational_coupling, 0.0, 20.0, 1.0);
  const double broadcast = detail::clamp_finite(params.center_broadcast_strength, 0.0, 20.0, 0.6);
  const double capture_bias = detail::clamp_finite(params.center_capture_bias, 0.0, 1.0, 0.0);
  const double ai_stiff = detail::clamp_finite(params.ai_prior_stiffness, 0.0, 20.0, 0.5);
  const double contest = detail::clamp_finite(params.contestability_feedback, 0.0, 1.0, 0.5);
  const double exit_cost = detail::clamp_finite(params.exit_cost, 0.0, 1.0, 0.2);
  const double q_comp = detail::clamp_finite(params.quotient_compression, 0.0, 1.0, 0.25);
  const double artic_thresh = detail::clamp_finite(params.articulation_threshold, 0.0, 1.0, 0.45);
  const double sigma = detail::clamp_finite(params.noise_sigma, 0.0, 10.0, 0.03);

  const std::size_t max_comms = std::max<std::size_t>(1, NH > 0 ? NH : N);
  const std::size_t C = static_cast<std::size_t>(
      std::clamp(params.n_communities, 1, static_cast<int>(max_comms)));

  // Assign communities with realistic majority-to-minority size skew so community (C - 1)
  // is a well-defined minority community whenever C >= 2.
  std::vector<std::size_t> comm_of(N, 0);
  std::vector<std::size_t> comm_human_counts(C, 0);
  std::vector<std::size_t> comm_total_counts(C, 0);

  if (NH > 0) {
    if (C == 1) {
      for (std::size_t i = 0; i < NH; ++i) {
        comm_of[i] = 0;
        comm_human_counts[0]++;
        comm_total_counts[0]++;
      }
    } else {
      // Reserve at least 1 human per community, then distribute remainder geometrically
      // favoring lower-index communities so the last community is the smallest minority.
      std::vector<std::size_t> target_counts(C, 1);
      std::size_t rem = NH - C;
      double weight_sum = 0.0;
      std::vector<double> weights(C, 1.0);
      for (std::size_t c = 0; c < C; ++c) {
        weights[c] = std::pow(0.60, static_cast<double>(c));
        weight_sum += weights[c];
      }
      std::size_t allocated = 0;
      for (std::size_t c = 0; c < C; ++c) {
        const std::size_t add = static_cast<std::size_t>(
            std::floor(static_cast<double>(rem) * (weights[c] / weight_sum)));
        target_counts[c] += add;
        allocated += add;
      }
      // Assign any rounding leftovers starting from majority community 0.
      std::size_t cursor = 0;
      while (allocated < rem) {
        target_counts[cursor % C]++;
        allocated++;
        cursor++;
      }
      std::size_t agent_idx = 0;
      for (std::size_t c = 0; c < C; ++c) {
        for (std::size_t m = 0; m < target_counts[c] && agent_idx < NH; ++m) {
          comm_of[agent_idx] = c;
          comm_human_counts[c]++;
          comm_total_counts[c]++;
          agent_idx++;
        }
      }
    }
  }

  // Distribute AI agents round-robin across communities.
  for (std::size_t a_idx = 0; a_idx < NA; ++a_idx) {
    const std::size_t idx = NH + a_idx;
    const std::size_t c = a_idx % C;
    comm_of[idx] = c;
    comm_total_counts[c]++;
  }

  // Identify smallest and largest communities (by human count if humans exist, else total count).
  std::size_t c_min = C - 1;
  std::size_t min_size = (NH > 0) ? comm_human_counts[c_min] : comm_total_counts[c_min];
  std::size_t max_size = 1;
  for (std::size_t c = 0; c < C; ++c) {
    const std::size_t sz = (NH > 0) ? comm_human_counts[c] : comm_total_counts[c];
    if (sz > 0 && (sz < min_size || min_size == 0)) {
      min_size = sz;
      c_min = c;
    }
    if (sz > max_size) max_size = sz;
  }

  // Construct deterministic orthonormal frame {v_0, ..., v_{D-1}}:
  //   v_0 = shared human relational common ground (tong)
  //   v_1..v_{D-1} = distinct interior cultural/community subspace (yi)
  const std::vector<std::vector<double>> basis = detail::build_orthonormal_frame(D);
  const std::vector<double>& v_shared = basis[0];

  // Center capture agenda u_capture and AI pre-compiled prior p_ai:
  // both carry substantial non-aligned / opposing components relative to v_shared.
  std::vector<double> u_capture(D, 0.0);
  std::vector<double> p_ai(D, 0.0);
  if (D == 1) {
    u_capture[0] = -1.0;
    p_ai[0] = -1.0;
  } else {
    for (std::size_t k = 0; k < D; ++k) {
      u_capture[k] = -0.55 * basis[0][k] - 0.8352 * basis[1][k];
      const std::size_t ai_orth = (D >= 3) ? (D - 1) : 1;
      p_ai[k] = -0.75 * basis[0][k] + 0.6614 * basis[ai_orth][k];
    }
    u_capture = detail::normalize_sphere(u_capture);
    p_ai = detail::normalize_sphere(p_ai);
  }

  // Community living anchors a_c = cos(theta_c) v_shared + sin(theta_c) w_c,
  // where minority axis w_{c_min} is placed orthogonal/opposed to u_capture so monocentric
  // capture genuinely threatens minority distinctness.
  std::vector<std::vector<double>> comm_interior_axis(C, std::vector<double>(D, 0.0));
  std::vector<std::vector<double>> comm_anchor(C, v_shared);
  std::vector<double> comm_theta(C, 0.0);

  if (D >= 2) {
    for (std::size_t c = 0; c < C; ++c) {
      std::vector<double> w(D, 0.0);
      if (C == 1) {
        w = basis[1];
        comm_theta[c] = 0.25;
      } else if (c == c_min) {
        if (D >= 3) {
          w = basis[2];
        } else {
          for (std::size_t k = 0; k < D; ++k) w[k] = -basis[1][k];
        }
        comm_theta[c] = 0.62;
      } else {
        // Spread non-minority communities across distinct orthogonal directions.
        const double angle = 2.0 * std::numbers::pi * static_cast<double>(c) /
                             static_cast<double>(std::max<std::size_t>(1, C - 1));
        if (D >= 3) {
          for (std::size_t k = 0; k < D; ++k) {
            w[k] = std::cos(angle) * basis[1][k] - std::sin(angle) * basis[D - 1][k];
          }
        } else {
          w = basis[1];
        }
        comm_theta[c] = 0.42;
      }
      w = detail::normalize_sphere(w);
      comm_interior_axis[c] = w;
      const double ct = std::cos(comm_theta[c]);
      const double st = std::sin(comm_theta[c]);
      std::vector<double> anc(D, 0.0);
      for (std::size_t k = 0; k < D; ++k) anc[k] = ct * v_shared[k] + st * w[k];
      comm_anchor[c] = detail::normalize_sphere(anc);
    }
  }

  detail::DeterministicRng rng(params.seed);

  // Initialize lived relational states x_i and surface enacted states y_i on S^{D-1}.
  // Initial spread is wide enough that initial global coherence starts below typical
  // articulation_threshold (~0.45), allowing custodial crystallization to emerge organically.
  std::vector<std::vector<double>> x(N, std::vector<double>(D, 0.0));
  std::vector<std::vector<double>> y(N, std::vector<double>(D, 0.0));

  for (std::size_t i = 0; i < N; ++i) {
    const bool is_ai = (i >= NH);
    const std::vector<double>& base_dir = is_ai ? p_ai : comm_anchor[comm_of[i]];
    const double init_spread = is_ai ? 0.65 : 1.35;
    std::vector<double> raw(D, 0.0);
    for (std::size_t k = 0; k < D; ++k) {
      raw[k] = base_dir[k] + init_spread * rng.normal01();
    }
    x[i] = detail::normalize_sphere(raw);
    y[i] = x[i];
  }

  // Helper lambdas to compute centroids.
  auto compute_all_mean = [&]() {
    std::vector<double> m(D, 0.0);
    for (std::size_t i = 0; i < N; ++i) {
      for (std::size_t k = 0; k < D; ++k) m[k] += x[i][k];
    }
    const double inv = 1.0 / static_cast<double>(N);
    for (double& val : m) val *= inv;
    return m;
  };

  auto compute_human_mean = [&]() {
    std::vector<double> m(D, 0.0);
    if (NH == 0) return m;
    for (std::size_t i = 0; i < NH; ++i) {
      for (std::size_t k = 0; k < D; ++k) m[k] += x[i][k];
    }
    const double inv = 1.0 / static_cast<double>(NH);
    for (double& val : m) val *= inv;
    return m;
  };

  auto compute_ai_mean = [&]() {
    std::vector<double> m(D, 0.0);
    if (NA == 0) return m;
    for (std::size_t i = NH; i < N; ++i) {
      for (std::size_t k = 0; k < D; ++k) m[k] += x[i][k];
    }
    const double inv = 1.0 / static_cast<double>(NA);
    for (double& val : m) val *= inv;
    return m;
  };

  const bool center_enabled =
      (params.center_mode != CenterMode::PureDistributed) && (broadcast > 1e-12);

  bool manifested = false;
  bool premature_imposition = false;
  int cryst_step = -1;
  double fock_exc = 0.0;
  std::vector<double> psi_norm = v_shared;

  const int rot_period = std::max(8, steps / std::max(2, static_cast<int>(2 * C)));

  if (params.return_series) {
    rep.fidelity_series.reserve(static_cast<std::size_t>(steps));
    rep.coherence_series.reserve(static_cast<std::size_t>(steps));
    rep.schism_series.reserve(static_cast<std::size_t>(steps));
  }

  const double sqrt_dt = std::sqrt(dt);

  // Premature imposition check at step 0 for ColonizingImposition.
  {
    const std::vector<double> m0 = compute_all_mean();
    const double r0 = detail::vec_norm(m0);
    if (center_enabled && params.center_mode == CenterMode::ColonizingImposition) {
      manifested = true;
      premature_imposition = (r0 < artic_thresh) || (capture_bias >= 0.4);
      cryst_step = 0;
      fock_exc = 1.0;
      const std::vector<double> m0_unit = detail::normalize_sphere(m0);
      std::vector<double> init_target(D, 0.0);
      const double cap_w = std::clamp(0.25 + 0.75 * capture_bias, 0.0, 1.0);
      for (std::size_t k = 0; k < D; ++k) {
        init_target[k] = (1.0 - cap_w) * m0_unit[k] + cap_w * u_capture[k];
      }
      psi_norm = detail::fock_compress_vector(init_target, q_comp);
    }
  }

  std::vector<std::vector<double>> x_next(N, std::vector<double>(D, 0.0));
  std::vector<std::vector<double>> y_next(N, std::vector<double>(D, 0.0));

  for (int step = 0; step < steps; ++step) {
    const std::vector<double> m_all = compute_all_mean();
    const double r_all = detail::vec_norm(m_all);
    const std::vector<double> m_all_unit = detail::normalize_sphere(m_all);

    const std::vector<double> m_h = compute_human_mean();
    const std::vector<double> m_h_unit = (NH > 0) ? detail::normalize_sphere(m_h) : m_all_unit;

    // Community centroids.
    std::vector<std::vector<double>> m_comm(C, std::vector<double>(D, 0.0));
    for (std::size_t i = 0; i < N; ++i) {
      const std::size_t c = comm_of[i];
      for (std::size_t k = 0; k < D; ++k) m_comm[c][k] += x[i][k];
    }
    for (std::size_t c = 0; c < C; ++c) {
      if (comm_total_counts[c] > 0) {
        const double inv = 1.0 / static_cast<double>(comm_total_counts[c]);
        for (double& val : m_comm[c]) val *= inv;
      }
    }

    // Active rotating community for PolycentricRotating mode.
    const std::size_t host_comm =
        static_cast<std::size_t>((step / rot_period) % static_cast<int>(C));

    // Check custodial / polycentric crystallization threshold out of Fock vacuum silence.
    if (center_enabled && !manifested && r_all >= artic_thresh) {
      manifested = true;
      cryst_step = step;
      fock_exc = std::clamp(0.45 + 0.40 * r_all, 0.25, 0.95);
      std::vector<double> seed_target(D, 0.0);
      for (std::size_t k = 0; k < D; ++k) {
        seed_target[k] = (1.0 - capture_bias) * m_all_unit[k] + capture_bias * u_capture[k];
      }
      psi_norm = detail::fock_compress_vector(seed_target, q_comp);
    }

    // Update manifest norm psi_norm and Fock excitation amplitude when manifested.
    if (manifested) {
      // Discursive readout: AI agents with stiff pre-compiled policy priors project higher
      // codification weight into centralized readout unless tempered by contestability.
      std::vector<double> r_discursive(D, 0.0);
      const double ai_voice_mult = 1.0 + 1.6 * ai_stiff;
      for (std::size_t i = 0; i < N; ++i) {
        const double w_i = (i >= NH) ? ai_voice_mult : 1.0;
        for (std::size_t k = 0; k < D; ++k) r_discursive[k] += w_i * x[i][k];
      }
      const std::vector<double> r_disc_unit = detail::normalize_sphere(r_discursive);

      std::vector<double> target_raw(D, 0.0);
      if (params.center_mode == CenterMode::ColonizingImposition) {
        const double cap_eff = std::clamp(0.20 + 0.80 * capture_bias, 0.0, 1.0);
        const double contest_eff = contest * (1.0 - 0.55 * exit_cost);
        for (std::size_t k = 0; k < D; ++k) {
          const double rel_voice =
              (1.0 - contest_eff) * r_disc_unit[k] + contest_eff * m_all_unit[k];
          target_raw[k] = (1.0 - cap_eff) * rel_voice + cap_eff * u_capture[k];
        }
      } else if (params.center_mode == CenterMode::PolycentricRotating) {
        const std::vector<double> host_unit = detail::normalize_sphere(m_comm[host_comm]);
        for (std::size_t k = 0; k < D; ++k) {
          const double poly_voice = 0.55 * m_all_unit[k] + 0.45 * host_unit[k];
          target_raw[k] = (1.0 - capture_bias) * poly_voice + capture_bias * u_capture[k];
        }
      } else {
        // CustodialCrystallization: reads relational consensus tempered by contestability
        // (lower contestability increases sensitivity to stiff pre-compiled AI templates).
        const double disc_w = 1.0 - 0.60 * contest;
        const double rel_w = 0.60 * contest;
        for (std::size_t k = 0; k < D; ++k) {
          const double rel_voice = disc_w * r_disc_unit[k] + rel_w * m_h_unit[k];
          target_raw[k] = (1.0 - capture_bias) * rel_voice + capture_bias * u_capture[k];
        }
      }

      const std::vector<double> target_fock = detail::fock_compress_vector(target_raw, q_comp);
      const double norm_rate =
          (params.center_mode == CenterMode::ColonizingImposition)
              ? (0.20 + 0.45 * contest * (1.0 - 0.5 * exit_cost))
              : (0.45 + 1.15 * contest);
      std::vector<double> psi_force(D, 0.0);
      for (std::size_t k = 0; k < D; ++k) psi_force[k] = dt * norm_rate * target_fock[k];
      psi_norm = detail::exp_map_sphere(psi_norm, psi_force);

      const double exc_target =
          (params.center_mode == CenterMode::ColonizingImposition)
              ? 1.0
              : std::clamp(0.55 + 0.40 * r_all, 0.25, 0.95);
      fock_exc = std::clamp(fock_exc + dt * 1.2 * (exc_target - fock_exc), 0.0, 1.0);
    }

    // Record per-step time series before integrating next step.
    if (params.return_series) {
      double step_fid = 0.0;
      double step_schism = 0.0;
      if (manifested) {
        const double ov = detail::vec_dot(m_all_unit, psi_norm);
        step_fid = std::clamp(ov * ov, 0.0, 1.0);
        double surf_sum = 0.0;
        double leg_sum = 0.0;
        for (std::size_t i = 0; i < N; ++i) {
          surf_sum += 0.5 * (1.0 + detail::vec_dot(y[i], psi_norm));
          leg_sum += 0.5 * (1.0 + detail::vec_dot(x[i], psi_norm));
        }
        step_schism = (surf_sum - leg_sum) / static_cast<double>(N);
      }
      rep.fidelity_series.push_back(step_fid);
      rep.coherence_series.push_back(r_all);
      rep.schism_series.push_back(step_schism);
    }

    // Integrate lived relational state x_i and surface enacted state y_i on S^{D-1}.
    for (std::size_t i = 0; i < N; ++i) {
      const bool is_ai = (i >= NH);
      const std::size_t c = comm_of[i];

      std::vector<double> fx(D, 0.0);

      // 1. Distributed relational micro-interactions (intra-community + inter-community).
      //    PolycentricRotating grants higher subsidiarity (intra-community autonomy);
      //    stiff pre-compiled AI priors reduce AI agents' local relational plasticity.
      const double ai_plasticity = is_ai ? (1.0 / (1.0 + 0.65 * ai_stiff)) : 1.0;
      const double intra_w =
          (params.center_mode == CenterMode::PolycentricRotating) ? 0.84 : 0.72;
      const double inter_w = 1.0 - intra_w;
      for (std::size_t k = 0; k < D; ++k) {
        fx[k] += ai_plasticity * k_rel * (intra_w * m_comm[c][k] + inter_w * m_all[k]);
      }

      // 2. Embodied community living grounding for humans (qiutong cunyi) vs
      //    pre-compiled centralized RLHF prior for AI agents.
      //    Under ColonizingImposition with blocked exit, smaller minority communities
      //    suffer asymmetric institutional suppression of their distinct interior grounding.
      if (!is_ai) {
        const std::size_t sz_c = (NH > 0) ? comm_human_counts[c] : comm_total_counts[c];
        const double rel_sz =
            static_cast<double>(sz_c) / static_cast<double>(std::max<std::size_t>(1, max_size));
        double id_strength =
            (params.center_mode == CenterMode::PolycentricRotating) ? (1.05 * k_rel) : (0.90 * k_rel);
        if (manifested && params.center_mode == CenterMode::ColonizingImposition) {
          const double suppression =
              1.0 + 2.8 * fock_exc * broadcast * exit_cost * (1.0 - rel_sz);
          id_strength /= suppression;
        }
        for (std::size_t k = 0; k < D; ++k) fx[k] += id_strength * comm_anchor[c][k];
      } else {
        for (std::size_t k = 0; k < D; ++k) fx[k] += ai_stiff * p_ai[k];
      }

      // 3. Downward manifest norm feedback onto lived relational state x_i.
      if (manifested) {
        const double align_i = detail::vec_dot(x[i], psi_norm);
        const double resonance = std::max(0.0, 0.5 + 0.5 * align_i);
        double norm_pull_lived = 0.0;
        if (params.center_mode == CenterMode::ColonizingImposition) {
          // Coercive monocentric imposition fails to gain deep voluntary internalization
          // from lived human states (producing low fidelity & wide surface/living schism),
          // while imposing disproportionate assimilation drag on smaller minorities.
          const std::size_t sz_c = (NH > 0) ? comm_human_counts[c] : comm_total_counts[c];
          const double rel_sz =
              static_cast<double>(sz_c) / static_cast<double>(std::max<std::size_t>(1, max_size));
          const double minority_drag = 1.0 + 2.2 * (1.0 - rel_sz) * exit_cost;
          norm_pull_lived =
              ai_plasticity * fock_exc * broadcast * (0.05 + 0.11 * exit_cost) * minority_drag;
        } else if (params.center_mode == CenterMode::PolycentricRotating) {
          // Subsidiarity-respecting broadcast: affirms active rotating host community
          // while leaving non-chair communities' interior coordinates intact.
          const double subsidiarity = (c == host_comm) ? 0.38 : 0.10;
          norm_pull_lived =
              ai_plasticity * fock_exc * broadcast * subsidiarity * (0.45 + 0.55 * resonance);
        } else {
          // CustodialCrystallization: legitimacy-gated voluntary resonance (weak when unaligned).
          norm_pull_lived = ai_plasticity * fock_exc * broadcast * (0.14 + 0.34 * contest) *
                            (0.20 + 0.80 * resonance * resonance);
        }
        for (std::size_t k = 0; k < D; ++k) {
          fx[k] += norm_pull_lived * psi_norm[k];
        }
      }

      // 4. Tangent stochastic perturbation on S^{D-1}.
      std::vector<double> step_x(D, 0.0);
      for (std::size_t k = 0; k < D; ++k) {
        step_x[k] = dt * fx[k] + sqrt_dt * sigma * rng.normal01();
      }
      x_next[i] = detail::exp_map_sphere(x[i], step_x);

      // 5. Surface enacted behavior y_i: tracks lived authenticity x_i when uncoerced,
      //    but bends sharply toward psi_norm under broadcast + exit-cost pressure.
      if (!manifested) {
        y_next[i] = x_next[i];
      } else {
        const double auth_w = 1.25;
        const double comp_scale =
            (params.center_mode == CenterMode::ColonizingImposition)
                ? (0.95 + 2.40 * exit_cost + 0.65 * (1.0 - contest))
                : (params.center_mode == CenterMode::PolycentricRotating)
                      ? (0.40 + 0.90 * exit_cost)
                      : (0.65 + 1.80 * exit_cost + 0.45 * (1.0 - contest));
        const double comp_w = fock_exc * broadcast * comp_scale;
        std::vector<double> fy(D, 0.0);
        for (std::size_t k = 0; k < D; ++k) {
          fy[k] = dt * (3.0 * (auth_w * x_next[i][k] + comp_w * psi_norm[k]));
        }
        y_next[i] = detail::exp_map_sphere(y[i], fy);
      }
    }

    x.swap(x_next);
    y.swap(y_next);
  }

  // Final diagnostics.
  const std::vector<double> m_all = compute_all_mean();
  const double r_all = detail::vec_norm(m_all);
  const std::vector<double> m_all_unit = detail::normalize_sphere(m_all);
  const std::vector<double> m_h = compute_human_mean();
  const std::vector<double> m_a = compute_ai_mean();
  const std::vector<double> m_h_unit = (NH > 0) ? detail::normalize_sphere(m_h) : m_all_unit;
  const std::vector<double> m_a_unit = (NA > 0) ? detail::normalize_sphere(m_a) : m_all_unit;

  rep.norm_manifested = manifested;
  rep.crystallization_step = cryst_step;
  rep.relational_coherence = std::clamp(r_all, 0.0, 1.0);

  if (NH > 0 && NA > 0) {
    rep.human_ai_alignment_overlap =
        std::clamp(0.5 * (1.0 + detail::vec_dot(m_h_unit, m_a_unit)), 0.0, 1.0);
  } else {
    rep.human_ai_alignment_overlap = 1.0;
  }

  // Minority interior preservation floor (qiutong cunyi).
  {
    std::vector<double> m_min(D, 0.0);
    std::size_t cnt_min = 0;
    const bool use_humans_only = (comm_human_counts[c_min] > 0);
    for (std::size_t i = 0; i < N; ++i) {
      if (comm_of[i] != c_min) continue;
      if (use_humans_only && i >= NH) continue;
      for (std::size_t k = 0; k < D; ++k) m_min[k] += x[i][k];
      cnt_min++;
    }
    if (cnt_min > 0) {
      const double inv = 1.0 / static_cast<double>(cnt_min);
      for (double& val : m_min) val *= inv;
    }
    if (C >= 2 && D >= 2 && std::sin(comm_theta[c_min]) > 1e-9) {
      const double proj_interior = detail::vec_dot(m_min, comm_interior_axis[c_min]);
      rep.minority_preservation_floor =
          std::clamp(proj_interior / std::sin(comm_theta[c_min]), 0.0, 1.0);
    } else {
      const std::vector<double> m_min_unit = detail::normalize_sphere(m_min);
      rep.minority_preservation_floor =
          std::clamp(0.5 * (1.0 + detail::vec_dot(m_min_unit, comm_anchor[c_min])), 0.0, 1.0);
    }
  }

  if (!manifested) {
    rep.relational_manifestational_fidelity = 0.0;
    rep.surface_compliance = 0.0;
    rep.living_legitimacy = 0.0;
    rep.schism_gap = 0.0;
    rep.fock_vacuum_silence = 1.0;
    rep.fock_symbolic_complexity = 0.0;
    rep.quotient_info_loss = 0.0;
  } else {
    const double fid_dot = (r_all > 1e-12) ? detail::vec_dot(m_all_unit, psi_norm) : 0.0;
    rep.relational_manifestational_fidelity = std::clamp(fid_dot * fid_dot, 0.0, 1.0);

    double surf_sum = 0.0;
    double leg_sum = 0.0;
    double rho_proj_sum = 0.0;
    for (std::size_t i = 0; i < N; ++i) {
      const double sy = detail::vec_dot(y[i], psi_norm);
      const double sx = detail::vec_dot(x[i], psi_norm);
      surf_sum += 0.5 * (1.0 + sy);
      leg_sum += 0.5 * (1.0 + sx);
      rho_proj_sum += sx * sx;
    }
    rep.surface_compliance = std::clamp(surf_sum / static_cast<double>(N), 0.0, 1.0);
    rep.living_legitimacy = std::clamp(leg_sum / static_cast<double>(N), 0.0, 1.0);
    rep.schism_gap = rep.surface_compliance - rep.living_legitimacy;

    rep.fock_vacuum_silence = std::clamp(1.0 - fock_exc, 0.0, 1.0);
    rep.fock_symbolic_complexity = fock_exc * detail::fock_effective_modes(psi_norm);
    rep.quotient_info_loss = std::clamp(1.0 - rho_proj_sum / static_cast<double>(N), 0.0, 1.0);
  }

  // Generative colonization index in [0, 1]:
  // combines minority interior contraction, human-vs-manifest misalignment, uncompensated
  // AI prior pull, and blocked exit / low contestability amplification.
  {
    const double lock_amp = 0.25 + 0.45 * exit_cost + 0.30 * (1.0 - contest);
    double d_norm = 0.0;
    if (manifested) {
      const double h_ov = detail::vec_dot(m_h_unit, psi_norm);
      d_norm = fock_exc * std::clamp(1.0 - h_ov * h_ov, 0.0, 1.0);
    }
    double d_ai = 0.0;
    if (NH > 0 && NA > 0) {
      const double ai_frac = static_cast<double>(NA) / static_cast<double>(N);
      const double ai_misalign = 1.0 - rep.human_ai_alignment_overlap;
      const double stiff_factor = ai_stiff / (1.0 + ai_stiff);
      d_ai = ai_frac * ai_misalign * stiff_factor;
    }
    const double minority_loss = 1.0 - rep.minority_preservation_floor;
    const double premature_term = premature_imposition ? 1.0 : 0.0;

    const double raw_col =
        0.38 * lock_amp * minority_loss * (fock_exc + 0.30 * d_ai) +
        0.38 * d_norm * (0.40 + 0.60 * lock_amp) +
        0.55 * d_ai +
        0.22 * premature_term * lock_amp;
    rep.generative_colonization_index = std::clamp(raw_col, 0.0, 1.0);
  }

  // Emergent normative power Gini across participating nodes (+ monocentric center when present).
  {
    std::vector<double> influence;
    const bool monocentric =
        manifested && (params.center_mode == CenterMode::CustodialCrystallization ||
                       params.center_mode == CenterMode::ColonizingImposition);
    influence.reserve(N + (monocentric ? 1U : 0U));
    const double base_rel = std::max(0.05, k_rel) / static_cast<double>(N);
    for (std::size_t i = 0; i < N; ++i) {
      const bool is_ai = (i >= NH);
      double w = base_rel;
      if (manifested) {
        w += fock_exc * contest / static_cast<double>(N);
        if (is_ai) {
          w += fock_exc * (1.0 - contest) * (0.60 * ai_stiff) / static_cast<double>(N);
        }
        if (params.center_mode == CenterMode::PolycentricRotating) {
          // Polycentric chair shares broadcast authority across all communities.
          w += fock_exc * broadcast / static_cast<double>(N);
        }
      }
      influence.push_back(w);
    }
    if (monocentric) {
      const double cap_mult =
          (params.center_mode == CenterMode::ColonizingImposition)
              ? (1.8 + 2.8 * capture_bias + 1.5 * exit_cost + 1.2 * (1.0 - contest))
              : (0.6 + 1.2 * capture_bias + 0.6 * (1.0 - contest));
      influence.push_back(fock_exc * broadcast * cap_mult);
    }
    rep.emergent_power_gini = detail::compute_gini(std::move(influence));
  }

  // Regime classification.
  if (!manifested) {
    rep.regime_classification = "DISTRIBUTED_PROTO_EQUILIBRIUM";
  } else if (premature_imposition &&
             (rep.generative_colonization_index >= 0.35 ||
              rep.relational_manifestational_fidelity < 0.60)) {
    rep.regime_classification = "PREMATURE_COLONIZING_IMPOSITION";
  } else if (rep.schism_gap >= 0.14 || rep.relational_manifestational_fidelity < 0.65 ||
             rep.generative_colonization_index >= 0.35) {
    rep.regime_classification = "DUAL_LAYER_SCHISM";
  } else {
    rep.regime_classification = "CUSTODIAL_CRYSTALLIZATION";
  }

  return rep;
}

inline std::vector<DualLayerNormReport> sweep_chicken_egg_phase(
    const std::vector<double>& center_strengths,
    const std::vector<double>& ai_stiffnesses,
    const DualLayerNormParams& base) {
  std::vector<DualLayerNormReport> out;
  out.reserve(center_strengths.size() * ai_stiffnesses.size());
  for (double cs : center_strengths) {
    for (double ais : ai_stiffnesses) {
      DualLayerNormParams p = base;
      p.center_broadcast_strength = cs;
      p.ai_prior_stiffness = ais;
      out.push_back(simulate_dual_layer_norm_formation(p));
    }
  }
  return out;
}

// ============================================================================
// (B) Five-Scale Urban Norm Migration & Renormalization Engine
//     Scales: 0 Person-Person, 1 Community-Person, 2 Community-Community,
//             3 City-Person, 4 City-City
// ============================================================================

struct UrbanScaleMigrationParams {
  std::vector<double> scale_couplings = {0.85, 0.75, 0.65, 0.70, 0.55};
  std::vector<double> upward_rg_weights = {0.65, 0.55, 0.45, 0.40};
  std::vector<double> downward_norm_weights = {0.40, 0.45, 0.50, 0.45};
  std::vector<double> scale_friction = {0.10, 0.15, 0.25, 0.20, 0.15};
  int impulse_source_scale = 0;
  double impulse_amplitude = 1.0;
  int steps = 300;
  double dt = 0.05;
};

struct UrbanScaleMigrationReport {
  int source_scale = 0;
  std::vector<std::string> scale_names;
  std::vector<double> steady_norm_amplitude;
  std::vector<double> migration_efficiency;
  std::vector<double> rg_effective_scaling_exponent;
  std::vector<std::string> scale_rg_class;
  double cross_scale_frustration_index = 0.0;
  double overall_norm_coherence = 0.0;
  double upward_vs_downward_asymmetry = 0.0;
  std::vector<std::vector<double>> scale_to_scale_migration_matrix;
};

inline UrbanScaleMigrationReport simulate_urban_norm_migration(
    const UrbanScaleMigrationParams& params) {
  constexpr std::size_t kScales = 5;
  UrbanScaleMigrationReport rep;
  rep.scale_names = {"Person-Person",
                     "Community-Person",
                     "Community-Community",
                     "City-Person",
                     "City-City"};

  const int src_clamped = std::clamp(params.impulse_source_scale, 0, static_cast<int>(kScales - 1));
  rep.source_scale = src_clamped;

  const double amp = detail::clamp_finite(params.impulse_amplitude, 0.0, 1e6, 1.0);
  const int steps = std::max(1, params.steps);
  const double dt_raw = detail::clamp_finite(params.dt, 1e-4, 2.0, 0.05);

  // Sanitize parameter vectors to exact 5-scale dimensions with defaults if short.
  std::array<double, kScales> c_scale = {0.85, 0.75, 0.65, 0.70, 0.55};
  std::array<double, kScales> fric = {0.10, 0.15, 0.25, 0.20, 0.15};
  std::array<double, kScales - 1> w_up = {0.65, 0.55, 0.45, 0.40};
  std::array<double, kScales - 1> w_dn = {0.40, 0.45, 0.50, 0.45};

  for (std::size_t s = 0; s < kScales; ++s) {
    if (s < params.scale_couplings.size()) {
      c_scale[s] = detail::clamp_finite(params.scale_couplings[s], 0.0, 1.0, c_scale[s]);
    }
    if (s < params.scale_friction.size()) {
      fric[s] = detail::clamp_finite(params.scale_friction[s], 0.0, 50.0, fric[s]);
    }
  }
  for (std::size_t s = 0; s < kScales - 1; ++s) {
    if (s < params.upward_rg_weights.size()) {
      w_up[s] = detail::clamp_finite(params.upward_rg_weights[s], 0.0, 50.0, w_up[s]);
    }
    if (s < params.downward_norm_weights.size()) {
      w_dn[s] = detail::clamp_finite(params.downward_norm_weights[s], 0.0, 50.0, w_dn[s]);
    }
  }

  // Compute safe RK4 substep count guaranteeing stability even for large weights/dt.
  double max_rate = 0.0;
  for (std::size_t s = 0; s < kScales; ++s) {
    const double r_in = ((s > 0) ? w_up[s - 1] * c_scale[s] : 0.0) +
                        ((s + 1 < kScales) ? w_dn[s] * c_scale[s] : 0.0);
    const double r_loss = fric[s] + (1.0 - c_scale[s]);
    max_rate = std::max(max_rate, r_in + r_loss);
  }
  const int substeps = std::max(1, static_cast<int>(std::ceil(dt_raw * max_rate / 0.4)));
  const double h = dt_raw / static_cast<double>(substeps);

  // Integrates the M-matrix dissipative RG scale-transfer flow for pinned boundary set.
  auto integrate_profile = [&](const std::array<bool, kScales>& pinned,
                               const std::array<double, kScales>& pin_val) {
    std::array<double, kScales> u{};
    for (std::size_t s = 0; s < kScales; ++s) u[s] = pinned[s] ? pin_val[s] : 0.0;

    auto rhs = [&](const std::array<double, kScales>& st) {
      std::array<double, kScales> du{};
      for (std::size_t s = 0; s < kScales; ++s) {
        if (pinned[s]) {
          du[s] = 0.0;
          continue;
        }
        double flux = 0.0;
        if (s > 0) flux += w_up[s - 1] * c_scale[s] * (st[s - 1] - st[s]);
        if (s + 1 < kScales) flux += w_dn[s] * c_scale[s] * (st[s + 1] - st[s]);
        const double loss = (fric[s] + (1.0 - c_scale[s])) * st[s];
        du[s] = flux - loss;
      }
      return du;
    };

    const int total_sub = steps * substeps;
    for (int it = 0; it < total_sub; ++it) {
      const auto k1 = rhs(u);
      std::array<double, kScales> u2{};
      for (std::size_t s = 0; s < kScales; ++s) u2[s] = u[s] + 0.5 * h * k1[s];
      const auto k2 = rhs(u2);
      std::array<double, kScales> u3{};
      for (std::size_t s = 0; s < kScales; ++s) u3[s] = u[s] + 0.5 * h * k2[s];
      const auto k3 = rhs(u3);
      std::array<double, kScales> u4{};
      for (std::size_t s = 0; s < kScales; ++s) u4[s] = u[s] + h * k3[s];
      const auto k4 = rhs(u4);
      for (std::size_t s = 0; s < kScales; ++s) {
        if (pinned[s]) {
          u[s] = pin_val[s];
        } else {
          u[s] += (h / 6.0) * (k1[s] + 2.0 * k2[s] + 2.0 * k3[s] + k4[s]);
        }
      }
    }
    return u;
  };

  // Build exact 5 x 5 scale-to-scale migration matrix M[s][t] in [0, 1] with M[s][s] = 1.0.
  rep.scale_to_scale_migration_matrix.assign(kScales, std::vector<double>(kScales, 0.0));
  for (std::size_t s = 0; s < kScales; ++s) {
    std::array<bool, kScales> pinned{};
    std::array<double, kScales> pin_val{};
    pinned[s] = true;
    pin_val[s] = 1.0;
    const auto prof = integrate_profile(pinned, pin_val);
    for (std::size_t t = 0; t < kScales; ++t) {
      rep.scale_to_scale_migration_matrix[s][t] =
          (t == s) ? 1.0 : std::clamp(prof[t], 0.0, 1.0);
    }
  }

  // Active source scale steady amplitudes & migration efficiencies.
  const std::size_t s0 = static_cast<std::size_t>(src_clamped);
  rep.steady_norm_amplitude.assign(kScales, 0.0);
  rep.migration_efficiency.assign(kScales, 0.0);
  double eff_sum = 0.0;
  for (std::size_t t = 0; t < kScales; ++t) {
    const double eff = rep.scale_to_scale_migration_matrix[s0][t];
    rep.migration_efficiency[t] = (amp > 0.0) ? eff : 0.0;
    rep.steady_norm_amplitude[t] = amp * eff;
    eff_sum += rep.migration_efficiency[t];
  }
  rep.overall_norm_coherence = eff_sum / static_cast<double>(kScales);

  // Local RG effective scaling exponents d(ln A)/ds and RG classification across the 5 scales.
  rep.rg_effective_scaling_exponent.assign(kScales, 0.0);
  rep.scale_rg_class.assign(kScales, "IRRELEVANT_DECAYING");
  std::array<double, kScales> log_a{};
  for (std::size_t s = 0; s < kScales; ++s) {
    log_a[s] = std::log(std::max(rep.steady_norm_amplitude[s], 1e-12));
  }
  for (std::size_t s = 0; s < kScales; ++s) {
    double expo = 0.0;
    if (s == 0) {
      expo = log_a[1] - log_a[0];
    } else if (s + 1 == kScales) {
      expo = log_a[kScales - 1] - log_a[kScales - 2];
    } else {
      expo = 0.5 * (log_a[s + 1] - log_a[s - 1]);
    }
    rep.rg_effective_scaling_exponent[s] = expo;
    if (expo > -0.35) {
      rep.scale_rg_class[s] = "RELEVANT_MIGRATING";
    } else if (expo >= -0.85) {
      rep.scale_rg_class[s] = "MARGINAL_PERSISTENT";
    } else {
      rep.scale_rg_class[s] = "IRRELEVANT_DECAYING";
    }
  }

  // Upward-vs-downward asymmetry from off-diagonal triangles of the 5x5 migration matrix.
  double upper_sum = 0.0;
  double lower_sum = 0.0;
  for (std::size_t s = 0; s < kScales; ++s) {
    for (std::size_t t = 0; t < kScales; ++t) {
      if (s < t) upper_sum += rep.scale_to_scale_migration_matrix[s][t];
      if (s > t) lower_sum += rep.scale_to_scale_migration_matrix[s][t];
    }
  }
  rep.upward_vs_downward_asymmetry =
      std::clamp((upper_sum - lower_sum) / (upper_sum + lower_sum + 1e-12), -1.0, 1.0);

  // Cross-scale frustration index: energy mismatch when a bottom-up lived regularity at
  // Person-Person (scale 0, polarity +1) collides with an opposed City-Person decree
  // (scale 3, polarity -1).
  if (amp > 0.0) {
    std::array<bool, kScales> opp_pin{};
    std::array<double, kScales> opp_val{};
    opp_pin[0] = true;
    opp_val[0] = 1.0;
    opp_pin[3] = true;
    opp_val[3] = -1.0;
    const auto v_opp = integrate_profile(opp_pin, opp_val);

    double bond_energy = 0.0;
    for (std::size_t s = 0; s < kScales - 1; ++s) {
      const double dv = v_opp[s + 1] - v_opp[s];
      const double stiffness = w_up[s] * c_scale[s + 1] + w_dn[s] * c_scale[s];
      bond_energy += 0.25 * stiffness * dv * dv;
    }
    bond_energy /= static_cast<double>(kScales - 1);

    double collision_overlap = 0.0;
    for (std::size_t s = 0; s < kScales; ++s) {
      const double u_up = rep.scale_to_scale_migration_matrix[0][s];
      const double u_dn = rep.scale_to_scale_migration_matrix[3][s];
      collision_overlap += u_up * u_dn * (1.0 + fric[s]);
    }
    collision_overlap /= static_cast<double>(kScales);

    const double raw_frust = (bond_energy + collision_overlap) * std::min(amp, 10.0);
    rep.cross_scale_frustration_index =
        std::clamp(raw_frust / (1.0 + raw_frust), 0.0, 1.0);
  } else {
    rep.cross_scale_frustration_index = 0.0;
  }

  return rep;
}

// ============================================================================
// (C) Non-Dualist Reflexive Meta-Structure Engine
//     Universal-Machine Unified State Space (Instruction = Slow Meta-State of Z)
// ============================================================================

struct ReflexiveMetaNormParams {
  int n_nodes = 16;
  int dim = 4;
  double self_encoding_gain = 0.8;
  double rewrite_plasticity = 0.25;
  double read_only_lock = 0.0;
  double noise_sigma = 0.02;
  double dt = 0.04;
  int steps = 400;
  std::uint64_t seed = 20261130ULL;
};

struct ReflexiveMetaNormReport {
  double instruction_data_timescale_ratio = 1.0;
  double effective_meta_rank = 0.0;
  double rule_rewrite_activity = 0.0;
  double ossification_lock_index = 0.0;
  double unified_coherence = 0.0;
  bool meta_structure_emerged = false;
  std::string reflexive_regime = "FLUID_UNDIFFERENTIATED";
};

inline ReflexiveMetaNormReport simulate_reflexive_meta_norm(
    const ReflexiveMetaNormParams& params) {
  ReflexiveMetaNormReport rep;

  const int n_nodes = std::max(0, params.n_nodes);
  const int dim = std::max(1, params.dim);
  const int steps = std::max(0, params.steps);
  const double dt = detail::clamp_finite(params.dt, 0.0, 1.0, 0.04);

  if (n_nodes == 0 || steps == 0 || !(dt > 0.0)) {
    rep.reflexive_regime = "FLUID_UNDIFFERENTIATED";
    return rep;
  }

  const std::size_t N = static_cast<std::size_t>(n_nodes);
  const std::size_t D = static_cast<std::size_t>(dim);

  const double gain = detail::clamp_finite(params.self_encoding_gain, 0.0, 20.0, 0.8);
  const double plasticity = detail::clamp_finite(params.rewrite_plasticity, 0.0, 20.0, 0.25);
  const double lock = detail::clamp_finite(params.read_only_lock, 0.0, 1.0, 0.0);
  const double sigma = detail::clamp_finite(params.noise_sigma, 0.0, 10.0, 0.02);

  detail::DeterministicRng rng(params.seed);

  // Initialize unified tape Z in R^{N x D} with each row normalized on S^{D-1}.
  // Near-isotropic initialization with tiny deterministic seed perturbation so spontaneous
  // symmetry breaking emerges solely from self_encoding_gain rather than initial bias.
  const std::vector<std::vector<double>> basis = detail::build_orthonormal_frame(D);
  std::vector<std::vector<double>> Z(N, std::vector<double>(D, 0.0));
  for (std::size_t i = 0; i < N; ++i) {
    std::vector<double> raw(D, 0.0);
    for (std::size_t k = 0; k < D; ++k) {
      raw[k] = 0.12 * basis[0][k] + 1.0 * rng.normal01();
    }
    Z[i] = detail::normalize_sphere(raw);
  }

  auto compute_covariance = [&](const std::vector<std::vector<double>>& mat) {
    std::vector<double> cov(D * D, 0.0);
    const double inv_n = 1.0 / static_cast<double>(N);
    for (std::size_t i = 0; i < N; ++i) {
      for (std::size_t r = 0; r < D; ++r) {
        const double zr = mat[i][r];
        for (std::size_t c = 0; c < D; ++c) {
          cov[r * D + c] += zr * mat[i][c];
        }
      }
    }
    for (double& val : cov) val *= inv_n;
    return cov;
  };

  auto frobenius_norm = [](const std::vector<double>& m) {
    double s = 0.0;
    for (double val : m) s += val * val;
    return std::sqrt(std::max(0.0, s));
  };

  auto frobenius_diff = [](const std::vector<double>& a, const std::vector<double>& b) {
    double s = 0.0;
    for (std::size_t idx = 0; idx < a.size(); ++idx) {
      const double d = a[idx] - b[idx];
      s += d * d;
    }
    return std::sqrt(std::max(0.0, s));
  };

  // Self-encoded initial covariance C(Z(0)) and endogenous rank-1 frozen instruction K_frozen
  // built purely from Z(0)'s own leading eigenvector (zero external object).
  std::vector<double> K_ema = compute_covariance(Z);
  std::vector<double> K_frozen(D * D, 0.0);
  {
    std::vector<double> evecs;
    (void)detail::symmetric_eigen_jacobi(K_ema, D, &evecs);
    for (std::size_t r = 0; r < D; ++r) {
      for (std::size_t c = 0; c < D; ++c) {
        K_frozen[r * D + c] = evecs[r * D + 0] * evecs[c * D + 0];
      }
    }
  }

  std::vector<double> K_eff(D * D, 0.0);
  for (std::size_t idx = 0; idx < D * D; ++idx) {
    K_eff[idx] = (1.0 - lock) * K_ema[idx] + lock * K_frozen[idx];
  }

  const double alpha_eff = (1.0 - lock) * std::clamp(plasticity * dt, 0.0, 1.0);
  const double sqrt_dt = std::sqrt(dt);

  double sum_data_vel = 0.0;
  double sum_meta_vel = 0.0;
  std::vector<std::vector<double>> Z_next(N, std::vector<double>(D, 0.0));
  std::vector<double> K_prev = K_eff;

  for (int step = 0; step < steps; ++step) {
    // 1. Evolve unified state Z on S^{D-1} using K_eff(Z) as self-encoded instruction
    //    plus local ring-neighbor interaction (breaking +-z parity symmetry).
    double step_data_speed = 0.0;
    const double local_w = 0.40 * gain;
    for (std::size_t i = 0; i < N; ++i) {
      const std::size_t prev_i = (i + N - 1) % N;
      const std::size_t next_i = (i + 1) % N;
      std::vector<double> force(D, 0.0);
      for (std::size_t r = 0; r < D; ++r) {
        double kz_r = 0.0;
        for (std::size_t c = 0; c < D; ++c) kz_r += K_eff[r * D + c] * Z[i][c];
        const double loc_r = 0.5 * (Z[prev_i][r] + Z[next_i][r]);
        force[r] = dt * (gain * kz_r + local_w * loc_r) + sqrt_dt * sigma * rng.normal01();
      }
      Z_next[i] = detail::exp_map_sphere(Z[i], force);

      double dist2 = 0.0;
      for (std::size_t k = 0; k < D; ++k) {
        const double dk = Z_next[i][k] - Z[i][k];
        dist2 += dk * dk;
      }
      step_data_speed += std::sqrt(std::max(0.0, dist2)) / dt;
    }
    step_data_speed /= static_cast<double>(N);
    sum_data_vel += step_data_speed;
    Z.swap(Z_next);

    // 2. Self-rewrite the meta-operator K(Z) from the updated unified state Z (Fourth Channel).
    const std::vector<double> cov_now = compute_covariance(Z);
    K_prev = K_eff;
    for (std::size_t idx = 0; idx < D * D; ++idx) {
      K_ema[idx] = (1.0 - alpha_eff) * K_ema[idx] + alpha_eff * cov_now[idx];
      K_eff[idx] = (1.0 - lock) * K_ema[idx] + lock * K_frozen[idx];
    }

    const double dk_norm = frobenius_diff(K_eff, K_prev);
    const double k_norm = frobenius_norm(K_eff);
    const double meta_vel = dk_norm / (dt * (k_norm + 1e-12));
    sum_meta_vel += meta_vel;
  }

  const double mean_data_vel = sum_data_vel / static_cast<double>(steps);
  const double mean_meta_vel = sum_meta_vel / static_cast<double>(steps);

  // Unified coherence ||(1/N) sum_i z_i|| on S^{D-1}.
  std::vector<double> z_mean(D, 0.0);
  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t k = 0; k < D; ++k) z_mean[k] += Z[i][k];
  }
  for (double& val : z_mean) val /= static_cast<double>(N);
  rep.unified_coherence = std::clamp(detail::vec_norm(z_mean), 0.0, 1.0);

  rep.effective_meta_rank = detail::spectral_effective_rank(K_eff, D);
  rep.rule_rewrite_activity = std::max(0.0, mean_meta_vel);

  if (mean_data_vel < 1e-12 && mean_meta_vel < 1e-12) {
    rep.instruction_data_timescale_ratio = 1.0;
  } else {
    rep.instruction_data_timescale_ratio =
        std::clamp(mean_data_vel / (mean_meta_vel + 1e-3), 0.0, 1e4);
  }

  // Ossification lock index in [0, 1]: rises to 1.0 as read_only_lock -> 1 or plasticity -> 0.
  const std::vector<double> cov_final = compute_covariance(Z);
  const double k_final_norm = frobenius_norm(K_eff);
  const double c_final_norm = frobenius_norm(cov_final);
  const double lag_mismatch =
      frobenius_diff(K_eff, cov_final) / (k_final_norm + c_final_norm + 1e-12);
  const double edit_capacity = (1.0 - lock) * (plasticity / (plasticity + 0.05));
  rep.ossification_lock_index =
      std::clamp(1.0 - edit_capacity * (1.0 - 0.5 * std::clamp(lag_mismatch, 0.0, 1.0)), 0.0, 1.0);

  const bool rank_concentrated =
      (D == 1) || (rep.effective_meta_rank <= 0.75 * static_cast<double>(D));
  rep.meta_structure_emerged =
      (rep.unified_coherence >= 0.45 && rank_concentrated) ||
      (rep.ossification_lock_index >= 0.70 && rep.unified_coherence >= 0.35);

  if (rep.ossification_lock_index >= 0.70) {
    rep.reflexive_regime = "OSSIFIED_READ_ONLY_RULE";
  } else if (rep.meta_structure_emerged && rep.instruction_data_timescale_ratio > 1.5) {
    rep.reflexive_regime = "REFLEXIVE_META_EQUILIBRIUM";
  } else {
    rep.reflexive_regime = "FLUID_UNDIFFERENTIATED";
  }

  return rep;
}

}  // namespace klimax::normflow
