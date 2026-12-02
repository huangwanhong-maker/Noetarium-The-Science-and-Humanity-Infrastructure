// Climate Energy-Chemistry Potential Landscapes, Ruppeiner Thermodynamic Metric
// Curvature, Saddle-Node/Hopf Bifurcation Continuation, Menck Basin Stability,
// and Early-Warning Tipping Indicators (climate::landscape, ADR 0195).
//
// Strictly pure header-only C++20: zero external libraries, zero file/network/stdout
// I/O, zero raw new/delete, cross-platform deterministic SplitMix64 + xoshiro256**
// PRNG + Box-Muller Gaussian, complete NaN/Inf/domain input validation.
//
// Four core engines:
//   1. reconstruct_climate_potential & reconstruct_empirical_quasipotential:
//      Exact radiative-chemical EBM potential V(T; dF_chem) with IPCC/Myhre CO2/CH4/
//      aerosol forcing, smooth ice-albedo + Planck + water-vapor feedback, exact wells,
//      saddles, barrier heights, curvatures V''(x*), fold distances, separatrix
//      distances, Kramers escape rates, and Gaussian-KDE quasi-potential V_emp(x).
//   2. compute_thermodynamic_metric & compute_riemannian_geometry:
//      Chemistry-warped SPD Ruppeiner thermodynamic metric g_ij(z) on (T, CO2, CH4, H2O),
//      metric eigenvalues, 4th-order finite-difference Christoffel symbols Gamma^k_ij,
//      Ricci tensor R_ij, scalar curvature R(z), and geodesic path length L_geo(zA, zB).
//   3. track_climate_bifurcations & estimate_basin_stability:
//      1D/2D continuation locating saddle-node folds (det J = 0) and Hopf points
//      (tr J = 0, det J > 0) with exact Kuznetsov first Lyapunov coefficient ell_1,
//      plus deterministic Monte Carlo Menck Basin Stability S_B in [0, 1].
//   4. analyze_tipping_indicators:
//      Rolling detrended AR(1), restoring rate lambda_hat, rolling variance, skewness,
//      generalized susceptibility chi, flickering bimodality coefficient BC, mode-
//      switching rate, Kendall's tau trend test, and Kramers mean escape time.

#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace climate::landscape {

// ============================================================================
// Cross-Platform Deterministic PRNG (SplitMix64 + xoshiro256** + Box-Muller)
// ============================================================================

struct SplitMix64 {
  std::uint64_t state = 0x9e3779b97f4a7c15ULL;

  explicit constexpr SplitMix64(std::uint64_t seed = 0x9e3779b97f4a7c15ULL) noexcept
      : state(seed) {}

  constexpr std::uint64_t next() noexcept {
    std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }
};

struct Xoshiro256StarStar {
  std::array<std::uint64_t, 4> s{};

  explicit constexpr Xoshiro256StarStar(std::uint64_t seed = 0x243f6a8885a308d3ULL) noexcept {
    SplitMix64 sm(seed);
    for (std::size_t i = 0; i < 4; ++i) s[i] = sm.next();
    if ((s[0] | s[1] | s[2] | s[3]) == 0ULL) s[0] = 0x9e3779b97f4a7c15ULL;
  }

  constexpr std::uint64_t next_u64() noexcept {
    const std::uint64_t result = std::rotl(s[1] * 5ULL, 7) * 9ULL;
    const std::uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = std::rotl(s[3], 45);
    return result;
  }

  constexpr double next_uniform() noexcept {
    return static_cast<double>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
  }

  double next_normal() noexcept {
    const double u1 = std::max(next_uniform(), 1e-15);
    const double u2 = next_uniform();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
  }
};

// ============================================================================
// Internal Math & Small-Matrix Utilities
// ============================================================================

namespace detail {

inline double finite_or(double x, double fallback) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double positive_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

inline double log_cosh_safe(double u) noexcept {
  const double a = std::fabs(u);
  return a + std::log1p(std::exp(-2.0 * a)) - std::numbers::ln2;
}

// Brent-Dekker root finder on a sign-changing bracket [a, b].
template <class Fn>
inline std::optional<double> brentq(Fn&& f, double a, double b,
                                    double xtol = 1e-13, double rtol = 1e-13,
                                    int max_iter = 200) {
  if (!std::isfinite(a) || !std::isfinite(b)) return std::nullopt;
  double fa = f(a);
  double fb = f(b);
  if (!std::isfinite(fa) || !std::isfinite(fb)) return std::nullopt;
  if (fa == 0.0) return a;
  if (fb == 0.0) return b;
  if ((fa > 0.0 && fb > 0.0) || (fa < 0.0 && fb < 0.0)) return std::nullopt;

  double c = a, fc = fa, d = b - a, e = d;
  for (int iter = 0; iter < max_iter; ++iter) {
    if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
      c = a; fc = fa; d = b - a; e = d;
    }
    if (std::fabs(fc) < std::fabs(fb)) {
      a = b; b = c; c = a;
      fa = fb; fb = fc; fc = fa;
    }
    const double tol1 = 2.0 * std::numeric_limits<double>::epsilon() * std::fabs(b) +
                        0.5 * (xtol + rtol * std::fabs(b));
    const double xm = 0.5 * (c - b);
    if (std::fabs(xm) <= tol1 || fb == 0.0) return b;

    if (std::fabs(e) >= tol1 && std::fabs(fa) > std::fabs(fb)) {
      const double s = fb / fa;
      double p = 0.0, q = 0.0;
      if (a == c) {
        p = 2.0 * xm * s;
        q = 1.0 - s;
      } else {
        q = fa / fc;
        const double r = fb / fc;
        p = s * (2.0 * xm * q * (q - r) - (b - a) * (r - 1.0));
        q = (q - 1.0) * (r - 1.0) * (s - 1.0);
      }
      if (p > 0.0) q = -q;
      p = std::fabs(p);
      const double min1 = 3.0 * xm * q - std::fabs(tol1 * q);
      const double min2 = std::fabs(e * q);
      if (2.0 * p < std::min(min1, min2)) {
        e = d; d = p / q;
      } else {
        d = xm; e = d;
      }
    } else {
      d = xm; e = d;
    }
    a = b; fa = fb;
    if (std::fabs(d) > tol1) b += d;
    else b += (xm >= 0.0) ? std::fabs(tol1) : -std::fabs(tol1);
    fb = f(b);
    if (!std::isfinite(fb)) return std::nullopt;
  }
  return b;
}

// Golden-section search for minimum or maximum of f on [lo, hi].
template <class Fn>
inline std::pair<double, double> golden_extremum(Fn&& f, double lo, double hi, bool find_max,
                                                 int iters = 100) {
  const double phi = 0.5 * (std::sqrt(5.0) - 1.0);
  double l = lo, r = hi;
  double m1 = r - phi * (r - l);
  double m2 = l + phi * (r - l);
  double f1 = f(m1), f2 = f(m2);
  for (int k = 0; k < iters; ++k) {
    if (find_max ? (f1 > f2) : (f1 < f2)) {
      r = m2; m2 = m1; f2 = f1;
      m1 = r - phi * (r - l);
      f1 = f(m1);
    } else {
      l = m1; m1 = m2; f1 = f2;
      m2 = l + phi * (r - l);
      f2 = f(m2);
    }
  }
  const double x = 0.5 * (l + r);
  return {x, f(x)};
}

// Invert an n x n matrix via Gaussian elimination with partial pivoting.
inline bool invert_matrix(const std::vector<std::vector<double>>& A,
                          std::vector<std::vector<double>>& inv_out,
                          double& det_out) {
  const std::size_t n = A.size();
  if (n == 0) return false;
  std::vector<std::vector<double>> aug(n, std::vector<double>(2 * n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    if (A[i].size() != n) return false;
    for (std::size_t j = 0; j < n; ++j) {
      if (!std::isfinite(A[i][j])) return false;
      aug[i][j] = A[i][j];
    }
    aug[i][n + i] = 1.0;
  }
  double det = 1.0;
  for (std::size_t c = 0; c < n; ++c) {
    std::size_t piv = c;
    double best = std::fabs(aug[c][c]);
    for (std::size_t r = c + 1; r < n; ++r) {
      const double v = std::fabs(aug[r][c]);
      if (v > best) { best = v; piv = r; }
    }
    if (best < 1e-18) {
      det_out = 0.0;
      return false;
    }
    if (piv != c) {
      std::swap(aug[c], aug[piv]);
      det = -det;
    }
    const double diag = aug[c][c];
    det *= diag;
    const double inv_diag = 1.0 / diag;
    for (std::size_t j = c; j < 2 * n; ++j) aug[c][j] *= inv_diag;
    for (std::size_t r = 0; r < n; ++r) {
      if (r == c) continue;
      const double f = aug[r][c];
      if (f == 0.0) continue;
      for (std::size_t j = c; j < 2 * n; ++j) aug[r][j] -= f * aug[c][j];
    }
  }
  inv_out.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) inv_out[i][j] = aug[i][n + j];
  }
  det_out = det;
  return true;
}

// Symmetric Jacobi eigensolver (returns eigenvalues sorted ascending).
inline std::vector<double> symmetric_eigenvalues(std::vector<std::vector<double>> A,
                                                 int max_sweeps = 100) {
  const std::size_t n = A.size();
  if (n == 0) return {};
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double avg = 0.5 * (A[i][j] + A[j][i]);
      A[i][j] = avg;
      A[j][i] = avg;
    }
  }
  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double off = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) off += A[i][j] * A[i][j];
    }
    if (off <= 1e-28) break;
    for (std::size_t p = 0; p < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double apq = A[p][q];
        if (std::fabs(apq) <= 1e-16) continue;
        const double tau = (A[q][q] - A[p][p]) / (2.0 * apq);
        const double t = (tau >= 0.0)
                             ? (1.0 / (tau + std::hypot(1.0, tau)))
                             : (-1.0 / (-tau + std::hypot(1.0, tau)));
        const double c = 1.0 / std::hypot(1.0, t);
        const double s = t * c;
        const double app = A[p][p];
        const double aqq = A[q][q];
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = A[q][p] = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
          if (k == p || k == q) continue;
          const double akp = A[k][p];
          const double akq = A[k][q];
          A[k][p] = A[p][k] = c * akp - s * akq;
          A[k][q] = A[q][k] = s * akp + c * akq;
        }
      }
    }
  }
  std::vector<double> eig(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) eig[i] = A[i][i];
  std::sort(eig.begin(), eig.end());
  return eig;
}

// Solve tridiagonal system a_i x_{i-1} + b_i x_i + c_i x_{i+1} = d_i via Thomas algorithm.
inline std::vector<double> solve_tridiagonal(const std::vector<double>& a,
                                             const std::vector<double>& b,
                                             const std::vector<double>& c,
                                             const std::vector<double>& d) {
  const std::size_t n = b.size();
  if (n == 0) return {};
  std::vector<double> cp(n, 0.0), dp(n, 0.0), x(n, 0.0);
  cp[0] = (n > 1) ? (c[0] / b[0]) : 0.0;
  dp[0] = d[0] / b[0];
  for (std::size_t i = 1; i < n; ++i) {
    const double m = b[i] - a[i] * cp[i - 1];
    cp[i] = (i + 1 < n) ? (c[i] / m) : 0.0;
    dp[i] = (d[i] - a[i] * dp[i - 1]) / m;
  }
  x[n - 1] = dp[n - 1];
  for (std::size_t i = n - 1; i-- > 0;) {
    x[i] = dp[i] - cp[i] * x[i + 1];
  }
  return x;
}

}  // namespace detail

// ============================================================================
// 1. Radiative-Chemical Climate Potential Landscape & Empirical Quasi-Potential
// ============================================================================

struct ClimatePotentialParams {
  double Q = 340.0;               // Mean insolation (W m^-2)
  double A = 203.3;               // OLR intercept at T=0 C (W m^-2)
  double lambda_planck = 3.20;    // Planck feedback (W m^-2 K^-1)
  double lambda_wv = 1.11;        // Linear water-vapor + lapse-rate feedback (W m^-2 K^-1)
  double gamma_wv_nl = 0.0;       // Optional nonlinear Clausius-Clapeyron WV feedback (W m^-2 K^-1)
  double wv_sat_scale = 20.0;     // Saturation scale width for nonlinear WV term (K)
  double T_ref_wv = 14.0;         // Reference temperature for nonlinear WV feedback (C)
  double heat_capacity = 10.0;    // Effective heat capacity C (W yr m^-2 K^-1)

  // Smooth ice-albedo parameters: alpha(T) = alpha_i - 0.5*(alpha_i - alpha_o)*(1 + tanh((T - Tc)/w))
  double alpha_ice = 0.62;
  double alpha_open = 0.30;
  double T_albedo_center = -5.0;  // C
  double T_albedo_width = 4.0;    // K

  // IPCC / Myhre chemical radiative forcing parameters
  double co2_ppm = 280.0;
  double co2_ref_ppm = 280.0;
  double ch4_ppb = 722.0;
  double ch4_ref_ppb = 722.0;
  double alpha_ch4 = 0.036;       // W m^-2 ppb^-1/2 (Myhre et al. 1998)
  double df_aerosol = 0.0;        // Aerosol radiative forcing (W m^-2)
  double df_extra = 0.0;          // Additional exogenous forcing (W m^-2)

  // Noise amplitude sigma for dT/dt = -V'(T) + sigma * xi(t) (K yr^-1/2)
  double noise_sigma = 0.6;

  // Potential grid range
  double T_min = -65.0;
  double T_max = 55.0;
  int n_grid = 401;
};

inline double compute_chemical_forcing(const ClimatePotentialParams& p) noexcept {
  const double co2 = detail::positive_or(p.co2_ppm, 280.0);
  const double c0 = detail::positive_or(p.co2_ref_ppm, 280.0);
  const double ch4 = detail::positive_or(p.ch4_ppb, 722.0);
  const double m0 = detail::positive_or(p.ch4_ref_ppb, 722.0);
  const double a_ch4 = detail::finite_or(p.alpha_ch4, 0.036);
  const double dfa = detail::finite_or(p.df_aerosol, 0.0);
  const double dfe = detail::finite_or(p.df_extra, 0.0);
  return 5.35 * std::log(co2 / c0) + a_ch4 * (std::sqrt(ch4) - std::sqrt(m0)) + dfa + dfe;
}

inline double smooth_albedo(const ClimatePotentialParams& p, double T) noexcept {
  const double w = detail::positive_or(p.T_albedo_width, 4.0);
  return p.alpha_ice -
         0.5 * (p.alpha_ice - p.alpha_open) * (1.0 + std::tanh((T - p.T_albedo_center) / w));
}

inline double smooth_albedo_deriv(const ClimatePotentialParams& p, double T) noexcept {
  const double w = detail::positive_or(p.T_albedo_width, 4.0);
  const double u = (T - p.T_albedo_center) / w;
  const double s = 1.0 / std::cosh(std::clamp(u, -40.0, 40.0));
  return -0.5 * (p.alpha_ice - p.alpha_open) * s * s / w;
}

inline double olr(const ClimatePotentialParams& p, double T) noexcept {
  const double b_eff = p.lambda_planck - p.lambda_wv;
  const double ws = detail::positive_or(p.wv_sat_scale, 20.0);
  return p.A + b_eff * T - p.gamma_wv_nl * ws * std::tanh((T - p.T_ref_wv) / ws);
}

inline double olr_deriv(const ClimatePotentialParams& p, double T) noexcept {
  const double b_eff = p.lambda_planck - p.lambda_wv;
  const double ws = detail::positive_or(p.wv_sat_scale, 20.0);
  const double u = (T - p.T_ref_wv) / ws;
  const double s = 1.0 / std::cosh(std::clamp(u, -40.0, 40.0));
  return b_eff - p.gamma_wv_nl * s * s;
}

// Drift f(T) = dT/dt = -V'(T).
inline double climate_drift(const ClimatePotentialParams& p, double T, double df_chem) noexcept {
  const double C = detail::positive_or(p.heat_capacity, 10.0);
  return (p.Q * (1.0 - smooth_albedo(p, T)) - olr(p, T) + df_chem) / C;
}

// Exact second derivative of potential V''(T) = -f'(T) > 0 at stable wells.
inline double potential_curvature(const ClimatePotentialParams& p, double T) noexcept {
  const double C = detail::positive_or(p.heat_capacity, 10.0);
  return (olr_deriv(p, T) + p.Q * smooth_albedo_deriv(p, T)) / C;
}

// Exact analytical antiderivative V_raw(T) such that dV_raw/dT = -f(T).
inline double raw_potential(const ClimatePotentialParams& p, double T, double df_chem) noexcept {
  const double C = detail::positive_or(p.heat_capacity, 10.0);
  const double w = detail::positive_or(p.T_albedo_width, 4.0);
  const double ws = detail::positive_or(p.wv_sat_scale, 20.0);
  const double b_eff = p.lambda_planck - p.lambda_wv;
  const double alpha_mid = 0.5 * (p.alpha_ice + p.alpha_open);
  const double half_da = 0.5 * (p.alpha_ice - p.alpha_open);

  // -f(T) = (1/C) * [ (A - df_chem - Q*(1 - alpha_mid)) + b_eff*T
  //                   - Q*half_da*tanh((T - Tc)/w)
  //                   - gamma_wv_nl*ws*tanh((T - Tref)/ws) ]
  const double c0 = p.A - df_chem - p.Q * (1.0 - alpha_mid);
  const double val = c0 * T + 0.5 * b_eff * T * T -
                     p.Q * half_da * w * detail::log_cosh_safe((T - p.T_albedo_center) / w) -
                     p.gamma_wv_nl * ws * ws * detail::log_cosh_safe((T - p.T_ref_wv) / ws);
  return val / C;
}

struct ClimateEquilibrium {
  double T = 0.0;
  double potential = 0.0;
  double curvature = 0.0;       // V''(T*): > 0 stable well, < 0 unstable saddle
  bool stable = false;
  double barrier_height = 0.0;  // V(saddle) - V(well) if bistable
  double separatrix_distance = 0.0;
  double fold_distance_dF = 0.0;  // |dF_chem - dF_fold| to destroy this well
  double kramers_escape_rate = 0.0;
  double kramers_escape_time = std::numeric_limits<double>::infinity();
};

struct ClimatePotentialReport {
  bool ok = true;
  double df_chem = 0.0;
  bool is_bistable = false;
  std::vector<double> T_grid;
  std::vector<double> V_grid;       // shifted so min V = 0
  std::vector<double> drift_grid;
  std::vector<ClimateEquilibrium> wells;
  std::vector<ClimateEquilibrium> saddles;
  double warm_fold_dF = 0.0;        // lowest dF_chem with warm branch
  double warm_fold_T = 0.0;
  double cold_fold_dF = 0.0;        // highest dF_chem with cold branch
  double cold_fold_T = 0.0;
  double fold_distance_nearest = 0.0;
  double warm_to_cold_barrier = 0.0;
  double cold_to_warm_barrier = 0.0;
  double warm_to_cold_kramers_rate = 0.0;
  double cold_to_warm_kramers_rate = 0.0;
};

inline ClimatePotentialReport reconstruct_climate_potential(const ClimatePotentialParams& p) {
  ClimatePotentialReport rep;
  if (!std::isfinite(p.Q) || p.Q <= 0.0 || !std::isfinite(p.heat_capacity) ||
      p.heat_capacity <= 0.0 || !std::isfinite(p.T_albedo_width) || p.T_albedo_width <= 0.0 ||
      !std::isfinite(p.co2_ppm) || p.co2_ppm <= 0.0 ||
      !std::isfinite(p.co2_ref_ppm) || p.co2_ref_ppm <= 0.0 ||
      !std::isfinite(p.ch4_ppb) || p.ch4_ppb < 0.0 ||
      !std::isfinite(p.ch4_ref_ppb) || p.ch4_ref_ppb < 0.0 ||
      !std::isfinite(p.noise_sigma) || p.noise_sigma <= 0.0 ||
      !std::isfinite(p.T_min) || !std::isfinite(p.T_max) || p.T_max <= p.T_min) {
    rep.ok = false;
    return rep;
  }

  rep.df_chem = compute_chemical_forcing(p);

  // Locate exact forcing folds of dF_eq(T) = OLR(T) - Q*(1 - alpha(T)).
  // Warm branch ends at local minimum of dF_eq(T) above Tc; cold branch ends at local maximum below Tc.
  auto df_eq_of_T = [&](double T) noexcept {
    return olr(p, T) - p.Q * (1.0 - smooth_albedo(p, T));
  };
  const double search_lo = std::min(p.T_min, p.T_albedo_center - 8.0 * p.T_albedo_width);
  const double search_hi = std::max(p.T_max, p.T_albedo_center + 8.0 * p.T_albedo_width);

  // Scan on fine grid for bracket around local max (cold fold) and local min (warm fold).
  const int n_scan = 4000;
  double best_max_val = -std::numeric_limits<double>::infinity();
  double best_max_T = p.T_albedo_center - p.T_albedo_width;
  double best_min_val = std::numeric_limits<double>::infinity();
  double best_min_T = p.T_albedo_center + p.T_albedo_width;
  const double step_scan = (search_hi - search_lo) / static_cast<double>(n_scan);
  for (int i = 0; i <= n_scan; ++i) {
    const double T = search_lo + static_cast<double>(i) * step_scan;
    const double val = df_eq_of_T(T);
    if (T <= p.T_albedo_center && val > best_max_val) {
      best_max_val = val;
      best_max_T = T;
    }
    if (T >= p.T_albedo_center && val < best_min_val) {
      best_min_val = val;
      best_min_T = T;
    }
  }
  const auto [tc_fold, df_cold_fold] = detail::golden_extremum(
      df_eq_of_T, best_max_T - 2.0 * step_scan, best_max_T + 2.0 * step_scan, true, 100);
  const auto [tw_fold, df_warm_fold] = detail::golden_extremum(
      df_eq_of_T, best_min_T - 2.0 * step_scan, best_min_T + 2.0 * step_scan, false, 100);
  rep.cold_fold_T = tc_fold;
  rep.cold_fold_dF = df_cold_fold;
  rep.warm_fold_T = tw_fold;
  rep.warm_fold_dF = df_warm_fold;
  rep.fold_distance_nearest =
      std::min(std::fabs(rep.df_chem - rep.warm_fold_dF),
               std::fabs(rep.df_chem - rep.cold_fold_dF));

  // Build potential grid and locate all equilibria via Brent root refinement.
  const int ng = std::max(21, p.n_grid);
  rep.T_grid.resize(static_cast<std::size_t>(ng));
  rep.V_grid.resize(static_cast<std::size_t>(ng));
  rep.drift_grid.resize(static_cast<std::size_t>(ng));
  double v_min = std::numeric_limits<double>::infinity();
  for (int i = 0; i < ng; ++i) {
    const double T = p.T_min + (p.T_max - p.T_min) * static_cast<double>(i) /
                                   static_cast<double>(ng - 1);
    const double vr = raw_potential(p, T, rep.df_chem);
    rep.T_grid[static_cast<std::size_t>(i)] = T;
    rep.V_grid[static_cast<std::size_t>(i)] = vr;
    rep.drift_grid[static_cast<std::size_t>(i)] = climate_drift(p, T, rep.df_chem);
    v_min = std::min(v_min, vr);
  }
  for (double& v : rep.V_grid) v -= v_min;

  // Fine root scan over extended temperature range [-120, 120] to capture all equilibria.
  const double eq_lo = std::min(-120.0, p.T_min);
  const double eq_hi = std::max(120.0, p.T_max);
  const int n_eq_scan = 4000;
  auto drift_fn = [&](double T) { return climate_drift(p, T, rep.df_chem); };
  double t_prev = eq_lo;
  double f_prev = drift_fn(t_prev);
  std::vector<double> roots;
  for (int i = 1; i <= n_eq_scan; ++i) {
    const double t_cur = eq_lo + (eq_hi - eq_lo) * static_cast<double>(i) /
                                     static_cast<double>(n_eq_scan);
    const double f_cur = drift_fn(t_cur);
    if (f_prev == 0.0) {
      roots.push_back(t_prev);
    } else if (f_prev * f_cur < 0.0) {
      if (const auto r = detail::brentq(drift_fn, t_prev, t_cur)) {
        if (roots.empty() || std::fabs(*r - roots.back()) > 1e-7) {
          roots.push_back(*r);
        }
      }
    }
    t_prev = t_cur;
    f_prev = f_cur;
  }

  // Classify roots into stable wells (V'' > 0) and unstable saddles (V'' < 0).
  for (double r : roots) {
    ClimateEquilibrium eq;
    eq.T = r;
    eq.potential = raw_potential(p, r, rep.df_chem) - v_min;
    eq.curvature = potential_curvature(p, r);
    eq.stable = (eq.curvature > 0.0);
    if (eq.stable) {
      eq.fold_distance_dF = (r >= p.T_albedo_center)
                                ? std::max(0.0, rep.df_chem - rep.warm_fold_dF)
                                : std::max(0.0, rep.cold_fold_dF - rep.df_chem);
      rep.wells.push_back(eq);
    } else {
      rep.saddles.push_back(eq);
    }
  }

  rep.is_bistable = (rep.wells.size() >= 2 && !rep.saddles.empty());
  const double sigma2 = p.noise_sigma * p.noise_sigma;

  if (rep.is_bistable) {
    const ClimateEquilibrium& saddle = rep.saddles.front();
    for (auto& w : rep.wells) {
      w.barrier_height = std::max(0.0, saddle.potential - w.potential);
      w.separatrix_distance = std::fabs(w.T - saddle.T);
      const double prefactor = std::sqrt(std::max(0.0, w.curvature * std::fabs(saddle.curvature))) /
                               (2.0 * std::numbers::pi);
      w.kramers_escape_rate = prefactor * std::exp(-2.0 * w.barrier_height / sigma2);
      w.kramers_escape_time = (w.kramers_escape_rate > 1e-300)
                                  ? (1.0 / w.kramers_escape_rate)
                                  : std::numeric_limits<double>::infinity();
    }
    // Cold well is wells.front(), warm well is wells.back().
    rep.cold_to_warm_barrier = rep.wells.front().barrier_height;
    rep.cold_to_warm_kramers_rate = rep.wells.front().kramers_escape_rate;
    rep.warm_to_cold_barrier = rep.wells.back().barrier_height;
    rep.warm_to_cold_kramers_rate = rep.wells.back().kramers_escape_rate;
  }

  return rep;
}

struct EmpiricalQuasiPotentialReport {
  bool ok = true;
  double bandwidth = 0.0;
  std::vector<double> x_grid;
  std::vector<double> pdf_grid;
  std::vector<double> V_emp_grid;   // -0.5 * sigma^2 * ln(p_hat), shifted so min = 0
  std::vector<double> well_positions;
  std::vector<double> saddle_positions;
  double empirical_barrier = 0.0;
};

// Reconstruct stochastic quasi-potential V_emp(x) = -(sigma^2 / 2) * ln(p_hat_ss(x))
// via Gaussian KDE (Silverman bandwidth if bandwidth <= 0).
inline EmpiricalQuasiPotentialReport reconstruct_empirical_quasipotential(
    const std::vector<double>& samples,
    double noise_sigma,
    int n_grid = 201,
    double bandwidth = 0.0) {
  EmpiricalQuasiPotentialReport rep;
  if (samples.size() < 20 || !std::isfinite(noise_sigma) || noise_sigma <= 0.0) {
    rep.ok = false;
    return rep;
  }
  double xmin = std::numeric_limits<double>::infinity();
  double xmax = -std::numeric_limits<double>::infinity();
  double sum = 0.0;
  for (double x : samples) {
    if (!std::isfinite(x)) { rep.ok = false; return rep; }
    xmin = std::min(xmin, x);
    xmax = std::max(xmax, x);
    sum += x;
  }
  const double n_d = static_cast<double>(samples.size());
  const double mean = sum / n_d;
  double var = 0.0;
  for (double x : samples) var += (x - mean) * (x - mean);
  const double sd = std::sqrt(var / std::max(1.0, n_d - 1.0));
  if (sd <= 1e-12 || xmax <= xmin) {
    rep.ok = false;
    return rep;
  }

  // Silverman's rule of thumb using min(sd, IQR/1.34) for robustness on bimodal distributions.
  double h = bandwidth;
  if (!std::isfinite(h) || h <= 0.0) {
    std::vector<double> sorted = samples;
    std::sort(sorted.begin(), sorted.end());
    const double q25 = sorted[samples.size() / 4];
    const double q75 = sorted[(3 * samples.size()) / 4];
    const double iqr_scale = (q75 - q25) / 1.34;
    const double scale = (iqr_scale > 1e-9) ? std::min(sd, iqr_scale) : sd;
    h = 0.9 * scale * std::pow(n_d, -0.2);
  }
  h = std::max(h, 1e-6 * sd);
  rep.bandwidth = h;

  const int ng = std::max(21, n_grid);
  const double pad = 1.5 * h;
  const double lo = xmin - pad;
  const double hi = xmax + pad;
  rep.x_grid.resize(static_cast<std::size_t>(ng));
  rep.pdf_grid.resize(static_cast<std::size_t>(ng));
  rep.V_emp_grid.resize(static_cast<std::size_t>(ng));

  const double norm_fac = 1.0 / (n_d * h * std::sqrt(2.0 * std::numbers::pi));
  const double inv_2h2 = 0.5 / (h * h);
  double v_min = std::numeric_limits<double>::infinity();

  for (int i = 0; i < ng; ++i) {
    const double xg = lo + (hi - lo) * static_cast<double>(i) / static_cast<double>(ng - 1);
    double acc = 0.0;
    for (double xs : samples) {
      const double d = xg - xs;
      acc += std::exp(-d * d * inv_2h2);
    }
    const double pdf = std::max(norm_fac * acc, 1e-300);
    const double v = -0.5 * noise_sigma * noise_sigma * std::log(pdf);
    rep.x_grid[static_cast<std::size_t>(i)] = xg;
    rep.pdf_grid[static_cast<std::size_t>(i)] = pdf;
    rep.V_emp_grid[static_cast<std::size_t>(i)] = v;
    v_min = std::min(v_min, v);
  }
  for (double& v : rep.V_emp_grid) v -= v_min;

  // Detect local minima (wells) and local maxima (saddles) of V_emp.
  for (int i = 1; i + 1 < ng; ++i) {
    const std::size_t idx = static_cast<std::size_t>(i);
    const double vl = rep.V_emp_grid[idx - 1];
    const double vc = rep.V_emp_grid[idx];
    const double vr = rep.V_emp_grid[idx + 1];
    if (vc < vl && vc < vr && rep.pdf_grid[idx] > 1e-4 / (hi - lo)) {
      rep.well_positions.push_back(rep.x_grid[idx]);
    } else if (vc > vl && vc > vr && rep.pdf_grid[idx] > 1e-8 / (hi - lo)) {
      rep.saddle_positions.push_back(rep.x_grid[idx]);
    }
  }
  if (rep.well_positions.size() >= 2 && !rep.saddle_positions.empty()) {
    // Barrier between the two deepest wells via highest intervening saddle.
    double max_saddle_v = 0.0;
    for (int i = 1; i + 1 < ng; ++i) {
      const std::size_t idx = static_cast<std::size_t>(i);
      if (rep.x_grid[idx] > rep.well_positions.front() &&
          rep.x_grid[idx] < rep.well_positions.back()) {
        max_saddle_v = std::max(max_saddle_v, rep.V_emp_grid[idx]);
      }
    }
    rep.empirical_barrier = max_saddle_v;
  }

  return rep;
}

// ============================================================================
// 2. Chemistry-Warped Riemannian / Ruppeiner Thermodynamic Metric & Curvature
// ============================================================================

struct RiemannianGeometryReport {
  bool ok = true;
  int dim = 0;
  bool positive_definite = false;
  std::vector<std::vector<double>> metric;          // g_ij
  std::vector<std::vector<double>> metric_inv;      // g^ij
  std::vector<double> eigenvalues;                  // ascending
  double determinant = 0.0;
  double condition_number = 0.0;
  // Christoffel symbols Gamma^k_{ij} flattened as [k * dim * dim + i * dim + j].
  std::vector<double> christoffel;
  std::vector<std::vector<double>> ricci_tensor;    // R_ij
  double ricci_symmetry_error = 0.0;
  double scalar_curvature = 0.0;                    // R = g^{ij} R_{ij}
};

// Generic 4th-order central finite-difference Riemannian curvature engine for any smooth metric g(z).
template <class MetricFn>
inline RiemannianGeometryReport compute_riemannian_geometry(
    MetricFn&& metric_fn,
    const std::vector<double>& z,
    const std::vector<double>& fd_steps) {
  RiemannianGeometryReport rep;
  const std::size_t n = z.size();
  if (n == 0 || fd_steps.size() != n) {
    rep.ok = false;
    return rep;
  }
  for (std::size_t i = 0; i < n; ++i) {
    if (!std::isfinite(z[i]) || !std::isfinite(fd_steps[i]) || fd_steps[i] <= 0.0) {
      rep.ok = false;
      return rep;
    }
  }
  rep.dim = static_cast<int>(n);

  auto eval_christoffel = [&](const std::vector<double>& pt,
                              std::vector<std::vector<double>>& g_out,
                              std::vector<std::vector<double>>& ginv_out,
                              double& det_out,
                              std::vector<double>& gamma_out) -> bool {
    g_out = metric_fn(pt);
    if (!detail::invert_matrix(g_out, ginv_out, det_out)) return false;

    // 4th-order central FD for dg[m][i][j] = d_m g_{ij}.
    std::vector<double> dg(n * n * n, 0.0);
    std::vector<double> p = pt;
    for (std::size_t m = 0; m < n; ++m) {
      const double h = fd_steps[m];
      p[m] = pt[m] + 2.0 * h; const auto gp2 = metric_fn(p);
      p[m] = pt[m] + h;       const auto gp1 = metric_fn(p);
      p[m] = pt[m] - h;       const auto gm1 = metric_fn(p);
      p[m] = pt[m] - 2.0 * h; const auto gm2 = metric_fn(p);
      p[m] = pt[m];
      const double inv12h = 1.0 / (12.0 * h);
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
          dg[(m * n + i) * n + j] =
              (-gp2[i][j] + 8.0 * gp1[i][j] - 8.0 * gm1[i][j] + gm2[i][j]) * inv12h;
        }
      }
    }

    gamma_out.assign(n * n * n, 0.0);
    for (std::size_t k = 0; k < n; ++k) {
      for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j <= i; ++j) {
          double val = 0.0;
          for (std::size_t l = 0; l < n; ++l) {
            val += ginv_out[k][l] * (dg[(i * n + j) * n + l] +
                                     dg[(j * n + i) * n + l] -
                                     dg[(l * n + i) * n + j]);
          }
          val *= 0.5;
          gamma_out[(k * n + i) * n + j] = val;
          gamma_out[(k * n + j) * n + i] = val;
        }
      }
    }
    return true;
  };

  if (!eval_christoffel(z, rep.metric, rep.metric_inv, rep.determinant, rep.christoffel)) {
    rep.ok = false;
    return rep;
  }

  rep.eigenvalues = detail::symmetric_eigenvalues(rep.metric);
  rep.positive_definite = (!rep.eigenvalues.empty() && rep.eigenvalues.front() > 0.0);
  rep.condition_number = rep.positive_definite
                             ? (rep.eigenvalues.back() / rep.eigenvalues.front())
                             : std::numeric_limits<double>::infinity();

  // 4th-order central FD for d_m Gamma^k_{ij}.
  std::vector<double> dgamma(n * n * n * n, 0.0);
  std::vector<double> p = z;
  std::vector<std::vector<double>> g_tmp, gi_tmp;
  double d_tmp = 0.0;
  std::vector<double> gp2, gp1, gm1, gm2;
  for (std::size_t m = 0; m < n; ++m) {
    const double h = fd_steps[m];
    p[m] = z[m] + 2.0 * h; if (!eval_christoffel(p, g_tmp, gi_tmp, d_tmp, gp2)) { rep.ok = false; return rep; }
    p[m] = z[m] + h;       if (!eval_christoffel(p, g_tmp, gi_tmp, d_tmp, gp1)) { rep.ok = false; return rep; }
    p[m] = z[m] - h;       if (!eval_christoffel(p, g_tmp, gi_tmp, d_tmp, gm1)) { rep.ok = false; return rep; }
    p[m] = z[m] - 2.0 * h; if (!eval_christoffel(p, g_tmp, gi_tmp, d_tmp, gm2)) { rep.ok = false; return rep; }
    p[m] = z[m];
    const double inv12h = 1.0 / (12.0 * h);
    for (std::size_t idx = 0; idx < n * n * n; ++idx) {
      dgamma[m * (n * n * n) + idx] = (-gp2[idx] + 8.0 * gp1[idx] - 8.0 * gm1[idx] + gm2[idx]) * inv12h;
    }
  }

  // Ricci tensor: R_{ij} = d_k Gamma^k_{ij} - d_j Gamma^k_{ik}
  //                        + Gamma^k_{kl} Gamma^l_{ij} - Gamma^k_{jl} Gamma^l_{ik}.
  auto G = [&](std::size_t k, std::size_t i, std::size_t j) noexcept {
    return rep.christoffel[(k * n + i) * n + j];
  };
  auto dG = [&](std::size_t m, std::size_t k, std::size_t i, std::size_t j) noexcept {
    return dgamma[m * (n * n * n) + (k * n + i) * n + j];
  };

  rep.ricci_tensor.assign(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      double rij = 0.0;
      for (std::size_t k = 0; k < n; ++k) {
        rij += dG(k, k, i, j) - dG(j, k, i, k);
        for (std::size_t l = 0; l < n; ++l) {
          rij += G(k, k, l) * G(l, i, j) - G(k, j, l) * G(l, i, k);
        }
      }
      rep.ricci_tensor[i][j] = rij;
    }
  }

  double max_asym = 0.0;
  double R_scalar = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      max_asym = std::max(max_asym, std::fabs(rep.ricci_tensor[i][j] - rep.ricci_tensor[j][i]));
      R_scalar += rep.metric_inv[i][j] * rep.ricci_tensor[i][j];
    }
  }
  rep.ricci_symmetry_error = max_asym;
  rep.scalar_curvature = R_scalar;
  return rep;
}

struct ClimateThermoState {
  double T_C = 14.0;      // Surface temperature (C)
  double co2_ppm = 280.0; // Atmospheric CO2 (ppm)
  double ch4_ppb = 722.0; // Atmospheric CH4 (ppb)
  double h2o_gkg = 10.0;  // Specific humidity (g kg^-1)
};

struct ThermodynamicMetricParams {
  double Q = 340.0;
  double lambda_eff = 2.09;       // Planck - linear WV restoring rate (W m^-2 K^-1)
  double alpha_ice = 0.62;
  double alpha_open = 0.30;
  double T_albedo_center = -5.0;  // C (critical transition / fold region)
  double T_albedo_width = 4.0;    // K
  double co2_ref = 280.0;
  double ch4_ref = 722.0;
  double h2o_ref = 10.0;
  double alpha_ch4 = 0.036;
  double gamma_h2o_rad = 1.8;     // Radiative sensitivity to ln(H2O / H2O_ref) (W m^-2)
  double lambda_floor = 0.12;     // Smooth critical regularization floor (W m^-2 K^-1)
  double kappa_rad = 0.15;        // Radiative-coupling distortion strength
  double kappa_crit = 1.5;        // Ruppeiner susceptibility amplification near fold
  double chem_warp = 0.85;        // Non-ideal chemistry-temperature cross-warp strength
  int geodesic_segments = 24;
  int geodesic_iters = 60;
};

struct ThermodynamicMetricReport {
  bool ok = true;
  bool positive_definite = false;
  double effective_stability_margin = 0.0;
  std::vector<std::vector<double>> metric;
  std::vector<double> eigenvalues;
  double determinant = 0.0;
  double condition_number = 0.0;
  std::vector<double> christoffel;  // 4 x 4 x 4 flattened
  std::vector<std::vector<double>> ricci_tensor;
  double ricci_symmetry_error = 0.0;
  double scalar_curvature = 0.0;
  double straight_path_length = 0.0;
  double geodesic_path_length = 0.0;
  std::vector<std::array<double, 4>> geodesic_path;
};

// Evaluate the strictly SPD chemistry-warped Ruppeiner metric g_ij(z) in dimensionless
// state coordinates u = (T/s_T, ln(CO2/C0), ln(CH4/M0), ln(H2O/W0)) mapped to physical z.
// Working directly on z = (T_C, co2_ppm, ch4_ppb, h2o_gkg) keeps every partial derivative
// exact in physical coordinates while preserving clean conditioning.
inline std::vector<std::vector<double>> evaluate_climate_thermo_metric_matrix(
    const std::vector<double>& z,
    const ThermodynamicMetricParams& p,
    double* stability_margin_out = nullptr) {
  const double T = z[0];
  const double C = std::max(z[1], 1.0);
  const double M = std::max(z[2], 1.0);
  const double W = std::max(z[3], 1e-3);
  const double TK = std::max(T + 273.15, 50.0);

  // Ice-albedo slope d(alpha)/dT < 0 near T_albedo_center.
  const double w = detail::positive_or(p.T_albedo_width, 4.0);
  const double u_alb = (T - p.T_albedo_center) / w;
  const double sech = 1.0 / std::cosh(std::clamp(u_alb, -40.0, 40.0));
  const double dalpha_dT = -0.5 * (p.alpha_ice - p.alpha_open) * sech * sech / w;

  // Chemical feedback contribution weakening stability under elevated GHG/moisture.
  const double chem_feedback =
      0.08 * std::log(C / p.co2_ref) + 0.05 * (std::sqrt(M) - std::sqrt(p.ch4_ref)) / 25.0 +
      0.10 * std::log(W / p.h2o_ref);
  const double raw_margin = p.lambda_eff + p.Q * dalpha_dT - chem_feedback;
  // Smooth positive stability stiffness Lambda(z) -> lambda_floor near the critical fold
  // (where raw_margin = d^2 V / dT^2 * C -> 0+).
  // In true Ruppeiner thermodynamic geometry, the metric is the positive-definite Hessian
  // of the thermodynamic potential (stiffness = inverse susceptibility): as the thermal
  // mode softens near the critical fold (g_TT ~ Lambda -> lambda_floor), the inverse metric
  // g^{TT} ~ 1/Lambda surges, driving the textbook Ruppeiner scalar curvature surge |R(z)|!
  const double floor_val = detail::positive_or(p.lambda_floor, 0.12);
  const double Lambda =
      0.5 * (raw_margin + std::hypot(raw_margin, floor_val)) + 0.25 * floor_val;
  if (stability_margin_out != nullptr) *stability_margin_out = Lambda;

  const double lambda_ref = std::max(p.lambda_eff, 0.5);
  const double stiffness_ratio = Lambda / lambda_ref;  // ~1 on calm branch, <<1 near fold

  // 1. Strictly SPD Ruppeiner entropy/free-energy Hessian with non-ideal temperature-chemistry
  //    warping (Clausius-Clapeyron moisture and solubility/radiative coupling).
  std::vector<std::vector<double>> g(4, std::vector<double>(4, 0.0));
  const double base_T = (288.15 / TK) * (288.15 / TK) * 0.01;  // ~0.01 K^-2
  g[0][0] = base_T * (stiffness_ratio + 0.02 * p.kappa_crit);

  // Smooth temperature-dependent chemical metric warp factors (Clausius-Clapeyron & carbonate).
  const double cc_fac = std::exp(std::clamp(0.065 * (T - 14.0), -4.0, 4.0));
  const double alb_bump = std::exp(-0.5 * u_alb * u_alb);
  const double c_warp = 1.0 + p.chem_warp * (0.25 * (T - 14.0) / 30.0 + 0.6 * alb_bump);
  const double m_warp = 1.0 + p.chem_warp * (0.20 * (T - 14.0) / 30.0 + 0.5 * alb_bump);
  const double w_warp = 0.5 + 0.5 * cc_fac + 0.6 * p.chem_warp * alb_bump;

  g[1][1] = (1.0 / (C * C)) * std::max(0.25, c_warp);
  g[2][2] = (1.0 / (M * M)) * std::max(0.25, m_warp);
  g[3][3] = (1.0 / (W * W)) * std::max(0.25, w_warp);

  // 2. Radiative-coupling rank-1 Fisher distortion:
  //    g_rad_ij = kappa_rad * (dF_rad / dz_i) * (dF_rad / dz_j),
  //    positive semidefinite => total g_ij is guaranteed strictly SPD everywhere!
  const std::array<double, 4> dF_dz = {
      -p.Q * dalpha_dT * 0.005,                       // d(ASR)/dT radiative coupling
      5.35 / C,                                       // dF_CO2 / dCO2
      0.5 * p.alpha_ch4 / std::sqrt(M),               // dF_CH4 / dCH4
      p.gamma_h2o_rad / W                             // dF_H2O / dH2O
  };
  for (std::size_t i = 0; i < 4; ++i) {
    for (std::size_t j = 0; j < 4; ++j) {
      g[i][j] += p.kappa_rad * dF_dz[i] * dF_dz[j];
    }
  }
  return g;
}

inline ThermodynamicMetricReport compute_thermodynamic_metric(
    const ClimateThermoState& state,
    const ThermodynamicMetricParams& p = {},
    const std::optional<ClimateThermoState>& target_state = std::nullopt) {
  ThermodynamicMetricReport rep;
  if (!std::isfinite(state.T_C) || state.T_C <= -220.0 ||
      !std::isfinite(state.co2_ppm) || state.co2_ppm <= 1.0 ||
      !std::isfinite(state.ch4_ppb) || state.ch4_ppb <= 1.0 ||
      !std::isfinite(state.h2o_gkg) || state.h2o_gkg <= 1e-3) {
    rep.ok = false;
    return rep;
  }

  const std::vector<double> z = {state.T_C, state.co2_ppm, state.ch4_ppb, state.h2o_gkg};
  const std::vector<double> h_steps = {
      5e-3,
      std::max(1e-3 * state.co2_ppm, 1e-3),
      std::max(1e-3 * state.ch4_ppb, 1e-3),
      std::max(1e-3 * state.h2o_gkg, 1e-4)
  };

  auto metric_fn = [&](const std::vector<double>& pt) {
    return evaluate_climate_thermo_metric_matrix(pt, p, nullptr);
  };
  evaluate_climate_thermo_metric_matrix(z, p, &rep.effective_stability_margin);

  const auto geom = compute_riemannian_geometry(metric_fn, z, h_steps);
  if (!geom.ok) {
    rep.ok = false;
    return rep;
  }

  rep.positive_definite = geom.positive_definite;
  rep.metric = geom.metric;
  rep.eigenvalues = geom.eigenvalues;
  rep.determinant = geom.determinant;
  rep.condition_number = geom.condition_number;
  rep.christoffel = geom.christoffel;
  rep.ricci_tensor = geom.ricci_tensor;
  rep.ricci_symmetry_error = geom.ricci_symmetry_error;
  rep.scalar_curvature = geom.scalar_curvature;

  // Geodesic path length between `state` and `target_state` via discrete energy minimization.
  if (target_state.has_value()) {
    const auto& ts = *target_state;
    if (!std::isfinite(ts.T_C) || ts.T_C <= -220.0 ||
        !std::isfinite(ts.co2_ppm) || ts.co2_ppm <= 1.0 ||
        !std::isfinite(ts.ch4_ppb) || ts.ch4_ppb <= 1.0 ||
        !std::isfinite(ts.h2o_gkg) || ts.h2o_gkg <= 1e-3) {
      rep.ok = false;
      return rep;
    }

    const int M = std::clamp(p.geodesic_segments, 4, 128);
    const std::array<double, 4> zA = {state.T_C, state.co2_ppm, state.ch4_ppb, state.h2o_gkg};
    const std::array<double, 4> zB = {ts.T_C, ts.co2_ppm, ts.ch4_ppb, ts.h2o_gkg};

    // Work in log-chemical coordinates u = (T, ln C, ln M, ln W) for positivity during relaxation!
    auto to_u = [](const std::array<double, 4>& q) -> std::array<double, 4> {
      return {q[0], std::log(q[1]), std::log(q[2]), std::log(q[3])};
    };
    auto from_u = [](const std::array<double, 4>& u) -> std::array<double, 4> {
      return {std::clamp(u[0], -200.0, 200.0),
              std::exp(std::clamp(u[1], 0.5, 12.0)),
              std::exp(std::clamp(u[2], 0.5, 14.0)),
              std::exp(std::clamp(u[3], -6.0, 6.0))};
    };

    auto eval_path_length_and_energy = [&](const std::vector<std::array<double, 4>>& u_nodes,
                                           double& energy_out) -> double {
      double length = 0.0;
      double energy = 0.0;
      const double ds = 1.0 / static_cast<double>(M);
      for (int m = 0; m < M; ++m) {
        const auto q0 = from_u(u_nodes[static_cast<std::size_t>(m)]);
        const auto q1 = from_u(u_nodes[static_cast<std::size_t>(m + 1)]);
        const std::vector<double> qmid = {0.5 * (q0[0] + q1[0]), 0.5 * (q0[1] + q1[1]),
                                          0.5 * (q0[2] + q1[2]), 0.5 * (q0[3] + q1[3])};
        const auto gm = evaluate_climate_thermo_metric_matrix(qmid, p);
        const std::array<double, 4> dq = {q1[0] - q0[0], q1[1] - q0[1],
                                          q1[2] - q0[2], q1[3] - q0[3]};
        double ds2 = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
          for (std::size_t j = 0; j < 4; ++j) ds2 += gm[i][j] * dq[i] * dq[j];
        }
        ds2 = std::max(0.0, ds2);
        length += std::sqrt(ds2);
        energy += 0.5 * ds2 / ds;
      }
      energy_out = energy;
      return length;
    };

    // Straight-line length in physical z coordinates.
    {
      double len_straight = 0.0;
      for (int m = 0; m < M; ++m) {
        const double s0 = static_cast<double>(m) / static_cast<double>(M);
        const double s1 = static_cast<double>(m + 1) / static_cast<double>(M);
        const double sm = 0.5 * (s0 + s1);
        std::vector<double> qm(4, 0.0);
        std::array<double, 4> dq{};
        for (std::size_t i = 0; i < 4; ++i) {
          qm[i] = (1.0 - sm) * zA[i] + sm * zB[i];
          dq[i] = (zB[i] - zA[i]) / static_cast<double>(M);
        }
        const auto gm = evaluate_climate_thermo_metric_matrix(qm, p);
        double ds2 = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
          for (std::size_t j = 0; j < 4; ++j) ds2 += gm[i][j] * dq[i] * dq[j];
        }
        len_straight += std::sqrt(std::max(0.0, ds2));
      }
      rep.straight_path_length = len_straight;
    }

    // Initialize curve in u-coordinates (linear interpolation between uA and uB).
    const auto uA = to_u(zA);
    const auto uB = to_u(zB);
    std::vector<std::array<double, 4>> u_nodes(static_cast<std::size_t>(M + 1));
    for (int m = 0; m <= M; ++m) {
      const double s = static_cast<double>(m) / static_cast<double>(M);
      for (std::size_t i = 0; i < 4; ++i) u_nodes[static_cast<std::size_t>(m)][i] = (1.0 - s) * uA[i] + s * uB[i];
    }

    double cur_energy = 0.0;
    double cur_len = eval_path_length_and_energy(u_nodes, cur_energy);

    // Coordinate-wise Armijo backtracking gradient descent on discrete geodesic energy E[u].
    const int n_int = M - 1;
    if (n_int > 0 && cur_len > 1e-12) {
      std::vector<std::array<double, 4>> grad(static_cast<std::size_t>(M + 1), {0.0, 0.0, 0.0, 0.0});
      const std::array<double, 4> du_eps = {1e-3, 1e-4, 1e-4, 1e-4};
      const std::array<double, 4> scale_u = {10.0, 1.0, 1.0, 1.0};
      double step_size = 0.05;

      for (int iter = 0; iter < std::max(1, p.geodesic_iters); ++iter) {
        double grad_norm_sq = 0.0;
        for (int m = 1; m < M; ++m) {
          for (std::size_t c = 0; c < 4; ++c) {
            const double orig = u_nodes[static_cast<std::size_t>(m)][c];
            double ep = 0.0, em = 0.0;
            u_nodes[static_cast<std::size_t>(m)][c] = orig + du_eps[c];
            eval_path_length_and_energy(u_nodes, ep);
            u_nodes[static_cast<std::size_t>(m)][c] = orig - du_eps[c];
            eval_path_length_and_energy(u_nodes, em);
            u_nodes[static_cast<std::size_t>(m)][c] = orig;
            const double g_mc = (ep - em) / (2.0 * du_eps[c]);
            grad[static_cast<std::size_t>(m)][c] = g_mc;
            grad_norm_sq += (g_mc * scale_u[c]) * (g_mc * scale_u[c]);
          }
        }
        if (grad_norm_sq < 1e-14) break;

        // Preconditioned backtracking line search.
        bool accepted = false;
        std::vector<std::array<double, 4>> trial = u_nodes;
        for (int ls = 0; ls < 12; ++ls) {
          for (int m = 1; m < M; ++m) {
            for (std::size_t c = 0; c < 4; ++c) {
              trial[static_cast<std::size_t>(m)][c] =
                  u_nodes[static_cast<std::size_t>(m)][c] -
                  step_size * scale_u[c] * scale_u[c] * grad[static_cast<std::size_t>(m)][c];
            }
          }
          double trial_energy = 0.0;
          const double trial_len = eval_path_length_and_energy(trial, trial_energy);
          if (trial_energy < cur_energy - 1e-12) {
            u_nodes.swap(trial);
            cur_energy = trial_energy;
            cur_len = trial_len;
            step_size = std::min(step_size * 1.25, 0.5);
            accepted = true;
            break;
          }
          step_size *= 0.5;
        }
        if (!accepted) break;
      }
    }

    rep.geodesic_path_length = std::min(cur_len, rep.straight_path_length);
    rep.geodesic_path.resize(static_cast<std::size_t>(M + 1));
    for (int m = 0; m <= M; ++m) {
      rep.geodesic_path[static_cast<std::size_t>(m)] = from_u(u_nodes[static_cast<std::size_t>(m)]);
    }
  }

  return rep;
}

// ============================================================================
// 3A. 1D & 2D Bifurcation Continuation (Saddle-Node Folds & Hopf + First Lyapunov)
// ============================================================================

struct SaddleNodePoint {
  double mu = 0.0;
  std::vector<double> state;
  double det_J = 0.0;
  double trace_J = 0.0;
};

struct HopfPoint {
  double mu = 0.0;
  std::array<double, 2> state{0.0, 0.0};
  double omega0 = 0.0;               // sqrt(det J)
  double trace_J = 0.0;
  double det_J = 0.0;
  double first_lyapunov_ell1 = 0.0;  // < 0 supercritical, > 0 subcritical
  bool supercritical = false;
};

struct BifurcationContinuationReport {
  bool ok = true;
  std::vector<double> mu_grid;
  std::vector<std::vector<double>> equilibria;
  std::vector<double> det_J_series;
  std::vector<double> trace_J_series;
  std::vector<bool> stable_series;
  std::vector<SaddleNodePoint> saddle_nodes;
  std::vector<HopfPoint> hopf_points;
};

namespace detail {

// Compute 2x2 Jacobian of F(x, y; mu) via 4th-order central finite differences.
template <class Sys2D>
inline std::array<double, 4> jacobian_2d(Sys2D&& F, double x, double y, double mu,
                                         double h = 1e-4) {
  const auto fpx2 = F(x + 2.0 * h, y, mu);
  const auto fpx1 = F(x + h, y, mu);
  const auto fmx1 = F(x - h, y, mu);
  const auto fmx2 = F(x - 2.0 * h, y, mu);
  const auto fpy2 = F(x, y + 2.0 * h, mu);
  const auto fpy1 = F(x, y + h, mu);
  const auto fmy1 = F(x, y - h, mu);
  const auto fmy2 = F(x, y - 2.0 * h, mu);
  const double inv12h = 1.0 / (12.0 * h);
  return {
      (-fpx2[0] + 8.0 * fpx1[0] - 8.0 * fmx1[0] + fmx2[0]) * inv12h,
      (-fpy2[0] + 8.0 * fpy1[0] - 8.0 * fmy1[0] + fmy2[0]) * inv12h,
      (-fpx2[1] + 8.0 * fpx1[1] - 8.0 * fmx1[1] + fmx2[1]) * inv12h,
      (-fpy2[1] + 8.0 * fpy1[1] - 8.0 * fmy1[1] + fmy2[1]) * inv12h
  };
}

template <class Sys2D>
inline bool newton_2d(Sys2D&& F, double mu, double& x, double& y,
                      int max_iter = 40, double tol = 1e-12) {
  for (int it = 0; it < max_iter; ++it) {
    const auto fv = F(x, y, mu);
    if (!std::isfinite(fv[0]) || !std::isfinite(fv[1])) return false;
    if (std::hypot(fv[0], fv[1]) <= tol) return true;
    const auto J = jacobian_2d(F, x, y, mu);
    const double det = J[0] * J[3] - J[1] * J[2];
    if (!std::isfinite(det) || std::fabs(det) < 1e-15) return false;
    const double dx = (-fv[0] * J[3] + fv[1] * J[1]) / det;
    const double dy = (-J[0] * fv[1] + J[2] * fv[0]) / det;
    x += dx;
    y += dy;
    if (std::hypot(dx, dy) <= tol * (1.0 + std::hypot(x, y))) {
      const auto f_chk = F(x, y, mu);
      return std::hypot(f_chk[0], f_chk[1]) <= 1e-9;
    }
  }
  const auto f_chk = F(x, y, mu);
  return std::hypot(f_chk[0], f_chk[1]) <= 1e-9;
}

// Compute exact Kuznetsov first Lyapunov coefficient ell_1(0) at a 2D Hopf point (x0, y0, mu0):
//   ell_1(0) = (1 / (2 omega0)) Re(g_21) - (1 / (2 omega0^2)) Im(g_20 g_11).
// Uses directional finite differences for multilinear tensors B(u,v) and C(u,v,w).
template <class Sys2D>
inline double compute_first_lyapunov_2d(Sys2D&& F, double x0, double y0, double mu0,
                                        const std::array<double, 4>& J, double omega0) {
  using cd = std::complex<double>;
  const cd I(0.0, 1.0);
  // Solve (J - i omega0 I) q = 0 and (J^T + i omega0 I) p = 0.
  std::array<cd, 2> q;
  if (std::fabs(J[1]) >= std::fabs(J[2])) {
    q = {cd(J[1], 0.0), cd(-J[0], omega0)};
  } else {
    q = {cd(-J[3], omega0), cd(J[2], 0.0)};
  }
  const double qn = std::sqrt(std::norm(q[0]) + std::norm(q[1]));
  if (qn > 1e-15) { q[0] /= qn; q[1] /= qn; }

  std::array<cd, 2> p;
  if (std::fabs(J[2]) >= std::fabs(J[1])) {
    p = {cd(J[2], 0.0), cd(-J[0], -omega0)};
  } else {
    p = {cd(-J[3], -omega0), cd(J[1], 0.0)};
  }
  // Normalize so <p, q> = conj(p_0)*q_0 + conj(p_1)*q_1 = 1.
  const cd pq = std::conj(p[0]) * q[0] + std::conj(p[1]) * q[1];
  if (std::abs(pq) < 1e-15) return 0.0;
  p[0] /= std::conj(pq);
  p[1] /= std::conj(pq);

  const double h = 1e-3;
  // Evaluate real symmetric 2nd derivative tensor B_{c,a,b} = d^2 F_c / (dz_a dz_b)
  // and 3rd derivative tensor C_{c,a,b,d} = d^3 F_c / (dz_a dz_b dz_d).
  auto f_eval = [&](double dx, double dy) { return F(x0 + dx, y0 + dy, mu0); };
  const auto f00 = f_eval(0.0, 0.0);
  const auto fp0 = f_eval(h, 0.0), fm0 = f_eval(-h, 0.0);
  const auto f0p = f_eval(0.0, h), f0m = f_eval(0.0, -h);
  const auto fpp = f_eval(h, h), fpm = f_eval(h, -h), fmp = f_eval(-h, h), fmm = f_eval(-h, -h);
  const auto fp20 = f_eval(2.0 * h, 0.0), fm20 = f_eval(-2.0 * h, 0.0);
  const auto f0p2 = f_eval(0.0, 2.0 * h), f0m2 = f_eval(0.0, -2.0 * h);

  double B[2][2][2]{};
  double C[2][2][2][2]{};
  const double inv_h2 = 1.0 / (h * h);
  const double inv_4h2 = 0.25 / (h * h);
  const double inv_2h3 = 0.5 / (h * h * h);

  for (int c = 0; c < 2; ++c) {
    // 2nd partials: f_xx, f_xy, f_yy.
    const double fxx = (fp0[c] - 2.0 * f00[c] + fm0[c]) * inv_h2;
    const double fyy = (f0p[c] - 2.0 * f00[c] + f0m[c]) * inv_h2;
    const double fxy = (fpp[c] - fpm[c] - fmp[c] + fmm[c]) * inv_4h2;
    B[c][0][0] = fxx;
    B[c][0][1] = B[c][1][0] = fxy;
    B[c][1][1] = fyy;

    // 3rd partials: f_xxx, f_xxy, f_xyy, f_yyy.
    const double fxxx = (fp20[c] - 2.0 * fp0[c] + 2.0 * fm0[c] - fm20[c]) * inv_2h3;
    const double fyyy = (f0p2[c] - 2.0 * f0p[c] + 2.0 * f0m[c] - f0m2[c]) * inv_2h3;
    const double fxxy = ((fpp[c] - 2.0 * f0p[c] + fmp[c]) - (fpm[c] - 2.0 * f0m[c] + fmm[c])) * inv_2h3;
    const double fxyy = ((fpp[c] - 2.0 * fp0[c] + fpm[c]) - (fmp[c] - 2.0 * fm0[c] + fmm[c])) * inv_2h3;

    C[c][0][0][0] = fxxx;
    C[c][0][0][1] = C[c][0][1][0] = C[c][1][0][0] = fxxy;
    C[c][0][1][1] = C[c][1][0][1] = C[c][1][1][0] = fxyy;
    C[c][1][1][1] = fyyy;
  }

  auto apply_B = [&](const std::array<cd, 2>& u, const std::array<cd, 2>& v) {
    std::array<cd, 2> out{0.0, 0.0};
    for (int c = 0; c < 2; ++c) {
      for (int a = 0; a < 2; ++a) {
        for (int b = 0; b < 2; ++b) out[c] += B[c][a][b] * u[a] * v[b];
      }
    }
    return out;
  };
  auto apply_C = [&](const std::array<cd, 2>& u, const std::array<cd, 2>& v,
                     const std::array<cd, 2>& w) {
    std::array<cd, 2> out{0.0, 0.0};
    for (int c = 0; c < 2; ++c) {
      for (int a = 0; a < 2; ++a) {
        for (int b = 0; b < 2; ++b) {
          for (int d = 0; d < 2; ++d) out[c] += C[c][a][b][d] * u[a] * v[b] * w[d];
        }
      }
    }
    return out;
  };
  auto inner = [&](const std::array<cd, 2>& u, const std::array<cd, 2>& v) {
    return std::conj(u[0]) * v[0] + std::conj(u[1]) * v[1];
  };

  const std::array<cd, 2> qbar = {std::conj(q[0]), std::conj(q[1])};
  const cd g20 = inner(p, apply_B(q, q));
  const cd g11 = inner(p, apply_B(q, qbar));
  const cd g21 = inner(p, apply_C(q, q, qbar));

  return (0.5 / omega0) * g21.real() - (0.5 / (omega0 * omega0)) * (g20 * g11).imag();
}

}  // namespace detail

// 2D continuation locating saddle-node folds (det J = 0) and Hopf points
// (tr J = 0, det J > 0 + exact first Lyapunov coefficient ell_1).
// Sys2D: (double x, double y, double mu) -> std::array<double, 2>
template <class Sys2D>
inline BifurcationContinuationReport track_climate_bifurcations_2d(
    Sys2D&& F,
    double mu_min,
    double mu_max,
    int n_steps,
    std::array<double, 2> initial_guess) {
  BifurcationContinuationReport rep;
  if (!std::isfinite(mu_min) || !std::isfinite(mu_max) || mu_max <= mu_min || n_steps < 2 ||
      !std::isfinite(initial_guess[0]) || !std::isfinite(initial_guess[1])) {
    rep.ok = false;
    return rep;
  }

  double x = initial_guess[0];
  double y = initial_guess[1];
  double prev_mu = mu_min;
  double prev_det = 0.0;
  double prev_tr = 0.0;
  std::array<double, 2> prev_state = {x, y};
  bool have_prev = false;

  for (int i = 0; i <= n_steps; ++i) {
    const double mu = mu_min + (mu_max - mu_min) * static_cast<double>(i) /
                                   static_cast<double>(n_steps);
    double xc = x, yc = y;
    if (!detail::newton_2d(F, mu, xc, yc)) {
      have_prev = false;
      continue;
    }
    x = xc;
    y = yc;
    const auto J = detail::jacobian_2d(F, x, y, mu);
    const double tr = J[0] + J[3];
    const double det = J[0] * J[3] - J[1] * J[2];

    rep.mu_grid.push_back(mu);
    rep.equilibria.push_back({x, y});
    rep.det_J_series.push_back(det);
    rep.trace_J_series.push_back(tr);
    rep.stable_series.push_back(tr < 0.0 && det > 0.0);

    if (have_prev) {
      // Detect saddle-node fold: sign change in det(J).
      if (prev_det * det < 0.0) {
        auto det_of_mu = [&](double m) {
          double xm = prev_state[0], ym = prev_state[1];
          if (!detail::newton_2d(F, m, xm, ym)) return std::numeric_limits<double>::quiet_NaN();
          const auto Jm = detail::jacobian_2d(F, xm, ym, m);
          return Jm[0] * Jm[3] - Jm[1] * Jm[2];
        };
        if (const auto m_sn = detail::brentq(det_of_mu, prev_mu, mu)) {
          double xs = prev_state[0], ys = prev_state[1];
          if (detail::newton_2d(F, *m_sn, xs, ys)) {
            const auto Js = detail::jacobian_2d(F, xs, ys, *m_sn);
            SaddleNodePoint sn;
            sn.mu = *m_sn;
            sn.state = {xs, ys};
            sn.det_J = Js[0] * Js[3] - Js[1] * Js[2];
            sn.trace_J = Js[0] + Js[3];
            if (rep.saddle_nodes.empty() ||
                std::fabs(sn.mu - rep.saddle_nodes.back().mu) > 1e-6) {
              rep.saddle_nodes.push_back(sn);
            }
          }
        }
      }

      // Detect Hopf bifurcation: sign change in tr(J) while det(J) > 0.
      if (prev_tr * tr <= 0.0 && prev_det > 0.0 && det > 0.0 && (prev_tr != tr)) {
        auto tr_of_mu = [&](double m) {
          double xm = prev_state[0], ym = prev_state[1];
          if (!detail::newton_2d(F, m, xm, ym)) return std::numeric_limits<double>::quiet_NaN();
          const auto Jm = detail::jacobian_2d(F, xm, ym, m);
          return Jm[0] + Jm[3];
        };
        if (const auto m_h = detail::brentq(tr_of_mu, prev_mu, mu)) {
          double xh = prev_state[0], yh = prev_state[1];
          if (detail::newton_2d(F, *m_h, xh, yh)) {
            const auto Jh = detail::jacobian_2d(F, xh, yh, *m_h);
            const double d_h = Jh[0] * Jh[3] - Jh[1] * Jh[2];
            if (d_h > 0.0) {
              HopfPoint hp;
              hp.mu = *m_h;
              hp.state = {xh, yh};
              hp.det_J = d_h;
              hp.trace_J = Jh[0] + Jh[3];
              hp.omega0 = std::sqrt(d_h);
              hp.first_lyapunov_ell1 = detail::compute_first_lyapunov_2d(F, xh, yh, *m_h, Jh, hp.omega0);
              hp.supercritical = (hp.first_lyapunov_ell1 < 0.0);
              if (rep.hopf_points.empty() ||
                  std::fabs(hp.mu - rep.hopf_points.back().mu) > 1e-6) {
                rep.hopf_points.push_back(hp);
              }
            }
          }
        }
      }
    }

    prev_mu = mu;
    prev_det = det;
    prev_tr = tr;
    prev_state = {x, y};
    have_prev = true;
  }

  return rep;
}

// 1D climate EBM fold continuation over radiative forcing dF in [dF_min, dF_max].
inline BifurcationContinuationReport track_climate_bifurcations(
    const ClimatePotentialParams& base_params,
    double dF_min = -40.0,
    double dF_max = 60.0,
    int n_steps = 200) {
  BifurcationContinuationReport rep;
  if (!std::isfinite(dF_min) || !std::isfinite(dF_max) || dF_max <= dF_min || n_steps < 2) {
    rep.ok = false;
    return rep;
  }
  ClimatePotentialParams p = base_params;
  const auto pot = reconstruct_climate_potential(p);
  if (!pot.ok) {
    rep.ok = false;
    return rep;
  }

  // Record the exact warm-branch and cold-branch saddle-node folds.
  if (pot.warm_fold_dF >= dF_min && pot.warm_fold_dF <= dF_max) {
    SaddleNodePoint sn_w;
    sn_w.mu = pot.warm_fold_dF;
    sn_w.state = {pot.warm_fold_T};
    sn_w.det_J = -potential_curvature(p, pot.warm_fold_T);
    sn_w.trace_J = sn_w.det_J;
    rep.saddle_nodes.push_back(sn_w);
  }
  if (pot.cold_fold_dF >= dF_min && pot.cold_fold_dF <= dF_max) {
    SaddleNodePoint sn_c;
    sn_c.mu = pot.cold_fold_dF;
    sn_c.state = {pot.cold_fold_T};
    sn_c.det_J = -potential_curvature(p, pot.cold_fold_T);
    sn_c.trace_J = sn_c.det_J;
    rep.saddle_nodes.push_back(sn_c);
  }

  // Sweep forcing dF and track the highest (warmest) stable branch equilibrium.
  for (int i = 0; i <= n_steps; ++i) {
    const double df = dF_min + (dF_max - dF_min) * static_cast<double>(i) /
                                   static_cast<double>(n_steps);
    p.co2_ppm = p.co2_ref_ppm;
    p.ch4_ppb = p.ch4_ref_ppb;
    p.df_aerosol = 0.0;
    p.df_extra = df;
    const auto r = reconstruct_climate_potential(p);
    if (!r.ok || r.wells.empty()) continue;
    const auto& eq = r.wells.back();
    rep.mu_grid.push_back(df);
    rep.equilibria.push_back({eq.T});
    rep.det_J_series.push_back(-eq.curvature);
    rep.trace_J_series.push_back(-eq.curvature);
    rep.stable_series.push_back(eq.stable);
  }
  return rep;
}

// ============================================================================
// 3B. Deterministic Monte Carlo Menck Basin Stability S_B in [0, 1]
// ============================================================================

struct BasinStabilityConfig {
  int n_samples = 500;
  double t_horizon = 80.0;
  double dt = 0.1;
  double target_radius = 2.0;
  std::uint64_t seed = 20261201ULL;
};

struct BasinStabilityReport {
  bool ok = true;
  int n_samples = 0;
  int n_converged_target = 0;
  double basin_stability = 0.0;   // S_B in [0, 1]
  double standard_error = 0.0;    // sqrt(S_B * (1 - S_B) / N)
  double mean_convergence_time = 0.0;
};

// Generic d-dimensional ODE Menck Basin Stability estimator via RK4 + Xoshiro256StarStar.
template <class RhsFn>
inline BasinStabilityReport estimate_basin_stability(
    RhsFn&& rhs,
    const std::vector<double>& box_min,
    const std::vector<double>& box_max,
    const std::vector<double>& target_attractor,
    const BasinStabilityConfig& cfg = {}) {
  BasinStabilityReport rep;
  const std::size_t dim = box_min.size();
  if (dim == 0 || box_max.size() != dim || target_attractor.size() != dim ||
      cfg.n_samples < 1 || !std::isfinite(cfg.t_horizon) || cfg.t_horizon <= 0.0 ||
      !std::isfinite(cfg.dt) || cfg.dt <= 0.0 || !std::isfinite(cfg.target_radius) ||
      cfg.target_radius <= 0.0) {
    rep.ok = false;
    return rep;
  }
  for (std::size_t i = 0; i < dim; ++i) {
    if (!std::isfinite(box_min[i]) || !std::isfinite(box_max[i]) ||
        !std::isfinite(target_attractor[i]) || box_max[i] < box_min[i]) {
      rep.ok = false;
      return rep;
    }
  }

  Xoshiro256StarStar rng(cfg.seed);
  const int n_steps = std::max(1, static_cast<int>(std::ceil(cfg.t_horizon / cfg.dt)));
  const double h = cfg.t_horizon / static_cast<double>(n_steps);
  const double r2_target = cfg.target_radius * cfg.target_radius;

  int hits = 0;
  double sum_t_conv = 0.0;
  std::vector<double> x(dim), xt(dim), k1(dim), k2(dim), k3(dim), k4(dim);

  for (int s = 0; s < cfg.n_samples; ++s) {
    for (std::size_t i = 0; i < dim; ++i) {
      x[i] = box_min[i] + (box_max[i] - box_min[i]) * rng.next_uniform();
    }
    double t_conv = cfg.t_horizon;
    bool in_target = false;

    for (int step = 0; step < n_steps; ++step) {
      k1 = rhs(x);
      for (std::size_t i = 0; i < dim; ++i) xt[i] = x[i] + 0.5 * h * k1[i];
      k2 = rhs(xt);
      for (std::size_t i = 0; i < dim; ++i) xt[i] = x[i] + 0.5 * h * k2[i];
      k3 = rhs(xt);
      for (std::size_t i = 0; i < dim; ++i) xt[i] = x[i] + h * k3[i];
      k4 = rhs(xt);
      bool ok_step = true;
      for (std::size_t i = 0; i < dim; ++i) {
        x[i] += (h / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
        if (!std::isfinite(x[i])) { ok_step = false; break; }
      }
      if (!ok_step) break;

      double d2 = 0.0;
      for (std::size_t i = 0; i < dim; ++i) {
        const double d = x[i] - target_attractor[i];
        d2 += d * d;
      }
      if (!in_target && d2 <= r2_target) {
        in_target = true;
        t_conv = static_cast<double>(step + 1) * h;
      }
    }

    double final_d2 = 0.0;
    for (std::size_t i = 0; i < dim; ++i) {
      const double d = x[i] - target_attractor[i];
      final_d2 += d * d;
    }
    if (std::isfinite(final_d2) && final_d2 <= r2_target) {
      ++hits;
      sum_t_conv += t_conv;
    }
  }

  rep.n_samples = cfg.n_samples;
  rep.n_converged_target = hits;
  rep.basin_stability = static_cast<double>(hits) / static_cast<double>(cfg.n_samples);
  rep.standard_error = std::sqrt(rep.basin_stability * (1.0 - rep.basin_stability) /
                                 static_cast<double>(cfg.n_samples));
  rep.mean_convergence_time = (hits > 0) ? (sum_t_conv / static_cast<double>(hits)) : cfg.t_horizon;
  return rep;
}

// Convenience overload for 1D climate EBM warm-branch basin stability on [T_lo, T_hi].
inline BasinStabilityReport estimate_basin_stability(
    const ClimatePotentialParams& p,
    double T_box_lo,
    double T_box_hi,
    double target_T,
    const BasinStabilityConfig& cfg = {}) {
  const double df = compute_chemical_forcing(p);
  auto rhs = [p, df](const std::vector<double>& x) -> std::vector<double> {
    return {climate_drift(p, x[0], df)};
  };
  return estimate_basin_stability(rhs, {T_box_lo}, {T_box_hi}, {target_T}, cfg);
}

// ============================================================================
// 4. Early-Warning Tipping Indicators & Flickering Diagnostics
// ============================================================================

struct TippingIndicatorConfig {
  double dt = 1.0;
  int window_size = 100;
  int window_stride = 10;
  double noise_sigma = 0.0;        // optional known noise sigma (estimated if <= 0)
  double ar1_floor = 1e-6;         // epsilon in lambda_hat = -ln(max(rho1, eps)) / dt
  double switch_hysteresis = 0.25; // fraction of global std for mode-switching hysteresis
};

struct KendallTrend {
  double tau = 0.0;       // in [-1, 1]
  double z_score = 0.0;
  double p_value = 1.0;   // two-sided normal approximation
};

struct TippingIndicatorsReport {
  bool ok = true;
  int n_windows = 0;
  std::vector<double> window_times;
  std::vector<double> ar1_series;
  std::vector<double> restoring_rate_series;
  std::vector<double> variance_series;
  std::vector<double> skewness_series;
  std::vector<double> kurtosis_series;
  std::vector<double> susceptibility_series;
  std::vector<double> bimodality_series;        // BC = (gamma1^2 + 1) / kurtosis
  std::vector<double> mode_switch_rate_series;  // switches per unit time

  KendallTrend kendall_ar1;
  KendallTrend kendall_restoring_rate;
  KendallTrend kendall_variance;
  KendallTrend kendall_skewness;

  double global_bimodality_coeff = 0.0;
  double global_mode_switch_rate = 0.0;
  bool flickering_detected = false;
  double estimated_noise_sigma = 0.0;
  double kramers_mean_escape_time = std::numeric_limits<double>::infinity();
};

inline KendallTrend compute_kendall_tau(const std::vector<double>& y) noexcept {
  KendallTrend kt;
  const std::size_t n = y.size();
  if (n < 3) return kt;
  std::int64_t conc = 0, disc = 0, ties_y = 0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const double dy = y[j] - y[i];
      if (dy > 1e-15) ++conc;
      else if (dy < -1e-15) ++disc;
      else ++ties_y;
    }
  }
  const double n_pairs = 0.5 * static_cast<double>(n) * static_cast<double>(n - 1);
  const double denom = std::sqrt(std::max(1.0, n_pairs * (n_pairs - static_cast<double>(ties_y))));
  kt.tau = static_cast<double>(conc - disc) / denom;
  const double var_s = static_cast<double>(n) * static_cast<double>(n - 1) *
                       static_cast<double>(2 * n + 5) / 18.0;
  kt.z_score = (var_s > 0.0) ? (static_cast<double>(conc - disc) / std::sqrt(var_s)) : 0.0;
  kt.p_value = std::erfc(std::fabs(kt.z_score) / std::numbers::sqrt2);
  return kt;
}

inline TippingIndicatorsReport analyze_tipping_indicators(
    const std::vector<double>& x_series,
    const TippingIndicatorConfig& cfg = {}) {
  TippingIndicatorsReport rep;
  const std::size_t N = x_series.size();
  if (N < 24 || !std::isfinite(cfg.dt) || cfg.dt <= 0.0) {
    rep.ok = false;
    return rep;
  }
  for (double v : x_series) {
    if (!std::isfinite(v)) { rep.ok = false; return rep; }
  }

  const int W = std::clamp(cfg.window_size, 12, static_cast<int>(N));
  const int S = std::clamp(cfg.window_stride, 1, std::max(1, W));
  const double dt = cfg.dt;
  const double eps = detail::positive_or(cfg.ar1_floor, 1e-6);

  // Global moments & mode-switching rate (flickering diagnostic).
  double g_mean = 0.0;
  for (double v : x_series) g_mean += v;
  g_mean /= static_cast<double>(N);
  double m2 = 0.0, m3 = 0.0, m4 = 0.0;
  for (double v : x_series) {
    const double d = v - g_mean;
    const double d2 = d * d;
    m2 += d2;
    m3 += d2 * d;
    m4 += d2 * d2;
  }
  m2 /= static_cast<double>(N);
  m3 /= static_cast<double>(N);
  m4 /= static_cast<double>(N);
  const double g_std = std::sqrt(std::max(0.0, m2));
  const double g_skew = (g_std > 1e-15) ? (m3 / (g_std * g_std * g_std)) : 0.0;
  const double g_kurt = (m2 > 1e-30) ? std::max(1.0, m4 / (m2 * m2)) : 3.0;
  rep.global_bimodality_coeff = (g_skew * g_skew + 1.0) / g_kurt;

  auto count_switches = [&](std::size_t start, std::size_t len, double center, double band) {
    int state = 0;  // -1 below, +1 above
    int switches = 0;
    for (std::size_t i = start; i < start + len; ++i) {
      if (x_series[i] > center + band) {
        if (state == -1) ++switches;
        state = 1;
      } else if (x_series[i] < center - band) {
        if (state == 1) ++switches;
        state = -1;
      }
    }
    return static_cast<double>(switches) / (static_cast<double>(len) * dt);
  };

  std::vector<double> sorted_all = x_series;
  std::sort(sorted_all.begin(), sorted_all.end());
  const double g_median = sorted_all[N / 2];
  const double hyst_band = detail::positive_or(cfg.switch_hysteresis, 0.25) * g_std;
  rep.global_mode_switch_rate = count_switches(0, N, g_median, hyst_band);
  rep.flickering_detected =
      (rep.global_bimodality_coeff > 5.0 / 9.0) && (rep.global_mode_switch_rate > 0.0);

  // Estimate noise amplitude sigma from first-difference quadratic variation if not supplied.
  double sigma_est = cfg.noise_sigma;
  if (!std::isfinite(sigma_est) || sigma_est <= 0.0) {
    double qv = 0.0;
    for (std::size_t i = 1; i < N; ++i) {
      const double dx = x_series[i] - x_series[i - 1];
      qv += dx * dx;
    }
    sigma_est = std::sqrt(std::max(1e-18, qv / (static_cast<double>(N - 1) * dt)));
  }
  rep.estimated_noise_sigma = sigma_est;
  const double diff_D = 0.5 * sigma_est * sigma_est;

  // Rolling window statistics with per-window linear OLS detrending.
  std::vector<double> resid(static_cast<std::size_t>(W), 0.0);
  const double mean_t = 0.5 * static_cast<double>(W - 1);
  double s_tt = 0.0;
  for (int i = 0; i < W; ++i) {
    const double dt_i = static_cast<double>(i) - mean_t;
    s_tt += dt_i * dt_i;
  }

  for (int start = 0; start + W <= static_cast<int>(N); start += S) {
    const std::size_t ustart = static_cast<std::size_t>(start);
    double sum_y = 0.0, sum_ty = 0.0;
    for (int i = 0; i < W; ++i) {
      const double yi = x_series[ustart + static_cast<std::size_t>(i)];
      sum_y += yi;
      sum_ty += (static_cast<double>(i) - mean_t) * yi;
    }
    const double mean_y = sum_y / static_cast<double>(W);
    const double slope = (s_tt > 0.0) ? (sum_ty / s_tt) : 0.0;

    double w_m2 = 0.0, w_m3 = 0.0, w_m4 = 0.0;
    for (int i = 0; i < W; ++i) {
      const double r = x_series[ustart + static_cast<std::size_t>(i)] -
                       (mean_y + slope * (static_cast<double>(i) - mean_t));
      resid[static_cast<std::size_t>(i)] = r;
      const double r2 = r * r;
      w_m2 += r2;
      w_m3 += r2 * r;
      w_m4 += r2 * r2;
    }
    const double var = w_m2 / static_cast<double>(W);
    const double sd = std::sqrt(std::max(0.0, var));
    const double skew = (sd > 1e-15) ? ((w_m3 / static_cast<double>(W)) / (sd * sd * sd)) : 0.0;
    const double kurt = (var > 1e-30) ? std::max(1.0, (w_m4 / static_cast<double>(W)) / (var * var)) : 3.0;
    const double bc = (skew * skew + 1.0) / kurt;

    // Detrended lag-1 autocorrelation AR(1).
    double num_ar = 0.0, den_ar = 0.0;
    for (int i = 0; i + 1 < W; ++i) {
      num_ar += resid[static_cast<std::size_t>(i)] * resid[static_cast<std::size_t>(i + 1)];
      den_ar += resid[static_cast<std::size_t>(i)] * resid[static_cast<std::size_t>(i)];
    }
    const double rho1 = (den_ar > 1e-24) ? std::clamp(num_ar / den_ar, -0.999999, 0.999999) : 0.0;
    const double lam = -std::log(std::max(rho1, eps)) / dt;
    // Generalized linear susceptibility chi = Var / (sigma^2 / 2) ~ 1 / lambda.
    const double chi = var / std::max(diff_D, 1e-18);
    const double sw_rate = count_switches(ustart, static_cast<std::size_t>(W), mean_y,
                                          detail::positive_or(cfg.switch_hysteresis, 0.25) * sd);

    rep.window_times.push_back((static_cast<double>(start) + 0.5 * static_cast<double>(W - 1)) * dt);
    rep.ar1_series.push_back(rho1);
    rep.restoring_rate_series.push_back(lam);
    rep.variance_series.push_back(var);
    rep.skewness_series.push_back(skew);
    rep.kurtosis_series.push_back(kurt);
    rep.susceptibility_series.push_back(chi);
    rep.bimodality_series.push_back(bc);
    rep.mode_switch_rate_series.push_back(sw_rate);
  }

  rep.n_windows = static_cast<int>(rep.window_times.size());
  rep.kendall_ar1 = compute_kendall_tau(rep.ar1_series);
  rep.kendall_restoring_rate = compute_kendall_tau(rep.restoring_rate_series);
  rep.kendall_variance = compute_kendall_tau(rep.variance_series);
  rep.kendall_skewness = compute_kendall_tau(rep.skewness_series);

  // Empirical Kramers mean escape time from quasi-potential reconstruction if bimodal.
  const auto qpot = reconstruct_empirical_quasipotential(x_series, sigma_est, 161);
  if (qpot.ok && qpot.empirical_barrier > 0.0 && !rep.restoring_rate_series.empty()) {
    const double lam_typ = std::max(rep.restoring_rate_series.front(), 1e-4);
    const double rate_k = (lam_typ / (2.0 * std::numbers::pi)) *
                          std::exp(-2.0 * qpot.empirical_barrier / (sigma_est * sigma_est));
    if (rate_k > 1e-300) rep.kramers_mean_escape_time = 1.0 / rate_k;
  }

  return rep;
}

}  // namespace climate::landscape
