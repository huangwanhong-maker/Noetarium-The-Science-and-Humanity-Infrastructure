#pragma once

// phainein::hodge_signal_scattering — Exact Discrete 1-Hodge Simplicial Signal
// Processing (Gradient / Curl / Harmonic Orthogonal Decomposition, Chain Identity B1 B2 = 0,
// Parseval Energy Conservation, and Topological Harmonic-Preserving Spectral Filtering).
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace phainein::hodge_signal_scattering {

struct SymEig {
  std::vector<double> values;
  std::vector<std::vector<double>> vectors;  // vectors[col][row]
};

[[nodiscard]] inline SymEig jacobi_sym(std::vector<std::vector<double>> a, int max_sweeps = 120) {
  const std::size_t n = a.size();
  std::vector<std::vector<double>> v(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) v[i][i] = 1.0;

  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    for (std::size_t p = 0; p < n; ++p)
      for (std::size_t q = p + 1; q < n; ++q)
        max_off = std::max(max_off, std::abs(a[p][q]));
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
  std::sort(idx.begin(), idx.end(), [](const auto& l, const auto& r) { return l.first < r.first; });
  SymEig res;
  res.values.resize(n);
  res.vectors.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t col = 0; col < n; ++col) {
    res.values[col] = idx[col].first;
    const std::size_t o = idx[col].second;
    for (std::size_t row = 0; row < n; ++row) res.vectors[col][row] = v[row][o];
  }
  return res;
}

[[nodiscard]] inline double dot_vec(const std::vector<double>& a, const std::vector<double>& b) {
  double s = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
  return s;
}

[[nodiscard]] inline std::vector<double> project_onto_image(
    const std::vector<std::vector<double>>& mat,
    const std::vector<double>& f) {
  const std::size_t n = f.size();
  const auto eig = jacobi_sym(mat);
  std::vector<double> out(n, 0.0);
  for (std::size_t k = 0; k < n; ++k) {
    if (eig.values[k] > 1e-9) {
      const double c = dot_vec(eig.vectors[k], f);
      for (std::size_t i = 0; i < n; ++i) out[i] += c * eig.vectors[k][i];
    }
  }
  return out;
}

struct HodgeScatteringReport {
  std::size_t n_vertices = 0;
  std::size_t n_edges = 0;
  std::size_t n_triangles = 0;
  std::size_t betti_1 = 0;
  double boundary_sq_err = 0.0;        // max |B1 * B2| == 0
  double total_energy = 0.0;           // ||f||^2
  double grad_energy = 0.0;            // ||f_grad||^2
  double curl_energy = 0.0;            // ||f_curl||^2
  double harm_energy = 0.0;            // ||f_harm||^2
  double grad_fraction = 0.0;
  double curl_fraction = 0.0;
  double harm_fraction = 0.0;
  double parseval_err = 0.0;           // | ||f||^2 - (||f_g||^2 + ||f_c||^2 + ||f_h||^2) |
  double max_orthogonality_err = 0.0;  // max pairwise inner product
  double harmonic_filter_invariance_err = 0.0;  // ||exp(-t L1) f_harm - f_harm||
  double filtered_nonharm_attenuation = 0.0;    // ||exp(-t L1) (f_g+f_c)|| / ||f_g+f_c||
  bool hodge_certified = false;
  std::vector<double> f_grad;
  std::vector<double> f_curl;
  std::vector<double> f_harm;
  std::vector<double> filter_t_grid;
  std::vector<double> filter_total_energy_curve;
  std::vector<double> filter_harm_energy_curve;
};

// Canonical 6-node, 8-edge, 2-triangle ring-with-wings simplicial complex:
//   Vertices: 0,1,2,3 (central hollow 4-cycle ring -> beta_1 = 1!)
//   Filled wings: triangle (0,1,4) and triangle (2,3,5) -> non-trivial 2D curl space!
//   Edges (8): 0:(0,1), 1:(1,2), 2:(2,3), 3:(3,0), 4:(0,4), 5:(1,4), 6:(2,5), 7:(3,5)
//   Triangles (2): T0=(0,1,4) [+e0, +e5, -e4], T1=(2,3,5) [+e2, +e7, -e6]
[[nodiscard]] inline HodgeScatteringReport audit_canonical_hodge_scattering(
    double w_grad = 1.0,
    double w_curl = 0.80,
    double w_harm = 0.65,
    double filter_time = 1.50) {
  const std::size_t nv = 6;
  const std::size_t ne = 8;
  const std::size_t nt = 2;
  const std::array<std::pair<std::size_t, std::size_t>, 8> edges = {{
      {0, 1}, {1, 2}, {2, 3}, {3, 0}, {0, 4}, {1, 4}, {2, 5}, {3, 5},
  }};

  // B1 (6 x 8): (B1)_{v,e} = +1 at head, -1 at tail
  std::vector<std::vector<double>> b1(nv, std::vector<double>(ne, 0.0));
  for (std::size_t e = 0; e < ne; ++e) {
    b1[edges[e].first][e] = -1.0;
    b1[edges[e].second][e] = 1.0;
  }

  // B2 (8 x 2): boundary of T0=(0,1,4) is e0 + e5 - e4; boundary of T1=(2,3,5) is e2 + e7 - e6
  std::vector<std::vector<double>> b2(ne, std::vector<double>(nt, 0.0));
  b2[0][0] = 1.0; b2[5][0] = 1.0; b2[4][0] = -1.0;
  b2[2][1] = 1.0; b2[7][1] = 1.0; b2[6][1] = -1.0;

  // Verify exact chain complex identity B1 * B2 = 0
  double b1b2_err = 0.0;
  for (std::size_t v = 0; v < nv; ++v) {
    for (std::size_t t = 0; t < nt; ++t) {
      double s = 0.0;
      for (std::size_t e = 0; e < ne; ++e) s += b1[v][e] * b2[e][t];
      b1b2_err = std::max(b1b2_err, std::abs(s));
    }
  }

  // L1_down = B1^T B1, L1_up = B2 B2^T, L1 = L1_down + L1_up
  std::vector<std::vector<double>> l_down(ne, std::vector<double>(ne, 0.0));
  std::vector<std::vector<double>> l_up(ne, std::vector<double>(ne, 0.0));
  std::vector<std::vector<double>> l1(ne, std::vector<double>(ne, 0.0));
  for (std::size_t i = 0; i < ne; ++i) {
    for (std::size_t j = 0; j < ne; ++j) {
      double d = 0.0, u = 0.0;
      for (std::size_t v = 0; v < nv; ++v) d += b1[v][i] * b1[v][j];
      for (std::size_t t = 0; t < nt; ++t) u += b2[i][t] * b2[j][t];
      l_down[i][j] = d;
      l_up[i][j] = u;
      l1[i][j] = d + u;
    }
  }

  const auto eig_l1 = jacobi_sym(l1);
  std::size_t betti1 = 0;
  std::vector<double> harm_basis(ne, 0.0);
  for (std::size_t k = 0; k < ne; ++k) {
    if (eig_l1.values[k] < 1e-9) {
      ++betti1;
      harm_basis = eig_l1.vectors[k];
    }
  }

  // Construct composite edge flow f = w_grad * (B1^T phi) + w_curl * (B2 psi) + w_harm * harm_basis
  const std::array<double, 6> phi = {1.2, 0.4, -0.6, -1.0, 0.8, -0.8};
  const std::array<double, 2> psi = {1.0, -0.7};
  std::vector<double> f(ne, 0.0);
  for (std::size_t e = 0; e < ne; ++e) {
    double fg = 0.0;
    for (std::size_t v = 0; v < nv; ++v) fg += b1[v][e] * phi[v];
    double fc = b2[e][0] * psi[0] + b2[e][1] * psi[1];
    f[e] = w_grad * fg + w_curl * fc + w_harm * harm_basis[e];
  }

  const auto f_grad = project_onto_image(l_down, f);
  const auto f_curl = project_onto_image(l_up, f);
  std::vector<double> f_harm(ne, 0.0);
  for (std::size_t e = 0; e < ne; ++e) f_harm[e] = f[e] - f_grad[e] - f_curl[e];

  HodgeScatteringReport rep;
  rep.n_vertices = nv;
  rep.n_edges = ne;
  rep.n_triangles = nt;
  rep.betti_1 = betti1;
  rep.boundary_sq_err = b1b2_err;
  rep.total_energy = dot_vec(f, f);
  rep.grad_energy = dot_vec(f_grad, f_grad);
  rep.curl_energy = dot_vec(f_curl, f_curl);
  rep.harm_energy = dot_vec(f_harm, f_harm);
  if (rep.total_energy > 1e-14) {
    rep.grad_fraction = rep.grad_energy / rep.total_energy;
    rep.curl_fraction = rep.curl_energy / rep.total_energy;
    rep.harm_fraction = rep.harm_energy / rep.total_energy;
  }
  rep.parseval_err = std::abs(rep.total_energy - (rep.grad_energy + rep.curl_energy + rep.harm_energy));
  rep.max_orthogonality_err = std::max({
      std::abs(dot_vec(f_grad, f_curl)),
      std::abs(dot_vec(f_grad, f_harm)),
      std::abs(dot_vec(f_curl, f_harm)),
  });

  // Exact spectral heat filter exp(-t L1) f across time grid
  auto apply_heat = [&](const std::vector<double>& vec, double t) {
    std::vector<double> out(ne, 0.0);
    for (std::size_t k = 0; k < ne; ++k) {
      const double c = dot_vec(eig_l1.vectors[k], vec) * std::exp(-std::max(0.0, eig_l1.values[k]) * t);
      for (std::size_t i = 0; i < ne; ++i) out[i] += c * eig_l1.vectors[k][i];
    }
    return out;
  };

  const auto fh_filt = apply_heat(f_harm, filter_time);
  double h_inv_err = 0.0;
  for (std::size_t i = 0; i < ne; ++i) h_inv_err = std::max(h_inv_err, std::abs(fh_filt[i] - f_harm[i]));
  rep.harmonic_filter_invariance_err = h_inv_err;

  std::vector<double> f_nonharm(ne, 0.0);
  for (std::size_t i = 0; i < ne; ++i) f_nonharm[i] = f_grad[i] + f_curl[i];
  const auto fnh_filt = apply_heat(f_nonharm, filter_time);
  const double nh_norm = std::sqrt(std::max(dot_vec(f_nonharm, f_nonharm), 1e-30));
  rep.filtered_nonharm_attenuation = std::sqrt(dot_vec(fnh_filt, fnh_filt)) / nh_norm;

  for (int s = 0; s <= 20; ++s) {
    const double t = 2.5 * static_cast<double>(s) / 20.0;
    const auto ft = apply_heat(f, t);
    const auto fht = apply_heat(f_harm, t);
    rep.filter_t_grid.push_back(t);
    rep.filter_total_energy_curve.push_back(dot_vec(ft, ft));
    rep.filter_harm_energy_curve.push_back(dot_vec(fht, fht));
  }

  rep.f_grad = f_grad;
  rep.f_curl = f_curl;
  rep.f_harm = f_harm;
  rep.hodge_certified = (rep.betti_1 == 1 &&
                         rep.boundary_sq_err < 1e-14 &&
                         rep.parseval_err < 1e-12 &&
                         rep.max_orthogonality_err < 1e-12 &&
                         rep.harmonic_filter_invariance_err < 1e-12);
  return rep;
}

}  // namespace phainein::hodge_signal_scattering
