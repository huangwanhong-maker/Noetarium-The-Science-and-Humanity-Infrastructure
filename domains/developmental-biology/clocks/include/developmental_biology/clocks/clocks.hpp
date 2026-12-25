// Developmental Biology — Vertebrate Segmentation Clock & Clock-and-Wavefront Somite Formation:
// Lewis (2003, Curr. Biol. 13:1398) delayed autorepression Hes7/Her1 mRNA-protein delay differential equation (DDE),
// Cooke & Zeeman (1976) exact Clock-and-Wavefront somite-size law S = v_wf * T_clock, and coupled presomitic
// mesoderm (PSM) Kuramoto Delta-Notch oscillator synchronization order parameter R(t).
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0286)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace developmental_biology::clocks {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("developmental_biology::clocks: ") + what);
}
}  // namespace detail

// ---- 1. Lewis (2003) Delayed Autorepression Oscillator (Hes7 / Her1 DDE) ---------------------------------------------------
//   dm/dt = k_m / (1 + (p(t - tau_m) / p_crit)^n_hill) - d_m * m(t)
//   dp/dt = a_p * m(t - tau_p)                         - d_p * p(t)

struct SegmentationClockParams {
  double k_m = 4.5;          // Max mRNA synthesis rate (molecules / min)
  double p_crit = 40.0;      // Repression threshold protein copy number
  double n_hill = 2.0;       // Cooperativity (Hes7 dimerization n = 2)
  double d_m = 0.23;         // mRNA degradation rate (min^-1, half-life ~ 3 min)
  double a_p = 4.5;          // Translation rate per mRNA (min^-1)
  double d_p = 0.23;         // Protein degradation rate (min^-1, half-life ~ 3 min)
  double tau_m_min = 12.0;   // Transcriptional + splicing delay (min)
  double tau_p_min = 3.0;    // Translational + nuclear import delay (min)
};

struct SegmentationClockTrace {
  std::vector<double> t_min;
  std::vector<double> mrna;
  std::vector<double> protein;
  double period_min = 0.0;
  double amplitude_protein = 0.0;
  bool oscillating = false;
};

inline SegmentationClockTrace simulate_segmentation_clock(const SegmentationClockParams& p = {},
                                                          double t_end_min = 360.0, double dt_min = 0.1) {
  detail::require(p.k_m > 0.0 && p.p_crit > 0.0 && p.d_m > 0.0 && p.d_p > 0.0 &&
                      p.tau_m_min >= 0.0 && p.tau_p_min >= 0.0 && t_end_min > 20.0 && dt_min > 0.0,
                  "invalid segmentation clock parameters");
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end_min / dt_min));
  const std::size_t lag_m = static_cast<std::size_t>(std::round(p.tau_m_min / dt_min));
  const std::size_t lag_p = static_cast<std::size_t>(std::round(p.tau_p_min / dt_min));

  std::vector<double> m_hist(steps + 1, 0.0), p_hist(steps + 1, 0.0);
  // Seed initial perturbation so unstable limit cycle emerges rapidly
  m_hist[0] = 5.0;
  p_hist[0] = 10.0;

  for (std::size_t k = 0; k < steps; ++k) {
    const double p_del = (k >= lag_m) ? p_hist[k - lag_m] : p_hist[0];
    const double m_del = (k >= lag_p) ? m_hist[k - lag_p] : m_hist[0];
    const double m_cur = m_hist[k];
    const double p_cur = p_hist[k];

    // Predictor-corrector (Heun) for DDE stability
    const double dm1 = p.k_m / (1.0 + std::pow(p_del / p.p_crit, p.n_hill)) - p.d_m * m_cur;
    const double dp1 = p.a_p * m_del - p.d_p * p_cur;

    const double m_pred = std::max(0.0, m_cur + dt_min * dm1);
    const double p_pred = std::max(0.0, p_cur + dt_min * dp1);
    const double p_del2 = (k + 1 >= lag_m) ? p_hist[k + 1 - lag_m] : p_hist[0];
    const double m_del2 = (k + 1 >= lag_p) ? m_hist[k + 1 - lag_p] : m_hist[0];

    const double dm2 = p.k_m / (1.0 + std::pow(p_del2 / p.p_crit, p.n_hill)) - p.d_m * m_pred;
    const double dp2 = p.a_p * m_del2 - p.d_p * p_pred;

    m_hist[k + 1] = std::max(0.0, m_cur + 0.5 * dt_min * (dm1 + dm2));
    p_hist[k + 1] = std::max(0.0, p_cur + 0.5 * dt_min * (dp1 + dp2));
  }

  SegmentationClockTrace out;
  const std::size_t stride = std::max<std::size_t>(1, steps / 360);
  for (std::size_t k = 0; k <= steps; k += stride) {
    out.t_min.push_back(static_cast<double>(k) * dt_min);
    out.mrna.push_back(m_hist[k]);
    out.protein.push_back(p_hist[k]);
  }

  // Analyze second half for sustained oscillations
  const std::size_t half = steps / 2;
  double lo = 1e18, hi = -1e18;
  std::vector<double> peaks;
  for (std::size_t k = half + 1; k + 1 <= steps; ++k) {
    lo = std::min(lo, p_hist[k]);
    hi = std::max(hi, p_hist[k]);
    if (p_hist[k] > p_hist[k - 1] && p_hist[k] >= p_hist[k + 1]) {
      peaks.push_back(static_cast<double>(k) * dt_min);
    }
  }
  out.amplitude_protein = hi - lo;
  out.oscillating = (out.amplitude_protein > 10.0 && peaks.size() >= 2);
  if (out.oscillating) {
    out.period_min = (peaks.back() - peaks.front()) / static_cast<double>(peaks.size() - 1);
  }
  return out;
}

// ---- 2. Cooke & Zeeman (1976) Exact Clock-and-Wavefront Somite Size Law ----------------------------------------------------

// Exact somite length S = wavefront_velocity * clock_period (e.g. um/min * min = um).
inline double somite_length_um(double wavefront_velocity_um_min, double clock_period_min) {
  detail::require(wavefront_velocity_um_min > 0.0 && clock_period_min > 0.0, "velocity and period must be positive");
  return wavefront_velocity_um_min * clock_period_min;
}

// ---- 3. Coupled Presomitic Mesoderm (Delta-Notch) Kuramoto Phase Synchronization -------------------------------------------

struct PsmSyncResult {
  double initial_order_R = 0.0;
  double final_order_R = 0.0;
  std::vector<double> final_phases;
};

inline double kuramoto_order_parameter(const std::vector<double>& phases) {
  detail::require(!phases.empty(), "phases must be non-empty");
  double cx = 0.0, sy = 0.0;
  for (double th : phases) { cx += std::cos(th); sy += std::sin(th); }
  return std::hypot(cx, sy) / static_cast<double>(phases.size());
}

// Simulates N coupled PSM cellular oscillators with heterogeneous intrinsic frequencies omega_i and Delta-Notch coupling K.
inline PsmSyncResult simulate_psm_synchronization(std::size_t n_cells, double coupling_K,
                                                  double freq_spread = 0.05, double t_end = 120.0, double dt = 0.1) {
  detail::require(n_cells >= 4 && coupling_K >= 0.0 && t_end > 0.0 && dt > 0.0, "invalid PSM sync parameters");
  std::vector<double> theta(n_cells), omega(n_cells);
  for (std::size_t i = 0; i < n_cells; ++i) {
    const double f = static_cast<double>(i) / static_cast<double>(n_cells);
    // Deterministic spread phases across [0, 2*pi) so initial R ~ 0
    theta[i] = 2.0 * std::numbers::pi * f + 0.17 * std::sin(3.0 * std::numbers::pi * f);
    omega[i] = (2.0 * std::numbers::pi / 30.0) + freq_spread * (f - 0.5);
  }
  const double r0 = kuramoto_order_parameter(theta);
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));
  std::vector<double> dth(n_cells);
  for (std::size_t s = 0; s < steps; ++s) {
    double cx = 0.0, sy = 0.0;
    for (double th : theta) { cx += std::cos(th); sy += std::sin(th); }
    const double R = std::hypot(cx, sy) / static_cast<double>(n_cells);
    const double psi = std::atan2(sy, cx);
    for (std::size_t i = 0; i < n_cells; ++i) {
      theta[i] += dt * (omega[i] + coupling_K * R * std::sin(psi - theta[i]));
    }
  }
  return {r0, kuramoto_order_parameter(theta), theta};
}

}  // namespace developmental_biology::clocks
