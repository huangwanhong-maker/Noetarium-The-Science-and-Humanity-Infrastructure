// Directed Relational Cycle Circulation, Discrete Helmholtz-Hodge Decomposition,
// Non-Hermitian Loop Holonomy & Geometric Phase, Schnakenberg Stochastic Cycle
// Affinity, Empirical Trajectory Snowball-Loop Detection, and Early-Intervention
// Minimal Cycle-Cutting Optimization (klimax::cycles, ADR 0197).
//
// Strictly pure header-only C++20: zero external libraries, zero file/network/stdout
// I/O, zero raw new/delete, cross-platform deterministic SplitMix64 + xoshiro256**
// PRNG, complete NaN/Inf/domain input validation.
//
// Five core mathematical operators:
//   1. analyze_cycle_circulation:
//      Exact discrete Helmholtz-Hodge decomposition omega = dPhi + omega_non_grad
//      via component-wise zero-mean Moore-Penrose graph Laplacian solve, exact
//      Johnson (1975) elementary cycle enumeration (|V| <= 12) + spanning-forest
//      fundamental cycle basis (|V| > 12), oriented loop circulation C(gamma),
//      mean edge pumping, and optional 2-cell discrete Stokes curl (d omega)_sigma.
//   2. analyze_nonhermitian_holonomy:
//      Path-ordered monodromy M_gamma = T_{L-1} ... T_1 T_0 for general real or
//      complex d x d edge transfer matrices (exact analytic d=1,2; complex
//      Householder-Hessenberg + Wilkinson-shifted QR for d >= 3), spectral radius
//      rho(M_gamma), Floquet snowball gain Lambda_gamma, monodromy phase
//      arg(lambda_1), gauge-invariant discrete Pancharatnam-Berry loop phase
//      arg prod <psi_k, psi_{k+1}>, exact Petermann non-normality factor kappa_P,
//      and transient power amplification sup_{1<=m<=M} ||M_gamma^m||_2.
//   3. analyze_schnakenberg_affinity:
//      Continuous-time Markov stationary distribution pi, Schnakenberg (1976)
//      fundamental cycle affinities A(gamma), exact chord probability currents
//      J_gamma, per-cycle entropy production rates Sigma_dot_gamma = J_gamma A(gamma)
//      satisfying sum Sigma_dot_gamma = Sigma_dot_tot, and detailed-balance violation.
//   4. detect_trajectory_snowball:
//      Multivariate standardized Signed Levy Area circulation tensor A_ij,
//      dominant rotating plane & oriented winding angle, non-overlapping recurrent
//      closed-loop extraction, loop-conditioned secular damage integral Delta D(gamma)
//      and phase-matched loop amplification ratio rho_hat_gamma, deterministic
//      time-reversal / block-sign-flip surrogate p-values, calibrated SnowballVerdict,
//      and finite_or_null-safe lead time to irreversibility T_crit.
//   5. plan_early_intervention:
//      Exact cycle-gain elasticity d log rho_max / d log |g_e|, multi-cycle
//      participation counts, damping leverage per unit cost ranking, exact min-cost
//      edge-damping / cycle-cutting subset optimization (|E| <= 14) with greedy +
//      reverse-pruning fallback (|E| > 14), and runway feasibility verdict.

#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <queue>
#include <set>
#include <utility>
#include <vector>

namespace klimax::cycles {

// ============================================================================
// Cross-Platform Deterministic PRNG (SplitMix64 + xoshiro256**)
// ============================================================================

struct SplitMix64 {
  std::uint64_t state = 0x9e3779b97f4a7c15ULL;

  explicit constexpr SplitMix64(std::uint64_t seed = 0x9e3779b97f4a7c15ULL) noexcept
      : state(seed) {}

  constexpr std::uint64_t next() noexcept {
    std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }
};

struct Xoshiro256StarStar {
  std::array<std::uint64_t, 4> s{};

  explicit constexpr Xoshiro256StarStar(std::uint64_t seed = 0x243f6a8885a308d3ULL) noexcept {
    SplitMix64 sm(seed);
    for (std::size_t i = 0; i < 4; ++i) s[i] = sm.next();
    if ((s[0] | s[1] | s[2] | s[3]) == 0ULL) s[0] = 0x9e3779b97f4a7c15ULL;
  }

  constexpr std::uint64_t next_u64() noexcept {
    const std::uint64_t result = std::rotl(s[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = std::rotl(s[3], 45);
    return result;
  }

  constexpr double next_uniform() noexcept {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
  }

  constexpr std::size_t next_index(std::size_t bound) noexcept {
    if (bound <= 1) return 0;
    return static_cast<std::size_t>(next_u64() % static_cast<std::uint64_t>(bound));
  }
};

// ============================================================================
// Internal Numerics, Complex Spectral Algebra & Graph Utilities
// ============================================================================

namespace detail {

using cdouble = std::complex<double>;

inline double finite_or(double x, double fallback) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double positive_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

inline double wrap_angle_pi(double theta) noexcept {
  if (!std::isfinite(theta)) return 0.0;
  constexpr double kPi = std::numbers::pi;
  constexpr double kTwoPi = 2.0 * std::numbers::pi;
  double a = std::fmod(theta + kPi, kTwoPi);
  if (a < 0.0) a += kTwoPi;
  a -= kPi;
  if (a <= -kPi + 1e-15) a = kPi;
  return a;
}

// Solve real dense linear system A x = b via Gaussian elimination with partial pivoting.
inline bool solve_real_linear(std::vector<std::vector<double>> A,
                              std::vector<double> b,
                              std::vector<double>& x_out) {
  const std::size_t n = A.size();
  if (n == 0 || b.size() != n) return false;
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n || !std::isfinite(b[i])) return false;
    for (std::size_t j = 0; j < n; ++j) {
      if (!std::isfinite(A[i][j])) return false;
    }
  }
  for (std::size_t c = 0; c < n; ++c) {
    std::size_t piv = c;
    double best = std::fabs(A[c][c]);
    for (std::size_t r = c + 1; r < n; ++r) {
      const double v = std::fabs(A[r][c]);
      if (v > best) {
        best = v;
        piv = r;
      }
    }
    if (best < 1e-15) return false;
    if (piv != c) {
      std::swap(A[c], A[piv]);
      std::swap(b[c], b[piv]);
    }
    const double diag = A[c][c];
    for (std::size_t r = c + 1; r < n; ++r) {
      const double factor = A[r][c] / diag;
      if (factor == 0.0) continue;
      A[r][c] = 0.0;
      for (std::size_t j = c + 1; j < n; ++j) {
        A[r][j] -= factor * A[c][j];
      }
      b[r] -= factor * b[c];
    }
  }
  x_out.assign(n, 0.0);
  for (std::size_t i = n; i-- > 0;) {
    double sum = b[i];
    for (std::size_t j = i + 1; j < n; ++j) {
      sum -= A[i][j] * x_out[j];
    }
    x_out[i] = sum / A[i][i];
    if (!std::isfinite(x_out[i])) return false;
  }
  return true;
}

// Symmetric Jacobi eigensolver for real symmetric matrices (returns eigenvalues sorted ascending).
inline std::vector<double> symmetric_eigenvalues(std::vector<std::vector<double>> A,
                                                 int max_sweeps = 120) {
  const std::size_t n = A.size();
  if (n == 0) return {};
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double avg = 0.5 * (A[i][j] + A[j][i]);
      A[i][j] = avg;
      A[j][i] = avg;
    }
  }
  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double off = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) off += A[i][j] * A[i][j];
    }
    if (off <= 1e-28) break;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = A[p][q];
        if (std::fabs(apq) <= 1e-16) continue;
        const double tau = (A[q][q] - A[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0) ? (1.0 / (tau + std::hypot(1.0, tau)))
                                      : (-1.0 / (-tau + std::hypot(1.0, tau)));
        const double c = 1.0 / std::hypot(1.0, t);
        const double s = t * c;
        const double app = A[p][p];
        const double aqq = A[q][q];
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = A[q][p] = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
          if (k == p || k == q) continue;
          const double akp = A[k][p];
          const double akq = A[k][q];
          A[k][p] = A[p][k] = c * akp - s * akq;
          A[k][q] = A[q][k] = s * akp + c * akq;
        }
      }
    }
  }
  std::vector<double> eig(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) eig[i] = A[i][i];
  std::sort(eig.begin(), eig.end());
  return eig;
}

// Flat row-major complex square matrix of dimension d.
struct ComplexMatrix {
  std::size_t d = 0;
  std::vector<cdouble> data;

  ComplexMatrix() = default;
  explicit ComplexMatrix(std::size_t dim, cdouble init = cdouble{0.0, 0.0})
      : d(dim), data(dim * dim, init) {}

  static ComplexMatrix identity(std::size_t dim) {
    ComplexMatrix m(dim);
    for (std::size_t i = 0; i < dim; ++i) m(i, i) = cdouble{1.0, 0.0};
    return m;
  }

  cdouble& operator()(std::size_t r, std::size_t c) noexcept { return data[r * d + c]; }
  const cdouble& operator()(std::size_t r, std::size_t c) const noexcept { return data[r * d + c]; }

  ComplexMatrix dagger() const {
    ComplexMatrix out(d);
    for (std::size_t i = 0; i < d; ++i) {
      for (std::size_t j = 0; j < d; ++j) {
        out(i, j) = std::conj((*this)(j, i));
      }
    }
    return out;
  }

  double frobenius_norm() const noexcept {
    double s = 0.0;
    for (const auto& z : data) s += std::norm(z);
    return std::sqrt(std::max(0.0, s));
  }
};

inline ComplexMatrix cmul(const ComplexMatrix& A, const ComplexMatrix& B) {
  const std::size_t d = A.d;
  ComplexMatrix C(d);
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t k = 0; k < d; ++k) {
      const cdouble aik = A(i, k);
      if (aik == cdouble{0.0, 0.0}) continue;
      for (std::size_t j = 0; j < d; ++j) {
        C(i, j) += aik * B(k, j);
      }
    }
  }
  return C;
}

inline std::vector<cdouble> cmatvec(const ComplexMatrix& A, const std::vector<cdouble>& v) {
  const std::size_t d = A.d;
  std::vector<cdouble> out(d, cdouble{0.0, 0.0});
  for (std::size_t i = 0; i < d; ++i) {
    cdouble acc{0.0, 0.0};
    for (std::size_t j = 0; j < d; ++j) acc += A(i, j) * v[j];
    out[i] = acc;
  }
  return out;
}

inline cdouble cinner(const std::vector<cdouble>& u, const std::vector<cdouble>& v) noexcept {
  cdouble acc{0.0, 0.0};
  const std::size_t n = std::min(u.size(), v.size());
  for (std::size_t i = 0; i < n; ++i) acc += std::conj(u[i]) * v[i];
  return acc;
}

inline double cvec_norm(const std::vector<cdouble>& v) noexcept {
  double s = 0.0;
  for (const auto& z : v) s += std::norm(z);
  return std::sqrt(std::max(0.0, s));
}

inline bool cvec_normalize(std::vector<cdouble>& v) noexcept {
  const double n = cvec_norm(v);
  if (!std::isfinite(n) || n <= 1e-300) return false;
  for (auto& z : v) z /= n;
  return true;
}

// Exact spectral 2-norm ||M||_2 = sqrt(lambda_max(M^dagger M)) via 2d x 2d real symmetric lift.
inline double complex_spectral_norm(const ComplexMatrix& M) {
  const std::size_t d = M.d;
  if (d == 0) return 0.0;
  if (d == 1) return std::abs(M(0, 0));

  const double scale = M.frobenius_norm();
  if (!std::isfinite(scale) || scale <= 0.0) return 0.0;

  // Scale down to prevent overflow in M^dagger M.
  ComplexMatrix Ms(d);
  for (std::size_t i = 0; i < d * d; ++i) Ms.data[i] = M.data[i] / scale;

  const ComplexMatrix H = cmul(Ms.dagger(), Ms);
  std::vector<std::vector<double>> S(2 * d, std::vector<double>(2 * d, 0.0));
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) {
      const double hr = H(i, j).real();
      const double hi = H(i, j).imag();
      S[i][j] = hr;
      S[d + i][d + j] = hr;
      S[i][d + j] = -hi;
      S[d + i][j] = hi;
    }
  }
  const auto eigs = symmetric_eigenvalues(S, 140);
  const double lmax = eigs.empty() ? 0.0 : std::max(0.0, eigs.back());
  return scale * std::sqrt(lmax);
}

// Exact eigenvalues of a 2x2 complex matrix.
inline std::pair<cdouble, cdouble> eigenvalues_2x2(cdouble a, cdouble b, cdouble c, cdouble d) {
  const cdouble tr = a + d;
  const cdouble diff = a - d;
  const cdouble disc = std::sqrt(diff * diff + 4.0 * b * c);
  return {0.5 * (tr + disc), 0.5 * (tr - disc)};
}

// Deterministic ordering for eigenvalues: descending modulus, then descending real, then imag.
inline bool eig_comes_before(const cdouble& a, const cdouble& b) noexcept {
  const double ma = std::abs(a);
  const double mb = std::abs(b);
  if (std::fabs(ma - mb) > 1e-12 * std::max(1.0, std::max(ma, mb))) return ma > mb;
  if (std::fabs(a.real() - b.real()) > 1e-12) return a.real() > b.real();
  return a.imag() > b.imag();
}

// Complex eigenvalues via exact formula (d <= 2) or Householder-Hessenberg + Wilkinson QR (d >= 3).
inline std::vector<cdouble> complex_eigenvalues(const ComplexMatrix& M_in) {
  const std::size_t n = M_in.d;
  if (n == 0) return {};
  if (n == 1) return {M_in(0, 0)};
  if (n == 2) {
    auto [l1, l2] = eigenvalues_2x2(M_in(0, 0), M_in(0, 1), M_in(1, 0), M_in(1, 1));
    std::vector<cdouble> out{l1, l2};
    std::sort(out.begin(), out.end(), eig_comes_before);
    return out;
  }

  const double scale = M_in.frobenius_norm();
  if (!std::isfinite(scale) || scale <= 1e-300) {
    return std::vector<cdouble>(n, cdouble{0.0, 0.0});
  }

  ComplexMatrix H(n);
  for (std::size_t i = 0; i < n * n; ++i) H.data[i] = M_in.data[i] / scale;

  // 1. Reduce H to upper Hessenberg form via unitary complex Householder reflections.
  for (std::size_t k = 0; k + 2 < n; ++k) {
    const std::size_t m = n - k - 1;
    std::vector<cdouble> v(m);
    double norm2 = 0.0;
    for (std::size_t i = 0; i < m; ++i) {
      v[i] = H(k + 1 + i, k);
      norm2 += std::norm(v[i]);
    }
    const double norm_x = std::sqrt(norm2);
    if (norm_x <= 1e-16) continue;

    const double abs_v0 = std::abs(v[0]);
    const cdouble phase = (abs_v0 > 1e-300) ? (v[0] / abs_v0) : cdouble{1.0, 0.0};
    v[0] += phase * norm_x;

    double v_norm2 = 0.0;
    for (const auto& z : v) v_norm2 += std::norm(z);
    if (v_norm2 <= 1e-300) continue;
    const double beta = 2.0 / v_norm2;

    // Left multiply: H[k+1:n, k:n] -= beta * v * (v^dagger * H[k+1:n, k:n])
    for (std::size_t j = k; j < n; ++j) {
      cdouble dot{0.0, 0.0};
      for (std::size_t i = 0; i < m; ++i) dot += std::conj(v[i]) * H(k + 1 + i, j);
      dot *= beta;
      for (std::size_t i = 0; i < m; ++i) H(k + 1 + i, j) -= v[i] * dot;
    }
    // Right multiply: H[0:n, k+1:n] -= beta * (H[0:n, k+1:n] * v) * v^dagger
    for (std::size_t i = 0; i < n; ++i) {
      cdouble dot{0.0, 0.0};
      for (std::size_t j = 0; j < m; ++j) dot += H(i, k + 1 + j) * v[j];
      dot *= beta;
      for (std::size_t j = 0; j < m; ++j) H(i, k + 1 + j) -= dot * std::conj(v[j]);
    }
    for (std::size_t i = k + 2; i < n; ++i) H(i, k) = cdouble{0.0, 0.0};
  }

  // 2. Shifted complex QR iteration with deflation on upper Hessenberg H.
  std::vector<cdouble> eigs;
  eigs.reserve(n);
  std::size_t hi = n;  // active block is [0, hi)
  const int max_total_iters = static_cast<int>(120 * n);
  int stagnant = 0;

  std::vector<cdouble> cs(n, cdouble{1.0, 0.0});
  std::vector<cdouble> sn(n, cdouble{0.0, 0.0});

  for (int iter = 0; iter < max_total_iters && hi > 0; ++iter) {
    if (hi == 1) {
      eigs.push_back(H(0, 0));
      break;
    }
    if (hi == 2) {
      auto [l1, l2] = eigenvalues_2x2(H(0, 0), H(0, 1), H(1, 0), H(1, 1));
      eigs.push_back(l1);
      eigs.push_back(l2);
      break;
    }

    // Check deflation along subdiagonal.
    std::size_t lo = 0;
    for (std::size_t i = hi - 1; i > 0; --i) {
      const double diag_scale = std::abs(H(i - 1, i - 1)) + std::abs(H(i, i));
      const double tol = 1e-14 * std::max(diag_scale, 1e-12);
      if (std::abs(H(i, i - 1)) <= tol) {
        H(i, i - 1) = cdouble{0.0, 0.0};
        lo = i;
        break;
      }
    }

    if (lo == hi - 1) {
      eigs.push_back(H(hi - 1, hi - 1));
      --hi;
      stagnant = 0;
      continue;
    }
    if (lo == hi - 2) {
      auto [l1, l2] = eigenvalues_2x2(H(hi - 2, hi - 2), H(hi - 2, hi - 1),
                                      H(hi - 1, hi - 2), H(hi - 1, hi - 1));
      eigs.push_back(l1);
      eigs.push_back(l2);
      hi -= 2;
      stagnant = 0;
      continue;
    }

    ++stagnant;
    // Choose Wilkinson shift from trailing 2x2 block, or ad-hoc complex shift if stagnant.
    cdouble mu{0.0, 0.0};
    if (stagnant % 10 == 0) {
      const double s = std::abs(H(hi - 1, hi - 2)) +
                       ((hi >= 3) ? std::abs(H(hi - 2, hi - 3)) : 0.0);
      mu = H(hi - 1, hi - 1) + cdouble{0.75, 0.4375} * std::max(s, 0.25);
    } else {
      auto [l1, l2] = eigenvalues_2x2(H(hi - 2, hi - 2), H(hi - 2, hi - 1),
                                      H(hi - 1, hi - 2), H(hi - 1, hi - 1));
      mu = (std::abs(l1 - H(hi - 1, hi - 1)) < std::abs(l2 - H(hi - 1, hi - 1))) ? l1 : l2;
    }

    for (std::size_t i = lo; i < hi; ++i) H(i, i) -= mu;

    // QR factorization of H[lo:hi, lo:hi] using complex Givens rotations.
    for (std::size_t i = lo; i + 1 < hi; ++i) {
      const cdouble a = H(i, i);
      const cdouble b = H(i + 1, i);
      const double r = std::hypot(std::abs(a), std::abs(b));
      if (r <= 1e-300) {
        cs[i] = cdouble{1.0, 0.0};
        sn[i] = cdouble{0.0, 0.0};
        continue;
      }
      const cdouble c = std::conj(a) / r;
      const cdouble s = std::conj(b) / r;
      cs[i] = c;
      sn[i] = s;
      // Apply unitary G = [[c, s], [-conj(s), conj(c)]] on rows (i, i+1) from column i to hi-1.
      for (std::size_t j = i; j < hi; ++j) {
        const cdouble x = H(i, j);
        const cdouble y = H(i + 1, j);
        H(i, j) = c * x + s * y;
        H(i + 1, j) = -std::conj(s) * x + std::conj(c) * y;
      }
      H(i + 1, i) = cdouble{0.0, 0.0};
    }

    // Multiply R * Q = R * G_lo^dagger * ... * G_{hi-2}^dagger.
    for (std::size_t i = lo; i + 1 < hi; ++i) {
      const cdouble c = cs[i];
      const cdouble s = sn[i];
      const std::size_t row_limit = std::min(hi, i + 3);
      for (std::size_t r = lo; r < row_limit; ++r) {
        const cdouble x = H(r, i);
        const cdouble y = H(r, i + 1);
        H(r, i) = x * std::conj(c) + y * std::conj(s);
        H(r, i + 1) = -x * s + y * c;
      }
    }

    for (std::size_t i = lo; i < hi; ++i) H(i, i) += mu;
  }

  while (eigs.size() < n) {
    eigs.push_back(H(eigs.size(), eigs.size()));
  }
  for (auto& z : eigs) z *= scale;
  std::sort(eigs.begin(), eigs.end(), eig_comes_before);
  return eigs;
}

// Compute a normalized right eigenvector of A for eigenvalue lambda.
inline std::vector<cdouble> complex_right_eigenvector(const ComplexMatrix& A, cdouble lambda) {
  const std::size_t d = A.d;
  if (d == 0) return {};
  if (d == 1) return {cdouble{1.0, 0.0}};

  if (d == 2) {
    const cdouble a = A(0, 0) - lambda;
    const cdouble b = A(0, 1);
    const cdouble c = A(1, 0);
    const cdouble e = A(1, 1) - lambda;
    const double n0 = std::norm(a) + std::norm(b);
    const double n1 = std::norm(c) + std::norm(e);
    std::vector<cdouble> v(2, cdouble{0.0, 0.0});
    if (std::max(n0, n1) <= 1e-28) {
      v[0] = cdouble{1.0, 0.0};
      return v;
    }
    if (n0 >= n1) {
      v[0] = -b;
      v[1] = a;
    } else {
      v[0] = -e;
      v[1] = c;
    }
    if (!cvec_normalize(v)) v = {cdouble{1.0, 0.0}, cdouble{0.0, 0.0}};
    return v;
  }

  // General d >= 3: compute nullspace vector of B = A - lambda*I via complete-pivoting
  // Gaussian elimination, then refine with 1-2 shifted inverse-iteration passes if needed.
  ComplexMatrix B = A;
  for (std::size_t i = 0; i < d; ++i) B(i, i) -= lambda;

  std::vector<std::size_t> col_perm(d);
  std::iota(col_perm.begin(), col_perm.end(), 0);

  std::size_t rank = 0;
  const double scale = std::max(1.0, A.frobenius_norm());
  for (std::size_t k = 0; k < d; ++k) {
    std::size_t best_r = k, best_c = k;
    double best_val = 0.0;
    for (std::size_t r = k; r < d; ++r) {
      for (std::size_t c = k; c < d; ++c) {
        const double val = std::abs(B(r, c));
        if (val > best_val) {
          best_val = val;
          best_r = r;
          best_c = c;
        }
      }
    }
    if (best_val <= 1e-12 * scale) break;
    if (best_r != k) {
      for (std::size_t c = 0; c < d; ++c) std::swap(B(k, c), B(best_r, c));
    }
    if (best_c != k) {
      for (std::size_t r = 0; r < d; ++r) std::swap(B(r, k), B(r, best_c));
      std::swap(col_perm[k], col_perm[best_c]);
    }
    const cdouble piv = B(k, k);
    for (std::size_t r = k + 1; r < d; ++r) {
      const cdouble fac = B(r, k) / piv;
      B(r, k) = cdouble{0.0, 0.0};
      for (std::size_t c = k + 1; c < d; ++c) {
        B(r, c) -= fac * B(k, c);
      }
    }
    ++rank;
  }

  // Back-substitute setting the last column (least pivot / free variable) to 1.
  const std::size_t free_col = (rank < d) ? rank : (d - 1);
  std::vector<cdouble> y(d, cdouble{0.0, 0.0});
  y[free_col] = cdouble{1.0, 0.0};
  for (std::size_t i = free_col; i-- > 0;) {
    cdouble sum{0.0, 0.0};
    for (std::size_t j = i + 1; j <= free_col; ++j) sum += B(i, j) * y[j];
    const cdouble diag = B(i, i);
    y[i] = (std::abs(diag) > 1e-30) ? (-sum / diag) : cdouble{0.0, 0.0};
  }

  std::vector<cdouble> v(d, cdouble{0.0, 0.0});
  for (std::size_t j = 0; j < d; ++j) v[col_perm[j]] = y[j];
  if (!cvec_normalize(v)) {
    v.assign(d, cdouble{0.0, 0.0});
    v[0] = cdouble{1.0, 0.0};
  }
  return v;
}

// Connected components of an undirected graph with adjacency lists.
inline int compute_connected_components(int n,
                                        const std::vector<std::pair<int, int>>& edges,
                                        std::vector<int>& comp_id,
                                        std::vector<std::vector<int>>& components) {
  std::vector<std::vector<int>> uadj(static_cast<std::size_t>(n));
  for (const auto& [u, v] : edges) {
    if (u >= 0 && u < n && v >= 0 && v < n && u != v) {
      uadj[static_cast<std::size_t>(u)].push_back(v);
      uadj[static_cast<std::size_t>(v)].push_back(u);
    }
  }
  comp_id.assign(static_cast<std::size_t>(n), -1);
  components.clear();
  int cid = 0;
  for (int start = 0; start < n; ++start) {
    if (comp_id[static_cast<std::size_t>(start)] != -1) continue;
    std::vector<int> comp;
    std::queue<int> q;
    q.push(start);
    comp_id[static_cast<std::size_t>(start)] = cid;
    while (!q.empty()) {
      const int u = q.front();
      q.pop();
      comp.push_back(u);
      for (int w : uadj[static_cast<std::size_t>(u)]) {
        if (comp_id[static_cast<std::size_t>(w)] == -1) {
          comp_id[static_cast<std::size_t>(w)] = cid;
          q.push(w);
        }
      }
    }
    components.push_back(std::move(comp));
    ++cid;
  }
  return cid;
}

struct RawCycle {
  std::vector<int> vertices;
  std::vector<int> edge_indices;
  std::vector<int> edge_signs;
  bool is_directed = true;
};

// Exact Johnson (1975) elementary directed cycle enumeration on a directed multigraph.
inline bool enumerate_johnson_cycles(int n,
                                     const std::vector<std::pair<int, int>>& edges,
                                     int max_cycle_length,
                                     int max_cycles,
                                     std::vector<RawCycle>& out_cycles) {
  out_cycles.clear();
  bool truncated = false;
  const int len_cap = (max_cycle_length > 0) ? max_cycle_length : n;
  const int cap = std::max(1, max_cycles);

  // Adjacency: adj[u] = vector of (to_vertex, edge_index).
  std::vector<std::vector<std::pair<int, int>>> adj(static_cast<std::size_t>(n));
  for (std::size_t e = 0; e < edges.size(); ++e) {
    const int u = edges[e].first;
    const int v = edges[e].second;
    if (u < 0 || u >= n || v < 0 || v >= n) continue;
    if (u == v) {
      if (len_cap >= 1) {
        if (static_cast<int>(out_cycles.size()) < cap) {
          RawCycle rc;
          rc.vertices = {u};
          rc.edge_indices = {static_cast<int>(e)};
          rc.edge_signs = {1};
          rc.is_directed = true;
          out_cycles.push_back(std::move(rc));
        } else {
          truncated = true;
        }
      }
      continue;
    }
    adj[static_cast<std::size_t>(u)].push_back({v, static_cast<int>(e)});
  }

  for (auto& lst : adj) {
    std::sort(lst.begin(), lst.end());
  }

  std::vector<bool> blocked(static_cast<std::size_t>(n), false);
  std::vector<std::set<int>> B(static_cast<std::size_t>(n));
  std::vector<int> path_v;
  std::vector<int> path_e;

  auto unblock = [&](auto&& self, int u) -> void {
    blocked[static_cast<std::size_t>(u)] = false;
    while (!B[static_cast<std::size_t>(u)].empty()) {
      const int w = *B[static_cast<std::size_t>(u)].begin();
      B[static_cast<std::size_t>(u)].erase(B[static_cast<std::size_t>(u)].begin());
      if (blocked[static_cast<std::size_t>(w)]) {
        self(self, w);
      }
    }
  };

  auto circuit = [&](auto&& self, int v, int start) -> bool {
    if (truncated) return false;
    bool found_cycle = false;
    path_v.push_back(v);
    blocked[static_cast<std::size_t>(v)] = true;

    for (const auto& [w, e_idx] : adj[static_cast<std::size_t>(v)]) {
      if (w < start) continue;
      if (w == start) {
        if (static_cast<int>(path_v.size()) <= len_cap) {
          if (static_cast<int>(out_cycles.size()) < cap) {
            RawCycle rc;
            rc.vertices = path_v;
            rc.edge_indices = path_e;
            rc.edge_indices.push_back(e_idx);
            rc.edge_signs.assign(rc.edge_indices.size(), 1);
            rc.is_directed = true;
            out_cycles.push_back(std::move(rc));
          } else {
            truncated = true;
          }
          found_cycle = true;
        }
      } else if (!blocked[static_cast<std::size_t>(w)] &&
                 static_cast<int>(path_v.size()) < len_cap) {
        path_e.push_back(e_idx);
        if (self(self, w, start)) found_cycle = true;
        path_e.pop_back();
      }
      if (truncated) break;
    }

    if (found_cycle) {
      unblock(unblock, v);
    } else {
      for (const auto& [w, e_idx] : adj[static_cast<std::size_t>(v)]) {
        (void)e_idx;
        if (w >= start) B[static_cast<std::size_t>(w)].insert(v);
      }
    }
    path_v.pop_back();
    return found_cycle;
  };

  for (int s = 0; s < n && !truncated; ++s) {
    std::fill(blocked.begin(), blocked.end(), false);
    for (int i = s; i < n; ++i) B[static_cast<std::size_t>(i)].clear();
    path_v.clear();
    path_e.clear();
    circuit(circuit, s, s);
  }
  return truncated;
}

// Spanning-forest fundamental cycle basis (exact dimension beta_1 = |E| - |V| + c).
// Each fundamental cycle starts with a non-tree chord edge u -> v (sign +1), followed by
// the unique tree path from v back to u (with signs +1/-1 matching directed edge orientation).
inline bool enumerate_fundamental_cycle_basis(int n,
                                              const std::vector<std::pair<int, int>>& edges,
                                              int max_cycles,
                                              std::vector<RawCycle>& out_cycles) {
  out_cycles.clear();
  bool truncated = false;
  const int cap = std::max(1, max_cycles);

  // Undirected adjacency with edge index & orientation sign from u -> v.
  struct IncEdge {
    int to;
    int edge_idx;
    int sign;  // +1 if edge is u->to, -1 if edge is to->u
  };
  std::vector<std::vector<IncEdge>> uadj(static_cast<std::size_t>(n));
  for (std::size_t e = 0; e < edges.size(); ++e) {
    const int u = edges[e].first;
    const int v = edges[e].second;
    if (u < 0 || u >= n || v < 0 || v >= n) continue;
    if (u == v) continue;
    uadj[static_cast<std::size_t>(u)].push_back({v, static_cast<int>(e), +1});
    uadj[static_cast<std::size_t>(v)].push_back({u, static_cast<int>(e), -1});
  }

  std::vector<bool> visited(static_cast<std::size_t>(n), false);
  std::vector<bool> in_tree(edges.size(), false);
  std::vector<int> parent_v(static_cast<std::size_t>(n), -1);
  std::vector<int> parent_edge(static_cast<std::size_t>(n), -1);
  // parent_sign_up[x]: sign of traversing from x -> parent_v[x] along parent_edge[x].
  std::vector<int> parent_sign_up(static_cast<std::size_t>(n), 1);
  std::vector<int> depth(static_cast<std::size_t>(n), 0);

  for (int root = 0; root < n; ++root) {
    if (visited[static_cast<std::size_t>(root)]) continue;
    std::queue<int> q;
    q.push(root);
    visited[static_cast<std::size_t>(root)] = true;
    while (!q.empty()) {
      const int u = q.front();
      q.pop();
      for (const auto& inc : uadj[static_cast<std::size_t>(u)]) {
        if (!visited[static_cast<std::size_t>(inc.to)]) {
          visited[static_cast<std::size_t>(inc.to)] = true;
          in_tree[static_cast<std::size_t>(inc.edge_idx)] = true;
          parent_v[static_cast<std::size_t>(inc.to)] = u;
          parent_edge[static_cast<std::size_t>(inc.to)] = inc.edge_idx;
          parent_sign_up[static_cast<std::size_t>(inc.to)] = -inc.sign;
          depth[static_cast<std::size_t>(inc.to)] = depth[static_cast<std::size_t>(u)] + 1;
          q.push(inc.to);
        }
      }
    }
  }

  for (std::size_t e = 0; e < edges.size(); ++e) {
    if (in_tree[e]) continue;
    if (static_cast<int>(out_cycles.size()) >= cap) {
      truncated = true;
      break;
    }
    const int u = edges[e].first;
    const int v = edges[e].second;
    if (u < 0 || u >= n || v < 0 || v >= n) continue;

    RawCycle rc;
    if (u == v) {
      rc.vertices = {u};
      rc.edge_indices = {static_cast<int>(e)};
      rc.edge_signs = {1};
      rc.is_directed = true;
      out_cycles.push_back(std::move(rc));
      continue;
    }

    // Climb tree from v and u to LCA.
    std::vector<int> up_v_verts, up_v_edges, up_v_signs;
    std::vector<int> up_u_verts, up_u_edges, up_u_signs;
    int a = v, b = u;
    while (depth[static_cast<std::size_t>(a)] > depth[static_cast<std::size_t>(b)]) {
      up_v_verts.push_back(a);
      up_v_edges.push_back(parent_edge[static_cast<std::size_t>(a)]);
      up_v_signs.push_back(parent_sign_up[static_cast<std::size_t>(a)]);
      a = parent_v[static_cast<std::size_t>(a)];
    }
    while (depth[static_cast<std::size_t>(b)] > depth[static_cast<std::size_t>(a)]) {
      up_u_verts.push_back(b);
      up_u_edges.push_back(parent_edge[static_cast<std::size_t>(b)]);
      up_u_signs.push_back(parent_sign_up[static_cast<std::size_t>(b)]);
      b = parent_v[static_cast<std::size_t>(b)];
    }
    while (a != b) {
      up_v_verts.push_back(a);
      up_v_edges.push_back(parent_edge[static_cast<std::size_t>(a)]);
      up_v_signs.push_back(parent_sign_up[static_cast<std::size_t>(a)]);
      a = parent_v[static_cast<std::size_t>(a)];

      up_u_verts.push_back(b);
      up_u_edges.push_back(parent_edge[static_cast<std::size_t>(b)]);
      up_u_signs.push_back(parent_sign_up[static_cast<std::size_t>(b)]);
      b = parent_v[static_cast<std::size_t>(b)];
    }
    const int lca = a;

    // Cycle: u -(chord e, +1)-> v -> ... -> lca -> ... -> u.
    rc.vertices.push_back(u);
    rc.edge_indices.push_back(static_cast<int>(e));
    rc.edge_signs.push_back(+1);

    for (std::size_t i = 0; i < up_v_verts.size(); ++i) {
      rc.vertices.push_back(up_v_verts[i]);
      rc.edge_indices.push_back(up_v_edges[i]);
      rc.edge_signs.push_back(up_v_signs[i]);
    }
    if (!up_u_verts.empty()) {
      rc.vertices.push_back(lca);
      for (std::size_t i = up_u_edges.size(); i-- > 0;) {
        // Traversing down from parent toward child flips the up-sign.
        rc.edge_indices.push_back(up_u_edges[i]);
        rc.edge_signs.push_back(-up_u_signs[i]);
        if (i > 0) rc.vertices.push_back(up_u_verts[i - 1]);
      }
    }

    rc.is_directed = true;
    for (int sgn : rc.edge_signs) {
      if (sgn < 0) {
        rc.is_directed = false;
        break;
      }
    }
    out_cycles.push_back(std::move(rc));
  }
  return truncated;
}

}  // namespace detail

// ============================================================================
// 1. Directed Relational Cycle Enumeration & Non-Conservative Loop Circulation
// ============================================================================

struct DirectedEdge {
  int from = 0;
  int to = 0;
  double weight = 0.0;  // 1-form edge damage/cost weight omega_e
};

struct TwoCell {
  std::vector<int> vertices;  // ordered oriented boundary vertices v_0 -> v_1 -> ... -> v_{k-1} -> v_0
};

struct CycleCirculationConfig {
  int n_vertices = 0;
  std::vector<DirectedEdge> edges;
  std::vector<TwoCell> two_cells;          // optional 2-cells for discrete Stokes curl
  double snowball_threshold = 1e-9;        // tau_circ: cycle is snowball iff C(gamma) > tau_circ
  int max_cycle_length = 0;                // 0 => no length cap
  int max_cycles = 512;
  int exact_johnson_vertex_limit = 12;     // |V| <= 12 uses exact Johnson; |V| > 12 uses fundamental basis
};

struct CycleCirculationRecord {
  std::vector<int> vertices;
  std::vector<int> edge_indices;
  std::vector<int> edge_signs;             // +1 along edge, -1 reverse
  int length = 0;
  double circulation = 0.0;                // C(gamma) = oint_gamma omega
  double mean_edge_pumping = 0.0;          // C(gamma) / |gamma|
  bool is_directed_cycle = true;
  bool is_snowball_cycle = false;
};

struct TwoCellCurlRecord {
  std::vector<int> vertices;
  double stokes_curl = 0.0;                // (d omega)_sigma
  bool boundary_complete = true;
};

struct CycleCirculationReport {
  bool ok = true;
  bool used_exact_johnson = true;
  bool truncated = false;
  int n_vertices = 0;
  int n_edges = 0;
  int n_components = 0;
  int first_betti_number = 0;

  // Exact discrete Helmholtz-Hodge decomposition omega = dPhi + omega_non_grad:
  std::vector<double> scalar_potential;
  std::vector<double> gradient_component;
  std::vector<double> non_gradient_component;
  double total_omega_norm = 0.0;
  double gradient_norm = 0.0;
  double non_gradient_norm = 0.0;
  double non_conservative_fraction = 0.0;  // ||omega_non_grad|| / ||omega||
  double orthogonality_residual = 0.0;     // |<dPhi, omega_non_grad>|

  std::vector<CycleCirculationRecord> cycles;
  std::vector<TwoCellCurlRecord> two_cell_curls;
  int n_snowball_cycles = 0;
  double max_circulation = 0.0;
  double max_abs_curl = 0.0;
  int dominant_cycle_index = -1;
};

inline CycleCirculationReport analyze_cycle_circulation(const CycleCirculationConfig& cfg) {
  CycleCirculationReport rep;
  if (cfg.n_vertices <= 0 || !std::isfinite(cfg.snowball_threshold)) {
    rep.ok = false;
    return rep;
  }

  const int n = cfg.n_vertices;
  const std::size_t m = cfg.edges.size();
  std::vector<std::pair<int, int>> edge_pairs;
  edge_pairs.reserve(m);
  for (const auto& e : cfg.edges) {
    if (e.from < 0 || e.from >= n || e.to < 0 || e.to >= n || !std::isfinite(e.weight)) {
      rep.ok = false;
      return rep;
    }
    edge_pairs.push_back({e.from, e.to});
  }

  rep.n_vertices = n;
  rep.n_edges = static_cast<int>(m);

  // Connected components for exact zero-mean gauge fixing on every component.
  std::vector<int> comp_id;
  std::vector<std::vector<int>> components;
  rep.n_components = detail::compute_connected_components(n, edge_pairs, comp_id, components);
  rep.first_betti_number = std::max(0, static_cast<int>(m) - n + rep.n_components);

  // Build exact graph Laplacian L = d0^T d0 and divergence rhs = d0^T omega,
  // augmented with exact component-wise zero-mean projection P_C = (1/|C|) 1_C 1_C^T.
  std::vector<std::vector<double>> L(static_cast<std::size_t>(n),
                                     std::vector<double>(static_cast<std::size_t>(n), 0.0));
  std::vector<double> rhs(static_cast<std::size_t>(n), 0.0);

  for (const auto& e : cfg.edges) {
    const std::size_t u = static_cast<std::size_t>(e.from);
    const std::size_t v = static_cast<std::size_t>(e.to);
    if (u != v) {
      L[u][u] += 1.0;
      L[v][v] += 1.0;
      L[u][v] -= 1.0;
      L[v][u] -= 1.0;
      rhs[v] += e.weight;
      rhs[u] -= e.weight;
    }
  }
  for (const auto& comp : components) {
    const double inv_c = 1.0 / static_cast<double>(comp.size());
    for (int i : comp) {
      for (int j : comp) {
        L[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] += inv_c;
      }
    }
  }

  if (!detail::solve_real_linear(L, rhs, rep.scalar_potential)) {
    rep.ok = false;
    return rep;
  }

  // Compute dPhi, omega_non_grad, norms, and exact orthogonality residual |<dPhi, omega_non_grad>|.
  rep.gradient_component.assign(m, 0.0);
  rep.non_gradient_component.assign(m, 0.0);
  double omega_sq = 0.0, grad_sq = 0.0, nongrad_sq = 0.0, inner_gn = 0.0;
  for (std::size_t idx = 0; idx < m; ++idx) {
    const auto& e = cfg.edges[idx];
    const double g = rep.scalar_potential[static_cast<std::size_t>(e.to)] -
                     rep.scalar_potential[static_cast<std::size_t>(e.from)];
    const double ng = e.weight - g;
    rep.gradient_component[idx] = g;
    rep.non_gradient_component[idx] = ng;
    omega_sq += e.weight * e.weight;
    grad_sq += g * g;
    nongrad_sq += ng * ng;
    inner_gn += g * ng;
  }
  rep.total_omega_norm = std::sqrt(std::max(0.0, omega_sq));
  rep.gradient_norm = std::sqrt(std::max(0.0, grad_sq));
  rep.non_gradient_norm = std::sqrt(std::max(0.0, nongrad_sq));
  rep.non_conservative_fraction =
      (rep.total_omega_norm > 1e-15) ? std::clamp(rep.non_gradient_norm / rep.total_omega_norm, 0.0, 1.0)
                                     : 0.0;
  rep.orthogonality_residual = std::fabs(inner_gn);

  // Enumerate cycles: exact Johnson for |V| <= exact_johnson_vertex_limit, else fundamental basis.
  std::vector<detail::RawCycle> raw_cycles;
  if (n <= std::max(1, cfg.exact_johnson_vertex_limit)) {
    rep.used_exact_johnson = true;
    rep.truncated = detail::enumerate_johnson_cycles(n, edge_pairs, cfg.max_cycle_length,
                                                     cfg.max_cycles, raw_cycles);
  } else {
    rep.used_exact_johnson = false;
    rep.truncated =
        detail::enumerate_fundamental_cycle_basis(n, edge_pairs, cfg.max_cycles, raw_cycles);
  }

  rep.cycles.reserve(raw_cycles.size());
  for (const auto& rc : raw_cycles) {
    CycleCirculationRecord rec;
    rec.vertices = rc.vertices;
    rec.edge_indices = rc.edge_indices;
    rec.edge_signs = rc.edge_signs;
    rec.length = static_cast<int>(rc.edge_indices.size());
    rec.is_directed_cycle = rc.is_directed;
    double circ = 0.0;
    for (std::size_t k = 0; k < rc.edge_indices.size(); ++k) {
      circ += static_cast<double>(rc.edge_signs[k]) *
              cfg.edges[static_cast<std::size_t>(rc.edge_indices[k])].weight;
    }
    rec.circulation = circ;
    rec.mean_edge_pumping = (rec.length > 0) ? (circ / static_cast<double>(rec.length)) : 0.0;
    rec.is_snowball_cycle = (circ > cfg.snowball_threshold);
    rep.cycles.push_back(std::move(rec));
  }

  // Deterministic sort: descending circulation, ascending length, lexicographic vertices.
  std::sort(rep.cycles.begin(), rep.cycles.end(),
            [](const CycleCirculationRecord& a, const CycleCirculationRecord& b) {
              if (std::fabs(a.circulation - b.circulation) > 1e-12) {
                return a.circulation > b.circulation;
              }
              if (a.length != b.length) return a.length < b.length;
              return a.vertices < b.vertices;
            });

  rep.n_snowball_cycles = 0;
  rep.max_circulation = rep.cycles.empty() ? 0.0 : rep.cycles.front().circulation;
  rep.dominant_cycle_index = rep.cycles.empty() ? -1 : 0;
  for (const auto& cyc : rep.cycles) {
    if (cyc.is_snowball_cycle) ++rep.n_snowball_cycles;
  }

  // Discrete 2-cell Stokes curl (d omega)_sigma for all provided 2-cells.
  std::map<std::pair<int, int>, double> edge_lookup;
  for (const auto& e : cfg.edges) {
    auto key = std::make_pair(e.from, e.to);
    if (edge_lookup.find(key) == edge_lookup.end()) {
      edge_lookup.emplace(key, e.weight);
    }
  }
  rep.two_cell_curls.reserve(cfg.two_cells.size());
  for (const auto& cell : cfg.two_cells) {
    TwoCellCurlRecord crec;
    crec.vertices = cell.vertices;
    if (cell.vertices.size() < 2) {
      crec.boundary_complete = false;
      rep.two_cell_curls.push_back(std::move(crec));
      continue;
    }
    double curl = 0.0;
    bool complete = true;
    const std::size_t k = cell.vertices.size();
    for (std::size_t i = 0; i < k; ++i) {
      const int u = cell.vertices[i];
      const int v = cell.vertices[(i + 1) % k];
      if (const auto it_fwd = edge_lookup.find({u, v}); it_fwd != edge_lookup.end()) {
        curl += it_fwd->second;
      } else if (const auto it_rev = edge_lookup.find({v, u}); it_rev != edge_lookup.end()) {
        curl -= it_rev->second;
      } else {
        complete = false;
      }
    }
    crec.stokes_curl = curl;
    crec.boundary_complete = complete;
    if (complete) rep.max_abs_curl = std::max(rep.max_abs_curl, std::fabs(curl));
    rep.two_cell_curls.push_back(std::move(crec));
  }

  return rep;
}

// ============================================================================
// 2. Non-Hermitian Multiplicative Loop Holonomy, Complex Geometric Phase &
//    Transient Non-Normal Surge
// ============================================================================

struct EdgeTransferMatrix {
  std::vector<double> real_data;  // flat row-major d x d
  std::vector<double> imag_data;  // optional; if empty, all zeros
};

struct NonHermitianHolonomyConfig {
  int dim = 1;                             // d >= 1
  std::vector<EdgeTransferMatrix> edges;   // T_0, T_1, ..., T_{L-1}
  double cycle_period = 1.0;               // T_gamma > 0
  int max_transient_powers = 24;           // M for sup_{1 <= m <= M} ||M_gamma^m||_2
  double transient_surge_threshold = 1.5;  // threshold for transient_snowball_risk when rho <= 1
};

struct NonHermitianHolonomyReport {
  bool ok = true;
  int dim = 0;
  int cycle_length = 0;

  // Path-ordered monodromy M_gamma = T_{L-1} ... T_1 T_0 (flat row-major):
  std::vector<std::complex<double>> monodromy_matrix;
  std::vector<std::complex<double>> eigenvalues;  // sorted descending by |lambda|
  std::complex<double> leading_eigenvalue{0.0, 0.0};

  double spectral_radius = 0.0;            // rho(M_gamma) = |lambda_1|
  double floquet_exponent = 0.0;           // Lambda_gamma = log(rho) / T_gamma
  bool is_exponential_snowball = false;    // rho(M_gamma) > 1

  double monodromy_phase = 0.0;            // arg(lambda_1(M_gamma)) in (-pi, pi]
  double pancharatnam_phase = 0.0;         // arg prod_{k=0}^{L-1} <psi_k, psi_{k+1}> in (-pi, pi]
  double pancharatnam_visibility = 0.0;    // |prod <psi_k, psi_{k+1}>| in [0, 1]
  bool pancharatnam_well_defined = false;

  // Non-normality & transient snowball surge:
  double petermann_factor = 1.0;           // ||l_1|| ||r_1|| / |<l_1, r_1>| >= 1
  bool near_exceptional_point = false;     // petermann_factor > 10
  double normality_defect = 0.0;           // ||M^dagger M - M M^dagger||_F
  std::vector<double> transient_power_norms;  // ||M_gamma^m||_2 for m = 1..M
  double max_transient_norm = 0.0;         // sup_{1 <= m <= M} ||M_gamma^m||_2
  int peak_transient_power = 0;            // argmax m
  bool transient_snowball_risk = false;    // rho <= 1 AND max_transient_norm > threshold
};

inline NonHermitianHolonomyReport analyze_nonhermitian_holonomy(
    const NonHermitianHolonomyConfig& cfg) {
  NonHermitianHolonomyReport rep;
  if (cfg.dim <= 0 || cfg.edges.empty() || !std::isfinite(cfg.cycle_period) ||
      cfg.cycle_period <= 0.0 || !std::isfinite(cfg.transient_surge_threshold)) {
    rep.ok = false;
    return rep;
  }

  const std::size_t d = static_cast<std::size_t>(cfg.dim);
  const std::size_t dd = d * d;
  const std::size_t L = cfg.edges.size();
  rep.dim = cfg.dim;
  rep.cycle_length = static_cast<int>(L);

  std::vector<detail::ComplexMatrix> T;
  T.reserve(L);
  for (const auto& edge : cfg.edges) {
    if (edge.real_data.size() != dd) {
      rep.ok = false;
      return rep;
    }
    const bool has_im = !edge.imag_data.empty();
    if (has_im && edge.imag_data.size() != dd) {
      rep.ok = false;
      return rep;
    }
    detail::ComplexMatrix mat(d);
    for (std::size_t i = 0; i < dd; ++i) {
      const double re = edge.real_data[i];
      const double im = has_im ? edge.imag_data[i] : 0.0;
      if (!std::isfinite(re) || !std::isfinite(im)) {
        rep.ok = false;
        return rep;
      }
      mat.data[i] = detail::cdouble{re, im};
    }
    T.push_back(std::move(mat));
  }

  // Path-ordered monodromy M_gamma = T_{L-1} * ... * T_1 * T_0.
  detail::ComplexMatrix M = detail::ComplexMatrix::identity(d);
  for (std::size_t k = 0; k < L; ++k) {
    M = detail::cmul(T[k], M);
    for (const auto& z : M.data) {
      if (!std::isfinite(z.real()) || !std::isfinite(z.imag())) {
        rep.ok = false;
        return rep;
      }
    }
  }
  rep.monodromy_matrix = M.data;

  // Full spectrum & leading eigenvalue.
  rep.eigenvalues = detail::complex_eigenvalues(M);
  if (rep.eigenvalues.empty()) {
    rep.ok = false;
    return rep;
  }
  rep.leading_eigenvalue = rep.eigenvalues.front();
  rep.spectral_radius = std::abs(rep.leading_eigenvalue);
  rep.floquet_exponent =
      std::log(std::max(rep.spectral_radius, 1e-300)) / cfg.cycle_period;
  rep.is_exponential_snowball = (rep.spectral_radius > 1.0 + 1e-12);
  rep.monodromy_phase = (rep.spectral_radius > 1e-15)
                            ? detail::wrap_angle_pi(std::arg(rep.leading_eigenvalue))
                            : 0.0;

  // Right and left eigenvectors of M_gamma for exact Petermann factor.
  const auto r1 = detail::complex_right_eigenvector(M, rep.leading_eigenvalue);
  const auto l1 = detail::complex_right_eigenvector(M.dagger(), std::conj(rep.leading_eigenvalue));
  const double overlap = std::abs(detail::cinner(l1, r1));
  const double denom = std::max(overlap, 1e-15);
  rep.petermann_factor = std::max(1.0, (detail::cvec_norm(l1) * detail::cvec_norm(r1)) / denom);
  rep.near_exceptional_point = (rep.petermann_factor > 10.0);

  // Normality defect ||M^dagger M - M M^dagger||_F.
  const auto Md = M.dagger();
  const auto MdM = detail::cmul(Md, M);
  const auto MMd = detail::cmul(M, Md);
  double def_sq = 0.0;
  for (std::size_t i = 0; i < dd; ++i) {
    def_sq += std::norm(MdM.data[i] - MMd.data[i]);
  }
  rep.normality_defect = std::sqrt(std::max(0.0, def_sq));

  // Discrete gauge-invariant Pancharatnam-Berry loop product along normalized local
  // leading eigenvectors psi_k of T_k (k = 0, ..., L-1, closing to psi_L = psi_0).
  std::vector<std::vector<detail::cdouble>> local_vecs;
  local_vecs.reserve(L);
  for (std::size_t k = 0; k < L; ++k) {
    const auto local_eigs = detail::complex_eigenvalues(T[k]);
    const detail::cdouble lam_k = local_eigs.empty() ? detail::cdouble{0.0, 0.0} : local_eigs.front();
    local_vecs.push_back(detail::complex_right_eigenvector(T[k], lam_k));
  }
  detail::cdouble pb_prod{1.0, 0.0};
  for (std::size_t k = 0; k < L; ++k) {
    pb_prod *= detail::cinner(local_vecs[k], local_vecs[(k + 1) % L]);
  }
  rep.pancharatnam_visibility = std::clamp(std::abs(pb_prod), 0.0, 1.0);
  rep.pancharatnam_well_defined = (rep.pancharatnam_visibility > 1e-12);
  rep.pancharatnam_phase =
      rep.pancharatnam_well_defined ? detail::wrap_angle_pi(std::arg(pb_prod)) : 0.0;

  // Transient power norms ||M_gamma^m||_2 for m = 1 .. M.
  const int max_m = std::max(1, cfg.max_transient_powers);
  rep.transient_power_norms.reserve(static_cast<std::size_t>(max_m));
  detail::ComplexMatrix M_pow = detail::ComplexMatrix::identity(d);
  double best_norm = 0.0;
  int best_m = 0;
  for (int m = 1; m <= max_m; ++m) {
    M_pow = detail::cmul(M_pow, M);
    const double frob = M_pow.frobenius_norm();
    if (!std::isfinite(frob) || frob > 1e100) {
      const double capped = 1e100;
      rep.transient_power_norms.push_back(capped);
      if (capped > best_norm) {
        best_norm = capped;
        best_m = m;
      }
      break;
    }
    const double snorm = detail::complex_spectral_norm(M_pow);
    rep.transient_power_norms.push_back(snorm);
    if (snorm > best_norm) {
      best_norm = snorm;
      best_m = m;
    }
  }
  rep.max_transient_norm = best_norm;
  rep.peak_transient_power = best_m;
  rep.transient_snowball_risk =
      (!rep.is_exponential_snowball && rep.max_transient_norm > cfg.transient_surge_threshold);

  return rep;
}

// ============================================================================
// 3. Stochastic Schnakenberg Cycle Affinity & Non-Equilibrium Ratchet Pumping
// ============================================================================

struct SchnakenbergConfig {
  int n_states = 0;
  std::vector<std::vector<double>> rates;     // W[i][j] >= 0 rate i -> j
  std::vector<double> stationary_distribution;  // optional pi; computed if empty
  double rate_epsilon = 1e-15;
  int max_cycles = 256;
};

struct SchnakenbergCycleRecord {
  std::vector<int> vertices;
  double affinity = 0.0;                   // A(gamma) = log(prod w_e / prod w_{-e}) >= 0
  double net_current = 0.0;                // exact chord stationary current J_gamma
  double entropy_production_rate = 0.0;    // Sigma_dot_gamma = J_gamma * A(gamma)
  bool is_driven_ratchet = false;
};

struct SchnakenbergReport {
  bool ok = true;
  int n_states = 0;
  int n_bidirectional_edges = 0;
  std::vector<double> stationary_distribution;
  double stationarity_residual = 0.0;         // ||Q^T pi||_2
  double total_entropy_production_rate = 0.0; // exact Schnakenberg total EPR
  double cycle_sum_entropy_production = 0.0;  // sum_alpha J_alpha A_alpha
  double schnakenberg_identity_residual = 0.0;
  double detailed_balance_violation = 0.0;    // normalized current imbalance in [0, 1] (0 iff DB)
  double max_abs_affinity = 0.0;
  bool satisfies_detailed_balance = false;
  std::vector<SchnakenbergCycleRecord> cycles;
};

inline SchnakenbergReport analyze_schnakenberg_affinity(const SchnakenbergConfig& cfg) {
  SchnakenbergReport rep;
  if (cfg.n_states <= 0 ||
      static_cast<int>(cfg.rates.size()) != cfg.n_states ||
      !std::isfinite(cfg.rate_epsilon) || cfg.rate_epsilon < 0.0) {
    rep.ok = false;
    return rep;
  }

  const int n = cfg.n_states;
  const std::size_t nu = static_cast<std::size_t>(n);
  rep.n_states = n;

  // Validate transition rates and build continuous-time generator Q.
  std::vector<std::vector<double>> Q(nu, std::vector<double>(nu, 0.0));
  double max_exit = 0.0;
  for (std::size_t i = 0; i < nu; ++i) {
    if (cfg.rates[i].size() != nu) {
      rep.ok = false;
      return rep;
    }
    double row_sum = 0.0;
    for (std::size_t j = 0; j < nu; ++j) {
      if (i == j) continue;
      const double w = cfg.rates[i][j];
      if (!std::isfinite(w) || w < 0.0) {
        rep.ok = false;
        return rep;
      }
      Q[i][j] = w;
      row_sum += w;
    }
    Q[i][i] = -row_sum;
    max_exit = std::max(max_exit, row_sum);
  }

  // Obtain or solve stationary distribution pi satisfying Q^T pi = 0, sum pi_i = 1.
  std::vector<double> pi;
  if (!cfg.stationary_distribution.empty()) {
    if (cfg.stationary_distribution.size() != nu) {
      rep.ok = false;
      return rep;
    }
    double s = 0.0;
    for (double p : cfg.stationary_distribution) {
      if (!std::isfinite(p) || p < -1e-12) {
        rep.ok = false;
        return rep;
      }
      s += std::max(0.0, p);
    }
    if (s <= 1e-15) {
      rep.ok = false;
      return rep;
    }
    pi.resize(nu);
    for (std::size_t i = 0; i < nu; ++i) {
      pi[i] = std::max(0.0, cfg.stationary_distribution[i]) / s;
    }
  } else if (n == 1) {
    pi = {1.0};
  } else {
    // Primary exact solve: replace last equation of Q^T pi = 0 with sum pi_i = 1.
    std::vector<std::vector<double>> A(nu, std::vector<double>(nu, 0.0));
    std::vector<double> b(nu, 0.0);
    for (std::size_t i = 0; i + 1 < nu; ++i) {
      for (std::size_t j = 0; j < nu; ++j) A[i][j] = Q[j][i];
      b[i] = 0.0;
    }
    for (std::size_t j = 0; j < nu; ++j) A[nu - 1][j] = 1.0;
    b[nu - 1] = 1.0;

    bool solved = detail::solve_real_linear(A, b, pi);
    if (solved) {
      double min_p = 1.0, sum_p = 0.0;
      for (double p : pi) {
        min_p = std::min(min_p, p);
        sum_p += std::max(0.0, p);
      }
      if (min_p < -1e-9 || sum_p <= 1e-12) {
        solved = false;
      } else {
        for (double& p : pi) p = std::max(0.0, p) / sum_p;
      }
    }
    if (!solved) {
      // Fallback: uniformized discrete-time Markov chain power iteration.
      pi.assign(nu, 1.0 / static_cast<double>(nu));
      if (max_exit > 1e-15) {
        const double inv_alpha = 1.0 / (1.05 * max_exit);
        std::vector<double> pi_next(nu, 0.0);
        for (int it = 0; it < 20000; ++it) {
          for (std::size_t j = 0; j < nu; ++j) {
            double acc = pi[j];
            for (std::size_t i = 0; i < nu; ++i) acc += inv_alpha * pi[i] * Q[i][j];
            pi_next[j] = std::max(0.0, acc);
          }
          double s = 0.0, diff = 0.0;
          for (std::size_t j = 0; j < nu; ++j) s += pi_next[j];
          if (s <= 1e-30) break;
          for (std::size_t j = 0; j < nu; ++j) {
            pi_next[j] /= s;
            diff += std::fabs(pi_next[j] - pi[j]);
          }
          pi.swap(pi_next);
          if (diff < 1e-14) break;
        }
      }
    }
  }
  rep.stationary_distribution = pi;

  // Verify stationarity residual ||Q^T pi||_2.
  double res_sq = 0.0;
  for (std::size_t j = 0; j < nu; ++j) {
    double acc = 0.0;
    for (std::size_t i = 0; i < nu; ++i) acc += pi[i] * Q[i][j];
    res_sq += acc * acc;
  }
  rep.stationarity_residual = std::sqrt(std::max(0.0, res_sq));

  // Build undirected bidirectional edges {i < j} and compute total EPR & DB violation.
  const double eps = cfg.rate_epsilon;
  std::vector<std::pair<int, int>> bidir_edges;
  double total_epr = 0.0;
  double num_imbalance = 0.0;
  double den_flux = 0.0;
  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      const double wij = cfg.rates[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
      const double wji = cfg.rates[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)];
      const double j_fwd = pi[static_cast<std::size_t>(i)] * wij;
      const double j_rev = pi[static_cast<std::size_t>(j)] * wji;
      num_imbalance += std::fabs(j_fwd - j_rev);
      den_flux += j_fwd + j_rev;
      if (wij > eps && wji > eps) {
        bidir_edges.push_back({i, j});
        if (j_fwd > 1e-300 && j_rev > 1e-300) {
          total_epr += (j_fwd - j_rev) * std::log(j_fwd / j_rev);
        }
      }
    }
  }
  rep.n_bidirectional_edges = static_cast<int>(bidir_edges.size());
  rep.total_entropy_production_rate = std::max(0.0, total_epr);
  rep.detailed_balance_violation = (den_flux > 1e-30) ? (num_imbalance / den_flux) : 0.0;

  // Fundamental cycle basis of the bidirectional graph: exact Schnakenberg decomposition!
  std::vector<detail::RawCycle> basis;
  detail::enumerate_fundamental_cycle_basis(n, bidir_edges, cfg.max_cycles, basis);

  double sum_cycle_epr = 0.0;
  double max_aff = 0.0;
  rep.cycles.reserve(basis.size());

  for (const auto& rc : basis) {
    if (rc.edge_indices.empty()) continue;
    // Traverse cycle edges with exact orientation from rc.edge_signs.
    double aff = 0.0;
    for (std::size_t k = 0; k < rc.edge_indices.size(); ++k) {
      const auto [eu, ev] = bidir_edges[static_cast<std::size_t>(rc.edge_indices[k])];
      const int u = (rc.edge_signs[k] > 0) ? eu : ev;
      const int v = (rc.edge_signs[k] > 0) ? ev : eu;
      const double w_fwd = cfg.rates[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)];
      const double w_rev = cfg.rates[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)];
      aff += std::log(w_fwd / w_rev);
    }

    // Chord edge is always rc.edge_indices[0] with sign +1 (eu -> ev).
    const auto [cu, cv] = bidir_edges[static_cast<std::size_t>(rc.edge_indices[0])];
    double j_chord =
        pi[static_cast<std::size_t>(cu)] * cfg.rates[static_cast<std::size_t>(cu)][static_cast<std::size_t>(cv)] -
        pi[static_cast<std::size_t>(cv)] * cfg.rates[static_cast<std::size_t>(cv)][static_cast<std::size_t>(cu)];

    std::vector<int> verts = rc.vertices;
    // Orient cycle so affinity >= 0 (reversing both orientation and current preserves J * A).
    if (aff < 0.0) {
      aff = -aff;
      j_chord = -j_chord;
      if (verts.size() > 1) {
        std::reverse(verts.begin() + 1, verts.end());
      }
    }

    SchnakenbergCycleRecord rec;
    rec.vertices = std::move(verts);
    rec.affinity = aff;
    rec.net_current = j_chord;
    rec.entropy_production_rate = j_chord * aff;
    rec.is_driven_ratchet = (std::fabs(aff) > 1e-9 && std::fabs(rec.entropy_production_rate) > 1e-12);
    sum_cycle_epr += rec.entropy_production_rate;
    max_aff = std::max(max_aff, std::fabs(aff));
    rep.cycles.push_back(std::move(rec));
  }

  std::sort(rep.cycles.begin(), rep.cycles.end(),
            [](const SchnakenbergCycleRecord& a, const SchnakenbergCycleRecord& b) {
              if (std::fabs(a.affinity - b.affinity) > 1e-12) return a.affinity > b.affinity;
              return a.vertices < b.vertices;
            });

  rep.cycle_sum_entropy_production = sum_cycle_epr;
  rep.schnakenberg_identity_residual = std::fabs(rep.total_entropy_production_rate - sum_cycle_epr);
  rep.max_abs_affinity = max_aff;
  rep.satisfies_detailed_balance =
      (rep.detailed_balance_violation < 1e-10 && rep.max_abs_affinity < 1e-10);

  return rep;
}

// ============================================================================
// 4. Empirical Multivariate Trajectory Snowball-Loop Detector
// ============================================================================

enum class SnowballVerdict {
  ReversibleOrNull,
  OscillatoryNoRatchet,
  TransientAmplifying,
  ConfirmedSnowballRatchet
};

struct TrajectorySnowballConfig {
  double dt = 1.0;
  double recurrence_radius = 0.0;        // <= 0 => auto-calibrated by pairwise distance percentile
  double recurrence_percentile = 0.08;
  int min_loop_length = 8;
  int max_loop_length = 0;               // 0 => N / 2
  int n_surrogates = 200;
  std::uint64_t seed = 0x51a0ba11c0de1234ULL;
  double damage_threshold = std::numeric_limits<double>::quiet_NaN();  // optional D_crit
  double significance_alpha = 0.05;
  double transient_ratio_threshold = 1.25;
};

struct DetectedLoopRecord {
  int start_index = 0;
  int end_index = 0;
  int length = 0;
  double duration = 0.0;
  double closure_distance = 0.0;
  double secular_damage_delta = 0.0;     // Delta D(gamma) = D(t_2) - D(t_1)
  double loop_levy_frobenius = 0.0;
  double dominant_plane_area = 0.0;
  double amplification_ratio = 1.0;      // phase-matched radial amplification rho_hat_gamma
};

struct TrajectorySnowballReport {
  bool ok = true;
  int n_samples = 0;
  int dim = 0;

  // Signed Levy Area circulation tensor on standardized state coordinates z(t):
  std::vector<std::vector<double>> levy_area_matrix;
  double circulation_frobenius = 0.0;    // ||A||_F
  int dominant_plane_i = 0;
  int dominant_plane_j = 1;
  double dominant_plane_area = 0.0;
  double dominant_winding_angle = 0.0;   // total oriented winding angle in radians

  // Recurrent closed-loop diagnostics:
  double recurrence_radius_used = 0.0;
  std::vector<DetectedLoopRecord> loops;
  int n_loops = 0;
  double mean_loop_duration = 0.0;
  double mean_loop_damage_delta = 0.0;   // bar{Delta D}
  double mean_loop_amplification = 1.0;
  double max_loop_amplification = 1.0;
  double damage_rate_per_time = 0.0;     // bar{Delta D} / bar{T_gamma}

  // Deterministic time-reversal / block-sign-flip surrogate null tests:
  double p_value_circulation = 1.0;
  double p_value_secular_drift = 1.0;
  SnowballVerdict verdict = SnowballVerdict::ReversibleOrNull;

  // Lead time to irreversibility (finite_or_null-safe via std::optional):
  bool already_irreversible = false;
  bool has_finite_lead_time = false;
  std::optional<double> remaining_cycles_to_crit;
  std::optional<double> time_to_irreversibility;
};

namespace detail {

inline double compute_levy_area_matrix(const std::vector<std::vector<double>>& z,
                                       std::vector<std::vector<double>>& A_out) {
  const std::size_t N = z.size();
  const std::size_t d = (N > 0) ? z[0].size() : 0;
  A_out.assign(d, std::vector<double>(d, 0.0));
  if (N < 2 || d < 2) return 0.0;
  for (std::size_t t = 0; t + 1 < N; ++t) {
    for (std::size_t i = 0; i < d; ++i) {
      const double zi = z[t][i];
      const double dzi = z[t + 1][i] - zi;
      for (std::size_t j = i + 1; j < d; ++j) {
        const double zj = z[t][j];
        const double dzj = z[t + 1][j] - zj;
        const double inc = 0.5 * (zi * dzj - zj * dzi);
        A_out[i][j] += inc;
        A_out[j][i] -= inc;
      }
    }
  }
  double frob2 = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) frob2 += A_out[i][j] * A_out[i][j];
  }
  return std::sqrt(std::max(0.0, frob2));
}

inline void standardize_trajectory(const std::vector<std::vector<double>>& X,
                                   std::vector<std::vector<double>>& Z) {
  const std::size_t N = X.size();
  const std::size_t d = (N > 0) ? X[0].size() : 0;
  Z.assign(N, std::vector<double>(d, 0.0));
  if (N == 0 || d == 0) return;
  const double inv_n = 1.0 / static_cast<double>(N);
  for (std::size_t j = 0; j < d; ++j) {
    double mean = 0.0;
    for (std::size_t t = 0; t < N; ++t) mean += X[t][j];
    mean *= inv_n;
    double var = 0.0;
    for (std::size_t t = 0; t < N; ++t) {
      const double diff = X[t][j] - mean;
      var += diff * diff;
    }
    const double sd = std::sqrt(std::max(0.0, var * inv_n));
    if (sd > 1e-12) {
      const double inv_sd = 1.0 / sd;
      for (std::size_t t = 0; t < N; ++t) Z[t][j] = (X[t][j] - mean) * inv_sd;
    }
  }
}

inline double euclidean_dist(const std::vector<double>& a, const std::vector<double>& b) noexcept {
  double s = 0.0;
  const std::size_t d = std::min(a.size(), b.size());
  for (std::size_t i = 0; i < d; ++i) {
    const double diff = a[i] - b[i];
    s += diff * diff;
  }
  return std::sqrt(std::max(0.0, s));
}

}  // namespace detail

inline TrajectorySnowballReport detect_trajectory_snowball(
    const std::vector<std::vector<double>>& X,
    const std::vector<double>& D,
    const TrajectorySnowballConfig& cfg = {}) {
  TrajectorySnowballReport rep;
  const std::size_t N = X.size();
  if (N < 16 || D.size() != N || !std::isfinite(cfg.dt) || cfg.dt <= 0.0 ||
      !std::isfinite(cfg.significance_alpha) || cfg.significance_alpha <= 0.0 ||
      cfg.significance_alpha >= 1.0) {
    rep.ok = false;
    return rep;
  }
  const std::size_t d = X[0].size();
  if (d < 2) {
    rep.ok = false;
    return rep;
  }
  for (std::size_t t = 0; t < N; ++t) {
    if (X[t].size() != d || !std::isfinite(D[t])) {
      rep.ok = false;
      return rep;
    }
    for (std::size_t j = 0; j < d; ++j) {
      if (!std::isfinite(X[t][j])) {
        rep.ok = false;
        return rep;
      }
    }
  }

  rep.n_samples = static_cast<int>(N);
  rep.dim = static_cast<int>(d);

  // 1. Standardize state coordinates and compute Signed Levy Area tensor A_ij.
  std::vector<std::vector<double>> Z;
  detail::standardize_trajectory(X, Z);
  rep.circulation_frobenius = detail::compute_levy_area_matrix(Z, rep.levy_area_matrix);

  int dom_i = 0, dom_j = 1;
  double best_abs_a = -1.0;
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = i + 1; j < d; ++j) {
      const double val = std::fabs(rep.levy_area_matrix[i][j]);
      if (val > best_abs_a) {
        best_abs_a = val;
        dom_i = static_cast<int>(i);
        dom_j = static_cast<int>(j);
      }
    }
  }
  rep.dominant_plane_i = dom_i;
  rep.dominant_plane_j = dom_j;
  rep.dominant_plane_area =
      rep.levy_area_matrix[static_cast<std::size_t>(dom_i)][static_cast<std::size_t>(dom_j)];

  // Oriented winding angle in the dominant rotating plane (dom_i, dom_j).
  double winding = 0.0;
  for (std::size_t t = 0; t + 1 < N; ++t) {
    const double x0 = Z[t][static_cast<std::size_t>(dom_i)];
    const double y0 = Z[t][static_cast<std::size_t>(dom_j)];
    const double x1 = Z[t + 1][static_cast<std::size_t>(dom_i)];
    const double y1 = Z[t + 1][static_cast<std::size_t>(dom_j)];
    const double r0 = std::hypot(x0, y0);
    const double r1 = std::hypot(x1, y1);
    if (r0 > 1e-8 && r1 > 1e-8) {
      const double cross = x0 * y1 - y0 * x1;
      const double dot = x0 * x1 + y0 * y1;
      winding += std::atan2(cross, dot);
    }
  }
  rep.dominant_winding_angle = winding;

  // 2. Calibrate recurrence radius epsilon and extract non-overlapping near-closed loops.
  const int l_min = std::clamp(cfg.min_loop_length, 3, static_cast<int>(N / 2));
  const int l_max = (cfg.max_loop_length > l_min)
                        ? std::min(cfg.max_loop_length, static_cast<int>(N - 1))
                        : std::max(l_min + 1, static_cast<int>(N / 2));

  double eps = cfg.recurrence_radius;
  if (!std::isfinite(eps) || eps <= 0.0) {
    std::vector<double> dists;
    const std::size_t stride = std::max<std::size_t>(1, N / 80);
    dists.reserve(4000);
    for (std::size_t i = 0; i < N; i += stride) {
      for (std::size_t j = i + static_cast<std::size_t>(l_min); j < N; j += stride) {
        dists.push_back(detail::euclidean_dist(Z[i], Z[j]));
      }
    }
    if (!dists.empty()) {
      std::sort(dists.begin(), dists.end());
      const double pct = std::clamp(detail::finite_or(cfg.recurrence_percentile, 0.08), 0.01, 0.5);
      const std::size_t q_idx =
          std::min(dists.size() - 1, static_cast<std::size_t>(pct * static_cast<double>(dists.size())));
      eps = std::clamp(dists[q_idx], 0.15, 1.4 * std::sqrt(static_cast<double>(d)));
    } else {
      eps = 0.5;
    }
  }
  rep.recurrence_radius_used = eps;

  // Greedy non-overlapping first-return local-minimum closed-loop scan.
  std::size_t t1 = 0;
  while (t1 + static_cast<std::size_t>(l_min) < N) {
    const std::size_t hi = std::min(N - 1, t1 + static_cast<std::size_t>(l_max));
    std::size_t best_t2 = 0;
    double best_dist = std::numeric_limits<double>::infinity();
    bool found = false;

    for (std::size_t t2 = t1 + static_cast<std::size_t>(l_min); t2 <= hi; ++t2) {
      const double d_cur = detail::euclidean_dist(Z[t1], Z[t2]);
      if (d_cur <= eps) {
        // Refine to the local minimum of the current recurrence dip.
        std::size_t cur = t2;
        double d_min = d_cur;
        while (cur + 1 <= hi) {
          const double d_nxt = detail::euclidean_dist(Z[t1], Z[cur + 1]);
          if (d_nxt <= d_min) {
            d_min = d_nxt;
            ++cur;
          } else {
            break;
          }
        }
        best_t2 = cur;
        best_dist = d_min;
        found = true;
        break;
      }
    }

    if (found) {
      DetectedLoopRecord loop;
      loop.start_index = static_cast<int>(t1);
      loop.end_index = static_cast<int>(best_t2);
      loop.length = static_cast<int>(best_t2 - t1);
      loop.duration = static_cast<double>(loop.length) * cfg.dt;
      loop.closure_distance = best_dist;
      loop.secular_damage_delta = D[best_t2] - D[t1];

      // Center sub-trajectory at loop centroid to compute loop Levy area & radial amplification.
      const std::size_t len_pts = best_t2 - t1 + 1;
      std::vector<double> centroid(d, 0.0);
      for (std::size_t t = t1; t <= best_t2; ++t) {
        for (std::size_t j = 0; j < d; ++j) centroid[j] += Z[t][j];
      }
      for (double& c : centroid) c /= static_cast<double>(len_pts);

      std::vector<std::vector<double>> sub_z(len_pts, std::vector<double>(d, 0.0));
      for (std::size_t t = 0; t < len_pts; ++t) {
        for (std::size_t j = 0; j < d; ++j) sub_z[t][j] = Z[t1 + t][j] - centroid[j];
      }
      std::vector<std::vector<double>> A_loop;
      loop.loop_levy_frobenius = detail::compute_levy_area_matrix(sub_z, A_loop);
      loop.dominant_plane_area =
          A_loop[static_cast<std::size_t>(dom_i)][static_cast<std::size_t>(dom_j)];

      // Phase-matched radial amplification ratio ||z(t2) - c|| / ||z(t1) - c||.
      double r_start_sq = 0.0, r_end_sq = 0.0;
      for (std::size_t j = 0; j < d; ++j) {
        r_start_sq += sub_z.front()[j] * sub_z.front()[j];
        r_end_sq += sub_z.back()[j] * sub_z.back()[j];
      }
      const double r_start = std::sqrt(std::max(0.0, r_start_sq));
      const double r_end = std::sqrt(std::max(0.0, r_end_sq));
      loop.amplification_ratio = (r_start > 1e-6) ? (r_end / r_start) : 1.0;

      rep.loops.push_back(loop);
      t1 = best_t2;
    } else {
      ++t1;
    }
  }

  rep.n_loops = static_cast<int>(rep.loops.size());
  if (rep.n_loops > 0) {
    double sum_dur = 0.0, sum_dd = 0.0, sum_amp = 0.0, max_amp = 0.0;
    for (const auto& lp : rep.loops) {
      sum_dur += lp.duration;
      sum_dd += lp.secular_damage_delta;
      sum_amp += lp.amplification_ratio;
      max_amp = std::max(max_amp, lp.amplification_ratio);
    }
    const double inv_k = 1.0 / static_cast<double>(rep.n_loops);
    rep.mean_loop_duration = sum_dur * inv_k;
    rep.mean_loop_damage_delta = sum_dd * inv_k;
    rep.mean_loop_amplification = sum_amp * inv_k;
    rep.max_loop_amplification = max_amp;
    rep.damage_rate_per_time =
        (rep.mean_loop_duration > 1e-15) ? (rep.mean_loop_damage_delta / rep.mean_loop_duration)
                                         : 0.0;
  } else {
    const double total_t = static_cast<double>(N - 1) * cfg.dt;
    rep.damage_rate_per_time = (total_t > 1e-15) ? ((D.back() - D.front()) / total_t) : 0.0;
  }

  // 3. Deterministic seeded surrogate null testing (SplitMix64 + xoshiro256**).
  const int n_surr = std::max(0, cfg.n_surrogates);
  Xoshiro256StarStar rng(cfg.seed);

  // (a) Circulation p-value via exact block time-reversal surrogates on the Levy area tensor:
  //     Partition A_ij = sum_{b=0}^{B-1} A_ij^{(b)} into B contiguous time blocks.
  //     Under time-reversibility, reversing time within block b negates A^{(b)} (A^{(b)} =_d -A^{(b)}),
  //     yielding an exact finite-sample null without distorting stationarity or autocorrelation!
  if (n_surr > 0 && rep.circulation_frobenius > 1e-12) {
    const std::size_t n_inc = N - 1;
    const std::size_t n_blocks = std::clamp<std::size_t>(n_inc / 10, 8, 32);
    const std::size_t pair_count = (d * (d - 1)) / 2;
    std::vector<std::vector<double>> block_areas(n_blocks, std::vector<double>(pair_count, 0.0));

    for (std::size_t b = 0; b < n_blocks; ++b) {
      const std::size_t lo = (b * n_inc) / n_blocks;
      const std::size_t hi = ((b + 1) * n_inc) / n_blocks;
      for (std::size_t t = lo; t < hi; ++t) {
        std::size_t p = 0;
        for (std::size_t i = 0; i < d; ++i) {
          const double zi = Z[t][i];
          const double dzi = Z[t + 1][i] - zi;
          for (std::size_t j = i + 1; j < d; ++j) {
            const double zj = Z[t][j];
            const double dzj = Z[t + 1][j] - zj;
            block_areas[b][p] += 0.5 * (zi * dzj - zj * dzi);
            ++p;
          }
        }
      }
    }

    std::vector<double> acc(pair_count, 0.0);
    int ge_circ = 0;
    for (int s = 0; s < n_surr; ++s) {
      std::fill(acc.begin(), acc.end(), 0.0);
      for (std::size_t b = 0; b < n_blocks; ++b) {
        const double sign = ((rng.next_u64() & 1ULL) == 0ULL) ? 1.0 : -1.0;
        for (std::size_t p = 0; p < pair_count; ++p) {
          acc[p] += sign * block_areas[b][p];
        }
      }
      double frob2 = 0.0;
      for (double v : acc) frob2 += 2.0 * v * v;
      const double surr_frob = std::sqrt(std::max(0.0, frob2));
      if (surr_frob >= rep.circulation_frobenius - 1e-12) ++ge_circ;
    }
    rep.p_value_circulation = static_cast<double>(ge_circ + 1) / static_cast<double>(n_surr + 1);
  } else {
    rep.p_value_circulation = 1.0;
  }

  // (b) Secular damage drift p-value via block time-reversal sign-flip surrogates on dD(t).
  const double obs_drift =
      (rep.n_loops > 0) ? rep.mean_loop_damage_delta : (D.back() - D.front());
  if (n_surr > 0 && obs_drift > 1e-12) {
    const std::size_t n_inc = N - 1;
    std::vector<double> dD(n_inc, 0.0);
    for (std::size_t t = 0; t < n_inc; ++t) dD[t] = D[t + 1] - D[t];

    const std::size_t block_len = std::max<std::size_t>(1, n_inc / 24);
    const std::size_t n_blocks = (n_inc + block_len - 1) / block_len;
    std::vector<double> D_surr(N, 0.0);

    int ge_drift = 0;
    for (int s = 0; s < n_surr; ++s) {
      D_surr[0] = 0.0;
      for (std::size_t b = 0; b < n_blocks; ++b) {
        const double sign = ((rng.next_u64() & 1ULL) == 0ULL) ? 1.0 : -1.0;
        const std::size_t lo = b * block_len;
        const std::size_t hi = std::min(n_inc, lo + block_len);
        for (std::size_t t = lo; t < hi; ++t) {
          D_surr[t + 1] = D_surr[t] + sign * dD[t];
        }
      }
      double surr_drift = 0.0;
      if (rep.n_loops > 0) {
        for (const auto& lp : rep.loops) {
          surr_drift += D_surr[static_cast<std::size_t>(lp.end_index)] -
                        D_surr[static_cast<std::size_t>(lp.start_index)];
        }
        surr_drift /= static_cast<double>(rep.n_loops);
      } else {
        surr_drift = D_surr.back() - D_surr.front();
      }
      if (surr_drift >= obs_drift - 1e-12) ++ge_drift;
    }
    rep.p_value_secular_drift = static_cast<double>(ge_drift + 1) / static_cast<double>(n_surr + 1);
  } else {
    rep.p_value_secular_drift = 1.0;
  }

  // 4. Calibrated SnowballVerdict classification.
  const bool sig_circ = (rep.p_value_circulation <= cfg.significance_alpha);
  const bool sig_drift = (rep.p_value_secular_drift <= cfg.significance_alpha);
  const bool strong_amp =
      (rep.n_loops > 0 &&
       (rep.mean_loop_amplification > cfg.transient_ratio_threshold ||
        (rep.mean_loop_amplification > 1.05 &&
         rep.max_loop_amplification > cfg.transient_ratio_threshold)));

  if (sig_circ && sig_drift && obs_drift > 1e-9) {
    rep.verdict = SnowballVerdict::ConfirmedSnowballRatchet;
  } else if (sig_circ && strong_amp) {
    rep.verdict = SnowballVerdict::TransientAmplifying;
  } else if (sig_circ) {
    rep.verdict = SnowballVerdict::OscillatoryNoRatchet;
  } else {
    rep.verdict = SnowballVerdict::ReversibleOrNull;
  }

  // 5. Lead time to irreversibility T_crit (finite_or_null-safe via std::optional).
  if (std::isfinite(cfg.damage_threshold)) {
    const double margin = cfg.damage_threshold - D.back();
    if (margin <= 0.0) {
      rep.already_irreversible = true;
      rep.has_finite_lead_time = true;
      rep.remaining_cycles_to_crit = 0.0;
      rep.time_to_irreversibility = 0.0;
    } else if (rep.n_loops > 0 && rep.mean_loop_damage_delta > 1e-12 &&
               rep.damage_rate_per_time > 1e-12) {
      rep.has_finite_lead_time = true;
      rep.remaining_cycles_to_crit = margin / rep.mean_loop_damage_delta;
      rep.time_to_irreversibility = margin / rep.damage_rate_per_time;
    } else if (rep.n_loops == 0 && rep.damage_rate_per_time > 1e-12) {
      rep.has_finite_lead_time = true;
      rep.time_to_irreversibility = margin / rep.damage_rate_per_time;
    }
  }

  return rep;
}

// ============================================================================
// 5. Early-Intervention Minimal Cycle-Cutting & Loop-Damping Optimizer
// ============================================================================

enum class InterventionFeasibility {
  NotEvaluated,
  AlreadyStable,
  FeasibleBeforeIrreversibility,
  InsufficientRunway,
  CannotStabilize
};

struct FeedbackEdgeSpec {
  int from = 0;
  int to = 0;
  double gain = 1.0;                  // multiplicative gain g_e
  double damage_weight = 0.0;         // additive damage 1-form weight omega_e
  double intervention_cost = 1.0;     // c_e > 0
  double damped_gain_factor = 0.0;    // multiplier on |g_e| when intervened (0 => full cut)
  double damped_damage_factor = 0.0;  // multiplier on omega_e when intervened (0 => full cut)
};

struct EarlyInterventionConfig {
  int n_vertices = 0;
  std::vector<FeedbackEdgeSpec> edges;
  double target_gain_threshold = 0.95;        // rho_target < 1
  double target_circulation_threshold = 0.0;  // C_target <= 0
  double intervention_time = -1.0;            // optional T_intervene >= 0
  double time_to_irreversibility = -1.0;      // optional T_crit >= 0
  int exact_subset_edge_limit = 14;
  int exact_johnson_vertex_limit = 12;
  int max_cycles = 512;
};

struct EdgeLeverageRecord {
  int edge_index = 0;
  int from = 0;
  int to = 0;
  double intervention_cost = 1.0;
  int total_cycle_participation = 0;
  int snowball_cycle_participation = 0;
  double cycle_gain_elasticity = 0.0;      // exact d log rho_max / d log |g_e|
  double total_excess_reduction = 0.0;     // sum of log-gain + circulation excess removed by this edge
  double damping_leverage_per_cost = 0.0;  // total_excess_reduction / cost
  bool selected_for_intervention = false;
};

struct EarlyInterventionReport {
  bool ok = true;
  bool used_exact_subset_search = false;
  bool all_cycles_stabilized = true;
  int n_cycles_total = 0;
  int n_snowball_cycles_before = 0;
  int n_snowball_cycles_after = 0;

  double max_cycle_gain_before = 0.0;
  double max_cycle_gain_after = 0.0;
  double max_circulation_before = 0.0;
  double max_circulation_after = 0.0;

  std::vector<EdgeLeverageRecord> ranked_edges;  // sorted descending by damping_leverage_per_cost
  std::vector<int> selected_edge_indices;        // chosen minimal-cost intervention schedule
  double total_intervention_cost = 0.0;
  double runway_margin = 0.0;                    // T_crit - T_intervene when both provided
  InterventionFeasibility feasibility = InterventionFeasibility::NotEvaluated;
};

inline EarlyInterventionReport plan_early_intervention(const EarlyInterventionConfig& cfg) {
  EarlyInterventionReport rep;
  if (cfg.n_vertices <= 0 || !std::isfinite(cfg.target_gain_threshold) ||
      cfg.target_gain_threshold <= 0.0 || !std::isfinite(cfg.target_circulation_threshold)) {
    rep.ok = false;
    return rep;
  }

  const int n = cfg.n_vertices;
  const std::size_t m = cfg.edges.size();
  std::vector<std::pair<int, int>> edge_pairs;
  edge_pairs.reserve(m);
  for (const auto& e : cfg.edges) {
    if (e.from < 0 || e.from >= n || e.to < 0 || e.to >= n || !std::isfinite(e.gain) ||
        !std::isfinite(e.damage_weight) || !std::isfinite(e.intervention_cost) ||
        e.intervention_cost <= 0.0 || !std::isfinite(e.damped_gain_factor) ||
        e.damped_gain_factor < 0.0 || !std::isfinite(e.damped_damage_factor) ||
        e.damped_damage_factor < 0.0) {
      rep.ok = false;
      return rep;
    }
    edge_pairs.push_back({e.from, e.to});
  }

  // Enumerate all directed elementary cycles (exact Johnson for |V| <= 12).
  std::vector<detail::RawCycle> raw_cycles;
  if (n <= std::max(1, cfg.exact_johnson_vertex_limit)) {
    detail::enumerate_johnson_cycles(n, edge_pairs, 0, cfg.max_cycles, raw_cycles);
  } else {
    detail::enumerate_fundamental_cycle_basis(n, edge_pairs, cfg.max_cycles, raw_cycles);
  }

  const std::size_t K = raw_cycles.size();
  rep.n_cycles_total = static_cast<int>(K);

  auto eval_state = [&](const std::vector<bool>& active,
                        double& rho_max_out,
                        double& circ_max_out,
                        int& n_snowball_out,
                        std::vector<double>* cycle_gains = nullptr,
                        std::vector<double>* cycle_circs = nullptr) {
    rho_max_out = 0.0;
    circ_max_out = (K == 0) ? 0.0 : -std::numeric_limits<double>::infinity();
    n_snowball_out = 0;
    if (cycle_gains) cycle_gains->assign(K, 0.0);
    if (cycle_circs) cycle_circs->assign(K, 0.0);

    for (std::size_t c = 0; c < K; ++c) {
      double g_prod = 1.0;
      double c_sum = 0.0;
      bool cycle_severed = false;
      for (std::size_t k = 0; k < raw_cycles[c].edge_indices.size(); ++k) {
        const std::size_t e_idx = static_cast<std::size_t>(raw_cycles[c].edge_indices[k]);
        const int sgn = raw_cycles[c].edge_signs[k];
        const auto& ed = cfg.edges[e_idx];
        const double g_eff = std::fabs(ed.gain) * (active[e_idx] ? ed.damped_gain_factor : 1.0);
        const double w_eff = ed.damage_weight * (active[e_idx] ? ed.damped_damage_factor : 1.0);
        if (g_eff <= 1e-15) {
          cycle_severed = true;
        }
        g_prod *= g_eff;
        c_sum += static_cast<double>(sgn) * w_eff;
      }
      if (cycle_severed) {
        g_prod = 0.0;
        c_sum = 0.0;
      }
      if (cycle_gains) (*cycle_gains)[c] = g_prod;
      if (cycle_circs) (*cycle_circs)[c] = c_sum;
      rho_max_out = std::max(rho_max_out, g_prod);
      circ_max_out = std::max(circ_max_out, c_sum);
      if (g_prod > cfg.target_gain_threshold + 1e-12 ||
          c_sum > cfg.target_circulation_threshold + 1e-12) {
        ++n_snowball_out;
      }
    }
    if (K == 0) circ_max_out = 0.0;
  };

  std::vector<bool> none_selected(m, false);
  std::vector<double> base_gains, base_circs;
  eval_state(none_selected, rep.max_cycle_gain_before, rep.max_circulation_before,
             rep.n_snowball_cycles_before, &base_gains, &base_circs);

  // Identify cycles achieving rho_max (within relative tol 1e-12) for exact elasticity d log rho_max / d log |g_e|.
  std::vector<bool> is_max_cycle(K, false);
  int n_max_cycles = 0;
  for (std::size_t c = 0; c < K; ++c) {
    if (rep.max_cycle_gain_before > 1e-15 &&
        base_gains[c] >= rep.max_cycle_gain_before * (1.0 - 1e-12)) {
      is_max_cycle[c] = true;
      ++n_max_cycles;
    }
  }

  auto total_excess = [&](const std::vector<bool>& sel) -> double {
    double ex = 0.0;
    for (std::size_t c = 0; c < K; ++c) {
      double g_prod = 1.0, c_sum = 0.0;
      bool cycle_severed = false;
      for (std::size_t k = 0; k < raw_cycles[c].edge_indices.size(); ++k) {
        const std::size_t e_idx = static_cast<std::size_t>(raw_cycles[c].edge_indices[k]);
        const int sgn = raw_cycles[c].edge_signs[k];
        const auto& ed = cfg.edges[e_idx];
        const double g_eff = std::fabs(ed.gain) * (sel[e_idx] ? ed.damped_gain_factor : 1.0);
        if (g_eff <= 1e-15) {
          cycle_severed = true;
        }
        g_prod *= g_eff;
        c_sum += static_cast<double>(sgn) * ed.damage_weight *
                 (sel[e_idx] ? ed.damped_damage_factor : 1.0);
      }
      if (cycle_severed) {
        g_prod = 0.0;
        c_sum = 0.0;
      }
      if (g_prod > cfg.target_gain_threshold) {
        ex += std::log(g_prod / cfg.target_gain_threshold);
      }
      if (c_sum > cfg.target_circulation_threshold) {
        ex += (c_sum - cfg.target_circulation_threshold);
      }
    }
    return ex;
  };

  const double base_excess = total_excess(none_selected);

  // Build per-edge leverage & elasticity statistics.
  std::vector<EdgeLeverageRecord> edge_stats(m);
  for (std::size_t e = 0; e < m; ++e) {
    edge_stats[e].edge_index = static_cast<int>(e);
    edge_stats[e].from = cfg.edges[e].from;
    edge_stats[e].to = cfg.edges[e].to;
    edge_stats[e].intervention_cost = cfg.edges[e].intervention_cost;
  }

  for (std::size_t c = 0; c < K; ++c) {
    const bool is_sb = (base_gains[c] > cfg.target_gain_threshold + 1e-12 ||
                        base_circs[c] > cfg.target_circulation_threshold + 1e-12);
    // Avoid double-counting an edge in the same cycle.
    std::vector<bool> seen(m, false);
    for (int e_i : raw_cycles[c].edge_indices) {
      const std::size_t e = static_cast<std::size_t>(e_i);
      if (seen[e]) continue;
      seen[e] = true;
      ++edge_stats[e].total_cycle_participation;
      if (is_sb) ++edge_stats[e].snowball_cycle_participation;
      if (is_max_cycle[c] && n_max_cycles > 0) {
        edge_stats[e].cycle_gain_elasticity += 1.0 / static_cast<double>(n_max_cycles);
      }
    }
  }

  for (std::size_t e = 0; e < m; ++e) {
    std::vector<bool> single(m, false);
    single[e] = true;
    const double reduced = std::max(0.0, base_excess - total_excess(single));
    edge_stats[e].total_excess_reduction = reduced;
    edge_stats[e].damping_leverage_per_cost = reduced / cfg.edges[e].intervention_cost;
  }

  // Solve minimal-cost edge damping / cycle-cutting intervention schedule.
  std::vector<bool> chosen(m, false);
  bool stabilized = (rep.n_snowball_cycles_before == 0);

  if (!stabilized && m > 0) {
    const int exact_lim = std::clamp(cfg.exact_subset_edge_limit, 0, 20);
    if (static_cast<int>(m) <= exact_lim) {
      rep.used_exact_subset_search = true;
      double best_cost = std::numeric_limits<double>::infinity();
      int best_count = static_cast<int>(m) + 1;
      double best_rho_after = std::numeric_limits<double>::infinity();
      std::uint64_t best_mask = 0;
      bool found_any = false;

      const std::uint64_t total_masks = 1ULL << m;
      std::vector<bool> cur_sel(m, false);
      for (std::uint64_t mask = 1ULL; mask < total_masks; ++mask) {
        double cost = 0.0;
        int cnt = 0;
        for (std::size_t e = 0; e < m; ++e) {
          const bool bit = ((mask >> e) & 1ULL) != 0ULL;
          cur_sel[e] = bit;
          if (bit) {
            cost += cfg.edges[e].intervention_cost;
            ++cnt;
          }
        }
        if (cost > best_cost + 1e-12) continue;

        double rho_a = 0.0, circ_a = 0.0;
        int sb_a = 0;
        eval_state(cur_sel, rho_a, circ_a, sb_a);
        if (sb_a == 0) {
          const bool better = (!found_any) ||
                              (cost < best_cost - 1e-12) ||
                              (std::fabs(cost - best_cost) <= 1e-12 && cnt < best_count) ||
                              (std::fabs(cost - best_cost) <= 1e-12 && cnt == best_count &&
                               rho_a < best_rho_after - 1e-12);
          if (better) {
            found_any = true;
            best_cost = cost;
            best_count = cnt;
            best_rho_after = rho_a;
            best_mask = mask;
          }
        }
      }

      if (found_any) {
        stabilized = true;
        for (std::size_t e = 0; e < m; ++e) {
          chosen[e] = ((best_mask >> e) & 1ULL) != 0ULL;
        }
      } else {
        // Not even intervening on all edges stabilizes all cycles; select all beneficial edges.
        chosen.assign(m, true);
      }
    } else {
      // Cost-weighted greedy selection + reverse-pruning pass for |E| > exact_subset_edge_limit.
      rep.used_exact_subset_search = false;
      double cur_ex = base_excess;
      while (cur_ex > 1e-12) {
        int best_e = -1;
        double best_score = 0.0;
        double best_next_ex = cur_ex;
        for (std::size_t e = 0; e < m; ++e) {
          if (chosen[e]) continue;
          chosen[e] = true;
          const double next_ex = total_excess(chosen);
          chosen[e] = false;
          const double gain = cur_ex - next_ex;
          if (gain > 1e-12) {
            const double score = gain / cfg.edges[e].intervention_cost;
            if (score > best_score) {
              best_score = score;
              best_e = static_cast<int>(e);
              best_next_ex = next_ex;
            }
          }
        }
        if (best_e < 0) break;
        chosen[static_cast<std::size_t>(best_e)] = true;
        cur_ex = best_next_ex;
      }

      // Reverse-prune any redundant edge in descending cost order.
      std::vector<int> sel_order;
      for (std::size_t e = 0; e < m; ++e) {
        if (chosen[e]) sel_order.push_back(static_cast<int>(e));
      }
      std::sort(sel_order.begin(), sel_order.end(), [&](int a, int b) {
        return cfg.edges[static_cast<std::size_t>(a)].intervention_cost >
               cfg.edges[static_cast<std::size_t>(b)].intervention_cost;
      });
      for (int e_i : sel_order) {
        chosen[static_cast<std::size_t>(e_i)] = false;
        double rho_t = 0.0, circ_t = 0.0;
        int sb_t = 0;
        eval_state(chosen, rho_t, circ_t, sb_t);
        if (sb_t > 0) {
          chosen[static_cast<std::size_t>(e_i)] = true;
        }
      }

      double rho_f = 0.0, circ_f = 0.0;
      int sb_f = 0;
      eval_state(chosen, rho_f, circ_f, sb_f);
      stabilized = (sb_f == 0);
    }
  }

  // Final metrics after applying selected intervention schedule.
  eval_state(chosen, rep.max_cycle_gain_after, rep.max_circulation_after,
             rep.n_snowball_cycles_after);
  rep.all_cycles_stabilized = stabilized;

  double tot_cost = 0.0;
  for (std::size_t e = 0; e < m; ++e) {
    edge_stats[e].selected_for_intervention = chosen[e];
    if (chosen[e]) {
      rep.selected_edge_indices.push_back(static_cast<int>(e));
      tot_cost += cfg.edges[e].intervention_cost;
    }
  }
  rep.total_intervention_cost = tot_cost;

  // Sort ranked_edges descending by damping_leverage_per_cost (deterministic tie-break).
  rep.ranked_edges = std::move(edge_stats);
  std::sort(rep.ranked_edges.begin(), rep.ranked_edges.end(),
            [](const EdgeLeverageRecord& a, const EdgeLeverageRecord& b) {
              if (std::fabs(a.damping_leverage_per_cost - b.damping_leverage_per_cost) > 1e-12) {
                return a.damping_leverage_per_cost > b.damping_leverage_per_cost;
              }
              if (a.snowball_cycle_participation != b.snowball_cycle_participation) {
                return a.snowball_cycle_participation > b.snowball_cycle_participation;
              }
              if (std::fabs(a.cycle_gain_elasticity - b.cycle_gain_elasticity) > 1e-12) {
                return a.cycle_gain_elasticity > b.cycle_gain_elasticity;
              }
              return a.edge_index < b.edge_index;
            });

  // Intervention runway feasibility classification.
  if (rep.n_snowball_cycles_before == 0) {
    rep.feasibility = InterventionFeasibility::AlreadyStable;
  } else if (!rep.all_cycles_stabilized) {
    rep.feasibility = InterventionFeasibility::CannotStabilize;
  } else if (std::isfinite(cfg.intervention_time) && cfg.intervention_time >= 0.0 &&
             std::isfinite(cfg.time_to_irreversibility) && cfg.time_to_irreversibility >= 0.0) {
    rep.runway_margin = cfg.time_to_irreversibility - cfg.intervention_time;
    rep.feasibility = (cfg.intervention_time < cfg.time_to_irreversibility)
                          ? InterventionFeasibility::FeasibleBeforeIrreversibility
                          : InterventionFeasibility::InsufficientRunway;
  } else {
    rep.feasibility = InterventionFeasibility::NotEvaluated;
  }

  return rep;
}

}  // namespace klimax::cycles
