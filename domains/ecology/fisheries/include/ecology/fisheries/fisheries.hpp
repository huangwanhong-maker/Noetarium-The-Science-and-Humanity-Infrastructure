// Ecology — Fisheries Stock Assessment & Nonlinear Recruitment Dynamics:
// Schaefer (1954) surplus production model (exact B_MSY = K/2, MSY = rK/4, overfishing collapse threshold E >= r/q),
// Beverton-Holt (1957) saturating stock-recruitment, and Ricker (1954) overcompensatory stock-recruitment reproducing
// the exact period-doubling bifurcation route to chaos (fixed point -> 2-cycle at r=2 -> 4-cycle -> chaos).
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0286)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace ecology::fisheries {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("ecology::fisheries: ") + what);
}
}  // namespace detail

// ---- 1. Schaefer (1954) Logistic Surplus Production Model ------------------------------------------------------------------

struct SchaeferParams {
  double r_intrinsic = 0.6;    // Intrinsic biomass growth rate (yr^-1)
  double K_carrying = 1000.0;  // Unfished carrying capacity (tonnes)
  double q_catchability = 0.01; // Catchability coefficient per unit effort
};

struct SchaeferReference {
  double B_msy = 0.0;        // K / 2
  double msy = 0.0;          // r * K / 4
  double E_msy = 0.0;        // r / (2 * q)
  double E_collapse = 0.0;   // r / q (effort above which stock collapses to 0)
};

inline SchaeferReference schaefer_reference_points(const SchaeferParams& p) {
  detail::require(p.r_intrinsic > 0.0 && p.K_carrying > 0.0 && p.q_catchability > 0.0, "invalid Schaefer parameters");
  return {0.5 * p.K_carrying, 0.25 * p.r_intrinsic * p.K_carrying,
          p.r_intrinsic / (2.0 * p.q_catchability), p.r_intrinsic / p.q_catchability};
}

// Equilibrium sustainable biomass & yield at constant fishing effort E >= 0.
struct SchaeferEquilibrium {
  double effort = 0.0;
  double biomass = 0.0;
  double yield = 0.0;
  bool collapsed = false;
};

inline SchaeferEquilibrium schaefer_equilibrium(const SchaeferParams& p, double effort) {
  detail::require(effort >= 0.0, "fishing effort must be non-negative");
  const double f_mort = p.q_catchability * effort;
  if (f_mort >= p.r_intrinsic) return {effort, 0.0, 0.0, true};
  const double B = p.K_carrying * (1.0 - f_mort / p.r_intrinsic);
  return {effort, B, f_mort * B, false};
}

// ---- 2. Beverton-Holt (1957) & Ricker (1954) Stock-Recruitment Dynamics ----------------------------------------------------

// Beverton-Holt saturating recruitment: R(S) = alpha * S / (1 + beta * S), strictly monotone increasing to alpha / beta.
inline double beverton_holt_recruits(double spawners, double alpha, double beta) {
  detail::require(spawners >= 0.0 && alpha > 0.0 && beta > 0.0, "invalid Beverton-Holt parameters");
  return (alpha * spawners) / (1.0 + beta * spawners);
}

// Ricker overcompensatory recruitment map: S_{t+1} = S_t * exp(r * (1 - S_t / K)).
inline double ricker_step(double spawners, double r, double K = 1.0) {
  detail::require(spawners >= 0.0 && r > 0.0 && K > 0.0, "invalid Ricker parameters");
  return spawners * std::exp(r * (1.0 - spawners / K));
}

struct RickerAttractor {
  double r = 0.0;
  std::vector<double> tail_values;   // Post-transient orbit values
  double min_val = 0.0;
  double max_val = 0.0;
  double lyapunov_exponent = 0.0;    // Exact mean ln |f'(S_t)| (> 0 => deterministic chaos!)
};

inline RickerAttractor simulate_ricker_attractor(double r, double K = 1.0, double S0 = 0.4,
                                                 std::size_t n_burn = 400, std::size_t n_keep = 128) {
  detail::require(r > 0.0 && K > 0.0 && S0 > 0.0 && n_keep >= 16, "invalid Ricker simulation parameters");
  double S = S0;
  for (std::size_t i = 0; i < n_burn; ++i) S = ricker_step(S, r, K);
  RickerAttractor out;
  out.r = r;
  out.tail_values.reserve(n_keep);
  double lo = 1e18, hi = -1e18, lyap = 0.0;
  for (std::size_t i = 0; i < n_keep; ++i) {
    out.tail_values.push_back(S);
    lo = std::min(lo, S);
    hi = std::max(hi, S);
    // Exact derivative f'(S) = (1 - r * S / K) * exp(r * (1 - S / K))
    const double deriv = (1.0 - r * S / K) * std::exp(r * (1.0 - S / K));
    lyap += std::log(std::max(1e-15, std::fabs(deriv)));
    S = ricker_step(S, r, K);
  }
  out.min_val = lo;
  out.max_val = hi;
  out.lyapunov_exponent = lyap / static_cast<double>(n_keep);
  return out;
}

}  // namespace ecology::fisheries
