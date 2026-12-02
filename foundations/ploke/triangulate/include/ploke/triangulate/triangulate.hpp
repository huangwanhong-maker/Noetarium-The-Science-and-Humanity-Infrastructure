// Functorial Triangulation of Classical & Quantum Dynamical Systems (ploke::triangulate, ADR 0191).
//
// Pure header-only C++20; zero file, network, or stdout I/O.
//
// Compiles classical phase-space / trajectory dynamics and quantum band / open-system state
// manifolds directly into validated, oriented phainein::ir::ManifestComplex instances so every
// phainein::rep and phainein::field functor operates out of the box, paired with mandatory
// phainein::rep::LossManifest accounting.
//
// Four mathematical layers:
//   1. Exact 2D Bowyer-Watson Delaunay Triangulation + Edelsbrunner-Mucke Alpha-Complex Engine
//      (deterministic deduplication, shifted extended-precision orientation & circumcircle
//      predicates, star-shaped BFS cavity extraction, Lawson flip optimality pass, super-triangle
//      stripping, consistent CCW face orientation, Gabriel-exact alpha pruning, and 1D collinear
//      fallback).
//   2. Exact Acyclic Forman Discrete Morse Analyzer on 2-complexes (elementary-collapse + dual
//      forest 1-2 matching, spanning-forest 0-1 matching on remaining edges, independent DFS
//      gradient-cycle verification, and exact weak/strong discrete Morse inequalities & Euler
//      identity verification).
//   3. Classical Dynamical Triangulation (`triangulate_classical_dynamics`): phase-space point
//      clouds & trajectories -> auto-scaled alpha-Delaunay ManifestComplex with edge flow 1-cochain,
//      U(1) transport phase, divergence-based Coupling/Stabilization classification, live
//      diagnostics, SpectralHodgeRep, GaugeFieldRep(U1), and Forman Morse bounds.
//   4. Quantum Dynamical Triangulation (`triangulate_quantum_dynamics`):
//        - Mode A (`triangulate_quantum_band_torus`, `triangulate_qwz_torus`): exact Freudenthal
//          triangulation of an N1 x N2 periodic Brillouin/parameter torus T^2 with Pancharatnam-
//          Berry U(1) link angles -> ManifestComplex, verifying the Wilson-Berry-Chern
//          correspondence and exact local U(1) gauge invariance.
//        - Mode B (`triangulate_quantum_state_cloud`): open quantum density matrices -> exact
//          trace-distance matrix -> Classical MDS 2D embedding -> Delaunay/alpha triangulation ->
//          Uhlmann/Pancharatnam parallel-transport U(1) connection via matrix square roots ->
//          ManifestComplex with full topological, Hodge, gauge, and Forman Morse diagnostics.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <morphe/topology/cw_complex.hpp>
#include <morphe/topology/invariants.hpp>
#include <phainein/ir/complex.hpp>
#include <phainein/rep/representations.hpp>
#include <physis/quantum/lindblad.hpp>
#include <physis/symmetry/u1.hpp>
#include <ploke/opalg/operator_algebra.hpp>
#include <ploke/topalg/topological_algebra.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <map>
#include <numbers>
#include <numeric>
#include <queue>
#include <set>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ploke::triangulate {

using Complex = physis::quantum::Complex;
using Operator = physis::quantum::Operator;

namespace detail {

inline constexpr double kDedupTol = 1e-12;

inline void validate_finite(double x, std::string_view name, std::string_view ctx) {
  if (!std::isfinite(x)) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) + " must be finite");
  }
}

inline void validate_positive_finite(double x, std::string_view name, std::string_view ctx) {
  if (!std::isfinite(x) || !(x > 0.0)) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) +
                                " must be finite and strictly positive");
  }
}

inline std::uint64_t pack_directed_edge(std::size_t u, std::size_t v) {
  return (static_cast<std::uint64_t>(u) << 32) | static_cast<std::uint64_t>(v);
}

inline std::uint64_t pack_undirected_edge(std::size_t u, std::size_t v) {
  const std::size_t a = std::min(u, v);
  const std::size_t b = std::max(u, v);
  return pack_directed_edge(a, b);
}

inline std::string fmt_coord(double v) {
  if (v == 0.0) v = 0.0;
  std::ostringstream os;
  os.imbue(std::locale::classic());
  os << std::fixed << std::setprecision(6) << v;
  return os.str();
}

inline double dist2d(const std::array<double, 2>& a, const std::array<double, 2>& b) {
  return std::hypot(b[0] - a[0], b[1] - a[1]);
}

// Extended-precision 2D orientation predicate: positive iff (a, b, c) is strictly CCW.
inline long double orient2d_ld(
    const std::array<long double, 2>& a,
    const std::array<long double, 2>& b,
    const std::array<long double, 2>& c) {
  const long double abx = b[0] - a[0];
  const long double aby = b[1] - a[1];
  const long double acx = c[0] - a[0];
  const long double acy = c[1] - a[1];
  return abx * acy - aby * acx;
}

inline double signed_area2_2d(
    const std::array<double, 2>& a,
    const std::array<double, 2>& b,
    const std::array<double, 2>& c) {
  return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
}

// Robust shifted extended-precision circumcircle predicate for a strictly CCW triangle (a, b, c).
// Returns true iff point d lies strictly inside the circumcircle of (a, b, c) beyond a
// relative cocircularity guard (preventing cavity fragmentation on regular grids/circles).
inline bool in_circumcircle_ccw_strict(
    const std::array<long double, 2>& a,
    const std::array<long double, 2>& b,
    const std::array<long double, 2>& c,
    const std::array<long double, 2>& d) {
  const long double adx = a[0] - d[0];
  const long double ady = a[1] - d[1];
  const long double bdx = b[0] - d[0];
  const long double bdy = b[1] - d[1];
  const long double cdx = c[0] - d[0];
  const long double cdy = c[1] - d[1];

  const long double alift = adx * adx + ady * ady;
  const long double blift = bdx * bdx + bdy * bdy;
  const long double clift = cdx * cdx + cdy * cdy;

  const long double bc = bdx * cdy - bdy * cdx;
  const long double ca = cdx * ady - cdy * adx;
  const long double ab = adx * bdy - ady * bdx;

  const long double t0 = alift * bc;
  const long double t1 = blift * ca;
  const long double t2 = clift * ab;
  const long double det = t0 + t1 + t2;
  const long double mag = std::fabs(t0) + std::fabs(t1) + std::fabs(t2);
  return det > 1e-12L * mag;
}

// Exact circumradius of a 2D triangle (a, b, c) in original coordinates.
inline double triangle_circumradius(
    const std::array<double, 2>& a,
    const std::array<double, 2>& b,
    const std::array<double, 2>& c) {
  const double lab = dist2d(a, b);
  const double lbc = dist2d(b, c);
  const double lca = dist2d(c, a);
  const double area2 = std::fabs(signed_area2_2d(a, b, c));
  if (area2 <= 1e-30) {
    return std::numeric_limits<double>::infinity();
  }
  return (lab * lbc * lca) / (2.0 * area2);
}

// Rotate triangle triple (a, b, c) cyclically so the smallest vertex index comes first
// while strictly preserving CCW orientation.
inline std::array<std::size_t, 3> canonical_ccw_triangle(
    std::size_t a,
    std::size_t b,
    std::size_t c) {
  if (a <= b && a <= c) return {a, b, c};
  if (b <= a && b <= c) return {b, c, a};
  return {c, a, b};
}

// Compute median nearest-neighbor distance among deduplicated 2D points.
inline double median_nearest_neighbor_distance(
    const std::vector<std::array<double, 2>>& pts) {
  const std::size_t n = pts.size();
  if (n < 2) return 0.0;
  std::vector<double> nn(n, std::numeric_limits<double>::infinity());
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double d = dist2d(pts[i], pts[j]);
      if (d < nn[i]) nn[i] = d;
      if (d < nn[j]) nn[j] = d;
    }
  }
  std::sort(nn.begin(), nn.end());
  if (n % 2 == 1) {
    return nn[n / 2];
  }
  return 0.5 * (nn[n / 2 - 1] + nn[n / 2]);
}

inline std::array<std::size_t, 3> padded_betti_3(const std::vector<std::size_t>& b) {
  return {
      b.size() > 0 ? b[0] : 0,
      b.size() > 1 ? b[1] : 0,
      b.size() > 2 ? b[2] : 0,
  };
}

// Validate a density matrix (Hermitian, unit trace, PSD) and return its spectral decomposition.
inline ploke::opalg::HermitianEigen validate_density_matrix(
    const Operator& rho,
    std::string_view ctx,
    double tol = 1e-8) {
  if (rho.n < 1 || rho.n > ploke::opalg::kMaxOperatorDim || rho.a.size() != rho.n * rho.n) {
    throw std::invalid_argument(std::string(ctx) + ": invalid density matrix dimension");
  }
  for (const Complex& z : rho.a) {
    if (!std::isfinite(z.real()) || !std::isfinite(z.imag())) {
      throw std::invalid_argument(std::string(ctx) + ": density matrix contains non-finite entry");
    }
  }
  if (!ploke::opalg::is_hermitian(rho, tol)) {
    throw std::invalid_argument(std::string(ctx) + ": density matrix must be Hermitian");
  }
  const Complex tr = physis::quantum::trace(rho);
  if (std::abs(tr - Complex(1.0, 0.0)) > tol) {
    throw std::invalid_argument(std::string(ctx) + ": density matrix must have unit trace");
  }
  const auto eig = ploke::opalg::hermitian_eigen(ploke::opalg::hermitian_part(rho), tol);
  if (eig.eigenvalues.front() < -tol) {
    throw std::invalid_argument(std::string(ctx) + ": density matrix must be positive semidefinite");
  }
  return eig;
}

// Exact polar unitary U (with X U^dag = |X| >= 0, i.e., V = R L^dag) for Uhlmann parallel
// transport: given W_u and sqrt(rho_v), finds unitary V_v such that W_u^dag * (sqrt(rho_v) * V_v) >= 0.
inline Operator uhlmann_parallel_transport_amplitude(
    const Operator& W_u,
    const Operator& sqrt_rho_v) {
  const std::size_t d = W_u.n;
  const Operator X = physis::quantum::dagger(W_u) * sqrt_rho_v;
  const Operator S = ploke::opalg::hermitian_part(physis::quantum::dagger(X) * X);
  const auto eig = ploke::opalg::hermitian_eigen(S);

  // Singular values (eig.eigenvalues is ascending; process largest first for numerical stability).
  std::vector<double> sigma(d, 0.0);
  double max_sigma = 0.0;
  for (std::size_t k = 0; k < d; ++k) {
    sigma[k] = std::sqrt(std::max(0.0, eig.eigenvalues[k]));
    max_sigma = std::max(max_sigma, sigma[k]);
  }
  if (max_sigma <= 1e-14) {
    // Orthogonal supports: keep sqrt_rho_v with identity gauge.
    return sqrt_rho_v;
  }

  const double sv_tol = 1e-12 * max_sigma;
  const Operator& R = eig.eigenvectors;  // columns are orthonormal right singular vectors |r_k>
  Operator L(d);
  std::vector<bool> l_filled(d, false);
  std::vector<std::vector<Complex>> ortho_cols;
  ortho_cols.reserve(d);

  auto inner = [](const std::vector<Complex>& a, const std::vector<Complex>& b) {
    Complex s(0.0, 0.0);
    for (std::size_t i = 0; i < a.size(); ++i) s += std::conj(a[i]) * b[i];
    return s;
  };
  auto vec_norm = [](const std::vector<Complex>& a) {
    double s = 0.0;
    for (const Complex& c : a) s += std::norm(c);
    return std::sqrt(s);
  };

  // Fill left singular vectors for all active singular values (descending order).
  for (std::size_t idx = d; idx-- > 0;) {
    if (sigma[idx] <= sv_tol) continue;
    std::vector<Complex> col(d, Complex(0.0, 0.0));
    for (std::size_t i = 0; i < d; ++i) {
      Complex acc(0.0, 0.0);
      for (std::size_t j = 0; j < d; ++j) acc += X(i, j) * R(j, idx);
      col[i] = acc / sigma[idx];
    }
    // Double Modified Gram-Schmidt for machine-precision unitarity.
    for (int pass = 0; pass < 2; ++pass) {
      for (const auto& q : ortho_cols) {
        const Complex proj = inner(q, col);
        for (std::size_t i = 0; i < d; ++i) col[i] -= proj * q[i];
      }
    }
    const double nrm = vec_norm(col);
    if (nrm > 1e-12) {
      for (Complex& c : col) c /= nrm;
      for (std::size_t i = 0; i < d; ++i) L(i, idx) = col[i];
      ortho_cols.push_back(std::move(col));
      l_filled[idx] = true;
    }
  }

  // Complete remaining nullspace columns of L to a full unitary basis of C^d.
  for (std::size_t idx = 0; idx < d; ++idx) {
    if (l_filled[idx]) continue;
    double best_nrm = -1.0;
    std::vector<Complex> best_col(d, Complex(0.0, 0.0));
    for (std::size_t e = 0; e < d; ++e) {
      std::vector<Complex> cand(d, Complex(0.0, 0.0));
      cand[e] = Complex(1.0, 0.0);
      for (int pass = 0; pass < 2; ++pass) {
        for (const auto& q : ortho_cols) {
          const Complex proj = inner(q, cand);
          for (std::size_t i = 0; i < d; ++i) cand[i] -= proj * q[i];
        }
      }
      const double nrm = vec_norm(cand);
      if (nrm > best_nrm) {
        best_nrm = nrm;
        best_col = std::move(cand);
      }
    }
    if (best_nrm > 0.0) {
      for (Complex& c : best_col) c /= best_nrm;
    }
    for (std::size_t i = 0; i < d; ++i) L(i, idx) = best_col[i];
    ortho_cols.push_back(std::move(best_col));
    l_filled[idx] = true;
  }

  // Unitary gauge V_v = R L^dag satisfies X V_v = L Sigma L^dag >= 0.
  const Operator V_v = R * physis::quantum::dagger(L);
  return sqrt_rho_v * V_v;
}

}  // namespace detail

// ============================================================================
// 1. Exact 2D Bowyer-Watson Delaunay Triangulation + Alpha-Complex Engine
// ============================================================================

struct DelaunayAlphaResult {
  std::vector<std::array<double, 2>> vertices;
  std::vector<std::size_t> original_to_unique;
  std::vector<std::size_t> unique_to_original;
  std::vector<std::array<std::size_t, 2>> edges;       // canonical undirected edges (u < v)
  std::vector<std::array<std::size_t, 3>> triangles;   // CCW vertex triples (a, b, c)
  std::vector<double> triangle_circumradii;
  std::vector<double> triangle_areas;
  std::size_t raw_delaunay_triangles = 0;
  std::size_t pruned_triangles = 0;
  double max_circumradius = 0.0;
  bool degenerate_collinear = false;
};

inline DelaunayAlphaResult delaunay_alpha_triangulate_2d(
    const std::vector<std::array<double, 2>>& points_2d,
    double max_circumradius = 0.0) {
  detail::validate_finite(max_circumradius, "max_circumradius",
                          "ploke::triangulate::delaunay_alpha_triangulate_2d");
  if (max_circumradius < 0.0) {
    throw std::invalid_argument(
        "ploke::triangulate::delaunay_alpha_triangulate_2d: max_circumradius must be >= 0");
  }
  for (std::size_t i = 0; i < points_2d.size(); ++i) {
    if (!std::isfinite(points_2d[i][0]) || !std::isfinite(points_2d[i][1])) {
      throw std::invalid_argument(
          "ploke::triangulate::delaunay_alpha_triangulate_2d: non-finite point coordinate at index " +
          std::to_string(i));
    }
  }

  DelaunayAlphaResult out;
  out.max_circumradius = max_circumradius;
  out.original_to_unique.resize(points_2d.size(), 0);

  // 1. Deterministic deduplication merging points within 1e-12 Euclidean distance.
  for (std::size_t i = 0; i < points_2d.size(); ++i) {
    bool found = false;
    for (std::size_t u = 0; u < out.vertices.size(); ++u) {
      if (detail::dist2d(points_2d[i], out.vertices[u]) <= detail::kDedupTol) {
        out.original_to_unique[i] = u;
        found = true;
        break;
      }
    }
    if (!found) {
      const std::size_t u = out.vertices.size();
      out.vertices.push_back(points_2d[i]);
      out.unique_to_original.push_back(i);
      out.original_to_unique[i] = u;
    }
  }

  const std::size_t n = out.vertices.size();
  if (n <= 1) {
    return out;
  }

  // 2. Check bounding box & collinearity (1D degenerate fallback).
  double min_x = out.vertices[0][0], max_x = out.vertices[0][0];
  double min_y = out.vertices[0][1], max_y = out.vertices[0][1];
  for (std::size_t i = 1; i < n; ++i) {
    min_x = std::min(min_x, out.vertices[i][0]);
    max_x = std::max(max_x, out.vertices[i][0]);
    min_y = std::min(min_y, out.vertices[i][1]);
    max_y = std::max(max_y, out.vertices[i][1]);
  }
  const double span = std::max(max_x - min_x, max_y - min_y);

  // Locate farthest vertex from vertex 0 to establish principal axis.
  std::size_t far_idx = 1;
  double max_d = -1.0;
  for (std::size_t i = 1; i < n; ++i) {
    const double d = detail::dist2d(out.vertices[0], out.vertices[i]);
    if (d > max_d) {
      max_d = d;
      far_idx = i;
    }
  }

  double max_perp = 0.0;
  if (max_d > 0.0) {
    const double ux = (out.vertices[far_idx][0] - out.vertices[0][0]) / max_d;
    const double uy = (out.vertices[far_idx][1] - out.vertices[0][1]) / max_d;
    for (std::size_t i = 0; i < n; ++i) {
      const double dx = out.vertices[i][0] - out.vertices[0][0];
      const double dy = out.vertices[i][1] - out.vertices[0][1];
      const double perp = std::fabs(dx * uy - dy * ux);
      max_perp = std::max(max_perp, perp);
    }
  }

  if (n == 2 || max_d <= detail::kDedupTol || max_perp <= 1e-12 * span) {
    out.degenerate_collinear = true;
    const double ux = max_d > 0.0 ? (out.vertices[far_idx][0] - out.vertices[0][0]) / max_d : 1.0;
    const double uy = max_d > 0.0 ? (out.vertices[far_idx][1] - out.vertices[0][1]) / max_d : 0.0;
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
      const double pa = (out.vertices[a][0] - out.vertices[0][0]) * ux +
                        (out.vertices[a][1] - out.vertices[0][1]) * uy;
      const double pb = (out.vertices[b][0] - out.vertices[0][0]) * ux +
                        (out.vertices[b][1] - out.vertices[0][1]) * uy;
      return pa < pb;
    });
    for (std::size_t i = 0; i + 1 < n; ++i) {
      const std::size_t u = std::min(order[i], order[i + 1]);
      const std::size_t v = std::max(order[i], order[i + 1]);
      const double half_len = 0.5 * detail::dist2d(out.vertices[u], out.vertices[v]);
      if (max_circumradius <= 0.0 || half_len <= max_circumradius + 1e-12) {
        out.edges.push_back({u, v});
      }
    }
    std::sort(out.edges.begin(), out.edges.end());
    return out;
  }

  // 3. Center and normalize coordinates into [-1, 1]^2 in extended precision (long double).
  const long double cx = 0.5L * (static_cast<long double>(min_x) + static_cast<long double>(max_x));
  const long double cy = 0.5L * (static_cast<long double>(min_y) + static_cast<long double>(max_y));
  const long double inv_scale = 2.0L / static_cast<long double>(span);

  std::vector<std::array<long double, 2>> pts(n);
  for (std::size_t i = 0; i < n; ++i) {
    pts[i] = {
        (static_cast<long double>(out.vertices[i][0]) - cx) * inv_scale,
        (static_cast<long double>(out.vertices[i][1]) - cy) * inv_scale,
    };
  }

  // Symbolic infinite super-triangle vertices s0 = (-3M, -M), s1 = (3M, -M), s2 = (0, 3M)
  // evaluated in the exact asymptotic limit M -> +infinity (CCW order). Expanding the 2D
  // orientation and 4x4 incircle determinants in powers of M preserves exact Delaunay cavity
  // convexity and star-shapedness while completely eliminating finite-M hull intrusion on
  // arbitrarily skinny triangles.
  const std::size_t s0 = n;
  const std::size_t s1 = n + 1;
  const std::size_t s2 = n + 2;

  auto super_dir = [&](std::size_t idx) -> std::array<long double, 2> {
    if (idx == s0) return {-3.0L, -1.0L};
    if (idx == s1) return {3.0L, -1.0L};
    return {0.0L, 3.0L};
  };

  auto orient2d_sym = [&](std::size_t a, std::size_t b,
                          const std::array<long double, 2>& p) -> std::array<long double, 3> {
    const bool sa = (a >= n);
    const bool sb = (b >= n);
    if (!sa && !sb) {
      return {0.0L, 0.0L, detail::orient2d_ld(pts[a], pts[b], p)};
    }
    if (!sa && sb) {
      const auto vb = super_dir(b);
      const long double t1 = vb[0] * (p[1] - pts[a][1]);
      const long double t2 = vb[1] * (p[0] - pts[a][0]);
      long double c1 = t1 - t2;
      if (std::fabs(c1) <= 1e-14L * (std::fabs(t1) + std::fabs(t2))) c1 = 0.0L;
      const long double c0 = pts[a][1] * p[0] - pts[a][0] * p[1];
      return {0.0L, c1, c0};
    }
    if (sa && !sb) {
      const auto va = super_dir(a);
      const long double t1 = va[0] * (p[1] - pts[b][1]);
      const long double t2 = va[1] * (p[0] - pts[b][0]);
      long double c1 = -(t1 - t2);
      if (std::fabs(c1) <= 1e-14L * (std::fabs(t1) + std::fabs(t2))) c1 = 0.0L;
      const long double c0 = -(pts[b][1] * p[0] - pts[b][0] * p[1]);
      return {0.0L, c1, c0};
    }
    const auto va = super_dir(a);
    const auto vb = super_dir(b);
    const long double c2 = va[0] * vb[1] - va[1] * vb[0];
    const long double c1 = (vb[0] - va[0]) * p[1] - (vb[1] - va[1]) * p[0];
    return {c2, c1, 0.0L};
  };

  auto orient2d_sym_le_zero = [&](std::size_t a, std::size_t b,
                                  const std::array<long double, 2>& p) -> bool {
    const auto poly = orient2d_sym(a, b, p);
    if (poly[0] != 0.0L) return poly[0] < 0.0L;
    if (poly[1] != 0.0L) return poly[1] < 0.0L;
    return poly[2] <= 0.0L;
  };

  auto in_circumcircle_ccw_sym_strict = [&](std::size_t a, std::size_t b, std::size_t c,
                                            const std::array<long double, 2>& p) -> bool {
    const int n_super = static_cast<int>(a >= n) + static_cast<int>(b >= n) + static_cast<int>(c >= n);
    if (n_super == 0) {
      return detail::in_circumcircle_ccw_strict(pts[a], pts[b], pts[c], p);
    }
    if (n_super == 3) {
      return true;
    }
    if (n_super == 1) {
      std::size_t u = a, v = b;
      if (a >= n) {
        u = b;
        v = c;
      } else if (b >= n) {
        u = c;
        v = a;
      }
      const long double ori = detail::orient2d_ld(pts[u], pts[v], p);
      if (ori > 0.0L) return true;
      if (ori < 0.0L) return false;
      const long double dot = (pts[u][0] - p[0]) * (pts[v][0] - p[0]) +
                              (pts[u][1] - p[1]) * (pts[v][1] - p[1]);
      return dot < 0.0L;
    }
    std::size_t u = a, sb = b, sc = c;
    if (b < n) {
      u = b;
      sb = c;
      sc = a;
    } else if (c < n) {
      u = c;
      sb = a;
      sc = b;
    }
    const auto vb = super_dir(sb);
    const auto vc = super_dir(sc);
    const long double b2 = vb[0] * vb[0] + vb[1] * vb[1];
    const long double c2 = vc[0] * vc[0] + vc[1] * vc[1];
    const long double wx = c2 * vb[0] - b2 * vc[0];
    const long double wy = c2 * vb[1] - b2 * vc[1];
    const long double adx = pts[u][0] - p[0];
    const long double ady = pts[u][1] - p[1];
    const long double t1 = adx * wy;
    const long double t2 = ady * wx;
    const long double coeff3 = t1 - t2;
    const long double mag3 = std::fabs(t1) + std::fabs(t2);
    return coeff3 > 1e-14L * mag3;
  };

  struct Tri {
    std::size_t a, b, c;
  };
  std::vector<Tri> tris;
  std::vector<char> alive;
  std::unordered_map<std::uint64_t, std::size_t> edge_to_tri;
  tris.reserve(2 * n + 8);
  alive.reserve(2 * n + 8);
  edge_to_tri.reserve(6 * n + 24);

  auto add_tri = [&](std::size_t a, std::size_t b, std::size_t c) -> std::size_t {
    const std::size_t id = tris.size();
    tris.push_back({a, b, c});
    alive.push_back(1);
    edge_to_tri[detail::pack_directed_edge(a, b)] = id;
    edge_to_tri[detail::pack_directed_edge(b, c)] = id;
    edge_to_tri[detail::pack_directed_edge(c, a)] = id;
    return id;
  };

  auto remove_tri = [&](std::size_t id) {
    if (!alive[id]) return;
    alive[id] = 0;
    const Tri& t = tris[id];
    edge_to_tri.erase(detail::pack_directed_edge(t.a, t.b));
    edge_to_tri.erase(detail::pack_directed_edge(t.b, t.c));
    edge_to_tri.erase(detail::pack_directed_edge(t.c, t.a));
  };

  add_tri(s0, s1, s2);

  // 4. Incremental Bowyer-Watson insertion with BFS star-shaped cavity guarantee.
  std::vector<char> in_cavity;
  for (std::size_t pi = 0; pi < n; ++pi) {
    const auto& p = pts[pi];

    // Locate seed triangle containing p (highest minimum symbolic edge orientation).
    std::size_t seed = std::numeric_limits<std::size_t>::max();
    const long double neg_inf = -std::numeric_limits<long double>::infinity();
    std::array<long double, 3> best_min_ori{neg_inf, neg_inf, neg_inf};
    for (std::size_t ti = 0; ti < tris.size(); ++ti) {
      if (!alive[ti]) continue;
      const Tri& t = tris[ti];
      const auto o0 = orient2d_sym(t.a, t.b, p);
      const auto o1 = orient2d_sym(t.b, t.c, p);
      const auto o2 = orient2d_sym(t.c, t.a, p);
      const auto mn = std::min({o0, o1, o2});
      if (mn > best_min_ori) {
        best_min_ori = mn;
        seed = ti;
      }
    }
    if (seed == std::numeric_limits<std::size_t>::max()) {
      throw std::runtime_error("ploke::triangulate::delaunay_alpha_triangulate_2d: failed to locate point");
    }

    // BFS cavity growth from seed: expand across directed edge (u, v) whenever the neighbor
    // violates the exact symbolic Delaunay circumcircle predicate OR would break strict star-shapedness.
    in_cavity.assign(tris.size(), 0);
    std::vector<std::size_t> bad_list;
    std::queue<std::size_t> q;
    in_cavity[seed] = 1;
    bad_list.push_back(seed);
    q.push(seed);

    while (!q.empty()) {
      const std::size_t ti = q.front();
      q.pop();
      const Tri t = tris[ti];
      const std::array<std::pair<std::size_t, std::size_t>, 3> directed_edges{{
          {t.a, t.b},
          {t.b, t.c},
          {t.c, t.a},
      }};
      for (const auto& [u, v] : directed_edges) {
        const auto it = edge_to_tri.find(detail::pack_directed_edge(v, u));
        if (it == edge_to_tri.end()) continue;
        const std::size_t nb = it->second;
        if (!alive[nb] || in_cavity[nb]) continue;
        const Tri& tn = tris[nb];
        const bool non_star = orient2d_sym_le_zero(u, v, p);
        const bool bad_circle = in_circumcircle_ccw_sym_strict(tn.a, tn.b, tn.c, p);
        if (non_star || bad_circle) {
          in_cavity[nb] = 1;
          bad_list.push_back(nb);
          q.push(nb);
        }
      }
    }

    // Extract boundary directed edges of the cavity (those whose opposite triangle is not in cavity).
    std::vector<std::pair<std::size_t, std::size_t>> boundary;
    boundary.reserve(bad_list.size() + 4);
    for (std::size_t ti : bad_list) {
      const Tri& t = tris[ti];
      const std::array<std::pair<std::size_t, std::size_t>, 3> directed_edges{{
          {t.a, t.b},
          {t.b, t.c},
          {t.c, t.a},
      }};
      for (const auto& [u, v] : directed_edges) {
        const auto it = edge_to_tri.find(detail::pack_directed_edge(v, u));
        if (it == edge_to_tri.end() || !alive[it->second] || !in_cavity[it->second]) {
          boundary.emplace_back(u, v);
        }
      }
    }

    for (std::size_t ti : bad_list) {
      remove_tri(ti);
    }
    for (const auto& [u, v] : boundary) {
      add_tri(u, v, pi);
    }
  }

  // 5. Strip super-triangle vertices and run bounded Lawson flip cleanup on surviving real triangles.
  for (std::size_t ti = 0; ti < tris.size(); ++ti) {
    if (!alive[ti]) continue;
    const Tri& t = tris[ti];
    if (t.a >= n || t.b >= n || t.c >= n) {
      remove_tri(ti);
    }
  }

  // Lawson flip pass ensures exact empty-circumcircle Delaunay optimality across all interior edges.
  const std::size_t max_flips = 10 * n * n + 64;
  std::size_t flips = 0;
  bool flipped = true;
  while (flipped && flips < max_flips) {
    flipped = false;
    const std::size_t current_count = tris.size();
    for (std::size_t ti = 0; ti < current_count && flips < max_flips; ++ti) {
      if (!alive[ti]) continue;
      const Tri t = tris[ti];
      const std::array<std::array<std::size_t, 3>, 3> configs{{
          {t.a, t.b, t.c},
          {t.b, t.c, t.a},
          {t.c, t.a, t.b},
      }};
      for (const auto& cfg : configs) {
        const std::size_t u = cfg[0], v = cfg[1], w = cfg[2];
        const auto it = edge_to_tri.find(detail::pack_directed_edge(v, u));
        if (it == edge_to_tri.end()) continue;
        const std::size_t nb = it->second;
        if (!alive[nb]) continue;
        const Tri tn = tris[nb];
        std::size_t d = tn.a;
        if (d == v || d == u) d = tn.b;
        if (d == v || d == u) d = tn.c;
        if (d == w) continue;

        if (detail::in_circumcircle_ccw_strict(pts[u], pts[v], pts[w], pts[d]) &&
            detail::orient2d_ld(pts[w], pts[d], pts[v]) > 0.0L &&
            detail::orient2d_ld(pts[d], pts[w], pts[u]) > 0.0L) {
          remove_tri(ti);
          remove_tri(nb);
          add_tri(w, d, v);
          add_tri(d, w, u);
          flipped = true;
          flips++;
          break;
        }
      }
    }
  }

  // 6. Collect all surviving real Delaunay triangles, compute exact circumradii, and track
  //    incident opposite vertices per Delaunay edge for exact Edelsbrunner-Mucke Gabriel pruning.
  std::vector<std::array<std::size_t, 3>> raw_tris;
  std::map<std::pair<std::size_t, std::size_t>, std::vector<std::size_t>> edge_opposites;

  for (std::size_t ti = 0; ti < tris.size(); ++ti) {
    if (!alive[ti]) continue;
    Tri t = tris[ti];
    if (detail::signed_area2_2d(out.vertices[t.a], out.vertices[t.b], out.vertices[t.c]) < 0.0) {
      std::swap(t.b, t.c);
    }
    const auto canon = detail::canonical_ccw_triangle(t.a, t.b, t.c);
    raw_tris.push_back(canon);
    edge_opposites[{std::min(canon[0], canon[1]), std::max(canon[0], canon[1])}].push_back(canon[2]);
    edge_opposites[{std::min(canon[1], canon[2]), std::max(canon[1], canon[2])}].push_back(canon[0]);
    edge_opposites[{std::min(canon[2], canon[0]), std::max(canon[2], canon[0])}].push_back(canon[1]);
  }
  std::sort(raw_tris.begin(), raw_tris.end());
  out.raw_delaunay_triangles = raw_tris.size();

  // 7. Apply optional alpha-complex circumradius pruning (max_circumradius > 0).
  std::set<std::pair<std::size_t, std::size_t>> kept_edges;
  for (const auto& tri : raw_tris) {
    const double area = 0.5 * detail::signed_area2_2d(
                                  out.vertices[tri[0]], out.vertices[tri[1]], out.vertices[tri[2]]);
    const double R = detail::triangle_circumradius(
        out.vertices[tri[0]], out.vertices[tri[1]], out.vertices[tri[2]]);
    if (max_circumradius <= 0.0 || R <= max_circumradius + 1e-12) {
      out.triangles.push_back(tri);
      out.triangle_circumradii.push_back(R);
      out.triangle_areas.push_back(area);
      kept_edges.insert({std::min(tri[0], tri[1]), std::max(tri[0], tri[1])});
      kept_edges.insert({std::min(tri[1], tri[2]), std::max(tri[1], tri[2])});
      kept_edges.insert({std::min(tri[2], tri[0]), std::max(tri[2], tri[0])});
    } else {
      out.pruned_triangles++;
    }
  }

  // Exact Edelsbrunner-Mucke 1-simplex inclusion rule: a Delaunay edge not belonging to a
  // surviving alpha-triangle still belongs to the alpha-complex iff it is Gabriel (empty open
  // diametral disk, equivalently non-obtuse opposite angles in all incident Delaunay triangles)
  // AND its half-length <= max_circumradius.
  if (max_circumradius > 0.0) {
    for (const auto& [uv, opps] : edge_opposites) {
      if (kept_edges.count(uv)) continue;
      const double half_len = 0.5 * detail::dist2d(out.vertices[uv.first], out.vertices[uv.second]);
      if (half_len > max_circumradius + 1e-12) continue;
      bool is_gabriel = true;
      for (std::size_t w : opps) {
        const double ux = out.vertices[uv.first][0] - out.vertices[w][0];
        const double uy = out.vertices[uv.first][1] - out.vertices[w][1];
        const double vx = out.vertices[uv.second][0] - out.vertices[w][0];
        const double vy = out.vertices[uv.second][1] - out.vertices[w][1];
        if (ux * vx + uy * vy < -1e-12) {
          is_gabriel = false;
          break;
        }
      }
      if (is_gabriel) {
        kept_edges.insert(uv);
      }
    }
  }

  out.edges.reserve(kept_edges.size());
  for (const auto& [u, v] : kept_edges) {
    out.edges.push_back({u, v});
  }
  return out;
}

// ============================================================================
// 2. Exact Acyclic Forman Discrete Morse Analyzer
// ============================================================================

struct FormanMorseReport {
  std::size_t num_vertices = 0;
  std::size_t num_edges = 0;
  std::size_t num_faces = 0;

  std::vector<std::pair<std::size_t, std::size_t>> ve_pairs;  // matched (vertex, edge)
  std::vector<std::pair<std::size_t, std::size_t>> ef_pairs;  // matched (edge, face)

  std::vector<std::size_t> critical_vertices;
  std::vector<std::size_t> critical_edges;
  std::vector<std::size_t> critical_faces;

  std::size_t c0 = 0;
  std::size_t c1 = 0;
  std::size_t c2 = 0;

  std::array<std::size_t, 3> betti{0, 0, 0};
  long long euler_chi = 0;
  long long morse_euler = 0;

  bool is_valid_matching = false;
  bool is_acyclic = false;
  bool weak_morse_inequalities = false;
  bool strong_morse_inequalities = false;
  bool euler_identity_satisfied = false;
};

namespace detail {

// Core Forman Discrete Morse builder & independent acyclicity verifier on a 2-complex with
// explicit face edge-incidence lists and precomputed exact Betti numbers.
inline FormanMorseReport build_forman_morse_core(
    std::size_t num_vertices,
    const std::vector<std::array<std::size_t, 2>>& edges,
    const std::vector<std::vector<std::size_t>>& face_edges,
    const std::array<std::size_t, 3>& exact_betti) {
  const std::size_t V = num_vertices;
  const std::size_t E = edges.size();
  const std::size_t F = face_edges.size();

  for (std::size_t e = 0; e < E; ++e) {
    if (edges[e][0] >= V || edges[e][1] >= V) {
      throw std::invalid_argument("ploke::triangulate::forman_discrete_morse_2complex: edge endpoint out of range");
    }
  }
  for (std::size_t f = 0; f < F; ++f) {
    for (std::size_t e : face_edges[f]) {
      if (e >= E) {
        throw std::invalid_argument("ploke::triangulate::forman_discrete_morse_2complex: face edge index out of range");
      }
    }
  }

  FormanMorseReport rep;
  rep.num_vertices = V;
  rep.num_edges = E;
  rep.num_faces = F;
  rep.betti = exact_betti;
  rep.euler_chi = static_cast<long long>(V) - static_cast<long long>(E) + static_cast<long long>(F);

  // Build deduplicated edge->face incidence lists (counting multiplicity: only edges appearing
  // with unit incidence in a face can collapse it regularly).
  std::vector<std::vector<std::size_t>> unique_face_edges(F);
  std::vector<std::vector<std::size_t>> edge_to_faces(E);
  std::vector<std::vector<char>> ef_regular(F);

  for (std::size_t f = 0; f < F; ++f) {
    std::map<std::size_t, std::size_t> mult;
    for (std::size_t e : face_edges[f]) mult[e]++;
    for (const auto& [e, cnt] : mult) {
      unique_face_edges[f].push_back(e);
      edge_to_faces[e].push_back(f);
      ef_regular[f].push_back(cnt == 1 ? 1 : 0);
    }
  }

  constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
  std::vector<std::size_t> edge_matched_to_face(E, kNone);
  std::vector<std::size_t> face_matched_to_edge(F, kNone);
  std::vector<char> face_active(F, 1);
  std::vector<std::size_t> edge_active_deg(E, 0);
  for (std::size_t e = 0; e < E; ++e) {
    edge_active_deg[e] = edge_to_faces[e].size();
  }

  // Phase 1: Elementary-collapse + dual forest 1-2 matching.
  // Any edge incident to exactly 1 active face (with unit incidence) is free and collapses that
  // face; when no free edge exists (e.g., closed surfaces like T^2 or S^2), mark one remaining
  // active face as critical, remove it, and resume peeling. Every 1-dimensional V-path strictly
  // increases collapse timestamp, guaranteeing zero 1-2 gradient cycles.
  std::queue<std::size_t> free_edges;
  for (std::size_t e = 0; e < E; ++e) {
    if (edge_active_deg[e] == 1) free_edges.push(e);
  }

  auto deactivate_face = [&](std::size_t f) {
    face_active[f] = 0;
    for (std::size_t e : unique_face_edges[f]) {
      if (edge_active_deg[e] > 0) {
        edge_active_deg[e]--;
        if (edge_active_deg[e] == 1) free_edges.push(e);
      }
    }
  };

  std::size_t active_faces_left = F;
  std::size_t next_critical_scan = 0;
  while (active_faces_left > 0) {
    bool peeled = false;
    while (!free_edges.empty()) {
      const std::size_t e = free_edges.front();
      free_edges.pop();
      if (edge_active_deg[e] != 1 || edge_matched_to_face[e] != kNone) continue;
      // Locate the unique active face incident to e.
      std::size_t target_f = kNone;
      for (std::size_t f : edge_to_faces[e]) {
        if (face_active[f]) {
          target_f = f;
          break;
        }
      }
      if (target_f == kNone) continue;
      // Verify regular (unit) incidence of e in target_f.
      bool is_reg = false;
      for (std::size_t i = 0; i < unique_face_edges[target_f].size(); ++i) {
        if (unique_face_edges[target_f][i] == e) {
          is_reg = (ef_regular[target_f][i] != 0);
          break;
        }
      }
      if (!is_reg) continue;

      edge_matched_to_face[e] = target_f;
      face_matched_to_edge[target_f] = e;
      rep.ef_pairs.emplace_back(e, target_f);
      deactivate_face(target_f);
      active_faces_left--;
      peeled = true;
    }

    if (active_faces_left > 0 && !peeled) {
      while (next_critical_scan < F && !face_active[next_critical_scan]) {
        next_critical_scan++;
      }
      if (next_critical_scan < F) {
        const std::size_t cf = next_critical_scan++;
        rep.critical_faces.push_back(cf);
        deactivate_face(cf);
        active_faces_left--;
      } else {
        break;
      }
    }
  }

  // Phase 2: BFS spanning-forest 0-1 matching on remaining edges (not matched to any face,
  // and non-loop). Each component root is a critical 0-cell; every non-root vertex matches its
  // parent edge toward the root, so 0-dimensional V-paths strictly decrease BFS depth.
  std::vector<std::vector<std::pair<std::size_t, std::size_t>>> adj(V);
  for (std::size_t e = 0; e < E; ++e) {
    if (edge_matched_to_face[e] != kNone) continue;
    const std::size_t u = edges[e][0];
    const std::size_t v = edges[e][1];
    if (u == v) continue;  // self-loops cannot match a 0-cell regularly
    adj[u].emplace_back(v, e);
    adj[v].emplace_back(u, e);
  }

  std::vector<char> visited(V, 0);
  std::vector<std::size_t> vertex_matched_to_edge(V, kNone);
  std::vector<std::size_t> edge_matched_to_vertex(E, kNone);

  for (std::size_t root = 0; root < V; ++root) {
    if (visited[root]) continue;
    visited[root] = 1;
    rep.critical_vertices.push_back(root);
    std::queue<std::size_t> q;
    q.push(root);
    while (!q.empty()) {
      const std::size_t u = q.front();
      q.pop();
      for (const auto& [v, e] : adj[u]) {
        if (visited[v]) continue;
        visited[v] = 1;
        vertex_matched_to_edge[v] = e;
        edge_matched_to_vertex[e] = v;
        rep.ve_pairs.emplace_back(v, e);
        q.push(v);
      }
    }
  }

  // Collect all critical 1-cells (edges matched neither to a vertex nor to a face).
  for (std::size_t e = 0; e < E; ++e) {
    if (edge_matched_to_vertex[e] == kNone && edge_matched_to_face[e] == kNone) {
      rep.critical_edges.push_back(e);
    }
  }

  std::sort(rep.critical_vertices.begin(), rep.critical_vertices.end());
  std::sort(rep.critical_edges.begin(), rep.critical_edges.end());
  std::sort(rep.critical_faces.begin(), rep.critical_faces.end());

  rep.c0 = rep.critical_vertices.size();
  rep.c1 = rep.critical_edges.size();
  rep.c2 = rep.critical_faces.size();
  rep.morse_euler = static_cast<long long>(rep.c0) - static_cast<long long>(rep.c1) +
                    static_cast<long long>(rep.c2);

  // Independent Matching Validity Verification:
  // Every cell appears in at most one pair across (V-E) and (E-F), and every pair is incident.
  bool valid_match = true;
  std::vector<std::size_t> v_cnt(V, 0), e_cnt(E, 0), f_cnt(F, 0);
  for (const auto& [v, e] : rep.ve_pairs) {
    if (v >= V || e >= E) {
      valid_match = false;
      break;
    }
    v_cnt[v]++;
    e_cnt[e]++;
    if ((edges[e][0] != v && edges[e][1] != v) || edges[e][0] == edges[e][1]) {
      valid_match = false;
    }
  }
  for (const auto& [e, f] : rep.ef_pairs) {
    if (e >= E || f >= F) {
      valid_match = false;
      break;
    }
    e_cnt[e]++;
    f_cnt[f]++;
    const auto it = std::find(unique_face_edges[f].begin(), unique_face_edges[f].end(), e);
    if (it == unique_face_edges[f].end()) {
      valid_match = false;
    }
  }
  for (std::size_t c : v_cnt) if (c > 1) valid_match = false;
  for (std::size_t c : e_cnt) if (c > 1) valid_match = false;
  for (std::size_t c : f_cnt) if (c > 1) valid_match = false;
  rep.is_valid_matching = valid_match;

  // Independent Acyclicity Verification via 3-color DFS on both 0-1 and 1-2 V-path digraphs.
  bool acyclic = true;
  {
    // 0-1 gradient digraph: v -> other endpoint of matched edge e.
    std::vector<int> color0(V, 0);  // 0 = unvisited, 1 = visiting, 2 = done
    for (std::size_t start = 0; start < V && acyclic; ++start) {
      if (color0[start] != 0) continue;
      std::vector<std::size_t> chain;
      std::size_t cur = start;
      while (cur != kNone && color0[cur] == 0) {
        color0[cur] = 1;
        chain.push_back(cur);
        const std::size_t e = vertex_matched_to_edge[cur];
        if (e == kNone) {
          cur = kNone;
        } else {
          cur = (edges[e][0] == cur) ? edges[e][1] : edges[e][0];
        }
      }
      if (cur != kNone && color0[cur] == 1) {
        acyclic = false;
      }
      for (std::size_t v : chain) color0[v] = 2;
    }

    // 1-2 gradient digraph: matched edge e -> every other edge e' in partial(matched_face(e)).
    // Explicit iterative 3-color DFS (zero recursion stack-overflow risk on large meshes).
    std::vector<int> color1(E, 0);
    struct DfsFrame {
      std::size_t edge;
      std::size_t next_idx;
    };
    std::vector<DfsFrame> stack;
    for (std::size_t start_e = 0; start_e < E && acyclic; ++start_e) {
      if (edge_matched_to_face[start_e] == kNone || color1[start_e] != 0) continue;
      color1[start_e] = 1;
      stack.push_back({start_e, 0});
      while (!stack.empty() && acyclic) {
        auto& top = stack.back();
        const std::size_t e = top.edge;
        const std::size_t f = edge_matched_to_face[e];
        if (f == kNone || top.next_idx >= unique_face_edges[f].size()) {
          color1[e] = 2;
          stack.pop_back();
          continue;
        }
        const std::size_t e2 = unique_face_edges[f][top.next_idx++];
        if (e2 == e || edge_matched_to_face[e2] == kNone) continue;
        if (color1[e2] == 1) {
          acyclic = false;
          break;
        }
        if (color1[e2] == 0) {
          color1[e2] = 1;
          stack.push_back({e2, 0});
        }
      }
      stack.clear();
    }
  }
  rep.is_acyclic = acyclic;

  // Verify weak & strong discrete Morse inequalities and exact Euler identity.
  const long long c0 = static_cast<long long>(rep.c0);
  const long long c1 = static_cast<long long>(rep.c1);
  const long long c2 = static_cast<long long>(rep.c2);
  const long long b0 = static_cast<long long>(rep.betti[0]);
  const long long b1 = static_cast<long long>(rep.betti[1]);
  const long long b2 = static_cast<long long>(rep.betti[2]);

  rep.weak_morse_inequalities = (c0 >= b0) && (c1 >= b1) && (c2 >= b2);
  rep.euler_identity_satisfied = (rep.morse_euler == rep.euler_chi);
  rep.strong_morse_inequalities =
      (c0 >= b0) && ((c1 - c0) >= (b1 - b0)) && ((c2 - c1 + c0) == (b2 - b1 + b0));

  return rep;
}

}  // namespace detail

// Overload 1: Forman Discrete Morse on (V, E, F) where faces are vertex triples {a, b, c}.
inline FormanMorseReport forman_discrete_morse_2complex(
    std::size_t num_vertices,
    const std::vector<std::array<std::size_t, 2>>& edges,
    const std::vector<std::array<std::size_t, 3>>& faces) {
  std::unordered_map<std::uint64_t, std::size_t> edge_lookup;
  edge_lookup.reserve(edges.size() * 2 + 1);
  for (std::size_t e = 0; e < edges.size(); ++e) {
    if (edges[e][0] >= num_vertices || edges[e][1] >= num_vertices) {
      throw std::invalid_argument(
          "ploke::triangulate::forman_discrete_morse_2complex: edge endpoint out of range");
    }
    edge_lookup[detail::pack_undirected_edge(edges[e][0], edges[e][1])] = e;
  }

  morphe::topology::CWComplex cw;
  cw.vertices = num_vertices;
  cw.edges = edges;

  std::vector<std::vector<std::size_t>> face_edge_lists;
  face_edge_lists.reserve(faces.size());

  for (std::size_t fi = 0; fi < faces.size(); ++fi) {
    const auto& tri = faces[fi];
    const std::array<std::pair<std::size_t, std::size_t>, 3> sides{{
        {tri[0], tri[1]},
        {tri[1], tri[2]},
        {tri[2], tri[0]},
    }};
    morphe::topology::Path path;
    path.reserve(3);
    std::vector<std::size_t> flist;
    flist.reserve(3);
    for (const auto& [u, v] : sides) {
      const auto it = edge_lookup.find(detail::pack_undirected_edge(u, v));
      if (it == edge_lookup.end()) {
        throw std::invalid_argument(
            "ploke::triangulate::forman_discrete_morse_2complex: triangle references missing edge");
      }
      const std::size_t e = it->second;
      const int sign = (edges[e][0] == u && edges[e][1] == v) ? +1 : -1;
      path.push_back({e, sign});
      flist.push_back(e);
    }
    cw.faces.push_back({tri[0], std::move(path)});
    face_edge_lists.push_back(std::move(flist));
  }

  std::array<std::size_t, 3> exact_betti{0, 0, 0};
  if (num_vertices > 0) {
    cw.validate();
    exact_betti = detail::padded_betti_3(morphe::topology::betti(cw));
  }
  return detail::build_forman_morse_core(num_vertices, edges, face_edge_lists, exact_betti);
}

// Overload 2: Forman Discrete Morse directly on a validated phainein::ir::ManifestComplex.
inline FormanMorseReport forman_discrete_morse_2complex(
    const phainein::ir::ManifestComplex& complex) {
  const auto diag = complex.diagnose();
  if (!diag.valid) {
    throw std::invalid_argument(
        "ploke::triangulate::forman_discrete_morse_2complex: invalid ManifestComplex: " + diag.error);
  }
  std::vector<std::array<std::size_t, 2>> edges;
  edges.reserve(complex.edges.size());
  for (const auto& e : complex.edges) {
    edges.push_back({e.tail, e.head});
  }
  std::vector<std::vector<std::size_t>> face_edge_lists;
  face_edge_lists.reserve(complex.faces.size());
  for (const auto& f : complex.faces) {
    std::vector<std::size_t> flist;
    flist.reserve(f.boundary.size());
    for (const auto& step : f.boundary) {
      flist.push_back(step.edge);
    }
    face_edge_lists.push_back(std::move(flist));
  }
  return detail::build_forman_morse_core(
      complex.occasions.size(), edges, face_edge_lists, detail::padded_betti_3(diag.betti));
}

// ============================================================================
// 3. Classical Dynamical System Triangulation -> ManifestComplex
// ============================================================================

struct ClassicalTriangulationSpec {
  std::vector<std::array<double, 2>> points;
  std::vector<std::array<double, 2>> velocities;  // optional; if non-empty must match points.size()
  bool ordered_trajectory = false;                // if true and velocities empty, transitions define flux
  double alpha_radius = 0.0;                      // <= 0 auto-scales to 2.2 * median_nearest_neighbor_dist
  bool disable_alpha_pruning = false;             // true keeps full unpruned Delaunay triangulation
  double phase_scale = 1.0;                       // scales tangential flow into U(1) angle in [-pi, pi]
  double gauge_beta = 1.0;
  double hodge_tolerance = 1e-9;
  std::string name = "classical_dynamics";
};

struct ClassicalTriangulationReport {
  DelaunayAlphaResult mesh;
  double effective_alpha_radius = 0.0;
  double median_nearest_neighbor_dist = 0.0;

  phainein::ir::ManifestComplex complex;
  phainein::ir::StructuralDiagnostics diagnostics;
  phainein::rep::SpectralHodgeEvaluation hodge;
  phainein::rep::GaugeFieldEvaluation gauge;
  FormanMorseReport morse;

  std::vector<double> flow_cochain;
  std::vector<double> face_divergences;
  std::vector<double> face_vorticities;
  std::size_t contracting_faces = 0;
  std::size_t coupling_faces = 0;
  phainein::rep::LossManifest loss_manifest;
};

inline ClassicalTriangulationReport triangulate_classical_dynamics(
    const ClassicalTriangulationSpec& spec) {
  constexpr std::string_view ctx = "ploke::triangulate::triangulate_classical_dynamics";
  if (spec.points.empty()) {
    throw std::invalid_argument(std::string(ctx) + ": points must be non-empty");
  }
  detail::validate_finite(spec.alpha_radius, "alpha_radius", ctx);
  detail::validate_finite(spec.phase_scale, "phase_scale", ctx);
  detail::validate_finite(spec.gauge_beta, "gauge_beta", ctx);
  detail::validate_positive_finite(spec.hodge_tolerance, "hodge_tolerance", ctx);

  for (std::size_t i = 0; i < spec.points.size(); ++i) {
    if (!std::isfinite(spec.points[i][0]) || !std::isfinite(spec.points[i][1])) {
      throw std::invalid_argument(std::string(ctx) + ": non-finite point coordinate at index " +
                                  std::to_string(i));
    }
  }
  const bool has_velocities = !spec.velocities.empty();
  if (has_velocities) {
    if (spec.velocities.size() != spec.points.size()) {
      throw std::invalid_argument(std::string(ctx) + ": velocities size must match points size");
    }
    for (std::size_t i = 0; i < spec.velocities.size(); ++i) {
      if (!std::isfinite(spec.velocities[i][0]) || !std::isfinite(spec.velocities[i][1])) {
        throw std::invalid_argument(std::string(ctx) + ": non-finite velocity at index " +
                                    std::to_string(i));
      }
    }
  }

  // First deduplicate to compute exact auto-scale median nearest-neighbor distance.
  std::vector<std::array<double, 2>> unique_pts;
  std::vector<std::size_t> orig_to_uniq(spec.points.size(), 0);
  for (std::size_t i = 0; i < spec.points.size(); ++i) {
    bool found = false;
    for (std::size_t u = 0; u < unique_pts.size(); ++u) {
      if (detail::dist2d(spec.points[i], unique_pts[u]) <= detail::kDedupTol) {
        orig_to_uniq[i] = u;
        found = true;
        break;
      }
    }
    if (!found) {
      orig_to_uniq[i] = unique_pts.size();
      unique_pts.push_back(spec.points[i]);
    }
  }

  ClassicalTriangulationReport out;
  out.median_nearest_neighbor_dist = detail::median_nearest_neighbor_distance(unique_pts);
  if (spec.disable_alpha_pruning) {
    out.effective_alpha_radius = 0.0;
  } else if (spec.alpha_radius > 0.0) {
    out.effective_alpha_radius = spec.alpha_radius;
  } else {
    out.effective_alpha_radius = 2.2 * out.median_nearest_neighbor_dist;
  }

  // 1. Run exact 2D Bowyer-Watson Delaunay + alpha-complex pruning.
  out.mesh = delaunay_alpha_triangulate_2d(spec.points, out.effective_alpha_radius);
  const std::size_t V = out.mesh.vertices.size();
  const std::size_t E = out.mesh.edges.size();
  const std::size_t F = out.mesh.triangles.size();

  // Average velocities onto deduplicated vertices if provided.
  std::vector<std::array<double, 2>> vertex_vel(V, {0.0, 0.0});
  if (has_velocities) {
    std::vector<std::size_t> counts(V, 0);
    for (std::size_t i = 0; i < spec.points.size(); ++i) {
      const std::size_t u = out.mesh.original_to_unique[i];
      vertex_vel[u][0] += spec.velocities[i][0];
      vertex_vel[u][1] += spec.velocities[i][1];
      counts[u]++;
    }
    for (std::size_t u = 0; u < V; ++u) {
      if (counts[u] > 0) {
        vertex_vel[u][0] /= static_cast<double>(counts[u]);
        vertex_vel[u][1] /= static_cast<double>(counts[u]);
      }
    }
  }

  // Build undirected edge lookup & vertex adjacency for flux projection.
  std::unordered_map<std::uint64_t, std::size_t> edge_index;
  edge_index.reserve(E * 2 + 1);
  std::vector<std::vector<std::size_t>> incident_edges(V);
  for (std::size_t e = 0; e < E; ++e) {
    const std::size_t u = out.mesh.edges[e][0];
    const std::size_t v = out.mesh.edges[e][1];
    edge_index[detail::pack_undirected_edge(u, v)] = e;
    incident_edges[u].push_back(e);
    incident_edges[v].push_back(e);
  }

  // Compute edge flow 1-cochain J_e.
  out.flow_cochain.assign(E, 0.0);
  if (has_velocities) {
    for (std::size_t e = 0; e < E; ++e) {
      const std::size_t u = out.mesh.edges[e][0];
      const std::size_t v = out.mesh.edges[e][1];
      const double dx = out.mesh.vertices[v][0] - out.mesh.vertices[u][0];
      const double dy = out.mesh.vertices[v][1] - out.mesh.vertices[u][1];
      const double mvx = 0.5 * (vertex_vel[u][0] + vertex_vel[v][0]);
      const double mvy = 0.5 * (vertex_vel[u][1] + vertex_vel[v][1]);
      out.flow_cochain[e] = mvx * dx + mvy * dy;
    }
  } else if (spec.ordered_trajectory && E > 0) {
    for (std::size_t t = 0; t + 1 < spec.points.size(); ++t) {
      const std::size_t a = out.mesh.original_to_unique[t];
      const std::size_t b = out.mesh.original_to_unique[t + 1];
      if (a == b) continue;
      const double sx = out.mesh.vertices[b][0] - out.mesh.vertices[a][0];
      const double sy = out.mesh.vertices[b][1] - out.mesh.vertices[a][1];
      const double step_len = std::hypot(sx, sy);
      if (step_len <= 1e-15) continue;

      const auto it = edge_index.find(detail::pack_undirected_edge(a, b));
      if (it != edge_index.end()) {
        const std::size_t e = it->second;
        const double sign = (out.mesh.edges[e][0] == a) ? 1.0 : -1.0;
        out.flow_cochain[e] += sign * step_len;
      } else {
        // Project step vector onto the most-aligned incident edge at `a` (or nearest edge midpoint).
        std::size_t best_e = std::numeric_limits<std::size_t>::max();
        double best_proj = -std::numeric_limits<double>::infinity();
        for (std::size_t e : incident_edges[a]) {
          const std::size_t u = out.mesh.edges[e][0];
          const std::size_t v = out.mesh.edges[e][1];
          const double dir = (u == a) ? 1.0 : -1.0;
          const double ex = dir * (out.mesh.vertices[v][0] - out.mesh.vertices[u][0]);
          const double ey = dir * (out.mesh.vertices[v][1] - out.mesh.vertices[u][1]);
          const double elen = std::hypot(ex, ey);
          if (elen <= 1e-15) continue;
          const double proj = (sx * ex + sy * ey) / elen;
          if (proj > best_proj) {
            best_proj = proj;
            best_e = e;
          }
        }
        if (best_e != std::numeric_limits<std::size_t>::max() && best_proj > 0.0) {
          const double sign = (out.mesh.edges[best_e][0] == a) ? 1.0 : -1.0;
          out.flow_cochain[best_e] += sign * best_proj;
        } else {
          // Nearest edge midpoint fallback.
          const std::array<double, 2> mid{
              0.5 * (out.mesh.vertices[a][0] + out.mesh.vertices[b][0]),
              0.5 * (out.mesh.vertices[a][1] + out.mesh.vertices[b][1]),
          };
          std::size_t near_e = 0;
          double min_d = std::numeric_limits<double>::infinity();
          for (std::size_t e = 0; e < E; ++e) {
            const std::size_t u = out.mesh.edges[e][0];
            const std::size_t v = out.mesh.edges[e][1];
            const std::array<double, 2> emid{
                0.5 * (out.mesh.vertices[u][0] + out.mesh.vertices[v][0]),
                0.5 * (out.mesh.vertices[u][1] + out.mesh.vertices[v][1]),
            };
            const double d = detail::dist2d(mid, emid);
            if (d < min_d) {
              min_d = d;
              near_e = e;
            }
          }
          const std::size_t u = out.mesh.edges[near_e][0];
          const std::size_t v = out.mesh.edges[near_e][1];
          const double ex = out.mesh.vertices[v][0] - out.mesh.vertices[u][0];
          const double ey = out.mesh.vertices[v][1] - out.mesh.vertices[u][1];
          const double elen = std::hypot(ex, ey);
          if (elen > 1e-15) {
            out.flow_cochain[near_e] += (sx * ex + sy * ey) / elen;
          }
        }
      }
    }
  }

  // Count face incidences per edge to tag open-boundary edges and vertices.
  std::vector<std::size_t> edge_face_count(E, 0);
  for (const auto& tri : out.mesh.triangles) {
    edge_face_count[edge_index.at(detail::pack_undirected_edge(tri[0], tri[1]))]++;
    edge_face_count[edge_index.at(detail::pack_undirected_edge(tri[1], tri[2]))]++;
    edge_face_count[edge_index.at(detail::pack_undirected_edge(tri[2], tri[0]))]++;
  }
  std::vector<char> vertex_is_boundary(V, 0);
  for (std::size_t e = 0; e < E; ++e) {
    if (edge_face_count[e] < 2) {
      vertex_is_boundary[out.mesh.edges[e][0]] = 1;
      vertex_is_boundary[out.mesh.edges[e][1]] = 1;
    }
  }

  // 2. Compile directly into a validated, oriented phainein::ir::ManifestComplex.
  out.complex.name = spec.name.empty() ? "classical_dynamics" : spec.name;
  out.complex.domain_tag = "ploke.triangulate.classical_2d";

  for (std::size_t u = 0; u < V; ++u) {
    phainein::ir::Occasion occ;
    occ.id = "v" + std::to_string(u);
    occ.label = "(" + detail::fmt_coord(out.mesh.vertices[u][0]) + "," +
                detail::fmt_coord(out.mesh.vertices[u][1]) + ")";
    occ.kind = "phase_state";
    occ.time = static_cast<double>(out.mesh.unique_to_original[u]);
    occ.locus = occ.label;
    occ.is_boundary = (vertex_is_boundary[u] != 0) || (F == 0);
    (void)out.complex.add_occasion(std::move(occ));
  }

  for (std::size_t e = 0; e < E; ++e) {
    const std::size_t u = out.mesh.edges[e][0];
    const std::size_t v = out.mesh.edges[e][1];
    const double len = detail::dist2d(out.mesh.vertices[u], out.mesh.vertices[v]);
    phainein::ir::WorldlineEdge we;
    we.id = "e" + std::to_string(e);
    we.label = "v" + std::to_string(u) + "->v" + std::to_string(v);
    we.carrier_id = "delaunay_1cell_" + std::to_string(e);
    we.carrier_kind = "delaunay_edge";
    we.tail = u;
    we.head = v;
    we.origin_id = "classical_phase_space";
    we.is_boundary = (edge_face_count[e] < 2);
    we.weight = 1.0 / (1.0 + len);
    we.transport_phase =
        physis::symmetry::wrap_angle(spec.phase_scale * out.flow_cochain[e]);
    (void)out.complex.add_edge(std::move(we));
  }

  out.face_divergences.reserve(F);
  for (std::size_t fi = 0; fi < F; ++fi) {
    const auto& tri = out.mesh.triangles[fi];
    const std::size_t a = tri[0], b = tri[1], c = tri[2];
    const std::array<std::pair<std::size_t, std::size_t>, 3> sides{{
        {a, b},
        {b, c},
        {c, a},
    }};

    morphe::topology::Path bdry;
    bdry.reserve(3);
    for (const auto& [u, v] : sides) {
      const std::size_t e = edge_index.at(detail::pack_undirected_edge(u, v));
      const int sign = (out.mesh.edges[e][0] == u && out.mesh.edges[e][1] == v) ? +1 : -1;
      bdry.push_back({e, sign});
    }

    // Exact Gauss divergence of linear velocity interpolant on CCW triangle (a, b, c):
    //   div_mean = (1 / Area) * sum_{p->q} 0.5 * (v_p + v_q) . (q_y - p_y, p_x - q_x).
    double mean_div = 0.0;
    if (has_velocities && out.mesh.triangle_areas[fi] > 1e-30) {
      double flux_out = 0.0;
      for (const auto& [p_idx, q_idx] : sides) {
        const double mvx = 0.5 * (vertex_vel[p_idx][0] + vertex_vel[q_idx][0]);
        const double mvy = 0.5 * (vertex_vel[p_idx][1] + vertex_vel[q_idx][1]);
        const double nx = out.mesh.vertices[q_idx][1] - out.mesh.vertices[p_idx][1];
        const double ny = out.mesh.vertices[p_idx][0] - out.mesh.vertices[q_idx][0];
        flux_out += mvx * nx + mvy * ny;
      }
      mean_div = flux_out / out.mesh.triangle_areas[fi];
    }
    out.face_divergences.push_back(mean_div);

    const bool is_contracting = has_velocities && (mean_div < -1e-12);
    phainein::ir::RelationalFace rf;
    rf.id = "f" + std::to_string(fi);
    rf.label = "tri(" + std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(c) + ")";
    rf.kind = is_contracting ? phainein::ir::FaceKind::Stabilization : phainein::ir::FaceKind::Coupling;
    rf.base = a;
    rf.boundary = std::move(bdry);
    rf.mechanism = is_contracting ? "contracting_phase_2cell" : "delaunay_alpha_2cell";
    rf.grade = phainein::ir::EpistemicGrade::A;
    rf.standing = phainein::ir::Standing::Clear;
    rf.polarity = phainein::ir::Polarity::Support;
    rf.coupling_weight = 1.0;
    (void)out.complex.attach_face(std::move(rf));

    if (is_contracting) {
      out.contracting_faces++;
    } else {
      out.coupling_faces++;
    }
  }

  // 3-6. Execute live phainein::ir & phainein::rep & Forman Morse pipeline.
  out.diagnostics = out.complex.diagnose();
  const phainein::rep::SpectralHodgeRep hodge_rep(
      phainein::rep::CochainSource::TransportPhase, spec.hodge_tolerance);
  out.hodge = hodge_rep.evaluate(out.complex, std::span<const double>(out.flow_cochain));

  const phainein::rep::GaugeFieldRep gauge_rep(
      phainein::rep::GaugeGroupKind::U1, /*n=*/2, spec.gauge_beta);
  out.gauge = gauge_rep.evaluate(out.complex);

  out.face_vorticities.reserve(out.gauge.faces.size());
  for (const auto& fh : out.gauge.faces) {
    out.face_vorticities.push_back(physis::symmetry::wrap_angle(fh.holonomy_angle));
  }

  out.morse = forman_discrete_morse_2complex(out.complex);

  // 7. Mandatory LossManifest accounting.
  out.loss_manifest.representation_name = "triangulate_classical_dynamics";
  out.loss_manifest.algebraic_target =
      "Oriented 2D Delaunay/alpha-complex phainein::ir::ManifestComplex with U(1) flow gauge field & Hodge decomposition";
  out.loss_manifest.preserved = {
      "planar alpha-complex topology (Betti numbers beta_0, beta_1, beta_2 and Euler characteristic chi)",
      "consistent CCW 2-cell orientation and exact cellular boundary identity d1 d2 = 0",
      "exact orthogonal Gradient + Curl + Harmonic Hodge decomposition of empirical flow 1-cochain",
      "discrete U(1) plaquette vorticity holonomies and Wilson action",
      "exact acyclic Forman discrete Morse inequalities c_k >= beta_k and c0 - c1 + c2 = chi",
      "deterministic SHA-256 structural fixity digest",
  };
  out.loss_manifest.lost = {
      "continuous phase-space measure and sub-mesh geometric curvature between sample points",
      "higher-dimensional ambient phase coordinates beyond the 2D projection",
      "nonlinear vector-field variation within triangles beyond linear trapezoidal projection",
      "unwrapped circulation angles clamped/wrapped into (-pi, pi] in the U(1) gauge representation",
  };
  out.loss_manifest.reversible = false;

  return out;
}

// ============================================================================
// 4. Quantum Dynamical System Triangulation -> ManifestComplex (Modes A & B)
// ============================================================================

enum class QuantumTriangulationMode {
  BandTorus,
  StateCloud,
};

struct QuantumTriangulationReport {
  QuantumTriangulationMode mode = QuantumTriangulationMode::BandTorus;

  phainein::ir::ManifestComplex complex;
  phainein::ir::StructuralDiagnostics diagnostics;
  phainein::rep::GaugeFieldEvaluation gauge;
  phainein::rep::SpectralHodgeEvaluation hodge;
  FormanMorseReport morse;

  // Mode A (Band Torus) fields:
  std::size_t nk1 = 0;
  std::size_t nk2 = 0;
  double min_link_overlap = 1.0;
  std::vector<double> triangle_holonomies;        // wrapped U(1) holonomy angle in (-pi, pi]
  std::vector<double> triangle_berry_curvatures;  // physical Berry curvature Omega_f = -wrap(theta_f)
  double total_berry_flux = 0.0;
  double triangulated_chern_raw = 0.0;
  long long triangulated_chern_integer = 0;
  double chern_quantization_error = 0.0;

  // Mode B (State Cloud) fields:
  DelaunayAlphaResult mesh;
  calx::linalg::Matrix trace_distance_matrix;
  std::vector<std::array<double, 2>> mds_points_2d;
  double mds_variance_explained = 0.0;
  double mds_stress = 0.0;
  std::vector<double> state_purities;
  std::vector<double> state_entropies;
  double mean_purity = 0.0;
  double mean_von_neumann_entropy = 0.0;
  double total_geometric_phase = 0.0;

  phainein::rep::LossManifest loss_manifest;
};

// Mode A: Exact Freudenthal triangulation of an nk1 x nk2 periodic Brillouin/parameter torus T^2.
//   |V| = nk1 * nk2, |E| = 3 * nk1 * nk2, |F| = 2 * nk1 * nk2, chi = 0, beta = (1, 2, 1).
//   Every edge e = (u -> v) carries Pancharatnam-Berry U(1) connection angle
//     theta_e = arg(<psi_u | psi_v>)  and overlap fidelity weight w_e = |<psi_u | psi_v>|.
//   Matching FHS (2005) & ploke::topalg sign convention (A_mu = i <psi | d_mu psi>),
//   each CCW triangle's physical Berry curvature is Omega_f = -wrap_{(-pi, pi]}(theta_f),
//   yielding C_1^Delta = (1 / 2 pi) sum_f Omega_f in Z.
inline QuantumTriangulationReport triangulate_quantum_band_torus(
    std::size_t nk1,
    std::size_t nk2,
    const std::vector<std::vector<Complex>>& states_grid,
    double gauge_beta = 1.0,
    double hodge_tolerance = 1e-9) {
  constexpr std::string_view ctx = "ploke::triangulate::triangulate_quantum_band_torus";
  if (nk1 < 2 || nk2 < 2) {
    throw std::invalid_argument(std::string(ctx) + ": nk1 and nk2 must be >= 2");
  }
  detail::validate_finite(gauge_beta, "gauge_beta", ctx);
  detail::validate_positive_finite(hodge_tolerance, "hodge_tolerance", ctx);

  const std::size_t n_vert = nk1 * nk2;
  if (states_grid.size() != n_vert) {
    throw std::invalid_argument(std::string(ctx) + ": states_grid size must equal nk1 * nk2");
  }
  const std::size_t dim = states_grid[0].size();
  if (dim == 0) {
    throw std::invalid_argument(std::string(ctx) + ": quantum state vectors must be non-empty");
  }

  // Validate & normalize every eigenstate |psi(i, j)>.
  std::vector<std::vector<Complex>> states(n_vert, std::vector<Complex>(dim));
  for (std::size_t idx = 0; idx < n_vert; ++idx) {
    if (states_grid[idx].size() != dim) {
      throw std::invalid_argument(std::string(ctx) + ": non-uniform state vector dimension");
    }
    double nsq = 0.0;
    for (const Complex& z : states_grid[idx]) {
      if (!std::isfinite(z.real()) || !std::isfinite(z.imag())) {
        throw std::invalid_argument(std::string(ctx) + ": non-finite state amplitude");
      }
      nsq += std::norm(z);
    }
    if (nsq <= 1e-24) {
      throw std::invalid_argument(std::string(ctx) + ": zero-norm state vector");
    }
    const double inv_nrm = 1.0 / std::sqrt(nsq);
    for (std::size_t m = 0; m < dim; ++m) {
      states[idx][m] = states_grid[idx][m] * inv_nrm;
    }
  }

  auto vid = [&](std::size_t i, std::size_t j) -> std::size_t {
    return (i % nk1) * nk2 + (j % nk2);
  };
  auto overlap = [&](std::size_t u, std::size_t v) -> Complex {
    Complex s(0.0, 0.0);
    for (std::size_t m = 0; m < dim; ++m) {
      s += std::conj(states[u][m]) * states[v][m];
    }
    return s;
  };

  QuantumTriangulationReport out;
  out.mode = QuantumTriangulationMode::BandTorus;
  out.nk1 = nk1;
  out.nk2 = nk2;
  out.complex.name = "quantum_band_torus_" + std::to_string(nk1) + "x" + std::to_string(nk2);
  out.complex.domain_tag = "ploke.triangulate.quantum_band_torus";

  // 0-cells: momentum / parameter grid sites (i, j) on T^2.
  const double dk1 = 2.0 * std::numbers::pi / static_cast<double>(nk1);
  const double dk2 = 2.0 * std::numbers::pi / static_cast<double>(nk2);
  for (std::size_t i = 0; i < nk1; ++i) {
    for (std::size_t j = 0; j < nk2; ++j) {
      phainein::ir::Occasion occ;
      occ.id = "k_" + std::to_string(i) + "_" + std::to_string(j);
      occ.label = "(" + detail::fmt_coord(static_cast<double>(i) * dk1) + "," +
                  detail::fmt_coord(static_cast<double>(j) * dk2) + ")";
      occ.kind = "bloch_state";
      occ.time = static_cast<double>(vid(i, j));
      occ.locus = occ.label;
      occ.is_boundary = false;  // closed torus has empty boundary
      (void)out.complex.add_occasion(std::move(occ));
    }
  }

  // 1-cells: Freudenthal triangulation edges (3 per site: horizontal, vertical, diagonal).
  //   e_h(i, j) = 3 * vid(i, j) + 0 : (i, j) -> (i+1, j)
  //   e_v(i, j) = 3 * vid(i, j) + 1 : (i, j) -> (i, j+1)
  //   e_d(i, j) = 3 * vid(i, j) + 2 : (i, j) -> (i+1, j+1)
  auto eh_id = [&](std::size_t i, std::size_t j) { return 3 * vid(i, j) + 0; };
  auto ev_id = [&](std::size_t i, std::size_t j) { return 3 * vid(i, j) + 1; };
  auto ed_id = [&](std::size_t i, std::size_t j) { return 3 * vid(i, j) + 2; };

  double min_ov = std::numeric_limits<double>::infinity();
  auto push_link = [&](std::size_t u, std::size_t v, const char* kind_tag) {
    const Complex ov = overlap(u, v);
    const double mag = std::abs(ov);
    min_ov = std::min(min_ov, mag);
    if (mag <= 1e-14) {
      throw std::runtime_error(
          std::string(ctx) + ": vanishing state overlap on Freudenthal torus link (gap closed on grid)");
    }
    phainein::ir::WorldlineEdge we;
    we.id = std::string(kind_tag) + "_" + std::to_string(u) + "_" + std::to_string(v);
    we.label = "v" + std::to_string(u) + "->v" + std::to_string(v);
    we.carrier_id = we.id;
    we.carrier_kind = "berry_link";
    we.tail = u;
    we.head = v;
    we.origin_id = "brillouin_torus";
    we.is_boundary = false;
    we.weight = mag;
    we.transport_phase = std::arg(ov);
    (void)out.complex.add_edge(std::move(we));
  };

  for (std::size_t i = 0; i < nk1; ++i) {
    for (std::size_t j = 0; j < nk2; ++j) {
      const std::size_t p00 = vid(i, j);
      const std::size_t p10 = vid(i + 1, j);
      const std::size_t p01 = vid(i, j + 1);
      const std::size_t p11 = vid(i + 1, j + 1);
      push_link(p00, p10, "eh");
      push_link(p00, p01, "ev");
      push_link(p00, p11, "ed");
    }
  }
  out.min_link_overlap = min_ov;

  // 2-cells: 2 consistently CCW-oriented Freudenthal triangles per square plaquette.
  for (std::size_t i = 0; i < nk1; ++i) {
    for (std::size_t j = 0; j < nk2; ++j) {
      const std::size_t p00 = vid(i, j);

      // Lower CCW triangle: (i,j) -> (i+1,j) -> (i+1,j+1) -> (i,j)
      phainein::ir::RelationalFace f_low;
      f_low.id = "tri_L_" + std::to_string(i) + "_" + std::to_string(j);
      f_low.label = f_low.id;
      f_low.kind = phainein::ir::FaceKind::Coupling;
      f_low.base = p00;
      f_low.boundary = {
          {eh_id(i, j), +1},
          {ev_id(i + 1, j), +1},
          {ed_id(i, j), -1},
      };
      f_low.mechanism = "freudenthal_berry_plaquette";
      f_low.grade = phainein::ir::EpistemicGrade::A;
      f_low.standing = phainein::ir::Standing::Clear;
      f_low.polarity = phainein::ir::Polarity::Support;
      f_low.coupling_weight = 1.0;
      (void)out.complex.attach_face(std::move(f_low));

      // Upper CCW triangle: (i,j) -> (i+1,j+1) -> (i,j+1) -> (i,j)
      phainein::ir::RelationalFace f_up;
      f_up.id = "tri_U_" + std::to_string(i) + "_" + std::to_string(j);
      f_up.label = f_up.id;
      f_up.kind = phainein::ir::FaceKind::Coupling;
      f_up.base = p00;
      f_up.boundary = {
          {ed_id(i, j), +1},
          {eh_id(i, j + 1), -1},
          {ev_id(i, j), -1},
      };
      f_up.mechanism = "freudenthal_berry_plaquette";
      f_up.grade = phainein::ir::EpistemicGrade::A;
      f_up.standing = phainein::ir::Standing::Clear;
      f_up.polarity = phainein::ir::Polarity::Support;
      f_up.coupling_weight = 1.0;
      (void)out.complex.attach_face(std::move(f_up));
    }
  }

  // Run live phainein::ir diagnostics, GaugeFieldRep(U1), SpectralHodgeRep, and Forman Morse.
  out.diagnostics = out.complex.diagnose();

  const phainein::rep::GaugeFieldRep gauge_rep(
      phainein::rep::GaugeGroupKind::U1, /*n=*/2, gauge_beta);
  out.gauge = gauge_rep.evaluate(out.complex);

  const phainein::rep::SpectralHodgeRep hodge_rep(
      phainein::rep::CochainSource::TransportPhase, hodge_tolerance);
  out.hodge = hodge_rep.evaluate(out.complex);

  out.morse = forman_discrete_morse_2complex(out.complex);

  // Triangulated Berry curvature and first Chern number directly from GaugeFieldRep U(1) holonomies.
  out.triangle_holonomies.reserve(out.gauge.faces.size());
  out.triangle_berry_curvatures.reserve(out.gauge.faces.size());
  double flux_sum = 0.0;
  double hol_sum = 0.0;
  for (const auto& fh : out.gauge.faces) {
    const double wrapped_hol = physis::symmetry::wrap_angle(fh.holonomy_angle);
    const double omega_f = -wrapped_hol;  // aligns with Berry curvature A_mu = i <psi|d_mu psi>
    out.triangle_holonomies.push_back(wrapped_hol);
    out.triangle_berry_curvatures.push_back(omega_f);
    hol_sum += wrapped_hol;
    flux_sum += omega_f;
  }

  out.total_geometric_phase = hol_sum;
  out.total_berry_flux = flux_sum;
  out.triangulated_chern_raw = flux_sum / (2.0 * std::numbers::pi);
  out.triangulated_chern_integer = static_cast<long long>(std::llround(out.triangulated_chern_raw));
  out.chern_quantization_error =
      std::fabs(out.triangulated_chern_raw - static_cast<double>(out.triangulated_chern_integer));

  out.loss_manifest.representation_name = "triangulate_quantum_band_torus";
  out.loss_manifest.algebraic_target =
      "Freudenthal-triangulated Brillouin torus T^2 phainein::ir::ManifestComplex with U(1) Pancharatnam-Berry gauge field -> C_1 in Z";
  out.loss_manifest.preserved = {
      "exact torus cellular topology (|V|=N1*N2, |E|=3*N1*N2, |F|=2*N1*N2, chi=0, beta=(1,2,1))",
      "exact local U(1) Bloch gauge invariance of every triangle Berry curvature, Wilson action S[U], and Chern integer C_1",
      "exact discrete Bianchi quantization of triangulated Chern number matching momentum-space FHS Chern",
      "exact cellular Hodge Laplacians L0, L1, L2 with harmonic dimensions (1, 2, 1)",
      "exact optimal Forman discrete Morse critical cell counts c=(1, 2, 1) and acyclicity",
  };
  out.loss_manifest.lost = {
      "energy dispersion E(k) and individual local Bloch phase gauge choices",
      "real-valued 1-cochain Hodge decomposition sees 2*pi branch-cut gauge transitions (whereas U(1) plaquette holonomies are strictly invariant)",
      "sub-plaquette Berry curvature features when grid spacing exceeds inverse spectral gap",
  };
  out.loss_manifest.reversible = false;

  return out;
}

// Mode A convenience wrapper for the Qi-Wu-Zhang (2006) 2-band Chern insulator on an nk x nk torus.
inline QuantumTriangulationReport triangulate_qwz_torus(
    std::size_t nk,
    double mass_m,
    double gauge_beta = 1.0,
    double hodge_tolerance = 1e-9) {
  const auto model = ploke::topalg::qwz_chern_model(nk, mass_m);
  auto rep = triangulate_quantum_band_torus(nk, nk, model.lower_band_states, gauge_beta, hodge_tolerance);
  rep.complex.name = "qwz_band_torus_nk" + std::to_string(nk) + "_m" + detail::fmt_coord(mass_m);
  rep.diagnostics = rep.complex.diagnose();
  return rep;
}

// Mode B: Open quantum state-cloud triangulation from density matrices {rho_0, ..., rho_{m-1}}.
//   1. Exact trace-distance matrix D_{ab} = (1/2) Tr |rho_a - rho_b|.
//   2. Exact Classical MDS 2D embedding via top-2 eigenpairs of double-centered Gram matrix B.
//   3. 2D Bowyer-Watson Delaunay + optional alpha-complex pruning (`alpha_radius > 0`).
//   4. Square-root operators sqrt(rho_u) via `ploke::opalg::matrix_function_hermitian`, fidelity
//      weights w_e = Re Tr(sqrt(rho_u) sqrt(rho_v)), and max-fidelity spanning-tree Uhlmann
//      parallel-transport purifications W_u = sqrt(rho_u) V_u giving exact Uhlmann / Pancharatnam-
//      Berry U(1) edge angles theta_e = arg Tr(W_u^dag W_v) (yielding exact solid-angle holonomy
//      Omega/2 on Bloch-sphere triangles and smooth decoherence damping on mixed Lindblad orbits!).
//   5. Compiles directly into phainein::ir::ManifestComplex and runs full diagnostic/rep suite.
inline QuantumTriangulationReport triangulate_quantum_state_cloud(
    const std::vector<Operator>& density_matrices,
    double alpha_radius = 0.0,
    double gauge_beta = 1.0,
    double hodge_tolerance = 1e-9) {
  constexpr std::string_view ctx = "ploke::triangulate::triangulate_quantum_state_cloud";
  if (density_matrices.empty()) {
    throw std::invalid_argument(std::string(ctx) + ": density_matrices must be non-empty");
  }
  detail::validate_finite(alpha_radius, "alpha_radius", ctx);
  if (alpha_radius < 0.0) {
    throw std::invalid_argument(std::string(ctx) + ": alpha_radius must be >= 0");
  }
  detail::validate_finite(gauge_beta, "gauge_beta", ctx);
  detail::validate_positive_finite(hodge_tolerance, "hodge_tolerance", ctx);

  const std::size_t m = density_matrices.size();
  const std::size_t d = density_matrices[0].n;
  std::vector<Operator> clean_rhos;
  clean_rhos.reserve(m);
  for (std::size_t i = 0; i < m; ++i) {
    if (density_matrices[i].n != d) {
      throw std::invalid_argument(std::string(ctx) + ": density matrices must share the same dimension");
    }
    (void)detail::validate_density_matrix(density_matrices[i], ctx);
    clean_rhos.push_back(ploke::opalg::hermitian_part(density_matrices[i]));
  }

  QuantumTriangulationReport out;
  out.mode = QuantumTriangulationMode::StateCloud;

  // 1. Exact pairwise trace-distance matrix D_{ab} = (1/2) Tr |rho_a - rho_b|.
  out.trace_distance_matrix = calx::linalg::Matrix(m);
  for (std::size_t a = 0; a < m; ++a) {
    out.trace_distance_matrix(a, a) = 0.0;
    for (std::size_t b = a + 1; b < m; ++b) {
      const Operator diff = ploke::opalg::hermitian_part(clean_rhos[a] - clean_rhos[b]);
      const auto eig = ploke::opalg::hermitian_eigen(diff);
      double sum_abs = 0.0;
      for (double lam : eig.eigenvalues) sum_abs += std::fabs(lam);
      const double dist = 0.5 * sum_abs;
      out.trace_distance_matrix(a, b) = dist;
      out.trace_distance_matrix(b, a) = dist;
    }
  }

  // 2. Exact Classical Multidimensional Scaling (MDS) into R^2 via calx::linalg::symmetric_eigen.
  out.mds_points_2d.assign(m, {0.0, 0.0});
  if (m == 1) {
    out.mds_variance_explained = 1.0;
  } else if (m >= 2) {
    std::vector<double> row_mean(m, 0.0);
    double grand_mean = 0.0;
    for (std::size_t a = 0; a < m; ++a) {
      double s = 0.0;
      for (std::size_t b = 0; b < m; ++b) {
        const double dij = out.trace_distance_matrix(a, b);
        s += dij * dij;
      }
      row_mean[a] = s / static_cast<double>(m);
      grand_mean += row_mean[a];
    }
    grand_mean /= static_cast<double>(m);

    calx::linalg::Matrix B(m);
    for (std::size_t a = 0; a < m; ++a) {
      for (std::size_t b = a; b < m; ++b) {
        const double dij = out.trace_distance_matrix(a, b);
        const double val = -0.5 * (dij * dij - row_mean[a] - row_mean[b] + grand_mean);
        B(a, b) = val;
        B(b, a) = val;
      }
    }

    const auto mds_eig = calx::linalg::symmetric_eigen(B);  // ascending eigenvalues
    double pos_sum = 0.0;
    for (double lam : mds_eig.values) {
      if (lam > 0.0) pos_sum += lam;
    }

    const std::size_t idx1 = m - 1;
    const double lam1 = std::max(0.0, mds_eig.values[idx1]);
    const double lam2 = (m >= 2) ? std::max(0.0, mds_eig.values[m - 2]) : 0.0;
    out.mds_variance_explained = (pos_sum > 0.0) ? ((lam1 + lam2) / pos_sum) : 1.0;

    auto extract_signed_axis = [&](std::size_t col, double lam) -> std::vector<double> {
      std::vector<double> coords(m, 0.0);
      if (lam <= 1e-15) return coords;
      double sign = 1.0;
      for (std::size_t a = 0; a < m; ++a) {
        const double v = mds_eig.vectors(a, col);
        if (std::fabs(v) > 1e-12) {
          sign = (v < 0.0) ? -1.0 : 1.0;
          break;
        }
      }
      const double scale = sign * std::sqrt(lam);
      for (std::size_t a = 0; a < m; ++a) {
        coords[a] = scale * mds_eig.vectors(a, col);
      }
      return coords;
    };

    const auto xs = extract_signed_axis(idx1, lam1);
    const auto ys = extract_signed_axis(m - 2, lam2);
    for (std::size_t a = 0; a < m; ++a) {
      out.mds_points_2d[a] = {xs[a], ys[a]};
    }

    double num_stress = 0.0, den_stress = 0.0;
    for (std::size_t a = 0; a < m; ++a) {
      for (std::size_t b = a + 1; b < m; ++b) {
        const double d_true = out.trace_distance_matrix(a, b);
        const double d_emb = detail::dist2d(out.mds_points_2d[a], out.mds_points_2d[b]);
        const double err = d_emb - d_true;
        num_stress += err * err;
        den_stress += d_true * d_true;
      }
    }
    out.mds_stress = (den_stress > 0.0) ? std::sqrt(num_stress / den_stress) : 0.0;
  }

  // 3. Triangulate the 2D MDS embedding with Bowyer-Watson Delaunay + optional alpha pruning.
  out.mesh = delaunay_alpha_triangulate_2d(out.mds_points_2d, alpha_radius);
  const std::size_t V = out.mesh.vertices.size();
  const std::size_t E = out.mesh.edges.size();
  const std::size_t F = out.mesh.triangles.size();

  // Compute sqrt(rho_u) via ploke::opalg::matrix_function_hermitian, purity, and von Neumann entropy.
  std::vector<Operator> rhos_u;
  std::vector<Operator> sqrt_rhos;
  rhos_u.reserve(V);
  sqrt_rhos.reserve(V);
  out.state_purities.reserve(V);
  out.state_entropies.reserve(V);
  double sum_purity = 0.0, sum_entropy = 0.0;

  for (std::size_t u = 0; u < V; ++u) {
    const Operator& rho = clean_rhos[out.mesh.unique_to_original[u]];
    rhos_u.push_back(rho);
    sqrt_rhos.push_back(ploke::opalg::matrix_function_hermitian(
        rho, [](double lam) { return std::sqrt(std::max(0.0, lam)); }, 1e-8));
    const double pur = physis::quantum::purity(rho);
    const double ent = ploke::opalg::von_neumann_entropy(rho, 1e-8);
    out.state_purities.push_back(pur);
    out.state_entropies.push_back(ent);
    sum_purity += pur;
    sum_entropy += ent;
  }
  out.mean_purity = V > 0 ? (sum_purity / static_cast<double>(V)) : 0.0;
  out.mean_von_neumann_entropy = V > 0 ? (sum_entropy / static_cast<double>(V)) : 0.0;

  // 4. Compute exact affinity weights w_e = Re Tr(sqrt(rho_u) sqrt(rho_v)) and max-fidelity
  //    spanning-tree Uhlmann parallel-transport purifications W_u = sqrt(rho_u) V_u.
  std::vector<double> edge_weights(E, 0.0);
  std::vector<std::vector<std::pair<std::size_t, std::size_t>>> adj(V);
  std::unordered_map<std::uint64_t, std::size_t> edge_index;
  edge_index.reserve(E * 2 + 1);

  for (std::size_t e = 0; e < E; ++e) {
    const std::size_t u = out.mesh.edges[e][0];
    const std::size_t v = out.mesh.edges[e][1];
    edge_index[detail::pack_undirected_edge(u, v)] = e;
    const double w = std::max(0.0, physis::quantum::trace(sqrt_rhos[u] * sqrt_rhos[v]).real());
    edge_weights[e] = w;
    adj[u].emplace_back(v, e);
    adj[v].emplace_back(u, e);
  }

  std::vector<Operator> purifications(V);
  std::vector<char> transported(V, 0);
  for (std::size_t root = 0; root < V; ++root) {
    if (transported[root]) continue;
    transported[root] = 1;
    purifications[root] = sqrt_rhos[root];

    // Prim maximum-fidelity spanning tree so parallel transport avoids low-overlap edges.
    using QItem = std::pair<double, std::pair<std::size_t, std::size_t>>;  // (weight, (parent, child))
    std::priority_queue<QItem> pq;
    for (const auto& [nb, e] : adj[root]) {
      pq.push({edge_weights[e], {root, nb}});
    }
    while (!pq.empty()) {
      const auto top = pq.top();
      pq.pop();
      const std::size_t parent = top.second.first;
      const std::size_t child = top.second.second;
      if (transported[child]) continue;
      transported[child] = 1;
      purifications[child] =
          detail::uhlmann_parallel_transport_amplitude(purifications[parent], sqrt_rhos[child]);
      for (const auto& [nb, e] : adj[child]) {
        if (!transported[nb]) {
          pq.push({edge_weights[e], {child, nb}});
        }
      }
    }
  }

  // Count face incidences per edge to identify boundary cells.
  std::vector<std::size_t> edge_face_count(E, 0);
  for (const auto& tri : out.mesh.triangles) {
    edge_face_count[edge_index.at(detail::pack_undirected_edge(tri[0], tri[1]))]++;
    edge_face_count[edge_index.at(detail::pack_undirected_edge(tri[1], tri[2]))]++;
    edge_face_count[edge_index.at(detail::pack_undirected_edge(tri[2], tri[0]))]++;
  }
  std::vector<char> vertex_is_boundary(V, 0);
  for (std::size_t e = 0; e < E; ++e) {
    if (edge_face_count[e] < 2) {
      vertex_is_boundary[out.mesh.edges[e][0]] = 1;
      vertex_is_boundary[out.mesh.edges[e][1]] = 1;
    }
  }

  // 5. Compile directly into phainein::ir::ManifestComplex.
  out.complex.name = "quantum_state_cloud_" + std::to_string(V);
  out.complex.domain_tag = "ploke.triangulate.quantum_state_cloud";

  for (std::size_t u = 0; u < V; ++u) {
    phainein::ir::Occasion occ;
    occ.id = "rho_" + std::to_string(u);
    occ.label = "mds(" + detail::fmt_coord(out.mesh.vertices[u][0]) + "," +
                detail::fmt_coord(out.mesh.vertices[u][1]) + ")_P=" +
                detail::fmt_coord(out.state_purities[u]);
    occ.kind = "quantum_state";
    occ.time = static_cast<double>(out.mesh.unique_to_original[u]);
    occ.locus = "(" + detail::fmt_coord(out.mesh.vertices[u][0]) + "," +
                detail::fmt_coord(out.mesh.vertices[u][1]) + ")";
    occ.is_boundary = (vertex_is_boundary[u] != 0) || (F == 0);
    (void)out.complex.add_occasion(std::move(occ));
  }

  double min_ov = E > 0 ? std::numeric_limits<double>::infinity() : 1.0;
  for (std::size_t e = 0; e < E; ++e) {
    const std::size_t u = out.mesh.edges[e][0];
    const std::size_t v = out.mesh.edges[e][1];
    const Complex uhlmann_ov =
        physis::quantum::trace(physis::quantum::dagger(purifications[u]) * purifications[v]);
    const double uhlmann_mag = std::abs(uhlmann_ov);
    min_ov = std::min(min_ov, uhlmann_mag);
    const double phase = (uhlmann_mag > 1e-14) ? std::arg(uhlmann_ov) : 0.0;

    phainein::ir::WorldlineEdge we;
    we.id = "qedge_" + std::to_string(e);
    we.label = "rho_" + std::to_string(u) + "->rho_" + std::to_string(v);
    we.carrier_id = we.id;
    we.carrier_kind = "uhlmann_link";
    we.tail = u;
    we.head = v;
    we.origin_id = "quantum_state_manifold";
    we.is_boundary = (edge_face_count[e] < 2);
    we.weight = edge_weights[e];
    we.transport_phase = phase;
    (void)out.complex.add_edge(std::move(we));
  }
  out.min_link_overlap = min_ov;

  for (std::size_t fi = 0; fi < F; ++fi) {
    const auto& tri = out.mesh.triangles[fi];
    const std::size_t a = tri[0], b = tri[1], c = tri[2];
    const std::array<std::pair<std::size_t, std::size_t>, 3> sides{{
        {a, b},
        {b, c},
        {c, a},
    }};
    morphe::topology::Path bdry;
    bdry.reserve(3);
    for (const auto& [u, v] : sides) {
      const std::size_t e = edge_index.at(detail::pack_undirected_edge(u, v));
      const int sign = (out.mesh.edges[e][0] == u && out.mesh.edges[e][1] == v) ? +1 : -1;
      bdry.push_back({e, sign});
    }
    phainein::ir::RelationalFace rf;
    rf.id = "qtri_" + std::to_string(fi);
    rf.label = "qtri(" + std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(c) + ")";
    rf.kind = phainein::ir::FaceKind::Coupling;
    rf.base = a;
    rf.boundary = std::move(bdry);
    rf.mechanism = "uhlmann_pancharatnam_2cell";
    rf.grade = phainein::ir::EpistemicGrade::A;
    rf.standing = phainein::ir::Standing::Clear;
    rf.polarity = phainein::ir::Polarity::Support;
    rf.coupling_weight = 1.0;
    (void)out.complex.attach_face(std::move(rf));
  }

  // 6. Execute live phainein::ir diagnostics, GaugeFieldRep(U1), SpectralHodgeRep, and Forman Morse.
  out.diagnostics = out.complex.diagnose();

  const phainein::rep::GaugeFieldRep gauge_rep(
      phainein::rep::GaugeGroupKind::U1, /*n=*/2, gauge_beta);
  out.gauge = gauge_rep.evaluate(out.complex);

  const phainein::rep::SpectralHodgeRep hodge_rep(
      phainein::rep::CochainSource::TransportPhase, hodge_tolerance);
  out.hodge = hodge_rep.evaluate(out.complex);

  out.morse = forman_discrete_morse_2complex(out.complex);

  out.triangle_holonomies.reserve(out.gauge.faces.size());
  out.triangle_berry_curvatures.reserve(out.gauge.faces.size());
  double hol_sum = 0.0;
  for (const auto& fh : out.gauge.faces) {
    const double wrapped = physis::symmetry::wrap_angle(fh.holonomy_angle);
    out.triangle_holonomies.push_back(wrapped);
    out.triangle_berry_curvatures.push_back(-wrapped);
    hol_sum += wrapped;
  }
  out.total_geometric_phase = hol_sum;
  out.total_berry_flux = -hol_sum;
  out.triangulated_chern_raw = out.total_berry_flux / (2.0 * std::numbers::pi);
  out.triangulated_chern_integer = static_cast<long long>(std::llround(out.triangulated_chern_raw));
  out.chern_quantization_error =
      std::fabs(out.triangulated_chern_raw - static_cast<double>(out.triangulated_chern_integer));

  out.loss_manifest.representation_name = "triangulate_quantum_state_cloud";
  out.loss_manifest.algebraic_target =
      "Trace-distance Classical MDS 2D Delaunay/alpha phainein::ir::ManifestComplex with Uhlmann/Pancharatnam U(1) gauge holonomy";
  out.loss_manifest.preserved = {
      "exact pairwise trace distances D_{ab} = (1/2) Tr |rho_a - rho_b| up to top-2 MDS projection",
      "exact quantum affinity weights Re Tr(sqrt(rho_u) sqrt(rho_v))",
      "exact Pancharatnam-Berry solid-angle holonomy Omega/2 on pure-state spherical triangles",
      "Uhlmann parallel-transport geometric holonomy with smooth decoherence suppression on mixed states",
      "exact cellular Hodge Laplacians, U(1) Wilson action, and acyclic Forman discrete Morse inequalities",
  };
  out.loss_manifest.lost = {
      "state-space dimensions beyond the top-2 Classical MDS principal axes (quantified by mds_stress)",
      "non-Abelian U(d) mixed-state Uhlmann holonomy components beyond the projected U(1) trace phase",
      "local operator observables orthogonal to the sampled density-matrix ensemble",
  };
  out.loss_manifest.reversible = false;

  return out;
}

// Unified specification & dispatcher for `triangulate_quantum_dynamics`.
struct QuantumDynamicsSpec {
  QuantumTriangulationMode mode = QuantumTriangulationMode::BandTorus;
  std::size_t nk1 = 0;
  std::size_t nk2 = 0;
  std::vector<std::vector<Complex>> states_grid;
  std::vector<Operator> density_matrices;
  double alpha_radius = 0.0;
  double gauge_beta = 1.0;
  double hodge_tolerance = 1e-9;
};

inline QuantumTriangulationReport triangulate_quantum_dynamics(
    const QuantumDynamicsSpec& spec) {
  switch (spec.mode) {
    case QuantumTriangulationMode::BandTorus:
      return triangulate_quantum_band_torus(
          spec.nk1, spec.nk2, spec.states_grid, spec.gauge_beta, spec.hodge_tolerance);
    case QuantumTriangulationMode::StateCloud:
      return triangulate_quantum_state_cloud(
          spec.density_matrices, spec.alpha_radius, spec.gauge_beta, spec.hodge_tolerance);
  }
  throw std::invalid_argument("ploke::triangulate::triangulate_quantum_dynamics: unknown mode");
}

}  // namespace ploke::triangulate
