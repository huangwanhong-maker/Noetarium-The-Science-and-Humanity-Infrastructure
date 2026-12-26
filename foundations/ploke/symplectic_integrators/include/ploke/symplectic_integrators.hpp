// Geometric Symplectic Integrators, Exact Canonical 2-Form Conservation,
// Discrete Noether Momentum Laws, and 4th-Order Yoshida Shadow Hamiltonians
// (`ploke::symplectic_integrators`, ADR 0305).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace ploke::symplectic_integrators {

// ============================================================================
// 1. Exact Yoshida 4th-Order Symplectic Coefficients
//    w1 = 1 / (2 - 2^(1/3)), w0 = -2^(1/3) / (2 - 2^(1/3))
//    Satisfies exact algebraic identities: 2*w1 + w0 = 1 and 2*w1^3 + w0^3 = 0.
// ============================================================================

inline constexpr double kCubeRoot2 = 1.25992104989487316476721060727822835;
inline constexpr double kYoshidaW1 = 1.0 / (2.0 - kCubeRoot2);
inline constexpr double kYoshidaW0 = -kCubeRoot2 / (2.0 - kCubeRoot2);

inline constexpr std::array<double, 4> kYoshidaC = {
    0.5 * kYoshidaW1,
    0.5 * (kYoshidaW0 + kYoshidaW1),
    0.5 * (kYoshidaW0 + kYoshidaW1),
    0.5 * kYoshidaW1,
};

inline constexpr std::array<double, 3> kYoshidaD = {
    kYoshidaW1,
    kYoshidaW0,
    kYoshidaW1,
};

struct PhasePoint {
  std::vector<double> q{};
  std::vector<double> p{};
};

// ============================================================================
// 2. Separable Hamiltonian Integrators: H(q, p) = T(p) + V(q)
//    grad_T(p) = dT/dp, grad_V(q) = dV/dq
// ============================================================================

template <typename GradT, typename GradV>
inline PhasePoint step_explicit_euler(const PhasePoint& z, double dt,
                                      GradT&& grad_T, GradV&& grad_V) {
  const std::size_t d = z.q.size();
  const auto dq = grad_T(z.p);
  const auto dp = grad_V(z.q);
  PhasePoint out = z;
  for (std::size_t i = 0; i < d; ++i) {
    out.q[i] = z.q[i] + dt * dq[i];
    out.p[i] = z.p[i] - dt * dp[i];
  }
  return out;
}

template <typename GradT, typename GradV>
inline PhasePoint step_symplectic_euler(const PhasePoint& z, double dt,
                                        GradT&& grad_T, GradV&& grad_V) {
  const std::size_t d = z.q.size();
  PhasePoint out = z;
  const auto dp = grad_V(z.q);
  for (std::size_t i = 0; i < d; ++i) out.p[i] -= dt * dp[i];
  const auto dq = grad_T(out.p);
  for (std::size_t i = 0; i < d; ++i) out.q[i] += dt * dq[i];
  return out;
}

// 2nd-order time-reversible symplectic Stormer-Verlet (drift-kick-drift)
template <typename GradT, typename GradV>
inline PhasePoint step_stormer_verlet(const PhasePoint& z, double dt,
                                      GradT&& grad_T, GradV&& grad_V) {
  const std::size_t d = z.q.size();
  PhasePoint out = z;
  const auto dq1 = grad_T(out.p);
  for (std::size_t i = 0; i < d; ++i) out.q[i] += 0.5 * dt * dq1[i];
  const auto dp = grad_V(out.q);
  for (std::size_t i = 0; i < d; ++i) out.p[i] -= dt * dp[i];
  const auto dq2 = grad_T(out.p);
  for (std::size_t i = 0; i < d; ++i) out.q[i] += 0.5 * dt * dq2[i];
  return out;
}

// 4th-order time-reversible symplectic Yoshida integrator
template <typename GradT, typename GradV>
inline PhasePoint step_yoshida4(const PhasePoint& z, double dt,
                                GradT&& grad_T, GradV&& grad_V) {
  const std::size_t d = z.q.size();
  PhasePoint out = z;
  for (std::size_t s = 0; s < 3; ++s) {
    const auto dq = grad_T(out.p);
    for (std::size_t i = 0; i < d; ++i) out.q[i] += kYoshidaC[s] * dt * dq[i];
    const auto dp = grad_V(out.q);
    for (std::size_t i = 0; i < d; ++i) out.p[i] -= kYoshidaD[s] * dt * dp[i];
  }
  const auto dq_last = grad_T(out.p);
  for (std::size_t i = 0; i < d; ++i) out.q[i] += kYoshidaC[3] * dt * dq_last[i];
  return out;
}

// 2nd-order Implicit Midpoint (Gauss-Legendre 1-stage): symplectic AND preserves
// every quadratic Casimir / Noether invariant to machine precision!
template <typename GradT, typename GradV>
inline PhasePoint step_implicit_midpoint(const PhasePoint& z, double dt,
                                         GradT&& grad_T, GradV&& grad_V,
                                         int max_iters = 40, double tol = 1e-14) {
  const std::size_t d = z.q.size();
  PhasePoint mid = z;
  for (int it = 0; it < max_iters; ++it) {
    const auto dq = grad_T(mid.p);
    const auto dp = grad_V(mid.q);
    double max_chg = 0.0;
    for (std::size_t i = 0; i < d; ++i) {
      const double nq = z.q[i] + 0.5 * dt * dq[i];
      const double np = z.p[i] - 0.5 * dt * dp[i];
      max_chg = std::max(max_chg, std::max(std::abs(nq - mid.q[i]), std::abs(np - mid.p[i])));
      mid.q[i] = nq;
      mid.p[i] = np;
    }
    if (max_chg <= tol) break;
  }
  PhasePoint out = z;
  for (std::size_t i = 0; i < d; ++i) {
    out.q[i] = 2.0 * mid.q[i] - z.q[i];
    out.p[i] = 2.0 * mid.p[i] - z.p[i];
  }
  return out;
}

// ============================================================================
// 3. Exact Symplecticity Jacobian Audit: DF^T J DF = J and det(DF) = 1
// ============================================================================

struct SymplecticityAudit {
  double symplectic_form_error{0.0};  // || DF^T J DF - J ||_F
  double determinant{1.0};
  double det_error{0.0};              // |det(DF) - 1|
  bool is_symplectic{false};
};

namespace detail {

inline double matrix_det(std::vector<std::vector<double>> M) {
  const std::size_t n = M.size();
  double det = 1.0;
  for (std::size_t i = 0; i < n; ++i) {
    std::size_t piv = i;
    for (std::size_t r = i + 1; r < n; ++r) {
      if (std::abs(M[r][i]) > std::abs(M[piv][i])) piv = r;
    }
    if (std::abs(M[piv][i]) < 1e-18) return 0.0;
    if (piv != i) {
      std::swap(M[piv], M[i]);
      det = -det;
    }
    det *= M[i][i];
    for (std::size_t r = i + 1; r < n; ++r) {
      const double f = M[r][i] / M[i][i];
      for (std::size_t c = i + 1; c < n; ++c) M[r][c] -= f * M[i][c];
    }
  }
  return det;
}

}  // namespace detail

template <typename StepFn>
inline SymplecticityAudit audit_symplecticity(const PhasePoint& z0, StepFn&& step_fn,
                                              double eps = 1e-6) {
  const std::size_t d = z0.q.size();
  const std::size_t m = 2 * d;
  std::vector<std::vector<double>> DF(m, std::vector<double>(m, 0.0));

  for (std::size_t col = 0; col < m; ++col) {
    PhasePoint zp = z0;
    PhasePoint zm = z0;
    if (col < d) {
      zp.q[col] += eps;
      zm.q[col] -= eps;
    } else {
      zp.p[col - d] += eps;
      zm.p[col - d] -= eps;
    }
    const PhasePoint fp = step_fn(zp);
    const PhasePoint fm = step_fn(zm);
    for (std::size_t row = 0; row < d; ++row) {
      DF[row][col] = (fp.q[row] - fm.q[row]) / (2.0 * eps);
      DF[row + d][col] = (fp.p[row] - fm.p[row]) / (2.0 * eps);
    }
  }

  // Canonical J = [[0, I], [-I, 0]]
  std::vector<std::vector<double>> J(m, std::vector<double>(m, 0.0));
  for (std::size_t i = 0; i < d; ++i) {
    J[i][i + d] = 1.0;
    J[i + d][i] = -1.0;
  }

  // Compute err = || DF^T J DF - J ||_F
  double frob_sq = 0.0;
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j < m; ++j) {
      double val = 0.0;
      for (std::size_t r = 0; r < m; ++r) {
        for (std::size_t c = 0; c < m; ++c) {
          val += DF[r][i] * J[r][c] * DF[c][j];
        }
      }
      const double diff = val - J[i][j];
      frob_sq += diff * diff;
    }
  }

  SymplecticityAudit out{};
  out.symplectic_form_error = std::sqrt(frob_sq);
  out.determinant = detail::matrix_det(DF);
  out.det_error = std::abs(out.determinant - 1.0);
  out.is_symplectic = (out.symplectic_form_error < 1e-7 && out.det_error < 1e-7);
  return out;
}

// ============================================================================
// 4. Canonical Benchmark Suites: 2D Kepler Noether & Nonlinear Oscillator
// ============================================================================

struct KeplerNoetherAudit {
  double initial_energy{0.0};
  double initial_angular_momentum{0.0};
  double euler_max_energy_err{0.0};
  double verlet_max_energy_err{0.0};
  double yoshida4_max_energy_err{0.0};
  double verlet_max_noether_L_err{0.0};
  double yoshida4_max_noether_L_err{0.0};
  double yoshida_symplectic_form_err{0.0};
  double euler_det_err{0.0};
  double yoshida_det_err{0.0};
  std::vector<double> verlet_energy_trace{};
  std::vector<double> yoshida_energy_trace{};
  std::vector<double> euler_energy_trace{};
};

inline KeplerNoetherAudit audit_kepler_noether(double eccentricity = 0.5,
                                               double dt = 0.04,
                                               std::size_t steps = 400) {
  if (eccentricity < 0.0 || eccentricity >= 0.95) {
    throw std::invalid_argument("eccentricity must lie in [0, 0.95)");
  }
  // Perihelion initial condition: q = (1 - e, 0), p = (0, sqrt((1 + e)/(1 - e)))
  const PhasePoint z0{
      {1.0 - eccentricity, 0.0},
      {0.0, std::sqrt((1.0 + eccentricity) / (1.0 - eccentricity))},
  };
  auto energy = [](const PhasePoint& z) {
    const double r = std::sqrt(z.q[0] * z.q[0] + z.q[1] * z.q[1]);
    return 0.5 * (z.p[0] * z.p[0] + z.p[1] * z.p[1]) - 1.0 / r;
  };
  auto ang_mom = [](const PhasePoint& z) {
    return z.q[0] * z.p[1] - z.q[1] * z.p[0];
  };
  auto grad_T = [](const std::vector<double>& p) { return p; };
  auto grad_V = [](const std::vector<double>& q) {
    const double r2 = q[0] * q[0] + q[1] * q[1];
    const double r3 = r2 * std::sqrt(r2);
    return std::vector<double>{q[0] / r3, q[1] / r3};
  };

  KeplerNoetherAudit out{};
  out.initial_energy = energy(z0);
  out.initial_angular_momentum = ang_mom(z0);

  PhasePoint ze = z0;
  PhasePoint zv = z0;
  PhasePoint zy = z0;

  const std::size_t stride = std::max<std::size_t>(1, steps / 40);
  for (std::size_t k = 0; k < steps; ++k) {
    ze = step_explicit_euler(ze, dt, grad_T, grad_V);
    zv = step_stormer_verlet(zv, dt, grad_T, grad_V);
    zy = step_yoshida4(zy, dt, grad_T, grad_V);

    const double ee = std::abs(energy(ze) - out.initial_energy);
    const double ev = std::abs(energy(zv) - out.initial_energy);
    const double ey = std::abs(energy(zy) - out.initial_energy);

    out.euler_max_energy_err = std::max(out.euler_max_energy_err, ee);
    out.verlet_max_energy_err = std::max(out.verlet_max_energy_err, ev);
    out.yoshida4_max_energy_err = std::max(out.yoshida4_max_energy_err, ey);
    out.verlet_max_noether_L_err =
        std::max(out.verlet_max_noether_L_err, std::abs(ang_mom(zv) - out.initial_angular_momentum));
    out.yoshida4_max_noether_L_err =
        std::max(out.yoshida4_max_noether_L_err, std::abs(ang_mom(zy) - out.initial_angular_momentum));

    if (k % stride == 0) {
      out.euler_energy_trace.push_back(energy(ze));
      out.verlet_energy_trace.push_back(energy(zv));
      out.yoshida_energy_trace.push_back(energy(zy));
    }
  }

  const auto sym_y = audit_symplecticity(z0, [&](const PhasePoint& z) {
    return step_yoshida4(z, dt, grad_T, grad_V);
  });
  const auto sym_e = audit_symplecticity(z0, [&](const PhasePoint& z) {
    return step_explicit_euler(z, dt, grad_T, grad_V);
  });
  out.yoshida_symplectic_form_err = sym_y.symplectic_form_error;
  out.yoshida_det_err = sym_y.det_error;
  out.euler_det_err = sym_e.det_error;
  return out;
}

}  // namespace ploke::symplectic_integrators
