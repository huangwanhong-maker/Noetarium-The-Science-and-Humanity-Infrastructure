#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::directed_sheaf_laplacian {

// 2025-2026 Directed / Magnetic Cellular Sheaf Laplacian on C_4 Traffic Ring:
// Phase-twisted restriction maps exp(i * theta) across directed edges (0->1->2->3->0).
// Exact Bloch eigenvalues: lambda_k(theta) = 2 - 2*cos(pi*k/2 - theta), k = 0,1,2,3.
// - At theta = 0 (undirected trivial sheaf): lambda_min = 0 -> uniform oversmoothing collapse.
// - At theta = pi/4 (magnetic half-flux frustration 4*theta = pi):
//   eigenvalues = {2 - sqrt(2), 2 - sqrt(2), 2 + sqrt(2), 2 + sqrt(2)},
//   strictly positive spectral gap lambda_min = 2 - sqrt(2), det(L) = 4.0 exact, trace(L) = 8.0 exact!
struct DirectedSheafAudit {
  double twist_theta = 0.7853981633974483;  // pi / 4

  std::array<double, 4> eigenvalues{};
  double lambda_min = 0.0;
  double lambda_max = 0.0;
  double spectral_trace = 0.0;
  double spectral_det = 0.0;
  double trivial_lambda_min = 0.0;        // At theta = 0 => exact 0.0
  double rayleigh_verification_err = 0.0; // |<v, L^(theta) v> - lambda_0| on realified 8x8 operator
  double residual_energy_t3 = 0.0;        // exp(-2 * lambda_min * 3) vs trivial 1.0 (zero harmonic mode vs active mode)
  bool oversmoothing_prevented = false;

  std::vector<double> theta_sweep;
  std::vector<double> lambda_min_sweep;
  std::vector<double> det_sweep;
};

inline std::array<double, 4> exact_c4_magnetic_eigs(double theta) noexcept {
  constexpr double half_pi = 1.57079632679489661923;
  std::array<double, 4> ev{};
  for (int k = 0; k < 4; ++k) {
    ev[static_cast<std::size_t>(k)] = 2.0 - 2.0 * std::cos(half_pi * static_cast<double>(k) - theta);
  }
  std::sort(ev.begin(), ev.end());
  return ev;
}

inline DirectedSheafAudit audit_directed_sheaf(double twist_theta = 0.7853981633974483) {
  DirectedSheafAudit rep{};
  rep.twist_theta = std::clamp(twist_theta, 0.0, 1.57079632679489661923);

  rep.eigenvalues = exact_c4_magnetic_eigs(rep.twist_theta);
  rep.lambda_min = rep.eigenvalues[0];
  rep.lambda_max = rep.eigenvalues[3];
  rep.spectral_trace = rep.eigenvalues[0] + rep.eigenvalues[1] + rep.eigenvalues[2] + rep.eigenvalues[3];
  rep.spectral_det = rep.eigenvalues[0] * rep.eigenvalues[1] * rep.eigenvalues[2] * rep.eigenvalues[3];
  rep.trivial_lambda_min = exact_c4_magnetic_eigs(0.0)[0];

  // Explicitly assemble realified 8x8 Hermitian magnetic sheaf Laplacian L^(theta) and verify Rayleigh quotient
  // on k=0 mode v_j = (cos(0), sin(0)) = (1/2, 0): <v, L v> = 2 - 2*cos(theta)!
  const double ct = std::cos(rep.twist_theta);
  const double st = std::sin(rep.twist_theta);
  std::array<std::array<double, 8>, 8> L{};
  for (int i = 0; i < 4; ++i) {
    const int r = 2 * i;
    L[static_cast<std::size_t>(r)][static_cast<std::size_t>(r)] = 2.0;
    L[static_cast<std::size_t>(r + 1)][static_cast<std::size_t>(r + 1)] = 2.0;
    const int j = (i + 1) % 4;
    const int c = 2 * j;
    // -R(theta) on (i, j) and -R(-theta) on (j, i)
    L[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] -= ct;
    L[static_cast<std::size_t>(r)][static_cast<std::size_t>(c + 1)] -= -st;
    L[static_cast<std::size_t>(r + 1)][static_cast<std::size_t>(c)] -= st;
    L[static_cast<std::size_t>(r + 1)][static_cast<std::size_t>(c + 1)] -= ct;

    L[static_cast<std::size_t>(c)][static_cast<std::size_t>(r)] -= ct;
    L[static_cast<std::size_t>(c)][static_cast<std::size_t>(r + 1)] -= st;
    L[static_cast<std::size_t>(c + 1)][static_cast<std::size_t>(r)] -= -st;
    L[static_cast<std::size_t>(c + 1)][static_cast<std::size_t>(r + 1)] -= ct;
  }
  std::array<double, 8> v{0.5, 0.0, 0.5, 0.0, 0.5, 0.0, 0.5, 0.0};
  double rq = 0.0;
  for (std::size_t i = 0; i < 8; ++i)
    for (std::size_t j = 0; j < 8; ++j)
      rq += v[i] * L[i][j] * v[j];
  const double exact_k0 = 2.0 - 2.0 * ct;
  rep.rayleigh_verification_err = std::abs(rq - exact_k0);

  rep.residual_energy_t3 = std::exp(-2.0 * rep.lambda_min * 3.0);
  rep.oversmoothing_prevented = (rep.lambda_min > 1e-6);

  for (int i = 0; i <= 8; ++i) {
    const double th = (1.57079632679489661923 / 8.0) * static_cast<double>(i);
    const auto ev = exact_c4_magnetic_eigs(th);
    rep.theta_sweep.push_back(th);
    rep.lambda_min_sweep.push_back(ev[0]);
    rep.det_sweep.push_back(ev[0] * ev[1] * ev[2] * ev[3]);
  }
  return rep;
}

}  // namespace ploke::directed_sheaf_laplacian
