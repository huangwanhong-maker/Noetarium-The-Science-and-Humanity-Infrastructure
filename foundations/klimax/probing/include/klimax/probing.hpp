// Field-Theoretic Multi-Scale Factor Decomposition and Controllable
// Perturbative Probing Engine (klimax::probing, ADR 0262).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Reuses calx::linalg::Matrix, calx::linalg::solve, calx::linalg::symmetric_eigen,
// and calx::linalg::expm for deterministic, backward-stable computations.
//
// Six pure mathematical subsystems:
//   (1) Multi-Field Schur-Complement Decimation & Mori-Zwanzig Memory Kernels
//   (2) Recursive Dyson Perturbative Expansion, Probe-Conditioned Fisher
//       Information, and Five-Axiom Ethical Perturbation Cone Gate (EP1-EP5)
//   (3) Fast-Slow GSPT, Non-Normal Kreiss/Henrici Amplification, Active-Probe
//       Collapse Limit, and Rate-Induced (R-Tipping) Ramp Probing
//   (4) Two-Tier Live-plus-Simulated Probing & Twin-Discrepancy Certificates
//   (5) Cellular 2-Complex Discrete Hodge Factor Probing & Gauge Holonomy
//   (6) Active-Probe Non-Identifiability Obstruction Diagnostics (O1-O5)

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/expm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace klimax::probing {

using Complex = std::complex<double>;

// ============================================================================
// Deterministic PRNG (SplitMix64 + xoshiro256**) & Complex Matrix Algebra
// ============================================================================

struct DeterministicRng {
  std::array<std::uint64_t, 4> s{};

  explicit DeterministicRng(std::uint64_t seed = 0x5EED20260262ULL) {
    std::uint64_t z = seed;
    for (std::size_t i = 0; i < 4; ++i) {
      z += 0x9E3779B97F4A7C15ULL;
      std::uint64_t t = z;
      t = (t ^ (t >> 30)) * 0xBF58476D1CE4E5B9ULL;
      t = (t ^ (t >> 27)) * 0x94D049BB133111EBULL;
      s[i] = t ^ (t >> 31);
    }
  }

  static std::uint64_t rotl(std::uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
  }

  std::uint64_t next_u64() {
    const std::uint64_t result = rotl(s[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl(s[3], 45);
    return result;
  }

  double uniform01() {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
  }

  double normal01() {
    double u1 = std::max(uniform01(), 1e-15);
    double u2 = uniform01();
    return std::sqrt(-2.0 * std::log(u1)) *
           std::cos(2.0 * std::numbers::pi * u2);
  }
};

struct CMatrix {
  std::size_t rows = 0;
  std::size_t cols = 0;
  std::vector<Complex> data;

  CMatrix() = default;
  CMatrix(std::size_t r, std::size_t c, Complex init = {0.0, 0.0})
      : rows(r), cols(c), data(r * c, init) {}

  Complex& operator()(std::size_t i, std::size_t j) {
    return data[i * cols + j];
  }
  Complex operator()(std::size_t i, std::size_t j) const {
    return data[i * cols + j];
  }

  static CMatrix identity(std::size_t n) {
    CMatrix m(n, n, {0.0, 0.0});
    for (std::size_t i = 0; i < n; ++i) m(i, i) = {1.0, 0.0};
    return m;
  }
};

inline CMatrix cmul(const CMatrix& A, const CMatrix& B) {
  CMatrix C(A.rows, B.cols, {0.0, 0.0});
  for (std::size_t i = 0; i < A.rows; ++i) {
    for (std::size_t k = 0; k < A.cols; ++k) {
      const Complex a = A(i, k);
      if (a == Complex{0.0, 0.0}) continue;
      for (std::size_t j = 0; j < B.cols; ++j) {
        C(i, j) += a * B(k, j);
      }
    }
  }
  return C;
}

inline CMatrix csub(const CMatrix& A, const CMatrix& B) {
  CMatrix C(A.rows, A.cols);
  for (std::size_t i = 0; i < A.data.size(); ++i) C.data[i] = A.data[i] - B.data[i];
  return C;
}

inline CMatrix cadd(const CMatrix& A, const CMatrix& B) {
  CMatrix C(A.rows, A.cols);
  for (std::size_t i = 0; i < A.data.size(); ++i) C.data[i] = A.data[i] + B.data[i];
  return C;
}

inline double cfrobenius(const CMatrix& A) {
  double s = 0.0;
  for (const auto& z : A.data) s += std::norm(z);
  return std::sqrt(s);
}

// Solve A * X = B via Gaussian elimination with partial pivoting over C.
inline CMatrix csolve(CMatrix A, CMatrix B, bool* singular_out = nullptr) {
  const std::size_t n = A.rows;
  if (singular_out) *singular_out = false;
  for (std::size_t c = 0; c < n; ++c) {
    std::size_t piv = c;
    double best = std::abs(A(c, c));
    for (std::size_t r = c + 1; r < n; ++r) {
      double v = std::abs(A(r, c));
      if (v > best) {
        best = v;
        piv = r;
      }
    }
    if (best < 1e-14 || !std::isfinite(best)) {
      if (singular_out) *singular_out = true;
      return CMatrix(n, B.cols, {0.0, 0.0});
    }
    if (piv != c) {
      for (std::size_t j = c; j < n; ++j) std::swap(A(c, j), A(piv, j));
      for (std::size_t j = 0; j < B.cols; ++j) std::swap(B(c, j), B(piv, j));
    }
    const Complex diag = A(c, c);
    for (std::size_t r = c + 1; r < n; ++r) {
      const Complex factor = A(r, c) / diag;
      if (factor == Complex{0.0, 0.0}) continue;
      for (std::size_t j = c + 1; j < n; ++j) A(r, j) -= factor * A(c, j);
      for (std::size_t j = 0; j < B.cols; ++j) B(r, j) -= factor * B(c, j);
    }
  }
  CMatrix X(n, B.cols, {0.0, 0.0});
  for (std::size_t ii = n; ii-- > 0;) {
    for (std::size_t j = 0; j < B.cols; ++j) {
      Complex sum = B(ii, j);
      for (std::size_t k = ii + 1; k < n; ++k) sum -= A(ii, k) * X(k, j);
      X(ii, j) = sum / A(ii, ii);
    }
  }
  return X;
}

inline CMatrix cinverse(const CMatrix& A, bool* singular_out = nullptr) {
  return csolve(A, CMatrix::identity(A.rows), singular_out);
}

inline std::vector<double> rsolve(calx::linalg::Matrix A,
                                  const std::vector<double>& b,
                                  bool* singular_out = nullptr) {
  const std::size_t n = A.n;
  if (singular_out) *singular_out = false;
  calx::linalg::Matrix B(n);
  for (std::size_t i = 0; i < n; ++i) B(i, 0) = b[i];
  std::vector<double> x(n, 0.0);
  // Gaussian elimination with partial pivoting
  std::vector<double> rhs = b;
  for (std::size_t c = 0; c < n; ++c) {
    std::size_t piv = c;
    double best = std::fabs(A(c, c));
    for (std::size_t r = c + 1; r < n; ++r) {
      double v = std::fabs(A(r, c));
      if (v > best) {
        best = v;
        piv = r;
      }
    }
    if (best < 1e-14 || !std::isfinite(best)) {
      if (singular_out) *singular_out = true;
      return x;
    }
    if (piv != c) {
      for (std::size_t j = c; j < n; ++j) std::swap(A(c, j), A(piv, j));
      std::swap(rhs[c], rhs[piv]);
    }
    for (std::size_t r = c + 1; r < n; ++r) {
      double f = A(r, c) / A(c, c);
      for (std::size_t j = c + 1; j < n; ++j) A(r, j) -= f * A(c, j);
      rhs[r] -= f * rhs[c];
    }
  }
  for (std::size_t ii = n; ii-- > 0;) {
    double s = rhs[ii];
    for (std::size_t k = ii + 1; k < n; ++k) s -= A(ii, k) * x[k];
    x[ii] = s / A(ii, ii);
  }
  return x;
}

inline calx::linalg::Matrix mat_transpose(const calx::linalg::Matrix& A) {
  calx::linalg::Matrix T(A.n);
  for (std::size_t i = 0; i < A.n; ++i)
    for (std::size_t j = 0; j < A.n; ++j) T(i, j) = A(j, i);
  return T;
}

inline double spectral_norm_real(const calx::linalg::Matrix& A) {
  if (A.n == 0) return 0.0;
  calx::linalg::Matrix AtA = mat_transpose(A) * A;
  auto eig = calx::linalg::symmetric_eigen(AtA);
  double max_ev = 0.0;
  for (double v : eig.values) max_ev = std::max(max_ev, v);
  return std::sqrt(std::max(0.0, max_ev));
}

inline double spectral_norm_complex(const CMatrix& A) {
  const std::size_t n = A.rows;
  if (n == 0) return 0.0;
  // Embed Hermitian A^H A into 2n x 2n real symmetric block [[Re, -Im], [Im, Re]]
  CMatrix AhA(n, n, {0.0, 0.0});
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      Complex s{0.0, 0.0};
      for (std::size_t k = 0; k < n; ++k) s += std::conj(A(k, i)) * A(k, j);
      AhA(i, j) = s;
    }
  }
  calx::linalg::Matrix R(2 * n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      double re = AhA(i, j).real();
      double im = AhA(i, j).imag();
      R(i, j) = re;
      R(i, n + j) = -im;
      R(n + i, j) = im;
      R(n + i, n + j) = re;
    }
  }
  auto eig = calx::linalg::symmetric_eigen(R);
  double max_ev = 0.0;
  for (double v : eig.values) max_ev = std::max(max_ev, v);
  return std::sqrt(std::max(0.0, max_ev));
}

// ============================================================================
// (1) Multi-Field Schur-Complement Decimation & Mori-Zwanzig Memory Kernels
// ============================================================================
//
// Dynamics: E * dPhi/dt = -M * Phi + J(t), where Phi = [Phi_S; Phi_F].
// In frequency domain (e^{-i omega t}):
//   H(omega) = (-i * omega) * E + M  (retarded causal sign: poles in LHP Im(omega) < 0)
//   H_eff(omega) = H_SS(omega) - M_SF * H_FF(omega)^{-1} * M_FS
//   chi_R(omega) = H_eff(omega)^{-1}
// Time-domain Mori-Zwanzig memory kernel (t >= 0):
//   E_S dPhi_S/dt = -M_SS Phi_S(t) + \int_0^t K_MZ(t - s) Phi_S(s) ds + J_S(t)
//   K_MZ(tau) = M_SF * exp(-tau * E_F^{-1} M_FF) * E_F^{-1} * M_FS.
// Note that Laplace/Fourier transform of (-K_MZ) equals -M_SF * (-i*omega*E_F + M_FF)^{-1} * M_FS!

struct MultiFieldModel {
  std::size_t n_slow = 0;
  std::size_t n_fast = 0;
  std::vector<double> tau_slow;   // diagonal timescale inertia E_S (> 0)
  std::vector<double> tau_fast;   // diagonal timescale inertia E_F (> 0)
  calx::linalg::Matrix M_SS;      // n_slow x n_slow bare observable couplings
  std::vector<double> M_SF;       // n_slow x n_fast row-major
  std::vector<double> M_FS;       // n_fast x n_slow row-major
  calx::linalg::Matrix M_FF;      // n_fast x n_fast latent/fast generator
};

struct SchurFrequencyPoint {
  double omega = 0.0;
  CMatrix H_eff;                  // n_slow x n_slow
  CMatrix mediated_delta;         // -M_SF * H_FF(omega)^{-1} * M_FS
  CMatrix chi_R;                  // H_eff(omega)^{-1}
  double mediated_to_bare_ratio = 0.0;
  bool singular = false;
};

struct MoriZwanzigKernelPoint {
  double lag = 0.0;
  calx::linalg::Matrix K;         // n_slow x n_slow
  double frobenius_norm = 0.0;
};

inline SchurFrequencyPoint evaluate_schur_frequency(const MultiFieldModel& m,
                                                    double omega) {
  SchurFrequencyPoint out;
  out.omega = omega;
  const std::size_t ns = m.n_slow;
  const std::size_t nf = m.n_fast;

  CMatrix H_SS(ns, ns, {0.0, 0.0});
  for (std::size_t i = 0; i < ns; ++i) {
    for (std::size_t j = 0; j < ns; ++j) {
      H_SS(i, j) = {m.M_SS(i, j), 0.0};
    }
    H_SS(i, i) += Complex{0.0, -omega * m.tau_slow[i]};
  }

  if (nf == 0) {
    out.H_eff = H_SS;
    out.mediated_delta = CMatrix(ns, ns, {0.0, 0.0});
    out.chi_R = cinverse(H_SS, &out.singular);
    out.mediated_to_bare_ratio = 0.0;
    return out;
  }

  CMatrix H_FF(nf, nf, {0.0, 0.0});
  for (std::size_t i = 0; i < nf; ++i) {
    for (std::size_t j = 0; j < nf; ++j) {
      H_FF(i, j) = {m.M_FF(i, j), 0.0};
    }
    H_FF(i, i) += Complex{0.0, -omega * m.tau_fast[i]};
  }

  CMatrix MSF(ns, nf, {0.0, 0.0});
  for (std::size_t i = 0; i < ns; ++i)
    for (std::size_t j = 0; j < nf; ++j) MSF(i, j) = {m.M_SF[i * nf + j], 0.0};

  CMatrix MFS(nf, ns, {0.0, 0.0});
  for (std::size_t i = 0; i < nf; ++i)
    for (std::size_t j = 0; j < ns; ++j) MFS(i, j) = {m.M_FS[i * ns + j], 0.0};

  bool sing_ff = false;
  CMatrix Z = csolve(H_FF, MFS, &sing_ff);
  CMatrix prod = cmul(MSF, Z);
  out.mediated_delta = CMatrix(ns, ns, {0.0, 0.0});
  for (std::size_t i = 0; i < prod.data.size(); ++i) {
    out.mediated_delta.data[i] = -prod.data[i];
  }
  out.H_eff = cadd(H_SS, out.mediated_delta);
  bool sing_eff = false;
  out.chi_R = cinverse(out.H_eff, &sing_eff);
  out.singular = sing_ff || sing_eff;

  double bare_norm = 0.0;
  for (std::size_t i = 0; i < ns; ++i)
    for (std::size_t j = 0; j < ns; ++j) bare_norm += m.M_SS(i, j) * m.M_SS(i, j);
  bare_norm = std::sqrt(bare_norm);
  out.mediated_to_bare_ratio =
      (bare_norm > 1e-14) ? (cfrobenius(out.mediated_delta) / bare_norm) : 0.0;
  return out;
}

inline std::vector<MoriZwanzigKernelPoint> evaluate_mori_zwanzig_kernel(
    const MultiFieldModel& m, const std::vector<double>& lags) {
  std::vector<MoriZwanzigKernelPoint> res;
  res.reserve(lags.size());
  const std::size_t ns = m.n_slow;
  const std::size_t nf = m.n_fast;
  calx::linalg::Matrix A_F(nf);
  for (std::size_t i = 0; i < nf; ++i) {
    double inv_t = 1.0 / std::max(m.tau_fast[i], 1e-15);
    for (std::size_t j = 0; j < nf; ++j) A_F(i, j) = -inv_t * m.M_FF(i, j);
  }
  for (double lag : lags) {
    MoriZwanzigKernelPoint pt;
    pt.lag = lag;
    pt.K = calx::linalg::Matrix(ns);
    if (nf > 0 && lag >= 0.0) {
      calx::linalg::Matrix scaled = lag * A_F;
      calx::linalg::Matrix E_lag = calx::linalg::expm(scaled);
      // K = M_SF * E_lag * diag(1/tau_fast) * M_FS
      for (std::size_t i = 0; i < ns; ++i) {
        for (std::size_t j = 0; j < ns; ++j) {
          double acc = 0.0;
          for (std::size_t a = 0; a < nf; ++a) {
            double msf = m.M_SF[i * nf + a];
            if (msf == 0.0) continue;
            for (std::size_t b = 0; b < nf; ++b) {
              double inv_tb = 1.0 / std::max(m.tau_fast[b], 1e-15);
              acc += msf * E_lag(a, b) * inv_tb * m.M_FS[b * ns + j];
            }
          }
          pt.K(i, j) = acc;
        }
      }
    }
    double fn = 0.0;
    for (double v : pt.K.a) fn += v * v;
    pt.frobenius_norm = std::sqrt(fn);
    res.push_back(std::move(pt));
  }
  return res;
}

// High-frequency bare-coupling separation:
// As omega -> infinity, Re[chi_R(omega)^{-1}] -> M_SS while mediated_delta -> O(omega^{-2}).
// Also Im[chi_R(omega)^{-1}] / (-omega) -> diag(tau_slow).
struct BareMediatedSeparation {
  calx::linalg::Matrix recovered_M_SS;
  calx::linalg::Matrix recovered_static_M_eff;
  calx::linalg::Matrix recovered_static_mediated;
  std::vector<double> recovered_tau_slow;
  double bare_max_abs_err = 0.0;
  double mediated_max_abs_err = 0.0;
  double static_confounding_error = 0.0;
};

inline BareMediatedSeparation separate_bare_and_mediated_from_probes(
    const MultiFieldModel& m, double omega_low, double omega_high) {
  BareMediatedSeparation out;
  const std::size_t ns = m.n_slow;
  out.recovered_M_SS = calx::linalg::Matrix(ns);
  out.recovered_static_M_eff = calx::linalg::Matrix(ns);
  out.recovered_static_mediated = calx::linalg::Matrix(ns);
  out.recovered_tau_slow.assign(ns, 0.0);

  const auto p_low = evaluate_schur_frequency(m, omega_low);
  const auto p_hi = evaluate_schur_frequency(m, omega_high);
  bool s1 = false, s2 = false;
  const CMatrix H_low = cinverse(p_low.chi_R, &s1);
  const CMatrix H_hi = cinverse(p_hi.chi_R, &s2);

  for (std::size_t i = 0; i < ns; ++i) {
    out.recovered_tau_slow[i] = -H_hi(i, i).imag() / std::max(omega_high, 1e-12);
    for (std::size_t j = 0; j < ns; ++j) {
      out.recovered_M_SS(i, j) = H_hi(i, j).real();
      out.recovered_static_M_eff(i, j) = H_low(i, j).real();
      out.recovered_static_mediated(i, j) =
          out.recovered_static_M_eff(i, j) - out.recovered_M_SS(i, j);
      out.bare_max_abs_err = std::max(
          out.bare_max_abs_err,
          std::fabs(out.recovered_M_SS(i, j) - m.M_SS(i, j)));
      out.mediated_max_abs_err = std::max(
          out.mediated_max_abs_err,
          std::fabs(out.recovered_static_mediated(i, j) -
                    p_low.mediated_delta(i, j).real()));
      out.static_confounding_error = std::max(
          out.static_confounding_error,
          std::fabs(out.recovered_static_M_eff(i, j) - m.M_SS(i, j)));
    }
  }
  return out;
}

// ============================================================================
// (2) Recursive Dyson Expansion, Fisher Information & Ethical Cone Gate (EP1-EP5)
// ============================================================================
//
// Stationary equation for nonlinear multi-field effective action:
//   H_S * Phi + (1/2) * (lambda3 .* Phi.^2) + (1/6) * (lambda4 .* Phi.^3) = eps * dJ
// Perturbative Dyson series: Phi = eps*Phi1 + eps^2*Phi2 + eps^3*Phi3 + O(eps^4):
//   H_S * Phi1 = dJ
//   H_S * Phi2 = -(1/2) * (lambda3 .* Phi1.^2)
//   H_S * Phi3 = -(lambda3 .* Phi1 .* Phi2) - (1/6) * (lambda4 .* Phi1.^3)

struct DysonExpansionReport {
  std::vector<double> phi1;
  std::vector<double> phi2;
  std::vector<double> phi3;
  std::vector<double> pade_1_1;
  std::vector<double> pade_2_1;
  std::vector<double> exact_newton;
  double lambda_min = 0.0;
  double r_pert_cubic = 0.0;
  double linear_err = 0.0;
  double dyson3_err = 0.0;
  double pade21_err = 0.0;
  bool newton_converged = false;
};

inline DysonExpansionReport compute_dyson_expansion(
    const calx::linalg::Matrix& H_S, const std::vector<double>& lambda3,
    const std::vector<double>& lambda4, const std::vector<double>& dJ,
    double eps) {
  DysonExpansionReport out;
  const std::size_t n = H_S.n;
  out.phi1 = rsolve(H_S, dJ);

  std::vector<double> rhs2(n, 0.0);
  for (std::size_t i = 0; i < n; ++i)
    rhs2[i] = -0.5 * lambda3[i] * out.phi1[i] * out.phi1[i];
  out.phi2 = rsolve(H_S, rhs2);

  std::vector<double> rhs3(n, 0.0);
  for (std::size_t i = 0; i < n; ++i)
    rhs3[i] = -lambda3[i] * out.phi1[i] * out.phi2[i] -
              (1.0 / 6.0) * lambda4[i] * out.phi1[i] * out.phi1[i] * out.phi1[i];
  out.phi3 = rsolve(H_S, rhs3);

  out.pade_1_1.assign(n, 0.0);
  out.pade_2_1.assign(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    double c1 = out.phi1[i], c2 = out.phi2[i], c3 = out.phi3[i];
    if (std::fabs(c1) > 1e-14 && std::fabs(c1 - eps * c2) > 1e-14) {
      out.pade_1_1[i] = (eps * c1 * c1) / (c1 - eps * c2);
    } else {
      out.pade_1_1[i] = eps * c1 + eps * eps * c2;
    }
    if (std::fabs(c2) > 1e-14 && std::fabs(c2 - eps * c3) > 1e-14) {
      double b1 = -c3 / c2;
      double a1 = c1;
      double a2 = c2 + c1 * b1;
      out.pade_2_1[i] = (eps * a1 + eps * eps * a2) / (1.0 + eps * b1);
    } else {
      out.pade_2_1[i] = eps * c1 + eps * eps * c2 + eps * eps * eps * c3;
    }
  }

  // Symmetric part smallest eigenvalue and safe cubic convergence radius
  calx::linalg::Matrix sym(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) sym(i, j) = 0.5 * (H_S(i, j) + H_S(j, i));
  auto eig = calx::linalg::symmetric_eigen(sym);
  out.lambda_min = eig.values.empty() ? 0.0 : eig.values.front();

  double l3_max = 0.0;
  for (double v : lambda3) l3_max = std::max(l3_max, std::fabs(v));
  if (out.lambda_min > 0.0 && l3_max > 1e-15) {
    // 1D normal form H*x + (1/2)*l3*x^2 = J => fold at |J_c| = H^2 / (2*|l3|)
    // Cubic-quartic effective radius: 2 * lambda_min^(3/2) / (3 * sqrt(3 * lambda_eff))
    out.r_pert_cubic =
        (2.0 * std::pow(out.lambda_min, 1.5)) / (3.0 * std::sqrt(3.0 * l3_max));
  }

  // Exact nonlinear Newton-Raphson solution starting from eps * phi1
  std::vector<double> x(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) x[i] = eps * out.phi1[i];
  for (int iter = 0; iter < 60; ++iter) {
    std::vector<double> F(n, 0.0);
    calx::linalg::Matrix J(n);
    for (std::size_t i = 0; i < n; ++i) {
      double s = 0.0;
      for (std::size_t j = 0; j < n; ++j) {
        s += H_S(i, j) * x[j];
        J(i, j) = H_S(i, j);
      }
      F[i] = s + 0.5 * lambda3[i] * x[i] * x[i] +
             (1.0 / 6.0) * lambda4[i] * x[i] * x[i] * x[i] - eps * dJ[i];
      J(i, i) += lambda3[i] * x[i] + 0.5 * lambda4[i] * x[i] * x[i];
    }
    double normF = 0.0;
    for (double v : F) normF += v * v;
    if (std::sqrt(normF) < 1e-13) {
      out.newton_converged = true;
      break;
    }
    bool sing = false;
    auto dx = rsolve(J, F, &sing);
    if (sing) break;
    for (std::size_t i = 0; i < n; ++i) x[i] -= dx[i];
  }
  out.exact_newton = x;

  double e1 = 0.0, e3 = 0.0, ep = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    double y1 = eps * out.phi1[i];
    double y3 = y1 + eps * eps * out.phi2[i] + eps * eps * eps * out.phi3[i];
    e1 += (y1 - x[i]) * (y1 - x[i]);
    e3 += (y3 - x[i]) * (y3 - x[i]);
    ep += (out.pade_2_1[i] - x[i]) * (out.pade_2_1[i] - x[i]);
  }
  out.linear_err = std::sqrt(e1);
  out.dyson3_err = std::sqrt(e3);
  out.pade21_err = std::sqrt(ep);
  return out;
}

// Probe-Conditioned Fisher Information Matrix Analysis
struct FisherReport {
  calx::linalg::Matrix fim;
  std::vector<double> eigenvalues;  // ascending
  int numerical_rank = 0;
  double lambda_min = 0.0;
  double lambda_max = 0.0;
  double condition_number = 0.0;
  double participation_ratio = 0.0;
  std::vector<double> cramer_rao_std;
  bool full_rank = false;
};

// Rows of J_obs are observation sensitivities d(y_k)/d(theta_p) (dim: n_obs x n_params).
inline FisherReport analyze_probe_fisher(
    const std::vector<std::vector<double>>& J_obs, double sigma_obs,
    double rank_tol = 1e-9) {
  FisherReport out;
  if (J_obs.empty() || J_obs[0].empty()) return out;
  const std::size_t p = J_obs[0].size();
  const double inv_var = 1.0 / std::max(sigma_obs * sigma_obs, 1e-24);
  calx::linalg::Matrix F(p);
  for (const auto& row : J_obs) {
    for (std::size_t i = 0; i < p; ++i) {
      for (std::size_t j = 0; j < p; ++j) {
        F(i, j) += inv_var * row[i] * row[j];
      }
    }
  }
  out.fim = F;
  auto eig = calx::linalg::symmetric_eigen(F);
  out.eigenvalues = eig.values;
  out.lambda_min = eig.values.front();
  out.lambda_max = eig.values.back();
  double tr = 0.0, tr2 = 0.0;
  const double thresh = rank_tol * std::max(1.0, out.lambda_max);
  for (double ev : eig.values) {
    double c = std::max(0.0, ev);
    tr += c;
    tr2 += c * c;
    if (c > thresh) ++out.numerical_rank;
  }
  out.full_rank = (out.numerical_rank == static_cast<int>(p));
  out.participation_ratio = (tr2 > 1e-30) ? (tr * tr / tr2) : 0.0;
  out.condition_number =
      (out.lambda_min > thresh)
          ? (out.lambda_max / out.lambda_min)
          : std::numeric_limits<double>::infinity();
  out.cramer_rao_std.assign(p, std::numeric_limits<double>::infinity());
  if (out.full_rank) {
    calx::linalg::Matrix I = calx::linalg::Matrix::identity(p);
    calx::linalg::Matrix Finv = calx::linalg::solve(F, I);
    for (std::size_t i = 0; i < p; ++i) {
      out.cramer_rao_std[i] = std::sqrt(std::max(0.0, Finv(i, i)));
    }
  }
  return out;
}

// Five-Axiom Ethical Perturbation Cone Gate (EP1-EP5)
struct EthicalConeSpec {
  double t_now = 0.0;
  double survival_floor = 0.25;
  double eta_safe = 0.25;
  double r_pert_safe = 0.50;
  double max_horizon_duration = 10.0;
  double min_audit_floor = 0.02;
};

struct ProbeProposal {
  double t_apply = 0.0;            // EP1: must satisfy t_apply >= t_now (anti-hindsight)
  double predicted_min_state = 0.5; // EP2: must satisfy >= survival_floor
  double amplitude_eps = 0.05;     // EP3: must satisfy 0 <= eps <= eta_safe * r_pert_safe
  double duration = 1.0;           // EP4: bounded scope <= max_horizon_duration
  bool informed_scope = true;      // EP4: explicit scope consent
  double audit_probe_fraction = 0.05; // EP5: non-self-suppressing audit floor >= min_audit_floor
};

struct EthicalConeVerdict {
  bool admitted = false;
  bool ep1_anti_hindsight = false;
  bool ep2_survival_floor = false;
  bool ep3_adiabatic_reversibility = false;
  bool ep4_bounded_informed_scope = false;
  bool ep5_non_self_suppressing_audit = false;
};

inline EthicalConeVerdict check_ethical_perturbation_cone(
    const EthicalConeSpec& spec, const ProbeProposal& p) {
  EthicalConeVerdict v;
  v.ep1_anti_hindsight = std::isfinite(p.t_apply) && (p.t_apply >= spec.t_now);
  v.ep2_survival_floor =
      std::isfinite(p.predicted_min_state) &&
      (p.predicted_min_state >= spec.survival_floor);
  v.ep3_adiabatic_reversibility =
      std::isfinite(p.amplitude_eps) && (p.amplitude_eps >= 0.0) &&
      (p.amplitude_eps <= spec.eta_safe * spec.r_pert_safe + 1e-12);
  v.ep4_bounded_informed_scope =
      p.informed_scope && std::isfinite(p.duration) && (p.duration > 0.0) &&
      (p.duration <= spec.max_horizon_duration);
  v.ep5_non_self_suppressing_audit =
      std::isfinite(p.audit_probe_fraction) &&
      (p.audit_probe_fraction >= spec.min_audit_floor);
  v.admitted = v.ep1_anti_hindsight && v.ep2_survival_floor &&
               v.ep3_adiabatic_reversibility &&
               v.ep4_bounded_informed_scope &&
               v.ep5_non_self_suppressing_audit;
  return v;
}

// ============================================================================
// (3) Fast-Slow GSPT, Non-Normal Kreiss Amplification & Active-Probe Collapse
// ============================================================================

struct NonNormalProbeReport {
  double max_transient_gain = 1.0;    // max_{t>=0} ||exp(t A)||_2
  double t_peak = 0.0;
  double kreiss_lower_bound = 1.0;    // max_{Re(z)>0} Re(z) ||(zI - A)^{-1}||_2
  double henrici_departure = 0.0;     // sqrt(||A||_F^2 - sum |lambda_i|^2) for 2x2 or upper bound
  double spectral_abscissa = 0.0;
};

inline NonNormalProbeReport analyze_non_normal_amplification(
    const calx::linalg::Matrix& A, double t_max, int n_time_steps,
    const std::vector<double>& sigma_grid,
    const std::vector<double>& omega_grid) {
  NonNormalProbeReport out;
  const std::size_t n = A.n;
  out.max_transient_gain = 1.0;
  out.t_peak = 0.0;
  for (int k = 1; k <= n_time_steps; ++k) {
    double t = t_max * static_cast<double>(k) / static_cast<double>(n_time_steps);
    calx::linalg::Matrix E = calx::linalg::expm(t * A);
    double g = spectral_norm_real(E);
    if (g > out.max_transient_gain) {
      out.max_transient_gain = g;
      out.t_peak = t;
    }
  }

  // Kreiss lower bound over sampled right-half-plane grid z = sigma + i*omega
  out.kreiss_lower_bound = 1.0;
  for (double sig : sigma_grid) {
    if (sig <= 0.0) continue;
    for (double om : omega_grid) {
      CMatrix zI_minus_A(n, n, {0.0, 0.0});
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
          zI_minus_A(i, j) = {-A(i, j), 0.0};
        }
        zI_minus_A(i, i) += Complex{sig, om};
      }
      bool sing = false;
      CMatrix R = cinverse(zI_minus_A, &sing);
      if (!sing) {
        double val = sig * spectral_norm_complex(R);
        out.kreiss_lower_bound = std::max(out.kreiss_lower_bound, val);
      }
    }
  }

  // Exact Henrici departure & spectral abscissa for 2x2; Frobenius-asymmetry proxy for n > 2
  double frob2 = 0.0;
  for (double v : A.a) frob2 += v * v;
  if (n == 2) {
    double tr = A(0, 0) + A(1, 1);
    double det = A(0, 0) * A(1, 1) - A(0, 1) * A(1, 0);
    double disc = tr * tr - 4.0 * det;
    double sum_abs_ev2 = 0.0;
    if (disc >= 0.0) {
      double s = std::sqrt(disc);
      double l1 = 0.5 * (tr + s);
      double l2 = 0.5 * (tr - s);
      sum_abs_ev2 = l1 * l1 + l2 * l2;
      out.spectral_abscissa = std::max(l1, l2);
    } else {
      double re = 0.5 * tr;
      double im = 0.5 * std::sqrt(-disc);
      sum_abs_ev2 = 2.0 * (re * re + im * im);
      out.spectral_abscissa = re;
    }
    out.henrici_departure = std::sqrt(std::max(0.0, frob2 - sum_abs_ev2));
  } else {
    // Symmetric-part max eigenvalue as real-part upper bound; commutator norm for non-normality
    calx::linalg::Matrix sym(n);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) sym(i, j) = 0.5 * (A(i, j) + A(j, i));
    auto eig = calx::linalg::symmetric_eigen(sym);
    out.spectral_abscissa = eig.values.empty() ? 0.0 : eig.values.back();
    calx::linalg::Matrix At = mat_transpose(A);
    calx::linalg::Matrix comm = At * A - A * At;
    double c2 = 0.0;
    for (double v : comm.a) c2 += v * v;
    out.henrici_departure = std::pow(c2, 0.25);
  }
  return out;
}

// Active-Probe Collapse Limit near a fold bifurcation:
// Potential V'(x) = lambda_min * x + lambda_eff * x^2  (or cubic fold normal form)
// Safe perturbative radius: r_pert = 2 * lambda_min^(3/2) / (3 * sqrt(3 * lambda_eff))
// Linear susceptibility:    chi = 1 / lambda_min
// Safe live probe amplitude: eps_max = eta_safe * r_pert
// Maximum safe live signal:  eps_max * chi = (2 * eta_safe / (3 * sqrt(3 * lambda_eff))) * sqrt(lambda_min)
struct ActiveCollapsePoint {
  double lambda_min = 0.0;
  double r_pert = 0.0;
  double chi_linear = 0.0;
  double eps_max_safe = 0.0;
  double max_safe_signal = 0.0;
  double max_safe_snr = 0.0;
  bool below_detection_floor = false;
};

inline ActiveCollapsePoint evaluate_active_collapse_limit(
    double lambda_min, double lambda_eff, double eta_safe, double sigma_obs,
    double snr_floor = 2.0) {
  ActiveCollapsePoint pt;
  pt.lambda_min = std::max(lambda_min, 1e-12);
  pt.r_pert = (2.0 * std::pow(pt.lambda_min, 1.5)) /
              (3.0 * std::sqrt(3.0 * std::max(lambda_eff, 1e-15)));
  pt.chi_linear = 1.0 / pt.lambda_min;
  pt.eps_max_safe = eta_safe * pt.r_pert;
  pt.max_safe_signal = pt.eps_max_safe * pt.chi_linear;
  pt.max_safe_snr = pt.max_safe_signal / std::max(sigma_obs, 1e-15);
  pt.below_detection_floor = (pt.max_safe_snr < snr_floor);
  return pt;
}

// Rate-Induced Tipping (R-Tipping) Ramp Probing:
// dx/dt = -(x - r*t) * (1 - ((x - r*t)/w)^2)  [moving double-well with stable core |x - r*t| < w]
// Moving-frame variable u = x - r*t satisfies: du/dt = -u + u^3/w^2 - r.
// Fold in moving frame occurs when max_{u in (-w, w)} (-u + u^3/w^2) = r,
// attained at u* = -w/sqrt(3) with exact critical ramp rate r_crit = 2*w / (3*sqrt(3))!
// Zero static eigenvalue crossing occurs for any frozen parameter position!
struct RTippingProbeResult {
  double ramp_rate = 0.0;
  double r_crit_exact = 0.0;
  double max_tracking_lag = 0.0;
  bool tipped = false;
};

inline RTippingProbeResult simulate_rtipping_ramp_probe(
    double ramp_rate, double basin_half_width, double t_end = 40.0,
    double dt = 0.005) {
  RTippingProbeResult out;
  out.ramp_rate = ramp_rate;
  out.r_crit_exact = (2.0 * basin_half_width) / (3.0 * std::sqrt(3.0));
  double u = 0.0;
  const int steps = static_cast<int>(t_end / dt);
  const double inv_w2 = 1.0 / (basin_half_width * basin_half_width);
  for (int k = 0; k < steps; ++k) {
    auto f = [&](double y) { return -y + y * y * y * inv_w2 - ramp_rate; };
    double k1 = f(u);
    double k2 = f(u + 0.5 * dt * k1);
    double k3 = f(u + 0.5 * dt * k2);
    double k4 = f(u + dt * k3);
    u += (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    out.max_tracking_lag = std::max(out.max_tracking_lag, std::fabs(u));
    if (std::fabs(u) > 5.0 * basin_half_width || !std::isfinite(u)) {
      out.tipped = true;
      break;
    }
  }
  return out;
}

// ============================================================================
// (4) Two-Tier Live-plus-Simulated Probing & Twin-Discrepancy Certificates
// ============================================================================

enum class TwinCertificateStatus {
  CertifiedInCone,
  CertifiedSimulatedExtrapolation,
  StopActRegardingRestraint
};

struct TwinDiscrepancyCertificate {
  double live_calibration_bound = 0.0;     // C_cal * ||theta_hat - theta||
  double mori_zwanzig_closure_bound = 0.0; // C_MZ * (eps_scale) * ||M_SF||*||M_FS|| / gamma_F^2
  double higher_order_remainder = 0.0;     // C_nl * (A_sim / r_pert)^3
  double total_certified_bound = 0.0;
  double empirical_discrepancy = 0.0;
  bool bound_valid = false;
  TwinCertificateStatus status = TwinCertificateStatus::StopActRegardingRestraint;
};

inline TwinDiscrepancyCertificate certify_twin_discrepancy(
    double live_calibration_bound, double mori_zwanzig_closure_bound,
    double higher_order_remainder, double empirical_discrepancy,
    double tolerance_budget, bool inside_ethical_cone) {
  TwinDiscrepancyCertificate cert;
  cert.live_calibration_bound = std::max(0.0, live_calibration_bound);
  cert.mori_zwanzig_closure_bound = std::max(0.0, mori_zwanzig_closure_bound);
  cert.higher_order_remainder = std::max(0.0, higher_order_remainder);
  cert.total_certified_bound = cert.live_calibration_bound +
                               cert.mori_zwanzig_closure_bound +
                               cert.higher_order_remainder;
  cert.empirical_discrepancy = std::max(0.0, empirical_discrepancy);
  cert.bound_valid = (cert.empirical_discrepancy <= cert.total_certified_bound + 1e-12);
  if (cert.total_certified_bound > tolerance_budget) {
    cert.status = TwinCertificateStatus::StopActRegardingRestraint;
  } else if (inside_ethical_cone) {
    cert.status = TwinCertificateStatus::CertifiedInCone;
  } else {
    cert.status = TwinCertificateStatus::CertifiedSimulatedExtrapolation;
  }
  return cert;
}

// ============================================================================
// (5) Cellular 2-Complex Discrete Hodge Factor Probing & Gauge Holonomy
// ============================================================================

struct OrientedTwoComplex {
  std::size_t n_vertices = 0;
  std::size_t n_edges = 0;
  std::size_t n_faces = 0;
  // d0: n_edges x n_vertices (row-major)
  std::vector<double> d0;
  // d1: n_faces x n_edges (row-major)
  std::vector<double> d1;
};

struct HodgeDecompositionResult {
  std::vector<double> exact_grad;      // d0 alpha
  std::vector<double> coexact_curl;    // d1^T beta
  std::vector<double> harmonic;        // h in ker(d0^T) \cap ker(d1)
  double energy_total = 0.0;
  double energy_exact = 0.0;
  double energy_coexact = 0.0;
  double energy_harmonic = 0.0;
  double inner_exact_coexact = 0.0;
  double inner_exact_harmonic = 0.0;
  double inner_coexact_harmonic = 0.0;
  double nilpotency_d1_d0_norm = 0.0;
  double pythagorean_residual = 0.0;
};

inline double dot_vec(const std::vector<double>& a,
                      const std::vector<double>& b) {
  double s = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
  return s;
}

inline HodgeDecompositionResult decompose_hodge_1cochain(
    const OrientedTwoComplex& K, const std::vector<double>& omega) {
  HodgeDecompositionResult out;
  const std::size_t nv = K.n_vertices;
  const std::size_t ne = K.n_edges;
  const std::size_t nf = K.n_faces;

  // Verify d1 * d0 == 0
  double nilp2 = 0.0;
  for (std::size_t f = 0; f < nf; ++f) {
    for (std::size_t v = 0; v < nv; ++v) {
      double s = 0.0;
      for (std::size_t e = 0; e < ne; ++e) s += K.d1[f * ne + e] * K.d0[e * nv + v];
      nilp2 += s * s;
    }
  }
  out.nilpotency_d1_d0_norm = std::sqrt(nilp2);

  // Solve normal equations L0 * alpha = d0^T * omega via pseudoinverse (eigendecomposition)
  calx::linalg::Matrix L0(nv);
  std::vector<double> rhs0(nv, 0.0);
  for (std::size_t i = 0; i < nv; ++i) {
    for (std::size_t e = 0; e < ne; ++e) rhs0[i] += K.d0[e * nv + i] * omega[e];
    for (std::size_t j = 0; j < nv; ++j) {
      double s = 0.0;
      for (std::size_t e = 0; e < ne; ++e) s += K.d0[e * nv + i] * K.d0[e * nv + j];
      L0(i, j) = s;
    }
  }
  auto eig0 = calx::linalg::symmetric_eigen(L0);
  std::vector<double> alpha(nv, 0.0);
  for (std::size_t k = 0; k < nv; ++k) {
    if (eig0.values[k] > 1e-11) {
      double proj = 0.0;
      for (std::size_t i = 0; i < nv; ++i) proj += eig0.vectors(i, k) * rhs0[i];
      double coeff = proj / eig0.values[k];
      for (std::size_t i = 0; i < nv; ++i) alpha[i] += coeff * eig0.vectors(i, k);
    }
  }
  out.exact_grad.assign(ne, 0.0);
  for (std::size_t e = 0; e < ne; ++e)
    for (std::size_t v = 0; v < nv; ++v)
      out.exact_grad[e] += K.d0[e * nv + v] * alpha[v];

  // Solve L2 * beta = d1 * omega via eigendecomposition pseudoinverse
  out.coexact_curl.assign(ne, 0.0);
  if (nf > 0) {
    calx::linalg::Matrix L2(nf);
    std::vector<double> rhs2(nf, 0.0);
    for (std::size_t i = 0; i < nf; ++i) {
      for (std::size_t e = 0; e < ne; ++e) rhs2[i] += K.d1[i * ne + e] * omega[e];
      for (std::size_t j = 0; j < nf; ++j) {
        double s = 0.0;
        for (std::size_t e = 0; e < ne; ++e) s += K.d1[i * ne + e] * K.d1[j * ne + e];
        L2(i, j) = s;
      }
    }
    auto eig2 = calx::linalg::symmetric_eigen(L2);
    std::vector<double> beta(nf, 0.0);
    for (std::size_t k = 0; k < nf; ++k) {
      if (eig2.values[k] > 1e-11) {
        double proj = 0.0;
        for (std::size_t i = 0; i < nf; ++i) proj += eig2.vectors(i, k) * rhs2[i];
        double coeff = proj / eig2.values[k];
        for (std::size_t i = 0; i < nf; ++i) beta[i] += coeff * eig2.vectors(i, k);
      }
    }
    for (std::size_t e = 0; e < ne; ++e)
      for (std::size_t f = 0; f < nf; ++f)
        out.coexact_curl[e] += K.d1[f * ne + e] * beta[f];
  }

  out.harmonic.assign(ne, 0.0);
  for (std::size_t e = 0; e < ne; ++e)
    out.harmonic[e] = omega[e] - out.exact_grad[e] - out.coexact_curl[e];

  out.energy_total = dot_vec(omega, omega);
  out.energy_exact = dot_vec(out.exact_grad, out.exact_grad);
  out.energy_coexact = dot_vec(out.coexact_curl, out.coexact_curl);
  out.energy_harmonic = dot_vec(out.harmonic, out.harmonic);
  out.inner_exact_coexact = dot_vec(out.exact_grad, out.coexact_curl);
  out.inner_exact_harmonic = dot_vec(out.exact_grad, out.harmonic);
  out.inner_coexact_harmonic = dot_vec(out.coexact_curl, out.harmonic);
  out.pythagorean_residual = std::fabs(
      out.energy_total - (out.energy_exact + out.energy_coexact + out.energy_harmonic));
  return out;
}

inline double check_gauge_holonomy_invariance(
    const OrientedTwoComplex& K, const std::vector<double>& A,
    const std::vector<double>& lambda) {
  const std::size_t nv = K.n_vertices;
  const std::size_t ne = K.n_edges;
  const std::size_t nf = K.n_faces;
  std::vector<double> A_shifted = A;
  for (std::size_t e = 0; e < ne; ++e)
    for (std::size_t v = 0; v < nv; ++v)
      A_shifted[e] += K.d0[e * nv + v] * lambda[v];
  double max_diff = 0.0;
  for (std::size_t f = 0; f < nf; ++f) {
    double h1 = 0.0, h2 = 0.0;
    for (std::size_t e = 0; e < ne; ++e) {
      h1 += K.d1[f * ne + e] * A[e];
      h2 += K.d1[f * ne + e] * A_shifted[e];
    }
    max_diff = std::max(max_diff, std::fabs(h2 - h1));
  }
  return max_diff;
}

// ============================================================================
// (6) Active-Probe Non-Identifiability Obstruction Diagnostics (O1-O5)
// ============================================================================

struct PortEquivalenceCheck {
  double max_transfer_diff = 0.0;
  double max_internal_diff = 0.0;
  bool port_indistinguishable = false;
};

// Verify that two distinct hidden-sector models have identical observable Schur
// transfer functions chi_R(omega) across all tested probe frequencies.
inline PortEquivalenceCheck verify_port_equivalent_hidden_sectors(
    const MultiFieldModel& m1, const MultiFieldModel& m2,
    const std::vector<double>& omega_grid) {
  PortEquivalenceCheck out;
  for (double om : omega_grid) {
    auto p1 = evaluate_schur_frequency(m1, om);
    auto p2 = evaluate_schur_frequency(m2, om);
    double d = cfrobenius(csub(p1.chi_R, p2.chi_R));
    out.max_transfer_diff = std::max(out.max_transfer_diff, d);
  }
  // Measure internal hidden-sector structural discrepancy (dimensions or M_FF Frobenius diff)
  if (m1.n_fast != m2.n_fast) {
    out.max_internal_diff = static_cast<double>(
        m1.n_fast > m2.n_fast ? m1.n_fast - m2.n_fast : m2.n_fast - m1.n_fast);
  } else {
    double s = 0.0;
    for (std::size_t i = 0; i < m1.M_FF.a.size(); ++i) {
      double diff = m1.M_FF.a[i] - m2.M_FF.a[i];
      s += diff * diff;
    }
    out.max_internal_diff = std::sqrt(s);
  }
  out.port_indistinguishable =
      (out.max_transfer_diff < 1e-11) && (out.max_internal_diff > 1e-6);
  return out;
}

}  // namespace klimax::probing
