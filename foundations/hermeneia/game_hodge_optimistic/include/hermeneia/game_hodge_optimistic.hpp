#pragma once

// hermeneia::game_hodge_optimistic — Candogan-Menache-Ozdaglar-Parrilo Exact Orthogonal
// Potential-Harmonic Hodge Decomposition of Finite Games & Bilinear Zero-Sum Saddle Dynamics
// contrasting Divergent Explicit GDA, Hamiltonian-Conserving Symplectic Alternating GDA, and
// Last-Iterate Convergent Optimistic GDA (OGDA).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace hermeneia::game_hodge_optimistic {

struct GameHodgeReport {
  double total_flow_norm_sq{0.0};
  double potential_norm_sq{0.0};
  double harmonic_norm_sq{0.0};
  double harmonic_fraction{0.0};
  double orthogonality_err{0.0};
  double pythagorean_err{0.0};
  double potential_curl_err{0.0};
  std::array<double, 4> potential_phi{0.0, 0.0, 0.0, 0.0};
};

struct BilinearDynamicsReport {
  double step_eta{0.18};
  double coupling_a{1.0};
  double gda_final_radius{0.0};
  double gda_exact_radius{0.0};
  double symplectic_max_H_drift{0.0};
  double ogda_final_radius{0.0};
  double ogda_spectral_radius{0.0};
  bool gda_diverges{false};
  bool symplectic_conserves_H{false};
  bool ogda_last_iterate_converges{false};
  std::vector<double> step_grid;
  std::vector<double> gda_radii;
  std::vector<double> symp_radii;
  std::vector<double> ogda_radii;
};

// 1. Exact Candogan orthogonal Hodge decomposition on a 2x2 bimatrix game (A, B).
// Unilateral deviation flow around the 4-cycle (0,0) -> (1,0) -> (1,1) -> (0,1) -> (0,0):
//   d_0 = A[1][0] - A[0][0],  d_1 = B[1][1] - B[1][0],
//   d_2 = A[0][1] - A[1][1],  d_3 = B[0][0] - B[0][1].
// Exact harmonic circulation c_h = (d_0 + d_1 + d_2 + d_3) / 4;
// d_harm = (c_h, c_h, c_h, c_h), d_pot = d - d_harm => <d_pot, d_harm> == 0!
inline GameHodgeReport decompose_2x2_game_hodge(
    const std::array<std::array<double, 2>, 2>& A,
    const std::array<std::array<double, 2>, 2>& B) {
  GameHodgeReport rep;
  const std::array<double, 4> d = {
      A[1][0] - A[0][0],
      B[1][1] - B[1][0],
      A[0][1] - A[1][1],
      B[0][0] - B[0][1],
  };
  const double ch = 0.25 * (d[0] + d[1] + d[2] + d[3]);
  std::array<double, 4> d_pot{0.0, 0.0, 0.0, 0.0};
  std::array<double, 4> d_harm{ch, ch, ch, ch};

  double n_tot = 0.0, n_pot = 0.0, n_harm = 0.0, inner = 0.0, curl_p = 0.0;
  for (int i = 0; i < 4; ++i) {
    d_pot[i] = d[i] - d_harm[i];
    n_tot += d[i] * d[i];
    n_pot += d_pot[i] * d_pot[i];
    n_harm += d_harm[i] * d_harm[i];
    inner += d_pot[i] * d_harm[i];
    curl_p += d_pot[i];
  }
  rep.total_flow_norm_sq = n_tot;
  rep.potential_norm_sq = n_pot;
  rep.harmonic_norm_sq = n_harm;
  rep.harmonic_fraction = (n_tot > 1e-15) ? (n_harm / n_tot) : 0.0;
  rep.orthogonality_err = std::abs(inner);
  rep.pythagorean_err = std::abs(n_tot - (n_pot + n_harm));
  rep.potential_curl_err = std::abs(curl_p);

  // Exact scalar potential integration around the 4-cycle
  rep.potential_phi[0] = 0.0;
  rep.potential_phi[1] = d_pot[0];
  rep.potential_phi[2] = d_pot[0] + d_pot[1];
  rep.potential_phi[3] = d_pot[0] + d_pot[1] + d_pot[2];
  return rep;
}

// 2. Bilinear zero-sum saddle min_x max_y (a * x * y) across 3 algorithms:
//   - Vanilla GDA: radius expands identically as r_0 * (1 + eta^2 a^2)^{T/2}
//   - Symplectic Alternating GDA: modified Hamiltonian H_mod(x,y) = x^2 + y^2 - eta*a*x*y EXACTLY INVARIANT!
//   - Optimistic GDA (OGDA): last-iterate geometric contraction to exact Nash equilibrium (0, 0)!
inline BilinearDynamicsReport compare_bilinear_saddle_dynamics(
    double eta = 0.25, double a = 1.0, int steps = 120) {
  BilinearDynamicsReport rep;
  rep.step_eta = std::clamp(eta, 0.04, 0.42);
  rep.coupling_a = std::clamp(a, 0.25, 2.0);
  const double ea = rep.step_eta * rep.coupling_a;
  rep.ogda_spectral_radius = std::sqrt(0.5 * (1.0 + std::sqrt(std::max(0.0, 1.0 - 4.0 * ea * ea))));

  double gx = 1.0, gy = 0.0;
  double sx = 1.0, sy = 0.0;
  const double h0 = sx * sx + sy * sy - ea * sx * sy;
  double max_h_drift = 0.0;

  double ox = 1.0, oy = 0.0;
  double ox_prev = 1.0, oy_prev = 0.0;

  for (int t = 0; t <= steps; ++t) {
    if (t % 4 == 0) {
      rep.step_grid.push_back(static_cast<double>(t));
      rep.gda_radii.push_back(std::hypot(gx, gy));
      rep.symp_radii.push_back(std::hypot(sx, sy));
      rep.ogda_radii.push_back(std::hypot(ox, oy));
    }
    if (t == steps) break;

    // 1. Explicit simultaneous GDA
    const double gx_n = gx - ea * gy;
    const double gy_n = gy + ea * gx;
    gx = gx_n;
    gy = gy_n;

    // 2. Symplectic alternating GDA
    sx = sx - ea * sy;
    sy = sy + ea * sx;
    const double ht = sx * sx + sy * sy - ea * sx * sy;
    max_h_drift = std::max(max_h_drift, std::abs(ht - h0));

    // 3. Optimistic GDA (OGDA)
    const double ox_n = ox - 2.0 * ea * oy + ea * oy_prev;
    const double oy_n = oy + 2.0 * ea * ox - ea * ox_prev;
    ox_prev = ox;
    oy_prev = oy;
    ox = ox_n;
    oy = oy_n;
  }

  rep.gda_final_radius = std::hypot(gx, gy);
  rep.gda_exact_radius = std::pow(1.0 + ea * ea, 0.5 * static_cast<double>(steps));
  rep.symplectic_max_H_drift = max_h_drift;
  rep.ogda_final_radius = std::hypot(ox, oy);
  rep.gda_diverges = (rep.gda_final_radius > 1.5);
  rep.symplectic_conserves_H = (max_h_drift < 1e-12);
  rep.ogda_last_iterate_converges = (rep.ogda_final_radius < 0.15);
  return rep;
}

}  // namespace hermeneia::game_hodge_optimistic
