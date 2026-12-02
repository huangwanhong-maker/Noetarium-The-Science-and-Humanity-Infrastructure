// Operator-Algebraic Dynamics (ploke::opalg): finite-dimensional C*-algebras, exact GNS
// representations, von Neumann (W*) commutant / bicommutant / center decompositions,
// Tomita-Takesaki modular flow & KMS thermal equilibrium diagnostics, open-system Lindblad
// W*-diagnostics, and classical Markov-to-CPTP Koopman-Perron-Frobenius lifts (ADR 0191).
//
// Pure header-only C++20; zero file, network, or stdout I/O.
// Reuses physis::quantum::Operator directly as Op and pairs structural reductions with
// phainein::rep::LossManifest accounting.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/linalg/rectangular.hpp>
#include <phainein/rep/representations.hpp>
#include <physis/quantum/lindblad.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ploke::opalg {

using Op = physis::quantum::Operator;
using Complex = std::complex<double>;

inline constexpr std::size_t kMaxOperatorDim = 24;

namespace detail {

inline void validate_positive_tolerance(double tol, std::string_view ctx) {
  if (!std::isfinite(tol) || tol <= 0.0) {
    throw std::invalid_argument(std::string(ctx) + ": tolerance must be finite and strictly positive");
  }
}

inline void validate_finite(double x, std::string_view name, std::string_view ctx) {
  if (!std::isfinite(x)) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) + " must be finite");
  }
}

inline void validate_operator_with_cap(const Op& A, std::size_t max_dim, std::string_view ctx) {
  if (A.n < 1 || A.n > max_dim) {
    throw std::invalid_argument(std::string(ctx) + ": operator dimension must lie in [1, " +
                                std::to_string(max_dim) + "]");
  }
  if (A.a.size() != A.n * A.n) {
    throw std::invalid_argument(std::string(ctx) + ": operator storage size does not match n * n");
  }
  for (const Complex& z : A.a) {
    if (!std::isfinite(z.real()) || !std::isfinite(z.imag())) {
      throw std::invalid_argument(std::string(ctx) + ": operator contains non-finite entry");
    }
  }
}

inline void validate_operator(const Op& A, std::string_view ctx) {
  validate_operator_with_cap(A, kMaxOperatorDim, ctx);
}

inline void validate_same_dim_with_cap(const Op& A, const Op& B, std::size_t max_dim, std::string_view ctx) {
  validate_operator_with_cap(A, max_dim, ctx);
  validate_operator_with_cap(B, max_dim, ctx);
  if (A.n != B.n) {
    throw std::invalid_argument(std::string(ctx) + ": operator dimensions do not match");
  }
}

inline void validate_same_dim(const Op& A, const Op& B, std::string_view ctx) {
  validate_same_dim_with_cap(A, B, kMaxOperatorDim, ctx);
}

inline double raw_frobenius_norm(const Op& A) {
  double scale = 0.0;
  double ssq = 1.0;
  for (const Complex& z : A.a) {
    const double v = std::abs(z);
    if (v == 0.0) continue;
    if (scale < v) {
      const double r = scale / v;
      ssq = 1.0 + ssq * r * r;
      scale = v;
    } else {
      const double r = v / scale;
      ssq += r * r;
    }
  }
  return scale * std::sqrt(ssq);
}

inline Op raw_hermitian_part(const Op& A) {
  Op H(A.n);
  for (std::size_t i = 0; i < A.n; ++i) {
    H(i, i) = Complex(A(i, i).real(), 0.0);
    for (std::size_t j = i + 1; j < A.n; ++j) {
      const Complex v = Complex(0.5, 0.0) * (A(i, j) + std::conj(A(j, i)));
      H(i, j) = v;
      H(j, i) = std::conj(v);
    }
  }
  return H;
}

inline Op diagonal_part(const Op& A) {
  Op D(A.n);
  for (std::size_t i = 0; i < A.n; ++i) D(i, i) = A(i, i);
  return D;
}

// Orthonormal real basis of Herm(n) under the Hilbert-Schmidt inner product <X, Y> = Tr(XY).
// Ordering:
//   [0, n(n-1)/2)             : (E_{ij} + E_{ji}) / sqrt(2)            for i < j
//   [n(n-1)/2, n(n-1))        : i (E_{ij} - E_{ji}) / sqrt(2)          for i < j
//   [n(n-1), n^2 - 1)         : traceless Helmert diagonals D_1..D_{n-1}
//   n^2 - 1                   : I_n / sqrt(n)
// Placing I_n / sqrt(n) last ensures the final column of ad_H(X) = i[X, H] is identically zero.
inline std::vector<Op> hermitian_orthonormal_basis(std::size_t n) {
  const std::size_t n2 = n * n;
  std::vector<Op> basis;
  basis.reserve(n2);
  const double inv_sqrt2 = 1.0 / std::sqrt(2.0);

  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      Op E(n);
      E(i, j) = Complex(inv_sqrt2, 0.0);
      E(j, i) = Complex(inv_sqrt2, 0.0);
      basis.push_back(std::move(E));
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      Op E(n);
      E(i, j) = Complex(0.0, inv_sqrt2);
      E(j, i) = Complex(0.0, -inv_sqrt2);
      basis.push_back(std::move(E));
    }
  }
  for (std::size_t k = 1; k < n; ++k) {
    Op D(n);
    const double norm = 1.0 / std::sqrt(static_cast<double>(k * (k + 1)));
    for (std::size_t j = 0; j < k; ++j) D(j, j) = Complex(norm, 0.0);
    D(k, k) = Complex(-static_cast<double>(k) * norm, 0.0);
    basis.push_back(std::move(D));
  }
  Op id_scaled(n);
  const double inv_sqrtn = 1.0 / std::sqrt(static_cast<double>(n));
  for (std::size_t i = 0; i < n; ++i) id_scaled(i, i) = Complex(inv_sqrtn, 0.0);
  basis.push_back(std::move(id_scaled));
  return basis;
}

// Isometric coordinates of a Hermitian matrix H in the orthonormal Herm(n) basis above.
inline std::vector<double> hermitian_to_coords(const Op& H) {
  const std::size_t n = H.n;
  const std::size_t n2 = n * n;
  std::vector<double> v;
  v.reserve(n2);
  const double sqrt2 = std::sqrt(2.0);

  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      v.push_back(sqrt2 * H(i, j).real());
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      // <i(E_ij - E_ji)/sqrt(2), H> = sqrt(2) * Im(H_{ij})
      v.push_back(sqrt2 * H(i, j).imag());
    }
  }
  double prefix = 0.0;
  for (std::size_t k = 1; k < n; ++k) {
    prefix += H(k - 1, k - 1).real();
    const double norm = 1.0 / std::sqrt(static_cast<double>(k * (k + 1)));
    v.push_back((prefix - static_cast<double>(k) * H(k, k).real()) * norm);
  }
  double tr = 0.0;
  for (std::size_t i = 0; i < n; ++i) tr += H(i, i).real();
  v.push_back(tr / std::sqrt(static_cast<double>(n)));
  return v;
}

inline Op coords_to_hermitian(std::size_t n, const std::vector<double>& coords, const std::vector<Op>& basis) {
  Op H(n);
  const std::size_t n2 = n * n;
  for (std::size_t k = 0; k < n2; ++k) {
    const double c = coords[k];
    if (c == 0.0) continue;
    for (std::size_t idx = 0; idx < n2; ++idx) {
      H.a[idx] += c * basis[k].a[idx];
    }
  }
  return raw_hermitian_part(H);
}

// Compute an orthonormal Hermitian basis of {X in Herm(n) : [X, H_k] = 0 for all k}
// via streaming QR compression of the real skew-symmetric operators X |-> i[X, H_k],
// preserving singular values without squaring the condition number.
inline std::vector<Op> commutant_hermitian_basis(
    std::size_t n,
    const std::vector<Op>& hermitian_generators,
    double tol) {
  const std::size_t n2 = n * n;
  const auto basis = hermitian_orthonormal_basis(n);

  calx::linalg::Rectangular R(0, n2);
  bool full_commutant_rank = false;

  for (const Op& H_raw : hermitian_generators) {
    const Op H = raw_hermitian_part(H_raw);
    const double h_norm = raw_frobenius_norm(H);
    const double mean_tr = physis::quantum::trace(H).real() / static_cast<double>(n);
    Op H0 = H;
    for (std::size_t i = 0; i < n; ++i) H0(i, i) -= Complex(mean_tr, 0.0);
    const double h0_norm = raw_frobenius_norm(H0);
    if (h0_norm <= tol * std::max(1.0, h_norm)) continue;
    for (Complex& z : H0.a) z /= h0_norm;

    // Build M_H (n^2 x n^2): column j is coords(i [E_j, H0]).
    // Since E_j and H0 are Hermitian, (E_j H0 - H0 E_j) = P - P^\dagger where P = E_j H0.
    calx::linalg::Rectangular stacked(R.rows + n2, n2);
    for (std::size_t r = 0; r < R.rows; ++r) {
      for (std::size_t c = 0; c < n2; ++c) stacked(r, c) = R(r, c);
    }
    for (std::size_t j = 0; j + 1 < n2; ++j) {  // last basis element is I/sqrt(n), always commutes
      const Op P = basis[j] * H0;
      Op comm_i(n);
      for (std::size_t r = 0; r < n; ++r) {
        comm_i(r, r) = Complex(-2.0 * P(r, r).imag(), 0.0);
        for (std::size_t c = r + 1; c < n; ++c) {
          const Complex d = P(r, c) - std::conj(P(c, r));
          const Complex val(-d.imag(), d.real());  // i * d
          comm_i(r, c) = val;
          comm_i(c, r) = std::conj(val);
        }
      }
      const std::vector<double> col = hermitian_to_coords(comm_i);
      for (std::size_t row = 0; row < n2; ++row) {
        stacked(R.rows + row, j) = col[row];
      }
    }

    const auto qr_s = calx::linalg::qr(stacked, /*pivoting=*/false);
    const auto r_sq = calx::linalg::r_factor(qr_s, n2);
    R = calx::linalg::Rectangular::from_square(r_sq);

    // Confirm early exit via column-pivoted QR whenever all n^2 - 1 traceless diagonals are nonzero.
    bool all_pivots_nonzero = true;
    for (std::size_t i = 0; i + 1 < n2; ++i) {
      if (std::fabs(R(i, i)) <= 100.0 * tol) {
        all_pivots_nonzero = false;
        break;
      }
    }
    if (all_pivots_nonzero) {
      const auto confirm_qr = calx::linalg::qr(R.transpose(), /*pivoting=*/true, tol);
      const double confirm_r00 =
          (confirm_qr.factors.rows > 0 && confirm_qr.factors.cols > 0)
              ? std::fabs(confirm_qr.factors(0, 0))
              : 0.0;
      if (confirm_r00 > tol && confirm_qr.rank == n2 - 1) {
        full_commutant_rank = true;
        break;
      }
    }
  }

  if (R.rows == 0) {
    return basis;
  }
  if (full_commutant_rank) {
    return {basis.back()};  // only C * I_n commutes
  }

  const auto Rt = R.transpose();
  const auto qr_rt = calx::linalg::qr(Rt, /*pivoting=*/true, tol);
  const double r00 = (qr_rt.factors.rows > 0 && qr_rt.factors.cols > 0)
                         ? std::fabs(qr_rt.factors(0, 0))
                         : 0.0;
  const std::size_t rank = (r00 <= tol) ? 0 : qr_rt.rank;

  std::vector<Op> null_basis;
  null_basis.reserve(n2 - rank);
  std::vector<double> unit(n2, 0.0);
  for (std::size_t j = rank; j < n2; ++j) {
    std::fill(unit.begin(), unit.end(), 0.0);
    unit[j] = 1.0;
    const std::vector<double> qcol = calx::linalg::apply_q(qr_rt, unit);
    null_basis.push_back(coords_to_hermitian(n, qcol, basis));
  }
  return null_basis;
}

// Deterministic Hermitian test basis for KMS verification:
//   - For n <= 8: full orthonormal Herm(n) basis (size n^2 <= 64).
//   - For 9 <= n <= 24: complete generating Hermitian set of size 3n (diagonal projectors
//     plus cyclic nearest-neighbor real/imaginary hopping matrices), which generates M_n(C)
//     so vanishing KMS residual on this basis holds iff rho == rho_beta.
inline std::vector<Op> kms_test_basis(std::size_t n) {
  if (n <= 8) {
    return hermitian_orthonormal_basis(n);
  }
  std::vector<Op> test;
  test.reserve(3 * n);
  const double inv_sqrt2 = 1.0 / std::sqrt(2.0);
  for (std::size_t i = 0; i < n; ++i) {
    Op D(n);
    D(i, i) = Complex(1.0, 0.0);
    test.push_back(std::move(D));
  }
  for (std::size_t i = 0; i < n; ++i) {
    const std::size_t j = (i + 1) % n;
    Op R(n);
    R(i, j) = Complex(inv_sqrt2, 0.0);
    R(j, i) = Complex(inv_sqrt2, 0.0);
    test.push_back(std::move(R));

    Op Iop(n);
    Iop(i, j) = Complex(0.0, inv_sqrt2);
    Iop(j, i) = Complex(0.0, -inv_sqrt2);
    test.push_back(std::move(Iop));
  }
  return test;
}

}  // namespace detail

// ============================================================================
// 1. Hermitian & General Spectral Utilities
// ============================================================================

inline double frobenius_norm(const Op& A) {
  detail::validate_operator_with_cap(A, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::frobenius_norm");
  return detail::raw_frobenius_norm(A);
}

inline Op hermitian_part(const Op& A) {
  detail::validate_operator_with_cap(A, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::hermitian_part");
  return detail::raw_hermitian_part(A);
}

inline Op antihermitian_part(const Op& A) {
  detail::validate_operator_with_cap(A, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::antihermitian_part");
  Op K(A.n);
  for (std::size_t i = 0; i < A.n; ++i) {
    K(i, i) = Complex(0.0, A(i, i).imag());
    for (std::size_t j = i + 1; j < A.n; ++j) {
      const Complex v = Complex(0.5, 0.0) * (A(i, j) - std::conj(A(j, i)));
      K(i, j) = v;
      K(j, i) = -std::conj(v);
    }
  }
  return K;
}

inline Op commutator(const Op& A, const Op& B) {
  detail::validate_same_dim_with_cap(A, B, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::commutator");
  return A * B - B * A;
}

inline Op anticommutator(const Op& A, const Op& B) {
  detail::validate_same_dim_with_cap(A, B, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::anticommutator");
  return A * B + B * A;
}

inline bool is_hermitian(const Op& A, double tol = 1e-10) {
  detail::validate_operator_with_cap(A, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::is_hermitian");
  detail::validate_positive_tolerance(tol, "ploke::opalg::is_hermitian");
  const double scale = std::max(1.0, detail::raw_frobenius_norm(A));
  return detail::raw_frobenius_norm(A - physis::quantum::dagger(A)) <= tol * scale;
}

inline bool is_unitary(const Op& A, double tol = 1e-10) {
  detail::validate_operator_with_cap(A, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::is_unitary");
  detail::validate_positive_tolerance(tol, "ploke::opalg::is_unitary");
  const Op eye = Op::identity(A.n);
  const double scale = std::max(1.0, std::sqrt(static_cast<double>(A.n)));
  return detail::raw_frobenius_norm(physis::quantum::dagger(A) * A - eye) <= tol * scale;
}

inline double coherence_ratio(const Op& rho) {
  detail::validate_operator_with_cap(rho, kMaxOperatorDim * kMaxOperatorDim, "ploke::opalg::coherence_ratio");
  const double nrm = detail::raw_frobenius_norm(rho);
  if (nrm == 0.0) return 0.0;
  return detail::raw_frobenius_norm(rho - detail::diagonal_part(rho)) / nrm;
}

struct HermitianEigen {
  std::vector<double> eigenvalues;   // ascending: lambda_0 <= ... <= lambda_{n-1}
  Op eigenvectors;                   // unitary U: columns are orthonormal eigenvectors of H
  double reconstruction_error = 0.0; // ||U Lambda U^\dagger - H||_F
  double unitarity_error = 0.0;      // ||U^\dagger U - I||_F
};

// Exact cyclic complex Hermitian Jacobi eigensolver.
// Eliminates complex off-diagonal pivots a_{pq} = r e^{i phi} directly via 2x2 unitary
// Givens rotations J = [[c, s u], [-s conj(u), c]], converging quadratically to ~1e-15
// with zero degenerate-pair splitting ambiguity.
inline HermitianEigen hermitian_eigen(const Op& H, double hermitian_tol = 1e-9) {
  detail::validate_operator(H, "ploke::opalg::hermitian_eigen");
  detail::validate_positive_tolerance(hermitian_tol, "ploke::opalg::hermitian_eigen");
  if (!is_hermitian(H, hermitian_tol)) {
    throw std::invalid_argument("ploke::opalg::hermitian_eigen: matrix is not Hermitian within tolerance");
  }

  const std::size_t n = H.n;
  Op A = detail::raw_hermitian_part(H);
  Op U = Op::identity(n);
  const double scale = detail::raw_frobenius_norm(A);

  if (scale > 0.0 && n > 1) {
    const double eps_stop = 1e-15 * scale;
    const double eps_pivot = 1e-16 * scale;
    for (int sweep = 0; sweep < 64; ++sweep) {
      double max_off = 0.0;
      for (std::size_t p = 0; p < n; ++p) {
        for (std::size_t q = p + 1; q < n; ++q) {
          max_off = std::max(max_off, std::abs(A(p, q)));
        }
      }
      if (max_off <= eps_stop) break;

      for (std::size_t p = 0; p < n; ++p) {
        for (std::size_t q = p + 1; q < n; ++q) {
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

          for (std::size_t k = 0; k < n; ++k) {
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

          for (std::size_t k = 0; k < n; ++k) {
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
  out.eigenvalues.resize(n);
  out.eigenvectors = Op(n);
  for (std::size_t col = 0; col < n; ++col) {
    const std::size_t src = order[col];
    out.eigenvalues[col] = A(src, src).real();

    // Canonicalize global phase so the largest-magnitude component of column `col` is real positive.
    std::size_t pivot_row = 0;
    double best_mag = -1.0;
    for (std::size_t r = 0; r < n; ++r) {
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
    for (std::size_t r = 0; r < n; ++r) {
      out.eigenvectors(r, col) = U(r, src) * phase;
    }
  }

  Op recon(n);
  for (std::size_t k = 0; k < n; ++k) {
    const double lam = out.eigenvalues[k];
    for (std::size_t i = 0; i < n; ++i) {
      const Complex ui = out.eigenvectors(i, k) * lam;
      for (std::size_t j = 0; j < n; ++j) {
        recon(i, j) += ui * std::conj(out.eigenvectors(j, k));
      }
    }
  }
  out.reconstruction_error = detail::raw_frobenius_norm(recon - H);
  out.unitarity_error =
      detail::raw_frobenius_norm(physis::quantum::dagger(out.eigenvectors) * out.eigenvectors - Op::identity(n));
  return out;
}

inline bool is_positive_semidefinite(const Op& A, double tol = 1e-10) {
  detail::validate_operator(A, "ploke::opalg::is_positive_semidefinite");
  detail::validate_positive_tolerance(tol, "ploke::opalg::is_positive_semidefinite");
  if (!is_hermitian(A, tol)) return false;
  const auto eig = hermitian_eigen(detail::raw_hermitian_part(A), tol);
  double max_abs = 0.0;
  for (double lam : eig.eigenvalues) max_abs = std::max(max_abs, std::fabs(lam));
  return eig.eigenvalues.front() >= -tol * std::max(1.0, max_abs);
}

inline double cstar_norm(const Op& A) {
  detail::validate_operator(A, "ploke::opalg::cstar_norm");
  const Op gram = detail::raw_hermitian_part(physis::quantum::dagger(A) * A);
  const auto eig = hermitian_eigen(gram);
  return std::sqrt(std::max(0.0, eig.eigenvalues.back()));
}

inline double cstar_identity_residual(const Op& A) {
  detail::validate_operator(A, "ploke::opalg::cstar_identity_residual");
  const double n_a = cstar_norm(A);
  const double n_ada = cstar_norm(physis::quantum::dagger(A) * A);
  return std::fabs(n_ada - n_a * n_a);
}

template <class Func>
inline Op matrix_function_hermitian(const Op& H, Func&& f, double hermitian_tol = 1e-9) {
  const auto eig = hermitian_eigen(H, hermitian_tol);
  const std::size_t n = H.n;
  std::vector<Complex> vals(n);
  for (std::size_t k = 0; k < n; ++k) {
    const Complex v = static_cast<Complex>(f(eig.eigenvalues[k]));
    if (!std::isfinite(v.real()) || !std::isfinite(v.imag())) {
      throw std::invalid_argument(
          "ploke::opalg::matrix_function_hermitian: scalar function produced non-finite value at eigenvalue " +
          std::to_string(eig.eigenvalues[k]));
    }
    vals[k] = v;
  }
  Op out(n);
  for (std::size_t k = 0; k < n; ++k) {
    const Complex fk = vals[k];
    for (std::size_t i = 0; i < n; ++i) {
      const Complex uik = eig.eigenvectors(i, k) * fk;
      for (std::size_t j = 0; j < n; ++j) {
        out(i, j) += uik * std::conj(eig.eigenvectors(j, k));
      }
    }
  }
  return out;
}

inline Op unitary_evolution(const Op& H, double t, double hermitian_tol = 1e-9) {
  detail::validate_finite(t, "t", "ploke::opalg::unitary_evolution");
  return matrix_function_hermitian(
      H, [t](double lam) { return std::exp(Complex(0.0, -lam * t)); }, hermitian_tol);
}

inline Op gibbs_state(const Op& H, double beta, double hermitian_tol = 1e-9) {
  detail::validate_finite(beta, "beta", "ploke::opalg::gibbs_state");
  if (beta <= 0.0) {
    throw std::invalid_argument("ploke::opalg::gibbs_state: inverse temperature beta must be strictly positive");
  }
  const auto eig = hermitian_eigen(H, hermitian_tol);
  const std::size_t n = H.n;
  const double e0 = eig.eigenvalues.front();
  std::vector<double> w(n, 0.0);
  double z = 0.0;
  for (std::size_t k = 0; k < n; ++k) {
    w[k] = std::exp(-beta * (eig.eigenvalues[k] - e0));
    z += w[k];
  }
  if (!std::isfinite(z) || z <= 0.0) {
    throw std::invalid_argument("ploke::opalg::gibbs_state: partition function is non-finite or zero");
  }
  Op rho(n);
  for (std::size_t k = 0; k < n; ++k) {
    const double pk = w[k] / z;
    for (std::size_t i = 0; i < n; ++i) {
      const Complex ui = eig.eigenvectors(i, k) * pk;
      for (std::size_t j = 0; j < n; ++j) {
        rho(i, j) += ui * std::conj(eig.eigenvectors(j, k));
      }
    }
  }
  return detail::raw_hermitian_part(rho);
}

inline Op spectral_projection(const Op& H, double low, double high, double hermitian_tol = 1e-9) {
  detail::validate_finite(low, "low", "ploke::opalg::spectral_projection");
  detail::validate_finite(high, "high", "ploke::opalg::spectral_projection");
  if (low > high) {
    throw std::invalid_argument("ploke::opalg::spectral_projection: low must be <= high");
  }
  const auto eig = hermitian_eigen(H, hermitian_tol);
  const std::size_t n = H.n;
  Op P(n);
  for (std::size_t k = 0; k < n; ++k) {
    if (eig.eigenvalues[k] >= low && eig.eigenvalues[k] <= high) {
      for (std::size_t i = 0; i < n; ++i) {
        const Complex ui = eig.eigenvectors(i, k);
        for (std::size_t j = 0; j < n; ++j) {
          P(i, j) += ui * std::conj(eig.eigenvectors(j, k));
        }
      }
    }
  }
  return detail::raw_hermitian_part(P);
}

inline std::size_t k0_rank(const Op& P, double tol = 1e-8) {
  detail::validate_operator(P, "ploke::opalg::k0_rank");
  detail::validate_positive_tolerance(tol, "ploke::opalg::k0_rank");
  if (!is_hermitian(P, tol)) {
    throw std::invalid_argument("ploke::opalg::k0_rank: operator is not self-adjoint");
  }
  const double scale = std::max(1.0, detail::raw_frobenius_norm(P));
  if (detail::raw_frobenius_norm(P * P - P) > tol * scale) {
    throw std::invalid_argument("ploke::opalg::k0_rank: operator is not idempotent (P^2 != P)");
  }
  const double tr = physis::quantum::trace(P).real();
  return static_cast<std::size_t>(std::llround(std::max(0.0, tr)));
}

namespace detail {

inline HermitianEigen validate_density_matrix_eigen(const Op& rho, double tol, std::string_view ctx) {
  validate_operator(rho, ctx);
  validate_positive_tolerance(tol, ctx);
  if (!is_hermitian(rho, tol)) {
    throw std::invalid_argument(std::string(ctx) + ": density matrix must be Hermitian");
  }
  const Complex tr = physis::quantum::trace(rho);
  if (std::abs(tr - Complex(1.0, 0.0)) > tol) {
    throw std::invalid_argument(std::string(ctx) + ": density matrix must have unit trace");
  }
  const auto eig = hermitian_eigen(raw_hermitian_part(rho), tol);
  if (eig.eigenvalues.front() < -tol) {
    throw std::invalid_argument(std::string(ctx) + ": density matrix must be positive semidefinite");
  }
  return eig;
}

inline double entropy_from_eigenvalues(const std::vector<double>& evals) {
  double s = 0.0;
  for (double lam : evals) {
    const double p = std::clamp(lam, 0.0, 1.0);
    if (p > 0.0 && p < 1.0) s -= p * std::log(p);
  }
  return std::max(0.0, s);
}

}  // namespace detail

inline double von_neumann_entropy(const Op& rho, double tol = 1e-9) {
  const auto eig = detail::validate_density_matrix_eigen(rho, tol, "ploke::opalg::von_neumann_entropy");
  return detail::entropy_from_eigenvalues(eig.eigenvalues);
}

// ============================================================================
// 2. States & Exact GNS Representation
// ============================================================================

inline Complex gns_inner_product(const Op& rho, const Op& X, const Op& Y) {
  detail::validate_same_dim(rho, X, "ploke::opalg::gns_inner_product");
  detail::validate_same_dim(rho, Y, "ploke::opalg::gns_inner_product");
  return physis::quantum::trace(rho * physis::quantum::dagger(X) * Y);
}

struct GnsRepresentation {
  std::size_t algebra_dim = 0;
  std::size_t state_rank = 0;
  std::size_t hilbert_dim = 0;
  std::size_t kernel_dim = 0;
  bool is_pure = false;
  bool is_faithful = false;
  std::vector<double> gram_eigenvalues;      // all n^2 eigenvalues of G = I_n (x) rho^T (ascending)
  std::vector<Complex> cyclic_vector;        // Omega_omega = [I] in H_omega
  std::vector<Op> basis_operators;           // orthonormal basis B_alpha of M_n(C) / N_omega
  std::vector<Op> pi_observables;            // pi_omega(A_k) on H_omega
  std::vector<Complex> expectations_gns;     // <Omega_omega, pi_omega(A_k) Omega_omega>
  std::vector<Complex> expectations_trace;   // Tr(rho A_k)
  double cyclic_norm_error = 0.0;            // |<Omega_omega, Omega_omega> - 1|
  double gram_orthonormality_error = 0.0;    // max_{a,b} |<B_a, B_b>_omega - delta_{ab}|
  double max_fidelity_error = 0.0;           // max_k |<Omega, pi(A_k) Omega> - Tr(rho A_k)|
  double star_homomorphism_error = 0.0;      // max residual of pi(A^\dagger)=pi(A)^\dagger and pi(AB)=pi(A)pi(B)
  phainein::rep::LossManifest loss_manifest;

  // Spectral support of rho (retained modes with eigenvalue > tol) enabling quotient embeddings.
  std::vector<double> support_eigenvalues;
  std::vector<std::vector<Complex>> support_eigenvectors;

  // Quotient map M_n(C) -> H_omega = M_n(C) / N_omega: [X]_{(r, a)} = sqrt(p_r) (X v_r)_a.
  std::vector<Complex> embed(const Op& X) const {
    detail::validate_operator(X, "ploke::opalg::GnsRepresentation::embed");
    if (X.n != algebra_dim) {
      throw std::invalid_argument("ploke::opalg::GnsRepresentation::embed: dimension mismatch");
    }
    std::vector<Complex> out(hilbert_dim, Complex(0.0, 0.0));
    for (std::size_t r = 0; r < state_rank; ++r) {
      const double sr = std::sqrt(support_eigenvalues[r]);
      const auto& vr = support_eigenvectors[r];
      for (std::size_t a = 0; a < algebra_dim; ++a) {
        Complex acc(0.0, 0.0);
        for (std::size_t c = 0; c < algebra_dim; ++c) {
          acc += X(a, c) * vr[c];
        }
        out[r * algebra_dim + a] = sr * acc;
      }
    }
    return out;
  }

  // Left-regular GNS representation pi_omega(A) acting on H_omega: pi_omega(A)[X] = [A X].
  Op represent(const Op& A) const {
    detail::validate_operator(A, "ploke::opalg::GnsRepresentation::represent");
    if (A.n != algebra_dim) {
      throw std::invalid_argument("ploke::opalg::GnsRepresentation::represent: dimension mismatch");
    }
    Op pi(hilbert_dim);
    for (std::size_t r = 0; r < state_rank; ++r) {
      const std::size_t offset = r * algebra_dim;
      for (std::size_t a = 0; a < algebra_dim; ++a) {
        for (std::size_t c = 0; c < algebra_dim; ++c) {
          pi(offset + a, offset + c) = A(a, c);
        }
      }
    }
    return pi;
  }
};

inline GnsRepresentation gns_representation(
    const Op& rho,
    const std::vector<Op>& observables = {},
    double tol = 1e-10) {
  const auto eig = detail::validate_density_matrix_eigen(rho, tol, "ploke::opalg::gns_representation");
  const std::size_t n = rho.n;
  for (const Op& A : observables) {
    detail::validate_same_dim(rho, A, "ploke::opalg::gns_representation");
  }

  GnsRepresentation out;
  out.algebra_dim = n;

  // Over the matrix-unit basis E_{ab}, the GNS Gram matrix is
  //   G_{(a,b),(c,d)} = Tr(rho E_{ab}^\dagger E_{cd}) = delta_{ac} rho_{db} = (I_n (x) rho^T)_{(a,b),(c,d)}.
  // Its exact spectrum is each eigenvalue p_r of rho repeated n times.
  out.gram_eigenvalues.reserve(n * n);
  for (double lam : eig.eigenvalues) {
    const double clamped = std::max(0.0, lam);
    for (std::size_t a = 0; a < n; ++a) out.gram_eigenvalues.push_back(clamped);
  }

  for (std::size_t k = 0; k < n; ++k) {
    if (eig.eigenvalues[k] > tol) {
      out.support_eigenvalues.push_back(eig.eigenvalues[k]);
      std::vector<Complex> v(n);
      for (std::size_t i = 0; i < n; ++i) v[i] = eig.eigenvectors(i, k);
      out.support_eigenvectors.push_back(std::move(v));
    }
  }

  out.state_rank = out.support_eigenvalues.size();
  out.hilbert_dim = n * out.state_rank;
  out.kernel_dim = n * n - out.hilbert_dim;
  out.is_pure = (out.state_rank == 1);
  out.is_faithful = (out.state_rank == n);

  // Orthonormal basis operators B_{(r,a)} = (1 / sqrt(p_r)) |e_a><v_r| spanning M_n(C) / N_omega.
  out.basis_operators.reserve(out.hilbert_dim);
  for (std::size_t r = 0; r < out.state_rank; ++r) {
    const double inv_sr = 1.0 / std::sqrt(out.support_eigenvalues[r]);
    const auto& vr = out.support_eigenvectors[r];
    for (std::size_t a = 0; a < n; ++a) {
      Op B(n);
      for (std::size_t j = 0; j < n; ++j) {
        B(a, j) = inv_sr * std::conj(vr[j]);
      }
      out.basis_operators.push_back(std::move(B));
    }
  }

  // Verify GNS Gram orthonormality <B_alpha, B_beta>_omega = delta_{alpha, beta}.
  if (out.hilbert_dim <= 36) {
    for (std::size_t a = 0; a < out.hilbert_dim; ++a) {
      for (std::size_t b = 0; b < out.hilbert_dim; ++b) {
        const Complex ip = gns_inner_product(rho, out.basis_operators[a], out.basis_operators[b]);
        const Complex target = (a == b) ? Complex(1.0, 0.0) : Complex(0.0, 0.0);
        out.gram_orthonormality_error = std::max(out.gram_orthonormality_error, std::abs(ip - target));
      }
    }
  } else {
    // Exact reduced check: <B_{(r,a)}, B_{(s,c)}>_omega = delta_{ac} <v_s | rho | v_r> / sqrt(p_r p_s).
    for (std::size_t r = 0; r < out.state_rank; ++r) {
      std::vector<Complex> rho_vr(n, Complex(0.0, 0.0));
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) rho_vr[i] += rho(i, j) * out.support_eigenvectors[r][j];
      }
      for (std::size_t s = 0; s < out.state_rank; ++s) {
        Complex ip(0.0, 0.0);
        for (std::size_t i = 0; i < n; ++i) ip += std::conj(out.support_eigenvectors[s][i]) * rho_vr[i];
        ip /= std::sqrt(out.support_eigenvalues[r] * out.support_eigenvalues[s]);
        const Complex target = (r == s) ? Complex(1.0, 0.0) : Complex(0.0, 0.0);
        out.gram_orthonormality_error = std::max(out.gram_orthonormality_error, std::abs(ip - target));
      }
    }
  }

  out.cyclic_vector = out.embed(Op::identity(n));
  double norm_sq = 0.0;
  for (const Complex& z : out.cyclic_vector) norm_sq += std::norm(z);
  out.cyclic_norm_error = std::fabs(norm_sq - 1.0);

  out.pi_observables.reserve(observables.size());
  out.expectations_gns.reserve(observables.size());
  out.expectations_trace.reserve(observables.size());

  for (const Op& A : observables) {
    Op pi_a = out.represent(A);
    Complex exp_gns(0.0, 0.0);
    for (std::size_t i = 0; i < out.hilbert_dim; ++i) {
      Complex acc(0.0, 0.0);
      for (std::size_t j = 0; j < out.hilbert_dim; ++j) {
        acc += pi_a(i, j) * out.cyclic_vector[j];
      }
      exp_gns += std::conj(out.cyclic_vector[i]) * acc;
    }
    const Complex exp_tr = physis::quantum::expectation(rho, A);
    out.max_fidelity_error = std::max(out.max_fidelity_error, std::abs(exp_gns - exp_tr));

    const Op pi_ad = out.represent(physis::quantum::dagger(A));
    out.star_homomorphism_error = std::max(
        out.star_homomorphism_error,
        detail::raw_frobenius_norm(pi_ad - physis::quantum::dagger(pi_a)));

    out.expectations_gns.push_back(exp_gns);
    out.expectations_trace.push_back(exp_tr);
    out.pi_observables.push_back(std::move(pi_a));
  }

  if (observables.size() >= 2) {
    const Op pi_ab = out.represent(observables[0] * observables[1]);
    const Op prod = out.pi_observables[0] * out.pi_observables[1];
    out.star_homomorphism_error =
        std::max(out.star_homomorphism_error, detail::raw_frobenius_norm(pi_ab - prod));
  }

  out.loss_manifest.representation_name = "gns_representation";
  out.loss_manifest.algebraic_target =
      "GNS cyclic Hilbert space H_omega = M_n(C) / N_omega (dim = " + std::to_string(out.hilbert_dim) + ")";
  out.loss_manifest.preserved = {
      "exact C*-algebra *-homomorphism pi_omega(AB) = pi_omega(A) pi_omega(B), pi_omega(A^*) = pi_omega(A)^*",
      "exact state expectation <Omega_omega, pi_omega(A) Omega_omega> = Tr(rho A)",
      "Gelfand left-ideal quotient inner product <[X], [Y]> = Tr(rho X^* Y)",
  };
  if (out.is_faithful) {
    out.loss_manifest.lost = {"none (faithful state: Gelfand left-ideal kernel N_omega = {0})"};
    out.loss_manifest.reversible = true;
  } else {
    out.loss_manifest.lost = {
        "Gelfand left-ideal kernel N_omega of complex dimension " + std::to_string(out.kernel_dim) +
            " quotiented to zero",
        "operator matrix components acting solely on ker(rho) are invisible to <., .>_omega",
    };
    out.loss_manifest.reversible = false;
  }

  return out;
}

// ============================================================================
// 3. Von Neumann (W*) Commutant, Bicommutant & Center Decomposition
// ============================================================================

struct VonNeumannStructure {
  std::size_t algebra_dim = 0;
  std::size_t dim_commutant_complex = 0;
  std::size_t dim_bicommutant_complex = 0;
  std::size_t dim_center_complex = 0;      // classical superselection sector count
  bool is_abelian = false;                 // dim Z(M) == dim M''
  bool is_factor = false;                  // dim Z(M) == 1
  double noncommutativity_index = 0.0;     // 1.0 - dim(Z(M)) / dim(M'')
  std::vector<Op> commutant_basis;         // orthonormal Hermitian basis of M'_sa (spans M' over C)
  std::vector<Op> bicommutant_basis;       // orthonormal Hermitian basis of M''_sa (spans M'' over C)
  std::vector<Op> center_basis;            // orthonormal Hermitian basis of Z(M)_sa (spans Z(M) over C)
  double commutant_residual = 0.0;         // max ||[B, G]||_F over B in M', G in generators
  double bicommutant_residual = 0.0;       // max ||[A, B]||_F over A in M'', B in M'
  double center_residual = 0.0;            // max ||[Z, A]||_F over Z in Z(M), A in M''
  double bicommutant_closure_error = 0.0;  // max distance of generators from M''
  phainein::rep::LossManifest loss_manifest;
};

inline VonNeumannStructure von_neumann_structure(
    std::size_t dim,
    const std::vector<Op>& generators,
    double tol = 1e-9) {
  if (dim < 1 || dim > kMaxOperatorDim) {
    throw std::invalid_argument("ploke::opalg::von_neumann_structure: dimension must lie in [1, " +
                                std::to_string(kMaxOperatorDim) + "]");
  }
  detail::validate_positive_tolerance(tol, "ploke::opalg::von_neumann_structure");

  // Close generators with I and G_k^\dagger by decomposing each G_k into Hermitian parts
  // H_re = (G_k + G_k^\dagger)/2 and H_im = (G_k - G_k^\dagger)/(2i).
  std::vector<Op> herm_gens;
  herm_gens.reserve(2 * generators.size() + 1);
  herm_gens.push_back(Op::identity(dim));
  for (const Op& G : generators) {
    detail::validate_operator(G, "ploke::opalg::von_neumann_structure");
    if (G.n != dim) {
      throw std::invalid_argument("ploke::opalg::von_neumann_structure: generator dimension mismatch");
    }
    const double g_norm = std::max(1.0, detail::raw_frobenius_norm(G));
    const Op h_re = hermitian_part(G);
    const Op h_im = Complex(0.0, -1.0) * antihermitian_part(G);
    if (detail::raw_frobenius_norm(h_re) > tol * g_norm) {
      herm_gens.push_back(h_re);
    }
    if (detail::raw_frobenius_norm(h_im) > tol * g_norm) {
      herm_gens.push_back(h_im);
    }
  }

  VonNeumannStructure out;
  out.algebra_dim = dim;

  // 1. Commutant M' = {X : [X, G_k] = [X, G_k^\dagger] = 0}.
  out.commutant_basis = detail::commutant_hermitian_basis(dim, herm_gens, tol);
  out.dim_commutant_complex = out.commutant_basis.size();

  // 2. Bicommutant M'' = (M')' (von Neumann Bicommutant Theorem).
  out.bicommutant_basis = detail::commutant_hermitian_basis(dim, out.commutant_basis, tol);
  out.dim_bicommutant_complex = out.bicommutant_basis.size();

  // 3. Center Z(M) = M'' \cap M' = (M' \cup M'')' since M''' = M'.
  std::vector<Op> combined;
  combined.reserve(out.commutant_basis.size() + out.bicommutant_basis.size());
  combined.insert(combined.end(), out.commutant_basis.begin(), out.commutant_basis.end());
  combined.insert(combined.end(), out.bicommutant_basis.begin(), out.bicommutant_basis.end());
  out.center_basis = detail::commutant_hermitian_basis(dim, combined, tol);
  out.dim_center_complex = out.center_basis.size();

  out.is_abelian = (out.dim_center_complex == out.dim_bicommutant_complex);
  out.is_factor = (out.dim_center_complex == 1);
  out.noncommutativity_index =
      out.dim_bicommutant_complex == 0
          ? 0.0
          : 1.0 - static_cast<double>(out.dim_center_complex) /
                      static_cast<double>(out.dim_bicommutant_complex);

  // Self-verification residuals.
  for (const Op& B : out.commutant_basis) {
    for (const Op& G : generators) {
      out.commutant_residual =
          std::max(out.commutant_residual, detail::raw_frobenius_norm(commutator(B, G)));
      out.commutant_residual =
          std::max(out.commutant_residual,
                   detail::raw_frobenius_norm(commutator(B, physis::quantum::dagger(G))));
    }
  }
  for (const Op& A : out.bicommutant_basis) {
    for (const Op& B : out.commutant_basis) {
      out.bicommutant_residual =
          std::max(out.bicommutant_residual, detail::raw_frobenius_norm(commutator(A, B)));
    }
  }
  for (const Op& Z : out.center_basis) {
    for (const Op& A : out.bicommutant_basis) {
      out.center_residual =
          std::max(out.center_residual, detail::raw_frobenius_norm(commutator(Z, A)));
    }
  }

  // Verify M \subseteq M'' by projecting each Hermitian part of every generator onto M''_sa.
  for (const Op& H : herm_gens) {
    Op proj(dim);
    for (const Op& B : out.bicommutant_basis) {
      const double coeff = physis::quantum::trace(B * H).real();
      for (std::size_t idx = 0; idx < dim * dim; ++idx) proj.a[idx] += coeff * B.a[idx];
    }
    out.bicommutant_closure_error =
        std::max(out.bicommutant_closure_error, detail::raw_frobenius_norm(H - proj));
  }

  out.loss_manifest.representation_name = "von_neumann_structure";
  out.loss_manifest.algebraic_target =
      "W*-algebra M'' <= M_" + std::to_string(dim) + "(C) with commutant M' and center Z(M)";
  out.loss_manifest.preserved = {
      "exact bicommutant von Neumann closure M'' = (M')'",
      "exact commutant symmetry algebra M'",
      "classical superselection center Z(M) = M'' cap M' and sector count",
      "factor / Abelian classification and noncommutativity index",
  };
  out.loss_manifest.lost = {
      "specific generator presentation order and non-algebraic generator scaling (only W*-span M'' is retained)",
  };
  out.loss_manifest.reversible = false;
  return out;
}

inline VonNeumannStructure von_neumann_structure(const std::vector<Op>& generators, double tol = 1e-9) {
  if (generators.empty()) {
    throw std::invalid_argument(
        "ploke::opalg::von_neumann_structure: generators cannot be empty without explicit dimension");
  }
  return von_neumann_structure(generators.front().n, generators, tol);
}

// ============================================================================
// 4. Tomita-Takesaki Modular Flow, KMS Equilibrium & Lindblad W*-Diagnostics
// ============================================================================

namespace detail {

inline Op analytic_continuation_ibeta(const HermitianEigen& h_eig, double beta, const Op& B) {
  const std::size_t n = B.n;
  const double spectral_spread = h_eig.eigenvalues.back() - h_eig.eigenvalues.front();
  if (!std::isfinite(spectral_spread) || beta * spectral_spread > 700.0) {
    throw std::invalid_argument(
        "ploke::opalg::tomita_takesaki_kms: beta * spectral_spread exceeds exp overflow bound (700)");
  }
  const double mid = 0.5 * (h_eig.eigenvalues.front() + h_eig.eigenvalues.back());
  std::vector<double> exp_neg(n), exp_pos(n);
  for (std::size_t k = 0; k < n; ++k) {
    const double arg = beta * (h_eig.eigenvalues[k] - mid);
    exp_neg[k] = std::exp(-arg);
    exp_pos[k] = std::exp(arg);
    if (!std::isfinite(exp_neg[k]) || !std::isfinite(exp_pos[k])) {
      throw std::invalid_argument(
          "ploke::opalg::tomita_takesaki_kms: beta * spectral_spread overflows exp(+-beta H)");
    }
  }
  // Compute U^\dagger B U, scale (j, k) entry by exp(-beta E_j) * exp(+beta E_k), rotate back by U.
  const Op U = h_eig.eigenvectors;
  const Op Ud = physis::quantum::dagger(U);
  Op B_eig = Ud * B * U;
  for (std::size_t j = 0; j < n; ++j) {
    for (std::size_t k = 0; k < n; ++k) {
      B_eig(j, k) *= exp_neg[j] * exp_pos[k];
    }
  }
  return U * B_eig * Ud;
}

inline std::pair<double, double> evaluate_kms_basis_residuals(
    const Op& rho,
    const HermitianEigen& h_eig,
    double beta) {
  const std::size_t n = rho.n;
  const auto basis = kms_test_basis(n);
  const std::size_t m = basis.size();

  // Exact Hilbert-Schmidt operator residual D_b = sigma_{i beta}^H(T_b) * rho - rho * T_b:
  //   sup_{||A||_F = 1} |Tr(rho A sigma_{i beta}^H(T_b)) - Tr(rho T_b A)| = ||D_b||_F.
  // Because `kms_test_basis(n)` generates M_n(C) for every n in [1, 24], ||D_b||_F = 0 for all
  // T_b in the basis iff rho == rho_beta (eliminating band-distance blind spots for 9 <= n <= 24).
  double sum_res = 0.0;
  double max_res = 0.0;
  for (const Op& Tb : basis) {
    const Op sig_b = analytic_continuation_ibeta(h_eig, beta, Tb);
    const double r = raw_frobenius_norm(sig_b * rho - rho * Tb);
    sum_res += r;
    max_res = std::max(max_res, r);
  }
  const double mean_res = (m == 0) ? 0.0 : sum_res / static_cast<double>(m);
  return {mean_res, max_res};
}

inline double relative_entropy_to_gibbs_from_eig(
    const Op& rho,
    const std::vector<double>& rho_evals,
    const Op& H,
    const HermitianEigen& h_eig,
    double beta) {
  const double e0 = h_eig.eigenvalues.front();
  double z_shift = 0.0;
  for (double lam : h_eig.eigenvalues) z_shift += std::exp(-beta * (lam - e0));
  const double s_rho = entropy_from_eigenvalues(rho_evals);
  const double energy_shift = physis::quantum::trace(rho * H).real() - e0;
  const double rel = -s_rho + beta * energy_shift + std::log(z_shift);
  if (rel < 0.0 && rel > -1e-10) return 0.0;
  return rel;
}

inline Op project_psd_unit_trace(const Op& X) {
  const std::size_t n = X.n;
  const Op H = raw_hermitian_part(X);
  const auto eig = hermitian_eigen(H, 1e-6);
  std::vector<double> w(n, 0.0);
  double sum = 0.0;
  for (std::size_t k = 0; k < n; ++k) {
    w[k] = std::max(0.0, eig.eigenvalues[k]);
    sum += w[k];
  }
  if (!(sum > 0.0) || !std::isfinite(sum)) {
    return Complex(1.0 / static_cast<double>(n), 0.0) * Op::identity(n);
  }
  Op rho(n);
  for (std::size_t k = 0; k < n; ++k) {
    const double pk = w[k] / sum;
    if (pk <= 0.0) continue;
    for (std::size_t i = 0; i < n; ++i) {
      const Complex ui = eig.eigenvectors(i, k) * pk;
      for (std::size_t j = 0; j < n; ++j) {
        rho(i, j) += ui * std::conj(eig.eigenvectors(j, k));
      }
    }
  }
  return raw_hermitian_part(rho);
}

inline double lindblad_max_residual(const physis::quantum::Lindbladian& L, const Op& rho) {
  double r = 0.0;
  for (double v : physis::quantum::vectorised(L.apply(rho))) {
    r = std::max(r, std::fabs(v));
  }
  return r;
}

inline calx::linalg::Matrix dense_mat_mul(
    const calx::linalg::Matrix& A,
    const calx::linalg::Matrix& B) {
  const std::size_t m = A.n;
  calx::linalg::Matrix C(m);
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t k = 0; k < m; ++k) {
      const double aik = A(i, k);
      if (aik == 0.0) continue;
      for (std::size_t j = 0; j < m; ++j) {
        C(i, j) += aik * B(k, j);
      }
    }
  }
  return C;
}

// Compute a guaranteed physical PSD unit-trace stationary state in ker(L) cap S(H) via
// damped CPTP superoperator squaring T_0 = 0.5 * (I + exp(dt * L)), T_{k+1} = T_k^2.
// Choosing dt = 1 / ||L||_inf guarantees |lambda * dt| <= 1 < pi for every eigenvalue of L,
// so T_0 has no peripheral eigenvalues other than 1 (on ker(L)), and T_0^{2^k} rho0 converges
// super-exponentially to the exact ergodic time-averaged stationary density state.
inline std::pair<Op, double> cptp_cesaro_stationary(
    const physis::quantum::Lindbladian& L,
    const Op& rho0,
    double tol) {
  const std::size_t m = L.generator.n;
  double l_inf = 0.0;
  for (std::size_t i = 0; i < m; ++i) {
    double row_sum = 0.0;
    for (std::size_t j = 0; j < m; ++j) row_sum += std::fabs(L.generator(i, j));
    l_inf = std::max(l_inf, row_sum);
  }

  Op rho = project_psd_unit_trace(rho0);
  Op best_rho = rho;
  double best_res = lindblad_max_residual(L, rho);
  const double target_res = std::max(1e-13, 1e-3 * tol) * std::max(1.0, l_inf);
  if (l_inf <= 0.0 || best_res <= target_res) {
    return {best_rho, best_res};
  }

  const double dt = 1.0 / l_inf;
  const calx::linalg::Matrix P = physis::quantum::propagator(L, dt);
  calx::linalg::Matrix T(m);
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j < m; ++j) {
      T(i, j) = 0.5 * P(i, j);
    }
    T(i, i) += 0.5;
  }

  for (int k = 0; k < 28; ++k) {
    rho = project_psd_unit_trace(physis::quantum::stepped(T, rho));
    const double res = lindblad_max_residual(L, rho);
    if (res < best_res) {
      best_res = res;
      best_rho = rho;
    }
    if (best_res <= target_res) break;
    if (k >= 10 && res > 10.0 * best_res && best_res < 1e-6 * std::max(1.0, l_inf)) break;
    T = dense_mat_mul(T, T);
  }
  return {best_rho, best_res};
}

inline std::pair<Op, Op> default_kms_test_pair(std::size_t n) {
  if (n == 1) {
    return {Op::identity(1), Op::identity(1)};
  }
  Op A(n);
  Op B(n);
  // Deterministic non-commuting Hermitian pair: diagonal projector + nearest-neighbor hopping.
  A(0, 0) = Complex(1.0, 0.0);
  A(1, 1) = Complex(-1.0, 0.0);
  B(0, 1) = Complex(1.0, 0.0);
  B(1, 0) = Complex(1.0, 0.0);
  for (std::size_t i = 2; i < n; ++i) {
    A(i, i) = Complex((i % 2 == 0) ? 0.5 : -0.5, 0.0);
    B(i - 1, i) = Complex(0.0, 0.5);
    B(i, i - 1) = Complex(0.0, -0.5);
  }
  return {A, B};
}

}  // namespace detail

struct TomitaTakesakiKms {
  double beta = 1.0;
  double modular_time = 1.0;
  double von_neumann_entropy = 0.0;      // S(rho) = -Tr(rho log rho)
  double gibbs_entropy = 0.0;            // S(rho_beta)
  double relative_entropy = 0.0;         // D(rho || rho_beta) = Tr(rho (log rho - log rho_beta))
  double gibbs_distance = 0.0;           // ||rho - rho_beta||_F
  double min_state_eigenvalue = 0.0;     // lambda_min(rho) > 1e-12
  Op gibbs_density;                      // rho_beta = exp(-beta H) / Z
  Op modular_hamiltonian;                // K_omega = -log(rho)
  Op sigma_t_a;                          // sigma_t^omega(A) = rho^{it} A rho^{-it}
  Op sigma_ibeta_b;                      // sigma_{i beta}^H(B) = exp(-beta H) B exp(beta H)
  double kms_residual_ab = 0.0;          // |Tr(rho A sigma_{i beta}^H(B)) - Tr(rho B A)|
  double kms_basis_mean_residual = 0.0;  // mean KMS residual over deterministic Hermitian test basis
  double kms_basis_max_residual = 0.0;   // max KMS residual over deterministic Hermitian test basis
  double modular_invariance_error = 0.0; // |Tr(rho sigma_t^omega(A)) - Tr(rho A)|
  double modular_kms_residual = 0.0;     // |Tr(rho A (rho B rho^{-1})) - Tr(rho B A)|
  bool is_kms_equilibrium = false;
  phainein::rep::LossManifest loss_manifest;
};

inline TomitaTakesakiKms tomita_takesaki_kms(
    const Op& rho,
    const Op& H,
    double beta,
    const Op& A,
    const Op& B,
    double t = 1.0,
    double tol = 1e-9,
    double faithfulness_tol = 1e-12) {
  detail::validate_positive_tolerance(tol, "ploke::opalg::tomita_takesaki_kms");
  detail::validate_positive_tolerance(faithfulness_tol, "ploke::opalg::tomita_takesaki_kms");
  detail::validate_finite(beta, "beta", "ploke::opalg::tomita_takesaki_kms");
  detail::validate_finite(t, "t", "ploke::opalg::tomita_takesaki_kms");
  if (beta <= 0.0) {
    throw std::invalid_argument("ploke::opalg::tomita_takesaki_kms: beta must be strictly positive");
  }
  const auto rho_eig = detail::validate_density_matrix_eigen(rho, tol, "ploke::opalg::tomita_takesaki_kms");
  if (rho_eig.eigenvalues.front() <= faithfulness_tol) {
    throw std::invalid_argument(
        "ploke::opalg::tomita_takesaki_kms: state rho is not faithful (lambda_min <= faithfulness_tol)");
  }
  detail::validate_same_dim(rho, H, "ploke::opalg::tomita_takesaki_kms");
  detail::validate_same_dim(rho, A, "ploke::opalg::tomita_takesaki_kms");
  detail::validate_same_dim(rho, B, "ploke::opalg::tomita_takesaki_kms");
  const auto h_eig = hermitian_eigen(H, tol);

  TomitaTakesakiKms out;
  out.beta = beta;
  out.modular_time = t;
  out.min_state_eigenvalue = rho_eig.eigenvalues.front();
  out.von_neumann_entropy = detail::entropy_from_eigenvalues(rho_eig.eigenvalues);
  out.gibbs_density = gibbs_state(H, beta, tol);
  out.gibbs_entropy = von_neumann_entropy(out.gibbs_density, tol);
  out.gibbs_distance = detail::raw_frobenius_norm(rho - out.gibbs_density);

  const Op log_rho = matrix_function_hermitian(rho, [](double lam) { return std::log(lam); }, tol);
  out.modular_hamiltonian = Complex(-1.0, 0.0) * log_rho;

  // D(rho || rho_beta) = Tr(rho (log rho - log rho_beta)), computed directly from shifted log rho_beta
  // so it remains exact even when beta * spectral_spread is large.
  out.relative_entropy = detail::relative_entropy_to_gibbs_from_eig(rho, rho_eig.eigenvalues, H, h_eig, beta);

  // Modular automorphism sigma_t^omega(A) = rho^{it} A rho^{-it}.
  const Op rho_it = matrix_function_hermitian(
      rho, [t](double lam) { return std::exp(Complex(0.0, t * std::log(lam))); }, tol);
  const Op rho_neg_it = physis::quantum::dagger(rho_it);
  out.sigma_t_a = rho_it * A * rho_neg_it;
  out.modular_invariance_error =
      std::abs(physis::quantum::expectation(rho, out.sigma_t_a) - physis::quantum::expectation(rho, A));

  // Verify Tomita-Takesaki modular KMS identity for rho's own modular operator:
  // Tr(rho A (rho B rho^{-1})) = Tr(rho B A).
  const Op rho_inv = matrix_function_hermitian(rho, [](double lam) { return 1.0 / lam; }, tol);
  const Op sigma_mod_b = rho * B * rho_inv;
  out.modular_kms_residual = std::abs(physis::quantum::trace(rho * A * sigma_mod_b) -
                                      physis::quantum::trace(rho * B * A));

  // Hamiltonian analytic continuation sigma_{i beta}^H(B) = exp(-beta H) B exp(beta H) and KMS residual.
  out.sigma_ibeta_b = detail::analytic_continuation_ibeta(h_eig, beta, B);
  out.kms_residual_ab = std::abs(physis::quantum::trace(rho * A * out.sigma_ibeta_b) -
                                 physis::quantum::trace(rho * B * A));

  const auto [mean_res, max_res] = detail::evaluate_kms_basis_residuals(rho, h_eig, beta);
  out.kms_basis_mean_residual = mean_res;
  out.kms_basis_max_residual = max_res;
  out.is_kms_equilibrium = (out.kms_basis_max_residual <= tol && out.relative_entropy <= tol);

  out.loss_manifest.representation_name = "tomita_takesaki_kms";
  out.loss_manifest.algebraic_target =
      "Tomita-Takesaki modular flow (K_omega, sigma_t^omega) and (beta, H)-KMS equilibrium diagnostics";
  out.loss_manifest.preserved = {
      "exact modular Hamiltonian K_omega = -log(rho) and unitary modular flow sigma_t^omega",
      "exact von Neumann entropy S(rho) and Klein quantum relative entropy D(rho || rho_beta)",
      "exact KMS condition residual |Tr(rho A sigma_{i beta}^H(B)) - Tr(rho B A)|",
  };
  out.loss_manifest.lost = {
      "summary KMS scalars compress the full n x n operator deviation rho - rho_beta into equilibrium residuals",
  };
  out.loss_manifest.reversible = true;  // K_omega = -log(rho) uniquely determines rho = exp(-K_omega)
  return out;
}

inline TomitaTakesakiKms tomita_takesaki_kms(
    const Op& rho,
    const Op& H,
    double beta,
    double t = 1.0,
    double tol = 1e-9,
    double faithfulness_tol = 1e-12) {
  detail::validate_operator(rho, "ploke::opalg::tomita_takesaki_kms");
  const auto [A, B] = detail::default_kms_test_pair(rho.n);
  return tomita_takesaki_kms(rho, H, beta, A, B, t, tol, faithfulness_tol);
}

struct LindbladWStarDiagnostics {
  std::size_t algebra_dim = 0;
  double evolution_time = 0.0;
  double beta = 1.0;
  double spectral_gap = 0.0;
  std::size_t stationary_dimension = 0;
  double stationary_residual = 0.0;
  Op rho_t;
  Op rho_stationary;
  Op rho_gibbs;
  double entropy_t = 0.0;
  double purity_t = 0.0;
  double coherence_ratio_t = 0.0;
  double entropy_stationary = 0.0;
  double purity_stationary = 0.0;
  double coherence_ratio_stationary = 0.0;
  double relative_entropy_to_gibbs = 0.0;
  double gibbs_distance = 0.0;
  double kms_mean_residual_stationary = 0.0;
  double kms_max_residual_stationary = 0.0;
  bool stationary_is_faithful = false;
  bool is_kms_equilibrium = false;
  phainein::rep::LossManifest loss_manifest;
};

inline LindbladWStarDiagnostics lindblad_wstar_diagnostics(
    const Op& H,
    const std::vector<Op>& jumps,
    const Op& rho0,
    double t,
    double beta,
    double tol = 1e-9) {
  detail::validate_positive_tolerance(tol, "ploke::opalg::lindblad_wstar_diagnostics");
  detail::validate_finite(t, "t", "ploke::opalg::lindblad_wstar_diagnostics");
  detail::validate_finite(beta, "beta", "ploke::opalg::lindblad_wstar_diagnostics");
  if (t < 0.0) {
    throw std::invalid_argument("ploke::opalg::lindblad_wstar_diagnostics: evolution time t must be >= 0");
  }
  if (beta <= 0.0) {
    throw std::invalid_argument("ploke::opalg::lindblad_wstar_diagnostics: beta must be strictly positive");
  }
  const auto h_eig = hermitian_eigen(H, tol);
  detail::validate_same_dim(H, rho0, "ploke::opalg::lindblad_wstar_diagnostics");
  (void)detail::validate_density_matrix_eigen(rho0, tol, "ploke::opalg::lindblad_wstar_diagnostics");
  for (const Op& J : jumps) {
    detail::validate_same_dim(H, J, "ploke::opalg::lindblad_wstar_diagnostics");
  }

  const auto L = physis::quantum::lindbladian(H, jumps);
  const auto stat = physis::quantum::stationary(L, tol);
  Op rho_t = detail::raw_hermitian_part(physis::quantum::evolved(L, rho0, t));
  auto eig_t = hermitian_eigen(rho_t, std::max(tol, 1e-7));
  if (eig_t.eigenvalues.front() < 0.0 || std::fabs(physis::quantum::trace(rho_t).real() - 1.0) > 1e-12) {
    rho_t = detail::project_psd_unit_trace(rho_t);
    eig_t = hermitian_eigen(rho_t, std::max(tol, 1e-7));
  }

  Op rho_inf = detail::raw_hermitian_part(stat.state);
  double stat_res = stat.residual;
  auto eig_inf = hermitian_eigen(rho_inf, std::max(tol, 1e-7));
  const double tr_cand = physis::quantum::trace(rho_inf).real();
  const double pur_cand = physis::quantum::purity(rho_inf);
  const bool need_cptp_fallback =
      (stat.dimension != 1) || (eig_inf.eigenvalues.front() < -tol) ||
      (pur_cand > 1.0 + tol) || (std::fabs(tr_cand - 1.0) > tol);
  if (need_cptp_fallback) {
    const auto [rho_cptp, res_cptp] = detail::cptp_cesaro_stationary(L, rho0, tol);
    rho_inf = rho_cptp;
    stat_res = res_cptp;
    eig_inf = hermitian_eigen(rho_inf, std::max(tol, 1e-7));
  } else if (eig_inf.eigenvalues.front() < 0.0 || std::fabs(tr_cand - 1.0) > 1e-12) {
    rho_inf = detail::project_psd_unit_trace(rho_inf);
    stat_res = detail::lindblad_max_residual(L, rho_inf);
    eig_inf = hermitian_eigen(rho_inf, std::max(tol, 1e-7));
  }

  const Op rho_beta = gibbs_state(H, beta, tol);

  LindbladWStarDiagnostics out;
  out.algebra_dim = H.n;
  out.evolution_time = t;
  out.beta = beta;
  out.spectral_gap = std::isfinite(stat.gap) ? std::max(0.0, stat.gap) : 0.0;
  out.stationary_dimension = stat.dimension;
  out.stationary_residual = stat_res;
  out.rho_t = rho_t;
  out.rho_stationary = rho_inf;
  out.rho_gibbs = rho_beta;

  out.entropy_t = detail::entropy_from_eigenvalues(eig_t.eigenvalues);
  out.purity_t = std::clamp(physis::quantum::purity(rho_t), 0.0, 1.0);
  out.coherence_ratio_t = coherence_ratio(rho_t);

  out.entropy_stationary = detail::entropy_from_eigenvalues(eig_inf.eigenvalues);
  out.purity_stationary = std::clamp(physis::quantum::purity(rho_inf), 0.0, 1.0);
  out.coherence_ratio_stationary = coherence_ratio(rho_inf);

  out.relative_entropy_to_gibbs =
      std::max(0.0, detail::relative_entropy_to_gibbs_from_eig(rho_inf, eig_inf.eigenvalues, H, h_eig, beta));
  out.gibbs_distance = detail::raw_frobenius_norm(rho_inf - rho_beta);

  const auto [kms_mean, kms_max] = detail::evaluate_kms_basis_residuals(rho_inf, h_eig, beta);
  out.kms_mean_residual_stationary = kms_mean;
  out.kms_max_residual_stationary = kms_max;
  out.stationary_is_faithful = (eig_inf.eigenvalues.front() > 1e-12);
  out.is_kms_equilibrium =
      (out.stationary_dimension == 1 && out.kms_max_residual_stationary <= std::max(tol, 1e-7) &&
       out.relative_entropy_to_gibbs <= std::max(tol, 1e-7));

  out.loss_manifest.representation_name = "lindblad_wstar_diagnostics";
  out.loss_manifest.algebraic_target =
      "GKSL/Lindblad semigroup diagnostics (spectral gap, stationary state, entropy, purity, coherence, KMS breaking)";
  out.loss_manifest.preserved = {
      "exact GKSL propagator e^{L t} rho0 via physis::quantum::lindblad",
      "exact stationary kernel dimension, relaxation gap, entropy, purity, and coherence ratio",
      "exact (beta, H)-KMS detailed-balance breaking on rho_infinity",
  };
  out.loss_manifest.lost = {
      "individual stochastic quantum-jump unraveling trajectories (compressed to ensemble density matrix rho(t))",
  };
  out.loss_manifest.reversible = false;
  return out;
}

// ============================================================================
// 5. Classical-to-W* Koopman-Perron-Frobenius CPTP Channel Lift
// ============================================================================

inline Op apply_channel(const std::vector<Op>& kraus, const Op& rho) {
  if (kraus.empty()) {
    throw std::invalid_argument("ploke::opalg::apply_channel: Kraus operator list cannot be empty");
  }
  detail::validate_operator(rho, "ploke::opalg::apply_channel");
  Op out(rho.n);
  for (const Op& K : kraus) {
    detail::validate_same_dim(rho, K, "ploke::opalg::apply_channel");
    out = out + K * rho * physis::quantum::dagger(K);
  }
  return out;
}

inline Op apply_dual_channel(const std::vector<Op>& kraus, const Op& A) {
  if (kraus.empty()) {
    throw std::invalid_argument("ploke::opalg::apply_dual_channel: Kraus operator list cannot be empty");
  }
  detail::validate_operator(A, "ploke::opalg::apply_dual_channel");
  Op out(A.n);
  for (const Op& K : kraus) {
    detail::validate_same_dim(A, K, "ploke::opalg::apply_dual_channel");
    out = out + physis::quantum::dagger(K) * A * K;
  }
  return out;
}

// Canonical bounded Hermitian hopping Hamiltonian on C^n normalized so ||H_mix||_{C*} = pi/4 (for n >= 2),
// guaranteeing monotonic, wrap-free coherence generation across gamma in [0, 1].
inline Op default_mixing_hamiltonian(std::size_t n) {
  if (n < 1 || n > kMaxOperatorDim) {
    throw std::invalid_argument("ploke::opalg::default_mixing_hamiltonian: dimension must lie in [1, " +
                                std::to_string(kMaxOperatorDim) + "]");
  }
  Op H(n);
  if (n == 1) return H;
  for (std::size_t i = 0; i + 1 < n; ++i) {
    H(i, i + 1) = Complex(1.0, 0.0);
    H(i + 1, i) = Complex(1.0, 0.0);
  }
  const double nrm = cstar_norm(H);
  if (nrm > 0.0) {
    const double scale = (0.25 * std::numbers::pi) / nrm;
    for (Complex& z : H.a) z *= scale;
  }
  return H;
}

struct MarkovWStarLift {
  std::size_t dim = 0;
  double gamma = 0.0;
  Op mixing_hamiltonian;
  Op mixing_unitary;                        // U(gamma) = exp(-i gamma H_mix)
  std::vector<Op> kraus_operators;          // K'_{ij} = U(gamma) sqrt(P_{ij}) |j><i|
  double cptp_residual = 0.0;               // ||sum K_m^\dagger K_m - I||_F
  double classical_diagonal_error = 0.0;    // max_k ||diag(E(|k><k|)) - P_{k,.}||_2
  double classical_diagonal_fidelity = 0.0; // mean_k sum_j sqrt(E(|k><k|)_{jj} * P_{kj})
  double koopman_dual_error = 0.0;          // max_j ||diag(E^\dagger(|j><j|)) - P_{.,j}||_2
  double coherence_generated = 0.0;         // mean_k coherence_ratio(E(|k><k|))
  double decoherence_rate = 0.0;            // 1 - C_out / C_in on coherent probe state
  double classical_center_breaking = 0.0;   // max_k ||[E(|k><k|), D_center]||_F
  bool preserves_abelian_center = false;
  phainein::rep::LossManifest loss_manifest;

  Op evolve_state(const Op& rho) const { return apply_channel(kraus_operators, rho); }
  Op evolve_observable(const Op& A) const { return apply_dual_channel(kraus_operators, A); }
};

inline MarkovWStarLift lift_markov_to_wstar(
    const calx::linalg::Matrix& P,
    double gamma,
    const Op& H_mix,
    double tol = 1e-10) {
  detail::validate_positive_tolerance(tol, "ploke::opalg::lift_markov_to_wstar");
  detail::validate_finite(gamma, "gamma", "ploke::opalg::lift_markov_to_wstar");
  if (gamma < 0.0 || gamma > 1.0) {
    throw std::invalid_argument("ploke::opalg::lift_markov_to_wstar: gamma must lie in [0, 1]");
  }
  if (P.n < 1 || P.n > kMaxOperatorDim || P.a.size() != P.n * P.n) {
    throw std::invalid_argument("ploke::opalg::lift_markov_to_wstar: transition matrix dimension must lie in [1, " +
                                std::to_string(kMaxOperatorDim) + "]");
  }
  const std::size_t n = P.n;
  detail::validate_operator(H_mix, "ploke::opalg::lift_markov_to_wstar");
  if (H_mix.n != n || !is_hermitian(H_mix, tol)) {
    throw std::invalid_argument("ploke::opalg::lift_markov_to_wstar: H_mix must be Hermitian of matching dimension");
  }

  // Strictly validate row-stochasticity: P_{ij} >= 0, sum_j P_{ij} = 1.
  std::vector<double> p_clean(n * n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    double row_sum = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      const double v = P(i, j);
      if (!std::isfinite(v)) {
        throw std::invalid_argument("ploke::opalg::lift_markov_to_wstar: transition matrix has non-finite entry");
      }
      if (v < -tol) {
        throw std::invalid_argument("ploke::opalg::lift_markov_to_wstar: transition matrix has negative probability");
      }
      const double clamped = std::max(0.0, v);
      p_clean[i * n + j] = clamped;
      row_sum += clamped;
    }
    if (std::fabs(row_sum - 1.0) > tol) {
      throw std::invalid_argument("ploke::opalg::lift_markov_to_wstar: transition matrix rows must sum to 1");
    }
  }

  MarkovWStarLift out;
  out.dim = n;
  out.gamma = gamma;
  out.mixing_hamiltonian = detail::raw_hermitian_part(H_mix);
  out.mixing_unitary = (gamma == 0.0) ? Op::identity(n) : unitary_evolution(out.mixing_hamiltonian, gamma, tol);

  out.kraus_operators.reserve(n * n);
  Op completeness(n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      const double pij = p_clean[i * n + j];
      if (pij <= 0.0) continue;
      Op K_base(n);
      K_base(j, i) = Complex(std::sqrt(pij), 0.0);
      Op K = (gamma == 0.0) ? K_base : (out.mixing_unitary * K_base);
      completeness = completeness + physis::quantum::dagger(K) * K;
      out.kraus_operators.push_back(std::move(K));
    }
  }
  out.cptp_residual = detail::raw_frobenius_norm(completeness - Op::identity(n));

  // Generator of the Abelian classical center D_n.
  Op D_center(n);
  for (std::size_t i = 0; i < n; ++i) {
    D_center(i, i) = Complex(n > 1 ? static_cast<double>(i) / static_cast<double>(n - 1) : 0.0, 0.0);
  }

  double fid_sum = 0.0;
  double coh_sum = 0.0;
  for (std::size_t k = 0; k < n; ++k) {
    const Op basis_rho = physis::quantum::basis_state(n, k);
    const Op evolved = out.evolve_state(basis_rho);
    double err_sq = 0.0;
    double bhatt = 0.0;
    for (std::size_t j = 0; j < n; ++j) {
      const double q_kj = std::max(0.0, evolved(j, j).real());
      const double p_kj = p_clean[k * n + j];
      const double d = q_kj - p_kj;
      err_sq += d * d;
      bhatt += std::sqrt(q_kj * p_kj);
    }
    out.classical_diagonal_error = std::max(out.classical_diagonal_error, std::sqrt(err_sq));
    fid_sum += bhatt;
    coh_sum += coherence_ratio(evolved);
    out.classical_center_breaking = std::max(
        out.classical_center_breaking,
        detail::raw_frobenius_norm(commutator(evolved, D_center)));

    // Koopman dual check on indicator observable |k><k|.
    const Op dual_obs = out.evolve_observable(basis_rho);
    double dual_sq = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double d = dual_obs(i, i).real() - p_clean[i * n + k];
      dual_sq += d * d;
    }
    out.koopman_dual_error = std::max(out.koopman_dual_error, std::sqrt(dual_sq));
  }
  out.classical_diagonal_fidelity = fid_sum / static_cast<double>(n);
  out.coherence_generated = coh_sum / static_cast<double>(n);
  out.preserves_abelian_center = (out.classical_center_breaking <= tol);

  // Decoherence rate measured on a deterministic non-uniform coherent probe state
  // |psi> \propto sum_k (k + 1) |k>. At gamma = 0, off-diagonal coherence vanishes completely
  // in one channel application (decoherence_rate = 1.0); for gamma > 0, unitary mixing
  // regenerates quantum coherence so decoherence_rate < 1.0 whenever populations remain non-uniform.
  if (n >= 2) {
    std::vector<Complex> psi(n);
    for (std::size_t k = 0; k < n; ++k) psi[k] = Complex(static_cast<double>(k + 1), 0.0);
    const Op rho_probe = physis::quantum::pure_state(psi);
    const double c_in = detail::raw_frobenius_norm(rho_probe - detail::diagonal_part(rho_probe));
    const Op rho_after = out.evolve_state(rho_probe);
    const double c_out = detail::raw_frobenius_norm(rho_after - detail::diagonal_part(rho_after));
    out.decoherence_rate = (c_in > 0.0) ? std::clamp(1.0 - c_out / c_in, 0.0, 1.0) : 0.0;
  } else {
    out.decoherence_rate = 0.0;
  }

  out.loss_manifest.representation_name = "lift_markov_to_wstar";
  out.loss_manifest.algebraic_target =
      "CPTP Kraus channel E_gamma on M_" + std::to_string(n) + "(C) lifting row-stochastic Markov kernel P";
  out.loss_manifest.preserved = {
      "exact CPTP trace preservation sum K_m^* K_m = I_n",
      "complete positivity for all coherence deformations gamma in [0, 1]",
  };
  if (gamma == 0.0) {
    out.loss_manifest.preserved.push_back(
        "exact classical Perron-Frobenius pushforward diag(E_0(diag(p))) = p^T P and Koopman pullback E_0^*(diag(f)) = diag(P f)");
    out.loss_manifest.preserved.push_back("Abelian classical center Z(M) = D_n invariance");
    out.loss_manifest.lost = {
        "arbitrary pre-existing quantum off-diagonal phases are completely dephased in one step",
    };
  } else {
    out.loss_manifest.preserved.push_back(
        "coherent unitary post-mixing U(gamma) = exp(-i gamma H_mix) generating non-commutative quantum coherence");
    out.loss_manifest.lost = {
        "exact diagonal classical Markov probabilities are rotated by U(gamma) (fidelity = " +
            std::to_string(out.classical_diagonal_fidelity) + ")",
        "input off-diagonal phase coherences prior to measure-and-prepare Kraus step are erased",
    };
  }
  out.loss_manifest.reversible = false;
  return out;
}

inline MarkovWStarLift lift_markov_to_wstar(
    const calx::linalg::Matrix& P,
    double gamma = 0.0,
    double tol = 1e-10) {
  if (P.n < 1 || P.n > kMaxOperatorDim) {
    throw std::invalid_argument("ploke::opalg::lift_markov_to_wstar: transition matrix dimension must lie in [1, " +
                                std::to_string(kMaxOperatorDim) + "]");
  }
  return lift_markov_to_wstar(P, gamma, default_mixing_hamiltonian(P.n), tol);
}

}  // namespace ploke::opalg
