// Cellular Sheaves, Non-Abelian Matrix Lattice Gauge Theory, and Simplicial Hodge-Dirac /
// Dual-Place Arithmetic Tensor Fields (`ploke::sheaf_gauge`, ADR 0191 / ADR 0281 / ADR 0294).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.
//
// Part A — Cellular Sheaves on Graphs & 2-Complexes (Hansen & Ghrist 2019; Robinson 2014):
//   - Heterogeneous vertex stalks R^{d_v}, edge stalks R^{d_e}, restriction maps F_{u<e}, F_{v<e}
//   - Exact coboundary delta_0, sheaf Laplacian L_F = delta_0^T W delta_0, consensus H^0 = ker L_F,
//     cohomological frustration dimension H^1, Dirichlet energy E_F(x) = ||delta_0 x||^2,
//     harmonic consensus diffusion, and Robinson consistency projection distance.
//
// Part B — Non-Abelian Matrix Lattice Gauge Theory (GL(k, R) / SO(k)):
//   - Link matrices U_e in R^{k x k}, exact vertex gauge transforms U'_e = g_v U_e g_u^{-1},
//     path-ordered Wilson holonomy W(gamma), basepoint-conjugation-invariant Wilson loop traces
//     Tr(W(gamma)) and log-determinant deficits -ln|det W(gamma)|, discrete Yang-Mills trace &
//     Frobenius plaquette actions, and Rung-4 cycle-holonomy fault localization.
//
// Part C — Simplicial Hodge-Dirac Operator & Dual-Place Mod-p Arithmetic Tensor Fields (ADR 0281):
//   - Exact cellular boundaries B1, B2 and Dirac operator D = [[0, B1, 0], [B1^T, 0, B2], [0, B2^T, 0]]
//     verifying D^2 = diag(L0, L1, L2), rank-1 vertex localization probes breaking cospectrality,
//     and dual-place integer matrix determinant auditing over R and F_p (p in {2,3,5,7,11,13}).

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <morphe/topology/cw_complex.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ploke::sheaf_gauge {

// ============================================================================
// Internal Dense Matrix Helpers (exact small/medium dense algebra)
// ============================================================================

using DenseMat = std::vector<std::vector<double>>;

namespace detail {

inline DenseMat zeros(std::size_t r, std::size_t c) {
  return DenseMat(r, std::vector<double>(c, 0.0));
}

inline DenseMat eye(std::size_t n) {
  DenseMat I = zeros(n, n);
  for (std::size_t i = 0; i < n; ++i) I[i][i] = 1.0;
  return I;
}

inline DenseMat matmul(const DenseMat& A, const DenseMat& B) {
  const std::size_t m = A.size();
  const std::size_t k = m > 0 ? A[0].size() : 0;
  const std::size_t n = (B.size() > 0) ? B[0].size() : 0;
  if (B.size() != k) throw std::invalid_argument("ploke::sheaf_gauge: matmul shape mismatch");
  DenseMat C = zeros(m, n);
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t p = 0; p < k; ++p) {
      const double aip = A[i][p];
      if (aip == 0.0) continue;
      for (std::size_t j = 0; j < n; ++j) C[i][j] += aip * B[p][j];
    }
  }
  return C;
}

inline DenseMat transpose(const DenseMat& A) {
  const std::size_t m = A.size();
  const std::size_t n = m > 0 ? A[0].size() : 0;
  DenseMat T = zeros(n, m);
  for (std::size_t i = 0; i < m; ++i)
    for (std::size_t j = 0; j < n; ++j) T[j][i] = A[i][j];
  return T;
}

inline std::vector<double> matvec(const DenseMat& A, const std::vector<double>& x) {
  const std::size_t m = A.size();
  std::vector<double> y(m, 0.0);
  for (std::size_t i = 0; i < m; ++i) {
    if (A[i].size() != x.size()) throw std::invalid_argument("ploke::sheaf_gauge: matvec size mismatch");
    double acc = 0.0;
    for (std::size_t j = 0; j < x.size(); ++j) acc += A[i][j] * x[j];
    y[i] = acc;
  }
  return y;
}

inline double trace(const DenseMat& A) {
  const std::size_t n = A.size();
  double s = 0.0;
  for (std::size_t i = 0; i < n; ++i) s += A[i][i];
  return s;
}

inline double frob_norm(const DenseMat& A) {
  double s = 0.0;
  for (const auto& row : A)
    for (double v : row) s += v * v;
  return std::sqrt(s);
}

inline double frob_diff(const DenseMat& A, const DenseMat& B) {
  double s = 0.0;
  for (std::size_t i = 0; i < A.size(); ++i)
    for (std::size_t j = 0; j < A[i].size(); ++j) {
      const double d = A[i][j] - B[i][j];
      s += d * d;
    }
  return std::sqrt(s);
}

// Gauss-Jordan determinant & inverse for square k x k matrices (partial pivoting).
inline std::pair<double, DenseMat> det_and_inv(const DenseMat& A) {
  const std::size_t n = A.size();
  if (n == 0) return {1.0, {}};
  DenseMat M(n, std::vector<double>(2 * n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n) throw std::invalid_argument("ploke::sheaf_gauge: matrix must be square");
    for (std::size_t j = 0; j < n; ++j) M[i][j] = A[i][j];
    M[i][n + i] = 1.0;
  }
  double det = 1.0;
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t piv = col;
    double best = std::fabs(M[col][col]);
    for (std::size_t r = col + 1; r < n; ++r) {
      if (std::fabs(M[r][col]) > best) {
        best = std::fabs(M[r][col]);
        piv = r;
      }
    }
    if (best < 1e-13) {
      throw std::invalid_argument("ploke::sheaf_gauge: singular gauge matrix");
    }
    if (piv != col) {
      std::swap(M[piv], M[col]);
      det = -det;
    }
    const double diag = M[col][col];
    det *= diag;
    for (std::size_t j = 0; j < 2 * n; ++j) M[col][j] /= diag;
    for (std::size_t r = 0; r < n; ++r) {
      if (r == col) continue;
      const double f = M[r][col];
      if (f == 0.0) continue;
      for (std::size_t j = 0; j < 2 * n; ++j) M[r][j] -= f * M[col][j];
    }
  }
  DenseMat inv = zeros(n, n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) inv[i][j] = M[i][n + j];
  return {det, inv};
}

inline calx::linalg::Matrix to_calx(const DenseMat& A) {
  const std::size_t n = A.size();
  calx::linalg::Matrix M(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) M(i, j) = A[i][j];
  return M;
}

}  // namespace detail

// ============================================================================
// Part A — Cellular Sheaf on a Graph / 2-Complex (Hansen & Ghrist)
// ============================================================================

struct SheafEdge {
  std::size_t tail = 0;       // u
  std::size_t head = 0;       // v
  std::size_t stalk_dim = 1;  // d_e
  double weight = 1.0;        // w_e > 0
  DenseMat restrict_tail;     // F_{u < e}: d_e x d_u
  DenseMat restrict_head;     // F_{v < e}: d_e x d_v
};

struct CellularSheaf {
  std::vector<std::size_t> vertex_dims;  // d_v for each vertex v
  std::vector<SheafEdge> edges;

  std::size_t total_vertex_dim() const {
    return std::accumulate(vertex_dims.begin(), vertex_dims.end(), std::size_t{0});
  }
  std::size_t total_edge_dim() const {
    std::size_t s = 0;
    for (const auto& e : edges) s += e.stalk_dim;
    return s;
  }

  // Exact weighted 0-coboundary matrix delta_0: (sum d_e) x (sum d_v).
  DenseMat coboundary_matrix() const {
    const std::size_t V = vertex_dims.size();
    std::vector<std::size_t> v_off(V + 1, 0);
    for (std::size_t v = 0; v < V; ++v) v_off[v + 1] = v_off[v] + vertex_dims[v];
    const std::size_t Nv = v_off[V];
    const std::size_t Ne = total_edge_dim();
    DenseMat D = detail::zeros(Ne, Nv);
    std::size_t e_off = 0;
    for (const auto& e : edges) {
      if (e.tail >= V || e.head >= V) throw std::invalid_argument("CellularSheaf: vertex out of range");
      if (!(e.weight > 0.0) || !std::isfinite(e.weight)) {
        throw std::invalid_argument("CellularSheaf: edge weight must be finite and positive");
      }
      if (e.restrict_tail.size() != e.stalk_dim || e.restrict_head.size() != e.stalk_dim) {
        throw std::invalid_argument("CellularSheaf: restriction row count != edge stalk_dim");
      }
      const double sw = std::sqrt(e.weight);
      for (std::size_t r = 0; r < e.stalk_dim; ++r) {
        if (e.restrict_tail[r].size() != vertex_dims[e.tail] ||
            e.restrict_head[r].size() != vertex_dims[e.head]) {
          throw std::invalid_argument("CellularSheaf: restriction col count != vertex stalk_dim");
        }
        for (std::size_t c = 0; c < vertex_dims[e.head]; ++c) {
          D[e_off + r][v_off[e.head] + c] += sw * e.restrict_head[r][c];
        }
        for (std::size_t c = 0; c < vertex_dims[e.tail]; ++c) {
          D[e_off + r][v_off[e.tail] + c] -= sw * e.restrict_tail[r][c];
        }
      }
      e_off += e.stalk_dim;
    }
    return D;
  }

  DenseMat laplacian() const {
    const std::size_t Nv = total_vertex_dim();
    const DenseMat D = coboundary_matrix();
    if (D.empty()) return detail::zeros(Nv, Nv);
    return detail::matmul(detail::transpose(D), D);
  }
};

struct SheafCohomologyReport {
  std::size_t total_vertex_dim = 0;
  std::size_t total_edge_dim = 0;
  std::size_t rank_coboundary = 0;
  std::size_t dim_h0 = 0;  // dim ker(L_F) = dimension of global consensus sections
  std::size_t dim_h1 = 0;  // dim coker(delta_0) = cohomological disagreement obstruction
  double spectral_gap = 0.0;
  std::vector<double> eigenvalues;
  DenseMat h0_basis;  // dim_h0 orthonormal global sections (each length total_vertex_dim)
};

inline SheafCohomologyReport analyze_sheaf(const CellularSheaf& F, double zero_tol = 1e-8) {
  SheafCohomologyReport rep;
  rep.total_vertex_dim = F.total_vertex_dim();
  rep.total_edge_dim = F.total_edge_dim();
  if (rep.total_vertex_dim == 0) return rep;

  const DenseMat L = F.laplacian();
  const auto eig = calx::linalg::symmetric_eigen(detail::to_calx(L));
  rep.eigenvalues = eig.values;

  for (std::size_t k = 0; k < eig.values.size(); ++k) {
    if (eig.values[k] <= zero_tol) {
      ++rep.dim_h0;
      std::vector<double> sec(rep.total_vertex_dim, 0.0);
      for (std::size_t i = 0; i < rep.total_vertex_dim; ++i) sec[i] = eig.vectors(i, k);
      rep.h0_basis.push_back(std::move(sec));
    } else if (rep.spectral_gap == 0.0) {
      rep.spectral_gap = eig.values[k];
    }
  }
  rep.rank_coboundary = rep.total_vertex_dim - rep.dim_h0;
  rep.dim_h1 = (rep.total_edge_dim >= rep.rank_coboundary)
                   ? (rep.total_edge_dim - rep.rank_coboundary)
                   : 0;
  return rep;
}

struct SheafDiffusionResult {
  std::vector<double> final_section;
  double initial_disagreement_energy = 0.0;
  double final_disagreement_energy = 0.0;
  double robinson_consistency_distance = 0.0;  // ||x_0 - proj_{H^0}(x_0)||_2
  bool energy_monotone_nonincreasing = true;
};

// Harmonic sheaf diffusion dx/dt = -L_F x with exact Dirichlet disagreement energy tracking
// and Robinson orthogonal consistency projection onto H^0(F).
inline SheafDiffusionResult diffuse_sheaf(const CellularSheaf& F,
                                          const std::vector<double>& x0,
                                          std::size_t steps = 200,
                                          double dt = 0.05) {
  const DenseMat D = F.coboundary_matrix();
  const DenseMat L = F.laplacian();
  if (x0.size() != F.total_vertex_dim()) {
    throw std::invalid_argument("diffuse_sheaf: x0 size != total_vertex_dim");
  }
  auto energy = [&](const std::vector<double>& x) {
    const auto r = detail::matvec(D, x);
    double s = 0.0;
    for (double v : r) s += v * v;
    return s;
  };
  SheafDiffusionResult out;
  out.initial_disagreement_energy = energy(x0);

  // Exact Robinson consistency distance to nearest global section in H^0(F).
  const auto coh = analyze_sheaf(F);
  std::vector<double> proj(x0.size(), 0.0);
  for (const auto& b : coh.h0_basis) {
    double dot = 0.0;
    for (std::size_t i = 0; i < x0.size(); ++i) dot += x0[i] * b[i];
    for (std::size_t i = 0; i < x0.size(); ++i) proj[i] += dot * b[i];
  }
  double dist_sq = 0.0;
  for (std::size_t i = 0; i < x0.size(); ++i) {
    const double d = x0[i] - proj[i];
    dist_sq += d * d;
  }
  out.robinson_consistency_distance = std::sqrt(dist_sq);

  // Automatic stable step size bound dt <= 1 / (lambda_max + 1e-9).
  const double lmax = coh.eigenvalues.empty() ? 1.0 : std::max(1.0, coh.eigenvalues.back());
  const double safe_dt = std::min(dt, 0.9 / lmax);

  std::vector<double> x = x0;
  double prev_e = out.initial_disagreement_energy;
  for (std::size_t step = 0; step < steps; ++step) {
    const auto Lx = detail::matvec(L, x);
    for (std::size_t i = 0; i < x.size(); ++i) x[i] -= safe_dt * Lx[i];
    const double cur_e = energy(x);
    if (cur_e > prev_e + 1e-11) out.energy_monotone_nonincreasing = false;
    prev_e = cur_e;
  }
  out.final_section = std::move(x);
  out.final_disagreement_energy = prev_e;
  return out;
}

// ============================================================================
// Part B — Non-Abelian Matrix Lattice Gauge Theory (GL(k, R) / SO(k))
// ============================================================================

struct GaugeEdge {
  std::size_t tail = 0;
  std::size_t head = 0;
  DenseMat U;  // k x k invertible link transport matrix
};

struct OrientedStep {
  std::size_t edge = 0;
  int sign = +1;  // +1: tail -> head (U_e); -1: head -> tail (U_e^{-1})
};

struct GaugeFace {
  std::vector<OrientedStep> boundary;
  double coupling = 1.0;
};

struct NonAbelianGaugeField {
  std::size_t vertices = 0;
  std::size_t rank = 2;  // matrix dimension k >= 1
  std::vector<GaugeEdge> edges;
  std::vector<GaugeFace> faces;

  // Path-ordered holonomy W(gamma) = U_{e_m}^{s_m} ... U_{e_1}^{s_1}.
  DenseMat holonomy(const std::vector<OrientedStep>& path) const {
    DenseMat W = detail::eye(rank);
    for (const auto& step : path) {
      if (step.edge >= edges.size()) throw std::invalid_argument("NonAbelianGaugeField: edge out of range");
      const DenseMat& U = edges[step.edge].U;
      const DenseMat factor = (step.sign >= 0) ? U : detail::det_and_inv(U).second;
      W = detail::matmul(factor, W);
    }
    return W;
  }

  // Vertex gauge transform: U'_e = g_{head(e)} U_e g_{tail(e)}^{-1}.
  NonAbelianGaugeField regauged(const std::vector<DenseMat>& g) const {
    if (g.size() != vertices) throw std::invalid_argument("NonAbelianGaugeField::regauged: wrong vertex count");
    std::vector<DenseMat> g_inv(vertices);
    for (std::size_t v = 0; v < vertices; ++v) g_inv[v] = detail::det_and_inv(g[v]).second;
    NonAbelianGaugeField out = *this;
    for (auto& e : out.edges) {
      e.U = detail::matmul(detail::matmul(g[e.head], e.U), g_inv[e.tail]);
    }
    return out;
  }
};

struct WilsonLoopInvariant {
  DenseMat holonomy;
  double trace = 0.0;                 // Tr(W(gamma)): exact GL(k)-gauge invariant!
  double determinant = 1.0;           // det(W(gamma)): exact GL(k)-gauge invariant!
  double abelian_log_deficit = 0.0;   // -ln|det W(gamma)|: collapses to economics::deficit when k=1
  double frob_curvature = 0.0;        // ||W(gamma) - I_k||_F: SO(k)-gauge invariant
};

inline WilsonLoopInvariant wilson_loop(const NonAbelianGaugeField& G,
                                       const std::vector<OrientedStep>& loop) {
  WilsonLoopInvariant inv;
  inv.holonomy = G.holonomy(loop);
  inv.trace = detail::trace(inv.holonomy);
  inv.determinant = detail::det_and_inv(inv.holonomy).first;
  inv.abelian_log_deficit = -std::log(std::fabs(inv.determinant));
  inv.frob_curvature = detail::frob_diff(inv.holonomy, detail::eye(G.rank));
  return inv;
}

struct YangMillsAudit {
  double trace_action = 0.0;      // beta * sum_f w_f (k - Tr(W_f))
  double frob_action = 0.0;       // 0.5 * beta * sum_f w_f ||W_f - I||_F^2
  std::vector<WilsonLoopInvariant> plaquettes;
  std::vector<std::size_t> frustrated_faces;
  std::vector<std::size_t> fault_suspect_edges;  // intersection of frustrated face edge sets (Rung 4)
};

inline YangMillsAudit audit_yang_mills(const NonAbelianGaugeField& G,
                                       double beta = 1.0,
                                       double flat_tol = 1e-7) {
  YangMillsAudit out;
  for (std::size_t f = 0; f < G.faces.size(); ++f) {
    const auto wl = wilson_loop(G, G.faces[f].boundary);
    const double w = G.faces[f].coupling;
    out.trace_action += beta * w * (static_cast<double>(G.rank) - wl.trace);
    out.frob_action += 0.5 * beta * w * wl.frob_curvature * wl.frob_curvature;
    if (wl.frob_curvature > flat_tol) out.frustrated_faces.push_back(f);
    out.plaquettes.push_back(wl);
  }
  // Rung 4 cycle-holonomy fault localization: intersection of edges across all frustrated faces.
  if (!out.frustrated_faces.empty()) {
    std::set<std::size_t> inter;
    for (const auto& s : G.faces[out.frustrated_faces[0]].boundary) inter.insert(s.edge);
    for (std::size_t i = 1; i < out.frustrated_faces.size(); ++i) {
      std::set<std::size_t> cur;
      for (const auto& s : G.faces[out.frustrated_faces[i]].boundary) cur.insert(s.edge);
      std::set<std::size_t> next;
      std::set_intersection(inter.begin(), inter.end(), cur.begin(), cur.end(),
                            std::inserter(next, next.begin()));
      inter = std::move(next);
    }
    out.fault_suspect_edges.assign(inter.begin(), inter.end());
  }
  return out;
}

// ============================================================================
// Part C — ADR 0281 Simplicial Hodge-Dirac Operator & Dual-Place Mod-p ATF
// ============================================================================

struct HodgeDiracReport {
  std::size_t V = 0, E = 0, F = 0;
  DenseMat dirac;           // (V+E+F) x (V+E+F) symmetric Hodge-Dirac operator D
  double squaring_error = 0.0;  // ||D^2 - diag(L0, L1, L2)||_F (must be 0)
  std::vector<double> dirac_spectrum;
  std::vector<double> l0_spectrum;
  std::vector<double> l1_spectrum;
  std::vector<double> l2_spectrum;
  std::size_t betti0 = 0, betti1 = 0, betti2 = 0;
};

inline HodgeDiracReport build_hodge_dirac(const morphe::topology::CWComplex& X,
                                          double zero_tol = 1e-8) {
  X.validate();
  HodgeDiracReport rep;
  rep.V = X.vertices;
  rep.E = X.edges.size();
  rep.F = X.faces.size();

  DenseMat B1 = detail::zeros(rep.V, rep.E);
  for (std::size_t e = 0; e < rep.E; ++e) {
    B1[X.edges[e][0]][e] -= 1.0;
    B1[X.edges[e][1]][e] += 1.0;
  }
  DenseMat B2 = detail::zeros(rep.E, rep.F);
  for (std::size_t f = 0; f < rep.F; ++f) {
    for (const auto& s : X.faces[f].boundary) {
      B2[s.edge][f] += static_cast<double>(s.sign);
    }
  }
  const DenseMat B1T = detail::transpose(B1);
  const DenseMat L0 = (rep.E > 0) ? detail::matmul(B1, B1T) : detail::zeros(rep.V, rep.V);
  const DenseMat L1_dn = (rep.V > 0 && rep.E > 0) ? detail::matmul(B1T, B1) : detail::zeros(rep.E, rep.E);
  const DenseMat B2T = (rep.F > 0) ? detail::transpose(B2) : detail::zeros(0, rep.E);
  const DenseMat L1_up = (rep.F > 0 && rep.E > 0) ? detail::matmul(B2, B2T) : detail::zeros(rep.E, rep.E);
  DenseMat L1 = detail::zeros(rep.E, rep.E);
  for (std::size_t i = 0; i < rep.E; ++i)
    for (std::size_t j = 0; j < rep.E; ++j) L1[i][j] = L1_dn[i][j] + L1_up[i][j];
  const DenseMat L2 = (rep.F > 0 && rep.E > 0) ? detail::matmul(B2T, B2) : detail::zeros(rep.F, rep.F);

  const std::size_t N = rep.V + rep.E + rep.F;
  DenseMat D = detail::zeros(N, N);
  for (std::size_t i = 0; i < rep.V; ++i)
    for (std::size_t j = 0; j < rep.E; ++j) {
      D[i][rep.V + j] = B1[i][j];
      D[rep.V + j][i] = B1[i][j];
    }
  for (std::size_t i = 0; i < rep.E; ++i)
    for (std::size_t j = 0; j < rep.F; ++j) {
      D[rep.V + i][rep.V + rep.E + j] = B2[i][j];
      D[rep.V + rep.E + j][rep.V + i] = B2[i][j];
    }

  const DenseMat D2 = detail::matmul(D, D);
  DenseMat block_diag = detail::zeros(N, N);
  for (std::size_t i = 0; i < rep.V; ++i)
    for (std::size_t j = 0; j < rep.V; ++j) block_diag[i][j] = L0[i][j];
  for (std::size_t i = 0; i < rep.E; ++i)
    for (std::size_t j = 0; j < rep.E; ++j) block_diag[rep.V + i][rep.V + j] = L1[i][j];
  for (std::size_t i = 0; i < rep.F; ++i)
    for (std::size_t j = 0; j < rep.F; ++j)
      block_diag[rep.V + rep.E + i][rep.V + rep.E + j] = L2[i][j];

  rep.dirac = D;
  rep.squaring_error = detail::frob_diff(D2, block_diag);
  if (N > 0) rep.dirac_spectrum = calx::linalg::symmetric_eigen(detail::to_calx(D)).values;
  if (rep.V > 0) rep.l0_spectrum = calx::linalg::symmetric_eigen(detail::to_calx(L0)).values;
  if (rep.E > 0) rep.l1_spectrum = calx::linalg::symmetric_eigen(detail::to_calx(L1)).values;
  if (rep.F > 0) rep.l2_spectrum = calx::linalg::symmetric_eigen(detail::to_calx(L2)).values;
  for (double ev : rep.l0_spectrum) if (ev <= zero_tol) ++rep.betti0;
  for (double ev : rep.l1_spectrum) if (ev <= zero_tol) ++rep.betti1;
  for (double ev : rep.l2_spectrum) if (ev <= zero_tol) ++rep.betti2;
  return rep;
}

// Rank-1 spectral probe L0 + alpha * e_v e_v^T breaking cospectral graph ambiguity (ADR 0281).
inline std::vector<double> rank1_vertex_probe_spectrum(const DenseMat& L0,
                                                       std::size_t vertex,
                                                       double alpha = 1.0) {
  if (vertex >= L0.size()) throw std::invalid_argument("rank1_vertex_probe_spectrum: vertex out of range");
  DenseMat P = L0;
  P[vertex][vertex] += alpha;
  return calx::linalg::symmetric_eigen(detail::to_calx(P)).values;
}

// Dual-Place Arithmetic Tensor Field audit: exact determinant over R and F_p (p in {2,3,5,7,11,13}).
struct DualPlaceATFAudit {
  double real_determinant = 0.0;
  std::array<std::int64_t, 6> primes = {2, 3, 5, 7, 11, 13};
  std::array<std::int64_t, 6> det_mod_p{};
  std::vector<std::int64_t> singular_primes;  // primes where det_R != 0 yet det(A) == 0 (mod p)
};

inline std::int64_t det_mod_prime(const std::vector<std::vector<std::int64_t>>& A, std::int64_t p) {
  const std::size_t n = A.size();
  auto norm_p = [p](std::int64_t x) {
    std::int64_t r = x % p;
    return r < 0 ? r + p : r;
  };
  auto inv_p = [&](std::int64_t a) {
    a = norm_p(a);
    for (std::int64_t x = 1; x < p; ++x)
      if ((a * x) % p == 1) return x;
    return std::int64_t{0};
  };
  std::vector<std::vector<std::int64_t>> M(n, std::vector<std::int64_t>(n, 0));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) M[i][j] = norm_p(A[i][j]);
  std::int64_t det = 1;
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t piv = col;
    while (piv < n && M[piv][col] == 0) ++piv;
    if (piv == n) return 0;
    if (piv != col) {
      std::swap(M[piv], M[col]);
      det = norm_p(-det);
    }
    det = norm_p(det * M[col][col]);
    const std::int64_t inv = inv_p(M[col][col]);
    for (std::size_t r = col + 1; r < n; ++r) {
      if (M[r][col] == 0) continue;
      const std::int64_t factor = norm_p(M[r][col] * inv);
      for (std::size_t j = col; j < n; ++j) {
        M[r][j] = norm_p(M[r][j] - factor * M[col][j]);
      }
    }
  }
  return det;
}

inline DualPlaceATFAudit audit_dual_place_atf(const std::vector<std::vector<std::int64_t>>& A) {
  const std::size_t n = A.size();
  DenseMat Ar = detail::zeros(n, n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) Ar[i][j] = static_cast<double>(A[i][j]);
  DualPlaceATFAudit out;
  try {
    out.real_determinant = detail::det_and_inv(Ar).first;
  } catch (...) {
    out.real_determinant = 0.0;
  }
  for (std::size_t i = 0; i < out.primes.size(); ++i) {
    out.det_mod_p[i] = det_mod_prime(A, out.primes[i]);
    if (std::fabs(out.real_determinant) > 1e-9 && out.det_mod_p[i] == 0) {
      out.singular_primes.push_back(out.primes[i]);
    }
  }
  return out;
}

}  // namespace ploke::sheaf_gauge
