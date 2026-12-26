#pragma once

// klimax::schrodinger_bridges — Discrete Graph & Network Schrodinger Bridges
// (Entropic Dynamic Optimal Transport via Exact Fortet-Sinkhorn Potentials,
// KL Divergence Minimization, and Chapman-Kolmogorov Bridge Interpolation).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace klimax::schrodinger_bridges {

using Matrix = std::vector<std::vector<double>>;

struct SchrodingerBridgeResult {
  std::size_t n{0};
  int iterations{0};
  bool converged{false};
  double row_marginal_err{0.0};
  double col_marginal_err{0.0};
  double kl_bridge_to_prior{0.0};   // D_KL(Pi* || diag(mu0) K)
  double kl_product_to_prior{0.0};  // D_KL(mu0 x mu1 || diag(mu0) K) >= kl_bridge_to_prior
  double kl_optimality_gain{0.0};   // kl_product_to_prior - kl_bridge_to_prior >= 0
  double max_interp_mass_err{0.0};  // max_t |sum_i rho_t(i) - 1|
  std::vector<double> f_hat;        // left potential
  std::vector<double> g_pot;        // right potential
  Matrix coupling_pi;               // optimal joint bridge coupling Pi*(i, j)
  std::vector<std::vector<double>> interp_densities;  // M+1 time slices from mu0 to mu1
};

inline Matrix mat_mul(const Matrix& a, const Matrix& b) {
  const std::size_t n = a.size();
  Matrix c(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t k = 0; k < n; ++k) {
      const double aik = a[i][k];
      for (std::size_t j = 0; j < n; ++j) c[i][j] += aik * b[k][j];
    }
  }
  return c;
}

inline Matrix mat_pow(Matrix base, std::size_t p) {
  const std::size_t n = base.size();
  Matrix res(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) res[i][i] = 1.0;
  while (p > 0) {
    if (p & 1u) res = mat_mul(res, base);
    base = mat_mul(base, base);
    p >>= 1u;
  }
  return res;
}

// Build strictly positive reversible Markov heat step kernel on an undirected weighted graph:
//   K_step(i, j) = (1 - alpha) * I + alpha * P_rw, where P_rw is lazy random walk.
// Applying M steps produces K_M = (K_step)^M strictly positive for connected graphs.
inline Matrix make_graph_markov_step(const Matrix& adj, double step_alpha = 0.40) {
  const std::size_t n = adj.size();
  Matrix k(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    double deg = 0.0;
    for (std::size_t j = 0; j < n; ++j) deg += adj[i][j];
    if (deg <= 1e-15) {
      k[i][i] = 1.0;
    } else {
      for (std::size_t j = 0; j < n; ++j) {
        k[i][j] = step_alpha * (adj[i][j] / deg);
      }
      k[i][i] += (1.0 - step_alpha);
    }
  }
  return k;
}

// Solve the Discrete Dynamic Graph Schrodinger Bridge between initial distribution mu0 and
// target distribution mu1 over `num_steps` Markov transitions governed by `step_kernel` K_step:
//   Prior joint path measure endpoints: Q(i, j) = mu0(i) * (K_step^M)(i, j).
//   Optimal bridge endpoints: Pi*(i, j) = f_hat(i) * K_M(i, j) * g(j)
//   satisfying Pi* 1 = mu0, (Pi*)^T 1 = mu1, and minimizing D_KL(Pi || Q).
// Intermediate bridge densities at discrete time s in {0..M}:
//   rho_s(x) = ( (K_step^s)^T f_hat )(x) * ( K_step^{M-s} g )(x).
inline SchrodingerBridgeResult solve_graph_schrodinger_bridge(
    const Matrix& step_kernel,
    const std::vector<double>& mu0,
    const std::vector<double>& mu1,
    std::size_t num_steps = 6,
    int max_iters = 400,
    double tol = 1e-12) {
  SchrodingerBridgeResult out;
  const std::size_t n = mu0.size();
  out.n = n;
  if (n == 0 || mu1.size() != n || step_kernel.size() != n) return out;

  const Matrix km = mat_pow(step_kernel, num_steps);
  std::vector<double> f(n, 1.0);
  std::vector<double> g(n, 1.0);

  for (int it = 1; it <= max_iters; ++it) {
    // Update f_i = mu0_i / (K_M g)_i
    for (std::size_t i = 0; i < n; ++i) {
      double kg = 0.0;
      for (std::size_t j = 0; j < n; ++j) kg += km[i][j] * g[j];
      f[i] = (mu0[i] > 0.0 && kg > 1e-300) ? (mu0[i] / kg) : 0.0;
    }
    // Update g_j = mu1_j / (K_M^T f)_j
    for (std::size_t j = 0; j < n; ++j) {
      double ktf = 0.0;
      for (std::size_t i = 0; i < n; ++i) ktf += km[i][j] * f[i];
      g[j] = (mu1[j] > 0.0 && ktf > 1e-300) ? (mu1[j] / ktf) : 0.0;
    }
    // Check marginal errors
    double r_err = 0.0;
    double c_err = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      double rs = 0.0;
      for (std::size_t j = 0; j < n; ++j) rs += f[i] * km[i][j] * g[j];
      r_err = std::max(r_err, std::abs(rs - mu0[i]));
    }
    for (std::size_t j = 0; j < n; ++j) {
      double cs = 0.0;
      for (std::size_t i = 0; i < n; ++i) cs += f[i] * km[i][j] * g[j];
      c_err = std::max(c_err, std::abs(cs - mu1[j]));
    }
    out.iterations = it;
    out.row_marginal_err = r_err;
    out.col_marginal_err = c_err;
    if (std::max(r_err, c_err) < tol) {
      out.converged = true;
      break;
    }
  }

  out.f_hat = f;
  out.g_pot = g;
  out.coupling_pi.assign(n, std::vector<double>(n, 0.0));
  double kl_opt = 0.0;
  double kl_prod = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      const double pij = f[i] * km[i][j] * g[j];
      const double qij = mu0[i] * km[i][j];
      const double prod_ij = mu0[i] * mu1[j];
      out.coupling_pi[i][j] = pij;
      if (pij > 1e-300 && qij > 1e-300) kl_opt += pij * std::log(pij / qij);
      if (prod_ij > 1e-300 && qij > 1e-300) kl_prod += prod_ij * std::log(prod_ij / qij);
    }
  }
  out.kl_bridge_to_prior = std::max(0.0, kl_opt);
  out.kl_product_to_prior = std::max(0.0, kl_prod);
  out.kl_optimality_gain = out.kl_product_to_prior - out.kl_bridge_to_prior;

  // Dynamic Chapman-Kolmogorov interpolation densities rho_s for s = 0..num_steps
  std::vector<std::vector<double>> fwd(num_steps + 1, std::vector<double>(n, 0.0));
  std::vector<std::vector<double>> bwd(num_steps + 1, std::vector<double>(n, 0.0));
  fwd[0] = f;
  bwd[num_steps] = g;
  for (std::size_t s = 0; s < num_steps; ++s) {
    for (std::size_t j = 0; j < n; ++j) {
      double acc = 0.0;
      for (std::size_t i = 0; i < n; ++i) acc += fwd[s][i] * step_kernel[i][j];
      fwd[s + 1][j] = acc;
    }
  }
  for (std::size_t s = num_steps; s > 0; --s) {
    for (std::size_t i = 0; i < n; ++i) {
      double acc = 0.0;
      for (std::size_t j = 0; j < n; ++j) acc += step_kernel[i][j] * bwd[s][j];
      bwd[s - 1][i] = acc;
    }
  }

  out.interp_densities.resize(num_steps + 1, std::vector<double>(n, 0.0));
  double max_mass_err = 0.0;
  for (std::size_t s = 0; s <= num_steps; ++s) {
    double sum_s = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      out.interp_densities[s][i] = fwd[s][i] * bwd[s][i];
      sum_s += out.interp_densities[s][i];
    }
    max_mass_err = std::max(max_mass_err, std::abs(sum_s - 1.0));
  }
  out.max_interp_mass_err = max_mass_err;
  return out;
}

}  // namespace klimax::schrodinger_bridges
