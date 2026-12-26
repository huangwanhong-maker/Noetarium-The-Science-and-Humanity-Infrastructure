#pragma once

// ploke::sheaf_diffusion_dynamics — Cellular Sheaf Heat Equation, Oversmoothing Bounds,
// Orthogonal O(2) Transport Diversity Preservation, and Cohomological Holonomy Frustration.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace ploke::sheaf_diffusion_dynamics {

struct Mat2 {
  double m00 = 1.0, m01 = 0.0;
  double m10 = 0.0, m11 = 1.0;
};

[[nodiscard]] inline Mat2 mat2_identity() { return {1.0, 0.0, 0.0, 1.0}; }

[[nodiscard]] inline Mat2 mat2_rotation(double theta) {
  const double c = std::cos(theta);
  const double s = std::sin(theta);
  return {c, -s, s, c};
}

[[nodiscard]] inline Mat2 mat2_transpose(const Mat2& a) {
  return {a.m00, a.m10, a.m01, a.m11};
}

[[nodiscard]] inline Mat2 mat2_mul(const Mat2& a, const Mat2& b) {
  return {
      a.m00 * b.m00 + a.m01 * b.m10, a.m00 * b.m01 + a.m01 * b.m11,
      a.m10 * b.m00 + a.m11 * b.m10, a.m10 * b.m01 + a.m11 * b.m11,
  };
}

struct SheafEdge2D {
  std::size_t u = 0;
  std::size_t v = 0;
  Mat2 f_u = mat2_identity();
  Mat2 f_v = mat2_identity();
};

struct SymmetricEigen {
  std::vector<double> values;
  std::vector<std::vector<double>> vectors;  // vectors[col][row]
};

[[nodiscard]] inline SymmetricEigen jacobi_symmetric_eigen(
    std::vector<std::vector<double>> a,
    int max_sweeps = 120) {
  const std::size_t n = a.size();
  std::vector<std::vector<double>> v(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) v[i][i] = 1.0;

  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        max_off = std::max(max_off, std::abs(a[p][q]));
      }
    }
    if (max_off < 1e-14) break;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = a[p][q];
        if (std::abs(apq) < 1e-15) continue;
        const double tau = (a[q][q] - a[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0)
                             ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                             : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;

        const double app = a[p][p];
        const double aqq = a[q][q];
        a[p][p] = app - t * apq;
        a[q][q] = aqq + t * apq;
        a[p][q] = 0.0;
        a[q][p] = 0.0;

        for (std::size_t k = 0; k < n; ++k) {
          if (k == p || k == q) continue;
          const double akp = a[k][p];
          const double akq = a[k][q];
          a[k][p] = c * akp - s * akq;
          a[p][k] = a[k][p];
          a[k][q] = s * akp + c * akq;
          a[q][k] = a[k][q];
        }
        for (std::size_t k = 0; k < n; ++k) {
          const double vkp = v[k][p];
          const double vkq = v[k][q];
          v[k][p] = c * vkp - s * vkq;
          v[k][q] = s * vkp + c * vkq;
        }
      }
    }
  }

  std::vector<std::pair<double, std::size_t>> idx(n);
  for (std::size_t i = 0; i < n; ++i) idx[i] = {a[i][i], i};
  std::sort(idx.begin(), idx.end(), [](const auto& lhs, const auto& rhs) {
    return lhs.first < rhs.first;
  });

  SymmetricEigen res;
  res.values.resize(n);
  res.vectors.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t col = 0; col < n; ++col) {
    res.values[col] = idx[col].first;
    const std::size_t orig = idx[col].second;
    for (std::size_t row = 0; row < n; ++row) {
      res.vectors[col][row] = v[row][orig];
    }
  }
  return res;
}

[[nodiscard]] inline std::vector<std::vector<double>> build_sheaf_laplacian_2d(
    std::size_t n_vertices,
    const std::vector<SheafEdge2D>& edges) {
  const std::size_t dim = 2 * n_vertices;
  std::vector<std::vector<double>> lap(dim, std::vector<double>(dim, 0.0));
  auto add_block = [&](std::size_t r, std::size_t c, const Mat2& m, double sign) {
    lap[2 * r][2 * c] += sign * m.m00;
    lap[2 * r][2 * c + 1] += sign * m.m01;
    lap[2 * r + 1][2 * c] += sign * m.m10;
    lap[2 * r + 1][2 * c + 1] += sign * m.m11;
  };
  for (const auto& e : edges) {
    const Mat2 fut_fu = mat2_mul(mat2_transpose(e.f_u), e.f_u);
    const Mat2 fvt_fv = mat2_mul(mat2_transpose(e.f_v), e.f_v);
    const Mat2 fut_fv = mat2_mul(mat2_transpose(e.f_u), e.f_v);
    const Mat2 fvt_fu = mat2_mul(mat2_transpose(e.f_v), e.f_u);
    add_block(e.u, e.u, fut_fu, 1.0);
    add_block(e.v, e.v, fvt_fv, 1.0);
    add_block(e.u, e.v, fut_fv, -1.0);
    add_block(e.v, e.u, fvt_fu, -1.0);
  }
  return lap;
}

[[nodiscard]] inline double spatial_opinion_variance(const std::vector<double>& x, std::size_t n_vertices) {
  if (n_vertices == 0) return 0.0;
  double mx = 0.0, my = 0.0;
  for (std::size_t i = 0; i < n_vertices; ++i) {
    mx += x[2 * i];
    my += x[2 * i + 1];
  }
  mx /= static_cast<double>(n_vertices);
  my /= static_cast<double>(n_vertices);
  double var = 0.0;
  for (std::size_t i = 0; i < n_vertices; ++i) {
    const double dx = x[2 * i] - mx;
    const double dy = x[2 * i + 1] - my;
    var += dx * dx + dy * dy;
  }
  return var / static_cast<double>(n_vertices);
}

[[nodiscard]] inline double sheaf_dirichlet_energy(
    const std::vector<std::vector<double>>& lap,
    const std::vector<double>& x) {
  const std::size_t dim = x.size();
  double quad = 0.0;
  for (std::size_t i = 0; i < dim; ++i) {
    double lx_i = 0.0;
    for (std::size_t j = 0; j < dim; ++j) lx_i += lap[i][j] * x[j];
    quad += x[i] * lx_i;
  }
  return 0.5 * quad;
}

struct SheafRegimeResult {
  std::size_t dim_h0 = 0;
  double lambda_min = 0.0;
  double spectral_gap_nonzero = 0.0;
  double initial_variance = 0.0;
  double final_variance = 0.0;
  double initial_energy = 0.0;
  double final_energy = 0.0;
  double final_norm_sq = 0.0;
  std::vector<double> variance_curve;
  std::vector<double> energy_curve;
};

[[nodiscard]] inline SheafRegimeResult simulate_sheaf_diffusion(
    std::size_t n_vertices,
    const std::vector<SheafEdge2D>& edges,
    const std::vector<double>& x0,
    const std::vector<double>& time_grid) {
  SheafRegimeResult out;
  const std::size_t dim = 2 * n_vertices;
  const auto lap = build_sheaf_laplacian_2d(n_vertices, edges);
  const auto eig = jacobi_symmetric_eigen(lap);

  out.lambda_min = std::max(0.0, eig.values[0]);
  std::size_t h0 = 0;
  double first_pos = 0.0;
  for (double ev : eig.values) {
    if (ev < 1e-9) {
      ++h0;
    } else if (first_pos == 0.0) {
      first_pos = ev;
    }
  }
  out.dim_h0 = h0;
  out.spectral_gap_nonzero = first_pos;

  // Spectral coefficients c_k = v_k^T x0
  std::vector<double> coeff(dim, 0.0);
  for (std::size_t k = 0; k < dim; ++k) {
    double dot = 0.0;
    for (std::size_t i = 0; i < dim; ++i) dot += eig.vectors[k][i] * x0[i];
    coeff[k] = dot;
  }

  out.variance_curve.reserve(time_grid.size());
  out.energy_curve.reserve(time_grid.size());
  std::vector<double> xt(dim, 0.0);
  for (double t : time_grid) {
    std::fill(xt.begin(), xt.end(), 0.0);
    for (std::size_t k = 0; k < dim; ++k) {
      const double w = coeff[k] * std::exp(-std::max(0.0, eig.values[k]) * t);
      for (std::size_t i = 0; i < dim; ++i) xt[i] += w * eig.vectors[k][i];
    }
    out.variance_curve.push_back(spatial_opinion_variance(xt, n_vertices));
    out.energy_curve.push_back(sheaf_dirichlet_energy(lap, xt));
  }
  out.initial_variance = out.variance_curve.front();
  out.final_variance = out.variance_curve.back();
  out.initial_energy = out.energy_curve.front();
  out.final_energy = out.energy_curve.back();
  double n2 = 0.0;
  for (double val : xt) n2 += val * val;
  out.final_norm_sq = n2;
  return out;
}

struct SheafOversmoothingTriadReport {
  double rotation_angle_phi = 0.0;
  std::vector<double> time_grid;
  SheafRegimeResult trivial_oversmoothing;
  SheafRegimeResult balanced_pluralistic;
  SheafRegimeResult frustrated_stalemate;
  double frustrated_cycle_lambda_min = 0.0;
  double frustrated_cycle_exact_formula = 0.0;  // 2 * (1 - cos(phi / 3)) on frustrated C_3
  double frustrated_cycle_formula_err = 0.0;
  bool diversity_preserved_under_balanced = false;
  bool trivial_oversmoothed = false;
  bool frustration_collapses_h0 = false;
};

[[nodiscard]] inline SheafOversmoothingTriadReport audit_sheaf_oversmoothing_triad(
    double phi = 2.0943951023931953,  // 2*pi/3 = 120 deg
    double t_max = 18.0,
    std::size_t n_steps = 25) {
  SheafOversmoothingTriadReport rep;
  rep.rotation_angle_phi = phi;
  rep.time_grid.reserve(n_steps);
  for (std::size_t s = 0; s < n_steps; ++s) {
    rep.time_grid.push_back(t_max * static_cast<double>(s) / static_cast<double>(n_steps - 1));
  }

  // 6-node 2-community graph: Cluster A={0,1,2} (K_3), Cluster B={3,4,5} (K_3), bridges (1,3) & (2,4)
  const Mat2 I2 = mat2_identity();
  const Mat2 Rphi = mat2_rotation(phi);
  const std::vector<SheafEdge2D> base_intra = {
      {0, 1, I2, I2}, {1, 2, I2, I2}, {2, 0, I2, I2},
      {3, 4, I2, I2}, {4, 5, I2, I2}, {5, 3, I2, I2},
  };

  auto e_trivial = base_intra;
  e_trivial.push_back({1, 3, I2, I2});
  e_trivial.push_back({2, 4, I2, I2});

  auto e_balanced = base_intra;
  e_balanced.push_back({1, 3, Rphi, I2});
  e_balanced.push_back({2, 4, Rphi, I2});

  auto e_frustrated = base_intra;
  e_frustrated.push_back({1, 3, Rphi, I2});
  e_frustrated.push_back({2, 4, I2, I2});

  // Initial polarized 2D opinions across clusters A and B (non-zero projection onto both trivial & balanced kernels)
  const std::vector<double> x0 = {
      1.0,  0.2,   0.9,  0.1,   1.1, -0.1,
     -0.6,  0.9,  -0.5,  0.8,  -0.7,  1.0,
  };

  rep.trivial_oversmoothing = simulate_sheaf_diffusion(6, e_trivial, x0, rep.time_grid);
  rep.balanced_pluralistic = simulate_sheaf_diffusion(6, e_balanced, x0, rep.time_grid);
  rep.frustrated_stalemate = simulate_sheaf_diffusion(6, e_frustrated, x0, rep.time_grid);

  // Exact analytical cycle frustration check on C_3 with holonomy R(phi):
  // Exact smallest eigenvalue of L_F on C_n with holonomy phi is 2*(1 - cos(phi / n))!
  const std::vector<SheafEdge2D> c3_frust = {
      {0, 1, I2, I2}, {1, 2, I2, I2}, {2, 0, Rphi, I2},
  };
  const auto eig_c3 = jacobi_symmetric_eigen(build_sheaf_laplacian_2d(3, c3_frust));
  rep.frustrated_cycle_lambda_min = eig_c3.values[0];
  rep.frustrated_cycle_exact_formula = 2.0 * (1.0 - std::cos(phi / 3.0));
  rep.frustrated_cycle_formula_err = std::abs(rep.frustrated_cycle_lambda_min - rep.frustrated_cycle_exact_formula);

  rep.trivial_oversmoothed = (rep.trivial_oversmoothing.dim_h0 == 2 && rep.trivial_oversmoothing.final_variance < 1e-4);
  rep.diversity_preserved_under_balanced = (rep.balanced_pluralistic.dim_h0 == 2 &&
                                            rep.balanced_pluralistic.final_energy < 1e-4 &&
                                            rep.balanced_pluralistic.final_variance > 0.1);
  rep.frustration_collapses_h0 = (rep.frustrated_stalemate.dim_h0 == 0 &&
                                  rep.frustrated_stalemate.lambda_min > 1e-4 &&
                                  rep.frustrated_stalemate.final_norm_sq < 1e-2);
  return rep;
}

}  // namespace ploke::sheaf_diffusion_dynamics
