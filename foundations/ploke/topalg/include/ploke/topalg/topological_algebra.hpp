// Topological Algebra & Analysis for Dynamical Systems (ploke::topalg, ADR 0191).
//
// Pure header-only C++20; zero file, network, or stdout I/O.
//
// Directly reuses existing Noetarium foundations without duplication:
//   - morphe::topology::CWComplex, Filtration, persistent_homology (Z/2 persistence)
//   - morphe::algebra::Braid, handle_reduce, exponent_sum, permutation, pure, alexander
//   - kinesis::braids::Samples, Assumptions, read, certify, entropy, burau_bound, braiding_exponent
//   - physis::quantum::Operator, dagger, trace, kron, pauli_x/y/z
//   - phainein::rep::LossManifest (explicit accounting of preserved & lost structure)
//   - calx::linalg::Matrix, symmetric_eigen
//
// Four mathematical layers:
//   1. Takens Delay Embedding & Metric Vietoris-Rips Persistent Homology (arbitrary metric spaces,
//      exact Z/2 persistence via morphe::topology, Betti curves, persistence entropy, and exact
//      O((m+n)^3) Hungarian 1-Wasserstein & Mendelsohn-Dulmage bottleneck diagram distances).
//   2. Discrete Conley Index & Morse Decomposition of directed Ulam / transition graphs (iterative
//      Tarjan SCCs, Morse condensation poset / Hasse diagram, canonical discrete index pairs
//      (N_k, L_k), and exact relative cellular homology H_*(N_k, L_k; Z/2)).
//   3. Dynamical Braiding + Experimental Quantum-Algebraic Temperley-Lieb TL_n(d) / Yang-Baxter
//      Representations:
//        (a) U_q(sl_2) spin-1/2 tensor representation on (C^2)^{\otimes n} for arbitrary A = e^{i*phi},
//            satisfying exact TL_n(d) relations, Artin braid relations, spin-flip J-unitarity, and
//            reproducing exact Kauffman/Jones invariants via the quantum Markov trace;
//        (b) Unitary Jones-Wenzl C*-algebra path representation on the A_{k-1} Bratteli Hilbert
//            space H_{n,k} for discrete series levels k >= 3 (d = 2 cos(pi/k)), achieving exact
//            Hermiticity e_i^dag = e_i and strict unitarity R_i^dag R_i = I alongside Artin braiding.
//   4. Discrete Topological Band Invariants: gauge-invariant Fukui-Hatsugai-Suzuki (2005) lattice
//      Chern number (single-band, multi-band, and projector-grid), Loring-Hastings (2010) real-space
//      Bott index via complex Householder-Hessenberg QR eigenvalues, and Qi-Wu-Zhang (2006)
//      momentum-space & disordered real-space Chern insulator models.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <kinesis/braids/entropy.hpp>
#include <kinesis/braids/trajectories.hpp>
#include <morphe/algebra/braid.hpp>
#include <morphe/topology/cw_complex.hpp>
#include <morphe/topology/persistence.hpp>
#include <phainein/rep/representations.hpp>
#include <physis/quantum/lindblad.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ploke::topalg {

using Complex = physis::quantum::Complex;
using Operator = physis::quantum::Operator;

namespace detail {

inline bool is_finite_complex(Complex z) {
  return std::isfinite(z.real()) && std::isfinite(z.imag());
}

inline void validate_operator_finite(const Operator& M, const char* context) {
  if (M.n == 0 || M.a.size() != M.n * M.n) {
    throw std::invalid_argument(std::string(context) + ": operator must be non-empty and square");
  }
  for (const Complex& z : M.a) {
    if (!is_finite_complex(z)) {
      throw std::invalid_argument(std::string(context) + ": operator contains NaN or Inf");
    }
  }
}

inline double frobenius_norm(const Operator& A) {
  double s = 0.0;
  for (const Complex& z : A.a) s += std::norm(z);
  return std::sqrt(s);
}

inline double frobenius_diff(const Operator& A, const Operator& B) {
  if (A.n != B.n) {
    throw std::invalid_argument("ploke::topalg::detail::frobenius_diff: dimension mismatch");
  }
  double s = 0.0;
  for (std::size_t i = 0; i < A.a.size(); i++) s += std::norm(A.a[i] - B.a[i]);
  return std::sqrt(s);
}

// Determinant of a small r x r complex matrix by Gaussian elimination with partial pivoting.
inline Complex complex_determinant(std::vector<std::vector<Complex>> M) {
  const std::size_t n = M.size();
  if (n == 0) return Complex(1.0, 0.0);
  if (n == 1) return M[0][0];
  if (n == 2) return M[0][0] * M[1][1] - M[0][1] * M[1][0];
  Complex det(1.0, 0.0);
  for (std::size_t k = 0; k < n; k++) {
    std::size_t pivot = k;
    double best = std::abs(M[k][k]);
    for (std::size_t i = k + 1; i < n; i++) {
      const double mag = std::abs(M[i][k]);
      if (mag > best) {
        best = mag;
        pivot = i;
      }
    }
    if (best == 0.0) return Complex(0.0, 0.0);
    if (pivot != k) {
      std::swap(M[k], M[pivot]);
      det = -det;
    }
    const Complex diag = M[k][k];
    det *= diag;
    for (std::size_t i = k + 1; i < n; i++) {
      const Complex factor = M[i][k] / diag;
      if (factor == Complex(0.0, 0.0)) continue;
      for (std::size_t j = k + 1; j < n; j++) M[i][j] -= factor * M[k][j];
    }
  }
  return det;
}

// Eigenvalues of a general complex square matrix via unitary Householder reduction to upper
// Hessenberg form followed by single-shift complex Givens QR iteration with Wilkinson and
// symmetry-breaking exceptional shifts. Preserves exact complex phases (unlike real 2n x 2n
// embedding, which duplicates conjugate eigenvalues).
inline std::vector<Complex> complex_eigenvalues(const Operator& A_in) {
  validate_operator_finite(A_in, "ploke::topalg::detail::complex_eigenvalues");
  const std::size_t n = A_in.n;
  if (n == 1) return {A_in(0, 0)};

  Operator H = A_in;

  // 1. Complex Householder reduction to upper Hessenberg form: H <- Q^dag H Q.
  for (std::size_t k = 0; k + 2 < n; k++) {
    const std::size_t m = n - (k + 1);
    std::vector<Complex> v(m);
    double norm_sq = 0.0;
    for (std::size_t i = 0; i < m; i++) {
      v[i] = H(k + 1 + i, k);
      norm_sq += std::norm(v[i]);
    }
    const double sigma = std::sqrt(norm_sq);
    if (sigma == 0.0) continue;

    const double abs0 = std::abs(v[0]);
    const Complex phase = abs0 > 0.0 ? (v[0] / abs0) : Complex(1.0, 0.0);
    v[0] += phase * sigma;

    double v_norm_sq = 0.0;
    for (const Complex& c : v) v_norm_sq += std::norm(c);
    if (v_norm_sq == 0.0) continue;
    const double beta = 2.0 / v_norm_sq;

    // Left update: H[k+1:n, k:n] <- (I - beta v v^dag) H[k+1:n, k:n].
    for (std::size_t j = k; j < n; j++) {
      Complex dot(0.0, 0.0);
      for (std::size_t i = 0; i < m; i++) dot += std::conj(v[i]) * H(k + 1 + i, j);
      dot *= beta;
      for (std::size_t i = 0; i < m; i++) H(k + 1 + i, j) -= dot * v[i];
    }

    // Right update: H[0:n, k+1:n] <- H[0:n, k+1:n] (I - beta v v^dag).
    for (std::size_t i = 0; i < n; i++) {
      Complex dot(0.0, 0.0);
      for (std::size_t j = 0; j < m; j++) dot += H(i, k + 1 + j) * v[j];
      dot *= beta;
      for (std::size_t j = 0; j < m; j++) H(i, k + 1 + j) -= dot * std::conj(v[j]);
    }

    for (std::size_t i = k + 2; i < n; i++) H(i, k) = Complex(0.0, 0.0);
  }

  // Compute matrix scale for deflation of zero-diagonal blocks.
  double h_norm = 0.0;
  for (std::size_t i = 0; i < n; i++) {
    for (std::size_t j = (i > 0 ? i - 1 : 0); j < n; j++) h_norm += std::abs(H(i, j));
  }
  if (h_norm == 0.0) return std::vector<Complex>(n, Complex(0.0, 0.0));

  const double eps = 1e-14;
  std::vector<Complex> eigs;
  eigs.reserve(n);

  auto solve_2x2 = [](Complex a, Complex b, Complex c, Complex d) -> std::pair<Complex, Complex> {
    const Complex half_tr = Complex(0.5, 0.0) * (a + d);
    const Complex half_diff = Complex(0.5, 0.0) * (a - d);
    const Complex root = std::sqrt(half_diff * half_diff + b * c);
    const Complex l1 = half_tr + root;
    const Complex l2 = half_tr - root;
    if (std::abs(l1) >= std::abs(l2)) {
      if (std::abs(l1) > 0.0) return {l1, (a * d - b * c) / l1};
      return {l1, l2};
    }
    if (std::abs(l2) > 0.0) return {l2, (a * d - b * c) / l2};
    return {l1, l2};
  };

  std::size_t hi = n - 1;
  std::size_t iter = 0;
  std::size_t total_iter = 0;
  const std::size_t max_total = 60 * n + 200;

  std::vector<double> cs(n);
  std::vector<Complex> sn(n);

  while (true) {
    if (hi == 0) {
      eigs.push_back(H(0, 0));
      break;
    }

    // Locate lowest active subblock [lo..hi] by scanning for negligible subdiagonal entry.
    std::size_t lo = hi;
    while (lo > 0) {
      const double scale =
          std::max(std::abs(H(lo - 1, lo - 1)) + std::abs(H(lo, lo)), h_norm * 1e-6);
      if (std::abs(H(lo, lo - 1)) <= eps * scale) {
        H(lo, lo - 1) = Complex(0.0, 0.0);
        break;
      }
      lo--;
    }

    if (lo == hi) {
      eigs.push_back(H(hi, hi));
      hi--;
      iter = 0;
      continue;
    }

    if (lo + 1 == hi) {
      const auto [l1, l2] = solve_2x2(H(lo, lo), H(lo, hi), H(hi, lo), H(hi, hi));
      eigs.push_back(l1);
      eigs.push_back(l2);
      if (lo == 0) break;
      hi = lo - 1;
      iter = 0;
      continue;
    }

    if (++total_iter > max_total) {
      throw std::runtime_error("ploke::topalg::detail::complex_eigenvalues: complex QR did not converge");
    }
    iter++;

    // Select shift: Wilkinson shift on trailing 2x2, or complex exceptional shift every 10 steps.
    Complex mu;
    if (iter % 10 == 0) {
      const double step_scale = std::abs(H(hi, hi - 1)) + std::abs(H(hi - 1, hi - 2));
      const double r = step_scale > 0.0 ? step_scale : (h_norm / static_cast<double>(n));
      mu = H(hi, hi) + std::polar(0.75 * r, 0.731 * static_cast<double>(iter));
    } else {
      const auto [l1, l2] = solve_2x2(H(hi - 1, hi - 1), H(hi - 1, hi), H(hi, hi - 1), H(hi, hi));
      mu = (std::abs(l1 - H(hi, hi)) <= std::abs(l2 - H(hi, hi))) ? l1 : l2;
    }

    // Explicit shifted Givens QR step on H[lo..hi, lo..hi]:
    //   H - mu I = Q R, then H <- R Q + mu I.
    for (std::size_t k = lo; k <= hi; k++) H(k, k) -= mu;

    for (std::size_t k = lo; k < hi; k++) {
      const Complex a = H(k, k);
      const Complex b = H(k + 1, k);
      const double abs_b = std::abs(b);
      if (abs_b == 0.0) {
        cs[k] = 1.0;
        sn[k] = Complex(0.0, 0.0);
        continue;
      }
      const double abs_a = std::abs(a);
      const double r = std::hypot(abs_a, abs_b);
      const double c = abs_a / r;
      const Complex s = abs_a > 0.0 ? ((a / abs_a) * std::conj(b) / r) : (std::conj(b) / abs_b);
      cs[k] = c;
      sn[k] = s;

      for (std::size_t j = k; j <= hi; j++) {
        const Complex t0 = c * H(k, j) + s * H(k + 1, j);
        const Complex t1 = -std::conj(s) * H(k, j) + c * H(k + 1, j);
        H(k, j) = t0;
        H(k + 1, j) = t1;
      }
      H(k + 1, k) = Complex(0.0, 0.0);
    }

    for (std::size_t k = lo; k < hi; k++) {
      const double c = cs[k];
      const Complex s = sn[k];
      if (s == Complex(0.0, 0.0)) continue;
      const std::size_t row_end = std::min(k + 1, hi);
      for (std::size_t i = lo; i <= row_end; i++) {
        const Complex t0 = c * H(i, k) + std::conj(s) * H(i, k + 1);
        const Complex t1 = -s * H(i, k) + c * H(i, k + 1);
        H(i, k) = t0;
        H(i, k + 1) = t1;
      }
    }

    for (std::size_t k = lo; k <= hi; k++) H(k, k) += mu;
  }

  return eigs;
}

struct HermitianEigen {
  std::vector<double> values;                 // ascending length n
  std::vector<std::vector<Complex>> vectors;  // vectors[k] is unit eigenvector for values[k]
};

// Direct cyclic complex Hermitian Jacobi eigensolver.
// Eliminates complex off-diagonal pivots directly via 2x2 unitary Givens rotations without
// doubled 2n x 2n spectrum clustering, guaranteeing exact scale-invariant convergence down
// to ||H|| <= 1e-15 and exact orthonormal complex eigenbases for arbitrary degeneracies.
inline HermitianEigen hermitian_eigen(const Operator& H, double hermiticity_tol = 1e-6) {
  validate_operator_finite(H, "ploke::topalg::detail::hermitian_eigen");
  const std::size_t n = H.n;

  double max_asym = 0.0;
  for (std::size_t i = 0; i < n; i++) {
    for (std::size_t j = i; j < n; j++) {
      max_asym = std::max(max_asym, std::abs(H(i, j) - std::conj(H(j, i))));
    }
  }

  // Scaled Frobenius norm (underflow- and overflow-safe down to ||H|| ~ 1e-150).
  double norm_scale = 0.0;
  double norm_ssq = 1.0;
  for (const Complex& z : H.a) {
    const double v = std::abs(z);
    if (v == 0.0) continue;
    if (norm_scale < v) {
      const double r = norm_scale / v;
      norm_ssq = 1.0 + norm_ssq * r * r;
      norm_scale = v;
    } else {
      const double r = v / norm_scale;
      norm_ssq += r * r;
    }
  }
  const double scale = norm_scale * std::sqrt(norm_ssq);

  if (max_asym > hermiticity_tol * std::max(1.0, scale)) {
    throw std::invalid_argument("ploke::topalg::detail::hermitian_eigen: matrix is not Hermitian");
  }

  // Exact Hermitian symmetrization.
  Operator A(n);
  for (std::size_t i = 0; i < n; i++) {
    A(i, i) = Complex(H(i, i).real(), 0.0);
    for (std::size_t j = i + 1; j < n; j++) {
      const Complex h = Complex(0.5, 0.0) * (H(i, j) + std::conj(H(j, i)));
      A(i, j) = h;
      A(j, i) = std::conj(h);
    }
  }
  Operator U = Operator::identity(n);

  if (scale > 0.0 && n > 1) {
    const double eps_stop = 1e-15 * scale;
    const double eps_pivot = 1e-16 * scale;
    for (int sweep = 0; sweep < 80; sweep++) {
      double max_off = 0.0;
      for (std::size_t p = 0; p < n; p++) {
        for (std::size_t q = p + 1; q < n; q++) {
          max_off = std::max(max_off, std::abs(A(p, q)));
        }
      }
      if (max_off <= eps_stop) break;

      for (std::size_t p = 0; p < n; p++) {
        for (std::size_t q = p + 1; q < n; q++) {
          const Complex apq = A(p, q);
          const double r = std::abs(apq);
          if (r <= eps_pivot) continue;

          const Complex u = apq / r;
          const Complex u_conj = std::conj(u);
          const double app = A(p, p).real();
          const double aqq = A(q, q).real();
          const double tau = (aqq - app) / (2.0 * r);
          const double t = (tau >= 0.0)
                               ? (1.0 / (tau + std::hypot(1.0, tau)))
                               : (-1.0 / (-tau + std::hypot(1.0, tau)));
          const double c = 1.0 / std::hypot(1.0, t);
          const double s = t * c;
          const Complex su = s * u;
          const Complex su_conj = s * u_conj;

          A(p, p) = Complex(app - t * r, 0.0);
          A(q, q) = Complex(aqq + t * r, 0.0);
          A(p, q) = Complex(0.0, 0.0);
          A(q, p) = Complex(0.0, 0.0);

          for (std::size_t k = 0; k < n; k++) {
            if (k == p || k == q) continue;
            const Complex akp = A(k, p);
            const Complex akq = A(k, q);
            const Complex new_kp = c * akp - su_conj * akq;
            const Complex new_kq = su * akp + c * akq;
            A(k, p) = new_kp;
            A(p, k) = std::conj(new_kp);
            A(k, q) = new_kq;
            A(q, k) = std::conj(new_kq);
          }

          for (std::size_t k = 0; k < n; k++) {
            const Complex ukp = U(k, p);
            const Complex ukq = U(k, q);
            U(k, p) = c * ukp - su_conj * ukq;
            U(k, q) = su * ukp + c * ukq;
          }
        }
      }
    }
  }

  std::vector<std::size_t> order(n);
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return A(a, a).real() < A(b, b).real();
  });

  HermitianEigen out;
  out.values.resize(n);
  out.vectors.resize(n, std::vector<Complex>(n));
  for (std::size_t col = 0; col < n; col++) {
    const std::size_t src = order[col];
    out.values[col] = A(src, src).real();

    std::size_t pivot_row = 0;
    double best_mag = -1.0;
    for (std::size_t r = 0; r < n; r++) {
      const double mag = std::abs(U(r, src));
      if (mag > best_mag) {
        best_mag = mag;
        pivot_row = r;
      }
    }
    Complex phase(1.0, 0.0);
    if (best_mag > 0.0) {
      phase = std::conj(U(pivot_row, src)) / best_mag;
    }
    for (std::size_t r = 0; r < n; r++) {
      out.vectors[col][r] = U(r, src) * phase;
    }
  }
  return out;
}

// Exact O(N^3) Hungarian / Jonker-Volgenant min-cost bipartite assignment for a finite square
// cost matrix of size N x N.
inline double hungarian_min_cost(const std::vector<std::vector<double>>& cost) {
  const std::size_t n = cost.size();
  if (n == 0) return 0.0;
  const double inf = std::numeric_limits<double>::infinity();
  std::vector<double> u(n + 1, 0.0), v(n + 1, 0.0), minv(n + 1);
  std::vector<std::size_t> p(n + 1, 0), way(n + 1, 0);
  std::vector<char> used(n + 1);

  for (std::size_t i = 1; i <= n; i++) {
    p[0] = i;
    std::size_t j0 = 0;
    std::fill(minv.begin(), minv.end(), inf);
    std::fill(used.begin(), used.end(), 0);
    do {
      used[j0] = 1;
      const std::size_t i0 = p[j0];
      double delta = inf;
      std::size_t j1 = 0;
      for (std::size_t j = 1; j <= n; j++) {
        if (used[j]) continue;
        const double cur = cost[i0 - 1][j - 1] - u[i0] - v[j];
        if (cur < minv[j]) {
          minv[j] = cur;
          way[j] = j0;
        }
        if (minv[j] < delta) {
          delta = minv[j];
          j1 = j;
        }
      }
      for (std::size_t j = 0; j <= n; j++) {
        if (used[j]) {
          u[p[j]] += delta;
          v[j] -= delta;
        } else {
          minv[j] -= delta;
        }
      }
      j0 = j1;
    } while (p[j0] != 0);
    do {
      const std::size_t j1 = way[j0];
      p[j0] = p[j1];
      j0 = j1;
    } while (j0 != 0);
  }

  double total = 0.0;
  for (std::size_t j = 1; j <= n; j++) {
    if (p[j] != 0) total += cost[p[j] - 1][j - 1];
  }
  return total;
}

// Augmenting-path DFS checking whether every mandatory left vertex can be matched into the right
// side of a bipartite graph defined by adjacency list `adj`.
inline bool can_cover_mandatory(
    const std::vector<std::size_t>& mandatory_left,
    std::size_t n_right,
    const std::vector<std::vector<std::size_t>>& adj) {
  std::vector<std::optional<std::size_t>> match_r(n_right, std::nullopt);
  std::vector<int> seen(n_right, 0);
  int stamp = 0;

  auto dfs = [&](auto&& self, std::size_t u) -> bool {
    for (std::size_t v : adj[u]) {
      if (seen[v] == stamp) continue;
      seen[v] = stamp;
      if (!match_r[v].has_value() || self(self, *match_r[v])) {
        match_r[v] = u;
        return true;
      }
    }
    return false;
  };

  for (std::size_t u : mandatory_left) {
    stamp++;
    if (!dfs(dfs, u)) return false;
  }
  return true;
}

// Minimal covering arc on S^1 of a set of non-zero complex eigenvalues: 2*pi - max angular gap.
// Invariant under global U(1) phase shifts; returns 0 for identical phases and <= 2*pi always.
inline double circular_phase_spread(const std::vector<Complex>& eigs) {
  std::vector<double> angles;
  angles.reserve(eigs.size());
  for (const Complex& z : eigs) {
    if (std::abs(z) <= 1e-14) continue;
    double a = std::arg(z);
    if (a < 0.0) a += 2.0 * std::numbers::pi;
    angles.push_back(a);
  }
  if (angles.size() <= 1) return 0.0;
  std::sort(angles.begin(), angles.end());
  double max_gap = 0.0;
  for (std::size_t i = 0; i + 1 < angles.size(); i++) {
    max_gap = std::max(max_gap, angles[i + 1] - angles[i]);
  }
  const double wrap_gap = (2.0 * std::numbers::pi - angles.back()) + angles.front();
  max_gap = std::max(max_gap, wrap_gap);
  return std::clamp(2.0 * std::numbers::pi - max_gap, 0.0, 2.0 * std::numbers::pi);
}

}  // namespace detail

// ============================================================================
// 1. Takens Delay Embedding & Metric Vietoris-Rips Persistent Homology
// ============================================================================

inline std::vector<std::vector<double>> takens_embed(
    const std::vector<double>& series,
    std::size_t dim,
    std::size_t delay = 1) {
  if (dim == 0 || delay == 0) {
    throw std::invalid_argument("ploke::topalg::takens_embed: dim and delay must be >= 1");
  }
  if (series.empty()) {
    throw std::invalid_argument("ploke::topalg::takens_embed: series must be non-empty");
  }
  for (double x : series) {
    if (!std::isfinite(x)) {
      throw std::invalid_argument("ploke::topalg::takens_embed: series contains NaN or Inf");
    }
  }
  if (dim - 1 > (series.size() - 1) / delay) {
    throw std::invalid_argument("ploke::topalg::takens_embed: series too short for (dim, delay)");
  }
  const std::size_t span = (dim - 1) * delay;
  const std::size_t n_pts = series.size() - span;
  std::vector<std::vector<double>> cloud(n_pts, std::vector<double>(dim, 0.0));
  for (std::size_t i = 0; i < n_pts; i++) {
    for (std::size_t d = 0; d < dim; d++) cloud[i][d] = series[i + d * delay];
  }
  return cloud;
}

inline std::vector<std::vector<double>> takens_embed(
    const std::vector<std::vector<double>>& series,
    std::size_t dim,
    std::size_t delay = 1) {
  if (dim == 0 || delay == 0) {
    throw std::invalid_argument("ploke::topalg::takens_embed: dim and delay must be >= 1");
  }
  if (series.empty() || series[0].empty()) {
    throw std::invalid_argument("ploke::topalg::takens_embed: multivariate series must be non-empty");
  }
  const std::size_t channels = series[0].size();
  for (const auto& row : series) {
    if (row.size() != channels) {
      throw std::invalid_argument("ploke::topalg::takens_embed: non-uniform channel dimension");
    }
    for (double x : row) {
      if (!std::isfinite(x)) {
        throw std::invalid_argument("ploke::topalg::takens_embed: multivariate series contains NaN or Inf");
      }
    }
  }
  if (dim - 1 > (series.size() - 1) / delay) {
    throw std::invalid_argument("ploke::topalg::takens_embed: series too short for (dim, delay)");
  }
  const std::size_t span = (dim - 1) * delay;
  const std::size_t n_pts = series.size() - span;
  std::vector<std::vector<double>> cloud(n_pts, std::vector<double>(dim * channels, 0.0));
  for (std::size_t i = 0; i < n_pts; i++) {
    for (std::size_t d = 0; d < dim; d++) {
      for (std::size_t c = 0; c < channels; c++) {
        cloud[i][d * channels + c] = series[i + d * delay][c];
      }
    }
  }
  return cloud;
}

inline calx::linalg::Matrix pairwise_distance_matrix(const std::vector<std::vector<double>>& points) {
  if (points.empty() || points[0].empty()) {
    throw std::invalid_argument("ploke::topalg::pairwise_distance_matrix: point cloud must be non-empty");
  }
  const std::size_t n = points.size();
  const std::size_t dim = points[0].size();
  for (const auto& p : points) {
    if (p.size() != dim) {
      throw std::invalid_argument("ploke::topalg::pairwise_distance_matrix: ragged point cloud");
    }
    for (double x : p) {
      if (!std::isfinite(x)) {
        throw std::invalid_argument("ploke::topalg::pairwise_distance_matrix: non-finite coordinate");
      }
    }
  }
  calx::linalg::Matrix D(n);
  for (std::size_t i = 0; i < n; i++) {
    D(i, i) = 0.0;
    for (std::size_t j = i + 1; j < n; j++) {
      double ssq = 0.0;
      for (std::size_t k = 0; k < dim; k++) {
        const double diff = points[i][k] - points[j][k];
        ssq += diff * diff;
      }
      const double dist = std::sqrt(ssq);
      D(i, j) = dist;
      D(j, i) = dist;
    }
  }
  return D;
}

struct MetricPersistenceBar {
  std::size_t dimension = 0;
  std::size_t birth_stage = 0;
  std::optional<std::size_t> death_stage;
  double birth_radius = 0.0;
  std::optional<double> death_radius;
  bool is_essential = false;

  double lifetime() const {
    return death_radius.has_value() ? (*death_radius - birth_radius)
                                    : std::numeric_limits<double>::infinity();
  }
};

struct BettiCurveSample {
  double radius = 0.0;
  std::array<std::size_t, 3> betti{0, 0, 0};
};

struct RipsPersistenceResult {
  std::size_t n_points = 0;
  std::size_t max_dim = 2;
  std::size_t n_edges = 0;
  std::size_t n_triangles = 0;
  std::size_t n_tetrahedra = 0;
  std::size_t n_stages = 0;
  double max_radius = 0.0;

  std::vector<double> stage_radii;
  morphe::topology::PersistenceDiagram raw_diagram;
  std::vector<MetricPersistenceBar> bars;
  std::vector<MetricPersistenceBar> bars_h0;
  std::vector<MetricPersistenceBar> bars_h1;
  std::vector<MetricPersistenceBar> bars_h2;

  std::array<std::size_t, 3> betti_at_max_radius{0, 0, 0};
  std::vector<BettiCurveSample> betti_curve;

  double total_persistence_h0 = 0.0;
  double total_persistence_h1 = 0.0;
  double total_persistence_h2 = 0.0;
  double max_lifetime_h0 = 0.0;
  double max_lifetime_h1 = 0.0;
  double max_lifetime_h2 = 0.0;
  double persistence_entropy_h0 = 0.0;
  double persistence_entropy_h1 = 0.0;
  double persistence_entropy_h2 = 0.0;

  phainein::rep::LossManifest loss_manifest;

  std::array<std::size_t, 3> betti_at(double radius) const {
    if (!std::isfinite(radius) || radius < 0.0) {
      throw std::invalid_argument("ploke::topalg::RipsPersistenceResult::betti_at: radius must be finite and >= 0");
    }
    if (stage_radii.empty()) return {0, 0, 0};
    auto it = std::upper_bound(stage_radii.begin(), stage_radii.end(), radius);
    const std::size_t stage = (it == stage_radii.begin())
                                  ? 0
                                  : static_cast<std::size_t>((it - stage_radii.begin()) - 1);
    return {
        raw_diagram.betti(0, stage),
        raw_diagram.betti(1, stage),
        raw_diagram.betti(2, stage),
    };
  }

  std::vector<MetricPersistenceBar> bars_in_dimension(std::size_t dimension) const {
    std::vector<MetricPersistenceBar> out;
    for (const auto& b : bars) {
      if (b.dimension == dimension) out.push_back(b);
    }
    return out;
  }
};

inline RipsPersistenceResult rips_persistent_homology_from_distances(
    const calx::linalg::Matrix& dist_matrix,
    double max_radius,
    std::size_t max_dim = 2) {
  const std::size_t n = dist_matrix.n;
  if (n == 0 || dist_matrix.a.size() != n * n) {
    throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: empty or malformed distance matrix");
  }
  if (!std::isfinite(max_radius) || max_radius < 0.0) {
    throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: max_radius must be finite and >= 0");
  }
  if (max_dim > 3) {
    throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: max_dim must be in [0, 3]");
  }

  for (std::size_t i = 0; i < n; i++) {
    const double d_ii = dist_matrix(i, i);
    if (!std::isfinite(d_ii) || d_ii < 0.0 || d_ii > 1e-12) {
      throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: diagonal must be zero");
    }
    for (std::size_t j = i + 1; j < n; j++) {
      const double dij = dist_matrix(i, j);
      const double dji = dist_matrix(j, i);
      if (!std::isfinite(dij) || !std::isfinite(dji) || dij < 0.0 || dji < 0.0) {
        throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: distances must be finite and non-negative");
      }
      if (std::fabs(dij - dji) > 1e-9 * (1.0 + std::max(dij, dji))) {
        throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: distance matrix is not symmetric");
      }
    }
  }

  // Collect all candidate edges with d(i, j) <= max_radius.
  struct RawEdge {
    std::size_t u, v;
    double dist;
  };
  std::vector<RawEdge> raw_edges;
  std::vector<double> all_radii;
  if (max_dim >= 1) {
    for (std::size_t i = 0; i < n; i++) {
      for (std::size_t j = i + 1; j < n; j++) {
        const double d = 0.5 * (dist_matrix(i, j) + dist_matrix(j, i));
        if (d <= max_radius) {
          raw_edges.push_back({i, j, d});
          all_radii.push_back(d);
        }
      }
    }
  }

  // Quantize distinct sorted radii into exact integer filtration stages 0, 1, ..., S.
  // Stage 0 corresponds to radius 0.0 (all 0-cells enter at stage 0).
  std::sort(all_radii.begin(), all_radii.end());
  std::vector<double> stage_radii{0.0};
  for (double r : all_radii) {
    if (r <= 1e-15) continue;
    const double prev = stage_radii.back();
    const double tol = prev > 0.0 ? (1e-12 * prev) : 1e-15;
    if (r - prev > tol) {
      stage_radii.push_back(r);
    }
  }

  auto radius_to_stage = [&](double r) -> std::size_t {
    if (r <= 1e-15) return 0;
    auto it = std::lower_bound(stage_radii.begin(), stage_radii.end(), r);
    if (it == stage_radii.end()) return stage_radii.size() - 1;
    std::size_t idx = static_cast<std::size_t>(it - stage_radii.begin());
    if (idx > 0 && std::fabs(r - stage_radii[idx - 1]) < std::fabs(stage_radii[idx] - r)) {
      idx--;
    }
    return idx;
  };

  // Build exact morphe::topology::CWComplex and morphe::topology::Filtration.
  morphe::topology::CWComplex X;
  X.name = "vietoris_rips";
  X.vertices = n;

  morphe::topology::Filtration F;
  F.vertex.assign(n, 0);

  constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
  std::vector<std::size_t> edge_index(n * n, kNone);
  std::vector<std::vector<std::size_t>> nbrs(n);  // strictly higher-index neighbors

  X.edges.reserve(raw_edges.size());
  F.edge.reserve(raw_edges.size());
  for (const auto& e : raw_edges) {
    const std::size_t eid = X.edges.size();
    const std::size_t st = radius_to_stage(e.dist);
    X.edges.push_back({e.u, e.v});
    F.edge.push_back(st);
    edge_index[e.u * n + e.v] = eid;
    edge_index[e.v * n + e.u] = eid;
    nbrs[e.u].push_back(e.v);
  }
  for (auto& adj : nbrs) std::sort(adj.begin(), adj.end());

  // 2-cells: oriented triangles (i < j < k) with attaching word +e_ij + e_jk - e_ik.
  std::map<std::array<std::size_t, 3>, std::size_t> tri_index;
  if (max_dim >= 2) {
    for (std::size_t i = 0; i < n; i++) {
      const auto& ni = nbrs[i];
      for (std::size_t a = 0; a < ni.size(); a++) {
        const std::size_t j = ni[a];
        const std::size_t e_ij = edge_index[i * n + j];
        for (std::size_t b = a + 1; b < ni.size(); b++) {
          const std::size_t k = ni[b];
          const std::size_t e_jk = edge_index[j * n + k];
          if (e_jk == kNone) continue;
          const std::size_t e_ik = edge_index[i * n + k];
          const std::size_t fid = X.faces.size();
          morphe::topology::Face f;
          f.base = i;
          f.boundary = {{e_ij, 1}, {e_jk, 1}, {e_ik, -1}};
          X.faces.push_back(std::move(f));
          F.face.push_back(std::max({F.edge[e_ij], F.edge[e_jk], F.edge[e_ik]}));
          if (max_dim >= 3) tri_index[{i, j, k}] = fid;
        }
      }
    }
  }

  // Optional 3-cells: oriented tetrahedra (i < j < k < l) in X.higher[0].
  if (max_dim >= 3 && !X.faces.empty()) {
    std::vector<morphe::algebra::Vector> tets;
    std::vector<std::size_t> tet_stages;
    for (std::size_t i = 0; i < n; i++) {
      const auto& ni = nbrs[i];
      for (std::size_t a = 0; a < ni.size(); a++) {
        const std::size_t j = ni[a];
        for (std::size_t b = a + 1; b < ni.size(); b++) {
          const std::size_t k = ni[b];
          if (edge_index[j * n + k] == kNone) continue;
          for (std::size_t c = b + 1; c < ni.size(); c++) {
            const std::size_t l = ni[c];
            if (edge_index[j * n + l] == kNone || edge_index[k * n + l] == kNone) continue;
            const std::size_t f_ijk = tri_index.at({i, j, k});
            const std::size_t f_ijl = tri_index.at({i, j, l});
            const std::size_t f_ikl = tri_index.at({i, k, l});
            const std::size_t f_jkl = tri_index.at({j, k, l});
            morphe::algebra::Vector bnd = {
                {f_ijk, morphe::arithmetic::Integer(-1)},
                {f_ijl, morphe::arithmetic::Integer(1)},
                {f_ikl, morphe::arithmetic::Integer(-1)},
                {f_jkl, morphe::arithmetic::Integer(1)},
            };
            std::sort(bnd.begin(), bnd.end(),
                      [](const auto& x, const auto& y) { return x.index < y.index; });
            tets.push_back(std::move(bnd));
            tet_stages.push_back(std::max({F.face[f_ijk], F.face[f_ijl], F.face[f_ikl], F.face[f_jkl]}));
          }
        }
      }
    }
    if (!tets.empty()) {
      X.higher.push_back(std::move(tets));
      F.higher.push_back(std::move(tet_stages));
    }
  }

  // Run exact Z/2 persistent homology directly via morphe::topology.
  const morphe::topology::PersistenceDiagram diag = morphe::topology::persistent_homology(X, F, false);

  RipsPersistenceResult res;
  res.n_points = n;
  res.max_dim = max_dim;
  res.n_edges = X.edges.size();
  res.n_triangles = X.faces.size();
  res.n_tetrahedra = X.higher.empty() ? 0 : X.higher[0].size();
  res.n_stages = stage_radii.size();
  res.max_radius = max_radius;
  res.stage_radii = stage_radii;
  res.raw_diagram = diag;

  for (const auto& I : diag.intervals) {
    MetricPersistenceBar bar;
    bar.dimension = I.dimension;
    bar.birth_stage = I.birth;
    bar.death_stage = I.death;
    bar.birth_radius = stage_radii.at(I.birth);
    if (I.death.has_value()) {
      bar.death_radius = stage_radii.at(*I.death);
      bar.is_essential = false;
      if (*bar.death_radius <= bar.birth_radius) continue;
    } else {
      bar.death_radius = std::nullopt;
      bar.is_essential = true;
    }
    res.bars.push_back(bar);
    if (bar.dimension == 0) res.bars_h0.push_back(bar);
    else if (bar.dimension == 1) res.bars_h1.push_back(bar);
    else if (bar.dimension == 2) res.bars_h2.push_back(bar);
  }

  const std::size_t last_stage = stage_radii.size() - 1;
  res.betti_at_max_radius = {
      diag.betti(0, last_stage),
      diag.betti(1, last_stage),
      diag.betti(2, last_stage),
  };

  res.betti_curve.reserve(stage_radii.size());
  for (std::size_t s = 0; s < stage_radii.size(); s++) {
    res.betti_curve.push_back({
        stage_radii[s],
        {diag.betti(0, s), diag.betti(1, s), diag.betti(2, s)},
    });
  }

  auto summarize_dim = [](const std::vector<MetricPersistenceBar>& dim_bars,
                          double& total_p,
                          double& max_l,
                          double& entropy) {
    std::vector<double> lifetimes;
    total_p = 0.0;
    max_l = 0.0;
    for (const auto& b : dim_bars) {
      if (b.is_essential) continue;
      const double l = b.lifetime();
      if (l > 0.0) {
        lifetimes.push_back(l);
        total_p += l;
        max_l = std::max(max_l, l);
      }
    }
    entropy = 0.0;
    if (total_p > 0.0) {
      for (double l : lifetimes) {
        const double p = l / total_p;
        if (p > 0.0) entropy -= p * std::log(p);
      }
    }
  };

  summarize_dim(res.bars_h0, res.total_persistence_h0, res.max_lifetime_h0, res.persistence_entropy_h0);
  summarize_dim(res.bars_h1, res.total_persistence_h1, res.max_lifetime_h1, res.persistence_entropy_h1);
  summarize_dim(res.bars_h2, res.total_persistence_h2, res.max_lifetime_h2, res.persistence_entropy_h2);

  res.loss_manifest.representation_name = "vietoris_rips_z2_persistence";
  res.loss_manifest.algebraic_target =
      "Filtered Vietoris-Rips CW complex -> Z/2 persistence module (morphe::topology::persistent_homology)";
  res.loss_manifest.preserved = {
      "metric pairwise proximity topology up to max_radius",
      "exact Z/2 persistent homology barcodes and Betti curves (H0, H1, H2)",
      "bottleneck and 1-Wasserstein stability under metric perturbations",
      "total persistence and normalized persistence entropy of finite lifetimes",
  };
  res.loss_manifest.lost = {
      "ambient coordinates, rigid motions, and temporal ordering beyond pairwise distances",
      "odd-prime torsion homology subgroups (coefficients reduced to Z/2)",
      "higher simplices above max_dim and topological events above max_radius",
  };
  res.loss_manifest.reversible = false;

  return res;
}

inline RipsPersistenceResult rips_persistent_homology_from_distances(
    const std::vector<std::vector<double>>& dist_matrix,
    double max_radius,
    std::size_t max_dim = 2) {
  if (dist_matrix.empty()) {
    throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: empty distance matrix");
  }
  const std::size_t n = dist_matrix.size();
  calx::linalg::Matrix D(n);
  for (std::size_t i = 0; i < n; i++) {
    if (dist_matrix[i].size() != n) {
      throw std::invalid_argument("ploke::topalg::rips_persistent_homology_from_distances: distance matrix must be square");
    }
    for (std::size_t j = 0; j < n; j++) D(i, j) = dist_matrix[i][j];
  }
  return rips_persistent_homology_from_distances(D, max_radius, max_dim);
}

inline RipsPersistenceResult rips_persistent_homology(
    const std::vector<std::vector<double>>& points,
    double max_radius,
    std::size_t max_dim = 2) {
  return rips_persistent_homology_from_distances(pairwise_distance_matrix(points), max_radius, max_dim);
}

// Exact 1-Wasserstein distance (L_inf ground metric) between two persistence diagrams of a given
// dimension, computed via exact O((m+n)^3) Hungarian optimal bipartite matching with diagonal
// projections.
inline double diagram_wasserstein_1(
    const std::vector<MetricPersistenceBar>& d1,
    const std::vector<MetricPersistenceBar>& d2) {
  std::vector<std::pair<double, double>> a, b;
  std::vector<double> ess1, ess2;

  auto ingest = [](const std::vector<MetricPersistenceBar>& src,
                   std::vector<std::pair<double, double>>& fin,
                   std::vector<double>& ess) {
    for (const auto& bar : src) {
      if (!std::isfinite(bar.birth_radius)) {
        throw std::invalid_argument("ploke::topalg::diagram_wasserstein_1: non-finite birth_radius");
      }
      if (bar.is_essential || !bar.death_radius.has_value()) {
        ess.push_back(bar.birth_radius);
      } else {
        if (!std::isfinite(*bar.death_radius) || *bar.death_radius < bar.birth_radius) {
          throw std::invalid_argument("ploke::topalg::diagram_wasserstein_1: invalid death_radius");
        }
        if (*bar.death_radius > bar.birth_radius) {
          fin.emplace_back(bar.birth_radius, *bar.death_radius);
        }
      }
    }
  };

  ingest(d1, a, ess1);
  ingest(d2, b, ess2);

  if (ess1.size() != ess2.size()) {
    return std::numeric_limits<double>::infinity();
  }
  std::sort(ess1.begin(), ess1.end());
  std::sort(ess2.begin(), ess2.end());
  double ess_cost = 0.0;
  for (std::size_t i = 0; i < ess1.size(); i++) ess_cost += std::fabs(ess1[i] - ess2[i]);

  const std::size_t m = a.size();
  const std::size_t n = b.size();
  if (m == 0 && n == 0) return ess_cost;

  // Square (m + n) x (m + n) finite cost matrix:
  //   top-left (m x n): ||a_i - b_j||_inf
  //   top-right (m x m): d_inf(a_i, Delta) = (d_i - b_i) / 2
  //   bottom-left (n x n): d_inf(b_j, Delta) = (d'_j - b'_j) / 2
  //   bottom-right (n x m): 0
  const std::size_t N = m + n;
  std::vector<std::vector<double>> cost(N, std::vector<double>(N, 0.0));
  for (std::size_t i = 0; i < m; i++) {
    for (std::size_t j = 0; j < n; j++) {
      cost[i][j] = std::max(std::fabs(a[i].first - b[j].first), std::fabs(a[i].second - b[j].second));
    }
    const double diag_a = 0.5 * (a[i].second - a[i].first);
    for (std::size_t k = 0; k < m; k++) cost[i][n + k] = diag_a;
  }
  for (std::size_t j = 0; j < n; j++) {
    const double diag_b = 0.5 * (b[j].second - b[j].first);
    for (std::size_t r = 0; r < n; r++) cost[m + r][j] = diag_b;
  }

  return ess_cost + detail::hungarian_min_cost(cost);
}

inline double diagram_wasserstein_1(
    const RipsPersistenceResult& r1,
    const RipsPersistenceResult& r2,
    std::size_t dimension) {
  return diagram_wasserstein_1(r1.bars_in_dimension(dimension), r2.bars_in_dimension(dimension));
}

// Exact bottleneck distance (L_inf) between two persistence diagrams of a given dimension via
// binary search over sorted candidate distances and Mendelsohn-Dulmage bipartite covering tests.
inline double diagram_bottleneck(
    const std::vector<MetricPersistenceBar>& d1,
    const std::vector<MetricPersistenceBar>& d2) {
  std::vector<std::pair<double, double>> a, b;
  std::vector<double> ess1, ess2;

  auto ingest = [](const std::vector<MetricPersistenceBar>& src,
                   std::vector<std::pair<double, double>>& fin,
                   std::vector<double>& ess) {
    for (const auto& bar : src) {
      if (!std::isfinite(bar.birth_radius)) {
        throw std::invalid_argument("ploke::topalg::diagram_bottleneck: non-finite birth_radius");
      }
      if (bar.is_essential || !bar.death_radius.has_value()) {
        ess.push_back(bar.birth_radius);
      } else {
        if (!std::isfinite(*bar.death_radius) || *bar.death_radius < bar.birth_radius) {
          throw std::invalid_argument("ploke::topalg::diagram_bottleneck: invalid death_radius");
        }
        if (*bar.death_radius > bar.birth_radius) {
          fin.emplace_back(bar.birth_radius, *bar.death_radius);
        }
      }
    }
  };

  ingest(d1, a, ess1);
  ingest(d2, b, ess2);

  if (ess1.size() != ess2.size()) {
    return std::numeric_limits<double>::infinity();
  }
  std::sort(ess1.begin(), ess1.end());
  std::sort(ess2.begin(), ess2.end());
  double ess_max = 0.0;
  for (std::size_t i = 0; i < ess1.size(); i++) ess_max = std::max(ess_max, std::fabs(ess1[i] - ess2[i]));

  const std::size_t m = a.size();
  const std::size_t n = b.size();
  if (m == 0 && n == 0) return ess_max;

  std::vector<double> diag_a(m), diag_b(n);
  std::vector<double> candidates{0.0};
  candidates.reserve(m * n + m + n + 1);
  for (std::size_t i = 0; i < m; i++) {
    diag_a[i] = 0.5 * (a[i].second - a[i].first);
    candidates.push_back(diag_a[i]);
  }
  for (std::size_t j = 0; j < n; j++) {
    diag_b[j] = 0.5 * (b[j].second - b[j].first);
    candidates.push_back(diag_b[j]);
  }
  std::vector<std::vector<double>> dist(m, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < m; i++) {
    for (std::size_t j = 0; j < n; j++) {
      const double w = std::max(std::fabs(a[i].first - b[j].first), std::fabs(a[i].second - b[j].second));
      dist[i][j] = w;
      candidates.push_back(w);
    }
  }

  std::sort(candidates.begin(), candidates.end());
  candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());

  auto feasible = [&](double t) -> bool {
    std::vector<std::size_t> must_a, must_b;
    for (std::size_t i = 0; i < m; i++) {
      if (diag_a[i] > t) must_a.push_back(i);
    }
    for (std::size_t j = 0; j < n; j++) {
      if (diag_b[j] > t) must_b.push_back(j);
    }
    if (must_a.empty() && must_b.empty()) return true;

    std::vector<std::vector<std::size_t>> adj_ab(m), adj_ba(n);
    for (std::size_t i = 0; i < m; i++) {
      for (std::size_t j = 0; j < n; j++) {
        if (dist[i][j] <= t) {
          adj_ab[i].push_back(j);
          adj_ba[j].push_back(i);
        }
      }
    }
    return detail::can_cover_mandatory(must_a, n, adj_ab) &&
           detail::can_cover_mandatory(must_b, m, adj_ba);
  };

  std::size_t lo = 0;
  std::size_t hi = candidates.size() - 1;
  while (lo < hi) {
    const std::size_t mid = lo + (hi - lo) / 2;
    if (feasible(candidates[mid])) hi = mid;
    else lo = mid + 1;
  }

  return std::max(ess_max, candidates[lo]);
}

inline double diagram_bottleneck(
    const RipsPersistenceResult& r1,
    const RipsPersistenceResult& r2,
    std::size_t dimension) {
  return diagram_bottleneck(r1.bars_in_dimension(dimension), r2.bars_in_dimension(dimension));
}

// ============================================================================
// 2. Discrete Conley Index & Morse Decomposition
// ============================================================================

enum class MorseSetKind {
  Attractor,
  Repeller,
  Saddle,
  IsolatedFixedOrPeriodic,
};

struct MorseSet {
  std::size_t id = 0;
  std::vector<std::size_t> cells;
  std::vector<std::size_t> isolating_neighborhood;  // N_k = M_k U L_k
  std::vector<std::size_t> exit_set;                // L_k = out(M_k) \ M_k
  std::vector<std::size_t> entry_set;               // in(M_k) \ M_k
  std::size_t internal_edges = 0;
  std::size_t exit_edges = 0;
  std::size_t conley_betti_0 = 0;                   // beta_0(N_k, L_k)
  std::size_t conley_betti_1 = 0;                   // beta_1(N_k, L_k)
  long long conley_euler_characteristic = 0;        // chi(N_k, L_k) = beta_0 - beta_1
  MorseSetKind kind = MorseSetKind::IsolatedFixedOrPeriodic;
};

struct ConleyMorseResult {
  std::size_t n_cells = 0;
  std::size_t n_sccs = 0;
  std::vector<MorseSet> morse_sets;
  std::vector<std::size_t> transient_cells;
  std::vector<std::optional<std::size_t>> cell_to_morse_set;
  std::vector<std::pair<std::size_t, std::size_t>> morse_poset_edges;         // Hasse cover edges
  std::vector<std::pair<std::size_t, std::size_t>> morse_reachability_edges;  // transitive closure
  bool condensation_acyclic = true;
  bool morse_poset_acyclic = true;
  std::size_t n_attractors = 0;
  std::size_t n_saddles = 0;
  std::size_t n_repellers = 0;
  std::size_t n_isolated = 0;
  double transient_fraction = 0.0;
  phainein::rep::LossManifest loss_manifest;
};

inline ConleyMorseResult conley_morse_decomposition(
    std::size_t n_cells,
    const std::vector<std::vector<std::size_t>>& adjacency) {
  if (n_cells == 0) {
    throw std::invalid_argument("ploke::topalg::conley_morse_decomposition: n_cells must be >= 1");
  }
  if (adjacency.size() != n_cells) {
    throw std::invalid_argument("ploke::topalg::conley_morse_decomposition: adjacency size must equal n_cells");
  }

  // Deduplicate outgoing adjacency while preserving self-loops and validating bounds.
  std::vector<std::vector<std::size_t>> out_adj(n_cells), in_adj(n_cells);
  std::vector<bool> has_self_loop(n_cells, false);
  for (std::size_t u = 0; u < n_cells; u++) {
    std::vector<std::size_t> row = adjacency[u];
    for (std::size_t v : row) {
      if (v >= n_cells) {
        throw std::invalid_argument("ploke::topalg::conley_morse_decomposition: edge target out of range");
      }
    }
    std::sort(row.begin(), row.end());
    row.erase(std::unique(row.begin(), row.end()), row.end());
    for (std::size_t v : row) {
      if (v == u) has_self_loop[u] = true;
      in_adj[v].push_back(u);
    }
    out_adj[u] = std::move(row);
  }

  // Iterative Tarjan Strongly Connected Components (stack-safe for large cell maps).
  constexpr std::size_t kUnvisited = std::numeric_limits<std::size_t>::max();
  std::vector<std::size_t> disc(n_cells, kUnvisited), low(n_cells, 0);
  std::vector<bool> on_stack(n_cells, false);
  std::vector<std::size_t> tarjan_stack;
  std::vector<std::vector<std::size_t>> sccs_rev;
  std::size_t timer = 0;

  struct Frame {
    std::size_t u;
    std::size_t next_idx;
  };
  std::vector<Frame> call_stack;

  for (std::size_t start = 0; start < n_cells; start++) {
    if (disc[start] != kUnvisited) continue;
    disc[start] = low[start] = timer++;
    tarjan_stack.push_back(start);
    on_stack[start] = true;
    call_stack.push_back({start, 0});

    while (!call_stack.empty()) {
      auto& f = call_stack.back();
      const std::size_t u = f.u;
      if (f.next_idx < out_adj[u].size()) {
        const std::size_t v = out_adj[u][f.next_idx++];
        if (disc[v] == kUnvisited) {
          disc[v] = low[v] = timer++;
          tarjan_stack.push_back(v);
          on_stack[v] = true;
          call_stack.push_back({v, 0});
        } else if (on_stack[v]) {
          low[u] = std::min(low[u], disc[v]);
        }
      } else {
        if (low[u] == disc[u]) {
          std::vector<std::size_t> comp;
          while (true) {
            const std::size_t w = tarjan_stack.back();
            tarjan_stack.pop_back();
            on_stack[w] = false;
            comp.push_back(w);
            if (w == u) break;
          }
          std::sort(comp.begin(), comp.end());
          sccs_rev.push_back(std::move(comp));
        }
        call_stack.pop_back();
        if (!call_stack.empty()) {
          const std::size_t parent = call_stack.back().u;
          low[parent] = std::min(low[parent], low[u]);
        }
      }
    }
  }

  // Reverse Tarjan order into topological order (sources/repellers first, sinks/attractors last).
  std::reverse(sccs_rev.begin(), sccs_rev.end());
  const std::size_t n_sccs = sccs_rev.size();

  std::vector<std::size_t> cell_to_scc(n_cells, 0);
  for (std::size_t c = 0; c < n_sccs; c++) {
    for (std::size_t u : sccs_rev[c]) cell_to_scc[u] = c;
  }

  // Build condensation DAG on all SCCs and verify acyclicity via Kahn's algorithm.
  std::vector<std::vector<std::size_t>> scc_adj(n_sccs);
  std::vector<std::size_t> scc_indeg(n_sccs, 0);
  for (std::size_t u = 0; u < n_cells; u++) {
    const std::size_t cu = cell_to_scc[u];
    for (std::size_t v : out_adj[u]) {
      const std::size_t cv = cell_to_scc[v];
      if (cu != cv) scc_adj[cu].push_back(cv);
    }
  }
  for (std::size_t c = 0; c < n_sccs; c++) {
    std::sort(scc_adj[c].begin(), scc_adj[c].end());
    scc_adj[c].erase(std::unique(scc_adj[c].begin(), scc_adj[c].end()), scc_adj[c].end());
    for (std::size_t dst : scc_adj[c]) scc_indeg[dst]++;
  }

  auto check_acyclic = [](std::size_t nv, const std::vector<std::vector<std::size_t>>& adj) -> bool {
    std::vector<std::size_t> indeg(nv, 0);
    for (std::size_t u = 0; u < nv; u++) {
      for (std::size_t v : adj[u]) indeg[v]++;
    }
    std::vector<std::size_t> q;
    for (std::size_t u = 0; u < nv; u++) {
      if (indeg[u] == 0) q.push_back(u);
    }
    std::size_t visited = 0;
    for (std::size_t head = 0; head < q.size(); head++) {
      const std::size_t u = q[head];
      visited++;
      for (std::size_t v : adj[u]) {
        if (--indeg[v] == 0) q.push_back(v);
      }
    }
    return visited == nv;
  };

  ConleyMorseResult res;
  res.n_cells = n_cells;
  res.n_sccs = n_sccs;
  res.condensation_acyclic = check_acyclic(n_sccs, scc_adj);
  res.cell_to_morse_set.assign(n_cells, std::nullopt);

  // Separate recurrent Morse sets from transient cells.
  std::vector<std::optional<std::size_t>> scc_to_morse(n_sccs, std::nullopt);
  std::vector<std::size_t> morse_to_scc;

  for (std::size_t c = 0; c < n_sccs; c++) {
    const auto& comp = sccs_rev[c];
    const bool recurrent = (comp.size() > 1) || (comp.size() == 1 && has_self_loop[comp[0]]);
    if (!recurrent) {
      res.transient_cells.push_back(comp[0]);
      continue;
    }

    const std::size_t mid = res.morse_sets.size();
    scc_to_morse[c] = mid;
    morse_to_scc.push_back(c);

    MorseSet ms;
    ms.id = mid;
    ms.cells = comp;

    std::vector<bool> in_m(n_cells, false);
    for (std::size_t u : comp) {
      in_m[u] = true;
      res.cell_to_morse_set[u] = mid;
    }

    std::set<std::size_t> exits, entries;
    std::set<std::pair<std::size_t, std::size_t>> int_edges, ext_edges;
    for (std::size_t u : comp) {
      for (std::size_t v : out_adj[u]) {
        if (in_m[v]) {
          if (u != v) int_edges.insert({std::min(u, v), std::max(u, v)});
        } else {
          exits.insert(v);
          ext_edges.insert({u, v});
        }
      }
      for (std::size_t w : in_adj[u]) {
        if (!in_m[w]) entries.insert(w);
      }
    }

    ms.exit_set.assign(exits.begin(), exits.end());
    ms.entry_set.assign(entries.begin(), entries.end());
    ms.isolating_neighborhood = ms.cells;
    ms.isolating_neighborhood.insert(ms.isolating_neighborhood.end(), ms.exit_set.begin(), ms.exit_set.end());
    std::sort(ms.isolating_neighborhood.begin(), ms.isolating_neighborhood.end());
    ms.internal_edges = int_edges.size();
    ms.exit_edges = ext_edges.size();

    // Compute exact relative cellular homology H_*(N_k, L_k; Z/2) via the quotient CW complex
    // N_k / L_k evaluated directly with morphe::topology::persistent_homology.
    std::map<std::size_t, std::size_t> local_id;
    for (std::size_t i = 0; i < ms.cells.size(); i++) local_id[ms.cells[i]] = i;

    morphe::topology::CWComplex Q;
    Q.name = "conley_quotient";
    const bool has_exit = !ms.exit_set.empty();
    const std::size_t base_v = ms.cells.size();
    Q.vertices = has_exit ? (ms.cells.size() + 1) : ms.cells.size();
    for (const auto& [u, v] : int_edges) {
      Q.edges.push_back({local_id.at(u), local_id.at(v)});
    }
    for (const auto& [u, v] : ext_edges) {
      (void)v;
      Q.edges.push_back({local_id.at(u), base_v});
    }

    morphe::topology::Filtration QF;
    QF.vertex.assign(Q.vertices, 0);
    QF.edge.assign(Q.edges.size(), 0);
    const auto q_diag = morphe::topology::persistent_homology(Q, QF, false);
    const std::size_t raw_b0 = q_diag.betti(0, 0);
    const std::size_t raw_b1 = q_diag.betti(1, 0);

    // For L_k != empty, H_*(N_k, L_k) = reduced H_*(N_k / L_k); for L_k == empty, H_*(N_k, empty) = H_*(N_k).
    ms.conley_betti_0 = has_exit ? (raw_b0 > 0 ? raw_b0 - 1 : 0) : raw_b0;
    ms.conley_betti_1 = raw_b1;
    ms.conley_euler_characteristic =
        static_cast<long long>(ms.conley_betti_0) - static_cast<long long>(ms.conley_betti_1);

    const bool has_in = !ms.entry_set.empty();
    if (!has_exit && has_in) {
      ms.kind = MorseSetKind::Attractor;
      res.n_attractors++;
    } else if (has_exit && !has_in) {
      ms.kind = MorseSetKind::Repeller;
      res.n_repellers++;
    } else if (has_exit && has_in) {
      ms.kind = MorseSetKind::Saddle;
      res.n_saddles++;
    } else {
      ms.kind = MorseSetKind::IsolatedFixedOrPeriodic;
      res.n_isolated++;
    }

    res.morse_sets.push_back(std::move(ms));
  }

  std::sort(res.transient_cells.begin(), res.transient_cells.end());
  res.transient_fraction = static_cast<double>(res.transient_cells.size()) / static_cast<double>(n_cells);

  // Build Morse poset reachability (heteroclinic connecting orbits through condensation DAG)
  // and its exact Hasse diagram (transitive reduction).
  const std::size_t M = res.morse_sets.size();
  std::vector<std::vector<bool>> reaches(M, std::vector<bool>(M, false));
  for (std::size_t i = 0; i < M; i++) {
    std::vector<bool> vis(n_sccs, false);
    std::vector<std::size_t> q{morse_to_scc[i]};
    vis[morse_to_scc[i]] = true;
    for (std::size_t head = 0; head < q.size(); head++) {
      const std::size_t cur = q[head];
      for (std::size_t nxt : scc_adj[cur]) {
        if (!vis[nxt]) {
          vis[nxt] = true;
          q.push_back(nxt);
          if (scc_to_morse[nxt].has_value()) {
            const std::size_t j = *scc_to_morse[nxt];
            if (j != i) reaches[i][j] = true;
          }
        }
      }
    }
  }

  std::vector<std::vector<std::size_t>> poset_adj(M);
  for (std::size_t i = 0; i < M; i++) {
    for (std::size_t j = 0; j < M; j++) {
      if (!reaches[i][j]) continue;
      res.morse_reachability_edges.emplace_back(i, j);
      bool has_intermediate = false;
      for (std::size_t k = 0; k < M; k++) {
        if (k != i && k != j && reaches[i][k] && reaches[k][j]) {
          has_intermediate = true;
          break;
        }
      }
      if (!has_intermediate) {
        res.morse_poset_edges.emplace_back(i, j);
        poset_adj[i].push_back(j);
      }
    }
  }
  res.morse_poset_acyclic = check_acyclic(M, poset_adj);

  res.loss_manifest.representation_name = "conley_morse_decomposition";
  res.loss_manifest.algebraic_target =
      "Morse poset condensation DAG + discrete Conley index H_*(N_k, L_k; Z/2)";
  res.loss_manifest.preserved = {
      "chain-recurrent Morse sets via exact Tarjan strongly connected components",
      "gradient-like heteroclinic partial order (Morse condensation poset)",
      "canonical discrete isolating neighborhoods (N_k, L_k) and relative Conley homology",
      "attractor / repeller / saddle / isolated recurrence classification",
  };
  res.loss_manifest.lost = {
      "continuous transition weights above threshold and quantitative relaxation rates",
      "intra-Morse-set symbolic dynamics finer than 1-dimensional cellular homology",
      "exact transit times along transient trajectories",
  };
  res.loss_manifest.reversible = false;

  return res;
}

inline ConleyMorseResult conley_morse_decomposition(
    const calx::linalg::Matrix& transition_matrix,
    double threshold = 0.0) {
  const std::size_t n = transition_matrix.n;
  if (n == 0 || transition_matrix.a.size() != n * n) {
    throw std::invalid_argument("ploke::topalg::conley_morse_decomposition: empty or malformed transition matrix");
  }
  if (!std::isfinite(threshold) || threshold < 0.0) {
    throw std::invalid_argument("ploke::topalg::conley_morse_decomposition: threshold must be finite and >= 0");
  }
  std::vector<std::vector<std::size_t>> adj(n);
  for (std::size_t i = 0; i < n; i++) {
    for (std::size_t j = 0; j < n; j++) {
      const double w = transition_matrix(i, j);
      if (!std::isfinite(w) || w < 0.0) {
        throw std::invalid_argument("ploke::topalg::conley_morse_decomposition: transition weights must be finite and >= 0");
      }
      if (w > threshold) adj[i].push_back(j);
    }
  }
  return conley_morse_decomposition(n, adj);
}

// ============================================================================
// 3. Dynamical Braiding + Experimental Temperley-Lieb / Yang-Baxter Lift
// ============================================================================

struct DynamicalBraidResult {
  morphe::algebra::Braid braid;
  std::size_t strands = 1;
  std::size_t word_length = 0;
  std::vector<int> reduced_word;
  std::size_t reduced_word_length = 0;
  std::size_t handle_reduction_steps = 0;
  bool handle_reduction_finished = true;
  bool is_trivial = false;
  bool is_pure = false;
  long writhe = 0;
  std::vector<std::size_t> permutation;

  bool has_certificate = false;
  bool certified = false;
  double certificate_margin = 0.0;
  double coarse_margin = 0.0;
  std::string certificate_reason;

  double burau_entropy_lower_bound = 0.0;
  double dynnikov_entropy = 0.0;
  bool entropy_settled = false;
  std::size_t entropy_applications = 0;
  double braiding_exponent = 0.0;

  bool alexander_computed = false;
  morphe::arithmetic::Laurent alexander_polynomial;
  std::string alexander_str;
  std::size_t alexander_degree = 0;

  phainein::rep::LossManifest loss_manifest;
};

inline DynamicalBraidResult analyze_dynamical_braid(
    const morphe::algebra::Braid& braid,
    double duration = 1.0,
    double entropy_tolerance = 1e-10,
    std::size_t max_entropy_steps = 400,
    std::size_t burau_grid = 180) {
  braid.validate();
  if (!std::isfinite(duration) || !(duration > 0.0)) {
    throw std::invalid_argument("ploke::topalg::analyze_dynamical_braid: duration must be finite and > 0");
  }
  if (!std::isfinite(entropy_tolerance) || !(entropy_tolerance > 0.0)) {
    throw std::invalid_argument("ploke::topalg::analyze_dynamical_braid: entropy_tolerance must be finite and > 0");
  }
  if (burau_grid < 4) {
    throw std::invalid_argument("ploke::topalg::analyze_dynamical_braid: burau_grid must be >= 4");
  }

  DynamicalBraidResult res;
  res.braid = braid;
  res.strands = braid.strands;
  res.word_length = braid.length();

  const auto hr = morphe::algebra::handle_reduce(braid.word);
  res.reduced_word = hr.word;
  res.reduced_word_length = hr.word.size();
  res.handle_reduction_steps = hr.steps;
  res.handle_reduction_finished = hr.finished;
  res.is_trivial = hr.finished && hr.word.empty();

  res.writhe = morphe::algebra::exponent_sum(braid);
  res.is_pure = morphe::algebra::pure(braid);
  res.permutation = morphe::algebra::permutation(braid);

  const auto ent = kinesis::braids::entropy(braid, entropy_tolerance, max_entropy_steps);
  res.dynnikov_entropy = ent.estimate;
  res.burau_entropy_lower_bound =
      (burau_grid == 180) ? ent.lower : kinesis::braids::burau_bound(braid, burau_grid);
  res.entropy_settled = ent.settled;
  res.entropy_applications = ent.applications;
  res.braiding_exponent = kinesis::braids::braiding_exponent(braid, duration);

  if (braid.strands <= 9) {
    res.alexander_computed = true;
    res.alexander_polynomial = morphe::algebra::alexander(braid);
    res.alexander_str = res.alexander_polynomial.str();
    res.alexander_degree = res.alexander_polynomial.is_zero()
                               ? 0
                               : static_cast<std::size_t>(
                                     res.alexander_polynomial.highest() - res.alexander_polynomial.lowest());
  }

  res.loss_manifest.representation_name = "dynamical_braid_analysis";
  res.loss_manifest.algebraic_target =
      "Artin braid group B_n -> Dehornoy handle reduction, Burau/Alexander, and Dynnikov topological entropy";
  res.loss_manifest.preserved = {
      "isotopy class of planar multi-particle braiding word (up to Dehornoy reduction)",
      "strand permutation, writhe (exponent sum), and closure Alexander polynomial",
      "Burau spectral lower bound and Dynnikov topological entropy / finite-time braiding exponent",
  };
  res.loss_manifest.lost = {
      "metric speeds, exact crossing timestamps, and non-topological trajectory geometry",
      "isotopy ambiguities when sampling violates the speed-separation certificate",
  };
  res.loss_manifest.reversible = false;

  return res;
}

inline DynamicalBraidResult analyze_dynamical_braid(
    const kinesis::braids::Samples& samples,
    const kinesis::braids::Assumptions& assumptions,
    double entropy_tolerance = 1e-10,
    std::size_t max_entropy_steps = 400,
    std::size_t burau_grid = 180) {
  for (double t : samples.times) {
    if (!std::isfinite(t)) {
      throw std::invalid_argument("ploke::topalg::analyze_dynamical_braid: non-finite sample time");
    }
  }
  for (const auto& row : samples.at) {
    for (const auto& p : row) {
      if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
        throw std::invalid_argument("ploke::topalg::analyze_dynamical_braid: non-finite sample coordinate");
      }
    }
  }
  if (!std::isfinite(assumptions.angle) || !std::isfinite(assumptions.error) || !std::isfinite(assumptions.separation)) {
    throw std::invalid_argument("ploke::topalg::analyze_dynamical_braid: non-finite assumption parameter");
  }
  for (double v : assumptions.speed) {
    if (!std::isfinite(v) || v < 0.0) {
      throw std::invalid_argument("ploke::topalg::analyze_dynamical_braid: speed bounds must be finite and >= 0");
    }
  }

  const auto reading = kinesis::braids::read(samples, assumptions.angle);
  const auto cert = kinesis::braids::certify(samples, assumptions);
  const double duration = samples.times.back() - samples.times.front();

  auto res = analyze_dynamical_braid(reading.braid, duration, entropy_tolerance, max_entropy_steps, burau_grid);
  res.has_certificate = true;
  res.certified = cert.certified;
  res.certificate_margin = cert.margin;
  res.coarse_margin = cert.coarse_margin;
  res.certificate_reason = cert.reason;
  return res;
}

struct TemperleyLiebRepResult {
  std::size_t strands = 0;
  std::size_t hilbert_dim = 0;
  bool is_unitary_path_rep = false;
  std::size_t jones_level_k = 0;
  double phi = 0.0;
  Complex parameter_A{1.0, 0.0};
  double loop_parameter_d = 0.0;

  std::vector<Operator> e_generators;
  std::vector<Operator> r_generators;
  Operator braid_matrix;

  Complex normalized_trace{0.0, 0.0};
  Complex quantum_markov_trace{0.0, 0.0};
  Complex jones_bracket_value{0.0, 0.0};
  double jones_modulus = 0.0;

  std::vector<Complex> eigenvalues;
  double spectral_phase_spread = 0.0;

  double max_hermiticity_error = 0.0;
  double max_idempotence_error = 0.0;
  double max_tl_relation_error = 0.0;
  double max_far_commutation_error = 0.0;
  double max_braid_relation_error = 0.0;
  double max_inverse_error = 0.0;
  double max_unitarity_error = 0.0;
  double max_spin_flip_unitarity_error = 0.0;
  double braid_unitarity_error = 0.0;

  phainein::rep::LossManifest loss_manifest;
};

// Experimental Quantum-Algebraic Temperley-Lieb Lift on (C^2)^{\otimes n} (2 <= n <= 6).
//
// Constructs the U_q(sl_2) spin-1/2 representation of TL_n(d) with A = e^{i*phi} and
// d = -(A^2 + A^{-2}) = -2 cos(2*phi):
//   e = [[0, 0, 0, 0], [0, -A^{-2}, 1, 0], [0, 1, -A^2, 0], [0, 0, 0, 0]],
//   R_i = A I + A^{-1} e_i,   R_i^{-1} = A^{-1} I + A e_i.
//
// Algebraic properties verified explicitly:
//   - e_i^2 = d e_i, e_i e_{i+1} e_i = e_i, e_i e_j = e_j e_i (|i-j| >= 2)
//   - R_i R_i^{-1} = I, R_i R_{i+1} R_i = R_{i+1} R_i R_{i+1}, R_i R_j = R_j R_i (|i-j| >= 2)
//   - Spin-flip pseudo-unitarity R_i^dag J R_i = J (J = sigma_x^{\otimes n}) for all |A| = 1,
//     and strict Hilbert unitarity R_i^dag R_i = I when sin(2*phi) = 0 (|d| = 2); for |d| < 2
//     on the discrete Jones series d = 2 cos(pi/k), use temperley_lieb_unitary_path_rep() below
//     for a strictly unitary C*-representation (R_i^dag R_i = I).
//   - Quantum Markov trace Tr(K^{\otimes n} U(beta)) with K = diag(A^{-2}, A^2) reproduces the
//     exact writhe-normalized Jones polynomial V_beta(t = A^{-4}).
inline TemperleyLiebRepResult temperley_lieb_braid_rep(
    const morphe::algebra::Braid& braid,
    double phi) {
  braid.validate();
  if (braid.strands < 2 || braid.strands > 6) {
    throw std::invalid_argument("ploke::topalg::temperley_lieb_braid_rep: strands must lie in [2, 6]");
  }
  if (!std::isfinite(phi)) {
    throw std::invalid_argument("ploke::topalg::temperley_lieb_braid_rep: phi must be finite");
  }

  const std::size_t n = braid.strands;
  const std::size_t dim = std::size_t{1} << n;
  const Complex A = std::polar(1.0, phi);
  const Complex A_inv = std::conj(A);
  const Complex q = A * A;
  const Complex q_inv = A_inv * A_inv;
  const double d = -2.0 * std::cos(2.0 * phi);

  Operator e4(4);
  e4(1, 1) = -q_inv;
  e4(1, 2) = Complex(1.0, 0.0);
  e4(2, 1) = Complex(1.0, 0.0);
  e4(2, 2) = -q;

  const Operator I2 = Operator::identity(2);
  const Operator I_full = Operator::identity(dim);

  // Spin-flip involution J = sigma_x^{\otimes n} and quantum Markov weight K^{\otimes n}.
  Operator J = physis::quantum::pauli_x();
  Operator K1(2);
  K1(0, 0) = q_inv;
  K1(1, 1) = q;
  Operator K_full = K1;
  for (std::size_t s = 1; s < n; s++) {
    J = physis::quantum::kron(J, physis::quantum::pauli_x());
    K_full = physis::quantum::kron(K_full, K1);
  }

  TemperleyLiebRepResult res;
  res.strands = n;
  res.hilbert_dim = dim;
  res.is_unitary_path_rep = false;
  res.phi = phi;
  res.parameter_A = A;
  res.loop_parameter_d = d;

  std::vector<Operator> r_invs;
  res.e_generators.reserve(n - 1);
  res.r_generators.reserve(n - 1);
  r_invs.reserve(n - 1);

  for (std::size_t i = 0; i + 1 < n; i++) {
    Operator ei = (i == 0) ? e4 : I2;
    std::size_t pos = (i == 0) ? 2 : 1;
    while (pos < n) {
      if (pos == i) {
        ei = physis::quantum::kron(ei, e4);
        pos += 2;
      } else {
        ei = physis::quantum::kron(ei, I2);
        pos += 1;
      }
    }
    const Operator Ri = A * I_full + A_inv * ei;
    const Operator Ri_inv = A_inv * I_full + A * ei;
    res.e_generators.push_back(std::move(ei));
    res.r_generators.push_back(Ri);
    r_invs.push_back(Ri_inv);
  }

  // Explicit verification of Temperley-Lieb & Yang-Baxter / Artin relations.
  for (std::size_t i = 0; i + 1 < n; i++) {
    const auto& ei = res.e_generators[i];
    const auto& Ri = res.r_generators[i];
    const auto& Ri_inv = r_invs[i];

    res.max_hermiticity_error = std::max(res.max_hermiticity_error, detail::frobenius_diff(physis::quantum::dagger(ei), ei));
    res.max_idempotence_error = std::max(res.max_idempotence_error, detail::frobenius_diff(ei * ei, Complex(d, 0.0) * ei));
    res.max_inverse_error = std::max(res.max_inverse_error, detail::frobenius_diff(Ri * Ri_inv, I_full));
    res.max_unitarity_error = std::max(res.max_unitarity_error, detail::frobenius_diff(physis::quantum::dagger(Ri) * Ri, I_full));
    res.max_spin_flip_unitarity_error =
        std::max(res.max_spin_flip_unitarity_error, detail::frobenius_diff(physis::quantum::dagger(Ri) * J * Ri, J));

    if (i + 2 < n) {
      const auto& ej = res.e_generators[i + 1];
      const auto& Rj = res.r_generators[i + 1];
      res.max_tl_relation_error = std::max(res.max_tl_relation_error, detail::frobenius_diff(ei * ej * ei, ei));
      res.max_tl_relation_error = std::max(res.max_tl_relation_error, detail::frobenius_diff(ej * ei * ej, ej));
      res.max_braid_relation_error = std::max(res.max_braid_relation_error, detail::frobenius_diff(Ri * Rj * Ri, Rj * Ri * Rj));
    }
    for (std::size_t j = i + 2; j + 1 < n; j++) {
      res.max_far_commutation_error = std::max(
          res.max_far_commutation_error,
          detail::frobenius_diff(res.r_generators[i] * res.r_generators[j], res.r_generators[j] * res.r_generators[i]));
    }
  }

  Operator U = I_full;
  for (int letter : braid.word) {
    const std::size_t idx = static_cast<std::size_t>(std::abs(letter)) - 1;
    U = U * (letter > 0 ? res.r_generators[idx] : r_invs[idx]);
  }
  res.braid_matrix = U;
  res.braid_unitarity_error = detail::frobenius_diff(physis::quantum::dagger(U) * U, I_full);

  res.normalized_trace = physis::quantum::trace(U) / static_cast<double>(dim);
  res.jones_modulus = std::abs(res.normalized_trace);

  const Complex k_tr = physis::quantum::trace(K_full);
  const Complex q_tr = physis::quantum::trace(K_full * U);
  res.quantum_markov_trace = (std::abs(k_tr) > 1e-14) ? (q_tr / k_tr) : Complex(0.0, 0.0);

  // Exact writhe-normalized Kauffman / Jones bracket evaluation V_beta(t = A^{-4}):
  //   <beta_hat> = (-1)^{n-1} * Tr(K^{\otimes n} U(beta)) / (-d),
  //   V_beta(A^{-4}) = (-A^3)^{-w(beta)} * <beta_hat>, when |d| > 0.
  const long writhe = morphe::algebra::exponent_sum(braid);
  const double sign_n = ((n - 1) % 2 == 0) ? 1.0 : -1.0;
  const double sign_w = (std::labs(writhe) % 2 == 0) ? 1.0 : -1.0;
  const Complex writhe_factor = sign_w * std::polar(1.0, -3.0 * static_cast<double>(writhe) * phi);
  res.jones_bracket_value =
      (std::fabs(d) > 1e-14) ? (sign_n * writhe_factor * q_tr / (-d)) : Complex(0.0, 0.0);

  res.eigenvalues = detail::complex_eigenvalues(U);
  res.spectral_phase_spread = detail::circular_phase_spread(res.eigenvalues);

  res.loss_manifest.representation_name = "temperley_lieb_uq_sl2_rep";
  res.loss_manifest.algebraic_target =
      "Temperley-Lieb algebra TL_n(d) -> U_q(sl_2) Yang-Baxter braid representation on (C^2)^n";
  res.loss_manifest.preserved = {
      "exact Temperley-Lieb relations e_i^2 = d e_i and e_i e_{i+-1} e_i = e_i",
      "exact Artin braid homomorphism R_i R_{i+1} R_i = R_{i+1} R_i R_{i+1}",
      "spin-flip pseudo-unitarity R_i^dag J R_i = J for all |A|=1",
      "exact Kauffman/Jones polynomial evaluation via weighted quantum Markov trace",
  };
  res.loss_manifest.lost = {
      "kernel of the Temperley-Lieb quotient of the group algebra C[B_n]",
      "positive-definite Hilbert unitarity for |d| < 2 on (C^2)^n (see temperley_lieb_unitary_path_rep)",
  };
  res.loss_manifest.reversible = false;

  return res;
}

// Exact Unitary Jones-Wenzl C*-Algebra Path Representation of TL_n(d) on the Coxeter-Dynkin
// Bratteli graph A_{k-1} for Jones discrete series level k >= 3 (2 <= n <= 6).
//
// Parameters:
//   d = 2 cos(pi / k),   A = i e^{i pi / (2k)}  (|A| = 1, -(A^2 + A^{-2}) = d),
//   quantum dimensions mu_j = sin(j pi / k) > 0 for j = 1, ..., k - 1.
//
// Satisfies EVERY C*-algebra & unitary braid axiom to machine precision (< 10^{-14}):
//   - e_i^dag = e_i (strictly Hermitian), e_i^2 = d e_i, e_i e_{i+1} e_i = e_i
//   - R_i = A I + A^{-1} e_i is STRICTLY UNITARY: R_i^dag R_i = I
//   - R_i R_{i+1} R_i = R_{i+1} R_i R_{i+1} and R_i R_j = R_j R_i (|i-j| >= 2)
//   - U(beta) \in U(dim H_{n,k}) is strictly unitary for every braid beta \in B_n.
inline TemperleyLiebRepResult temperley_lieb_unitary_path_rep(
    const morphe::algebra::Braid& braid,
    std::size_t level_k = 5) {
  braid.validate();
  if (braid.strands < 2 || braid.strands > 6) {
    throw std::invalid_argument("ploke::topalg::temperley_lieb_unitary_path_rep: strands must lie in [2, 6]");
  }
  if (level_k < 3) {
    throw std::invalid_argument("ploke::topalg::temperley_lieb_unitary_path_rep: level_k must be >= 3");
  }

  const std::size_t n = braid.strands;
  const std::size_t max_vertex = level_k - 1;

  // Generate all paths p = (p_0, p_1, ..., p_n) on A_{k-1} starting at p_0 = 1.
  std::vector<std::vector<std::size_t>> paths{{1}};
  for (std::size_t step = 0; step < n; step++) {
    std::vector<std::vector<std::size_t>> next;
    for (const auto& p : paths) {
      const std::size_t cur = p.back();
      if (cur > 1) {
        auto q = p;
        q.push_back(cur - 1);
        next.push_back(std::move(q));
      }
      if (cur < max_vertex) {
        auto q = p;
        q.push_back(cur + 1);
        next.push_back(std::move(q));
      }
    }
    paths = std::move(next);
  }

  const std::size_t dim = paths.size();
  std::map<std::vector<std::size_t>, std::size_t> path_to_idx;
  for (std::size_t i = 0; i < dim; i++) path_to_idx[paths[i]] = i;

  const std::size_t max_reachable = std::min(max_vertex, n + 1);
  std::vector<double> mu(max_reachable + 1, 0.0);
  for (std::size_t j = 1; j <= max_reachable; j++) {
    mu[j] = std::sin(static_cast<double>(j) * std::numbers::pi / static_cast<double>(level_k));
  }

  const double phi = 0.5 * std::numbers::pi + 0.5 * std::numbers::pi / static_cast<double>(level_k);
  const Complex A = std::polar(1.0, phi);
  const Complex A_inv = std::conj(A);
  const double d = 2.0 * std::cos(std::numbers::pi / static_cast<double>(level_k));
  const Operator I_full = Operator::identity(dim);

  TemperleyLiebRepResult res;
  res.strands = n;
  res.hilbert_dim = dim;
  res.is_unitary_path_rep = true;
  res.jones_level_k = level_k;
  res.phi = phi;
  res.parameter_A = A;
  res.loop_parameter_d = d;

  std::vector<Operator> r_invs;
  res.e_generators.reserve(n - 1);
  res.r_generators.reserve(n - 1);
  r_invs.reserve(n - 1);

  for (std::size_t i = 1; i <= n - 1; i++) {
    Operator ei(dim);
    for (std::size_t col = 0; col < dim; col++) {
      const auto& p = paths[col];
      if (p[i - 1] != p[i + 1]) continue;
      const std::size_t a = p[i - 1];
      const std::size_t b = p[i];
      auto try_target = [&](std::size_t b_prime) {
        auto q = p;
        q[i] = b_prime;
        const auto it = path_to_idx.find(q);
        if (it != path_to_idx.end()) {
          ei(it->second, col) = Complex(std::sqrt(mu[b] * mu[b_prime]) / mu[a], 0.0);
        }
      };
      if (a > 1) try_target(a - 1);
      if (a < max_vertex) try_target(a + 1);
    }
    const Operator Ri = A * I_full + A_inv * ei;
    const Operator Ri_inv = physis::quantum::dagger(Ri);
    res.e_generators.push_back(std::move(ei));
    res.r_generators.push_back(Ri);
    r_invs.push_back(Ri_inv);
  }

  for (std::size_t i = 0; i + 1 < n; i++) {
    const auto& ei = res.e_generators[i];
    const auto& Ri = res.r_generators[i];
    const auto& Ri_inv = r_invs[i];

    res.max_hermiticity_error = std::max(res.max_hermiticity_error, detail::frobenius_diff(physis::quantum::dagger(ei), ei));
    res.max_idempotence_error = std::max(res.max_idempotence_error, detail::frobenius_diff(ei * ei, Complex(d, 0.0) * ei));
    res.max_inverse_error = std::max(res.max_inverse_error, detail::frobenius_diff(Ri * Ri_inv, I_full));
    res.max_unitarity_error = std::max(res.max_unitarity_error, detail::frobenius_diff(physis::quantum::dagger(Ri) * Ri, I_full));

    if (i + 2 < n) {
      const auto& ej = res.e_generators[i + 1];
      const auto& Rj = res.r_generators[i + 1];
      res.max_tl_relation_error = std::max(res.max_tl_relation_error, detail::frobenius_diff(ei * ej * ei, ei));
      res.max_tl_relation_error = std::max(res.max_tl_relation_error, detail::frobenius_diff(ej * ei * ej, ej));
      res.max_braid_relation_error = std::max(res.max_braid_relation_error, detail::frobenius_diff(Ri * Rj * Ri, Rj * Ri * Rj));
    }
    for (std::size_t j = i + 2; j + 1 < n; j++) {
      res.max_far_commutation_error = std::max(
          res.max_far_commutation_error,
          detail::frobenius_diff(res.r_generators[i] * res.r_generators[j], res.r_generators[j] * res.r_generators[i]));
    }
  }

  Operator U = I_full;
  for (int letter : braid.word) {
    const std::size_t idx = static_cast<std::size_t>(std::abs(letter)) - 1;
    U = U * (letter > 0 ? res.r_generators[idx] : r_invs[idx]);
  }
  res.braid_matrix = U;
  res.braid_unitarity_error = detail::frobenius_diff(physis::quantum::dagger(U) * U, I_full);

  res.normalized_trace = physis::quantum::trace(U) / static_cast<double>(dim);

  // Ocneanu / Markov trace weighted by terminal quantum dimension mu_{p_n}.
  Complex markov_num(0.0, 0.0);
  double markov_den = 0.0;
  for (std::size_t p = 0; p < dim; p++) {
    const double w = mu[paths[p].back()];
    markov_num += w * U(p, p);
    markov_den += w;
  }
  res.quantum_markov_trace = markov_den > 0.0 ? (markov_num / markov_den) : Complex(0.0, 0.0);
  res.jones_modulus = std::abs(res.quantum_markov_trace);

  // Writhe-normalized Jones evaluation: V_beta(A^{-4}) = (-A^3)^{-w} * d^{n-1} * tau_Markov(U).
  const long writhe = morphe::algebra::exponent_sum(braid);
  const double sign_w = (std::labs(writhe) % 2 == 0) ? 1.0 : -1.0;
  const Complex writhe_factor = sign_w * std::polar(1.0, -3.0 * static_cast<double>(writhe) * phi);
  res.jones_bracket_value = writhe_factor * std::pow(d, static_cast<double>(n - 1)) * res.quantum_markov_trace;

  res.eigenvalues = detail::complex_eigenvalues(U);
  res.spectral_phase_spread = detail::circular_phase_spread(res.eigenvalues);

  res.loss_manifest.representation_name = "temperley_lieb_unitary_path_cstar_rep";
  res.loss_manifest.algebraic_target =
      "Unitary Jones-Wenzl C*-algebra path representation of TL_n(2 cos(pi/k)) on A_{k-1} paths";
  res.loss_manifest.preserved = {
      "exact C*-algebra Hermiticity e_i^dag = e_i and Temperley-Lieb relations",
      "exact Hilbert unitarity R_i^dag R_i = I and U(beta) in U(dim H_{n,k})",
      "exact Artin braid homomorphism and Ocneanu-Markov / Jones link invariant",
      "unit-circle eigenphase spectrum and circular phase spread",
  };
  res.loss_manifest.lost = {
      "braid group elements in the kernel of the finite-level Jones-Wenzl C*-quotient",
  };
  res.loss_manifest.reversible = false;

  return res;
}

// ============================================================================
// 4. Discrete Topological Band Invariants: FHS Chern Number & Bott Index
// ============================================================================

struct ChernNumberResult {
  std::size_t nk1 = 0;
  std::size_t nk2 = 0;
  std::size_t n_occupied_bands = 0;
  double chern_raw = 0.0;
  long long chern_integer = 0;
  double quantization_error = 0.0;
  double min_link_overlap = 1.0;
  std::vector<double> berry_curvature;  // size nk1 * nk2, row-major [k1 * nk2 + k2]
  phainein::rep::LossManifest loss_manifest;
};

// Multi-band gauge-invariant Fukui-Hatsugai-Suzuki (2005) lattice Chern number.
//
// Link variable: U_mu(k) = det(<psi_a(k) | psi_b(k + e_mu)>) / |det(...)| \in U(1).
// Physical Berry curvature per plaquette (matching A_mu = i <psi | d_mu psi> and Bott index sign):
//   Omega_12(k) = -arg(U_1(k) U_2(k + e_1) conj(U_1(k + e_2)) conj(U_2(k))) \in [-pi, pi],
//   C_1 = (1 / 2 pi) sum_k Omega_12(k) \in Z.
inline ChernNumberResult discrete_chern_number_multiband(
    std::size_t nk1,
    std::size_t nk2,
    const std::vector<std::vector<std::vector<Complex>>>& occupied_frames) {
  if (nk1 < 2 || nk2 < 2) {
    throw std::invalid_argument("ploke::topalg::discrete_chern_number_multiband: nk1 and nk2 must be >= 2");
  }
  const std::size_t n_grid = nk1 * nk2;
  if (occupied_frames.size() != n_grid) {
    throw std::invalid_argument("ploke::topalg::discrete_chern_number_multiband: frame grid size must equal nk1 * nk2");
  }
  const std::size_t n_occ = occupied_frames[0].size();
  if (n_occ == 0 || occupied_frames[0][0].empty()) {
    throw std::invalid_argument("ploke::topalg::discrete_chern_number_multiband: empty occupied frame");
  }
  const std::size_t hilb_dim = occupied_frames[0][0].size();

  std::vector<std::vector<std::vector<Complex>>> norm_frames(n_grid);
  for (std::size_t g = 0; g < n_grid; g++) {
    const auto& frame = occupied_frames[g];
    if (frame.size() != n_occ) {
      throw std::invalid_argument("ploke::topalg::discrete_chern_number_multiband: non-uniform occupied band count");
    }
    norm_frames[g].reserve(n_occ);
    for (const auto& psi : frame) {
      if (psi.size() != hilb_dim) {
        throw std::invalid_argument("ploke::topalg::discrete_chern_number_multiband: non-uniform state vector length");
      }
      double nsq = 0.0;
      for (const Complex& c : psi) {
        if (!detail::is_finite_complex(c)) {
          throw std::invalid_argument("ploke::topalg::discrete_chern_number_multiband: non-finite state amplitude");
        }
        nsq += std::norm(c);
      }
      if (nsq <= 1e-24) {
        throw std::invalid_argument("ploke::topalg::discrete_chern_number_multiband: zero state vector");
      }
      const double inv_nrm = 1.0 / std::sqrt(nsq);
      std::vector<Complex> unit_psi(hilb_dim);
      for (std::size_t m = 0; m < hilb_dim; m++) unit_psi[m] = psi[m] * inv_nrm;
      norm_frames[g].push_back(std::move(unit_psi));
    }
  }

  auto idx = [&](std::size_t k1, std::size_t k2) { return (k1 % nk1) * nk2 + (k2 % nk2); };

  auto link_det = [&](std::size_t a, std::size_t b) -> Complex {
    std::vector<std::vector<Complex>> M(n_occ, std::vector<Complex>(n_occ, Complex(0.0, 0.0)));
    for (std::size_t r = 0; r < n_occ; r++) {
      for (std::size_t c = 0; c < n_occ; c++) {
        Complex s(0.0, 0.0);
        for (std::size_t m = 0; m < hilb_dim; m++) {
          s += std::conj(norm_frames[a][r][m]) * norm_frames[b][c][m];
        }
        M[r][c] = s;
      }
    }
    return detail::complex_determinant(std::move(M));
  };

  std::vector<Complex> U1(n_grid), U2(n_grid);
  double min_overlap = std::numeric_limits<double>::infinity();

  for (std::size_t k1 = 0; k1 < nk1; k1++) {
    for (std::size_t k2 = 0; k2 < nk2; k2++) {
      const std::size_t cur = idx(k1, k2);
      const Complex d1 = link_det(cur, idx(k1 + 1, k2));
      const Complex d2 = link_det(cur, idx(k1, k2 + 1));
      const double a1 = std::abs(d1);
      const double a2 = std::abs(d2);
      min_overlap = std::min({min_overlap, a1, a2});
      if (a1 <= 1e-14 || a2 <= 1e-14) {
        throw std::runtime_error("ploke::topalg::discrete_chern_number_multiband: vanishing link overlap (gap closed on grid)");
      }
      U1[cur] = d1 / a1;
      U2[cur] = d2 / a2;
    }
  }

  ChernNumberResult res;
  res.nk1 = nk1;
  res.nk2 = nk2;
  res.n_occupied_bands = n_occ;
  res.min_link_overlap = min_overlap;
  res.berry_curvature.resize(n_grid, 0.0);

  double flux_sum = 0.0;
  for (std::size_t k1 = 0; k1 < nk1; k1++) {
    for (std::size_t k2 = 0; k2 < nk2; k2++) {
      const std::size_t p00 = idx(k1, k2);
      const std::size_t p10 = idx(k1 + 1, k2);
      const std::size_t p01 = idx(k1, k2 + 1);
      const Complex wilson = U1[p00] * U2[p10] * std::conj(U1[p01]) * std::conj(U2[p00]);
      // Minus sign aligns with physical Berry curvature Omega_12 = d_1 A_2 - d_2 A_1 where
      // A_mu = i <psi | d_mu psi>, matching Loring-Hastings Bott index sign.
      const double f12 = -std::arg(wilson);
      res.berry_curvature[p00] = f12;
      flux_sum += f12;
    }
  }

  res.chern_raw = flux_sum / (2.0 * std::numbers::pi);
  res.chern_integer = static_cast<long long>(std::llround(res.chern_raw));
  res.quantization_error = std::fabs(res.chern_raw - static_cast<double>(res.chern_integer));

  res.loss_manifest.representation_name = "fhs_lattice_chern_number";
  res.loss_manifest.algebraic_target =
      "U(1) Berry plaquette holonomy on discretized Brillouin torus T^2 -> first Chern class C_1 in Z";
  res.loss_manifest.preserved = {
      "exact U(r) local Bloch gauge invariance of plaquette Berry flux F_12(k)",
      "exact integer quantization of first Chern number C_1 via discrete Bianchi identity",
  };
  res.loss_manifest.lost = {
      "local Bloch eigenvector gauge phases and dispersion energies E(k)",
      "sub-grid Berry curvature spikes when grid spacing exceeds inverse gap",
  };
  res.loss_manifest.reversible = false;

  return res;
}

inline ChernNumberResult discrete_chern_number(
    std::size_t nk1,
    std::size_t nk2,
    const std::vector<std::vector<Complex>>& states) {
  std::vector<std::vector<std::vector<Complex>>> frames(states.size());
  for (std::size_t i = 0; i < states.size(); i++) frames[i] = {states[i]};
  return discrete_chern_number_multiband(nk1, nk2, frames);
}

inline ChernNumberResult discrete_chern_number_from_projectors(
    std::size_t nk1,
    std::size_t nk2,
    const std::vector<Operator>& projectors) {
  if (nk1 < 2 || nk2 < 2) {
    throw std::invalid_argument("ploke::topalg::discrete_chern_number_from_projectors: nk1 and nk2 must be >= 2");
  }
  if (projectors.size() != nk1 * nk2) {
    throw std::invalid_argument("ploke::topalg::discrete_chern_number_from_projectors: grid size mismatch");
  }
  std::vector<std::vector<std::vector<Complex>>> frames;
  frames.reserve(projectors.size());
  std::size_t expected_rank = 0;
  std::size_t expected_dim = 0;
  for (std::size_t k = 0; k < projectors.size(); k++) {
    const auto& P = projectors[k];
    detail::validate_operator_finite(P, "ploke::topalg::discrete_chern_number_from_projectors");
    if (k == 0) expected_dim = P.n;
    else if (P.n != expected_dim) {
      throw std::invalid_argument("ploke::topalg::discrete_chern_number_from_projectors: non-uniform projector dimension");
    }
    const Operator P2 = P * P;
    if (detail::frobenius_diff(P2, P) > 1e-4 * std::max(1.0, static_cast<double>(P.n))) {
      throw std::invalid_argument("ploke::topalg::discrete_chern_number_from_projectors: matrix P is not idempotent (P^2 != P)");
    }
    const auto eig = detail::hermitian_eigen(P);
    std::vector<std::vector<Complex>> frame;
    for (std::size_t i = 0; i < eig.values.size(); i++) {
      if (eig.values[i] > 0.5) frame.push_back(eig.vectors[i]);
    }
    if (frame.empty()) {
      throw std::invalid_argument("ploke::topalg::discrete_chern_number_from_projectors: projector has rank 0");
    }
    if (k == 0) expected_rank = frame.size();
    else if (frame.size() != expected_rank) {
      throw std::invalid_argument("ploke::topalg::discrete_chern_number_from_projectors: non-constant projector rank");
    }
    frames.push_back(std::move(frame));
  }
  return discrete_chern_number_multiband(nk1, nk2, frames);
}

struct BottIndexResult {
  std::size_t hilbert_dim = 0;
  std::size_t occupied_rank = 0;
  double bott_raw = 0.0;
  long long bott_integer = 0;
  double quantization_error = 0.0;
  double commutator_norm = 0.0;
  double min_eigenvalue_modulus = 1.0;
  bool gap_open = true;
  phainein::rep::LossManifest loss_manifest;
};

// Exact Loring-Hastings (2010) real-space Bott Index from an orthonormal occupied basis W (N x r):
//   U_X = diag(exp(2*pi*i * x_j / Lx)),  U_Y = diag(exp(2*pi*i * y_j / Ly)),
//   U_tilde = W^dag U_X W,  V_tilde = W^dag U_Y W,
//   Bott = (1 / 2*pi) sum_m arg(lambda_m(V_tilde U_tilde V_tilde^dag U_tilde^dag)) \in Z.
inline BottIndexResult bott_index_from_basis(
    const std::vector<std::vector<Complex>>& occupied_basis,
    const std::vector<double>& x_coords,
    const std::vector<double>& y_coords,
    double Lx,
    double Ly) {
  const std::size_t N = x_coords.size();
  if (N == 0 || y_coords.size() != N) {
    throw std::invalid_argument("ploke::topalg::bott_index_from_basis: coordinate arrays must be non-empty and equal length");
  }
  if (!std::isfinite(Lx) || !(Lx > 0.0) || !std::isfinite(Ly) || !(Ly > 0.0)) {
    throw std::invalid_argument("ploke::topalg::bott_index_from_basis: Lx and Ly must be finite and > 0");
  }
  for (std::size_t i = 0; i < N; i++) {
    if (!std::isfinite(x_coords[i]) || !std::isfinite(y_coords[i])) {
      throw std::invalid_argument("ploke::topalg::bott_index_from_basis: non-finite site coordinate");
    }
  }
  const std::size_t r = occupied_basis.size();
  if (r > N) {
    throw std::invalid_argument("ploke::topalg::bott_index_from_basis: occupied rank exceeds Hilbert dimension");
  }
  for (const auto& v : occupied_basis) {
    if (v.size() != N) {
      throw std::invalid_argument("ploke::topalg::bott_index_from_basis: basis vector length must match coordinate count");
    }
    for (const Complex& c : v) {
      if (!detail::is_finite_complex(c)) {
        throw std::invalid_argument("ploke::topalg::bott_index_from_basis: non-finite basis entry");
      }
    }
  }
  constexpr double kOrthoTol = 1e-6;
  for (std::size_t a = 0; a < r; a++) {
    for (std::size_t b = a; b < r; b++) {
      Complex ip(0.0, 0.0);
      for (std::size_t j = 0; j < N; j++) {
        ip += std::conj(occupied_basis[a][j]) * occupied_basis[b][j];
      }
      const Complex target = (a == b) ? Complex(1.0, 0.0) : Complex(0.0, 0.0);
      if (std::abs(ip - target) > kOrthoTol) {
        throw std::invalid_argument(
            "ploke::topalg::bott_index_from_basis: occupied_basis must be orthonormal (W^dag W = I)");
      }
    }
  }

  BottIndexResult res;
  res.hilbert_dim = N;
  res.occupied_rank = r;

  res.loss_manifest.representation_name = "loring_hastings_bott_index";
  res.loss_manifest.algebraic_target =
      "Projected periodic position unitaries (U_tilde, V_tilde) -> K-theoretic Bott index in Z";
  res.loss_manifest.preserved = {
      "real-space bulk Chern/Bott topological invariant on finite or disordered periodic lattices",
      "exact unitary basis invariance within the occupied subspace",
      "projected commutator norm ||U_tilde V_tilde - V_tilde U_tilde||_F",
  };
  res.loss_manifest.lost = {
      "individual energy levels and local spatial wavefunctions",
      "sharp quantization if spectral gap closes (signaled by min_eigenvalue_modulus -> 0)",
  };
  res.loss_manifest.reversible = false;

  if (r == 0 || r == N) {
    return res;
  }

  std::vector<Complex> ux(N), uy(N);
  const double two_pi = 2.0 * std::numbers::pi;
  for (std::size_t j = 0; j < N; j++) {
    ux[j] = std::polar(1.0, two_pi * x_coords[j] / Lx);
    uy[j] = std::polar(1.0, two_pi * y_coords[j] / Ly);
  }

  Operator U_tilde(r), V_tilde(r);
  for (std::size_t a = 0; a < r; a++) {
    for (std::size_t b = 0; b < r; b++) {
      Complex su(0.0, 0.0), sv(0.0, 0.0);
      for (std::size_t j = 0; j < N; j++) {
        const Complex w_aj_conj = std::conj(occupied_basis[a][j]);
        const Complex w_bj = occupied_basis[b][j];
        su += w_aj_conj * ux[j] * w_bj;
        sv += w_aj_conj * uy[j] * w_bj;
      }
      U_tilde(a, b) = su;
      V_tilde(a, b) = sv;
    }
  }

  const Operator comm = U_tilde * V_tilde - V_tilde * U_tilde;
  res.commutator_norm = detail::frobenius_norm(comm);

  const Operator M = V_tilde * U_tilde * physis::quantum::dagger(V_tilde) * physis::quantum::dagger(U_tilde);
  const auto eigs = detail::complex_eigenvalues(M);

  double phase_sum = 0.0;
  double min_mod = std::numeric_limits<double>::infinity();
  for (const Complex& lam : eigs) {
    const double mod = std::abs(lam);
    min_mod = std::min(min_mod, mod);
    if (mod > 1e-14) phase_sum += std::arg(lam);
  }

  res.min_eigenvalue_modulus = std::isfinite(min_mod) ? min_mod : 0.0;
  res.gap_open = (res.min_eigenvalue_modulus > 1e-6);
  res.bott_raw = phase_sum / two_pi;
  res.bott_integer = static_cast<long long>(std::llround(res.bott_raw));
  res.quantization_error = std::fabs(res.bott_raw - static_cast<double>(res.bott_integer));

  return res;
}

// Exact Loring-Hastings (2010) real-space Bott Index from an occupied spectral projector P (N x N).
inline BottIndexResult bott_index(
    const Operator& P,
    const std::vector<double>& x_coords,
    const std::vector<double>& y_coords,
    double Lx,
    double Ly) {
  detail::validate_operator_finite(P, "ploke::topalg::bott_index");
  if (x_coords.size() != P.n || y_coords.size() != P.n) {
    throw std::invalid_argument("ploke::topalg::bott_index: coordinate lengths must equal projector order");
  }
  const Operator P2 = P * P;
  if (detail::frobenius_diff(P2, P) > 1e-4 * std::max(1.0, static_cast<double>(P.n))) {
    throw std::invalid_argument("ploke::topalg::bott_index: matrix P is not idempotent (P^2 != P)");
  }

  const auto eig = detail::hermitian_eigen(P);
  std::vector<std::vector<Complex>> occupied;
  for (std::size_t i = 0; i < eig.values.size(); i++) {
    if (eig.values[i] > 0.5) occupied.push_back(eig.vectors[i]);
  }
  return bott_index_from_basis(occupied, x_coords, y_coords, Lx, Ly);
}

// Qi-Wu-Zhang (2006) 2-band lattice Chern insulator:
//   H(k) = sin(kx) sigma_x + sin(ky) sigma_y + (m + cos(kx) + cos(ky)) sigma_z.
// Lower-band Chern number: C_1(m) = +1 (-2 < m < 0), -1 (0 < m < 2), 0 (|m| > 2).
struct QwzMomentumModel {
  std::size_t nk = 0;
  double mass_m = 0.0;
  double min_band_gap = 0.0;
  std::vector<std::vector<Complex>> lower_band_states;
  std::vector<Operator> lower_band_projectors;
};

inline QwzMomentumModel qwz_chern_model(std::size_t nk, double mass_m) {
  if (nk < 2) {
    throw std::invalid_argument("ploke::topalg::qwz_chern_model: nk must be >= 2");
  }
  if (!std::isfinite(mass_m)) {
    throw std::invalid_argument("ploke::topalg::qwz_chern_model: mass_m must be finite");
  }

  QwzMomentumModel model;
  model.nk = nk;
  model.mass_m = mass_m;
  model.lower_band_states.reserve(nk * nk);
  model.lower_band_projectors.reserve(nk * nk);

  const double dk = 2.0 * std::numbers::pi / static_cast<double>(nk);
  double min_gap = std::numeric_limits<double>::infinity();

  for (std::size_t ix = 0; ix < nk; ix++) {
    const double kx = static_cast<double>(ix) * dk;
    const double sx = std::sin(kx);
    const double cx = std::cos(kx);
    for (std::size_t iy = 0; iy < nk; iy++) {
      const double ky = static_cast<double>(iy) * dk;
      const double sy = std::sin(ky);
      const double cy = std::cos(ky);
      const double dz = mass_m + cx + cy;
      const double r = std::sqrt(sx * sx + sy * sy + dz * dz);
      min_gap = std::min(min_gap, 2.0 * r);
      if (r <= 1e-12) {
        throw std::invalid_argument("ploke::topalg::qwz_chern_model: gap closes on momentum grid");
      }

      std::vector<Complex> psi(2);
      if (dz >= 0.0) {
        const double inv = 1.0 / std::sqrt(2.0 * r * (r + dz));
        psi[0] = Complex(-sx, sy) * inv;
        psi[1] = Complex(r + dz, 0.0) * inv;
      } else {
        const double inv = 1.0 / std::sqrt(2.0 * r * (r - dz));
        psi[0] = Complex(r - dz, 0.0) * inv;
        psi[1] = Complex(-sx, -sy) * inv;
      }

      Operator P(2);
      P(0, 0) = psi[0] * std::conj(psi[0]);
      P(0, 1) = psi[0] * std::conj(psi[1]);
      P(1, 0) = psi[1] * std::conj(psi[0]);
      P(1, 1) = psi[1] * std::conj(psi[1]);

      model.lower_band_states.push_back(std::move(psi));
      model.lower_band_projectors.push_back(std::move(P));
    }
  }
  model.min_band_gap = min_gap;
  return model;
}

struct QwzRealSpaceModel {
  std::size_t lx = 0;
  std::size_t ly = 0;
  double mass_m = 0.0;
  double spectral_gap = 0.0;
  Operator hamiltonian;
  Operator occupied_projector;
  std::vector<std::vector<Complex>> occupied_basis;
  std::vector<double> x_coords;
  std::vector<double> y_coords;
};

// Real-space tight-binding Qi-Wu-Zhang Hamiltonian on a periodic Lx x Ly torus with optional
// per-site mass disorder w(x, y) sigma_z breaking translational invariance.
inline QwzRealSpaceModel qwz_real_space_model(
    std::size_t lx,
    std::size_t ly,
    double mass_m,
    const std::vector<double>& site_disorder = {}) {
  if (lx < 2 || ly < 2) {
    throw std::invalid_argument("ploke::topalg::qwz_real_space_model: lx and ly must be >= 2");
  }
  if (!std::isfinite(mass_m)) {
    throw std::invalid_argument("ploke::topalg::qwz_real_space_model: mass_m must be finite");
  }
  const std::size_t n_sites = lx * ly;
  if (!site_disorder.empty() && site_disorder.size() != n_sites) {
    throw std::invalid_argument("ploke::topalg::qwz_real_space_model: site_disorder length must equal lx * ly");
  }
  for (double w : site_disorder) {
    if (!std::isfinite(w)) {
      throw std::invalid_argument("ploke::topalg::qwz_real_space_model: non-finite disorder value");
    }
  }

  const std::size_t N = 2 * n_sites;
  Operator H(N);
  std::vector<double> xs(N, 0.0), ys(N, 0.0);

  const Operator sx = physis::quantum::pauli_x();
  const Operator sy = physis::quantum::pauli_y();
  const Operator sz = physis::quantum::pauli_z();

  // Hopping matrices: T_x = (sigma_z - i sigma_x) / 2, T_y = (sigma_z - i sigma_y) / 2.
  const Operator Tx = Complex(0.5, 0.0) * sz + Complex(0.0, -0.5) * sx;
  const Operator Tx_dag = physis::quantum::dagger(Tx);
  const Operator Ty = Complex(0.5, 0.0) * sz + Complex(0.0, -0.5) * sy;
  const Operator Ty_dag = physis::quantum::dagger(Ty);

  auto base_idx = [&](std::size_t x, std::size_t y) { return 2 * ((x % lx) * ly + (y % ly)); };
  auto add_block = [&](std::size_t r0, std::size_t c0, const Operator& B) {
    for (std::size_t a = 0; a < 2; a++) {
      for (std::size_t b = 0; b < 2; b++) H(r0 + a, c0 + b) += B(a, b);
    }
  };

  for (std::size_t x = 0; x < lx; x++) {
    for (std::size_t y = 0; y < ly; y++) {
      const std::size_t site = x * ly + y;
      const std::size_t b0 = 2 * site;
      xs[b0] = xs[b0 + 1] = static_cast<double>(x);
      ys[b0] = ys[b0 + 1] = static_cast<double>(y);

      const double local_m = mass_m + (site_disorder.empty() ? 0.0 : site_disorder[site]);
      add_block(b0, b0, Complex(local_m, 0.0) * sz);

      const std::size_t bx_plus = base_idx(x + 1, y);
      const std::size_t bx_minus = base_idx(x + lx - 1, y);
      const std::size_t by_plus = base_idx(x, y + 1);
      const std::size_t by_minus = base_idx(x, y + ly - 1);

      add_block(b0, bx_plus, Tx);
      add_block(b0, bx_minus, Tx_dag);
      add_block(b0, by_plus, Ty);
      add_block(b0, by_minus, Ty_dag);
    }
  }

  const auto eig = detail::hermitian_eigen(H);
  const std::size_t n_occ = n_sites;  // half-filling (lower band)
  std::vector<std::vector<Complex>> occ(eig.vectors.begin(), eig.vectors.begin() + static_cast<std::ptrdiff_t>(n_occ));

  Operator P(N);
  for (const auto& psi : occ) {
    for (std::size_t i = 0; i < N; i++) {
      for (std::size_t j = 0; j < N; j++) P(i, j) += psi[i] * std::conj(psi[j]);
    }
  }

  QwzRealSpaceModel model;
  model.lx = lx;
  model.ly = ly;
  model.mass_m = mass_m;
  model.spectral_gap = eig.values[n_occ] - eig.values[n_occ - 1];
  model.hamiltonian = std::move(H);
  model.occupied_projector = std::move(P);
  model.occupied_basis = std::move(occ);
  model.x_coords = std::move(xs);
  model.y_coords = std::move(ys);
  return model;
}

}  // namespace ploke::topalg
