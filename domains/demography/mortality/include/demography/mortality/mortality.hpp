// Parametric mortality laws (Gompertz 1825; Makeham 1860) and bilinear log-mortality forecasting
// (Lee and Carter 1992, JASA 87:659-671). Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact analytical identities): Gompertz-Makeham cumulative hazard H(x), survival S(x),
//     density f(x) = mu(x) S(x), pure-Gompertz modal age at death x_mode = (1/gamma) ln(gamma/beta),
//     mortality doubling time ln(2)/gamma, and Lee-Carter identifiability constraints sum(b_x) = 1,
//     sum(k_t) = 0 with orthogonal SVD rank-1 decomposition.
//   - Grade B (empirical demographic parameterizations): Gompertz-Makeham adult senescence fit and
//     random-walk-with-drift mortality index forecasting.

#pragma once

#include <demography/lifetable/lifetable.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace demography::mortality {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("demography::mortality: ") + what);
}
}  // namespace detail

struct GompertzMakehamParams {
  double alpha = 0.0005;   // age-independent Makeham background hazard (yr^-1), alpha >= 0
  double beta  = 0.00005;  // initial Gompertz senescence scale (yr^-1), beta > 0
  double gamma = 0.085;    // exponential senescence rate (yr^-1), gamma >= 0
};

inline double hazard(double x, const GompertzMakehamParams& p) {
  detail::require(x >= 0.0 && p.alpha >= 0.0 && p.beta >= 0.0 && p.gamma >= 0.0,
                  "non-negative age and parameters");
  return p.alpha + p.beta * std::exp(p.gamma * x);
}

inline double cumulative_hazard(double x, const GompertzMakehamParams& p) {
  detail::require(x >= 0.0 && p.alpha >= 0.0 && p.beta >= 0.0 && p.gamma >= 0.0,
                  "non-negative age and parameters");
  if (p.gamma < 1e-12) return (p.alpha + p.beta) * x;
  return p.alpha * x + (p.beta / p.gamma) * std::expm1(p.gamma * x);
}

inline double survival(double x, const GompertzMakehamParams& p) {
  return std::exp(-cumulative_hazard(x, p));
}

inline double density(double x, const GompertzMakehamParams& p) {
  return hazard(x, p) * survival(x, p);
}

// Mortality Rate Doubling Time (MRDT): exact ln(2) / gamma.
inline double doubling_time(double gamma) {
  detail::require(gamma > 0.0, "gamma must be positive");
  return std::log(2.0) / gamma;
}

// Exact modal age at death for pure Gompertz (alpha == 0, gamma > beta > 0):
// f'(x) = (mu'(x) - mu(x)^2) S(x) = 0  <=>  beta * exp(gamma * x) = gamma.
inline double gompertz_modal_age(double beta, double gamma) {
  detail::require(beta > 0.0 && gamma > 0.0, "beta > 0 and gamma > 0");
  if (gamma <= beta) return 0.0;
  return std::log(gamma / beta) / gamma;
}

// Composite Simpson quadrature for continuous life expectancy e_0 = int_0^inf S(x) dx.
inline double life_expectancy_e0(const GompertzMakehamParams& p, double max_age = 150.0, int panels = 3000) {
  detail::require(max_age > 0.0 && panels >= 2, "positive max_age and panels >= 2");
  const int N = (panels % 2 == 0) ? panels : panels + 1;
  const double h = max_age / static_cast<double>(N);
  double sum = survival(0.0, p) + survival(max_age, p);
  for (int i = 1; i < N; ++i) {
    const double x = h * static_cast<double>(i);
    sum += (i % 2 == 0 ? 2.0 : 4.0) * survival(x, p);
  }
  return (h / 3.0) * sum;
}

struct GompertzFitResult {
  GompertzMakehamParams params;
  double rmse_log_rate = 0.0;
  double r_squared     = 0.0;
};

// Exact OLS fit of pure Gompertz (alpha = 0): ln(m_x) = ln(beta) + gamma * x.
inline GompertzFitResult fit_gompertz_loglinear(const std::vector<double>& ages,
                                                const std::vector<double>& rates) {
  detail::require(ages.size() >= 2 && ages.size() == rates.size(), "need >= 2 paired ages and rates");
  const double n = static_cast<double>(ages.size());
  double sx = 0.0, sy = 0.0;
  std::vector<double> ly(ages.size());
  for (std::size_t i = 0; i < ages.size(); ++i) {
    detail::require(rates[i] > 0.0, "rates must be strictly positive");
    ly[i] = std::log(rates[i]);
    sx += ages[i];
    sy += ly[i];
  }
  const double mx = sx / n, my = sy / n;
  double sxx = 0.0, sxy = 0.0, syy = 0.0;
  for (std::size_t i = 0; i < ages.size(); ++i) {
    const double dx = ages[i] - mx;
    const double dy = ly[i] - my;
    sxx += dx * dx;
    sxy += dx * dy;
    syy += dy * dy;
  }
  detail::require(sxx > 0.0, "ages must have non-zero variance");
  const double gamma = std::max(0.0, sxy / sxx);
  const double ln_beta = my - gamma * mx;
  const double beta = std::exp(ln_beta);

  double sse = 0.0;
  for (std::size_t i = 0; i < ages.size(); ++i) {
    const double err = ly[i] - (ln_beta + gamma * ages[i]);
    sse += err * err;
  }
  return {{0.0, beta, gamma}, std::sqrt(sse / n), (syy > 1e-18 ? 1.0 - sse / syy : 1.0)};
}

// Profiled Gompertz-Makeham fit: golden-section optimization over alpha in [0, 0.999 * min(rates)]
// with exact conditional OLS on ln(m_x - alpha) for (ln beta, gamma).
inline GompertzFitResult fit_gompertz_makeham(const std::vector<double>& ages,
                                              const std::vector<double>& rates) {
  detail::require(ages.size() >= 3 && ages.size() == rates.size(), "need >= 3 paired ages and rates");
  double min_r = std::numeric_limits<double>::infinity();
  for (double r : rates) {
    detail::require(r > 0.0, "rates must be strictly positive");
    min_r = std::min(min_r, r);
  }

  auto eval_alpha = [&](double alpha) -> GompertzFitResult {
    std::vector<double> shifted(rates.size());
    for (std::size_t i = 0; i < rates.size(); ++i) shifted[i] = rates[i] - alpha;
    auto gf = fit_gompertz_loglinear(ages, shifted);
    gf.params.alpha = alpha;
    // Evaluate RMSE directly on original log(m_x)
    double sse = 0.0, sy = 0.0, syy = 0.0;
    const double n = static_cast<double>(ages.size());
    for (double r : rates) sy += std::log(r);
    const double my = sy / n;
    for (std::size_t i = 0; i < ages.size(); ++i) {
      const double y = std::log(rates[i]);
      const double yh = std::log(hazard(ages[i], gf.params));
      sse += (y - yh) * (y - yh);
      syy += (y - my) * (y - my);
    }
    gf.rmse_log_rate = std::sqrt(sse / n);
    gf.r_squared = (syy > 1e-18 ? 1.0 - sse / syy : 1.0);
    return gf;
  };

  // Coarse grid bracket + golden-section refinement
  const double hi_cap = 0.995 * min_r;
  double best_a = 0.0;
  GompertzFitResult best = eval_alpha(0.0);
  const int grid_n = 40;
  for (int i = 1; i <= grid_n; ++i) {
    const double a = hi_cap * (static_cast<double>(i) / grid_n);
    const auto cand = eval_alpha(a);
    if (cand.rmse_log_rate < best.rmse_log_rate) {
      best = cand;
      best_a = a;
    }
  }
  double lo = std::max(0.0, best_a - hi_cap / grid_n);
  double hi = std::min(hi_cap, best_a + hi_cap / grid_n);
  const double gr = (std::sqrt(5.0) - 1.0) * 0.5;
  for (int iter = 0; iter < 50; ++iter) {
    const double m1 = hi - gr * (hi - lo);
    const double m2 = lo + gr * (hi - lo);
    if (eval_alpha(m1).rmse_log_rate < eval_alpha(m2).rmse_log_rate) {
      hi = m2;
    } else {
      lo = m1;
    }
  }
  const auto refined = eval_alpha(0.5 * (lo + hi));
  return (refined.rmse_log_rate < best.rmse_log_rate) ? refined : best;
}

// ============================================================================================
// Lee-Carter (1992) Bilinear Log-Mortality Model: ln m_{x,t} = a_x + b_x k_t + eps_{x,t}
// Canonical identifiability constraints: sum_x b_x = 1, sum_t k_t = 0.
// ============================================================================================

struct LeeCarterFit {
  std::vector<double> a;       // age-specific mean log-mortality (length A)
  std::vector<double> b;       // age-specific sensitivity to k_t (length A, sum = 1)
  std::vector<double> k;       // period mortality index (length T, sum = 0)
  double singular_value_1 = 0.0;
  double explained_variance = 0.0;  // sigma_1^2 / ||M||_F^2
  double drift_theta = 0.0;         // random-walk drift (k_{T-1} - k_0) / (T - 1)
  double drift_sigma = 0.0;         // innovation standard deviation
  double max_reconstruction_error = 0.0;
};

namespace detail {
// Exact cyclic Jacobi eigendecomposition of a small symmetric matrix G (size n x n),
// returning the dominant eigenvalue and unit eigenvector.
inline void dominant_sym_eigen(const std::vector<std::vector<double>>& G_in,
                               double& eigval, std::vector<double>& eigvec) {
  const std::size_t n = G_in.size();
  auto A = G_in;
  std::vector<std::vector<double>> V(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) V[i][i] = 1.0;

  for (int sweep = 0; sweep < 60; ++sweep) {
    double off_max = 0.0;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = A[p][q];
        off_max = std::max(off_max, std::fabs(apq));
        if (std::fabs(apq) < 1e-15) continue;
        const double tau = (A[q][q] - A[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0)
                             ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                             : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;
        const double app = A[p][p], aqq = A[q][q];
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = A[q][p] = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
          if (r == p || r == q) continue;
          const double arp = A[r][p], arq = A[r][q];
          A[r][p] = A[p][r] = c * arp - s * arq;
          A[r][q] = A[q][r] = s * arp + c * arq;
        }
        for (std::size_t r = 0; r < n; ++r) {
          const double vrp = V[r][p], vrq = V[r][q];
          V[r][p] = c * vrp - s * vrq;
          V[r][q] = s * vrp + c * vrq;
        }
      }
    }
    if (off_max < 1e-14) break;
  }

  std::size_t best = 0;
  for (std::size_t i = 1; i < n; ++i) {
    if (A[i][i] > A[best][best]) best = i;
  }
  eigval = std::max(0.0, A[best][best]);
  eigvec.resize(n);
  for (std::size_t i = 0; i < n; ++i) eigvec[i] = V[i][best];
}
}  // namespace detail

// Fits Lee-Carter model to rates_x_t[age_idx][time_idx] (A >= 2 ages, T >= 2 periods).
inline LeeCarterFit fit_lee_carter(const std::vector<std::vector<double>>& rates_x_t) {
  const std::size_t A = rates_x_t.size();
  detail::require(A >= 2, "need at least 2 age groups");
  const std::size_t T = rates_x_t[0].size();
  detail::require(T >= 2, "need at least 2 time periods");

  LeeCarterFit fit;
  fit.a.assign(A, 0.0);
  std::vector<std::vector<double>> M(A, std::vector<double>(T, 0.0));
  for (std::size_t i = 0; i < A; ++i) {
    detail::require(rates_x_t[i].size() == T, "rectangular rates matrix required");
    double s = 0.0;
    for (std::size_t j = 0; j < T; ++j) {
      detail::require(rates_x_t[i][j] > 0.0, "all mortality rates must be positive");
      M[i][j] = std::log(rates_x_t[i][j]);
      s += M[i][j];
    }
    fit.a[i] = s / static_cast<double>(T);
    for (std::size_t j = 0; j < T; ++j) M[i][j] -= fit.a[i];
  }

  double frob_sq = 0.0;
  for (std::size_t i = 0; i < A; ++i)
    for (std::size_t j = 0; j < T; ++j)
      frob_sq += M[i][j] * M[i][j];

  fit.b.assign(A, 1.0 / static_cast<double>(A));
  fit.k.assign(T, 0.0);
  if (frob_sq < 1e-24) {
    fit.explained_variance = 1.0;
    return fit;
  }

  // Exact SVD dominant singular triple via Jacobi on smaller Gram matrix
  std::vector<double> u(A, 0.0), v(T, 0.0);
  double eig = 0.0;
  if (T <= A) {
    std::vector<std::vector<double>> G(T, std::vector<double>(T, 0.0));
    for (std::size_t j = 0; j < T; ++j)
      for (std::size_t l = j; l < T; ++l) {
        double s = 0.0;
        for (std::size_t i = 0; i < A; ++i) s += M[i][j] * M[i][l];
        G[j][l] = G[l][j] = s;
      }
    detail::dominant_sym_eigen(G, eig, v);
    fit.singular_value_1 = std::sqrt(eig);
    if (fit.singular_value_1 > 0.0) {
      for (std::size_t i = 0; i < A; ++i) {
        double s = 0.0;
        for (std::size_t j = 0; j < T; ++j) s += M[i][j] * v[j];
        u[i] = s / fit.singular_value_1;
      }
    }
  } else {
    std::vector<std::vector<double>> G(A, std::vector<double>(A, 0.0));
    for (std::size_t i = 0; i < A; ++i)
      for (std::size_t l = i; l < A; ++l) {
        double s = 0.0;
        for (std::size_t j = 0; j < T; ++j) s += M[i][j] * M[l][j];
        G[i][l] = G[l][i] = s;
      }
    detail::dominant_sym_eigen(G, eig, u);
    fit.singular_value_1 = std::sqrt(eig);
    if (fit.singular_value_1 > 0.0) {
      for (std::size_t j = 0; j < T; ++j) {
        double s = 0.0;
        for (std::size_t i = 0; i < A; ++i) s += M[i][j] * u[i];
        v[j] = s / fit.singular_value_1;
      }
    }
  }

  double sum_u = 0.0;
  for (double x : u) sum_u += x;
  if (std::fabs(sum_u) < 1e-14) {
    // Fallback sign convention if u is orthogonal to 1
    sum_u = 1.0;
  }
  for (std::size_t i = 0; i < A; ++i) fit.b[i] = u[i] / sum_u;
  for (std::size_t j = 0; j < T; ++j) fit.k[j] = fit.singular_value_1 * sum_u * v[j];

  // Center k strictly (analytically 0 because M * 1 = 0, remove floating-point dust)
  double mean_k = 0.0;
  for (double kv : fit.k) mean_k += kv;
  mean_k /= static_cast<double>(T);
  for (double& kv : fit.k) kv -= mean_k;

  fit.explained_variance = std::min(1.0, (fit.singular_value_1 * fit.singular_value_1) / frob_sq);
  fit.drift_theta = (fit.k.back() - fit.k.front()) / static_cast<double>(T - 1);
  if (T >= 3) {
    double ssq = 0.0;
    for (std::size_t j = 1; j < T; ++j) {
      const double diff = (fit.k[j] - fit.k[j - 1]) - fit.drift_theta;
      ssq += diff * diff;
    }
    fit.drift_sigma = std::sqrt(ssq / static_cast<double>(T - 2));
  }

  double max_err = 0.0;
  for (std::size_t i = 0; i < A; ++i) {
    for (std::size_t j = 0; j < T; ++j) {
      const double rec = fit.a[i] + fit.b[i] * fit.k[j];
      const double obs = std::log(rates_x_t[i][j]);
      max_err = std::max(max_err, std::fabs(obs - rec));
    }
  }
  fit.max_reconstruction_error = max_err;
  return fit;
}

// Predicts age-specific mortality rates at horizon h >= 1 steps past the last observed period.
inline std::vector<double> forecast_lee_carter_rates(const LeeCarterFit& fit, double horizon_steps) {
  detail::require(!fit.a.empty() && fit.a.size() == fit.b.size() && !fit.k.empty(), "valid LeeCarterFit");
  const double k_fut = fit.k.back() + horizon_steps * fit.drift_theta;
  std::vector<double> out(fit.a.size());
  for (std::size_t i = 0; i < fit.a.size(); ++i) {
    out[i] = std::exp(fit.a[i] + fit.b[i] * k_fut);
  }
  return out;
}

}  // namespace demography::mortality
