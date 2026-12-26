#pragma once

// phainein::catalytic_resource_petz — Resource Theories, Lorenz / Catalytic Majorization
// (Jonathan-Plenio / Klimesh-Turgut Catalytic Trumping) & Classical/Quantum Petz Transpose
// Recovery Map with Exact Coarse-Graining Data-Processing Recovery Equality.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::catalytic_resource_petz {

struct CatalyticMajorizationReport {
  bool direct_x_maj_y{false};
  bool direct_y_maj_x{false};
  bool directly_incomparable{false};
  bool catalytic_xc_maj_yc{false};
  double shannon_entropy_x{0.0};
  double shannon_entropy_y{0.0};
  double min_catalytic_margin{0.0};  // min_k (sum_{i<=k} (y*c)_i - sum_{i<=k} (x*c)_i) >= 0
  std::vector<double> lorenz_x_direct;
  std::vector<double> lorenz_y_direct;
  std::vector<double> lorenz_xc;
  std::vector<double> lorenz_yc;
};

struct PetzRecoveryReport {
  double kl_fine{0.0};
  double kl_coarse{0.0};
  double dpi_drop{0.0};               // D_KL(rho || sigma) - D_KL(T rho || T sigma) >= 0
  double kl_petz_recovery{0.0};       // D_KL(rho || R(T rho))
  double recovery_gap_residual{0.0};  // exact == 0 for deterministic coarse-graining, >= 0 in general
  double prior_preservation_err{0.0}; // ||R(T sigma) - sigma||_1 == 0
  double sufficient_recovery_err{0.0};// ||R(T rho_suff) - rho_suff||_1 == 0
  bool dpi_holds{false};
  bool petz_bound_holds{false};
};

inline std::vector<double> sorted_desc(std::vector<double> v) {
  std::sort(v.begin(), v.end(), [](double a, double b) { return a > b; });
  return v;
}

inline std::vector<double> partial_sums(const std::vector<double>& v) {
  std::vector<double> ps(v.size(), 0.0);
  double acc = 0.0;
  for (std::size_t i = 0; i < v.size(); ++i) {
    acc += v[i];
    ps[i] = acc;
  }
  return ps;
}

// Check exact majorization x <=_maj y (x is more equal / spread out than y).
inline bool is_majorized_by(const std::vector<double>& x, const std::vector<double>& y, double tol = 1e-12) {
  if (x.size() != y.size() || x.empty()) return false;
  const auto xs = partial_sums(sorted_desc(x));
  const auto ys = partial_sums(sorted_desc(y));
  if (std::abs(xs.back() - ys.back()) > tol) return false;
  for (std::size_t i = 0; i + 1 < xs.size(); ++i) {
    if (xs[i] > ys[i] + tol) return false;
  }
  return true;
}

inline std::vector<double> tensor_prod(const std::vector<double>& a, const std::vector<double>& b) {
  std::vector<double> out;
  out.reserve(a.size() * b.size());
  for (double x : a) {
    for (double y : b) out.push_back(x * y);
  }
  return out;
}

inline double shannon_entropy(const std::vector<double>& p) {
  double h = 0.0;
  for (double x : p) {
    if (x > 1e-15) h -= x * std::log(x);
  }
  return h;
}

inline double kl_div(const std::vector<double>& p, const std::vector<double>& q) {
  double acc = 0.0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    if (p[i] > 1e-15) acc += p[i] * std::log(p[i] / std::max(q[i], 1e-15));
  }
  return acc;
}

// 1. Canonical Jonathan-Plenio catalytic majorization trumping:
// x = (0.4, 0.4, 0.1, 0.1), y = (0.5, 0.25, 0.25, 0.0), catalyst c = (c0, 1 - c0) (canonical c0 = 0.6).
inline CatalyticMajorizationReport audit_catalytic_majorization(double catalyst_p = 0.60) {
  CatalyticMajorizationReport rep;
  const double cp = std::clamp(catalyst_p, 0.05, 0.95);
  const std::vector<double> x = {0.40, 0.40, 0.10, 0.10};
  const std::vector<double> y = {0.50, 0.25, 0.25, 0.00};
  const std::vector<double> c = {cp, 1.0 - cp};

  rep.lorenz_x_direct = partial_sums(sorted_desc(x));
  rep.lorenz_y_direct = partial_sums(sorted_desc(y));
  rep.direct_x_maj_y = is_majorized_by(x, y);
  rep.direct_y_maj_x = is_majorized_by(y, x);
  rep.directly_incomparable = (!rep.direct_x_maj_y) && (!rep.direct_y_maj_x);

  const auto xc = tensor_prod(x, c);
  const auto yc = tensor_prod(y, c);
  rep.lorenz_xc = partial_sums(sorted_desc(xc));
  rep.lorenz_yc = partial_sums(sorted_desc(yc));
  rep.catalytic_xc_maj_yc = is_majorized_by(xc, yc);

  double min_margin = 1e9;
  for (std::size_t i = 0; i < rep.lorenz_xc.size(); ++i) {
    min_margin = std::min(min_margin, rep.lorenz_yc[i] - rep.lorenz_xc[i]);
  }
  rep.min_catalytic_margin = min_margin;
  rep.shannon_entropy_x = shannon_entropy(x);
  rep.shannon_entropy_y = shannon_entropy(y);
  return rep;
}

// 2. Exact Petz transpose recovery map R_{sigma, T}(y)_j = sum_i (sigma_j T_{ij} / (T sigma)_i) y_i.
// When mix_noise == 0, T is exact 4 -> 2 deterministic block coarse-graining ({0,1} -> 0, {2,3} -> 1),
// where the Petz recovery inequality tightens to an EXACT equality:
//   D_KL(rho || sigma) - D_KL(T rho || T sigma) == D_KL(rho || R(T rho))!
inline PetzRecoveryReport audit_petz_recovery(double asymmetry = 0.25, double mix_noise = 0.0) {
  PetzRecoveryReport rep;
  const double a = std::clamp(asymmetry, 0.0, 0.40);
  const double eps = std::clamp(mix_noise, 0.0, 0.45);
  const std::vector<double> sigma = {0.25, 0.25, 0.25, 0.25};
  const std::vector<double> rho = {0.25 + a, 0.25 - a, 0.30, 0.20};
  // Sufficient state (block-proportional to sigma on {0,1} and {2,3})
  const std::vector<double> rho_suff = {0.35, 0.35, 0.15, 0.15};

  // Column-stochastic channel T (2 x 4)
  const double t[2][4] = {
      {1.0 - eps, 1.0 - eps, eps, eps},
      {eps, eps, 1.0 - eps, 1.0 - eps},
  };

  auto apply_T = [&](const std::vector<double>& p) {
    std::vector<double> out(2, 0.0);
    for (int i = 0; i < 2; ++i) {
      for (int j = 0; j < 4; ++j) out[i] += t[i][j] * p[j];
    }
    return out;
  };

  const auto tau_sigma = apply_T(sigma);
  const auto tau_rho = apply_T(rho);
  const auto tau_suff = apply_T(rho_suff);

  // Petz transpose recovery channel R (4 x 2)
  auto apply_R = [&](const std::vector<double>& q) {
    std::vector<double> out(4, 0.0);
    for (int j = 0; j < 4; ++j) {
      for (int i = 0; i < 2; ++i) {
        out[j] += (sigma[j] * t[i][j] / std::max(tau_sigma[i], 1e-15)) * q[i];
      }
    }
    return out;
  };

  const auto rec_sigma = apply_R(tau_sigma);
  const auto rec_rho = apply_R(tau_rho);
  const auto rec_suff = apply_R(tau_suff);

  double err_sig = 0.0, err_suff = 0.0;
  for (int j = 0; j < 4; ++j) {
    err_sig += std::abs(rec_sigma[j] - sigma[j]);
    err_suff += std::abs(rec_suff[j] - rho_suff[j]);
  }

  rep.kl_fine = kl_div(rho, sigma);
  rep.kl_coarse = kl_div(tau_rho, tau_sigma);
  rep.dpi_drop = rep.kl_fine - rep.kl_coarse;
  rep.kl_petz_recovery = kl_div(rho, rec_rho);
  rep.recovery_gap_residual = rep.dpi_drop - rep.kl_petz_recovery;
  rep.prior_preservation_err = err_sig;
  rep.sufficient_recovery_err = err_suff;
  rep.dpi_holds = (rep.dpi_drop >= -1e-13);
  rep.petz_bound_holds = (rep.recovery_gap_residual >= -1e-13);
  return rep;
}

}  // namespace phainein::catalytic_resource_petz
