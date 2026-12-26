#pragma once

// ploke::non_hermitian_skin — Non-Hermitian Hatano-Nelson Asymmetric Transport,
// Exact Imaginary-Gauge Similarity Transformation, Bulk-Boundary Spectral Winding
// Correspondence, Exponential Skin Localization, and PT-Symmetric Exceptional Points.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

namespace ploke::non_hermitian_skin {

constexpr double kPi = 3.14159265358979323846;

struct HatanoNelsonReport {
  std::size_t n_sites{10};
  double t_right{1.8};
  double t_left{0.6};
  double reciprocal_hopping{0.0};     // sqrt(t_right * t_left)
  double skin_inverse_length{0.0};    // 0.5 * ln(t_right / t_left)
  double similarity_hermitian_err{0.0};
  double obc_eigen_max_residual{0.0};
  double obc_spectral_radius{0.0};
  double pbc_spectral_radius{0.0};
  double pbc_ellipse_area{0.0};       // pi * |t_right^2 - t_left^2|
  int winding_number_at_origin{0};
  double right_half_skin_weight{0.0}; // fraction of ground-mode |psi|^2 in right half
  bool skin_effect_active{false};
  std::vector<double> obc_eigenvalues;
  std::vector<double> ground_mode_density;
  std::vector<double> pbc_re;
  std::vector<double> pbc_im;
};

struct PTSymmetricDimerReport {
  double coupling_g{1.0};
  double gain_loss_gamma{0.6};
  bool pt_unbroken{true};
  bool at_exceptional_point{false};
  double discriminant{0.0};  // g^2 - gamma^2
  std::complex<double> lambda_plus{0.0, 0.0};
  std::complex<double> lambda_minus{0.0, 0.0};
  double splitting_re{0.0};
  double splitting_im{0.0};
};

// Exact open-boundary Hatano-Nelson chain H_OBC of size N:
//   H(j+1, j) = t_right  (rightward flow j -> j+1)
//   H(j, j+1) = t_left   (leftward flow j+1 -> j)
// Similarity transform S = diag(r^0, ..., r^{N-1}) with r = sqrt(t_right / t_left)
// satisfies (S^{-1} H S)_{j+1, j} = r^{-1} t_right = sqrt(t_right * t_left) and
// (S^{-1} H S)_{j, j+1} = r t_left = sqrt(t_right * t_left), symmetrizing H_OBC identically!
inline HatanoNelsonReport analyze_hatano_nelson(
    std::size_t n_sites = 10, double t_right = 1.8, double t_left = 0.6) {
  HatanoNelsonReport rep;
  rep.n_sites = n_sites;
  rep.t_right = t_right;
  rep.t_left = t_left;
  if (n_sites < 2 || t_right <= 0.0 || t_left <= 0.0) return rep;

  const double t_geo = std::sqrt(t_right * t_left);
  const double r = std::sqrt(t_right / t_left);
  rep.reciprocal_hopping = t_geo;
  rep.skin_inverse_length = 0.5 * std::log(t_right / t_left);

  // Build explicit H_OBC and check S^{-1} H_OBC S Hermiticity directly.
  std::vector<std::vector<double>> h(n_sites, std::vector<double>(n_sites, 0.0));
  for (std::size_t j = 0; j + 1 < n_sites; ++j) {
    h[j + 1][j] = t_right;
    h[j][j + 1] = t_left;
  }
  std::vector<double> r_pow(n_sites, 1.0);
  for (std::size_t j = 1; j < n_sites; ++j) r_pow[j] = r_pow[j - 1] * r;

  double max_sym_err = 0.0;
  for (std::size_t i = 0; i < n_sites; ++i) {
    for (std::size_t j = 0; j < n_sites; ++j) {
      const double sim_ij = h[i][j] * r_pow[j] / r_pow[i];
      const double sim_ji = h[j][i] * r_pow[i] / r_pow[j];
      max_sym_err = std::max(max_sym_err, std::abs(sim_ij - sim_ji));
    }
  }
  rep.similarity_hermitian_err = max_sym_err;

  // Verify all N exact real OBC eigenvalues and exponentially localized right eigenvectors:
  //   E_m = 2 * sqrt(t_right * t_left) * cos(m * pi / (N + 1)),  m = 1..N
  //   psi_m(j) = r^j * sin(m * pi * (j + 1) / (N + 1))
  rep.obc_eigenvalues.resize(n_sites);
  double max_eig_res = 0.0;
  for (std::size_t m = 1; m <= n_sites; ++m) {
    const double em = 2.0 * t_geo * std::cos(static_cast<double>(m) * kPi / static_cast<double>(n_sites + 1));
    rep.obc_eigenvalues[m - 1] = em;

    std::vector<double> psi(n_sites, 0.0);
    double norm2 = 0.0;
    for (std::size_t j = 0; j < n_sites; ++j) {
      psi[j] = r_pow[j] * std::sin(static_cast<double>(m * (j + 1)) * kPi / static_cast<double>(n_sites + 1));
      norm2 += psi[j] * psi[j];
    }
    const double inv_norm = 1.0 / std::sqrt(std::max(norm2, 1e-300));
    for (double& v : psi) v *= inv_norm;

    // Residual ||H psi - E psi||_inf
    for (std::size_t i = 0; i < n_sites; ++i) {
      double hp = 0.0;
      if (i > 0) hp += t_right * psi[i - 1];
      if (i + 1 < n_sites) hp += t_left * psi[i + 1];
      max_eig_res = std::max(max_eig_res, std::abs(hp - em * psi[i]));
    }

    if (m == 1) {
      rep.ground_mode_density.resize(n_sites);
      double right_wt = 0.0;
      for (std::size_t j = 0; j < n_sites; ++j) {
        const double d = psi[j] * psi[j];
        rep.ground_mode_density[j] = d;
        if (j >= n_sites / 2) right_wt += d;
      }
      rep.right_half_skin_weight = right_wt;
    }
  }
  rep.obc_eigen_max_residual = max_eig_res;
  rep.obc_spectral_radius = std::abs(rep.obc_eigenvalues.front());
  rep.pbc_spectral_radius = t_right + t_left;
  rep.pbc_ellipse_area = kPi * std::abs(t_right * t_right - t_left * t_left);

  // PBC Bloch loop E(k) = t_right * exp(-i*k) + t_left * exp(+i*k) and discrete winding number around E_b = 0.
  const std::size_t n_k = 64;
  double phase_sum = 0.0;
  std::complex<double> prev_e(t_right + t_left, 0.0);
  for (std::size_t s = 0; s <= n_k; ++s) {
    const double k = 2.0 * kPi * static_cast<double>(s) / static_cast<double>(n_k);
    const std::complex<double> ek((t_right + t_left) * std::cos(k),
                                  (t_left - t_right) * std::sin(k));
    rep.pbc_re.push_back(ek.real());
    rep.pbc_im.push_back(ek.imag());
    if (s > 0 && std::abs(ek) > 1e-12 && std::abs(prev_e) > 1e-12) {
      phase_sum += std::arg(ek / prev_e);
    }
    prev_e = ek;
  }
  if (std::abs(t_right - t_left) < 1e-12) {
    rep.winding_number_at_origin = 0;
  } else {
    rep.winding_number_at_origin = static_cast<int>(std::llround(phase_sum / (2.0 * kPi)));
  }
  rep.skin_effect_active = (rep.winding_number_at_origin != 0);
  return rep;
}

inline PTSymmetricDimerReport analyze_pt_symmetric_dimer(double coupling_g, double gain_loss_gamma) {
  PTSymmetricDimerReport rep;
  rep.coupling_g = coupling_g;
  rep.gain_loss_gamma = gain_loss_gamma;
  const double disc = coupling_g * coupling_g - gain_loss_gamma * gain_loss_gamma;
  rep.discriminant = disc;
  if (std::abs(disc) < 1e-12) {
    rep.at_exceptional_point = true;
    rep.pt_unbroken = false;
    rep.lambda_plus = {0.0, 0.0};
    rep.lambda_minus = {0.0, 0.0};
  } else if (disc > 0.0) {
    const double rt = std::sqrt(disc);
    rep.pt_unbroken = true;
    rep.lambda_plus = {rt, 0.0};
    rep.lambda_minus = {-rt, 0.0};
    rep.splitting_re = 2.0 * rt;
  } else {
    const double rt = std::sqrt(-disc);
    rep.pt_unbroken = false;
    rep.lambda_plus = {0.0, rt};
    rep.lambda_minus = {0.0, -rt};
    rep.splitting_im = 2.0 * rt;
  }
  return rep;
}

}  // namespace ploke::non_hermitian_skin
