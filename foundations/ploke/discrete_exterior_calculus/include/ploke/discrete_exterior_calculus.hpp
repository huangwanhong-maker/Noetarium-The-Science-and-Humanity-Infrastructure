#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::discrete_exterior_calculus {

// Exact Discrete Exterior Calculus (DEC) on a 2-Equilateral-Triangle Urban Block Diamond (side L):
// 4 vertices: v0=(0,0), v1=(L,0), v2=(L/2, L*sqrt(3)/2), v3=(L/2, -L*sqrt(3)/2).
// 5 oriented edges: e0=(0->1 shared interior), e1=(1->2), e2=(2->0), e3=(0->3), e4=(3->1).
// 2 oriented faces: T0=(0,1,2) with boundary e0 + e1 + e2; T1=(0,3,1) with boundary e3 + e4 - e0.
// Exact circumcentric Hodge stars:
//   star1 = cot(pi/3) = 1/sqrt(3) on shared edge e0; star1 = (1/2)*cot(pi/3) = 1/(2*sqrt(3)) on boundary e1..e4.
//   star2 = 1 / Area(T) = 4 / (sqrt(3) * L^2).
// Certifies:
//   1. Exact exterior nilpotency d1 * d0 == 0 (all 2x4 entries identically 0).
//   2. Exact Discrete Stokes Theorem <d1 w, T0 + T1> == <w, partial(T0 + T1)> (shared interior edge cancels!).
//   3. Exact Cotangent Laplacian L_DEC = d0^T * star1 * d0: zero row-sum, symmetry, and exact Dirichlet identity
//      u^T L_DEC u == sum_e star1[e] * (d0 u)[e]^2.
struct DecAudit {
  double side_length_L = 2.0;
  double peak_temp_u2 = 6.0;

  double nilpotency_err = 0.0;
  double stokes_theorem_err = 0.0;
  double row_sum_err = 0.0;
  double dirichlet_identity_err = 0.0;
  double dirichlet_heat_energy = 0.0;
  double triangle_area = 0.0;
  double star1_interior = 0.0;
  double star1_boundary = 0.0;
  double star2_value = 0.0;
  bool dec_certified = false;

  std::vector<double> temp_sweep;
  std::vector<double> dirichlet_sweep;
};

inline DecAudit audit_discrete_exterior_calculus(double side_length_L = 2.0, double peak_temp_u2 = 6.0) {
  DecAudit rep{};
  rep.side_length_L = std::clamp(side_length_L, 0.5, 10.0);
  rep.peak_temp_u2 = std::clamp(peak_temp_u2, 0.0, 20.0);

  const double s3 = std::sqrt(3.0);
  rep.triangle_area = 0.25 * s3 * rep.side_length_L * rep.side_length_L;
  rep.star1_interior = 1.0 / s3;
  rep.star1_boundary = 0.5 / s3;
  rep.star2_value = 1.0 / rep.triangle_area;

  // d0 (5 x 4): e0=(0->1), e1=(1->2), e2=(2->0), e3=(0->3), e4=(3->1)
  const std::array<std::array<double, 4>, 5> d0{{
      {{-1.0,  1.0,  0.0,  0.0}},
      {{ 0.0, -1.0,  1.0,  0.0}},
      {{ 1.0,  0.0, -1.0,  0.0}},
      {{-1.0,  0.0,  0.0,  1.0}},
      {{ 0.0,  1.0,  0.0, -1.0}},
  }};
  // d1 (2 x 5): T0 = e0 + e1 + e2, T1 = -e0 + e3 + e4
  const std::array<std::array<double, 5>, 2> d1{{
      {{ 1.0,  1.0,  1.0,  0.0,  0.0}},
      {{-1.0,  0.0,  0.0,  1.0,  1.0}},
  }};

  // 1. Nilpotency d1 * d0 == 0
  double nil_err = 0.0;
  for (std::size_t f = 0; f < 2; ++f) {
    for (std::size_t v = 0; v < 4; ++v) {
      double s = 0.0;
      for (std::size_t e = 0; e < 5; ++e) s += d1[f][e] * d0[e][v];
      nil_err = std::max(nil_err, std::abs(s));
    }
  }
  rep.nilpotency_err = nil_err;

  // 2. Discrete Stokes Theorem on arbitrary non-exact 1-cochain w = (3.5, 1.2, 2.7, -0.8, 4.1)
  const std::array<double, 5> w{3.5, 1.2, 2.7, -0.8, 4.1};
  double lhs_stokes = 0.0;
  for (std::size_t f = 0; f < 2; ++f)
    for (std::size_t e = 0; e < 5; ++e)
      lhs_stokes += d1[f][e] * w[e];
  // Outer boundary partial(T0 + T1) = e1 + e2 + e3 + e4 (shared e0 cancels!)
  const double rhs_stokes = w[1] + w[2] + w[3] + w[4];
  rep.stokes_theorem_err = std::abs(lhs_stokes - rhs_stokes);

  // 3. Cotangent Laplacian L = d0^T * star1 * d0
  const std::array<double, 5> star1{rep.star1_interior, rep.star1_boundary, rep.star1_boundary,
                                    rep.star1_boundary, rep.star1_boundary};
  std::array<std::array<double, 4>, 4> L{};
  for (std::size_t i = 0; i < 4; ++i)
    for (std::size_t j = 0; j < 4; ++j)
      for (std::size_t e = 0; e < 5; ++e)
        L[i][j] += d0[e][i] * star1[e] * d0[e][j];

  double rs_err = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    double row = 0.0;
    for (std::size_t j = 0; j < 4; ++j) row += L[i][j];
    rs_err = std::max(rs_err, std::abs(row));
  }
  rep.row_sum_err = rs_err;

  auto dirichlet_at = [&](double u2_val) {
    // Urban heat island 0-cochain: cool periphery (0, 0, u2, 0) => d0 u = (0, u2, -u2, 0, 0)
    // Exact energy: 2 * star1_boundary * u2^2 = (1 / sqrt(3)) * u2^2!
    const std::array<double, 4> u{0.0, 0.0, u2_val, 0.0};
    double e_mat = 0.0;
    for (std::size_t i = 0; i < 4; ++i)
      for (std::size_t j = 0; j < 4; ++j)
        e_mat += u[i] * L[i][j] * u[j];
    double e_edge = 0.0;
    for (std::size_t e = 0; e < 5; ++e) {
      double du = 0.0;
      for (std::size_t v = 0; v < 4; ++v) du += d0[e][v] * u[v];
      e_edge += star1[e] * du * du;
    }
    return std::pair<double, double>{e_mat, std::abs(e_mat - e_edge)};
  };

  const auto [de, derr] = dirichlet_at(rep.peak_temp_u2);
  rep.dirichlet_heat_energy = de;
  rep.dirichlet_identity_err = derr;
  rep.dec_certified = (rep.nilpotency_err < 1e-14 && rep.stokes_theorem_err < 1e-14 &&
                       rep.row_sum_err < 1e-14 && rep.dirichlet_identity_err < 1e-14);

  for (int k = 0; k <= 8; ++k) {
    const double uval = 1.5 * static_cast<double>(k);
    rep.temp_sweep.push_back(uval);
    rep.dirichlet_sweep.push_back(dirichlet_at(uval).first);
  }
  return rep;
}

}  // namespace ploke::discrete_exterior_calculus
