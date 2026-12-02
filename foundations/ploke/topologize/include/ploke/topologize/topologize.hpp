// Functorial Methods to Topologicalize Classical & Quantum Dynamical Systems (ploke::topologize, ADR 0191).
//
// Pure header-only C++20; zero file, network, or stdout I/O.
//
// Directly composes Noetarium's operator-algebraic and topological-algebraic foundations:
//   - ploke::opalg  (hermitian_eigen, von_neumann_structure, gns_representation,
//                    lindblad_wstar_diagnostics, tomita_takesaki_kms, lift_markov_to_wstar)
//   - ploke::topalg (takens_embed, rips_persistent_homology[_from_distances], diagram_bottleneck,
//                    diagram_wasserstein_1, conley_morse_decomposition, analyze_dynamical_braid,
//                    temperley_lieb_unitary_path_rep, discrete_chern_number[_multiband/_from_projectors],
//                    bott_index[_from_basis], qwz_chern_model)
//   - physis::quantum::lindblad (exact GKSL propagator e^{L dt} and density-matrix stepping)
//   - kinesis::braids (planar multi-strand braid reading and certification)
//   - phainein::rep::LossManifest (explicit composite accounting of preserved & discarded structure)
//
// Three flagship entry points:
//   1. topologicalize_classical_dynamics(ClassicalDynamicsSpec)
//   2. topologicalize_quantum_dynamics(QuantumDynamicsSpec)
//   3. verify_topological_invariance(ClassicalTopologicalReport, ClassicalTopologicalReport)

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <kinesis/braids/trajectories.hpp>
#include <morphe/algebra/braid.hpp>
#include <phainein/rep/representations.hpp>
#include <physis/quantum/lindblad.hpp>
#include <ploke/opalg/operator_algebra.hpp>
#include <ploke/topalg/topological_algebra.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ploke::topologize {

using Op = ploke::opalg::Op;
using Complex = ploke::opalg::Complex;

inline constexpr std::size_t kMaxEmpiricalUlamBins = 16;

// ============================================================================
// 0. Core Metric, Geometric-Phase, Landmark & Ulam Discretization Utilities
// ============================================================================

namespace detail {

inline bool is_finite_complex(const Complex& z) {
  return std::isfinite(z.real()) && std::isfinite(z.imag());
}

inline void validate_positive_finite(double x, std::string_view name, std::string_view ctx) {
  if (!std::isfinite(x) || !(x > 0.0)) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) + " must be finite and > 0");
  }
}

inline void validate_nonneg_finite(double x, std::string_view name, std::string_view ctx) {
  if (!std::isfinite(x) || x < 0.0) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) + " must be finite and >= 0");
  }
}

inline void validate_point_cloud(const std::vector<std::vector<double>>& pts, std::string_view ctx) {
  if (pts.empty() || pts[0].empty()) {
    throw std::invalid_argument(std::string(ctx) + ": point cloud must be non-empty");
  }
  const std::size_t d = pts[0].size();
  for (const auto& p : pts) {
    if (p.size() != d) {
      throw std::invalid_argument(std::string(ctx) + ": ragged trajectory point dimension");
    }
    for (double x : p) {
      if (!std::isfinite(x)) {
        throw std::invalid_argument(std::string(ctx) + ": trajectory contains non-finite coordinate");
      }
    }
  }
}

inline double euclidean_dist(const std::vector<double>& a, const std::vector<double>& b) {
  double ssq = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const double diff = a[i] - b[i];
    ssq += diff * diff;
  }
  return std::sqrt(ssq);
}

// Deterministic farthest-point (max-min) landmark selection on a Euclidean point cloud.
inline std::vector<std::size_t> farthest_point_indices(
    const std::vector<std::vector<double>>& pts,
    std::size_t max_points) {
  const std::size_t n = pts.size();
  if (max_points == 0 || n <= max_points) {
    std::vector<std::size_t> all(n);
    std::iota(all.begin(), all.end(), std::size_t{0});
    return all;
  }
  std::vector<std::size_t> selected;
  selected.reserve(max_points);
  std::vector<double> min_dist(n, std::numeric_limits<double>::infinity());
  std::vector<bool> chosen(n, false);

  selected.push_back(0);
  chosen[0] = true;
  for (std::size_t i = 0; i < n; ++i) {
    min_dist[i] = euclidean_dist(pts[i], pts[0]);
  }

  for (std::size_t step = 1; step < max_points; ++step) {
    std::size_t best_idx = 0;
    double best_d = -1.0;
    for (std::size_t i = 0; i < n; ++i) {
      if (!chosen[i] && min_dist[i] > best_d) {
        best_d = min_dist[i];
        best_idx = i;
      }
    }
    selected.push_back(best_idx);
    chosen[best_idx] = true;
    for (std::size_t i = 0; i < n; ++i) {
      if (!chosen[i]) {
        const double d = euclidean_dist(pts[i], pts[best_idx]);
        if (d < min_dist[i]) min_dist[i] = d;
      }
    }
  }
  std::sort(selected.begin(), selected.end());
  return selected;
}

// Deterministic farthest-point (max-min) landmark selection from an arbitrary metric distance matrix.
inline std::vector<std::size_t> farthest_point_indices_from_distances(
    const calx::linalg::Matrix& D,
    std::size_t max_points) {
  const std::size_t n = D.n;
  if (max_points == 0 || n <= max_points) {
    std::vector<std::size_t> all(n);
    std::iota(all.begin(), all.end(), std::size_t{0});
    return all;
  }
  std::vector<std::size_t> selected;
  selected.reserve(max_points);
  std::vector<double> min_dist(n, std::numeric_limits<double>::infinity());
  std::vector<bool> chosen(n, false);

  selected.push_back(0);
  chosen[0] = true;
  for (std::size_t i = 0; i < n; ++i) {
    min_dist[i] = D(i, 0);
  }

  for (std::size_t step = 1; step < max_points; ++step) {
    std::size_t best_idx = 0;
    double best_d = -1.0;
    for (std::size_t i = 0; i < n; ++i) {
      if (!chosen[i] && min_dist[i] > best_d) {
        best_d = min_dist[i];
        best_idx = i;
      }
    }
    selected.push_back(best_idx);
    chosen[best_idx] = true;
    for (std::size_t i = 0; i < n; ++i) {
      if (!chosen[i] && D(i, best_idx) < min_dist[i]) {
        min_dist[i] = D(i, best_idx);
      }
    }
  }
  std::sort(selected.begin(), selected.end());
  return selected;
}

inline calx::linalg::Matrix submatrix(const calx::linalg::Matrix& M, const std::vector<std::size_t>& idx) {
  const std::size_t m = idx.size();
  calx::linalg::Matrix sub(m);
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j < m; ++j) {
      sub(i, j) = M(idx[i], idx[j]);
    }
  }
  return sub;
}

inline double distance_matrix_diameter(const calx::linalg::Matrix& D) {
  double diam = 0.0;
  for (std::size_t i = 0; i < D.n; ++i) {
    for (std::size_t j = i + 1; j < D.n; ++j) {
      diam = std::max(diam, D(i, j));
    }
  }
  return diam;
}

inline std::array<std::size_t, 3> compute_peak_betti(const ploke::topalg::RipsPersistenceResult& rips) {
  std::array<std::size_t, 3> peak{0, 0, 0};
  for (const auto& sample : rips.betti_curve) {
    for (std::size_t k = 0; k < 3; ++k) {
      peak[k] = std::max(peak[k], sample.betti[k]);
    }
  }
  return peak;
}

// Effective dominant lifetime in a given homology dimension, treating essential bars as surviving
// through max_radius so both finite and truncated-scale H_1 cycles are faithfully quantified.
inline double compute_dominant_persistence(
    const std::vector<ploke::topalg::MetricPersistenceBar>& bars,
    double max_radius) {
  double best = 0.0;
  for (const auto& b : bars) {
    const double life = b.is_essential || !b.death_radius.has_value()
                            ? std::max(0.0, max_radius - b.birth_radius)
                            : std::max(0.0, *b.death_radius - b.birth_radius);
    if (life > best) best = life;
  }
  return best;
}

inline std::vector<ploke::topalg::MetricPersistenceBar> normalize_bars(
    const std::vector<ploke::topalg::MetricPersistenceBar>& bars,
    double scale) {
  if (!(scale > 0.0) || !std::isfinite(scale)) return bars;
  std::vector<ploke::topalg::MetricPersistenceBar> out = bars;
  for (auto& b : out) {
    b.birth_radius /= scale;
    if (b.death_radius.has_value()) {
      *b.death_radius /= scale;
    }
  }
  return out;
}

inline double safe_entropy_from_eigenvalues(const std::vector<double>& evals) {
  double s = 0.0;
  for (double lam : evals) {
    if (lam > 1e-15) s -= lam * std::log(lam);
  }
  return std::max(0.0, s);
}

// Fast exact evaluation of the Markov-lifted CPTP channel E_gamma(rho) = U(gamma) diag(p^T P) U(gamma)^\dagger.
inline Op fast_eval_markov_channel(
    const calx::linalg::Matrix& P,
    const Op& U_mix,
    double gamma,
    const Op& rho) {
  const std::size_t n = P.n;
  std::vector<double> q(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    const double pi = std::max(0.0, rho(i, i).real());
    if (pi == 0.0) continue;
    for (std::size_t j = 0; j < n; ++j) {
      q[j] += pi * P(i, j);
    }
  }
  Op diag_q(n);
  double sum_q = 0.0;
  for (std::size_t j = 0; j < n; ++j) sum_q += q[j];
  const double inv_sum = (sum_q > 0.0) ? (1.0 / sum_q) : 0.0;
  for (std::size_t j = 0; j < n; ++j) {
    diag_q(j, j) = Complex(q[j] * inv_sum, 0.0);
  }
  if (gamma == 0.0) return diag_q;
  return ploke::opalg::hermitian_part(U_mix * diag_q * physis::quantum::dagger(U_mix));
}

// Compute a stationary density matrix of the CPTP channel E_gamma via damped power iteration
// rho <- 0.5 * (rho + E_gamma(rho)), which moves all peripheral unit-circle eigenvalues != 1
// strictly inside the unit disk so periodic and reducible Markov chains converge reliably.
inline std::pair<Op, double> compute_wstar_channel_stationary(
    const calx::linalg::Matrix& P,
    const ploke::opalg::MarkovWStarLift& lift,
    std::size_t max_iters = 2500,
    double tol = 1e-12) {
  const std::size_t n = P.n;
  Op rho(n);
  const double inv_n = 1.0 / static_cast<double>(n);
  for (std::size_t i = 0; i < n; ++i) rho(i, i) = Complex(inv_n, 0.0);

  for (std::size_t iter = 0; iter < max_iters; ++iter) {
    const Op next = fast_eval_markov_channel(P, lift.mixing_unitary, lift.gamma, rho);
    const double diff = ploke::opalg::frobenius_norm(next - rho);
    if (diff <= tol) {
      rho = next;
      break;
    }
    rho = Complex(0.5, 0.0) * (rho + next);
  }
  rho = ploke::opalg::hermitian_part(rho);
  const double tr = physis::quantum::trace(rho).real();
  if (tr > 0.0) rho = Complex(1.0 / tr, 0.0) * rho;
  const double residual = ploke::opalg::frobenius_norm(lift.evolve_state(rho) - rho);
  return {rho, residual};
}

// Validate a user-supplied row-stochastic transition matrix and copy into calx::linalg::Matrix.
inline calx::linalg::Matrix validate_transition_matrix(
    const std::vector<std::vector<double>>& mat,
    double tol,
    std::string_view ctx) {
  const std::size_t m = mat.size();
  if (m == 0 || m > ploke::opalg::kMaxOperatorDim) {
    throw std::invalid_argument(std::string(ctx) + ": transition matrix dimension must lie in [1, " +
                                std::to_string(ploke::opalg::kMaxOperatorDim) + "]");
  }
  calx::linalg::Matrix P(m);
  for (std::size_t i = 0; i < m; ++i) {
    if (mat[i].size() != m) {
      throw std::invalid_argument(std::string(ctx) + ": transition matrix must be square");
    }
    double row_sum = 0.0;
    for (std::size_t j = 0; j < m; ++j) {
      const double v = mat[i][j];
      if (!std::isfinite(v) || v < -tol) {
        throw std::invalid_argument(std::string(ctx) + ": transition matrix entry must be finite and >= 0");
      }
      const double clamped = std::max(0.0, v);
      P(i, j) = clamped;
      row_sum += clamped;
    }
    if (std::fabs(row_sum - 1.0) > std::max(tol, 1e-7)) {
      throw std::invalid_argument(std::string(ctx) + ": transition matrix rows must sum to 1");
    }
    for (std::size_t j = 0; j < m; ++j) {
      P(i, j) /= row_sum;
    }
  }
  return P;
}

inline std::vector<Op> default_gns_observables(const Op& H) {
  const std::size_t n = H.n;
  std::vector<Op> obs;
  obs.reserve(3);
  obs.push_back(H);
  obs.push_back(physis::quantum::basis_state(n, 0));
  if (n >= 2) {
    Op hop(n);
    hop(0, 1) = Complex(1.0, 0.0);
    hop(1, 0) = Complex(1.0, 0.0);
    obs.push_back(std::move(hop));
  }
  return obs;
}

}  // namespace detail

// Automatic Vietoris-Rips scale selection combining k-NN connectivity and pairwise distance quantiles.
// For moderate landmark counts (n <= 36) and max_dim <= 2, covers the full diameter so 1-cycles
// exhibit both birth and finite death; for larger complexes or max_dim >= 3, caps at an upper
// quantile above the 2-NN connectivity threshold to keep simplicial complexity controlled.
inline double auto_rips_max_radius(const calx::linalg::Matrix& dist_matrix, std::size_t max_dim = 2) {
  const std::size_t n = dist_matrix.n;
  if (n <= 1) return 0.0;

  std::vector<double> pos_dists;
  pos_dists.reserve(n * (n - 1) / 2);
  double max_2nn = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double nn1 = std::numeric_limits<double>::infinity();
    double nn2 = std::numeric_limits<double>::infinity();
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      const double d = dist_matrix(i, j);
      if (j > i && d > 0.0) pos_dists.push_back(d);
      if (d < nn1) {
        nn2 = nn1;
        nn1 = d;
      } else if (d < nn2) {
        nn2 = d;
      }
    }
    const double local_scale = std::isfinite(nn2) ? nn2 : (std::isfinite(nn1) ? nn1 : 0.0);
    max_2nn = std::max(max_2nn, local_scale);
  }

  if (pos_dists.empty()) return 0.0;
  std::sort(pos_dists.begin(), pos_dists.end());
  const double diameter = pos_dists.back();

  if (n <= 36 && max_dim <= 2) {
    return diameter * (1.0 + 1e-6);
  }
  const double quantile = (max_dim >= 3) ? 0.55 : 0.85;
  const std::size_t q_idx =
      std::min(pos_dists.size() - 1, static_cast<std::size_t>(quantile * static_cast<double>(pos_dists.size() - 1)));
  return std::min(diameter * (1.0 + 1e-6), std::max(pos_dists[q_idx], 1.5 * max_2nn));
}

// Exact quantum trace distance D_tr(rho_a, rho_b) = 0.5 * Tr|rho_a - rho_b| using ploke::opalg::hermitian_eigen.
inline double quantum_trace_distance(const Op& rho_a, const Op& rho_b, double hermitian_tol = 1e-8) {
  if (rho_a.n != rho_b.n || rho_a.n == 0 || rho_a.n > ploke::opalg::kMaxOperatorDim) {
    throw std::invalid_argument("ploke::topologize::quantum_trace_distance: invalid or mismatched operator dimensions");
  }
  const Op diff = ploke::opalg::hermitian_part(rho_a - rho_b);
  const auto eig = ploke::opalg::hermitian_eigen(diff, hermitian_tol);
  double abs_sum = 0.0;
  for (double lam : eig.eigenvalues) abs_sum += std::fabs(lam);
  return 0.5 * abs_sum;
}

// Pairwise symmetric quantum trace-distance matrix D_{ab} = 0.5 * Tr|rho_a - rho_b|.
inline calx::linalg::Matrix quantum_trace_distance_matrix(
    const std::vector<Op>& states,
    double hermitian_tol = 1e-8) {
  if (states.empty()) {
    throw std::invalid_argument("ploke::topologize::quantum_trace_distance_matrix: state list must be non-empty");
  }
  const std::size_t m = states.size();
  const std::size_t n = states[0].n;
  for (const Op& rho : states) {
    if (rho.n != n || n == 0 || n > ploke::opalg::kMaxOperatorDim) {
      throw std::invalid_argument("ploke::topologize::quantum_trace_distance_matrix: mismatched or out-of-range operator dimension");
    }
  }
  calx::linalg::Matrix D(m);
  for (std::size_t i = 0; i < m; ++i) {
    D(i, i) = 0.0;
    for (std::size_t j = i + 1; j < m; ++j) {
      const double d = quantum_trace_distance(states[i], states[j], hermitian_tol);
      D(i, j) = d;
      D(j, i) = d;
    }
  }
  return D;
}

// Gauge-invariant Pancharatnam-Berry geometric phase for a discrete pure-state loop:
//   holonomy = prod_{m=0}^{M-1} (<psi_m | psi_{(m+1) mod M}> / |<psi_m | psi_{(m+1) mod M}>|),
//   phase    = arg(holonomy) in (-pi, pi].
// Strictly invariant under arbitrary local U(1) gauge transformations |psi_m> -> e^{i theta_m} |psi_m>.
struct PancharatnamBerryResult {
  std::size_t n_states = 0;
  double phase = 0.0;                   // Phi_B in (-pi, pi]
  Complex holonomy{1.0, 0.0};           // e^{i Phi_B} in U(1)
  double min_link_overlap = 1.0;        // min_m |<psi_m | psi_{m+1}>|
  double overlap_product_modulus = 1.0; // prod_m |<psi_m | psi_{m+1}>|
  bool is_well_defined = false;         // n_states >= 2 && min_link_overlap > 1e-12
  bool from_dominant_eigenstates = false;
};

inline PancharatnamBerryResult pancharatnam_berry_phase(
    const std::vector<std::vector<Complex>>& states,
    bool from_dominant_eigenstates = false) {
  if (states.size() < 2 || states[0].empty()) {
    throw std::invalid_argument("ploke::topologize::pancharatnam_berry_phase: requires at least 2 non-empty state vectors");
  }
  const std::size_t m = states.size();
  const std::size_t dim = states[0].size();
  std::vector<std::vector<Complex>> unit_states(m, std::vector<Complex>(dim));

  for (std::size_t k = 0; k < m; ++k) {
    if (states[k].size() != dim) {
      throw std::invalid_argument("ploke::topologize::pancharatnam_berry_phase: non-uniform state vector dimension");
    }
    double nsq = 0.0;
    for (const Complex& c : states[k]) {
      if (!detail::is_finite_complex(c)) {
        throw std::invalid_argument("ploke::topologize::pancharatnam_berry_phase: non-finite state amplitude");
      }
      nsq += std::norm(c);
    }
    if (nsq <= 1e-24) {
      throw std::invalid_argument("ploke::topologize::pancharatnam_berry_phase: zero-norm state vector");
    }
    const double inv_n = 1.0 / std::sqrt(nsq);
    for (std::size_t j = 0; j < dim; ++j) {
      unit_states[k][j] = states[k][j] * inv_n;
    }
  }

  PancharatnamBerryResult res;
  res.n_states = m;
  res.from_dominant_eigenstates = from_dominant_eigenstates;
  res.min_link_overlap = std::numeric_limits<double>::infinity();
  res.overlap_product_modulus = 1.0;

  Complex prod_u(1.0, 0.0);
  for (std::size_t k = 0; k < m; ++k) {
    const std::size_t nxt = (k + 1) % m;
    Complex ov(0.0, 0.0);
    for (std::size_t j = 0; j < dim; ++j) {
      ov += std::conj(unit_states[k][j]) * unit_states[nxt][j];
    }
    const double mag = std::abs(ov);
    res.min_link_overlap = std::min(res.min_link_overlap, mag);
    res.overlap_product_modulus *= mag;
    if (mag > 1e-12) {
      prod_u *= (ov / mag);
    }
  }

  const double pm = std::abs(prod_u);
  if (pm > 0.0) prod_u /= pm;
  res.is_well_defined = (res.min_link_overlap > 1e-12);
  res.holonomy = res.is_well_defined ? prod_u : Complex(1.0, 0.0);
  res.phase = res.is_well_defined ? std::arg(res.holonomy) : 0.0;
  return res;
}

// ============================================================================
// Empirical Ulam Partition Markov Transition Matrix Builder
// ============================================================================

enum class UlamBinningStrategy {
  AutoPrincipalGrid,
  Principal1DUniform,
  Principal2DUniform,
  Principal1DQuantile,
};

struct UlamPartitionResult {
  std::size_t n_cells = 0;                 // occupied cells m <= min(ulam_bins, 16)
  std::size_t grid_dim = 1;                // 1 or 2 principal axes discretized
  std::size_t grid_bins_axis1 = 1;
  std::size_t grid_bins_axis2 = 1;
  std::size_t n_transitions_counted = 0;
  calx::linalg::Matrix transition_matrix;  // m x m strictly row-stochastic Markov kernel P
  std::vector<std::size_t> point_cell_ids; // occupied cell index for each trajectory point
  std::vector<double> occupation_weights;  // empirical stationary/visit weights per cell
  std::vector<double> principal_variances; // top 1 or 2 PCA variances
  double row_stochastic_error = 0.0;       // max_i |sum_j P_{ij} - 1|
};

inline UlamPartitionResult build_ulam_partition(
    const std::vector<std::vector<double>>& points,
    std::size_t ulam_bins = 8,
    UlamBinningStrategy strategy = UlamBinningStrategy::AutoPrincipalGrid,
    const std::vector<std::size_t>& segment_lengths = {},
    std::size_t ulam_lag = 1) {
  detail::validate_point_cloud(points, "ploke::topologize::build_ulam_partition");
  if (ulam_bins == 0 || ulam_bins > kMaxEmpiricalUlamBins) {
    throw std::invalid_argument("ploke::topologize::build_ulam_partition: ulam_bins must lie in [1, 16]");
  }
  if (ulam_lag == 0) {
    throw std::invalid_argument("ploke::topologize::build_ulam_partition: ulam_lag must be >= 1");
  }

  const std::size_t T = points.size();
  const std::size_t d = points[0].size();

  // Validate trajectory segment boundaries (if provided) so transitions never stitch distinct orbits.
  std::vector<std::pair<std::size_t, std::size_t>> segments;
  if (segment_lengths.empty()) {
    segments.emplace_back(0, T);
  } else {
    std::size_t offset = 0;
    for (std::size_t len : segment_lengths) {
      if (len == 0) {
        throw std::invalid_argument("ploke::topologize::build_ulam_partition: segment length must be >= 1");
      }
      segments.emplace_back(offset, offset + len);
      offset += len;
    }
    if (offset != T) {
      throw std::invalid_argument("ploke::topologize::build_ulam_partition: segment_lengths sum does not match trajectory_points size");
    }
  }

  // Empirical mean and covariance for principal axis extraction.
  std::vector<double> mean(d, 0.0);
  for (const auto& p : points) {
    for (std::size_t k = 0; k < d; ++k) mean[k] += p[k];
  }
  for (double& m : mean) m /= static_cast<double>(T);

  std::vector<double> z1(T, 0.0), z2(T, 0.0);
  double var1 = 0.0;
  double var2 = 0.0;

  if (d == 1) {
    for (std::size_t t = 0; t < T; ++t) {
      z1[t] = points[t][0] - mean[0];
      var1 += z1[t] * z1[t];
    }
    var1 /= static_cast<double>(T);
  } else {
    calx::linalg::Matrix cov(d);
    for (std::size_t t = 0; t < T; ++t) {
      for (std::size_t i = 0; i < d; ++i) {
        const double di = points[t][i] - mean[i];
        for (std::size_t j = i; j < d; ++j) {
          cov(i, j) += di * (points[t][j] - mean[j]);
        }
      }
    }
    for (std::size_t i = 0; i < d; ++i) {
      for (std::size_t j = i; j < d; ++j) {
        const double val = cov(i, j) / static_cast<double>(T);
        cov(i, j) = val;
        cov(j, i) = val;
      }
    }

    const auto eig = calx::linalg::symmetric_eigen(cov);
    auto extract_axis = [&](std::size_t col) {
      std::vector<double> u(d);
      std::size_t pivot = 0;
      double best = -1.0;
      for (std::size_t i = 0; i < d; ++i) {
        u[i] = eig.vectors(i, col);
        if (std::fabs(u[i]) > best) {
          best = std::fabs(u[i]);
          pivot = i;
        }
      }
      if (u[pivot] < 0.0) {
        for (double& v : u) v = -v;
      }
      return u;
    };

    const std::vector<double> u1 = extract_axis(d - 1);
    const std::vector<double> u2 = extract_axis(d - 2);
    var1 = std::max(0.0, eig.values[d - 1]);
    var2 = std::max(0.0, eig.values[d - 2]);

    for (std::size_t t = 0; t < T; ++t) {
      double s1 = 0.0, s2 = 0.0;
      for (std::size_t k = 0; k < d; ++k) {
        const double c = points[t][k] - mean[k];
        s1 += c * u1[k];
        s2 += c * u2[k];
      }
      z1[t] = s1;
      z2[t] = s2;
    }
  }

  // Decide 1D vs 2D grid geometry respecting total cell cap <= ulam_bins <= 16.
  const bool use_2d =
      (d >= 2 && ulam_bins >= 4 && var1 > 1e-24) &&
      ((strategy == UlamBinningStrategy::Principal2DUniform) ||
       (strategy == UlamBinningStrategy::AutoPrincipalGrid && var2 > 0.05 * var1));

  std::size_t g1 = ulam_bins;
  std::size_t g2 = 1;
  if (use_2d) {
    g2 = static_cast<std::size_t>(std::floor(std::sqrt(static_cast<double>(ulam_bins))));
    if (g2 < 2) g2 = 2;
    g1 = ulam_bins / g2;
    if (g1 < 2) g1 = 2;
  }

  std::vector<std::size_t> raw_bin(T, 0);
  if (var1 <= 1e-24 || ulam_bins == 1) {
    g1 = 1;
    g2 = 1;
    std::fill(raw_bin.begin(), raw_bin.end(), 0);
  } else if (strategy == UlamBinningStrategy::Principal1DQuantile) {
    g1 = ulam_bins;
    g2 = 1;
    std::vector<std::size_t> order(T);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return z1[a] < z1[b]; });
    for (std::size_t r = 0; r < T; ++r) {
      const std::size_t b = std::min(g1 - 1, (r * g1) / T);
      raw_bin[order[r]] = b;
    }
  } else {
    auto uniform_bin_axis = [](const std::vector<double>& vals, std::size_t nb) {
      auto [it_min, it_max] = std::minmax_element(vals.begin(), vals.end());
      const double lo = *it_min;
      const double span = *it_max - lo;
      std::vector<std::size_t> out(vals.size(), 0);
      if (span <= 1e-15 || nb <= 1) return out;
      for (std::size_t t = 0; t < vals.size(); ++t) {
        const double u = (vals[t] - lo) / span;
        const std::size_t b = static_cast<std::size_t>(std::floor(u * static_cast<double>(nb)));
        out[t] = std::min(nb - 1, b);
      }
      return out;
    };

    const auto b1 = uniform_bin_axis(z1, g1);
    if (use_2d) {
      const auto b2 = uniform_bin_axis(z2, g2);
      for (std::size_t t = 0; t < T; ++t) {
        raw_bin[t] = b1[t] * g2 + b2[t];
      }
    } else {
      raw_bin = b1;
    }
  }

  // Compress raw grid indices into contiguous occupied cells [0, m - 1].
  std::map<std::size_t, std::size_t> raw_to_occ;
  for (std::size_t b : raw_bin) raw_to_occ[b] = 0;
  std::size_t m = 0;
  for (auto& [raw_id, occ_id] : raw_to_occ) occ_id = m++;

  UlamPartitionResult res;
  res.n_cells = m;
  res.grid_dim = use_2d ? 2 : 1;
  res.grid_bins_axis1 = g1;
  res.grid_bins_axis2 = g2;
  res.point_cell_ids.resize(T, 0);
  res.occupation_weights.assign(m, 0.0);
  res.principal_variances = (d >= 2) ? std::vector<double>{var1, var2} : std::vector<double>{var1};

  for (std::size_t t = 0; t < T; ++t) {
    const std::size_t cid = raw_to_occ[raw_bin[t]];
    res.point_cell_ids[t] = cid;
    res.occupation_weights[cid] += 1.0 / static_cast<double>(T);
  }

  std::vector<double> counts(m * m, 0.0);
  std::vector<double> row_totals(m, 0.0);
  for (const auto& [seg_begin, seg_end] : segments) {
    if (seg_end <= seg_begin + 1) continue;
    const std::size_t seg_len = seg_end - seg_begin;
    const std::size_t eff_lag = std::min(ulam_lag, seg_len - 1);
    for (std::size_t t = seg_begin; t + eff_lag < seg_end; ++t) {
      const std::size_t u = res.point_cell_ids[t];
      const std::size_t v = res.point_cell_ids[t + eff_lag];
      counts[u * m + v] += 1.0;
      row_totals[u] += 1.0;
      res.n_transitions_counted++;
    }
  }

  res.transition_matrix = calx::linalg::Matrix(m);
  for (std::size_t i = 0; i < m; ++i) {
    if (row_totals[i] > 0.0) {
      for (std::size_t j = 0; j < m; ++j) {
        res.transition_matrix(i, j) = counts[i * m + j] / row_totals[i];
      }
    } else {
      // Terminal occupied cell with no outgoing sample step: absorbing boundary convention
      // guarantees strict row-stochasticity without fabricating transitions.
      res.transition_matrix(i, i) = 1.0;
    }
    double rsum = 0.0;
    for (std::size_t j = 0; j < m; ++j) rsum += res.transition_matrix(i, j);
    for (std::size_t j = 0; j < m; ++j) res.transition_matrix(i, j) /= rsum;
    double final_sum = 0.0;
    for (std::size_t j = 0; j < m; ++j) final_sum += res.transition_matrix(i, j);
    res.row_stochastic_error = std::max(res.row_stochastic_error, std::fabs(final_sum - 1.0));
  }

  return res;
}

// ============================================================================
// 1. Classical Dynamical Systems Topologicalization Functor
// ============================================================================

enum class ClassicalRegime {
  FixedPointAttractor,
  LimitCycleOscillator,
  MultistableBasinComplex,
  BraidedMixingFlow,
  TransientOrUndetermined,
};

inline std::string_view regime_name(ClassicalRegime r) {
  switch (r) {
    case ClassicalRegime::FixedPointAttractor: return "FixedPointAttractor";
    case ClassicalRegime::LimitCycleOscillator: return "LimitCycleOscillator";
    case ClassicalRegime::MultistableBasinComplex: return "MultistableBasinComplex";
    case ClassicalRegime::BraidedMixingFlow: return "BraidedMixingFlow";
    case ClassicalRegime::TransientOrUndetermined: return "TransientOrUndetermined";
  }
  return "TransientOrUndetermined";
}

struct ClassicalDynamicsSpec {
  // Primary trajectory x(t_0), ..., x(t_{T-1}) in R^d (or scalar 1D series with embed_dim > 1).
  std::vector<std::vector<double>> trajectory_points;
  // Optional segment lengths summing to trajectory_points.size() when combining multiple orbits
  // from different initial conditions so Ulam transitions never jump across orbit boundaries.
  std::vector<std::size_t> trajectory_segment_lengths;

  // Takens delay-coordinate embedding parameters (applied when embed_dim > 1).
  std::size_t embed_dim = 1;
  std::size_t embed_delay = 1;

  // Optional multi-strand planar flow for dynamical braiding & Temperley-Lieb C* analysis.
  // Default layout is strand-major: planar_strands[strand_idx][time_idx] (n_strands >= 2).
  // Set planar_strands_time_major = true if supplying [time_idx][strand_idx].
  std::vector<std::vector<std::pair<double, double>>> planar_strands;
  std::vector<double> strand_times;
  kinesis::braids::Assumptions braid_assumptions;
  bool planar_strands_time_major = false;

  // Optional explicit row-stochastic Markov transition matrix (overrides empirical Ulam builder).
  std::vector<std::vector<double>> explicit_transition_matrix;

  // Empirical Ulam discretization controls (used when explicit_transition_matrix is empty).
  std::size_t ulam_bins = 8;
  std::size_t ulam_lag = 1;            // macroscopic transition lag in sample steps (P^{(lag)})
  UlamBinningStrategy ulam_strategy = UlamBinningStrategy::AutoPrincipalGrid;

  // Vietoris-Rips persistent homology controls.
  double rips_max_radius = 0.0;        // <= 0 triggers automatic quantile/k-NN scale selection
  std::size_t max_homology_dim = 2;
  std::size_t max_rips_points = 36;    // deterministic FPS landmark cap (0 = disable subsampling)
  double h1_dominance_ratio = 0.15;    // dominant H_1 persistence / diameter threshold for loops

  // Conley-Morse, Temperley-Lieb C*, and W* Koopman-Perron-Frobenius lift controls.
  double conley_threshold = 0.0;
  std::size_t tl_level_k = 5;          // Fibonacci unitary A_{k-1} path rep (k >= 3)
  double wstar_coherence_gamma = 0.0;  // 0 = strictly classical Abelian center; > 0 = coherent lift
  double kms_beta = 1.0;               // positive inverse temperature for modular/KMS context
  double tolerance = 1e-9;
};

struct ClassicalWStarBlock {
  ploke::opalg::MarkovWStarLift lift;
  ploke::opalg::VonNeumannStructure von_neumann;
  Op stationary_state;
  double beta = 1.0;
  double stationary_entropy = 0.0;
  double stationary_residual = 0.0;
  double cptp_residual = 0.0;
  double classical_diagonal_fidelity = 0.0;
  std::size_t dim_center_complex = 0;
  double noncommutativity_index = 0.0;
  bool is_abelian = false;
  bool has_kms = false;
  ploke::opalg::TomitaTakesakiKms kms;
  phainein::rep::LossManifest loss_manifest;
};

struct ClassicalTopologicalReport {
  // Input & embedding metadata.
  std::size_t raw_trajectory_length = 0;
  std::size_t embedded_trajectory_length = 0;
  std::size_t embedded_dimension = 0;
  bool takens_applied = false;
  bool rips_subsampled = false;
  std::size_t rips_landmark_count = 0;
  double point_cloud_diameter = 0.0;

  // Block 1: Vietoris-Rips Z/2 Persistent Homology.
  bool has_rips = false;
  ploke::topalg::RipsPersistenceResult rips;
  std::array<std::size_t, 3> peak_betti{0, 0, 0};
  double dominant_h1_persistence = 0.0;
  bool has_dominant_h1_loop = false;

  // Block 2: Empirical/Explicit Ulam Markov Kernel & Discrete Conley-Morse Decomposition.
  bool has_ulam = false;
  bool used_explicit_transition_matrix = false;
  UlamPartitionResult ulam;
  calx::linalg::Matrix transition_matrix;

  bool has_conley_morse = false;
  ploke::topalg::ConleyMorseResult conley_morse;

  // Block 3: Dynamical Braiding & Unitary Temperley-Lieb C* Invariant.
  bool has_braid = false;
  ploke::topalg::DynamicalBraidResult braid;
  bool has_temperley_lieb = false;
  ploke::topalg::TemperleyLiebRepResult temperley_lieb;

  // Block 4: Koopman-Perron-Frobenius W* Lift & Von Neumann Center Decomposition.
  bool has_wstar = false;
  ClassicalWStarBlock wstar;

  // Regime synthesis & composite LossManifest.
  ClassicalRegime regime = ClassicalRegime::TransientOrUndetermined;
  phainein::rep::LossManifest loss_manifest;
};

inline ClassicalTopologicalReport topologicalize_classical_dynamics(const ClassicalDynamicsSpec& spec) {
  constexpr std::string_view kCtx = "ploke::topologize::topologicalize_classical_dynamics";
  detail::validate_positive_finite(spec.tolerance, "tolerance", kCtx);
  detail::validate_positive_finite(spec.kms_beta, "kms_beta", kCtx);
  detail::validate_nonneg_finite(spec.conley_threshold, "conley_threshold", kCtx);
  detail::validate_nonneg_finite(spec.h1_dominance_ratio, "h1_dominance_ratio", kCtx);
  if (!std::isfinite(spec.rips_max_radius)) {
    throw std::invalid_argument(std::string(kCtx) + ": rips_max_radius must be finite");
  }
  if (!std::isfinite(spec.braid_assumptions.angle)) {
    throw std::invalid_argument(std::string(kCtx) + ": braid_assumptions.angle must be finite");
  }
  if (!std::isfinite(spec.wstar_coherence_gamma) || spec.wstar_coherence_gamma < 0.0 || spec.wstar_coherence_gamma > 1.0) {
    throw std::invalid_argument(std::string(kCtx) + ": wstar_coherence_gamma must lie in [0, 1]");
  }
  if (spec.max_homology_dim > 3) {
    throw std::invalid_argument(std::string(kCtx) + ": max_homology_dim must lie in [0, 3]");
  }
  if (spec.embed_dim == 0 || spec.embed_delay == 0) {
    throw std::invalid_argument(std::string(kCtx) + ": embed_dim and embed_delay must be >= 1");
  }

  const bool has_traj = !spec.trajectory_points.empty();
  const bool has_explicit_P = !spec.explicit_transition_matrix.empty();
  const bool has_strands = !spec.planar_strands.empty();
  if (!has_traj && !has_explicit_P && !has_strands) {
    throw std::invalid_argument(
        std::string(kCtx) + ": at least one of trajectory_points, explicit_transition_matrix, or planar_strands must be non-empty");
  }

  ClassicalTopologicalReport rep;

  // --------------------------------------------------------------------------
  // Stage 0: Optional Takens Delay Embedding
  // --------------------------------------------------------------------------
  std::vector<std::vector<double>> embedded_pts;
  std::vector<std::size_t> embedded_seg_lengths;

  if (has_traj) {
    detail::validate_point_cloud(spec.trajectory_points, kCtx);
    rep.raw_trajectory_length = spec.trajectory_points.size();
    const std::size_t raw_dim = spec.trajectory_points[0].size();

    if (spec.embed_dim > 1) {
      if (!spec.trajectory_segment_lengths.empty()) {
        // Apply Takens embedding segment-by-segment so delay windows never straddle orbit boundaries.
        std::size_t offset = 0;
        for (std::size_t len : spec.trajectory_segment_lengths) {
          if (len == 0 || offset + len > spec.trajectory_points.size()) {
            throw std::invalid_argument(std::string(kCtx) + ": invalid trajectory_segment_lengths");
          }
          std::vector<std::vector<double>> seg_embedded;
          if (raw_dim == 1) {
            std::vector<double> scalar(len);
            for (std::size_t k = 0; k < len; ++k) scalar[k] = spec.trajectory_points[offset + k][0];
            seg_embedded = ploke::topalg::takens_embed(scalar, spec.embed_dim, spec.embed_delay);
          } else {
            std::vector<std::vector<double>> sub(
                spec.trajectory_points.begin() + static_cast<std::ptrdiff_t>(offset),
                spec.trajectory_points.begin() + static_cast<std::ptrdiff_t>(offset + len));
            seg_embedded = ploke::topalg::takens_embed(sub, spec.embed_dim, spec.embed_delay);
          }
          embedded_seg_lengths.push_back(seg_embedded.size());
          for (auto& pt : seg_embedded) embedded_pts.push_back(std::move(pt));
          offset += len;
        }
        if (offset != spec.trajectory_points.size()) {
          throw std::invalid_argument(std::string(kCtx) + ": trajectory_segment_lengths sum mismatch");
        }
      } else {
        if (raw_dim == 1) {
          std::vector<double> scalar(spec.trajectory_points.size());
          for (std::size_t k = 0; k < spec.trajectory_points.size(); ++k) scalar[k] = spec.trajectory_points[k][0];
          embedded_pts = ploke::topalg::takens_embed(scalar, spec.embed_dim, spec.embed_delay);
        } else {
          embedded_pts = ploke::topalg::takens_embed(spec.trajectory_points, spec.embed_dim, spec.embed_delay);
        }
      }
      rep.takens_applied = true;
    } else {
      embedded_pts = spec.trajectory_points;
      embedded_seg_lengths = spec.trajectory_segment_lengths;
    }

    rep.embedded_trajectory_length = embedded_pts.size();
    rep.embedded_dimension = embedded_pts[0].size();
  }

  // --------------------------------------------------------------------------
  // Stage 1: Vietoris-Rips Z/2 Persistent Homology
  // --------------------------------------------------------------------------
  if (!embedded_pts.empty()) {
    const auto landmark_idx = detail::farthest_point_indices(embedded_pts, spec.max_rips_points);
    rep.rips_subsampled = (landmark_idx.size() < embedded_pts.size());
    rep.rips_landmark_count = landmark_idx.size();

    std::vector<std::vector<double>> landmarks;
    landmarks.reserve(landmark_idx.size());
    for (std::size_t idx : landmark_idx) landmarks.push_back(embedded_pts[idx]);

    const calx::linalg::Matrix D = ploke::topalg::pairwise_distance_matrix(landmarks);
    rep.point_cloud_diameter = detail::distance_matrix_diameter(D);
    const double eff_radius =
        (spec.rips_max_radius > 0.0) ? spec.rips_max_radius : auto_rips_max_radius(D, spec.max_homology_dim);

    rep.rips = ploke::topalg::rips_persistent_homology_from_distances(D, eff_radius, spec.max_homology_dim);
    rep.has_rips = true;
    rep.peak_betti = detail::compute_peak_betti(rep.rips);
    rep.dominant_h1_persistence = detail::compute_dominant_persistence(rep.rips.bars_h1, rep.rips.max_radius);
    rep.has_dominant_h1_loop =
        (rep.point_cloud_diameter > 0.0) &&
        (rep.dominant_h1_persistence >= spec.h1_dominance_ratio * rep.point_cloud_diameter);
  }

  // --------------------------------------------------------------------------
  // Stage 2: Ulam Markov Kernel & Discrete Conley-Morse Decomposition
  // --------------------------------------------------------------------------
  if (has_explicit_P) {
    rep.transition_matrix = detail::validate_transition_matrix(spec.explicit_transition_matrix, spec.tolerance, kCtx);
    rep.used_explicit_transition_matrix = true;
    rep.has_ulam = true;
  } else if (!embedded_pts.empty()) {
    rep.ulam = build_ulam_partition(
        embedded_pts, spec.ulam_bins, spec.ulam_strategy, embedded_seg_lengths, spec.ulam_lag);
    rep.transition_matrix = rep.ulam.transition_matrix;
    rep.used_explicit_transition_matrix = false;
    rep.has_ulam = true;
  }

  if (rep.has_ulam) {
    rep.conley_morse = ploke::topalg::conley_morse_decomposition(rep.transition_matrix, spec.conley_threshold);
    rep.has_conley_morse = true;
  }

  // --------------------------------------------------------------------------
  // Stage 3: Dynamical Braiding & Unitary Temperley-Lieb C* Invariant
  // --------------------------------------------------------------------------
  if (has_strands) {
    kinesis::braids::Samples samples;
    std::size_t n_strands = 0;
    std::size_t n_times = 0;

    if (spec.planar_strands_time_major) {
      n_times = spec.planar_strands.size();
      if (n_times < 2 || spec.planar_strands[0].size() < 2) {
        throw std::invalid_argument(std::string(kCtx) + ": planar_strands (time-major) requires >= 2 times and >= 2 strands");
      }
      n_strands = spec.planar_strands[0].size();
      samples.at.resize(n_times, std::vector<kinesis::braids::Point>(n_strands));
      for (std::size_t k = 0; k < n_times; ++k) {
        if (spec.planar_strands[k].size() != n_strands) {
          throw std::invalid_argument(std::string(kCtx) + ": non-uniform strand count across times");
        }
        for (std::size_t s = 0; s < n_strands; ++s) {
          const auto [x, y] = spec.planar_strands[k][s];
          if (!std::isfinite(x) || !std::isfinite(y)) {
            throw std::invalid_argument(std::string(kCtx) + ": non-finite planar strand coordinate");
          }
          samples.at[k][s] = {x, y};
        }
      }
    } else {
      n_strands = spec.planar_strands.size();
      if (n_strands < 2 || spec.planar_strands[0].size() < 2) {
        throw std::invalid_argument(std::string(kCtx) + ": planar_strands (strand-major) requires >= 2 strands and >= 2 times");
      }
      n_times = spec.planar_strands[0].size();
      samples.at.resize(n_times, std::vector<kinesis::braids::Point>(n_strands));
      for (std::size_t s = 0; s < n_strands; ++s) {
        if (spec.planar_strands[s].size() != n_times) {
          throw std::invalid_argument(std::string(kCtx) + ": non-uniform sample length across planar strands");
        }
        for (std::size_t k = 0; k < n_times; ++k) {
          const auto [x, y] = spec.planar_strands[s][k];
          if (!std::isfinite(x) || !std::isfinite(y)) {
            throw std::invalid_argument(std::string(kCtx) + ": non-finite planar strand coordinate");
          }
          samples.at[k][s] = {x, y};
        }
      }
    }

    if (spec.strand_times.empty()) {
      samples.times.resize(n_times);
      for (std::size_t k = 0; k < n_times; ++k) {
        samples.times[k] = static_cast<double>(k) / static_cast<double>(n_times - 1);
      }
    } else {
      if (spec.strand_times.size() != n_times) {
        throw std::invalid_argument(std::string(kCtx) + ": strand_times length must match planar_strands sample count");
      }
      for (std::size_t k = 0; k < n_times; ++k) {
        if (!std::isfinite(spec.strand_times[k])) {
          throw std::invalid_argument(std::string(kCtx) + ": non-finite strand timestamp");
        }
        if (k > 0 && !(spec.strand_times[k] > spec.strand_times[k - 1])) {
          throw std::invalid_argument(std::string(kCtx) + ": strand_times must be strictly increasing");
        }
      }
      samples.times = spec.strand_times;
    }

    if (!spec.braid_assumptions.speed.empty()) {
      rep.braid = ploke::topalg::analyze_dynamical_braid(samples, spec.braid_assumptions);
    } else {
      const auto reading = kinesis::braids::read(samples, spec.braid_assumptions.angle);
      const double dur = samples.times.back() - samples.times.front();
      rep.braid = ploke::topalg::analyze_dynamical_braid(reading.braid, dur);
    }
    rep.has_braid = true;

    if (n_strands >= 2 && n_strands <= 6) {
      if (spec.tl_level_k < 3) {
        throw std::invalid_argument(std::string(kCtx) + ": tl_level_k must be >= 3");
      }
      rep.temperley_lieb = ploke::topalg::temperley_lieb_unitary_path_rep(rep.braid.braid, spec.tl_level_k);
      rep.has_temperley_lieb = true;
    }
  }

  // --------------------------------------------------------------------------
  // Stage 4: Koopman-Perron-Frobenius W* Lift & Von Neumann Center Analysis
  // --------------------------------------------------------------------------
  if (rep.has_ulam) {
    const std::size_t m = rep.transition_matrix.n;
    ClassicalWStarBlock ws;
    ws.lift = ploke::opalg::lift_markov_to_wstar(rep.transition_matrix, spec.wstar_coherence_gamma, spec.tolerance);

    // Construct the observable/state W*-algebra M_gamma generated by:
    //   - the classical Abelian coordinate observable D_center = diag(0, ..., 1),
    //   - the coherent deformation generator gamma * H_mix (identically 0 at gamma = 0),
    //   - the pushed-forward classical basis states E_gamma(|k><k|) for k = 0..m-1.
    // At gamma = 0, every generator lies in the diagonal Abelian center D_m (noncommutativity_index = 0,
    // dim Z(M) = m). For gamma > 0 and m >= 2, unitary mixing breaks commutativity with D_m
    // (noncommutativity_index > 0).
    std::vector<Op> wstar_gens;
    wstar_gens.reserve(m + 2);
    Op D_center(m);
    for (std::size_t i = 0; i < m; ++i) {
      D_center(i, i) = Complex(m > 1 ? static_cast<double>(i) / static_cast<double>(m - 1) : 0.0, 0.0);
    }
    wstar_gens.push_back(D_center);
    if (spec.wstar_coherence_gamma > 0.0) {
      wstar_gens.push_back(Complex(spec.wstar_coherence_gamma, 0.0) * ws.lift.mixing_hamiltonian);
    }
    for (std::size_t k = 0; k < m; ++k) {
      wstar_gens.push_back(ws.lift.evolve_state(physis::quantum::basis_state(m, k)));
    }

    ws.von_neumann = ploke::opalg::von_neumann_structure(m, wstar_gens, spec.tolerance);

    const auto [rho_stat, stat_res] = detail::compute_wstar_channel_stationary(rep.transition_matrix, ws.lift);
    ws.beta = spec.kms_beta;
    ws.stationary_state = rho_stat;
    ws.stationary_residual = stat_res;
    const auto stat_eig = ploke::opalg::hermitian_eigen(rho_stat, std::max(spec.tolerance, 1e-7));
    ws.stationary_entropy = detail::safe_entropy_from_eigenvalues(stat_eig.eigenvalues);
    if (stat_eig.eigenvalues.front() > 1e-12) {
      ws.kms = ploke::opalg::tomita_takesaki_kms(
          rho_stat, ws.lift.mixing_hamiltonian, spec.kms_beta, 1.0, std::max(spec.tolerance, 1e-7), 1e-12);
      ws.has_kms = true;
    }

    ws.cptp_residual = ws.lift.cptp_residual;
    ws.classical_diagonal_fidelity = ws.lift.classical_diagonal_fidelity;
    ws.dim_center_complex = ws.von_neumann.dim_center_complex;
    ws.noncommutativity_index = ws.von_neumann.noncommutativity_index;
    ws.is_abelian = ws.von_neumann.is_abelian;

    ws.loss_manifest.representation_name = "classical_wstar_kpf_lift";
    ws.loss_manifest.algebraic_target =
        "CPTP channel E_gamma on M_" + std::to_string(m) + "(C) + von Neumann center Z(M_gamma)";
    ws.loss_manifest.preserved = ws.lift.loss_manifest.preserved;
    ws.loss_manifest.preserved.push_back(
        "exact von Neumann superselection center dim Z(M) = " + std::to_string(ws.dim_center_complex) +
        " and noncommutativity index = " + std::to_string(ws.noncommutativity_index));
    ws.loss_manifest.preserved.push_back("stationary CPTP density entropy S(rho_inf)");
    ws.loss_manifest.lost = ws.lift.loss_manifest.lost;
    ws.loss_manifest.reversible = false;

    rep.wstar = std::move(ws);
    rep.has_wstar = true;
  }

  // --------------------------------------------------------------------------
  // Stage 5: Structural Regime Classification & Composite LossManifest
  // --------------------------------------------------------------------------
  if (rep.has_braid && rep.braid.dynnikov_entropy > 1e-6) {
    rep.regime = ClassicalRegime::BraidedMixingFlow;
  } else if (rep.has_conley_morse &&
             (rep.conley_morse.n_attractors >= 2 ||
              (rep.conley_morse.n_attractors + rep.conley_morse.n_isolated >= 2 &&
               rep.conley_morse.n_saddles + rep.conley_morse.n_repellers >= 1))) {
    rep.regime = ClassicalRegime::MultistableBasinComplex;
  } else if (rep.has_dominant_h1_loop ||
             (!rep.has_rips && rep.has_conley_morse && rep.conley_morse.morse_sets.size() == 1 &&
              rep.conley_morse.morse_sets[0].conley_betti_1 >= 1 &&
              rep.conley_morse.morse_sets[0].cells.size() >= 3)) {
    rep.regime = ClassicalRegime::LimitCycleOscillator;
  } else if (rep.has_conley_morse &&
             (rep.conley_morse.n_attractors == 1 ||
              (rep.conley_morse.morse_sets.size() == 1 && rep.conley_morse.n_isolated == 1))) {
    rep.regime = ClassicalRegime::FixedPointAttractor;
  } else {
    rep.regime = ClassicalRegime::TransientOrUndetermined;
  }

  rep.loss_manifest.representation_name = "topologicalize_classical_dynamics";
  rep.loss_manifest.algebraic_target =
      "Composite classical topologicalization: Z/2 Vietoris-Rips persistence + discrete Conley-Morse poset + "
      "Koopman-PF W* CPTP lift" +
      std::string(rep.has_braid ? " + Artin braid / unitary Temperley-Lieb C* rep" : "");

  if (rep.has_rips) {
    rep.loss_manifest.preserved.push_back(
        "exact Z/2 Vietoris-Rips persistence barcodes (H0, H1, H2), Betti curves, and persistence entropies");
  }
  if (rep.has_conley_morse) {
    rep.loss_manifest.preserved.push_back(
        "chain-recurrent Morse sets, heteroclinic Morse poset DAG, and relative Conley homology H_*(N_k, L_k; Z/2)");
  }
  if (rep.has_wstar) {
    rep.loss_manifest.preserved.push_back(
        "CPTP Koopman-Perron-Frobenius W* channel, von Neumann center Z(M), noncommutativity index, and stationary entropy");
  }
  if (rep.has_braid) {
    rep.loss_manifest.preserved.push_back(
        "Artin braid isotopy class (Dehornoy reduction), writhe, Burau lower bound, and Dynnikov topological entropy");
  }
  if (rep.has_temperley_lieb) {
    rep.loss_manifest.preserved.push_back(
        "unitary A_{k-1} Temperley-Lieb C* braid representation, Ocneanu-Markov / Jones invariant, and unit-circle spectrum");
  }

  rep.loss_manifest.lost = {
      "ambient Euclidean coordinates, diffeomorphism-dependent metric geometry, and exact time parameterization",
  };
  if (rep.has_rips) {
    rep.loss_manifest.lost.push_back("odd-prime homology torsion (reduced to Z/2 coefficients)");
  }
  if (rep.takens_applied) {
    rep.loss_manifest.lost.push_back(
        "unobserved phase-space coordinates reconstructed only up to Takens delay-embedding diffeomorphism");
  }
  if (rep.rips_subsampled) {
    rep.loss_manifest.lost.push_back(
        "fine-scale point cloud density beyond " + std::to_string(rep.rips_landmark_count) +
        " deterministic farthest-point Rips landmarks");
  }
  if (rep.has_ulam && !rep.used_explicit_transition_matrix) {
    rep.loss_manifest.lost.push_back(
        "continuous intra-cell phase-space trajectories coarsened into " +
        std::to_string(rep.transition_matrix.n) + " empirical Ulam partition cells");
  }
  if (rep.has_wstar && spec.wstar_coherence_gamma > 0.0) {
    rep.loss_manifest.lost.push_back(
        "exact classical diagonal Markov probabilities rotated by unitary coherence mixing gamma = " +
        std::to_string(spec.wstar_coherence_gamma));
  }
  rep.loss_manifest.reversible = false;

  return rep;
}

// ============================================================================
// 2. Quantum Dynamical Systems Topologicalization Functor
// ============================================================================

struct BandTorusInput {
  std::size_t nk1 = 0;
  std::size_t nk2 = 0;
  std::size_t n_occupied_bands = 1;
  // Provide exactly one of: occupied_frames, projectors, or hamiltonians (each of size nk1 * nk2,
  // row-major [k1 * nk2 + k2]).
  std::vector<std::vector<std::vector<Complex>>> occupied_frames;
  std::vector<Op> projectors;
  std::vector<Op> hamiltonians;
};

struct BottLatticeInput {
  // Provide either occupied_basis (r orthonormal states of length N) or occupied_projector (N x N).
  Op occupied_projector;
  std::vector<std::vector<Complex>> occupied_basis;
  std::vector<double> x_coords;
  std::vector<double> y_coords;
  double Lx = 0.0;
  double Ly = 0.0;
};

enum class QuantumRegime {
  TopologicalChernOrBottPhase,
  ThermalKmsEquilibrium,
  CoherentUnitaryLoop,
  DrivenNonEquilibriumSteadyState,
  ClassicalDecoheringAlgebra,
  PureStateSink,
};

inline std::string_view regime_name(QuantumRegime r) {
  switch (r) {
    case QuantumRegime::TopologicalChernOrBottPhase: return "TopologicalChernOrBottPhase";
    case QuantumRegime::ThermalKmsEquilibrium: return "ThermalKmsEquilibrium";
    case QuantumRegime::CoherentUnitaryLoop: return "CoherentUnitaryLoop";
    case QuantumRegime::DrivenNonEquilibriumSteadyState: return "DrivenNonEquilibriumSteadyState";
    case QuantumRegime::ClassicalDecoheringAlgebra: return "ClassicalDecoheringAlgebra";
    case QuantumRegime::PureStateSink: return "PureStateSink";
  }
  return "DrivenNonEquilibriumSteadyState";
}

struct QuantumDynamicsSpec {
  // Open quantum GKSL Lindblad dynamical system.
  Op H;
  std::vector<Op> jumps;
  Op rho0;
  double duration = 1.0;
  std::size_t n_steps = 24;
  double beta = 1.0;

  // Optional observables passed to GNS representation (defaults to {H, |0><0|, hopping}).
  std::vector<Op> gns_observables;

  // Trace-distance Vietoris-Rips controls.
  double rips_max_radius = 0.0;      // <= 0 triggers automatic scale selection
  std::size_t max_homology_dim = 2;
  std::size_t max_rips_points = 36;
  double h1_dominance_ratio = 0.15;

  // Optional momentum-space 2D Chern band input (either explicit BandTorusInput or QWZ mass).
  std::optional<BandTorusInput> band_torus;
  std::optional<double> qwz_mass;
  std::size_t qwz_nk = 16;

  // Optional real-space disordered Loring-Hastings Bott index input.
  std::optional<BottLatticeInput> bott_lattice;

  // Optional explicit pure-state loop for Pancharatnam-Berry geometric phase (if empty,
  // auto-extracted from trajectory dominant eigenstates when min_purity >= 0.999).
  std::vector<std::vector<Complex>> pure_state_loop;

  // Optional anyonic exchange braid + Jones-Wenzl unitary C* Temperley-Lieb level k >= 3.
  std::optional<morphe::algebra::Braid> exchange_braid;
  std::size_t tl_level_k = 5;

  double tolerance = 1e-9;
  double faithfulness_tol = 1e-12;
};

struct QuantumTopologicalReport {
  std::size_t hilbert_dim = 0;

  // Block 1: Open Quantum GKSL Orbit & Trace-Distance Persistent Homology.
  std::vector<double> times;
  std::vector<Op> trajectory_states;
  std::vector<double> purity_trajectory;
  std::vector<double> coherence_trajectory;
  std::vector<double> entropy_trajectory;
  double min_purity = 1.0;
  double max_purity = 1.0;
  double orbit_diameter = 0.0;
  double orbit_trace_length = 0.0;

  bool rips_subsampled = false;
  std::size_t rips_landmark_count = 0;
  calx::linalg::Matrix trace_distance_matrix;
  ploke::topalg::RipsPersistenceResult trace_rips;
  std::array<std::size_t, 3> peak_betti{0, 0, 0};
  double dominant_h1_persistence = 0.0;
  bool has_dominant_h1_loop = false;

  // Block 2: C*/W* Algebraic, GNS, Lindblad & Modular KMS Diagnostics.
  ploke::opalg::VonNeumannStructure von_neumann;
  ploke::opalg::LindbladWStarDiagnostics lindblad;
  bool has_gns = false;
  ploke::opalg::GnsRepresentation gns;
  bool has_kms = false;
  ploke::opalg::TomitaTakesakiKms kms;

  // Block 3: Topological Band & Geometric-Phase Invariants.
  bool has_chern = false;
  ploke::topalg::ChernNumberResult chern;
  double band_min_gap = 0.0;

  bool has_bott = false;
  ploke::topalg::BottIndexResult bott;

  bool has_berry_phase = false;
  PancharatnamBerryResult berry_phase;

  // Block 4: Anyonic Exchange Braiding & Unitary Temperley-Lieb C* Representation.
  bool has_exchange_braid = false;
  ploke::topalg::DynamicalBraidResult exchange_braid;
  bool has_temperley_lieb = false;
  ploke::topalg::TemperleyLiebRepResult temperley_lieb;

  // Regime synthesis & composite LossManifest.
  QuantumRegime regime = QuantumRegime::DrivenNonEquilibriumSteadyState;
  phainein::rep::LossManifest loss_manifest;
};

inline QuantumTopologicalReport topologicalize_quantum_dynamics(const QuantumDynamicsSpec& spec) {
  constexpr std::string_view kCtx = "ploke::topologize::topologicalize_quantum_dynamics";
  detail::validate_positive_finite(spec.tolerance, "tolerance", kCtx);
  detail::validate_positive_finite(spec.faithfulness_tol, "faithfulness_tol", kCtx);
  detail::validate_positive_finite(spec.beta, "beta", kCtx);
  detail::validate_nonneg_finite(spec.duration, "duration", kCtx);
  detail::validate_nonneg_finite(spec.h1_dominance_ratio, "h1_dominance_ratio", kCtx);
  if (!std::isfinite(spec.rips_max_radius)) {
    throw std::invalid_argument(std::string(kCtx) + ": rips_max_radius must be finite");
  }
  if (spec.max_homology_dim > 3) {
    throw std::invalid_argument(std::string(kCtx) + ": max_homology_dim must lie in [0, 3]");
  }
  if (spec.H.n == 0 || spec.H.n > ploke::opalg::kMaxOperatorDim) {
    throw std::invalid_argument(std::string(kCtx) + ": Hamiltonian dimension must lie in [1, " +
                                std::to_string(ploke::opalg::kMaxOperatorDim) + "]");
  }
  if (!ploke::opalg::is_hermitian(spec.H, spec.tolerance)) {
    throw std::invalid_argument(std::string(kCtx) + ": Hamiltonian H must be Hermitian");
  }
  if (spec.rho0.n != spec.H.n || spec.rho0.a.size() != spec.H.n * spec.H.n) {
    throw std::invalid_argument(std::string(kCtx) + ": rho0 dimension or storage must match H");
  }
  // Strictly validate spec.rho0 (Hermiticity, PSD, unit trace, finiteness) BEFORE symmetrizing.
  (void)ploke::opalg::von_neumann_entropy(spec.rho0, spec.tolerance);
  for (const Op& J : spec.jumps) {
    if (J.n != spec.H.n || J.a.size() != spec.H.n * spec.H.n) {
      throw std::invalid_argument(std::string(kCtx) + ": jump operator dimension or storage must match H");
    }
    for (const Complex& z : J.a) {
      if (!std::isfinite(z.real()) || !std::isfinite(z.imag())) {
        throw std::invalid_argument(std::string(kCtx) + ": jump operator contains non-finite entry");
      }
    }
  }

  const std::size_t n = spec.H.n;
  QuantumTopologicalReport rep;
  rep.hilbert_dim = n;

  // --------------------------------------------------------------------------
  // Stage 1: Open Quantum GKSL Orbit & Trace-Distance Persistent Homology
  // --------------------------------------------------------------------------
  const auto L = physis::quantum::lindbladian(spec.H, spec.jumps);
  const std::size_t n_pts = (spec.duration == 0.0 || spec.n_steps == 0) ? 1 : (spec.n_steps + 1);
  rep.times.reserve(n_pts);
  rep.trajectory_states.reserve(n_pts);
  rep.purity_trajectory.reserve(n_pts);
  rep.coherence_trajectory.reserve(n_pts);
  rep.entropy_trajectory.reserve(n_pts);

  auto project_step_density = [&](const Op& X) -> Op {
    Op h = ploke::opalg::hermitian_part(X);
    const auto eig = ploke::opalg::hermitian_eigen(h, std::max(spec.tolerance, 1e-7));
    if (eig.eigenvalues.front() < 0.0) {
      std::vector<double> w(n, 0.0);
      double sum = 0.0;
      for (std::size_t k = 0; k < n; ++k) {
        w[k] = std::max(0.0, eig.eigenvalues[k]);
        sum += w[k];
      }
      if (sum > 0.0 && std::isfinite(sum)) {
        Op clean(n);
        for (std::size_t k = 0; k < n; ++k) {
          const double pk = w[k] / sum;
          if (pk <= 0.0) continue;
          for (std::size_t i = 0; i < n; ++i) {
            const Complex ui = eig.eigenvectors(i, k) * pk;
            for (std::size_t j = 0; j < n; ++j) {
              clean(i, j) += ui * std::conj(eig.eigenvectors(j, k));
            }
          }
        }
        return ploke::opalg::hermitian_part(clean);
      }
    }
    const double tr = physis::quantum::trace(h).real();
    if (tr > 0.0 && std::fabs(tr - 1.0) > 1e-13) {
      h = Complex(1.0 / tr, 0.0) * h;
    }
    return h;
  };

  Op cur_rho = project_step_density(spec.rho0);

  if (n_pts == 1) {
    rep.times.push_back(0.0);
    rep.trajectory_states.push_back(cur_rho);
  } else {
    const double dt = spec.duration / static_cast<double>(spec.n_steps);
    const calx::linalg::Matrix P_step = physis::quantum::propagator(L, dt);
    rep.times.push_back(0.0);
    rep.trajectory_states.push_back(cur_rho);
    for (std::size_t step = 1; step <= spec.n_steps; ++step) {
      cur_rho = project_step_density(physis::quantum::stepped(P_step, cur_rho));
      rep.times.push_back(static_cast<double>(step) * dt);
      rep.trajectory_states.push_back(cur_rho);
    }
  }

  rep.min_purity = std::numeric_limits<double>::infinity();
  rep.max_purity = 0.0;
  std::vector<std::vector<Complex>> dominant_vecs;
  dominant_vecs.reserve(n_pts);

  for (std::size_t m = 0; m < n_pts; ++m) {
    const Op& rho = rep.trajectory_states[m];
    const double p = physis::quantum::purity(rho);
    const double c = ploke::opalg::coherence_ratio(rho);
    const auto eig = ploke::opalg::hermitian_eigen(rho, std::max(spec.tolerance, 1e-7));
    const double s = detail::safe_entropy_from_eigenvalues(eig.eigenvalues);
    rep.purity_trajectory.push_back(p);
    rep.coherence_trajectory.push_back(c);
    rep.entropy_trajectory.push_back(s);
    rep.min_purity = std::min(rep.min_purity, p);
    rep.max_purity = std::max(rep.max_purity, p);

    std::vector<Complex> top_v(n);
    for (std::size_t i = 0; i < n; ++i) top_v[i] = eig.eigenvectors(i, n - 1);
    dominant_vecs.push_back(std::move(top_v));
  }

  for (std::size_t m = 0; m + 1 < n_pts; ++m) {
    rep.orbit_trace_length +=
        quantum_trace_distance(rep.trajectory_states[m], rep.trajectory_states[m + 1], std::max(spec.tolerance, 1e-7));
  }

  // Build trace-distance matrix and run Vietoris-Rips persistent homology.
  const calx::linalg::Matrix full_D = quantum_trace_distance_matrix(rep.trajectory_states, std::max(spec.tolerance, 1e-7));
  rep.orbit_diameter = detail::distance_matrix_diameter(full_D);

  const auto landmark_idx = detail::farthest_point_indices_from_distances(full_D, spec.max_rips_points);
  rep.rips_subsampled = (landmark_idx.size() < n_pts);
  rep.rips_landmark_count = landmark_idx.size();
  rep.trace_distance_matrix = rep.rips_subsampled ? detail::submatrix(full_D, landmark_idx) : full_D;

  const double eff_radius =
      (spec.rips_max_radius > 0.0) ? spec.rips_max_radius : auto_rips_max_radius(rep.trace_distance_matrix, spec.max_homology_dim);
  rep.trace_rips = ploke::topalg::rips_persistent_homology_from_distances(
      rep.trace_distance_matrix, eff_radius, spec.max_homology_dim);
  rep.peak_betti = detail::compute_peak_betti(rep.trace_rips);
  rep.dominant_h1_persistence =
      detail::compute_dominant_persistence(rep.trace_rips.bars_h1, rep.trace_rips.max_radius);
  rep.has_dominant_h1_loop =
      (rep.orbit_diameter > 0.0) &&
      (rep.dominant_h1_persistence >= spec.h1_dominance_ratio * rep.orbit_diameter);

  // --------------------------------------------------------------------------
  // Stage 2: C*/W* Von Neumann Structure, Lindblad Diagnostics, GNS & KMS
  // --------------------------------------------------------------------------
  std::vector<Op> alg_gens;
  alg_gens.reserve(1 + spec.jumps.size());
  alg_gens.push_back(spec.H);
  for (const Op& J : spec.jumps) alg_gens.push_back(J);
  rep.von_neumann = ploke::opalg::von_neumann_structure(n, alg_gens, spec.tolerance);

  rep.lindblad = ploke::opalg::lindblad_wstar_diagnostics(
      spec.H, spec.jumps, spec.rho0, spec.duration, spec.beta, spec.tolerance);

  const Op& rho_inf = rep.lindblad.rho_stationary;
  const auto stat_eig = ploke::opalg::hermitian_eigen(rho_inf, std::max(spec.tolerance, 1e-7));
  if (stat_eig.eigenvalues.front() >= -std::max(spec.tolerance, 1e-7)) {
    const std::vector<Op> obs =
        spec.gns_observables.empty() ? detail::default_gns_observables(spec.H) : spec.gns_observables;
    rep.gns = ploke::opalg::gns_representation(rho_inf, obs, std::max(spec.tolerance, 1e-7));
    rep.has_gns = true;

    if (stat_eig.eigenvalues.front() > spec.faithfulness_tol) {
      rep.kms = ploke::opalg::tomita_takesaki_kms(
          rho_inf, spec.H, spec.beta, 1.0, std::max(spec.tolerance, 1e-7), spec.faithfulness_tol);
      rep.has_kms = true;
    }
  }

  // --------------------------------------------------------------------------
  // Stage 3: Topological Band Invariants (FHS Chern, Bott Index) & Berry Phase
  // --------------------------------------------------------------------------
  if (spec.band_torus.has_value()) {
    const auto& bt = *spec.band_torus;
    if (bt.nk1 < 2 || bt.nk2 < 2) {
      throw std::invalid_argument(std::string(kCtx) + ": band_torus requires nk1 >= 2 and nk2 >= 2");
    }
    const std::size_t n_grid = bt.nk1 * bt.nk2;
    const int mode_count = static_cast<int>(!bt.occupied_frames.empty()) +
                           static_cast<int>(!bt.projectors.empty()) +
                           static_cast<int>(!bt.hamiltonians.empty());
    if (mode_count != 1) {
      throw std::invalid_argument(
          std::string(kCtx) + ": band_torus must populate exactly one of occupied_frames, projectors, or hamiltonians");
    }

    if (!bt.occupied_frames.empty()) {
      rep.chern = ploke::topalg::discrete_chern_number_multiband(bt.nk1, bt.nk2, bt.occupied_frames);
      rep.has_chern = true;
    } else if (!bt.projectors.empty()) {
      rep.chern = ploke::topalg::discrete_chern_number_from_projectors(bt.nk1, bt.nk2, bt.projectors);
      rep.has_chern = true;
    } else {
      if (bt.hamiltonians.size() != n_grid) {
        throw std::invalid_argument(std::string(kCtx) + ": band_torus.hamiltonians size must equal nk1 * nk2");
      }
      const std::size_t band_dim = bt.hamiltonians[0].n;
      if (bt.n_occupied_bands == 0 || bt.n_occupied_bands >= band_dim) {
        throw std::invalid_argument(std::string(kCtx) + ": band_torus.n_occupied_bands must lie in [1, band_dim - 1]");
      }
      std::vector<std::vector<std::vector<Complex>>> frames;
      frames.reserve(n_grid);
      double min_gap = std::numeric_limits<double>::infinity();
      for (const Op& Hk : bt.hamiltonians) {
        if (Hk.n != band_dim) {
          throw std::invalid_argument(std::string(kCtx) + ": non-uniform Bloch Hamiltonian dimension on band_torus");
        }
        const auto eig = ploke::opalg::hermitian_eigen(Hk, spec.tolerance);
        min_gap = std::min(min_gap, eig.eigenvalues[bt.n_occupied_bands] - eig.eigenvalues[bt.n_occupied_bands - 1]);
        std::vector<std::vector<Complex>> frame(bt.n_occupied_bands, std::vector<Complex>(band_dim));
        for (std::size_t b = 0; b < bt.n_occupied_bands; ++b) {
          for (std::size_t r = 0; r < band_dim; ++r) frame[b][r] = eig.eigenvectors(r, b);
        }
        frames.push_back(std::move(frame));
      }
      rep.band_min_gap = std::isfinite(min_gap) ? min_gap : 0.0;
      rep.chern = ploke::topalg::discrete_chern_number_multiband(bt.nk1, bt.nk2, frames);
      rep.has_chern = true;
    }
  } else if (spec.qwz_mass.has_value()) {
    const auto model = ploke::topalg::qwz_chern_model(spec.qwz_nk, *spec.qwz_mass);
    rep.band_min_gap = model.min_band_gap;
    rep.chern = ploke::topalg::discrete_chern_number(spec.qwz_nk, spec.qwz_nk, model.lower_band_states);
    rep.has_chern = true;
  }

  if (spec.bott_lattice.has_value()) {
    const auto& bl = *spec.bott_lattice;
    if (!bl.occupied_basis.empty()) {
      rep.bott = ploke::topalg::bott_index_from_basis(bl.occupied_basis, bl.x_coords, bl.y_coords, bl.Lx, bl.Ly);
    } else {
      rep.bott = ploke::topalg::bott_index(bl.occupied_projector, bl.x_coords, bl.y_coords, bl.Lx, bl.Ly);
    }
    rep.has_bott = true;
  }

  if (!spec.pure_state_loop.empty()) {
    rep.berry_phase = pancharatnam_berry_phase(spec.pure_state_loop, /*from_dominant_eigenstates=*/false);
    rep.has_berry_phase = true;
  } else if (n_pts >= 2 && rep.min_purity >= 1.0 - 1e-3) {
    rep.berry_phase = pancharatnam_berry_phase(dominant_vecs, /*from_dominant_eigenstates=*/true);
    rep.has_berry_phase = true;
  }

  // --------------------------------------------------------------------------
  // Stage 4: Unitary Temperley-Lieb C* Braid Representation
  // --------------------------------------------------------------------------
  if (spec.exchange_braid.has_value()) {
    rep.exchange_braid = ploke::topalg::analyze_dynamical_braid(*spec.exchange_braid);
    rep.has_exchange_braid = true;
    const std::size_t n_strands = spec.exchange_braid->strands;
    if (n_strands >= 2 && n_strands <= 6) {
      if (spec.tl_level_k < 3) {
        throw std::invalid_argument(std::string(kCtx) + ": tl_level_k must be >= 3");
      }
      rep.temperley_lieb = ploke::topalg::temperley_lieb_unitary_path_rep(*spec.exchange_braid, spec.tl_level_k);
      rep.has_temperley_lieb = true;
    }
  }

  // --------------------------------------------------------------------------
  // Stage 5: Quantum Regime Classification & Composite LossManifest
  // --------------------------------------------------------------------------
  if ((rep.has_chern && rep.chern.chern_integer != 0) || (rep.has_bott && rep.bott.bott_integer != 0)) {
    rep.regime = QuantumRegime::TopologicalChernOrBottPhase;
  } else if (spec.jumps.empty() && rep.min_purity >= 1.0 - 1e-3) {
    rep.regime = QuantumRegime::CoherentUnitaryLoop;
  } else if (!spec.jumps.empty() && rep.von_neumann.is_abelian) {
    rep.regime = QuantumRegime::ClassicalDecoheringAlgebra;
  } else if (rep.lindblad.is_kms_equilibrium || (rep.has_kms && rep.kms.is_kms_equilibrium)) {
    rep.regime = QuantumRegime::ThermalKmsEquilibrium;
  } else if (rep.has_gns && rep.gns.is_pure) {
    rep.regime = QuantumRegime::PureStateSink;
  } else {
    rep.regime = QuantumRegime::DrivenNonEquilibriumSteadyState;
  }

  rep.loss_manifest.representation_name = "topologicalize_quantum_dynamics";
  rep.loss_manifest.algebraic_target =
      "Composite quantum topologicalization: trace-distance Z/2 persistence + W* von Neumann / GNS / KMS structure" +
      std::string(rep.has_chern ? " + FHS lattice Chern C_1" : "") +
      std::string(rep.has_bott ? " + Loring-Hastings Bott index" : "") +
      std::string(rep.has_berry_phase ? " + Pancharatnam-Berry holonomy" : "") +
      std::string(rep.has_temperley_lieb ? " + unitary A_{k-1} Temperley-Lieb C* rep" : "");

  rep.loss_manifest.preserved = {
      "exact GKSL density-matrix semigroup trajectory rho(t) and purity / coherence / von Neumann entropy profiles",
      "exact quantum trace-distance metric D_tr(rho_a, rho_b) = 0.5 Tr|rho_a - rho_b| and Z/2 Vietoris-Rips persistence",
      "exact von Neumann bicommutant M'', commutant M', superselection center Z(M), and noncommutativity index",
      "exact Lindblad relaxation gap and (beta, H)-KMS detailed-balance breaking diagnostics",
  };
  if (rep.has_gns) {
    rep.loss_manifest.preserved.push_back(
        "exact GNS cyclic Hilbert space H_omega = M_n(C) / N_omega and *-homomorphism expectation fidelity");
  }
  if (rep.has_kms) {
    rep.loss_manifest.preserved.push_back(
        "exact Tomita-Takesaki modular Hamiltonian K_omega = -log(rho_inf) and modular flow sigma_t^omega");
  }
  if (rep.has_chern) {
    rep.loss_manifest.preserved.push_back(
        "exact gauge-invariant FHS first Chern number C_1 = " + std::to_string(rep.chern.chern_integer));
  }
  if (rep.has_bott) {
    rep.loss_manifest.preserved.push_back(
        "exact real-space Loring-Hastings Bott index = " + std::to_string(rep.bott.bott_integer));
  }
  if (rep.has_berry_phase) {
    rep.loss_manifest.preserved.push_back(
        "local U(1) gauge-invariant Pancharatnam-Berry geometric holonomy e^{i Phi_B}");
  }
  if (rep.has_temperley_lieb) {
    rep.loss_manifest.preserved.push_back(
        "unitary Jones-Wenzl C* path representation U(beta) and Ocneanu-Markov / Jones invariant");
  }

  rep.loss_manifest.lost = {
      "individual stochastic quantum-jump unraveling paths (compressed to ensemble GKSL state rho(t))",
      "unitary basis coordinates beyond trace-distance proximity and gauge-invariant holonomies",
      "odd-prime homology torsion (reduced to Z/2 persistence coefficients)",
  };
  if (rep.rips_subsampled) {
    rep.loss_manifest.lost.push_back(
        "fine temporal density-matrix samples beyond " + std::to_string(rep.rips_landmark_count) +
        " deterministic farthest-point trace-distance landmarks");
  }
  if (rep.has_gns && !rep.gns.is_faithful) {
    rep.loss_manifest.lost.push_back(
        "Gelfand left-ideal kernel N_omega of dimension " + std::to_string(rep.gns.kernel_dim) +
        " quotiented to zero in H_omega");
  }
  if (!rep.has_kms) {
    rep.loss_manifest.lost.push_back(
        "exact modular logarithm K_omega = -log(rho_inf) unavailable on rank-deficient (non-faithful) stationary state");
  }
  rep.loss_manifest.reversible = false;

  return rep;
}

// ============================================================================
// 3. Topological Invariance Certification Helpers
// ============================================================================

struct InvarianceTolerances {
  double braid_entropy_tol = 1e-4;
  double max_normalized_h1_bottleneck = 0.35;
};

struct InvarianceComparison {
  bool compared_rips = false;
  double h0_bottleneck = 0.0;
  double h0_wasserstein_1 = 0.0;
  double h1_bottleneck = 0.0;
  double h1_wasserstein_1 = 0.0;
  double normalized_h0_bottleneck = 0.0;
  double normalized_h1_bottleneck = 0.0;
  double normalized_h1_wasserstein_1 = 0.0;
  bool betti_at_max_radius_match = true;
  bool peak_betti_match = true;
  bool peak_betti_h1_match = true;
  bool dominant_h1_loop_match = true;

  bool compared_conley_morse = false;
  bool conley_attractor_count_match = true;
  bool conley_morse_count_match = true;

  bool compared_braid = false;
  double braid_entropy_diff = 0.0;
  bool braid_entropy_match = true;
  bool braid_isotopy_match = true;

  bool compared_wstar = false;
  bool wstar_abelian_match = true;

  bool regime_match = false;
  bool topologically_equivalent = false;
};

inline InvarianceComparison verify_topological_invariance(
    const ClassicalTopologicalReport& a,
    const ClassicalTopologicalReport& b,
    const InvarianceTolerances& tol = {}) {
  detail::validate_nonneg_finite(tol.braid_entropy_tol, "braid_entropy_tol",
                                 "ploke::topologize::verify_topological_invariance");
  detail::validate_nonneg_finite(tol.max_normalized_h1_bottleneck, "max_normalized_h1_bottleneck",
                                 "ploke::topologize::verify_topological_invariance");

  InvarianceComparison cmp;
  cmp.regime_match = (a.regime == b.regime);
  bool equiv = cmp.regime_match;

  if (a.has_rips && b.has_rips) {
    cmp.compared_rips = true;
    cmp.h0_bottleneck = ploke::topalg::diagram_bottleneck(a.rips.bars_h0, b.rips.bars_h0);
    cmp.h0_wasserstein_1 = ploke::topalg::diagram_wasserstein_1(a.rips.bars_h0, b.rips.bars_h0);
    cmp.h1_bottleneck = ploke::topalg::diagram_bottleneck(a.rips.bars_h1, b.rips.bars_h1);
    cmp.h1_wasserstein_1 = ploke::topalg::diagram_wasserstein_1(a.rips.bars_h1, b.rips.bars_h1);

    const double scale_a = (a.point_cloud_diameter > 0.0) ? a.point_cloud_diameter : 1.0;
    const double scale_b = (b.point_cloud_diameter > 0.0) ? b.point_cloud_diameter : 1.0;
    const auto norm_h0_a = detail::normalize_bars(a.rips.bars_h0, scale_a);
    const auto norm_h0_b = detail::normalize_bars(b.rips.bars_h0, scale_b);
    const auto norm_h1_a = detail::normalize_bars(a.rips.bars_h1, scale_a);
    const auto norm_h1_b = detail::normalize_bars(b.rips.bars_h1, scale_b);

    cmp.normalized_h0_bottleneck = ploke::topalg::diagram_bottleneck(norm_h0_a, norm_h0_b);
    cmp.normalized_h1_bottleneck = ploke::topalg::diagram_bottleneck(norm_h1_a, norm_h1_b);
    cmp.normalized_h1_wasserstein_1 = ploke::topalg::diagram_wasserstein_1(norm_h1_a, norm_h1_b);

    cmp.betti_at_max_radius_match = (a.rips.betti_at_max_radius == b.rips.betti_at_max_radius);
    cmp.peak_betti_match = (a.peak_betti == b.peak_betti);
    cmp.peak_betti_h1_match = (a.peak_betti[1] == b.peak_betti[1]);
    cmp.dominant_h1_loop_match = (a.has_dominant_h1_loop == b.has_dominant_h1_loop);

    equiv = equiv && cmp.dominant_h1_loop_match &&
            std::isfinite(cmp.normalized_h1_bottleneck) &&
            (cmp.normalized_h1_bottleneck <= tol.max_normalized_h1_bottleneck);
  }

  if (a.has_conley_morse && b.has_conley_morse) {
    cmp.compared_conley_morse = true;
    // Compare terminal attracting Morse sets (empty exit set L_k = empty: Attractors + Isolated sinks),
    // which is invariant to whether a single boundary sample enters a closed orbit from a transient bin.
    const std::size_t sinks_a = a.conley_morse.n_attractors + a.conley_morse.n_isolated;
    const std::size_t sinks_b = b.conley_morse.n_attractors + b.conley_morse.n_isolated;
    cmp.conley_attractor_count_match = (sinks_a == sinks_b);
    cmp.conley_morse_count_match = (a.conley_morse.morse_sets.size() == b.conley_morse.morse_sets.size());
    equiv = equiv && cmp.conley_attractor_count_match;
  }

  if (a.has_braid && b.has_braid) {
    cmp.compared_braid = true;
    cmp.braid_entropy_diff = std::fabs(a.braid.dynnikov_entropy - b.braid.dynnikov_entropy);
    cmp.braid_entropy_match = (cmp.braid_entropy_diff <= tol.braid_entropy_tol);
    cmp.braid_isotopy_match = (a.braid.reduced_word == b.braid.reduced_word);
    equiv = equiv && cmp.braid_entropy_match;
  }

  if (a.has_wstar && b.has_wstar) {
    cmp.compared_wstar = true;
    cmp.wstar_abelian_match = (a.wstar.is_abelian == b.wstar.is_abelian);
  }

  const bool any_block_compared =
      cmp.compared_rips || cmp.compared_conley_morse || cmp.compared_braid || cmp.compared_wstar;
  cmp.topologically_equivalent = any_block_compared && equiv;
  return cmp;
}

// Local U(1) gauge invariance helper for comparing two quantum topologicalization reports
// (e.g., original Bloch states / pure loops vs. locally gauge-rotated e^{i theta_k} |psi_k>).
struct QuantumInvarianceComparison {
  bool compared_trace_rips = true;
  double h0_bottleneck = 0.0;
  double h1_bottleneck = 0.0;
  bool compared_chern = false;
  bool chern_match = true;
  bool compared_bott = false;
  bool bott_match = true;
  bool compared_berry = false;
  double berry_holonomy_diff = 0.0;
  bool berry_match = true;
  bool compared_wstar = true;
  bool center_dim_match = true;
  bool regime_match = false;
  bool invariants_match = false;
};

inline QuantumInvarianceComparison verify_topological_invariance(
    const QuantumTopologicalReport& a,
    const QuantumTopologicalReport& b,
    double tolerance = 1e-8) {
  detail::validate_positive_finite(tolerance, "tolerance", "ploke::topologize::verify_topological_invariance");

  QuantumInvarianceComparison cmp;
  cmp.h0_bottleneck = ploke::topalg::diagram_bottleneck(a.trace_rips.bars_h0, b.trace_rips.bars_h0);
  cmp.h1_bottleneck = ploke::topalg::diagram_bottleneck(a.trace_rips.bars_h1, b.trace_rips.bars_h1);
  cmp.center_dim_match = (a.von_neumann.dim_center_complex == b.von_neumann.dim_center_complex) &&
                         (a.von_neumann.is_abelian == b.von_neumann.is_abelian);
  cmp.regime_match = (a.regime == b.regime);

  bool ok = cmp.center_dim_match && cmp.regime_match;
  if (cmp.compared_trace_rips) {
    ok = ok && std::isfinite(cmp.h0_bottleneck) && (cmp.h0_bottleneck <= tolerance) &&
         std::isfinite(cmp.h1_bottleneck) && (cmp.h1_bottleneck <= tolerance);
  }
  if (a.has_chern && b.has_chern) {
    cmp.compared_chern = true;
    cmp.chern_match = (a.chern.chern_integer == b.chern.chern_integer);
    ok = ok && cmp.chern_match;
  }
  if (a.has_bott && b.has_bott) {
    cmp.compared_bott = true;
    cmp.bott_match = (a.bott.bott_integer == b.bott.bott_integer);
    ok = ok && cmp.bott_match;
  }
  if (a.has_berry_phase && b.has_berry_phase) {
    cmp.compared_berry = true;
    cmp.berry_holonomy_diff = std::abs(a.berry_phase.holonomy - b.berry_phase.holonomy);
    cmp.berry_match = (cmp.berry_holonomy_diff <= tolerance);
    ok = ok && cmp.berry_match;
  }
  cmp.invariants_match = ok;
  return cmp;
}

}  // namespace ploke::topologize
