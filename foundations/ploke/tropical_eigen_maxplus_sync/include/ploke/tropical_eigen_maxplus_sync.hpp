#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace ploke::tropical_eigen_maxplus_sync {

// Max-Plus algebra (R U {-inf}, oplus = max, otimes = +) on a 3-station coupled rail loop:
//   Self-turnarounds: A(0,0)=t0, A(1,1)=t1, A(2,2)=t2
//   2-cycle (0 <-> 1): A(1,0)=w01, A(0,1)=w10   (mean = (w01 + w10)/2)
//   3-cycle (0->1->2->0): A(1,0)=w01, A(2,1)=w12, A(0,2)=w20  (mean = (w01 + w12 + w20)/3)
// Exact Karp critical circuit mean lambda, normalized Kleene star B* = oplus_{k=0}^2 (A - lambda)^k,
// max-plus eigenvector A (x) v = lambda + v, Kleene idempotency (B*)^2 = B*, and knock-on delay propagation.

struct MaxPlusSyncParams {
  double self_dwell{2.0};     // t0 = t1 = t2
  double leg_01{5.0};         // A(1,0): station 0 -> 1
  double leg_10{3.0};         // A(0,1): express return 1 -> 0
  double leg_12{4.0};         // A(2,1): station 1 -> 2
  double leg_20{6.0};         // A(0,2): station 2 -> 0
  double shock_delay{3.0};    // initial disturbance Delta at station 0
  double buffer_slack{1.5};   // timetable recovery buffer b >= 0
};

struct MaxPlusSyncResult {
  double self_dwell{0.0};
  double cycle2_mean{0.0};
  double cycle3_mean{0.0};
  double maxplus_eigenvalue{0.0}; // lambda = critical circuit mean
  int critical_circuit_len{0};    // 1, 2, or 3
  std::array<double, 3> eigenvector{0.0, 0.0, 0.0}; // normalized with v[0] = 0
  double eigen_residual{0.0};       // max_i |(A (x) v)_i - (lambda + v_i)|
  double kleene_idempotent_err{0.0};// max_{i,j} |(B* (x) B*)_{ij} - B*_{ij}|
  double shock_delay{0.0};
  double buffer_slack{0.0};
  double buffered_residual_delay{0.0}; // max(0, shock - buffer)
  double unbuffered_asymptotic_delay{0.0}; // exact persistent delay on critical cycle
  std::vector<double> w20_sweep;
  std::vector<double> lambda_sweep;
  std::vector<double> residual_delay_sweep;
  bool certified{false};
};

namespace detail {

using Mat3 = std::array<std::array<double, 3>, 3>;
constexpr double kNegInf = -1e100;

inline Mat3 mp_mul(const Mat3& A, const Mat3& B) noexcept {
  Mat3 C{};
  for (std::size_t i = 0; i < 3; ++i) {
    for (std::size_t j = 0; j < 3; ++j) {
      double best = kNegInf;
      for (std::size_t k = 0; k < 3; ++k) {
        if (A[i][k] > kNegInf * 0.5 && B[k][j] > kNegInf * 0.5) {
          best = std::max(best, A[i][k] + B[k][j]);
        }
      }
      C[i][j] = best;
    }
  }
  return C;
}

inline Mat3 mp_add(const Mat3& A, const Mat3& B) noexcept {
  Mat3 C{};
  for (std::size_t i = 0; i < 3; ++i) {
    for (std::size_t j = 0; j < 3; ++j) {
      C[i][j] = std::max(A[i][j], B[i][j]);
    }
  }
  return C;
}

inline std::array<double, 3> mp_matvec(const Mat3& A, const std::array<double, 3>& x) noexcept {
  std::array<double, 3> y{kNegInf, kNegInf, kNegInf};
  for (std::size_t i = 0; i < 3; ++i) {
    double best = kNegInf;
    for (std::size_t j = 0; j < 3; ++j) {
      if (A[i][j] > kNegInf * 0.5 && x[j] > kNegInf * 0.5) {
        best = std::max(best, A[i][j] + x[j]);
      }
    }
    y[i] = best;
  }
  return y;
}

} // namespace detail

inline MaxPlusSyncResult analyze_maxplus_sync(const MaxPlusSyncParams& p) {
  MaxPlusSyncResult r{};
  const double td = std::max(0.5, p.self_dwell);
  const double w01 = std::max(0.5, p.leg_01);
  const double w10 = std::max(0.5, p.leg_10);
  const double w12 = std::max(0.5, p.leg_12);
  const double w20 = std::max(0.5, p.leg_20);
  const double shock = std::max(0.0, p.shock_delay);
  const double buf = std::max(0.0, p.buffer_slack);

  r.self_dwell = td;
  r.cycle2_mean = 0.5 * (w01 + w10);
  r.cycle3_mean = (w01 + w12 + w20) / 3.0;
  r.shock_delay = shock;
  r.buffer_slack = buf;

  r.maxplus_eigenvalue = std::max({td, r.cycle2_mean, r.cycle3_mean});
  if (r.cycle3_mean >= r.cycle2_mean && r.cycle3_mean >= td) {
    r.critical_circuit_len = 3;
  } else if (r.cycle2_mean >= td) {
    r.critical_circuit_len = 2;
  } else {
    r.critical_circuit_len = 1;
  }

  using detail::Mat3;
  using detail::kNegInf;
  // Transition matrix A where A[i][j] is weight of edge j -> i
  const Mat3 A{{
      {td,      w10,     w20},
      {w01,     td,      kNegInf},
      {kNegInf, w12,     td},
  }};

  // Normalized matrix B = A - lambda (in max-plus scaling)
  Mat3 B{};
  for (std::size_t i = 0; i < 3; ++i) {
    for (std::size_t j = 0; j < 3; ++j) {
      B[i][j] = (A[i][j] > kNegInf * 0.5) ? (A[i][j] - r.maxplus_eigenvalue) : kNegInf;
    }
  }
  const Mat3 I{{{0.0, kNegInf, kNegInf}, {kNegInf, 0.0, kNegInf}, {kNegInf, kNegInf, 0.0}}};
  const Mat3 B2 = detail::mp_mul(B, B);
  const Mat3 Bstar = detail::mp_add(I, detail::mp_add(B, B2));
  const Mat3 Bstar2 = detail::mp_mul(Bstar, Bstar);

  double idem_err = 0.0;
  for (std::size_t i = 0; i < 3; ++i) {
    for (std::size_t j = 0; j < 3; ++j) {
      idem_err = std::max(idem_err, std::abs(Bstar2[i][j] - Bstar[i][j]));
    }
  }
  r.kleene_idempotent_err = idem_err;

  // Column 0 of B* is ALWAYS a critical-circuit column (station 0 lies on all 3 circuits: self, 2-cycle, 3-cycle!)
  // Thus v = B*[:, 0] satisfies A (x) v = lambda + v identically!
  const std::array<double, 3> v{Bstar[0][0], Bstar[1][0], Bstar[2][0]};
  r.eigenvector = {v[0] - v[0], v[1] - v[0], v[2] - v[0]};
  const auto Av = detail::mp_matvec(A, r.eigenvector);
  double eig_err = 0.0;
  for (std::size_t i = 0; i < 3; ++i) {
    eig_err = std::max(eig_err, std::abs(Av[i] - (r.maxplus_eigenvalue + r.eigenvector[i])));
  }
  r.eigen_residual = eig_err;

  // Propagate shock Delta at station 0 for 12 timetable cycles: x(0) = v + (shock, 0, 0)
  std::array<double, 3> x = r.eigenvector;
  x[0] += shock;
  for (int k = 0; k < 12; ++k) {
    x = detail::mp_matvec(A, x);
  }
  // Asymptotic delay above periodic schedule v + 12*lambda
  r.unbuffered_asymptotic_delay = x[0] - (r.eigenvector[0] + 12.0 * r.maxplus_eigenvalue);
  // With explicit recovery buffer b on the timetable schedule
  r.buffered_residual_delay = std::max(0.0, r.unbuffered_asymptotic_delay - buf);

  // Sweep return-leg travel time w20 across [1.0, 9.0] showing piecewise-linear tropical kink!
  r.w20_sweep.reserve(17);
  r.lambda_sweep.reserve(17);
  r.residual_delay_sweep.reserve(17);
  for (int i = 0; i <= 16; ++i) {
    const double w = 1.0 + 0.5 * static_cast<double>(i);
    const double lam = std::max({td, r.cycle2_mean, (w01 + w12 + w) / 3.0});
    r.w20_sweep.push_back(w);
    r.lambda_sweep.push_back(lam);
    // Slack margin of 3-cycle vs active critical cycle
    const double slack3 = std::max(0.0, lam - (w01 + w12 + w) / 3.0);
    r.residual_delay_sweep.push_back(std::max(0.0, shock - (buf + 3.0 * slack3)));
  }

  r.certified = (r.eigen_residual < 1e-12) &&
                (r.kleene_idempotent_err < 1e-12) &&
                (std::abs(r.unbuffered_asymptotic_delay - shock) < 1e-12);
  return r;
}

} // namespace ploke::tropical_eigen_maxplus_sync
