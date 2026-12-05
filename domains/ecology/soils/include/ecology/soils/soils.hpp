// Soil Organic Carbon Dynamics: Linear Multi-Compartment Systems (RothC / Yasso
// Form) with Exact Steady States and Phase-Type Transit-Time / Age Closed Forms,
// Nonlinear Michaelis-Menten Microbial Decomposition (Exact Input-Independent
// Substrate Equilibrium S* = mK/(eps*V - m)), Credal Structural Envelope Across
// Linear vs. Microbial Carbon Projections, and Persistence Naive Baseline.
//
// Module: ecology::soils (ADR 0213).
// Strictly pure header-only C++20 reusing calx::linalg::Matrix / LU solver.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ecology::soils {

struct CompartmentSystem {
  // dx/dt = A * x + b, where A is Hurwitz Metzler (diagonal < 0, off-diagonal >= 0,
  // column sums <= 0 with at least one negative exit rate) and b >= 0 is carbon input [t C ha^-1 yr^-1].
  std::size_t n_pools = 0;
  std::vector<double> A; // row-major n x n compartmental rate matrix [yr^-1]
  std::vector<double> b; // input vector of length n [t C ha^-1 yr^-1]
};

struct CompartmentSteadyDiagnostics {
  bool valid = false;
  std::vector<double> x_star;   // Steady-state carbon stocks x* = -A^{-1} b
  double total_stock = 0.0;     // 1^T x*
  double total_input = 0.0;     // 1^T b
  double mean_transit_time = 0.0; // E[tau] = (1^T x*) / (1^T b) = -1^T A^{-1} beta (phase-type)
  double mean_age = 0.0;          // E[a]   = (1^T A^{-2} b) / (1^T (-A^{-1} b)) (phase-type)
};

// Standard 4-pool active RothC linear compartmental matrix (DPM, RPM, BIO, HUM)
// at clay fraction c_clay in [0, 1] and annual litter input I with DPM/RPM ratio.
// Rates (yr^-1): k_DPM = 10.0, k_RPM = 0.3, k_BIO = 0.66, k_HUM = 0.02 (Coleman & Jenkinson 1996).
inline CompartmentSystem rothc_active_4pool(double total_input_tC_ha_yr = 3.0,
                                            double dpm_fraction = 0.59,
                                            double clay_percent = 23.4,
                                            double env_rate_modifier = 1.0) {
  CompartmentSystem sys;
  sys.n_pools = 4;
  sys.A.assign(16, 0.0);
  sys.b.assign(4, 0.0);

  // RothC CO2 / (BIO + HUM) ratio x_ratio = 1.67 * (1.85 + 1.60 * exp(-0.0786 * clay_percent))
  const double x_ratio = 1.67 * (1.85 + 1.60 * std::exp(-0.0786 * std::clamp(clay_percent, 0.0, 100.0)));
  const double retained = 1.0 / (1.0 + x_ratio);
  const double f_bio = 0.46 * retained;
  const double f_hum = 0.54 * retained;

  const double k[4] = {10.0 * env_rate_modifier, 0.3 * env_rate_modifier,
                       0.66 * env_rate_modifier, 0.02 * env_rate_modifier};

  for (std::size_t j = 0; j < 4; ++j) {
    sys.A[j * 4 + j] = -k[j];
    sys.A[2 * 4 + j] += f_bio * k[j];
    sys.A[3 * 4 + j] += f_hum * k[j];
  }
  const double fd = std::clamp(dpm_fraction, 0.0, 1.0);
  sys.b[0] = total_input_tC_ha_yr * fd;
  sys.b[1] = total_input_tC_ha_yr * (1.0 - fd);
  return sys;
}

inline CompartmentSteadyDiagnostics analyze_steady_state(const CompartmentSystem& sys) {
  CompartmentSteadyDiagnostics out;
  const std::size_t n = sys.n_pools;
  if (n == 0 || sys.A.size() != n * n || sys.b.size() != n) return out;

  calx::linalg::Rectangular M(n, n);
  std::vector<double> rhs(n, 0.0);
  double b_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (!std::isfinite(sys.b[i]) || sys.b[i] < 0.0) return out;
    b_sum += sys.b[i];
    rhs[i] = -sys.b[i];
    for (std::size_t j = 0; j < n; ++j) {
      if (!std::isfinite(sys.A[i * n + j])) return out;
      M(i, j) = sys.A[i * n + j];
    }
  }
  if (b_sum <= 0.0) return out;

  // Solve A * x* = -b via Householder QR with column pivoting
  const auto qrf = calx::linalg::qr(M);
  if (qrf.rank < n) return out;
  const auto x_star = calx::linalg::least_squares(qrf, rhs);

  // Solve A * y = x*  =>  y = A^{-1} x* = -A^{-2} b  =>  -y = A^{-2} b
  const auto y_age = calx::linalg::least_squares(qrf, x_star);

  out.x_star.resize(n);
  double stock_sum = 0.0;
  double age_num = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    out.x_star[i] = x_star[i];
    if (!std::isfinite(x_star[i]) || x_star[i] < -1e-9) return out;
    stock_sum += x_star[i];
    age_num += (-y_age[i]);
  }
  out.total_stock = stock_sum;
  out.total_input = b_sum;
  out.mean_transit_time = stock_sum / b_sum;
  out.mean_age = (stock_sum > 1e-15) ? (age_num / stock_sum) : 0.0;
  out.valid = true;
  return out;
}

// Nonlinear Michaelis-Menten microbial soil carbon model (Allison et al. 2010 /
// Models of the Dynamics of Nature Part 5 §1):
//   dS/dt = I - V * B * S / (K + S) + m * B
//   dB/dt = eps * V * B * S / (K + S) - m * B
// Exact interior steady state:
//   S* = m * K / (eps * V - m)            [strictly INDEPENDENT of input I!]
//   B* = eps * I / (m * (1 - eps))
struct MicrobialParams {
  double I = 3.0;    // Carbon input [t C ha^-1 yr^-1]
  double V = 12.0;   // Max microbial uptake rate [yr^-1]
  double K = 40.0;   // Half-saturation constant [t C ha^-1]
  double eps = 0.35; // Carbon use efficiency in (0, 1)
  double m = 1.2;    // Microbial mortality rate [yr^-1], requires eps*V > m
};

struct MicrobialSteadyState {
  bool valid = false;
  double S_star = 0.0; // Soil substrate stock (independent of I!)
  double B_star = 0.0; // Microbial biomass stock (scales linearly with I)
  double total_star = 0.0;
};

inline MicrobialSteadyState microbial_steady_state(const MicrobialParams& p) noexcept {
  MicrobialSteadyState out;
  if (p.I <= 0.0 || p.V <= 0.0 || p.K <= 0.0 || p.eps <= 0.0 || p.eps >= 1.0 || p.m <= 0.0) {
    return out;
  }
  const double denom = p.eps * p.V - p.m;
  if (denom <= 1e-12) return out;
  out.S_star = (p.m * p.K) / denom;
  out.B_star = (p.eps * p.I) / (p.m * (1.0 - p.eps));
  out.total_star = out.S_star + out.B_star;
  out.valid = true;
  return out;
}

// Credal carbon projection envelope under an input perturbation factor (e.g. +20% litter):
// contrasts linear RothC (total stock scales proportionally with input) against nonlinear
// microbial dynamics (substrate S* stays invariant, only biomass B* shifts) plus naive persistence.
struct CredalSoilProjection {
  double linear_rothc_stock = 0.0;
  double nonlinear_microbial_stock = 0.0;
  double naive_persistence_stock = 0.0;
  double credal_min = 0.0;
  double credal_max = 0.0;
  double structural_spread = 0.0;
};

inline CredalSoilProjection project_credal_input_shift(double baseline_input,
                                                       double new_input,
                                                       double clay_percent = 23.4) {
  CredalSoilProjection out;
  const auto r0 = analyze_steady_state(rothc_active_4pool(baseline_input, 0.59, clay_percent, 1.0));
  const auto r1 = analyze_steady_state(rothc_active_4pool(new_input, 0.59, clay_percent, 1.0));

  MicrobialParams mp0;
  mp0.I = baseline_input;
  // Calibrate K so microbial baseline total stock matches RothC baseline stock at baseline_input
  const double B0 = (mp0.eps * mp0.I) / (mp0.m * (1.0 - mp0.eps));
  const double S0_target = std::max(1.0, r0.total_stock - B0);
  mp0.K = S0_target * (mp0.eps * mp0.V - mp0.m) / mp0.m;

  MicrobialParams mp1 = mp0;
  mp1.I = new_input;
  const auto m1 = microbial_steady_state(mp1);

  out.linear_rothc_stock = r1.total_stock;
  out.nonlinear_microbial_stock = m1.total_star;
  out.naive_persistence_stock = r0.total_stock;
  out.credal_min = std::min(out.linear_rothc_stock, out.nonlinear_microbial_stock);
  out.credal_max = std::max(out.linear_rothc_stock, out.nonlinear_microbial_stock);
  out.structural_spread = out.credal_max - out.credal_min;
  return out;
}

}  // namespace ecology::soils
