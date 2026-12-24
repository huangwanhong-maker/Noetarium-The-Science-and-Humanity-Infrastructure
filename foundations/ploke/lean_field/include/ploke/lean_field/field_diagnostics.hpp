// Paper 2 Engine: Physical, Dynamical, Geometrical, & Topological Features
// of Field-Represented Lean (ploke::lean_field, ADR 0219).
//
// Pure header-only ISO C++20; zero file, network, or stdout I/O; 100% deterministic.
// Uses pure ISO C++20 exact 128-bit integer arithmetic (zero compiler-extension warnings).
//
// Provides:
//   - Pure ISO C++20 exact 128-bit signed integer (Int128) & Smith Normal Form
//     computing exact Betti numbers beta_0, beta_1, beta_2 and integral torsion Tor(H_1)
//   - Cyclic symmetric Jacobi eigensolver & discrete Hodge Laplacians L_0, L_1, L_2
//   - Cellular sheaf cohomology H^0(K; F), H^1(K; F) and sheaf Laplacian L_0(F) = d0^T d0
//     diagnosing frustrated typeclass diamonds & incompatible coercion cycles
//   - 2-complex Forman-Ricci curvature & discrete Bakry-Emery curvature K_inf(x)
//   - Squier-Anick H_3 homotopy resolution separating convergent FDT from non-FDT
//   - Free-energy proof-basin solver F = <S> - T H (tropical vs finite-T survival gain)
//   - Linear-response susceptibility chi(lambda), correlation length xi(lambda),
//     proof attractors & bifurcations, and non-normal Kreiss constant / transient growth

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/expm.hpp>
#include <ploke/lean_field/gft_fock_compiler.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace ploke::lean_field {

// ============================================================================
// 1. Pure ISO C++20 Exact 128-Bit Signed Integer & Smith Normal Form
// ============================================================================

struct UInt128 {
  std::uint64_t lo = 0U;
  std::uint64_t hi = 0U;

  constexpr UInt128() = default;
  constexpr UInt128(std::uint64_t low, std::uint64_t high = 0U) : lo(low), hi(high) {}

  constexpr bool is_zero() const { return lo == 0U && hi == 0U; }

  constexpr bool operator==(const UInt128& o) const { return lo == o.lo && hi == o.hi; }
  constexpr bool operator!=(const UInt128& o) const { return !(*this == o); }
  constexpr bool operator<(const UInt128& o) const {
    return (hi < o.hi) || (hi == o.hi && lo < o.lo);
  }
  constexpr bool operator<=(const UInt128& o) const { return !(o < *this); }
  constexpr bool operator>(const UInt128& o) const { return o < *this; }
  constexpr bool operator>=(const UInt128& o) const { return !(*this < o); }

  static constexpr UInt128 add(UInt128 a, UInt128 b) {
    const std::uint64_t low = a.lo + b.lo;
    const std::uint64_t carry = (low < a.lo) ? 1U : 0U;
    return {low, a.hi + b.hi + carry};
  }

  static constexpr UInt128 sub(UInt128 a, UInt128 b) {
    const std::uint64_t low = a.lo - b.lo;
    const std::uint64_t borrow = (a.lo < b.lo) ? 1U : 0U;
    return {low, a.hi - b.hi - borrow};
  }

  static constexpr UInt128 mul64(std::uint64_t x, std::uint64_t y) {
    const std::uint64_t x0 = x & 0xFFFFFFFFULL;
    const std::uint64_t x1 = x >> 32U;
    const std::uint64_t y0 = y & 0xFFFFFFFFULL;
    const std::uint64_t y1 = y >> 32U;

    const std::uint64_t p00 = x0 * y0;
    const std::uint64_t p01 = x0 * y1;
    const std::uint64_t p10 = x1 * y0;
    const std::uint64_t p11 = x1 * y1;

    const std::uint64_t mid1 = (p00 >> 32U) + (p01 & 0xFFFFFFFFULL) + (p10 & 0xFFFFFFFFULL);
    const std::uint64_t lo_res = (p00 & 0xFFFFFFFFULL) | (mid1 << 32U);
    const std::uint64_t hi_res = p11 + (p01 >> 32U) + (p10 >> 32U) + (mid1 >> 32U);
    return {lo_res, hi_res};
  }

  static constexpr UInt128 mul(UInt128 a, UInt128 b) {
    UInt128 p = mul64(a.lo, b.lo);
    p.hi += a.lo * b.hi + a.hi * b.lo;
    return p;
  }

  static constexpr std::pair<UInt128, UInt128> divmod(UInt128 num, UInt128 den) {
    if (den.is_zero()) return {{0U, 0U}, {0U, 0U}};
    if (num < den) return {{0U, 0U}, num};
    if (den.hi == 0U && num.hi == 0U) {
      return {{num.lo / den.lo, 0U}, {num.lo % den.lo, 0U}};
    }
    UInt128 q{0U, 0U};
    UInt128 r{0U, 0U};
    for (int bit = 127; bit >= 0; --bit) {
      // r <<= 1
      r.hi = (r.hi << 1U) | (r.lo >> 63U);
      r.lo <<= 1U;
      const std::uint64_t bval = (bit >= 64) ? ((num.hi >> static_cast<unsigned>(bit - 64)) & 1ULL)
                                             : ((num.lo >> static_cast<unsigned>(bit)) & 1ULL);
      r.lo |= bval;
      if (r >= den) {
        r = sub(r, den);
        if (bit >= 64) {
          q.hi |= (1ULL << static_cast<unsigned>(bit - 64));
        } else {
          q.lo |= (1ULL << static_cast<unsigned>(bit));
        }
      }
    }
    return {q, r};
  }
};

struct Int128 {
  UInt128 mag;
  bool neg = false;

  constexpr Int128() = default;
  constexpr Int128(std::int64_t v) {
    if (v < 0) {
      neg = true;
      // Avoid UB on INT64_MIN.
      mag = UInt128(static_cast<std::uint64_t>(-(v + 1)) + 1ULL, 0U);
    } else {
      neg = false;
      mag = UInt128(static_cast<std::uint64_t>(v), 0U);
    }
    canonicalize();
  }
  constexpr Int128(UInt128 m, bool is_neg) : mag(m), neg(is_neg) { canonicalize(); }

  constexpr void canonicalize() {
    if (mag.is_zero()) neg = false;
  }

  constexpr bool is_zero() const { return mag.is_zero(); }
  constexpr Int128 abs() const { return Int128(mag, false); }
  constexpr Int128 operator-() const { return Int128(mag, !neg); }

  constexpr bool operator==(const Int128& o) const { return neg == o.neg && mag == o.mag; }
  constexpr bool operator!=(const Int128& o) const { return !(*this == o); }
  constexpr bool operator<(const Int128& o) const {
    if (neg != o.neg) return neg;
    return neg ? (o.mag < mag) : (mag < o.mag);
  }
  constexpr bool operator<=(const Int128& o) const { return !(o < *this); }
  constexpr bool operator>(const Int128& o) const { return o < *this; }
  constexpr bool operator>=(const Int128& o) const { return !(*this < o); }

  constexpr Int128 operator+(const Int128& o) const {
    if (neg == o.neg) return Int128(UInt128::add(mag, o.mag), neg);
    if (mag >= o.mag) return Int128(UInt128::sub(mag, o.mag), neg);
    return Int128(UInt128::sub(o.mag, mag), o.neg);
  }

  constexpr Int128 operator-(const Int128& o) const { return *this + (-o); }

  constexpr Int128 operator*(const Int128& o) const {
    return Int128(UInt128::mul(mag, o.mag), neg != o.neg);
  }

  constexpr Int128 operator/(const Int128& o) const {
    auto [q, r] = UInt128::divmod(mag, o.mag);
    (void)r;
    return Int128(q, neg != o.neg);
  }

  constexpr Int128 operator%(const Int128& o) const {
    auto [q, r] = UInt128::divmod(mag, o.mag);
    (void)q;
    return Int128(r, neg);
  }

  constexpr Int128& operator+=(const Int128& o) {
    *this = *this + o;
    return *this;
  }
  constexpr Int128& operator-=(const Int128& o) {
    *this = *this - o;
    return *this;
  }

  constexpr std::int64_t to_int64() const {
    if (neg) return -static_cast<std::int64_t>(mag.lo);
    return static_cast<std::int64_t>(mag.lo);
  }

  double to_double() const {
    const double val = static_cast<double>(mag.hi) * 18446744073709551616.0 +
                       static_cast<double>(mag.lo);
    return neg ? -val : val;
  }
};

struct SmithNormalFormResult {
  std::vector<Int128> invariant_factors;  // d_1 | d_2 | ... | d_r, all strictly positive
  std::size_t rank = 0U;
  std::vector<std::int64_t> torsion_factors;  // all d_i > 1
  bool divisibility_verified = true;
};

inline SmithNormalFormResult smith_normal_form(const IntMatrix& A) {
  SmithNormalFormResult res;
  const std::size_t m = A.size();
  const std::size_t n = (m > 0U) ? A[0].size() : 0U;
  if (m == 0U || n == 0U) return res;

  std::vector<std::vector<Int128>> D(m, std::vector<Int128>(n));
  for (std::size_t i = 0U; i < m; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      D[i][j] = Int128(A[i][j]);
    }
  }

  auto swap_rows = [&](std::size_t r1, std::size_t r2) {
    if (r1 != r2) std::swap(D[r1], D[r2]);
  };
  auto swap_cols = [&](std::size_t c1, std::size_t c2) {
    if (c1 == c2) return;
    for (std::size_t r = 0U; r < m; ++r) std::swap(D[r][c1], D[r][c2]);
  };
  auto negate_row = [&](std::size_t r) {
    for (std::size_t c = 0U; c < n; ++c) D[r][c] = -D[r][c];
  };
  auto add_row_mult = [&](std::size_t dst, std::size_t src, const Int128& mult) {
    if (mult.is_zero()) return;
    for (std::size_t c = 0U; c < n; ++c) {
      if (!D[src][c].is_zero()) D[dst][c] += mult * D[src][c];
    }
  };
  auto add_col_mult = [&](std::size_t dst, std::size_t src, const Int128& mult) {
    if (mult.is_zero()) return;
    for (std::size_t r = 0U; r < m; ++r) {
      if (!D[r][src].is_zero()) D[r][dst] += mult * D[r][src];
    }
  };

  std::size_t k = 0U;
  while (k < m && k < n) {
    // Choose entry of smallest positive absolute value in active submatrix [k..m-1] x [k..n-1].
    bool found = false;
    std::size_t best_r = k;
    std::size_t best_c = k;
    UInt128 best_abs{0U, 0U};
    for (std::size_t i = k; i < m; ++i) {
      for (std::size_t j = k; j < n; ++j) {
        if (D[i][j].is_zero()) continue;
        if (!found || D[i][j].mag < best_abs) {
          found = true;
          best_abs = D[i][j].mag;
          best_r = i;
          best_c = j;
        }
      }
    }
    if (!found) break;

    swap_rows(k, best_r);
    swap_cols(k, best_c);
    if (D[k][k].neg) negate_row(k);

    for (;;) {
      bool changed = false;

      // Eliminate column k below row k.
      for (std::size_t i = k + 1U; i < m; ++i) {
        if (D[i][k].is_zero()) continue;
        const Int128 q = D[i][k] / D[k][k];
        add_row_mult(i, k, -q);
        if (!D[i][k].is_zero()) {
          swap_rows(k, i);
          if (D[k][k].neg) negate_row(k);
          changed = true;
          break;
        }
      }
      if (changed) continue;

      // Eliminate row k to the right of column k.
      for (std::size_t j = k + 1U; j < n; ++j) {
        if (D[k][j].is_zero()) continue;
        const Int128 q = D[k][j] / D[k][k];
        add_col_mult(j, k, -q);
        if (!D[k][j].is_zero()) {
          swap_cols(k, j);
          if (D[k][k].neg) negate_row(k);
          changed = true;
          break;
        }
      }
      if (changed) continue;

      // Enforce divisibility: D[k][k] must divide every entry D[i][j] (i > k, j > k).
      bool found_nondiv = false;
      for (std::size_t i = k + 1U; i < m && !found_nondiv; ++i) {
        for (std::size_t j = k + 1U; j < n; ++j) {
          if (!D[i][j].is_zero() && !(D[i][j] % D[k][k]).is_zero()) {
            add_row_mult(k, i, Int128(1));
            found_nondiv = true;
            changed = true;
            break;
          }
        }
      }
      if (!changed) break;
    }

    if (D[k][k].neg) negate_row(k);
    res.invariant_factors.push_back(D[k][k]);
    if (D[k][k] > Int128(1)) {
      res.torsion_factors.push_back(D[k][k].to_int64());
    }
    ++k;
  }

  res.rank = res.invariant_factors.size();
  for (std::size_t i = 1U; i < res.invariant_factors.size(); ++i) {
    if (!(res.invariant_factors[i] % res.invariant_factors[i - 1U]).is_zero()) {
      res.divisibility_verified = false;
    }
  }
  return res;
}

struct IntegralHomologyReport {
  std::size_t beta_0 = 0U;
  std::size_t beta_1 = 0U;
  std::size_t beta_2 = 0U;
  std::vector<std::int64_t> torsion_h1;
  std::size_t rank_d1 = 0U;
  std::size_t rank_d2 = 0U;
  std::int64_t euler_cells = 0;
  std::int64_t euler_betti = 0;
  std::int64_t boundary_sq_err = 0;
};

inline IntegralHomologyReport compute_integral_homology(const ProofTwoComplex& K) {
  IntegralHomologyReport rep;
  rep.boundary_sq_err = verify_boundary_squared_zero(K);
  const SmithNormalFormResult snf1 = smith_normal_form(boundary_matrix_1(K));
  const SmithNormalFormResult snf2 = smith_normal_form(boundary_matrix_2(K));
  rep.rank_d1 = snf1.rank;
  rep.rank_d2 = snf2.rank;
  rep.beta_0 = K.vertices.size() - snf1.rank;
  rep.beta_1 = K.edges.size() - snf1.rank - snf2.rank;
  rep.beta_2 = K.faces.size() - snf2.rank;
  rep.torsion_h1 = snf2.torsion_factors;
  rep.euler_cells = K.euler_characteristic();
  rep.euler_betti = static_cast<std::int64_t>(rep.beta_0) -
                    static_cast<std::int64_t>(rep.beta_1) +
                    static_cast<std::int64_t>(rep.beta_2);
  return rep;
}

// Canonical benchmark proof 2-complexes with exact known homology & torsion.
inline ProofTwoComplex make_rp2_triangulated_complex() {
  ProofTwoComplex K;
  K.name = "RP2_triangulated";
  for (std::size_t v = 0U; v < 6U; ++v) K.add_vertex("v" + std::to_string(v));

  std::map<std::pair<std::size_t, std::size_t>, std::size_t> eid;
  for (std::size_t u = 0U; u < 6U; ++u) {
    for (std::size_t v = u + 1U; v < 6U; ++v) {
      eid[{u, v}] = K.add_edge(u, v, "e_" + std::to_string(u) + "_" + std::to_string(v));
    }
  }
  auto add_tri = [&](std::size_t a, std::size_t b, std::size_t c) {
    auto step = [&](std::size_t x, std::size_t y) -> std::pair<std::size_t, std::int64_t> {
      if (x < y) return {eid.at({x, y}), 1};
      return {eid.at({y, x}), -1};
    };
    K.add_face("f_" + std::to_string(a) + "_" + std::to_string(b) + "_" + std::to_string(c),
               {step(a, b), step(b, c), step(c, a)});
  };
  // 10 antipodal triangles of the icosahedral quotient RP^2 (every edge of K_6 appears twice).
  add_tri(0, 1, 2);
  add_tri(0, 2, 3);
  add_tri(0, 3, 4);
  add_tri(0, 4, 5);
  add_tri(0, 5, 1);
  add_tri(1, 2, 4);
  add_tri(2, 3, 5);
  add_tri(3, 4, 1);
  add_tri(4, 5, 2);
  add_tri(5, 1, 3);
  return K;
}

inline ProofTwoComplex make_moore_z_mod_p_complex(std::int64_t p) {
  ProofTwoComplex K;
  K.name = "Moore_Z_mod_" + std::to_string(p);
  const std::size_t v0 = K.add_vertex("v0");
  const std::size_t e0 = K.add_edge(v0, v0, "loop");
  K.add_face("attach_p", {{e0, p}});
  return K;
}

inline ProofTwoComplex make_torus_complex() {
  ProofTwoComplex K;
  K.name = "Torus_T2";
  // 3x3 periodic grid triangulation of T^2: 9 vertices, 27 edges, 18 triangles.
  for (std::size_t r = 0U; r < 3U; ++r) {
    for (std::size_t c = 0U; c < 3U; ++c) {
      K.add_vertex("v_" + std::to_string(r) + "_" + std::to_string(c));
    }
  }
  auto vid = [](std::size_t r, std::size_t c) { return (r % 3U) * 3U + (c % 3U); };
  std::map<std::pair<std::size_t, std::size_t>, std::size_t> eid;
  auto get_edge = [&](std::size_t a, std::size_t b) -> std::pair<std::size_t, std::int64_t> {
    const std::size_t u = std::min(a, b);
    const std::size_t v = std::max(a, b);
    auto it = eid.find({u, v});
    if (it == eid.end()) {
      const std::size_t id = K.add_edge(u, v, "e_" + std::to_string(u) + "_" + std::to_string(v));
      eid[{u, v}] = id;
      it = eid.find({u, v});
    }
    return {it->second, (a < b) ? 1 : -1};
  };
  for (std::size_t r = 0U; r < 3U; ++r) {
    for (std::size_t c = 0U; c < 3U; ++c) {
      const std::size_t v00 = vid(r, c);
      const std::size_t v10 = vid(r + 1U, c);
      const std::size_t v01 = vid(r, c + 1U);
      const std::size_t v11 = vid(r + 1U, c + 1U);
      K.add_face("t1", {get_edge(v00, v10), get_edge(v10, v11), get_edge(v11, v00)});
      K.add_face("t2", {get_edge(v00, v11), get_edge(v11, v01), get_edge(v01, v00)});
    }
  }
  return K;
}

// ============================================================================
// 2. Exact Symmetric Jacobi Eigensolver & Discrete Hodge Laplacians
// ============================================================================

struct JacobiEigenResult {
  std::vector<double> values;  // ascending eigenvalues
  calx::linalg::Matrix vectors;
  std::size_t rotations = 0U;
  double max_offdiag_residual = 0.0;
};

inline JacobiEigenResult jacobi_symmetric_eigen(const calx::linalg::Matrix& A_in,
                                                double tol = 1e-15,
                                                std::size_t max_sweeps = 120U) {
  JacobiEigenResult res;
  const std::size_t n = A_in.n;
  res.vectors = calx::linalg::Matrix::identity(n);
  if (n == 0U) return res;
  if (n == 1U) {
    res.values = {A_in(0U, 0U)};
    return res;
  }

  calx::linalg::Matrix A(n);
  double scale = 0.0;
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t j = 0U; j <= i; ++j) {
      const double sym = 0.5 * (A_in(i, j) + A_in(j, i));
      A(i, j) = sym;
      A(j, i) = sym;
      scale = std::max(scale, std::fabs(sym));
    }
  }
  const double eps_thresh = tol * std::max(1.0, scale);

  calx::linalg::Matrix& V = res.vectors;
  for (std::size_t sweep = 0U; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    for (std::size_t p = 0U; p < n; ++p) {
      for (std::size_t q = p + 1U; q < n; ++q) {
        max_off = std::max(max_off, std::fabs(A(p, q)));
      }
    }
    res.max_offdiag_residual = max_off;
    if (max_off <= eps_thresh) break;

    for (std::size_t p = 0U; p < n; ++p) {
      for (std::size_t q = p + 1U; q < n; ++q) {
        const double apq = A(p, q);
        if (std::fabs(apq) <= eps_thresh) continue;
        const double app = A(p, p);
        const double aqq = A(q, q);
        const double tau = (aqq - app) / (2.0 * apq);
        const double t = (tau >= 0.0) ? (1.0 / (tau + std::hypot(1.0, tau)))
                                      : (-1.0 / (-tau + std::hypot(1.0, tau)));
        const double c = 1.0 / std::hypot(1.0, t);
        const double s = t * c;

        A(p, p) = app - t * apq;
        A(q, q) = aqq + t * apq;
        A(p, q) = 0.0;
        A(q, p) = 0.0;

        for (std::size_t r = 0U; r < n; ++r) {
          if (r == p || r == q) continue;
          const double arp = A(r, p);
          const double arq = A(r, q);
          A(r, p) = c * arp - s * arq;
          A(p, r) = A(r, p);
          A(r, q) = s * arp + c * arq;
          A(q, r) = A(r, q);
        }
        for (std::size_t r = 0U; r < n; ++r) {
          const double vrp = V(r, p);
          const double vrq = V(r, q);
          V(r, p) = c * vrp - s * vrq;
          V(r, q) = s * vrp + c * vrq;
        }
        ++res.rotations;
      }
    }
  }

  res.values.resize(n);
  for (std::size_t i = 0U; i < n; ++i) res.values[i] = A(i, i);

  // Sort eigenvalues ascending along with eigenvectors.
  for (std::size_t i = 0U; i + 1U < n; ++i) {
    std::size_t best = i;
    for (std::size_t j = i + 1U; j < n; ++j) {
      if (res.values[j] < res.values[best]) best = j;
    }
    if (best != i) {
      std::swap(res.values[i], res.values[best]);
      for (std::size_t r = 0U; r < n; ++r) std::swap(V(r, i), V(r, best));
    }
  }
  return res;
}

struct HodgeLaplacianReport {
  calx::linalg::Matrix L0;
  calx::linalg::Matrix L1;
  calx::linalg::Matrix L2;
  std::vector<double> eig_L0;
  std::vector<double> eig_L1;
  std::vector<double> eig_L2;
  std::size_t dim_ker_L0 = 0U;
  std::size_t dim_ker_L1 = 0U;
  std::size_t dim_ker_L2 = 0U;
  double gap_L0 = 0.0;
  double gap_L1 = 0.0;
  double gap_L2 = 0.0;
};

inline HodgeLaplacianReport compute_hodge_laplacians(const ProofTwoComplex& K,
                                                     double zero_tol = 1e-10) {
  HodgeLaplacianReport rep;
  const IntMatrix d1 = boundary_matrix_1(K);
  const IntMatrix d2 = boundary_matrix_2(K);
  const std::size_t nv = K.vertices.size();
  const std::size_t ne = K.edges.size();
  const std::size_t nf = K.faces.size();

  rep.L0 = calx::linalg::Matrix(nv);
  for (std::size_t i = 0U; i < nv; ++i) {
    for (std::size_t j = 0U; j < nv; ++j) {
      double acc = 0.0;
      for (std::size_t e = 0U; e < ne; ++e) {
        acc += static_cast<double>(d1[i][e] * d1[j][e]);
      }
      rep.L0(i, j) = acc;
    }
  }

  rep.L1 = calx::linalg::Matrix(ne);
  for (std::size_t i = 0U; i < ne; ++i) {
    for (std::size_t j = 0U; j < ne; ++j) {
      double acc = 0.0;
      for (std::size_t v = 0U; v < nv; ++v) acc += static_cast<double>(d1[v][i] * d1[v][j]);
      for (std::size_t f = 0U; f < nf; ++f) acc += static_cast<double>(d2[i][f] * d2[j][f]);
      rep.L1(i, j) = acc;
    }
  }

  rep.L2 = calx::linalg::Matrix(nf);
  for (std::size_t i = 0U; i < nf; ++i) {
    for (std::size_t j = 0U; j < nf; ++j) {
      double acc = 0.0;
      for (std::size_t e = 0U; e < ne; ++e) acc += static_cast<double>(d2[e][i] * d2[e][j]);
      rep.L2(i, j) = acc;
    }
  }

  auto summarize = [&](const calx::linalg::Matrix& L, std::vector<double>& eigs,
                       std::size_t& ker, double& gap) {
    if (L.n == 0U) return;
    auto r = jacobi_symmetric_eigen(L);
    eigs = std::move(r.values);
    ker = 0U;
    gap = 0.0;
    for (double v : eigs) {
      if (std::fabs(v) <= zero_tol) {
        ++ker;
      } else if (gap == 0.0 && v > zero_tol) {
        gap = v;
      }
    }
  };
  summarize(rep.L0, rep.eig_L0, rep.dim_ker_L0, rep.gap_L0);
  summarize(rep.L1, rep.eig_L1, rep.dim_ker_L1, rep.gap_L1);
  summarize(rep.L2, rep.eig_L2, rep.dim_ker_L2, rep.gap_L2);
  return rep;
}

// ============================================================================
// 3. Cellular Sheaf Cohomology H^0(K; F), H^1(K; F) & Sheaf Laplacian L_0(F)
// ============================================================================

using RectMatrix = std::vector<std::vector<double>>;

struct SheafEdge {
  std::size_t src = 0U;
  std::size_t dst = 0U;
  std::size_t edge_stalk_dim = 0U;
  RectMatrix F_src;  // (d_e x d_src)
  RectMatrix F_dst;  // (d_e x d_dst)
};

struct CellularSheaf {
  std::vector<std::size_t> vertex_stalk_dims;
  std::vector<SheafEdge> edges;
};

struct SheafCohomologyReport {
  std::size_t total_vertex_dim = 0U;
  std::size_t total_edge_dim = 0U;
  calx::linalg::Matrix L0_sheaf;  // delta_0^T delta_0
  std::vector<double> eigenvalues;
  std::size_t dim_H0 = 0U;
  std::size_t dim_H1 = 0U;
  double lambda_min = 0.0;
  double lambda_max = 0.0;
  bool frustrated = false;
};

inline SheafCohomologyReport analyze_cellular_sheaf(const CellularSheaf& sheaf,
                                                    double zero_tol = 1e-10) {
  SheafCohomologyReport rep;
  const std::size_t nv = sheaf.vertex_stalk_dims.size();
  std::vector<std::size_t> v_off(nv + 1U, 0U);
  for (std::size_t v = 0U; v < nv; ++v) v_off[v + 1U] = v_off[v] + sheaf.vertex_stalk_dims[v];
  rep.total_vertex_dim = v_off[nv];

  std::vector<std::size_t> e_off(sheaf.edges.size() + 1U, 0U);
  for (std::size_t e = 0U; e < sheaf.edges.size(); ++e) {
    e_off[e + 1U] = e_off[e] + sheaf.edges[e].edge_stalk_dim;
  }
  rep.total_edge_dim = e_off[sheaf.edges.size()];

  // Build exact coboundary matrix delta_0: (total_edge_dim x total_vertex_dim).
  RectMatrix d0(rep.total_edge_dim, std::vector<double>(rep.total_vertex_dim, 0.0));
  for (std::size_t e = 0U; e < sheaf.edges.size(); ++e) {
    const SheafEdge& se = sheaf.edges[e];
    const std::size_t r0 = e_off[e];
    const std::size_t du = sheaf.vertex_stalk_dims[se.src];
    const std::size_t dv = sheaf.vertex_stalk_dims[se.dst];
    for (std::size_t r = 0U; r < se.edge_stalk_dim; ++r) {
      for (std::size_t c = 0U; c < du; ++c) {
        d0[r0 + r][v_off[se.src] + c] -= se.F_src[r][c];
      }
      for (std::size_t c = 0U; c < dv; ++c) {
        d0[r0 + r][v_off[se.dst] + c] += se.F_dst[r][c];
      }
    }
  }

  // Sheaf Laplacian L_0(F) = delta_0^T delta_0.
  rep.L0_sheaf = calx::linalg::Matrix(rep.total_vertex_dim);
  for (std::size_t i = 0U; i < rep.total_vertex_dim; ++i) {
    for (std::size_t j = 0U; j <= i; ++j) {
      double acc = 0.0;
      for (std::size_t r = 0U; r < rep.total_edge_dim; ++r) {
        acc += d0[r][i] * d0[r][j];
      }
      rep.L0_sheaf(i, j) = acc;
      rep.L0_sheaf(j, i) = acc;
    }
  }

  if (rep.total_vertex_dim > 0U) {
    auto eig = jacobi_symmetric_eigen(rep.L0_sheaf);
    rep.eigenvalues = std::move(eig.values);
    rep.lambda_min = std::max(0.0, rep.eigenvalues.front());
    rep.lambda_max = rep.eigenvalues.back();
    std::size_t ker = 0U;
    for (double v : rep.eigenvalues) {
      if (std::fabs(v) <= zero_tol) ++ker;
    }
    rep.dim_H0 = ker;
    const std::size_t rank_d0 = rep.total_vertex_dim - ker;
    rep.dim_H1 = (rep.total_edge_dim >= rank_d0) ? (rep.total_edge_dim - rank_d0) : 0U;
    rep.frustrated = (rep.dim_H0 == 0U && rep.lambda_min > zero_tol);
  }
  return rep;
}

// Typeclass diamond / coercion cycle C_N with total holonomy rotation angle theta.
// Exact lowest sheaf Laplacian eigenvalue for |theta| <= pi is 2 * (1 - cos(theta / N)).
inline CellularSheaf make_coercion_cycle_sheaf(std::size_t N, double twist_theta) {
  CellularSheaf s;
  s.vertex_stalk_dims.assign(N, 2U);
  const RectMatrix I2 = {{1.0, 0.0}, {0.0, 1.0}};
  const double c = std::cos(twist_theta);
  const double sn = std::sin(twist_theta);
  const RectMatrix R_theta = {{c, -sn}, {sn, c}};

  for (std::size_t i = 0U; i < N; ++i) {
    SheafEdge e;
    e.src = i;
    e.dst = (i + 1U) % N;
    e.edge_stalk_dim = 2U;
    e.F_src = (i + 1U == N) ? R_theta : I2;
    e.F_dst = I2;
    s.edges.push_back(std::move(e));
  }
  return s;
}

// ============================================================================
// 4. Forman-Ricci Curvature (2-Complex) & Discrete Bakry-Emery Curvature
// ============================================================================

struct FormanRicciReport {
  std::vector<double> edge_curvatures;
  double mean_curvature = 0.0;
  double min_curvature = 0.0;
  double max_curvature = 0.0;
  std::vector<std::size_t> bottleneck_edges;  // edges with F(e) < 0
};

inline FormanRicciReport compute_forman_ricci_2complex(const ProofTwoComplex& K) {
  FormanRicciReport rep;
  const std::size_t nv = K.vertices.size();
  const std::size_t ne = K.edges.size();
  const std::size_t nf = K.faces.size();
  if (ne == 0U) return rep;

  // Build vertex -> incident edges and edge -> incident faces maps.
  std::vector<std::vector<std::size_t>> v_edges(nv);
  for (std::size_t e = 0U; e < ne; ++e) {
    if (K.edges[e].src < nv) v_edges[K.edges[e].src].push_back(e);
    if (K.edges[e].dst < nv && K.edges[e].dst != K.edges[e].src) {
      v_edges[K.edges[e].dst].push_back(e);
    }
  }
  std::vector<std::vector<std::size_t>> e_faces(ne);
  std::vector<std::vector<std::size_t>> f_edges(nf);
  for (std::size_t f = 0U; f < nf; ++f) {
    std::set<std::size_t> uniq;
    for (const auto& [e_idx, coeff] : K.faces[f].boundary_chain) {
      if (coeff != 0 && e_idx < ne) uniq.insert(e_idx);
    }
    for (std::size_t e_idx : uniq) {
      e_faces[e_idx].push_back(f);
      f_edges[f].push_back(e_idx);
    }
  }

  rep.edge_curvatures.assign(ne, 0.0);
  double sum_f = 0.0;
  double min_f = std::numeric_limits<double>::infinity();
  double max_f = -std::numeric_limits<double>::infinity();

  for (std::size_t e = 0U; e < ne; ++e) {
    const double we = std::max(1e-12, K.edges[e].weight);
    const std::size_t u = K.edges[e].src;
    const std::size_t v = K.edges[e].dst;
    const double wu = (u < nv) ? std::max(1e-12, K.vertices[u].weight) : 1.0;
    const double wv = (v < nv) ? std::max(1e-12, K.vertices[v].weight) : 1.0;

    // Positive term: sum_{f > e} (w_e / w_f) + sum_{v' < e} (w_{v'} / w_e).
    double pos = (u == v) ? (wu / we) : ((wu + wv) / we);
    std::set<std::size_t> faces_of_e(e_faces[e].begin(), e_faces[e].end());
    for (std::size_t f : faces_of_e) {
      pos += we / std::max(1e-12, K.faces[f].weight);
    }

    // Collect candidate neighbors sharing a vertex or a face with e.
    std::set<std::size_t> cand;
    if (u < nv) {
      for (std::size_t e2 : v_edges[u])
        if (e2 != e) cand.insert(e2);
    }
    if (v < nv) {
      for (std::size_t e2 : v_edges[v])
        if (e2 != e) cand.insert(e2);
    }
    for (std::size_t f : faces_of_e) {
      for (std::size_t e2 : f_edges[f])
        if (e2 != e) cand.insert(e2);
    }

    // Parallel term: e2 || e iff e2 shares EITHER a face OR a vertex with e, NOT BOTH.
    double par_sum = 0.0;
    for (std::size_t e2 : cand) {
      const double we2 = std::max(1e-12, K.edges[e2].weight);
      const double geom = std::sqrt(we * we2);

      // Shared faces.
      double shared_face_term = 0.0;
      bool shares_face = false;
      for (std::size_t f : e_faces[e2]) {
        if (faces_of_e.count(f) != 0U) {
          shares_face = true;
          shared_face_term += geom / std::max(1e-12, K.faces[f].weight);
        }
      }

      // Shared vertices.
      double shared_vert_term = 0.0;
      bool shares_vert = false;
      const std::size_t u2 = K.edges[e2].src;
      const std::size_t v2 = K.edges[e2].dst;
      if (u == u2 || u == v2) {
        shares_vert = true;
        shared_vert_term += wu / geom;
      }
      if (v != u && (v == u2 || v == v2)) {
        shares_vert = true;
        shared_vert_term += wv / geom;
      }

      if (shares_face != shares_vert) {
        par_sum += std::fabs(shared_face_term - shared_vert_term);
      }
    }

    const double fe = we * (pos - par_sum);
    rep.edge_curvatures[e] = fe;
    sum_f += fe;
    min_f = std::min(min_f, fe);
    max_f = std::max(max_f, fe);
    if (fe < 0.0) rep.bottleneck_edges.push_back(e);
  }

  rep.mean_curvature = sum_f / static_cast<double>(ne);
  rep.min_curvature = min_f;
  rep.max_curvature = max_f;
  return rep;
}

// Exact discrete Bakry-Emery curvature K_inf(x) for non-normalized combinatorial Laplacian
// (Delta f)(x) = sum_y w_{xy} (f(y) - f(x)) via exact 2-ball Gamma_2 Schur complement.
inline std::vector<double> compute_bakry_emery_curvature(const RectMatrix& adj_weights) {
  const std::size_t n = adj_weights.size();
  std::vector<double> curv(n, 0.0);
  if (n == 0U) return curv;

  // Symmetrize weights cleanly.
  RectMatrix W(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      if (i == j) continue;
      W[i][j] = 0.5 * (adj_weights[i][j] + adj_weights[j][i]);
    }
  }

  auto apply_lap = [&](const std::vector<double>& f, std::size_t u) -> double {
    double acc = 0.0;
    for (std::size_t v = 0U; v < n; ++v) {
      if (W[u][v] > 0.0) acc += W[u][v] * (f[v] - f[u]);
    }
    return acc;
  };
  auto eval_gamma = [&](const std::vector<double>& f, const std::vector<double>& g,
                        std::size_t u) -> double {
    double acc = 0.0;
    for (std::size_t v = 0U; v < n; ++v) {
      if (W[u][v] > 0.0) acc += W[u][v] * (f[v] - f[u]) * (g[v] - g[u]);
    }
    return 0.5 * acc;
  };

  for (std::size_t x = 0U; x < n; ++x) {
    std::vector<std::size_t> s1;
    std::vector<bool> in_s1(n, false);
    for (std::size_t y = 0U; y < n; ++y) {
      if (W[x][y] > 0.0) {
        s1.push_back(y);
        in_s1[y] = true;
      }
    }
    if (s1.empty()) {
      curv[x] = 0.0;
      continue;
    }

    std::vector<std::size_t> s2;
    std::vector<bool> in_s2(n, false);
    for (std::size_t y : s1) {
      for (std::size_t z = 0U; z < n; ++z) {
        if (z != x && !in_s1[z] && !in_s2[z] && W[y][z] > 0.0) {
          in_s2[z] = true;
          s2.push_back(z);
        }
      }
    }

    std::vector<std::size_t> basis;
    basis.reserve(s1.size() + s2.size());
    basis.insert(basis.end(), s1.begin(), s1.end());
    basis.insert(basis.end(), s2.begin(), s2.end());
    const std::size_t m1 = s1.size();
    const std::size_t m2 = s2.size();
    const std::size_t m = m1 + m2;

    // Precompute basis indicator vectors and their Laplacians.
    std::vector<std::vector<double>> ef(m, std::vector<double>(n, 0.0));
    std::vector<std::vector<double>> lef(m, std::vector<double>(n, 0.0));
    for (std::size_t i = 0U; i < m; ++i) {
      ef[i][basis[i]] = 1.0;
      lef[i][x] = apply_lap(ef[i], x);
      for (std::size_t y : s1) lef[i][y] = apply_lap(ef[i], y);
    }

    // Build exact Gamma_2(e_i, e_j)(x) matrix on S_1 U S_2.
    RectMatrix G2(m, std::vector<double>(m, 0.0));
    for (std::size_t i = 0U; i < m; ++i) {
      for (std::size_t j = 0U; j <= i; ++j) {
        const double g_x = eval_gamma(ef[i], ef[j], x);
        double d_gamma_x = 0.0;
        for (std::size_t y : s1) {
          d_gamma_x += W[x][y] * (eval_gamma(ef[i], ef[j], y) - g_x);
        }
        const double g_fl = eval_gamma(ef[i], lef[j], x);
        const double g_lf = eval_gamma(lef[i], ef[j], x);
        const double val = 0.5 * (d_gamma_x - g_fl - g_lf);
        G2[i][j] = val;
        G2[j][i] = val;
      }
    }

    // Schur complement S = A - B C^+ B^T onto S_1.
    calx::linalg::Matrix S_red(m1);
    for (std::size_t i = 0U; i < m1; ++i) {
      for (std::size_t j = 0U; j < m1; ++j) S_red(i, j) = G2[i][j];
    }
    if (m2 > 0U) {
      calx::linalg::Matrix C(m2);
      for (std::size_t i = 0U; i < m2; ++i) {
        for (std::size_t j = 0U; j < m2; ++j) C(i, j) = G2[m1 + i][m1 + j];
      }
      auto eigC = jacobi_symmetric_eigen(C);
      // C^+ = V diag(1/lambda_k) V^T for lambda_k > 1e-12.
      calx::linalg::Matrix C_pinv(m2);
      for (std::size_t k = 0U; k < m2; ++k) {
        if (eigC.values[k] <= 1e-12) continue;
        const double inv_l = 1.0 / eigC.values[k];
        for (std::size_t r = 0U; r < m2; ++r) {
          for (std::size_t c = 0U; c < m2; ++c) {
            C_pinv(r, c) += inv_l * eigC.vectors(r, k) * eigC.vectors(c, k);
          }
        }
      }
      for (std::size_t i = 0U; i < m1; ++i) {
        for (std::size_t j = 0U; j < m1; ++j) {
          double sub = 0.0;
          for (std::size_t r = 0U; r < m2; ++r) {
            for (std::size_t c = 0U; c < m2; ++c) {
              sub += G2[i][m1 + r] * C_pinv(r, c) * G2[j][m1 + c];
            }
          }
          S_red(i, j) -= sub;
        }
      }
    }

    // Generalized eigenproblem S_red >= K * D_1 where D_1(i,i) = 0.5 * W[x][s1[i]].
    calx::linalg::Matrix Q(m1);
    for (std::size_t i = 0U; i < m1; ++i) {
      const double inv_s_i = 1.0 / std::sqrt(0.5 * W[x][s1[i]]);
      for (std::size_t j = 0U; j < m1; ++j) {
        const double inv_s_j = 1.0 / std::sqrt(0.5 * W[x][s1[j]]);
        Q(i, j) = inv_s_i * S_red(i, j) * inv_s_j;
      }
    }
    auto eigQ = jacobi_symmetric_eigen(Q);
    curv[x] = eigQ.values.empty() ? 0.0 : eigQ.values.front();
  }
  return curv;
}

// ============================================================================
// 5. Squier-Anick H_3 Homotopy Resolution
// ============================================================================

struct SquierChainComplex {
  std::size_t n0 = 0U;
  std::size_t n1 = 0U;
  std::size_t n2 = 0U;
  std::size_t n3 = 0U;
  IntMatrix d1;  // n0 x n1
  IntMatrix d2;  // n1 x n2
  IntMatrix d3;  // n2 x n3
};

struct SquierResolutionReport {
  std::int64_t d1_d2_max_err = 0;
  std::int64_t d2_d3_max_err = 0;
  std::size_t rank_d1 = 0U;
  std::size_t rank_d2 = 0U;
  std::size_t rank_d3 = 0U;
  std::size_t dim_H0 = 0U;
  std::size_t dim_H1 = 0U;
  std::size_t dim_H2 = 0U;
  std::size_t dim_H3 = 0U;
  bool fdt_compatible = false;
};

inline std::int64_t max_abs_int_product(const IntMatrix& A, const IntMatrix& B) {
  const std::size_t m = A.size();
  const std::size_t k = (m > 0U) ? A[0].size() : 0U;
  const std::size_t n = (!B.empty()) ? B[0].size() : 0U;
  std::int64_t max_err = 0;
  for (std::size_t i = 0U; i < m; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      std::int64_t acc = 0;
      for (std::size_t p = 0U; p < k && p < B.size(); ++p) {
        acc += A[i][p] * B[p][j];
      }
      const std::int64_t ab = acc < 0 ? -acc : acc;
      if (ab > max_err) max_err = ab;
    }
  }
  return max_err;
}

inline SquierResolutionReport analyze_squier_resolution(const SquierChainComplex& sc) {
  SquierResolutionReport rep;
  rep.d1_d2_max_err = max_abs_int_product(sc.d1, sc.d2);
  rep.d2_d3_max_err = max_abs_int_product(sc.d2, sc.d3);

  const auto s1 = smith_normal_form(sc.d1);
  const auto s2 = smith_normal_form(sc.d2);
  const auto s3 = smith_normal_form(sc.d3);

  rep.rank_d1 = s1.rank;
  rep.rank_d2 = s2.rank;
  rep.rank_d3 = s3.rank;
  rep.dim_H0 = sc.n0 - rep.rank_d1;
  rep.dim_H1 = sc.n1 - rep.rank_d1 - rep.rank_d2;
  rep.dim_H2 = sc.n2 - rep.rank_d2 - rep.rank_d3;
  rep.dim_H3 = sc.n3 - rep.rank_d3;
  rep.fdt_compatible = (rep.d1_d2_max_err == 0 && rep.d2_d3_max_err == 0 &&
                        rep.dim_H2 == 0U && rep.dim_H3 == 0U);
  return rep;
}

// Convergent finite-derivation-type (FDT) Anick resolution: Mac Lane associativity pentagon
// where the single 3-cell kills the unique spherical 2-cycle (dim H_2 = 0, dim H_3 = 0).
inline SquierChainComplex make_fdt_convergent_resolution() {
  SquierChainComplex sc;
  sc.n0 = 1U;
  sc.n1 = 2U;
  sc.n2 = 3U;
  sc.n3 = 1U;
  sc.d1 = {{0, 0}};
  // 2-cells: r0 = e0, r1 = e1, r2 = e0 + e1  => unique 2-cycle z = r0 + r1 - r2.
  sc.d2 = {
      {1, 0, 1},
      {0, 1, 1},
  };
  // Single Mac Lane pentagon 3-cell filling z = r0 + r1 - r2.
  sc.d3 = {
      {1},
      {1},
      {-1},
  };
  return sc;
}

// Squier (1987) non-FDT truncation at depth k >= 1:
// k critical-overlap 3-chains all map onto the same 2-cycle z in ker(d2), yielding
// exact dim H_2 = 0 (at k >= 1) and dim H_3^(k) = k - 1 growing without bound.
inline SquierChainComplex make_squier_non_fdt_resolution(std::size_t k) {
  SquierChainComplex sc;
  sc.n0 = 1U;
  sc.n1 = 3U;  // generators a, b, t
  sc.n2 = 4U;  // rules: r0, r1, r2 (independent), r3 = r0 + r1 - r2
  sc.n3 = k;
  sc.d1 = {{0, 0, 0}};
  sc.d2 = {
      {1, 0, 0, 1},
      {0, 1, 0, 1},
      {0, 0, 1, -1},
  };
  // 2-cycle z = (1, 1, -1, -1)^T satisfies d2 * z = (1 - 1, 1 - 1, -1 + 1)^T = 0!
  sc.d3.assign(4U, std::vector<std::int64_t>(k, 0));
  for (std::size_t j = 0U; j < k; ++j) {
    sc.d3[0][j] = 1;
    sc.d3[1][j] = 1;
    sc.d3[2][j] = -1;
    sc.d3[3][j] = -1;
  }
  return sc;
}

// ============================================================================
// 6. Free-Energy Proof-Basin Solver (F = <S> - T H)
// ============================================================================

struct ProofCandidate {
  std::string label;
  double action_cost = 0.0;       // S(gamma)
  double multiplicity = 1.0;      // m(gamma) >= 1 (cluster degeneracy)
  double survival_prob = 1.0;     // upstream-mutation survival probability in [0, 1]
};

struct ProofBasinReport {
  double temperature = 0.0;
  double log_Z = 0.0;
  double free_energy = 0.0;          // F = -T ln Z_T
  double mean_action = 0.0;          // <S>_T
  double entropy = 0.0;              // H_T
  double free_energy_identity_err = 0.0;  // |(<S> - T H) - (-T ln Z)|
  double heat_capacity = 0.0;        // Var(S) / T^2
  double tropical_min_action = 0.0;
  double tropical_survival_prob = 0.0;
  double finite_T_survival_prob = 0.0;
  double mutation_survival_gain = 0.0;
  std::vector<double> boltzmann_weights;
};

inline ProofBasinReport solve_proof_basin_free_energy(
    const std::vector<ProofCandidate>& candidates, double temperature) {
  ProofBasinReport rep;
  rep.temperature = temperature;
  if (candidates.empty()) return rep;

  // Tropical T -> 0+ limit: uniform distribution over argmin S(gamma) weighted by multiplicity.
  double min_s = candidates[0].action_cost;
  for (const auto& c : candidates) min_s = std::min(min_s, c.action_cost);
  rep.tropical_min_action = min_s;

  double trop_w_sum = 0.0;
  double trop_surv_sum = 0.0;
  for (const auto& c : candidates) {
    if (std::fabs(c.action_cost - min_s) <= 1e-12) {
      const double m = std::max(1.0, c.multiplicity);
      trop_w_sum += m;
      trop_surv_sum += m * c.survival_prob;
    }
  }
  rep.tropical_survival_prob = (trop_w_sum > 0.0) ? (trop_surv_sum / trop_w_sum) : 0.0;

  const std::size_t n = candidates.size();
  rep.boltzmann_weights.assign(n, 0.0);

  if (temperature <= 0.0) {
    for (std::size_t i = 0U; i < n; ++i) {
      if (std::fabs(candidates[i].action_cost - min_s) <= 1e-12) {
        rep.boltzmann_weights[i] = std::max(1.0, candidates[i].multiplicity) / trop_w_sum;
      }
    }
    rep.mean_action = min_s;
    rep.free_energy = min_s;
    rep.finite_T_survival_prob = rep.tropical_survival_prob;
    rep.mutation_survival_gain = 0.0;
    return rep;
  }

  // Numerically stable log-sum-exp for log Z_T = log sum_i m_i exp(-S_i / T).
  std::vector<double> log_terms(n, 0.0);
  double max_lt = -std::numeric_limits<double>::infinity();
  for (std::size_t i = 0U; i < n; ++i) {
    const double m = std::max(1.0, candidates[i].multiplicity);
    log_terms[i] = std::log(m) - candidates[i].action_cost / temperature;
    max_lt = std::max(max_lt, log_terms[i]);
  }
  double z_shifted = 0.0;
  for (double lt : log_terms) z_shifted += std::exp(lt - max_lt);
  rep.log_Z = max_lt + std::log(z_shifted);
  rep.free_energy = -temperature * rep.log_Z;

  double mean_s = 0.0;
  double ent = 0.0;
  double surv = 0.0;
  for (std::size_t i = 0U; i < n; ++i) {
    const double w = std::exp(log_terms[i] - rep.log_Z);
    rep.boltzmann_weights[i] = w;
    mean_s += w * candidates[i].action_cost;
    surv += w * candidates[i].survival_prob;
    if (w > 0.0) {
      const double m = std::max(1.0, candidates[i].multiplicity);
      ent -= w * std::log(w / m);
    }
  }
  double var_s = 0.0;
  for (std::size_t i = 0U; i < n; ++i) {
    const double d = candidates[i].action_cost - mean_s;
    var_s += rep.boltzmann_weights[i] * d * d;
  }
  rep.mean_action = mean_s;
  rep.entropy = ent;
  rep.free_energy_identity_err = std::fabs((mean_s - temperature * ent) - rep.free_energy);
  rep.heat_capacity = var_s / (temperature * temperature);
  rep.finite_T_survival_prob = surv;
  rep.mutation_survival_gain = surv - rep.tropical_survival_prob;
  return rep;
}

// ============================================================================
// 7. Linear-Response Susceptibility, Correlation Length, Bifurcations & Kreiss
// ============================================================================

struct LinearResponseReport {
  double lambda = 0.0;
  double mean_observable = 0.0;
  double susceptibility_fdt = 0.0;   // beta * Var(O)
  double susceptibility_fd = 0.0;    // central finite difference d<O>/dlambda
  double fdt_err = 0.0;
  double correlation_length_field = 0.0;
};

// Parameterized ensemble S_lambda(i) = S0(i) - lambda * O(i) at inverse temp beta.
inline LinearResponseReport analyze_linear_response(const std::vector<double>& base_actions,
                                                    const std::vector<double>& observables,
                                                    double lambda, double beta,
                                                    double spectral_gap_L0 = 0.0,
                                                    double mass_sq = 1.0) {
  LinearResponseReport rep;
  rep.lambda = lambda;
  const std::size_t n = std::min(base_actions.size(), observables.size());
  if (n == 0U || beta <= 0.0) return rep;

  auto moments = [&](double lam) -> std::pair<double, double> {
    double max_arg = -std::numeric_limits<double>::infinity();
    std::vector<double> args(n);
    for (std::size_t i = 0U; i < n; ++i) {
      args[i] = -beta * (base_actions[i] - lam * observables[i]);
      max_arg = std::max(max_arg, args[i]);
    }
    double z = 0.0, m1 = 0.0, m2 = 0.0;
    for (std::size_t i = 0U; i < n; ++i) {
      const double w = std::exp(args[i] - max_arg);
      z += w;
      m1 += w * observables[i];
      m2 += w * observables[i] * observables[i];
    }
    const double mean = m1 / z;
    const double var = std::max(0.0, m2 / z - mean * mean);
    return {mean, var};
  };

  auto [mean0, var0] = moments(lambda);
  rep.mean_observable = mean0;
  rep.susceptibility_fdt = beta * var0;
  const double h = 1e-6;
  auto [mp, vp] = moments(lambda + h);
  auto [mm, vm] = moments(lambda - h);
  (void)vp;
  (void)vm;
  rep.susceptibility_fd = (mp - mm) / (2.0 * h);
  rep.fdt_err = std::fabs(rep.susceptibility_fdt - rep.susceptibility_fd);

  const double eff_gap = std::max(1e-15, spectral_gap_L0 + std::max(0.0, mass_sq));
  rep.correlation_length_field = 1.0 / std::sqrt(eff_gap);
  return rep;
}

struct PitchforkBifurcationReport {
  double mu = 0.0;
  std::vector<double> fixed_points;
  std::vector<bool> is_stable;
  std::size_t stable_attractor_count = 0U;
  double linear_relaxation_rate = 0.0;
};

// Supercritical pitchfork proof-attractor normal form: dx/dt = mu * x - x^3.
inline PitchforkBifurcationReport analyze_pitchfork_bifurcation(double mu) {
  PitchforkBifurcationReport rep;
  rep.mu = mu;
  if (mu <= 0.0) {
    rep.fixed_points = {0.0};
    rep.is_stable = {mu < 0.0};
    rep.stable_attractor_count = (mu < 0.0) ? 1U : 0U;
    rep.linear_relaxation_rate = -mu;
  } else {
    const double s = std::sqrt(mu);
    rep.fixed_points = {-s, 0.0, s};
    rep.is_stable = {true, false, true};
    rep.stable_attractor_count = 2U;
    rep.linear_relaxation_rate = 2.0 * mu;  // f'(+-sqrt(mu)) = mu - 3*mu = -2*mu
  }
  return rep;
}

struct NonNormalKreissReport {
  double max_transient_amplification = 1.0;  // sup_{t >= 0} ||exp(t A)||_2
  double peak_time = 0.0;
  double kreiss_constant = 1.0;              // sup_{Re z > 0} (Re z) ||(zI - A)^{-1}||_2
  double numerical_abscissa = 0.0;           // lambda_max((A + A^T)/2)
  double asymptotic_decay_norm = 0.0;        // ||exp(t_max A)||_2
  bool kreiss_lower_bound_holds = false;     // K(A) <= sup_t ||exp(t A)||_2
  bool kreiss_upper_bound_holds = false;     // sup_t ||exp(t A)||_2 <= e * n * K(A)
};

inline double spectral_norm_2(const calx::linalg::Matrix& M) {
  if (M.n == 0U) return 0.0;
  const calx::linalg::Matrix MtM = transpose_matrix(M) * M;
  auto eig = jacobi_symmetric_eigen(MtM);
  return std::sqrt(std::max(0.0, eig.values.back()));
}

// Compute ||(z I - A)^{-1}||_2 for complex z = x + i y via real 2n x 2n block representation.
inline double complex_resolvent_norm_2(const calx::linalg::Matrix& A, double x, double y) {
  const std::size_t n = A.n;
  calx::linalg::Matrix B(2U * n);
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      const double diag = (i == j) ? x : 0.0;
      const double ydiag = (i == j) ? y : 0.0;
      B(i, j) = diag - A(i, j);
      B(n + i, n + j) = diag - A(i, j);
      B(i, n + j) = -ydiag;
      B(n + i, j) = ydiag;
    }
  }
  // ||B^{-1}||_2 = 1 / sigma_min(B) = 1 / sqrt(lambda_min(B^T B)).
  const calx::linalg::Matrix BtB = transpose_matrix(B) * B;
  auto eig = jacobi_symmetric_eigen(BtB);
  const double lmin = eig.values.front();
  if (lmin <= 1e-30) return std::numeric_limits<double>::infinity();
  return 1.0 / std::sqrt(lmin);
}

inline NonNormalKreissReport analyze_non_normal_transient_kreiss(const calx::linalg::Matrix& A,
                                                                 double t_max = 15.0) {
  NonNormalKreissReport rep;
  const std::size_t n = A.n;
  if (n == 0U) return rep;

  // Numerical abscissa omega(A) = lambda_max((A + A^T)/2).
  calx::linalg::Matrix sym = 0.5 * (A + transpose_matrix(A));
  rep.numerical_abscissa = jacobi_symmetric_eigen(sym).values.back();

  // Adaptive time scan for sup_{t >= 0} ||exp(t A)||_2 + golden-section refinement around peak.
  double best_norm = 1.0;
  double best_t = 0.0;
  const std::size_t n_grid = 120U;
  std::vector<double> ts(n_grid + 1U);
  for (std::size_t k = 0U; k <= n_grid; ++k) {
    const double u = static_cast<double>(k) / static_cast<double>(n_grid);
    ts[k] = t_max * u * u;  // denser near t = 0 where transient growth peaks
  }
  std::size_t best_idx = 0U;
  for (std::size_t k = 0U; k <= n_grid; ++k) {
    const double nrm = spectral_norm_2(calx::linalg::expm(ts[k] * A));
    if (nrm > best_norm) {
      best_norm = nrm;
      best_t = ts[k];
      best_idx = k;
    }
  }
  // Golden-section refinement on [ts[best_idx - 1], ts[best_idx + 1]].
  if (best_idx > 0U && best_idx < n_grid) {
    double lo = ts[best_idx - 1U];
    double hi = ts[best_idx + 1U];
    const double phi = 0.5 * (std::sqrt(5.0) - 1.0);
    double c = hi - phi * (hi - lo);
    double d = lo + phi * (hi - lo);
    double fc = spectral_norm_2(calx::linalg::expm(c * A));
    double fd = spectral_norm_2(calx::linalg::expm(d * A));
    for (int iter = 0; iter < 32; ++iter) {
      if (fc < fd) {
        lo = c;
        c = d;
        fc = fd;
        d = lo + phi * (hi - lo);
        fd = spectral_norm_2(calx::linalg::expm(d * A));
      } else {
        hi = d;
        d = c;
        fd = fc;
        c = hi - phi * (hi - lo);
        fc = spectral_norm_2(calx::linalg::expm(c * A));
      }
    }
    const double tm = 0.5 * (lo + hi);
    const double fm = spectral_norm_2(calx::linalg::expm(tm * A));
    if (fm > best_norm) {
      best_norm = fm;
      best_t = tm;
    }
  }
  rep.max_transient_amplification = best_norm;
  rep.peak_time = best_t;
  rep.asymptotic_decay_norm = spectral_norm_2(calx::linalg::expm(t_max * A));

  // Estimate Kreiss constant K(A) = sup_{x > 0, y >= 0} x * ||((x + i y) I - A)^{-1}||_2.
  double K_best = 1.0;
  const std::vector<double> x_grid = {1e-3, 1e-2, 5e-2, 0.1, 0.25, 0.5, 0.75, 1.0,
                                      1.5,  2.0,  3.0,  5.0, 10.0, 25.0, 100.0};
  const std::vector<double> y_grid = {0.0, 0.1, 0.5, 1.0, 2.0, 5.0, 10.0};
  for (double x : x_grid) {
    for (double y : y_grid) {
      const double val = x * complex_resolvent_norm_2(A, x, y);
      if (std::isfinite(val) && val > K_best) K_best = val;
    }
  }
  rep.kreiss_constant = K_best;
  rep.kreiss_lower_bound_holds = (rep.kreiss_constant <= rep.max_transient_amplification + 1e-9);
  rep.kreiss_upper_bound_holds =
      (rep.max_transient_amplification <=
       std::numbers::e * static_cast<double>(n) * rep.kreiss_constant + 1e-9);
  return rep;
}

}  // namespace ploke::lean_field
