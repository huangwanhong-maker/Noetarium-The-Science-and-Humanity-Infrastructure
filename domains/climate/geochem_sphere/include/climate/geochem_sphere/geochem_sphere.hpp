// Spherical Geometry Operators, Stiff ROS2 Atmospheric-Geochemical Kinetics,
// IMEX Coupled Spherical Climate-Chemistry PDE, and Spherical-Harmonic Turing
// Pattern Analysis on S^2 (climate::geochem_sphere, ADR 0195).
//
// Strictly pure header-only C++20: zero external libraries, zero file/network/stdout
// I/O, zero raw new/delete, cross-platform deterministic SplitMix64 + xoshiro256**,
// complete NaN/Inf/domain input validation.
//
// Four core engines:
//   1. ZonalBandOperator & SphericalGrid:
//      Exact finite-volume cos(phi)-weighted spherical Laplacian Delta_{S^2} on 1D
//      zonal latitude bands and 2D lat-lon meshes conserving sum w_ij (Delta_{S^2} u)_ij = 0
//      to machine precision (< 1e-13), Coriolis f(phi) = 2 Omega sin(phi), meridional
//      eddy diffusivity D(phi), conservative advection, and exact O(N) Thomas implicit
//      diffusive step.
//   2. solve_ros2 & solve_atmospheric_kinetics:
//      Self-contained 2-stage L-stable Rosenbrock (ROS2, gamma = 1 - 1/sqrt(2)) stiff
//      ODE integrator with embedded error control and positivity preservation (handling
//      stiffness > 1e6), solving coupled CO2, CH4-OH Arrhenius + permafrost, Clausius-
//      Clapeyron H2O (~7%/K), Chapman + catalytic NOx/ClOx O3, and Twomey aerosol-cloud
//      albedo kinetics.
//   3. simulate_spherical_geochem_climate:
//      IMEX operator-split coupled spherical PDE (implicit meridional diffusion + ROS2
//      stiff chemistry + radiative balance on S^2), reporting mass-conservation residual,
//      equator-to-pole T(phi), polar amplification factor, ice-edge latitude, and
//      radiative-metric shift.
//   4. analyze_spherical_turing_patterns:
//      Exact spherical-harmonic Turing dispersion lambda(ell) = max Re eig(J - ell(ell+1)/R^2 D)
//      for Schnakenberg, Gray-Scott, Cloud-Aerosol-Humidity, and arbitrary (J, D) kinetics,
//      returning onset planetary radius R_crit, unstable mode band [l_min, l_max],
//      fastest-growing harmonic l*, and curvature shift vs flat Euclidean space.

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
#include <utility>
#include <vector>

namespace climate::geochem_sphere {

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
// Internal Linear Algebra & Sanitization Helpers
// ============================================================================

namespace detail {

inline double finite_or(double x, double fallback) noexcept {
  return std::isfinite(x) ? x : fallback;
}

inline double positive_or(double x, double fallback) noexcept {
  return (std::isfinite(x) && x > 0.0) ? x : fallback;
}

inline bool all_finite(const std::vector<double>& v) noexcept {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

// Gaussian elimination with partial pivoting for small dense systems A x = b.
inline bool solve_linear_system(std::vector<std::vector<double>> A,
                                std::vector<double> b,
                                std::vector<double>& x_out) {
  const std::size_t n = A.size();
  if (n == 0 || b.size() != n) return false;
  for (std::size_t c = 0; c < n; ++c) {
    std::size_t piv = c;
    double best = std::fabs(A[c][c]);
    for (std::size_t r = c + 1; r < n; ++r) {
      const double v = std::fabs(A[r][c]);
      if (v > best) { best = v; piv = r; }
    }
    if (!std::isfinite(best) || best < 1e-30) return false;
    if (piv != c) {
      std::swap(A[c], A[piv]);
      std::swap(b[c], b[piv]);
    }
    const double inv_piv = 1.0 / A[c][c];
    for (std::size_t r = c + 1; r < n; ++r) {
      const double f = A[r][c] * inv_piv;
      if (f == 0.0) continue;
      for (std::size_t j = c + 1; j < n; ++j) A[r][j] -= f * A[c][j];
      b[r] -= f * b[c];
    }
  }
  x_out.assign(n, 0.0);
  for (std::size_t r = n; r-- > 0;) {
    double s = b[r];
    for (std::size_t j = r + 1; j < n; ++j) s -= A[r][j] * x_out[j];
    x_out[r] = s / A[r][r];
    if (!std::isfinite(x_out[r])) return false;
  }
  return true;
}

// Thomas tridiagonal solver for a_i x_{i-1} + b_i x_i + c_i x_{i+1} = d_i.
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

// Compute max real part of eigenvalues for small real square matrix A (exact for 1x1, 2x2;
// Hessenberg + shifted QR iteration for n >= 3).
inline std::vector<std::complex<double>> small_eigenvalues(std::vector<std::vector<double>> A) {
  const std::size_t n = A.size();
  if (n == 0) return {};
  if (n == 1) return {std::complex<double>(A[0][0], 0.0)};
  if (n == 2) {
    const double tr = A[0][0] + A[1][1];
    const double det = A[0][0] * A[1][1] - A[0][1] * A[1][0];
    const double disc = tr * tr - 4.0 * det;
    if (disc >= 0.0) {
      const double s = std::sqrt(disc);
      return {{0.5 * (tr + s), 0.0}, {0.5 * (tr - s), 0.0}};
    }
    const double s = std::sqrt(-disc);
    return {{0.5 * tr, 0.5 * s}, {0.5 * tr, -0.5 * s}};
  }

  // Householder reduction to upper Hessenberg + Francis double-shift QR (for n >= 3).
  std::vector<double> ort(n, 0.0);
  for (std::size_t m = 1; m + 1 < n; ++m) {
    double scale = 0.0;
    for (std::size_t i = m; i < n; ++i) scale += std::fabs(A[i][m - 1]);
    if (scale == 0.0) continue;
    double h = 0.0;
    for (std::size_t i = n; i-- > m;) {
      ort[i] = A[i][m - 1] / scale;
      h += ort[i] * ort[i];
    }
    double g = std::sqrt(h);
    if (ort[m] > 0.0) g = -g;
    h -= ort[m] * g;
    ort[m] -= g;
    for (std::size_t j = m; j < n; ++j) {
      double f = 0.0;
      for (std::size_t i = n; i-- > m;) f += ort[i] * A[i][j];
      f /= h;
      for (std::size_t i = m; i < n; ++i) A[i][j] -= f * ort[i];
    }
    for (std::size_t i = 0; i < n; ++i) {
      double f = 0.0;
      for (std::size_t j = n; j-- > m;) f += ort[j] * A[i][j];
      f /= h;
      for (std::size_t j = m; j < n; ++j) A[i][j] -= f * ort[j];
    }
    A[m][m - 1] = scale * g;
  }
  for (std::size_t i = 2; i < n; ++i) {
    for (std::size_t j = 0; j + 1 < i; ++j) A[i][j] = 0.0;
  }

  // Shifted QR iteration via Givens / Francis sweeps on Hessenberg A.
  const int nn = static_cast<int>(n);
  std::vector<std::complex<double>> out(n);
  std::vector<double> d(n, 0.0), e(n, 0.0);
  double norm = 0.0;
  for (int i = 0; i < nn; ++i) {
    for (int j = std::max(i - 1, 0); j < nn; ++j) norm += std::fabs(A[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]);
  }
  if (norm == 0.0) return out;

  const double eps = std::ldexp(1.0, -52);
  int hi = nn - 1;
  int iter = 0, total = 0;
  double exshift = 0.0;
  while (hi >= 0) {
    int lo = hi;
    while (lo > 0) {
      double sc = std::fabs(A[static_cast<std::size_t>(lo - 1)][static_cast<std::size_t>(lo - 1)]) +
                  std::fabs(A[static_cast<std::size_t>(lo)][static_cast<std::size_t>(lo)]);
      if (sc == 0.0) sc = norm;
      if (std::fabs(A[static_cast<std::size_t>(lo)][static_cast<std::size_t>(lo - 1)]) < eps * sc) break;
      --lo;
    }
    if (lo == hi) {
      d[static_cast<std::size_t>(hi)] = A[static_cast<std::size_t>(hi)][static_cast<std::size_t>(hi)] + exshift;
      e[static_cast<std::size_t>(hi)] = 0.0;
      --hi;
      iter = 0;
    } else if (lo == hi - 1) {
      const std::size_t u = static_cast<std::size_t>(hi);
      const std::size_t u1 = static_cast<std::size_t>(hi - 1);
      const double w = A[u][u1] * A[u1][u];
      const double p = 0.5 * (A[u1][u1] - A[u][u]);
      const double q = p * p + w;
      double z = std::sqrt(std::fabs(q));
      A[u][u] += exshift;
      A[u1][u1] += exshift;
      const double x = A[u][u];
      if (q >= 0.0) {
        z = (p >= 0.0) ? (p + z) : (p - z);
        d[u1] = x + z;
        d[u] = (z != 0.0) ? (x - w / z) : d[u1];
        e[u1] = e[u] = 0.0;
      } else {
        d[u1] = d[u] = x + p;
        e[u1] = z;
        e[u] = -z;
      }
      hi -= 2;
      iter = 0;
    } else {
      const std::size_t u = static_cast<std::size_t>(hi);
      const std::size_t u1 = static_cast<std::size_t>(hi - 1);
      double x = A[u][u];
      double y = A[u1][u1];
      double w = A[u][u1] * A[u1][u];
      if (iter == 10) {
        exshift += x;
        for (int i = 0; i <= hi; ++i) A[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] -= x;
        const double sc = std::fabs(A[u][u1]) + std::fabs(A[u1][static_cast<std::size_t>(hi - 2)]);
        x = y = 0.75 * sc;
        w = -0.4375 * sc * sc;
      }
      ++iter;
      if (++total > 60 * nn) break;

      int m = hi - 2;
      double p = 0.0, q = 0.0, r = 0.0;
      while (m >= lo) {
        const std::size_t um = static_cast<std::size_t>(m);
        const double z = A[um][um];
        const double rv = x - z;
        const double sv = y - z;
        p = (rv * sv - w) / A[um + 1][um] + A[um][um + 1];
        q = A[um + 1][um + 1] - z - rv - sv;
        r = A[um + 2][um + 1];
        const double sc = std::fabs(p) + std::fabs(q) + std::fabs(r);
        p /= sc; q /= sc; r /= sc;
        if (m == lo) break;
        if (std::fabs(A[um][um - 1]) * (std::fabs(q) + std::fabs(r)) <
            eps * (std::fabs(p) * (std::fabs(A[um - 1][um - 1]) + std::fabs(z) + std::fabs(A[um + 1][um + 1])))) {
          break;
        }
        --m;
      }
      for (int i = m + 2; i <= hi; ++i) {
        A[static_cast<std::size_t>(i)][static_cast<std::size_t>(i - 2)] = 0.0;
        if (i > m + 2) A[static_cast<std::size_t>(i)][static_cast<std::size_t>(i - 3)] = 0.0;
      }
      for (int k = m; k <= hi - 1; ++k) {
        const std::size_t uk = static_cast<std::size_t>(k);
        const bool notlast = (k != hi - 1);
        if (k != m) {
          p = A[uk][uk - 1];
          q = A[uk + 1][uk - 1];
          r = notlast ? A[uk + 2][uk - 1] : 0.0;
          x = std::fabs(p) + std::fabs(q) + std::fabs(r);
          if (x == 0.0) continue;
          p /= x; q /= x; r /= x;
        }
        double sc = std::sqrt(p * p + q * q + r * r);
        if (p < 0.0) sc = -sc;
        if (sc != 0.0) {
          if (k != m) A[uk][uk - 1] = -sc * x;
          else if (lo != m) A[uk][uk - 1] = -A[uk][uk - 1];
          p += sc;
          x = p / sc;
          y = q / sc;
          const double z = r / sc;
          q /= p;
          r /= p;
          for (int j = k; j < nn; ++j) {
            const std::size_t uj = static_cast<std::size_t>(j);
            p = A[uk][uj] + q * A[uk + 1][uj];
            if (notlast) {
              p += r * A[uk + 2][uj];
              A[uk + 2][uj] -= p * z;
            }
            A[uk][uj] -= p * x;
            A[uk + 1][uj] -= p * y;
          }
          for (int i = 0; i <= std::min(hi, k + 3); ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            p = x * A[ui][uk] + y * A[ui][uk + 1];
            if (notlast) {
              p += z * A[ui][uk + 2];
              A[ui][uk + 2] -= p * r;
            }
            A[ui][uk] -= p;
            A[ui][uk + 1] -= p * q;
          }
        }
      }
    }
  }
  for (std::size_t i = 0; i < n; ++i) out[i] = {d[i], e[i]};
  return out;
}

}  // namespace detail

// ============================================================================
// 1. Exact Area-Weighted Spherical Geometry Operators (1D Zonal & 2D Lat-Lon)
// ============================================================================

struct ZonalBandOperator {
  int n_lat = 0;
  double radius = 6.371e6;          // Planetary radius R (m)
  double omega_rot = 7.2921159e-5;  // Rotation rate Omega (rad s^-1)
  double dphi = 0.0;
  std::vector<double> phi;          // Cell-center latitude in (-pi/2, pi/2)
  std::vector<double> phi_edges;    // Cell-edge latitudes [-pi/2, ..., +pi/2] (size n_lat + 1)
  std::vector<double> sin_phi;
  std::vector<double> cos_phi;
  std::vector<double> cos_edges;    // cos(phi_edges), with exact 0 at +-pi/2
  std::vector<double> weights;      // Exact zone area weights sin(phi_{i+1/2}) - sin(phi_{i-1/2}), sum = 2
  std::vector<double> norm_weights; // Normalized weights w_i / 2, sum = 1
  std::vector<double> coriolis_f;   // f(phi_i) = 2 * Omega * sin(phi_i)

  explicit ZonalBandOperator(int n_bands = 60,
                             double planetary_radius = 6.371e6,
                             double rotation_rate = 7.2921159e-5)
      : n_lat(std::max(4, n_bands)),
        radius(detail::positive_or(planetary_radius, 6.371e6)),
        omega_rot(detail::finite_or(rotation_rate, 7.2921159e-5)) {
    const std::size_t n = static_cast<std::size_t>(n_lat);
    dphi = std::numbers::pi / static_cast<double>(n_lat);
    phi.resize(n);
    phi_edges.resize(n + 1);
    sin_phi.resize(n);
    cos_phi.resize(n);
    cos_edges.resize(n + 1);
    weights.resize(n);
    norm_weights.resize(n);
    coriolis_f.resize(n);

    for (std::size_t i = 0; i <= n; ++i) {
      phi_edges[i] = -0.5 * std::numbers::pi + static_cast<double>(i) * dphi;
      cos_edges[i] = (i == 0 || i == n) ? 0.0 : std::cos(phi_edges[i]);
    }
    phi_edges.front() = -0.5 * std::numbers::pi;
    phi_edges.back() = 0.5 * std::numbers::pi;

    for (std::size_t i = 0; i < n; ++i) {
      phi[i] = -0.5 * std::numbers::pi + (static_cast<double>(i) + 0.5) * dphi;
      sin_phi[i] = std::sin(phi[i]);
      cos_phi[i] = std::cos(phi[i]);
      weights[i] = std::sin(phi_edges[i + 1]) - std::sin(phi_edges[i]);
      norm_weights[i] = 0.5 * weights[i];
      coriolis_f[i] = 2.0 * omega_rot * sin_phi[i];
    }
  }

  // Global area-weighted integral: (1/2) int_{-pi/2}^{pi/2} u(phi) cos(phi) dphi.
  double global_mean(const std::vector<double>& u) const noexcept {
    if (u.size() != static_cast<std::size_t>(n_lat)) return 0.0;
    double s = 0.0;
    for (std::size_t i = 0; i < u.size(); ++i) s += norm_weights[i] * u[i];
    return s;
  }

  double weighted_integral(const std::vector<double>& u) const noexcept {
    if (u.size() != static_cast<std::size_t>(n_lat)) return 0.0;
    double s = 0.0;
    for (std::size_t i = 0; i < u.size(); ++i) s += weights[i] * u[i];
    return s;
  }

  // Meridional eddy diffusivity profile D(phi) at cell edges (size n_lat + 1).
  std::vector<double> eddy_diffusivity_edges(double D0, double pole_reduction = 0.3) const {
    const double d0 = detail::positive_or(D0, 1.0);
    const double pr = std::clamp(detail::finite_or(pole_reduction, 0.3), -0.5, 0.9);
    std::vector<double> D_edge(static_cast<std::size_t>(n_lat) + 1, d0);
    for (std::size_t i = 0; i <= static_cast<std::size_t>(n_lat); ++i) {
      const double s = std::sin(phi_edges[i]);
      D_edge[i] = d0 * (1.0 - pr * s * s);
    }
    return D_edge;
  }

  // Exact conservative finite-volume spherical Laplacian Delta_{S^2} u (with optional
  // variable edge diffusivity D_edges; unit diffusivity when D_edges is empty).
  // Conserves sum_i w_i (Delta_{S^2} u)_i = 0 to machine precision (< 1e-15).
  std::vector<double> laplacian(const std::vector<double>& u,
                                const std::vector<double>& D_edges = {}) const {
    const std::size_t n = static_cast<std::size_t>(n_lat);
    std::vector<double> out(n, 0.0);
    if (u.size() != n) return out;
    const bool var_D = (D_edges.size() == n + 1);
    const double inv_R2_dphi = 1.0 / (radius * radius * dphi);

    for (std::size_t i = 0; i < n; ++i) {
      const double d_hi = var_D ? D_edges[i + 1] : 1.0;
      const double d_lo = var_D ? D_edges[i] : 1.0;
      const double flux_hi = (i + 1 < n) ? (d_hi * cos_edges[i + 1] * (u[i + 1] - u[i])) : 0.0;
      const double flux_lo = (i > 0) ? (d_lo * cos_edges[i] * (u[i] - u[i - 1])) : 0.0;
      out[i] = (flux_hi - flux_lo) * inv_R2_dphi / weights[i];
    }
    return out;
  }

  // Conservative finite-volume meridional advection: -div_{S^2}(v * u) on edges v_edges (size n_lat + 1)
  // using upwind flux at edges; exact zero global integral sum w_i (-div(v u))_i = 0.
  std::vector<double> conservative_advection(const std::vector<double>& u,
                                             const std::vector<double>& v_edges) const {
    const std::size_t n = static_cast<std::size_t>(n_lat);
    std::vector<double> out(n, 0.0);
    if (u.size() != n || v_edges.size() != n + 1) return out;
    const double inv_R = 1.0 / radius;

    std::vector<double> flux(n + 1, 0.0);
    for (std::size_t i = 1; i < n; ++i) {
      const double v = v_edges[i];
      const double u_up = (v >= 0.0) ? u[i - 1] : u[i];
      flux[i] = cos_edges[i] * v * u_up;
    }
    for (std::size_t i = 0; i < n; ++i) {
      out[i] = -(flux[i + 1] - flux[i]) * inv_R / weights[i];
    }
    return out;
  }

  // Unconditionally stable, strictly mass-conserving implicit backward-Euler diffusion step:
  //   (I - dt * div_{S^2}(D grad_{S^2})) u_new = u_old
  // Solved in exact O(n_lat) via Thomas tridiagonal algorithm; conserves sum w_i u_i to < 1e-14!
  std::vector<double> implicit_diffusion_step(const std::vector<double>& u,
                                              double dt,
                                              const std::vector<double>& D_edges) const {
    const std::size_t n = static_cast<std::size_t>(n_lat);
    if (u.size() != n || D_edges.size() != n + 1 || !std::isfinite(dt) || dt <= 0.0) return u;

    const double fac = dt / (radius * radius * dphi);
    std::vector<double> a(n, 0.0), b(n, 1.0), c(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      const double c_lo = (i > 0) ? (fac * D_edges[i] * cos_edges[i] / weights[i]) : 0.0;
      const double c_hi = (i + 1 < n) ? (fac * D_edges[i + 1] * cos_edges[i + 1] / weights[i]) : 0.0;
      a[i] = -c_lo;
      c[i] = -c_hi;
      b[i] = 1.0 + c_lo + c_hi;
    }
    return detail::solve_tridiagonal(a, b, c, u);
  }
};

// 2D Latitude-Longitude Spherical Grid with exact area-weighted finite-volume Laplacian & advection.
struct SphericalGrid {
  int n_lat = 0;
  int n_lon = 0;
  double radius = 6.371e6;
  double omega_rot = 7.2921159e-5;
  double dphi = 0.0;
  double dlon = 0.0;
  std::vector<double> phi;          // size n_lat
  std::vector<double> lon;          // size n_lon in [0, 2*pi)
  std::vector<double> phi_edges;    // size n_lat + 1
  std::vector<double> cos_edges;    // size n_lat + 1
  std::vector<double> lat_weights;  // sin(phi_{i+1/2}) - sin(phi_{i-1/2}), sum = 2
  std::vector<double> cell_weights; // flat [i * n_lon + j], sum = 4*pi
  std::vector<double> coriolis_f;   // size n_lat: 2 * Omega * sin(phi_i)

  explicit SphericalGrid(int n_latitude = 36,
                         int n_longitude = 72,
                         double planetary_radius = 6.371e6,
                         double rotation_rate = 7.2921159e-5)
      : n_lat(std::max(4, n_latitude)),
        n_lon(std::max(4, n_longitude)),
        radius(detail::positive_or(planetary_radius, 6.371e6)),
        omega_rot(detail::finite_or(rotation_rate, 7.2921159e-5)) {
    const std::size_t nla = static_cast<std::size_t>(n_lat);
    const std::size_t nlo = static_cast<std::size_t>(n_lon);
    dphi = std::numbers::pi / static_cast<double>(n_lat);
    dlon = 2.0 * std::numbers::pi / static_cast<double>(n_lon);

    phi.resize(nla);
    lon.resize(nlo);
    phi_edges.resize(nla + 1);
    cos_edges.resize(nla + 1);
    lat_weights.resize(nla);
    coriolis_f.resize(nla);
    cell_weights.resize(nla * nlo);

    for (std::size_t i = 0; i <= nla; ++i) {
      phi_edges[i] = -0.5 * std::numbers::pi + static_cast<double>(i) * dphi;
      cos_edges[i] = (i == 0 || i == nla) ? 0.0 : std::cos(phi_edges[i]);
    }
    phi_edges.front() = -0.5 * std::numbers::pi;
    phi_edges.back() = 0.5 * std::numbers::pi;

    for (std::size_t j = 0; j < nlo; ++j) {
      lon[j] = (static_cast<double>(j) + 0.5) * dlon;
    }
    for (std::size_t i = 0; i < nla; ++i) {
      phi[i] = -0.5 * std::numbers::pi + (static_cast<double>(i) + 0.5) * dphi;
      lat_weights[i] = std::sin(phi_edges[i + 1]) - std::sin(phi_edges[i]);
      coriolis_f[i] = 2.0 * omega_rot * std::sin(phi[i]);
      const double cw = lat_weights[i] * dlon;
      for (std::size_t j = 0; j < nlo; ++j) {
        cell_weights[i * nlo + j] = cw;
      }
    }
  }

  std::size_t idx(int i, int j) const noexcept {
    const int jm = ((j % n_lon) + n_lon) % n_lon;
    return static_cast<std::size_t>(i) * static_cast<std::size_t>(n_lon) +
           static_cast<std::size_t>(jm);
  }

  double weighted_integral(const std::vector<double>& field) const noexcept {
    if (field.size() != cell_weights.size()) return 0.0;
    double sum = 0.0;
    double comp = 0.0;
    for (std::size_t k = 0; k < field.size(); ++k) {
      const double y = cell_weights[k] * field[k] - comp;
      const double t = sum + y;
      comp = (t - sum) - y;
      sum = t;
    }
    return sum;
  }

  double global_mean(const std::vector<double>& field) const noexcept {
    return weighted_integral(field) / (4.0 * std::numbers::pi);
  }

  // Exact conservative 2D finite-volume spherical Laplacian Delta_{S^2} u.
  // Conserves sum_{i,j} w_{ij} (Delta_{S^2} u)_{ij} = 0 identically to < 1e-14!
  std::vector<double> laplacian(const std::vector<double>& u) const {
    const std::size_t total = static_cast<std::size_t>(n_lat) * static_cast<std::size_t>(n_lon);
    std::vector<double> out(total, 0.0);
    if (u.size() != total) return out;

    const double inv_R2 = 1.0 / (radius * radius);
    for (int i = 0; i < n_lat; ++i) {
      const std::size_t ui = static_cast<std::size_t>(i);
      const double c_phi = std::cos(phi[ui]);
      const double inv_w = inv_R2 / cell_weights[ui * static_cast<std::size_t>(n_lon)];
      const double merid_fac = dlon / dphi;
      const double zonal_fac = dphi / (std::max(c_phi, 1e-12) * dlon);

      for (int j = 0; j < n_lon; ++j) {
        const std::size_t k = idx(i, j);
        const double uc = u[k];
        const double f_n = (i + 1 < n_lat) ? (cos_edges[ui + 1] * (u[idx(i + 1, j)] - uc)) : 0.0;
        const double f_s = (i > 0) ? (cos_edges[ui] * (uc - u[idx(i - 1, j)])) : 0.0;
        const double f_e = u[idx(i, j + 1)] - uc;
        const double f_w = uc - u[idx(i, j - 1)];
        out[k] = ((f_n - f_s) * merid_fac + (f_e - f_w) * zonal_fac) * inv_w;
      }
    }
    return out;
  }

  // Conservative 2D advection -div_{S^2}(v_lon, v_lat * u) via upwind finite-volume fluxes.
  // v_lon, v_lat specified at cell centers (size n_lat * n_lon).
  std::vector<double> conservative_advection(const std::vector<double>& u,
                                             const std::vector<double>& v_lon,
                                             const std::vector<double>& v_lat) const {
    const std::size_t total = static_cast<std::size_t>(n_lat) * static_cast<std::size_t>(n_lon);
    std::vector<double> out(total, 0.0);
    if (u.size() != total || v_lon.size() != total || v_lat.size() != total) return out;

    const double inv_R = 1.0 / radius;
    for (int i = 0; i < n_lat; ++i) {
      const std::size_t ui = static_cast<std::size_t>(i);
      const double inv_w = inv_R / cell_weights[ui * static_cast<std::size_t>(n_lon)];
      for (int j = 0; j < n_lon; ++j) {
        const std::size_t k = idx(i, j);
        // East/West zonal face fluxes (periodic in longitude).
        const double ve = 0.5 * (v_lon[k] + v_lon[idx(i, j + 1)]);
        const double vw = 0.5 * (v_lon[idx(i, j - 1)] + v_lon[k]);
        const double fe = dphi * ve * ((ve >= 0.0) ? u[k] : u[idx(i, j + 1)]);
        const double fw = dphi * vw * ((vw >= 0.0) ? u[idx(i, j - 1)] : u[k]);

        // North/South meridional face fluxes (zero at poles via cos_edges).
        double fn = 0.0, fs = 0.0;
        if (i + 1 < n_lat) {
          const double vn = 0.5 * (v_lat[k] + v_lat[idx(i + 1, j)]);
          fn = dlon * cos_edges[ui + 1] * vn * ((vn >= 0.0) ? u[k] : u[idx(i + 1, j)]);
        }
        if (i > 0) {
          const double vs = 0.5 * (v_lat[idx(i - 1, j)] + v_lat[k]);
          fs = dlon * cos_edges[ui] * vs * ((vs >= 0.0) ? u[idx(i - 1, j)] : u[k]);
        }
        out[k] = -((fe - fw) + (fn - fs)) * inv_w;
      }
    }
    return out;
  }
};

// ============================================================================
// 2. Self-Contained 2-Stage L-Stable Rosenbrock (ROS2) Stiff ODE Integrator &
//    Coupled Atmospheric-Geochemical Kinetics
// ============================================================================

struct Ros2Config {
  double t0 = 0.0;
  double t1 = 10.0;
  double dt_init = 1e-3;
  double dt_min = 1e-12;
  double dt_max = 0.5;
  double rtol = 1e-5;
  double atol = 1e-8;
  bool enforce_positivity = true;
  double positivity_floor = 0.0;
  int max_steps = 500000;
};

struct Ros2Solution {
  bool ok = true;
  std::vector<double> t;
  std::vector<std::vector<double>> y;
  int accepted_steps = 0;
  int rejected_steps = 0;
  double min_state_value = 0.0;
};

// Generic 2-stage L-stable Rosenbrock (Verwer et al. 1999, gamma = 1 - 1/sqrt(2)) stiff solver:
//   (I - gamma h J) k1 = f(t, y) + gamma h f_t(t, y)
//   (I - gamma h J) k2 = f(t + h, y + h k1) - 2 k1 - gamma h f_t(t, y)
//   y_{n+1} = y_n + 1.5 h k1 + 0.5 h k2
//   err     = 0.5 h (k1 + k2)   (embedded 1st-order error estimate)
template <class RhsFn>
inline Ros2Solution solve_ros2(const Ros2Config& cfg,
                               const std::vector<double>& y0,
                               RhsFn&& rhs) {
  Ros2Solution sol;
  const std::size_t n = y0.size();
  if (n == 0 || !detail::all_finite(y0) || !std::isfinite(cfg.t0) ||
      !std::isfinite(cfg.t1) || cfg.t1 < cfg.t0 || !std::isfinite(cfg.dt_init) ||
      cfg.dt_init <= 0.0) {
    sol.ok = false;
    return sol;
  }

  constexpr double gamma = 1.0 - 0.5 * std::numbers::sqrt2;  // 0.2928932188134525 (L-stable)
  const double dt_min = detail::positive_or(cfg.dt_min, 1e-12);
  const double dt_max = std::max(dt_min, detail::positive_or(cfg.dt_max, 0.5));
  const double rtol = detail::positive_or(cfg.rtol, 1e-5);
  const double atol = detail::positive_or(cfg.atol, 1e-8);

  double t = cfg.t0;
  std::vector<double> y = y0;
  sol.t.push_back(t);
  sol.y.push_back(y);
  double min_val = *std::min_element(y.begin(), y.end());

  if (cfg.t1 == cfg.t0) {
    sol.min_state_value = min_val;
    return sol;
  }

  double h = std::clamp(cfg.dt_init, dt_min, std::min(dt_max, cfg.t1 - cfg.t0));
  std::vector<std::vector<double>> J(n, std::vector<double>(n, 0.0));
  std::vector<std::vector<double>> M(n, std::vector<double>(n, 0.0));
  std::vector<double> f0(n, 0.0), ft(n, 0.0), rhs1(n, 0.0), rhs2(n, 0.0);
  std::vector<double> k1(n, 0.0), k2(n, 0.0), y_stage(n, 0.0), y_new(n, 0.0);

  int total_iters = 0;
  while (t < cfg.t1 - 1e-14 && total_iters < std::max(1, cfg.max_steps)) {
    ++total_iters;
    if (t + h > cfg.t1) h = cfg.t1 - t;
    if (h < dt_min * 0.5) {
      sol.ok = false;
      return sol;
    }

    f0 = rhs(t, y);
    if (f0.size() != n || !detail::all_finite(f0)) {
      sol.ok = false;
      return sol;
    }

    // Numerical time derivative f_t via small forward step.
    const double eps_t = std::max(1e-7 * std::max(1.0, std::fabs(t)), 1e-9);
    const std::vector<double> f_tp = rhs(t + eps_t, y);
    for (std::size_t i = 0; i < n; ++i) {
      ft[i] = (f_tp.size() == n && std::isfinite(f_tp[i])) ? ((f_tp[i] - f0[i]) / eps_t) : 0.0;
    }

    // Numerical Jacobian J = df/dy via scaled forward differences.
    std::vector<double> yp = y;
    for (std::size_t j = 0; j < n; ++j) {
      const double eps_j = 1e-7 * std::max(std::fabs(y[j]), 1e-3);
      yp[j] = y[j] + eps_j;
      const std::vector<double> fp = rhs(t, yp);
      yp[j] = y[j];
      if (fp.size() != n || !detail::all_finite(fp)) {
        sol.ok = false;
        return sol;
      }
      const double inv_e = 1.0 / eps_j;
      for (std::size_t i = 0; i < n; ++i) {
        J[i][j] = (fp[i] - f0[i]) * inv_e;
      }
    }

    // Assemble W = I - gamma * h * J.
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        M[i][j] = ((i == j) ? 1.0 : 0.0) - gamma * h * J[i][j];
      }
      rhs1[i] = f0[i] + gamma * h * ft[i];
    }

    if (!detail::solve_linear_system(M, rhs1, k1)) {
      h *= 0.25;
      ++sol.rejected_steps;
      continue;
    }

    for (std::size_t i = 0; i < n; ++i) y_stage[i] = y[i] + h * k1[i];
    const std::vector<double> f1 = rhs(t + h, y_stage);
    if (f1.size() != n || !detail::all_finite(f1)) {
      h *= 0.25;
      ++sol.rejected_steps;
      continue;
    }

    for (std::size_t i = 0; i < n; ++i) {
      rhs2[i] = f1[i] - 2.0 * k1[i] - gamma * h * ft[i];
    }
    if (!detail::solve_linear_system(M, rhs2, k2)) {
      h *= 0.25;
      ++sol.rejected_steps;
      continue;
    }

    bool neg_violation = false;
    double err_sq = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      y_new[i] = y[i] + h * (1.5 * k1[i] + 0.5 * k2[i]);
      if (!std::isfinite(y_new[i])) {
        neg_violation = true;
        break;
      }
      if (cfg.enforce_positivity && y_new[i] < cfg.positivity_floor - 1e-12) {
        neg_violation = true;
        break;
      }
      const double err_i = 0.5 * h * (k1[i] + k2[i]);
      const double sc = atol + rtol * std::max(std::fabs(y[i]), std::fabs(y_new[i]));
      const double ratio = err_i / sc;
      err_sq += ratio * ratio;
    }

    if (neg_violation) {
      h = std::max(dt_min, 0.35 * h);
      ++sol.rejected_steps;
      continue;
    }

    const double err = std::sqrt(err_sq / static_cast<double>(n));
    if (err <= 1.0 || h <= dt_min * 1.01) {
      t += h;
      for (std::size_t i = 0; i < n; ++i) {
        if (cfg.enforce_positivity && y_new[i] < cfg.positivity_floor) {
          y_new[i] = cfg.positivity_floor;
        }
        min_val = std::min(min_val, y_new[i]);
      }
      y.swap(y_new);
      sol.t.push_back(t);
      sol.y.push_back(y);
      ++sol.accepted_steps;

      const double fac = (err <= 1e-12) ? 3.0 : std::clamp(0.9 * std::pow(err, -0.5), 0.3, 3.0);
      h = std::clamp(h * fac, dt_min, dt_max);
    } else {
      const double fac = std::clamp(0.9 * std::pow(err, -0.5), 0.15, 0.5);
      h = std::max(dt_min, h * fac);
      ++sol.rejected_steps;
    }
  }

  if (t < cfg.t1 - 1e-9) sol.ok = false;
  sol.min_state_value = min_val;
  return sol;
}

// ----------------------------------------------------------------------------
// Coupled 6-Species Atmospheric-Geochemical Kinetics (Time in Years)
//   y = [CO2 (ppm), CH4 (ppb), OH (1e6 molec/cm^3), H2O (g/kg), O3 (DU), tau_aer]
// ----------------------------------------------------------------------------

struct AtmosphericKineticsState {
  double co2_ppm = 280.0;
  double ch4_ppb = 722.0;
  double oh_1e6 = 1.0;        // 10^6 molecules cm^-3
  double h2o_gkg = 10.0;      // g kg^-1
  double o3_du = 300.0;       // Dobson Units
  double aerosol_od = 0.15;   // Aerosol optical depth proxy
};

struct AtmosphericKineticsParams {
  double temperature_C = 14.0;      // Local / global surface temperature (C)
  double co2_emissions_ppm_yr = 0.0; // Exogenous CO2 emissions (ppm/yr; 1 ppm ~ 2.124 GtC)
  double ch4_emissions_ppb_yr = 72.2; // Natural + anthropogenic CH4 source (ppb/yr)
  double aerosol_source_yr = 10.95;  // Aerosol emission rate (od/yr; tau_washout ~ 5 days => eq ~ 0.15)
  double nox_catalytic = 1.0;        // Normalized stratospheric NOx catalytic load
  double clox_catalytic = 1.0;       // Normalized ClOx catalytic halogen load
  double relative_humidity = 0.75;   // Relative humidity for Clausius-Clapeyron H2O

  // Reference constants
  double co2_eq_ref = 280.0;
  double ch4_ref = 722.0;
  double aerosol_ref = 0.15;
  double oh_rate_scale = 2.0e5;      // Fast radical turnover rate (yr^-1) => stiffness > 1e6!
  double permafrost_rate = 12.0;     // Permafrost CH4 release scale (ppb/yr above T_pf)
  double permafrost_T_thresh = 0.0;  // Permafrost thaw threshold (C)
  double permafrost_active = 0.0;    // 0 = inactive / tropical, 1 = active high-latitude
  double twomey_coeff = 0.045;       // Cloud albedo sensitivity c_Twomey
  double cloud_fraction = 0.62;
  double Q_solar = 340.0;
};

struct AtmosphericKineticsReport {
  bool ok = true;
  bool positivity_preserved = true;
  std::vector<double> t;
  std::vector<AtmosphericKineticsState> states;
  AtmosphericKineticsState terminal;
  double stiffness_ratio = 0.0;         // max |Re eig(J)| / min |Re eig(J)|
  double ch4_lifetime_yr = 0.0;
  double clausius_clapeyron_h2o_eq = 0.0;
  double twomey_albedo_shift = 0.0;
  double df_co2 = 0.0;
  double df_ch4 = 0.0;
  double df_aerosol_twomey = 0.0;
  double df_total = 0.0;
  int accepted_steps = 0;
  int rejected_steps = 0;
};

// Clausius-Clapeyron saturation specific humidity (g/kg) at surface T_C (~7%/K at 288.15 K).
inline double clausius_clapeyron_h2o(double T_C, double rh = 0.75) noexcept {
  const double TK = std::max(T_C + 273.15, 160.0);
  const double q_ref_sat = 13.333333333333334;  // g/kg at 288.15 K (so 0.75*q_sat = 10.0 g/kg)
  constexpr double Lv_over_Rv = 5423.0;         // K (exact latent heat / water-vapor gas const)
  const double expo = std::clamp(Lv_over_Rv * (1.0 / 288.15 - 1.0 / TK), -12.0, 6.0);
  return std::clamp(rh, 0.05, 1.0) * q_ref_sat * std::exp(expo);
}

inline double twomey_albedo_delta(double aerosol_od, double aerosol_ref, double c_twomey) noexcept {
  const double a = std::max(aerosol_od, 0.0);
  const double a0 = detail::positive_or(aerosol_ref, 0.15);
  return c_twomey * (std::log(1.0 + a / a0) - std::numbers::ln2);
}

inline std::vector<double> atmospheric_kinetics_rhs(const std::vector<double>& y,
                                                    const AtmosphericKineticsParams& p) noexcept {
  const double co2 = std::max(y[0], 1e-6);
  const double ch4 = std::max(y[1], 1e-6);
  const double oh  = std::max(y[2], 1e-9);
  const double h2o = std::max(y[3], 1e-6);
  const double o3  = std::max(y[4], 1e-6);
  const double aer = std::max(y[5], 1e-9);

  const double TK = std::max(p.temperature_C + 273.15, 160.0);

  // 1. Arrhenius CH4 + OH oxidation rate: k(T) = k_288 * exp(-1775 * (1/TK - 1/288.15)).
  //    At T=14 C, OH=1.0 -> lifetime ~ 10 yr (k_288 = 0.10 yr^-1).
  const double k_ch4 = 0.10 * std::exp(std::clamp(-1775.0 * (1.0 / TK - 1.0 / 288.15), -10.0, 10.0));
  const double ch4_ox = k_ch4 * ch4 * oh;  // ppb/yr

  // Smooth permafrost CH4 emission above thaw threshold.
  const double dT_pf = p.temperature_C - p.permafrost_T_thresh;
  const double pf_release = p.permafrost_active * p.permafrost_rate *
                            (0.5 * (dT_pf + std::hypot(dT_pf, 1.5)));

  // 2. CO2: emissions + CH4 oxidation (1000 ppb = 1 ppm) - temperature-weakened ocean-land sink.
  //    Ocean solubility equilibrium increases with T (~8 ppm/K); uptake rate ~ 0.02 yr^-1.
  const double co2_eq_T = p.co2_eq_ref * std::exp(std::clamp(0.03 * (p.temperature_C - 14.0), -1.0, 1.5));
  const double k_co2_sink = 0.02 * std::exp(std::clamp(-0.02 * (p.temperature_C - 14.0), -1.0, 1.0));
  const double d_co2 = p.co2_emissions_ppm_yr + 1e-3 * ch4_ox - k_co2_sink * (co2 - co2_eq_T);

  // 3. CH4: emissions + permafrost - Arrhenius OH oxidation.
  const double d_ch4 = p.ch4_emissions_ppb_yr + pf_release - ch4_ox;

  // 4. OH (ultra-fast radical, rate ~ 2e5 yr^-1 => stiffness > 1e7 vs CO2 sink 0.02 yr^-1!):
  //    Production proportional to O3 * H2O; loss increases with CH4 (self-amplification feedback).
  const double prod_oh = (o3 / 300.0) * std::sqrt(h2o / 10.0);
  const double loss_oh = (0.65 + 0.35 * (ch4 / p.ch4_ref)) * oh;
  const double d_oh = p.oh_rate_scale * (prod_oh - loss_oh);

  // 5. H2O: fast hydrological relaxation (tau ~ 10 days = 0.0274 yr => k ~ 36.5 yr^-1)
  //    toward exact Clausius-Clapeyron equilibrium.
  const double q_eq = clausius_clapeyron_h2o(p.temperature_C, p.relative_humidity);
  const double d_h2o = 36.5 * (q_eq - h2o);

  // 6. O3: Chapman production - Chapman quadratic loss - catalytic NOx/ClOx loss (tau ~ weeks).
  //    At baseline (NOx=1, ClOx=1, T=14 C), steady state is O3 = 300 DU.
  const double k_chap_T = (1.0 / 300.0) * std::exp(std::clamp(-500.0 * (1.0 / TK - 1.0 / 288.15), -4.0, 4.0));
  const double k_cat = 0.55 * std::max(0.0, p.nox_catalytic) + 0.45 * std::max(0.0, p.clox_catalytic);
  const double o3_rate_scale = 20.0;  // ~18-day photochemical relaxation
  const double d_o3 = o3_rate_scale * (600.0 - k_chap_T * o3 * o3 - k_cat * o3);

  // 7. Aerosol optical burden: emissions minus fast wet-deposition washout (tau ~ 5 days => k = 73 yr^-1).
  const double d_aer = p.aerosol_source_yr - 73.0 * aer;

  return {d_co2, d_ch4, d_oh, d_h2o, d_o3, d_aer};
}

inline AtmosphericKineticsReport solve_atmospheric_kinetics(
    const AtmosphericKineticsState& y0_st,
    const AtmosphericKineticsParams& params,
    double t_end = 20.0,
    double rtol = 1e-5,
    double atol = 1e-8) {
  AtmosphericKineticsReport rep;
  if (!std::isfinite(t_end) || t_end < 0.0 || !std::isfinite(params.temperature_C) ||
      !std::isfinite(y0_st.co2_ppm) || y0_st.co2_ppm <= 0.0 ||
      !std::isfinite(y0_st.ch4_ppb) || y0_st.ch4_ppb <= 0.0 ||
      !std::isfinite(y0_st.oh_1e6) || y0_st.oh_1e6 <= 0.0 ||
      !std::isfinite(y0_st.h2o_gkg) || y0_st.h2o_gkg <= 0.0 ||
      !std::isfinite(y0_st.o3_du) || y0_st.o3_du <= 0.0 ||
      !std::isfinite(y0_st.aerosol_od) || y0_st.aerosol_od < 0.0) {
    rep.ok = false;
    return rep;
  }

  const std::vector<double> y0 = {
      y0_st.co2_ppm, y0_st.ch4_ppb, y0_st.oh_1e6,
      y0_st.h2o_gkg, y0_st.o3_du, std::max(y0_st.aerosol_od, 1e-9)
  };
  auto rhs = [&params](double /*t*/, const std::vector<double>& y) {
    return atmospheric_kinetics_rhs(y, params);
  };

  Ros2Config rcfg;
  rcfg.t0 = 0.0;
  rcfg.t1 = t_end;
  rcfg.dt_init = std::min(1e-4, std::max(1e-6, t_end * 1e-3));
  rcfg.dt_min = 1e-12;
  rcfg.dt_max = std::max(0.25, t_end / 20.0);
  rcfg.rtol = rtol;
  rcfg.atol = atol;
  rcfg.enforce_positivity = true;
  rcfg.positivity_floor = 1e-12;

  const auto sol = solve_ros2(rcfg, y0, rhs);
  if (!sol.ok || sol.y.empty()) {
    rep.ok = false;
    return rep;
  }

  rep.t = sol.t;
  rep.accepted_steps = sol.accepted_steps;
  rep.rejected_steps = sol.rejected_steps;
  rep.positivity_preserved = (sol.min_state_value >= 0.0);
  rep.states.reserve(sol.y.size());
  for (const auto& v : sol.y) {
    rep.states.push_back({v[0], v[1], v[2], v[3], v[4], v[5]});
  }
  rep.terminal = rep.states.back();

  // Compute exact Jacobian stiffness ratio at terminal state.
  const std::vector<double>& yf = sol.y.back();
  const std::vector<double> f_ref = atmospheric_kinetics_rhs(yf, params);
  std::vector<std::vector<double>> J(6, std::vector<double>(6, 0.0));
  std::vector<double> yp = yf;
  for (std::size_t j = 0; j < 6; ++j) {
    const double eps = 1e-7 * std::max(std::fabs(yf[j]), 1e-3);
    yp[j] = yf[j] + eps;
    const auto fp = atmospheric_kinetics_rhs(yp, params);
    yp[j] = yf[j];
    for (std::size_t i = 0; i < 6; ++i) J[i][j] = (fp[i] - f_ref[i]) / eps;
  }
  const auto eigs = detail::small_eigenvalues(J);
  double max_abs_re = 0.0;
  double min_abs_re = std::numeric_limits<double>::infinity();
  for (const auto& ev : eigs) {
    const double ar = std::fabs(ev.real());
    max_abs_re = std::max(max_abs_re, ar);
    if (ar > 1e-12) min_abs_re = std::min(min_abs_re, ar);
  }
  rep.stiffness_ratio = (std::isfinite(min_abs_re) && min_abs_re > 0.0)
                            ? (max_abs_re / min_abs_re)
                            : 0.0;

  // Derived physical diagnostics at terminal state.
  const double TK = std::max(params.temperature_C + 273.15, 160.0);
  const double k_ch4 = 0.10 * std::exp(std::clamp(-1775.0 * (1.0 / TK - 1.0 / 288.15), -10.0, 10.0));
  rep.ch4_lifetime_yr = 1.0 / std::max(k_ch4 * rep.terminal.oh_1e6, 1e-12);
  rep.clausius_clapeyron_h2o_eq = clausius_clapeyron_h2o(params.temperature_C, params.relative_humidity);
  rep.twomey_albedo_shift = twomey_albedo_delta(rep.terminal.aerosol_od, params.aerosol_ref, params.twomey_coeff);
  rep.df_co2 = 5.35 * std::log(std::max(rep.terminal.co2_ppm, 1.0) / params.co2_eq_ref);
  rep.df_ch4 = 0.036 * (std::sqrt(std::max(rep.terminal.ch4_ppb, 0.0)) - std::sqrt(params.ch4_ref));
  rep.df_aerosol_twomey = -params.Q_solar * params.cloud_fraction * rep.twomey_albedo_shift;
  rep.df_total = rep.df_co2 + rep.df_ch4 + rep.df_aerosol_twomey;

  return rep;
}

// ============================================================================
// 3. IMEX Operator-Split Coupled Spherical Geochem-Climate PDE on S^2
// ============================================================================

struct SphericalClimateConfig {
  int n_lat = 45;
  double t_end_yr = 40.0;
  double dt_yr = 0.25;
  double Q0 = 340.0;                 // Global mean insolation (W m^-2)
  double A = 203.3;                  // OLR intercept (W m^-2)
  double B = 2.09;                   // OLR slope (W m^-2 K^-1)
  double heat_capacity = 10.0;       // Mixed-layer heat capacity (W yr m^-2 K^-1)
  double D_thermal = 0.60;           // Meridional heat diffusivity (W m^-2 K^-1 / rad^2 normalized)
  double D_tracer = 0.35;            // Meridional chemical tracer diffusivity (rad^2 / yr)
  double alpha_ice = 0.62;
  double alpha_open = 0.30;
  double T_ice_center = -5.0;        // Ice-albedo transition (C)
  double T_ice_width = 4.0;          // Width (K)

  // Chemical perturbation / emissions scenario
  double co2_init_ppm = 280.0;
  double co2_emissions_ppm_yr = 0.0;
  double ch4_init_ppb = 722.0;
  double ch4_emissions_ppb_yr = 72.2;
  double aerosol_source_yr = 10.95;
  double nox_catalytic = 1.0;
  double clox_catalytic = 1.0;
  double permafrost_coupling = 1.0;  // Enable high-latitude permafrost CH4 feedback
  bool compute_polar_amplification = true;
};

struct SphericalClimateReport {
  bool ok = true;
  std::vector<double> latitudes_deg;
  std::vector<double> T_profile;
  std::vector<double> albedo_profile;
  std::vector<double> co2_profile;
  std::vector<double> ch4_profile;
  std::vector<double> h2o_profile;
  std::vector<double> o3_profile;
  std::vector<double> aerosol_profile;

  double global_mean_T = 0.0;
  double equator_T = 0.0;
  double pole_T = 0.0;
  double equator_to_pole_delta_T = 0.0;
  double polar_amplification_factor = 1.0;  // Delta T_polar / Delta T_global vs preindustrial baseline
  double ice_edge_latitude_deg = 90.0;
  double mass_conservation_residual = 0.0;  // Exact passive-tracer global integral residual (< 1e-13)
  double radiative_forcing_mean = 0.0;      // Global mean <dF_chem + dF_Twomey> (W m^-2)
  double radiative_metric_shift = 0.0;      // Mean radiative-susceptibility shift from chemistry
};

namespace detail {

inline SphericalClimateReport run_spherical_imex_single(const SphericalClimateConfig& cfg) {
  SphericalClimateReport rep;
  const int n_lat = std::clamp(cfg.n_lat, 8, 360);
  const std::size_t n = static_cast<std::size_t>(n_lat);

  // Use unit-radius spherical operator so D_thermal/D_tracer are in clean angular units (yr^-1).
  ZonalBandOperator op(n_lat, 1.0);
  const auto D_th_edges = op.eddy_diffusivity_edges(cfg.D_thermal / cfg.heat_capacity, 0.25);
  const auto D_tr_edges = op.eddy_diffusivity_edges(cfg.D_tracer, 0.20);

  // North (1975) annual-mean insolation profile Q(phi) = Q0 * (1 - 0.482 * P2(sin phi)),
  // exact global average = Q0!
  std::vector<double> Q_lat(n, cfg.Q0);
  for (std::size_t i = 0; i < n; ++i) {
    const double s = op.sin_phi[i];
    const double P2 = 0.5 * (3.0 * s * s - 1.0);
    Q_lat[i] = cfg.Q0 * (1.0 - 0.482 * P2);
  }

  // Initial profiles: smooth warm-Earth equator-to-pole gradient + uniform chemical fields
  // plus a non-uniform passive tracer to audit exact spherical mass conservation!
  std::vector<double> T(n, 0.0);
  std::vector<double> co2(n, cfg.co2_init_ppm);
  std::vector<double> ch4(n, cfg.ch4_init_ppb);
  std::vector<double> oh(n, 1.0);
  std::vector<double> h2o(n, 10.0);
  std::vector<double> o3(n, 300.0);
  std::vector<double> aer(n, cfg.aerosol_source_yr / 73.0);
  std::vector<double> passive_tracer(n, 0.0);

  for (std::size_t i = 0; i < n; ++i) {
    T[i] = 28.0 - 40.0 * op.sin_phi[i] * op.sin_phi[i];
    h2o[i] = clausius_clapeyron_h2o(T[i], 0.75);
    passive_tracer[i] = 1.0 + 0.5 * std::cos(2.0 * op.phi[i]) + 0.3 * op.sin_phi[i];
  }
  const double initial_tracer_mass = op.weighted_integral(passive_tracer);

  const int n_steps = std::max(1, static_cast<int>(std::ceil(cfg.t_end_yr / cfg.dt_yr)));
  const double dt = cfg.t_end_yr / static_cast<double>(n_steps);

  auto local_albedo = [&](double Ti) noexcept {
    return cfg.alpha_ice -
           0.5 * (cfg.alpha_ice - cfg.alpha_open) *
               (1.0 + std::tanh((Ti - cfg.T_ice_center) / cfg.T_ice_width));
  };

  std::vector<double> df_lat(n, 0.0);
  std::vector<double> alb_lat(n, 0.0);

  for (int step = 0; step < n_steps; ++step) {
    // 1. Implicit conservative spherical diffusion (temperature, chemical tracers, passive tracer).
    T = op.implicit_diffusion_step(T, dt, D_th_edges);
    co2 = op.implicit_diffusion_step(co2, dt, D_tr_edges);
    ch4 = op.implicit_diffusion_step(ch4, dt, D_tr_edges);
    aer = op.implicit_diffusion_step(aer, dt, D_tr_edges);
    passive_tracer = op.implicit_diffusion_step(passive_tracer, dt, D_tr_edges);

    // 2. Local stiff ROS2 atmospheric chemistry + radiative energy balance at each latitude band.
    for (std::size_t i = 0; i < n; ++i) {
      const double abs_lat_deg = std::fabs(op.phi[i]) * (180.0 / std::numbers::pi);
      AtmosphericKineticsParams kp;
      kp.temperature_C = T[i];
      kp.co2_emissions_ppm_yr = cfg.co2_emissions_ppm_yr;
      kp.ch4_emissions_ppb_yr = cfg.ch4_emissions_ppb_yr;
      kp.aerosol_source_yr = cfg.aerosol_source_yr;
      kp.nox_catalytic = cfg.nox_catalytic;
      kp.clox_catalytic = cfg.clox_catalytic;
      kp.permafrost_active = (abs_lat_deg >= 55.0) ? cfg.permafrost_coupling : 0.0;
      kp.Q_solar = Q_lat[i];

      // Single-step or adaptive ROS2 local chemistry update across dt.
      const AtmosphericKineticsState st_in{co2[i], ch4[i], oh[i], h2o[i], o3[i], aer[i]};
      const auto krep = solve_atmospheric_kinetics(st_in, kp, dt, 1e-4, 1e-6);
      if (!krep.ok) {
        rep.ok = false;
        return rep;
      }
      co2[i] = krep.terminal.co2_ppm;
      ch4[i] = krep.terminal.ch4_ppb;
      oh[i]  = krep.terminal.oh_1e6;
      h2o[i] = krep.terminal.h2o_gkg;
      o3[i]  = krep.terminal.o3_du;
      aer[i] = krep.terminal.aerosol_od;

      const double d_alb_tw = krep.twomey_albedo_shift;
      const double df_ghg = krep.df_co2 + krep.df_ch4;
      df_lat[i] = df_ghg - Q_lat[i] * kp.cloud_fraction * d_alb_tw;

      // Semi-implicit radiative balance step on C dT/dt = Q(1 - alpha - d_alb_tw) - (A + B T) + df_ghg
      // (using 2-substep Heun for exact smooth ice-albedo equilibrium).
      const double sub_dt = 0.5 * dt;
      for (int sub = 0; sub < 2; ++sub) {
        const double a1 = std::clamp(local_albedo(T[i]) + kp.cloud_fraction * d_alb_tw, 0.05, 0.90);
        const double rhs1 = (Q_lat[i] * (1.0 - a1) - (cfg.A + cfg.B * T[i]) + df_ghg) / cfg.heat_capacity;
        const double Tp = T[i] + sub_dt * rhs1;
        const double a2 = std::clamp(local_albedo(Tp) + kp.cloud_fraction * d_alb_tw, 0.05, 0.90);
        const double rhs2 = (Q_lat[i] * (1.0 - a2) - (cfg.A + cfg.B * Tp) + df_ghg) / cfg.heat_capacity;
        T[i] += 0.5 * sub_dt * (rhs1 + rhs2);
      }
      alb_lat[i] = std::clamp(local_albedo(T[i]) + kp.cloud_fraction * d_alb_tw, 0.05, 0.90);
    }
  }

  const double final_tracer_mass = op.weighted_integral(passive_tracer);
  rep.mass_conservation_residual =
      std::fabs(final_tracer_mass - initial_tracer_mass) /
      (std::fabs(initial_tracer_mass) + 1e-15);

  rep.latitudes_deg.resize(n);
  for (std::size_t i = 0; i < n; ++i) {
    rep.latitudes_deg[i] = op.phi[i] * (180.0 / std::numbers::pi);
  }
  rep.T_profile = T;
  rep.albedo_profile = alb_lat;
  rep.co2_profile = co2;
  rep.ch4_profile = ch4;
  rep.h2o_profile = h2o;
  rep.o3_profile = o3;
  rep.aerosol_profile = aer;

  rep.global_mean_T = op.global_mean(T);
  rep.equator_T = T[n / 2];
  rep.pole_T = 0.5 * (T.front() + T.back());
  rep.equator_to_pole_delta_T = rep.equator_T - rep.pole_T;
  rep.radiative_forcing_mean = op.global_mean(df_lat);

  // Ice-edge latitude in Northern Hemisphere (where T(phi) crosses T_ice_center).
  rep.ice_edge_latitude_deg = 90.0;
  if (rep.equator_T < cfg.T_ice_center) {
    rep.ice_edge_latitude_deg = 0.0;
  } else {
    for (std::size_t i = n / 2; i + 1 < n; ++i) {
      if (T[i] >= cfg.T_ice_center && T[i + 1] < cfg.T_ice_center) {
        const double frac = (T[i] - cfg.T_ice_center) / std::max(T[i] - T[i + 1], 1e-12);
        rep.ice_edge_latitude_deg =
            rep.latitudes_deg[i] + frac * (rep.latitudes_deg[i + 1] - rep.latitudes_deg[i]);
        break;
      }
    }
  }

  // Radiative-metric shift: area-weighted sensitivity integral < |dF_chem| / B >.
  double metric_shift = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    metric_shift += op.norm_weights[i] * (df_lat[i] / cfg.B);
  }
  rep.radiative_metric_shift = metric_shift;
  return rep;
}

}  // namespace detail

inline SphericalClimateReport simulate_spherical_geochem_climate(const SphericalClimateConfig& cfg) {
  SphericalClimateReport rep;
  if (cfg.n_lat < 8 || !std::isfinite(cfg.t_end_yr) || cfg.t_end_yr <= 0.0 ||
      !std::isfinite(cfg.dt_yr) || cfg.dt_yr <= 0.0 || !std::isfinite(cfg.Q0) || cfg.Q0 <= 0.0 ||
      !std::isfinite(cfg.B) || cfg.B <= 0.0 || !std::isfinite(cfg.heat_capacity) ||
      cfg.heat_capacity <= 0.0 || !std::isfinite(cfg.co2_init_ppm) || cfg.co2_init_ppm <= 0.0) {
    rep.ok = false;
    return rep;
  }

  rep = detail::run_spherical_imex_single(cfg);
  if (!rep.ok) return rep;

  // Polar amplification factor: Delta T_polar / Delta T_global relative to preindustrial control
  // (when radiative forcing departs from preindustrial baseline).
  if (cfg.compute_polar_amplification &&
      (std::fabs(cfg.co2_init_ppm - 280.0) > 1.0 || std::fabs(cfg.co2_emissions_ppm_yr) > 1e-6 ||
       std::fabs(cfg.ch4_init_ppb - 722.0) > 5.0 || std::fabs(cfg.aerosol_source_yr - 10.95) > 0.2)) {
    SphericalClimateConfig ctrl = cfg;
    ctrl.co2_init_ppm = 280.0;
    ctrl.co2_emissions_ppm_yr = 0.0;
    ctrl.ch4_init_ppb = 722.0;
    ctrl.ch4_emissions_ppb_yr = 72.2;
    ctrl.aerosol_source_yr = 10.95;
    ctrl.compute_polar_amplification = false;
    const auto base = detail::run_spherical_imex_single(ctrl);
    if (base.ok) {
      const double dT_global = rep.global_mean_T - base.global_mean_T;
      // Polar cap average (|lat| >= 60 deg).
      double polar_now = 0.0, polar_base = 0.0;
      int cnt = 0;
      for (std::size_t i = 0; i < rep.latitudes_deg.size(); ++i) {
        if (std::fabs(rep.latitudes_deg[i]) >= 60.0) {
          polar_now += rep.T_profile[i];
          polar_base += base.T_profile[i];
          ++cnt;
        }
      }
      if (cnt > 0 && std::fabs(dT_global) > 1e-4) {
        const double dT_polar = (polar_now - polar_base) / static_cast<double>(cnt);
        rep.polar_amplification_factor = dT_polar / dT_global;
      }
    }
  }

  return rep;
}

// ============================================================================
// 4. Spherical-Harmonic Turing Pattern Dispersion Analysis on S^2
// ============================================================================

enum class TuringKineticsPreset {
  custom,
  schnakenberg,
  gray_scott,
  cloud_aerosol_humidity
};

struct SphericalTuringConfig {
  TuringKineticsPreset preset = TuringKineticsPreset::schnakenberg;
  double radius = 10.0;            // Planetary radius R (in reaction-diffusion length units)
  int l_max = 60;                  // Max spherical harmonic degree ell

  // Preset parameters
  double param_a = 0.1;            // Schnakenberg a (or Gray-Scott feed F, or CAH activation)
  double param_b = 0.9;            // Schnakenberg b (or Gray-Scott kill k, or CAH inhibition)
  double D_u = 1.0;                // Activator diffusivity
  double D_v = 40.0;               // Inhibitor diffusivity

  // Custom m x m Jacobian J and diagonal diffusivity vector D (used when preset == custom)
  std::vector<std::vector<double>> custom_J;
  std::vector<double> custom_D;
};

struct SphericalTuringReport {
  bool ok = true;
  bool homogeneous_stable = false;    // lambda(0) < 0
  bool has_turing_instability = false;
  std::vector<std::vector<double>> jacobian_J;
  std::vector<double> diffusivities_D;
  std::vector<double> dispersion_growth;  // lambda(ell) for ell = 0 .. l_max

  int l_min = -1;                         // smallest unstable spherical harmonic degree >= 1
  int l_max_unstable = -1;                // largest unstable spherical harmonic degree
  int l_star = -1;                        // fastest-growing spherical harmonic ell*
  double max_growth_rate = 0.0;           // lambda(ell*)

  // Flat Euclidean dispersion benchmarks & exact onset planetary radius
  double k_sq_min_flat = 0.0;
  double k_sq_max_flat = 0.0;
  double k_sq_star_flat = 0.0;
  double max_growth_rate_flat = 0.0;
  double R_crit = std::numeric_limits<double>::infinity();  // exact onset radius sqrt(2 / k_+^2)

  // Curvature shifts vs flat Euclidean space
  double eigenvalue_curvature_shift = 0.0;   // ell*(ell*+1)/R^2 - k_flat*^2
  double wavenumber_curvature_shift = 0.0;   // sqrt(ell*(ell+1))/R - k_flat*
  double growth_rate_curvature_shift = 0.0;  // lambda_sphere(ell*) - lambda_flat(k_flat*)
};

inline SphericalTuringReport analyze_spherical_turing_patterns(const SphericalTuringConfig& cfg) {
  SphericalTuringReport rep;
  if (!std::isfinite(cfg.radius) || cfg.radius <= 0.0 || cfg.l_max < 1) {
    rep.ok = false;
    return rep;
  }

  std::vector<std::vector<double>> J;
  std::vector<double> D;

  if (cfg.preset == TuringKineticsPreset::schnakenberg) {
    // du/dt = a - u + u^2 v, dv/dt = b - u^2 v; eq: u* = a + b, v* = b / (a + b)^2.
    const double a = cfg.param_a;
    const double b = cfg.param_b;
    if (!std::isfinite(a) || !std::isfinite(b) || a + b <= 0.0 ||
        !std::isfinite(cfg.D_u) || cfg.D_u <= 0.0 ||
        !std::isfinite(cfg.D_v) || cfg.D_v <= 0.0) {
      rep.ok = false;
      return rep;
    }
    const double u = a + b;
    J = {{(b - a) / u, u * u}, {-2.0 * b / u, -u * u}};
    D = {cfg.D_u, cfg.D_v};
  } else if (cfg.preset == TuringKineticsPreset::gray_scott) {
    // du/dt = -u v^2 + F(1 - u), dv/dt = u v^2 - (F + k) v.
    // Nontrivial steady state exists when F >= 4 (F + k)^2.
    const double F = cfg.param_a;
    const double k = cfg.param_b;
    const double Fk = F + k;
    const double disc = F * F - 4.0 * F * Fk * Fk;
    if (!std::isfinite(F) || !std::isfinite(k) || F <= 0.0 || Fk <= 0.0 || disc < 0.0 ||
        !std::isfinite(cfg.D_u) || cfg.D_u <= 0.0 ||
        !std::isfinite(cfg.D_v) || cfg.D_v <= 0.0) {
      rep.ok = false;
      return rep;
    }
    const double u_eq = (F - std::sqrt(disc)) / (2.0 * F);
    const double v_eq = F * (1.0 - u_eq) / Fk;
    J = {{-v_eq * v_eq - F, -2.0 * u_eq * v_eq},
         {v_eq * v_eq, 2.0 * u_eq * v_eq - Fk}};
    D = {cfg.D_u, cfg.D_v};
  } else if (cfg.preset == TuringKineticsPreset::cloud_aerosol_humidity) {
    // Planetary Cloud-Aerosol-Humidity activator-inhibitor kinetics around equilibrium:
    // Short-range convective cloud-humidity self-amplification (+a) vs long-range
    // rainout/aerosol scavenging inhibition (-b), D_inhibitor >> D_activator.
    const double act = detail::positive_or(cfg.param_a, 0.75);
    const double inh = detail::positive_or(cfg.param_b, 1.15);
    if (!std::isfinite(cfg.D_u) || cfg.D_u <= 0.0 ||
        !std::isfinite(cfg.D_v) || cfg.D_v <= 0.0) {
      rep.ok = false;
      return rep;
    }
    J = {{act, -1.2}, {1.6, -inh}};
    D = {cfg.D_u, cfg.D_v};
  } else {
    const std::size_t m = cfg.custom_J.size();
    if (m == 0 || cfg.custom_D.size() != m) {
      rep.ok = false;
      return rep;
    }
    for (std::size_t i = 0; i < m; ++i) {
      if (cfg.custom_J[i].size() != m || !detail::all_finite(cfg.custom_J[i]) ||
          !std::isfinite(cfg.custom_D[i]) || cfg.custom_D[i] < 0.0) {
        rep.ok = false;
        return rep;
      }
    }
    J = cfg.custom_J;
    D = cfg.custom_D;
  }

  rep.jacobian_J = J;
  rep.diffusivities_D = D;
  const std::size_t m = J.size();

  auto max_real_eig_at_mu = [&](double mu) -> double {
    std::vector<std::vector<double>> M = J;
    for (std::size_t i = 0; i < m; ++i) M[i][i] -= mu * D[i];
    const auto eigs = detail::small_eigenvalues(M);
    double mx = -std::numeric_limits<double>::infinity();
    for (const auto& ev : eigs) mx = std::max(mx, ev.real());
    return mx;
  };

  // 1. Evaluate spherical harmonic dispersion lambda(ell) for ell = 0 .. l_max.
  const double inv_R2 = 1.0 / (cfg.radius * cfg.radius);
  rep.dispersion_growth.resize(static_cast<std::size_t>(cfg.l_max) + 1, 0.0);
  double best_lam = -std::numeric_limits<double>::infinity();
  int best_l = -1;

  for (int ell = 0; ell <= cfg.l_max; ++ell) {
    const double mu_ell = static_cast<double>(ell) * static_cast<double>(ell + 1) * inv_R2;
    const double lam = max_real_eig_at_mu(mu_ell);
    rep.dispersion_growth[static_cast<std::size_t>(ell)] = lam;
    if (ell == 0) {
      rep.homogeneous_stable = (lam < 0.0);
    } else {
      if (lam > 0.0) {
        if (rep.l_min < 0) rep.l_min = ell;
        rep.l_max_unstable = ell;
      }
      if (lam > best_lam) {
        best_lam = lam;
        best_l = ell;
      }
    }
  }
  rep.l_star = best_l;
  rep.max_growth_rate = best_lam;
  rep.has_turing_instability = rep.homogeneous_stable && (rep.l_min >= 1);

  // 2. Compute exact continuous flat-space unstable band [k_-^2, k_+^2], optimal k_flat*^2,
  //    and exact onset planetary radius R_crit = sqrt(2 / k_+^2).
  if (m == 2) {
    // For 2x2: det(J - mu D) = D0 D1 mu^2 - (D1 J00 + D0 J11) mu + det(J) < 0 gives Turing band!
    const double A_q = D[0] * D[1];
    const double B_q = -(D[1] * J[0][0] + D[0] * J[1][1]);
    const double C_q = J[0][0] * J[1][1] - J[0][1] * J[1][0];
    const double disc = B_q * B_q - 4.0 * A_q * C_q;
    if (A_q > 0.0 && B_q < 0.0 && disc > 0.0) {
      const double sdisc = std::sqrt(disc);
      rep.k_sq_min_flat = std::max(0.0, (-B_q - sdisc) / (2.0 * A_q));
      rep.k_sq_max_flat = std::max(0.0, (-B_q + sdisc) / (2.0 * A_q));
      if (rep.k_sq_max_flat > 0.0) {
        // First non-uniform spherical mode ell = 1 has eigenvalue 2 / R^2 <= k_+^2 => R_crit = sqrt(2 / k_+^2).
        rep.R_crit = std::sqrt(2.0 / rep.k_sq_max_flat);
      }
      // Golden-section maximization of lambda(mu) on [k_-^2, k_+^2] for exact flat peak k_flat*^2.
      double lo = rep.k_sq_min_flat, hi = rep.k_sq_max_flat;
      const double phi_g = 0.5 * (std::sqrt(5.0) - 1.0);
      double m1 = hi - phi_g * (hi - lo);
      double m2 = lo + phi_g * (hi - lo);
      double f1 = max_real_eig_at_mu(m1);
      double f2 = max_real_eig_at_mu(m2);
      for (int it = 0; it < 80; ++it) {
        if (f1 > f2) {
          hi = m2; m2 = m1; f2 = f1;
          m1 = hi - phi_g * (hi - lo);
          f1 = max_real_eig_at_mu(m1);
        } else {
          lo = m1; m1 = m2; f1 = f2;
          m2 = lo + phi_g * (hi - lo);
          f2 = max_real_eig_at_mu(m2);
        }
      }
      rep.k_sq_star_flat = 0.5 * (lo + hi);
      rep.max_growth_rate_flat = max_real_eig_at_mu(rep.k_sq_star_flat);
    }
  } else {
    // General m >= 3 continuous scan over mu in [0, mu_max].
    const double mu_upper = std::max(10.0, static_cast<double>(cfg.l_max * (cfg.l_max + 1)) * inv_R2);
    const int n_scan = 2000;
    double best_flat = -std::numeric_limits<double>::infinity();
    double best_mu = 0.0;
    double mu_lo = -1.0, mu_hi = -1.0;
    for (int i = 1; i <= n_scan; ++i) {
      const double mu = mu_upper * static_cast<double>(i) / static_cast<double>(n_scan);
      const double lam = max_real_eig_at_mu(mu);
      if (lam > 0.0) {
        if (mu_lo < 0.0) mu_lo = mu;
        mu_hi = mu;
      }
      if (lam > best_flat) {
        best_flat = lam;
        best_mu = mu;
      }
    }
    if (mu_hi > 0.0) {
      rep.k_sq_min_flat = mu_lo;
      rep.k_sq_max_flat = mu_hi;
      rep.k_sq_star_flat = best_mu;
      rep.max_growth_rate_flat = best_flat;
      rep.R_crit = std::sqrt(2.0 / mu_hi);
    }
  }

  // 3. Curvature shift relative to flat Euclidean space.
  if (rep.l_star >= 1 && rep.k_sq_star_flat > 0.0) {
    const double mu_sphere =
        static_cast<double>(rep.l_star) * static_cast<double>(rep.l_star + 1) * inv_R2;
    rep.eigenvalue_curvature_shift = mu_sphere - rep.k_sq_star_flat;
    rep.wavenumber_curvature_shift = std::sqrt(mu_sphere) - std::sqrt(rep.k_sq_star_flat);
    rep.growth_rate_curvature_shift = rep.max_growth_rate - rep.max_growth_rate_flat;
  }

  return rep;
}

}  // namespace climate::geochem_sphere
