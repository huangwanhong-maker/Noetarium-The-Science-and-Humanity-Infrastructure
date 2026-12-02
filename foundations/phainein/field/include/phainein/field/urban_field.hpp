// Discrete Field Theory on Manifestational 2-Complexes and Plural Attractor-Metric
// Humanist Policy Evaluation (`phainein::field`).
//
// Part A — Coupled Scalar–Gauge Value & Cultural Field on a Manifestational 2-Complex:
//   Models an urban spatial/institutional 2-complex X = (V, E, F) (phainein::ir::ManifestComplex)
//   carrying a K-component value/cultural matter field phi_v in R^K on 0-cells (vertices) coupled
//   to a gauge connection theta_e in R on 1-cells (SO(2) ~= U(1) rotations on pairs (2p, 2p+1)
//   for K >= 2, or Z2 link sign cos(theta_e) for K = 1) with Wilson plaquette frustration across
//   2-cells, exact local gauge invariance (when external bias h_v = 0), exact analytical gradients,
//   overdamped Langevin / gradient-flow dynamics honoring frozen observed links, spatial domain
//   wall and correlation-length diagnostics, and exact Hodge decomposition of the gauge-invariant
//   Noether U(1) relational-wealth current via phainein::rep::SpectralHodgeRep.
//
// Part B — Plural Attractor-Metric Humanist Policy Evaluation:
//   Implements non-scalar plural attractor metrics (Pareto product-order undominated set,
//   leximin bridging ranking, coverage paired with persistent-minority protection regardless of
//   mass, Quality-Diversity archive indexed by exact value-kind signature, and strict section 3.6
//   anti-manipulation refusal of options targeting population value shift).
//
// Pure header-only C++20; zero file, console, or network I/O; strict input validation.

#pragma once

#include <calx/random/stream.hpp>
#include <phainein/ir/complex.hpp>
#include <phainein/rep/representations.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <queue>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace phainein::field {

// ============================================================================
// Part A — Coupled Scalar–Gauge Value & Cultural Field on a 2-Complex
// ============================================================================

struct UrbanFieldParams {
  std::size_t field_dim = 2;       // K >= 1 components per vertex
  double default_r = 1.0;          // local bifurcation parameter r_v (> 0: symmetry breaking)
  double default_u = 1.0;          // local quartic stabilization u_v (> 0)
  double default_J = 1.0;          // default edge coupling scale (>= 0)
  double beta = 1.0;               // Wilson plaquette coupling beta (>= 0)
  bool use_edge_weights = true;    // when edge_J is empty, J_e = default_J * edges[e].weight
  bool use_face_weights = true;    // when face_w is empty, w_f = faces[f].coupling_weight

  // Optional per-cell parameter overrides (empty => use defaults above).
  std::vector<double> vertex_r;                       // size 0 or V
  std::vector<double> vertex_u;                       // size 0 or V (all > 0)
  std::vector<std::vector<double>> external_field_h;  // size 0 or V (each size K)
  std::vector<double> edge_J;                         // size 0 or E (all >= 0)
  std::vector<double> face_w;                         // size 0 or F (all >= 0)

  // Deterministic Philox seed for built-in gauge-invariance self-verification.
  std::uint64_t gauge_check_seed = 0x504841494649454CULL;
};

struct FieldState {
  std::vector<std::vector<double>> phi;  // V x K matter / value-culture field on 0-cells
  std::vector<double> theta;             // E gauge connection angles on 1-cells
};

struct FieldGradients {
  std::vector<std::vector<double>> grad_phi;  // V x K exact gradient dF / d(phi_v)
  std::vector<double> grad_theta;             // E exact gradient dF / d(theta_e)
};

struct FieldEnergyReport {
  double kinetic_coupling_energy = 0.0;
  double potential_energy = 0.0;
  double gauge_wilson_energy = 0.0;
  double total_free_energy = 0.0;

  double mean_order_parameter = 0.0;
  double rms_field_amplitude = 0.0;

  std::vector<double> edge_covariant_tension;   // ||D_e phi||_2^2 per edge
  std::vector<std::size_t> domain_wall_edges;   // edges where ||D_e phi||_2^2 > mean + 1 std
  double domain_wall_fraction = 0.0;

  std::vector<double> plaquette_holonomies;     // theta_f per 2-cell
  std::vector<std::size_t> frustrated_plaquettes;  // 2-cells where 1 - cos(theta_f) > 0.25

  double cultural_correlation_length = 0.0;

  // Exact Noether U(1) relational-wealth current (K >= 2) or scalar gradient flux (K = 1),
  // orthogonally decomposed via phainein::rep::SpectralHodgeRep.
  std::vector<double> relational_flux_cochain;
  double flux_total_squared_norm = 0.0;
  double flux_gradient_share = 0.0;
  double flux_curl_share = 0.0;
  double flux_harmonic_share = 0.0;
  double flux_orthogonality_error = 0.0;

  // Built-in local gauge-invariance audit (exact |F[phi^alpha, theta^alpha] - F[phi, theta]| when h = 0).
  bool external_field_present = false;
  double gauge_invariance_error = 0.0;
  double flux_gauge_invariance_error = 0.0;
};

struct FieldEvolutionConfig {
  std::size_t steps = 200;
  double dt = 0.02;
  double temperature = 0.0;
  double matter_mobility = 1.0;
  double gauge_mobility = 0.5;
  bool evolve_gauge = true;
  std::vector<std::size_t> frozen_edges;
  double burn_in_fraction = 0.25;
  bool adaptive_backtracking_at_zero_t = true;
  std::uint64_t seed = 0x555242414E464945ULL;
};

struct FieldEvolutionReport {
  FieldState initial_state;
  FieldState final_state;
  double initial_energy = 0.0;
  double final_energy = 0.0;
  bool energy_monotone_nonincreasing = true;
  std::vector<double> energy_trajectory;
  std::vector<double> order_parameter_trajectory;
  double susceptibility = 0.0;
  FieldEnergyReport final_report;
};

namespace detail {

struct ResolvedFieldParams {
  std::size_t V = 0;
  std::size_t E = 0;
  std::size_t F = 0;
  std::size_t K = 2;
  double beta = 1.0;
  std::vector<double> r;
  std::vector<double> u;
  std::vector<std::vector<double>> h;
  std::vector<double> J;
  std::vector<double> w;
  bool has_nonzero_h = false;
};

inline ResolvedFieldParams resolve_and_validate(
    const ir::ManifestComplex& complex,
    const FieldState& state,
    const UrbanFieldParams& params) {
  std::string reason;
  if (!complex.validate(&reason)) {
    throw std::invalid_argument("phainein::field: invalid ManifestComplex: " + reason);
  }
  if (params.field_dim == 0) {
    throw std::invalid_argument("phainein::field: field_dim (K) must be at least 1");
  }
  if (!std::isfinite(params.default_r)) {
    throw std::invalid_argument("phainein::field: default_r must be finite");
  }
  if (!std::isfinite(params.default_u) || params.default_u <= 0.0) {
    throw std::invalid_argument("phainein::field: default_u must be finite and strictly positive");
  }
  if (!std::isfinite(params.default_J) || params.default_J < 0.0) {
    throw std::invalid_argument("phainein::field: default_J must be finite and non-negative");
  }
  if (!std::isfinite(params.beta) || params.beta < 0.0) {
    throw std::invalid_argument("phainein::field: beta must be finite and non-negative");
  }

  ResolvedFieldParams out;
  out.V = complex.occasions.size();
  out.E = complex.edges.size();
  out.F = complex.faces.size();
  out.K = params.field_dim;
  out.beta = params.beta;

  // Validate state shape and finiteness.
  if (state.phi.size() != out.V) {
    throw std::invalid_argument("phainein::field: state.phi size must equal vertex (occasion) count");
  }
  for (std::size_t v = 0; v < out.V; ++v) {
    if (state.phi[v].size() != out.K) {
      throw std::invalid_argument("phainein::field: state.phi[" + std::to_string(v) +
                                  "] size must equal field_dim");
    }
    for (std::size_t k = 0; k < out.K; ++k) {
      if (!std::isfinite(state.phi[v][k])) {
        throw std::invalid_argument("phainein::field: non-finite matter field component at vertex " +
                                    std::to_string(v));
      }
    }
  }
  if (state.theta.size() != out.E) {
    throw std::invalid_argument("phainein::field: state.theta size must equal edge count");
  }
  for (std::size_t e = 0; e < out.E; ++e) {
    if (!std::isfinite(state.theta[e])) {
      throw std::invalid_argument("phainein::field: non-finite gauge angle at edge " + std::to_string(e));
    }
  }

  // Resolve vertex_r.
  if (params.vertex_r.empty()) {
    out.r.assign(out.V, params.default_r);
  } else if (params.vertex_r.size() == out.V) {
    out.r = params.vertex_r;
    for (std::size_t v = 0; v < out.V; ++v) {
      if (!std::isfinite(out.r[v])) {
        throw std::invalid_argument("phainein::field: non-finite vertex_r at vertex " + std::to_string(v));
      }
    }
  } else {
    throw std::invalid_argument("phainein::field: vertex_r size must be 0 or equal to vertex count");
  }

  // Resolve vertex_u.
  if (params.vertex_u.empty()) {
    out.u.assign(out.V, params.default_u);
  } else if (params.vertex_u.size() == out.V) {
    out.u = params.vertex_u;
    for (std::size_t v = 0; v < out.V; ++v) {
      if (!std::isfinite(out.u[v]) || out.u[v] <= 0.0) {
        throw std::invalid_argument("phainein::field: vertex_u must be finite and strictly positive at vertex " +
                                    std::to_string(v));
      }
    }
  } else {
    throw std::invalid_argument("phainein::field: vertex_u size must be 0 or equal to vertex count");
  }

  // Resolve external_field_h.
  if (params.external_field_h.empty()) {
    out.h.assign(out.V, std::vector<double>(out.K, 0.0));
  } else if (params.external_field_h.size() == out.V) {
    out.h = params.external_field_h;
    for (std::size_t v = 0; v < out.V; ++v) {
      if (out.h[v].size() != out.K) {
        throw std::invalid_argument("phainein::field: external_field_h[" + std::to_string(v) +
                                    "] size must equal field_dim");
      }
      for (std::size_t k = 0; k < out.K; ++k) {
        if (!std::isfinite(out.h[v][k])) {
          throw std::invalid_argument("phainein::field: non-finite external_field_h at vertex " +
                                      std::to_string(v));
        }
        if (out.h[v][k] != 0.0) out.has_nonzero_h = true;
      }
    }
  } else {
    throw std::invalid_argument("phainein::field: external_field_h size must be 0 or equal to vertex count");
  }

  // Resolve edge_J.
  if (params.edge_J.empty()) {
    out.J.resize(out.E);
    for (std::size_t e = 0; e < out.E; ++e) {
      const double w_e = params.use_edge_weights ? complex.edges[e].weight : 1.0;
      if (!std::isfinite(w_e) || w_e < 0.0) {
        throw std::invalid_argument("phainein::field: negative or non-finite edge weight at edge " +
                                    std::to_string(e));
      }
      out.J[e] = params.default_J * w_e;
    }
  } else if (params.edge_J.size() == out.E) {
    out.J = params.edge_J;
    for (std::size_t e = 0; e < out.E; ++e) {
      if (!std::isfinite(out.J[e]) || out.J[e] < 0.0) {
        throw std::invalid_argument("phainein::field: edge_J must be finite and non-negative at edge " +
                                    std::to_string(e));
      }
    }
  } else {
    throw std::invalid_argument("phainein::field: edge_J size must be 0 or equal to edge count");
  }

  // Resolve face_w.
  if (params.face_w.empty()) {
    out.w.resize(out.F);
    for (std::size_t f = 0; f < out.F; ++f) {
      const double wf = params.use_face_weights ? complex.faces[f].coupling_weight : 1.0;
      if (!std::isfinite(wf) || wf < 0.0) {
        throw std::invalid_argument("phainein::field: negative or non-finite face weight at face " +
                                    std::to_string(f));
      }
      out.w[f] = wf;
    }
  } else if (params.face_w.size() == out.F) {
    out.w = params.face_w;
    for (std::size_t f = 0; f < out.F; ++f) {
      if (!std::isfinite(out.w[f]) || out.w[f] < 0.0) {
        throw std::invalid_argument("phainein::field: face_w must be finite and non-negative at face " +
                                    std::to_string(f));
      }
    }
  } else {
    throw std::invalid_argument("phainein::field: face_w size must be 0 or equal to face count");
  }

  return out;
}

// Applies the block-diagonal SO(2) rotation R(angle) on pairs (2p, 2p+1) for K >= 2
// (leaving any unpaired trailing odd component unrotated), or scalar multiplication by
// cos(angle) for K = 1 (which is exact Z2 sign for angle in {0, pi}).
inline std::vector<double> rotate_vector(const std::vector<double>& v, double angle) {
  const std::size_t K = v.size();
  std::vector<double> out(K, 0.0);
  const double c = std::cos(angle);
  if (K == 1) {
    out[0] = c * v[0];
    return out;
  }
  const double s = std::sin(angle);
  const std::size_t pairs = K / 2;
  for (std::size_t p = 0; p < pairs; ++p) {
    const std::size_t i0 = 2 * p;
    const std::size_t i1 = 2 * p + 1;
    out[i0] = c * v[i0] - s * v[i1];
    out[i1] = s * v[i0] + c * v[i1];
  }
  if (K % 2 == 1) {
    out[K - 1] = v[K - 1];
  }
  return out;
}

// Computes ||D_e phi||_2^2 for edge e = (a -> b).
// For K >= 2: ||R(theta_e) phi_b - phi_a||_2^2.
// For K = 1: phi_a^2 + phi_b^2 - 2 cos(theta_e) phi_a phi_b (symmetric, >= 0, exact Z2 gauge
// invariant, identical to (cos(theta_e) phi_b - phi_a)^2 whenever cos(theta_e) in {-1, +1}).
inline double edge_covariant_norm_sq(
    const std::vector<double>& phi_a,
    const std::vector<double>& phi_b,
    double theta_e) {
  const std::size_t K = phi_a.size();
  const double c = std::cos(theta_e);
  if (K == 1) {
    const double a = phi_a[0];
    const double b = phi_b[0];
    return std::max(0.0, a * a + b * b - 2.0 * c * a * b);
  }
  const double s = std::sin(theta_e);
  double sum_sq = 0.0;
  const std::size_t pairs = K / 2;
  for (std::size_t p = 0; p < pairs; ++p) {
    const std::size_t i0 = 2 * p;
    const std::size_t i1 = 2 * p + 1;
    const double rb0 = c * phi_b[i0] - s * phi_b[i1];
    const double rb1 = s * phi_b[i0] + c * phi_b[i1];
    const double d0 = rb0 - phi_a[i0];
    const double d1 = rb1 - phi_a[i1];
    sum_sq += d0 * d0 + d1 * d1;
  }
  if (K % 2 == 1) {
    const double dt = phi_b[K - 1] - phi_a[K - 1];
    sum_sq += dt * dt;
  }
  return sum_sq;
}

// Gauge-invariant Noether U(1) relational-wealth current along edge e = (a -> b):
//   K >= 2: J_e * <phi_a, J R(theta_e) phi_b> = -d(F_kin)/d(theta_e)
//   K == 1: J_e * (phi_b[0] - phi_a[0])
inline double edge_relational_flux(
    const std::vector<double>& phi_a,
    const std::vector<double>& phi_b,
    double theta_e,
    double J_e) {
  const std::size_t K = phi_a.size();
  if (K == 1) {
    return J_e * (phi_b[0] - phi_a[0]);
  }
  const double c = std::cos(theta_e);
  const double s = std::sin(theta_e);
  double acc = 0.0;
  const std::size_t pairs = K / 2;
  for (std::size_t p = 0; p < pairs; ++p) {
    const std::size_t i0 = 2 * p;
    const std::size_t i1 = 2 * p + 1;
    const double u0 = c * phi_b[i0] - s * phi_b[i1];
    const double u1 = s * phi_b[i0] + c * phi_b[i1];
    // J * (u0, u1) = (-u1, u0)
    acc += phi_a[i0] * (-u1) + phi_a[i1] * u0;
  }
  return J_e * acc;
}

struct CoreEnergyTerms {
  double kinetic = 0.0;
  double potential = 0.0;
  double gauge = 0.0;
  double total = 0.0;
};

inline CoreEnergyTerms evaluate_core_energies(
    const ir::ManifestComplex& complex,
    const FieldState& state,
    const ResolvedFieldParams& rp,
    bool include_external_field,
    std::vector<double>* edge_tensions = nullptr,
    std::vector<double>* holonomies = nullptr) {
  CoreEnergyTerms e_out;

  if (edge_tensions) edge_tensions->assign(rp.E, 0.0);
  for (std::size_t e = 0; e < rp.E; ++e) {
    const std::size_t a = complex.edges[e].tail;
    const std::size_t b = complex.edges[e].head;
    const double norm_sq = edge_covariant_norm_sq(state.phi[a], state.phi[b], state.theta[e]);
    if (edge_tensions) (*edge_tensions)[e] = norm_sq;
    e_out.kinetic += 0.5 * rp.J[e] * norm_sq;
  }

  for (std::size_t v = 0; v < rp.V; ++v) {
    double n2 = 0.0;
    double h_dot = 0.0;
    for (std::size_t k = 0; k < rp.K; ++k) {
      const double x = state.phi[v][k];
      n2 += x * x;
      if (include_external_field) h_dot += rp.h[v][k] * x;
    }
    e_out.potential += -0.5 * rp.r[v] * n2 + 0.25 * rp.u[v] * n2 * n2 - h_dot;
  }

  if (holonomies) holonomies->assign(rp.F, 0.0);
  for (std::size_t f = 0; f < rp.F; ++f) {
    double th_f = 0.0;
    for (const auto& step : complex.faces[f].boundary) {
      th_f += static_cast<double>(step.sign) * state.theta[step.edge];
    }
    if (holonomies) (*holonomies)[f] = th_f;
    e_out.gauge += rp.beta * rp.w[f] * (1.0 - std::cos(th_f));
  }

  e_out.total = e_out.kinetic + e_out.potential + e_out.gauge;
  return e_out;
}

inline double compute_order_parameter(const FieldState& state, std::size_t K) {
  if (state.phi.empty()) return 0.0;
  std::vector<double> mean(K, 0.0);
  for (const auto& v : state.phi) {
    for (std::size_t k = 0; k < K; ++k) mean[k] += v[k];
  }
  const double inv_v = 1.0 / static_cast<double>(state.phi.size());
  double n2 = 0.0;
  for (std::size_t k = 0; k < K; ++k) {
    const double mk = mean[k] * inv_v;
    n2 += mk * mk;
  }
  return std::sqrt(n2);
}

inline double compute_rms_amplitude(const FieldState& state, std::size_t K) {
  if (state.phi.empty()) return 0.0;
  double sum_n2 = 0.0;
  for (const auto& v : state.phi) {
    for (std::size_t k = 0; k < K; ++k) sum_n2 += v[k] * v[k];
  }
  return std::sqrt(sum_n2 / static_cast<double>(state.phi.size()));
}

inline FieldGradients compute_gradients_resolved(
    const ir::ManifestComplex& complex,
    const FieldState& state,
    const ResolvedFieldParams& rp) {
  FieldGradients g;
  g.grad_phi.assign(rp.V, std::vector<double>(rp.K, 0.0));
  g.grad_theta.assign(rp.E, 0.0);

  // 1. Local Ginzburg–Landau potential gradient: (-r_v + u_v ||phi_v||^2) phi_v - h_v.
  for (std::size_t v = 0; v < rp.V; ++v) {
    double n2 = 0.0;
    for (std::size_t k = 0; k < rp.K; ++k) n2 += state.phi[v][k] * state.phi[v][k];
    const double coeff = -rp.r[v] + rp.u[v] * n2;
    for (std::size_t k = 0; k < rp.K; ++k) {
      g.grad_phi[v][k] = coeff * state.phi[v][k] - rp.h[v][k];
    }
  }

  // 2. Kinetic covariant edge coupling gradients wrt phi_tail, phi_head, and theta_e.
  for (std::size_t e = 0; e < rp.E; ++e) {
    const std::size_t a = complex.edges[e].tail;
    const std::size_t b = complex.edges[e].head;
    const double J_e = rp.J[e];
    if (J_e == 0.0) continue;

    const double c = std::cos(state.theta[e]);
    const double s = std::sin(state.theta[e]);

    if (rp.K == 1) {
      const double pa = state.phi[a][0];
      const double pb = state.phi[b][0];
      g.grad_phi[a][0] += J_e * (pa - c * pb);
      g.grad_phi[b][0] += J_e * (pb - c * pa);
      g.grad_theta[e] += J_e * s * pa * pb;
    } else {
      const std::size_t pairs = rp.K / 2;
      double d_theta_acc = 0.0;
      for (std::size_t p = 0; p < pairs; ++p) {
        const std::size_t i0 = 2 * p;
        const std::size_t i1 = 2 * p + 1;
        const double ax = state.phi[a][i0];
        const double ay = state.phi[a][i1];
        const double bx = state.phi[b][i0];
        const double by = state.phi[b][i1];

        // R(theta_e) * phi_b
        const double rbx = c * bx - s * by;
        const double rby = s * bx + c * by;

        // R(-theta_e) * phi_a
        const double rax = c * ax + s * ay;
        const double ray = -s * ax + c * ay;

        g.grad_phi[a][i0] += J_e * (ax - rbx);
        g.grad_phi[a][i1] += J_e * (ay - rby);
        g.grad_phi[b][i0] += J_e * (bx - rax);
        g.grad_phi[b][i1] += J_e * (by - ray);

        // d/d(theta_e) (J_e/2 ||R(theta_e) phi_b - phi_a||^2) = -J_e <phi_a, J R(theta_e) phi_b>
        d_theta_acc += ax * rby - ay * rbx;
      }
      if (rp.K % 2 == 1) {
        const std::size_t last = rp.K - 1;
        const double diff = state.phi[a][last] - state.phi[b][last];
        g.grad_phi[a][last] += J_e * diff;
        g.grad_phi[b][last] -= J_e * diff;
      }
      g.grad_theta[e] += J_e * d_theta_acc;
    }
  }

  // 3. Wilson plaquette gauge gradient: d/d(theta_e) beta * w_f * (1 - cos(theta_f)).
  if (rp.beta > 0.0) {
    for (std::size_t f = 0; f < rp.F; ++f) {
      if (rp.w[f] == 0.0) continue;
      double th_f = 0.0;
      for (const auto& step : complex.faces[f].boundary) {
        th_f += static_cast<double>(step.sign) * state.theta[step.edge];
      }
      const double coeff = rp.beta * rp.w[f] * std::sin(th_f);
      for (const auto& step : complex.faces[f].boundary) {
        g.grad_theta[step.edge] += coeff * static_cast<double>(step.sign);
      }
    }
  }

  return g;
}

// Estimates effective spatial correlation length from graph-distance covariance decay of phi_v
// across connected pairs using Cauchy-Schwarz normalized distance correlations g(d) in [-1, 1]
// and exact log-linear decay fit ln g(d) ~= -d / xi over the maximal positive prefix d = 1..d_+.
inline double estimate_correlation_length(
    const ir::ManifestComplex& complex,
    const FieldState& state,
    std::size_t K) {
  const std::size_t V = complex.occasions.size();
  if (V < 2 || complex.edges.empty()) return 0.0;

  // Build undirected adjacency list.
  std::vector<std::vector<std::size_t>> adj(V);
  for (const auto& e : complex.edges) {
    if (e.tail != e.head) {
      adj[e.tail].push_back(e.head);
      adj[e.head].push_back(e.tail);
    }
  }

  // Compute mean field and vertex fluctuations delta_phi_v = phi_v - mean_phi.
  std::vector<double> mean(K, 0.0);
  for (std::size_t v = 0; v < V; ++v) {
    for (std::size_t k = 0; k < K; ++k) mean[k] += state.phi[v][k];
  }
  const double inv_v = 1.0 / static_cast<double>(V);
  double mean_norm_sq = 0.0;
  for (std::size_t k = 0; k < K; ++k) {
    mean[k] *= inv_v;
    mean_norm_sq += mean[k] * mean[k];
  }

  std::vector<std::vector<double>> delta(V, std::vector<double>(K, 0.0));
  std::vector<double> delta_n2(V, 0.0);
  double total_var = 0.0;
  for (std::size_t v = 0; v < V; ++v) {
    double n2 = 0.0;
    for (std::size_t k = 0; k < K; ++k) {
      const double dv = state.phi[v][k] - mean[k];
      delta[v][k] = dv;
      n2 += dv * dv;
    }
    delta_n2[v] = n2;
    total_var += n2;
  }

  // All-pairs shortest-path distances via BFS from each vertex.
  constexpr std::size_t inf_dist = std::numeric_limits<std::size_t>::max();
  std::vector<double> sum_dot;
  std::vector<double> sum_nu;
  std::vector<double> sum_nv;
  std::vector<std::size_t> pair_counts;
  std::size_t max_dist = 0;

  std::vector<std::size_t> dist(V);
  std::queue<std::size_t> q;
  for (std::size_t u = 0; u < V; ++u) {
    dist.assign(V, inf_dist);
    dist[u] = 0;
    q.push(u);
    while (!q.empty()) {
      const std::size_t cur = q.front();
      q.pop();
      const std::size_t next_d = dist[cur] + 1;
      for (std::size_t nb : adj[cur]) {
        if (dist[nb] == inf_dist) {
          dist[nb] = next_d;
          q.push(nb);
        }
      }
    }
    for (std::size_t v = u + 1; v < V; ++v) {
      if (dist[v] == inf_dist || dist[v] == 0) continue;
      const std::size_t d = dist[v];
      if (d > max_dist) max_dist = d;
      if (d >= sum_dot.size()) {
        sum_dot.resize(d + 1, 0.0);
        sum_nu.resize(d + 1, 0.0);
        sum_nv.resize(d + 1, 0.0);
        pair_counts.resize(d + 1, 0);
      }
      double dot_uv = 0.0;
      for (std::size_t k = 0; k < K; ++k) dot_uv += delta[u][k] * delta[v][k];
      sum_dot[d] += dot_uv;
      sum_nu[d] += delta_n2[u];
      sum_nv[d] += delta_n2[v];
      pair_counts[d] += 1;
    }
  }

  if (max_dist == 0) return 0.0;

  // Perfectly uniform nonzero field: system-spanning correlation across connected diameter.
  if (total_var <= 1e-12 * static_cast<double>(V)) {
    return mean_norm_sq > 1e-12 ? static_cast<double>(max_dist) : 0.0;
  }

  // Fit ln g(d) ~= -d / xi over maximal positive prefix d = 1..d_+.
  double num_d2 = 0.0;
  double den_neg_d_lng = 0.0;
  std::size_t positive_steps = 0;
  for (std::size_t d = 1; d <= max_dist; ++d) {
    if (pair_counts[d] == 0) break;
    const double denom = std::sqrt(sum_nu[d] * sum_nv[d]);
    if (denom <= 1e-15) break;
    const double g = std::clamp(sum_dot[d] / denom, -1.0, 1.0);
    if (g <= 1e-12) break;
    positive_steps++;
    const double dd = static_cast<double>(d);
    num_d2 += dd * dd;
    den_neg_d_lng += -dd * std::log(g);
  }

  if (positive_steps == 0) return 0.0;
  if (den_neg_d_lng <= 1e-12) return static_cast<double>(max_dist);
  return num_d2 / den_neg_d_lng;
}

}  // namespace detail

// Convenience constructor initializing a FieldState from a ManifestComplex:
// copies edges[e].transport_phase into theta[e] and fills every vertex phi_v with initial_phi.
inline FieldState make_field_state(
    const ir::ManifestComplex& complex,
    const std::vector<double>& initial_phi) {
  std::string reason;
  if (!complex.validate(&reason)) {
    throw std::invalid_argument("phainein::field::make_field_state: invalid ManifestComplex: " + reason);
  }
  if (initial_phi.empty()) {
    throw std::invalid_argument("phainein::field::make_field_state: initial_phi must have dimension >= 1");
  }
  for (double x : initial_phi) {
    if (!std::isfinite(x)) {
      throw std::invalid_argument("phainein::field::make_field_state: non-finite entry in initial_phi");
    }
  }
  FieldState st;
  st.phi.assign(complex.occasions.size(), initial_phi);
  st.theta.resize(complex.edges.size());
  for (std::size_t e = 0; e < complex.edges.size(); ++e) {
    st.theta[e] = complex.edges[e].transport_phase;
  }
  return st;
}

// Applies an exact local vertex gauge transformation:
//   phi_v' = R(alpha_v) phi_v,
//   theta_e' = theta_e + alpha_{tail(e)} - alpha_{head(e)}.
// For K >= 2, alpha_v may be any finite real angles (local SO(2) ~= U(1)).
// For K == 1, exact Z2 gauge symmetry holds for alpha_v in {0, pi} (mod 2*pi).
inline FieldState apply_gauge_transform(
    const ir::ManifestComplex& complex,
    const FieldState& state,
    std::span<const double> alpha) {
  std::string reason;
  if (!complex.validate(&reason)) {
    throw std::invalid_argument("phainein::field::apply_gauge_transform: invalid ManifestComplex: " + reason);
  }
  const std::size_t V = complex.occasions.size();
  const std::size_t E = complex.edges.size();
  if (state.phi.size() != V || state.theta.size() != E) {
    throw std::invalid_argument("phainein::field::apply_gauge_transform: state dimensions do not match complex");
  }
  if (alpha.size() != V) {
    throw std::invalid_argument("phainein::field::apply_gauge_transform: alpha length must equal vertex count");
  }
  for (std::size_t v = 0; v < V; ++v) {
    if (!std::isfinite(alpha[v])) {
      throw std::invalid_argument("phainein::field::apply_gauge_transform: non-finite gauge angle alpha");
    }
    if (state.phi[v].empty()) {
      throw std::invalid_argument("phainein::field::apply_gauge_transform: vertex field vector is empty");
    }
    for (double x : state.phi[v]) {
      if (!std::isfinite(x)) {
        throw std::invalid_argument("phainein::field::apply_gauge_transform: non-finite matter field");
      }
    }
  }
  for (std::size_t e = 0; e < E; ++e) {
    if (!std::isfinite(state.theta[e])) {
      throw std::invalid_argument("phainein::field::apply_gauge_transform: non-finite edge gauge angle");
    }
  }

  FieldState out;
  out.phi.resize(V);
  for (std::size_t v = 0; v < V; ++v) {
    out.phi[v] = detail::rotate_vector(state.phi[v], alpha[v]);
  }
  out.theta.resize(E);
  for (std::size_t e = 0; e < E; ++e) {
    out.theta[e] = state.theta[e] + alpha[complex.edges[e].tail] - alpha[complex.edges[e].head];
  }
  return out;
}

// Computes exact analytical gradients dF/d(phi_v) and dF/d(theta_e) of the coupled free energy.
inline FieldGradients compute_field_gradients(
    const ir::ManifestComplex& complex,
    const FieldState& state,
    const UrbanFieldParams& params = {}) {
  const auto rp = detail::resolve_and_validate(complex, state, params);
  return detail::compute_gradients_resolved(complex, state, rp);
}

// Evaluates the coupled Ginzburg–Landau + Wilson gauge free energy, domain walls, frustrated
// plaquettes, spatial correlation length, Hodge-decomposed Noether relational-wealth flux, and
// built-in local gauge-invariance self-verification.
inline FieldEnergyReport compute_field_energy(
    const ir::ManifestComplex& complex,
    const FieldState& state,
    const UrbanFieldParams& params = {}) {
  const auto rp = detail::resolve_and_validate(complex, state, params);

  FieldEnergyReport rep;
  rep.external_field_present = rp.has_nonzero_h;

  const auto core = detail::evaluate_core_energies(
      complex, state, rp, /*include_external_field=*/true,
      &rep.edge_covariant_tension, &rep.plaquette_holonomies);
  rep.kinetic_coupling_energy = core.kinetic;
  rep.potential_energy = core.potential;
  rep.gauge_wilson_energy = core.gauge;
  rep.total_free_energy = core.total;

  rep.mean_order_parameter = detail::compute_order_parameter(state, rp.K);
  rep.rms_field_amplitude = detail::compute_rms_amplitude(state, rp.K);

  // Domain wall detection: edges where ||D_e phi||_2^2 > mean + 1 std.
  if (rp.E > 0) {
    double sum = 0.0;
    for (double t : rep.edge_covariant_tension) sum += t;
    const double mean = sum / static_cast<double>(rp.E);
    double var_sum = 0.0;
    for (double t : rep.edge_covariant_tension) {
      const double diff = t - mean;
      var_sum += diff * diff;
    }
    const double std_dev = std::sqrt(var_sum / static_cast<double>(rp.E));
    const double threshold = mean + std_dev;
    if (std_dev > 1e-12) {
      for (std::size_t e = 0; e < rp.E; ++e) {
        if (rep.edge_covariant_tension[e] > threshold + 1e-12) {
          rep.domain_wall_edges.push_back(e);
        }
      }
    }
    rep.domain_wall_fraction =
        static_cast<double>(rep.domain_wall_edges.size()) / static_cast<double>(rp.E);
  }

  // Frustrated plaquettes: 2-cells where 1 - cos(theta_f) > 0.25.
  for (std::size_t f = 0; f < rp.F; ++f) {
    if (1.0 - std::cos(rep.plaquette_holonomies[f]) > 0.25) {
      rep.frustrated_plaquettes.push_back(f);
    }
  }

  // Spatial correlation length from graph-distance covariance decay.
  rep.cultural_correlation_length = detail::estimate_correlation_length(complex, state, rp.K);

  // Gauge-invariant Noether U(1) relational-wealth flux cochain & exact Hodge decomposition.
  rep.relational_flux_cochain.resize(rp.E, 0.0);
  for (std::size_t e = 0; e < rp.E; ++e) {
    const std::size_t a = complex.edges[e].tail;
    const std::size_t b = complex.edges[e].head;
    rep.relational_flux_cochain[e] =
        detail::edge_relational_flux(state.phi[a], state.phi[b], state.theta[e], rp.J[e]);
  }
  if (rp.E > 0) {
    const phainein::rep::SpectralHodgeRep hodge_rep;
    const auto hodge = hodge_rep.evaluate(complex, std::span<const double>(rep.relational_flux_cochain));
    rep.flux_total_squared_norm = hodge.total_energy;
    rep.flux_gradient_share = hodge.gradient_fraction;
    rep.flux_curl_share = hodge.curl_fraction;
    rep.flux_harmonic_share = hodge.harmonic_fraction;
    rep.flux_orthogonality_error = hodge.orthogonality_error;
  }

  // Built-in local gauge-invariance self-check using deterministic non-constant vertex rotations.
  if (rp.V > 0) {
    calx::random::Stream rng(
        params.gauge_check_seed, 0x47415547u,
        static_cast<std::uint32_t>(rp.V), static_cast<std::uint32_t>(rp.K));
    std::vector<double> alpha(rp.V, 0.0);
    if (rp.K == 1) {
      bool any_pi = false;
      bool any_zero = false;
      for (std::size_t v = 0; v < rp.V; ++v) {
        const bool flip = rng.bernoulli(0.5);
        alpha[v] = flip ? std::numbers::pi : 0.0;
        if (flip) any_pi = true;
        else any_zero = true;
      }
      if (!any_pi) alpha[0] = std::numbers::pi;
      if (rp.V >= 2 && !any_zero) alpha[rp.V - 1] = 0.0;
    } else {
      double min_a = std::numbers::pi;
      double max_a = -std::numbers::pi;
      for (std::size_t v = 0; v < rp.V; ++v) {
        alpha[v] = rng.uniform(-std::numbers::pi, std::numbers::pi);
        min_a = std::min(min_a, alpha[v]);
        max_a = std::max(max_a, alpha[v]);
      }
      if (rp.V >= 2 && (max_a - min_a) < 0.1) {
        alpha[0] += 1.23456789;
      }
    }

    const FieldState transformed = apply_gauge_transform(complex, state, alpha);
    const bool include_h = !rp.has_nonzero_h;
    const auto base_sym = include_h
                              ? core
                              : detail::evaluate_core_energies(complex, state, rp, /*include_external_field=*/false);
    const auto trans_sym = detail::evaluate_core_energies(complex, transformed, rp, include_h);
    rep.gauge_invariance_error = std::fabs(trans_sym.total - base_sym.total);

    if (rp.K >= 2) {
      double max_flux_err = 0.0;
      for (std::size_t e = 0; e < rp.E; ++e) {
        const std::size_t a = complex.edges[e].tail;
        const std::size_t b = complex.edges[e].head;
        const double j_trans =
            detail::edge_relational_flux(transformed.phi[a], transformed.phi[b], transformed.theta[e], rp.J[e]);
        max_flux_err = std::max(max_flux_err, std::fabs(j_trans - rep.relational_flux_cochain[e]));
      }
      rep.flux_gauge_invariance_error = max_flux_err;
    }
  }

  return rep;
}

// Evolves the coupled scalar-gauge urban field under overdamped Langevin dynamics (T > 0) or
// exact gradient flow (T = 0), strictly clamping all edge indices listed in config.frozen_edges.
inline FieldEvolutionReport evolve_urban_field(
    const ir::ManifestComplex& complex,
    const FieldState& initial_state,
    const UrbanFieldParams& params = {},
    const FieldEvolutionConfig& config = {}) {
  const auto rp = detail::resolve_and_validate(complex, initial_state, params);

  if (!std::isfinite(config.dt) || config.dt <= 0.0) {
    throw std::invalid_argument("phainein::field::evolve_urban_field: dt must be finite and strictly positive");
  }
  if (!std::isfinite(config.temperature) || config.temperature < 0.0) {
    throw std::invalid_argument("phainein::field::evolve_urban_field: temperature must be finite and non-negative");
  }
  if (!std::isfinite(config.matter_mobility) || config.matter_mobility <= 0.0) {
    throw std::invalid_argument("phainein::field::evolve_urban_field: matter_mobility must be finite and positive");
  }
  if (!std::isfinite(config.gauge_mobility) || config.gauge_mobility < 0.0) {
    throw std::invalid_argument("phainein::field::evolve_urban_field: gauge_mobility must be finite and non-negative");
  }
  if (!std::isfinite(config.burn_in_fraction) || config.burn_in_fraction < 0.0 || config.burn_in_fraction >= 1.0) {
    throw std::invalid_argument("phainein::field::evolve_urban_field: burn_in_fraction must lie in [0, 1)");
  }

  std::vector<bool> is_frozen(rp.E, false);
  for (std::size_t edge_idx : config.frozen_edges) {
    if (edge_idx >= rp.E) {
      throw std::invalid_argument("phainein::field::evolve_urban_field: frozen_edges index out of range");
    }
    is_frozen[edge_idx] = true;
  }

  FieldEvolutionReport out;
  out.initial_state = initial_state;

  FieldState cur = initial_state;
  double cur_energy = detail::evaluate_core_energies(complex, cur, rp, /*include_external_field=*/true).total;
  out.initial_energy = cur_energy;

  out.energy_trajectory.reserve(config.steps + 1);
  out.order_parameter_trajectory.reserve(config.steps + 1);
  out.energy_trajectory.push_back(cur_energy);
  out.order_parameter_trajectory.push_back(detail::compute_order_parameter(cur, rp.K));

  const bool zero_temp = (config.temperature == 0.0);
  const double sigma_phi = std::sqrt(2.0 * config.matter_mobility * config.temperature * config.dt);
  const double sigma_theta = std::sqrt(2.0 * config.gauge_mobility * config.temperature * config.dt);
  calx::random::Stream rng(config.seed, 0x4C414E47u, static_cast<std::uint32_t>(rp.V), static_cast<std::uint32_t>(rp.E));

  out.energy_monotone_nonincreasing = true;

  for (std::size_t s = 0; s < config.steps; ++s) {
    const auto grad = detail::compute_gradients_resolved(complex, cur, rp);

    if (zero_temp && config.adaptive_backtracking_at_zero_t) {
      double step_dt = config.dt;
      FieldState candidate = cur;
      double cand_energy = cur_energy;
      bool accepted = false;

      for (int attempt = 0; attempt < 16; ++attempt) {
        bool all_finite = true;
        for (std::size_t v = 0; v < rp.V && all_finite; ++v) {
          for (std::size_t k = 0; k < rp.K; ++k) {
            const double val = cur.phi[v][k] - config.matter_mobility * step_dt * grad.grad_phi[v][k];
            if (!std::isfinite(val)) {
              all_finite = false;
              break;
            }
            candidate.phi[v][k] = val;
          }
        }
        if (all_finite && config.evolve_gauge && config.gauge_mobility > 0.0) {
          for (std::size_t e = 0; e < rp.E; ++e) {
            if (is_frozen[e]) continue;
            const double val = cur.theta[e] - config.gauge_mobility * step_dt * grad.grad_theta[e];
            if (!std::isfinite(val)) {
              all_finite = false;
              break;
            }
            candidate.theta[e] = val;
          }
        }
        if (all_finite) {
          cand_energy = detail::evaluate_core_energies(complex, candidate, rp, /*include_external_field=*/true).total;
          if (std::isfinite(cand_energy) && cand_energy <= cur_energy + 1e-13) {
            accepted = true;
            break;
          }
        }
        step_dt *= 0.5;
      }

      if (accepted) {
        cur = std::move(candidate);
        cur_energy = cand_energy;
      }
      // If no smaller step reduced energy further, we are numerically at a stationary point.
    } else {
      for (std::size_t v = 0; v < rp.V; ++v) {
        for (std::size_t k = 0; k < rp.K; ++k) {
          const double noise = zero_temp ? 0.0 : sigma_phi * rng.normal();
          const double val = cur.phi[v][k] - config.matter_mobility * config.dt * grad.grad_phi[v][k] + noise;
          if (!std::isfinite(val)) {
            throw std::runtime_error("phainein::field::evolve_urban_field: numerical divergence (non-finite phi); reduce dt");
          }
          cur.phi[v][k] = val;
        }
      }
      if (config.evolve_gauge && config.gauge_mobility > 0.0) {
        for (std::size_t e = 0; e < rp.E; ++e) {
          if (is_frozen[e]) continue;
          const double noise = zero_temp ? 0.0 : sigma_theta * rng.normal();
          const double val = cur.theta[e] - config.gauge_mobility * config.dt * grad.grad_theta[e] + noise;
          if (!std::isfinite(val)) {
            throw std::runtime_error("phainein::field::evolve_urban_field: numerical divergence (non-finite theta); reduce dt");
          }
          cur.theta[e] = val;
        }
      }
      const double next_energy =
          detail::evaluate_core_energies(complex, cur, rp, /*include_external_field=*/true).total;
      if (!std::isfinite(next_energy)) {
        throw std::runtime_error("phainein::field::evolve_urban_field: numerical divergence (non-finite energy); reduce dt");
      }
      if (next_energy > cur_energy + 1e-12) {
        out.energy_monotone_nonincreasing = false;
      }
      cur_energy = next_energy;
    }

    if (cur_energy > out.energy_trajectory.back() + 1e-12) {
      out.energy_monotone_nonincreasing = false;
    }
    out.energy_trajectory.push_back(cur_energy);
    out.order_parameter_trajectory.push_back(detail::compute_order_parameter(cur, rp.K));
  }

  // Post-burn-in order-parameter susceptibility: chi = |V| * Var(M).
  const std::size_t total_pts = out.order_parameter_trajectory.size();
  const std::size_t burn_idx = std::min(
      total_pts - 1,
      static_cast<std::size_t>(std::floor(config.burn_in_fraction * static_cast<double>(total_pts))));
  const std::size_t post_count = total_pts - burn_idx;
  if (rp.V > 0 && post_count > 1) {
    double m_sum = 0.0;
    for (std::size_t i = burn_idx; i < total_pts; ++i) {
      m_sum += out.order_parameter_trajectory[i];
    }
    const double m_mean = m_sum / static_cast<double>(post_count);
    double m_var_sum = 0.0;
    for (std::size_t i = burn_idx; i < total_pts; ++i) {
      const double diff = out.order_parameter_trajectory[i] - m_mean;
      m_var_sum += diff * diff;
    }
    const double m_var = m_var_sum / static_cast<double>(post_count);
    out.susceptibility = static_cast<double>(rp.V) * m_var;
  }

  out.final_state = std::move(cur);
  out.final_energy = cur_energy;
  out.final_report = compute_field_energy(complex, out.final_state, params);
  return out;
}

// ============================================================================
// Part B — Plural Attractor-Metric Humanist Policy Evaluator
// ============================================================================

// Exact ordinal standing order: Clear (2) > Arguable (1) > Unknown (0) > Untenable (-1).
inline constexpr int standing_rank(ir::Standing s) noexcept {
  switch (s) {
    case ir::Standing::Clear: return 2;
    case ir::Standing::Arguable: return 1;
    case ir::Standing::Unknown: return 0;
    case ir::Standing::Untenable: return -1;
  }
  return 0;
}

struct ValueAttractorSpec {
  std::string id;
  std::string label;
  double mass = 0.0;
  double barrier_depth = 0.0;
  std::vector<double> representative_profile;
};

struct PolicyOptionProfile {
  std::string id;
  std::string label;
  std::vector<double> fit_outcomes;
  std::vector<ir::Standing> attractor_standings;
  double reading_robustness = 1.0;
  bool targets_population_value_shift = false;
};

struct AttractorMetricConfig {
  ir::Standing coverage_threshold = ir::Standing::Arguable;
  double minority_persistence_floor = 0.5;
};

struct OptionEvaluation {
  std::string id;
  bool admitted = true;
  std::string refusal_reason;
  bool pareto_undominated = false;
  bool is_bridging = false;
  double threshold_coverage = 0.0;
  double reading_robustness = 0.0;
  std::vector<std::string> untenable_persistent_minorities;
  std::string value_kind_signature;
  std::vector<int> leximin_vector;
};

struct AttractorPolicyReport {
  std::vector<OptionEvaluation> options;
  std::vector<std::string> refused_manipulation_ids;
  std::vector<std::string> pareto_undominated_ids;
  std::vector<std::string> leximin_bridging_ranking;
  std::map<std::string, std::vector<std::string>> quality_diversity_archive;
};

// Evaluates candidate policy options across plural value attractors without scalar collapse:
//   1. Section 3.6 anti-manipulation guard refuses any option targeting population value shift.
//   2. Product-order Pareto maximal set over per-attractor standings (never summed or weighted).
//   3. Leximin bridging ranking over options standing >= Arguable under every attractor.
//   4. Threshold coverage always paired with explicit naming of untenable persistent minorities.
//   5. Quality-Diversity archive grouped by exact Clear-attractor value-kind signature.
inline AttractorPolicyReport evaluate_attractor_metrics(
    const std::vector<ValueAttractorSpec>& attractors,
    const std::vector<PolicyOptionProfile>& options,
    const AttractorMetricConfig& config = {}) {
  if (attractors.empty()) {
    throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: attractors list must be non-empty");
  }
  if (!std::isfinite(config.minority_persistence_floor) || config.minority_persistence_floor < 0.0) {
    throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: minority_persistence_floor must be finite and non-negative");
  }

  const std::size_t m = attractors.size();
  std::set<std::string> seen_attractor_ids;
  double total_mass = 0.0;
  for (std::size_t k = 0; k < m; ++k) {
    const auto& a = attractors[k];
    if (a.id.empty()) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: attractor id must be non-empty");
    }
    if (!seen_attractor_ids.insert(a.id).second) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: duplicate attractor id '" + a.id + "'");
    }
    if (!std::isfinite(a.mass) || a.mass < 0.0) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: attractor mass must be finite and non-negative");
    }
    if (!std::isfinite(a.barrier_depth) || a.barrier_depth < 0.0) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: attractor barrier_depth must be finite and non-negative");
    }
    for (double x : a.representative_profile) {
      if (!std::isfinite(x)) {
        throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: non-finite entry in representative_profile");
      }
    }
    total_mass += a.mass;
  }
  if (total_mass <= 0.0) {
    throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: total attractor mass must be strictly positive");
  }

  AttractorPolicyReport report;
  report.options.resize(options.size());

  std::set<std::string> seen_option_ids;
  std::vector<std::size_t> admitted_indices;
  std::vector<std::vector<int>> standing_vectors(options.size());

  const int cov_rank = standing_rank(config.coverage_threshold);
  const int arguable_rank = standing_rank(ir::Standing::Arguable);

  for (std::size_t i = 0; i < options.size(); ++i) {
    const auto& opt = options[i];
    if (opt.id.empty()) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: option id must be non-empty");
    }
    if (!seen_option_ids.insert(opt.id).second) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: duplicate option id '" + opt.id + "'");
    }
    if (!std::isfinite(opt.reading_robustness) || opt.reading_robustness < 0.0 || opt.reading_robustness > 1.0) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: reading_robustness must lie in [0, 1]");
    }
    for (double y : opt.fit_outcomes) {
      if (!std::isfinite(y)) {
        throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: non-finite entry in fit_outcomes");
      }
    }

    OptionEvaluation& ev = report.options[i];
    ev.id = opt.id;
    ev.reading_robustness = opt.reading_robustness;

    // Rule 1: Section 3.6 Anti-Manipulation Safeguard.
    if (opt.targets_population_value_shift) {
      if (!opt.attractor_standings.empty() && opt.attractor_standings.size() != m) {
        throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: attractor_standings size mismatch");
      }
      ev.admitted = false;
      ev.refusal_reason =
          "Refused under section 3.6 anti-manipulation safeguard: policy options targeting population value shift are inadmissible.";
      report.refused_manipulation_ids.push_back(opt.id);
      continue;
    }

    if (opt.attractor_standings.size() != m) {
      throw std::invalid_argument("phainein::field::evaluate_attractor_metrics: attractor_standings size must equal attractor count");
    }

    ev.admitted = true;
    admitted_indices.push_back(i);

    standing_vectors[i].resize(m);
    double covered_mass = 0.0;
    bool all_ge_arguable = true;
    std::string signature;

    for (std::size_t k = 0; k < m; ++k) {
      const ir::Standing st = opt.attractor_standings[k];
      const int rk = standing_rank(st);
      standing_vectors[i][k] = rk;

      if (rk >= cov_rank) {
        covered_mass += attractors[k].mass;
      }
      if (rk < arguable_rank) {
        all_ge_arguable = false;
      }
      if (st == ir::Standing::Untenable && attractors[k].barrier_depth >= config.minority_persistence_floor) {
        ev.untenable_persistent_minorities.push_back(attractors[k].id);
      }
      if (st == ir::Standing::Clear) {
        if (!signature.empty()) signature += '+';
        signature += attractors[k].id;
      }
    }

    ev.threshold_coverage = covered_mass / total_mass;
    ev.is_bridging = all_ge_arguable;
    ev.value_kind_signature = signature.empty() ? "none" : signature;

    ev.leximin_vector = standing_vectors[i];
    std::sort(ev.leximin_vector.begin(), ev.leximin_vector.end());
  }

  // Rule 3: Exact product-order Pareto undominated set over admitted options.
  for (std::size_t idx_a : admitted_indices) {
    bool dominated = false;
    const auto& va = standing_vectors[idx_a];
    for (std::size_t idx_b : admitted_indices) {
      if (idx_a == idx_b) continue;
      const auto& vb = standing_vectors[idx_b];
      bool all_ge = true;
      bool any_gt = false;
      for (std::size_t k = 0; k < m; ++k) {
        if (vb[k] < va[k]) {
          all_ge = false;
          break;
        }
        if (vb[k] > va[k]) {
          any_gt = true;
        }
      }
      if (all_ge && any_gt) {
        dominated = true;
        break;
      }
    }
    if (!dominated) {
      report.options[idx_a].pareto_undominated = true;
      report.pareto_undominated_ids.push_back(report.options[idx_a].id);
    }
  }

  // Rule 4: Leximin bridging ranking (options standing >= Arguable under every attractor).
  std::vector<std::size_t> bridging_indices;
  for (std::size_t idx : admitted_indices) {
    if (report.options[idx].is_bridging) {
      bridging_indices.push_back(idx);
    }
  }
  std::sort(bridging_indices.begin(), bridging_indices.end(), [&](std::size_t ia, std::size_t ib) {
    const auto& a = report.options[ia];
    const auto& b = report.options[ib];
    if (a.leximin_vector != b.leximin_vector) {
      return a.leximin_vector > b.leximin_vector;
    }
    if (std::fabs(a.reading_robustness - b.reading_robustness) > 1e-12) {
      return a.reading_robustness > b.reading_robustness;
    }
    return a.id < b.id;
  });
  report.leximin_bridging_ranking.reserve(bridging_indices.size());
  for (std::size_t idx : bridging_indices) {
    report.leximin_bridging_ranking.push_back(report.options[idx].id);
  }

  // Rule 6: Quality-Diversity archive grouped by exact Clear-attractor value-kind signature.
  std::map<std::string, std::vector<std::size_t>> archive_indices;
  for (std::size_t idx : admitted_indices) {
    archive_indices[report.options[idx].value_kind_signature].push_back(idx);
  }
  for (auto& [sig, indices] : archive_indices) {
    std::sort(indices.begin(), indices.end(), [&](std::size_t ia, std::size_t ib) {
      const auto& a = report.options[ia];
      const auto& b = report.options[ib];
      if (a.leximin_vector != b.leximin_vector) {
        return a.leximin_vector > b.leximin_vector;
      }
      if (std::fabs(a.threshold_coverage - b.threshold_coverage) > 1e-12) {
        return a.threshold_coverage > b.threshold_coverage;
      }
      if (std::fabs(a.reading_robustness - b.reading_robustness) > 1e-12) {
        return a.reading_robustness > b.reading_robustness;
      }
      return a.id < b.id;
    });
    auto& bucket = report.quality_diversity_archive[sig];
    bucket.reserve(indices.size());
    for (std::size_t idx : indices) {
      bucket.push_back(report.options[idx].id);
    }
  }

  return report;
}

}  // namespace phainein::field
